/**
 * @file    uart.c
 * @brief   USART1 driver + ASCII protocol encoder.
 */
#include "uart.h"
#include "bsp.h"
#include "stm32f10x_min.h"

void uart_send_char(char c)
{
    while ((USART1->SR & USART_SR_TXE) == 0u) {
        /* wait for the data register to be empty */
    }
    USART1->DR = (uint16_t)((uint8_t)c);
}

void uart_send_string(const char *s)
{
    while (*s != '\0') {
        uart_send_char(*s);
        s++;
    }
}

void uart_send_uint(uint16_t v)
{
    char    b[6];
    uint8_t n = 0u;

    if (v == 0u) {
        uart_send_char('0');
        return;
    }
    while (v > 0u) {
        b[n++] = (char)('0' + (v % 10u));
        v = (uint16_t)(v / 10u);
    }
    while (n > 0u) {
        uart_send_char(b[--n]);
    }
}

static char hex_char(uint8_t v)
{
    v &= 0x0Fu;
    return (char)((v < 10u) ? ('0' + v) : ('A' + (v - 10u)));
}

void uart_send_frame(float temp, uint8_t alm, uint8_t st)
{
    char     pay[24];
    uint8_t  n = 0u;
    uint8_t  i;
    uint8_t  cs = 0u;
    int32_t  v;
    uint32_t ip;
    uint32_t fp;
    char     tmp[8];
    uint8_t  k;

    /* T,<temp>,<alm>,<st> */
    pay[n++] = 'T';
    pay[n++] = ',';

    v = (int32_t)(temp * 100.0f + ((temp >= 0.0f) ? 0.5f : -0.5f));
    if (v < 0) {
        pay[n++] = '-';
        v = -v;
    }
    ip = (uint32_t)v / 100u;
    fp = (uint32_t)v % 100u;

    k = 0u;
    if (ip == 0u) {
        tmp[k++] = '0';
    }
    while (ip > 0u) {
        tmp[k++] = (char)('0' + (ip % 10u));
        ip /= 10u;
    }
    while (k > 0u) {
        pay[n++] = tmp[--k];
    }
    pay[n++] = '.';
    pay[n++] = (char)('0' + (fp / 10u));
    pay[n++] = (char)('0' + (fp % 10u));
    pay[n++] = ',';
    pay[n++] = (char)('0' + (alm % 10u));
    pay[n++] = ',';
    pay[n++] = (char)('0' + (st % 10u));

    for (i = 0u; i < n; i++) {
        cs ^= (uint8_t)pay[i];
    }

    uart_send_char('$');
    for (i = 0u; i < n; i++) {
        uart_send_char(pay[i]);
    }
    uart_send_char('*');
    uart_send_char(hex_char((uint8_t)(cs >> 4)));
    uart_send_char(hex_char(cs));
    uart_send_char('\r');
    uart_send_char('\n');
}
