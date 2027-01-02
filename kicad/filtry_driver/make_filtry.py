#!/usr/bin/env python3
"""Generator: filtry_driver (4x BC547) - KiCad 7 PCB, 56 x 58 mm, wieksze odstepy pol lutowniczych."""
import math, sys

OUT = "/workspace/gh/repo/kicad/filtry_driver/filtry_driver.kicad_pcb"

W, H = 56.0, 58.0
NETS = ["", "F0", "F1", "F2", "F3", "B0", "B1", "B2", "B3",
        "OUT0", "OUT1", "OUT2", "OUT3", "GND"]
NID = {n: i for i, n in enumerate(NETS)}
ROWS = [20.0, 29.0, 38.0, 47.0]          # wiersze kanalow (9 mm)
BAND = ["80 m", "40 m", "20/17 m", "15/10 m"]

HDR = (4.0, 9.0)          # J1 (lewy gorny) i srodek wiersza pinow
HDR2 = (W - 3.0, 9.0)     # J2 (prawy gorny)
PIN_Y = [HDR[1] - 5.08 + i * 2.54 for i in range(5)]   # 3.92 .. 14.08
RX, QX = 17.0, 29.0
FAN_X = [9.5, 8.4, 7.3, 6.2]              # piony fan-outu GPIO (F0..F3), 1.1 mm odstepu
COL_X = [41.0, 43.0, 45.0, 47.0]          # piony fan-inu kolektorow, 2 mm odstepu
COL_Y_OFF = 2.54                          # kolektor wyprowadzony w dol o 2.54

pads = []
segs = []


