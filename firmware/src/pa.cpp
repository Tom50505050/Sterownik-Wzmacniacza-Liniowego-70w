#include "pa.h"
#include "config.h"
#include "bands.h"
#include "webdiag.h"
#include <Arduino.h>

static uint8_t s_filtIdx = 0xFF;
static bool    s_filtInv = (FILTER_ACTIVE_LOW != 0);   /* true = aktywny LOW */

/* =======================  Filtry XF-LPF-HF (74HC595) ==================== */
void filter_init() {
#if FILTER_DRIVE == 0
    pinMode(PIN_SR_DATA,  OUTPUT);
    pinMode(PIN_SR_CLK,   OUTPUT);
    pinMode(PIN_SR_LATCH, OUTPUT);
#elif FILTER_DRIVE == 1
    const int pins[FILTER_COUNT] = FILTER_PIN_LIST;
    for (int i = 0; i < FILTER_COUNT; ++i) {
        pinMode(pins[i], OUTPUT);
        digitalWrite(pins[i], s_filtInv ? HIGH : LOW);   /* stan nieaktywny */
    }
#elif FILTER_DRIVE == 2
    const int bits[3] = { FILTER_BCD_A0, FILTER_BCD_A1, FILTER_BCD_A2 };
    for (int i = 0; i < FILTER_BCD_BITS; ++i) pinMode(bits[i], OUTPUT);
#endif
    filter_set(0);
    wd_log("FILTRY: FILTER_DRIVE=%d piny F0..F3=%d,%d,%d,%d active_low=%d",
           FILTER_DRIVE, FILTER_GPIO_0, FILTER_GPIO_1, FILTER_GPIO_2, FILTER_GPIO_3,
           s_filtInv ? 1 : 0);
}

void filter_set(uint8_t idx) {
    if (idx >= FILTER_COUNT) idx = FILTER_COUNT - 1;   /* zabezpieczenie */
    s_filtIdx = idx;
#if FILTER_DRIVE == 0
    /* 74HC595: jeden goracy bit dla wybranego filtru */
    uint16_t mask = (uint16_t)(1u << idx);
    if (FILTER_ACTIVE_LOW) mask = (uint16_t)~mask;
    digitalWrite(PIN_SR_LATCH, LOW);
    shiftOut(PIN_SR_DATA, PIN_SR_CLK, LSBFIRST, mask & 0xFF);
    shiftOut(PIN_SR_DATA, PIN_SR_CLK, LSBFIRST, (mask >> 8) & 0xFF);
    digitalWrite(PIN_SR_LATCH, HIGH);
#elif FILTER_DRIVE == 1
    /* bezposrednio GPIO: aktywny tylko pin wybranego filtru */
    const int pins[FILTER_COUNT] = FILTER_PIN_LIST;
    for (int i = 0; i < FILTER_COUNT; ++i) {
        bool on = (i == idx);
        if (s_filtInv) on = !on;
        digitalWrite(pins[i], on ? HIGH : LOW);
    }
    wd_log("FILTER=F%u (inv=%d)  %d=%d %d=%d %d=%d %d=%d",
           (unsigned)idx, s_filtInv ? 1 : 0,
           pins[0], digitalRead(pins[0]) ? 1 : 0,
           pins[1], digitalRead(pins[1]) ? 1 : 0,
           pins[2], digitalRead(pins[2]) ? 1 : 0,
           pins[3], digitalRead(pins[3]) ? 1 : 0);
#if SERIAL_DEBUG
    Serial.print("FILTER=F");
    Serial.print(idx);
    Serial.print("  ");
    for (int i = 0; i < FILTER_COUNT; ++i) {
        Serial.print(pins[i]);
        Serial.print(digitalRead(pins[i]) ? "=H " : "=L ");
    }
    Serial.println();
#endif
#elif FILTER_DRIVE == 2
    /* dekoder BCD: numer filtru jako liczba binarna na A0..A2 */
    const int bits[3] = { FILTER_BCD_A0, FILTER_BCD_A1, FILTER_BCD_A2 };
    for (int i = 0; i < FILTER_BCD_BITS; ++i)
        digitalWrite(bits[i], (idx >> i) & 1 ? HIGH : LOW);
#endif
}

void filter_off() {
    s_filtIdx = 0xFF;
#if FILTER_DRIVE == 0
    digitalWrite(PIN_SR_LATCH, LOW);
    shiftOut(PIN_SR_DATA, PIN_SR_CLK, LSBFIRST, 0);
    shiftOut(PIN_SR_DATA, PIN_SR_CLK, LSBFIRST, 0);
    digitalWrite(PIN_SR_LATCH, HIGH);
#elif FILTER_DRIVE == 1
    const int pins[FILTER_COUNT] = FILTER_PIN_LIST;
    for (int i = 0; i < FILTER_COUNT; ++i)
        digitalWrite(pins[i], s_filtInv ? HIGH : LOW);
#elif FILTER_DRIVE == 2
    const int bits[3] = { FILTER_BCD_A0, FILTER_BCD_A1, FILTER_BCD_A2 };
    for (int i = 0; i < FILTER_BCD_BITS; ++i) digitalWrite(bits[i], LOW);
#endif
    wd_log("FILTER=OFF (wszystkie przekazniki wylaczone)");
}

uint8_t filter_current() { return s_filtIdx; }

void filter_setActiveLow(bool on) {
    if (s_filtInv == on) return;
    s_filtInv = on;
    if (s_filtIdx == 0xFF) filter_off();      /* przepisz aktualny stan */
    else                   filter_set(s_filtIdx);
    wd_log("FILTRY: polaryzacja active_low=%d", s_filtInv ? 1 : 0);
}

bool filter_activeLow() { return s_filtInv; }

/* ===========================  Kluczowanie TX ============================ */
static volatile bool s_keyLine = false;

void pa_init() {
    pinMode(PIN_KEY_OUT, OUTPUT);
    digitalWrite(PIN_KEY_OUT, KEY_ACTIVE_LOW ? HIGH : LOW);   /* stan RX */
#if PIN_PTT_IN >= 0
    /* pull zgodny z PTT_ACTIVE_LOW: 1 = klucz zwierany do GND -> INPUT_PULLUP
     * (z INPUT_PULLDOWN pin czytal LOW na biegu i TX byl aktywny zawsze) */
    pinMode(PIN_PTT_IN, PTT_ACTIVE_LOW ? INPUT_PULLUP : INPUT_PULLDOWN);
#endif
    filter_init();
}

void pa_setKey(bool tx) {
    s_keyLine = tx;
    digitalWrite(PIN_KEY_OUT, KEY_ACTIVE_LOW ? !tx : tx);
}

bool pa_keyLine() { return s_keyLine; }
