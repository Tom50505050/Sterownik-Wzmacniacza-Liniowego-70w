# Sterownik Wzmacniacza Liniowego 70 W

Kontroler liniowego wzmacniacza mocy HF **70 W** (SSB/CW, 3,5–30 MHz) współpracujący
z transceiverem (np. **Xiegu G90**) pracującym jako driver.

**ESP32 DevKitC** · TFT 3,5" ILI9488 (480×320, SPI) · enkoder EC11 · czteropozycyjny
przełącznik pasm (2P4T) · filtry XF-LPF-HF · CAT (G90 COMM 3,5 mm) · RTC DS3231 ·
**panel WWW z kafelkami** + OTA po WiFi

**Dwie płytki KiCad 7:** `hf_pa_controller` (81 × 70 mm, 1 warstwa B.Cu) oraz
`filtry_driver` (56 × 38 mm, 4 × BC547 — sterowanie przekaźnikami filtrów LPF).

---

## Ekrany

![Ekrany TFT](docs/ekrany.png)

*Czerwona wskazówka **WYST. 1–5 W** (optymalne wysterowanie G90) jest na każdym ekranie.*

Okno **INFORMACJE** (wyskakuje po przekręceniu enkodera, zamyka się klikiem albo samo po 8 s):

![Okno INFORMACJE](docs/ekran_info.png)

**USTAWIENIA** — 9 pozycji + łukowy wskaźnik temperatury (DS3231, wnętrze obudowy):

![Ustawienia](docs/ekran_ustawienia.png)

**Panel WWW** (po podłączeniu do sieci WiFi, `http://<IP>/`) — kafelki: temperatura,
filtr LPF, system, konfiguracja WiFi, testy, logika filtrów, log:

![Panel WWW](docs/panel_www.png)

---

## Co jest w repozytorium

| Katalog | Zawartość |
|---|---|
| `firmware/` | projekt **PlatformIO** (Arduino) – pełne źródła |
| `firmware/src/` | `main.cpp` (logika), `ui.cpp` (TFT), `webdiag.cpp` (serwer WWW + OTA), `pa.cpp` (PTT + filtry), `bands.cpp`, `cat.cpp`, `rtc.cpp` (DS3231 + temperatura), `encoder.cpp`, `rotary.cpp`, `net.cpp`, `freq_counter.cpp` |
| `firmware/include/config.h` | konfiguracja pinów i opcji |
| `firmware/docs/` | `PINOUT.md`, `bom.md`, `bom_hf_pa.csv` |
| `firmware/README.md` | szczegółowa dokumentacja firmware |
| `kicad/hf_pa_controller.*` | **płytka główna** – schemat, PCB, `hf_pa.pretty`, `fp-lib-table` |
| `kicad/filtry_driver/` | **płytka drivera przekaźników** – schemat, PCB, generatory (`make_filtry*.py`), README |
| `docs/` | zrzuty ekranów TFT, panelu WWW i renderów płytek (użyte w tym README) |
| `bin/hf_pa_controller_merged.bin` | scalony obraz firmware (flash od `0x0000`, USB) |

---

## Funkcje firmware

- **TFT 3,5" ILI9488** (480×320): ekran powitalny, ekran główny (pasmo, częstotliwość,
  tryb radia, stan CAT/RX/TX, zegar), menu ustawień, menu WiFi/edycja tekstu, skan sieci
- **czteropozycyjny przełącznik pasm** (2P4T, GPIO32/33/25/26):
  0 = 80 m, 1 = 40 m, 2 = 20/17 m, 3 = 15/10 m
- **filtry XF-LPF-HF** – jedna linia GPIO na przekaźnik (F0 = GPIO21, F1 = GPIO22,
  F2 = GPIO14, F3 = GPIO13), `FILTER_ACTIVE_LOW 0` (HIGH = przekaźnik ON, driver BC547)
- **temperatura radiatora na ekranie pasma**: obok daty w stopce (`41,2°C`) —
  **zielona** poniżej progu granicznego, **czerwona** od progu; brak NTC → `--`
