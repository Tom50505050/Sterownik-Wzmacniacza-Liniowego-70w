# Pełny opis pinów — sterownik HF PA 70 W (ESP32-32D / 32U, 38 pin)

Płytka **81 × 70 mm** (skrócona o 35 mm z prawej), 1 warstwa. Moduł ESP32 (2 × 19 pinów, raster 2,54 mm, odstęp rzędów 22,86 mm)
siedzi w gniazdach **J2** (lewy rząd) i **J3** (prawy rząd). Każdy pin ma 1:1 wyprowadzenie na
pad lutowniczy: **J4 = P1..P19** (odpowiadają J2 pin 1..19), **J5 = P20..P38** (odpowiadają J3 pin 1..19).

Schemat polaczen calego zestawu: `docs/schemat_polaczen.svg` / `docs/schemat_polaczen.png` (generator `tools/make_schematic_polaczen.py`, sieci weryfikowane wobec netlisty PCB).

**Wszystkie oznaczenia są nadrukiem (warstwa F.SilkS), nie miedzią**: przy każdej nóżce J2/J3 numer pinu
+ **nazwa jak na płytce ESP32** (J2: `3V3 EN VP VN IO34 IO35 IO32 IO33 IO25 IO26 IO27 IO14 IO12 GND IO13 D2 D3 CMD 5V`; 
J3: `GND IO23 IO22 TX RX IO21 GND IO19 IO18 IO5 IO17 IO16 IO4 IO0 IO2 IO15 D1 D0 CLK`) + skrót funkcji (np. `11 IO27 KEY`, `6 80M IO21`, `11 CAT-TX IO17`), numery padów `P1`…`P38` w nadruku między padem a gniazdem, 
oznaczenia elementów (`R1 10k`, `C1 100n`,
`R2 1k`, `Q1 BC547` z wyprowadzeniami `C` `B` `E`), złącza (`J1 ACC`, `J6 miniPA`, `J7 5V/GND`, `J8 CAT`, `J9 RTC ZS-042`),
`TX / RX / GND` przy padach CAT; zworki: **`ZW1 (drut) P31=IO16`** (V1 -> P31 = J3.12 = GPIO16, przy J8 CAT) i **`ZW2 (drut)`** (3V3-RTC_VCC). Warstwa miedzi (B.Cu) zawiera pady, ścieżki oraz lustrzane napisy
**`SP9TNV`**, **`XIEGU G90`** i **`Sterownik Wzmacniacza Liniowego 70W`** (czytelne z dolnej strony płytki);
reszta nadruku jest w `gerbers_hf_pa.zip` jako `hf_pa-F_Silkscreen.gto`.


## 1. J2 — lewy rząd (pady P1..P19)

| Pin | GPIO | Pad | Funkcja w projekcie | Uwagi |
|---|---|---|---|---|
| 1 | 3V3 | P1 | zasilanie 3,3 V | z modułu; enkoder/t FT VCC 3V3 (nie 5 V) |
| 2 | EN | P2 | reset modułu | można tu podłączyć TFT RST (domyślnie RST → 3V3) |
| 3 | GPIO36 (VP) | P3 | wolny (opcja RF_VOX) | **tylko wejście**, ADC1_CH0, brak pull-up |
| 4 | GPIO39 (VN) | P4 | wolny | **tylko wejście**, ADC1_CH3 |
| 5 | GPIO34 | P5 | enkoder **S2** (B) | tylko wejście; **10 kΩ do 3V3** (brak wewn. pull-up) |
| 6 | GPIO35 | P6 | enkoder **S1** (A) | tylko wejście; **10 kΩ do 3V3** |
| 7 | GPIO32 | P7 | rotka 2P4T **P0** / RS16 A0 | INPUT_PULLUP, aktywna do masy |
| 8 | GPIO33 | P8 | rotka 2P4T **P1** / RS16 A1 | INPUT_PULLUP |
| 9 | GPIO25 | P9 | rotka 2P4T **P2** / RS16 A2 | INPUT_PULLUP |
| 10 | GPIO26 | P10 | rotka 2P4T **P3** / RS16 A3 | INPUT_PULLUP |
| 11 | GPIO27 | P11 | **KEY_OUT** (TX) | → R2 1 kΩ → baza Q1 BC547 → J6 miniPA PTT |
| 12 | GPIO14 | P12 | **filtr F2 = 20/17 m** (K3) | + filtr 74HC595 LATCH (opcja) |
| 13 | GPIO12 | P13 | silnik RS16 **IN2** (tylko `BAND_SWITCH 0`) | **pin strapping (MTDI)** — uwaga przy starcie |
| 14 | GND | P14 | masa | wspólna z G90 i miniPA |
| 15 | GPIO13 | P15 | **filtr F3 = 15/10 m** (K4) | silnik IN1 tylko w `BAND_SWITCH 0` |
| 16 | GPIO9 (SD2) | P16 | **pamięć flash — NIE używać** | |
| 17 | GPIO10 (SD3) | P17 | **pamięć flash — NIE używać** | |
| 18 | GPIO11 (CMD) | P18 | **pamięć flash — NIE używać** | |
| 19 | 5V | P19 | 5 V z USB / VIN — **także J7.1** | zasilanie modułu; z tego pinu 5V na J7 (TFT/enkoder) |

