/**
 * @file    ntc.h
 * @brief   NTC thermistor (10k, B=3950) on ADC1 channel 8 (PB0).
 *
 *  Wiring: VCC -> 3.3V, GND -> GND, AO -> PB0, DO left open.
 *
 *  NTC_TOPOLOGY describes the divider on the module:
 *      0 : fixed resistor to VCC, NTC to GND  -> AO falls when it gets warm
 *      1 : NTC to VCC, fixed resistor to GND  -> AO rises when it gets warm
 *  If the reported temperature goes the wrong way when you warm the sensor,
 *  flip this value and rebuild.
 */
#ifndef __NTC_H
#define __NTC_H

#include <stdint.h>

#define NTC_TOPOLOGY   0
#define NTC_OFFSET     0.0f     /* one point calibration, degC */

uint8_t  ntc_init(void);
uint8_t  ntc_read(float *t);
uint16_t ntc_last_adc(void);

#endif /* __NTC_H */
