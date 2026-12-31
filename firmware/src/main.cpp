#include <Arduino.h>
#include "config.h"
#include "bands.h"
#include "freq_counter.h"
#include "rotary.h"
#include "encoder.h"
#include "pa.h"
#include "cat.h"
#include "ui.h"
#include <string.h>
#include <Preferences.h>
#include <strings.h>
#include "net.h"
#include "rtc.h"

/* =======================  stan globalny  ============================== */
static UiState   st;

static uint8_t   g_mode     = MODE_SSB;
static bool      g_autoMode = (BAND_AUTO_START != 0);
static int       g_bandIdx  = -1;

static uint32_t  s_txUntil          = 0;
#if RF_VOX
static int       s_voxRaw           = 0;
static bool      s_voxOn            = false;
#endif
static bool      s_modeSel          = false;  /* trwa wybor AUTO/MANUAL (enkoder) */
static uint32_t  s_modeSelUntil     = 0;
#if BAND_SWITCH == 0
static uint32_t  s_autoOverrideUntil = 0;  /* reczny obrot RS16 nadpisuje AUTO */
static int       s_lastStable       = -1;
static int       s_changeCand       = -1;
static uint32_t  s_changeSince      = 0;
static bool      s_automoving       = false;
#endif

/* ---- menu ustawien ekranu (jasnosc / kontrast), zapis w NVS ---- */
static bool      s_btnClick  = false; /* krotki klik przycisku w menu/edytorze */
static uint8_t   s_menu      = 0;    /* 0 = brak, 1 = jasnosc, 2 = kontrast */
static uint32_t  s_menuUntil = 0;
static uint8_t   s_bright    = BRIGHT_DEFAULT;
static uint8_t   s_contrast  = CONTRAST_DEFAULT;

#if CLOCK_ENABLE
static uint32_t  s_clockBase   = (uint32_t)CLOCK_DEFAULT_H * 3600u
                               + (uint32_t)CLOCK_DEFAULT_M * 60u;
static uint32_t  s_clockBaseMs = 0;
static uint32_t  s_clockSavedAt = 0;
static bool      s_clock12h   = (CLOCK_12H_DEFAULT != 0);

static uint32_t clockNow() {
    return (s_clockBase + (millis() - s_clockBaseMs) / 1000u) % 86400u;
}
static void clockSet(uint32_t secOfDay) {
    s_clockBase   = secOfDay % 86400u;
    s_clockBaseMs = millis();
}
#endif

/* ---- menu WiFi + edytor tekstu (enkoder) ---- */
static bool      s_wifiMenu   = false;
static uint8_t   s_wifiSel    = 0;      /* 0 = SSID, 1 = HASLO, 2 = POLACZ */
static bool      s_editActive = false;
static bool      s_scanMenu   = false;
static uint8_t   s_scanSel    = 0;
static uint8_t   s_scanTop    = 0;
static int       s_scanCount  = -1;
static bool      s_editFromScan = false;
static char      s_editSsid[33];
static uint8_t   s_editWhich  = 0;
static char      s_editBuf[33];
static uint8_t   s_editPos    = 0;
static uint8_t   s_editIdx    = 1;      /* 0 = DEL, 1..N = EDIT_CHARS[idx-1] */
static const char EDIT_CHARS[] =
    " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.";

static void wifiShow() {
    ui_wifi_menu(s_wifiSel, net_ssid(), net_pass(), net_status(), net_ip(),
                 s_scanCount == -1);
}

static void scanShow() {
    ui_wifi_scan(s_scanSel, s_scanTop, s_scanCount, s_scanCount == -1);
}

static void scanBegin() {
    s_scanSel = 0;
    s_scanTop = 0;
    s_scanMenu = true;
    if (net_scanPoll() != -1) {        /* skan juz trwa? to go nie startuj od nowa */
        s_scanCount = -1;
        net_scanStart();
    } else {
        s_scanCount = -1;
    }
    scanShow();
}

static void editShow() {
    uint8_t n = (uint8_t)(strlen(EDIT_CHARS) + 1);
    char cand = (s_editIdx == 0) ? '\b' : EDIT_CHARS[(s_editIdx - 1) % (n - 1)];
    ui_text_edit(s_editWhich == 0 ? "SSID" : "HASLO", s_editBuf, s_editPos,
                 cand, s_editWhich == 1);
}

static void editBegin(uint8_t which) {
    if (which == 0) {
        s_editFromScan = false;
        strlcpy(s_editBuf, net_ssid(), sizeof(s_editBuf));
    } else if (s_editFromScan) {
        strlcpy(s_editBuf, (strcmp(s_editSsid, net_ssid()) == 0) ? net_pass() : "",
                sizeof(s_editBuf));
    } else {
        strlcpy(s_editBuf, net_pass(), sizeof(s_editBuf));
    }
    s_editWhich  = which;
    s_editPos    = (uint8_t)strlen(s_editBuf);
    s_editIdx    = 1;
    s_editActive = true;
    editShow();
}

