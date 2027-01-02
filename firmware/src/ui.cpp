#include "ui.h"
#include "config.h"
#include "bands.h"
#include "net.h"
#include <TFT_eSPI.h>
#include <Arduino.h>
#include <math.h>

/* =================  paleta (RGB565) i geometria  ========================= */
static inline uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((uint16_t)(r & 0xF8) << 8) | ((uint16_t)(g & 0xFC) << 3) | (b >> 3));
}

static const uint16_t C_BG     = rgb(5, 16, 28);
static const uint16_t C_PANEL  = rgb(12, 28, 46);
static const uint16_t C_PANEL2 = rgb(15, 36, 56);
static const uint16_t C_EDGE   = rgb(27, 59, 88);
static const uint16_t C_ACC    = rgb(45, 212, 232);
static const uint16_t C_ACCD   = rgb(20, 86, 102);
static const uint16_t C_GREEN  = rgb(46, 224, 106);
static const uint16_t C_AMBER  = rgb(255, 176, 32);
static const uint16_t C_RED    = rgb(255, 59, 78);
static const uint16_t C_TXT    = rgb(234, 244, 255);
static const uint16_t C_MUTED  = rgb(186, 208, 230);
static const uint16_t C_TRACK  = rgb(22, 40, 59);
static const uint16_t C_DARKTX = rgb(4, 20, 28);
static const uint16_t C_AUTOBG = rgb(14, 56, 36);

static TFT_eSPI tft = TFT_eSPI();

/* male napisy zostaja w ROZMIARZE fontu 2 (nic nie powiekszamy), ale sa
 * wyrazniejsze: jasniejszy C_MUTED + pogrubienie przez podwojne rysowanie
 * z przesunieciem 1 px (dx=+1 dla ML/MC, -1 dla MR). */
static void capStr(const char *s, int x, int y, int dx) {
    tft.drawString(s, x, y);
    tft.drawString(s, x + dx, y);
}
static void fontBase() { tft.setFreeFont(NULL); tft.setTextFont(2); }

static bool     s_txPrev   = false;
static uint32_t s_freqPrev = 0xFFFFFFFFu;
static int      s_bandPrev = -9;
static int      s_filtPrev = -9, s_rsPrev = -9;
static bool     s_hdrAuto = false, s_hdrCat = false;
static bool     s_hdrTx = false;
static bool     s_autoPrev = false, s_busyPrev = false;
static bool     s_modeSelPrev = false;
static uint32_t s_clockSec  = 0xFFFFFFFFu;   /* sekundy od polnocy */
static bool     s_clock12h  = false;         /* false = 24H, true = 12H AM/PM */
static uint32_t s_clockMin  = 0xFFFFFFFFu;   /* ostatnio narysowany stan */

/* ==========  wskazowka: wysterowanie z G90 = 1..5 W (czerwona)  ========== */
/* Maly czerwony napis w rogu/krawedzi kazdego ekranu - dyskretny, ale widoczny.
 * Zmiana tresci w jednym miejscu: DRIVE_HINT_TXT.                           */
#define DRIVE_HINT_TXT "WYST. 1-5 W"

static void drawDriveHint(int xRight, int y) {
    fontBase();
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(C_RED);              /* tlo przezroczyste (gradient na splash) */
    tft.drawString(DRIVE_HINT_TXT, xRight, y);
    tft.setTextDatum(MC_DATUM);
}

/* ============================  zegar  ==================================== */
void ui_setClock(uint32_t secOfDay, bool twelveHour) {
    s_clockSec = (secOfDay == 0xFFFFFFFFu) ? secOfDay : (secOfDay % 86400u);
    s_clock12h = twelveHour;
}

static uint32_t clockKey() {
    if (s_clockSec == 0xFFFFFFFFu) return 0xFFFFFFFFu;
    return (s_clockSec / 60u) * 2u + (s_clock12h ? 1u : 0u);
}

static void clockText(char *b, size_t n, const char **ap) {
    *ap = "";
    if (s_clockSec == 0xFFFFFFFFu) { snprintf(b, n, "--:--"); return; }
    uint32_t h = s_clockSec / 3600u, m = (s_clockSec / 60u) % 60u;
    if (s_clock12h) {
        uint32_t h12 = h % 12u; if (h12 == 0) h12 = 12;
        snprintf(b, n, "%u:%02u", (unsigned)h12, (unsigned)m);
        *ap = (h < 12u) ? "AM" : "PM";
    } else {
        snprintf(b, n, "%02u:%02u", (unsigned)h, (unsigned)m);
    }
}

static void drawClock(bool inFooter) {
    char b[12];
    const char *ap;
    clockText(b, sizeof(b), &ap);
    uint16_t col = (s_clockSec == 0xFFFFFFFFu) ? C_MUTED : C_TXT;
    if (inFooter) {
        tft.fillRect(356, 290, 118, 26, C_PANEL);
        tft.setTextFont(4);
        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(col, C_PANEL);
        tft.drawString(b, s_clock12h ? 444 : 472, 303);
        tft.setTextFont(2);
        if (s_clock12h) {
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(C_MUTED, C_PANEL);
            tft.drawString(ap, 448, 308);
        }
    } else {
        char s2[16];
        if (s_clock12h) snprintf(s2, sizeof(s2), "%s %s", b, ap);
        else            snprintf(s2, sizeof(s2), "%s", b);
        tft.setTextFont(2);
        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(C_MUTED);
        tft.drawString(s2, 448, 298);
    }
    s_clockMin = clockKey();
}

/* =================  temperatura RADIATORA (stopka ekranu pasma)  ======== */
static float   s_radT   = NAN;              /* ostatni odczyt NTC [C]     */
static bool    s_radOk  = false;            /* false = brak czujnika      */
static uint8_t s_radLim = RAD_LIMIT_DEFAULT;/* prog graniczny [C]         */
static int32_t s_radKey = -1;               /* stan ostatnio narysowany   */

void ui_setRadTemp(float t, bool ok) { s_radT = t; s_radOk = ok; }
void ui_setRadLimit(uint8_t lim)     { s_radLim = lim; }

