#pragma once
#include <Arduino.h>

/* --------------------- Ekran powitalny (splash) ----------------------- */
#define FW_VERSION   "1.0"      /* wersja firmware na ekranie powitalnym   */
#define FW_CALLSIGN  "SP9TNV"   /* znak krotkofalowca                      */
#define FW_AUTHOR    "Tomasz SP9TNV"  /* autor - okno informacyjne (obrot)   */
#define HW_REVISION  "1.0"      /* rewizja plytki hf_pa_controller         */
#define INFO_WINDOW_MS 8000UL   /* okno info: auto-zamkniecie [ms]         */
#define SPLASH_MS    2500       /* czas wyswietlania splash [ms], 0=wylacz */

/* Diagnostyka po USB-UART (pin 1 TX0 / 3 RX0). GPIO1/3 sa teraz wolne. */
#define SERIAL_DEBUG     0

/* -------------- Podswietlenie TFT (PWM) i kontrast ekranu -------------
 * PIN_TFT_BL : pin LED/BL modulu ILI9488 sterowany PWM (LEDC 20 kHz).
 *   -1 = brak PWM (BL na 3V3) - jasnosc w menu bez efektu.
 *   GPIO4 jest wolny (enkoder A/B przeniesiony na 34/35, TFT RST = -1).
 * WARIANT BEZ TRANZYSTORA (BL wprost z GPIO4):
 *   podlacz GPIO4 -> BL, TFT GND -> GND (zasilanie modulu nadal 3V3).
 *   UWAGA: GPIO4 to pin 3,3 V o wydajnosci ~20 mA ciaglej (max 40 mA),
 *   a podswietlenie 3,5" pobiera zwykle 50..150 mA!  Zmierz prad BL
 *   (amperomierz w obwodzie BL) zanim podlaczysz wprost:
 *     - <= 20 mA  -> mozesz laczyc wprost (PWM dziala, jasnosc w menu OK),
 *     - >  20 mA  -> dodaj rezystor szeregowy (100..220 Ohm) az prad
 *                    spadnie <= 20 mA (podswietlenie bedzie ciemniejsze)
 *                    ALBO wroc do tranzystora NPN (BC547/2N2222),
 *                    ALBO ustaw BL_MAX_PCT mniej niz 100%.
 *   Bezpieczniej: ogranicz maksymalne wypelnienie PWM (BL_MAX_PCT 50..60)
 *   - przetwarzanie PWM nadal plynie, a sredni prad jest mniejszy.
 * WARIANT Z TRANZYSTOREM (zalecany przy >20 mA):
 *   GPIO4 -> 1k -> baza NPN (BC547/2N2222), E -> GND, C -> BL
 *   (albo MOSFET 2N7002: bramka <- GPIO4, zrodlo -> GND, dren -> BL).
 * Kontrast = krzywa gamma ILI9488 (komendy 0xE0/0xE1), 50 = fabryczna. */
#define PIN_TFT_BL       4
#define BL_MAX_PCT     100      /* max % PWM na BL: 100 = pelny zakres; bez tranzystora ustaw 50 */
#define BL_ACTIVE_HIGH    1
#define BL_PWM_FREQ    20000
#define BL_PWM_BITS        8
/* Zegar lokalny HH:MM w prawym dolnym rogu ekranu.
 * Brak RTC z bateria - czas liczony z millis() i zrzucany do NVS co
 * CLOCK_SAVE_MS. Ustawianie: menu GODZINA/MINUTA albo Serial: T=HH:MM:SS */
#define CLOCK_ENABLE      1
#define CLOCK_DEFAULT_H   12
#define CLOCK_DEFAULT_M   0
#define CLOCK_12H_DEFAULT 0  /* 0 = 24H, 1 = 12H z AM/PM (zmienialne w menu) */

