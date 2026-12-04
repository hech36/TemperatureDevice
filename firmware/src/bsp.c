/**
 * @file    bsp.c
 * @brief   Board support implementation (bare metal, register level).
 *
 *  Clock : HSE 8 MHz * 9 = 72 MHz, APB1 = 36 MHz, APB2 = 72 MHz
 *  TIM2  : 1 s interrupt, sampling tick
 *  TIM3  : 250 us interrupt, 2 kHz buzzer carrier + 10 ms slow tick
 */
#include "bsp.h"
#include "stm32f10x_min.h"

volatile uint32_t SystemCoreClock = 8000000u;
volatile uint8_t  g_flag_1s = 0;

static volatile uint8_t  s_buz_mode = BUZ_OFF;
static volatile uint8_t  s_beep_on  = 0;
static volatile uint16_t s_beep_ms  = 0;
static volatile uint16_t s_t3_cnt   = 0;

/* ------------------------------------------------------------------ */
void SystemInit(void)
{
    /* Nothing here: the clock is configured explicitly in main().
       Keeping this empty avoids touching RAM before __main copies .data. */
}

static void gpio_cfg(GPIO_TypeDef *port, uint8_t pin, uint32_t cfg)
{
    volatile uint32_t *reg;
    uint32_t shift;

    reg   = (pin < 8u) ? &port->CRL : &port->CRH;
    shift = (uint32_t)(pin & 7u) * 4u;
    *reg  = (*reg & ~(0xFuL << shift)) | (cfg << shift);
}

void bsp_clock_init(void)
{
    uint32_t timeout;

    /* 1. Try HSE (8 MHz crystal). */
    RCC->CR |= RCC_CR_HSEON;
    timeout = 0x30000u;
    while (((RCC->CR & RCC_CR_HSERDY) == 0u) && (--timeout != 0u)) {
        /* wait */
    }

    if (timeout == 0u) {
        /* No crystal: stay on HSI 8 MHz, /1 bus. */
        RCC->CFGR = 0x00000000u;
        while ((RCC->CFGR & 0x0Cu) != 0x00u) {
            /* wait until SWS = HSI */
        }
        SystemCoreClock = 8000000u;
        return;
    }

    /* 2. Flash: 2 wait states + prefetch, required above 48 MHz. */
    FLASH->ACR = 0x12u;     /* LATENCY=2, PRFTBE=1 */

    /* 3. Bus prescalers and PLL: HSE * 9 = 72 MHz, APB1 / 2. */
    RCC->CFGR = (0u << 0)       /* SW   = HSI (temporary)   */
              | (0u << 4)       /* HPRE = /1                */
              | (4u << 8)       /* PPRE1 = /2  (36 MHz)     */
              | (0u << 11)      /* PPRE2 = /1  (72 MHz)     */
              | (2u << 14)      /* ADCPRE = /6 (12 MHz)     */
              | (1u << 16)      /* PLLSRC = HSE             */
              | (7u << 18);     /* PLLMUL = x9              */

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u) {
        /* wait */
    }

    /* 4. Switch system clock to PLL. */
    RCC->CFGR = (RCC->CFGR & ~0x3u) | 0x2u;
    while ((RCC->CFGR & 0x0Cu) != 0x08u) {
        /* wait until SWS = PLL */
    }

    SystemCoreClock = 72000000u;
}

void bsp_gpio_init(void)
{
    RCC->APB2ENR |= RCC_APB2EN_IOPA | RCC_APB2EN_IOPB;

    /* PA9  : USART1_TX, alternate function push-pull */
    gpio_cfg(GPIOA, 9u, GPIO_CFG_AF_PP);
    /* PA10 : USART1_RX, floating input */
    gpio_cfg(GPIOA, 10u, GPIO_CFG_IN_FLOAT);

    /* PB12 : buzzer, push-pull output.
       The on-board driver is active low, so the idle level must be HIGH
       (transistor off).  Toggling this pin generates the 2 kHz square wave. */
    GPIOB->BSRR = BIT(12);
    gpio_cfg(GPIOB, 12u, GPIO_CFG_OUT_PP);
}

void bsp_uart_init(uint32_t baud)
{
    RCC->APB2ENR |= RCC_APB2EN_USART1;

    /* BRR = fCK / baud, oversampling 16. 72 MHz / 115200 = 625. */
    USART1->BRR = (uint16_t)((SystemCoreClock + (baud / 2u)) / baud);
    USART1->CR1 = BIT(13) | BIT(3) | BIT(2);   /* UE | TE | RE */
}

void bsp_tim2_init(void)
{
    RCC->APB1ENR |= RCC_APB1EN_TIM2;

    TIM2->PSC = (uint16_t)((SystemCoreClock / 10000u) - 1u);  /* 10 kHz */
    TIM2->ARR = 9999u;                                        /* 1 s    */
    TIM2->CNT = 0u;
    TIM2->DIER = BIT(0);                                      /* UIE    */
    TIM2->SR = 0u;

    NVIC_IPR[IRQ_TIM2] = 0x40u;                               /* preempt 1 */
    NVIC_ISER[0] |= BIT(IRQ_TIM2);

    TIM2->CR1 |= BIT(0);                                      /* CEN    */
}