/* Obok daty: "41,2°C" - ZIELONA < prog, CZERWONA >= prog, "--" gdy brak NTC. */
static void drawRadTemp() {
    char b[14];
    uint16_t col = C_MUTED;
    int32_t key = 0x7FFFFFFF;
    if (s_radOk) {
        bool hot = (s_radT >= (float)s_radLim);
        col = hot ? C_RED : C_GREEN;
        int v10 = (int)(s_radT * 10.0f + (s_radT < 0.0f ? -0.5f : 0.5f));
        if (v10 >= 1000) snprintf(b, sizeof(b), "%d\xC2\xB0" "C", (v10 + 5) / 10);
        else if (v10 < 0) snprintf(b, sizeof(b), "-%d,%d\xC2\xB0" "C", -v10 / 10, -v10 % 10);
        else             snprintf(b, sizeof(b), "%d,%d\xC2\xB0" "C", v10 / 10, v10 % 10);
        key = (int32_t)v10 + (hot ? 100000 : 0);
    } else {
        snprintf(b, sizeof(b), "--");
    }
    if (key == s_radKey) return;
    s_radKey = key;
    tft.fillRect(298, 290, 56, 26, C_PANEL);
    fontBase();
    tft.setTextDatum(MR_DATUM);
    tft.setTextColor(col, C_PANEL);
    tft.drawString(b, 350, 303);
    tft.setTextDatum(MC_DATUM);
}

/* ============================  naglowek  ================================= */
static void drawTxPill(bool tx) {
    uint16_t fill = tx ? C_RED : C_PANEL2;
    uint16_t edge = tx ? rgb(255, 150, 160) : C_ACCD;
    tft.fillRoundRect(438, 13, 38, 32, 8, fill);
    tft.drawRoundRect(438, 13, 38, 32, 8, edge);
    tft.setTextFont(4);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(tx ? TFT_WHITE : C_ACC, fill);
    tft.drawString(tx ? "TX" : "RX", 457, 29);
    tft.setTextFont(2);
}

/* Pole czestotliwosci: gdy znamy Hz (CAT / sonda) - liczba w kHz.
 * Gdy nie ma zrodla (MANUAL / brak CAT) - zakres pasma, np. 3.50-3.80 MHz. */
static void drawFreq(const UiState &st) {
    tft.fillRect(136, 2, 186, 54, C_PANEL);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(C_MUTED, C_PANEL);
    if (st.freq) {
        uint32_t fk = st.freq / 1000UL;
        s_freqPrev = fk;
        tft.setTextFont(7);
        tft.setTextColor(C_TXT, C_PANEL);
        tft.drawNumber((int32_t)fk, 208, 30);
        tft.setTextFont(2);
        tft.setTextColor(C_MUTED, C_PANEL);
        tft.drawString("kHz", 282, 40);
    } else {
        s_freqPrev = 0;
        char b[16];
        if (st.bandIdx >= 0 && st.bandIdx < NUM_BANDS) {
            float lo = BANDS[st.bandIdx].loHz / 1000000.0f;
            float hi = BANDS[st.bandIdx].hiHz / 1000000.0f;
            snprintf(b, sizeof(b), "%.2f-%.2f", lo, hi);
        } else {
            snprintf(b, sizeof(b), "--");
        }
        tft.setTextFont(4);
        tft.setTextColor(C_TXT, C_PANEL);
        tft.drawString(b, 196, 28);
        tft.setTextFont(2);
        tft.setTextColor(C_MUTED, C_PANEL);
        tft.drawString("MHz", 282, 40);
    }
}

static void drawHeader(const UiState &st) {
    tft.fillRect(0, 0, 480, 58, C_PANEL);
    tft.drawFastHLine(0, 58, 480, C_EDGE);

    /* chip pasma / grupy pasm (np. "20m-17m") - smooth font */
    const char *bl = (st.bandIdx >= 0 && st.bandIdx < NUM_BANDS)
                     ? bandGroupLabel(st.bandIdx) : "--";
    bool grp = (strlen(bl) > 3);
    uint16_t bw = grp ? 102 : 84;
    tft.fillRoundRect(10, 12, bw, 38, 10, C_PANEL2);
    tft.drawRoundRect(10, 12, bw, 38, 10, C_ACCD);
    tft.setFreeFont(grp ? &FreeSansBold12pt7b : &FreeSansBold18pt7b);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(st.tx ? C_RED : C_TXT, C_PANEL2);
    tft.drawString(bl, 10 + bw / 2, 32);
    tft.setFreeFont(NULL);
    tft.setTextFont(2);

    /* tryb z radia */
    tft.fillRoundRect(332, 13, 58, 32, 8, C_PANEL2);
    tft.drawRoundRect(332, 13, 58, 32, 8, C_ACCD);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_ACC, C_PANEL2);
    capStr(st.radioMode, 361, 29, 1);

    /* zrodlo pasma: AUTO -> CAT (dane z radia), MANUAL -> MAN (przelacznik).
     * AUTO bez odpowiedzi CAT: napis CAT w bursztynie (ostrzezenie). */
    bool cat    = st.autoMode;
    bool catOk  = cat && st.catLink;
    uint16_t catbg   = catOk ? C_AUTOBG : C_PANEL2;
    uint16_t catedge = cat ? (catOk ? C_GREEN : C_AMBER) : C_GREEN; /* MAN tez zielona obwodka */
    uint16_t cattx   = cat ? (catOk ? C_GREEN : C_AMBER) : C_MUTED;
    tft.fillRoundRect(394, 13, 40, 32, 8, catbg);
    tft.drawRoundRect(394, 13, 40, 32, 8, catedge);
    tft.setTextColor(cattx, catbg);
    capStr(cat ? "CAT" : "MAN", 414, 29, 1);
    fontBase();
}

