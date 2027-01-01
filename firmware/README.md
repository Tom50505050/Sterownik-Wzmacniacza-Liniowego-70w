# Sterownik liniowego wzmacniacza mocy HF ~70 W

> **Aktualny stan projektu (2026):** ekrany TFT (wskazówka „WYST. 1–5 W”, okno
> INFORMACJE po obrocie enkodera, ustawienia z łukowym wskaźnikiem temperatury
> DS3231), panel WWW z kafelkami + konfiguracja WiFi + OTA, płytka
> `kicad/filtry_driver` oraz aktualny pinout opisuje główny
> [README](../README.md). Część poniższa opisuje starszą wersję firmware
> (RS16 + 74HC74/74HC595) i zostaje jako dokumentacja historyczna.

Firmware dla **liniowego wzmacniacza mocy HF (SSB / AM / CW, 3,5-30 MHz)**
do wspolpracy z transceiverem (np. **Xiegu G90**) pracujacym jako driver.
Podglad ekranu: `mockup.png` (RX, CAT) i `mockup_tx.png` (TX, ~58 W).
Galeria wszystkich ekranow: `docs/gallery.png` (`tools/make_gallery.py`).

Funkcje:
* wyswietlacz TFT **3.5" ILI9488 SPI** (ESP32, tryb poziomy 480x320),
* ekran powitalny po starcie (patrz `docs/splash.png`): pionowy gradient,
  linijka pasm KF 3,5-28 MHz, **WZMACNIACZ LINIOWY**, pod tytulem zielony
  napis **`DO XIEGU G90`**, znak **SP9TNV** w podswietlonej pigulce
  (FreeSansBold24pt), panel oscyloskopu z dwiema sinusoidami (animowane
  rysowanie fali ~0,5 s), podpis `XF-LPF-HF | RS16 | CAT G90` i dolny pasek
  z wersja firmware (`FW_VERSION`, domyslnie `1.0`) oraz zegarem;
  czas `SPLASH_MS` (2500 ms, `0` = wylaczony),
* przelacznik pasm **RS16** (16 pozycji) z napedem silniczkiem DC
  i **automatycznym przelaczaniem pasm** (po zmierzonej czestotliwosci),
* zestaw filtrow **XF-LPF-HF** przelaczany rejestrem 74HC595,
* **brak pomiarow** (SWR/ALC/HV/TEMP) - kod pomiarowy, alarmy i biblioteki
  DallasTemperature/OneWire usuniete z projektu (mniej flash/RAM),
  piny ADC 34/35/36/39 sa wolne,
* przycisk: krotkie = tryb SSB <-> AM (SSB = LSB ponizej 10 MHz / USB
  powyzej 10 MHz, wg pasma - CW usuniete), dlugie = AUTO/MANUAL.

## Budowa

### Sposob dzialania trybu AUTO
W trakcie nadawania sygnal z driviera (G90) jest pobierany przez sondę,
ograniczony i liczony przez licznik impulsow ESP32 (PCNT). Z pomiaru
czestotliwosci wyznaczane jest pasmo, po czym:
1. rejestr 74HC595 przelacza wlasciwy filtr XF-LPF-HF (natychmiast),
2. silniczek DC obraca przelacznik RS16 na pozycje tego pasma.

Pozycja RS16 jest odczytywana z 4-bitowego enkodera (BCD). Silnik i kod
pozycji tworza petle sprzezenia - silnik kreci sie do chwili trafienia
w czolowa pozycje. Reczne przekrecenie RS16 wylacza tryb AUTO na 10 s
(obejscie reczne).

## Reset wyswietlacza (TFT RST)

Modul ILI9488 ma pin **RST** (RESET). W firmware (`platformio.ini`):
`TFT_RST=-1` — TFT_eSPI nie steruje resetem z GPIO, wiec RST trzeba
podlaczyc sprzetowo. Trzy warianty:

1. **RST -> EN (zalecany)** — pin RST modulu do pinu **EN** plytki ESP32
   (albo przycisku RESET). Wyświetlacz resetuje sie razem z ESP32: po
   wlaczeniu zasilania, po resecie EN i po wgraniu firmware. Nic nie
   zmieniasz w kodzie, zero dodatkowych GPIO.
2. **RST -> 3V3** — dziala przy starcie z zimnego zasilania; ale gdy ESP32
   zresetuje sie bez odlaczenia zasilania (reset przyciskiem EN, wgranie
   firmware, watchdog), TFT moze zostac w starym stanie (bialy ekran /
   zamrozone obrazki). Wtedy uzyj wariantu 1 albo 3.
3. **RST z GPIO (reset programowy)** — wymaga wpisania pinu w
   `platformio.ini`: `-D TFT_RST=XX` (wtedy TFT_eSPI sam wykona reset w
   `tft.init()`). Wolne piny nadajace sie na wyjscie:
   * **GPIO1 (TX0)** — dziala, ale tracisz `SERIAL_DEBUG` (ustaw 0);
   * **GPIO16** — dopiero po przeniesieniu `PTT_IN` na GPIO36/39 (tylko
     wejscia — dodaj pull-up 10 k do 3V3);
   * **GPIO12 — NIE zalecane**: to pin strapping (MTDI), a RST modulu jest
     podciagniety do 3V3 → ESP32 przy resecie wybralby 1,8 V dla flash
     i nie wystartuje.

Uwaga: **nie** podlaczaj RST do GPIO4 (PWM podswietlenia) ani do GPIO19
(KEY enkodera) — te piny sa zajete.

## Schemat polaczen (wizualny)

* `docs/wiring_photo.svg` / `docs/wiring_photo.png` - schemat ze zdjeciami (duze zdjecia plytek, piny na krawedziach zdjec,
  przewody od zdjecia do zdjecia): ESP32 DevKit, TFT ILI9488, filtr XF-LPF-HF,
  rotka, schemat miniPA,
  generator: `tools/make_wiring_photos.py`,
* `docs/wiring.svg` / `docs/wiring.png` - czysty schemat wektorowy,
  generator: `tools/make_wiring.py`,
* `docs/wariant_22.86mm.kicad_pcb` / `docs/wariant_22.86mm_gerbers.zip` / `docs/wariant_22.86mm_pcb.png` / `docs/wariant_22.86mm_mirror_mask.png` - ten sam uklad plytki dla modulow ESP32 z **rozstawem rzedow 22,86 mm (900 mil)**; wersja glowna ma **25,4 mm (1000 mil)** jak ESP32-DevKitC V4 (wymiar z rysunku Espressif: rzedy 25,4 mm, raster 2,54 mm, 19 pinow = 48,26 mm, plytka modulu 27,94 mm).
* `docs/schemat_polaczen.svg` / `docs/schemat_polaczen.png` - **schemat polaczen calej plytki 81 x 70 mm**:
  J2/J3 (ESP32) + pady P1..P38, zlacza J1/J6/J7/J8/J9 (J9 = RTC ZS-042), R1/C1/R2/Q1/V1, TFT TN3.5 ILI9488,
  XF-LPF-HF, RS16, enkoder, zasilanie; na dole tabela wszystkich 41 sieci z netlisty KiCad,
  generator: `tools/make_schematic_polaczen.py` (sprawdza sieci wzgledem `hf_pa_controller.kicad_pcb`),
* `docs/pcb_1l.svg` / `docs/pcb_1l.png` - **layout plytki JEDNOWARSTWOWEJ** (sciezki 1,2 mm, GND 1,8 mm, miedz: SP9TNV + XIEGU G90 + napis opisu, nadruk: numery pinow; wszystkie 38 pinow
  ESP32 wyprowadzone na pady P1..P19 / P20..P38, bez zlacz,
  bez przelotek): pady lutowane ACC/miniPA/5V, R_IN 10 k + C1 100 nF, R_B 1 k + Q1 BC547,
  szyna GND gora+prawa krawedz, TP1..TP4, keepout anteny; generator: `tools/make_pcb.py`,
* `docs/pcb_layout.svg` / `docs/pcb_layout.png` - layout plytki 2-warstwowej (wariant z wylewka GND):
  TOP sygnaly, BOTTOM wylewka GND): ESP32 2x19, R_IN 10 k + C1 100 nF (ACC -> GPIO16),
  R_B 1 k + Q1 BC547 (GPIO27 -> PTT miniPA), zlacza J1/J2/J3, TP1..TP4, keepout anteny,
  generator: `tools/make_pcb.py`,
* `docs/pcb_1l_fusion_mirror.dxf` - **wersja lustrzana DXF** (miedz od spodu, X -> 81-X,
  teksty z ekstruzja 0,0,-1 = lustro), `docs/pcb_1l_fusion_mirror.svg` - podglad lustrzany,
* `docs/pcb_1l_mirror_mask.svg` / `docs/pcb_1l_mirror_mask.png` - **czarno-biala maska
  miedzi 1:1 do termotransferu** (lustrzana, 300 dpi = 957 x 827 px = 81 x 70 mm,
  pady pelne, czarne = miedz), `docs/pcb_1l_mirror.png` - kolorowy podglad lustrzany,
* `docs/pcb_1l_top_mask.svg` / `docs/pcb_1l_top_mask.png` - ta sama maska F **bez lustra**
  (do druku z wlaczona opcja "mirror" w drukarce),
* `docs/pcb_1l_drill_mask.svg` / `docs/pcb_1l_drill_mask.png` - **szablon wiercenia 1:1**
  (99 otworow, lustrzany - ta sama orientacja co `pcb_1l_mirror_mask`, druk bez "mirror"),
* `docs/pcb_1l_print_check.png` + `tools/check_print.py` - kontrola wydruku: maska
  obrocona lustrzanie porownana z padami i sciezkami PCB (95/95 padów, 1704/1704 punkty
  sciezek, skala 2,540 mm); dwukrotne lustro = tylko 19/95 padów,
* `docs/pcb_1l_silk_mask.svg` / `docs/pcb_1l_silk_mask.png` - **maska nadruku gory** (F.SilkS, bez lustra),
  `docs/pcb_1l_mirror.png` - kolorowy podglad lustrzany;
