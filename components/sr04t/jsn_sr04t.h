#ifndef __JSN_SR04T_H_
#define __JSN_SR04T_H_
#include "driver/gpio.h"
#include "esp_err.h"
#include "shared.h"
#define TRIG_PIN        GPIO_NUM_26
#define ECHO_PIN        GPIO_NUM_27

#define TRIG_PULSE_US       20      /* V3.0 用 20us 更稳 */
#define ECHO_RISE_TIMEOUT   3000    /* 3ms 内必须响应 */
#define ECHO_TIMEOUT_US     35000   /* ≈6m，覆盖 JSN 的 4.5m */
#define MIN_RANGE_CM        25.0f   /* ★ 盲区 25cm */
//#define MAX_RANGE_CM        450.0f//JSN-SR04T量程
#define SAMPLE_INTERVAL_MS  80      /* 余波衰减，两次触发 ≥60ms */
#define SAMPLE_COUNT        5

static void sr04t_gpio_init(void);
static float sr04t_measure_cm(void);
static void sort_f(float *a, int n);
static float sr04t_measure_filtered(void);
 void sr04t_task(void *arg);




#endif /* JSN_SR04T_H */
