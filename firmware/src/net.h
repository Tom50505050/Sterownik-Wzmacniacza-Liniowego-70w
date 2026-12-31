#pragma once
#include <stdint.h>

void net_begin();                     /* wczytaj dane WiFi z NVS i zacznij laczyc */
void net_loop();                      /* reconnect + start NTP */
bool net_connected();
bool net_gotTime(uint32_t *secOfDay); /* czas lokalny z NTP (0..86399) */
bool net_date(uint8_t *day, uint8_t *month, uint16_t *year); /* data z NTP */
const char* net_ssid();
const char* net_pass();
const char* net_ip();
const char* net_status();             /* krotki status do menu */
void net_setCredentials(const char* ssid, const char* pass); /* NVS + reconnect */

/* --- skanowanie WiFi (async) --- */
#define NET_SCAN_MAX 12
void net_scanStart();                  /* start skanowania w tle */
int  net_scanPoll();                   /* -1 = trwa, -2 = blad, >=0 = liczba sieci */
int  net_scanCount();
const char* net_scanSSID(int i);
int         net_scanRSSI(int i);
bool        net_scanSecure(int i);