/* Ekran glowny: pasmo (lub grupa pasm) + zakres/kHz, filtr, AUTO/MAN, TX/RX. */
static void drawNoMeters(const UiState &st) {
    char b[40];

    /* lewy panel */
    tft.fillRoundRect(12, 70, 292, 204, 14, C_PANEL);
    tft.drawRoundRect(12, 70, 292, 204, 14, C_EDGE);

    tft.setTextFont(2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    capStr("PASMO", 32, 86, 1);

    int bi = (st.bandIdx >= 0 && st.bandIdx < NUM_BANDS) ? st.bandIdx : -1;
    tft.setFreeFont(&FreeSansBold18pt7b);
    tft.setTextColor(st.tx ? C_RED : C_TXT, C_PANEL);
    tft.drawString((bi >= 0) ? bandGroupLabel(bi) : "--", 32, 108);
    fontBase();

    int partner = (bi >= 0) ? bandGroupPartner(bi) : -1;
    tft.setTextColor(C_MUTED, C_PANEL);
    capStr(st.freq ? "CZESTOTLIWOSC" : "ZAKRES PASMA", 32, 136, 1);
    if (st.freq) {
        tft.setFreeFont(&FreeSansBold24pt7b);
        tft.setTextColor(C_TXT, C_PANEL);
        snprintf(b, sizeof(b), "%lu kHz", (unsigned long)(st.freq / 1000UL));
        tft.drawString(b, 32, 184);
        fontBase();
    } else if (bi >= 0) {
        tft.setTextColor(C_MUTED, C_PANEL);
        capStr(BANDS[bi].name, 32, 154, 1);
        tft.setFreeFont(&FreeSansBold24pt7b);
        tft.setTextColor(C_ACC, C_PANEL);
        snprintf(b, sizeof(b), "%.2f-%.2f",
                 BANDS[bi].loHz / 1000000.0f, BANDS[bi].hiHz / 1000000.0f);
        tft.drawString(b, 32, 178);
        if (partner >= 0) {
            fontBase();
            tft.setTextColor(C_MUTED, C_PANEL);
            capStr(BANDS[partner].name, 32, 206, 1);
            tft.setFreeFont(&FreeSansBold24pt7b);
            tft.setTextColor(C_ACC, C_PANEL);
            snprintf(b, sizeof(b), "%.2f-%.2f",
                     BANDS[partner].loHz / 1000000.0f,
                     BANDS[partner].hiHz / 1000000.0f);
            tft.drawString(b, 32, 230);
        }
        fontBase();
    } else {
        tft.setFreeFont(&FreeSansBold24pt7b);
        tft.setTextColor(C_ACC, C_PANEL);
        tft.drawString("--", 32, 178);
        fontBase();
    }

    /* zaleznie od trybu: AUTO -> CAT G90 (brak odpowiedzi = "brak CAT"),
     * MANUAL -> "MAN" (jak chip w naglowku) */
    const char *src = st.autoMode ? (st.catLink ? "CAT G90" : "brak CAT")
                                  : "MAN";
    const char *ip = net_ip();
    if (ip[0])
        snprintf(b, sizeof(b), "%s  |  %s  |  %s", st.radioMode, src, ip);
    else
        snprintf(b, sizeof(b), "%s  |  %s", st.radioMode, src);
    tft.setTextColor(C_MUTED, C_PANEL);
    capStr(b, 32, 258, 1);

    /* prawa kolumna: filtr, tryb pasma, klucz */
    const char *TL[3] = { "FILTR", "TRYB PASMA", "KLUCZ" };
    for (int i = 0; i < 3; ++i) {
        int y0 = 70 + i * 70;
        tft.fillRoundRect(316, y0, 152, 62, 12, C_PANEL);
        tft.drawRoundRect(316, y0, 152, 62, 12, C_EDGE);
        tft.setTextFont(2);              /* podpis zawsze fontem 2 */
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(C_MUTED, C_PANEL);
        capStr(TL[i], 332, y0 + 16, 1);
        tft.setTextFont(4);
        if (i == 0) {
            tft.setTextColor(C_ACC, C_PANEL);
            /* numer filtru + grupa pasm XF-LPF-HF (4 przekazniki) */
            static const char *FL[FILTER_COUNT] = {
                "F0-80m", "F1-40m", "F2-20m/17m", "F3-15m/10m"
            };
            const char *fl = (st.filterIdx < FILTER_COUNT) ? FL[st.filterIdx] : "--";
            tft.setFreeFont(&FreeSansBold12pt7b);  /* dluzszy napis musi sie zmiescic */
            tft.drawString(fl, 332, y0 + 42);
            tft.setFreeFont(NULL);
            tft.setTextFont(4);
            continue;
        } else if (i == 1) {
            tft.setTextColor(st.autoMode ? C_GREEN : C_TXT, C_PANEL);
            snprintf(b, sizeof(b), "%s", st.autoMode ? "AUTO" : "MANUAL");
        } else {
            tft.setTextColor((st.tx || st.txCut) ? C_RED : C_ACC, C_PANEL);
            snprintf(b, sizeof(b), "%s",
                     st.txCut ? "STOP" : (st.tx ? "TX" : "RX"));
        }
        tft.drawString(b, 332, y0 + 42);
    }
    drawDriveHint(296, 86);
    tft.setTextFont(2);
}

static int      s_nmBand = -9;
static uint32_t s_nmFreq = 0xFFFFFFFFu;
static bool     s_nmTx = false, s_nmAuto = false, s_nmCat = false, s_nmCut = false;
static int      s_nmFilt = -9;
static char     s_nmIp[16] = "";

/* ===========================  ekran powitalny  ========================== */
void ui_splash() {
    /* tlo: pionowy gradient granatu */
    for (int y = 0; y < 320; ++y) {
        uint8_t r = (uint8_t)(4 + (4 * y) / 319);
        uint8_t g = (uint8_t)(12 + (16 * y) / 319);
        uint8_t b = (uint8_t)(24 + (24 * y) / 319);
        tft.drawFastHLine(0, y, 480, rgb(r, g, b));
    }

    /* linijka pasm KF u gory */
    tft.drawFastHLine(36, 28, 409, C_EDGE);
    for (int i = 0; i <= 24; ++i) {
        int x = 36 + i * 17;
        int h = (i % 5 == 0) ? 6 : 3;
        tft.drawFastVLine(x, 28 - h, h, C_ACCD);
    }
    static const float RULER_F[5] = { 3.5f, 7.0f, 14.0f, 21.0f, 28.0f };
    static const char* RULER_L[5] = { "3.5", "7", "14", "21", "28" };
    tft.setTextFont(1);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED);
    for (int i = 0; i < 5; ++i) {
        int x = 36 + (int)((RULER_F[i] - 3.5f) / 26.5f * 408.0f);
        tft.drawFastVLine(x, 19, 9, C_ACC);
        tft.drawString(RULER_L[i], x + 3, 40);
    }

    fontBase();
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_ACC);
    capStr("WZMACNIACZ LINIOWY", 240, 60, 1);
    tft.setTextColor(C_GREEN);
    capStr("DO XIEGU G90", 240, 78, 1);
    tft.setTextColor(C_MUTED);
    capStr("HF 3,5-30 MHz  |  SSB / AM  |  70 W", 240, 96, 1);
    fontBase();

    /* znak wywolawczy w podswietlonej pigulce */
    tft.setFreeFont(&FreeSansBold24pt7b);
    int tw = tft.textWidth(FW_CALLSIGN);
    int px = 240 - tw / 2;
    uint16_t g1 = rgb(7, 34, 50), g2 = rgb(10, 46, 66);
    tft.fillRoundRect(px - 26, 112, tw + 52, 60, 30, g1);
    tft.fillRoundRect(px - 18, 118, tw + 36, 48, 24, g2);
    tft.drawRoundRect(px - 26, 112, tw + 52, 60, 30, C_ACCD);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(rgb(8, 74, 96), g2);
    tft.drawString(FW_CALLSIGN, 242, 144);
    tft.setTextColor(C_TXT, g2);
    tft.drawString(FW_CALLSIGN, 240, 142);
    tft.setFreeFont(NULL);
    tft.setTextFont(2);

    /* oscyloskop: dwie sinusoidy + grot strzalki (animowane rysowanie) */
    tft.fillRoundRect(40, 188, 400, 60, 12, C_PANEL);
    tft.drawRoundRect(40, 188, 400, 60, 12, C_EDGE);
    tft.drawFastHLine(52, 218, 372, C_TRACK);
    for (int x = 64; x < 420; x += 52) tft.drawFastVLine(x, 196, 44, C_TRACK);

    const float k1 = 0.075f, k2 = 0.052f;
    int py1 = 218, py2 = 218;
    for (int q = 0; q <= 360; ++q) {
        int x = 52 + q;
        int y1 = 218 + (int)(13.0f * sinf((float)q * k1));
        int y2 = 218 + (int)(7.0f * sinf((float)q * k2 + 1.3f));
        if (q > 0) {
            tft.drawLine(x - 1, py1, x, y1, C_ACC);
            tft.drawLine(x - 1, py2, x, y2, C_ACCD);
        }
        py1 = y1; py2 = y2;
        if ((q % 11) == 0) {
            tft.fillCircle(x, y1, 2, C_TXT);
            delay(14);
            tft.fillCircle(x, y1, 2, C_ACC);
        }
    }
    tft.fillTriangle(412, 211, 412, 225, 425, 218, C_ACC);

    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED);
    capStr("XF-LPF-HF  |  RS16  |  CAT G90", 240, 268, 1);
    fontBase();

    /* dolny pasek: wersja + zegar */
    tft.fillRoundRect(16, 284, 448, 28, 14, C_PANEL);
    tft.drawRoundRect(16, 284, 448, 28, 14, C_EDGE);
    tft.setTextFont(2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    char b[32];
    snprintf(b, sizeof(b), "hf_pa_controller  v%s", FW_VERSION);
    tft.drawString(b, 34, 298);
    drawClock(false);
    drawDriveHint(470, 9);
}

