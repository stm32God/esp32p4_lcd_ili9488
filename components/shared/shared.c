#include "shared.h"
#include <string.h>
#include "esp_log.h"
#include "space.h"
#include "ui_watertank.h"
// 指令实体 + 指针
QueueHandle_t  g_cmd_queue = NULL;
SemaphoreHandle_t g_uart_dtu_mutex = NULL;// 指令互斥锁
irrigation_cmd_t recv_cmd = {0};// 初始化结构体数据
irrigation_cmd_t *dtu_recv_cmd = &recv_cmd;// 上报指令指针，指向recv_cmd

// 上报实体 + 指针
sensor_data_t send_data = {0};// 初始化结构体数据
sensor_data_t *dtu_send_data = &send_data;// 上报数据指针，指向send_data
SemaphoreHandle_t xMutex_send = NULL;// 上报互斥锁
SemaphoreHandle_t xMutex_recv = NULL;

//临时结构体
local_data local_data_cmd = {0};// 按钮指令结构体
local_data *local_data_recv_cmd = &local_data_cmd;// 按钮指令指针，指向local_data_recv_cmd 
SemaphoreHandle_t xMutex_button = NULL;// 按钮指令互斥锁    


void shared_data_init(void)
{
    // 防止重复创建
    if(xMutex_recv == NULL)
    {
        xMutex_recv = xSemaphoreCreateMutex();
        if(xMutex_recv == NULL)
        {
            ESP_LOGE("MAIN", "xMutex_recv create failed");
            return;
        }
    }
    if(xMutex_send == NULL)
    {
        xMutex_send = xSemaphoreCreateMutex();
        if(xMutex_send == NULL)
        {
            ESP_LOGE("MAIN", "xMutex_send create failed");
            return;
        }
        
    }
    if(xMutex_button == NULL){
        xMutex_button = xSemaphoreCreateMutex();
        if(xMutex_button == NULL)
        {
            ESP_LOGE("MAIN", "xMutex_button create failed");
            return;
        }
    }



    // 结构体清零
    memset(&recv_cmd, 0, sizeof(recv_cmd));
    memset(&send_data, 0, sizeof(send_data));
    memset(&local_data_cmd, 0, sizeof(local_data_cmd));
   // ESP_LOGI("MAIN", "shared data & mutex init ok");
  //  boot_screen_update(5, "Init mutex init ok...");
  //  vTaskDelay(pdMS_TO_TICKS(1500));
}