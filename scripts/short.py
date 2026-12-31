#!/usr/bin/env python3
"""Make a vertical animated Short from a scene written in C++. Run without arguments for the list of commands.

Everything a scene produces goes into the folder "out" next to the scene file:
  out/<scene>/stills/   single pictures and sheet_*.jpg     out/<scene>/shots/   one mp4 per shot
  out/<scene>/<scene>.mp4   the film                        out/<scene>/<scene>_preview.mp4   the same at half size
"""
import argparse, array, concurrent.futures, hashlib, json, math, os, platform, re, shutil, subprocess, sys, tempfile, time
from pathlib import Path

SKILL = Path(__file__).resolve().parent.parent
ENGINE = SKILL / "engine"
HERE_BLENDER = Path(__file__).resolve().parent / "blender"
TEMPLATES = SKILL / "templates"
SHELF = SKILL / "shelf"  # things made for one film and kept for the next ones, and the colours the person likes
FLAGS = ["-std=c++20", "-O2", "-w"]
WINDOWS = os.name == "nt"
LIBS = ["-framework", "OpenGL", "-lz"] if sys.platform == "darwin" else ["-lopengl32", "-lgdi32", "-luser32", "-static"] if WINDOWS else ["-lEGL", "-lOpenGL", "-lz", "-lpthread"]
FPS = 30


def stop(text):
    sys.exit("\n" + text.strip() + "\n")


def run(cmd, **kw):
    if kw.get("text"):
        kw.update(encoding="utf-8", errors="replace")
    return subprocess.run([str(c) for c in cmd], **kw)


def scratch():
    """A temporary folder. A virus scanner may still hold a file in it at the end: that is no reason to stop."""
    return tempfile.TemporaryDirectory(**({"ignore_cleanup_errors": True} if sys.version_info >= (3, 10) else {}))


def read(path):
    return path.read_text(encoding="utf-8", errors="replace")


def find_fresh_installs():
    """winget puts programs where only a newly opened terminal finds them. Look there too, so nobody has to restart."""
    base = Path(os.environ.get("LOCALAPPDATA", "")) / "Microsoft" / "WinGet"
    for folder in [base / "Links", *base.glob("Packages/*LLVM-MinGW*/*/bin"), *base.glob("Packages/*FFmpeg*/*/bin")]:
        if folder.is_dir() and str(folder) not in os.environ["PATH"]:
            os.environ["PATH"] += os.pathsep + str(folder)


# ---------------------------------------------------------------- set-up
def compiler():
    names = ["clang++", "g++", "c++"]
    if WINDOWS:  # the full name first: a plain clang++ may belong to Visual Studio and miss half of what is needed
        names.insert(0, ("aarch64" if platform.machine().lower() == "arm64" else "x86_64") + "-w64-mingw32-clang++")
    for name in (os.environ.get("CXX"), *names):
        if name and shutil.which(name):
            return name
    return None


def install_hint(what):
    """The command that installs a missing piece on this system."""
    if sys.platform == "darwin":
        return {"compiler": "xcode-select --install", "ffmpeg": "brew install ffmpeg      (brew itself: https://brew.sh)"}[what]
    if WINDOWS:
        return {"compiler": "winget install -e --id MartinStorsjo.LLVM-MinGW.UCRT", "ffmpeg": "winget install -e --id Gyan.FFmpeg"}[what]
    if shutil.which("apt"):
        return {"compiler": "sudo apt install clang libegl-dev libopengl-dev zlib1g-dev", "ffmpeg": "sudo apt install ffmpeg"}[what]
    if shutil.which("dnf"):
        return {"compiler": "sudo dnf install clang libglvnd-devel zlib-devel", "ffmpeg": "sudo dnf install ffmpeg"}[what]
    return {"compiler": "a C++20 compiler (clang or gcc) with the EGL, OpenGL and zlib development files", "ffmpeg": "https://ffmpeg.org/download.html"}[what]


def cmd_check(a):
    if WINDOWS or find_blender():
        print(f"Blender (only for simulate and blender): {find_blender() or 'not installed, not needed for films'}")
    ok = True

    def line(good, name, text):
        nonlocal ok
        ok = ok and good
        print(f"  {'OK     ' if good else 'MISSING'}  {name:<12} {text}")

    print("\nWhat a film needs:")
    line(sys.version_info >= (3, 9), "Python", f"{platform.python_version()}" + ("" if sys.version_info >= (3, 9) else ": install 3.9 or newer"))
    cxx, compiled = compiler(), False
    with scratch() as tmp:
        if cxx:
            src = Path(tmp) / "t.cpp"
            src.write_text('#include "rk/gl.h"\n' + ("" if WINDOWS else "#include <zlib.h>\n") + '#include <optional>\n#include <cstdio>\nstruct A { int x = 0, y = 0; };\nint main() { A a{.y = 2}; if (!rk::makeContext()) return 1; printf("%s, OpenGL %s\\n", glGetString(GL_RENDERER), glGetString(GL_VERSION)); return a.y - 2; }\n')
            r = run([cxx, *FLAGS, "-I", ENGINE / "src", src, ENGINE / "src/rk/gl.cpp", *LIBS, "-o", Path(tmp) / "t.exe"], capture_output=True, text=True)
            compiled = r.returncode == 0
            line(compiled, "Compiler", cxx if compiled else f"{cxx} cannot build the engine's test program. Install: {install_hint('compiler')}\n{' ' * 25}It said: {(r.stderr.strip().splitlines() or ['nothing'])[0]}")
        else:
            line(False, "Compiler", f"it turns the scene into a program. Install: {install_hint('compiler')}")
        if compiled:
            r = run([Path(tmp) / "t.exe"], capture_output=True, text=True)
            line(r.returncode == 0, "Graphics", r.stdout.strip() if r.returncode == 0 else "no OpenGL 4.1 graphics found. Update the graphics driver and run this in a normal desktop session")
        else:
            print("  ...      Graphics     is checked once the compiler works")
    if shutil.which("ffmpeg") and shutil.which("ffprobe"):
        enc = run(["ffmpeg", "-hide_banner", "-encoders"], capture_output=True, text=True).stdout
        good = "libx264" in enc
        line(good, "FFmpeg", "writes the video files" if good else f"found, but without the libx264 encoder. Install the full version: {install_hint('ffmpeg')}")
    else:
        line(False, "FFmpeg", f"it writes the video files. Install: {install_hint('ffmpeg')}")
    free = shutil.disk_usage(Path.home()).free / 1e9
    line(free > 1, "Disk", f"{free:.0f} GB free, a film needs well under 1 GB")
    print("\nReady. Next: short.py new <template> <name>\n" if ok else "\nInstall what is missing, then run the check again.\n")
    sys.exit(0 if ok else 1)


# ---------------------------------------------------------------- building
def writable(folder):
    try:
        folder.mkdir(parents=True, exist_ok=True)
        with tempfile.TemporaryFile(dir=folder):
            return True
    except OSError:
        return False


def ingredients(dep):
    """Fingerprint of everything an object file was made from, or None. It compares dates with themselves, never with the
    clock: a zip carries the time of another country, and its files may seem to come from the future."""
    if not dep.exists():
        return None
    names = re.sub(r"\\\n", " ", read(dep))
    names = re.split(r":\s", names, maxsplit=1)[-1]  # a colon with a blank behind it: C:/ has none
    h = hashlib.sha1()
    for name in re.split(r"(?<!\\)\s+", names.strip()):
        try:
            st = Path(name.replace("\\ ", " ").replace("$$", "$").replace("\\#", "#")).stat()
        except OSError:
            return None
        h.update(f"{name} {st.st_mtime_ns} {st.st_size}\n".encode())
    return h.hexdigest()


def fresh(obj, dep):
    """True when nothing the object file was made from has changed since."""
    mark = obj.with_suffix(".mark")
    return obj.exists() and mark.exists() and read(mark) == ingredients(dep)


def compile_all(sources, folder, cxx):
    jobs, objects = [], []
    for src in sources:
        tag = hashlib.sha1(str(src).encode()).hexdigest()[:8]
        obj, dep = folder / f"{src.stem}_{tag}.o", folder / f"{src.stem}_{tag}.d"
        objects.append(obj)
        if not fresh(obj, dep):
            jobs.append((src, obj, dep))

    def one(job):
        src, obj, dep = job
        part = obj.with_suffix(f".{os.getpid()}.tmp")  # renamed when complete, so an interrupted build leaves nothing half done
        r = run([cxx, *FLAGS, "-fdiagnostics-color=never", "-I", (ENGINE / "src").as_posix(), "-I", SKILL.as_posix(), "-MMD", "-MF", dep.as_posix(), "-c", src.as_posix(), "-o", part.as_posix()], capture_output=True, text=True)
        if r.returncode == 0:
            os.replace(part, obj)
            obj.with_suffix(".mark").write_text(ingredients(dep) or "", encoding="utf-8")
        return src, r

    with concurrent.futures.ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for src, r in pool.map(one, jobs):
            if r.returncode:
                lines = r.stderr.splitlines()
                keep = [l for l in lines if "error" in l][:8] or lines[:12]
                hint = "\nHint: a shot function has a name the system uses itself (wait, time, pause, signal, link ...). Let the names of shot functions end in Shot: waitShot.\n" if "joinShots" in r.stderr else ""
                stop(f"{src.name} does not compile yet:\n" + "\n".join("  " + l for l in keep) + "\n" + hint + "\nFull message:\n" + "\n".join(lines[:40]))
    return objects, len(jobs)


def name_card(folder, cxx):
    """Windows only: tells the system that the program reads file names as UTF-8, so a folder may be called Zoë or Łukasz."""
    out = folder / "utf8.res.o"
    tool = next((t for t in (cxx.replace("clang++", "windres"), "windres", "llvm-windres") if shutil.which(t)), None)
    if not out.exists() and tool:
        (folder / "utf8.manifest").write_text('<?xml version="1.0" encoding="UTF-8" standalone="yes"?><assembly manifestVersion="1.0" xmlns="urn:schemas-microsoft-com:asm.v1"><application><windowsSettings><activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/WindowsSettings">UTF-8</activeCodePage></windowsSettings></application></assembly>', encoding="utf-8")
        (folder / "utf8.rc").write_text('1 24 "utf8.manifest"\n', encoding="utf-8")
        run([tool, "utf8.rc", "-O", "coff", "-o", out.name], cwd=folder, capture_output=True)
    return [out] if out.exists() else []


def build(scene):
    cxx = compiler() or stop(f"No C++ compiler found. Install: {install_hint('compiler')}")
    t0 = time.time()
    shelf = ENGINE / "build"
    if not writable(shelf):
        shelf = Path.home() / ".cache" / "cartoon-shorts"
    shelf = shelf / hashlib.sha1((cxx + " ".join(FLAGS) + str(ENGINE)).encode()).hexdigest()[:8]
    shelf.mkdir(parents=True, exist_ok=True)
    engine_src = sorted((ENGINE / "src").glob("rk/*.cpp")) + sorted((ENGINE / "src").glob("kit/*.cpp"))
    if not list(shelf.glob("*.o")):
        print("Building the engine. This happens once and takes a minute or two.", flush=True)
    objects, n1 = compile_all(engine_src, shelf, cxx)
    if WINDOWS:
        objects += name_card(shelf, cxx)
    # Everything named <scene>_something.cpp next to the scene belongs to it.
    own = [scene] + sorted(p for p in scene.parent.glob(scene.stem + "_*.cpp"))
    folder = scene.parent / "out" / ".build"
    folder.mkdir(parents=True, exist_ok=True)
    mine, n2 = compile_all(own, folder, cxx)
    binary = folder / (scene.stem + (".exe" if WINDOWS else ""))
    if n1 or n2 or not binary.exists() or any(o.stat().st_mtime > binary.stat().st_mtime for o in objects + mine):
        r = run([cxx, *objects, *mine, *LIBS, "-o", binary], capture_output=True, text=True)
        if r.returncode:
            stop("The scene compiled but could not be put together:\n" + r.stderr[:3000])
        print(f"Built {scene.stem} in {time.time() - t0:.0f} s.", flush=True)
    return binary


# ---------------------------------------------------------------- the colours the person likes
def grade_file(folder):
    """look.cube next to the film wins, then the one on the shelf that holds for every film."""
    return next((p for p in (folder / "look.cube", SHELF / "look.cube") if p.exists()), None)


def grade_filter(folder):
    p = grade_file(folder)
    if not p:
        return ""
    try:
        name = os.path.relpath(p, ENGINE)  # the engine runs in its own folder; a short path needs no escaping
    except ValueError:  # another drive
        name = str(p)
    return "lut3d=file='" + name.replace("\\", "/").replace(":", "\\:") + "'"


# ---------------------------------------------------------------- the engine program
class Scene:
    def __init__(self, path):
        p = Path(path).expanduser()
        if p.suffix != ".cpp":
            p = p.with_name(p.name + ".cpp")
        self.src = p.resolve()
        if not self.src.exists():
            stop(f"There is no scene file {self.src}\nMake one with: short.py new <template> <name>")
        self.binary = build(self.src)
        self.stem = self.src.stem
        self.out = self.src.parent / "out" / self.stem
        listed = [l.strip() for l in self.call(["list"], quiet=True).splitlines() if l.startswith("  ")]
        if not listed:
            stop(f"{self.src.name} holds no scene. It needs RK_SCENE({self.stem}) {{ ... }}")
        self.name = self.stem if self.stem in listed else listed[0]

    def call(self, args, quiet=False):
        env = dict(os.environ, RK_ROOT=str(ENGINE), RK_GRADE=grade_filter(self.src.parent))
        r = run([self.binary, *args], cwd=ENGINE, env=env, capture_output=True, text=True)
        noise = [l for l in r.stderr.splitlines() if l.strip() and "| scene built in" not in l]
        if r.returncode:
            last = "\n".join("  " + l for l in noise[-12:]) or f"  it stopped with code {r.returncode} and no message"
            stop(f"The scene stopped with an error:\n{last}")
        if not quiet:
            for l in noise:
                if "error" in l.lower():
                    print("  note: " + l)
        return r.stdout

    def shots(self):
        """(name, from, to, speed) of every shot. A scene without cuts is one shot called film."""
        rows = [l.split() for l in self.call(["shots", self.name], quiet=True).splitlines() if l.strip()]
        return [(r[0], float(r[1]), float(r[2]), float(r[3])) for r in rows]


# ---------------------------------------------------------------- sheets of pictures
# 5 x 7 dot letters, one number per column, lowest bit on top. Enough for times and shot names.
DOTS = {" ": (0, 0, 0, 0, 0), ".": (0, 96, 96, 0, 0), ":": (0, 54, 54, 0, 0), "-": (8, 8, 8, 8, 8), "_": (64, 64, 64, 64, 64),
        "0": (62, 81, 73, 69, 62), "1": (0, 66, 127, 64, 0), "2": (66, 97, 81, 73, 70), "3": (33, 65, 69, 75, 49), "4": (24, 20, 18, 127, 16), "5": (39, 69, 69, 69, 57), "6": (60, 74, 73, 73, 48), "7": (1, 113, 9, 5, 3), "8": (54, 73, 73, 73, 54), "9": (6, 73, 73, 41, 30),
        "A": (126, 17, 17, 17, 126), "B": (127, 73, 73, 73, 54), "C": (62, 65, 65, 65, 34), "D": (127, 65, 65, 34, 28), "E": (127, 73, 73, 73, 65), "F": (127, 9, 9, 9, 1), "G": (62, 65, 73, 73, 122), "H": (127, 8, 8, 8, 127), "I": (0, 65, 127, 65, 0), "J": (32, 64, 65, 63, 1), "K": (127, 8, 20, 34, 65), "L": (127, 64, 64, 64, 64), "M": (127, 2, 12, 2, 127),
        "N": (127, 4, 8, 16, 127), "O": (62, 65, 65, 65, 62), "P": (127, 9, 9, 9, 6), "Q": (62, 65, 81, 33, 94), "R": (127, 9, 25, 41, 70), "S": (70, 73, 73, 73, 49), "T": (1, 1, 127, 1, 1), "U": (63, 64, 64, 64, 63), "V": (31, 32, 64, 32, 31), "W": (63, 64, 56, 64, 63), "X": (99, 20, 8, 20, 99), "Y": (7, 8, 112, 8, 7), "Z": (97, 81, 73, 69, 67)}
