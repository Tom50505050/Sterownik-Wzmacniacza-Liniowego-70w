#pragma once
#include <stdint.h>

/* Enkoder obrotowy (EC11 / KY-040): A, B (styk do GND), opcjonalnie SW.
 * Krok (detent) = +1 w prawo (CW), -1 w lewo (CCW). */
void enc_init();
int  enc_delta();     /* +1 CW, -1 CCW, 0 = brak kroku                  */
bool enc_click();     /* true = krotkie nacisniecie przycisku (zbocze)  */
bool enc_long();      /* true = przytrzymanie >= ENC_LONG_MS (menu)     */
int  enc_rawcount();  /* surowy licznik PCNT cwiartek (diagnostyka)    */
