#include "freq_counter.h"
#include "config.h"
#include "driver/pulse_cnt.h"
#include <Arduino.h>

/* Licznik czestotliwosci na sprzetowym sterowniku impulsow PCNT (ESP-IDF 5.x).
 * Impulsy RF (po limiterze i preskalerze, np. /64) zliczamy w oknie
 * FREQ_GATE_MS. Licznik jest 16-bitowy, wiec oprozniamy (czycimy) go co
 * ~2 ms i sumujemy przyrosty w zmiennej 32-bitowej. Dzieki preskalerowi
 * przyrost w jednej probce nie przekracza ~1000 - nie grozi przeciazenie
 * (przy braku preskalera, DIVIDER=1, trzeba probkowac czesciej niz co 1 ms). */

static pcnt_unit_handle_t   s_unit = NULL;
static pcnt_channel_handle_t s_chan = NULL;

static volatile uint32_t s_freqHz = 0;
static volatile bool     s_txDet  = false;
static volatile uint32_t s_total  = 0;
static uint32_t s_windowStart = 0;
static uint32_t s_lastSample  = 0;
static bool     s_inited = false;

void fc_init() {
    pcnt_unit_config_t unitCfg = {};
    unitCfg.low_limit  = -32768;
    unitCfg.high_limit =  32767;
    pcnt_new_unit(&unitCfg, &s_unit);

    if (FREQ_GLITCH_NS > 0) {
        pcnt_glitch_filter_config_t g = {};
        g.max_glitch_ns = FREQ_GLITCH_NS;
        pcnt_unit_set_glitch_filter(s_unit, &g);
    }

    pcnt_chan_config_t chanCfg = {};
    chanCfg.edge_gpio_num  = PIN_RF_TAP;
    chanCfg.level_gpio_num = -1;
    pcnt_new_channel(s_unit, &chanCfg, &s_chan);
    pcnt_channel_set_edge_action(s_chan,
                                 PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                 PCNT_CHANNEL_EDGE_ACTION_HOLD);

    pcnt_unit_enable(s_unit);
    pcnt_unit_clear_count(s_unit);
    pcnt_unit_start(s_unit);

    s_inited      = true;
    s_windowStart = millis();
    s_lastSample  = millis();
    s_total       = 0;
}

void fc_loop() {
    if (!s_inited) return;
    uint32_t now = millis();
    if (now - s_lastSample < 2) return;      /* probkuj co ~2 ms */

    int cur = 0;
    pcnt_unit_get_count(s_unit, &cur);
    pcnt_unit_clear_count(s_unit);

    if (cur > 0) s_total += (uint32_t)cur;
    s_lastSample = now;

    if (now - s_windowStart >= FREQ_GATE_MS) {
        float   secs = (float)(now - s_windowStart) / 1000.0f;
        uint64_t n   = (uint64_t)s_total * FREQ_DIVIDER;
        uint32_t hz  = (uint32_t)((float)n / secs);
        s_freqHz = hz;
        s_txDet  = (hz >= FREQ_RX_THR);
        s_total  = 0;
        s_windowStart = now;
    }
}

uint32_t fc_frequencyHz() { return s_freqHz; }
bool     fc_txDetected()  { return s_txDet; }