BAR, GAP, PAPER, LETTER = 22, 6, b"\x18\x18\x1c", b"\xf4\xf0\xe6"


def label_rows(text, width):
    """BAR rows of pixels, width wide, with the text on them."""
    rows = [bytearray(PAPER * width) for _ in range(BAR)]
    x = 4
    for ch in text.upper():
        cols = DOTS.get(ch, DOTS["-"])
        if x + 12 > width:
            break
        for cx, bits in enumerate(cols):
            for cy in range(7):
                if bits >> cy & 1:
                    for r in (0, 1):
                        rows[4 + cy * 2 + r][(x + cx * 2) * 3:(x + cx * 2 + 2) * 3] = LETTER * 2
        x += 12
    return rows


def write_sheet(frames, labels, width, height, cols, target):
    """frames: raw rgb pictures of width x height. Writes one labelled jpg."""
    cols = max(1, min(cols, len(frames)))
    W, blank = cols * (width + GAP) + GAP, None
    picture = bytearray()
    margin = PAPER * GAP
    for start in range(0, len(frames), cols):
        row, names = frames[start:start + cols], labels[start:start + cols]
        picture += PAPER * W * GAP
        tops = [label_rows(n, width) for n in names]
        fill = PAPER * ((cols - len(row)) * (width + GAP))
        for y in range(BAR):
            picture += margin + b"".join(bytes(t[y]) + margin for t in tops) + fill
        for y in range(height):
            picture += margin + b"".join(f[y * width * 3:(y + 1) * width * 3] + margin for f in row) + fill
    picture += PAPER * W * GAP
    H = len(picture) // (W * 3)
    target.parent.mkdir(parents=True, exist_ok=True)
    run(["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}", "-i", "-", "-frames:v", "1", "-update", "1", "-q:v", "3", target], input=bytes(picture), check=True)


