#!/usr/bin/env python3
"""Generator schematu: filtry_driver (4x BC547) - KiCad 7."""
import uuid

OUT = "/workspace/gh/repo/kicad/filtry_driver/filtry_driver.kicad_sch"
ROOT = "1a2b3c4d-5e6f-4a7b-8c9d-0e1f2a3b4c5d"

def U(name):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, "hf_pa/filtry_driver/" + name))

L = []
A = L.append

A('(kicad_sch (version 20230121) (generator eeschema)')
A('')
A(f'  (uuid {ROOT})')
A('')
A('  (paper "A4")')
A('')
A('  (title_block')
A('    (title "Driver filtrow XF-LPF-HF - 4x BC547 (NPN)")')
A('    (date "2026-12-26")')
A('    (rev "1.0")')
A('    (company "SP9TNV")')
A('    (comment 1 "GPIO21/22/14/13 -> 1k -> BC547 (E=GND) -> J4 plytki XF-LPF-HF (F0..F3)")')
A('    (comment 2 "Wybrany filtr = HIGH na GPIO (FILTER_ACTIVE_LOW 0); J3 plytki filtra = +12 V")')
A('  )')
A('')

# ---- lib_symbols ----
A('  (lib_symbols')

def conn_sym(name, n):
    y0 = (n - 1) * 1.27
    s = [f'    (symbol "hf_pa:{name}" (pin_names (offset 1.016) hide) (in_bom yes) (on_board yes)',
         f'      (property "Reference" "J" (at 0 {y0 + 1.27:.2f} 0) (effects (font (size 1.27 1.27))))',
         f'      (property "Value" "{name}" (at 0 {-y0 - 1.27:.2f} 0) (effects (font (size 1.27 1.27))))',
         '      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))',
         '      (property "Datasheet" "~" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))',
         f'      (symbol "{name}_1_1"',
         f'        (rectangle (start -3.81 {y0 + 1.27:.2f}) (end 0 {-y0 - 1.27:.2f})',
         '          (stroke (width 0.254) (type default))',
         '          (fill (type background))',
         '        )']
    for i in range(n):
        py = y0 - i * 2.54
        s.append(f'        (pin passive line (at 2.54 {py:.2f} 180) (length 2.54)')
        s.append(f'          (name "Pin_{i+1}" (effects (font (size 1.27 1.27))))')
        s.append(f'          (number "{i+1}" (effects (font (size 1.27 1.27))))')
        s.append('        )')
    s.append('      )')
    s.append('    )')
    return "\n".join(s)

A(conn_sym("Conn_01x05", 5))

A('''    (symbol "hf_pa:R" (pin_names (offset 0)) (in_bom yes) (on_board yes)
      (property "Reference" "R" (at 2.54 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "R" (at 2.54 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (property "Datasheet" "~" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "R_1_1"
        (rectangle (start -1.016 3.81) (end 1.016 -3.81)
          (stroke (width 0.254) (type default))
          (fill (type none))
        )
        (pin passive line (at 0 6.35 270) (length 2.54)
          (name "~" (effects (font (size 1.27 1.27))))
          (number "1" (effects (font (size 1.27 1.27))))
        )
        (pin passive line (at 0 -6.35 90) (length 2.54)
          (name "~" (effects (font (size 1.27 1.27))))
          (number "2" (effects (font (size 1.27 1.27))))
        )
      )
    )''')

A('''    (symbol "hf_pa:BC547" (pin_names (offset 0)) (in_bom yes) (on_board yes)
      (property "Reference" "Q" (at 5.08 2.54 0) (effects (font (size 1.27 1.27))))
      (property "Value" "BC547" (at 5.08 -2.54 0) (effects (font (size 1.27 1.27))))
      (property "Footprint" "" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (property "Datasheet" "~" (at 0 0 0) (effects (font (size 1.27 1.27)) hide))
      (symbol "BC547_1_1"
        (circle (center 1.27 0) (radius 2.8194)
          (stroke (width 0.254) (type default))
          (fill (type none))
        )
        (polyline (pts (xy 0 -1.27) (xy 0 1.27))
          (stroke (width 0.3048) (type default))
          (fill (type none))
        )
        (polyline (pts (xy 0 0.635) (xy 2.54 1.905) (xy 2.54 5.08))
          (stroke (width 0.254) (type default))
          (fill (type none))
        )
        (polyline (pts (xy 0 -0.635) (xy 2.54 -1.905) (xy 2.54 -5.08))
          (stroke (width 0.254) (type default))
          (fill (type none))
        )
        (polyline (pts (xy 2.50 -1.93) (xy 1.86 -1.22) (xy 1.54 -1.84) (xy 2.50 -1.93))
          (stroke (width 0.2) (type default))
          (fill (type outline))
        )
        (pin passive line (at 2.54 7.62 270) (length 2.54)
          (name "C" (effects (font (size 1.27 1.27))))
          (number "1" (effects (font (size 1.27 1.27))))
        )
        (pin passive line (at -5.08 0 0) (length 5.08)
          (name "B" (effects (font (size 1.27 1.27))))
          (number "2" (effects (font (size 1.27 1.27))))
        )
        (pin passive line (at 2.54 -7.62 90) (length 2.54)
          (name "E" (effects (font (size 1.27 1.27))))
          (number "3" (effects (font (size 1.27 1.27))))
        )
      )
    )''')