## 2. J3 — prawy rząd (pady P20..P38)

| Pin | GPIO | Pad | Funkcja w projekcie | Uwagi |
|---|---|---|---|---|
| 1 | GND | P20 | **masa główna** (szyna 1,8 mm) | tu dochodzi Q1.E i GND złączy |
| 2 | GPIO23 | P21 | **TFT MOSI** (SDA) | TFT_eSPI |
| 3 | GPIO22 | P22 | **filtr F1 = 40 m** (K2) | + filtr 74HC595 CLK (opcja) |
| 4 | GPIO1 (TXD0) | P23 | UART0 TX — diagnostyka USB 115200 | **nie łączyć z G90** (tylko `SERIAL_DEBUG 1`) |
| 5 | GPIO3 (RXD0) | P24 | UART0 RX — diagnostyka | j.w. |
| 6 | GPIO21 | P25 | **filtr F0 = 80 m** (K1) | + filtr 74HC595 DATA (opcja) |
| 7 | GND | P26 | masa | |
| 8 | GPIO19 | P27 | enkoder **KEY** (przycisk) | INPUT_PULLUP; klik = tryb, hold 2 s = menu jasności |
| 9 | GPIO18 | P28 | **TFT SCLK** (SCK) | TFT_eSPI |
| 10 | GPIO5 | P29 | **TFT CS** | TFT_eSPI |
| 11 | GPIO17 | P30 | **CAT_TX** (ring) | → **J8.1**; COMM 3,5 mm ring, 19200 8N1 TTL 3,3 V |
| 12 | GPIO16 | P31 | **PTT_IN** (odczyt TX z G90) | ACC pin 1 → R1 10 kΩ → GPIO16 + C1 100 nF do GND; opcja licznika RF (`PIN_RF_TAP`) |
| 13 | GPIO4 | P32 | **TFT BL** (PWM jasności) | → 1 kΩ → NPN/MOSFET → BL |
| 14 | GPIO0 | P33 | przycisk **BOOT** | INPUT_PULLUP, zwiera do masy; pin strapping |
| 15 | GPIO2 | P34 | **TFT DC** (RS) | pin strapping — nie podciągać do 3V3 przy starcie |
| 16 | GPIO15 | P35 | **CAT_RX** (tip) | → **J8.2**; COMM 3,5 mm tip, TTL 3,3 V |
| 17 | GPIO8 (SD1) | P36 | **pamięć flash — NIE używać** | |
| 18 | GPIO7 (SD0) | P37 | **pamięć flash — NIE używać** | |
| 19 | GPIO6 (CLK) | P38 | **pamięć flash — NIE używać** | |

## 3. Złącza na płytce