def raw_frames(args, width, height, filters=""):
    """Runs ffmpeg on an input and returns its pictures as raw rgb."""
    r = run(["ffmpeg", "-v", "error", *args, "-vf", f"{filters}setpts=N/{FPS}/TB,scale={width}:{height}:flags=lanczos", "-r", FPS, "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True)
    if r.returncode:
        stop("FFmpeg could not read the pictures:\n" + r.stderr.decode(errors="replace")[:1500])
    size = width * height * 3
    return [r.stdout[k:k + size] for k in range(0, len(r.stdout) - size + 1, size)]


def film_time(scene, text, shots):
    """'1.5' or 'shot:0.4' -> (label, time as the engine reads it)."""
    text = text.strip()
    if ":" in text:
        name, t = text.split(":", 1)
        if name not in [s[0] for s in shots]:
            stop(f"{scene.stem} has no shot called {name}. It has: {', '.join(s[0] for s in shots) or 'no named shots'}")
        return f"{name} {float(t):g}", text
    return f"{float(text):g}", text


def take_stills(scene, times, labels, full, folder, size=None):
    """Renders pictures and returns their paths."""
    folder.mkdir(parents=True, exist_ok=True)
    with scratch() as tmp:
        scene.call(["still", scene.name, ",".join(times), os.path.join(tmp, "%04d.png")] + (["--size", size] if size else [] if full else ["--half"]))
        made = []
        for k, label in enumerate(labels):
            target = folder / (re.sub(r"[^A-Za-z0-9.]+", "_", label) + ("_full" if full else "") + ".png")
            made_by_engine, look = os.path.join(tmp, f"{k:04d}.png"), grade_filter(scene.src.parent)
            if look:
                run(["ffmpeg", "-v", "error", "-y", "-i", made_by_engine, "-vf", look, "-pix_fmt", "rgb24", os.path.join(tmp, "graded.png")], cwd=ENGINE, check=True)
                made_by_engine = os.path.join(tmp, "graded.png")
            shutil.move(made_by_engine, target)
            made.append(target)
    return made


def sheet_of(pictures, labels, cols, width, target):
    height = round(width * 16 / 9 / 2) * 2
    with scratch() as tmp:
        for k, p in enumerate(pictures):
            shutil.copyfile(p, os.path.join(tmp, f"{k:04d}.png"))
        frames = raw_frames(["-framerate", FPS, "-i", os.path.join(tmp, "%04d.png")], width, height)
    write_sheet(frames, labels, width, height, cols, target)


# ---------------------------------------------------------------- commands
def cmd_templates(a):
    print("\nTemplates:")
    for p in sorted(TEMPLATES.glob("*.cpp")):
        print(f"  {p.stem:<10} {read(p).splitlines()[0].lstrip('/ ')}")
    print()


def cmd_new(a):
    src = TEMPLATES / f"{a.template}.cpp"
    if not src.exists():
        stop(f"No template called {a.template}. There are: {', '.join(p.stem for p in sorted(TEMPLATES.glob('*.cpp')))}")
    name = re.sub(r"[^a-z0-9_]+", "_", re.sub(r"['\u2019]", "", a.name.lower())).strip("_")
    if not name or name[0].isdigit():
        name = "film_" + name
    folder = Path(a.to).expanduser().resolve() if a.to else Path.cwd() / name
    if SKILL in [folder, *folder.parents]:
        stop("Put the film in a folder of its own, outside the skill: --to <folder>")
    target = folder / f"{name}.cpp"
    if target.exists():
        stop(f"{target} is already there. Choose another name.")
    folder.mkdir(parents=True, exist_ok=True)
    target.write_text(read(src).replace(f"RK_SCENE({a.template})", f"RK_SCENE({name})").replace(f"{a.template}_timing.txt", f"{name}_timing.txt"), encoding="utf-8")
    print(f"\nScene:   {target}")
    timing = TEMPLATES / f"{a.template}_timing.txt"
    if timing.exists():
        (folder / f"{name}_timing.txt").write_text(read(timing).replace(f"{a.template}.cpp", f"{name}.cpp"), encoding="utf-8")
        print(f"Timing:  {folder / (name + '_timing.txt')}")
    for paper in sorted((TEMPLATES / "paper").glob("*.md")):
        if not (folder / paper.name).exists():
            shutil.copyfile(paper, folder / paper.name)
            print(f"Paper:   {folder / paper.name}")
    print(f'\nFirst look: short.py sheet "{target}"\n')


def cmd_build(a):
    s = Scene(a.scene)
    print(f"{s.stem} is ready.")


def cmd_shots(a):
    s = Scene(a.scene)
    rows = s.shots()
    for name, t0, t1, speed in rows:
        print(f"  {name:<14} {t0:6.2f} to {t1:6.2f} s   {t1 - t0:5.2f} s long" + (f"   speed {speed:g}" if speed != 1 else ""))


def cmd_stills(a):
    s = Scene(a.scene)
    shots = s.shots()
    pairs = [film_time(s, t, shots) for t in a.times.split(",") if t.strip()]
    labels, times = [p[0] for p in pairs], [p[1] for p in pairs]
    made = take_stills(s, times, labels, a.full, s.out / "stills", a.size)
    for p in made:
        print(p)
    if len(made) > 1:
        target = s.out / "stills" / "sheet_stills.jpg"
        sheet_of(made, labels, a.cols, a.width, target)
        print(f"Side by side: {target}")


def cmd_sheet(a):
    p = Path(a.scene).expanduser()
    if p.suffix.lower() in (".mp4", ".mov", ".m4v"):  # from a finished film
        p = p.resolve()
        if not p.exists():
            stop(f"There is no film {p}")
        length = float(run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=duration", "-of", "csv=p=0", p], capture_output=True, text=True).stdout.strip().splitlines()[0].strip(","))
        step = max(1, round((a.every or max(0.2, length / 30)) * FPS))
        height = round(a.width * 16 / 9 / 2) * 2
        frames = raw_frames(["-i", p], a.width, height, f"select=not(mod(n\\,{step})),")
        target = p.with_name(p.stem + "_sheet.jpg")
        write_sheet(frames, [f"{k * step / FPS:.2f}" for k in range(len(frames))], a.width, height, a.cols, target)
        print(target)
        return
    s = Scene(a.scene)
    shots = s.shots()
    if a.shot:
        shots = [q for q in shots if q[0] == a.shot] or stop(f"{s.stem} has no shot called {a.shot}")
    total = sum(q[2] - q[1] for q in shots)
    every = a.every or max(0.1, round(total / 24, 1))
    times, labels = [], []
    for name, t0, t1, speed in shots:  # every shot shows its first and its last frame
        t = 0.0
        marks = []
        while t < t1 - t0 - 1 / FPS - every * 0.4:
            marks.append(t)
            t += every
        marks.append(max(0.0, t1 - t0 - 1 / FPS))
        for m in marks:
            times.append(f"{t0 + m + 1e-4:.4f}")
            labels.append(f"{name} {m * speed:.2f}".strip())
    with scratch() as tmp:
        made = take_stills(s, times, [f"{k:04d}" for k in range(len(times))], False, Path(tmp))
        target = s.out / "stills" / (f"sheet_{a.shot}.jpg" if a.shot else "sheet_film.jpg")
        sheet_of(made, labels, a.cols, a.width, target)
    print(f"{len(times)} pictures, times are seconds inside the shot.\n{target}")


def render(s, target, extra):
    """One mp4 from the engine. Written elsewhere first, so an interrupted run leaves no broken film."""
    target.parent.mkdir(parents=True, exist_ok=True)
    with scratch() as tmp:
        part = os.path.join(tmp, "part.mp4")
        t0 = time.time()
        s.call(["video", s.name, part, *extra])
        shutil.move(part, target)
    return time.time() - t0


def fingerprint(s, shot, half, size=None):
    h = hashlib.sha1(s.binary.read_bytes())
    words = s.src.with_name(s.stem + "_words.txt")  # gags hang on words: other words, other pictures
    h.update(words.read_bytes() if words.exists() else b"")
    mouth = s.src.with_name(s.stem + "_mouth.txt")
    h.update(mouth.read_bytes() if mouth.exists() else b"")
    look = grade_file(s.src.parent)
    h.update(look.read_bytes() if look else b"")
    h.update(repr((shot[0], round(shot[2] - shot[1], 4), shot[3], half) + ((size,) if size else ())).encode())
    return h.hexdigest()


def render_shot(s, number, shot, half, again=False, size=None):
    name, t0, t1, speed = shot
    folder = s.out / ("shots_preview" if half else "shots")
    target = folder / f"{number:02d}_{name}.mp4"
    key = folder / ".keys" / f"{name}.txt"
    mark = fingerprint(s, shot, half, size)
    if key.exists() and key.read_text().split() == [mark]:
        old = next((p for p in folder.glob(f"[0-9][0-9]_{name}.mp4")), None)
        if old and not again:
            if old != target:
                old.replace(target)
            print(f"  {name:<14} unchanged, kept")
            return target
    for p in folder.glob(f"[0-9][0-9]_{name}.mp4"):
        p.unlink()
    took = render(s, target, ["--shot", name] + (["--size", size] if size else ["--half"] if half else []))
    key.parent.mkdir(parents=True, exist_ok=True)
    key.write_text(mark)
    print(f"  {name:<14} {t1 - t0:5.2f} s of film, rendered in {took:.0f} s", flush=True)
    return target


def duration(path):
    out = run(["ffprobe", "-v", "error", "-show_entries", "format=duration", "-of", "csv=p=0", path], capture_output=True, text=True).stdout.strip()
    return float(out) if out else 0.0


def cmd_shot(a):
    s = Scene(a.scene)
    shots = s.shots()
    names = [q[0] for q in shots]
    if a.name not in names:
        stop(f"{s.stem} has no shot called {a.name}. It has: {', '.join(names) or 'no named shots'}")
    k = names.index(a.name)
    print(render_shot(s, k + 1, shots[k], a.half, again=True))


# ---------------------------------------------------------------- sound
# Sounds made from nothing, so a film needs no downloads: (filter, seconds). LEN = length of a bed.
SOUNDS = {
    # Big things are made of layers: a crack that is there at once, a push you feel, a body, and a tail that dies slowly.
    "boom": ("aevalsrc='0.95*sin(2*PI*(38*t+8*(1-exp(-9*t))))*exp(-2.1*t)+0.35*sin(2*PI*(76*t+5*(1-exp(-14*t))))*exp(-5*t)':s=48000:d=3[a];aevalsrc='(random(0)*2-1)*(0.9*exp(-26*t)+0.30*exp(-3.4*t))':s=48000:d=3,lowpass=f=1500[b];anoisesrc=color=brown:r=48000:d=3:a=1,lowpass=f=240,volume='1.3*min(t*9,1)*exp(-1.5*t)*(0.75+0.25*sin(2*PI*5.3*t))':eval=frame[c];[a][b][c]amix=inputs=3:normalize=0,asoftclip=type=tanh,afade=t=out:st=2.4:d=0.6", 3.0),
    "blast": ("aevalsrc='1.1*sin(2*PI*(31*t+10*(1-exp(-8*t))))*exp(-1.5*t)+0.5*sin(2*PI*(62*t+9*(1-exp(-12*t))))*exp(-3.6*t)':s=48000:d=4[a];aevalsrc='(random(0)*2-1)*(1.3*exp(-34*t)+0.55*exp(-5*t))':s=48000:d=4,lowpass=f=3600[b];anoisesrc=color=brown:r=48000:d=4:a=1,highpass=f=40,lowpass=f=520,volume='2.0*min(t*14,1)*exp(-1.15*t)*(0.7+0.3*sin(2*PI*(6*t+0.6*sin(2*PI*1.3*t))))':eval=frame[c];anoisesrc=color=pink:r=48000:d=4:a=0.8,highpass=f=700,lowpass=f=5200,volume='0.55*min(t*7,1)*exp(-2.6*t)':eval=frame[d];[a][b][c][d]amix=inputs=4:normalize=0,asoftclip=type=tanh,afade=t=out:st=3.1:d=0.9", 4.0),
    "debris": ("aevalsrc='(random(0)*2-1)*pow(random(1),60)*9*exp(-1.6*t)*min(t*12,1)':s=48000:d=2.2,bandpass=f=1500:width_type=o:w=2.4[a];aevalsrc='(random(2)*2-1)*pow(random(3),240)*16*exp(-1.2*t)':s=48000:d=2.2,lowpass=f=700[b];[a][b]amix=inputs=2:normalize=0,afade=t=out:st=1.6:d=0.6", 2.2),
    "thunder": ("aevalsrc='(random(0)*2-1)*(1.2*exp(-16*t)+0.8*gt(t,0.13)*exp(-13*(t-0.13))+0.6*gt(t,0.31)*exp(-9*(t-0.31)))':s=48000:d=4.6,lowpass=f=2600[a];anoisesrc=color=brown:r=48000:d=4.6:a=1,highpass=f=32,lowpass=f=260,volume='2.6*min(t*6,1)*exp(-0.85*t)*(0.62+0.38*sin(2*PI*(2.7*t+0.5*sin(2*PI*0.9*t))))':eval=frame[b];[a][b]amix=inputs=2:normalize=0,asoftclip=type=tanh,afade=t=out:st=3.5:d=1.1", 4.6),
    "magic": ("aevalsrc='0.16*(sin(2*PI*(660*t+240*t*t))+0.7*sin(2*PI*(990*t+360*t*t)+2*sin(2*PI*6*t))+0.5*sin(2*PI*(1650*t+500*t*t)))*sin(PI*min(t/1.6,1))':s=48000:d=1.6[a];aevalsrc='0.5*(random(0)*2-1)*pow(random(1),50)*4*sin(PI*min(t/1.6,1))':s=48000:d=1.6,highpass=f=4200[b];[a][b]amix=inputs=2:normalize=0,aecho=0.8:0.6:70|130:0.35|0.2", 1.6),
    "hit": ("aevalsrc='0.8*sin(2*PI*(95*t+3*(1-exp(-40*t))))*exp(-16*t)+0.5*(random(0)*2-1)*exp(-45*t)':s=48000:d=0.45", 0.45),
    "pop": ("aevalsrc='0.7*sin(2*PI*(380*t+1500*t*t))*exp(-24*t)':s=48000:d=0.2", 0.2),
    "click": ("aevalsrc='0.6*(random(0)*2-1)*exp(-260*t)':s=48000:d=0.06", 0.06),
    "ding": ("aevalsrc='(0.45*sin(2*PI*1318*t)+0.22*sin(2*PI*2637*t)+0.1*sin(2*PI*3951*t))*exp(-4.5*t)':s=48000:d=1.2", 1.2),
    "whoosh": ("anoisesrc=color=pink:r=48000:d=0.6:a=0.9,bandpass=f=900:width_type=o:w=1.6,volume='pow(sin(PI*t/0.6),2)*2.4':eval=frame", 0.6),
    "splash": ("anoisesrc=color=white:r=48000:d=1.1:a=0.7,highpass=f=500,lowpass=f=5200,volume='min(t*30,1)*exp(-4*t)':eval=frame", 1.1),
    "thud": ("aevalsrc='0.9*sin(2*PI*(62*t+2.2*(1-exp(-26*t))))*exp(-11*t)+0.25*(random(0)*2-1)*exp(-60*t)':s=48000:d=0.6,lowpass=f=700", 0.6),
    "clang": ("aevalsrc='(0.27*sin(2*PI*523*t)+0.21*sin(2*PI*1187*t)+0.16*sin(2*PI*2093*t)+0.1*sin(2*PI*3371*t))*exp(-6*t)+0.25*(random(0)*2-1)*exp(-90*t)':s=48000:d=1.0", 1.0),
    "step": ("aevalsrc='0.55*sin(2*PI*(120*t+1.2*(1-exp(-60*t))))*exp(-34*t)+0.35*(random(0)*2-1)*exp(-70*t)':s=48000:d=0.16,lowpass=f=2600", 0.16),
    "swish": ("anoisesrc=color=white:r=48000:d=0.28:a=0.6,bandpass=f=3200:width_type=o:w=1.5,volume='pow(sin(PI*t/0.28),2)*1.6':eval=frame", 0.28),
    "boing": ("aevalsrc='0.6*sin(2*PI*(210*t+16*sin(2*PI*7*t)*exp(-5*t)/7))*exp(-5*t)':s=48000:d=0.8", 0.8),
    "creak": ("aevalsrc='0.5*sin(2*PI*(310*t+4*sin(2*PI*3.1*t)))*(0.35+0.65*gt(sin(2*PI*(27*t+6*t*t)),0.2))*sin(PI*t/0.7)':s=48000:d=0.7,bandpass=f=900:width_type=o:w=2", 0.7),
    "zap": ("aevalsrc='0.45*(2*mod(90*t+3*sin(2*PI*37*t),1)-1)*exp(-7*t)+0.35*(random(0)*2-1)*exp(-16*t)':s=48000:d=0.5,highpass=f=300", 0.5),
    "rise": ("aevalsrc='(0.3*sin(2*PI*(180*t+260*t*t))+0.12*(random(0)*2-1))*pow(t/1.2,1.6)*lt(t,1.17)':s=48000:d=1.2", 1.2),
    "sparkle": ("aevalsrc='0.24*(sin(2*PI*2093*t)*exp(-9*t)+gt(t,0.08)*sin(2*PI*2637*t)*exp(-9*(t-0.08))+gt(t,0.16)*sin(2*PI*3136*t)*exp(-9*(t-0.16))+gt(t,0.24)*sin(2*PI*4186*t)*exp(-7*(t-0.24)))':s=48000:d=1.1", 1.1),
    "steam": ("anoisesrc=color=white:r=48000:d=1.4:a=0.6,highpass=f=2200,volume='min(t*14,1)*exp(-2.2*t)':eval=frame", 1.4),
    "jet": ("anoisesrc=color=brown:r=48000:d=3.4:a=1,volume=1.3,asoftclip=type=tanh,highpass=f=45,lowpass=f=3400,volume='min(t*7,1)*exp(-0.95*max(t-0.7,0))':eval=frame,tremolo=f=31:d=0.25", 3.4),
    "flyby": ("anoisesrc=color=pink:r=48000:d=2.2:a=1,volume=1.8,asoftclip=type=tanh,bandpass=f=700:width_type=o:w=2.6,volume='exp(-pow((t-0.9)/(0.28+0.34*gt(t,0.9)),2))*1.2':eval=frame", 2.2),
    "roar": ("anoisesrc=color=brown:r=48000:d=LEN:a=1,volume=2.2,asoftclip=type=tanh,highpass=f=50,lowpass=f=1800,tremolo=f=23:d=0.25", 0),
    "engine": ("aevalsrc='0.4*(2*mod(46*t,1)-1)+0.22*sin(2*PI*92*t)+0.1*(random(0)*2-1)':s=48000:d=LEN,lowpass=f=620,tremolo=f=11.5:d=0.35", 0),
    "whine": ("aevalsrc='0.2*sin(2*PI*2350*t+3*sin(2*PI*5*t))+0.12*sin(2*PI*3120*t)+0.06*(random(0)*2-1)':s=48000:d=LEN", 0),
    # A fire is never even: a low body that swells, air that rushes, and crackles, different left and right.
    "fire": ("anoisesrc=color=brown:r=48000:d=LEN:a=0.9:seed=5,highpass=f=60,lowpass=f=480,volume='0.75+0.28*sin(2*PI*0.9*t)*sin(2*PI*0.37*t+1)+0.14*sin(2*PI*3.1*t)':eval=frame[a];anoisesrc=color=pink:r=48000:d=LEN:a=0.35:seed=9,bandpass=f=1500:width_type=o:w=2,volume='0.6+0.3*sin(2*PI*1.7*t+2)*sin(2*PI*0.6*t)':eval=frame[b];aevalsrc='(random(0)*2-1)*pow(random(1),700)*14|(random(2)*2-1)*pow(random(3),700)*14':s=48000:d=LEN,bandpass=f=2600:width_type=o:w=2.6[c];[a][b]amix=inputs=2:normalize=0,aformat=channel_layouts=stereo[d];[d][c]amix=inputs=2:normalize=0", 0),
    "breath": ("anoisesrc=color=brown:r=48000:d=LEN:a=1:seed=3,volume=2.4,asoftclip=type=tanh,highpass=f=45,lowpass=f=900,volume='0.72+0.2*sin(2*PI*(7*t+0.7*sin(2*PI*1.1*t)))+0.12*sin(2*PI*17*t)':eval=frame[a];anoisesrc=color=pink:r=48000:d=LEN:a=0.8:seed=8,bandpass=f=1100:width_type=o:w=2.4,volume='0.85+0.3*sin(2*PI*2.3*t)*sin(2*PI*0.7*t+1)':eval=frame[b];aevalsrc='(random(0)*2-1)*pow(random(1),420)*9|(random(2)*2-1)*pow(random(3),420)*9':s=48000:d=LEN,bandpass=f=2300:width_type=o:w=2.4[c];[a][b]amix=inputs=2:normalize=0,aformat=channel_layouts=stereo[d];[d][c]amix=inputs=2:normalize=0,asoftclip=type=tanh", 0),
    "growl": ("aevalsrc='(0.5*(2*mod(58*t+1.5*sin(2*PI*1.3*t),1)-1)+0.35*(random(0)*2-1))*(0.6+0.4*sin(2*PI*24*t))*sin(PI*min(t/2.4,1))':s=48000:d=2.4,lowpass=f=900", 2.4),
    "rumble": ("anoisesrc=color=brown:r=48000:d=LEN:a=1:seed=4,highpass=f=26,lowpass=f=130,volume='2.4+0.9*sin(2*PI*0.53*t)+0.5*sin(2*PI*1.9*t+1)':eval=frame,asoftclip=type=tanh", 0),
    "waves": ("anoisesrc=color=pink:r=48000:d=LEN:a=0.8,lowpass=f=1300,volume='0.9+0.6*sin(2*PI*t/5.2)':eval=frame", 0),
    "wind": ("anoisesrc=color=pink:r=48000:d=LEN:a=0.8,bandpass=f=420:width_type=o:w=1.4,volume='2.6+1.5*sin(2*PI*t/4.1)*sin(2*PI*t/7.3)':eval=frame", 0),
    "rain": ("anoisesrc=color=white:r=48000:d=LEN:a=0.35,highpass=f=1400,lowpass=f=9000", 0),
}


AUDIO = (".wav", ".mp3", ".ogg", ".flac", ".m4a", ".aif", ".aiff", ".opus")


def own_sounds(folder):
    """Recordings of the person in the folder "sounds" next to the scene (or in SHORT_SOUNDS), subfolders too."""
    found = []
    for root in (folder / "sounds", Path(os.environ["SHORT_SOUNDS"]).expanduser() if os.environ.get("SHORT_SOUNDS") else None):
        if root and root.is_dir():
            found += sorted((p for p in root.rglob("*") if p.suffix.lower() in AUDIO), key=lambda p: str(p).lower())
    return found


def recording(what, own, nth):
    """The nth recording that fits: 'jet' or 'metal_hit' takes files whose name or subfolder contains every word. Used in turn, so a repeated sound is never the same twice."""
    words = [w for w in re.split(r"[^a-z0-9]+", what.lower()) if w]
    fits = [p for p in own if all(any(q == w or (len(w) > 3 and q.startswith(w)) for q in re.split(r"[^a-z]+|(?<=[a-z])(?=[0-9])", f"{p.parent.name} {p.stem}".lower())) for w in words)] if words else []
    return fits[nth % len(fits)] if fits else None


def shipped(what, nth):
    """The skill's own recordings (engine/assets/sounds: blast1.ogg, blast2.ogg ...), in turn. They are as loud as the made sound of the same name, which steps in when the files are gone."""
    fits = sorted(p for p in (ENGINE / "assets" / "sounds").glob(f"{what}*.ogg") if re.fullmatch(re.escape(what) + r"\d+", p.stem)) if re.fullmatch(r"\w+", what) else []
    return fits[nth % len(fits)] if fits else None


def sounds_seen(s, db=0.0):
    """Sounds the effects of a scene ask for themselves: [(second, name, dB, length or None)], on the exact picture."""
    rows = [l.split() for l in s.call(["cues", s.name], quiet=True).splitlines() if l.strip()]
    return [(float(r[0]), r[1], float(r[2]) + db, float(r[3]) or None) for r in rows]


def read_sounds(path, shots, scene=None):
    """Lines of <film>_sound.txt: 'when what [dB] [seconds]'. when = 1.5, shot:0.4 (the shot's own clock, so it moves with the shot), @word (moves with the voice) or music."""
    out, said, used, own = [], [], {}, own_sounds(path.parent)
    words = path.with_name(path.name.replace("_sound.txt", "_words.txt"))
    if words.exists():
        said = [q for q in (l.split("#")[0].split() for l in read(words).splitlines()) if len(q) >= 3]
    bare = lambda w: re.sub(r"\W", "", w).lower()
    for n, raw in enumerate(read(path).splitlines(), 1):
        q = raw.split("#")[0].split()
        if not q:
            continue
        try:
            if q[0] == "auto":  # explosions, lightning and fires of the scene, on their own picture
                for at, what, db, long in sounds_seen(scene, float(q[1]) if len(q) > 1 else 0.0) if scene else []:
                    nth = used[what] = used.get(what, -1) + 1
                    file = recording(what, own, nth)
                    out.append({"music": False, "t": at, "what": what, "file": file or shipped(what, nth), "db": db, "long": long, "nth": nth, "level": file is not None, "line": n})
                continue
            when, what, db = q[0], q[1], float(q[2]) if len(q) > 2 else 0.0
            long = float(q[3]) if len(q) > 3 else None
            if when == "music":
                t = 0.0
            elif when[0] == "@":  # @drops, or @drops*2 for the second time it is said
                word, _, nth = when[1:].partition("*")
                hits = [float(w[0]) for w in said if bare(w[2]) == bare(word)]
                if len(hits) < int(nth or 1):
                    stop(f"{path.name}, line {n}: the voice does not say {word}" + (f" {nth} times" if nth else "") + f". It says: {' '.join(w[2] for w in said) or 'nothing, there is no ' + words.name}")
                t = hits[int(nth or 1) - 1]
            elif ":" in when:
                name, sec = when.split(":", 1)
                cut = next((c for c in shots if c[0] == name), None)
                if not cut:
                    continue  # the shot was left out of the film, and its sounds with it
                t = cut[1] + float(sec) / cut[3]
                if t >= cut[2]:
                    continue
            else:
                t = float(when)
        except (ValueError, IndexError):
            stop(f"{path.name}, line {n} is not 'when what [dB] [seconds]': {raw}")
        nth = used[what] = used.get(what, -1) + 1
        file, level = (path.parent / what).resolve(), False
        if not file.is_file():
            file = None if when == "music" else recording(what, own, nth)  # a recording in sounds/ goes before the built-in sound of the same name
            level = file is not None
            if not file and when != "music":
                file = shipped(what, nth)
        if not file and what not in SOUNDS:
            stop(f"{path.name}, line {n}: no sound called {what}. Built in: {', '.join(SOUNDS)}. Or a file next to the scene, or words from a file name in the folder sounds.")
        if long is None and t > 1 and when != "music" and what in SOUNDS and not SOUNDS[what][1]:  # a bed never ends by itself: without a length three breaths hissed on to the end of a film. It stops with its shot
            cut = next((c for c in shots if c[1] <= t < c[2]), None)
            long = max(0.3, cut[2] - t) if cut else 1.0
        out.append({"music": when == "music", "t": t, "what": what, "file": file, "db": db, "long": long, "nth": nth, "level": level, "line": n})
    return out


def loudness(file, stream="0:a:0"):
    """(integrated loudness in LUFS, true peak in dBTP) after EBU R128."""
    log = run(["ffmpeg", "-hide_banner", "-nostats", "-i", file, "-map", stream, "-af", "ebur128=peak=true:framelog=quiet", "-f", "null", "-"], capture_output=True, text=True).stderr
    level, peak = re.findall(r"I:\s+(-?[\d.]+|-inf|nan) LUFS", log), re.findall(r"Peak:\s+(-?[\d.]+|-inf|nan) dBFS", log)
    number = lambda q: float(q[-1]) if q and q[-1] not in ("-inf", "nan") else -99.0
    return number(level), number(peak)


def peak_of(file):
    log = run(["ffmpeg", "-hide_banner", "-nostats", "-i", file, "-af", "volumedetect", "-f", "null", "-"], capture_output=True, text=True).stderr
    m = re.search(r"max_volume: (-?[\d.]+) dB", log)
    return float(m[1]) if m else 0.0


LOUD, CEILING = -14.0, -1.0  # what the platforms play back at, and the highest true peak
PITCH = (1, 0.94, 1.07, 0.97, 1.03, 0.91)  # a repeated built-in sound is a little higher or lower each time


def mix_sound(film_file, voice, sounds, target):
    """Voice at -16 LUFS. Music 22 LU below it, and 8 dB lower still while somebody speaks. Effects on top. Then the whole mix goes to -14 LUFS with a true peak of -1 dBTP."""
    film = duration(film_file)
    cmd, parts, names, music = ["ffmpeg", "-v", "error", "-y", "-i", film_file], [], [], []
    k = 1
    bed = any(q["music"] for q in sounds)
    if voice:
        cmd += ["-i", voice]
        keys = ["[key0]"] * bed + ["[key1]"] * any(not q["music"] for q in sounds)
        parts.append("[1:a:0]loudnorm=I=-16:TP=-1.5,aresample=48000,aformat=channel_layouts=stereo" + (f",asplit={len(keys) + 1}[a1]{''.join(keys)}" if keys else "[a1]"))
        parts.extend(f"{q}apad[{'key' if q == '[key0]' else 'keyfx'}]" for q in keys)
        names.append("[a1]")
        k = 2
    def add(q, cmd, parts, k):
        """One sound as input k of an ffmpeg call; returns the name of its track."""
        left = max(0.05, min(film - q["t"], q["long"] or 1e9))
        ours = q["file"] and not q["level"] and not q["music"] and q["what"] in SOUNDS  # a recording of the skill: a bed goes round, and starts elsewhere each time
        bed_of_ours = ours and not SOUNDS[q["what"]][1]
        if q["file"]:
            cmd += (["-stream_loop", "-1"] if q["music"] or bed_of_ours else []) + (["-ss", f"{q['nth'] * 7.3 % 20:.2f}"] if bed_of_ours else []) + ["-i", q["file"]]
        else:
            cmd += ["-f", "lavfi", "-i", SOUNDS[q["what"]][0].replace("LEN", f"{left:.3f}")]
        gain = q["db"] - 3 - peak_of(q["file"]) if q["level"] else q["db"]
        pitch = f"asetrate={round(48000 * PITCH[q['nth'] % len(PITCH)])},aresample=48000," if not q["file"] and SOUNDS[q["what"]][1] and q["nth"] % len(PITCH) else ""
        level = f"loudnorm=I={-38 if voice else -22}:TP=-2,aresample=48000,volume={q['db']}dB,afade=t=out:st={max(0, left - 1):.3f}:d=1" if q["music"] else f"{pitch}aresample=48000,volume={gain:.2f}dB"
        fades = "" if q["music"] or (not q["file"] and SOUNDS[q["what"]][1]) else f",afade=t=out:st={max(0, left - 0.1):.3f}:d=0.1" if q["file"] and not bed_of_ours else f",afade=t=in:d=0.3,afade=t=out:st={max(0, left - 0.5):.3f}:d=0.5"
        parts.append(f"[{k}:a:0]atrim=0:{left:.3f},{level}{fades},aformat=channel_layouts=stereo,adelay={round(q['t'] * 1000)}:all=1[a{k}]")
        return f"[a{k}]"

    with scratch() as tmp:
        effects = [q for q in sounds if not q["music"]]
        if len(effects) > 24:  # Windows takes 32,000 letters in one command: many sounds are mixed in groups first
            def group(n):
                c, p = ["ffmpeg", "-v", "error", "-y"], []
                tracks = [add(q, c, p, m) for m, q in enumerate(effects[n * 24:n * 24 + 24])]
                p.append("".join(tracks) + f"amix=inputs={len(tracks)}:normalize=0:duration=longest[out]")
                wav = os.path.join(tmp, f"group{n}.wav")
                r = run([*c, "-filter_complex", ";".join(p), "-map", "[out]", "-c:a", "pcm_f32le", "-ar", "48000", wav], capture_output=True, text=True)
                if r.returncode:
                    stop("The sound could not be mixed:\n" + r.stderr[:1500])
                return wav
            with concurrent.futures.ThreadPoolExecutor(3) as pool:
                for wav in pool.map(group, range((len(effects) + 23) // 24)):
                    cmd += ["-i", wav]
                    names.append(f"[{k}:a:0]")
                    k += 1
            effects = []
        for q in [*effects, *(q for q in sounds if q["music"])]:
            (music if q["music"] else names).append(add(q, cmd, parts, k))
            k += 1
        if music:
            if len(music) > 1:
                parts.append("".join(music) + f"amix=inputs={len(music)}:normalize=0:duration=longest[tune]")
                music = ["[tune]"]
            if voice:  # the voice pushes the music down
                parts.append(f"{music[0]}[key]sidechaincompress=threshold=0.02:ratio=2.2:attack=30:release=350:knee=4[low]")
                music = ["[low]"]
            names += music
        effects = [q for q in names if q != "[a1]" and q not in music]
        if voice and effects:  # effects step back while somebody speaks: every word stays clear, and a hit between two words keeps its force
            parts.append("".join(effects) + f"amix=inputs={len(effects)}:normalize=0:duration=longest[fx0]")
            parts.append("[fx0][keyfx]sidechaincompress=threshold=0.035:ratio=1.9:attack=8:release=140:knee=4[fx]")
            names = ["[a1]", "[fx]", *music]
        raw, done = os.path.join(tmp, "raw.wav"), os.path.join(tmp, "done.wav")
        parts.append("".join(names) + f"amix=inputs={len(names)}:normalize=0:duration=longest,apad[out]")
        r = run([*cmd, "-filter_complex", ";".join(parts), "-map", "[out]", "-c:a", "pcm_f32le", "-ar", "48000", "-t", f"{film:.4f}", raw], capture_output=True, text=True)
        if r.returncode:
            stop("The sound could not be mixed:\n" + r.stderr[:1500])
        before, margin = loudness(raw)[0], 0.3
        gain, level, peak = LOUD - before, before, 0.0
        for _ in range(6):  # packing the sound into the mp4 can lift a peak again: then once more with more room
            if before > -70:
                for _ in range(4):  # the limiter takes a little away: measure and correct
                    run(["ffmpeg", "-v", "error", "-y", "-i", raw, "-af", f"volume={gain:.2f}dB,aresample=192000,alimiter=limit={10 ** ((CEILING - margin) / 20):.4f}:level=0:attack=2:release=60,aresample=48000", "-c:a", "pcm_s24le", done])
                    level = loudness(done)[0]
                    if abs(level - LOUD) < 0.4 or gain > 30:
                        break
                    gain += LOUD - level
            else:
                done = raw
            r = run(["ffmpeg", "-v", "error", "-y", "-i", film_file, "-i", done, "-map", "0:v", "-map", "1:a", "-c:v", "copy", "-c:a", "aac", "-b:a", "192k", "-t", f"{film:.4f}", "-movflags", "+faststart", target], capture_output=True, text=True)
            if r.returncode:
                stop("The sound could not be put under the film:\n" + r.stderr[:1500])
            level, peak = loudness(target)
            if peak <= CEILING or before <= -70:
                break
            margin += peak - CEILING + 0.25
    print(f"Sound: {'voice, ' if voice else ''}{len(sounds)} sounds, {level:.1f} LUFS, peak {peak:.1f} dBTP.")
    for line in sound_faults(sounds, film)[:4]:
        print("  LOOK " + line)


def sound_faults(sounds, film):
    """What a listener would miss or stumble over, as far as a list of sounds can tell."""
    beds = [q for q in sounds if q["music"] or (not q["level"] and q["what"] in SOUNDS and not SOUNDS[q["what"]][1])]
    hits = sorted((q for q in sounds if q not in beds), key=lambda q: q["t"])
    bad, times = [], [q["t"] for q in hits]
    if not times or times[0] > 0.1:
        bad.append("no hit on the first picture: put a sound at 0 that belongs to what is seen there")
    for a, b in zip([0.0] + times, times + [film]):
        if b - a > 4:
            bad.append(f"nothing happens in the sound from {a:.1f} to {b:.1f} s ({b - a:.1f} s, 4 at most)")
    if hits and len(hits) / film < 1.1:
        bad.append(f"{len(hits) / film:.1f} sounds a second, the style has 1.1 or more: which movement is still silent?")
    for q, r in zip(hits, hits[1:]):
        if q["what"] == r["what"] and r["t"] - q["t"] < 0.12:
            bad.append(f"{q['what']} twice within {r['t'] - q['t']:.2f} s at {q['t']:.1f} s: it sounds like a mistake")
    for q in sounds:
        if q["t"] >= film - 0.03:
            bad.append(f"line {q['line']}: {q['what']} at {q['t']:.1f} s lies behind the end of the film")
    return bad


def silences(file, quieter=-38, longer=0.12):
    """[(from, to)] where a sound file is quiet."""
    log = run(["ffmpeg", "-hide_banner", "-nostats", "-i", file, "-map", "0:a:0", "-af", f"silencedetect=noise={quieter}dB:d={longer}", "-f", "null", "-"], capture_output=True, text=True).stderr
    a, b = [float(x) for x in re.findall(r"silence_start: (-?[\d.]+)", log)], [float(x) for x in re.findall(r"silence_end: (-?[\d.]+)", log)]
    return [(max(0.0, x), b[k] if k < len(b) else duration(file)) for k, x in enumerate(a)]


def cmd_tighten(a):
    """Cuts the pauses of a recording down to a breath. The voices of fast Shorts never stop for more than about 0.15 s."""
    voice = Path(a.voice).expanduser().resolve()
    if not voice.exists():
        stop(f"There is no sound file {voice}")
    total, keep, last = duration(voice), [], 0.0
    level = loudness(voice)[0]
    if level < -70:
        stop(f"{voice.name} is silent.")
    for x, y in silences(voice, round(level - 20), a.gap + 0.04):
        end = y >= total - 0.05
        room = 0.0 if x <= 0.02 else a.gap / 2  # nothing at the very start: the first word comes on the first picture
        if x > 0.02:
            keep.append((last, x + (a.gap if end else room)))
        last = total if end else y - (0.02 if x <= 0.02 else a.gap / 2)
    if last < total - 0.01:
        keep.append((last, total))
    cuts = ";".join(f"[0:a:0]atrim={x:.4f}:{y:.4f},asetpts=PTS-STARTPTS,afade=t=in:d=0.004,afade=t=out:st={max(0, y - x - 0.004):.4f}:d=0.004[c{k}]" for k, (x, y) in enumerate(keep))
    target = Path(a.to).expanduser().resolve() if a.to else voice.with_name(voice.stem + "_tight.wav")
    if target == voice:
        stop("The result needs another name than the recording.")
    r = run(["ffmpeg", "-v", "error", "-y", "-i", voice, "-filter_complex", cuts + ";" + "".join(f"[c{k}]" for k in range(len(keep))) + f"concat=n={len(keep)}:v=0:a=1[out]", "-map", "[out]", "-c:a", "pcm_s16le", target], capture_output=True, text=True)
    if r.returncode:
        stop("The pauses could not be cut:\n" + r.stderr[:1200])
    print(f"{total:.2f} s -> {duration(target):.2f} s, {len(keep) - 1} pauses cut to {a.gap:.2f} s or less\n{target}\nThe recording itself is untouched. Before a punchline a pause may stay: --gap 0.25 is calmer.")


def cmd_sound(a):
    """The sound list against the style, without rendering anything. With a finished film also its loudness."""
    s = Scene(a.scene)
    path = s.src.with_name(s.stem + "_sound.txt")
    if not path.exists():
        stop(f"There is no {path.name}. One line per sound: when what [dB] [seconds]. Built in: {', '.join(SOUNDS)}.")
    shots = s.shots()
    film, sounds = max(c[2] for c in shots), read_sounds(path, shots, s)
    print(f"\n{path.name}: {len(sounds)} sounds in {film:.1f} s\n")
    for q in sorted(sounds, key=lambda q: q["t"]):
        cut = next((c for c in shots if c[1] <= q["t"] < c[2]), None)
        kind = "music" if q["music"] else "recording" if q["file"] else "built in" if SOUNDS[q["what"]][1] else "bed"
        print(f"  {q['t']:6.2f} s  {q['what']:<14} {q['db']:5.0f} dB  {kind:<10} {cut[0] if cut else ''}" + (f"   {q['file'].name}" if q["level"] else ""))
    bad = sound_faults(sounds, film)
    done = [p for p in (s.out / f"{s.stem}.mp4", s.out / f"{s.stem}_preview.mp4") if p.exists()]
    if done:
        done = max(done, key=lambda p: p.stat().st_mtime)
        level, peak = loudness(done)
        print(f"\n{done.name}: {level:.1f} LUFS (wants {LOUD:.0f}), peak {peak:.1f} dBTP (wants {CEILING:.0f} or less)" if level > -70 else f"\n{done.name} is silent.")
        for x, y in silences(done, -34, 0.3) if level > -70 else []:
            if y < film - 0.1:
                bad.append(f"silence from {x:.1f} to {y:.1f} s: the loud Shorts never go quiet for more than 0.15 s. Fine only right before a big hit")
        if level > -70 and abs(level - LOUD) > 1:
            bad.append(f"the film is at {level:.1f} LUFS instead of {LOUD:.0f}")
    words = s.src.with_name(s.stem + "_words.txt")
    if words.exists():
        said = [l.split() for l in read(words).splitlines() if l.strip() and not l.lstrip().startswith("#")]
        if len(said) > 4 and float(said[-1][1]) > 0:
            pace = len(said) / float(said[-1][1])
            print(f"Voice: {len(said)} words, {pace:.1f} a second (fast Shorts: English about 3.4, Indonesian about 2.4)")
            if pace < 2:
                bad.append(f"the voice says only {pace:.1f} words a second: SHORT tighten, or fewer pauses")
    print("".join(f"\n  LOOK {q}" for q in bad) or "\n  ok, nothing missing in the list.")
    print("\nNobody here can hear it: the person listens before the film goes out.\n")


def spoken_length(word):
    """How long a word takes, roughly in syllables. Capitals such as HP are spelled out."""
    bare = re.sub(r"[^\w]", "", word)
    if len(bare) > 1 and bare.isupper() and bare.isalpha():
        return 1.0 * len(bare)
    caps = re.match(r"([A-Z]{2,})\W", word)
    vowels = len(re.findall(r"[aeiouy]+?", bare.lower())) + (len(caps[1]) if caps else 0)
    return 0.75 * max(1, vowels) + 0.12 * len(bare)


def pauses(file):
    """The quiet places of a recording [(from, to)], and where the speech begins and ends."""
    said = duration(file)
    level = loudness(file)[0] - 11  # quiet is measured against this recording, not against a fixed level
    log = run(["ffmpeg", "-hide_banner", "-i", file, "-af", f"silencedetect=noise={level:.1f}dB:d=0.09", "-f", "null", "-"], capture_output=True, text=True).stderr
    quiet = list(zip([max(0.0, float(x)) for x in re.findall(r"silence_start: (-?[\d.]+)", log)], [float(x) for x in re.findall(r"silence_end: ([\d.]+)", log)] + [said]))
    begin = quiet.pop(0)[1] if quiet and quiet[0][0] < 0.05 else 0.0
    end = quiet.pop()[0] if quiet and quiet[-1][1] > said - 0.05 else said
    return quiet, begin, end


def write_mouth(scene, voice):
    """<film>_mouth.txt: where the recording really sounds. Mouths move only there, so nobody goes on chewing in a pause or after his last word."""
    raw = run(["ffmpeg", "-v", "error", "-i", voice, "-f", "s16le", "-ac", "1", "-ar", "8000", "-"], capture_output=True).stdout
    pcm, step = array.array("h", raw[:len(raw) // 2 * 2]), 80
    level = [10 * math.log10(sum(v * v for v in pcm[k:k + 160]) / 160 / 32768 ** 2 + 1e-9) for k in range(0, len(pcm) - 160, step)]
    if not level:
        stop(f"There is no sound in {voice}")
    limit, spans = sorted(level)[int(len(level) * 0.95)] - 16, []
    for k, v in enumerate(level):
        if v > limit:
            a, b = k / 100, k / 100 + 0.02
            if spans and a - spans[-1][1] < 0.09:  # shorter than this is a p, t or k inside a word
                spans[-1][1] = b
            else:
                spans.append([a, b])
    spans = [q for q in spans if q[1] - q[0] >= 0.05]
    text = f"# from to, seconds where {Path(voice).name} sounds. Written by SHORT, mouths move only here.\n" + "".join(f"{a:.2f} {b:.2f}\n" for a, b in spans)
    target = Path(scene).with_name(Path(scene).stem + "_mouth.txt")
    if not target.exists() or read(target) != text:
        target.write_text(text, encoding="utf-8", newline="\n")
    return target, spans


def cmd_mouth(a):
    voice = Path(a.voice).expanduser().resolve()
    if not voice.exists():
        stop(f"There is no sound file {voice}")
    target, spans = write_mouth(Path(a.scene).expanduser().resolve().with_suffix(".cpp"), voice)
    print(f"{len(spans)} stretches of speech, {sum(b - a for a, b in spans):.1f} s\n{target}")


def align(words, long, quiet, begin, end):
    """Which pause lies behind which word: the cheapest way through all pauses. A stretch should last as long as its words need,
    a long pause wants a full stop or a comma, a short one may be a closed mouth inside a word (p, t, k)."""
    n, q = len(words), [(begin, begin), *quiet, (end, end)]
    upto = [0.0]
    for m in long:
        upto.append(upto[-1] + m)
    full = [bool(re.search(r"[.!?]\W*$", w)) for w in words]
    comma = [bool(re.search(r"[,;:]\W*$", w)) for w in words]
    missed = [0.0]
    for k in range(n):
        missed.append(missed[-1] + (7.0 if full[k] else 2.0 if comma[k] else 0.0))  # a full stop without a pause
    rate = sum(b[0] - a[1] for a, b in zip(q, q[1:])) / upto[-1]
    hear = [0.0]
    for p, r in q:
        hear.append(hear[-1] + 40 * max(0.0, r - p - 0.1) ** 1.3)  # a long pause that belongs to no gap
    best = [{0: (0.0, None)}]
    for i in range(1, len(q)):
        row = {}
        for h in range(max(0, i - 7), i):
            for j0, (cost, _) in best[h].items():
                room = q[i][0] - q[h][1] - sum(0.6 * (r - p) for p, r in q[h + 1:i])
                for j in ([n] if i == len(q) - 1 else range(j0 + 1, n)):
                    need = (upto[j] - upto[j0]) * rate
                    if need > 3 * room + 0.6 and j < n:
                        break
                    wide = q[i][1] - q[i][0]
                    c = cost + (room - need) ** 2 / (0.02 + 0.035 * need) + hear[i] - hear[h + 1] + missed[j - 1] - missed[j0]
                    if j < n and not full[j - 1]:
                        c += (0.5 if comma[j - 1] else 1.5 + 14 * max(0.0, wide - 0.15))
                    if j not in row or c < row[j][0]:
                        row[j] = (c, (h, j0))
        best.append(row)
    marks, at = [], (len(q) - 1, n)
    while at:
        marks.append(at)
        at = best[at[0]][at[1]][1]
    per = []
    for (h, j0), (i, j) in zip(marks[::-1], marks[::-1][1:]):
        t, whole = q[h][1], q[i][0] - q[h][1]
        part = [long[k] * (1.35 if full[k] or comma[k] else 1) for k in range(j0, j)]  # the last word before a pause is drawn out
        for k in range(j0, j):
            step = whole * part[k - j0] / sum(part)
            per.append((t, t + step, words[k]))
            t += step
    return per


def cmd_words(a):
    """Writes <film>_words.txt. Without a recording: the plan at a natural speed. With one: the words spread over the stretches where somebody speaks."""
    scene = Path(a.scene).expanduser().resolve().with_suffix(".cpp")
    script = Path(a.text).expanduser()
    words = read(script).split() if script.exists() else a.text.split()
    if not words:
        stop("There are no words.")
    long, per, t = [spoken_length(w) for w in words], [], 0.0
    if a.voice:
        if not Path(a.voice).expanduser().exists():
            stop(f"There is no sound file {a.voice}")
        per = align(words, long, *pauses(a.voice))
        write_mouth(scene, a.voice)
    else:
        for w, m in zip(words, long):
            per.append((t, t + m * len(words) / a.speed / sum(long), w))
            t = per[-1][1]
    target = scene.with_name(scene.stem + "_words.txt")
    if target.exists() and not a.again:
        stop(f"{target} is already there. --again writes it anew and loses corrections made by hand.")
    target.write_text(f"# from to word, seconds. {'Estimated from the pauses of ' + Path(a.voice).name if a.voice else 'Planned at ' + format(a.speed, 'g') + ' words a second'}: check the words that carry a gag.\n" + "".join(f"{p:.2f} {q:.2f} {w}\n" for p, q, w in per), encoding="utf-8")
    print(f"{len(words)} words, {per[-1][1]:.2f} s\n{target}")
    if a.voice and (odd := slipped(scene)):
        print("WORD TIMES MAY HAVE SLIPPED here. Listen and correct before the first still:\n  " + "\n  ".join(odd))


def slipped(scene):
    """Stretches between two pauses in which the words would be spoken far too fast or slow, or that end in the middle of a sentence: there the word times are probably one phrase off."""
    f, m = scene.with_name(scene.stem + "_words.txt"), scene.with_name(scene.stem + "_mouth.txt")
    if not f.exists() or not m.exists():
        return []
    rows = lambda p, n: [l.split(None, n) for l in read(p).splitlines() if l[:1].isdigit()]
    words, parts, out = [(float(q[0]), float(q[1]), q[2].strip()) for q in rows(f, 2) if len(q) > 2], [], []
    for a, b in ((float(q[0]), float(q[1])) for q in rows(m, 2)):
        if parts and a - parts[-1][1] < 0.33:
            parts[-1][1] = b
        else:
            parts.append([a, b])
    for a, b in parts:
        x = [w for p, q, w in words if a - 0.15 <= (p + q) / 2 <= b + 0.15]
        speed = sum(len(re.findall("[aiueoy]+", w, re.I)) for w in x) / max(b - a, 0.1)
        if b - a > 0.6 and (speed < 2.8 or speed > 9.5) or x and x[-1][-1] not in ".,?!\"':;)":
            out.append(f"{a:.2f}-{b:.2f}  {speed:.1f} syllables/s  " + " ".join(x)[-90:])
    return out


# ---------------------------------------------------------------- measuring
# Motion and colour of 29 hooks of the Ricks Clips kind, measured by WinkLore (MIT, see CREDITS.md). `learn` replaces them with your own.
TARGET = {"films": 29, "motion_low": 4.17, "motion_mid": 12.04, "dark": [3, 18], "middle": 52, "bright": 88, "colour": 52, "glow": [2, 5]}


def motion(path):
    """How much the picture changes, per half second: mean grey difference of neighbouring frames, 15 a second, 135 x 240. A cut counts as 30."""
    r = run(["ffmpeg", "-hide_banner", "-v", "error", "-i", path, "-vf", "fps=15,scale=135:240,format=gray,tblend=all_mode=difference,signalstats,metadata=mode=print:key=lavfi.signalstats.YAVG:file=-", "-f", "null", "-"], capture_output=True, text=True)
    d = [min(30.0, float(x)) for x in re.findall(r"YAVG=([\d.]+)", r.stdout)]
    if not d:
        stop(f"FFmpeg could not read {path}\n{r.stderr[:600]}")
    return [sum(d[k:k + 7]) / 7 for k in range(0, len(d) - 6, 7)]


def colours(path):
    """Lab numbers of one picture a second, 180 x 320, every seventh pixel."""
    raw = run(["ffmpeg", "-v", "error", "-i", path, "-vf", "fps=1,scale=180:320", "-f", "rawvideo", "-pix_fmt", "rgb24", "-"], capture_output=True).stdout
    lin = [c / 255 / 12.92 if c <= 10 else ((c / 255 + 0.055) / 1.055) ** 2.4 for c in range(256)]
    f = lambda v: v ** (1 / 3) if v > 0.008856 else 7.787 * v + 16 / 116
    L, C, B, purple = [], [], [], 0
    for k in range(0, len(raw) - 2, 21):
        r, g, b = lin[raw[k]], lin[raw[k + 1]], lin[raw[k + 2]]
        x, y, z = f((0.4124 * r + 0.3576 * g + 0.1805 * b) / 0.95047), f(0.2126 * r + 0.7152 * g + 0.0722 * b), f((0.0193 * r + 0.1192 * g + 0.9505 * b) / 1.08883)
        L.append(116 * y - 16); C.append(math.hypot(500 * (x - y), 200 * (y - z))); B.append(200 * (y - z))
        purple += L[-1] > 20 and C[-1] > 12 and 308 < math.degrees(math.atan2(B[-1], 500 * (x - y))) % 360 < 345
    if not L:
        stop(f"FFmpeg could not read {path}")
    n, glow = len(L), 100 * sum(v > 90 for v in L) / len(L)
    L.sort(); C.sort()
    return {"dark": L[n // 20], "middle": L[n // 2], "bright": L[n * 19 // 20], "colour": C[n * 9 // 10], "warm": sum(B) / n, "glow": glow, "purple": 100 * purple / n}


def camera_report(s):
    """Reads the camera from the engine itself, so nothing is guessed from the picture. Speeds in pixels a frame at 1080 wide."""
    rows = [l.split() for l in s.call(["camera", s.name], quiet=True).splitlines() if len(l.split()) == 10]
    shots = {}
    for q in rows:
        shots.setdefault(q[0], []).append([float(v) for v in q[1:]])
    good = True
    for name, R in shots.items():
        v = []
        for a, b in zip(R, R[1:]):
            px = 960 / math.tan(math.radians(b[7]) / 2)
            side = [(b[k] - a[k]) / max(0.3, b[8]) * px for k in (1, 2, 3)]
            turn = [(b[k] - a[k]) * px for k in (4, 5, 6)]
            v.append([side[k] + turn[k] for k in range(3)] + [(a[7] - b[7]) / b[7] * 540])  # what the action does in the picture
        size = [math.hypot(*x) for x in v]
        shakes = [k for k in range(1, len(v)) if sum(p * q for p, q in zip(v[k - 1], v[k])) < 0 and min(size[k - 1], size[k]) > 1 and math.dist(v[k - 1], v[k]) > 4]
        groups = []  # one turn back is a new flight; a shake turns back again and again within a few frames
        for k in shakes:
            if groups and k - groups[-1][-1] <= 8:
                groups[-1].append(k)
            else:
                groups.append([k])
        shakes = max((g for g in groups if len(g) > 2), key=lambda g: g[-1] - g[0], default=[])
        dead = longest = 0
        for x in size:
            dead = dead + 1 if x < 0.05 else 0
            longest = max(longest, dead)
        soft = [sum(size[max(0, k - 4):k + 5]) / len(size[max(0, k - 4):k + 5]) for k in range(len(size))]
        top = max(soft, default=0)
        peaks = [k for k in range(1, len(soft) - 1) if soft[k] > 0.6 * top and soft[k] >= max(soft[max(0, k - 8):k + 9]) and soft[k] > soft[k - 1]] if top > 4 else []
        notes = []
        if shakes:
            span = (shakes[-1] - shakes[0] + 1) / 30
            notes.append(f"shakes from {shakes[0] / 30:.2f} to {shakes[-1] / 30:.2f} s" + (" (fine if something really hits there, once in a film)" if span <= 0.7 else ": too long"))
            good = good and span <= 0.7
        jumps = [k for k in range(1, len(size) - 1) if size[k] > 8 and size[k] > 2.2 * max(size[k - 1], size[k + 1], 1)]  # one picture far away from both neighbours: a stop in the wrong place, not a move
        if jumps:
            notes.append(f"jumps at {jumps[0] / 30:.2f} s: one picture moves {size[jumps[0]]:.0f} px, the ones beside it do not")
            good = False
        if longest > 13:
            notes.append(f"stands dead still for {longest / 30:.1f} s: give it a little creep")
            good = False
        if len(peaks) > 1 and not shakes:
            notes.append(f"{len(peaks)} bursts of speed: one move should speed up once and slow down once")
        print(f"  {name:<14} fastest {top:5.1f} px a frame   " + ("; ".join(notes) or "smooth"))
    return good


def reference_numbers(folder):
    p = folder / "reference_numbers.json"
    return {**TARGET, **json.loads(read(p))} if p.exists() else TARGET


def cmd_measure(a):
    p = Path(a.scene).expanduser().resolve()
    s = None
    if p.suffix.lower() not in (".mp4", ".mov", ".m4v"):
        s = Scene(a.scene)
        made = [q for q in (s.out / f"{s.stem}_preview.mp4", s.out / f"{s.stem}.mp4") if q.exists()]
        newest = max(f.stat().st_mtime for f in [s.src, s.binary])
        made = [q for q in made if q.stat().st_mtime >= newest]
        if not made:
            stop(f"There is no up-to-date film to measure. First: short.py preview \"{s.src}\"")
        p = max(made, key=lambda q: q.stat().st_mtime)
    elif not p.exists():
        stop(f"There is no film {p}")
    T = reference_numbers(s.src.parent if s else p.parent)
    bad = 0
    print(f"\n{p.name}, against {T['films']} films of the style")
    print("\nMotion, every half second (the first 3 s hold the audience: they need twice as much)")
    row, cuts = motion(p), s.shots() if s else []
    for k, x in enumerate(row):
        t = k * 7 / 15
        need = T["motion_mid"] if t < 3 else T["motion_low"]
        bad += x < need
        where = next((c[0] for c in cuts if c[1] <= t < c[2]), "")
        print(f"  {t:5.1f} s  {'#' * min(40, round(x * 1.5)):<40} {x:5.1f}" + (f"  too calm, wants {need:.1f}" if x < need else "") + (f"   [{where}]" if where else ""))
    print("\nColour")
    c = colours(p)
    def line(name, value, ok, wants, help_):
        nonlocal bad
        bad += not ok
        print(f"  {'ok ' if ok else 'LOOK'} {name:<16} {value:5.1f}   wants {wants}" + ("" if ok else f"   -> {help_}"))
    line("darkest parts", c["dark"], T["dark"][0] <= c["dark"] <= T["dark"][1], f"{T['dark'][0]} to {T['dark'][1]}", "look.lift lower, less haze, something dark in front" if c["dark"] > T["dark"][1] else "look.lift higher, stronger amb")
    line("middle", c["middle"], c["middle"] >= T["middle"], f"{T['middle']} or more", "more light: look.expo, a stronger sun")
    line("brightest parts", c["bright"], c["bright"] >= T["bright"], f"{T['bright']} or more", "white faces, clouds, foam or lamps larger in the picture")
    line("colour", c["colour"], c["colour"] >= T["colour"], f"{T['colour']} or more", "look.sat, stronger paint")
    line("glowing spots %", c["glow"], T["glow"][0] <= c["glow"] <= max(T["glow"][1], 12), f"{T['glow'][0]} to {T['glow'][1]}", "shine on metal, a lamp, a glint" if c["glow"] < T["glow"][0] else "less white")
    print(f"       warmth           {c['warm']:5.1f}   (below 0 = blue; warm rooms about +16)")
    if c["purple"] > 15:
        print(f"  LOOK purple           {c['purple']:5.0f} % of the picture is purple. Meant that way? If not: orange lamps and a blue fill add up to purple. Lamps toward yellow (#ffcf7a), fill toward cyan (#6aa0a8), or roomLight()")
    if s:
        print("\nCamera, read from the scene")
        bad += not camera_report(s)
    print(f"\n{bad} to look at. The numbers only point at places: open the pictures there and judge with your eyes.\nMore motion comes from acting and from things that happen, not from a shaking camera.\n" if bad else "\nAll numbers fit. Now judge the pictures with your eyes: reference/gate.md\n")


def cmd_learn(a):
    folder = Path(a.folder).expanduser().resolve()
    films = sorted(p for p in folder.glob("*") if p.suffix.lower() in (".mp4", ".mov", ".m4v", ".webm"))
    if not films:
        stop(f"There are no films in {folder}")
    with concurrent.futures.ThreadPoolExecutor(4) as pool:
        moves, cols = list(pool.map(motion, films)), list(pool.map(colours, films))
    x = sorted(v for m in moves for v in m[:17])  # the first 8 seconds of each
    mid = lambda key: sorted(c[key] for c in cols)[len(cols) // 2]
    dark, glow = mid("dark"), mid("glow")
    T = {"films": len(films), "motion_low": round(x[len(x) // 10], 2), "motion_mid": round(x[len(x) // 2], 2), "dark": [round(max(0, dark - 8)), round(dark + 8)], "middle": round(mid("middle") - 6), "bright": round(mid("bright") - 4), "colour": round(mid("colour") - 8), "glow": [round(glow * 0.4, 1), round(glow * 2.5 + 1, 1)]}
    target = Path(a.to).expanduser().resolve() / "reference_numbers.json"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text(json.dumps(T, indent=1), encoding="utf-8")
    print(f"{len(films)} films measured: {json.dumps(T)}\n{target}\nEvery film in that folder is now measured against them.")


def cmd_compare(a):
    """Two pictures side by side at the same size. A picture, or film.mp4@3.2 for a second of a film."""
    out = Path(a.to).expanduser().resolve() if a.to else Path.cwd() / "compare.jpg"
    cmd = []
    for x in (a.ours, a.theirs):
        file, _, sec = x.rpartition("@") if re.search(r"@[\d.]+$", x) else (x, "", "")
        if not Path(file).expanduser().exists():
            stop(f"There is no file {file}")
        cmd += (["-ss", sec] if sec else []) + ["-i", Path(file).expanduser()]
    fit = "scale=540:960:force_original_aspect_ratio=decrease,pad=540:960:(ow-iw)/2:(oh-ih)/2,setsar=1"
    r = run(["ffmpeg", "-v", "error", "-y", *cmd, "-filter_complex", f"[0:v]{fit}[a];[1:v]{fit}[b];[a][b]hstack", "-frames:v", "1", "-update", "1", "-q:v", "3", out], capture_output=True, text=True)
    if r.returncode:
        stop("The pictures could not be put side by side:\n" + r.stderr[:800])
    print(f"Ours on the left, theirs on the right: {out}")


def make_film(a, half):
    s = Scene(a.scene)
    voice, size = Path(a.voice).expanduser().resolve() if a.voice else None, getattr(a, "size", None)
    sound = s.src.with_name(s.stem + "_sound.txt")
    if voice and not voice.exists():
        stop(f"There is no sound file {voice}")
    if not voice and not getattr(a, "no_voice", False) and s.src.with_name(s.stem + "_words.txt").exists():
        stop(f"Not rendered. {s.stem} has a narrator ({s.stem}_words.txt) but no --voice was given: the film would come out without him. Add --voice <recording>, or --no-voice if that is meant.")
    if voice:
        write_mouth(s.src, voice)
        if odd := slipped(s.src):
            print(f"Look at the word times ({len(odd)} odd places), the first:\n  " + "\n  ".join(odd[:4]))
    shots = s.shots()
    if not half:
        check_bodies(s)
        check_plain(s, size)
    target = s.out / (s.stem + ("_preview" if half else "") + ".mp4")
    target.parent.mkdir(parents=True, exist_ok=True)
    # What this run really renders, for a progress page: only these shots count, pictures from an earlier run do not.
    only, place = getattr(a, "only", None), s.out / ("shots_preview" if half else "shots")
    if only:
        only = [w.strip() for w in only.split(",") if w.strip()]
        if wrong := [w for w in only if w not in [q[0] for q in shots]]:
            stop(f"{s.stem} has no shot called {', '.join(wrong)}. It has: {', '.join(q[0] for q in shots)}")
    def keeps(q):
        old, key = list(place.glob(f"[0-9][0-9]_{q[0]}.mp4")), place / ".keys" / f"{q[0]}.txt"
        return bool(old) and (q[0] not in only if only else key.exists() and key.read_text().split() == [fingerprint(s, q, half, size)])
    kept = {q[0] for q in shots if keeps(q)}
    (s.out / "progress.json").write_text(json.dumps({"since": time.time(), "half": half, "film": target.name, "shots": [[f"{k + 1:02d}_{q[0]}.mp4", q[0], q[2] - q[1]] for k, q in enumerate(shots) if q[0] not in kept]}), encoding="utf-8")
    def one_shot(k, q):
        if only and q[0] in kept:
            return next(place.glob(f"[0-9][0-9]_{q[0]}.mp4"))
        return render_shot(s, k + 1, q, half, again=bool(only), size=size)
    print(f"{s.stem}: {'half size 540 x 960' if half else 'full size ' + (size or '1080 x 1920')}, 30 frames a second")
    with scratch() as tmp:
        silent = os.path.join(tmp, "film.mp4")
        folder = s.out / ("shots_preview" if half else "shots")
        with concurrent.futures.ThreadPoolExecutor(2 if (os.cpu_count() or 1) >= 8 else 1) as pool:  # two shots at once: about 40 % less waiting
            files = list(pool.map(lambda kq: one_shot(*kq), enumerate(shots)))
        for p in folder.glob("[0-9][0-9]_*.mp4"):  # shots that are no longer in the film
            if p not in files:
                p.unlink()
        with open(os.path.join(tmp, "list.txt"), "w") as f:
            for k, p in enumerate(files):
                shutil.copyfile(p, os.path.join(tmp, f"{k:03d}.mp4"))
                f.write(f"file '{k:03d}.mp4'\n")
        r = run(["ffmpeg", "-v", "error", "-y", "-f", "concat", "-safe", "0", "-i", os.path.join(tmp, "list.txt"), "-c", "copy", "-movflags", "+faststart", silent], capture_output=True, text=True)
        if r.returncode:
            stop("The shots could not be joined:\n" + r.stderr[:1500])
        if voice or sound.exists():
            joined = os.path.join(tmp, "sound.mp4")
            mix_sound(silent, voice, read_sounds(sound, shots, s) if sound.exists() else [], joined)
            film, said = duration(silent), duration(voice) if voice else 0
            silent = joined
            if voice:
                print(f"Voice {said:.2f} s, film {film:.2f} s." + (f" The last {said - film:.2f} s of the voice are cut off: make a shot longer." if said > film + 0.05 else ""))
        shutil.move(silent, target)
    print(f"{duration(target):.2f} s, {target.stat().st_size / 1e6:.1f} MB\n{target}")


# ---------------------------------------------------------------- what goes through what
def touching(s, every):
    rows, shots = [], s.shots()
    n = max(1, min(4, (os.cpu_count() or 2) // 2, len(shots)))  # whole shots, a few at a time: four times as quick
    parts = [shots[len(shots) * k // n:len(shots) * (k + 1) // n] for k in range(n)]
    with concurrent.futures.ThreadPoolExecutor(n + 1) as pool:
        kept = pool.submit(s.call, ["kept", s.name], True)  # things taken away that stand there again in a later shot
        text = "\n".join(pool.map(lambda q: s.call(["touch", s.name, "--every", str(every), "--from", f"{q[0][1]:.4f}", "--to", f"{q[-1][2]:.4f}"], quiet=True), parts)) + "\n" + kept.result()
    for l in text.splitlines():
        q = l.split()
        if len(q) == 15:
            rows.append({"shot": q[0], "kind": q[1], "who": q[2], "what": q[3], "from": float(q[4]), "to": float(q[5]), "at": float(q[6]), "size": float(q[7]), "place": q[8:11], "x": float(q[11]), "y": float(q[12]), "seen": q[13] == "1", "always": q[14] == "1"})
    return sorted(rows, key=lambda r: -r["size"])


def held_sheet(s, held):
    """One close picture of every thing in a hand, in every shot: the only way to see a wrong grip on a thing whose handle nobody marked."""
    one = {}
    for r in held:
        one.setdefault((r["shot"], r["who"], r["what"]), r)
    l = sorted(one.values(), key=lambda r: r["at"])
    made = take_stills(s, [f"{r['at']:.3f}" for r in l], [f"held {k + 1}" for k in range(len(l))], False, s.out / "held")
    from PIL import Image
    cut = []
    for m, r in zip(made, l):
        im = Image.open(m).convert("RGB"); w, h = im.size; side = int(w * 0.62)
        x, y = int(w * r["x"] / 100 - side / 2), int(h * r["y"] / 100 - side / 2)
        x, y = max(0, min(w - side, x)), max(0, min(h - side, int(y - side * 0.38)))
        p = Path(m).with_name(Path(m).stem + "_close.png"); c = im.crop((x, y, x + side, min(h, y + side * 16 // 9))); q = Image.new("RGB", (side, side * 16 // 9)); q.paste(c, (0, 0)); q.save(p); cut.append(p)
    target = s.out / "touch" / "sheet_held.jpg"; target.parent.mkdir(parents=True, exist_ok=True)
    sheet_of(cut, [f"{r['shot']} {r['at']:.1f}" for r in l], 7, 280, target)
    print(f"\nEVERY THING IN A HAND, {len(l)} pictures: {target}\nLook at each one: is it held where a person would hold it (handle, stem, strap, edge), and is the hand in front of that part?")


BODY = 0.35  # metres of a visible figure that something solid cuts through: more than this is a person inside a thing


def body_gate(s, rows):
    """Remembers who stands or sits inside something, for the final render. Things looked at and found harmless are listed in <scene>_touch_ok.txt, one "shot who" a line."""
    bad = {}
    for r in rows:
        if r["kind"] == "person" and r["seen"] and r["size"] > BODY:
            k = f"{r['shot']} {r['who']}"
            bad[k] = max(bad.get(k, 0), r["size"])
        if r["kind"] == "carry" and r["seen"] and r["size"] > BODY:
            k = f"{r['shot']} {r['who']} holds"
            bad[k] = max(bad.get(k, 0), r["size"])
        if r["kind"] == "back":
            bad[f"{r['shot']} back {r['what'].split('<')[1]}"] = r["size"]
    (s.out / "touch").mkdir(parents=True, exist_ok=True)
    (s.out / "touch" / "bodies.json").write_text(json.dumps({"key": body_key(s), "bad": bad}), encoding="utf-8")


def body_key(s):
    words = s.src.with_name(s.stem + "_words.txt")
    return hashlib.sha1(s.binary.read_bytes() + (words.read_bytes() if words.exists() else b"")).hexdigest()


def check_bodies(s):
    """The final render does not start while somebody is inside a table, a floor or a wall."""
    f, ok = s.out / "touch" / "bodies.json", s.src.with_name(s.stem + "_touch_ok.txt")
    known = json.loads(f.read_text(encoding="utf-8")) if f.exists() else {}
    if known.get("key") != body_key(s):
        print("Looking whether anybody or anything in a hand goes through something, and whether a thing taken away is back (once for every change of the scene) ...")
        body_gate(s, touching(s, 0.25))
        known = json.loads(f.read_text(encoding="utf-8"))
    fine = {" ".join(l.split("#")[0].split()) for l in ok.read_text(encoding="utf-8").splitlines()} if ok.exists() else set()
    order = {q[0]: k for k, q in enumerate(s.shots())}  # "shot back other": put back in its place, fine from that shot on
    since = {}
    for l in fine:
        q = l.split()
        if len(q) == 3 and q[1] == "back" and q[0] in order:
            since[q[2]] = min(since.get(q[2], 10 ** 9), order[q[0]])
    again = lambda k: len(k.split()) == 3 and k.split()[1] == "back"
    left = [(k, v) for k, v in sorted(known["bad"].items(), key=lambda q: -q[1]) if k not in fine and not (again(k) and order.get(k.split()[0], -1) >= since.get(k.split()[2], 10 ** 9))]
    if left:
        told = lambda k, v: f"  {k}: the thing taken away in the shot {k.split()[2]} stands in its old place again" if again(k) else f"  {k}: the thing in the hand is cut by something solid, {v * 100:.0f} cm wide" if k.endswith(" holds") else f"  {k}: {v * 100:.0f} cm of the body inside something"
        stop("Not rendered.\n" + "\n".join(told(k, v) for k, v in left) + f"\nRun touch, look at sheet_touch.jpg and move the person or the thing. Sitting is no excuse: the engine keeps a seated body behind the edge of the table.\nOnly what you have LOOKED at and what nobody can see goes into {ok.name}, one line each, the words before the colon: shot who   # why. For a thing that was really put back, name the first shot where it stands there again; the later ones follow.")


DEAD, ONE_COLOUR, NO_TEXTURE = 0.03, 0.5, 5.0  # a plain set, in its lower two thirds: this much without any grain, line or pattern AND this much in one single colour. Or: this many percent of the picture is ONE untextured surface


def plainness(picture):
    """How empty a set looks: of the lower two thirds, the share of 18 x 18 pixel fields with nothing in them (picture 540 wide), and the share that is one colour. Measured on a rejected farm (red barn, bare lawn) against approved village sets: either number alone also hits a softened background or a clear sky, both together only the bare set."""
    r = run(["ffmpeg", "-v", "error", "-i", picture, "-filter_complex", "[0:v]split[a][b];[a]scale=540:-2:flags=area,format=gray[g];[b]scale=64:-2:flags=area,format=rgb24[c]", "-map", "[g]", "-frames:v", "1", "-f", "rawvideo", "pipe:1", "-map", "[c]", "-frames:v", "1", "-f", "rawvideo", "pipe:2"], capture_output=True)
    g, c = r.stdout, r.stderr
    if r.returncode or not g or not c:
        stop(f"FFmpeg could not read {picture}")
    W, H, empty, fields = 540, len(g) // 540, 0, 0
    for top in range(H // 54 * 18, H // 18 * 18, 18):  # the sky may be clear
        rows = [g[y * W:(y + 1) * W] for y in range(max(0, top - 1), min(H, top + 19))]
        for left in range(0, W, 18):
            a, b, much, n = max(1, left), min(W - 1, left + 18), 0, 0
            for k in range(1, len(rows) - 1):
                u, m, d = rows[k - 1], rows[k], rows[k + 1]
                much += sum(abs(4 * m[x] - m[x - 1] - m[x + 1] - u[x] - d[x]) for x in range(a, b)); n += b - a
            empty += much < n; fields += 1
    lin = [v / 255 / 12.92 if v <= 10 else ((v / 255 + 0.055) / 1.055) ** 2.4 for v in range(256)]
    f = lambda v: v ** (1 / 3) if v > 0.008856 else 7.787 * v + 16 / 116
    lab = []
    for k in range(len(c) // 192 // 3 * 192, len(c) - 2, 3):
        q, w, e = lin[c[k]], lin[c[k + 1]], lin[c[k + 2]]
        x, y, z = f((0.4124 * q + 0.3576 * w + 0.1805 * e) / 0.95047), f(0.2126 * q + 0.7152 * w + 0.0722 * e), f((0.0193 * q + 0.1192 * w + 0.9505 * e) / 1.08883)
        lab.append((116 * y - 16, 500 * (x - y), 200 * (y - z)))
    most = max(sum((l - L) ** 2 + (a - A) ** 2 + (b - B) ** 2 < 36 for l, a, b in lab) for L, A, B in lab[::11])
    return empty / fields, most / len(lab)


def plain_look(s, size=None):
    """Two pictures of every shot, measured, and one sheet of all of them to look at."""
    shots, times, names = s.shots(), [], []
    for q in shots:
        for part in (0.25, 0.75):
            times.append(f"{q[0]}:{(q[2] - q[1]) * part:g}"); names.append(q[0])
    w, h = (int(v) for v in size.split("x")) if size else (1080, 1920)
    folder = s.out / "plain"
    made = take_stills(s, times, [f"{n}_{k % 2}" for k, n in enumerate(names)], False, folder, f"{w // 4 * 2}x{h // 4 * 2}" if size else None)
    with concurrent.futures.ThreadPoolExecutor(min(6, os.cpu_count() or 1)) as pool:
        found = list(pool.map(plainness, made))
    each = {q[0]: [sum(v) / 2 for v in zip(*found[2 * k:2 * k + 2])] for k, q in enumerate(shots)}
    raw, naked, k = s.call(["bare", s.name, ",".join(times)] + (["--size", size] if size else [])), {}, -1
    for l in raw.splitlines():  # surfaces that are nothing but a colour: "#a51c1c 21.0 30 40 9.8"
        if l.startswith("at "):
            k += 1
        elif float(l.split()[1]) >= NO_TEXTURE:
            c, share, x, y, far = l.split()
            old = naked.setdefault(names[k], {}).get(c)
            naked[names[k]][c] = max(old or [0], [float(share), float(x), float(y), float(far)])
    width = 230 if h > w else 420
    height = round(width * h / w / 2) * 2
    with scratch() as tmp:
        for k, m in enumerate(made):
            shutil.copyfile(m, os.path.join(tmp, f"{k:04d}.png"))
        frames = raw_frames(["-framerate", FPS, "-i", os.path.join(tmp, "%04d.png")], width, height)
    write_sheet(frames, names, width, height, 8 if h > w else 4, folder / "sheet_plain.jpg")
    for m in made:
        m.unlink(missing_ok=True)
    (folder / "plain.json").write_text(json.dumps({"key": body_key(s) + (size or ""), "each": each, "naked": naked}), encoding="utf-8")
    return {"each": each, "naked": naked}


def check_plain(s, size=None, gate=True):
    """The final render does not start on a bare set."""
    f, ok = s.out / "plain" / "plain.json", s.src.with_name(s.stem + "_plain_ok.txt")
    known = json.loads(f.read_text(encoding="utf-8")) if f.exists() else {}
    if known.get("key") != body_key(s) + (size or "") or not gate:
        print("Looking whether a set is bare (once for every change of the scene) ...")
        known = plain_look(s, size)
    fine = {l.split("#")[0].strip() for l in ok.read_text(encoding="utf-8").splitlines()} if ok.exists() else set()
    bare = [(n, v) for n, v in known["each"].items() if v[0] >= DEAD and v[1] >= ONE_COLOUR and n not in fine and "all" not in fine]
    naked = [(n, c, v) for n, q in known.get("naked", {}).items() if n not in fine and "all" not in fine for c, v in q.items() if f"{n} {c}" not in fine]
    told = "\n".join(f"  {n}: the surface {c} has no texture and fills {v[0]:.0f} % of the picture ({v[1]:.0f} % from the left, {v[2]:.0f} % from the top, {v[3]:.0f} m away)" for n, c, v in naked)
    if not gate:
        for n, v in known["each"].items():
            print(f"  {n:<14} empty {v[0] * 100:3.0f} %   one colour {v[1] * 100:3.0f} %" + ("   BARE" if (n, v) in bare else "   look" if v[0] >= DEAD and v[1] >= ONE_COLOUR / 2 else ""))
        print(("\nNO TEXTURE\n" + told + "\nGive it the material it is made of: oldBoards, oldBricks (kit/yard.h), stuff(...), or a pattern.") if naked else "\nEvery big surface has a texture.")
        print(f"\nLook at {s.out / 'plain' / 'sheet_plain.jpg'}: the numbers only find the worst. Every place needs things in front, in the middle and behind, and a ground with stones, grass, tracks or tiles.\n")
    elif bare or naked:
        stop("Not rendered: bare sets.\n" + told + ("\n" if naked and bare else "") + "\n".join(f"  {n}: {v[1] * 100:.0f} % of the ground and what stands on it is one flat colour" for n, v in bare) + f"\nLook at {s.out / 'plain' / 'sheet_plain.jpg'}. Every surface shows what it is made of: oldBoards and oldBricks (kit/yard.h), stuff(...), Pat::Wood, Planks, Brick, Cloth, Dirt, Grass, never a bare colour. Give the ground things lying on it (liveGround), put something close to the lens and something lived-in behind, or use a set that was made before.\nOnly what is MEANT to be empty (a film laid over another picture, a black pause) goes into {ok.name}, one shot name a line and why: name   # why. For one surface: name #colour. The word all stands for the whole film.")


def cmd_plain(a):
    check_plain(Scene(a.scene), a.size, gate=False)


def cmd_touch(a):
    """People and moving things that go through something solid. Reads the scene itself, nothing is rendered but the worst moments."""
    s = Scene(a.scene)
    rows = touching(s, a.every)
    held = [r for r in rows if r["kind"] == "held" and r["seen"]]
    lost = [r for r in rows if r["kind"] in ("carry", "back") and r["seen"] and (r["kind"] == "back" or r["size"] > BODY)]
    every_row = rows
    rows = [r for r in rows if r["kind"] not in ("held", "carry", "back")]
    seen = [r for r in rows if r["seen"] or r["kind"] == "grip"]
    if held:
        held_sheet(s, held)
    body_gate(s, every_row)
    one = {}
    for r in lost:
        one.setdefault((r["kind"], r["shot"], r["who"], r["what"].split("<")[-1] if r["kind"] == "back" else ""), r)
    if one:
        l = list(one.values())
        print("\nTHINGS IN HANDS AND THINGS TAKEN AWAY")
        for r in l:
            print(f"  LOOK [{r['shot']}] {r['at']:.2f} s: " + (f"the {r['what'].split('<')[0]} that {r['who']} took away in the shot {r['what'].split('<')[1]} stands in its old place again. Build the set without it" if r["kind"] == "back" else f"what {r['who']} holds is cut by something solid, {r['size'] * 100:.0f} cm wide ({r['what']}). Lift it over, go round, or hold it higher"))
        target = s.out / "touch" / "sheet_things.jpg"
        sheet_of(take_stills(s, [f"{r['at']:.3f}" for r in l[:15]], [f"thing {k + 1}" for k in range(len(l[:15]))], False, s.out / "things"), [f"{r['shot']} {r['at']:.1f}" for r in l[:15]], 5, 300, target)
        print(f"  {target}")
    merged = {}
    for r in seen:  # one shelf is many parts: one line for each person and shot
        merged.setdefault((r["shot"], r["who"]), []).append(r)
    print(f"\n{s.stem}: looked every {a.every:g} s")
    for (shot, who), q in list(merged.items())[:a.most]:
        r, parts = q[0], ", ".join(dict.fromkeys(x["what"] for x in q[:5]))
        when = "all the time" if r["always"] else f"{min(x['from'] for x in q):.1f} to {max(x['to'] for x in q):.1f} s"
        what = f"cuts {r['size'] * 100:.0f} cm of the figure" if r["kind"] == "person" else f"{r['size'] * 100:.0f} cm deep"
        if any(x["kind"] == "arms" for x in q):
            print(f"  LOOK {who:<10} [{shot}] ARMS CROSSED, worst at {next(x['at'] for x in q if x['kind'] == 'arms'):.2f} s: give the thing to the hand on its own side of the picture, or move it to the other side of the body")
            q = [x for x in q if x["kind"] != "arms"]
        if any(x["kind"] == "grip" for x in q):
            g = next(x for x in q if x["kind"] == "grip")
            print(f"  LOOK {who:<10} [{shot}] WRONG GRIP: the nearest hand is {g['size'] * 100:.0f} cm from the handle of the {g['what']}, {g['from']:.1f} to {g['to']:.1f} s, worst at {g['at']:.2f} s: build the thing with its origin at the handle and move hand and thing with the same point")
            q = [x for x in q if x["kind"] != "grip"]
            if not q:
                continue
            r, parts = q[0], ", ".join(dict.fromkeys(x["what"] for x in q[:5]))
            what = f"cuts {r['size'] * 100:.0f} cm of the figure" if r["kind"] == "person" else f"{r['size'] * 100:.0f} cm deep"
        if any(x["kind"] == "face" for x in q):
            print(f"  LOOK {who:<10} [{shot}] HAND BEHIND HIS OWN HEAD, worst at {next(x['at'] for x in q if x['kind'] == 'face'):.2f} s: use touchL / touchR = \"mouth\" (nose, eyes, forehead, ...) instead of handL / handR / grip")
            q = [x for x in q if x["kind"] != "face"]
            if not q:
                continue
            r, parts = q[0], ", ".join(dict.fromkeys(x["what"] for x in q[:5]))
            what = f"cuts {r['size'] * 100:.0f} cm of the figure" if r["kind"] == "person" else f"{r['size'] * 100:.0f} cm deep"
        print(f"  LOOK {who:<10} [{shot}] {when}, worst at {r['at']:.2f} s: {what}. Things of the colour {parts}, at {' '.join(r['place'])}; in the picture {r['x']:.0f} % from the left, {r['y']:.0f} % from the top")
    if len(rows) > len(seen):
        print(f"  {len(rows) - len(seen)} more outside the picture: nobody sees them.")
    if not seen:
        print("  Nothing goes through anything in the picture.\n")
        return
    worst = [q[0] for q in list(merged.values())[:min(a.most, 12)]]
    made = take_stills(s, [f"{r['at']:.3f}" for r in worst], [f"touch {k + 1} {r['who']}" for k, r in enumerate(worst)], False, s.out / "touch")
    target = s.out / "touch" / "sheet_touch.jpg"
    sheet_of(made, [f"{r['who']} {r['at']:.2f}" for r in worst], 5, 300, target)
    print(f"\nThe worst moments: {target}\nLook at EACH of them. A hand on a thing or a back against a seat is meant to touch it; a body in a table, a floor or a wall never is, seated or not. Move the person or the thing, then run this again: film refuses to render while more than {BODY * 100:.0f} cm of a visible body is inside something.\n")


# ---------------------------------------------------------------- the shelf: made once, used in every film
def shelf_list():
    return [(p, read(p).splitlines()[0].lstrip("/ ").strip()) for p in sorted(SHELF.glob("*.h"))]


def cmd_shelf(a):
    """Lists the shelf, or puts a thing on it: a header with a line about it and `inline N name(...)`, everything with a default."""
    if a.what == "list":
        print(f"\nOn the shelf ({SHELF}):")
        for p, text in shelf_list():
            print(f'  {p.stem:<16} {text}\n  {"":<16} #include "shelf/{p.name}", then w->add({p.stem}());')
        look = SHELF / "look.cube"
        print(f"\nColours for every film: {'yes, ' + str(look) if look.exists() else 'none. SHORT grade makes them'}\n")
        return
    if not a.file:
        stop("Which file? short.py shelf add market_cart.h")
    src = Path(a.file).expanduser().resolve()
    if not src.exists():
        stop(f"There is no file {src}")
    name, text = src.stem, read(src)
    if not re.fullmatch(r"[a-z][a-z0-9_]*", name) or src.suffix != ".h":
        stop("Name the file like the function in it, small letters: market_cart.h holds inline N market_cart(...)")
    if not re.search(rf"inline\s+(rk::)?N\s+{name}\s*\(", text):
        stop(f"{src.name} needs the function  inline rk::N {name}(...)  that returns the thing standing at the origin, every argument with a default.")
    if not text.lstrip("\ufeff").startswith("//"):
        stop(f"The first line of {src.name} should be a comment that says what it is and how big: // Market cart with two wheels, 1.8 m long")
    target = SHELF / src.name
    if target.exists() and not a.again and src != target:
        stop(f"There is already a {name} on the shelf. --again replaces it, or choose another name.")
    if not writable(SHELF):
        stop(f"The shelf cannot be written to: {SHELF}")
    with scratch() as tmp:  # does it build, and what does it look like?
        scene = Path(tmp) / "shelf_test.cpp"
        shutil.copyfile(src, Path(tmp) / src.name)
        scene.write_text(f'''#include "kit.h"
#include "{src.name}"
using namespace rk;
static void sizes(Node* n, vec3& lo, vec3& hi) {{ if (n->geo) for (auto& v : n->geo->v) {{ vec3 p = n->world.point({{v.p[0], v.p[1], v.p[2]}}); for (int k = 0; k < 3; k++) {{ lo[k] = std::min(lo[k], p[k]); hi[k] = std::max(hi[k], p[k]); }} }} for (auto& k : n->kids) sizes(k.get(), lo, hi); }}
RK_SCENE(shelf_test) {{
  Film f; f.to = 4; auto w = f.world = std::make_shared<World>("cityDay"); w->sun({{0.45, 0.85, 0.75}}); N thing = {name}(); thing->updateWorld({{}}); vec3 lo{{1e9, 1e9, 1e9}}, hi{{-1e9, -1e9, -1e9}}; sizes(thing.get(), lo, hi);
  const vec3 m = (lo + hi) * 0.5; const double r = length(hi - lo) * 0.5; fprintf(stderr, "size %.2f x %.2f x %.2f m, foot at y = %.2f\\n", hi.x - lo.x, hi.y - lo.y, hi.z - lo.z, lo.y); N turn = group({{thing}}); w->add(turn); w->add(box({{r * 60, 0.1, r * 60}}, {{0, lo.y - 0.05, 0}}, surf("#c9c2b4")));
  w->tick([=](double t, World&) {{ turn->rot = euler(0, t * PI / 2 + 0.5, 0); turn->pos = m - euler(0, t * PI / 2 + 0.5, 0) * m; turn->pos.y = 0; }}); w->nearShadow = {{m, r * 4}}; w->camera = [=](double, Camera& c) {{ c.pos = m + vec3{{0, r * 0.55, r * 3.0}}; c.lookAt(m); c.fov = 60; c.near = r * 0.02; }}; return f;
}}
''', encoding="utf-8")
        s = Scene(scene)
        labels = ["front", "right", "back", "left"]
        made = take_stills(s, ["0", "1", "2", "3"], labels, False, Path(tmp) / "pictures")
        if src != target:
            shutil.copyfile(src, target)
        sheet_of(made, labels, 4, 300, SHELF / f"{name}.jpg")
    print(f'\n{name} is on the shelf.\nPicture: {SHELF / (name + ".jpg")}\nIn a scene: #include "shelf/{name}.h", then w->add({name}());\n')


# ---------------------------------------------------------------- the colours the person likes: learned from one picture they changed
def cmd_grade(a):
    where = (Path(a.to).expanduser().resolve() if a.to else SHELF) / "look.cube"
    if a.off:
        if where.exists():
            where.replace(where.with_suffix(".off"))
            print(f"Switched off. The file is kept as {where.with_suffix('.off').name}; rename it to look.cube to have it back.")
        else:
            print("There are no colours to switch off there.")
        return
    if not a.before or not a.after:
        stop("Two pictures are needed: the still as it came out, and the same still after the person changed its colours.\nshort.py grade before.png after.png")
    before, after = (Path(x).expanduser().resolve() for x in (a.before, a.after))
    for p in (before, after):
        if not p.exists():
            stop(f"There is no file {p}")
    size = [tuple(map(int, run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height", "-of", "csv=p=0:s=x", p], capture_output=True, text=True).stdout.strip().split("x")[:2])) for p in (before, after)]
    if abs(size[0][0] / size[0][1] - size[1][0] / size[1][1]) > 0.01:
        stop(f"The two pictures are cut differently ({size[0][0]} x {size[0][1]} and {size[1][0]} x {size[1][1]}). Only the colours may differ.")
    A, B = (raw_frames(["-i", p], 72, 128)[0] for p in (before, after))
    basis = lambda r, g, b: (1, r, g, b, r * r, g * g, b * b, r * g, r * b, g * b, r * r * r, g * g * g, b * b * b)
    data = [([v / 255 for v in A[k:k + 3]], [v / 255 for v in B[k:k + 3]], 1.0) for k in range(0, len(A), 3)]

    def fit(rows):
        n = 13
        M, V = [[0.0] * n for _ in range(n)], [[0.0] * 3 for _ in range(n)]
        for x, y, weight in rows:
            f = basis(*x)
            for i in range(n):
                fw = f[i] * weight
                for j in range(i, n):
                    M[i][j] += fw * f[j]
                for c in range(3):
                    V[i][c] += fw * (y[c] - x[c])  # the change, not the colour: where nothing is known nothing changes
        for i in range(n):
            for j in range(i):
                M[i][j] = M[j][i]
            M[i][i] += 1e-3 * len(rows) / 100
        for i in range(n):  # Gauss
            p = max(range(i, n), key=lambda r: abs(M[r][i]))
            M[i], M[p], V[i], V[p] = M[p], M[i], V[p], V[i]
            for r in range(n):
                if r != i:
                    k = M[r][i] / M[i][i]
                    if k:
                        M[r] = [u - k * v for u, v in zip(M[r], M[i])]
                        V[r] = [u - k * v for u, v in zip(V[r], V[i])]
        W = [[V[i][c] / M[i][i] for c in range(3)] for i in range(n)]
        return lambda x: [min(1.0, max(0.0, x[c] + sum(f * W[i][c] for i, f in enumerate(basis(*x))))) for c in range(3)]

    miss = lambda g, rows: sum(abs(u - v) for x, y, _ in rows for u, v in zip(g(x), y)) / 3 / len(rows)
    grid = [([r / 4, g / 4, b / 4],) for r in range(5) for g in range(5) for b in range(5)]
    first = fit(data)
    # colours that the picture does not hold follow its nearest ones instead of running away
    far = []
    for (x,) in grid:
        near = sorted(data[::7], key=lambda q: sum((u - v) ** 2 for u, v in zip(q[0], x)))[:12]
        change = [sum(q[1][c] - q[0][c] for q in near) / len(near) for c in range(3)]
        far.append((x, [min(1, max(0, x[c] + change[c])) for c in range(3)], len(data) / 125 * 0.05))
    g = fit(data + far)
    was, left = miss(lambda x: x, data), miss(g, data)
    if left > 0.05:
        stop(f"The two pictures differ in more than their colours (after the best match {left * 100:.0f} % is still different). Use the same still, without cropping, text or painting.")
    if not writable(where.parent):
        stop(f"Nothing can be written to {where.parent}")
    n = 17
    where.write_text(f"TITLE \"{after.stem}\"\nLUT_3D_SIZE {n}\n" + "".join("%.5f %.5f %.5f\n" % tuple(g([r / (n - 1), q / (n - 1), b / (n - 1)])) for b in range(n) for q in range(n) for r in range(n)), encoding="utf-8")
    print(f"\nLearned: the change was {was * 100:.1f} %, {left * 100:.1f} % of it could not be copied.\n{where}\n{'Every picture and film in that folder' if a.to else 'Every picture and film from now on'} comes out in these colours. Render one still and put it next to theirs: SHORT compare. Back to the old colours: SHORT grade --off{' --to ' + str(where.parent) if a.to else ''}\n")


# ---------------------------------------------------------------- a second pair of eyes
def cmd_review(a):
    """Everything somebody needs who judges the film without knowing how it was made. No reasons, no excuses."""
    s = Scene(a.scene)
    shots, folder = s.shots(), s.out / "review"
    folder.mkdir(parents=True, exist_ok=True)
    for old in folder.glob("*.jpg"):
        old.unlink()
    start = [f"{shots[0][1] + k * 0.25:.3f}" for k in range(16) if shots[0][1] + k * 0.25 < shots[-1][2]]
    length = shots[-1][2] - shots[0][1]
    whole = [f"{shots[0][1] + (k + 0.5) * length / 24:.3f}" for k in range(24)]
    middle = [f"{(q[1] + q[2]) / 2:.3f}" for q in shots]
    with scratch() as tmp:
        for name, times, cols, width in (("1_first_seconds", start, 8, 230), ("2_whole_film", whole, 8, 230)):
            sheet_of(take_stills(s, times, [f"{float(t):.2f}" for t in times], False, Path(tmp) / name), [f"{float(t):.2f}" for t in times], cols, width, folder / f"{name}.jpg")
        for q, p in zip(shots, take_stills(s, middle, [q[0] for q in shots], True, Path(tmp) / "shots")):
            run(["ffmpeg", "-v", "error", "-y", "-i", p, "-q:v", "3", folder / f"3_{q[0]}.jpg"], check=True)
    notes = s.src.with_name("notes.md")
    (folder / "reviewer.md").write_text(read(TEMPLATES / "reviewer.md").replace("{FILM}", s.stem).replace("{NOTES}", read(notes).strip() if notes.exists() else "(none yet)"), encoding="utf-8")
    print(f"\n{folder}\nGive this folder, and nothing else, to somebody who did not build the film: another Claude (its task is reviewer.md) or a person. Do not explain anything: what has to be explained does not work.\n")


# ---------------------------------------------------------------- Blender, for what the engine cannot do
def find_blender():
    places = [os.environ.get("BLENDER"), shutil.which("blender"), "/Applications/Blender.app/Contents/MacOS/Blender"]
    if WINDOWS:
        for base in (os.environ.get("ProgramFiles", ""), os.environ.get("LOCALAPPDATA", "")):
            places += sorted((str(p) for p in Path(base).glob("Blender Foundation/Blender */blender.exe")), reverse=True) if base else []
    return next((p for p in places if p and Path(p).exists()), None)


def in_blender(script, args):
    program = find_blender() or stop("Blender is not on this computer. It is free: https://www.blender.org/download/ (or set BLENDER to the full path of the program). Everything else works without it.")
    r = run([program, "-b", "--factory-startup", "-P", HERE_BLENDER / script, "--", *map(str, args)], capture_output=True, text=True, encoding="utf-8", errors="replace")
    done = [l for l in r.stdout.splitlines() if l.startswith("RESULT")]
    if not done:
        stop("Blender stopped:\n" + "\n".join((r.stdout + r.stderr).splitlines()[-15:]))
    print(done[-1][7:])


def cmd_blender(a):
    s = Scene(a.scene)
    label, t = film_time(s, a.time, s.shots())
    folder = s.out / "blender"
    data = folder / "data"
    data.mkdir(parents=True, exist_ok=True)
    s.call(["export", s.name, t, data])
    out = folder / f"{label.replace(':', '_').replace(' ', '_')}.png"
    in_blender("render.py", [data, out, "--res", "1080x1920" if a.full else "540x960", *a.more])


def cmd_simulate(a):
    in_blender("simulate.py", [a.kind, Path(a.out).expanduser().resolve(), "--seconds", a.seconds, "--detail", a.detail, "--size", a.size, *(["--blend", Path(a.blend).expanduser().resolve(), "--object", a.object] if a.blend else [])])


def main():
    p = argparse.ArgumentParser(prog="short.py", description="Make a vertical animated Short from a scene written in C++.", epilog="A time is a second of the film (1.5) or a second inside a shot (walk:0.4).")
    sub = p.add_subparsers(dest="cmd", metavar="command")

    def add(name, fn, text):
        q = sub.add_parser(name, help=text, description=text)
        q.set_defaults(fn=fn)
        return q

    add("check", cmd_check, "look whether everything a film needs is on this computer")
    add("templates", cmd_templates, "list the templates")
    q = add("new", cmd_new, "start a film from a template"); q.add_argument("template"); q.add_argument("name"); q.add_argument("--to", help="folder for the film (default: a new folder with the film's name, here)")
    q = add("build", cmd_build, "only compile a scene"); q.add_argument("scene")
    q = add("shots", cmd_shots, "list the shots with their place in the film"); q.add_argument("scene")
    q = add("stills", cmd_stills, "render single pictures"); q.add_argument("scene"); q.add_argument("times", help="0,0.5,walk:1.2"); q.add_argument("--full", action="store_true", help="1080 x 1920 instead of half size"); q.add_argument("--size", help="any size, for a thumbnail or a banner: 2560x1440"); q.add_argument("--cols", type=int, default=5); q.add_argument("--width", type=int, default=360)
    q = add("sheet", cmd_sheet, "contact sheet of a scene, one shot or a finished mp4"); q.add_argument("scene"); q.add_argument("--shot"); q.add_argument("--every", type=float, help="seconds between two pictures"); q.add_argument("--cols", type=int, default=8); q.add_argument("--width", type=int, default=230)
    q = add("shot", cmd_shot, "render one shot as an mp4"); q.add_argument("scene"); q.add_argument("name"); q.add_argument("--half", action="store_true")
    q = add("preview", lambda a: make_film(a, True), "render the whole film at half size"); q.add_argument("scene"); q.add_argument("--no-voice", action="store_true", help="render without the narrator on purpose"); q.add_argument("--voice", help="sound file to lay under the film")
    q = add("film", lambda a: make_film(a, False), "render the whole film at full size, one file per shot plus the joined film"); q.add_argument("scene"); q.add_argument("--no-voice", action="store_true", help="render without the narrator on purpose"); q.add_argument("--size", help="another picture size, such as 1920x1080 for a lying video"); q.add_argument("--voice", help="sound file to lay under the film"); q.add_argument("--only", help="render just these shots again, such as hook,roof, and keep all others")
    q = add("mouth", cmd_mouth, "write where the voice really sounds, so that mouths stop with it"); q.add_argument("scene"); q.add_argument("--voice", required=True, help="the recording")
    q = add("words", cmd_words, "write the word times that gags and captions hang on"); q.add_argument("scene"); q.add_argument("--text", required=True, help="text file or the text itself"); q.add_argument("--voice", help="the recording"); q.add_argument("--speed", type=float, default=2.6, help="words a second without a recording"); q.add_argument("--again", action="store_true")
    q = add("measure", cmd_measure, "motion, colour and camera of a film against the style"); q.add_argument("scene")
    q = add("sound", cmd_sound, "the sound list against the style, and how loud the film is"); q.add_argument("scene")
    q = add("tighten", cmd_tighten, "cut the pauses out of a recording"); q.add_argument("voice"); q.add_argument("--gap", type=float, default=0.1, help="longest pause that stays, seconds"); q.add_argument("--to")
    q = add("learn", cmd_learn, "measure reference films and use their numbers from now on"); q.add_argument("folder"); q.add_argument("--to", required=True, help="folder of your film")
    q = add("blender", cmd_blender, "one picture of a film drawn by Blender: to compare, or for a still that may take a minute"); q.add_argument("scene"); q.add_argument("time", help="1.5 or walk:0.4"); q.add_argument("--full", action="store_true"); q.add_argument("more", nargs="*", help="after --: options of scripts/blender/render.py")
    q = add("simulate", cmd_simulate, "let Blender work out water, cloth or sea, for BakedShape"); q.add_argument("kind", choices=["pour", "splash", "flag", "cape", "sea", "object"]); q.add_argument("out", help="name.shape, next to the scene"); q.add_argument("--seconds", type=float, default=3); q.add_argument("--detail", type=int, default=64); q.add_argument("--size", type=float, default=2, help="metres"); q.add_argument("--blend", help="your own .blend file, for object"); q.add_argument("--object", default="")
    q = add("touch", cmd_touch, "find people and moving things that go through something"); q.add_argument("scene"); q.add_argument("--every", type=float, default=0.2, help="seconds between two looks"); q.add_argument("--most", type=int, default=15)
    q = add("plain", cmd_plain, "find bare sets: empty ground, one flat colour"); q.add_argument("scene"); q.add_argument("--size", help="1920x1080 for a lying video")
    q = add("shelf", cmd_shelf, "things kept for every film: list them, or add one"); q.add_argument("what", nargs="?", choices=["list", "add"], default="list"); q.add_argument("file", nargs="?"); q.add_argument("--again", action="store_true", help="replace the one that is there")
    q = add("grade", cmd_grade, "learn the person's colours from one still they changed, for every film from now on"); q.add_argument("before", nargs="?"); q.add_argument("after", nargs="?"); q.add_argument("--to", help="only for the films in this folder"); q.add_argument("--off", action="store_true")
    q = add("review", cmd_review, "pack pictures and questions for somebody who did not build the film"); q.add_argument("scene")
    q = add("compare", cmd_compare, "your picture next to a reference picture"); q.add_argument("ours", help="picture, or film.mp4@3.2"); q.add_argument("theirs"); q.add_argument("--to")
    a = p.parse_args()
    if WINDOWS:
        find_fresh_installs()
        for out in (sys.stdout, sys.stderr):
            out.reconfigure(encoding="utf-8", errors="replace")
    if not a.cmd:
        p.print_help()
        return
    if a.cmd not in ("check", "templates", "new") and not shutil.which("ffmpeg"):
        stop(f"FFmpeg is missing. Install: {install_hint('ffmpeg')}")
    a.fn(a)


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit("\nStopped.")
