"""Page that shows how far a render is, http://localhost:8765
python progress.py <scene.cpp> [--open] [--port 8765]      closing it does not stop the render.
Run `short.py shots <scene.cpp>` once first, so both do not build at the same time.
Optional <film>_labels.txt beside the scene: "shotname what the person reads", one per line."""
import json, re, subprocess, sys, time, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
here = Path(__file__).resolve().parent
if len(sys.argv) < 2 or sys.argv[1].startswith("-"): sys.exit(__doc__)
src = Path(sys.argv[1]).resolve(); name = src.stem; out = src.parent / "out" / name
if not src.is_file(): sys.exit(f"There is no scene {src}")
port = int(sys.argv[sys.argv.index("--port") + 1]) if "--port" in sys.argv else 8765
fonts = here.parent / "engine" / "assets" / "fonts"
notes = src.with_name(f"{name}_labels.txt")
LABEL = dict(l.split(None, 1) for l in notes.read_text(encoding="utf-8").splitlines() if len(l.split(None, 1)) == 2) if notes.exists() else {}
KEPT = {}

def shots():
    """Names and lengths of the shots, asked again only when the scene or its times changed."""
    stamp = tuple(p.stat().st_mtime for p in [src, *sorted(src.parent.glob(f"{name}_*.txt"))])
    if KEPT.get("stamp") != stamp:
        r = subprocess.run([sys.executable, "-B", str(here / "short.py"), "shots", str(src)], capture_output=True, text=True, encoding="utf-8", errors="replace")
        found = re.findall(r"^\s+(\w+)\s+[\d.]+ to\s+[\d.]+ s\s+([\d.]+) s long", r.stdout, re.M)
        if not found: raise RuntimeError((r.stdout + r.stderr)[-800:])
        KEPT.update(stamp=stamp, list=[(n, float(d)) for n, d in found])
    return KEPT["list"]

def status():
    list_, since = shots(), src.stat().st_mtime
    made = {}
    kind, film = "Draf", out / f"{name}_preview.mp4"
    for k, sub, f in (("Draf", "shots_preview", f"{name}_preview.mp4"), ("Video akhir", "shots", f"{name}.mp4")):
        got = {}
        for i, (s, _) in enumerate(list_):
            p = out / sub / f"{i + 1:02d}_{s}.mp4"
            if p.exists() and p.stat().st_mtime > since: got[i] = p.stat().st_mtime
        if got and max(got.values()) > max(made.values(), default=0): made, kind, film = got, k, out / f
    whole, done = sum(d for _, d in list_), sum(list_[i][1] for i in made)
    ready = film.exists() and film.stat().st_mtime > max(since, *made.values())   # film jadi sesudah perubahan terakhir
    if ready: made, done = {i: 0 for i in range(len(list_))}, whole
    now, left, quiet = time.time(), None, 0
    current = next((i for i in range(len(list_)) if i not in made), None)
    times = sorted(made.values())
    part = done
    if len(times) > 1 and times[-1] - times[0] > 60 and current is not None:   # dua adegan jalan bersamaan: tunggu ukuran yang wajar
        first = min(made, key=made.get)
        speed = (done - list_[first][1]) / max(1, times[-1] - times[0])     # detik film per detik kerja
        quiet = now - times[-1]
        part += min(0.95 * list_[current][1], quiet * speed)
        left = (whole - part) / speed
        quiet = quiet if quiet > 4 * list_[current][1] / speed + 60 else 0
    return dict(kind=kind, percent=100 if ready else min(99, 100 * part / whole), ready=ready, joining=current is None and not ready, current=current, left=left, quiet=quiet, shots=[dict(name=LABEL.get(s, s), done=i in made) for i, (s, _) in enumerate(list_)])

