/**
 * @file    bsp.h
 * @brief   Board support: clock, GPIO, USART1, TIM2/TIM3, IWDG, delays, buzzer.
 */
#ifndef __BSP_H
#define __BSP_H

#include <stdint.h>

/* System clock in Hz (72 MHz when HSE is present, otherwise 8 MHz HSI). */
extern volatile uint32_t SystemCoreClock;

/* Set by the TIM2 1-second interrupt. */
extern volatile uint8_t g_flag_1s;

/* Buzzer modes. */
#define BUZ_OFF     0
#define BUZ_ALARM   1   /* 500 ms on / 500 ms off */
#define BUZ_FAULT   2   /* 120 ms on / 380 ms off */

void SystemInit(void);              /* called by the startup file, clock set in main */
void bsp_clock_init(void);
void bsp_gpio_init(void);
void bsp_uart_init(uint32_t baud);
void bsp_tim2_init(void);
void bsp_tim3_init(void);
void bsp_iwdg_init(void);
void bsp_adc_init(void);
uint16_t bsp_adc_read(void);
void bsp_iwdg_feed(void);
void bsp_buzzer_mode(uint8_t mode);

void delay_us(uint32_t us);
void delay_ms(uint32_t ms);

#endif /* __BSP_H */
