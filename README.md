# Sterownik Wzmacniacza Liniowego 70 W

Kontroler liniowego wzmacniacza mocy HF **70 W** (SSB/CW, 3,5–30 MHz)
współpracujący z transceiverem (np. **Xiegu G90**) pracującym jako driver.

**ESP32 DevKit** · TFT 3,5" ILI9488 (480×320) · enkoder EC11 ·
**czteropozycyjny przełącznik pasm** · filtry XF-LPF-HF (74HC595) ·
CAT (G90 COMM 3,5 mm) · opcjonalny RTC DS3231 (I2C)

---

## Co jest w repozytorium

| Katalog | Zawartość |
|---|---|
| `firmware/` | projekt **PlatformIO** (Arduino) – pełne źródła |
| `firmware/src/` | `main.cpp` (logika), `ui.cpp` (TFT), `pa.cpp` (PTT), `bands.cpp` (przełącznik pasm), `cat.cpp` (CAT), `rtc.cpp` (DS3231), `encoder.cpp` + `rotary.cpp` (EC11), `net.cpp`, `freq_counter.cpp` (PCNT) |
| `firmware/include/config.h` | konfiguracja pinów i opcji |
| `firmware/docs/` | `PINOUT.md` (pinout + opis), `bom.md`, `bom_hf_pa.csv` (lista elementów) |
| `firmware/README.md` | szczegółowa dokumentacja firmware |
| `kicad/` | projekt **KiCad 7**: schemat, PCB, footprinty (`hf_pa.pretty`), `fp-lib-table` |
| `bin/hf_pa_controller_merged.bin` | scalony obraz firmware (flash od `0x0000`) |

---

## Funkcje firmware

- ekran powitalny + **TFT 3,5" ILI9488** (480×320, tryb poziomy)
- **czteropozycyjny przełącznik pasm** (2P4T, GPIO32/33/25/26):
  - 0 = 80 m, 1 = 40 m, 2 = 20/17 m + 30 m, 3 = 15/10 m
- filtry **XF-LPF-HF** przełączane rejestrem **74HC595**
- tryb **AUTO / MANUAL** (przycisk: krótko = SSB/AM, długo = AUTO/MANUAL)
- **CAT**: G90 COMM 3,5 mm, 19200 8N1 TTL 3,3 V (TX = GPIO17, RX = GPIO15)
- **PTT**: G90 ACC pin 1 → R1 10 kΩ → GPIO16
- **RTC DS3231** (SDA = GPIO1, SCL = GPIO3), VCC 3,3 V przez zworkę ZW2
- brak pomiarów SWR/ALC/HV/TEMP
- opcja `BAND_SWITCH` w `config.h`: `1` = 4-poz. rotka (domyślne), `0` = RS16 16-poz. + silnik

## Płytka (KiCad)

- **81 × 70 mm**, 1 warstwa miedzi (**B.Cu**), nadruk **F.SilkS**, 4 otwory M2.5
- złącza: `J1 ACC`, `J2/J3` (ESP32), `J4/J5` pady P1…P38, `J6 miniPA`,
  `J7 5V/GND`, `J8 CAT`, `J9 RTC`
- zworki: **ZW1** (V1 → P31 = J3.12 = GPIO16), **ZW2** (3V3 → RTC_VCC)
- napisy na B.Cu (lustrzane, czytelne z dołu): `SP9TNV`, `XIEGU G90`,
  `Sterownik Wzmacniacza Liniowego 70W`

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
| 13 | P15 | **filtr F3 = 15/10 m** (K4) | — |
| 14 | P12 | **filtr F2 = 20/17 m** (K3) | + 74HC595 LATCH (opcja) |
| 15 | P35 | **CAT_RX** → J8.2 (tip, COMM 3,5 mm) | TTL 3,3 V, 19200 8N1 |
| 16 | P31 | **PTT_IN** (ACC pin 1 → R1 10 kΩ) | opcja licznika RF (`PIN_RF_TAP`) |
| 17 | P30 | **CAT_TX** → J8.1 (ring, COMM 3,5 mm) | TTL 3,3 V |
| 18 | P28 | **TFT SCLK** | — |
| 19 | P27 | enkoder **KEY** (przycisk) | INPUT_PULLUP |
| 21 | P25 | **filtr F0 = 80 m** (K1) | + 74HC595 DATA (opcja) |
| 22 | P22 | **filtr F1 = 40 m** (K2) | + 74HC595 CLK (opcja) |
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

## Wgrywanie

```
esptool.py --chip esp32 --port COMx --baud 115200 write_flash 0x0 bin/hf_pa_controller_merged.bin
```

Pinout i BOM: `firmware/docs/PINOUT.md`, `firmware/docs/bom.md`.

---

## Autor

- **Rozwój:** Tomasz SP9TNV
- **Kontakt:** SP9TNV@gmail.com

---

## Licencja

[MIT](LICENSE) © 2026 Tomasz SP9TNV
