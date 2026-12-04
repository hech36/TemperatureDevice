/**
 * @file    main.c
 * @brief   Temperature monitor: NTC thermistor + buzzer + USART1 (115200 8N1).
 *
 *  Sensor : KY-013 style NTC module (10k B3950), AO -> PB0 (ADC1_IN8)
 *  Frame  : $T,26.31,0,0*50   (1 Hz, CR LF terminated)
 *      T  : temperature, two decimals, Celsius
 *      ALM: 0 normal, 1 over temperature
 *      ST : 0 normal, 2 sensor fault
 *      CS : XOR of every byte between '$' and '*'
 */
#include "bsp.h"
#include "sensor.h"
#include "uart.h"
#include "app.h"

int main(void)
{
    SystemInit();           /* weak stub, real clock setup below */
    bsp_clock_init();
    bsp_gpio_init();
    bsp_uart_init(115200u);

    bsp_tim2_init();
    bsp_tim3_init();
    bsp_iwdg_init();

    uart_send_string("#BOOT,TempMonitor V1.1\r\n");

    if (sensor_init()) {
        uart_send_string("#SENSOR,");
        uart_send_string(sensor_name());
        uart_send_string("\r\n");
    } else {
        uart_send_string("#SENSOR,NONE\r\n");
    }

    app_init();

    while (1) {
        bsp_iwdg_feed();

        if (g_flag_1s) {
            g_flag_1s = 0u;
            app_task_1s();
        }
    }
}