/* --- WiFi + NTP: zegar z internetu (czas lokalny wg NTP_TZ) --- */
#define WIFI_ENABLE       1
#define WIFI_TRY_MS    15000UL  /* czas proby jednej sieci (potem przelaczenie 1 <-> 2) */
#define NTP_TZ        "CET-1CEST,M3.5.0,M10.5.0/3"  /* Polska: CET/CEST + DST */
#define NTP_SERVER1   "pool.ntp.org"
#define NTP_SERVER2   "time.google.com"

/* --- tryb AP (konfiguracja przez WWW, jak w esp32-ham-clock) ---
 * Gdy brak zapisanej sieci albo nie udalo sie polaczyc -> ESP32 widoczne jako AP
 * "Wzmacniacz Liniowy KF 70W" (haslo AP_PASS). Po polaczeniu z siecia domowa
 * (WWW lub menu) AP jest wylaczany - nazwa znika z listy sieci. */
#define AP_SSID          "Wzmacniacz Liniowy KF 70W"
#define AP_PASS          "1234567890"
#define AP_FALLBACK_MS   40000UL  /* po tylu ms nieudanego STA wlaczamy stabilny AP (portal) */
#define AP_RETRY_MS      60000UL  /* w portalu (bez klienta) po tylu ms ponawiamy probe STA */

/* --- test z WWW: symulacja automatycznego przelaczania pasm ---
 * Przelacza przekazniki LPF co BAND_TEST_STEP_MS przez wszystkie pasma.
 * WOLNO go robic tylko z antena albo sztucznym obciazeniem (dummy load). */
#define BAND_TEST_STEP_MS 1500UL
/* test z WWW: klikanie pojedynczych przekaznikow LPF (F0..F3 po kolei) */
#define FILT_TEST_ON_MS   600UL
#define FILT_TEST_OFF_MS  300UL
/* reczne wymuszenie filtra z WWW (HOLD) samo wraca do sterowania z pasma */
#define FILT_HOLD_MAX_MS  300000UL
#define CLOCK_SAVE_MS     600000UL  /* zrzut czasu do NVS co 10 min */


/* ------------------- Zegar RTC ZS-042 (DS3231, I2C) - zlacze J9 ---------
 * Modul ZS-042 = DS3231 + AT24C32 (I2C: 0x68 / 0x57), podtrzymanie z baterii.
 * Plytka: J9 (JST XH 1x04, raster 2,54 mm):
 *   1 = GND, 2 = VCC 3V3 (J2 pin 1, przez zworke ZW2),
 *   3 = SDA = GPIO1 (TX0), 4 = SCL = GPIO3 (RX0).
 * UWAGA: GPIO1/3 to UART0 (mostek USB-serial) - RTC i SERIAL_DEBUG nie
 * dzialaja razem. Przy RTC_ENABLE 1 ustaw SERIAL_DEBUG 0.
 * Modul ma pull-upy 4,7 k do VCC - zasilaj z 3V3 (nie z 5V).
 * Kod: src/rtc.cpp (odczyt/zapis DS3231 bez biblioteki zewnetrznej).
 *   start      : czas + date z DS3231 (jesli OSF = 0)
 *   NTP        : po synchronizacji zegar DS3231 jest ustawiany z NTP
 *   brak NTP   : co RTC_POLL_MS zegar lokalny jest korygowany z DS3231
 *   menu/serial: reczna zmiana godziny/minuty/daty -> zapis do DS3231 */
#define RTC_ENABLE    1
#define PIN_RTC_SDA   1
#define PIN_RTC_SCL   3
#define RTC_POLL_MS   60000UL  /* korekta zegara lokalnego z DS3231 [ms]   */

#if RTC_ENABLE && SERIAL_DEBUG
#error "RTC_ENABLE 1 (GPIO1/3 = UART0) wyklucza SERIAL_DEBUG 1 - ustaw SERIAL_DEBUG 0"
#endif
#if RTC_ENABLE && !CLOCK_ENABLE
#error "RTC_ENABLE 1 wymaga CLOCK_ENABLE 1"
#endif

