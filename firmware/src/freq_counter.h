#pragma once
#include <stdint.h>

void     fc_init();               /* konfiguracja PCNT (wywolaj raz w setup) */
void     fc_loop();               /* wywoluj czesto w glownej petli          */
uint32_t fc_frequencyHz();         /* ostatnia zmierzona czestotliwosc [Hz]  */
bool     fc_txDetected();         /* true, gdy na wejsciu byl sygnal         */
