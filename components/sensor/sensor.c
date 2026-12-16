#include "sensor.h"
#include "sensor.h"
#include "driver/gpio.h"
#include "driver/adc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_rom_sys.h"
#include "esp_log.h"
#include "driver/adc.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include <string.h>
#include "ui_watertank.h"
#include "esp_timer.h"
#include "esp_rom_sys.h"
#include "space.h"
static const char* TAG = "SENSOR";
static adc_oneshot_unit_handle_t adc2_handle;
static adc_cali_handle_t adc2_cali_handle = NULL;
    float raw_temp = 0;
    float raw_humi = 0;
    int voltage_mv=0;
void water_gpio_init(void)
{
/**************************
 * @brief 初始化DHT11引脚
 * @param none
 * @return none
 * ********************/
    gpio_config_t gpio_init_struct;
    gpio_init_struct.intr_type = GPIO_INTR_DISABLE;             /* 失能引脚中断 */
    gpio_init_struct.mode = GPIO_MODE_INPUT_OUTPUT_OD;          /* 开漏模式的输入和输出 */
    gpio_init_struct.pull_up_en = GPIO_PULLUP_ENABLE;           /* 使能上拉 */
    gpio_init_struct.pull_down_en = GPIO_PULLDOWN_DISABLE;      /* 失能下拉 */
    gpio_init_struct.pin_bit_mask = 1ull << DHT11_PIN;  /* 设置的引脚的位掩码 */
    gpio_config(&gpio_init_struct);                             /* 配置DHT11引脚 */

    dht11_reset();//重置DHT11传感器
    adc2_init();//初始化ADC2
  //  boot_screen_update(15, "water_gpio_init ok...");
   // vTaskDelay(pdMS_TO_TICKS(1500));
}
/**
 * @brief 水位检测任务
 * @param none
 * @return none
 * @note  水位检测任务，用于检测水位并更新水位变量
 *  @note  超声波传感器
 */

//检测水位任务
uint8_t water_detect_task(void)
{
    uint8_t u=50;
    return u;
}





/***
 * @复位代码
 * @brief 重置DHT11传感器
 * @param none
 * @return none
 * */
void dht11_reset(void){

  DHT11_OUT(0);            /* 拉低DQ */
    esp_rom_delay_us(25000);    /* 拉低至少18ms */
    DHT11_OUT(1);            /* DQ=1 */ 
    esp_rom_delay_us(30);       /* 主机拉高10~35us */
}
/**
 * @brief       等待DHT11的回应
 * @param       无
 * @retval      0,DHT11正常; 1,DHT11异常/不存在
 */
uint8_t dht11_check(void)
{
    uint8_t retry = 0;
    uint8_t rval = 0;

    while (gpio_get_level(DHT11_PIN) && retry < 100)      /* DHT11会拉低40~80us */
    {
        retry++;
        esp_rom_delay_us(1);
    }

    if (retry >= 100)
    {
        rval = 1;
    }
    else
    {
        retry = 0;
 while (!gpio_get_level(DHT11_PIN) && retry < 100) /* DHT11拉低后会再次拉高87us */
        {
            retry++;
            esp_rom_delay_us(1);
        }
        
        if (retry >= 100)
        {
            rval = 1;
        }
    }
    
    return rval;
}

/**
 * @brief       从DHT11读取一个位
 * @param       无
 * @retval      读取到的位值: 0 / 1
 */
uint8_t dht11_read_bit(void)
{
    uint8_t retry = 0;

    while (gpio_get_level(DHT11_PIN) && retry < 100)  /* 等待变为低电平 */
    {
        retry++;
        esp_rom_delay_us(1);
    }

    retry = 0;

    while (!gpio_get_level(DHT11_PIN) && retry < 100) /* 等待变高电平 */
    {
        retry++;
        esp_rom_delay_us(1);
    }

    esp_rom_delay_us(40);               /* 等待40us */
 if (gpio_get_level(DHT11_PIN))                     /* 根据引脚状态返回 bit */
    {
        return 1;
    }
    else 
    {
        return 0;
    }
}
/**
 * @brief       从DHT11读取一个字节
 * @param       无
 * @retval      data：读到的数据
 */
static uint8_t dht11_read_byte(void)
{
    uint8_t i, data = 0;

    for (i = 0; i < 8; i++)         /* 循环读取8位数据 */
    {
        data <<= 1;                 /* 高位数据先输出, 先左移一位 */
        data |= dht11_read_bit();   /* 读取1bit数据 */
    }

    return data;
}
/**
 * @brief       从DHT11读取一次数据(温度和湿度的整数部分)
 * @param       temp: 温度值(范围:-20~60°)(放大10倍)
 * @param       humi: 湿度值(范围:5%~95%)(放大10倍)
 * @retval      0, 正常; 1, 失败
 */