| Ref | Pady | Net / pin | Opis |
|---|---|---|---|
| **J1** | JST XH 1x02, pady Ø2,0 (raster 2,54 mm, x = 100) | 1 = `ACC_PTT` (y 14), 2 = `GND` (y 16,54) | G90 ACC: pin 1 (PTT) i pin 7 (GND) |
| **J6** | JST XH 1x02, pady Ø2,0 (raster 2,54 mm, x = 100) | 1 = `PA_PTT` (y 30), 2 = `GND` (y 32,54) | PTT wzmacniacza miniPA (kolektor Q1 / emiter GND) |
| **J7** | JST XH 1x02, pady Ø2,0 (raster 2,54 mm, y = 60) | 1 = `5V` (x 76), 2 = `GND` (x 78,54) | zasilanie modułów zewnętrznych: TFT, enkoder (5V z J2 pin 19 = P19, GND z szyny; max ~300 mA) |
| **J8** | JST XH 1x03, pady Ø2,0 (raster 2,54 mm, x = 54) | 1 = `CAT_TX` (y 37,4), 2 = `CAT_RX` (y 39,94), 3 = `GND` (y 42,48) | G90 COMM 3,5 mm (CAT, opcja AUTO); PTT_IN krotko w dol (V1 przy J8) + zworka do P31 |
| **J9** | JST XH 1x04 (pady Ø2,0, raster 2,54 mm, y = 15,5) | 1 = `GND` (x 53,5), 2 = `RTC_VCC` (x 56,04), 3 = `J3_4` = SDA / GPIO1 (x 58,58), 4 = `J3_5` = SCL / GPIO3 (x 61,12) | **modul zegara RTC ZS-042 (DS3231 + AT24C32, I2C)**; VCC 3V3 przez zworke ZW2 z 3V3 (J2 pin 1 / P1); 3,3 V (modul ma pull-upy 4,7 k do VCC - nie zasilac z 5 V!) |
| **H1–H4** | otwory 2,6 mm | — | śruby M2,5, 5 mm od krawędzi |

## 4. Gniazdo ACC w G90 (8-pin mini-DIN) — co podłączamy

| Pin | Sygnał | Kierunek | U nas |
|---|---|---|---|
| 1 | PTT | we/wy (radio zwiera do L w TX) | **→ R1 10 kΩ → GPIO16** (J1.1) |
| 2 | BAND | wyjście 0,23–2,3 V | wolny (pasmo z CAT) |
| 3 | AF-IN | wejście audio | nie podłączać |
| 4 | AF-OUT | wyjście audio | nie podłączać |
| 5 | ALC | wejście ALC | nie podłączać |
| 6 | DATA-OUT | wyjście danych | nie podłączać |
| 7 | GND | masa | **GND** (J1.2) |
| 8 | +8 V | zasilanie akcesoriów | **nie podłączać** |

## 5. Gniazdo COMM 3,5 mm w G90 (CAT, opcja AUTO)

| Styk | Sygnał | Dokąd |
|---|---|---|
| tip (czubek) | TXD z G90 | **J8.2 → GPIO15** (`CAT_RX`, J3.16) |
| ring (pierścień) | RXD do G90 | **J8.1 → GPIO17** (`CAT_TX`, J3.11) |
| sleeve (tuleja) | masa | **J8.3 → GND** |

19200 8N1, TTL 3,3 V. Drugi koniec kabla: wtyk 3,5 mm TRS.

## 6. Płytka filtra XF-LPF-HF — złącze 5-pin (numeracja od dołu)

| Pin złącza | Pasmo | Przekaźnik | Sterowanie z płytki (pad) |
|---|---|---|---|
| 1 | 80 m | K1 | GPIO21 = J3 pin 6 = **P25** |
| 2 | 40 m | K2 | GPIO22 = J3 pin 3 = **P22** |
| 3 | 20/17 m | K3 | GPIO14 = J2 pin 12 = **P12** |
| 4 | 15/10 m | K4 | GPIO13 = J2 pin 15 = **P15** |
| 5 | GND | — | GND (wspólna) |

Zasilanie cewek: **+12 V** (z 13,8 V). LED-y sekcji (D1..D4 + R 1k2) są na płytce filtra,
równolegle do cewek — **nie są podłączone do GPIO ESP32**.

