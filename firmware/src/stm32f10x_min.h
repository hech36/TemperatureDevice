/**
 * @file    stm32f10x_min.h
 * @brief   Minimal register definitions for STM32F103C8T6 (Cortex-M3).
 *          Self contained: no SPL / CMSIS header is required.
 */
#ifndef __STM32F10X_MIN_H
#define __STM32F10X_MIN_H

#include <stdint.h>

/* ---------------- RCC ---------------- */
typedef struct {
    volatile uint32_t CR;
    volatile uint32_t CFGR;
    volatile uint32_t CIR;
    volatile uint32_t APB2RSTR;
    volatile uint32_t APB1RSTR;
    volatile uint32_t AHBENR;
    volatile uint32_t APB2ENR;
    volatile uint32_t APB1ENR;
    volatile uint32_t BDCR;
    volatile uint32_t CSR;
} RCC_TypeDef;

/* ---------------- GPIO ---------------- */
typedef struct {
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} GPIO_TypeDef;

/* ---------------- USART ---------------- */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_TypeDef;

/* ---------------- TIM ---------------- */
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
    volatile uint32_t RCR;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CCR3;
    volatile uint32_t CCR4;
    volatile uint32_t BDTR;
    volatile uint32_t DCR;
    volatile uint32_t DMAR;
} TIM_TypeDef;


/* ---------------- ADC ---------------- */
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMPR1;
    volatile uint32_t SMPR2;
    volatile uint32_t JOFR1;
    volatile uint32_t JOFR2;
    volatile uint32_t JOFR3;
    volatile uint32_t JOFR4;
    volatile uint32_t HTR;
    volatile uint32_t LTR;
    volatile uint32_t SQR1;
    volatile uint32_t SQR2;
    volatile uint32_t SQR3;
    volatile uint32_t JSQR;
    volatile uint32_t JDR1;
    volatile uint32_t JDR2;
    volatile uint32_t JDR3;
    volatile uint32_t JDR4;
    volatile uint32_t DR;
} ADC_TypeDef;

/* ---------------- IWDG ---------------- */
typedef struct {
    volatile uint32_t KR;
    volatile uint32_t PR;
    volatile uint32_t RLR;
    volatile uint32_t SR;
} IWDG_TypeDef;

/* ---------------- FLASH ---------------- */
typedef struct {
    volatile uint32_t ACR;
    volatile uint32_t KEYR;
    volatile uint32_t OPTKEYR;
    volatile uint32_t SR;
    volatile uint32_t CR;
    volatile uint32_t AR;
    volatile uint32_t RESERVED;
    volatile uint32_t OBR;
    volatile uint32_t WRPR;
} FLASH_TypeDef;

/* ---------------- SysTick ---------------- */
typedef struct {
    volatile uint32_t CTRL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_TypeDef;

/* ---------------- Base addresses ---------------- */
#define PERIPH_BASE      0x40000000UL
#define APB1PERIPH_BASE  PERIPH_BASE
#define APB2PERIPH_BASE  (PERIPH_BASE + 0x10000UL)
#define AHBPERIPH_BASE   (PERIPH_BASE + 0x20000UL)

#define RCC        ((RCC_TypeDef   *) 0x40021000UL)
#define GPIOA      ((GPIO_TypeDef  *) 0x40010800UL)
#define GPIOB      ((GPIO_TypeDef  *) 0x40010C00UL)
#define GPIOC      ((GPIO_TypeDef  *) 0x40011000UL)
#define USART1     ((USART_TypeDef *) 0x40013800UL)
#define TIM2       ((TIM_TypeDef   *) 0x40000000UL)
#define TIM3       ((TIM_TypeDef   *) 0x40000400UL)
#define IWDG       ((IWDG_TypeDef  *) 0x40003000UL)
#define ADC1       ((ADC_TypeDef   *) 0x40012400UL)
#define FLASH      ((FLASH_TypeDef *) 0x40022000UL)

#define SYSTICK    ((SysTick_TypeDef *) 0xE000E010UL)

#define NVIC_ISER  ((volatile uint32_t *) 0xE000E100UL)
#define NVIC_ICER  ((volatile uint32_t *) 0xE000E180UL)
#define NVIC_IPR   ((volatile uint8_t  *) 0xE000E400UL)
#define SCB_VTOR   (*(volatile uint32_t *) 0xE000ED08UL)

/* ---------------- Common bit helpers ---------------- */
#define BIT(n)            (1UL << (n))

/* RCC_CR */
#define RCC_CR_HSION      BIT(0)
#define RCC_CR_HSERDY     BIT(17)
#define RCC_CR_HSEON      BIT(16)
#define RCC_CR_PLLON      BIT(24)
#define RCC_CR_PLLRDY     BIT(25)

/* RCC_APB2ENR */
#define RCC_APB2EN_AFIO   BIT(0)
#define RCC_APB2EN_IOPA   BIT(2)
#define RCC_APB2EN_IOPB   BIT(3)
#define RCC_APB2EN_USART1 BIT(14)
#define RCC_APB2EN_ADC1   BIT(9)

/* RCC_APB1ENR */
#define RCC_APB1EN_TIM2   BIT(0)
#define RCC_APB1EN_TIM3   BIT(1)

/* GPIO pin configuration values (CNF[1:0] << 2 | MODE[1:0]) */
#define GPIO_CFG_IN_FLOAT 0x4u   /* input floating            */
#define GPIO_CFG_IN_PULL  0x8u   /* input with pull-up/down   */
#define GPIO_CFG_OUT_PP   0x3u   /* output push-pull 50 MHz   */
#define GPIO_CFG_AF_PP    0xBu   /* alternate function PP 50M */

/* USART_SR */
#define USART_SR_TXE      BIT(7)
#define USART_SR_TC       BIT(6)
#define USART_SR_RXNE     BIT(5)

/* IRQ numbers */
#define IRQ_TIM2          28
#define IRQ_TIM3          29
#define IRQ_USART1        37

#endif /* __STM32F10X_MIN_H */