A('''    (symbol "power:GND" (power) (pin_names (offset 0)) (in_bom yes) (on_board yes)
      (property "Reference" "#PWR" (at 0 -6.35 0)
        (effects (font (size 1.27 1.27)) hide)
      )
      (property "Value" "GND" (at 0 -3.81 0)
        (effects (font (size 1.27 1.27)))
      )
      (property "Footprint" "" (at 0 0 0)
        (effects (font (size 1.27 1.27)) hide)
      )
      (property "Datasheet" "" (at 0 0 0)
        (effects (font (size 1.27 1.27)) hide)
      )
      (symbol "GND_0_1"
        (polyline
          (pts (xy 0 0) (xy 0 -1.27) (xy 1.27 -1.27) (xy 0 -2.54) (xy -1.27 -1.27) (xy 0 -1.27))
          (stroke (width 0) (type default))
          (fill (type none))
        )
      )
      (symbol "GND_1_1"
        (pin power_in line (at 0 0 270) (length 0) hide
          (name "GND" (effects (font (size 1.27 1.27))))
          (number "1" (effects (font (size 1.27 1.27))))
        )
      )
    )''')
A('  )')
A('')

# ---- symbole masy (power:GND) ----
_PWR = [0]

def gnd(x, y, tag):
    _PWR[0] += 1
    n = _PWR[0]
    A(f'  (symbol (lib_id "power:GND") (at {x:.2f} {y:.2f} 0) (unit 1)')
    A('    (in_bom yes) (on_board yes) (dnp no)')
    A(f'    (uuid {U("g" + tag)})')
    A(f'    (property "Reference" "#PWR0{n}" (at {x:.2f} {y - 6.35:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)) hide)')
    A('    )')
    A(f'    (property "Value" "GND" (at {x:.2f} {y + 3.81:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)))')
    A('    )')
    A(f'    (property "Footprint" "" (at {x:.2f} {y:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)) hide)')
    A('    )')
    A(f'    (property "Datasheet" "" (at {x:.2f} {y:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)) hide)')
    A('    )')
    A(f'    (pin "1" (uuid {U("gp" + tag)}))')
    A('    (instances')
    A('      (project "filtry_driver"')
    A(f'        (path "/{ROOT}"')
    A(f'          (reference "#PWR0{n}") (unit 1)')
    A('        )')
    A('      )')
    A('    )')
    A('  )')

# ---- wires / labels ----
def wire(x1, y1, x2, y2, tag):
    A(f'  (wire (pts (xy {x1:.2f} {y1:.2f}) (xy {x2:.2f} {y2:.2f}))')
    A('    (stroke (width 0) (type default))')
    A(f'    (uuid {U("w" + tag)})')
    A('  )')

def label(txt, x, y, tag, just="left bottom"):
    A(f'  (label "{txt}" (at {x:.2f} {y:.2f} 0)')
    A(f'    (effects (font (size 1.27 1.27)) (justify {just}))')
    A(f'    (uuid {U("l" + tag)})')
    A('  )')

def sym(lib, ref, val, fp, x, y, pins, tag):
    A(f'  (symbol (lib_id "{lib}") (at {x:.2f} {y:.2f} 0) (unit 1)')
    A('    (in_bom yes) (on_board yes) (dnp no)')
    A(f'    (uuid {U("s" + tag)})')
    A(f'    (property "Reference" "{ref}" (at {x + 5.08:.2f} {y - 2.54:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)))')
    A('    )')
    A(f'    (property "Value" "{val}" (at {x + 5.08:.2f} {y + 2.54:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)))')
    A('    )')
    A(f'    (property "Footprint" "{fp}" (at {x:.2f} {y:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)) hide)')
    A('    )')
    A(f'    (property "Datasheet" "~" (at {x:.2f} {y:.2f} 0)')
    A('      (effects (font (size 1.27 1.27)) hide)')
    A('    )')
    for p in pins:
        A(f'    (pin "{p}" (uuid {U("p" + tag + str(p))}))')
    A('    (instances')
    A('      (project "filtry_driver"')
    A(f'        (path "/{ROOT}"')
    A(f'          (reference "{ref}") (unit 1)')
    A('        )')
    A('      )')
    A('    )')
    A('  )')