#define BRIGHT_DEFAULT    80      /* jasnosc startowa 0..100 [%]              */
#define CONTRAST_DEFAULT  50      /* kontrast startowy 0..100 (50 = fabryczny) */
#define ENC_LONG_MS     2000      /* przytrzymanie SW enkodera = menu ekranu  */
#define SETTINGS_TIMEOUT_MS 10000 /* wyjscie z menu po bezczynnosci [ms]      */

/* -------------------- Wyswietlacz ILI9488 3.5" (SPI) -------------------
 * Konfiguracja drivera TFT_eSPI (piny MOSI/SCLK/MISO) jest w platformio.ini
 * (build_flags). Ponizej tylko piny sterujace CS/DC/RST. */
#define PIN_TFT_CS    5
#define PIN_TFT_DC    2
#define PIN_TFT_RST  -1       /* -1 = RST modulu -> 3V3; GPIO4 wolne dla enkodera */

/* --------------- Przelacznik RS16 - kod pozycji (4 bity BCD) ----------- */
#define PIN_RS_A0   32
#define PIN_RS_A1   33
#define PIN_RS_A2   25
#define PIN_RS_A3   26
#define RS_ACTIVE_LOW  1   /* 1 = pozycja kodowana stanem LOW na listku   */
                           /* 0 = pozycja kodowana stanem HIGH            */
/* Uwaga: jesli pod RS16 montujesz gotowy "enkoder BCD", to A0..A3 to jego
 * 4 liny. Wartosci (0..15) rosna z obrotem zgodnym ze wskazowkami zegara.
 * Przy odwroconej kolejnosci zamien przewody lub podmien wartosci rsPos. */

/* ---------------- Zrodlo recznego wyboru pasma --------------------------
 * BAND_SWITCH 1 = 4-pozycyjny przelacznik obrotowy (reczenie) (AKTYWNE).
 *                 Linie P0..P3 - aktywna pozycja domyka linie do masy.
 * BAND_SWITCH 0 = RS16 (16 poz.) z silniczkiem i odczytem BCD (opcja).
 * Mapowanie pozycji rotki na pasma: ROTARY_MAP w src/bands.cpp.           */
#define BAND_SWITCH  1

#if BAND_SWITCH == 1
#define PIN_ROT_A    32
#define PIN_ROT_B    33
#define PIN_ROT_C    25
#define PIN_ROT_D    26
#define ROT_ACTIVE_LOW 1   /* 1 = aktywna pozycja domyka linie do masy        */
#endif

/* ---------------- Enkoder obrotowy: AUTO / MANUAL -----------------------
 * EC11 / KY-040 (A, B, opcjonalnie SW).  Wspolny styk enkodera -> GND.
 *   obrot w prawo (CW)   -> AUTO   (pasmo z CAT / sondy RF)
 *   obrot w lewo  (CCW)  -> MANUAL (pasmo z przelacznika 4-poz.)
 *   SW (klik)            -> wejscie w wybor trybu: AUTO / MANUAL
 *   SW (klik) ponownie   -> zatwierdzenie wyboru
 * UWAGA: piny 19 i 4 byly TFT MISO / TFT RST - w platformio.ini ustawiono
 * TFT_MISO=-1 i TFT_RST=-1, czyli: MISO ekranu zostaw wolne, RST -> 3V3/EN.
 * Przycisk SW: GPIO12 to pin strapping (MTDI, musi byc LOW przy starcie),
 * dlatego SW wymaga zewnetrznego 10 k do GND i zwarcia do 3V3 (ENC_SW_ACTIVE_HIGH 1). */
