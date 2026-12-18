#include "sys.h"
#include <stdio.h>
#include <inttypes.h>
#include "esp_random.h"
#include "esp_system.h"
#include "cJSON.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "ui_watertank.h"
#include "freertos/task.h"
#include <stdio.h>
#include "shared.h"
#include "sensor.h"
#include "uart.h"
#include "upload.h"
#include "key_ctrl.h"
#include "ec11.h"
#include "nvs_flash.h"
#include "jsn_sr04t.h"
#include "lvgl.h"
#include "esp_log.h"
#include <stdarg.h>
#include <string.h>
#include "space.h"
static uint32_t start_tick = 0;
#define REBOOT_INTERVAL_MS (6 * 60 * 60 * 1000)  //6小时
static void lvgl_handler_task(void *arg);
#define LVGL_TICK_PERIOD_MS 2
void core_test_task(void *arg);
static const char *TAG = "CORE_TEST";
void app_main(void)
{ 
   // TaskHandle_t h_task0 = NULL;
   // TaskHandle_t h_task1 = NULL;
   // TaskHandle_t h_task_none = NULL;
    start_tick = xTaskGetTickCount();
    nvs_flash_init();
    shared_data_init();// 初始化共享数据结构体5
    uart_dtu_init();//10
    water_gpio_init();//15
    display_brightness_init();//20 25
    initialize_spi();//30
    initialize_display();//35
    initialize_lvgl();  //40
  //  lvgl_sem = xSemaphoreCreateMutex();  // 创建互斥信号量
    display_brightness_set(200);//设置背光为100%
   // init_upload();
    xTaskCreatePinnedToCore(lvgl_handler_task,       "task_lvgl",        12288,  NULL, 2,NULL, 0);  
    xTaskCreatePinnedToCore(ui_screen_switch_task,   "task_swit",        3072,   NULL, 1,NULL, 0);
    xTaskCreatePinnedToCore(task_collect_tasklist,   "task_coll",        4096,   NULL, 1,NULL, 0);
    boot_screen_create();
    vTaskDelay(pdMS_TO_TICKS(100));

    boot_screen_update(5, "mutex init ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(10, "uart dtu init ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(15, "water gpio init ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(20, "display brightness init ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(25, "initialize spi ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(30, "initialize lvgl ok...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(35, "Init Hardware...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(50, "Load Config...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(60, "Sensor Ready...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(85, "Prepare UI...");
    vTaskDelay(pdMS_TO_TICKS(1500));
    boot_screen_update(100, "Boot Success");
    vTaskDelay(pdMS_TO_TICKS(500));
    // 销毁开机页面
    boot_screen_finish();
 // lv_timer_create(sensor_ui_timer_cb, 50, NULL);  
// 创建8个任务，优先级分配
xTaskCreatePinnedToCore(dtu_receive_task,    "task_dtu0",      4096,    NULL, 12, NULL,1);
xTaskCreatePinnedToCore(ec11_task,           "task_ec11",      4096,    NULL, 11, NULL,0);
xTaskCreatePinnedToCore(sr04t_task,          "task_sr04",      3072,    NULL, 10, NULL,1);
xTaskCreatePinnedToCore(sensor_task,         "task_snor",      4096,    NULL, 9,  NULL,1);
xTaskCreatePinnedToCore(button_driver_task,  "task_bton",       4096,   NULL, 8,  NULL,1);
xTaskCreatePinnedToCore(act_task,            "task_acot",       4096,   NULL, 7,  NULL,1);
xTaskCreatePinnedToCore(lcd_task,            "task_lcdv",       4096,   NULL, 6,  NULL,1);
xTaskCreatePinnedToCore(restart_task,        "task_rest",       4096,   NULL, 5,  NULL,1);
xTaskCreatePinnedToCore(upload_task,         "task_load",       8192,   NULL, 4,  NULL,1);
xTaskCreatePinnedToCore(auto_reboot_task,    "task_auto",       2048,   NULL, 3,  NULL,1);
//xTaskCreatePinnedToCore(core_test_task, "task0", 2048, (void *)0, 2, &h_task0, 0);
    // 绑定到 Core1
  //  xTaskCreatePinnedToCore(core_test_task, "task1", 2048, (void *)1, 2, &h_task1, 1);
    // 不绑定核心，tskNO_AFFINITY
 //   xTaskCreatePinnedToCore(core_test_task, "task_auto", 2048, (void *)2, 2, &h_task_none, tskNO_AFFINITY);
init_upload();
vTaskDelay(pdMS_TO_TICKS(300));
lv_timer_create(sensor_ui_timer_cb, 50, NULL);  
}



static void lvgl_handler_task(void *arg)
{  // TickType_t last_wake = xTaskGetTickCount();
   // const TickType_t period = pdMS_TO_TICKS(50);  // 5ms周期，上限200帧
   while(1)
    {  // LVGL_LOCK();
        lv_timer_handler();
    //  vTaskDelayUntil(&last_wake, period);
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}


void auto_reboot_task(void *arg)
{
    while(1)
    {
        uint32_t now_tick = xTaskGetTickCount();
        uint32_t run_tick = now_tick - start_tick;

        if(run_tick >= pdMS_TO_TICKS(REBOOT_INTERVAL_MS))
        {
            restart();
           esp_restart();

        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
void core_test_task(void *arg)
{
    int task_id = (int)arg;
    while (1)
    {
        BaseType_t core_id = xPortGetCoreID();
        ESP_LOGI(TAG, "task[%d] running on core: %d", task_id, core_id);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}