* DXF: warstwa `NADRUK` to nadruk (silk) - w DXF jako tekst/obrysy; miedz to tylko pady+sciezki. Teksty na
  na wielokaty (kontury liter) na warstwie `MIEDZ_NAPISY`, wiec Fusion 360 widzi je
  jako krzywe; uklad wspolrzednych DXF: Y w gore (plytka poprawnie zorientowana),
* DXF rozdzielone na warstwy (Fusion 360 czesto wrzuca caly DXF do JEDNEGO szkicu
i nie pokazuje warstw - wtedy wstawiamy osobne pliki, kazdy = osobny szkic):
  `docs/pcb_1l_obrys.dxf` (OBRYS + OTWORY), `docs/pcb_1l_miedzi.dxf`
  (MIEDZ_SCIEZKI + MIEDZ_PADY + MIEDZ_NAPISY), `docs/pcb_1l_miedzi_mirror.dxf`
  (to samo w lustrze), `docs/pcb_1l_montaz.dxf` (MONTAZ + ANTENA_KEEPOUT),
* **KiCad 7+ (projekt):**
  - `docs/hf_pa_controller.kicad_sch` - schemat ideowy A3: J2/J3 (ESP32-32D/32U, 2 x 19 pin),
    J4/J5 (pady lutownicze 1:1), J1 (G90 ACC), J8 (G90 COMM CAT: TX/RX/GND), J7 (5V/GND), J6 (miniPA),
    J9 (zegar RTC ZS-042 / DS3231: GND, VCC 3V3, SDA=GPIO1, SCL=GPIO3), ZW2 (zworka 3V3 nad szyna GND),
    J1/J6/J7/J8 = złącza JST XH raster 2,54 mm (pad Ø2,0 / otw. 0,9 mm), J2/J3/J4/J5 = pady Ø2,2 / otw. 1,0 mm,
    R1 10k, C1 100 nF, R2 1k, Q1 BC547,
    etykiety sieci: GND, ACC_PTT, PTT_ACC, PTT_IN, CAT_TX, CAT_RX, GPIO27, BASE, PA_PTT, J2_1..J2_19, J3_2..J3_19;
    diody LED sekcji filtra XF-LPF-HF: D1..D4 + R3..R6 1k2 sa NA PLYTCE FILTRA
    (rownolegle do cewek przekaznikow 12 V K1..K4) - NIE podlaczac ich do GPIO ESP32;
  - `docs/hf_pa_controller.kicad_pcb` - plytka 81 x 70 mm (skrocona o 35 mm z prawej), **1 warstwa miedzi = B.Cu (dolna strona)** + nadruk F.SilkS (gorna strona), 18 footprintow (w tym V1 - pole lutownicze, ZW1 - zworka V1-P31 / net tie)
    (J2/J3/J4/J5 po 19 padow, R1/C1/R2, Q1 TO-92, J1 ACC, J8 CAT (TX/RX/GND), J7 5V/GND, J6 miniPA,
    4 x M2.5 NPTH), 71 segmentow B.Cu, 0 przelotek, 1 zworka ZW1 (V1-P31), 42 sieci (te same nazwy co w schemacie); schematic ma dodatkowo
    9 sieci plytki filtra: +12V, FILT_K1..FILT_K4 i LED_F0..LED_F3 (cewki + LED
    na plytce filtra, poza PCB sterownika)
    (te same nazwy co w schemacie); oznaczenia (numery i opisy pinow, C/B/E przy Q1, R1/C1/R2/Q1, zlacza) jako `gr_text` na **F.SilkS** (gora); miedz na **B.Cu** (dol): sciezki, pady i napisy **SP9TNV**, **XIEGU G90**, **Sterownik Wzmacniacza Liniowego 70W** (`gr_text` na B.Cu **w lustrzanym odbiciu** - `justify ... mirror` - czytelne z dolnej strony plytki; regula DRC `nonmirrored_text_on_back_layer` ustawiona na error w `.kicad_pro`);
  - `docs/hf_pa_controller.kicad_pro` - plik projektu (otworz w KiCad: Projekt -> Otworz)
  - `docs/fp-lib-table` + `docs/hf_pa.pretty/*.kicad_mod` - biblioteka footprintow plytki („hf_pa”,
    ${KIPRJMOD}/hf_pa.pretty) - potrzebna, zeby DRC nie zglaszal braku biblioteki footprintow
  - DRC (KiCad 8/9, raport `Sprawdź projekt`): **0 bledow**, 0 niepolaczonych padow
    (zworka ZW1 = net tie), zostaja tylko ostrzezenia kosmetyczne (brak bibliotek 3D itp.)
  - `docs/schematic_preview.png` - podglad schematu
  - `docs/bom.md` + `docs/bom_hf_pa.csv` - lista czesci (BOM) do plytki i modulow zewnetrznych
- `docs/PINOUT.md` - pelny opis pinow (J2/J3 + pady P1..P38, J1 ACC, J8 CAT, J9 RTC ZS-042, J6 miniPA, filtr 5-pin)
  - `docs/pcb_3d_preview.png` - podglad izometryczny z elementami (generator: `tools/make_3d_preview.py`)
  - modele 3D w `.kicad_pcb` (KiCad View -> 3D Viewer): J2/J3 - PinHeader_1x19_P2.54mm_Vertical,
    R1/R2 - R_Axial_DIN0207_L6.3mm_D2.5mm_P10.16mm_Horizontal, C1 - C_Disc_D5.0mm_W2.5mm_P5.00mm,
    Q1 - TO-92_Inline (biblioteka standardowa KiCad, `${KICAD7_3DMODEL_DIR}`).
    KiCad 8/9: podmien `KICAD7_3DMODEL_DIR` na `KICAD8_3DMODEL_DIR` / `KICAD9_3DMODEL_DIR`
    w `docs/hf_pa_controller.kicad_pcb` gdyby modele nie chcialy sie pokazac.
  - generatory: `tools/make_kicad_sch.py` (schemat), `tools/make_kicad.py` (PCB + Gerber),
    `tools/render_kicad_sch.py` (podglad), `tools/make_pcb.py` + `tools/make_fusion.py` (geometria),
* **Gerber+Excellon:** `docs/gerbers_hf_pa.zip` (`hf_pa-F_Cu.gtl`, `hf_pa-Edge_Cuts.gm1`,
  `hf_pa.drl`) - gotowe do zamowienia w JLCPCB/PCBWay (1 warstwa),
* `docs/pcb_1l_fusion.dxf` (1:1, mm, R12) + `docs/pcb_1l_fusion.svg` (1:1 w mm)
  - import do Fusion 360: warstwy DXF: OUTLINE, HOLES, MIEDZ_SCIEZKI (1,2 / 1,8 mm),
  COPPER_PAD, COPPER_TEXT (napis SP9TNV + oznaczenia), ASSEMBLY, KEEPOUT;
  w Fusion 360 (PL): Wstaw > Wstaw DXF/DWG (lub Utworz szkic > Wstaw > Wstaw SVG),
  jednostki mm, skala 1:1; generator: `tools/make_fusion.py`,
* **Fusion 360 po polsku - import 1:1 krok po kroku**:
  1. zakladka **Ksztalt** (Design) -> menu **Wstaw** -> **Wstaw DXF/DWG**
     -> `docs/pcb_1l_fusion.dxf` (albo: **Utworz szkic** -> **Wstaw** -> **Wstaw SVG**
     -> `docs/pcb_1l_fusion.svg`);
  2. w oknie: **Jednostki: mm (milimetry)**, **Skala: 1,0** (1:1), **Obrot: 0**, polozenie - wybierz punkt;
  3. na liscie **Warstwy** zostaw: OBRYS, OTWORY, MIEDZ_SCIEZKI, MIEDZ_PADY, MIEDZ_NAPISY,
     MONTAZ, ANTENA_KEEPOUT (mozesz odznaczyc DOK);
  4. **OK** - warstwy wchodza jako szkice wg nazw; do obrobki zaznacz `MIEDZ_*`
     -> **Wyciagniecie** (0,035 mm) albo **Wycinanie** (Cut).
* `docs/schematic_ideowy.svg` / `docs/schematic_ideowy.png` - schemat ideowy:
  R1 10 k + C1 100 nF na wejsciu ACC PTT -> GPIO16 oraz R2 1 k +
  Q1 BC547 (driver PTT miniPA z GPIO27), generator: `tools/make_schematic_ideowy.py`,
* `docs/wiring_acc_ptt.svg` / `docs/wiring_acc_ptt.png` - schemat
  kluczowania z G90 ACC PTT (pin 1) -> GPIO16, GPIO27 -> Q1 BC547 ->
  PTT miniPA, CAT na GPIO15/17, generator: `tools/make_acc_ptt_wiring.py`,
* `docs/wiring_cat.svg` / `docs/wiring_cat.png` - podlaczenie CAT: G90 COMM 3,5 mm
  (tip = TXD -> J8.2 -> GPIO15, ring = RXD -> J8.1 -> GPIO17, sleeve = GND -> J8.3),
  generator: `tools/make_cat_wiring.py`,
* `docs/wiring_bands.svg` / `docs/wiring_bands.png` - pasma: XF-LPF-HF (F0..F3 -> GPIO21/22/14/13)
  i przelacznik 4-poz. / RS16 (GPIO32/33/25/26), generator: `tools/make_bands_wiring.py`,
* `docs/wiring_encoder.svg` / `docs/wiring_encoder.png` - pinout enkodera EC11/KY-040
  (A 35, B 34 + 10 k do 3V3, KEY 19, VCC 3V3), generator: `tools/make_encoder_wiring.py`,
* `docs/wiring_tft.svg` / `docs/wiring_tft.png` - pinout TFT ILI9488 3,5" -> ESP32
  (CS 5, DC 2, MOSI 23, SCLK 18, BL 4, RST/MISO wolne), generator: `tools/make_tft_wiring.py`,
