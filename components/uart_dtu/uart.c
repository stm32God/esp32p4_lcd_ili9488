#include "uart.h"
#include "driver/uart.h"
#include "freertos/task.h"
#include "cJSON.h"
#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "driver/ledc.h"
#include <esp_lcd_ili9488.h>
#include "shared.h"
#include <esp_system.h>
#include "key_ctrl.h"
#include "space.h"
static const char *TAG = "DTU_RECV";
/***
 * 【发送字符串到DTU】
 * @brief 发送字符串到DTU
 * @param str 要发送的字符串
 * @return none
 * @return  发送字符串（带互斥锁！）
 * **************************************/
void dtu_send_string(const char *str)
{   
    if(str == NULL) return;
    size_t len = strlen(str);
    if(len > 255) len = 255; // 强制截断，防止溢出
    uart_write_bytes(UART_NUM_2, str, len);
  //  uart_write_bytes(UART_NUM_2, "\r\n", 2);

}




void uart_dtu_init(void)
{
    uart_config_t cfg = {
        .baud_rate  = UART_DTU_BAUD,
        .data_bits  = UART_DATA_8_BITS,
        .parity     = UART_PARITY_DISABLE,
        .stop_bits  = UART_STOP_BITS_1,
        .flow_ctrl  = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    uart_param_config(UART_DTU_NUM, &cfg);
    uart_set_pin(UART_DTU_NUM, UART_DTU_TX_PIN, UART_DTU_RX_PIN,UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);
    uart_driver_install(UART_DTU_NUM, 1024, 512, 0, NULL, 0);
   fflush(stdout);
    //   boot_screen_update(10, "uart_dtu_init ok...");
     //  vTaskDelay(pdMS_TO_TICKS(1500));
}
/** **********************
 * 【接收DTU字符串】
 * @brief 接收DTU字符串
 * @param none
 * @return none
 * @return  接收字符串（带互斥锁！）
 * **************************************/

void dtu_receive_task(void *arg)
{
    uint8_t rx_buf[256];
    while(1)
    {       memset(rx_buf, 0, sizeof(rx_buf));// 每次接收前清空buffer
        int len = uart_read_bytes(UART_DTU_NUM, rx_buf, sizeof(rx_buf)-1, pdMS_TO_TICKS(50));
        if(len > 0)
        {
            rx_buf[len] = '\0';
            ESP_LOGI("DTU", "DTU recv: %s", rx_buf);
            uint8_t reset_flag = 0;
            uint8_t switch_valve = 0;
            uint8_t tmp_lcd_switch = 0;
            uint8_t success_flag = 0;// 每一包独立清零，杜绝脏状态
            cJSON *root = NULL;
            char *json_ptr = strstr((char *)rx_buf, ",");
            if(json_ptr != NULL)
            {
                json_ptr++;
                root = cJSON_Parse(json_ptr);
            }
            if(root != NULL)
            {
                if(strstr((char *)rx_buf, "attributes/push"))
                {
                    ESP_LOGI("DTU", "Recv attributes/push cmd");
                    cJSON *valve = cJSON_GetObjectItemCaseSensitive(root, "valve1");
                    cJSON *lcd   = cJSON_GetObjectItemCaseSensitive(root, "lcd_switch");
                    cJSON *star  = cJSON_GetObjectItemCaseSensitive(root, "reset");

                    if (valve != NULL && cJSON_IsBool(valve))
                    {
                        if(cJSON_IsTrue(valve))
                        {
                           // relay_open_valve();
                            switch_valve = 1;
                        }
                        else if(cJSON_IsFalse(valve))
                        {
                          //  relay_close_valve();
                            switch_valve = 0;
                        }
                    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
                    {
                        local_data_recv_cmd->switch_valve = switch_valve;//阀门目标状态
                        xSemaphoreGive(xMutex_button);
                    }
                    else
                    {
                        ESP_LOGW("DTU", "push mutex take timeout, switch_valve");
                    }



                    }
                    if (lcd != NULL && cJSON_IsBool(lcd))
                    {
                        if(cJSON_IsTrue(lcd))
                        {
                          //  display_brightness_set(100);
                            tmp_lcd_switch = 1;
                          
                        }
                        else if(cJSON_IsFalse(lcd))
                        {
                            tmp_lcd_switch = 0;
                         
                           // ESP_LOGI("DTU", "lcd off1");
                        }

                    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
                    {
                        local_data_recv_cmd->lcd_switch = tmp_lcd_switch;//lcd开关状态
                        xSemaphoreGive(xMutex_button);
                    }
                    else
                    {
                        ESP_LOGW("DTU", "push mutex take timeout, tmp_lcd_switch");
                    }
                    }

                    
                    if(star != NULL && cJSON_IsBool(star))
                    {
                        reset_flag = 1;
                       // restart();

                    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
                    {
                        local_data_recv_cmd->switch_reset = reset_flag;//断电重启系统状态
                        xSemaphoreGive(xMutex_button);
                    }
                    else
                    {
                        ESP_LOGW("DTU", "push mutex take timeout, reset_flag");
                    }


                    }
                }
                else if(strstr((char *)rx_buf, "attributes/response"))
                {
                    ESP_LOGI("DTU", ">>> attributes/response");
                    cJSON *result = cJSON_GetObjectItemCaseSensitive(root, "result");
                    if(result != NULL && cJSON_IsNumber(result))
                    {
                        double rsp_dbl = result->valuedouble;
                        int rsp_ret = ((int)rsp_dbl==1)? 1 : 0;
                        if(rsp_ret == 1)
                            {
                                success_flag = 1;
                                ESP_LOGI("DTU", "attributes response OK → rsp_success_flag=1");
                            }
                            else
                            {
                                success_flag = 0;
                                ESP_LOGW("DTU", "attributes response FAIL → rsp_success_flag=0");
                            }

                    }
                    else
                    {
                        ESP_LOGW("DTU", "response no 'result' field or not number");
                    }

                    // response包也回写状态（你业务需要就保留，不需要就注释）
                    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
                    {
                        local_data_recv_cmd->rsp_success_flag = success_flag;//心跳信号
                        xSemaphoreGive(xMutex_button);
                    }
                }
                cJSON_Delete(root);
                root = NULL;
            }
            else
            {
                ESP_LOGW("DTU", "json parse failed or no comma found, raw:%s", rx_buf);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}
