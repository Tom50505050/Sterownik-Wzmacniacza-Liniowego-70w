#pragma once
#include <stdint.h>

/* Obsluga sterowania CAT transceivera Xiegu G90 (protokol kompatybilny
 * z Icom, format ASCII, 19200 bod, 8N1).
 * Odpytujemy radio:  "FA;" -> odpowiedz "FAxxxxxxxx;"  (czestotliwosc Hz)
 *                    "MD;" -> odpowiedz "MDx;"         (tryb, kod Icom)
 * Gdy radio nie odpowie (CAT_TIMEOUT_MS), modul raportuje braku polaczenia
 * i firmware wraca do licznika RF. */
void     cat_init();
void     cat_loop();               /* wywoluj czesto; sam wysyla i parsuje */

bool     cat_available();          /* ostatnio otrzymano poprawna ramke    */
uint32_t cat_frequencyHz();        /* ostatnia czestotliwosc [Hz]          */
char     cat_modeChar();           /* kod trybu Icom: '0'=LSB, '1'=USB,    */
                                   /* '2'=AM, '3'=CW, '5'=FM, '7'=CWR ...  */
uint32_t cat_lastSeenMs();