- **okno INFORMACJE** po obrocie enkodera: dwie karty temperatury (wnętrze DS3231 +
  radiator NTC) oraz **dwie pozycje edytowalne enkoderem**:
  `LIMIT RADIATORA` (40–105 °C, domyślnie 80 °C) i `KALIBRACJA NTC` (±5 °C, krok 0,1 °C).
  Obsługa: **obrót** = wybór pozycji, **klik** = edycja, **obrót w edycji** = zmiana
  wartości, **klik** = zatwierdzenie (zapis do NVS), wyjście: hold / timeout
- **ustawienia** (przytrzymanie enkodera): jasność, kontrast, czas, data, format 12/24 h,
  WiFi — plus **łukowy wskaźnik temperatury** (łuk 270°, skala 0–80 °C, kolory:
  zielony < 45 °C, bursztyn 45–60 °C, czerwony ≥ 60 °C)
- **temperatura wnętrza** z DS3231 (rej. 0x11/0x12, 0,25 °C), awaryjnie z czujnika ESP32
- **temperatura RADIATORA** — termistor **NTC 10 kΩ (B 3950)** na **GPIO36 (pad P3,
  ADC1_CH0)**: dzielnik 3V3 → 10 kΩ → GPIO36 → NTC → GND + 100 nF; przeliczenie
  równaniem beta, wygładzanie EMA; brak NTC → łuk w USTAWIENIACH pokazuje wnętrze
- **STOP TX po przegrzaniu** — powyżej progu krytycznego (limit + 5 °C, domyślnie
  85 °C) firmware sam odcina kluczowanie (`KEY_OUT` OFF, nadawanie zablokowane),
  w panelu `KLUCZ` pokazuje **STOP**, w karcie radiatora chip `STOP TX`;
  powrót TX po spadku o 3 °C (histereza). Brak NTC = brak blokady.
  Zdarzenia trafiają do logu WWW: `STOP TX: radiator 86,2 C >= prog krytyczny 85 C`
- **AUTO / MANUAL** (klik enkodera + obrót): AUTO śledzi pasmo z CAT (G90) lub licznika RF,
  MANUAL słucha przełącznika 4-poz.
- **CAT**: G90 COMM 3,5 mm, 19200 8N1 TTL 3,3 V (TX = GPIO17, RX = GPIO15)
- **PTT**: G90 ACC pin 1 → R1 10 kΩ → GPIO16
- **RTC DS3231** (SDA = GPIO1, SCL = GPIO3), podtrzymanie czasu po zaniku zasilania
- **panel WWW** (`/`, `/dash`): kafelki (temperatura, filtr LPF, system, WiFi, testy,
  logika filtrów, log), podgląd na żywo co 2 s (`/status`, `/log`), konfiguracja
  dwóch sieci WiFi z poziomu strony (`/save`), testy przekaźników z WWW
  (`/cmd?action=...`), polaryzacja filtrów w locie, **OTA** (`/ota`, `/update`)
- tryb **AP** (captive portal) gdy brak sieci: `Wzmacniacz Liniowy KF 70W` / `1234567890`,
  panel kafelków dostępny pod `/dash`
- opcja `BAND_SWITCH` w `config.h`: `1` = 4-poz. rotka (domyślne), `0` = RS16 16-poz. + silnik

---

## Płytki (KiCad)

### 1. `hf_pa_controller` — płytka główna

![Płytka główna](docs/hf_pa_controller_pcb.png)

- **81 × 70 mm**, 1 warstwa miedzi (**B.Cu**), nadruk **F.SilkS**, 4 otwory M2.5
- złącza: `J1 ACC`, `J2/J3` (ESP32), `J4/J5` pady P1…P38, `J6 miniPA`,
  `J7 5V/GND`, `J8 CAT`, `J9 RTC`
- zworki: **ZW1** (V1 → P31 = J3.12 = GPIO16), **ZW2** (3V3 → RTC_VCC)
- napisy na B.Cu (lustrzane, czytelne z dołu): `SP9TNV`, `XIEGU G90`,
  `Sterownik Wzmacniacza Liniowego 70W`

### 2. `filtry_driver` — driver przekaźników LPF

![filtry_driver](docs/filtry_driver_pcb.png)

Schemat (`kicad/filtry_driver/filtry_driver.kicad_sch`) — masa przez symbole
`power:GND` (J1.5, J2.5 i 4× emiter BC547), bazy jako etykiety `B0..B3`
(zgodne z nazwami sieci na PCB):