/* ============================  dolna linia  ============================== */
static char s_dateStr[12] = "--.--.----";

void ui_setDate(uint8_t day, uint8_t month, uint16_t year) {
    char b[12];
    snprintf(b, sizeof(b), "%02u.%02u.%04u",
             (unsigned)day, (unsigned)month, (unsigned)year);
    strlcpy(s_dateStr, b, sizeof(s_dateStr));
}

static void drawFooter(const UiState &st) {
    tft.fillRect(0, 286, 480, 34, C_PANEL);
    tft.drawFastHLine(0, 286, 480, C_EDGE);

    char b[12];
    /* chipy filtrow F0..F4 */
    uint16_t fcol = st.filtHold ? C_AMBER : C_ACC;   /* HOLD = bursztyn */
    for (int i = 0; i < FILTER_COUNT; ++i) {
        int x = 8 + i * 24;
        bool on = (i == st.filterIdx);
        tft.fillRoundRect(x, 292, 22, 22, 6, on ? fcol : C_PANEL2);
        if (!on) tft.drawRoundRect(x, 292, 22, 22, 6, C_EDGE);
        tft.setTextFont(2);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(on ? C_DARKTX : C_MUTED, on ? fcol : C_PANEL2);
        snprintf(b, sizeof(b), "F%d", i);
        tft.drawString(b, x + 11, 303);
    }

    /* RS16 */
    tft.fillRoundRect(108, 292, 48, 22, 7, C_PANEL2);
    tft.drawRoundRect(108, 292, 48, 22, 7, st.motorBusy ? C_AMBER : C_EDGE);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_TXT, C_PANEL2);
    snprintf(b, sizeof(b), "RS%d", st.rsPos);
    tft.drawString(b, 132, 303);

    /* AUTO / MAN (wybor enkoderem: podswietlony na bursztynowo) */
    bool au = st.autoMode;
    bool sel = st.modeSel;
    uint16_t abg = sel ? C_AMBER : (au ? C_AUTOBG : C_PANEL2);
    uint16_t aed = sel ? C_AMBER : (au ? C_GREEN : C_EDGE);
    uint16_t atx = sel ? C_DARKTX : (au ? C_GREEN : C_MUTED);
    tft.fillRoundRect(160, 292, 52, 22, 7, abg);
    tft.drawRoundRect(160, 292, 52, 22, 7, aed);
    if (sel) tft.drawRoundRect(159, 291, 54, 24, 8, C_AMBER);
    tft.setTextColor(atx, abg);
    tft.drawString(au ? "AUTO" : "MAN", 186, 303);

    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_TXT, C_PANEL);
    tft.drawString(s_dateStr, 216, 303);
    tft.setTextFont(2);

    drawRadTemp();                 /* temperatura radiatora obok daty */
    drawClock(true);
}

/* ==========================  inicjalizacja  ============================== */
void ui_init() {
    tft.init();
    tft.setRotation(1);
    tft.fillScreen(C_BG);
    tft.setTextSize(1);
    tft.setTextWrap(false);
#if PIN_TFT_BL >= 0
    ledcAttach(PIN_TFT_BL, BL_PWM_FREQ, BL_PWM_BITS);
#endif
    ui_setBrightness(BRIGHT_DEFAULT);
    ui_setContrast(CONTRAST_DEFAULT);
}

/* =================  jasnosc (PWM) i kontrast (gamma)  =================== */
static uint32_t s_blinkUntil = 0;
static bool     s_blinkActive = false;

static uint8_t  s_blinkRestorePct = BRIGHT_DEFAULT;

void ui_blink(uint16_t ms) {
#if PIN_TFT_BL >= 0
    s_blinkUntil  = millis() + ms;
    s_blinkActive = true;
    ledcWrite(PIN_TFT_BL, 0);          /* natychmiast wylacz podswietlenie */
#endif
}

/* obsluga migniec - wolac w kazdej iteracji loop(), tez w menu */
void ui_blinkPoll() {
#if PIN_TFT_BL >= 0
    if (!s_blinkActive) return;
    if ((int32_t)(millis() - s_blinkUntil) >= 0) {
        s_blinkActive = false;
        ui_setBrightness(s_blinkRestorePct);
    } else {
        ledcWrite(PIN_TFT_BL, 0);
    }
#endif
}

void ui_setBrightness(uint8_t pct) {
    if (pct > 100) pct = 100;
    if (pct > BL_MAX_PCT) pct = BL_MAX_PCT;
    s_blinkRestorePct = pct;
#if PIN_TFT_BL >= 0
    uint32_t max = (1u << BL_PWM_BITS) - 1u;
    uint32_t duty = (uint32_t)pct * max / 100u;
    if (!BL_ACTIVE_HIGH) duty = max - duty;
    ledcWrite(PIN_TFT_BL, duty);
#else
    (void)pct;
#endif
}

