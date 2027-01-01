# Driver filtrow XF-LPF-HF — 4× BC547

Płytka pomocnicza do sterownika 70 W SP9TNV: 4 tranzystory NPN (BC547) sterujące
cewkami przekaźników 12 V na płytce filtra XF-LPF-HF (J4). Jedna strona miedzi (B.Cu)
— strefę GND wypełnij w KiCad (klawisz **B**).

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

## Pliki
- `filtry_driver.kicad_sch` — schemat
- `filtry_driver.kicad_pcb` — PCB 50 × 45 mm, 1 strona (B.Cu)
- `make_filtry.py`, `make_filtry_sch.py` — generatory (odtwarzają pliki)
- footprinty: `../hf_pa.pretty/` (`PinHeader_1x05`, `R_10mm_H`, `BC547_TO92_V`)