* `docs/wiring_cat_plug.svg` / `docs/wiring_cat_plug.png` - rysunek wtyku 3,5 mm TRS
  (tip / ring / sleeve -> piny J8) z kontrola miernikiem, generator: `tools/make_cat_plug_wiring.py`,
* `docs/wiring_rf_vox.svg` / `docs/wiring_rf_vox.png` - wariant zapasowy
  z detektora RF (VOX RF, GPIO36 ADC), generator: `tools/make_rf_vox_wiring.py`,
* caly kod zrodlowy do przegladania: `docs/kod.html` (archiwum: `docs/kod_hf_pa_controller.zip`),
* wszystkie schematy w jednym miejscu: `docs/schematy.html`,
* podglad: `docs/index.html`; zdjecia w `docs/img/` (zrodla i licencje:
  `docs/img/CREDITS.txt`).

## Przypisanie pinow (ESP32-32D/U, zlacza 2x19 = 38 pinow)

| Funkcja            | Pin      | Uwagi                          |
|--------------------|----------|--------------------------------|
| TFT CS / DC        | 5 / 2    | TFT_eSPI                        |
| TFT MOSI / SCLK    | 23 / 18  | TFT_eSPI                        |
| TFT RST            | EN (lub 3V3) | `TFT_RST=-1` — patrz "Reset wyswietlacza" |
| Enkoder S1 / S2    | 35 / 34  | INPUT + pull-up 10 k do 3V3; VCC modulu -> 3V3 (NIE 5 V) |
| Enkoder KEY (SW)   | 19       | INPUT_PULLUP, KEY -> GND; hold 2 s = menu jasnosci |
| Rotka 4-poz. P0..P3| 32/33/25/26 | INPUT_PULLUP, aktywna -> masa |
| Silnik IN1 / IN2   | 13 / 12  | tylko BAND_SWITCH 0 (RS16)       |
| Filtr K1..K4       | 21 / 22 / 14 / 13 | 4 przekazniki, aktywny HIGH |
| TFT BL (PWM jasnosci)| 4       | `PIN_TFT_BL 4` -> 1k -> NPN/MOSFET -> BL |
| Wolne (tylko wej.) | 36/39    | brak pomiarow (ADC)             |
| PTT_IN (klucz/stopka)| 16      | INPUT_PULLUP, aktywna LOW (`PTT_ACTIVE_LOW 1`) |
| RF_TAP (PCNT/TX)   | 16       | tylko `RF_COUNTER 1` (domyslnie 0 - brak sondy) |
| CAT RX / TX        | 15 / 17  | TTL 3,3 V z G90 (19200 8N1)     |
| KEY_OUT (TX)       | 27       | przel. T/R + polaryzacja PA     |
| Przycisk (BOOT)    | 0        | masa, INPUT_PULLUP              |

Filtr LPF jest sterowany **osobnymi pinami** (po jednym na przekaznik K1..K4).
Piny `FILTER_GPIO_0..3` ustawiasz w `config.h` (domyslnie 21/22/14/13).
GPIO13 jest wolne, bo w trybie rotki silnik RS16 nie jest uzywany.
Piny 1/3 (UART0) ida do **J9 = RTC ZS-042** (I2C, `RTC_ENABLE 1`), dlatego
`SERIAL_DEBUG 0` domyslnie — `SERIAL_DEBUG 1` wymaga `RTC_ENABLE 0`.
W `platformio.ini` ustawiono `TFT_MISO=-1` i `TFT_RST=-1` (MISO ekranu
zostaw niepodlaczone, RST -> EN albo 3V3 — patrz nizej).
Enkoder A/B jest na **GPIO35/34** - to piny tylko-wejsciowe bez wewnetrznego
pull-up, dlatego dodaj **zewnetrzne 10 k do 3V3** na A i B
(`ENC_EXT_PULLUP 1` -> firmware ustawia `INPUT`, nie `INPUT_PULLUP`).
Dzieki temu **GPIO4 i 19 sa wolne**: GPIO4 to PWM podswietlenia BL,
GPIO19 pozostaje niewykorzystany.

Wszystkie piny definiuje sie w `include/config.h` - mozesz je dowolnie
przypisac do swojej plytki.

### Czesc pomiarowa RF (licznik czestotliwosci)
Odczep z obwodu INPUT wzmacniacza podlacz do limitera (np. dwa diody
Schottky 1N4148 przeciwrownolegle + bramka/komparator 74HC14), potem przez
**preskaler podzialu :64** (np. 74HC393 polaczony jako licznik 6-bitowy,
lub kosci MB506/U627BS) do pinu **16** (`PIN_RF_TAP`).  `FREQ_DIVIDER=64`.

Jesli sygnal podlaczysz bez preskalera (`FREQ_DIVIDER=1`), zmniejsz tez
`FREQ_GLITCH_NS` (np. do 40 lub 0) i pamietaj, ze powyzej ~15 MHz 16-bitowy
licznik PCNT moze sie przeciazac - preskaler jest zdecydowanie zalecany.

### Filtry XF-LPF-HF (4 sekcje LC + 4 przekazniki 12 V)
Plytka **XF-LPF-HF**: 4 przekazniki 12 V (SRD-12VDC), 4 dlawiki toroidalne,
pad zasilania **12V**.  Zlacze pasm **5-pin, numeracja od dolu**:
`1 = 80 m`, `2 = 40 m`, `3 = 20/17 m`, `4 = 15/10 m`, `5 = GND`.
Mapowanie w `src/bands.cpp` (`filterIdx` 0..3): F0=80 m, F1=40 m,
F2=20/17 m, F3=15/10 m.  **Brak filtra 30 m** - pasmo 30 m korzysta z F2
(filtr 20/17 m przepuszcza 10,1 MHz, ale slabo tlumi harmoniczne).
Zasilanie cewek: **+12 V** (z 7812/bucka z +13,8 V), GND wspolna z ESP32.

Sterowanie: `FILTER_DRIVE 1` - bezposrednio **GPIO** (1 linia na przekaznik,
aktywny HIGH, chyba ze `FILTER_ACTIVE_LOW 1`): F0..F3 = `FILTER_GPIO_0..3`
(GPIO 21/22/14/13).  Jesli linie plytki ida wprost na cewki (bez
tranzystorow), dodaj driver (np. ULN2003 lub 4x NPN + rezystor w bazie).

Inne opcje:
* `0` - rejestr przesuwny **74HC595** (DATA/CLK/LATCH),
* `2` - **BCD** (gdyby plytka miala dekoder): `FILTER_BCD_BITS 2`,
  `FILTER_BCD_A0 21`, `FILTER_BCD_A1 22`.

### CAT do transceivera Xiegu G90
G90 mowi protokole Icom-ASCII (19200 bod, 8N1):
* `FA;` -> `FAxxxxxxxx;`  (czestotliwosc w Hz),
* `MD;` -> `MDx;`         (tryb: 0=LSB, 1=USB, 2=AM, 3=CW, 4=RTTY, 5=FM, 7=CWR, A/B=data).

Firmware odpytuje radio co `CAT_POLL_MS` i - gdy CAT jest dostepny - bierze
czestotliwosc i tryb **z transceivera** (takze w RX!), wiec pasmo i filtr
przelaczaja sie juz w trakcie strojenia G90.  Brak odpowiedzi przez
`CAT_TIMEOUT_MS` -> automatyczny powrot do licznika RF.

Pole czestotliwosci w naglowku TFT:
* CAT lub sonda RF dostepne -> liczba w **kHz** (np. `7030`),
* brak zrodla Hz (MANUAL / brak CAT) -> **zakres pasma** w MHz, np.
  80 m `3.50-3.80 MHz`, 40 m `7.00-7.20`, 30 m `10.10-10.15`,
  20 m `14.00-14.35`, 17 m `18.07-18.17`, 15 m `21.00-21.45`,
  10 m `28.00-29.70` (wartosci z tablicy `BANDS` w `bands.cpp`).

Krawedzie pasm wg **IARU Region 1 (Polska)**: 80 m 3.500-3.800 MHz,
40 m 7.000-7.200 MHz (stara krawedz 3.750 MHz obowiazywala do WRC-03).
Region 2 (Ameryka) ma 80 m 3,5-4,0 i 40 m 7,0-7,3 MHz.  Detekcja pasma
z CAT/sondy ma margines `DET_TOL_HZ` = +-100 kHz, wiec radio nadajace
np. 3,85 MHz nadal wlaczy filtr 80 m (F0).

Uwaga sprzetowa: CAT w G90 to **gniazdo COMM 3,5 mm z lewej strony glowicy**
(TTL 3,3 V) - wg instrukcji G90 "Wiring diagram of COMM plug":

| wtyk 3,5 mm TRS | sygnal | do ESP32 |
|-----------------|--------|----------|
| tip (czubek)    | TXD (G90 ->) | GPIO 15 (`PIN_CAT_RX`) |
| ring (piercien) | RXD (-> G90) | GPIO 17 (`PIN_CAT_TX`) |
| sleeve (tuleja) | GND | GND |

Oryginalny kabel "USB-3.5mm" ma konwerter USB-UART w obudowie wtyku USB,
wiec ESP32 laczy sie wprost (bez USB-Host).  Wtyk musi byc TRS (3 zyly) -
mono TS zwiera ring z tuleja.  Wtyku nie wkladac przed wlaczeniem radia
(uwaga z instrukcji).

Kluczowanie TX z G90 ACC PTT (domyslne w `config.h`):
* diagnostyka PTT po Serial: komenda `PTT?` (poziom GPIO16, active, tx) oraz
  pole `PTT=` w cyklicznej linii `F=... TX=... PTT=...`; w spoczynku
  `TX=0` i `PTT=1` (przy `PTT_ACTIVE_LOW 1`),
* `PIN_PTT_IN` (GPIO16) ma pull zgodny z `PTT_ACTIVE_LOW` (1 -> INPUT_PULLUP),
  dzieki czemu przy RX TX jest zgaszony, a czerwony `TX` / kafelek KLUCZ
  `TX` zapala sie tylko w czasie nadawania,