#define ENCODER_ENABLE 1
#define PIN_ENC_A      35     /* 34/35 = tylko wejscia (brak pull-up w ESP32) */
#define PIN_ENC_B      34
#define ENC_EXT_PULLUP 1      /* 1 = dodaj pull-up 10k A/B do 3V3 (INPUT)    */
#define ENC_QUARTERS_PER_STEP 4  /* cwiartek kwadratury na 1 detent (EC11=4) */
#define ENC_GLITCH_NS   1000     /* filtr drgan PCNT [ns]                     */
/* Enkoder 5-pinowy modulu (5V, KEY, S2, S1, GND):
 *   S1  -> GPIO35 (A), S2 -> GPIO34 (B), KEY -> GPIO19 (SW), GND -> GND,
 *   pin "5V" modulu zasil z 3V3 (NIE z 5V - GPIO ESP32 nie sa 5V-tolerant,
 *   a pull-upy modulu podciagaja S1/S2/KEY do VCC).
 * KEY (przycisk) jest na GPIO19, nie na GPIO12 - GPIO12 to pin strapping
 * (MTDI, musi byc LOW przy resecie -> wybral by 1,8 V dla flash!). */
#define PIN_ENC_SW     19     /* KEY: klik = tryb, hold 2 s = menu ekranu  */
#define ENC_SW_ACTIVE_HIGH 0  /* 0 = KEY zwiera do GND (INPUT_PULLUP)      */
                               /* 1 = KEY podaje 3V3+ (INPUT_PULLDOWN)      */
/* Dodatkowy przycisk MENU (opcjonalny, np. gdy KEY nie dziala): -1 = brak */
#define PIN_BTN_MENU  -1
#define MODE_SEL_TIMEOUT_MS 6000 /* samoczynne wyjscie z wyboru trybu [ms]   */

/* ------------------- Silnik DC napedu RS16 (H-most) -------------------- */
/* MOTOR_ENABLE 1 = silniczek RS16 wlaczony: IN1=13, IN2=12 (mostek H).
 * UWAGA: GPIO13 = takze K4 (15/10 m). Przy MOTOR_ENABLE 1 filtr K4 trzeba
 * sterowac przez 74HC595 (FILTER_DRIVE 0); przy 0 gpio13 jest wolne.   */
#define MOTOR_ENABLE   0
#define PIN_MOTOR_IN1  13
#define PIN_MOTOR_IN2  12
#define PIN_MOTOR_PWM  -1     /* pin EN/ENA h-mostu; -1 = soft-PWM na IN  */
#define MOTOR_SPEED_SLOW  70  /* (0..255) predkosc podejscia / dokladna    */
#define MOTOR_SPEED_FAST 255  /* (0..255) szybki obrot do celu             */

/* ---------------- Sterowanie filtrami XF-LPF-HF -------------------------
 * Plytka XF-LPF-HF: 4 przekazniki 12 V (SRD-12VDC), 4 dlawiki toroidalne,
 * pad zasilania "12V".  Zlacze pasm 5-pin (numeracja od dolu):
 *   pin 1 / F0 = 80 m      -> GPIO21  (FILTER_GPIO_0)
 *   pin 2 / F1 = 40 m      -> GPIO22  (FILTER_GPIO_1)
 *   pin 3 / F2 = 20/17 m   -> GPIO14  (FILTER_GPIO_2)
 *   pin 4 / F3 = 15/10 m   -> GPIO13  (FILTER_GPIO_3)
 *   pin 5      = GND       -> GND wspolna z ESP32
 * Brak dedykowanego filtra 30 m - pasmo 30 m uzywa F2 (20/17 m).
 * Zasilanie cewek: +12 V z 7812/bucka (z +13,8 V), GND wspolna z ESP32.
 * Sterowanie 1 linia na przekaznik -> tryb 1 (bezposrednio GPIO).
 *   FILTER_DRIVE 0 = rejestr przesuwny 74HC595 (DATA/CLK/LATCH)
 *   FILTER_DRIVE 1 = bezposrednio GPIO (1 linia na przekaznik)  <-- domyslnie
 *   FILTER_DRIVE 2 = dekoder BCD (np. 74HC138/139: 3 linie adresu A0..A2)
 * ------------------------------------------------------------------------ */
#define FILTER_DRIVE     1
#define FILTER_COUNT     4    /* 4 przekazniki K1..K4 na plytce              */

