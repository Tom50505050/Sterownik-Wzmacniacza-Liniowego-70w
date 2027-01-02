#pragma once
#include <stdint.h>

void  ntc_begin();                 /* ADC dla termistora NTC radiatora      */
bool  ntc_read(float *degC);       /* temperatura radiatora [C]; false=brak */
float ntc_lastOhm();               /* ostatni zmierzony opor NTC [ohm]      */
void  ntc_setOffset(float degC);   /* kalibracja: przesuniecie wskazania [C] */
float ntc_offset();                /* aktualna kalibracja [C]               */