def fp_header(ref, val, x, y, nets):
    s = ['  (footprint "hf_pa:PinHeader_1x05" (layer "F.Cu") (at %.3f %.3f)' % (x, y),
         '    (attr through_hole)',
         '    (fp_text reference "%s" (at 0.000 -7.500) (layer "F.SilkS") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % ref,
         '    (fp_text value "%s" (at 0.000 7.500) (layer "F.Fab") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % val]
    for i, n in enumerate(nets):
        py = (i - 2) * 2.54
        shp = "rect" if i == 0 else "circle"
        s.append('    (pad "%d" thru_hole %s (at 0.000 %.3f) (size 1.90 1.90) (drill 1.00) (layers "*.Cu" "*.Mask") (net %d "%s"))'
                 % (i + 1, shp, py, NID[n], n))
        pads.append((ref, str(i + 1), x, y + py, 0.95, n))
    s += ['    (model "${KICAD7_3DMODEL_DIR}/Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x05_P2.54mm_Vertical.w3d"',
          '      (offset (xyz 0 -5.08 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 180))',
          '    )', '  )']
    return "\n".join(s)


def fp_res(ref, val, x, y, n1, n2):
    s = ['  (footprint "hf_pa:R_10mm_H" (layer "F.Cu") (at %.3f %.3f)' % (x, y),
         '    (attr through_hole)',
         '    (fp_text reference "%s" (at 0.000 -2.600) (layer "F.SilkS") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % ref,
         '    (fp_text value "%s" (at 0.000 2.600) (layer "F.Fab") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % val,
         '    (pad "1" thru_hole circle (at -5.000 0.000) (size 1.80 1.80) (drill 0.90) (layers "*.Cu" "*.Mask") (net %d "%s"))' % (NID[n1], n1),
         '    (pad "2" thru_hole circle (at 5.000 0.000) (size 1.80 1.80) (drill 0.90) (layers "*.Cu" "*.Mask") (net %d "%s"))' % (NID[n2], n2),
         '    (model "${KICAD7_3DMODEL_DIR}/Resistor_THT.3dshapes/R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal.w3d"',
         '      (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 90))',
         '    )', '  )']
    pads.append((ref, "1", x - 5, y, 0.9, n1))
    pads.append((ref, "2", x + 5, y, 0.9, n2))
    return "\n".join(s)


def fp_bc547(ref, x, y, nC, nB, nE):
    s = ['  (footprint "hf_pa:BC547_TO92_V" (layer "F.Cu") (at %.3f %.3f)' % (x, y),
         '    (attr through_hole)',
         '    (fp_text reference "%s" (at 3.200 -2.200) (layer "F.SilkS") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % ref,
         '    (fp_text value "BC547" (at 0.000 4.300) (layer "F.Fab") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))',
         '    (pad "1" thru_hole circle (at 0.000 2.540) (size 1.80 1.80) (drill 0.90) (layers "*.Cu" "*.Mask") (net %d "%s"))' % (NID[nC], nC),
         '    (pad "2" thru_hole circle (at 0.000 0.000) (size 1.80 1.80) (drill 0.90) (layers "*.Cu" "*.Mask") (net %d "%s"))' % (NID[nB], nB),
         '    (pad "3" thru_hole circle (at 0.000 -2.540) (size 1.80 1.80) (drill 0.90) (layers "*.Cu" "*.Mask") (net %d "%s"))' % (NID[nE], nE),
         '    (model "${KICAD7_3DMODEL_DIR}/Package_TO_SOT_THT.3dshapes/TO-92_Inline.w3d"',
         '      (offset (xyz 0 0 0)) (scale (xyz 1 1 1)) (rotate (xyz 0 0 90))',
         '    )', '  )']
    pads.append((ref, "1", x, y + 2.54, 0.9, nC))
    pads.append((ref, "2", x, y, 0.9, nB))
    pads.append((ref, "3", x, y - 2.54, 0.9, nE))
    return "\n".join(s)


def fp_hole(ref, x, y):
    return "\n".join([
        '  (footprint "hf_pa:MountingHole_2.6mm" (layer "F.Cu") (at %.3f %.3f)' % (x, y),
        '    (attr through_hole board_only exclude_from_pos_files exclude_from_bom)',
        '    (fp_text reference "%s" (at 0 -3.00) (layer "F.SilkS") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))' % ref,
        '    (fp_text value "M2.5" (at 0 3.00) (layer "F.Fab") (effects (font (size 0.85 0.85) (thickness 0.15)) hide))',
        '    (pad "" np_thru_hole circle (at 0.000 0.000) (size 2.60 2.60) (drill 2.60) (layers "*.Cu" "*.Mask"))',
        '  )'])


def seg(x1, y1, x2, y2, net, w=0.5):
    segs.append((x1, y1, x2, y2, w, net))


# ---------------- polaczenia ----------------
for k in range(4):
    py, fx, y = PIN_Y[k], FAN_X[k], ROWS[k]
    seg(HDR[0], py, fx, py, "F%d" % k)
    seg(fx, py, fx, y, "F%d" % k)
    seg(fx, y, RX - 5, y, "F%d" % k)          # -> pad 1 rezystora
    seg(RX + 5, y, QX, y, "B%d" % k)          # R pad 2 -> baza
    yc = y + COL_Y_OFF
    cx = COL_X[k]
    seg(QX, yc, cx, yc, "OUT%d" % k)
    seg(cx, yc, cx, PIN_Y[k], "OUT%d" % k)
    seg(cx, PIN_Y[k], HDR2[0], PIN_Y[k], "OUT%d" % k)

# ---------------- GND: drzewo sciezek (1 warstwa) ----------------
# pion miedzy rezystorami (x=15) zbiera wszystkie emitery, szyna dolna laczy
# J1.5 (lewa krawedz) i J2.5 (prawa krawedz).
GND_X   = RX
GND_BUS = 52.50
GND_L   = 1.00
GND_R   = W - 1.00
seg(HDR[0], PIN_Y[4], GND_L, PIN_Y[4], "GND", 0.6)      # J1.5 -> w lewo
seg(GND_L, PIN_Y[4], GND_L, GND_BUS, "GND", 0.6)        # lewa krawedz w dol
seg(GND_L, GND_BUS, GND_R, GND_BUS, "GND", 0.6)         # szyna dolna
seg(GND_R, GND_BUS, GND_R, PIN_Y[4], "GND", 0.6)        # prawa krawedz w gore
seg(GND_R, PIN_Y[4], HDR2[0], PIN_Y[4], "GND", 0.6)     # -> J2.5
seg(GND_X, GND_BUS, GND_X, ROWS[0] - 2.54, "GND", 0.6)  # pion przez emitery
for k, y in enumerate(ROWS):
    seg(GND_X, y - 2.54, QX, y - 2.54, "GND", 0.6)      # -> emiter Qk

# ---------------- footprinty (tekst) ----------------
FP = [fp_header("J1", "IN_GPIO", HDR[0], HDR[1], ["F0", "F1", "F2", "F3", "GND"]),
      fp_header("J2", "OUT_LPF", HDR2[0], HDR2[1], ["OUT0", "OUT1", "OUT2", "OUT3", "GND"])]
for k, y in enumerate(ROWS):
    FP.append(fp_res("R%d" % (k + 1), "1k", RX, y, "F%d" % k, "B%d" % k))
    FP.append(fp_bc547("Q%d" % (k + 1), QX, y, "OUT%d" % k, "B%d" % k, "GND"))
FP.append(fp_hole("H1", 3.0, H - 3.0))
FP.append(fp_hole("H2", W - 3.0, H - 3.0))

# ---------------- sprawdzenie zderzen ----------------
def d_ps(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1
    L2 = dx * dx + dy * dy
    if L2 == 0:
        return math.hypot(px - x1, py - y1)
    t = max(0.0, min(1.0, ((px - x1) * dx + (py - y1) * dy) / L2))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def d_ss(a, b):
    return min(d_ps(a[0], a[1], b[0], b[1], b[2], b[3]), d_ps(a[2], a[3], b[0], b[1], b[2], b[3]),
               d_ps(b[0], b[1], a[0], a[1], a[2], a[3]), d_ps(b[2], b[3], a[0], a[1], a[2], a[3]))


err = []
for (x1, y1, x2, y2, w, net) in segs:
    for (ref, num, px, py, pr, pnet) in pads:
        if pnet != net and d_ps(px, py, x1, y1, x2, y2) < pr + w / 2 + 0.2:
            err.append("PAD %s.%s(%s) vs %s" % (ref, num, pnet, net))
for i in range(len(segs)):
    for j in range(i + 1, len(segs)):
        a, b = segs[i], segs[j]
        if a[5] == b[5]:
            continue
        if d_ss(a, b) < 0.45 + 0.2:      # 0.45 = 2 * polowa szerokosci + minimalny odstep
            err.append("BLISKO %s/%s d=%.2f" % (a[5], b[5], d_ss(a, b)))
if err:
    print("BLEDY:", *err, sep="\n  ")
    sys.exit(1)
print("routing OK: %d segments, %d pads" % (len(segs), len(pads)))

# ---------------- plik PCB ----------------
L = ['(kicad_pcb (version 20221018) (generator pcbnew)',
     '  (general (thickness 1.6))',
     '  (paper "A4")',
     '  (layers',
     '    (0 "F.Cu" signal)', '    (31 "B.Cu" signal)',
     '    (36 "B.SilkS" user "B.Silkscreen")', '    (37 "F.SilkS" user "F.Silkscreen")',
     '    (38 "B.Mask" user)', '    (39 "F.Mask" user)',
     '    (44 "Edge.Cuts" user)', '    (45 "Margin" user)', '  )',
     '  (setup (pad_to_mask_clearance 0.05))']
for i, n in enumerate(NETS):
    L.append('  (net %d "%s")' % (i, n))
L += FP
for (x1, y1, x2, y2, w, net) in segs:
    L.append('  (segment (start %.3f %.3f) (end %.3f %.3f) (width %.2f) (layer "B.Cu") (net %d))'
             % (x1, y1, x2, y2, w, NID[net]))
L += ['  (zone (net 13) (net_name "GND") (layer "B.Cu") (uuid 9c1b3e52-6a41-4b2e-9f6d-0f1a2b3c4d5e)',
      '    (hatch edge 0.5)',
      '    (connect_pads (clearance 0.25))',
      '    (min_thickness 0.25)',
      '    (fill yes (thermal_gap 0.3) (thermal_bridge_width 0.5))',
      '    (polygon (pts (xy 0.800 0.800) (xy %.3f 0.800) (xy %.3f %.3f) (xy 0.800 %.3f)))'
      % (W - 0.8, W - 0.8, H - 0.8, H - 0.8),
      '  )']


def gr_text(t, x, y, size=0.9, thick=0.16, layer="F.SilkS", just="left"):
    j = "" if not just else " (justify %s)" % just
    L.append('  (gr_text "%s" (at %.2f %.2f) (layer "%s")' % (t, x, y, layer))
    L.append('    (effects (font (size %.2f %.2f) (thickness %.2f))%s)' % (size, size, thick, j))
    L.append('  )')


gr_text("DRIVER FILTROW XF-LPF-HF - 4x BC547", W / 2, 1.9, 0.95, 0.17, just=None)
gr_text("SP9TNV", 8.0, H - 1.8, 0.8, 0.14)
gr_text("J1 IN", 0.8, 17.6, 0.85, 0.15)
gr_text("J2 OUT", HDR2[0] - 10.0, 17.6, 0.85, 0.15)
for k, py in enumerate(PIN_Y[:4]):
    gr_text("F%d" % k, 1.0, py, 0.7, 0.13)
    gr_text("F%d" % k, HDR2[0] - 3.4, py, 0.75, 0.14)
gr_text("GND", 1.0, PIN_Y[4], 0.7, 0.13)
gr_text("GND", HDR2[0] - 3.4, PIN_Y[4], 0.75, 0.14)
for k, y in enumerate(ROWS):
    gr_text("R%d 1k" % (k + 1), RX - 3.6, y - 1.8, 0.8, 0.14)
    gr_text("Q%d BC547" % (k + 1), QX + 2.0, y - 1.8, 0.8, 0.14)
    gr_text("F%d %s" % (k, BAND[k]), QX + 2.0, y + 1.4, 0.8, 0.14)
    gr_text("E", QX - 1.6, y - 2.54, 0.7, 0.13)
    gr_text("B", QX - 1.6, y, 0.7, 0.13)
    gr_text("C", QX - 1.6, y + 2.54, 0.7, 0.13)

L.append('  (gr_rect (start 0 0) (end %.1f %.1f) (stroke (width 0.1) (type default)) (fill none) (layer "Edge.Cuts"))' % (W, H))
L.append(')')

open(OUT, "w").write("\n".join(L) + "\n")
s = open(OUT).read()
bal = sum(1 if c == "(" else -1 if c == ")" else 0 for c in s)
print("zapisano", OUT, "| nawiasy:", bal)
