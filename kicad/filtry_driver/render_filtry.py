#!/usr/bin/env python3
"""Podglad PCB (PNG) z pliku .kicad_pcb - tylko do weryfikacji/podgladu."""
import re
from PIL import Image, ImageDraw, ImageFont

SRC = "/workspace/gh/repo/kicad/filtry_driver/filtry_driver.kicad_pcb"
OUT = "/workspace/project/plytka_view/filtry_driver_pcb.png"
SC = 16.0          # px / mm
MX, MY = 24, 24

s = open(SRC).read()
W = float(re.search(r'\(gr_rect \(start 0 0\) \(end ([\d.]+) ([\d.]+)\)', s).group(1))
H = float(re.search(r'\(gr_rect \(start 0 0\) \(end ([\d.]+) ([\d.]+)\)', s).group(2))

img = Image.new("RGB", (int(W * SC) + 2 * MX, int(H * SC) + 2 * MY), "#f7f7f7")
d = ImageDraw.Draw(img)

def X(x): return MX + x * SC
def Y(y): return MY + y * SC

# --- strefa GND: w pliku NIE jest wypelniona (KiCad wypelnia klawiszem B),
#     wiec rysujemy tylko zakres/obrys przerywany ---
zx0, zy0, zx1, zy1 = X(0.8), Y(0.8), X(W - 0.8), Y(H - 0.8)
step = int(1.6 * SC)
for xx in range(int(zx0), int(zx1), step * 2):
    d.line([xx, zy0, min(xx + step, zx1), zy0], fill="#c9a227", width=2)
    d.line([xx, zy1, min(xx + step, zx1), zy1], fill="#c9a227", width=2)
for yy in range(int(zy0), int(zy1), step * 2):
    d.line([zx0, yy, zx0, min(yy + step, zy1)], fill="#c9a227", width=2)
    d.line([zx1, yy, zx1, min(yy + step, zy1)], fill="#c9a227", width=2)
# --- plytka ---
d.rectangle([X(0), Y(0), X(W), Y(H)], outline="#111", width=3)

# --- sciezki ---
segs = re.findall(r'\(segment \(start ([\d.\-]+) ([\d.\-]+)\) \(end ([\d.\-]+) ([\d.\-]+)\) \(width ([\d.]+)\) \(layer "B\.Cu"\) \(net (\d+)\)\)', s)
for x1, y1, x2, y2, w, n in segs:
    x1, y1, x2, y2, w = map(float, (x1, y1, x2, y2, w))
    d.line([X(x1), Y(y1), X(x2), Y(y2)], fill="#9fb6f5", width=int((w + 0.5) * SC))
for x1, y1, x2, y2, w, n in segs:
    x1, y1, x2, y2, w = map(float, (x1, y1, x2, y2, w))
    d.line([X(x1), Y(y1), X(x2), Y(y2)], fill="#1f4fd8", width=int(w * SC))

# --- pady ---
pads = re.findall(r'\(pad "(\w*)" (thru_hole|np_thru_hole) \w+ \(at ([\d.\-]+) ([\d.\-]+)\) \(size ([\d.]+) ([\d.]+)\) \(drill ([\d.]+)\)', s)
# atrybuty footprintow: wyciagnij pozycje + nazwy
fps = []
for m in re.finditer(r'\(footprint "([^"]+)" \(layer "F\.Cu"\) \(at ([\d.\-]+) ([\d.\-]+)\)', s):
    fps.append((m.group(1), float(m.group(2)), float(m.group(3)), m.start()))
fps.append(("END", 0, 0, len(s)))

for i in range(len(fps) - 1):
    name, fx, fy, st = fps[i]
    en = fps[i + 1][3]
    blk = s[st:en]
    for m in re.finditer(r'\(pad "(\w*)" (thru_hole|np_thru_hole) \w+ \(at ([\d.\-]+) ([\d.\-]+)\) \(size ([\d.]+) ([\d.]+)\) \(drill ([\d.]+)\)', blk):
        num, kind, px, py, sx, sy, dr = m.groups()
        px = fx + float(px); py = fy + float(py)
        r = float(sx) / 2.0
        if kind == "np_thru_hole":
            d.ellipse([X(px - r), Y(py - r), X(px + r), Y(py + r)], fill="#ffffff", outline="#444", width=3)
        else:
            d.ellipse([X(px - r), Y(py - r), X(px + r), Y(py + r)], fill="#c9a227", outline="#5a4400", width=2)
            d.ellipse([X(px - float(dr) / 2), Y(py - float(dr) / 2), X(px + float(dr) / 2), Y(py + float(dr) / 2)], fill="#202020")
    ref = re.search(r'\(fp_text reference "([^"]+)"', blk)
    if ref and ref.group(1) not in ("H1", "H2"):
        pass

# --- napisy F.SilkS ---
font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
try:
    font_path_ok = True
    ImageFont.truetype(font_path, 10)
except Exception:
    font_path_ok = False
    font_path = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"

for m in re.finditer(r'\(gr_text "([^"]*)" \(at ([\d.\-]+) ([\d.\-]+)\) \(layer "F\.SilkS"\)\s*\n\s*\(effects \(font \(size ([\d.]+) ([\d.]+)\) \(thickness [\d.]+\)\)(?: \(justify ([\w ]+)\))?\)', s):
    txt, tx, ty, sz, sz2, just = m.groups()
    tx, ty = float(tx), float(ty)
    px = max(6, int(float(sz) * SC * 1.15))
    try:
        f = ImageFont.truetype(font_path, px)
    except Exception:
        f = ImageFont.load_default()
    bb = d.textbbox((0, 0), txt, font=f)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    if just and "right" in just:
        ox = X(tx) - tw
    elif just and "left" in just:
        ox = X(tx)
    else:
        ox = X(tx) - tw / 2
    d.text((ox, Y(ty) - th / 2 - bb[1] / 2), txt, font=f, fill="#1b1b1b")

img.save(OUT)
print("zapisano", OUT, img.size)
