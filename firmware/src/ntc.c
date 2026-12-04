/**
 * @file    ntc.c
 * @brief   NTC 10k B3950 conversion from the ADC reading.
 *
 *  Beta equation:  R = R0 * exp(B * (1/T - 1/T0))
 *                  T = 1 / (1/T0 + ln(R/R0) / B)
 */
#include "ntc.h"
#include "bsp.h"
#include <math.h>

#define NTC_R0       10000.0f     /* 10 k at 25 C       */
#define NTC_B        3950.0f      /* B25/50             */
#define NTC_T0       298.15f      /* 25 C in Kelvin     */
#define NTC_FULL     4095.0f      /* 12 bit ADC full    */

static uint16_t s_adc;

uint8_t ntc_init(void)
{
    bsp_adc_init();
    return 1u;
}

uint8_t ntc_read(float *t)
{
    float adc;
    float r;
    float temp;

    s_adc = bsp_adc_read();
    adc = (float)s_adc;

    /* open / short detection */
    if ((adc < 5.0f) || (adc > (NTC_FULL - 5.0f))) {
        return 0u;
    }

#if (NTC_TOPOLOGY == 0)
    r = NTC_R0 * adc / (NTC_FULL - adc);
#else
    r = NTC_R0 * (NTC_FULL - adc) / adc;
#endif

    if (r <= 1.0f) {
        return 0u;
    }

    temp = 1.0f / (1.0f / NTC_T0 + logf(r / NTC_R0) / NTC_B) - 273.15f;

    if ((temp < -40.0f) || (temp > 125.0f)) {
        return 0u;
    }

    *t = temp + NTC_OFFSET;
    return 1u;
}

uint16_t ntc_last_adc(void)
{
    return s_adc;
}
