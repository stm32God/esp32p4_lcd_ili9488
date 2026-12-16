#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"          /* ★ 补上，否则编译报错 */
#include "esp_log.h"
#include "jsn_sr04t.h"
#include "shared.h"
#include "ec11.h"

static const char *TAG = "JSN-SR04T";
 float tank_depth = 0;

static void sr04t_gpio_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << TRIG_PIN),//触发引脚
        .mode         = GPIO_MODE_OUTPUT,
        .pull_up_en   = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));
    gpio_set_level(TRIG_PIN, 0);

    io_conf.pin_bit_mask = (1ULL << ECHO_PIN);
    io_conf.mode         = GPIO_MODE_INPUT;
    io_conf.pull_up_en   = GPIO_PULLUP_DISABLE;   
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.intr_type    = GPIO_INTR_DISABLE;
    ESP_ERROR_CHECK(gpio_config(&io_conf));
}

/** 返回 cm；<0 表示失败 */
static float sr04t_measure_cm(void)
{
    /* 1. 触发脉冲 20us */
    gpio_set_level(TRIG_PIN, 0);
    esp_rom_delay_us(2);
    gpio_set_level(TRIG_PIN, 1);
    esp_rom_delay_us(TRIG_PULSE_US);
    gpio_set_level(TRIG_PIN, 0);

    /* 2. 等 Echo 拉高（带超时） */
    int64_t t0 = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) == 0) {
        if (esp_timer_get_time() - t0 > ECHO_RISE_TIMEOUT) {
            return -1.0f;
        }
    }

    /* 3. 测高电平宽度（带超时） */
    int64_t t_rise = esp_timer_get_time();
    while (gpio_get_level(ECHO_PIN) == 1) {
        if (esp_timer_get_time() - t_rise > ECHO_TIMEOUT_US) {
            return -2.0f;
        }
    }
    int64_t pulse_us = esp_timer_get_time() - t_rise;

    /* 4. 换算：cm = us × 0.0343 / 2 ≈ us / 58.3 */
    float cm = (float)pulse_us * 0.0343f / 2.0f;

    /* 5. ★ 盲区 + 量程判定，超范围一律无效 */
     //   if (cm < MIN_RANGE_CM || cm > MAX_RANGE_CM) {

    if (cm < MIN_RANGE_CM || cm > tank_depth*100) {
        return -3.0f;
    }
    return cm;
}

static void sort_f(float *a, int n)
{
    for (int i = 1; i < n; i++) {
        float k = a[i]; int j = i - 1;
        while (j >= 0 && a[j] > k) { a[j + 1] = a[j]; j--; }
        a[j + 1] = k;
    }
}

/** 5 次采样 → 去最大最小 → 取平均 */
static float sr04t_measure_filtered(void)
{
    float buf[SAMPLE_COUNT];
    int n = 0;
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        float d = sr04t_measure_cm();
        if (d > 0) buf[n++] = d;
        vTaskDelay(pdMS_TO_TICKS(SAMPLE_INTERVAL_MS));
    }
    if (n < 3) return -1.0f;

    sort_f(buf, n);
    float sum = 0; int c = 0;
    for (int i = 1; i < n - 1; i++) { sum += buf[i]; c++; }
    return (c > 0) ? sum / c : buf[0];
}

/* ★ 用独立任务，不要塞在 app_main 的 while(1) 里占主任务栈 */
void sr04t_task(void *arg)
{
    sr04t_gpio_init();
float water_m = 0.0f;
float dist_m = 0.0f;
uint8_t water_percent=0;
    while (1) {
     
 dist_m = sr04t_measure_filtered();
    //  local_data jsn_sr04t_tmp = {0};
    if(xMutex_ec11 != NULL && xSemaphoreTake(xMutex_ec11, pdMS_TO_TICKS(10)) == pdTRUE)
{   
    tank_depth = g_ec11_data.ec11_final_set;//单位为米
   // ESP_LOGI(TAG, "[EC11_READ] tank_depth=%.1f m", tank_depth);
    xSemaphoreGive(xMutex_ec11);
}


       if (dist_m >= MIN_RANGE_CM && dist_m < tank_depth*100){
           // ESP_LOGI(TAG, "Distance: %.1f dist_m", dist_m/100.0f);
                 water_m = tank_depth - dist_m/100.0f;        
          //  ESP_LOGI(TAG, "Distance: %.1f water_m", water_m);
          //  jsn_sr04t_tmp.water_sr04_height = water_m;

// 计算水位百分比
    if(tank_depth > 0)
    {

       water_percent = (water_m / tank_depth )*100.0f;

        // 限幅，防止浮点误差跑出0~100
       // if(jsn_sr04t_tmp.water_percent > 100) jsn_sr04t_tmp.water_percent = 100;
    }

    else
    {
        water_percent = 0;
    }
 //ESP_LOGI(TAG, "tank_depth: %.1f cm", (float)tank_depth);
        } 


        else {
            water_m = 0.0f;
            water_percent = 0;
        }
// ===== 加锁，整体拷贝给 local_data_recv_cmd 指向的内存 =====
        if(xMutex_button != NULL && xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            if(local_data_recv_cmd != NULL) // 必须判空，防野指针死机
            {
                
        local_data_recv_cmd->water_sr04_height = water_m;
        local_data_recv_cmd->water_percent     =  water_percent;
        local_data_recv_cmd->solar_voltage     =  tank_depth;
  //  ESP_LOGI(TAG, "[UPLOAD] solar_voltage=%.1f V", local_data_recv_cmd->solar_voltage);

            }
            xSemaphoreGive(xMutex_button);
        }



    




        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

