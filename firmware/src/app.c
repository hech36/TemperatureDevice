/**
 * @file    app.c
 * @brief   Filter + alarm state machine + 1 Hz reporting.
 *
 *  Alarm : enter at 40.0 C for 2 samples, leave at 39.5 C for 5 samples.
 *  Fault : 3 consecutive read failures.
 */
#include "app.h"
#include "bsp.h"
#include "sensor.h"
#include "ntc.h"
#include "uart.h"

#define TEMP_HIGH      40.0f
#define TEMP_LOW       39.5f
#define N_ENTER        2u
#define N_LEAVE        5u
#define N_FAULT        3u

#define FILTER_LEN     3u
#define JUMP_LIMIT     2.0f     /* reject a single jump larger than this */

static float   s_hist[FILTER_LEN];
static uint8_t s_hn;            /* number of stored samples, 0..3 */
static uint8_t s_hidx;          /* next write position            */
static float   s_last;
static uint8_t s_has_last;
static uint8_t s_jump;

static uint8_t s_over;
static uint8_t s_under;
static uint8_t s_fail;
static uint8_t s_dbg;

static uint8_t s_alarm;
static uint8_t s_fault;
static float   s_temp;

void app_init(void)
{
    s_hn = 0u;
    s_hidx = 0u;
    s_has_last = 0u;
    s_jump = 0u;
    s_over = 0u;
    s_under = 0u;
    s_fail = 0u;
    s_alarm = 0u;
    s_fault = 0u;
    s_temp = 0.0f;

    bsp_buzzer_mode(BUZ_OFF);
}

static void filter_add(float t)
{
    if (s_has_last) {
        float d = t - s_last;
        if ((d > JUMP_LIMIT) || (d < -JUMP_LIMIT)) {
            s_jump++;
            if (s_jump < 3u) {
                return;             /* discard the outlier */
            }
            s_hn = 0u;              /* three jumps in a row: restart */
            s_jump = 0u;
        } else {
            s_jump = 0u;
        }
    }

    s_hist[s_hidx] = t;
    s_hidx = (uint8_t)((s_hidx + 1u) % FILTER_LEN);
    if (s_hn < FILTER_LEN) {
        s_hn++;
    }
    s_last = t;
    s_has_last = 1u;
}

static float filter_avg(void)
{
    float   sum = 0.0f;
    uint8_t i;
    uint8_t idx;

    if (s_hn == 0u) {
        return 0.0f;
    }
    idx = (uint8_t)((s_hidx + FILTER_LEN - s_hn) % FILTER_LEN);
    for (i = 0u; i < s_hn; i++) {
        sum += s_hist[(idx + i) % FILTER_LEN];
    }
    return sum / (float)s_hn;
}

static void alarm_eval(float t)
{
    if (!s_alarm) {
        if (t >= TEMP_HIGH) {
            s_over++;
            if (s_over >= N_ENTER) {
                s_alarm = 1u;
                s_over = 0u;
                s_under = 0u;
            }
        } else {
            s_over = 0u;
        }
    } else {
        if (t <= TEMP_LOW) {
            s_under++;
            if (s_under >= N_LEAVE) {
                s_alarm = 0u;
                s_under = 0u;
                s_over = 0u;
            }
        } else {
            s_under = 0u;
        }
    }
}

void app_task_1s(void)
{
    float t;

    bsp_iwdg_feed();

    if (sensor_read(&t)) {
        s_fail = 0u;
        if (s_fault) {
            s_fault = 0u;
        }
        filter_add(t);
        s_temp = filter_avg();
        alarm_eval(s_temp);
    } else {
        if (s_fail < 255u) {
            s_fail++;
        }
        if (s_fail >= N_FAULT) {
            s_fault = 1u;
            s_alarm = 0u;
            s_over = 0u;
            s_under = 0u;
        }
    }

    bsp_iwdg_feed();

    uart_send_frame(s_temp, s_alarm, s_fault ? 2u : 0u);

#if (SENSOR_TYPE == SENSOR_NTC)
    /* every 5 s: raw ADC value, useful for calibration (PC ignores # lines) */
    if (++s_dbg >= 5u) {
        s_dbg = 0u;
        uart_send_string("#RAW,");
        uart_send_uint(ntc_last_adc());
        uart_send_string("\r\n");
    }
#endif

    if (s_fault) {
        bsp_buzzer_mode(BUZ_FAULT);
    } else if (s_alarm) {
        bsp_buzzer_mode(BUZ_ALARM);
    } else {
        bsp_buzzer_mode(BUZ_OFF);
    }
}