/* fabryczne tablice gamma ILI9488 (z TFT_eSPI/ILI9488_Init.h) */
static const uint8_t GAMMA_P[15] = {
    0x00, 0x03, 0x09, 0x08, 0x16, 0x0A, 0x3F, 0x78,
    0x4C, 0x09, 0x0A, 0x08, 0x16, 0x1A, 0x0F };
static const uint8_t GAMMA_N[15] = {
    0x00, 0x16, 0x19, 0x03, 0x0F, 0x05, 0x32, 0x45,
    0x46, 0x04, 0x0E, 0x0D, 0x35, 0x37, 0x0F };

void ui_setContrast(uint8_t pct) {
    if (pct > 100) pct = 100;
    float f = 0.5f + (float)pct / 100.0f;      /* 0.5..1.5; 50% = 1.0 */
    tft.writecommand(0xE0);
    for (int i = 0; i < 15; ++i) {
        int v = (int)(GAMMA_P[i] * f + 0.5f);
        tft.writedata((uint8_t)(v > 255 ? 255 : v));
    }
    tft.writecommand(0xE1);
    for (int i = 0; i < 15; ++i) {
        int v = (int)(GAMMA_N[i] * f + 0.5f);
        tft.writedata((uint8_t)(v > 255 ? 255 : v));
    }
}

/* nakladka: 1 jasnosc, 2 kontrast, 3 godzina, 4 minuta, 5 dzien,
 * 6 miesiac, 7 rok, 8 format, 9 wifi */
/* wskaznik temperatury: luk 270 st. (45..315 st. wg TFT_eSPI: 0 = godz. 6) */
static uint16_t tempColor(float t, bool ok, int warnC, int alarmC) {
    if (!ok) return C_MUTED;
    return (t >= (float)alarmC) ? C_RED : (t >= (float)warnC ? C_AMBER : C_GREEN);
}

static void drawTempGauge(int cx, int cy, int r, int ir, float tempC, bool ok,
                          int warnC, int alarmC) {
    uint16_t col = tempColor(tempC, ok, warnC, alarmC);
    tft.drawSmoothArc(cx, cy, r, ir, 45, 315, C_TRACK, C_PANEL);
    if (ok) {
        float fr = tempC / 80.0f;                   /* skala 0..80 C */
        if (fr < 0.0f) fr = 0.0f;
        if (fr > 1.0f) fr = 1.0f;
        uint32_t e = (uint32_t)(45.0f + 270.0f * fr + 0.5f);
        if (e > 315) e = 315;
        if (e > 46) tft.drawSmoothArc(cx, cy, r, ir, 45, e, col, C_PANEL, true);
    }
    char b[16];
    if (ok) snprintf(b, sizeof(b), "%.1f", (double)tempC);
    else    snprintf(b, sizeof(b), "--");
    for (char *q = b; *q; ++q) if (*q == '.') *q = ',';
    tft.setFreeFont(&FreeSansBold18pt7b);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(col, C_PANEL);
    tft.drawString(b, cx, cy - 10);
    tft.setFreeFont(NULL);
    fontBase();
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    tft.drawString("\xC2\xB0" "C", cx, cy + 14);
}

void ui_settings(uint8_t page, uint8_t bright, uint8_t contrast,
                 uint8_t hh, uint8_t mm, uint8_t dd, uint8_t mo, uint16_t yy,
                 bool twelveHour, const char* wifi,
                 float tempC, bool tempOk, float radC, bool radOk) {
    char vb[9][26];

    /* tlo: gradient granatu (jak okno INFORMACJE) */
    for (int y = 0; y < 320; ++y) {
        uint8_t r = (uint8_t)(4 + (4 * y) / 319);
        uint8_t g = (uint8_t)(11 + (13 * y) / 319);
        uint8_t b = (uint8_t)(21 + (21 * y) / 319);
        tft.drawFastHLine(0, y, 480, rgb(r, g, b));
    }

    /* ---- pasek gorny ---- */
    tft.fillRoundRect(14, 12, 5, 22, 2, C_ACC);
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_TXT);
    tft.drawString("USTAWIENIA", 28, 23);
    int hw = tft.textWidth("USTAWIENIA");
    tft.setFreeFont(NULL);
    fontBase();
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED);
    tft.drawString("EKRAN · ZEGAR", 28 + hw + 12, 25);
    uint16_t pillbg = rgb(42, 8, 16);
    tft.fillRoundRect(352, 11, 116, 24, 12, pillbg);
    tft.drawRoundRect(352, 11, 116, 24, 12, C_RED);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_RED, pillbg);
    tft.drawString(DRIVE_HINT_TXT, 410, 23);
    tft.drawFastHLine(12, 42, 456, C_EDGE);

    /* ---- lewa karta: lista ustawien ---- */
    tft.fillRoundRect(12, 48, 318, 244, 14, C_PANEL);
    tft.drawRoundRect(12, 48, 318, 244, 14, C_EDGE);

    static const char* const LBL[9] = { "JASNOSC", "KONTRAST", "GODZINA", "MINUTA",
                                        "DZIEN", "MIESIAC", "ROK", "FORMAT", "WIFI" };
    snprintf(vb[0], 26, "%u%%", (unsigned)bright);
    snprintf(vb[1], 26, "%u%%", (unsigned)contrast);
    snprintf(vb[2], 26, "%02u", (unsigned)hh);
    snprintf(vb[3], 26, "%02u", (unsigned)mm);
    snprintf(vb[4], 26, "%02u", (unsigned)dd);
    snprintf(vb[5], 26, "%02u", (unsigned)mo);
    snprintf(vb[6], 26, "%04u", (unsigned)yy);
    snprintf(vb[7], 26, "%s", twelveHour ? "12H" : "24H");
    snprintf(vb[8], 26, "%s", wifi ? wifi : "--");
    const uint8_t pct[9] = { bright, contrast, 0,0,0,0,0,0,0 };

    for (int i = 0; i < 9; ++i) {
        bool act = (page == (uint8_t)(i + 1));
        bool bar = (i < 2);
        int y  = bar ? (66 + i * 34) : (136 + (i - 2) * 22);
        int by = y + 12;                     /* pasek pod etykieta */
        if (act) {
            tft.fillRoundRect(18, y - 14, 306, bar ? 38 : 22, 7, C_PANEL2);
            tft.drawRoundRect(18, y - 14, 306, bar ? 38 : 22, 7, C_AMBER);
        }
        tft.setTextFont(2);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(act ? C_TXT : C_MUTED, C_PANEL);
        tft.drawString(LBL[i], 30, y);
        tft.setTextDatum(MR_DATUM);
        tft.drawString(vb[i], 316, y);
        if (bar) {
            tft.fillRoundRect(30, by, 288, 8, 4, C_TRACK);
            int w = (int)pct[i] * 288 / 100;
            if (w >= 5) tft.fillRoundRect(30, by, w, 8, 4, act ? C_ACC : C_ACCD);
        }
    }

    /* ---- prawa karta: wskaznik temperatury (luk) ----
     * Priorytet: RADIATOR (NTC, NTC_ENABLE), a bez NTC - wnetrze (DS3231). */
    bool  useRad = radOk;
    float tVal   = useRad ? radC : tempC;
    bool  tOk    = useRad ? true : tempOk;
    int   tWarn  = useRad ? (int)s_radLim - 15 : CLOCK_T_WARN;
    int   tAlarm = useRad ? (int)s_radLim      : CLOCK_T_ALARM;
    tft.fillRoundRect(338, 48, 130, 178, 14, C_PANEL);
    tft.drawRoundRect(338, 48, 130, 178, 14, C_EDGE);
    tft.setTextFont(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    tft.drawString(useRad ? "TEMP. RADIATORA" : "TEMP. WNETRZA", 403, 62);
    drawTempGauge(403, 128, 50, 38, tVal, tOk, tWarn, tAlarm);

    /* chip stanu pod lukiem */
    uint16_t tcol = tempColor(tVal, tOk, tWarn, tAlarm);
    const char *tst = !tOk ? "BRAK CZUJNIKA"
                    : (tVal >= (float)tAlarm ? "GORACO"
                    : (tVal >= (float)tWarn ? "CIEPLO" : "OK"));
    tft.setTextFont(2);
    int sw = tft.textWidth(tst) + 24;
    uint16_t cb = (tcol == C_MUTED) ? C_PANEL2 : tcol;
    tft.fillRoundRect(403 - sw / 2, 190, sw, 22, 11, cb);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor((tcol == C_MUTED) ? C_MUTED : C_DARKTX, cb);
    tft.drawString(tst, 403, 201);

    /* stopka */
    tft.setTextFont(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED);
    tft.drawString("obrot=zmien | klik=dalszy | hold=wyjscie", 240, 306);
    fontBase();
}