/* tryb 0: 74HC595 */
#define PIN_SR_DATA      21
#define PIN_SR_CLK       22
#define PIN_SR_LATCH     14
#define SR_ACTIVE_LOW    0

/* tryb 1: bezposrednie GPIO, po jednym pinie na przekaznik K1..K4.
 * Piny 21/22/14/13; GPIO13 jest wolne, bo w trybie rotki silnik nieuzywany
 * (BAND_SWITCH 1); GPIO1/3 (UART0) wolne dla SERIAL_DEBUG. */
#define FILTER_GPIO_0    21
#define FILTER_GPIO_1    22
#define FILTER_GPIO_2    14
#define FILTER_GPIO_3    13
#define FILTER_PIN_LIST  { FILTER_GPIO_0, FILTER_GPIO_1, FILTER_GPIO_2, FILTER_GPIO_3 }

/* tryb 2: dekoder BCD (A0 = LSB, 3 bity >= 5 filtrow) */
#define FILTER_BCD_BITS  3
#define FILTER_BCD_A0    21
#define FILTER_BCD_A1    22
#define FILTER_BCD_A2    14

/* 0 = wybrany filtr = HIGH na GPIO (tak jest z driverem NPN BC547: GPIO HIGH
 *     -> baza 0,65 V -> tranzystor sciaga pin J4 XF-LPF-HF do GND -> cewka 12 V).
 * 1 = aktywny LOW (gdy GPIO laczone WPROST do plytki filtra, bez tranzystora).
 * Mozna przelaczyc w locie: /cmd?action=filtinv&v=0|1 albo przycisk w WWW. */
#define FILTER_ACTIVE_LOW 0

/* ---------- czujnik temperatury RADIATORA: termistor NTC (ADC1) --------
 * Dzielnik: 3V3 --[NTC_SERIES]-- GPIO36 (pad P3, ADC1_CH0) --[NTC]-- GND
 *   + 100 nF rownolegle do NTC (filtr), przewody skrecic.
 * Termistor z zasilacza serwerowego: 11,7 kohm przy ~21 C -> R25 = 10 kohm,
 * B (beta) typowo 3435..3950. Jesli znasz B dokladnie - wpisz; inaczej
 * zostaw 3950 i skoryguj NTC_TEMP_OFF (przesuniecie w C).
 * NTC_PIN nie moze kolidowac z PIN_RF_VOX (RF_VOX 1).                     */
#define NTC_ENABLE       1
#define NTC_PIN          36        /* pad P3 - wolny (RF_VOX 0)            */
#define NTC_SERIES       10000.0f  /* rezystor gorny dzielnika [ohm]       */
#define NTC_R25          10000.0f  /* opor NTC w 25 C [ohm]                */
#define NTC_BETA         3950.0f   /* wspolczynnik B [K]                   */
#define NTC_TEMP_OFF     0.0f      /* korekta wskazania [C]                */
#define NTC_T_WARN       65        /* ostrzezenie na ekranie [C]           */
#define NTC_T_ALARM      80        /* domyslny prog graniczny [C]          */

/* ---- prog graniczny radiatora + kalibracja NTC (z enkodera, okno INFO) ----
 * Ekran pasma: temperatura radiatora obok daty - ZIELONA ponizej progu,
 * CZERWONA od progu granicznego. Powyzej progu krytycznego (graniczny +
 * RAD_CUT_MARGIN) firmware sam odcina nadawanie: KEY OFF -> STOP TX.         */
#define RAD_LIMIT_DEFAULT 80      /* prog graniczny [C] (czerwony)          */
#define RAD_LIMIT_MIN     40
#define RAD_LIMIT_MAX     105
#define RAD_CUT_MARGIN    5       /* krytyczna = graniczny + 5 C -> STOP TX */
#define RAD_RESTORE_HYST  3       /* powrot TX ponizej krytycznej - 3 C     */
#define NTC_CAL_LIMIT     5.0f    /* zakres kalibracji czujnika +-5 C       */