uint8_t dht11_read_data(float *temp, float *humi)
{// dht11_read_data(&raw_temp, &raw_humi);
    uint8_t buf[5];
    uint8_t i;
    dht11_reset();

    if (dht11_check() == 0)
    {
        for (i = 0; i < 5; i++) /* 读取40位数据 buf[0]湿度高8位 buf[1]湿度低8位 buf[2]温度高8位 buf[3]温度低8位 */
        {
            buf[i] = dht11_read_byte();
        }

        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4])  /* 数据校验正确 */
        {
            raw_humi = buf[0] * 10 + buf[1];    			/* 获取湿度数据 */

            if (buf[3] & 0x80)        
          {
                raw_temp = buf[2] * 10 + (buf[3] & 0x7F);
                raw_temp = -raw_temp;
            }
            else
            {
                raw_temp = buf[2] * 10 + buf[3];  			/* 温度数据 */
            }

            *humi = raw_humi;
            *temp = raw_temp;
           // g_temperature=raw_temp/10;
           // printf("temp = %f,humidity = %f\r\n",raw_humi /10,raw_temp/10);
        }
    }
    else
    {
        return 1;
    }
    
    return 0;
}
/**
 * @brief       初始化ADC校准
 * @param       unit: ADC单元
 * @param       atten: ADC增益
 * @param       out_handle: 输出校准句柄
 * @retval      true, 成功; false, 失败
 */
static bool adc2_cali_init(adc_unit_t unit, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id = unit,
        .atten = atten,
        .bitwidth = ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cali_cfg, out_handle));
    return true;
}
/**
 * @brief       初始化ADC2
 * @param       无
 * @retval      无
 * 
 * 
 * 
 */
void adc2_init(void)
{
    adc_oneshot_unit_init_cfg_t init_cfg = {
        .unit_id = ADC_UNIT,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_cfg, &adc2_handle));

    adc_oneshot_chan_cfg_t chan_cfg = {
        .atten = ADC_ATTEN,
        .bitwidth = ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc2_handle, ADC_CH_SOIL, &chan_cfg));

    adc2_cali_init(ADC_UNIT, ADC_ATTEN, &adc2_cali_handle);
}
/**
 * @brief       读取ADC2通道电压
 * @param       ch: ADC通道
 * @retval      电压值(单位:伏特(V))
 */
static float adc2_read_filter_volt(adc_channel_t ch)
{
    int raw_sum = 0;
    int raw;
    for(int i = 0; i < 8; i++)
    {
        ESP_ERROR_CHECK(adc_oneshot_read(adc2_handle, ch, &raw));
        raw_sum += raw;
    }
    raw = raw_sum / 8;
   // int voltage_mv;
   // ESP_ERROR_CHECK(adc_cali_raw_to_voltage(adc2_cali_handle, raw, &voltage_mv));
    return voltage_mv / 1000.0f;
}
/********************
 * @brief       传感器任务
 * @param       无
 * @retval      无
 * @note        传感器任务，用于采集传感器数据
 * @details     传感器任务，用于采集传感器数据，包括温度、湿度、土壤湿度、电池电压、太阳能电压等
 * @warning     数据共享，需要在任务之间同步数据
 ****************/
void sensor_task(void *arg){   
    xMutex_button = xSemaphoreCreateMutex();
    if(xMutex_button == NULL)
    {
        ESP_LOGE(TAG, "mutex create failed");
        vTaskDelete(NULL);
    }
    sensor_data_t send_data = {0};// 初始化结构体数据
        while (1)
        {   
            float real_volt=adc2_read_filter_volt(ADC_CH_SOIL);//读取土壤湿度（V）
            dht11_read_data(&raw_temp, &raw_humi);
            float  real_temp=raw_temp/10;//环境温度（℃）
            float real_humi=raw_humi/10;//环境湿度（%）
            float real_moisture=raw_humi/10;//土壤湿度（%）           
if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
{
local_data_recv_cmd->temp = real_temp;//环境温度（℃）
local_data_recv_cmd->hum = real_humi;//环境湿度（%）
local_data_recv_cmd->soil_moisture = real_moisture;//土壤湿度（%） 
local_data_recv_cmd->bat_voltage = real_volt;//电池电压
xSemaphoreGive(xMutex_button);
        }
vTaskDelay(pdMS_TO_TICKS(100));
            }
}