* **ACC pin 1 (PTT) jest wejsciem I wyjsciem**: w TX radio samo zwiera go do
  L, a zwarcie do GND kluczuje radio (manual G90, dok. CAT Radioddity).
  Podlaczamy: ACC pin 1 -> R 10 k -> GPIO16 (opcjonalnie C 100 nF do GND;
  bez diody);
* `KEY_OUT` (GPIO27) steruje **jedna** baza NPN (BC547/2N2222 + 1 k):
  kolektor -> PTT miniPA, emiter -> GND.  **Q2 / ACC PTT NIE montowac**
  (petla TX: radio juz steruje pinem 1 ACC);
* GND wspolna: ESP32 <-> **ACC pin 7 (GND)** <-> miniPA <-> zasilacz;
* `RF_VOX 0` (detektor RF tylko jako wariant zapasowy), `RF_COUNTER 0`,
  `BAND_AUTO_START 0` (start w MANUAL - pasmo z rotki);
* zamiast NPN mozna uzyc modulu przekaznika (5 V, opto) lub PC817 —
  COM/emiter -> GND, zestyk kolektora -> PTT miniPA.

### Jak podlaczyc kable do wtyczki ACC (8-pin mini-DIN)
Wtyk ACC G90 (meski, 8 pinow, klucz/plastykowe wyciecie na dole).  Widok
od strony **lutowania** jest lustrzany wzgledem widoku gniazda w radiu!

G90 ACC (wg manuala i dokumentu "G90 CAT control and digital modes"):

| Pin | Sygnal | Kierunek | U nas |
|-----|--------|----------|-------|
| 1 | PTT  | **WE/WY** - radio zwiera do L w TX; zwarcie do GND kluczuje radio | **-> GPIO16** (detekcja TX) |
| 2 | BAND | wyjscie 0,23-2,3 V (230 mV/pasmo) | wolny (pasmo z CAT) |
| 3 | AF-IN  | wejscie audio | nie podlaczac |
| 4 | AF-OUT | wyjscie audio | nie podlaczac |
| 5 | ALC  | wejscie ALC | nie podlaczac |
| 6 | DATA-OUT | wyjscie danych | nie podlaczac |
| 7 | GND  | masa | **GND** (wspolna z ESP32/miniPA) |
| 8 | +8 V | zasilanie akcesoriow | **nie podlaczac** |

Kroki:
1. Kup gotowy kabel 8-pin mini-DIN (np. "Icom ACC cable") i odetnij drugi
   koniec, albo wtyk do lutowania.
2. Sprawdz piny miernikiem w gniezdzie radia (radiu wylaczonym): GND ma
   ciaglosc z obudowa/ANT, pin 1 (PTT) ma w spoczynku ok. 3,3 V, +8 V to 8 V.
3. Lutuj **2 zyly**: PTT (pin 1) -> przez R 10 k do **GPIO16**, GND (pin 7)
   -> **GND** ESP32.  Reszte pinow zostaw wolna.
4. Opcjonalnie: C 100 nF z GPIO16 do GND (diody nie montujemy).
5. Sprawdz: w RX na GPIO16 jest HIGH (~3,3 V), przy nadawaniu z mikrofonu
   G90 sciaga linie do 0 V -> kontroler kluczuje miniPA (GPIO27).

Uwaga: na pinie 8 jest +8 V - nigdy nie podlaczaj go do ESP32.

### Enkoder AUTO / MANUAL - modul 5-pin (5V, KEY, S2, S1, GND)

`ENCODER_ENABLE 1`, `PIN_ENC_A 35`, `PIN_ENC_B 34`, `ENC_EXT_PULLUP 1`,
`PIN_ENC_SW 19`, `ENC_SW_ACTIVE_HIGH 0`, `PIN_BTN_MENU -1`,
`MODE_SEL_TIMEOUT_MS 6000`.

| Pin modulu | Podlaczenie | Uwagi |
|---|---|---|
| `5V` (VCC) | **3V3** | NIE 5 V! GPIO ESP32 nie sa 5V-tolerant, a pull-upy modulu podciagaja S1/S2 do VCC |
| `S1` | GPIO35 (A) | `INPUT` + 10 k do 3V3 (34/35 nie maja wewn. pull-up) |
| `S2` | GPIO34 (B) | jw. |
| `KEY` | GPIO19 (SW) | `INPUT_PULLUP`, nacisniecie zwiera KEY do GND (`ENC_SW_ACTIVE_HIGH 0`) |
| `GND` | GND | masa wspolna |

- Kolejnosc S1/S2 dowolna — jesli obrot dziala odwrotnie (CW = MANUAL),
  zamien przewody S1<->S2 (albo pisz, zmienie znak w `encoder.cpp`).
- **KEY jest na GPIO19, a nie na GPIO12**: GPIO12 to pin strapping (MTDI)
  i musi byc LOW przy resecie — inaczej ESP32 wybiera 1,8 V dla flash
  i nie startuje. GPIO19 jest wolny (byl MISO ekranu, TFT_MISO = -1).
- Jesli Twoj modul zwiera KEY do 3V3 zamiast do GND (nacisniecie = HIGH):
  ustaw `ENC_SW_ACTIVE_HIGH 1` (wtedy `INPUT_PULLDOWN`; GPIO19 nie jest
  pinem strapping, wiec to bezpieczne).
- Jesli modul naprawde wymaga zasilania 5 V (ma w srodku uklad na 5 V),
  zostaw 5 V na VCC, ale na S1/S2/KEY wstaw dzielnik (np. 10 k szeregowo
  + 20 k do GND) lub konwerter poziomow — inaczej uszkodzisz ESP32.
- Zastepczy przycisk MENU na GPIO19 nie jest juz potrzebny (`PIN_BTN_MENU -1`);
  mozna go dodac na dowolnym wolnym pinie, np. `#define PIN_BTN_MENU 12`
  (z 10 k do GND).

Obsluga:
1. **klik** KEY -> wejscie w wybor trybu (chip AUTO/MAN w stopce na bursztynowo),
2. **obrot** CW = AUTO (pasmo z CAT G90), CCW = MANUAL (pasmo z rotki),
3. **klik** KEY = zatwierdzenie (6 s bezczynnosci = wyjscie bez zmian),
4. **hold KEY >= 2 s** (`ENC_LONG_MS 2000`) = menu: JASNOSC / KONTRAST /
   GODZINA / MINUTA / FORMAT (12H/24H): obrot = zmiana, klik = nastepna
   pozycja, hold / 10 s = wyjscie. Po kliku menu od razu przelacza na
   nastepna pozycje - migniecie podswietlenia (sygnal obrotu/kliku) jest
   odtwarzane takze w menu (`ui_blinkPoll()` w `loop()`), wiec ekran nie
   ciemnieje.

Dlugie przytrzymanie BOOT nadal przelacza AUTO/MANUAL bezposrednio.

### Enkoder — jak jest liczony i co sprawdzic, gdy nie dziala

Kwadratura A/B jest liczona **sprzetowo w PCNT** (`src/encoder.cpp`,
`driver/pulse_cnt.h`, 2 kanaly na jednym unicie, filtr drgan
`ENC_GLITCH_NS 1000`): obrot nie gubi krokow, nawet gdy petla glowna
rysuje po TFT. `ENC_QUARTERS_PER_STEP 4` = 4 cwiartki na 1 detent (EC11).
Gdy PCNT nie wystartuje, kod sam przechodzi na dawny odczyt probkowaniem 1 ms.
Kierunek: CW (w prawo) = +1 = AUTO, CCW = -1 = MANUAL — przy odwrotnym
obrocie zamien S1<->S2 albo zwieksz `ENC_QUARTERS_PER_STEP`.

Gdy enkoder nie reaguje, sprawdzaj po kolei (multimetr w trybie V, czarna
sonda na GND):

0. **Sygnalizacja podswietleniem (nowe biny)** — firmware ze wskaznikami
   miga podswietleniem: po starcie 2 krotne migniecie = nowa wersja
   (widoczne TAKZE przy bialym TFT), a kazdy obrot/klik enkodera =
   krotkie zgasniecie podswietlenia (GPIO4). Zwykly wariant to niby cisza
   na serialu (`SERIAL_DEBUG 0`), wiec blask to jedyny test bez kabla.

1. **Poziom na S1 (GPIO35) i S2 (GPIO34) w spoczynku = ok. 3,3 V.**
   Przy kreceniu powoli naprzemiennie 3,3 V / 0 V. Jesli stale 0 V —
   brak pull-upu 10 k do 3V3 (34/35 nie maja wewnetrznego!) albo zly GND;
   jesli stale 3,3 V i nie drgnie — styki enkodera do GND albo zle piny.
2. **`5V` modulu -> 3V3, nie 5 V** (pull-upy modulu ida do VCC).
3. **KEY (GPIO19)**: w spoczynku 3,3 V (INPUT_PULLUP), nacisniecie -> 0 V.
   Jesli dziala odwrotnie (0 -> 3,3 V), ustaw `ENC_SW_ACTIVE_HIGH 1`.
4. **Diagnostyka szeregowa**: wgraj `docs/hf_pa_diag_serial_merged.bin`
   (`RTC_ENABLE 0` + `SERIAL_DEBUG 1`), monitor 115200 — co 1 s leci linia
   `ENC: A35=.. B34=.. SW19=.. cnt=.. acc=.. PCNT`. Krec enkoderem:
   `cnt` musi rosnac (CW) albo malec (CCW). `cnt=0` mimo zmian A/B ->
   PCNT nie widzi pinow (zle GPIO w `config.h`); A/B stale w jednym stanie
   -> problem sprzetowy (patrz pkt 1).
5. W tej samej konsoli komenda `ENC?` + Enter wypisuje od razu stany
   A/B/SW, licznik `cnt` i tryb (`EXT-PU`/`INT-PU`).
6. **Czy piny nie sa zajete**: GPIO34/35 tylko-wejsciowe, nie moga byc
   uzywane przez nic innego (TFT MISO = -1); GPIO19 = byle MISO ekranu,
   w `platformio.ini` musi byc `TFT_MISO=-1`.

