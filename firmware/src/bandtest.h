#pragma once
#include <stdint.h>

/* Test z WWW: symulacja automatycznego przelaczania pasm (przekazniki LPF).
 * UWAGA: przelaczanie przekaznikow wolno robic tylko z antena lub sztucznym
 * obciazeniem (dummy load) - nigdy na "pusto" bez obciazenia. */
void bandTestStart();
void bandTestStop();
bool bandTestActive();
int  bandTestBand();       /* indeks BANDS[] aktualnie wyswietlanego pasma, -1 gdy brak testu */

/* Test przelaczania pojedynczych przekaznikow LPF (z WWW):
 * kazdy filtr 600 ms ON / 300 ms OFF, po kolei F0..F3. */
void filterTestStart();
void filterTestStop();
bool filterTestActive();

/* Reczne wymuszenie przekaznika LPF (pomiar multimetrem):
 * idx 0..3 = filtr wlaczony na stale, -1 = wszystkie OFF. */
void filterHold(int idx);
void filterHoldRelease();      /* powrot do filtra wynikajacego z pasma */
bool filterHoldActive();
