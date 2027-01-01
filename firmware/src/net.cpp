#include "net.h"
#include "config.h"
#include "webdiag.h"
#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <time.h>
#include <string.h>

static char     s_ssid[2][33] = { "", "" };
static char     s_pass[2][65] = { "", "" };
static uint8_t  s_tryIdx = 0;          /* ktora siec jest aktualnie probowana */
static bool     s_ntpStarted = false;
static uint32_t s_lastTry = 0;
static bool     s_apOn = false;
static uint32_t s_phaseAt = 0;         /* poczatek fazy: proba STA albo portal AP */
static uint32_t s_apFixAt = 0;         /* ostatnia proba naprawy IP/DHCP portalu */

#if WIFI_ENABLE
static bool haveCreds() { return s_ssid[0][0] || s_ssid[1][0]; }

/* Po zmianie trybu WiFi w core 4.x AP potrafi wystartowac bez IP/DHCP
 * (w logu: dhcps_start(): could not obtain pcb) - siec widac, ale 192.168.4.1
 * jest nieosiagalny. Dlatego: czysty cykl OFF -> AP i jawne softAPConfig. */
static void apStart() {
    if (s_apOn) return;
    WiFi.mode(WIFI_OFF);
    delay(80);
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                      IPAddress(255, 255, 255, 0));
    WiFi.softAP(AP_SSID, AP_PASS);
    s_apOn = true;
    s_phaseAt = millis();
    s_apFixAt = s_phaseAt;
    wd_log("AP ON: %s (haslo %s) ip=%s", AP_SSID, AP_PASS,
           WiFi.softAPIP().toString().c_str());
    wd_netChanged();                    /* odtworz gniazdo HTTP po resecie WiFi */
}

static void apStop() {
    if (!s_apOn) return;
    WiFi.softAPdisconnect(true);
    s_apOn = false;
}

/* proba polaczenia z siecia domowa: AP zamkniety, czysty STA */
static void staStart() {
    if (!haveCreds()) { apStart(); return; }
    if (s_apOn) apStop();
    WiFi.mode(WIFI_OFF);
    delay(80);
    WiFi.mode(WIFI_STA);
    s_ntpStarted = false;
    s_tryIdx = s_ssid[0][0] ? 0 : 1;
    s_phaseAt = millis();
    s_lastTry = s_phaseAt;
    WiFi.disconnect();
    WiFi.begin(s_ssid[s_tryIdx], s_pass[s_tryIdx]);
    wd_log("STA probuje: %s", s_ssid[s_tryIdx]);
    wd_netChanged();
}
#endif

void net_begin() {
#if WIFI_ENABLE
    Preferences p;
    p.begin("pa", true);
    String ss  = p.getString("ssid",  "");
    String pw  = p.getString("pass",  "");
    String ss2 = p.getString("ssid2", "");
    String pw2 = p.getString("pass2", "");
    p.end();
    strlcpy(s_ssid[0], ss.c_str(),  sizeof(s_ssid[0]));
    strlcpy(s_pass[0], pw.c_str(),  sizeof(s_pass[0]));
    strlcpy(s_ssid[1], ss2.c_str(), sizeof(s_ssid[1]));
    strlcpy(s_pass[1], pw2.c_str(), sizeof(s_pass[1]));
    if (!haveCreds()) { apStart(); return; }   /* brak konfiguracji -> portal AP */
    WiFi.setAutoReconnect(true);
    staStart();
#endif
}

