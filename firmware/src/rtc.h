#pragma once
#include <stdint.h>

/* DS3231 (modul ZS-042) na J9: SDA = GPIO1, SCL = GPIO3 (RTC_ENABLE 1). */
bool rtc_begin(void);        /* Wire.begin + test obecnosci DS3231 (0x68) */
bool rtc_valid(void);        /* false = OSF ustawiony (oscylator stanal, czas zly) */

bool rtc_temp(float *degC);  /* temperatura wnetrza z DS3231 (rej. 0x11/0x12) */

bool rtc_get(uint8_t *h, uint8_t *m, uint8_t *s,
             uint8_t *day, uint8_t *month, uint16_t *year);
bool rtc_set(uint8_t h, uint8_t m, uint8_t s,
             uint8_t day, uint8_t month, uint16_t year);
