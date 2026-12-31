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
