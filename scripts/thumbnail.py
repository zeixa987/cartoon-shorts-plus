"""Cover picture: grey "before" and colourful "after" with a slanted white line, a number each, the second one hidden by big pixels.
python thumbnail.py before.png after.png "50 RB" "350.000" "Title of the video.png" [--wide] [--pixel 52]
Upright (1080x1920, for Shorts): stills of 1080x1150, before above, after below. --wide (1280x720): stills of 1400x1080, before left, after right.
Beside the file <name>_check.jpg shows it large and as small as on a phone: look at it, the hidden number must stay unreadable."""
import argparse, re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageOps, ImageFilter
p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
for a in ("before", "after", "text", "hidden", "out"): p.add_argument(a)
p.add_argument("--wide", action="store_true"); p.add_argument("--pixel", type=int, default=52, help="smallest block; short texts get bigger blocks by themselves"); a = p.parse_args()
W, H = (1920, 1080) if a.wide else (1080, 1920); need = (1400, 1080) if a.wide else (1080, 1150); K = a.pixel
font = lambda s: ImageFont.truetype(str(Path(__file__).with_name("Montserrat-Black.ttf")), s)
def load(f):
    im = Image.open(f).convert("RGB")
    if im.size != need: p.error(f"{f} is {im.width}x{im.height}, it must be {need[0]}x{need[1]} (stills --size {need[0]}x{need[1]})")
    return im
colour = ImageEnhance.Brightness(ImageEnhance.Contrast(ImageEnhance.Color(load(a.after)).enhance(1.4)).enhance(1.06)).enhance(1.12)
grey = ImageEnhance.Brightness(ImageOps.autocontrast(ImageOps.grayscale(load(a.before)), cutoff=1)).enhance(1.25 if a.wide else 1.1).convert("RGB")
# the line from one edge to the other, and the side of it that is "before"
A, B = ((640, 0), (860, H)) if a.wide else ((0, 980), (W, 800)); side = [(0, 0), A, B, (0, H)] if a.wide else [(0, 0), (W, 0), B, A]
P = Image.new("RGB", (W, H)); P.paste(colour, (620, 0) if a.wide else (0, H - need[1])); L = Image.new("RGB", (W, H)); L.paste(grey, (-325, 0) if a.wide else (0, 0))
m = Image.new("L", (W * 2, H * 2)); ImageDraw.Draw(m).polygon([(x * 2, y * 2) for x, y in side], fill=255); P.paste(L, (0, 0), m.resize((W, H), Image.LANCZOS))
def band(half, fill, big=1):
    t = Image.new("RGBA", (W * big, H * big)); o = [(-half, 0), (half, 0)] if a.wide else [(0, -half), (0, half)]
    ImageDraw.Draw(t).polygon([((q[0] + d[0]) * big, (q[1] + d[1]) * big) for q, d in ((A, o[0]), (B, o[0]), (B, o[1]), (A, o[1]))], fill=fill); return t.resize((W, H), Image.LANCZOS)
s = band(24, (0, 0, 0, 150)).filter(ImageFilter.GaussianBlur(14)); P.paste(s, (0, 0), s); s = band(12, "white", 2); P.paste(s, (0, 0), s)
def write(text, cx, cy, wide, high, fill, edge, glow):
    box = lambda s: font(s).getbbox(text, anchor="mm"); s = 400
    while box(s)[2] - box(s)[0] > wide or box(s)[3] - box(s)[1] > high: s -= 3
    k = box(s); at = (cx - (k[0] + k[2]) / 2, cy - (k[1] + k[3]) / 2); t = Image.new("RGBA", (W, H)); D = ImageDraw.Draw(t); D.text(at, text, font=font(s), anchor="mm", fill=fill, stroke_width=edge, stroke_fill="#120808")
    if glow: g = Image.new("RGBA", (W, H)); ImageDraw.Draw(g).text(at, text, font=font(s), anchor="mm", fill=fill, stroke_width=edge + 6, stroke_fill=fill); g = g.filter(ImageFilter.GaussianBlur(22)); P.paste(g, (0, 0), g)
    return t, D.textbbox(at, text, font=font(s), anchor="mm", stroke_width=edge)
t, _ = write(a.text, *((325, 150, 540, 150) if a.wide else (540, 350, 700, 150)), "#ff2418", 18 if a.wide else 22, True); P.paste(t, (0, 0), t)
t, b = write(a.hidden, *((1320, 135, 1060, 170) if a.wide else (540, 1110, 900, 160)), "#ffe21a", 20, False)
K = max(K, round((b[2] - b[0]) / max(1, len(a.hidden)) / 1.75))      # a letter never gets two whole blocks, or it can be read (LUNAS, 2026)
x, y = int(b[0]) - K // 2, int(b[1]) - K // 2; w, h = (int(b[2] - x) // K + 1) * K, (int(b[3] - y) // K + 1) * K
t = t.crop((x, y, x + w, y + h)).convert("RGBa").resize((w // K, h // K), Image.BOX).resize((w, h), Image.NEAREST).convert("RGBA"); P.paste(t, (x, y), t)
out = Path(a.out); out = out.with_name(re.sub(r'[<>:"/\\|?*]', "", out.name)); out.parent.mkdir(parents=True, exist_ok=True)      # signs Windows does not allow in a file name
(P.resize((1280, 720), Image.LANCZOS) if a.wide else P).save(out, format="PNG", optimize=True)
big = P.resize((1200, 675) if a.wide else (540, 960), Image.LANCZOS); c = Image.new("RGB", (1200, 890) if a.wide else (900, 960), "#111"); c.paste(big, (0, 0))
for q, at in ((((336, 189), (0, 690)), ((168, 94), (350, 690))) if a.wide else (((210, 373), (560, 0)), ((120, 213), (560, 400)))): c.paste(P.resize(q, Image.LANCZOS), at)
c.save(str(out)[:-4] + "_check.jpg", quality=92); print(out, f"{out.stat().st_size / 1e6:.1f} MB")
