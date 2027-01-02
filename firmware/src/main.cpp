#include <Arduino.h>
#include "config.h"
#include "bands.h"
#include "bandtest.h"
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
#include "webdiag.h"
#include "ntc.h"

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

/* ---- radiator: prog graniczny + kalibracja NTC (edycja w oknie INFO) ---- */
static uint8_t   s_radLimit  = RAD_LIMIT_DEFAULT;  /* prog graniczny [C]  */
static float     s_ntcCal    = NTC_TEMP_OFF;       /* kalibracja [C]      */
static uint8_t   s_infoSel   = 0;                  /* 0=limit, 1=kalibracja */
static bool      s_infoEdit  = false;              /* trwa zmiana wartosci */
static bool      s_infoDirty = false;              /* trzeba zapisac NVS   */
static bool      s_txCut     = false;              /* STOP TX (przegrzanie) */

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
static uint8_t   s_wifiSel    = 0;      /* 0..3 = SSID1/HASLO1/SSID2/HASLO2, 4 = SKANUJ, 5 = POLACZ */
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
    ui_wifi_menu(s_wifiSel, net_ssid(), net_pass(), net_ssid2(), net_pass2(),
                 net_status(), net_ip(), net_apClients(), wd_hits(),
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
    static const char* const LBL[4] = { "SSID 1", "HASLO 1", "SSID 2", "HASLO 2" };
    uint8_t w = s_editWhich & 3u;
    ui_text_edit(LBL[w], s_editBuf, s_editPos, cand, (w == 1 || w == 3));
}

