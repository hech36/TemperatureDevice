/**
 * @file    uart.h
 * @brief   USART1 text output and the temperature frame.
 */
#ifndef __UART_H
#define __UART_H

#include <stdint.h>

void uart_send_char(char c);
void uart_send_string(const char *s);
void uart_send_uint(uint16_t v);

/**
 * Send one frame:  $T,33.60,0,0*5A\r\n
 * @param temp  temperature in Celsius
 * @param alm   0 normal, 1 over temperature
 * @param st    0 normal, 2 sensor fault
 */
void uart_send_frame(float temp, uint8_t alm, uint8_t st);

#endif /* __UART_H */
