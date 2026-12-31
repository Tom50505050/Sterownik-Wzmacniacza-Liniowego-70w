#include "net.h"
#include "config.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <string.h>

static char     s_ssid[33] = "";
static char     s_pass[65] = "";
static bool     s_ntpStarted = false;
static uint32_t s_lastTry = 0;

void net_begin() {
#if WIFI_ENABLE
    Preferences p;
    p.begin("pa", true);
    String ss = p.getString("ssid", "");
    String pw = p.getString("pass", "");
    p.end();
    strlcpy(s_ssid, ss.c_str(), sizeof(s_ssid));
    strlcpy(s_pass, pw.c_str(), sizeof(s_pass));
    if (!s_ssid[0]) return;
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(s_ssid, s_pass);
    s_lastTry = millis();
#endif
}

void net_loop() {
#if WIFI_ENABLE
    if (!s_ssid[0]) return;
    if (WiFi.status() == WL_CONNECTED) {
        if (!s_ntpStarted) {
            configTzTime(NTP_TZ, NTP_SERVER1, NTP_SERVER2);
            s_ntpStarted = true;
        }
        return;
    }
    if (millis() - s_lastTry > WIFI_RETRY_MS) {
        s_lastTry = millis();
        WiFi.disconnect();
        WiFi.begin(s_ssid, s_pass);
    }
#endif
}

bool net_connected() {
#if WIFI_ENABLE
    return WiFi.status() == WL_CONNECTED;
#else
    return false;
#endif
}

bool net_gotTime(uint32_t *secOfDay) {
#if WIFI_ENABLE
    time_t t = time(nullptr);
    if (t < 1700000000UL) return false;   /* brak synchronizacji NTP */
    struct tm tmv;
    localtime_r(&t, &tmv);
    *secOfDay = (uint32_t)tmv.tm_hour * 3600u
              + (uint32_t)tmv.tm_min * 60u + (uint32_t)tmv.tm_sec;
    return true;
#else
    (void)secOfDay;
    return false;
#endif
}

bool net_date(uint8_t *day, uint8_t *month, uint16_t *year) {
#if WIFI_ENABLE
    time_t t = time(nullptr);
    if (t < 1700000000UL) return false;
    struct tm tmv;
    localtime_r(&t, &tmv);
    *day   = (uint8_t)tmv.tm_mday;
    *month = (uint8_t)(tmv.tm_mon + 1);
    *year  = (uint16_t)(tmv.tm_year + 1900);
    return true;
#else
    (void)day; (void)month; (void)year;
    return false;
#endif
}

const char* net_ssid() { return s_ssid; }
const char* net_pass() { return s_pass; }

const char* net_ip() {
#if WIFI_ENABLE
    static char buf[20];
    if (!net_connected()) { buf[0] = 0; return buf; }
    strlcpy(buf, WiFi.localIP().toString().c_str(), sizeof(buf));
    return buf;
#else
    return "";
#endif
}

const char* net_status() {
#if WIFI_ENABLE
    if (!s_ssid[0]) return "brak SSID";
    if (net_connected()) return "OK";
    return "laczenie...";
#else
    return "OFF";
#endif
}

void net_setCredentials(const char* ssid, const char* pass) {
#if WIFI_ENABLE
    strlcpy(s_ssid, ssid ? ssid : "", sizeof(s_ssid));
    strlcpy(s_pass, pass ? pass : "", sizeof(s_pass));
    Preferences p;
    p.begin("pa", false);
    p.putString("ssid", s_ssid);
    p.putString("pass", s_pass);
    p.end();
    s_ntpStarted = false;
    WiFi.disconnect();
    if (s_ssid[0]) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(s_ssid, s_pass);
    }
    s_lastTry = millis();
#else
    (void)ssid; (void)pass;
#endif
}

/* =========================  skanowanie WiFi  ============================ */
static char    s_nets[NET_SCAN_MAX][33];
static int8_t  s_rssi[NET_SCAN_MAX];
static uint8_t s_sec[NET_SCAN_MAX];
static int     s_netCount = -1;      /* -1 trwa, -2 blad, >=0 gotowe */
static bool    s_scanActive = false;
static uint8_t s_scanTries = 0;

void net_scanStart() {
#if WIFI_ENABLE
    if (WiFi.getMode() == WIFI_OFF) WiFi.mode(WIFI_STA);
    /* nie przerywaj skanu, ktory juz trwa (esp_wifi_scan_start zwrocilby blad) */
    if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) {
        s_scanActive = true; s_netCount = -1;
        return;
    }
    WiFi.scanDelete();
    s_netCount = -1;
    s_scanActive = true;
    s_scanTries = 0;
    int16_t r = WiFi.scanNetworks(true, true);   /* async, z ukrytymi */
    if (r == WIFI_SCAN_FAILED) {
        s_scanActive = false;
        s_netCount = -2;
    }
#else
    s_netCount = -2;
#endif
}

int net_scanPoll() {
#if WIFI_ENABLE
    if (!s_scanActive) return s_netCount;
    int n = WiFi.scanComplete();
    if (n == WIFI_SCAN_RUNNING) return -1;
    if (n < 0) {
        /* blad (np. sterownik jeszcze konczy poprzedni skan) - probuj ponownie */
        if (s_scanTries < 2) {
            s_scanTries++;
            WiFi.scanDelete();
            int16_t r = WiFi.scanNetworks(true, true);
            if (r != WIFI_SCAN_FAILED) {
                s_netCount = -1;
                return -1;
            }
        }
        s_scanActive = false;
        s_netCount = -2;
        return -2;
    }
    int c = 0;
    for (int i = 0; i < n && c < NET_SCAN_MAX; ++i) {
        String ss = WiFi.SSID(i);
        if (!ss.length()) continue;
        strlcpy(s_nets[c], ss.c_str(), sizeof(s_nets[c]));
        s_rssi[c] = (int8_t)WiFi.RSSI(i);
        s_sec[c]  = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? 0 : 1;
        c++;
    }
    s_netCount = c;
    s_scanActive = false;
    WiFi.scanDelete();
#if SERIAL_DEBUG
    Serial.printf("WIFI SCAN: %d sieci (z %d)\r\n", c, n);
#endif
    return c;
#else
    return -2;
#endif
}

int net_scanCount() { return s_netCount; }
const char* net_scanSSID(int i) {
    return (i >= 0 && i < NET_SCAN_MAX) ? s_nets[i] : "";
}
int net_scanRSSI(int i) {
    return (i >= 0 && i < NET_SCAN_MAX) ? (int)s_rssi[i] : -127;
}
bool net_scanSecure(int i) {
    return (i >= 0 && i < NET_SCAN_MAX) ? (s_sec[i] != 0) : true;
}
