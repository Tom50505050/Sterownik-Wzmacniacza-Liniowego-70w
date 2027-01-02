#include "ntc.h"
#include "config.h"
#include <Arduino.h>
#include <math.h>

#if NTC_ENABLE
static float    s_ema = NAN;        /* wygladzone wskazanie [C]         */
static float    s_ohm = 0.0f;
static uint32_t s_at  = 0;
static float    s_off = NTC_TEMP_OFF;   /* kalibracja (z enkodera)        */

void ntc_setOffset(float degC) {
    s_ema = isnan(s_ema) ? s_ema : (s_ema + (degC - s_off));
    s_off = degC;
    s_at  = 0;                           /* wymus swiezy odczyt              */
}

float ntc_offset() { return s_off; }

void ntc_begin() {
    pinMode(NTC_PIN, INPUT);
    analogReadResolution(12);
    analogSetAttenuation(ADC_11db);
    ntc_read(nullptr);
}

bool ntc_read(float *degC) {
    if (s_at && (uint32_t)(millis() - s_at) < 200) {   /* cache 200 ms */
        if (degC) *degC = s_ema;
        return !isnan(s_ema);
    }
    s_at = millis();
    uint32_t acc = 0;
    for (int i = 0; i < 16; ++i) acc += (uint32_t)analogReadMilliVolts(NTC_PIN);
    float v = (float)acc / 16000.0f;                   /* [V] */
    if (v < 0.05f || v > 3.20f) { s_ema = NAN; return false; }
    float r = NTC_SERIES * v / (3.3f - v);             /* opor NTC [ohm] */
    if (r < 100.0f || r > 1000000.0f) { s_ema = NAN; return false; }
    float t = 1.0f / (1.0f / 298.15f + logf(r / NTC_R25) / NTC_BETA)
              - 273.15f + s_off;
    if (isnan(s_ema)) s_ema = t;
    else              s_ema += (t - s_ema) * 0.3f;     /* EMA */
    if (s_ema < -30.0f || s_ema > 200.0f) { s_ema = NAN; return false; }
    s_ohm = r;
    if (degC) *degC = s_ema;
    return true;
}

float ntc_lastOhm() { return s_ohm; }

#else

void  ntc_begin() {}
bool  ntc_read(float *) { return false; }
float ntc_lastOhm() { return 0.0f; }
void  ntc_setOffset(float) {}
float ntc_offset() { return 0.0f; }

#endif