7. **Test enkodera bez TFT** — `docs/enc_test_merged.bin` (zrodlo:
   `tools/enc_test/src/main.cpp`): tylko PCNT A/B (35/34) + KEY (19)
   i podswietlenie (GPIO4). Po wgraniu (0x0, monitor 115200) obrot ||
   klik powinien **migac podswietleniem** i drukowac `ENC +1 cnt=.. A=.. B=..`
   albo `KLIK (KEY=GPIO19)`. Co 5 s leci `czekam... cnt=.. A=.. B=.. KEY=..`.
   * `A/B/KEY` zmieniaja sie a `cnt` nie -> PCNT/zle GPIO (nie sprzet),
   * nic sie nie zmienia -> sprawdz pull-upy 10k na 34/35, VCC modulu = 3V3.

### Wzmacniacz mocy (HF-miniPA REV:1280401, 2x IRF530N push-pull)
Ze schematu plytki (rewizja 1280401, IRF530N):
* 2x MOSFET N w układzie push-pull, transformatory T1 (we) i T2 (wy)
  - szerokopasmowy 3,5-30 MHz, bez przelaczania pasm,
* zasilanie +13,8 V (J7), dławik na drainach, zlacze FAN,
* stabilizator 5 V (U? T805) + POT2 ustawia **bias bramek ~2,7 V**,
* wejscie **PTT** kluczuje tranzystor PNP (emiter na +13,8 V):
  TX = zwarcie PTT do masy,
* reczny przelacznik **DPDT** (bypass/TX).

Plytka NIE ma: ALC, detektora FWD/REF (SWR), przelaczy pasm ani
automatycznego T/R. Dlatego:
* **Filtr dolnoprzepustowy** XF-LPF-HF musi byc za wyjsciem wzmacniacza
  (plytka nie ma wlasnego LPF).
* **PTT**: NIE laczyc GPIO bezposrednio z PTT (na linii jest +13,8 V!).
  Uzyj NPN (BC547/2N2222 + rezystor ~1 k na baze) lub optoizolatora
  (PC817): GPIO HIGH -> tranzystor przewodzi -> PTT do masy = TX.
  Wtedy zostaw `KEY_ACTIVE_LOW 0` (domyslne).
* **Brak pomiarow**: firmware nie czyta SWR/ALC/HV/temperatury - plytka
  i tak nie ma detektorow; ewentualny wskaznik SWR zaloz osobno.
* **Pasma**: recznie 4-pozycyjna rotka (`BAND_SWITCH 1`) + piny F0..F4 filtra
  XF-LPF-HF.  Przelacznik DPDT zostaw w pozycji "AMP" (bo w RX wzmacniacz
  jest juz wylaczony brakiem biasu), albo zastap go przekaznikiem T/R
  sterowanym z `KEY_OUT`.
* **PTT z G90 (ACC)**: `KEY_OUT` (GPIO27) -> NPN -> ACC PTT (gorny rzad,
  lewy pin); ACC GND (dolny rzad, srodkowy pin) do GND.  Wtedy kontroler
  kluczuje G90 i miniPA razem (`PIN_PTT_IN 16` = stopka PTT).

### Kluczowanie wzmacniacza — G90 ACC PTT (pin 1) -> GPIO16 (standard)
Kabel mikrofonu **nietkniety**, zadnej stopki, zadnego detektora RF.
Pin 1 gniazda ACC (PTT) jest **wejsciem i wyjsciem**: w TX radio samo
zwiera go do L, a zwarcie do GND kluczuje radio (manual G90 + dokument
Radioddity "G90 CAT control and digital modes v1.0").  Na tym samym
mechanizmie pracuja fabryczne dodatki: XPA125B i CE-19 ("PTT CON" wyjscie
"low trigger").

1. **G90 ACC pin 1 (PTT) -> R 10 k -> GPIO16** (`PIN_PTT_IN 16`,
   `PTT_ACTIVE_LOW 1`).  W RX pin jest wysoki, w TX radio go zwiera do L.
2. **G90 ACC pin 7 (GND) -> GND** ESP32 (wspolna masa z miniPA i zasilaczem).
3. **GPIO27 -> 1 k -> baza Q1 BC547 -> PTT miniPA**.  **Q2 / ACC PTT NIE
   montowac** — ACC pin 1 jest juz sterowany przez radio; sprzezenie
   zwrotne z GPIO27 trzymaloby radio w TX na stale (petla).
4. Ochrona (zalecana): `C 100 nF` GPIO16-GND (bez diody).  Zmierz napiecie
   na pinie 1 w RX — jesli > 3,3 V, daj dzielnik albo PC817.
5. CAT (COMM 3,5 mm -> GPIO15/17, 19200 8N1) zostaje do AUTO/filtru.

Firmware bez zmian: `PIN_PTT_IN 16`, `PTT_ACTIVE_LOW 1`, `PIN_KEY_OUT 27`,
`KEY_ACTIVE_LOW 0`, `TX_HOLD_MS 80`, `RF_VOX 0`.  Radio kluczy sie z
mikrofonu (jak zawsze), a wzmacniacz — z ACC PTT.

#### Schemat podlaczenia do ESP32-32D/U (38 pinow, 2x19)

```
  G90 ACC pin 1 (PTT, WE/WY) ── R 10 k ──┬──> D16 / GPIO16 (INPUT_PULLUP)
                                         └── C 100 nF -> GND

  G90 ACC pin 7 (GND) ─────────────────────> GND ESP32

  ESP32 D27 / GPIO27 ── 1 k ── B Q1 (BC547)  C ──> PTT miniPA
                                             E ──> GND

  G90 COMM 3,5 mm (CAT, opcja AUTO): tip -> GPIO15, ring -> GPIO17, sleeve -> GND
  Q2 / ACC PTT: NIE montowac (ACC pin 1 jest juz komparowany przez D16)
```

| Element | Wartosc | Podlaczenie |
|---------|---------|-------------|
| R (szeregowo) | 10 k | ACC pin 1 -> GPIO16 (ogranicza prad, dziala z pull-upem) |
| C  | 100 nF | GPIO16 -> GND (filtr RF) |
| Q1 | BC547 / 2N2222 | B <- 1 k <- GPIO27, C -> PTT miniPA, E -> GND |

Test: Serial 115200 `PTT?` -> w RX `PTT=1 TX=0`, przy nadawaniu z
mikrofonu `PTT=0 TX=1`; miernik na GPIO27: 0 V (RX) / ~3,3 V (TX).

#### Wariant zapasowy: detektor RF (VOX RF, `RF_VOX 1`)
Gdy nie ma dostepu do gniazda ACC: maly detektor diodowy z wyjscia G90
(przed PA) -> GPIO36 (ADC).  `RF_VOX 1`, `RF_VOX_ADC_ON 700`,
`RF_VOX_ADC_OFF 350`, `RF_VOX_HOLD_MS 150`; C1 22 pF, R1 100 Ω, D1 BAT54,
C2 10 nF, R2 100 k, R3 10 k.  Wtedy tez tylko Q1 -> PTT miniPA.
Rysunek: `docs/wiring_rf_vox.svg`.

### Reczny 4-pozycyjny przelacznik obrotowy (obecnie)
`BAND_SWITCH 1` (domyslne): reczny wybor pasma przez 4-pozycyjna rotke.
Przelacznik 4-pozycyjny ma zwykle **10 pinow = 2 bieguny (2P4T)** po 5 pinow
(kazdy biegun: 4 styki + COM). Uzywamy tylko **bieguna A**:

| Pin przelacznika | Polaczenie | Pozycja / pasmo |
|------------------|------------|-----------------|
| A1 | GPIO32 | 0 = 80 m (F0) |
| A2 | GPIO33 | 1 = 40 m (F1) |
| A3 | GPIO25 | 2 = 20/17 m + 30 m (F2) |
| A4 | GPIO26 | 3 = 15/10 m (F3) |
| COM (A) | GND | wspolny |
| B1..B4, COM (B) | — | biegun B wolny |

Piny 32/33/25/26 maja `INPUT_PULLUP`, aktywna pozycja zwiera linie do GND
(`ROT_ACTIVE_LOW 1`). COM kazdej grupy 5 pinow znajdz miernikiem: w kazdej
pozycji ma przejscie tylko z jednym stykiem. Schemat: `docs/rotary_2p4t.png`
(`tools/make_rotary_2p4t.py`).  Pozycje mapuja sie na pasma przez
`ROTARY_MAP` w `src/bands.cpp` (domyslnie 4 filtry: 0=80m, 1=40m,
2=20/17m + 30m, 3=15/10m).
W trybie AUTO nadal wygrywa CAT, potem licznik RF; rotka sluzy jako
reczny wybor gdy braku sygnalu/CAT.

### Diagnostyka przelacznika 4-poz. (gdy pasmo sie nie zmienia)

Kolejnosc pasm na 4 pozycjach (`ROTARY_MAP` w `src/bands.cpp`):
poz. 0 = **80m**, poz. 1 = **40m**, poz. 2 = **20m** (`20m-17m`), poz. 3 = **15m**
(`15m-10m`).

1. Sprawdz stopke: jesli chip pokazuje `AUTO`, a obok swieci sie `CAT`
   (zielony), to pasmo idzie z czestotliwosci G90 - **krecenie przelacznikiem
   nic nie zmieni**. Przelacz na `MANUAL`: klik enkodera -> obrot w lewo ->
   klik (albo przytrzymaj przycisk SSB/AM = AUTO/MANUAL).
2. W konsoli szeregowej (115200) wpisz `ROT?` - firmware wypisze stan linii:
   `ROT: A1=GPIO32:1 A2=GPIO33:0 A3=GPIO25:0 A4=GPIO26:0 raw=0x1 pos=0 band=80m`.
   Przekrecaj na kolejne pozycje i sprawdzaj, czy pojawia sie A1/A2/A3/A4 = 1.
   Brak `1` na danej pozycji = brak zwarcia tej linii do GND (zly styk /
   zla identyfikacja pinu COM w 2P4T) - wtedy stara pozycja zostaje na ekranie.
