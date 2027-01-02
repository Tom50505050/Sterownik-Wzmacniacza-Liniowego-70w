# Driver filtrow XF-LPF-HF — 4× BC547

Płytka pomocnicza do sterownika 70 W SP9TNV: 4 tranzystory NPN (BC547) sterujące
cewkami przekaźników 12 V na płytce filtra XF-LPF-HF (J4). Jedna strona miedzi (B.Cu).

**Masa (GND):** pełne drzewo ścieżek 0,6 mm — J1.5 → lewa krawędź → **szyna górna
(y = 6,0 mm)** → prawa krawędź → J2.5, plus pion między rezystorami (x = 17 mm) z 4
odgałęzieniami do emiterów Q1..Q4. Wszystkie 6 padów GND jest połączonych już bez
wypełniania strefy.
Dodatkowo na B.Cu jest strefa GND (net 13) — wypełnij ją w KiCad klawiszem **B**,
żeby dodać resztę miedzi (ekranowanie).

## Złącza
| złącze | pin | sygnał |
|---|---|---|
| J1 (z ESP32) | 1 | F0 — GPIO21 — 80 m |
| | 2 | F1 — GPIO22 — 40 m |
| | 3 | F2 — GPIO14 — 20/17 m |
| | 4 | F3 — GPIO13 — 15/10 m |
| | 5 | GND |
| J2 (na J4 filtra) | 1..4 | F0..F3 (kolektory) |
| | 5 | GND |

## Kanał
GPIO → R 1 kΩ → baza BC547; emiter → GND; kolektor → pin J4 (płytka ściąga cewkę do GND).

- GPIO **HIGH** = przekaźnik ON → firmware `FILTER_ACTIVE_LOW 0`.
- J3 płytki filtra: +12 V z linii 13,8 V (7812 / buck). Masy wspólne.
- BC547 (TO-92, płaską stroną do siebie, nóżki w dół): C – B – E.

## Schemat — masa i sieci
- masa: **symbole `power:GND`** (J1.5, J2.5 oraz 4× emiter BC547) — jedna sieć GND,
- bazy: etykiety **B0..B3** (tak samo nazwane na PCB), sygnały `F0..F3` i `OUT0..OUT3`,
- wszystkie masy wspólne: ESP32 (J1.5), emitery, J2.5 → złącze J4 płytki filtra.

## Pola lutownicze (łatwiejsze lutowanie)
| element | pad | wiertło | przerwa między padami |
|---|---|---|---|
| J1, J2 (PinHeader 1×05, raster 2,54 mm) | 1,9 mm | 1,0 mm | 0,64 mm |
| BC547 (TO-92, raster 2,54 mm) | 1,8 mm | 0,9 mm | 0,74 mm |
| R 1 kΩ (R_10mm_H, raster 10 mm) | 1,8 mm | 0,9 mm | — |

Wiersze kanałów co **7,4 mm** (płyta skrócona o 20 mm: 56 × 38 mm), kolumny: R w x = 17 mm,
BC547 w x = 29 mm, fan-in kolektorów co 2 mm (x = 43..49), fan-out GPIO co 1,1 mm (x = 6,2..9,5).
Złącza J1/J2 stoją **pionowo na bocznych krawędziach** (J1 x = 4, J2 x = 52) — dzięki temu
górna krawędź nie zajmuje 12 mm na złącza. Otwory montażowe M2,5 w górnych narożnikach
(3,2; 3,2) i (52,8; 3,2).

## Pliki
- `filtry_driver.kicad_sch` — schemat
- `filtry_driver.kicad_pcb` — PCB 56 × 38 mm, 1 strona (B.Cu)
- `make_filtry.py`, `make_filtry_sch.py` — generatory (odtwarzają pliki)
- footprinty: `../hf_pa.pretty/` (`PinHeader_1x05`, `R_10mm_H`, `BC547_TO92_V`)
