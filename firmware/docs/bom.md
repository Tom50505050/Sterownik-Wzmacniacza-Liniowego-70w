# Lista części (BOM) — płytka sterownika HF PA 70 W

Dotyczy płytki 1-stronnej **81 × 70 mm** (`hf_pa_controller.kicad_pcb` / `hf_pa_controller.kicad_sch`).
Refy zgodne ze schematem i KiCad.

## 1. Elementy lutowane na płytce

| Ref | Szt. | Wartość / element | Footprint na płytce | Uwagi |
|---|---|---|---|---|
| J1 | 1 | G90 ACC — **JST XH 1x02** (PTT, GND) | 2 × Ø2,0 / otw. 0,9 mm, raster **2,54 mm** | złącze JST XH 2-pin (XHP-2 + XH-2A) lub wlutuj przewody |
| J2 | 1 | gniazdo lub goldpin **1×19**, 2,54 mm | 19 × Ø2,2 / otw. 1,0 mm (pin 1 kwadrat) | lewy rząd ESP32 |
| J3 | 1 | gniazdo lub goldpin **1×19**, 2,54 mm | 19 × Ø2,2 / otw. 1,0 mm (pin 1 kwadrat) | prawy rząd ESP32; odstęp rzędów **22,86 mm** (900 mil) |
| J6 | 1 | miniPA — **JST XH 1x02** (PTT, GND) | 2 × Ø2,0 / otw. 0,9 mm, raster **2,54 mm** | złącze JST XH 2-pin (XHP-2 + XH-2A) lub wlutuj przewody |
| J7 | 1 | zasilanie **5 V / GND** — **JST XH 1x02** (dla TFT, enkodera, modułów) | 2 × Ø2,0 / otw. 0,9 mm, raster **2,54 mm** | 5V z J2 pin 19 (P19), GND z szyny; max ok. 300 mA (5V z modułu) |
| J8 | 1 | G90 COMM **CAT** — **JST XH 1x03** (TX, RX, GND) | 3 × Ø2,0 / otw. 0,9 mm, raster **2,54 mm** (x=54, y=37,4 / 39,94 / 42,48) | opcja AUTO: tip=GPIO15 (CAT_RX, J3.16), ring=GPIO17 (CAT_TX, J3.11), sleeve=GND; 19200 8N1 |
| J9 | 1 | **modul zegara RTC ZS-042** (DS3231 + AT24C32, I2C) — **JST XH 1x04** | 4 × Ø2,0 / otw. 0,9 mm, raster **2,54 mm** (y=15,5; x=53,5 / 56,04 / 58,58 / 61,12) | 1=GND (szyna), 2=VCC 3V3 (zworka ZW2 z J2 pin 1), 3=SDA=GPIO1 (J3.4 / TX0), 4=SCL=GPIO3 (J3.5 / RX0); GPIO1/3 = UART0 - nie uzywac monitora USB razem z RTC |
| R1 | 1 | **10 kΩ** 0,25 W | `R_10mm` (pady 10 mm) | ACC PTT → GPIO16 (J3 pin 12) |
| R2 | 1 | **1 kΩ** 0,25 W | `R_10mm_180` (pady 10 mm, obrócony 180°) | GPIO27 (J2 pin 11) → baza Q1 |
| C1 | 1 | **100 nF** ceramiczny 50 V (X7R) | `C_5mm` (pady 5 mm) | filtr PTT_ACC (strona V1) do GND |
| Q1 | 1 | **BC547** (TO-92, C-B-E) | 3 × Ø2,0 / otw. 1,0 mm, raster 2,54 mm | klucz PTT miniPA; **2N2222 ma E-B-C — nie mylić** |
| H1–H4 | 4 | śruba **M2,5** + nakrętka lub dystans 5 mm | otwór 2,6 mm NPTH | otwory 5 mm od krawędzi |
| J4, J5 | — | pady lutownicze (P1…P19, P20…P38) | 38 × Ø2,2 / otw. 1,0 mm | **nie są elementami** — lutujesz przewody / goldpiny; 1:1 z J2/J3 |

| **V1** | 1 | **pole lutownicze z miedzi** (sieć PTT_ACC; symbol V1 w schemacie) | pad **Ø2,4 / otwór 0,8 mm** | koniec drutu zworki ZW1 (strona G90 ACC) |
| **ZW1** | 1 | **zworka - drut w izolacji** (symbol ZW1 w schemacie; na PCB footprint `hf_pa:Zworka_Drut` z `net_tie_pad_groups`, pady SMD na V1 i P31, bez wierceń) | lutowany: pad V1 (Ø2,4) - pad P31 (Ø2,2) | łączy sieć **PTT_ACC** (V1: R1.2 + C1.1) z **PTT_IN** (P31 = J5.12 = J3 pin 12 = GPIO16); ok. 6 mm; DRC nie zgłasza „unconnected” |
| **ZW2** | 1 | **zworka - drut w izolacji 4,8 mm** (symbol ZW2 w schemacie; footprint `hf_pa:Zworka_Drut_4mm` z `net_tie_pad_groups`, pady SMD 2,2 mm w (50,14; 6,6) i (50,14; 11,4), bez wierceń) | 3V3 -> RTC_VCC (J9.2) | przenosi 3,3 V nad szyna GND (x=50,14); DRC nie zglosi „unconnected” |

Razem do wlutowania: **9 elementów (w tym zworka ZW1) + 4 śruby** + 4 złącza JST XH (3× XH-2A na J1/J6/J7, 1× XH-3A na J8) + 4 wtyki (plus ew. goldpiny w pady J4/J5).