static void editBegin(uint8_t which) {
    if (which == 0) {
        s_editFromScan = false;
        strlcpy(s_editBuf, net_ssid(), sizeof(s_editBuf));
    } else if (which == 2) {
        s_editFromScan = false;
        strlcpy(s_editBuf, net_ssid2(), sizeof(s_editBuf));
    } else if (which == 3) {
        s_editFromScan = false;
        strlcpy(s_editBuf, net_pass2(), sizeof(s_editBuf));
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
    char s1[33], p1[65], s2[33], p2[65];
    strlcpy(s1, net_ssid(),  sizeof(s1));
    strlcpy(p1, net_pass(),  sizeof(p1));
    strlcpy(s2, net_ssid2(), sizeof(s2));
    strlcpy(p2, net_pass2(), sizeof(p2));
    switch (s_editWhich) {
        case 0:  strlcpy(s1, s_editBuf, sizeof(s1)); break;
        case 1:  strlcpy(p1, s_editBuf, sizeof(p1)); break;
        case 2:  strlcpy(s2, s_editBuf, sizeof(s2)); break;
        default: strlcpy(p2, s_editBuf, sizeof(p2)); break;
    }
    if (s_editFromScan && s_editWhich == 1) strlcpy(s1, s_editSsid, sizeof(s1));
    net_setCredentials2(s2, p2);        /* siec 2 - tylko zapis NVS */
    net_setCredentials(s1, p1);         /* siec 1 + reconnect */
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
    s_radLimit = p.getUChar("tlim", RAD_LIMIT_DEFAULT);
    s_ntcCal   = p.getFloat("tcal", NTC_TEMP_OFF);
    p.end();
    if (s_bright > 100)   s_bright = BRIGHT_DEFAULT;
    if (s_contrast > 100) s_contrast = CONTRAST_DEFAULT;
    if (s_radLimit < RAD_LIMIT_MIN || s_radLimit > RAD_LIMIT_MAX)
        s_radLimit = RAD_LIMIT_DEFAULT;
    if (s_ntcCal < -NTC_CAL_LIMIT || s_ntcCal > NTC_CAL_LIMIT)
        s_ntcCal = NTC_TEMP_OFF;
    ntc_setOffset(s_ntcCal);
    ui_setRadLimit(s_radLimit);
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
    p.putUChar("tlim", s_radLimit);
    p.putFloat("tcal", s_ntcCal);
    p.end();
}

static bool infoTemp(float *t);          /* zdefiniowane nizej (okno INFORMACJE) */
static bool radTemp(float *t);           /* radiator: termistor NTC (ADC1)       */

static void settingsShow() {
    float tc = 0.0f, rc = 0.0f;
    bool  tok = infoTemp(&tc);
    bool  rok = radTemp(&rc);
#if CLOCK_ENABLE
    uint32_t c = clockNow();
    ui_settings(s_menu, s_bright, s_contrast,
                (uint8_t)(c / 3600u), (uint8_t)((c / 60u) % 60u),
                s_dateD, s_dateM, s_dateY, s_clock12h, net_status(), tc, tok,
                rc, rok);
#else
    ui_settings(s_menu, s_bright, s_contrast, 0, 0, 1, 1, 2024, false,
                net_status(), tc, tok, rc, rok);
#endif
}

static void settingsClose() {
    s_menu = 0;
    s_btnClick = false;
    settingsSave();
    ui_full(st);
}

/* ----  okno informacyjne: obrot enkodera na ekranie glownym  ---- */
static uint32_t s_infoUntil = 0;
static uint32_t s_infoPoll  = 0;
static char     s_infoKey[48] = "";

static bool infoTemp(float *t) {
#if RTC_ENABLE
    if (rtc_temp(t)) return true;            /* DS3231 = temperatura w obudowie */
#endif
#if defined(ESP32)
    float c = temperatureRead();             /* awaryjnie: czujnik ESP32 */
    if (c > -40.0f && c < 125.0f) { *t = c; return true; }
#endif
    return false;
}

static bool radTemp(float *t) {              /* radiator: termistor NTC (ADC1) */
#if NTC_ENABLE
    return ntc_read(t);
#else
    (void)t;
    return false;
#endif
}

static void infoClose() {
    if (s_infoDirty) { settingsSave(); s_infoDirty = false; }
    s_infoUntil = 0;
    s_infoKey[0] = 0;
    s_infoEdit = false;
    s_infoSel  = 0;
    ui_full(st);
}

static void infoRefresh(bool force) {        /* odrysuj tylko gdy dane sie zmienily */
    float t = 0.0f, r = 0.0f;
    bool ok = infoTemp(&t);
    bool rok = radTemp(&r);
    uint32_t up = millis() / 1000UL;
    char key[80];
    snprintf(key, sizeof(key), "%d|%d|%lu|%s|%d|%d|%d",
             ok  ? (int)(t * 2.0f + (t < 0 ? -0.5f : 0.5f)) : -999,
             rok ? (int)(r * 2.0f + (r < 0 ? -0.5f : 0.5f)) : -999,
             (unsigned long)(up / 60UL), net_ip(),
             (int)s_infoSel, s_infoEdit ? 1 : 0, (int)s_radLimit);
    if (!force && strcmp(key, s_infoKey) == 0) return;
    strlcpy(s_infoKey, key, sizeof(s_infoKey));
    ui_info(t, ok, r, rok, up, s_infoSel, s_infoEdit, s_radLimit, s_ntcCal);
}

static void infoOpen() {
    s_infoUntil = millis() + (uint32_t)INFO_WINDOW_MS;
    s_infoPoll  = millis();
    s_infoEdit  = false;
    s_infoSel   = 0;
    infoRefresh(true);
}

/* Zmiana wartosci w oknie INFO (obrot enkodera w trybie edycji). */
static void infoStep(int d) {
    if (s_infoSel == 0) {
        int v = (int)s_radLimit + d;
        if (v < RAD_LIMIT_MIN) v = RAD_LIMIT_MIN;
        if (v > RAD_LIMIT_MAX) v = RAD_LIMIT_MAX;
        s_radLimit = (uint8_t)v;
        ui_setRadLimit(s_radLimit);
    } else {
        float v = s_ntcCal + 0.1f * (float)d;
        if (v < -NTC_CAL_LIMIT) v = -NTC_CAL_LIMIT;
        if (v >  NTC_CAL_LIMIT) v =  NTC_CAL_LIMIT;
        s_ntcCal = v;
        ntc_setOffset(s_ntcCal);
    }
    s_infoDirty = true;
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
static bool s_filtHold = false;            /* reczne wymuszenie filtra z WWW */

static void applyBandSelect(int b, bool driveMotor) {
    if (b < 0 || b >= NUM_BANDS) return;
    bool changed = (b != g_bandIdx);
    g_bandIdx = b;

    if (changed && s_filtHold) {            /* reczny HOLD nie blokuje zmiany pasma */
        s_filtHold   = false;
        st.filtHold  = false;
        st.filterIdx = 0xFF;                /* wymus ustawienie filtra z pasma */
        wd_log("FILTRY: HOLD zwolniony (zmiana pasma na %s)", BANDS[b].name);
    }

    if (st.filterIdx != BANDS[b].filterIdx) {   /* raz na zmiane pasma (bez zalewu serialu) */
        st.filterIdx = BANDS[b].filterIdx;
        if (!s_filtHold) filter_set(st.filterIdx);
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
        wd_log("BAND=%s idx=%d pos=%d filt=F%d",
               BANDS[b].name, b, st.rsPos, st.filterIdx);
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
        wd_log("ROT pos=%d -> %s%s", rp,
               (rp < ROTARY_BAND_COUNT) ? BANDS[ROTARY_MAP[rp]].name : "?",
               g_autoMode ? "  (AUTO aktywny - pasmo z radia!)" : "");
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
    wd_log("MODE AUTO=%d", g_autoMode ? 1 : 0);
}

/* ===============  test z WWW: symulacja auto-przelaczania pasm  ========= */
static bool     s_bandTest     = false;
static uint8_t  s_bandTestIdx  = 0;
static uint32_t s_bandTestAt   = 0;
static bool     s_bandTestAuto = false;      /* tryb AUTO sprzed testu */

void bandTestStart() {
    if (s_bandTest) return;
    s_bandTestAuto = g_autoMode;
    s_bandTest     = true;
    s_bandTestIdx  = 0;
    s_bandTestAt   = millis() - BAND_TEST_STEP_MS;   /* pierwsze pasmo od razu */
    setAutoMode(true);
    wd_log("TEST PASM: START (tylko z antena / sztucznym obciazeniem!)");
}

void bandTestStop() {
    if (!s_bandTest) return;
    s_bandTest = false;
    setAutoMode(s_bandTestAuto);
    wd_log("TEST PASM: stop");
}

bool bandTestActive() { return s_bandTest; }
int  bandTestBand()   { return s_bandTest ? g_bandIdx : -1; }

/* jedno pasmo do przodu; po pelnym cyklu konczy test */
static void bandTestPoll(bool autoMotor) {
    if (millis() - s_bandTestAt < BAND_TEST_STEP_MS) return;
    s_bandTestAt = millis();
    int b = (int)(s_bandTestIdx % (uint8_t)NUM_BANDS);
    s_bandTestIdx++;
    st.freq = BANDS[b].loHz + 100000UL;          /* przyklad: dol pasma + 100 kHz */
    applyBandSelect(b, autoMotor);
    if (s_bandTestIdx >= (uint8_t)NUM_BANDS) bandTestStop();
}

/* ---- test z WWW: klikanie pojedynczych przekaznikow LPF (F0..F3) ---- */
static bool     s_filtTest    = false;
static uint8_t  s_filtTestIdx = 0;
static uint32_t s_filtTestAt  = 0;
static bool     s_filtTestOn  = false;

void filterTestStart() {
    if (s_filtTest) return;
    s_filtTest    = true;
    s_filtTestIdx = 0;
    s_filtTestOn  = false;
    s_filtTestAt  = millis() - FILT_TEST_ON_MS;      /* pierwszy klik od razu */
    wd_log("TEST FILTROW: START (tylko z antena / sztucznym obciazeniem!)");
}

void filterTestStop() {
    if (!s_filtTest) return;
    s_filtTest = false;
    filter_off();
    st.filterIdx = 0xFF;                             /* wymus powrot do pasma */
    wd_log("TEST FILTROW: stop");
}

bool filterTestActive() { return s_filtTest; }

static void filterTestPoll() {
    if (!s_filtTest) return;
    uint32_t now = millis();
    if (now - s_filtTestAt < (s_filtTestOn ? FILT_TEST_ON_MS : FILT_TEST_OFF_MS)) return;
    s_filtTestAt = now;
    if (s_filtTestOn) {
        filter_off();
        s_filtTestOn = false;
        s_filtTestIdx = (uint8_t)((s_filtTestIdx + 1) % FILTER_COUNT);
        if (s_filtTestIdx == 0) filterTestStop();    /* pelny cykl F0..F3 */
    } else {
        filter_set(s_filtTestIdx);
        s_filtTestOn = true;
    }
}

/* ---- reczne wymuszenie przekaznika (pomiar V na cewce multimetrem) ---- */
static uint32_t s_filtHoldAt = 0;

void filterHold(int idx) {
    s_filtHold = true;
    s_filtHoldAt = millis();
    if (s_filtTest) filterTestStop();
    if (idx < 0) filter_off();
    else         filter_set((uint8_t)idx);
    st.filtHold  = true;
    st.filterIdx = (idx < 0) ? 0xFF : (uint8_t)idx;
    wd_log("FILTRY: HOLD %d (band change / AUTO / TX zwalnia)", idx);
    ui_full(st);
}

void filterHoldRelease() {
    if (!s_filtHold) return;
    s_filtHold = false;
    st.filtHold = false;
    st.filterIdx = 0xFF;                     /* wymus ponowne ustawienie z pasma */
    if (g_bandIdx >= 0 && g_bandIdx < NUM_BANDS) {
        st.filterIdx = BANDS[g_bandIdx].filterIdx;
        filter_set(st.filterIdx);            /* od razu wroc do filtra z pasma */
    }
    wd_log("FILTRY: HOLD zwolniony (powrot do pasma)");
    ui_full(st);
}

bool filterHoldActive() { return s_filtHold; }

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
    wd_begin();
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

    ntc_begin();                     /* termistor NTC radiatora (ADC1) */
    applyBandSelect(0, (BAND_SWITCH == 0) && g_autoMode);  /* start: 80 m */
    wd_log("ready (uart115200, ip=%s)", net_ip());
#if SERIAL_DEBUG
    Serial.println("SETUP ok");
#endif
}

/* =============================  petla  ================================= */
void loop() {
    wd_loop();               /* WebDiag + OTA */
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

    if (s_menu) {                                /* wejscie w menu konczy testy */
        if (s_bandTest)  bandTestStop();
        if (s_filtTest)  filterTestStop();
    }

    if (!s_menu) {
    if (s_filtTest) {
        filterTestPoll();
    } else if (s_bandTest) {
        bandTestPoll(autoMotor);
    } else if (g_autoMode && useCat) {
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

    /* ----  radiator: prog graniczny (czerwony) i krytyczny (STOP TX)  ----
     * Powyzej limitu + RAD_CUT_MARGIN firmware sam odcina nadawanie;
     * powrot po spadku o RAD_RESTORE_HYST. Brak NTC = nie blokuje TX.      */
    {
        static uint32_t trad = 0;
        if (millis() - trad >= 250) {
            trad = millis();
            float rc = 0.0f;
            bool rok = radTemp(&rc);
            ui_setRadTemp(rc, rok);
            bool cut = s_txCut;
            if (rok) {
                float crit = (float)((int)s_radLimit + RAD_CUT_MARGIN);
                if (!cut && rc >= crit)                          cut = true;
                else if (cut && rc <= crit - (float)RAD_RESTORE_HYST) cut = false;
            } else if (cut) {
                cut = false;                    /* awaria NTC - nie blokuj TX */
            }
            if (cut != s_txCut) {
                s_txCut = cut;
                st.txCut = cut;
                if (cut)
                    wd_log("STOP TX: radiator %.1f C >= prog krytyczny %d C (limit %u C)",
                           (double)rc, (int)s_radLimit + RAD_CUT_MARGIN,
                           (unsigned)s_radLimit);
                else
                    wd_log("TX przywrocone: radiator %.1f C (limit %u C)",
                           (double)rc, (unsigned)s_radLimit);
            }
        }
    }

    bool tx = (millis() < s_txUntil) && !s_txCut;
    pa_setKey(tx);
    st.tx = tx;
    if (tx) {                                   /* nadawanie = koniec testow */
        if (s_bandTest) bandTestStop();
        if (s_filtTest) filterTestStop();
        filterHoldRelease();
    }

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
            if (s_infoDirty) { settingsSave(); s_infoDirty = false; }
            s_infoUntil = 0;
            s_infoKey[0] = 0;
            s_infoEdit = false;
            s_infoSel  = 0;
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
                s_wifiSel = (uint8_t)(((int)s_wifiSel + d + 6) % 6);
                wifiShow();
                s_menuUntil = millis() + SETTINGS_TIMEOUT_MS;
            }
            if (menuClick) {
                if (s_wifiSel <= 3)      editBegin(s_wifiSel);
                else if (s_wifiSel == 4) scanBegin();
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
    } else if (s_infoUntil) {                   /* okno INFO: limit + kalibracja */
        int d = enc_delta();
        if (d != 0) {
            if (s_infoEdit) infoStep(d);        /* edycja -> zmiana wartosci    */
            else            s_infoSel = (uint8_t)((s_infoSel + 1) % 2);
            s_infoUntil = millis() + (uint32_t)INFO_WINDOW_MS;
            infoRefresh(true);
        }
        if (menuClick) {                        /* klik = edytuj / zatwierdz    */
            s_infoEdit = !s_infoEdit;
            if (!s_infoEdit && s_infoDirty) { settingsSave(); s_infoDirty = false; }
            s_infoUntil = millis() + (uint32_t)INFO_WINDOW_MS;
            infoRefresh(true);
            menuClick = false;
        }
    } else {
        int d = enc_delta();
        if (d != 0 && !s_modeSel) infoOpen();   /* obrot = okno informacyjne */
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

    /* ----  temperatura do WWW (kafelki) + log kalibracyjny ---- */
    {
        static uint32_t ttemp = 0;
        static uint32_t tlog  = 0;
        if (millis() - ttemp > 2000) {
            ttemp = millis();
            float tc = 0.0f, rc = 0.0f;
            bool  ok  = infoTemp(&tc);
            bool  rok = radTemp(&rc);
            wd_setTemp(tc, ok);
            wd_setTemp2(rc, rok);
            if (millis() - tlog > 60000UL) {      /* raz na minute: kalibracja NTC */
                tlog = millis();
                wd_log("TEMP: wnetrze=%.1f C  radiator=%.1f C (NTC=%.0f ohm)",
                       ok ? (double)tc : -99.0, rok ? (double)rc : -99.0,
                       (double)ntc_lastOhm());
            }
        }
    }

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
        if (s_filtHold && (uint32_t)(millis() - s_filtHoldAt) > FILT_HOLD_MAX_MS)
            filterHoldRelease();             /* HOLD sam wraca do pasma */

        if (s_infoUntil && !s_menu) {
            if ((int32_t)(millis() - s_infoUntil) > 0) infoClose();
            else if (millis() - s_infoPoll >= 1000) { s_infoPoll = millis(); infoRefresh(false); }
        } else if (!s_menu) {
            ui_fast(st);
        }
    }

    /* ----  diagnostyka po serialu  ---- */
#if SERIAL_DEBUG
    /* komendy szeregowe: T=HH:MM:SS, SSID=..., PASS=..., WIFI=ssid,haslo, WIFI2=ssid,haslo, NET? */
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
                    } else if (!strncasecmp(line, "WIFI2=", 6)) {
                        char ssid[33], pass[65];
                        strlcpy(ssid, line + 6, sizeof(ssid));
                        char *c = strchr(ssid, ',');
                        if (c) { *c = 0; strlcpy(pass, c + 1, sizeof(pass)); }
                        else   pass[0] = 0;
                        net_setCredentials2(ssid, pass);
                        net_setCredentials(net_ssid(), net_pass());   /* przelacz probe */
                        Serial.printf("WIFI2=%s zapisane\r\n", ssid);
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
                        Serial.printf("WIFI=%s IP=%s NTP=%s AP=%d SSID1=%s SSID2=%s\r\n",
                                      net_status(), net_ip(),
                                      net_connected() ? "start" : "-",
                                      net_apActive() ? 1 : 0,
                                      net_ssid(), net_ssid2());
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