## 7. Moduły zewnętrzne — piny

| Moduł | Piny modułu | GPIO / pad |
|---|---|---|
| TFT 3,5" ILI9488 SPI | VCC, GND, CS, DC, RST, MOSI, SCK, BL | 3V3, GND, GPIO5 (P29), GPIO2 (P34), EN/3V3, GPIO23 (P21), GPIO18 (P28), GPIO4 (P32) |
| Enkoder (A/B/SW) | S1, S2, KEY, GND, 3V3 | GPIO35 (P6), GPIO34 (P5), GPIO19 (P27), GND, 3V3 (+ 2 × 10 kΩ do 3V3 na A/B) |
| Rotka 2P4T | P0..P3, COM | GPIO32/33/25/26 (P7/P8/P9/P10), COM → GND |
| RS16 (16 poz.) + silnik | A0..A3, silnik 2 piny | GPIO32/33/25/26, silnik → mostek H (IN1=GPIO13 P15, IN2=GPIO12 P13, tylko `BAND_SWITCH 0`) |
| Zasilanie | 13,8 V + GND | 5 V / 3V3 bierz z modułu ESP32 (P19 = 5V, P1 = 3V3) |

## 8. Piny, których nie ruszać

* **GPIO6..GPIO11** — pamięć flash modułu (SD0..SD3, CLK, CMD) — nigdy nie podłączać.
* **GPIO0, GPIO2, GPIO12, GPIO15** — piny strapping: stan przy starcie decyduje o trybie bootowania / napięciu flash.
  GPIO0 (BOOT) i GPIO2 (TFT DC) są w tym projekcie używane — nie podciągaj ich do 3V3 przy włączaniu zasilania.
* **GPIO34, GPIO35, GPIO36, GPIO39** — tylko wejścia (brak wyjścia i brak wewnętrznego pull-up).
* **GPIO1 / GPIO3** — UART0 (USB) — zostaw dla diagnostyki, nie łącz z G90.

## 9. Zestawienie firmware (`include/config.h`)

`PIN_TFT_CS 5`, `PIN_TFT_DC 2`, `PIN_TFT_RST -1`, `PIN_TFT_BL 4`,
`PIN_ENC_A 35`, `PIN_ENC_B 34`, `PIN_ENC_SW 19`,
`PIN_ROT_A..D 32/33/25/26`, `PIN_RS_A0..A3 32/33/25/26`,
`FILTER_GPIO_0..3 21/22/14/13`, `PIN_KEY_OUT 27`, `PIN_PTT_IN 16`,
`PIN_CAT_RX 15`, `PIN_CAT_TX 17`, `CAT_BAUD 19200`,
`PIN_MOTOR_IN1 13`, `PIN_MOTOR_IN2 12`, `PIN_BUTTON 0`,
`PIN_RF_VOX 36`, `PIN_RF_TAP 16`.

## Warstwy, zworka i grubosc ACC

* **Cala miedz jest na B.Cu** (dolna strona plytki, patrzac z gory): 71 segmentow, 95 padow, napis.
  F.Cu nie ma miedzi. Lokalizacje/numery pinow/symbole elementow = **nadruk F.SilkS na gorze**.