/* ======================  menu WiFi (2 sieci + skan)  ==================== */
static void maskPass(char* out, size_t outSz, const char* pass) {
    size_t pl = pass ? strlen(pass) : 0;
    if (pl > 30) pl = 30;
    if (!pl) { snprintf(out, outSz, "<brak>"); return; }
    for (size_t i = 0; i < pl && i + 1 < outSz; ++i) out[i] = '*';
    out[pl] = 0;
}

void ui_wifi_menu(uint8_t sel, const char* ssid, const char* pass,
                  const char* ssid2, const char* pass2,
                  const char* status, const char* ip,
                  uint8_t apClients, uint32_t www, bool scanning) {
    tft.fillRoundRect(36, 40, 408, 250, 14, C_PANEL);
    tft.drawRoundRect(36, 40, 408, 250, 14, C_ACC);
    tft.setTextDatum(MC_DATUM);
    tft.setTextFont(2);
    tft.setTextColor(C_ACC, C_PANEL);
    tft.drawString("WIFI / NTP", 240, 60);
    drawDriveHint(436, 60);

    const int  Y[6] = { 88, 112, 136, 160, 184, 208 };
    const char* L[6] = { "SSID 1", "HASLO 1", "SSID 2", "HASLO 2", "SKANUJ", "POLACZ" };
    char vis1[34], vis2[34], pwm1[34], pwm2[34];
    snprintf(vis1, sizeof(vis1), "%.26s", (ssid  && ssid[0])  ? ssid  : "<brak>");
    snprintf(vis2, sizeof(vis2), "%.26s", (ssid2 && ssid2[0]) ? ssid2 : "<brak>");
    maskPass(pwm1, sizeof(pwm1), pass);
    maskPass(pwm2, sizeof(pwm2), pass2);
    for (int i = 0; i < 6; ++i) {
        bool act = (sel == (uint8_t)i);
        const char* v = (i == 0) ? vis1 : (i == 1) ? pwm1
                      : (i == 2) ? vis2 : (i == 3) ? pwm2
                      : (i == 4) ? (scanning ? "skanuje..." : "szukaj sieci")
                      : (status ? status : "--");
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(act ? C_TXT : C_MUTED, C_PANEL);
        capStr(L[i], 56, Y[i], 1);
        tft.setTextDatum(MR_DATUM);
        capStr(v, 424, Y[i], -1);
        if (act) tft.drawRoundRect(48, Y[i] - 10, 384, 21, 6, C_AMBER);
    }
    char b[56];
    snprintf(b, sizeof(b), "IP: %s  kl:%u  www:%lu", (ip && ip[0]) ? ip : "--",
             (unsigned)apClients, (unsigned long)www);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    capStr(b, 56, 234, 1);
    fontBase();
    tft.setTextDatum(MC_DATUM);
    tft.drawString("obrot=wybor | klik=ok | hold=wyjscie", 240, 266);
}

/* ===================  lista znalezionych sieci WiFi  ==================== */
void ui_wifi_scan(uint8_t sel, uint8_t top, int count, bool scanning) {
    tft.fillRoundRect(24, 40, 432, 244, 14, C_PANEL);
    tft.drawRoundRect(24, 40, 432, 244, 14, C_ACC);
    tft.setTextFont(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_ACC, C_PANEL);
    capStr("WYBIERZ SIEĆ WIFI", 240, 62, 1);
    drawDriveHint(448, 62);

    if (scanning) {
        tft.setTextColor(C_MUTED, C_PANEL);
        capStr("SZUKANIE SIECI...", 240, 152, 1);
    } else if (count < 0) {
        tft.setTextColor(C_MUTED, C_PANEL);
        capStr("BLAD SKANOWANIA", 240, 152, 1);
    } else if (count == 0) {
        tft.setTextColor(C_MUTED, C_PANEL);
        capStr("BRAK SIECI", 240, 152, 1);
    } else {
        const int ROWS = 6;
        for (int r = 0; r < ROWS; ++r) {
            int i = (int)top + r;
            if (i >= count) break;
            int y = 88 + r * 29;
            bool act = (i == (int)sel);
            if (act) tft.drawRoundRect(34, y - 12, 412, 24, 6, C_AMBER);
            char nm[26];
            snprintf(nm, sizeof(nm), "%.22s", net_scanSSID(i));
            tft.setTextDatum(ML_DATUM);
            tft.setTextColor(act ? C_TXT : C_MUTED, C_PANEL);
            capStr(nm, 44, y, 1);
            char sig[16];
            snprintf(sig, sizeof(sig), "%d dBm%s", net_scanRSSI(i),
                     net_scanSecure(i) ? " *" : "");
            tft.setTextDatum(MR_DATUM);
            capStr(sig, 436, y, -1);
        }
    }
    fontBase();
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    tft.drawString("obrot=wybierz | klik=polacz | hold=powrot", 240, 264);
}

