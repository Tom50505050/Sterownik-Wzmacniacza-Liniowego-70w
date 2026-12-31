#include "encoder.h"
#include "config.h"
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/pulse_cnt.h>

#if ENCODER_ENABLE

/* Kwadratura A/B liczona sprzetowo (PCNT, 2 kanaly na jednym unicie):
 * obrot nie gubi krokow nawet gdy petla glowna rysuje po TFT. Gdy PCNT
 * nie wystartuje (starszy rdzen), zostaje dawny odczyt probkowaniem. */

static pcnt_unit_handle_t    s_unit = NULL;
static pcnt_channel_handle_t s_cha  = NULL;
static pcnt_channel_handle_t s_chb  = NULL;
static bool                  s_pcnt = false;
static int                   s_lastCnt = 0;

static int      s_acc      = 0;      /* akumulator cwiartek kroku (detentu) */
static uint8_t  s_prev     = 0;
static uint32_t s_lastPoll = 0;

static bool     s_swWas    = false;
static uint32_t s_swDown   = 0;
static bool     s_click    = false;
static bool     s_long     = false;
static bool     s_longFired = false;

/* tabela kwadratury: indeks = (poprzedni<<2) | obecny, (A<<1)|B */
static const int8_t QDEC[16] = {
     0, -1,  1,  0,
     1,  0,  0, -1,
    -1,  0,  0,  1,
     0,  1, -1,  0
};

static void pcntSetup() {
    pcnt_unit_config_t uc = {};
    uc.low_limit  = -32000;
    uc.high_limit =  32000;
    if (pcnt_new_unit(&uc, &s_unit) != ESP_OK) return;

    pcnt_glitch_filter_config_t gf = {};
    gf.max_glitch_ns = ENC_GLITCH_NS;
    pcnt_unit_set_glitch_filter(s_unit, &gf);

    pcnt_chan_config_t ca = {};
    ca.edge_gpio_num  = PIN_ENC_A;
    ca.level_gpio_num = PIN_ENC_B;
    pcnt_chan_config_t cb = {};
    cb.edge_gpio_num  = PIN_ENC_B;
    cb.level_gpio_num = PIN_ENC_A;
    if (pcnt_new_channel(s_unit, &ca, &s_cha) != ESP_OK) return;
    if (pcnt_new_channel(s_unit, &cb, &s_chb) != ESP_OK) return;

    /* CW = +1: A rosnie przy B=0, A opada przy B=1, B rosnie przy A=1, B opada przy A=0 */
    pcnt_channel_set_edge_action(s_cha, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
                                         PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(s_cha, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                         PCNT_CHANNEL_LEVEL_ACTION_INVERSE);
    pcnt_channel_set_edge_action(s_chb, PCNT_CHANNEL_EDGE_ACTION_DECREASE,
                                         PCNT_CHANNEL_EDGE_ACTION_INCREASE);
    pcnt_channel_set_level_action(s_chb, PCNT_CHANNEL_LEVEL_ACTION_INVERSE,
                                         PCNT_CHANNEL_LEVEL_ACTION_KEEP);

    pcnt_unit_enable(s_unit);
    pcnt_unit_clear_count(s_unit);
    pcnt_unit_start(s_unit);
    s_pcnt = true;
}

void enc_init() {
#if ENC_EXT_PULLUP
    pinMode(PIN_ENC_A, INPUT);          /* 34/35: brak wewnetrznego pull-up */
    pinMode(PIN_ENC_B, INPUT);
#else
    pinMode(PIN_ENC_A, INPUT_PULLUP);
    pinMode(PIN_ENC_B, INPUT_PULLUP);
#endif
    pcntSetup();
#if !ENC_EXT_PULLUP
    /* pcnt_new_channel ustawia pady bez podciagania - przywracamy wewnetrzne */
    if (s_pcnt) {
        gpio_pullup_en((gpio_num_t)PIN_ENC_A);
        gpio_pullup_en((gpio_num_t)PIN_ENC_B);
    }
#endif
#if PIN_ENC_SW >= 0
    pinMode(PIN_ENC_SW, ENC_SW_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
#endif
    s_prev = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
    s_lastPoll = millis();
}

static void enc_poll() {
    uint32_t now = millis();
    if (now - s_lastPoll < 1) return;      /* probkuj co 1 ms */
    s_lastPoll = now;

    if (!s_pcnt) {
        uint8_t cur = (uint8_t)((digitalRead(PIN_ENC_A) << 1) | digitalRead(PIN_ENC_B));
        if (cur != s_prev) {
            s_acc += QDEC[(s_prev << 2) | cur];
            s_prev = cur;
        }
    } else {
        int c = 0;
        if (pcnt_unit_get_count(s_unit, &c) == ESP_OK && c != s_lastCnt) {
            s_acc += c - s_lastCnt;
            s_lastCnt = c;
        }
    }

#if PIN_ENC_SW >= 0
    bool down = (digitalRead(PIN_ENC_SW) == (ENC_SW_ACTIVE_HIGH ? HIGH : LOW));
    if (down && !s_swWas) { s_swDown = now; s_longFired = false; }
    if (down && !s_longFired && (now - s_swDown) >= ENC_LONG_MS) {
        s_long = true;
        s_longFired = true;
    }
    if (!down && s_swWas) {
        uint32_t held = now - s_swDown;
        if (held >= 30 && held < ENC_LONG_MS) s_click = true;
    }
    s_swWas = down;
#endif

#if SERIAL_DEBUG
    static uint32_t dbgAt = 0;
    if ((uint32_t)(now - dbgAt) >= 1000) {
        dbgAt = now;
        Serial.printf("ENC: A%d=%d B%d=%d SW%d=%d cnt=%d acc=%d %s\n",
                      PIN_ENC_A, digitalRead(PIN_ENC_A),
                      PIN_ENC_B, digitalRead(PIN_ENC_B),
                      PIN_ENC_SW, digitalRead(PIN_ENC_SW),
                      s_lastCnt, s_acc, s_pcnt ? "PCNT" : "poll");
    }
#endif
}

int enc_rawcount() {
    if (s_pcnt) {
        int c = 0;
        if (pcnt_unit_get_count(s_unit, &c) == ESP_OK) return c;
    }
    return s_lastCnt;
}

int enc_delta() {
    enc_poll();
    if (s_acc >= ENC_QUARTERS_PER_STEP) {
        s_acc -= ENC_QUARTERS_PER_STEP;
        return +1;
    }
    if (s_acc <= -ENC_QUARTERS_PER_STEP) {
        s_acc += ENC_QUARTERS_PER_STEP;
        return -1;
    }
    return 0;
}

bool enc_click() {
    enc_poll();
    bool c = s_click;
    s_click = false;
    return c;
}

bool enc_long() {
    enc_poll();
    bool l = s_long;
    s_long = false;
    return l;
}

#else

void enc_init() {}
int  enc_delta() { return 0; }
bool enc_click() { return false; }
bool enc_long()  { return false; }
int  enc_rawcount() { return 0; }

#endif
