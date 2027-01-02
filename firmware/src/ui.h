#pragma once
#include <stdint.h>

struct UiState {
    int      bandIdx;      /* indeks aktywnego pasma lub -1                */
    uint32_t freq;         /* czestotliwosc [Hz], 0 gdy nieznana          */
    uint8_t  mode;         /* MODE_SSB / MODE_AM (przycisk)               */
    char     radioMode[8]; /* tryb radia: LSB/USB/AM/CW/... (CAT | przycisk) */
    bool     catLink;      /* true = zrodlo czestotliwosci z CAT (G90)     */
    bool     tx;           /* stan RX/TX                                  */
    int      rsPos;        /* pozycja przelacznika RS16                   */
    bool     autoMode;     /* AUTO / MANUAL                               */
    bool     modeSel;      /* true = trwa wybor AUTO/MANUAL (enkoder)     */
    bool     motorBusy;    /* czy silnik sie porusza                      */
    uint8_t  filterIdx;    /* numer filtra XF-LPF-HF (0..3)               */
    bool     filtHold;     /* true = filtr wymuszony recznie (WWW HOLD)   */
    bool     txCut;        /* true = STOP TX (radiator za goracy)         */
};

void ui_init();
void ui_splash();                  /* ekran powitalny (znak + wersja)       */
void ui_setBrightness(uint8_t pct);/* jasnosc podswietlenia 0..100 [%]      */
void ui_blink(uint16_t ms);      /* widoczne migniecie podswietlenia */
void ui_blinkPoll();          /* obsluga blikow - wolac w loop() */
void ui_setContrast(uint8_t pct);  /* kontrast (gamma ILI9488) 0..100       */
void ui_setClock(uint32_t secOfDay, bool twelveHour);
void ui_setDate(uint8_t day, uint8_t month, uint16_t year); /* czas + format 12/24h */
void ui_settings(uint8_t page, uint8_t bright, uint8_t contrast,
                 uint8_t hh, uint8_t mm, uint8_t dd, uint8_t mo, uint16_t yy,
                 bool twelveHour, const char* wifi,
                 float tempC, bool tempOk, float radC, bool radOk);
                 /* 1 jasnosc, 2 kontrast, 3 godzina, 4 minuta, 5 dzien, 6 miesiac, 7 rok, 8 format, 9 wifi */
void ui_wifi_menu(uint8_t sel, const char* ssid, const char* pass,
                  const char* ssid2, const char* pass2,
                  const char* status, const char* ip,
                  uint8_t apClients, uint32_t www, bool scanning);
void ui_wifi_scan(uint8_t sel, uint8_t top, int count, bool scanning);
void ui_text_edit(const char* title, const char* text, uint8_t pos,
                  char cand, bool masked);
void ui_setRadTemp(float t, bool ok);   /* radiator do stopki ekranu pasma  */
void ui_setRadLimit(uint8_t lim);       /* prog graniczny [C] (kolor)       */
void ui_info(float tempC, bool tempOk, float radC, bool radOk, uint32_t upSec,
             uint8_t sel, bool edit, uint8_t radLimit, float cal);
                                        /* okno INFO: temp. + limit/kalibracja */
void ui_full(const UiState &st);   /* pelne odrysowanie (zmiana pasma/trybu) */
void ui_fast(const UiState &st);   /* aktualizacja liczb i wskaznikow       */
