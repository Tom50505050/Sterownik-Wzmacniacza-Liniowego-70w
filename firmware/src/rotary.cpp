#include "rotary.h"
#include "config.h"
#include <Arduino.h>

RotarySwitch rotarySwitch;

static const int8_t s_rsPins[4] = { PIN_RS_A0, PIN_RS_A1, PIN_RS_A2, PIN_RS_A3 };

void RotarySwitch::init() {
    for (int i = 0; i < 4; ++i) pinMode(s_rsPins[i], INPUT_PULLUP);

#if BAND_SWITCH == 0 && MOTOR_ENABLE
    pinMode(PIN_MOTOR_IN1, OUTPUT);
    pinMode(PIN_MOTOR_IN2, OUTPUT);
#if PIN_MOTOR_PWM >= 0
    pinMode(PIN_MOTOR_PWM, OUTPUT);
#endif
    _stop();
#endif
    _lastPos = readPos();
    _lastRead = millis();
    _lastChangeMs = _lastRead;
}

int RotarySwitch::readPos() {
    int v = 0;
    for (int i = 0; i < 4; ++i) {
        int lvl = digitalRead(s_rsPins[i]);
#if RS_ACTIVE_LOW
        lvl = !lvl;
#endif
        if (lvl) v |= (1 << i);
    }
    return v;   /* 0..15 - wszystkie kombinacje traktujemy jako pozycje */
}

void RotarySwitch::_stop() {
#if BAND_SWITCH == 0 && MOTOR_ENABLE
    digitalWrite(PIN_MOTOR_IN1, LOW);
    digitalWrite(PIN_MOTOR_IN2, LOW);
#if PIN_MOTOR_PWM >= 0
    digitalWrite(PIN_MOTOR_PWM, LOW);
#endif
#endif
}

#if BAND_SWITCH == 1
/* odczyt 1 z 4 linii: aktywna pozycja obrotowa domyka line do masy */
int rotaryRotPos() {
    static const int8_t p[4] = { PIN_ROT_A, PIN_ROT_B, PIN_ROT_C, PIN_ROT_D };
    for (int i = 0; i < 4; ++i) {
        int lvl = digitalRead(p[i]);
#if ROT_ACTIVE_LOW
        lvl = !lvl;
#endif
        if (lvl) return i;
    }
    return -1;
}
#endif

void RotarySwitch::setTarget(int pos) {
    _target = pos;
    if (pos < 0) { _stop(); _moving = false; return; }
    _moving = true;
}

void RotarySwitch::loop() {
    uint32_t now = millis();
    int pos = readPos();
    if (pos != _lastPos) { _lastPos = pos; _lastChangeMs = now; }
    _lastRead = now;

    if (!_moving || _target < 0 || pos == _target) { _stop(); return; }

    /* Krotsza droga po okregu (16 pozycji). */
    int fwd = (_target - pos + 16) % 16;
    int bwd = 16 - fwd;
    int dir = (fwd <= bwd) ? +1 : -1;
    uint8_t duty = (fwd <= 2 || bwd <= 2) ? MOTOR_SPEED_SLOW : MOTOR_SPEED_FAST;

    /* Zabezpieczenie: silnik pracuje, a pozycja sie nie zmienia (blokada /
     * uszkodzenie) - wylacz po 3 s. */
    if (now - _lastChangeMs > 3000) { _stop(); _moving = false; return; }

    /* soft-PWM: wypelnienie zalezy od 'duty' (0..255) */
    static const uint32_t PERIOD = 30;              /* [ms] */
    uint32_t on = ((uint32_t)duty * PERIOD) / 255U; /* [ms] */
    bool pw = (now % PERIOD) < on;
#if MOTOR_ENABLE
#if PIN_MOTOR_PWM >= 0
    digitalWrite(PIN_MOTOR_PWM, pw ? HIGH : LOW);
#else
    /* bez osobnego pinu EN: pwm na aktywnym wyjsciu IN (drugie IN w LOW) */
    digitalWrite(dir > 0 ? PIN_MOTOR_IN1 : PIN_MOTOR_IN2, pw ? HIGH : LOW);
#endif
#endif
}
