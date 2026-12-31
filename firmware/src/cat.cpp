#include "cat.h"
#include "config.h"
#include <Arduino.h>

#if CAT_ENABLE
static HardwareSerial s_cat(2);   /* UART2 */
#endif

static volatile uint32_t s_freq = 0;
static volatile char     s_mode = 0;
static volatile bool     s_avail = false;
static uint32_t s_lastOk = 0;

static char    s_line[40];
static uint8_t s_lineLen = 0;
static uint32_t s_lastFreqReq = 0;
static uint32_t s_lastModeReq = 0;

void cat_init() {
#if CAT_ENABLE
    s_cat.begin(CAT_BAUD, SERIAL_8N1, PIN_CAT_RX, PIN_CAT_TX);
#endif
    s_lastOk = 0;
}

static void catProcess() {
    /* "FAxxxxxxxx;"  - czestotliwosc w Hz (cyfry do znaku ';') */
    if (s_lineLen >= 10 && s_line[0] == 'F' && s_line[1] == 'A') {
        uint32_t f = 0;
        for (int i = 2; i < s_lineLen; ++i) {
            char c = s_line[i];
            if (c < '0' || c > '9') break;
            f = f * 10 + (uint32_t)(c - '0');
        }
        if (f >= 100000UL) {                 /* sensowny zakres HF */
            s_freq = f;
            s_lastOk = millis();
            s_avail = true;
        }
    }
    /* "MDx;" - tryb (kod Icom) */
    else if (s_lineLen >= 3 && s_line[0] == 'M' && s_line[1] == 'D') {
        s_mode = s_line[2];
        s_lastOk = millis();
        s_avail = true;
    }
}

void cat_loop() {
#if CAT_ENABLE
    /* odbierz wszystko co jest w buforze */
    while (s_cat.available()) {
        char c = (char)s_cat.read();
        if (c == ';') { catProcess(); s_lineLen = 0; }
        else if (c == '\r' || c == '\n') { /* ignoruj */ }
        else if (s_lineLen < (uint8_t)(sizeof(s_line) - 1)) s_line[s_lineLen++] = c;
    }

    uint32_t now = millis();
    if (now - s_lastFreqReq >= CAT_POLL_MS) {
        s_lastFreqReq = now;
        s_cat.print("FA;");
        s_cat.flush();
    }
    if (now - s_lastModeReq >= CAT_MODE_POLL_MS) {
        s_lastModeReq = now;
        s_cat.print("MD;");
        s_cat.flush();
    }

    if (now - s_lastOk > CAT_TIMEOUT_MS) s_avail = false;
#endif
}

bool     cat_available()   { return s_avail; }
uint32_t cat_frequencyHz() { return s_freq; }
char     cat_modeChar()    { return s_mode; }
uint32_t cat_lastSeenMs()  { return s_lastOk; }
