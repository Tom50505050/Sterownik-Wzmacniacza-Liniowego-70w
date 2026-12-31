#include "bands.h"

/* Kolejnosc pasm (od 80 m do 10 m) ustala takze kolejnosc wyswietlania.
 *
 * filterIdx : numer filtru na plytce XF-LPF-HF (zlacze 5-pin, od dolu):
 *               pin 1 / F0 = 80 m
 *               pin 2 / F1 = 40 m
 *               pin 3 / F2 = 20/17 m
 *               pin 4 / F3 = 15/10 m
 *               pin 5      = GND
 *             Brak filtra 30 m -> pasmo 30 m uzywa F2 (20/17 m); ten filtr
 *             przepuszcza 10,1 MHz, ale slabo tlumi jego harmoniczne.
 *
 * rsPos : pozycja RS16 (0..15) zwiazana z pasmem. Przy automatycznym trybie
 *         wlasnie na ta pozycje obraca sie silniczek. */
const Band BANDS[] = {
    { "80m",  3500000,  3800000,  0, 0 },   /* IARU Reg. 1 (Reg. 2: 3,5-4,0) */
    { "40m",  7000000,  7200000,  1, 1 },   /* IARU Reg. 1 (Reg. 2: 7,0-7,3) */
    { "30m", 10100000, 10150000,  2, 2 },   /* brak F30: wspolny z 20/17 */
    { "20m", 14000000, 14350000,  3, 2 },
    { "17m", 18068000, 18168000,  4, 2 },
    { "15m", 21000000, 21450000,  5, 3 },
    { "10m", 28000000, 29700000,  6, 3 },
};

const int NUM_BANDS = sizeof(BANDS) / sizeof(BANDS[0]);

/* Pozycje 4-pozycyjnej rotki -> pasma = wprost 4 filtry XF-LPF-HF:
 *   poz. 0 -> 80 m (F0)    poz. 1 -> 40 m (F1)
 *   poz. 2 -> 20/17 m (F2, takze 30 m)   poz. 3 -> 15/10 m (F3)
 * (indeksy w BANDS[]: 0=80m, 1=40m, 2=30m, 3=20m, 4=17m, 5=15m, 6=10m) */
const int ROTARY_BAND_COUNT = 4;
const int ROTARY_MAP[ROTARY_BAND_COUNT] = { 0, 1, 3, 5 };

/* Tolerancja detekcji: radio moze nadawac nieco poza krawedzia pasma
 * (np. G90 po odblokowaniu 3,80-4,00 MHz) - filtr i tak ma byc wlaczony. */
static const uint32_t DET_TOL_HZ = 100000UL;

int bandFindByFreq(uint32_t f) {
    for (int i = 0; i < NUM_BANDS; ++i)
        if (f + DET_TOL_HZ >= BANDS[i].loHz &&
            f <= BANDS[i].hiHz + DET_TOL_HZ) return i;
    return -1;
}

int bandFindByPos(int pos) {
    for (int i = 0; i < NUM_BANDS; ++i)
        if ((int)BANDS[i].rsPos == pos) return i;
    return -1;
}

/* --- grupy wyswietlane na ekranie (sekcje filtru) ------------------------- */
const char* bandGroupLabel(int idx) {
    switch (idx) {
        case 3: case 4: return "20m-17m"; /* 20 m, 17 m (F2 = 20/17 m) */
        case 5: case 6: return "15m-10m"; /* 15 m, 10 m (F3 = 15/10 m) */
        default: return (idx >= 0 && idx < NUM_BANDS) ? BANDS[idx].name : "--";
    }
}

int bandGroupPartner(int idx) {
    switch (idx) {
        case 3: return 4;   /* 20 m <-> 17 m */
        case 4: return 3;
        case 5: return 6;   /* 15 m <-> 10 m */
        case 6: return 5;
        default: return -1;
    }
}
