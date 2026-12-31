#pragma once
#include <stdint.h>

void pa_init();
void filter_init();
void filter_set(uint8_t idx);

void pa_setKey(bool tx);
bool pa_keyLine();
