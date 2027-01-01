#include "rtc.h"
#include "config.h"

#if RTC_ENABLE
#include <Wire.h>

static const uint8_t DS3231_ADDR = 0x68;
static const uint8_t REG_TIME    = 0x00;   /* 0x00..0x06: sek..rok      */
static const uint8_t REG_STATUS  = 0x0F;   /* bit7 = OSF                */
static const uint8_t REG_TEMP    = 0x11;   /* 0x11/0x12: temperatura    */

static bool s_ok = false;

static uint8_t bcd2bin(uint8_t v) { return (uint8_t)(v - 6u * (v >> 4)); }
static uint8_t bin2bcd(uint8_t v) { return (uint8_t)(v + 6u * (v / 10u)); }

static bool regRead(uint8_t reg, uint8_t *buf, uint8_t len) {
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if ((int)Wire.requestFrom((int)DS3231_ADDR, (int)len) != (int)len) return false;
    for (uint8_t i = 0; i < len; ++i) buf[i] = (uint8_t)Wire.read();
    return true;
}

static bool regWrite(uint8_t reg, const uint8_t *buf, uint8_t len) {
    Wire.beginTransmission(DS3231_ADDR);
    Wire.write(reg);
    Wire.write(buf, len);
    return Wire.endTransmission() == 0;
}

static uint8_t dow(uint16_t y, uint8_t m, uint8_t d) {
    static const uint8_t t[12] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 };
    if (m < 3) --y;
    return (uint8_t)((y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7); /* 0 = ndz */
}

bool rtc_begin(void) {
    Wire.begin(PIN_RTC_SDA, PIN_RTC_SCL);
    Wire.setClock(100000);
    uint8_t st = 0;
    s_ok = regRead(REG_STATUS, &st, 1);
    return s_ok;
}

/* Temperatura z wewnetrznego czujnika DS3231: 10 bitow ze znakiem, 0.25 C/LSB. */
bool rtc_temp(float *degC) {
    uint8_t r[2];
    if (!s_ok || !regRead(REG_TEMP, r, 2)) return false;
    int16_t raw = (int16_t)(((uint16_t)r[0] << 8) | r[1]);
    if (degC) *degC = (float)(raw >> 6) * 0.25f;
    return true;
}

bool rtc_valid(void) {
    uint8_t st = 0;
    if (!s_ok || !regRead(REG_STATUS, &st, 1)) return false;
    return (st & 0x80) == 0;
}

bool rtc_get(uint8_t *h, uint8_t *m, uint8_t *s,
             uint8_t *day, uint8_t *month, uint16_t *year) {
    uint8_t r[7];
    if (!s_ok || !regRead(REG_TIME, r, 7)) return false;

    uint8_t sec = bcd2bin(r[0] & 0x7F);
    uint8_t min = bcd2bin(r[1] & 0x7F);
    uint8_t hr  = (r[2] & 0x40)
                ? (uint8_t)(bcd2bin(r[2] & 0x1F) % 12 + ((r[2] & 0x20) ? 12 : 0))
                : bcd2bin(r[2] & 0x3F);
    uint8_t dd  = bcd2bin(r[4] & 0x3F);
    uint8_t mm  = bcd2bin(r[5] & 0x1F);
    uint16_t yy = (uint16_t)(2000 + bcd2bin(r[6]) + ((r[5] & 0x80) ? 100 : 0));

    if (hr > 23 || min > 59 || sec > 59 || dd < 1 || dd > 31 ||
        mm < 1 || mm > 12 || yy > 2099) return false;

    *h = hr; *m = min; *s = sec;
    *day = dd; *month = mm; *year = yy;
    return true;
}

bool rtc_set(uint8_t h, uint8_t m, uint8_t s,
             uint8_t day, uint8_t month, uint16_t year) {
    if (!s_ok || h > 23 || m > 59 || s > 59 ||
        day < 1 || day > 31 || month < 1 || month > 12 ||
        year < 2000 || year > 2099) return false;

    uint8_t r[7];
    r[0] = bin2bcd(s);
    r[1] = bin2bcd(m);
    r[2] = bin2bcd(h);                      /* 24 h, bit6 = 0 */
    r[3] = (uint8_t)(dow(year, month, day) + 1);
    r[4] = bin2bcd(day);
    r[5] = (uint8_t)(bin2bcd(month) | ((year >= 2100) ? 0x80 : 0));
    r[6] = bin2bcd((uint8_t)(year % 100));
    if (!regWrite(REG_TIME, r, 7)) return false;

    uint8_t st = 0;                         /* skasuj OSF - czas jest juz poprawny */
    if (regRead(REG_STATUS, &st, 1) && (st & 0x80)) {
        st &= (uint8_t)~0x80;
        regWrite(REG_STATUS, &st, 1);
    }
    return true;
}

#else

bool rtc_begin(void) { return false; }
bool rtc_temp(float *) { return false; }
bool rtc_valid(void) { return false; }
bool rtc_get(uint8_t *, uint8_t *, uint8_t *, uint8_t *, uint8_t *, uint16_t *) { return false; }
bool rtc_set(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint16_t) { return false; }

#endif