PAGE = """<!doctype html><html lang="id"><meta charset="utf-8"><meta name="viewport" content="width=device-width"><title>Progres render</title><style>
@font-face{font-family:Anton;src:url(/anton.ttf)}
*{box-sizing:border-box;margin:0}body{min-height:100vh;background:#241812;color:#f6ead2;font:16px/1.45 "Segoe UI",system-ui,sans-serif;padding:0 20px 32px}
.awning{height:46px;margin:0 -20px 28px;background:repeating-linear-gradient(90deg,#f1e3c4 0 44px,#2a7a70 44px 88px);-webkit-mask:radial-gradient(circle at 22px 24px,#000 21.5px,#0000 22px) 0 0/44px 100%,linear-gradient(#000 0 0) 0 0/100% 24px no-repeat;mask:radial-gradient(circle at 22px 24px,#000 21.5px,#0000 22px) 0 0/44px 100%,linear-gradient(#000 0 0) 0 0/100% 24px no-repeat}
main{max-width:720px;margin:auto}.kind{color:#d9b27a}
.row{display:flex;align-items:flex-end;justify-content:space-between;gap:20px;flex-wrap:wrap}
#num{font:400 112px/1 Anton,Impact,sans-serif;color:#ffd35c;font-variant-numeric:tabular-nums}#num small{font-size:52px}
#left{text-align:right;padding-bottom:12px}#left b{display:block;font-size:24px;font-weight:600}#left span{color:#cbb392}
.bar{height:30px;border-radius:8px;background:#120b08;padding:4px;margin:14px 0 18px}
#fill{height:100%;width:0;min-width:8px;border-radius:5px;background:repeating-linear-gradient(115deg,#d6402c 0 16px,#e8623f 16px 32px);background-size:35.3px 100%;transition:width 1s linear;animation:go 1.2s linear infinite}
@keyframes go{to{background-position:35.3px 0}}.ready #fill{background:#4fa36a;animation:none}
#say{font-size:20px;min-height:30px}#say b{font-weight:600}#warn{color:#ffb27a;min-height:24px}
ol{list-style:none;padding:0;margin:20px 0 0;display:grid;grid-template-columns:repeat(auto-fill,minmax(165px,1fr));gap:4px 18px}
li{display:flex;gap:10px;align-items:center;padding:7px 0;color:#a58d70}li i{flex:none;width:20px;height:20px;border-radius:50%;border:2px solid #6b523b;display:grid;place-items:center;font:700 12px/1 "Segoe UI";color:#241812}
li.done{color:#f6ead2}li.done i{background:#4fa36a;border-color:#4fa36a}li.now{color:#ffd35c;font-weight:600}li.now i{border-color:#ffd35c;border-right-color:#0000;animation:spin 1s linear infinite}@keyframes spin{to{transform:rotate(1turn)}}
@media(max-width:460px){#num{font-size:84px}#left{text-align:left}}@media(prefers-reduced-motion:reduce){#fill,li.now i{animation:none}}
</style><div class="awning"></div><main id="m"><div class="kind" id="kind"></div><div class="row"><div id="num">0<small>%</small></div><div id="left"></div></div><div class="bar" role="progressbar" aria-valuemin="0" aria-valuemax="100" id="bar"><div id="fill"></div></div><div id="say"></div><div id="warn"></div><ol id="list"></ol></main><script>
const $=i=>document.getElementById(i),jam=s=>{const m=Math.round(s/60);return s<50?'kurang dari 1 menit':m<60?'sekitar '+m+' menit':'sekitar '+Math.floor(m/60)+' jam '+m%60+' menit'};
async function go(){try{const d=await(await fetch('/status')).json(),n=d.shots.filter(s=>s.done).length,p=Math.floor(d.percent);
$('m').className=d.ready?'ready':'';$('kind').textContent=d.kind+' film: JUDUL';$('num').innerHTML=p+'<small>%</small>';$('fill').style.width=d.percent+'%';$('bar').setAttribute('aria-valuenow',p);document.title=p+'% render';
$('left').innerHTML='<b>'+(d.ready?'Selesai':d.left==null?'Menghitung waktu':jam(d.left)+' lagi')+'</b><span>'+n+' dari '+d.shots.length+' adegan jadi'+'</span>';
$('say').innerHTML=d.ready?'Videonya sudah jadi.':d.joining?'Menggabungkan adegan dan memasang suara':'Sedang merender <b>'+d.shots[d.current].name+'</b>';
$('warn').textContent=!d.ready&&d.quiet?'Belum ada adegan baru selama '+Math.round(d.quiet/60)+' menit. Rendernya mungkin berhenti.':'';
$('list').innerHTML=d.shots.map((s,i)=>'<li class="'+(s.done?'done':i===d.current&&!d.ready?'now':'')+'"><i>'+(s.done?'\\u2713':'')+'</i>'+s.name+'</li>').join('')}catch(e){$('warn').textContent='Halaman ini terputus. Rendernya tidak ikut berhenti.'}}
go();setInterval(go,1000)</script></html>""".replace("JUDUL", name.replace("_", " "))

class Web(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path == "/status": kind, body = "application/json", json.dumps(status()).encode()
        elif self.path == "/anton.ttf": kind, body = "font/ttf", next(fonts.glob("Anton*.ttf")).read_bytes()
        elif self.path == "/": kind, body = "text/html; charset=utf-8", PAGE.encode()
        else: return self.send_error(404)
        self.send_response(200); self.send_header("Content-Type", kind); self.send_header("Content-Length", str(len(body))); self.end_headers(); self.wfile.write(body)
    def log_message(self, *_): pass

if __name__ == "__main__":
    shots()
    if "--open" in sys.argv: webbrowser.open(f"http://localhost:{port}")
    print(f"http://localhost:{port}", flush=True); ThreadingHTTPServer(("127.0.0.1", port), Web).serve_forever()
