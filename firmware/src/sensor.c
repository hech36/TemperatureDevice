/**
 * @file    sensor.c
 * @brief   Selects the active temperature sensor at compile time.
 */
#include "sensor.h"

#if (SENSOR_TYPE == SENSOR_NTC)
#include "ntc.h"
#else
#include "ds18b20.h"
#endif

static char s_name[12];

uint8_t sensor_init(void)
{
#if (SENSOR_TYPE == SENSOR_NTC)
    s_name[0] = 'P';
    s_name[1] = 'B';
    s_name[2] = '0';
    s_name[3] = '\0';
    return ntc_init();
#else
    uint8_t ok = ds_init();
    ds_pin_name(s_name);
    return ok;
#endif
}

const char *sensor_name(void)
{
    return s_name;
}

uint8_t sensor_read(float *t)
{
#if (SENSOR_TYPE == SENSOR_NTC)
    return ntc_read(t);
#else
    return ds_read_temp(t);
#endif
}