3. Kazda zmiana pasma jest logowana: `BAND=40m idx=1 pos=1 filt=F1`,
   a kazda zmiana pozycji: `ROT pos=1 band=40m`.
4. Firmware ma debounce 25 ms i pamieta ostatnia dobra pozycje - przerwa
   break-before-make miedzy stykami nie kasuje pasma.
5. Stopka `RS0..RS3` = pozycja przelacznika (wczesniej pokazywala bitmaska
   BCD: RS1/RS2/RS4/RS8 dla pozycji 0..3).

### RS16 + silnik (opcjonalnie, BAND_SWITCH 0)
Gdy wrocisz do RS16, ustaw `BAND_SWITCH 0`: silnik DC (H-most IN1/IN2 na
pinach 13/12, predkosc soft-PWM na aktywnym IN) kreci galek do pozycji.
4-bitowy kod BCD (16 pozycji) czytany z pinow 32/33/25/26; `RS_ACTIVE_LOW`
dobiera polaryzacje.

Predkosc silnika sterowana jest soft-PWM (bez sprzetowego LEDC), wiec nie
ma zaleznosci od wersji API - h-most potrzebuje tylko IN1/IN2 + EN.

Kierunek obrotu: jesli silnik kreci w zla strone (nigdy nie trafia w cel),
odwroc przewody IN1/IN2 lub zamien przypisanie w `config.h`.

## Wymagania / narzedzia

Firmware kompiluje sie w **PlatformIO** (platforma `espressif32` v9, Arduino
core 4 / ESP-IDF 5, nowe API licznika PCNT). Biblioteka: tylko **TFT_eSPI**
- pobierana automatycznie z `platformio.ini`.

W Arduino IDE uzyj core **3.x lub nowszego** (nowe API PCNT i LEDC soft-PWM
nie wymaga juz `pcnt.h` / `ledcSetup`).

## Ekran glowny

* lewy panel: **PASMO** — nazwa pasma albo **grupa pasm** sekcji filtra
  (**20m-17m** dla 20 m i 17 m, **15m-10m** dla 15 m i 10 m),
  pod nia **ZAKRES PASMA** z **duzymi cyframi** (smooth font
  `FreeSansBold24pt7b`, np. `14.00-14.35` + `17m` / `18.07-18.17`),
  a gdy CAT podaje Hz — **CZESTOTLIWOSC** w kHz; na dole tryb
  (LSB/USB/AM) i zrodlo (CAT G90 / bez CAT),
* prawa kolumna: kafelki **FILTR** (`F0-80m`, `F1-40m`, `F2-20m/17m`,
  `F3-15m/10m` — numer filtru + grupa pasm XF-LPF-HF, font 12 pt, bo napis jest
  dluzszy), **TRYB PASMA** (AUTO/MANUAL),
  **KLUCZ** (TX/RX) — tylko na **ekranach z pasmami** (ekran glowny:
  pasmo / zakres / kHz). W menu (ustawienia, WiFi/NTP, skan, edytor)
  kafelki nie sa pokazywane — menu zaslania caly srodek ekranu.
* stopka: F0..F4, RS0.., chip MAN/AUTO (bursztynowy w czasie wyboru),
  **data `DD.MM.RRRR`** (np. `15.12.2026`) i **zegar HH:MM w prawym
  dolnym rogu** (zamiast wczesniejszego napisu `HF PA 70 W`),
* naglowek: chip pasma/grupy (smooth font, np. `20m-17m`),
  zakres/kHz + MHz/kHz, tryb, CAT/MAN, TX/RX. Chip zrodla zalezy od trybu:
  **AUTO -> `CAT`** (zielony = link CAT OK, bursztynowy = AUTO bez
  odpowiedzi CAT), **MANUAL -> `MAN`** (pasmo z przelacznika recznego).
  Obwodka chipu jest zielona zarowno dla `CAT`, jak i `MAN`.
  Linia na dole lewego panelu idzie za trybem: AUTO -> `USB | CAT G90`
  (brak odpowiedzi radia: `brak CAT`), MANUAL -> `USB | MAN`.
* **czytelnosc malych napisow** (BEZ zwiekszania rozmiaru): male podpisy
  zostaja na foncie 2 (ten sam rozmiar co wczesniej), ale sa wyrazniejsze:
  * kolor `C_MUTED` rozjasniony do `rgb(186,208,230)`,
  * pogrubienie przez podwojne rysowanie tekstu z przesunieciem 1 px
    (`capStr()` w `src/ui.cpp`; dla tekstu wyrownanego do prawej -1 px),
  * dotyczy to: `PASMO`, `ZAKRES PASMA` / `CZESTOTLIWOSC`, tagow pasm,
    linii `USB | bez CAT`, `FILTR` / `TRYB PASMA` / `KLUCZ`, chipow
    `USB/LSB/AM` i `CAT/MAN` w naglowku, menu ustawien, menu WiFi,
    listy skanu, ekranu edycji oraz podpisow na ekranie powitalnym.
  Duze cyfry zakresow i nazwa grupy zostaja na fontach smooth
  (`FreeSansBold24pt` / `18pt`) jak wczesniej.

### Grupy pasm na ekranie (sekcje filtru XF-LPF-HF)

| Aktywne pasmo | Napis (chip + PASMO) | Wiersz 1 (MHz) | Wiersz 2 (MHz) |
|---|---|---|---|
| 20 m | `20m-17m` | `20m` / `14.00-14.35` | `17m` / `18.07-18.17` |
| 17 m | `20m-17m` | `17m` / `18.07-18.17` | `20m` / `14.00-14.35` |
| 15 m | `15m-10m` | `15m` / `21.00-21.45` | `10m` / `28.00-29.70` |
| 10 m | `15m-10m` | `10m` / `28.00-29.70` | `15m` / `21.00-21.45` |
| 80/40/30 m | nazwa pasma (bez pary) | np. `7.00-7.20` | - |

Pary sa w `bandGroupLabel()` / `bandGroupPartner()` w `src/bands.cpp`
(grupy = sekcje filtru: F2 = 20/17 m, F3 = 15/10 m).
Zakresy pochodza z tabeli `BANDS[]` (IARU Reg. 1).
Podglady: `docs/range_20m.png`, `docs/range_17m.png`, `docs/range_15m.png`,
`docs/range_10m.png`.

## Jasnosc, kontrast i zegar (menu ekranu)

Menu ekranu: **przytrzymaj KEY enkodera >= 2 s** (`ENC_LONG_MS 2000`).

* **obrot** enkodera = zmiana wartosci aktywnej pozycji:
  JASNOSC / KONTRAST (krok 5 %), GODZINA (0..23), MINUTA (0..59),
* **krotki klik** = nastepna pozycja:
  JASNOSC -> KONTRAST -> GODZINA -> MINUTA -> FORMAT (12H/24H) -> WIFI,
* na pozycji **WIFI** klik otwiera podmenu WiFi/NTP (SSID, HASLO, POLACZ),
* **przytrzymanie** (lub 10 s bezczynnosci, `SETTINGS_TIMEOUT_MS`) = wyjscie,
* wartosci sa zapisywane w NVS (`Preferences`, klucze `bl`, `ct`, `clk`) i
  wczytywane przy starcie (domyslne: `BRIGHT_DEFAULT 80`,
  `CONTRAST_DEFAULT 50`, `CLOCK_DEFAULT_H/M` 12:00, `CLOCK_12H_DEFAULT 0`),
* maksymalne wypelnienie PWM ogranicza `BL_MAX_PCT` (domyslnie 100; przy
  BL bezposrednio z GPIO ustaw 50).

## Zegar lokalny

* Wyswietlany jako **HH:MM w prawym dolnym rogu** ekranu glownego (w stopce)
  i na ekranie powitalnym; odswiezany co minute.
* **RTC ZS-042 (DS3231) na J9 — domyslnie WLACZONE** (`RTC_ENABLE 1`,
  `src/rtc.cpp`, bez biblioteki zewnetrznej: rejestry 0x00..0x06 po I2C,
  adres 0x68, SDA = GPIO1, SCL = GPIO3). Czas trzyma bateria modulu, wiec
  po zaniku zasilania zegar i data startuja od razu poprawne:
  - start: odczyt DS3231 -> zegar lokalny + data (jesli OSF = 0, tzn. czas
    jest wiarygodny; przy pierwszym uruchomieniu z nowa bateria OSF = 1
    i firmware bierze czas z NVS/millis, dopoki NTP albo menu go nie ustawi),
  - NTP: po kazdej synchronizacji zegar DS3231 jest zapisywany z NTP
    (raz na sesje, bez ciaglego pisania po I2C),
  - brak NTP: co `RTC_POLL_MS` (60 s) zegar lokalny jest korygowany
    z DS3231 (eliminuje dryf `millis()`),
  - reczna zmiana (menu GODZINA/MINUTA, data) -> zapis do DS3231,
    a co `CLOCK_SAVE_MS` (10 min) zapis rowniez do NVS.
  DS3231 pisany jest w trybie 24 h; kalendarz z miesiacem/rokiem 2000..2099
  (bit century obslugiwany, lata >= 2100 odrzucane).
* **UWAGA: RTC zajmuje GPIO1/3 = UART0**, wiec `SERIAL_DEBUG 0` domyslnie.
  Wlaczenie `SERIAL_DEBUG 1` wymaga `RTC_ENABLE 0` — inaczej `config.h`
  przerwie kompilacje (`#error`). Brak modulu RTC na J9 nie jest bledem:
  `rtc_begin()` nie dostanie ACK i zegar dziala jak wczesniej (millis + NVS).
* **Bez RTC** (`RTC_ENABLE 0`) czas liczy `millis()`; po zaniku zasilania
  wraca do ostatniego zrzutu do NVS (co `CLOCK_SAVE_MS` = 10 min).
