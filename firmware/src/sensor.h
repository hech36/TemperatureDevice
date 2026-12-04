/**
 * @file    sensor.h
 * @brief   Sensor abstraction: DS18B20 (1-Wire) or NTC (ADC).
 */
#ifndef __SENSOR_H
#define __SENSOR_H

#include <stdint.h>

#define SENSOR_DS18B20  0
#define SENSOR_NTC      1

/* Active sensor.  Change to SENSOR_DS18B20 if a DS18B20 is fitted. */
#define SENSOR_TYPE     SENSOR_NTC

uint8_t     sensor_init(void);
const char *sensor_name(void);
uint8_t     sensor_read(float *t);

#endif /* __SENSOR_H */
