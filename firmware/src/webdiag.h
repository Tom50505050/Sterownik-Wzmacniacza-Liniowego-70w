#pragma once
#include <stdint.h>
#include <stdarg.h>

#define WEB_LOG_LINES 48
#define WEB_LOG_LEN   100

void wd_begin();                  /* uruchom serwer diagnostyczny + OTA */
void wd_loop();                   /* obsluga web/OTA (w loop) */
void wd_netChanged();             /* po zmianie trybu WiFi: odtworz gniazdo HTTP + DNS */
uint32_t wd_hits();               /* ile zadan HTTP obsluzono (diagnostyka) */
void wd_setTemp(float t, bool ok); /* temperatura wnetrza (DS3231) do /status  */
void wd_setTemp2(float t, bool ok);/* temperatura radiatora (NTC) do /status   */
void wd_log(const char* fmt, ...) __attribute__((format(printf, 1, 2)));