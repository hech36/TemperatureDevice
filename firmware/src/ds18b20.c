/**
 * @file    ds18b20.c
 * @brief   1-Wire bit-bang driver for DS18B20.
 */
#include "ds18b20.h"
#include "bsp.h"
#include "stm32f10x_min.h"

static GPIO_TypeDef *s_port = DS18B20_PORT;
static uint8_t       s_pin  = DS18B20_PIN;

/* Candidate pins used by the start-up scan. */
static const struct {
    GPIO_TypeDef *port;
    uint8_t       pin;
} s_cand[] = {
    { GPIOA, 0u },
    { GPIOA, 1u },
    { GPIOB, 0u },
    { GPIOB, 1u },
    { GPIOB, 5u },
    { GPIOB, 6u },
    { GPIOB, 7u }
};

/* ------------------------------------------------------------------ */
static void pin_cfg(uint32_t cfg)
{
    volatile uint32_t *reg;
    uint32_t shift;

    reg   = (s_pin < 8u) ? &s_port->CRL : &s_port->CRH;
    shift = (uint32_t)(s_pin & 7u) * 4u;
    *reg  = (*reg & ~(0xFuL << shift)) | (cfg << shift);
}

static void ow_low(void)
{
    pin_cfg(GPIO_CFG_OUT_PP);
    s_port->BRR = BIT(s_pin);
}

static void ow_release(void)
{
    pin_cfg(GPIO_CFG_IN_PULL);
    s_port->BSRR = BIT(s_pin);      /* pull-up */
}

static uint8_t ow_level(void)
{
    return (s_port->IDR & BIT(s_pin)) ? 1u : 0u;
}

/* ------------------------------------------------------------------ */
static uint8_t ow_reset(void)
{
    uint8_t presence;

    ow_low();
    delay_us(480u);
    ow_release();
    delay_us(70u);
    presence = ow_level() ? 0u : 1u;    /* low = device answered */
    delay_us(410u);
    return presence;
}

static void ow_write_bit(uint8_t b)
{
    if (b) {
        ow_low();
        delay_us(6u);
        ow_release();
        delay_us(64u);
    } else {
        ow_low();
        delay_us(60u);
        ow_release();
        delay_us(10u);
    }
}

static uint8_t ow_read_bit(void)
{
    uint8_t b;

    ow_low();
    delay_us(3u);
    ow_release();
    delay_us(10u);
    b = ow_level();
    delay_us(53u);
    return b;
}

static void ow_write_byte(uint8_t v)
{
    uint8_t i;

    for (i = 0u; i < 8u; i++) {
        ow_write_bit((uint8_t)(v & 0x01u));
        v >>= 1;
    }
}

static uint8_t ow_read_byte(void)
{
    uint8_t i;
    uint8_t v = 0u;

    for (i = 0u; i < 8u; i++) {
        v >>= 1;
        if (ow_read_bit()) {
            v |= 0x80u;
        }
    }
    return v;
}

static uint8_t crc8(const uint8_t *d, uint8_t n)
{
    uint8_t i;
    uint8_t j;
    uint8_t crc = 0u;

    for (i = 0u; i < n; i++) {
        crc ^= d[i];
        for (j = 0u; j < 8u; j++) {
            if (crc & 0x01u) {
                crc = (uint8_t)((crc >> 1) ^ 0x8Cu);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/* Read the scratchpad without a conversion: only real devices answer with a
   valid CRC, which makes this a fast and safe presence test. */
static uint8_t ds_probe(void)
{
    uint8_t sp[9];
    uint8_t i;

    if (!ow_reset()) {
        return 0u;
    }
    ow_write_byte(0xCCu);   /* skip ROM */
    ow_write_byte(0xBEu);   /* read scratchpad */
    for (i = 0u; i < 9u; i++) {
        sp[i] = ow_read_byte();
    }
    return (crc8(sp, 8u) == sp[8]) ? 1u : 0u;
}

/* ------------------------------------------------------------------ */
uint8_t ds_init(void)
{
#if (DS18B20_AUTO_SCAN)
    uint8_t i;

    for (i = 0u; i < (uint8_t)(sizeof(s_cand) / sizeof(s_cand[0])); i++) {
        s_port = s_cand[i].port;
        s_pin  = s_cand[i].pin;

        ow_release();
        delay_us(20u);
        if (!ow_level()) {
            continue;               /* line stuck low: no pull-up, skip */
        }
        if (ds_probe()) {
            return 1u;
        }
    }
#endif
    s_port = DS18B20_PORT;
    s_pin  = DS18B20_PIN;
    return 0u;
}

uint8_t ds_read_temp(float *t)
{
    uint8_t  sp[9];
    uint8_t  i;
    int16_t  raw;
    float    v;

    if (!ow_reset()) {
        return 0u;
    }
    ow_write_byte(0xCCu);   /* skip ROM */
    ow_write_byte(0x44u);   /* start conversion */

    delay_ms(750u);

    if (!ow_reset()) {
        return 0u;
    }
    ow_write_byte(0xCCu);
    ow_write_byte(0xBEu);
    for (i = 0u; i < 9u; i++) {
        sp[i] = ow_read_byte();
    }

    if (crc8(sp, 8u) != sp[8]) {
        return 0u;
    }

    raw = (int16_t)(((uint16_t)sp[1] << 8) | (uint16_t)sp[0]);
    v   = (float)raw * 0.0625f;
    if ((v < -55.0f) || (v > 125.0f)) {
        return 0u;
    }

    *t = v;
    return 1u;
}

void ds_pin_name(char *buf)
{
    buf[0] = 'P';
    buf[1] = (s_port == GPIOB) ? 'B' : 'A';
    buf[2] = (char)('0' + (s_pin % 10u));
    buf[3] = '\0';
}