void net_loop() {
#if WIFI_ENABLE
    if (WiFi.status() == WL_CONNECTED) {
        if (s_apOn) apStop();                /* AP znika po polaczeniu z siecia domowa */
        if (!s_ntpStarted) {
            configTzTime(NTP_TZ, NTP_SERVER1, NTP_SERVER2);
            s_ntpStarted = true;
            wd_log("STA OK: %s ip=%s", s_ssid[s_tryIdx],
                   WiFi.localIP().toString().c_str());
        }
        return;
    }

    if (s_apOn) {
        /* portal: dopoki ktos jest podlaczony, nie ruszamy STA (stabilny link) */
        if (WiFi.softAPgetStationNum() > 0) { s_phaseAt = millis(); return; }
        if (haveCreds() && millis() - s_phaseAt > AP_RETRY_MS) { staStart(); return; }
        /* samonaprawa: portal bez IP (bug DHCP w core 4.x) -> ustaw IP + DHCP ponownie */
        if ((uint32_t)WiFi.softAPIP() == 0 && millis() - s_apFixAt > 3000) {
            s_apFixAt = millis();
            WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1),
                              IPAddress(255, 255, 255, 0));
            wd_log("AP: brak IP -> ponowny softAPConfig (ip=%s)",
                   WiFi.softAPIP().toString().c_str());
        }
        return;
    }

    /* faza STA: naprzemienna proba sieci 1 i 2 */
    if (millis() - s_lastTry > WIFI_TRY_MS) {
        s_lastTry = millis();
        if (s_ssid[0][0] && s_ssid[1][0]) s_tryIdx ^= 1;
        else                              s_tryIdx = s_ssid[0][0] ? 0 : 1;
        WiFi.disconnect();
        WiFi.begin(s_ssid[s_tryIdx], s_pass[s_tryIdx]);
    }

    /* obie sieci nieosiagalne -> wracamy do portalu AP */
    if (millis() - s_phaseAt > AP_FALLBACK_MS) apStart();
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

const char* net_ssid() { return s_ssid[0]; }
const char* net_pass() { return s_pass[0]; }
const char* net_ssid2() { return s_ssid[1]; }
const char* net_pass2() { return s_pass[1]; }

const char* net_ip() {
#if WIFI_ENABLE
    static char buf[20];
    if (net_connected()) {
        strlcpy(buf, WiFi.localIP().toString().c_str(), sizeof(buf));
        return buf;
    }
    if (s_apOn) {
        strlcpy(buf, WiFi.softAPIP().toString().c_str(), sizeof(buf));
        return buf;
    }
    buf[0] = 0;
    return buf;
#else
    return "";
#endif
}

bool net_apActive() {
#if WIFI_ENABLE
    return s_apOn;
#else
    return false;
#endif
}

uint8_t net_apClients() {
#if WIFI_ENABLE
    return s_apOn ? WiFi.softAPgetStationNum() : 0;
#else
    return 0;
#endif
}

const char* net_ap_ip() {
#if WIFI_ENABLE
    static char buf[20];
    if (!s_apOn) { buf[0] = 0; return buf; }
    strlcpy(buf, WiFi.softAPIP().toString().c_str(), sizeof(buf));
    return buf;
#else
    return "";
#endif
}

const char* net_status() {
#if WIFI_ENABLE
    if (net_connected()) return "OK";
    if (s_apOn) return "AP: konfiguracja";
    if (!haveCreds()) return "brak SSID";
    return "laczenie...";
#else
    return "OFF";
#endif
}

void net_setCredentials(const char* ssid, const char* pass) {
#if WIFI_ENABLE
    strlcpy(s_ssid[0], ssid ? ssid : "", sizeof(s_ssid[0]));
    strlcpy(s_pass[0], pass ? pass : "", sizeof(s_pass[0]));
    Preferences p;
    p.begin("pa", false);
    p.putString("ssid", s_ssid[0]);
    p.putString("pass", s_pass[0]);
    p.end();
    staStart();                            /* zamyka portal AP i probuje sieci domowej */
#else
    (void)ssid; (void)pass;
#endif
}

void net_setCredentials2(const char* ssid, const char* pass) {
#if WIFI_ENABLE
    strlcpy(s_ssid[1], ssid ? ssid : "", sizeof(s_ssid[1]));
    strlcpy(s_pass[1], pass ? pass : "", sizeof(s_pass[1]));
    Preferences p;
    p.begin("pa", false);
    p.putString("ssid2", s_ssid[1]);
    p.putString("pass2", s_pass[1]);
    p.end();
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