static void editCommit() {
    char ssid[33], pass[65];
    strlcpy(ssid, net_ssid(), sizeof(ssid));
    strlcpy(pass, net_pass(), sizeof(pass));
    if (s_editWhich == 0) strlcpy(ssid, s_editBuf, sizeof(ssid));
    else                  strlcpy(pass, s_editBuf, sizeof(pass));
    if (s_editFromScan && s_editWhich == 1) strlcpy(ssid, s_editSsid, sizeof(ssid));
    net_setCredentials(ssid, pass);
    s_editFromScan = false;
    s_editActive = false;
    wifiShow();
}

/* ---- data: z NTP, a bez NTP z NVS + przekroczenie polnocy ---- */
static uint8_t  s_dateD = 1, s_dateM = 1;
static uint16_t s_dateY = 2024;
static uint32_t s_clockPrev = 0;

static void dateNextDay() {
    static const uint8_t mdays[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    uint8_t lim = mdays[(s_dateM >= 1 && s_dateM <= 12) ? s_dateM - 1 : 0];
    bool leap = ((s_dateY % 4 == 0 && s_dateY % 100 != 0) || s_dateY % 400 == 0);
    if (s_dateM == 2 && leap) lim = 29;
    if (++s_dateD > lim) {
        s_dateD = 1;
        if (++s_dateM > 12) { s_dateM = 1; s_dateY++; }
    }
}

static void dateSave() {
    Preferences p;
    p.begin("pa", false);
    p.putUInt("date", (uint32_t)s_dateY * 10000u
                     + (uint32_t)s_dateM * 100u + s_dateD);
    p.end();
}

#if RTC_ENABLE
/* ---- DS3231 na J9 (I2C GPIO1/3): czas trzyma bateria modulu ---- */
static bool     s_rtcOk      = false;
static uint32_t s_rtcPollAt  = 0;

static void rtcSaveNow() {          /* zegar lokalny + data -> DS3231 */
#if CLOCK_ENABLE
    if (!s_rtcOk) return;
    uint32_t c = clockNow();
    rtc_set((uint8_t)(c / 3600u), (uint8_t)((c / 60u) % 60u),
            (uint8_t)(c % 60u), s_dateD, s_dateM, s_dateY);
#endif
}

static void rtcLoadNow() {          /* DS3231 -> zegar lokalny + data */
    uint8_t h, mi, sec, dd, mo;
    uint16_t yy;
    if (!s_rtcOk || !rtc_get(&h, &mi, &sec, &dd, &mo, &yy)) return;
#if CLOCK_ENABLE
    clockSet((uint32_t)h * 3600u + (uint32_t)mi * 60u + sec);
#endif
    if (dd != s_dateD || mo != s_dateM || yy != s_dateY) {
        s_dateD = dd; s_dateM = mo; s_dateY = yy;
        dateSave();
        ui_setDate(s_dateD, s_dateM, s_dateY);
    }
}
#endif

static uint8_t pctClamp(int v) {
    return (uint8_t)(v < 0 ? 0 : (v > 100 ? 100 : v));
}

static void settingsLoad() {
    Preferences p;
    p.begin("pa", true);
    s_bright   = p.getUChar("bl", BRIGHT_DEFAULT);
    s_contrast = p.getUChar("ct", CONTRAST_DEFAULT);
#if CLOCK_ENABLE
    uint32_t c = p.getUInt("clk", 0xFFFFFFFFu);
    if (c < 86400u) s_clockBase = c;
    s_clock12h = (p.getUChar("fmt", CLOCK_12H_DEFAULT) != 0);
#endif
    uint32_t dv = p.getUInt("date", 0);
    if (dv >= 20000101u && dv <= 29991231u) {
        s_dateY = (uint16_t)(dv / 10000u);
        s_dateM = (uint8_t)((dv / 100u) % 100u);
        s_dateD = (uint8_t)(dv % 100u);
    }
    p.end();
    if (s_bright > 100)   s_bright = BRIGHT_DEFAULT;
    if (s_contrast > 100) s_contrast = CONTRAST_DEFAULT;
}

static void settingsSave() {
    Preferences p;
    p.begin("pa", false);
    p.putUChar("bl", s_bright);
    p.putUChar("ct", s_contrast);
#if CLOCK_ENABLE
    p.putUInt("clk", clockNow());
    p.putUChar("fmt", s_clock12h ? 1 : 0);
#endif
    p.putUInt("date", (uint32_t)s_dateY * 10000u
                    + (uint32_t)s_dateM * 100u + s_dateD);
    p.end();
}

static void settingsShow() {
#if CLOCK_ENABLE
    uint32_t c = clockNow();
    ui_settings(s_menu, s_bright, s_contrast,
                (uint8_t)(c / 3600u), (uint8_t)((c / 60u) % 60u),
                s_dateD, s_dateM, s_dateY, s_clock12h, net_status());
#else
    ui_settings(s_menu, s_bright, s_contrast, 0, 0, 1, 1, 2024, false, net_status());
#endif
}

static void settingsClose() {
    s_menu = 0;
    s_btnClick = false;
    settingsSave();
    ui_full(st);
}

static uint32_t  tfast = 0;
#if SERIAL_DEBUG
static uint32_t  tser = 0;
#endif

/* Wstega wg pasma: ponizej 10 MHz LSB, powyzej 10 MHz USB. */
static const char* sidebandForBand(int b) {
    if (b >= 0 && b < NUM_BANDS)
        return (BANDS[b].loHz < 10000000UL) ? "LSB" : "USB";
    return "LSB";
}

/* nazwa trybu Icom (CAT) -> tekst na wyswietlaczu (CW -> LSB/USB wg pasma) */
static const char* catModeName(char c) {
    switch (c) {
        case '0':            return "LSB";
        case '1':            return "USB";
        case '2':            return "AM";
        case '3': case '7':  return sidebandForBand(g_bandIdx);
        case '4':            return "RTTY";
        case '5':            return "FM";
        case 'A': case 'a':  return "USB-D";
        case 'B': case 'b':  return "LSB-D";
        default:             return sidebandForBand(g_bandIdx);
    }
}

/* nazwa trybu z przycisku (brak CAT) */
static const char* btnModeName() {
    if (g_mode == MODE_AM) return "AM";
    return sidebandForBand(g_bandIdx);
}

/* ===============  wybor pasma / filtra / ustawienie RS16  ============== */
static void applyBandSelect(int b, bool driveMotor) {
    if (b < 0 || b >= NUM_BANDS) return;
    bool changed = (b != g_bandIdx);
    g_bandIdx = b;

    if (st.filterIdx != BANDS[b].filterIdx) {   /* raz na zmiane pasma (bez zalewu serialu) */
        st.filterIdx = BANDS[b].filterIdx;
        filter_set(st.filterIdx);
    }
    st.bandIdx = b;

    if (driveMotor) {
#if BAND_SWITCH == 0
        rotarySwitch.setTarget(BANDS[b].rsPos);
        s_automoving = true;
#endif
    } else if (!g_autoMode) {
#if BAND_SWITCH == 0
        rotarySwitch.setTarget(-1);
        s_automoving = false;
#endif
    }

    if (changed) {
#if SERIAL_DEBUG
        Serial.printf("BAND=%s idx=%d pos=%d filt=F%d\r\n",
                      BANDS[b].name, b, st.rsPos, st.filterIdx);
#endif
        ui_full(st);
    }
}

#if BAND_SWITCH == 1
/* 4-poz. przelacznik: aktywna pozycja zwiera swoja linie do GND.
 * Debounce 25 ms + pamietanie ostatniej poprawnej pozycji (przerwa
 * break-before-make nie kasuje pasma). */
static int      s_rotPos   = -1;
static int      s_rotRaw   = -1;
static uint32_t s_rotRawAt = 0;

static int rotPosStable() {
    int rp = rotaryRotPos();
    if (rp != s_rotRaw) { s_rotRaw = rp; s_rotRawAt = millis(); }
    if (rp >= 0 && rp != s_rotPos && (millis() - s_rotRawAt) >= 25) {
        s_rotPos = rp;
#if SERIAL_DEBUG
        Serial.printf("ROT pos=%d band=%s\r\n", rp,
                      (rp < ROTARY_BAND_COUNT)
                          ? BANDS[ROTARY_MAP[rp]].name : "?");
#endif
    }
    return s_rotPos;
}
#endif

#if BAND_SWITCH == 0
/* wykrywanie recznego obrotu RS16 (obejscie trybu AUTO na 10 s) */
static void trackRotation() {
    int pos = rotarySwitch.readPos();

    if (s_automoving) {                     /* silnik jedzie wlasnie do celu */
        if (!rotarySwitch.busy() && pos == rotarySwitch.target()) {
            s_automoving = false;
            s_lastStable = pos;
            s_autoOverrideUntil = 0;
        }
        s_changeCand = -1;
        return;
    }

    if (pos == s_lastStable) { s_changeCand = -1; return; }
    if (pos != s_changeCand) { s_changeCand = pos; s_changeSince = millis(); }
    else if (millis() - s_changeSince > 300) {
        s_lastStable = pos;
        s_autoOverrideUntil = millis() + 10000;
        s_changeCand = -1;
    }
}
#endif

/* ======================  AUTO / MANUAL  ================================= */
static void setAutoMode(bool on) {
    if (g_autoMode == on) return;
    g_autoMode = on;
    st.autoMode = on;
    if (!on) {
#if BAND_SWITCH == 0
        rotarySwitch.setTarget(-1);
        s_automoving = false;
#endif
    }
    ui_full(st);
#if SERIAL_DEBUG
    Serial.printf("AUTO=%d\n", g_autoMode ? 1 : 0);
#endif
}

/* ===========================  przycisk  ================================ */
static uint32_t s_btnDown = 0;
static bool s_btnWasDown = false;

static void handleButton() {
    bool down = (digitalRead(PIN_BUTTON) == LOW);
    if (down && !s_btnWasDown) s_btnDown = millis();
    if (!down && s_btnWasDown) {
        uint32_t held = millis() - s_btnDown;
        if (held >= 50) {
            if (held < BUTTON_MODE_HOLD_MS) {
                if (s_menu) {
                    s_btnClick = true;      /* w menu: kasowanie znaku w edytorze */
                } else {
                    g_mode = (g_mode + 1) % MODE_COUNT;  /* SSB <-> AM */
                    st.mode = g_mode;
                    strcpy(st.radioMode, btnModeName());
                    ui_full(st);
#if SERIAL_DEBUG
                    Serial.printf("MODE=%d\n", g_mode);
#endif
                }
            } else if (!s_menu) {
                setAutoMode(!g_autoMode);           /* AUTO/MANUAL */
            }
        }
    }
    s_btnWasDown = down;
}

/* ============================  setup  ================================== */
void setup() {
#if SERIAL_DEBUG
    Serial.begin(SERIAL_BAUD);
    delay(200);
    Serial.printf("PA HF 70W controller  (ESP32 + ILI9488 + RS16 + XF-LPF-HF)"
                  " reset=%d\n", (int)esp_reset_reason());
#endif

    pinMode(PIN_BUTTON, INPUT_PULLUP);
#if PIN_PTT_IN >= 0
    pinMode(PIN_PTT_IN, PTT_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
#endif
#if RF_VOX
    pinMode(PIN_RF_VOX, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_RF_VOX, ADC_11db);
#endif

    pa_init();
#if RF_COUNTER
    fc_init();
#endif
#if PIN_BTN_MENU >= 0
    pinMode(PIN_BTN_MENU, INPUT_PULLUP);
#endif
#if ENCODER_ENABLE
    enc_init();
#endif
    cat_init();
    rotarySwitch.init();
    ui_init();
#if SERIAL_DEBUG
    Serial.println("TFT init ok");
#endif
    settingsLoad();
#if RTC_ENABLE
    s_rtcOk = rtc_begin();
    if (s_rtcOk && rtc_valid()) rtcLoadNow();   /* DS3231 jest starszy niz NVS */
    s_rtcPollAt = millis();
#endif
    ui_setDate(s_dateD, s_dateM, s_dateY);
    net_begin();
    ui_setBrightness(s_bright);
    ui_setContrast(s_contrast);
#if CLOCK_ENABLE
    s_clockBaseMs = millis();
    ui_setClock(clockNow(), s_clock12h);
#endif
#if SPLASH_MS > 0
    ui_splash();
    delay(SPLASH_MS);
#endif
#if PIN_TFT_BL >= 0
    ui_blink(220); delay(260);             /* 2 migniecia = nowy firmware (widoczne tez przy bialym TFT) */
    ui_setBrightness(s_bright);
    delay(140);
    ui_blink(220); delay(260);
    ui_blink(0);
#endif

    st.mode     = g_mode;
    st.autoMode = g_autoMode;
    st.freq     = 0;
    strcpy(st.radioMode, btnModeName());
    st.filterIdx = 0xFF;               /* wymus pierwsze ustawienie filtru */
#if BAND_SWITCH == 0
    s_lastStable = rotarySwitch.readPos();
#endif

    applyBandSelect(0, (BAND_SWITCH == 0) && g_autoMode);  /* start: 80 m */
#if SERIAL_DEBUG
    Serial.println("SETUP ok");
#endif
}

/* =============================  petla  ================================= */
void loop() {
    ui_blinkPoll();          /* migniecia podswietlenia - dziala tez w menu */
#if RF_COUNTER
    fc_loop();
#endif
    cat_loop();
    rotarySwitch.loop();

#if BAND_SWITCH == 0
    trackRotation();
#endif

    /* ----  wybor pasma: CAT > licznik RF > reczny (rotary)  ---- */
#if RF_COUNTER
    bool rf  = fc_txDetected();
#else
    bool rf  = false;
#endif
    bool useCat = false;
#if CAT_ENABLE
    useCat = cat_available();
#endif
    const bool autoMotor = (BAND_SWITCH == 0 && MOTOR_ENABLE); /* silnik tylko RS16 z praca motora */

    if (!s_menu) {
    if (g_autoMode && useCat) {
        uint32_t f = cat_frequencyHz();
        st.freq = f;
        if (f >= FREQ_MIN && f <= FREQ_MAX) {
            int b = bandFindByFreq(f);
            if (b >= 0) applyBandSelect(b, autoMotor);   /* AUTO z CAT (RX) */
        }
    } else if (g_autoMode && rf) {
        uint32_t f = fc_frequencyHz();
        st.freq = f;
        if (f >= FREQ_MIN && f <= FREQ_MAX) {
            int b = bandFindByFreq(f);
            if (b >= 0) applyBandSelect(b, autoMotor);   /* AUTO z licznika */
        }
    } else {                             /* reczny wybor pasma */
        st.freq = 0;                     /* brak zrodla Hz -> UI pokaze zakres pasma */
#if BAND_SWITCH == 1
        int pos = rotPosStable();        /* 4-pozycyjny przelacznik + debounce */
        if (pos >= 0) {
            st.rsPos = pos;
            if (pos < ROTARY_BAND_COUNT) {
                int b = ROTARY_MAP[pos];
                if (b >= 0 && b < NUM_BANDS) applyBandSelect(b, false);
            }
        }
#else
        static int s_lastBcd = -2;   /* diagnostyka mapowania RS16->pasmo */
        int pos = rotarySwitch.readPos();  /* RS16: kod BCD 0..15 */
        if (pos != s_lastBcd) {
            s_lastBcd = pos;
            st.rsPos = pos;
            if (pos >= 0) {
                int b = bandFindByPos(pos);
#if SERIAL_DEBUG
                Serial.printf("RS16 BCD=%d -> %s (filt=F%d)\r\n", pos,
                              (b >= 0) ? BANDS[b].name : "brak pasma",
                              (b >= 0) ? (int)BANDS[b].filterIdx : -1);
#endif
                if (b >= 0) applyBandSelect(b, false);
            }
        }
#endif
    }

    }

    /* ----  kluczowanie TX  ---- */
#if PIN_PTT_IN >= 0
  #if PTT_ACTIVE_LOW
    bool pttIn = (digitalRead(PIN_PTT_IN) == LOW);
  #else
    bool pttIn = (digitalRead(PIN_PTT_IN) == HIGH);
  #endif
#else
    bool pttIn = false;
#endif
#if RF_VOX
    s_voxRaw = analogRead(PIN_RF_VOX);
    if (s_voxRaw >= RF_VOX_ADC_ON)       s_voxOn = true;
    else if (s_voxRaw <= RF_VOX_ADC_OFF) s_voxOn = false;
    if (s_voxOn) {
        uint32_t h = TX_HOLD_MS;
        if (RF_VOX_HOLD_MS > h) h = RF_VOX_HOLD_MS;
        s_txUntil = millis() + h;
    }
#endif
    if (rf || pttIn) s_txUntil = millis() + TX_HOLD_MS;
    bool tx = (millis() < s_txUntil);
    pa_setKey(tx);
    st.tx = tx;

    /* ----  tryb radia i status CAT  ---- */
    {
        const char* m = useCat ? catModeName(cat_modeChar()) : btnModeName();
        bool modeChg = (strcmp(st.radioMode, m) != 0);
        bool linkChg = (st.catLink != useCat);
        if (modeChg || linkChg) {
            strncpy(st.radioMode, m, sizeof(st.radioMode) - 1);
            st.radioMode[sizeof(st.radioMode) - 1] = 0;
            st.catLink = useCat;
            ui_full(st);
        }
    }

    handleButton();

#if PIN_BTN_MENU >= 0
    /* zastepczy przycisk MENU (gdy enkoder bez SW): hold 2 s = ustawienia */
    static bool     s_bmPrev = false, s_bmLong = false, s_bmClick = false, s_bmLongFired = false;
    static uint32_t s_bmDown = 0;
    {
        bool down = (digitalRead(PIN_BTN_MENU) == LOW);
        uint32_t now = millis();
        if (down && !s_bmPrev) { s_bmDown = now; s_bmLongFired = false; }
        if (down && !s_bmLongFired && (now - s_bmDown) >= ENC_LONG_MS) {
            s_bmLong = true; s_bmLongFired = true;
        }
        if (!down && s_bmPrev) {
            uint32_t held = now - s_bmDown;
            if (held >= 30 && held < ENC_LONG_MS) s_bmClick = true;
        }
        s_bmPrev = down;
    }
#endif

#if ENCODER_ENABLE
    bool menuLong = enc_long();
    bool menuClick = enc_click();
    if (menuLong || menuClick) ui_blink(120);
#if PIN_BTN_MENU >= 0
    if (s_bmLong)  { menuLong  = true; s_bmLong  = false; }
    if (s_bmClick) { menuClick = true; s_bmClick = false; }
#endif
    if (menuLong) {                         /* przytrzymanie = menu ekranu */
        if (!s_menu) {
            s_modeSel = false;
            st.modeSel = false;
            s_menu = 1;
            s_wifiMenu = false;
            s_editActive = false;
            s_scanMenu = false;
            s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            settingsShow();
        } else if (!s_wifiMenu && !s_editActive && !s_scanMenu) {
            settingsClose();
        }
    }
    if (s_menu) {
        int d = enc_delta();
        if (s_editActive) {
            uint8_t n = (uint8_t)(strlen(EDIT_CHARS) + 1);
            if (d != 0) {
                s_editIdx = (uint8_t)((s_editIdx + d + (int)n) % n);
                editShow();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            bool delBtn = false;
            if (s_btnClick) { s_btnClick = false; delBtn = true; }
            if (menuClick) {
                size_t len = strlen(s_editBuf);
                if (s_editIdx == 0) {              /* DEL */
                    if (s_editPos > 0 && len > 0) {
                        s_editPos--;
                        memmove(&s_editBuf[s_editPos], &s_editBuf[s_editPos + 1],
                                len - s_editPos);
                    }
                } else {
                    char c = EDIT_CHARS[s_editIdx - 1];
                    if (s_editPos < len) {
                        s_editBuf[s_editPos] = c;
                        s_editPos++;
                    } else if (len < sizeof(s_editBuf) - 1) {
                        s_editBuf[len] = c;
                        s_editBuf[len + 1] = 0;
                        s_editPos = (uint8_t)(len + 1);
                    }
                }
                editShow();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (delBtn) {                       /* przycisk = usun ostatni znak */
                size_t len = strlen(s_editBuf);
                if (s_editPos > 0 && len > 0) {
                    s_editPos--;
                    memmove(&s_editBuf[s_editPos], &s_editBuf[s_editPos + 1],
                            len - s_editPos);
                }
                editShow();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (menuLong) {
                editCommit();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
        } else if (s_scanMenu) {
            if (s_scanCount > 0) {
                if (d != 0) {
                    int n = s_scanCount;
                    s_scanSel = (uint8_t)(((int)s_scanSel + d + n) % n);
                    if (s_scanSel < s_scanTop) s_scanTop = s_scanSel;
                    if ((int)s_scanSel >= (int)s_scanTop + 6) s_scanTop = (uint8_t)(s_scanSel - 5);
                    scanShow();
                    s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
                }
                if (menuClick) {
                    strlcpy(s_editSsid, net_scanSSID(s_scanSel), sizeof(s_editSsid));
                    s_editFromScan = true;
                    s_scanMenu = false;
                    editBegin(1);               /* haslo dla wybranej sieci */
                    s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
                }
            } else if (menuClick && s_scanCount != -1) {
                scanBegin();                    /* ponow skanowanie */
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (menuLong) {
                s_scanMenu = false;
                wifiShow();
            }
            if ((int32_t)(millis() - s_menuUntil) > 0) settingsClose();
        } else if (s_wifiMenu) {
            if (d != 0) {
                s_wifiSel = (uint8_t)(((int)s_wifiSel + d + 4) % 4);
                wifiShow();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (menuClick) {
                if (s_wifiSel == 0)      editBegin(0);
                else if (s_wifiSel == 1) editBegin(1);
                else if (s_wifiSel == 2) scanBegin();
                else { net_setCredentials(net_ssid(), net_pass()); wifiShow(); }
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (menuLong) settingsClose();
            if ((int32_t)(millis() - s_menuUntil) > 0) settingsClose();
        } else {
        if (d != 0) {
            if (s_menu == 1) {
                s_bright = pctClamp((int)s_bright + d * 5);
                ui_setBrightness(s_bright);
            } else if (s_menu == 2) {
                s_contrast = pctClamp((int)s_contrast + d * 5);
                ui_setContrast(s_contrast);
#if CLOCK_ENABLE
            } else if (s_menu == 3 || s_menu == 4) {
                uint32_t c = clockNow();
                int h = (int)(c / 3600u), mi = (int)((c / 60u) % 60u);
                if (s_menu == 3) h  = (h + d + 24) % 24;
                else             mi = (mi + d + 60) % 60;
                clockSet((uint32_t)h * 3600u + (uint32_t)mi * 60u);
#if RTC_ENABLE
                rtcSaveNow();
#endif
            } else if (s_menu == 5 || s_menu == 6 || s_menu == 7) {
                uint8_t dd = s_dateD, mo = s_dateM;
                uint16_t yy = s_dateY;
                if (s_menu == 5)      dd = (uint8_t)(((int)dd - 1 + d + 31) % 31 + 1);
                else if (s_menu == 6) mo = (uint8_t)(((int)mo - 1 + d + 12) % 12 + 1);
                else {
                    int y2 = (int)yy + d;
                    yy = (uint16_t)((y2 < 2000) ? 2000 : (y2 > 2099 ? 2099 : y2));
                }
                static const uint8_t mdaysL[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
                uint8_t lim = mdaysL[(mo >= 1 && mo <= 12) ? mo - 1 : 0];
                bool leap = ((yy % 4 == 0 && yy % 100 != 0) || yy % 400 == 0);
                if (mo == 2 && leap) lim = 29;
                if (dd > lim) dd = lim;
                s_dateD = dd; s_dateM = mo; s_dateY = yy;
                dateSave();
#if RTC_ENABLE
                rtcSaveNow();
#endif
                ui_setDate(s_dateD, s_dateM, s_dateY);
            } else if (s_menu == 8) {      /* format 12/24h */
                s_clock12h = (d > 0);
            }
            ui_setClock(clockNow(), s_clock12h);
#endif
            settingsShow();
            s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
        }
        if (menuClick) {                    /* klik = nastepna pozycja menu */
            if (s_menu == 9) {
                s_wifiMenu = true;
                s_wifiSel = 0;
                net_scanStart();             /* automatyczne wyszukiwanie */
                s_scanCount = -1;
                wifiShow();
            } else {
                s_menu = (uint8_t)(s_menu + 1);
                settingsShow();
            }
            s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
        }
        if ((int32_t)(millis() - s_menuUntil) > 0) settingsClose();
        }
    } else {
        int d = enc_delta();
        if (menuClick) {                        /* klik = start / zatwierdzenie */
            s_modeSel = !s_modeSel;
            s_modeSelUntil = millis() + MODE_SEL_TIMEOUT_MS;
            st.modeSel = s_modeSel;
            ui_full(st);
        }
        if (s_modeSel) {
            if (d > 0)      setAutoMode(true);  /* CW  -> AUTO   */
            else if (d < 0) setAutoMode(false); /* CCW -> MANUAL */
            if (d != 0) s_modeSelUntil = millis() + MODE_SEL_TIMEOUT_MS;
            if ((int32_t)(millis() - s_modeSelUntil) > 0) {
                s_modeSel = false;              /* timeout = wyjdz bez zmian */
                st.modeSel = false;
                ui_full(st);
            }
        }
    }
#endif

    /* ----  wyswietlanie  ---- */
    if (millis() - tfast > 150) {
        tfast = millis();
#if BAND_SWITCH == 0
        st.rsPos = rotarySwitch.readPos();
#else
        {
            int rp = rotPosStable();
            if (rp >= 0) st.rsPos = rp;
        }
#endif
        st.motorBusy = rotarySwitch.busy();
        net_loop();
        if (s_scanCount == -1) {
            int sc = net_scanPoll();
            if (sc != -1) {
                s_scanCount = sc;
                if (s_scanMenu) {
                    if (s_scanCount > 0 && s_scanSel >= (uint8_t)s_scanCount) s_scanSel = 0;
                    scanShow();
                } else if (s_wifiMenu && !s_editActive) {
                    wifiShow();
                }
            }
        }
#if CLOCK_ENABLE
        uint32_t ntpSec;
        bool ntpOk = net_gotTime(&ntpSec);
        if (ntpOk) clockSet(ntpSec);
#if RTC_ENABLE
        static bool s_ntpSynced = false;
        if (ntpOk && !s_ntpSynced) {        /* raz na synchronizacje NTP */
            s_ntpSynced = true;
            rtcSaveNow();
        }
        if (!ntpOk && s_rtcOk &&
            (uint32_t)(millis() - s_rtcPollAt) >= RTC_POLL_MS) {
            s_rtcPollAt = millis();
            rtcLoadNow();                   /* korekta synchronizacji z DS3231 */
        }
#endif
        ui_setClock(clockNow(), s_clock12h);
        if (millis() - s_clockSavedAt > CLOCK_SAVE_MS) {
            s_clockSavedAt = millis();
#if RTC_ENABLE
            rtcSaveNow();
#endif
            if (!s_menu) settingsSave();
        }
#endif
        {
            uint8_t dd, dm;
            uint16_t dy;
            bool chg = false;
            if (net_date(&dd, &dm, &dy)) {
                if (dd != s_dateD || dm != s_dateM || dy != s_dateY) {
                    s_dateD = dd; s_dateM = dm; s_dateY = dy;
                    chg = true;
                }
            } else {
#if CLOCK_ENABLE
                uint32_t cn = clockNow();
                if (s_clockPrev > 12u * 3600u && cn + 12u * 3600u < s_clockPrev) {
                    dateNextDay();
                    chg = true;
                }
                s_clockPrev = cn;
#endif
            }
            if (chg) {
                dateSave();
#if RTC_ENABLE
                rtcSaveNow();
#endif
                ui_setDate(s_dateD, s_dateM, s_dateY);
                ui_full(st);
            }
        }
        if (!s_menu) ui_fast(st);
    }

    /* ----  diagnostyka po serialu  ---- */
#if SERIAL_DEBUG
    /* komendy szeregowe: T=HH:MM:SS, SSID=..., PASS=..., WIFI=ssid,haslo, NET? */
    {
        static char line[96];
        static uint8_t len = 0;
        while (Serial.available()) {
            char ch = (char)Serial.read();
            if (ch == '\n' || ch == '\r') {
                line[len] = 0;
                if (len > 0) {
                    if ((line[0] == 'T' || line[0] == 't') && line[1] == '=') {
#if CLOCK_ENABLE
                        int h = 0, mi = 0, sec = 0;
                        if (sscanf(line + 2, "%d:%d:%d", &h, &mi, &sec) >= 2) {
                            h %= 24; mi %= 60; sec %= 60;
                            clockSet((uint32_t)h * 3600u + (uint32_t)mi * 60u + (uint32_t)sec);
                            settingsSave();
#if RTC_ENABLE
                            rtcSaveNow();
#endif
                            Serial.printf("CLK=%02d:%02d:%02d\r\n", h, mi, sec);
                        }
#endif
                    } else if (!strncasecmp(line, "SSID=", 5)) {
                        char ssid[33], pass[65];
                        strlcpy(ssid, line + 5, sizeof(ssid));
                        strlcpy(pass, net_pass(), sizeof(pass));
                        net_setCredentials(ssid, pass);
                        Serial.printf("SSID=%s\r\n", ssid);
                    } else if (!strncasecmp(line, "PASS=", 5)) {
                        char ssid[33], pass[65];
                        strlcpy(ssid, net_ssid(), sizeof(ssid));
                        strlcpy(pass, line + 5, sizeof(pass));
                        net_setCredentials(ssid, pass);
                        Serial.printf("PASS=(%u znakow)\r\n", (unsigned)strlen(pass));
                    } else if (!strncasecmp(line, "WIFI=", 5)) {
                        char ssid[33], pass[65];
                        strlcpy(ssid, line + 5, sizeof(ssid));
                        char *c = strchr(ssid, ',');
                        if (c) { *c = 0; strlcpy(pass, c + 1, sizeof(pass)); }
                        else   pass[0] = 0;
                        net_setCredentials(ssid, pass);
                        Serial.printf("WIFI=%s zapisane\r\n", ssid);
                    } else if (!strncasecmp(line, "D=", 2)) {
                        int d = 0, mo = 0, yy = 0;
                        if (sscanf(line + 2, "%d.%d.%d", &d, &mo, &yy) == 3 &&
                            yy >= 2000 && yy <= 2099 && mo >= 1 && mo <= 12 &&
                            d >= 1 && d <= 31) {
                            s_dateD = (uint8_t)d; s_dateM = (uint8_t)mo;
                            s_dateY = (uint16_t)yy;
                            dateSave();
#if RTC_ENABLE
                            rtcSaveNow();
#endif
                            ui_setDate(s_dateD, s_dateM, s_dateY);
                            ui_full(st);
                            Serial.printf("DATA=%02d.%02d.%04d\r\n", d, mo, yy);
                        }
                    } else if (!strncasecmp(line, "ENC?", 4)) {
                        Serial.printf("ENC: A%d=%d B%d=%d SW%d=%d cnt=%d %s\r\n",
                                      PIN_ENC_A, digitalRead(PIN_ENC_A),
                                      PIN_ENC_B, digitalRead(PIN_ENC_B),
                                      PIN_ENC_SW, digitalRead(PIN_ENC_SW),
                                      enc_rawcount(),
                                      ENC_EXT_PULLUP ? "EXT-PU" : "INT-PU");
                    } else if (!strncasecmp(line, "ROT?", 4)) {
#if BAND_SWITCH == 1
                        const int pp[4] = { PIN_ROT_A, PIN_ROT_B, PIN_ROT_C, PIN_ROT_D };
                        int raw = 0;
                        Serial.print("ROT:");
                        for (int i = 0; i < 4; ++i) {
                            int lvl = digitalRead(pp[i]);
#if ROT_ACTIVE_LOW
                            lvl = !lvl;
#endif
                            raw |= (lvl << i);
                            Serial.printf(" A%d=GPIO%d:%d", i + 1, pp[i], lvl);
                        }
                        Serial.printf(" raw=0x%X pos=%d band=%s\r\n", raw,
                                      s_rotPos,
                                      (g_bandIdx >= 0) ? BANDS[g_bandIdx].name : "?");
#else
                        Serial.println("ROT? wymaga BAND_SWITCH 1");
#endif
                    } else if (!strncasecmp(line, "PTT?", 4)) {
                        /* diagnostyka wejscia PTT (klucz/stopka) */
#if PIN_PTT_IN >= 0
                        int lvl = digitalRead(PIN_PTT_IN);
                        bool act = PTT_ACTIVE_LOW ? (lvl == LOW) : (lvl == HIGH);
                        Serial.printf("PTT: GPIO%d=%d active=%d tx=%d (PTT_ACTIVE_LOW=%d)\r\n",
                                      PIN_PTT_IN, lvl, act ? 1 : 0, st.tx ? 1 : 0,
                                      PTT_ACTIVE_LOW);
#else
                        Serial.println("PTT?: PIN_PTT_IN=-1 (brak wejscia PTT)");
#endif
                    } else if (!strncasecmp(line, "VOX?", 4)) {
#if RF_VOX
                        Serial.printf("VOX: GPIO%d adc=%d on=%d thr_on=%d thr_off=%d hold=%d tx=%d\r\n",
                                      PIN_RF_VOX, s_voxRaw, s_voxOn ? 1 : 0,
                                      RF_VOX_ADC_ON, RF_VOX_ADC_OFF, RF_VOX_HOLD_MS,
                                      st.tx ? 1 : 0);
#else
                        Serial.println("VOX?: RF_VOX=0");
#endif
                    } else if (!strncasecmp(line, "NET?", 4)) {
                        Serial.printf("WIFI=%s IP=%s NTP=%s\r\n",
                                      net_status(), net_ip(),
                                      net_connected() ? "start" : "-");
                    }
                }
                len = 0;
            } else if (len < sizeof(line) - 1) {
                line[len++] = ch;
            }
        }
    }
    if (millis() - tser > SERIAL_PERIOD_MS) {
        tser = millis();
#if PIN_PTT_IN >= 0
        int pttRaw = digitalRead(PIN_PTT_IN);
#else
        int pttRaw = -1;
#endif
        Serial.printf("F=%lu TX=%d PTT=%d SRC=%s MD=%s BAND=%s AUTO=%d RS=%d VOX=%d\n",
                      (unsigned long)st.freq, st.tx ? 1 : 0, pttRaw,
                      st.catLink ? "CAT" : "MAN", st.radioMode,
                      (g_bandIdx >= 0) ? BANDS[g_bandIdx].name : "?",
                      g_autoMode ? 1 : 0, st.rsPos,
#if RF_VOX
                      s_voxRaw
#else
                      0
#endif
                      );
    }
#endif
}