![schemat filtry_driver](docs/filtry_driver_sch.png)

- **56 × 38 mm**, 1 warstwa miedzi (**B.Cu**), 4 × **BC547** + 4 × 1 kΩ
- wejście 5-pin (F0, F1, F2, F3, GND) z ESP32, wyjście 5-pin do złącza XF-LPF-HF
- cewki przekaźników +12 V (z 13,8 V), emiter BC547 do masy → GPIO **HIGH** = przekaźnik ON
- po co: płytka XF-LPF-HF ściąga cewkę do masy (pin J4), a GPIO 3,3 V nie wystarcza
  (w stanie HIGH zostaje na cewce 8,7 V i przekaźnik nie puszcza)
- generatory: `make_filtry.py` (PCB), `make_filtry_sch.py` (schemat), `render_filtry.py` (render)

---

## Połączenia modułów (skrót)

### Wyświetlacz TFT 3,5" ILI9488 (SPI)

| Sygnał modułu | GPIO ESP32 | Pad | Uwaga |
|---|---|---|---|
| MOSI (SDA) | GPIO23 | P21 | `TFT_MOSI=23` (`platformio.ini`) |
| SCLK (SCK) | GPIO18 | P28 | `TFT_SCLK=18` |
| CS | GPIO5 | P29 | `PIN_TFT_CS 5` |
| DC (RS) | GPIO2 | P34 | `PIN_TFT_DC 2` — pin strapping |
| RST | — | — | `TFT_RST=-1`: RST modułu → **EN** (lub 3V3) |
| BL (LED) | GPIO4 | P32 | PWM jasności (`PIN_TFT_BL 4`); > 20 mA → NPN/MOSFET |
| MISO | — | — | nieużywane (`TFT_MISO=-1`) |
| VCC | 3V3 | P1 | **nie 5 V** |
| GND | GND | — | |

### Enkoder EC11 (A / B / KEY)

| Sygnał enkodera | GPIO ESP32 | Pad | Uwaga |
|---|---|---|---|
| S1 = A | GPIO35 | P6 | tylko wejście → **10 kΩ do 3V3** |
| S2 = B | GPIO34 | P5 | tylko wejście → **10 kΩ do 3V3** |
| KEY (SW) | GPIO19 | P27 | `INPUT_PULLUP`, aktywny LOW: klik = tryb, hold 2 s = menu |
| GND | GND | — | wspólny |
| VCC (moduł 5-pin) | 3V3 | P1 | **nie 5 V** (GPIO nie są 5 V-tolerant) |

Przycisk **BOOT**: GPIO0 (pad P33) — krótko: SSB ↔ AM, długo: AUTO/MANUAL.

### Przełącznik filtrów XF-LPF-HF (złącze 5-pin, numeracja od dołu)

| Pin złącza | Pasmo | Przekaźnik | GPIO | Pad |
|---|---|---|---|---|
| 1 | 80 m | K1 | GPIO21 | P25 |
| 2 | 40 m | K2 | GPIO22 | P22 |
| 3 | 20/17 m | K3 | GPIO14 | P12 |
| 4 | 15/10 m | K4 | GPIO13 | P15 |
| 5 | GND | — | GND | — |

Tryb domyślny `FILTER_DRIVE 1` — jedna linia GPIO na przekaźnik.
Opcjonalnie 74HC595 (`FILTER_DRIVE 0`): DATA=GPIO21, CLK=GPIO22, LATCH=GPIO14.
Cewki przekaźników +12 V (z 13,8 V), GND wspólna z ESP32.

Płytka XF-LPF-HF ściąga cewkę do masy (pin J4), więc GPIO nie może sterować jej
wprost (3,3 V w stanie HIGH zostawia na cewce 8,7 V — przekaźnik nie puszcza).
Do tego jest pomocnicza płytka **`kicad/filtry_driver`**: 4× BC547 (E→GND,
B←1 kΩ←GPIO, C→pin J4), 56 × 38 mm, jedna strona miedzi. GPIO **HIGH** =
przekaźnik ON → `FILTER_ACTIVE_LOW 0`.

---

## Piny ESP32 (komplet)

