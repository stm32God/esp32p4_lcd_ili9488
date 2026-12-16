#ifndef __SENSOR_H_
#define	__SENSOR_H_
#include "shared.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"
#include "driver/adc.h"
#include "esp_adc_cal.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"




#define DHT11_PIN           GPIO_NUM_28//温度传感器引脚
// ADC2 CH3 → GPIO52
#define ADC_UNIT        ADC_UNIT_2
#define ADC_CH_SOIL     ADC_CHANNEL_3  // GPIO52 土壤湿度
#define ADC_ATTEN       ADC_ATTEN_DB_12
#define ADC_BITWIDTH    ADC_WIDTH_BIT_12

#define DHT11_OUT(x)         do { x ?                              \
                                     gpio_set_level(DHT11_PIN, 1): \
                                     gpio_set_level(DHT11_PIN, 0); \
                                   } while(0)



void sensor_task(void *arg);
void water_gpio_init(void);
void dht11_reset(void);
uint8_t dht11_check(void);
uint8_t dht11_read_bit(void);
static uint8_t dht11_read_byte(void);
uint8_t dht11_read_data(float *temp, float *humi);
static bool adc2_cali_init(adc_unit_t unit, adc_atten_t atten, adc_cali_handle_t *out_handle);
void adc2_init(void);
static float adc2_read_filter_volt(adc_channel_t ch);
uint8_t water_detect_task(void);






#endif  