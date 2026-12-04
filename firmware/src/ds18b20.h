/**
 * @file    ds18b20.h
 * @brief   DS18B20 1-Wire temperature sensor.
 *
 * The pin is discovered at start-up by probing the common sensor pins of the
 * development board.  If nothing answers, the compile-time default is kept so
 * that the device reports a sensor fault instead of a wrong temperature.
 */
#ifndef __DS18B20_H
#define __DS18B20_H

#include <stdint.h>

/* Compile-time default (used if the scan finds nothing). */
#define DS18B20_PORT   GPIOA
#define DS18B20_PIN    0

/* 1 = probe PA0/PA1/PB0/PB1/PB5/PB6/PB7 at start-up, 0 = use the default. */
#define DS18B20_AUTO_SCAN  1

/**
 * Bind the sensor pin.
 * @return 1 when a device answered and its scratchpad CRC was valid.
 */
uint8_t ds_init(void);

/**
 * Start a conversion, wait 750 ms and read the result.
 * @return 1 on success, 0 when the sensor is missing or the CRC failed.
 */
uint8_t ds_read_temp(float *t);

/** Write the active pin as text, e.g. "PA0" (buffer >= 4 bytes). */
void ds_pin_name(char *buf);

#endif /* __DS18B20_H */
