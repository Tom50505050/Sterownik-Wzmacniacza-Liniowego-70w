#pragma once
#include <stdint.h>

/* Przelacznik RS16 (16 pozycji) z napedem silniczkiem DC i 4-bitowym
 * czujnikiem pozycji (BCD).  Pozycja jest domykana w petli: krecimy silnik
 * w kierunku skracajacym droge do celu, co chwile czytajac kod pozycji.
 * Po trafieniu w cel silnik hamuje.
 * Sterowanie predkoscia = soft-PWM (bez API LEDC, dziala na kazdym ESP32). */
class RotarySwitch {
public:
    void init();
    int  readPos();            /* 0..15                                  */
    void setTarget(int pos);   /* 0..15 = jedz do pozycji; -1 = tryb reczny */
    int  target() const { return _target; }
    bool busy() const  { return _moving; }
    void loop();               /* wywoluj czesto w glownej petli          */

private:
    void _stop();

    int      _target    = -1;
    bool     _moving    = false;
    int      _lastPos   = -1;
    uint32_t _lastRead  = 0;
    uint32_t _lastChangeMs = 0;
};

extern RotarySwitch rotarySwitch;   /* globalna instancja (rotary.cpp)    */

/* 4-pozycyjny przelacznik obrotowy (BAND_SWITCH 1): zwraca 0..3, -1 = brak */
int rotaryRotPos();