* **Zegar z internetu (NTP)** — gdy jest skonfigurowane WiFi, po polaczeniu
  rusza SNTP (`configTzTime`) i zegar synchronizuje sie automatycznie
  (strefa `NTP_TZ = "CET-1CEST,M3.5.0,M10.5.0/3"` = czas polski z automatyczna
  zmiana czasu letni/zimowy). Gdy NTP poda czas, wpisywanie GODZINA/MINUTA
  jest ignorowane (zegar nadpisuje NTP); bez WiFi zegar dziala jak nizej.
* Bez NTP: czas z `millis()`, po zaniku zasilania wraca do ostatniego
  zrzutu do NVS (co `CLOCK_SAVE_MS` = 10 min).
* Ustawianie reczne: **menu** (GODZINA / MINUTA) albo **Serial**
  (`SERIAL_DEBUG 1`, 115200): `T=12:34:56` + Enter — zapisuje do NVS.
* Wylaczenie: `CLOCK_ENABLE 0` w `config.h` (zegar pokaze `--:--`).
* **Format 12H/24H** w menu (pozycja FORMAT, obrot: w prawo = 12H, w lewo =
  24H; NVS `fmt`, domyslnie `CLOCK_12H_DEFAULT 0` = 24H).
  W trybie 12H zegar pokazuje np. `2:05` + malutkie `PM` (na ekranie
  powitalnym `2:05 PM`); polnoc = 12 AM, poludnie = 12 PM.

### Data w stopce

* Format `DD.MM.RRRR` (np. `15.12.2026`), miejsce po chipie MAN/AUTO,
  tam gdzie wczesniej bylo `HF PA 70 W` (stopka ekranu glownego i menu).
* **Z NTP** (gdy WiFi polaczone): data i czas z `configTzTime(NTP_TZ, ...)`
  (`net_date()`), przeliczana lokalnie z uwzglednieniem strefy i DST.
* **Bez NTP**: data z NVS (klucz `date` = `RRRRMMDD`), a po przekroczeniu
  polnocy zegara automatycznie przesuwana o 1 dzien (`dateNextDay()`, z
  kalendarzem luty/przestepny). Zapis do NVS przy zmianie daty.
* Recznie przez Serial (115200): `D=15.12.2026` + Enter — zapisuje w NVS
  i od razu odswieza ekran (`DATA=15.12.2026` w odpowiedzi).
* Domyslnie przed pierwszym NTP/ustawieniem: `01.01.2024` (mozna ustawic
  `D=` albo poczekac na NTP).

## WiFi i NTP (dwa sposoby wpisania danych)

WiFi **wlaczone** na stale (`WIFI_ENABLE 1`), tryb STA, `WIFI_RETRY_MS 30000`
(ponawia polaczenie co 30 s), serwery `NTP_SERVER1/2` (`pool.ntp.org`,
`time.google.com`), strefa `NTP_TZ` (Polska, z DST).

**Sposob 1 — menu na urzadzeniu (enkoder, z automatycznym skanowaniem):**

1. przytrzymaj KEY >= 2 s -> menu, klikaj do pozycji **WIFI**,
2. klik -> podmenu `WIFI / NTP`: **SSID**, **HASLO**, **SKANUJ**, **POLACZ**
   (status, IP). Wejscie do podmenu **automatycznie startuje skanowanie**
   (`skanuje...` -> `szukaj sieci`),
3. obrot = wybor pola, klik = edycja (SSID/HASLO) / lista sieci (SKANUJ) /
   ponowne laczenie (POLACZ),
4. **SKANUJ** -> lista znalezionych sieci (`WYBIERZ SIEĆ WIFI`):
   nazwa + `dBm` + `*` (siec z haslem), przewijana 6 pozycji,
   * **obrot** = wybierz siec,
   * **klik** = wybierz te siec i przejdz od razu do wpisania hasla,
   * **hold** = powrot do podmenu (przy pustej liscie `klik` = skanuj ponownie),
5. haslo (dla wybranej z listy sieci): **obrot** = znak (spacja, A-Z, a-z,
   0-9, `-_ . @`), **klik** = dodaj/zmien znak, **hold** = zatwierdz,
   zapisz w NVS i polacz,
   * **usuwanie znaku**: obrot w lewo od spacji (albo w prawo od `@`) =
     pozycja **DEL** (w polu kursora pojawia sie niebieski napis `DEL`),
     **klik** = usuwa ostatni znak (litera, cyfra, kropka itd.),
   * **przycisk SSB/AM** (krotki klik w trakcie edycji) = usun ostatni znak
     (w menu przycisk nie przelacza trybu SSB/AM — dziala tylko poza menu),
   * w edytorze mozna tez nadpisac znak w srodku tekstu: kursor chodzi po
     istniejacym tekscie, klik podmienia znak i przesuwa kursor,
   * podpowiedz na ekranie: `obrot=znak | klik=dodaj | DEL/BTN=usun | hold=OK`,
6. SSID/HASLO mozna tez wpisac recznie (bez skanu) — pola 1 i 2,
   w obu polach dziala ta sama edycja i usuwanie (DEL / przycisk),
7. hold w podmenu = wyjscie do ekranu glownego.

Podglady ekranow: `docs/wifi_menu.png`, `docs/wifi_scan.png`,
`docs/wifi_edit_del.png` (kursor na DEL), `docs/wifi_edit_char.png`.

Skan (async, w tle, `WiFi.scanNetworks(true, true)`) jest odpytywany w petli
glownej, wiec ekran nie zamarza; lista trzyma do 12 najsilniejszych sieci.
Po wybraniu sieci z listy zapisuje sie od razu SSID + wpisane haslo
(`net_setCredentials`).

Uwagi o skanowaniu:
* skan trwa zwykle 2-4 s (`SZUKANIE SIECI...`), po zakonczeniu lista pojawia
  sie sama (status w menu zmienia sie z `skanuje...` na `szukaj sieci`),
* **nie startuje drugiego skanu, gdy pierwszy jeszcze trwa** — `net_scanStart()`
  sprawdza `WiFi.scanComplete() == WIFI_SCAN_RUNNING` i wtedy tylko podlacza
  sie pod trwajacy skan (inaczej sterownik ESP32 zwracal ALREADY_RUNNING
  i pojawial sie `BLAD SKANOWANIA`),
* przy bledzie sterownika (np. poprzedni skan jeszcze sie konczy) sa 2 proby
  ponowienia w `net_scanPoll()`; po nich dopiero `BLAD SKANOWANIA`,
* na `BLAD SKANOWANIA` / `BRAK SIECI` klik = skanuj ponownie,
* w konsoli szeregowej (`SERIAL_DEBUG`): `WIFI SCAN: n sieci (z m)` po kazdym
  zakonczonym skanie,
* lista jest kopiowana do RAM w `net.cpp`, wiec `ui_wifi_scan()` nie odwoluje
  sie juz do API WiFi.

**Sposob 2 — Serial / USB** (`SERIAL_DEBUG 1`, 115200, koniec linii Enter):
```
WIFI=MojaSiec,MojeHaslo      # SSID i haslo jednym wpisem
SSID=MojaSiec                # sam SSID (haslo zostaje)
PASS=MojeHaslo               # samo haslo (SSID zostaje)
NET?                         # status: WIFI=OK IP=192.168.x.x NTP=start
```
Dane trafiaja do NVS (`ssid`, `pass`) i od razu nastepuje reconnect.

Uwagi:
* haslo jest przechowywane w NVS jako czysty tekst (widoczne tylko lokalnie),
* WiFi + SNTP zwieksza firmware z ~370 kB do ~1,04 MB (79 % partycji app
  1,25 MB) — nadal zostaje ~250 kB zapasu.

Jasnosc: PWM 20 kHz (`ledcAttach`) na pinie `PIN_TFT_BL` = **GPIO4**
(GPIO4 jest wolne, bo enkoder A/B przeniesiono na 34/35, a TFT RST = -1).
**Wariant bez tranzystora:** `GPIO4 → BL` wprost (TFT GND → GND, zasilanie
modulu nadal 3V3). GPIO4 daje ~20 mA ciaglej (max 40 mA), a podswietlenie
3,5" pobiera zwykle **50..150 mA** — przed podlaczeniem zmierz prad BL:
* **≤ 20 mA** → laczyc wprost, PWM i jasnosc w menu dzialaja normalnie,
* **> 20 mA** → dodaj **rezystor szeregowy 100..220 Ω** (prad spadnie
  ≤ 20 mA, podswietlenie bedzie ciemniejsze), albo ustaw `BL_MAX_PCT 50`
  (PWM nadal dziala, sredni prad mniejszy), albo wroc do NPN.

**Wariant z tranzystorem (zalecany przy > 20 mA):** `GPIO4 → 1 kΩ → baza
NPN` (BC547/2N2222), E → GND, C → BL. MOSFET 2N7002 tez moze byc (bramka
← GPIO4, zrodlo → GND, dren → BL), ale nie jest konieczny.
GPIO1/3 (UART0) zajmuje RTC na J9 (`RTC_ENABLE 1`), dlatego `SERIAL_DEBUG 0`
domyslnie; `SERIAL_DEBUG 1` (diagnostyka USB 115200) wymaga `RTC_ENABLE 0`.
Gdy `PIN_TFT_BL -1` (BL na 3V3), jasnosc w menu nie dziala.
Kontrast: przepisuje krzywa gamma ILI9488 (komendy 0xE0/0xE1) przeskalowana
wspolczynnikiem 0.5..1.5 (50% = fabryczna).

## Przycisk i tryby

* krotkie nacisniecie  -> zmiana trybu: **SSB <-> AM** (CW usuniete),
* tryb SSB pokazuje **LSB** dla pasm ponizej 10 MHz (80/40/30 m) i **USB**
  dla pasm powyzej 10 MHz (20/17/15/10 m) - takze gdy G90 na CAT zglasza CW
  (`MD3;`/`MD7;`) albo gdy CAT nie jest podlaczony,
* dlugie (ponad 700 ms) -> AUTO/MANUAL (tryb reczny = pasmo z RS16,
  silnik zatrzymany).