/* progi dla temperatury WNETRZA obudowy (DS3231) - kolor na ekranie  */
#define CLOCK_T_WARN     45
#define CLOCK_T_ALARM    60

#if NTC_ENABLE && RF_VOX && (NTC_PIN == PIN_RF_VOX)
#error "NTC_PIN koliduje z PIN_RF_VOX - ustaw inny pin (np. 39 / pad P4)"
#endif

/* -------------------- Kluczowanie T/R (wzmacniacz miniPA) -------------
 * Schemat HF-miniPA REV:1280401 (2x IRF530N push-pull): wejscie PTT kluczy
 * tranzystor PNP (emiter na +13,8 V), czyli TX = zwarcie PTT do MASY.
 * NIE podlaczaj GPIO bezposrednio do PTT (na linii jest +13,8 V)!
 * Steruj przez NPN (BC547/2N2222 + R 1k na bazie) lub optoizolator (PC817):
 *   GPIO HIGH -> tranzystor przewodzi -> PTT do masy = TX.
 * Przy takim driverze zostaw KEY_ACTIVE_LOW 0.
 * KEY_ACTIVE_LOW 1 = TX wlaczany stanem LOW (driver odwracajacy).         */
#define KEY_ACTIVE_LOW  0

/* ------------------- Kluczowanie TX (przekaznik T/R) -------------------
 * Wariant "PTT przez ACC": kontroler jest PTT-masterem.
 *   PTT (stopka/klucz) -> PIN_PTT_IN (GPIO16, zwierane do GND)
 *   GPIO27 KEY_OUT -> dwa NPN (BC547/2N2222 + 1k na bazie, E->GND):
 *       1) K -> PTT miniPA (zwarcie do masy = TX)
 *       2) K -> ACC PTT G90 (gorny rzad, lewy pin; zwarcie do GND = TX)
 *   GND: ESP32 <-> ACC GND (dolny rzad, srodkowy pin) <-> miniPA <-> PSU.
 * Gdy KEY_ACTIVE_LOW 0: GPIO27 HIGH = TX (oba NPN przewodza).            */
#define PIN_KEY_OUT   27       /* HIGH = TX (miniPA PTT; Q2/ACC PTT NIE!)    */
#define PIN_PTT_IN    16       /* wejscie TX: G90 ACC pin 1 (PTT, LOW=TX);
                                * -1 = brak; do tego pinu mozna tez dac stopke */
#define PTT_ACTIVE_LOW 1       /* 1 = PTT zwierane do GND (INPUT_PULLUP)    */
                               /* 0 = PTT podaje +3,3 V (HIGH = TX)         */
#define TX_HOLD_MS    80       /* trzymaj TX po zaniku sygnalu [ms]         */

/* ------------- Auto-kluczowanie z detektora RF (VOX RF) ---------------
 * OPCJONALNE (domyslnie 0): rozwiazanie standardowe to G90 ACC pin 1
 * (PTT) -> PIN_PTT_IN 16: radio samo podciaga ten pin do L w TX
 * (pin jest wejsciem I wyjsciem - patrz manual G90 / dokument CAT).
 * Wlacz RF_VOX 1 tylko gdy nie ma dostepu do ACC: maly detektor diodowy
 * z wyjscia G90 (przed PA) -> ADC GPIO36, ADC >= prog = TX.
 * W kazdym wariancie NIE montuj Q2 (ACC PTT z KEY_OUT) - ACC pin 1
 * jest juz sterowany przez radio (petla TX!).                       */
#define RF_VOX            0      /* 1 = auto-TX z detektora RF (zapas)       */
#define PIN_RF_VOX        36     /* ADC1_CH0 (tylko wejscie, bez pull-up)   */
#define RF_VOX_ADC_ON     700    /* prog zalaczenia TX (0..4095)            */
#define RF_VOX_ADC_OFF    350    /* histereza: ponizej = RX                 */
#define RF_VOX_HOLD_MS    150    /* podtrzymanie PA po zaniku RF [ms]       */