| GPIO | Pad | Funkcja w projekcie | Uwagi |
|---|---|---|---|
| 0 | P33 | przycisk **BOOT** (krótko SSB↔AM, długo AUTO/MANUAL) | pin strapping |
| 1 | P23 | UART0 TX (diagnostyka USB, 115200) | nie łączyć z G90 |
| 2 | P34 | **TFT DC** (RS) | pin strapping |
| 3 | P24 | UART0 RX (diagnostyka USB) | nie łączyć z G90 |
| 4 | P32 | **TFT BL** (PWM jasności) | > 20 mA → NPN/MOSFET |
| 5 | P29 | **TFT CS** | — |
| 6–11 | P38/P37/P36, P16–P18 | pamięć flash modułu — **nie używać** | — |
| 12 | P13 | silnik RS16 IN2 (tylko `BAND_SWITCH 0`) | pin strapping (MTDI) |
| 13 | P15 | **przełącznik filtrów F3 = 15/10 m** (K4 na XF-LPF-HF) | — |
| 14 | P12 | **przełącznik filtrów F2 = 20/17 m** (K3 na XF-LPF-HF) | + 74HC595 LATCH (opcja) |
| 15 | P35 | **CAT_RX** → J8.2 (tip, COMM 3,5 mm) | TTL 3,3 V, 19200 8N1 |
| 16 | P31 | **PTT_IN** (ACC pin 1 → R1 10 kΩ) | opcja licznika RF (`PIN_RF_TAP`) |
| 17 | P30 | **CAT_TX** → J8.1 (ring, COMM 3,5 mm) | TTL 3,3 V |
| 18 | P28 | **TFT SCLK** | — |
| 19 | P27 | enkoder **KEY** (przycisk) | INPUT_PULLUP |
| 21 | P25 | **przełącznik filtrów F0 = 80 m** (K1 na XF-LPF-HF) | + 74HC595 DATA (opcja) |
| 22 | P22 | **przełącznik filtrów F1 = 40 m** (K2 na XF-LPF-HF) | + 74HC595 CLK (opcja) |
| 23 | P21 | **TFT MOSI** (SDA) | — |
| 25 | P9 | rotka 2P4T **P2** / RS16 A2 | INPUT_PULLUP, aktywna do masy |
| 26 | P10 | rotka 2P4T **P3** / RS16 A3 | INPUT_PULLUP |
| 27 | P11 | **KEY_OUT** (PTT TX) → 1 kΩ → Q1 BC547 → J6 miniPA | HIGH = TX |
| 32 | P7 | rotka 2P4T **P0** / RS16 A0 | INPUT_PULLUP |
| 33 | P8 | rotka 2P4T **P1** / RS16 A1 | INPUT_PULLUP |
| 34 | P5 | enkoder **B** (S2) | tylko wejście; **10 kΩ do 3V3** |
| 35 | P6 | enkoder **A** (S1) | tylko wejście; **10 kΩ do 3V3** |
| 36 | P3 | wolny (opcja RF_VOX) | tylko wejście, ADC1_CH0 |
| 39 | P4 | wolny | tylko wejście, ADC1_CH3 |
| 3V3 | P1 | zasilanie 3,3 V | enkoder/TFT VCC z 3V3 |
| 5V | P19 | 5 V z USB/VIN (też J7.1) | — |
| GND | P14/P20/P26 | masa | wspólna z G90 i miniPA |

---

---

## Wgrywanie

**USB (esptool):**
```
esptool.py --chip esp32 --port COMx --baud 115200 write_flash 0x0 bin/hf_pa_controller_merged.bin
```

**Po WiFi (OTA):** przeglądarka → `http://<IP>/ota` → plik `firmware.bin`
(z `.pio/build/esp32dev/firmware.bin`), albo ArduinoOTA (host `hf-pa-controller`).

**Budowanie:**
```
cd firmware
pio run                 # firmware.bin + firmware.elf
```

Pinout i BOM: `firmware/docs/PINOUT.md`, `firmware/docs/bom.md`.

---

## Autor

- **Rozwój:** Tomasz SP9TNV
- **Kontakt:** SP9TNV@gmail.com

---

## Licencja

[MIT](LICENSE) © 2026 Tomasz SP9TNV