void bsp_tim3_init(void)
{
    RCC->APB1ENR |= RCC_APB1EN_TIM3;

    TIM3->PSC = (uint16_t)((SystemCoreClock / 1000000u) - 1u); /* 1 MHz  */
    TIM3->ARR = 249u;                                          /* 250 us */
    TIM3->CNT = 0u;
    TIM3->DIER = BIT(0);
    TIM3->SR = 0u;

    NVIC_IPR[IRQ_TIM3] = 0x00u;                                /* preempt 0 */
    NVIC_ISER[0] |= BIT(IRQ_TIM3);

    TIM3->CR1 |= BIT(0);
}

void bsp_iwdg_init(void)
{
    IWDG->KR  = 0x5555u;    /* unlock PR / RLR */
    IWDG->PR  = 4u;         /* LSI / 64 = 625 Hz */
    IWDG->RLR = 1250u;      /* 1250 / 625 Hz = 2 s */
    IWDG->KR  = 0xAAAAu;    /* reload */
    IWDG->KR  = 0xCCCCu;    /* start  */
}

void bsp_iwdg_feed(void)
{
    IWDG->KR = 0xAAAAu;
}

void bsp_buzzer_mode(uint8_t mode)
{
    if (mode != s_buz_mode) {
        s_buz_mode = mode;
        s_beep_on  = 0;
        s_beep_ms  = 0;
    }
}

void delay_us(uint32_t us)
{
    uint32_t i;
    uint32_t load = (SystemCoreClock / 1000000u) - 1u;

    for (i = 0u; i < us; i++) {
        SYSTICK->LOAD = load;
        SYSTICK->VAL  = 0u;
        SYSTICK->CTRL = 0x5u;                 /* core clock, enable, no IRQ */
        while ((SYSTICK->CTRL & BIT(16)) == 0u) {
            /* wait */
        }
    }
    SYSTICK->CTRL = 0u;
    SYSTICK->VAL  = 0u;
}

void delay_ms(uint32_t ms)
{
    uint32_t i;

    for (i = 0u; i < ms; i++) {
        delay_us(1000u);
        bsp_iwdg_feed();
    }
}


/* ------------------------------------------------------------------ */
/*  ADC1 channel 8 (PB0), continuous conversion, 12 bit               */
/* ------------------------------------------------------------------ */
void bsp_adc_init(void)
{
    RCC->APB2ENR |= RCC_APB2EN_ADC1;

    /* PB0 : analog input (CNF = 00, MODE = 00) */
    gpio_cfg(GPIOB, 0u, 0x0u);

    ADC1->CR1 = 0u;
    ADC1->CR2 = BIT(0);                 /* ADON, wake up */
    delay_us(2u);

    ADC1->CR2 |= BIT(3);                /* RSTCAL */
    while (ADC1->CR2 & BIT(3)) {
    }
    ADC1->CR2 |= BIT(2);                /* CAL */
    while (ADC1->CR2 & BIT(2)) {
    }

    ADC1->SMPR2 = (7uL << 24);          /* ch8: 239.5 cycles */
    ADC1->SQR1  = 0u;                   /* one conversion    */
    ADC1->SQR3  = 8u;                   /* first = ch8 (PB0) */

    /* software trigger, continuous mode, start */
    ADC1->CR2 |= (7uL << 17) | BIT(20) | BIT(1) | BIT(22);
    delay_us(100u);
}

uint16_t bsp_adc_read(void)
{
    uint32_t guard = 200000u;

    while (((ADC1->SR & BIT(1)) == 0u) && (--guard != 0u)) {
    }
    return (uint16_t)(ADC1->DR & 0x0FFFu);
}

/* ------------------------------------------------------------------ */
void TIM2_IRQHandler(void)
{
    TIM2->SR = 0u;
    g_flag_1s = 1u;
}

void TIM3_IRQHandler(void)
{
    uint16_t on_ms;
    uint16_t off_ms;

    TIM3->SR = 0u;

    /* 250 us tick: toggle PB12 -> 2 kHz square wave for the passive buzzer */
    if ((s_buz_mode != BUZ_OFF) && s_beep_on) {
        GPIOB->ODR ^= BIT(12);
    } else {
        GPIOB->BSRR = BIT(12);      /* idle HIGH = driver off */
    }

    /* 10 ms slow tick: buzzer envelope */
    s_t3_cnt++;
    if (s_t3_cnt >= 40u) {
        s_t3_cnt = 0u;

        if (s_buz_mode == BUZ_OFF) {
            s_beep_on = 0u;
            s_beep_ms = 0u;
        } else {
            on_ms  = (s_buz_mode == BUZ_FAULT) ? 120u : 500u;
            off_ms = (s_buz_mode == BUZ_FAULT) ? 380u : 500u;

            s_beep_ms += 10u;
            if (s_beep_on) {
                if (s_beep_ms >= on_ms) {
                    s_beep_on = 0u;
                    s_beep_ms = 0u;
                }
            } else {
                if (s_beep_ms >= off_ms) {
                    s_beep_on = 1u;
                    s_beep_ms = 0u;
                }
            }
        }
    }
}