/* =====================  edytor tekstu (enkoder)  ======================== */
void ui_text_edit(const char* title, const char* text, uint8_t pos,
                  char cand, bool masked) {
    tft.fillRoundRect(20, 80, 440, 160, 14, C_PANEL);
    tft.drawRoundRect(20, 80, 440, 160, 14, C_ACC);
    tft.setTextFont(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_ACC, C_PANEL);
    capStr(title, 240, 102, 1);
    drawDriveHint(452, 102);
    tft.setFreeFont(NULL);

    size_t len = strlen(text);
    const size_t win = 20;
    size_t st = (pos > win) ? (size_t)(pos - win) : 0;
    char shown[24];
    size_t k = 0;
    for (size_t i = st; i < len && k < win; ++i)
        shown[k++] = masked ? '*' : text[i];
    shown[k] = 0;

    tft.setTextFont(4);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_TXT, C_PANEL);
    int tx = 40, ty = 156;
    tft.drawString(shown, tx, ty);
    int cw = tft.textWidth(shown);
    if (cand == '\b') {
        /* usuwanie: wyrazny znacznik DEL */
        tft.fillRoundRect(tx + cw - 2, ty - 15, 50, 32, 6, C_ACC);
        tft.setTextFont(2);
        tft.setTextDatum(MC_DATUM);
        tft.setTextColor(C_DARKTX, C_ACC);
        tft.drawString("DEL", tx + cw + 23, ty);
        tft.setTextFont(4);
        tft.setTextDatum(ML_DATUM);
    } else {
        char cb[2] = { cand ? cand : ' ', 0 };
        tft.fillRoundRect(tx + cw - 2, ty - 15, 24, 32, 6, C_ACC);
        tft.setTextColor(C_DARKTX, C_ACC);
        tft.drawString(cb, tx + cw + 9, ty);
    }

    tft.setTextFont(2);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    tft.drawString("obrot=znak | klik=dodaj | DEL/BTN=usun | hold=OK", 240, 212);
}

/* ================  okno informacyjne (obrot enkodera)  ================== */
/* Karta temperatury 224 x 94: etykieta, duza wartosc, chip stanu, pasek 0..80 C. */
static void drawTempCard(int x0, int y0, int w, const char* label,
                         float t, bool ok, int warnC, int alarmC,
                         int cutC = 0, const char* cutTxt = "STOP") {
    const int h = 94;
    bool cut = ok && cutC > 0 && t >= (float)cutC;
    uint16_t tc = !ok ? C_MUTED : (cut ? C_RED : (t >= (float)alarmC ? C_RED
                                : (t >= (float)warnC ? C_AMBER : C_GREEN)));
    const char *st = !ok ? "BRAK" : (cut ? cutTxt : (t >= (float)alarmC ? "GORĄCO"
                   : (t >= (float)warnC ? "CIEPŁO" : "OK")));
    tft.fillRoundRect(x0, y0, w, h, 14, C_PANEL);
    tft.drawRoundRect(x0, y0, w, h, 14, C_EDGE);
    tft.fillRoundRect(x0 + 14, y0 + 7, 4, 16, 2, tc);
    tft.setTextFont(2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED, C_PANEL);
    tft.drawString(label, x0 + 26, y0 + 15);

    char b[16];
    if (ok) snprintf(b, sizeof(b), "%.1f", (double)t);
    else    snprintf(b, sizeof(b), "--");
    for (char *q = b; *q; ++q) if (*q == '.') *q = ',';
    tft.setFreeFont(&FreeSansBold18pt7b);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(tc, C_PANEL);
    tft.drawString(b, x0 + 16, y0 + 48);
    int tw = tft.textWidth(b);
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.drawString("°C", x0 + 16 + tw + 6, y0 + 58);
    tft.setFreeFont(NULL);
    fontBase();

    int sw = tft.textWidth(st) + 18;
    uint16_t cb = ok ? tc : C_PANEL2;
    tft.fillRoundRect(x0 + w - 12 - sw, y0 + 6, sw, 20, 10, cb);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(ok ? C_DARKTX : C_MUTED, cb);
    tft.drawString(st, x0 + w - 12 - sw / 2, y0 + 16);

    int bx = x0 + 16, bw = w - 32;
    tft.fillRoundRect(bx, y0 + 76, bw, 10, 5, C_TRACK);
    if (ok) {
        float fr = t / 80.0f;
        if (fr < 0.0f) fr = 0.0f;
        if (fr > 1.0f) fr = 1.0f;
        int fw = (int)((float)bw * fr);
        if (fw >= 6) tft.fillRoundRect(bx, y0 + 76, fw, 10, 5, tc);
    }
}

