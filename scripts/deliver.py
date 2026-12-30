"""The last look before a film is handed over. Refuses (exit 1) while something is wrong.
python deliver.py film.mp4 --voice voice.mp3 [--voice second.mp3 ...] [--cover picture.png] [--title "..."] [--no-voice]
Run it on the COPY the person will open. It checks what once went out wrong: the narrator missing although the loudness looked fine,
a second of bare wall because the camera stood inside a house, a cover with the grey half below (gives away a loss), a title too long."""
import argparse, re, subprocess, sys
from pathlib import Path
import numpy as np
R = 8000
def sound(f): return np.frombuffer(subprocess.run(["ffmpeg", "-nostdin", "-v", "error", "-i", f, "-vn", "-ac", "1", "-ar", str(R), "-f", "s16le", "-"], capture_output=True).stdout, np.int16).astype(float)
def narrator(film, voice, shift=0.0):
    """Share of the spoken seconds in which the recording is really heard in the film, and the middle likeness (1 = the same sound)."""
    a, b, r = sound(film)[int(shift * R):], sound(voice), []
    for i in range(len(b) // R):
        y = b[i * R:(i + 1) * R]; x = a[i * R:(i + 1) * R]
        if y.std() < 200: continue
        if len(x) < R or x.std() < 1: r.append(0.0); continue
        z = np.fft.irfft(np.fft.rfft(x - x.mean(), 2 * R) * np.conj(np.fft.rfft(y - y.mean(), 2 * R))); r.append(max(z[:400].max(), z[-400:].max()) / (x.std() * y.std() * R + 1e-9))
    r = np.array(r or [0.0]); return (r > 0.4).mean(), float(np.median(r))
def bare(film, w=27, h=48):
    raw = np.frombuffer(subprocess.run(["ffmpeg", "-v", "error", "-i", film, "-vf", f"fps=5,crop=iw:ih*0.6:0:0,scale={w}:{h},format=gray", "-f", "rawvideo", "-"], capture_output=True).stdout, np.uint8)
    return [round(i / 5, 1) for i, q in enumerate(raw[:len(raw) // (w * h) * w * h].reshape(-1, w * h)) if q.std() < 9]
def cover(picture):
    from PIL import Image
    im = Image.open(picture).convert("HSV"); s = np.asarray(im.resize((200, 356 if im.height > im.width else 112)))[:, :, 1] / 255.0; up = im.height > im.width
    a, b = (s[95:140], s[260:]) if up else (s[50:, :50], s[50:, 100:])
    return (a > 0.25).mean(), (b > 0.25).mean()
def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("film"); p.add_argument("--voice"); p.add_argument("--shift", type=float, default=0, help="second of the film at which the recording starts"); p.add_argument("--no-voice", action="store_true"); p.add_argument("--cover"); p.add_argument("--title"); a = p.parse_args()
    sys.stdout.reconfigure(encoding="utf-8", errors="replace"); bad = []
    def say(ok, text): print(("ok    " if ok else "WRONG ") + text); ok or bad.append(text)
    for f in filter(None, (a.film, a.voice, a.cover)):
        if not Path(f).is_file(): p.error(f"there is no file {f}")
    if a.voice: k, m = narrator(a.film, a.voice, a.shift); say(k > 0.85, f"narrator heard in {k:.0%} of the spoken seconds, likeness {m:.2f}")
    elif not a.no_voice: say(False, "no --voice given: whether the narrator is in the film is unknown (--no-voice if the film has none)")
    q = bare(a.film); say(not q, f"bare pictures at second {q[:12]}: look there, the camera may stand in a wall (a fade or a title card is fine)" if q else "no bare pictures")
    if a.cover: g, c = cover(a.cover); say(g < 0.15 and c > 0.3, f"cover: colour in the 'before' half {g:.0%}, in the 'after' half {c:.0%} (before = grey, above or left; after = colourful, below or right, also when the story ends badly)")
    if a.title: say(len(a.title) <= 100, f"title has {len(a.title)} signs, YouTube takes 100")
    print("\nREADY" if not bad else f"\nNOT READY: {len(bad)}"); sys.exit(bool(bad))
if __name__ == "__main__": main()