/* ------- Licznik czestotliwosci / obecnosc sygnalu (auto-pasm) --------
 * RF_COUNTER 0 = brak sondy RF (wtedy GPIO16 wolny na PIN_PTT_IN,
 *                 pasmo tylko z rotki = tryb MANUAL).
 * RF_COUNTER 1 = sonda RF na PIN_RF_TAP (wtedy PIN_PTT_IN ustaw inny pin). */
#define RF_COUNTER    0
#define PIN_RF_TAP    16       /* obecnosc sygnalu / licznik (przez preskaler)
                                * Zalecany preskaler :64 (74HC393 /64 albo MB506),
                                * wowczas max ok. 30 MHz / 64 = 470 kHz impulsow. */
#define FREQ_DIVIDER  64       /* podzial preskalera (1 = bez preskalera)   */
#define FREQ_GATE_MS  200      /* okno pomiaru czestotliwosci [ms]           */
#define FREQ_GLITCH_NS 800    /* filtr impulsow PCNT w nanosekundach.
                                * Przy DIVIDER=1 ustaw malo (np. 40) lub 0. */
#define FREQ_RX_THR   20000    /* ponizej tej czestotliwosci uznaj "brak TX" */
#define FREQ_MIN      3000000UL
#define FREQ_MAX      30000000UL

/* ------------------- Start: AUTO czy MANUAL ----------------------------- */
#define BAND_AUTO_START 0      /* 0 = start w MANUAL (tylko rotka)          */
                               /* 1 = start w AUTO (CAT / sonda / rotka)    */

/* ----------------------------- Przycisk -------------------------------- */
#define PIN_BUTTON    0        /* GPIO0/BOOT (zwiera do masy)               */
#define BUTTON_MODE_HOLD_MS 700  /* dluzsze trzymanie = AUTO/MANUAL         */

/* ------------------------------- Tryby --------------------------------- */
#define MODE_SSB 0   /* SSB: LSB ponizej 10 MHz, USB powyzej 10 MHz (wg pasma) */
#define MODE_AM  1
#define MODE_COUNT 2 /* CW usuniete - przycisk przelacza SSB <-> AM */

/* --------------- CAT do transceivera Xiegu G90 (Icom-ASCII) ------------ */
/* Gniazdo COMM 3,5 mm z LEWEJ strony glowicy G90 to TTL UART 3,3 V:
 *   tip (czubek)   = TXD (G90 -> ESP32)   -> PIN_CAT_RX (GPIO15)
 *   ring (piercien)= RXD (ESP32 -> G90)   -> PIN_CAT_TX (GPIO17)
 *   sleeve (tuleja)= GND                  -> GND
 * Oryginalny kabel "USB-3.5mm" ma konwerter USB-UART w obudowie wtyku USB,
 * wiec do ESP32 laczymy sie wprost (bez USB-Host).  19200 bod, 8N1.
 * Wtyk TRS (3 zyly); mono TS zwiera ring z tuleja - nie uzywac!           */
#define CAT_ENABLE     1        /* 1 = CAT jako zrodlo czestotliwosci;      */
                                /*     brak odpowiedzi -> powrot do RF      */
#define PIN_CAT_RX     15       /* linia RX (TTL 3.3 V) z transceivera      */
#define PIN_CAT_TX     17       /* linia TX (TTL 3.3 V) do transceivera     */
#define CAT_BAUD       19200
#define CAT_POLL_MS    400      /* co ile ms pytac o czestotliwosc (FA;)    */
#define CAT_MODE_POLL_MS 2000   /* co ile ms pytac o tryb (MD;)             */
#define CAT_TIMEOUT_MS 3000     /* brak odpowiedzi przez ten czas = brak CAT */

/* ---------------------------- Serial (debug) --------------------------- */
#define SERIAL_BAUD      115200
#define SERIAL_PERIOD_MS 1000