* **Ciecie 35 mm z prawej** (116 -> 81 mm): J1/J6 w **x=76**, J7 w (76; 60) i (78,54; 60), szyna GND w **x=78,54**, R1 w x=71, C1 w x=65, otwory montazowe po prawej w (76; 5) i (76; 65) - prawy gorny 0,5 mm od szyny GND. Lewa strona (J4 w x=6, otwory w x=5) bez zmian.
* **ACC_PTT (J1.1 -> R1): 2,0 mm** (bylo 1,2 mm).
* **PTT_ACC / PTT_IN + zworka ZW1** (dwie sieci na plytce, polaczone drutem): B.Cu (71;22) -> C1.1 (65;22) ->
  x=65 w dol do y=35 -> y=35 w lewo -> (50,5;35) -> (50,5;32,3) = **V1 (pole lutownicze Ø2,4 / otw. 0,8)** - krotko w dol miedzy pady J5 a zlacze J8
  (pas y=22 jest wolny dla J9.4 SCL - dlatego PTT schodzi nizej)
  (dawna trasa (62;22)-(62;39,94) usunieta, nie ma jej w miedzi).
  Sieć **PTT_ACC** = R1.2 + C1.1 + V1 (strona G90 ACC). Sieć **PTT_IN** = pad P31 (47,54; 39,94) = J5.12 =
  J3 pin 12 (GPIO16) (strona ESP32). **ZW1 (zworka)**: drut w izolacji V1 -> pad P31, ok. 6 mm.
  W KiCad ZW1 = footprint `hf_pa:Zworka_Drut` z `net_tie_pad_groups "1,2"` (dwa pady SMD na padach V1 i P31,
  bez wierceń) - kazda sieć jest w miedzi kompletna, wieęc DRC nie zgłasza „unconnected”.
  (W wariancie 22,86 mm: V1 = (48; 32,3), P31 = (45; 39,94).)
  (Na jednej warstwie nie da sie przejsc pod J8 - tamtedy idzie GND z J8.3; dlatego zworka.)
* Pady: naglowki J2/J3 i wyprowadzenia J4/J5 **Ø2,2 / otw. 1,0** (pin ESP32 wchodzi swobodnie),
  elementy Ø2,0 / 1,0, JST XH Ø2,0 / 0,9, V1 Ø2,4 / 0,8.
* Najmniejsza szczelina na plytce: **0,34 mm** (między sąsiednimi padami w rzędzie 2,54 mm).

## Napisy na plytce

* **XIEGU G90** - lewy gorny rog, nadruk (F.SilkS), start (12; 7,6) mm, wysokosc 2,4 mm.
* **Sterownik Wzmacniacza Liniowego 70W** - **miedz B.Cu** (dolna strona), srodek (40,5; 67,6) mm,
  wysokosc 2,8 mm, szerokosc 63,5 mm (11,4 -> 8,8..72,3 mm: margines 1,2 mm od otworow montazowych narożnikowych); w KiCad: gr_text na B.Cu o rozmiarze **2,14 mm** (czcionka stroke KiCad jest ~1,3x szersza od DejaVu,
  wiec przy 2,83 mm napis mialby 83 mm i wychodzil za plytke), w gerberze: `hf_pa-B_Cu.gbl`.
  Odleglosci: 1,32 mm od sciezki 5V (y = 63,5), 2,0 mm od dolnej krawedzi plytki.
* **Drukowanie masek (czarne = miedz, 300 dpi = 957 x 827 px = 81 x 70 mm, skala 100%):**
  - `pcb_1l_mirror_mask.png` jest JUZ lustrzana -> druk BEZ opcji "mirror"/"odbicie lustrzane";
  - jesli w drukarce wlaczasz "mirror" -> drukuj `pcb_1l_top_mask.png` (bez lustra);
  - oba daja ten sam efekt na plytce (lustro x2 = brak lustra -> zle!);
  - szablon wiercenia `pcb_1l_drill_mask.png` - lustrzany, druk jak maske (bez "mirror").
* **Maski 1:1 do termotransferu (czarne = miedz, 300 dpi = 957 x 827 px):**
  - `docs/pcb_1l_mirror_mask.png` / `.svg` - **miedz B.Cu lustrzana** (druk bez opcji "mirror"),
  - `docs/pcb_1l_top_mask.png` / `.svg` - to samo bez lustra (druk Z opcja "mirror"),
  - `docs/pcb_1l_drill_mask.png` / `.svg` - szablon wiercenia (lustrzany, jak miedz),
  - `docs/pcb_1l_silk_mask.png` / `.svg` - **nadruk gory** (F.SilkS, bez lustra).
* Pola lutownicze: J2/J3/J4/J5 Ø2,2 / otw. 1,0 mm; J1/J6/J7/J8 Ø2,0 / otw. 0,9 mm; V1 Ø2,4 / otw. 0,8 mm.
