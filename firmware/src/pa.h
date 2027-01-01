#pragma once
#include <stdint.h>

void pa_init();
void filter_init();
void filter_set(uint8_t idx);
void filter_off();                /* wszystkie przekazniki OFF (test) */
uint8_t filter_current();         /* aktualny filtr 0..FILTER_COUNT-1, 0xFF = OFF */
void filter_setActiveLow(bool on);/* polaryzacja w locie (0 = HIGH aktywny) */
bool filter_activeLow();

void pa_setKey(bool tx);
bool pa_keyLine();