void ui_info(float tempC, bool tempOk, float radC, bool radOk, uint32_t upSec,
             uint8_t sel, bool edit, uint8_t radLimit, float cal) {
    char b[48];

    /* tlo: delikatny gradient granatu */
    for (int y = 0; y < 320; ++y) {
        uint8_t r = (uint8_t)(4 + (4 * y) / 319);
        uint8_t g = (uint8_t)(11 + (13 * y) / 319);
        uint8_t bl = (uint8_t)(21 + (21 * y) / 319);
        tft.drawFastHLine(0, y, 480, rgb(r, g, bl));
    }

    /* ---- pasek gorny: akcent + tytul + czerwona pigulka wysterowania ---- */
    tft.fillRoundRect(14, 12, 5, 22, 2, C_ACC);
    tft.setFreeFont(&FreeSansBold12pt7b);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_TXT);
    tft.drawString("INFORMACJE", 28, 23);
    tft.setFreeFont(NULL);
    fontBase();
    uint16_t pillbg = rgb(42, 8, 16);
    tft.fillRoundRect(352, 11, 116, 24, 12, pillbg);
    tft.drawRoundRect(352, 11, 116, 24, 12, C_RED);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_RED, pillbg);
    tft.drawString(DRIVE_HINT_TXT, 410, 23);
    tft.drawFastHLine(12, 42, 456, C_EDGE);

    /* ---- dwie karty temperatury: wnetrze (DS3231) + radiator (NTC) ---- */
    drawTempCard(12, 46, 224, "TEMP. WNĘTRZA", tempC, tempOk,
                 CLOCK_T_WARN, CLOCK_T_ALARM);
    drawTempCard(244, 46, 224, "RADIATOR", radC, radOk,
                 (int)radLimit - 15, radLimit,
                 (int)radLimit + RAD_CUT_MARGIN, "STOP TX");

    /* ---- pozycje ustawiane enkoderem: limit radiatora + kalibracja NTC ----
     * obrot = wybor pozycji, klik = edycja, obrot w edycji = zmiana wartosci */
    for (int i = 0; i < 2; ++i) {
        int y0 = 146 + i * 30;
        bool act = (sel == (uint8_t)i);
        uint16_t bg   = act ? C_PANEL2 : C_PANEL;
        uint16_t edge = act ? (edit ? C_AMBER : C_ACC) : C_EDGE;
        tft.fillRoundRect(12, y0, 456, 26, 8, bg);
        tft.drawRoundRect(12, y0, 456, 26, 8, edge);
        if (act && edit) tft.drawRoundRect(11, y0 - 1, 458, 28, 9, C_AMBER);

        tft.setTextFont(2);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(act ? C_TXT : C_MUTED, bg);
        if (i == 0)
            snprintf(b, sizeof(b), "LIMIT RADIATORA  (STOP TX >= %u C)",
                     (unsigned)(radLimit + RAD_CUT_MARGIN));
        else
            snprintf(b, sizeof(b), "KALIBRACJA NTC");
        tft.drawString(b, 24, y0 + 13);

        tft.setTextDatum(MR_DATUM);
        tft.setTextColor(act ? (edit ? C_AMBER : C_ACC) : C_TXT, bg);
        if (i == 0) {
            snprintf(b, sizeof(b), "%u\xC2\xB0" "C", (unsigned)radLimit);
        } else {
            snprintf(b, sizeof(b), "%+.1f\xC2\xB0" "C", (double)cal);
            for (char *q = b; *q; ++q) if (*q == '.') *q = ',';
        }
        tft.drawString(b, 456, y0 + 13);
    }

    /* ---- urzadzenie (kompaktowo) ---- */
    tft.setTextFont(2);
    tft.setTextDatum(ML_DATUM);
    tft.setTextColor(C_MUTED);
    snprintf(b, sizeof(b), "WZMACNIACZ 70 W SSB/CW   |   fw %s / hw %s",
             FW_VERSION, HW_REVISION);
    tft.drawString(b, 24, 222);
    snprintf(b, sizeof(b), "AUTOR %s   |   %s  %02lu:%02lu", FW_AUTHOR,
             net_ip()[0] ? net_ip() : "brak IP",
             (unsigned long)(upSec / 3600UL),
             (unsigned long)((upSec / 60UL) % 60UL));
    tft.drawString(b, 24, 242);

    /* ---- dolny pasek: chipy + podpowiedz ---- */
    static const char* const CH[3] = { "3,5-30 MHz", "G90 - CAT", "XF-LPF-HF" };
    int cx = 12;
    for (int i = 0; i < 3; ++i) {
        int w = tft.textWidth(CH[i]) + 24;
        tft.fillRoundRect(cx, 264, w, 24, 12, C_PANEL2);
        tft.drawRoundRect(cx, 264, w, 24, 12, C_ACCD);
        tft.setTextDatum(ML_DATUM);
        tft.setTextColor(C_ACC, C_PANEL2);
        tft.drawString(CH[i], cx + 12, 276);
        cx += w + 8;
    }
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(C_MUTED);
    tft.drawString(edit ? "obrot=zmien wartosc | klik=zatwierdz"
                        : "obrot=wybierz | klik=edytuj | hold=wyjscie",
                  240, 306);
    fontBase();
}

/* =======================  pelne odrysowanie  ============================= */
void ui_full(const UiState &st) {
    tft.fillScreen(C_BG);
    drawHeader(st);

    drawNoMeters(st);
    s_nmBand = st.bandIdx; s_nmFreq = st.freq; s_nmTx = st.tx;
    s_nmAuto = st.autoMode; s_nmFilt = st.filterIdx; s_nmCat = st.catLink;
    strlcpy(s_nmIp, net_ip(), sizeof(s_nmIp));

    s_radKey = -1;                    /* wymus przerysowanie temperatury */
    drawFooter(st);
    s_filtPrev = st.filterIdx;
    s_rsPrev   = st.rsPos;
    s_autoPrev = st.autoMode;
    s_modeSelPrev = st.modeSel;
    s_busyPrev = st.motorBusy;

    drawTxPill(st.tx);
    s_txPrev = st.tx;
    drawFreq(st);
    s_bandPrev = st.bandIdx;
    s_hdrAuto  = st.autoMode;
    s_hdrCat   = st.catLink;
    s_hdrTx    = st.tx;
}

/* =======================  szybka aktualizacja  =========================== */
void ui_fast(const UiState &st) {    /* chip zrodla CAT/MAN: zalezy od AUTO/MANUAL i linku CAT */
    if (st.autoMode != s_hdrAuto || st.catLink != s_hdrCat || st.tx != s_hdrTx) {
        s_hdrAuto = st.autoMode;
        s_hdrCat  = st.catLink;
        s_hdrTx   = st.tx;
        drawHeader(st);
        drawFreq(st);            /* drawHeader czysci pole czestotliwosci */
    }

    /* TX/RX */
    if (st.tx != s_txPrev) {
        s_txPrev = st.tx;
        drawTxPill(st.tx);
    }

    /* czestotliwosc / zakres pasma */
    if ((st.freq / 1000UL) != s_freqPrev || st.bandIdx != s_bandPrev) {
        drawFreq(st);
        s_bandPrev = st.bandIdx;
    }

    /* panel odswiezamy po zmianie pasma / trybu / filtra / TX / IP */
    if (st.bandIdx != s_nmBand || st.freq != s_nmFreq || st.tx != s_nmTx ||
        st.autoMode != s_nmAuto || st.filterIdx != s_nmFilt || st.catLink != s_nmCat ||
        st.txCut != s_nmCut || strcmp(s_nmIp, net_ip()) != 0) {
        drawNoMeters(st);
        s_nmBand = st.bandIdx; s_nmFreq = st.freq; s_nmTx = st.tx;
        s_nmAuto = st.autoMode; s_nmFilt = st.filterIdx; s_nmCat = st.catLink;
        s_nmCut  = st.txCut;
        strlcpy(s_nmIp, net_ip(), sizeof(s_nmIp));
    }

    /* dolna linia */
    if (st.filterIdx != s_filtPrev || st.rsPos != s_rsPrev ||
        st.autoMode != s_autoPrev || st.modeSel != s_modeSelPrev ||
        st.motorBusy != s_busyPrev) {
        drawFooter(st);                  /* rysuje tez zegar */
        s_filtPrev = st.filterIdx;
        s_rsPrev   = st.rsPos;
        s_autoPrev = st.autoMode;
        s_modeSelPrev = st.modeSel;
        s_busyPrev = st.motorBusy;
    } else {
        if (clockKey() != s_clockMin) drawClock(true);
    }
    drawRadTemp();                    /* tylko gdy zmienila sie wartosc/kolor */
}