# J1 (wejscie z ESP32)
J1X, J1Y = 60.0, 100.33
sym("hf_pa:Conn_01x05", "J1", "IN_GPIO (ESP32)", "hf_pa:PinHeader_1x05", J1X, J1Y,
    ["1", "2", "3", "4", "5"], "J1")
j1pins = [J1Y - 5.08 + i * 2.54 for i in range(5)]
J1NET = ["F0", "F1", "F2", "F3", "GND"]
for i, (py, net) in enumerate(zip(j1pins, J1NET)):
    wire(J1X + 2.54, py, J1X + 17.0, py, f"j1_{i}")
    if net == "GND": gnd(J1X + 17.0, py, f"j1_{i}")
    else:            label(net, J1X + 17.0, py, f"j1_{i}")

# J2 (wyjscie na J4 plytki filtra)
J2X, J2Y = 200.0, 100.33
sym("hf_pa:Conn_01x05", "J2", "OUT -> XF-LPF-HF J4", "hf_pa:PinHeader_1x05", J2X, J2Y,
    ["1", "2", "3", "4", "5"], "J2")
j2pins = [J2Y - 5.08 + i * 2.54 for i in range(5)]
J2NET = ["OUT0", "OUT1", "OUT2", "OUT3", "GND"]
for i, (py, net) in enumerate(zip(j2pins, J2NET)):
    wire(J2X - 17.0, py, J2X - 2.54, py, f"j2_{i}")
    if net == "GND": gnd(J2X - 17.0, py, f"j2_{i}")
    else:            label(net, J2X - 17.0, py, f"j2_{i}", just="right bottom")

# 4 kanaly
BAND = ["80 m", "40 m", "20/17 m", "15/10 m"]
YQ = [80.01, 105.41, 130.81, 156.21]
for k in range(4):
    yq = YQ[k]
    yr = yq - 6.35
    rxx = 110.0
    qxx = 135.0
    # R
    sym("hf_pa:R", f"R{k+1}", "1k", "hf_pa:R_10mm_H", rxx, yr, ["1", "2"], f"R{k+1}")
    # Q
    sym("hf_pa:BC547", f"Q{k+1}", "BC547", "hf_pa:BC547_TO92_V", qxx, yq, ["1", "2", "3"], f"Q{k+1}")
    # gora R -> etykieta Fk
    wire(rxx, yr - 6.35, rxx - 15.0, yr - 6.35, f"r{k}_top")
    label(f"F{k}", rxx - 15.0, yr - 6.35, f"r{k}_top")
    # dol R -> baza Q (net Bk - tak samo nazwany na PCB)
    wire(rxx, yr + 6.35, qxx - 5.08, yq, f"r{k}_base")
    label(f"B{k}", (rxx + qxx - 5.08) / 2.0, yq, f"r{k}_base")
    # kolektor -> OUTk
    wire(qxx + 2.54, yq - 7.62, qxx + 20.0, yq - 7.62, f"q{k}_c")
    label(f"OUT{k}", qxx + 20.0, yq - 7.62, f"q{k}_c")
    # emiter -> GND (symbol masy)
    wire(qxx + 2.54, yq + 7.62, qxx + 20.0, yq + 7.62, f"q{k}_e")
    gnd(qxx + 20.0, yq + 7.62, f"q{k}_e")

# ---- opis ----
NOTE = (
    "DRIVER FILTROW XF-LPF-HF (4x BC547) - plytka pomocnicza do sterownika 70 W SP9TNV.\n"
    "J1 = 5 pinow z ESP32: 1=F0 (GPIO21, 80 m), 2=F1 (GPIO22, 40 m), 3=F2 (GPIO14, 20/17 m), 4=F3 (GPIO13, 15/10 m), 5=GND.\n"
    "J2 = 5 pinow na J4 plytki XF-LPF-HF: 1..4 = F0..F3, 5 = GND.\n"
    "Kazdy kanal: GPIO -> R 1k -> baza BC547; emiter = GND; kolektor -> pin J4 (cewka 12 V do masy).\n"
    "GPIO HIGH = przekaznik ON (firmware FILTER_ACTIVE_LOW 0). Wszystkie masy wspolne z plytka filtra.\n"
    "Masa: symbole power:GND (J1.5, J2.5, 4x emiter BC547). Bazy: etykiety B0..B3 (zgodne z PCB)."
)
A('  (text "' + NOTE + '" (at 45.0 188.0 0)')
A('    (effects (font (size 1.5 1.5)))')
A('    (uuid ' + U("txt1") + ')')
A('  )')
A('')
A('  (sheet_instances')
A('    (path "/" (page "1"))')
A('  )')
A(')')

open(OUT, "w").write("\n".join(L) + "\n")
s2 = open(OUT).read()
bal = 0
for ch in s2:
    if ch == "(":
        bal += 1
    elif ch == ")":
        bal -= 1
print("sch zapisany; bilans nawiasow:", bal)
