#pragma once
#include <stdint.h>

struct Band {
    const char* name;      /* "80m", "40m" ...                       */
    uint32_t    loHz;      /* dolna krawedz pasma [Hz]                */
    uint32_t    hiHz;      /* gorna krawedz pasma  [Hz]               */
    uint8_t     rsPos;     /* pozycja przelacznika RS16 dla tego pasma */
    uint8_t     filterIdx; /* numer filtra XF-LPF-HF (0..3)            */
};

extern const Band BANDS[];
extern const int  NUM_BANDS;

/* 4-pozycyjny przelacznik obrotowy: pozycja -> indeks pasma w BANDS[].    */
extern const int ROTARY_BAND_COUNT;
extern const int ROTARY_MAP[];

int bandFindByFreq(uint32_t freqHz);
int bandFindByPos(int pos);

/* Grupy pasm pokazywane na ekranie = sekcje filtru XF-LPF-HF:
 *   20 m (i 17 m) -> "20m-15m"  (14 MHz + 21 MHz)
 *   15 m / 10 m   -> "15m-10m"  (21 MHz + 28 MHz)
 * Zwraca nazwe grupy dla ekranu pasma oraz indeks pasma partnerskiego
 * (-1 = pasmo wystepuje samo, np. 80 m, 40 m, 30 m, 17 m). */
const char* bandGroupLabel(int idx);
int         bandGroupPartner(int idx);