### Flash Download Tool / inne GUI — pliki pod adresami

Dla **ESP32 Flash Download Tool** (Espressif) lub podobnych programow
wgraj 4 osobne pliki (zamiast `_merged.bin`):

| Plik | Adres | SPI Speed | SPI Mode | Flash Size |
|------|-------|-----------|----------|------------|
| `hf_pa_bootloader.bin` | `0x1000` | 40 MHz | DIO | 32 Mbit |
| `hf_pa_partitions.bin` | `0x8000` | | | |
| `hf_pa_boot_app0.bin` | `0xe000` | | | |
| `hf_pa_controller_v1.0.bin` (albo `_merged.bin` -> `0x0`) | `0x10000` | | | |

Settings: ChipType **ESP32**, LoadMode **UART**, BAUD **115200**
(nie 921600), "Erase Flash" = **no** (nie kasuj calego flasha).
`_merged.bin` pod adres `0x0` tez dziala — to te same 4 pliki w jednym.

### Windows — lokalne esptool (najpewniejsze)

```powershell
# znajdz port COM CP2102
Get-CimInstance Win32_SerialPort | Select-Object DeviceID,Name
pip install -U esptool

# (opcjonalnie) czyszczenie
python -m esptool --chip esp32 -p COM3 -b 115200 erase_flash

# wgranie pelnego obrazu
python -m esptool --chip esp32 -p COM3 -b 115200 write_flash 0x0 hf_pa_controller_v1.0_merged.bin

# weryfikacja
python -m esptool --chip esp32 -p COM3 -b 115200 verify_flash 0x0 hf_pa_controller_v1.0_merged.bin
```

Alternatywy na Windows: **ESP32 Flash Download Tool** (GUI od Espressif:
plik `_merged.bin` pod adres `0x0`, SPI Speed 40/80 MHz, SPI Mode DIO,
Flash 32 Mbit), **PlatformIO** (`pio run -t upload`) lub **Arduino IDE**.

## Kompilacja i wgrywanie

```bash
cd hf_pa_controller
pio run          # kompilacja
pio run -t upload
pio device monitor -b 115200   # log (po ustawieniu SERIAL_DEBUG 1)
```

W Arduino IDE: otworz folder jako projekt (plik `src/main.cpp`), dodaj
biblioteke **TFT_eSPI** i ustaw wyswietlacz w `User_Setup.h` (ILI9488_DRIVER,
piny jak w `platformio.ini`).

## Problemy z wgrywaniem (esptool)

Typowe bledy: `SlipReadError: Invalid head of packet (0x80)`,
`Failed to connect to ESP32`, `Timed out waiting for packet header`,
`To run the new firmware, please reset your device`.

Sprawdz po kolei:

1. **Zmniejsz predkosc** — 460800 czesto nie dziala na clone CH340:
   ```bash
   python -m esptool --chip esp32 -p /dev/ttyUSB0 -b 115200 write_flash 0x0 hf_pa_controller_v1.0_merged.bin
   ```
2. **Wejdz w tryb BOOT recznie** (gdy auto-reset DTR/RTS nie dziala):
   przytrzymaj `BOOT`, ktorko nacisnij `EN` (RESET), pusc `BOOT`,
   potem dodaj `--before no_reset`:
   ```bash
   python -m esptool --chip esp32 -p /dev/ttyUSB0 -b 115200 --before no_reset        write_flash 0x0 hf_pa_controller_v1.0_merged.bin
   ```
3. **Wyczysc flash** przed wgraniem:
   ```bash
   python -m esptool --chip esp32 -p /dev/ttyUSB0 -b 115200 erase_flash
   ```
4. **Odlacz reszte toru RF** na czas wgrywania: wyjmij +12 V z filtra
i PA, odlacz PTT/ACC; zasilaj ESP32 tylko z USB (slaby zasilacz /
spadki napiecia od PA resetuja chip w trakcie programowania).
5. **GPIO1 (TX0) i GPIO3 (RX0) musza byc wolnе** — to linie UART0 uzywane
przez bootloader esptool. Jesli zostal tam przewod od podswietlenia BL
(stary uklad: BL na GPIO1) albo tranzystor/rezystor, esptool dostaje
smieci (`SlipReadError: Invalid head of packet (0x80)`). BL ma byc na
**GPIO4**. Sprawdz tez, czy nic nie pachnie 5 V na TX/RX i czy zaden
program nie trzyma portu (PlatformIO monitor / Arduino IDE / minicom).
6. **Sprawdz piny strapping**: GPIO0 (BOOT) nie moze byc zwarty do masy,
nic nie moze ciagnac GPIO2 do masy; przycisk BOOT jest opcjonalny —
odlacz go, jesli podejrzany.
7. **Kabel / port**: zmien kabel USB (nie ladowarkowy), podlacz bezposrednio
do komputera (bez huba), na Windows sprawdz port COM.
8. **Stub**: jesli dalej sie sypie, uzyj `--no-stub`:
   ```bash
   python -m esptool --chip esp32 --no-stub -p /dev/ttyUSB0 -b 115200        write_flash 0x0 hf_pa_controller_v1.0_merged.bin
   ```
**WebSerial ESPTool (przegladarka) + CP2102:** jesli w logu widac
`Stub is now running... / Changed baud rate to 115200` i dopiero potem
`Invalid head of packet (0x80)`, to znany problem esptool-js (anulowany
reader przy zmianie baudrate). Sprobuj:
* zaznacz **No stub** (flashing wolniejszy, ale stabilny),
* zaznacz **Erase all flash before programming**,
* baudrate **115200** (lub 57600),
* odlacz/wepnij USB przed ponowna proba; zamknij inne karty/karty portu,
* w przegladarce **NIE klikaj Erase** — dluga operacja kasowania tez sie
  urywa (`Invalid head of packet (0x65)`); zamiast tego programuj od razu,
  a jesli chcesz czysty flash, skasuj go lokalnym esptool.
* albo po prostu uzyj lokalnego esptool (`pip install esptool`),
  PlatformIO (`pio run -t upload`) lub Arduino IDE — sa duzo pewniejsze.

9. **Sama aplikacja** (0x10000) wymaga wczesniej wgranego bootloadera
i partycji — na pusty modul uzywaj `_merged.bin` pod adresem `0x0`.

Po wgraniu: jesli ekran zostaje bialy, nacisnij RESET/EN (albo podlacz
TFT RST do EN — patrz "Reset wyswietlacza").

## Bialy ekran — diagnoza po kolei

Bialy ekran = podswietlenie swieci, ale panel ILI9488 nie zostal
zainicjowany (ESP32 nie doszedl do `ui_init()` albo TFT nie dostal
resetu). Sprawdzaj w tej kolejnosci:

1. **Zasilanie cykliczne** — odlacz 12 V i USB na 5 s, wlacz ponownie.
   Przy TFT RST -> 3V3 panel po miekim resecie (esptool, EN) czesto
   zostaje w stanie bialym.
2. **Adres wgrania** — `hf_pa_controller_v1.0_merged.bin` idzie pod **0x0**
   (albo 4 osobne pliki: 0x1000 / 0x8000 / 0xe000 / 0x10000). Sam
   `hf_pa_controller_v1.0.bin` (apka) pod 0x0 = nic nie startuje, ekran
   bialy. Po `erase_flash` wgrywaj wlasnie `_merged.bin`.
3. **Test A/B na stary firmware** — wgraj `docs/hf_pa_controller_v1.0_prev_merged.bin`
   (wersja z 18.12.2025, bez RTC, sprawdzona) pod 0x0:
   * ekran dziala -> problem w nowym buildzie (kod RTC albo rdzen),
   * ekran nadal bialy -> sprzet: TFT RST, zasilanie 3V3, BL, zwarcie.
4. **Log z monitora** — wgraj `docs/hf_pa_diag_serial_merged.bin` pod 0x0
   (ten sam kod, ale `RTC_ENABLE 0` + `SERIAL_DEBUG 1`) i otworz
   monitor 115200. Powinno pojsc:
   `PA HF 70W controller ... reset=N` -> `TFT init ok` -> `SETUP ok`.
   `reset=` to powod resetu ESP32: 1 = power-on, 3 = reset programowy,
   4/7/8 = watchdog, 9 = brownout (zasilanie / prad podswietlenia),
   11/12 = reset z bootstrapa. Jesli widac tylko `reset=...` i restart
   w kolko, ESP32 sie resetuje (watchdog/brownout), a nie wisi na TFT.
5. **RTC (J9, GPIO1/3)** — odlacz modul ZS-042 od J9 i sprawdz ponownie.
   Firmware z `RTC_ENABLE 1` ustawia GPIO1/3 jako I2C (4,7 k pull-upy
   modulu + TXD mostka USB na GPIO3). Brak modulu nie jest bledem
   (firmware przechodzi na millis/NVS), ale **nie wolno** miec na GPIO1/3
   niczego innego (np. TFT RST z wariantu 3 z sekcji "Reset wyswietlacza")
   — wtedy I2C resetuje ekran i pojawia sie bialy ekran.
6. **Zasilanie TFT z 3V3** (nie 5V) i wspolna masa; przy za dlugich
   przewodach SPI (27 MHz) obniz `SPI_FREQUENCY` w `platformio.ini`
   do 20 MHz i przebuduj.

Wersja `platform` w `platformio.ini` jest przypieta (`espressif32@9.0.0`)
— skok wersji rdzenia Arduino potrafi zmienic dzialanie TFT.

## Uwagi do napiecia/chlodzenia

Wzmacniacz 70 W w klasie AB: kluczowanie TX przełącza napiecie bazy
(polaryzacje) tranzystorow mocy przez `KEY_OUT` + przelacznik T/R.
Firmware nie mierzy temperatury - zapewnij zewnetrzne zabezpieczenie
temperaturowe radiatora (termik 75-85 C w szereg z zasilaniem) oraz
wentylator. Piny 34/35/36/39 (tylko wejscia) sa wolne, gdybys chcial
dodac wlasny czujnik.