## 1a. LED sekcji filtra — na płytce filtra XF-LPF-HF (NIE na PCB sterownika)

Pola lutownicze diod są na płytce filtra dolnoprzepustowego. **Nie podłączać diod do GPIO ESP32.**
Każda dioda jest równolegle do cewki przekażnika 12 V (K1..K4), przez rezystor 1,2 kΩ:

| Ref | Szt. | Element | Sekcja | Podłączenie na płytce filtra |
|---|---|---|---|---|
| D1 + R3 | 1 kpl | LED 3 mm + 1,2 kΩ 0,25 W | F0 80 m (K1) | +12 V → R3 → D1 → wyjście sterowania K1 (drugi koniec cewki) |
| D2 + R4 | 1 kpl | LED 3 mm + 1,2 kΩ 0,25 W | F1 40 m (K2) | +12 V → R4 → D2 → wyjście sterowania K2 |
| D3 + R5 | 1 kpl | LED 3 mm + 1,2 kΩ 0,25 W | F2 20/17 m (K3) | +12 V → R5 → D3 → wyjście sterowania K3 |
| D4 + R6 | 1 kpl | LED 3 mm + 1,2 kΩ 0,25 W | F3 15/10 m (K4) | +12 V → R6 → D4 → wyjście sterowania K4 |

Prąd LED ok. 8 mA: (12 V − 2 V)/1,2 kΩ. Dioda świeci, gdy dana sekcja jest załączona.
Sterowanie cewek (nie LED): GPIO21/22/14/13 przez driver, wyprowadzone na pady kontrolera
P25 (80 m), P22 (40 m), P12 (20/17 m), P15 (15/10 m).

## 2. Moduły podłączane do płytki (nie wchodzą na PCB)

| Element | Szt. | Podłączenie / uwagi |
|---|---|---|
| **ESP32-32D** lub **ESP32-32U** (38 pin, 2×19, 2,54 mm) | 1 | wtykany w J2/J3 |
| TFT **3,5″ ILI9488 SPI** 480×320 | 1 | CS=5, DC=2, MOSI=23, SCLK=18, BL=4, RST→EN/3V3, MISO wolny |
| Enkoder obrotowy z przyciskiem (A/B/SW) | 1 | S1=35, S2=34 (pull-up 10 k do 3V3), SW=19 |
| Przełącznik obrotowy 4-poz. **2P4T** (rotka) | 1 | P0..P3 = 32/33/25/26 (aktywne do masy) |
| Zestaw filtrów **XF-LPF-HF** (4 przekażniki SRD-12VDC + 4 dławiki, 12 V) | 1 | K1..K4 = 21/22/14/13; bez tranzystorów na płytce dodaj driver (ULN2003 albo 4× NPN + 1 k) lub 74HC595 |
| **RS16** (16-poz.) + silnik DC + mostek H (L298N/TB6612) | 1 kpl | opcja `BAND_SWITCH 0`; IN1/IN2 = 13/12 |
| Zasilacz 13,8 V + stabilizator 5 V / 3,3 V | 1 | wspólna masa z G90 i miniPA |
| Przewody, koszulki, taśma do TFT | — | — |

## 3. Zamiennik / uwagi

* Q1: **BC547** (C-B-E) — może być BC548/BC549, 2N3904 w układzie E-B-C (nóżki trzeba skrzyżować) lub 2N2222 (E-B-C w obudowie TO-92).
* R1/R2: dowolne 0,25 W (ośowe, pady co 10 mm — nóżki zegnij lub użyj rezystora 0,5 W).
* C1: ceramiczny 100 nF/50 V — może być też foliowy 100 nF.
* J2/J3: najlepiej **żeńskie gniazda 1×19** (moduł ESP32 ma goldpiny) albo goldpin 1×19 męski, jeśli moduł ma gniazda.
* Diody/ochrona: opcjonalnie 1N4148 równolegle na J1 (PTT–GND) i TVS/1N5819 na wejściu ACC.

## 4. Modele 3D w KiCad

W `hf_pa_controller.kicad_pcb` sa juz przypisane modele 3D z biblioteki standardowej KiCad
(widoczne w **Widok → Przegladarka 3D**, klawisz `Alt+3`):

| Ref | Model 3D |
|---|---|
| J2, J3 | `Connector_PinHeader_2.54mm.3dshapes/PinHeader_1x19_P2.54mm_Vertical.w3d` (obrot 180°, offset na pin 1) |
| R1, R2 | `Resistor_THT.3dshapes/R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal.w3d` (obrot 90°) |
| C1 | `Capacitor_THT.3dshapes/C_Disc_D5.0mm_W2.5mm_P5.00mm.w3d` (obrot 90°) |
| Q1 | `Package_TO_SOT_THT.3dshapes/TO-92_Inline.w3d` |

Złącza J1/J6/J7/J8 (JST XH), pady J4/J5 i otwory M2,5 celowo nie maja modeli 3D.

Sciezka w pliku: `${KICAD7_3DMODEL_DIR}/...`. Jesli masz KiCad 8 lub 9 i modele sie
nie pokazuja, podmien w `hf_pa_controller.kicad_pcb` `KICAD7` na `KICAD8` / `KICAD9`
(albo ustaw sciezke w Preferencje -> Konfiguruj sciezki).

## 5. Plik CSV

`docs/bom_hf_pa.csv` — te same dane w formacie do importu (Excel / JLCPCB / Mouser).
