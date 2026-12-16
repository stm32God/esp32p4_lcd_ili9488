#include "ec11.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include <stdio.h>
#include <string.h>
#include "driver/pcnt.h"
#include "shared.h"
#include "esp_log.h"
#include <inttypes.h>
#include "esp_intr_alloc.h"
//=====================================================

ec11_data_t g_ec11_data = {0};
static QueueHandle_t ec11_event_queue = NULL;
SemaphoreHandle_t xMutex_ec11 = NULL;
float Numf;
float counter = 0;  // 旋转计数器
float Button=0;
static const char *TAG1 = "EC11";



static void IRAM_ATTR ec11_btn_isr_handler(void* arg)
{
    static uint32_t last_press_time = 0;
    uint32_t now = xTaskGetTickCountFromISR() * portTICK_PERIOD_MS;
    
    // 防抖动（至少间隔50ms）
    if ((now - last_press_time) > 10) {
        ec11_event_t evt;
        
        if (gpio_get_level(EC11_KEY_PIN) == 0) {
            evt.type = EC11_EVT_BTN_PRESS;
            evt.press_duration = 0;
            //vTaskDelay(pdMS_TO_TICKS(5));

        } else {
            evt.type = EC11_EVT_BTN_RELEASE;
            evt.press_duration = now - last_press_time;
           // vTaskDelay(pdMS_TO_TICKS(5));

        }
        
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        xQueueSendFromISR(ec11_event_queue, &evt, &xHigherPriorityTaskWoken);
        
        last_press_time = now;
        
        if (xHigherPriorityTaskWoken) {
            portYIELD_FROM_ISR();
        }
    }
}


static void IRAM_ATTR ec11_isr_handler(void* arg)
{


BaseType_t xHigherPriorityTaskWoken = pdFALSE;
    static uint8_t last_code = 0;
    static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL_ISR(&mux);
    int a = gpio_get_level(EC11_A_PIN);
    int b = gpio_get_level(EC11_B_PIN);
    uint8_t code = (a << 1) | b;

    switch ((last_code << 2) | code)
    {
        case 0b0001:
        case 0b0111:
        case 0b1110:
        case 0b1000:
     //   gpio_isr_handler_add(EC11_A_PIN, ec11_isr_handler, NULL);

        {
            ec11_event_t evt = {.type = EC11_EVT_ROTATE, .direction = EC11_ROTATE_CW};
            xQueueSendFromISR(ec11_event_queue, &evt, &xHigherPriorityTaskWoken);
            break;
        }
        case 0b0010:
        case 0b1011:
        case 0b1101:
        case 0b0100:


//        gpio_isr_handler_add(EC11_A_PIN, ec11_isr_handler, NULL);

        {
            ec11_event_t evt = {.type = EC11_EVT_ROTATE, .direction = EC11_ROTATE_CCW};
            xQueueSendFromISR(ec11_event_queue, &evt, &xHigherPriorityTaskWoken);
            break;
        }
        default:
            // 抖动、非法状态，丢弃，不发事件
            break;
    }
    last_code = code;

    portEXIT_CRITICAL_ISR(&mux);
    if (xHigherPriorityTaskWoken)
    {
        portYIELD_FROM_ISR();
    }





}










void ec11_task(void *arg)
{

    ec11_init();
    ec11_event_t event;
    ESP_LOGE(TAG1, "EC22");
    float tmp=0.1f;
    //创建互斥锁
    xMutex_ec11 = xSemaphoreCreateMutex();
    // ======================上电NVS读取======================
    int32_t init_val = 0.2;
    esp_err_t ret = nvs_read_ec11_value(&init_val);
    if(ret == ESP_OK)
    {
        printf("NVS read ok, ec11 set = %.1f\n",init_val/10.0f);
    }
    else
    {
        printf("NVS no data, use default 50\n");
    }
    //读取完成之后，加锁写入全局结构体
    xSemaphoreTake(xMutex_ec11, portMAX_DELAY);
    g_ec11_data.ec11_temp_set  = init_val/10.0f;
    g_ec11_data.ec11_final_set = init_val/10.0f;
    xSemaphoreGive(xMutex_ec11);
    // ======================================================
    while (1)
    {  


        if (xQueueReceive(ec11_event_queue, &event, portMAX_DELAY)) {
            switch (event.type) {
                case EC11_EVT_ROTATE:                    
                    if (event.direction > 0) {
                    // counter += 0.1f;
                     g_ec11_data.ec11_temp_set+= 0.1f;
                      //  ESP_LOGI(TAG1, "counter+ = %.1f", g_ec11_data.ec11_temp_set);
                       if(g_ec11_data.ec11_temp_set>=10){
                            g_ec11_data.ec11_temp_set=10;
                       }
                       
                 //  ESP_LOGI(TAG1, "counter = %.1f", counter);
                    } else {
                        g_ec11_data.ec11_temp_set-= 0.1f;
                     //  counter -= 0.1f;
                      //  ESP_LOGI(TAG1, "counter- = %.1f", g_ec11_data.ec11_temp_set);
  
                        if(g_ec11_data.ec11_temp_set < 0.1f){
                            g_ec11_data.ec11_temp_set = 0.1f;
                        }
                        

                     //  tmp = g_ec11_data.ec11_temp_set;
                        xSemaphoreGive(xMutex_ec11);
                     //  ESP_LOGI(TAG1, "tmp = %.1f", tmp);
                       // ESP_LOGE(TAG1, "Button2");
                    }

                    tmp = g_ec11_data.ec11_temp_set;
                    break;
                    
                case EC11_EVT_BTN_PRESS:
               // ESP_LOGE(TAG1, "Button pressed");
                xSemaphoreTake(xMutex_ec11, portMAX_DELAY);
                g_ec11_data.ec11_final_set = tmp;
                int32_t save_val = g_ec11_data.ec11_final_set*10;
                xSemaphoreGive(xMutex_ec11);
                //写入NVS保存
                esp_err_t save_ret = nvs_save_ec11_value(save_val);
                if(save_ret == ESP_OK)
                {
                   ESP_LOGI("EC11", "ec11 save ok, val = %.1f", (double)save_val);
                }
                else
                {
                    ESP_LOGE("EC11", "ec11 save fail!\n");                 

                }
                    // 处理按键按下
                    break;
                    
                case EC11_EVT_BTN_RELEASE:
                  //  ESP_LOGE(TAG, "Button released, duration: %d ms", event.press_duration);
                    Button++;
                    // 长按/短按判断
                    if (event.press_duration > 1000) {
                        ESP_LOGE(TAG1, "Long press detected");
                        // 长按操作
                    } else {
                        ESP_LOGE(TAG1, "Short press detected");
                        // 短按操作
                        Numf = 0.1;
                    }
                    break;
                    
                default:
                    break;
            }
        }



    }
}



esp_err_t nvs_save_ec11_value(int32_t val)
{
    nvs_handle_t nvs_handle;
    esp_err_t err;

    err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &nvs_handle);
    if (err != ESP_OK)
    {
        printf("nvs_open write error %d\n", err);
        return err;
    }

    err = nvs_set_i32(nvs_handle, NVS_KEY_EC11, val);
    if (err != ESP_OK)
    {
        printf("nvs_set_i32 error %d\n", err);
        nvs_close(nvs_handle);
        return err;
    }

    err = nvs_commit(nvs_handle);
    if (err != ESP_OK)
    {
        printf("nvs_commit error %d\n", err);
    }

    nvs_close(nvs_handle);
    return err;
}

esp_err_t nvs_read_ec11_value(int32_t *p_val)
{
    if (p_val == NULL)
    {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t nvs_handle;
    esp_err_t err;

    err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &nvs_handle);
    if (err != ESP_OK)
    {
        printf("nvs_open read error %d\n", err);
        return err;
    }

    err = nvs_get_i32(nvs_handle, NVS_KEY_EC11, p_val);
    if (err != ESP_OK)
    {
        printf("nvs_get_i32, key may not exist, err = %d\n", err);
    }

    nvs_close(nvs_handle);
    return err;
}
void ec11_init(void)
{
    // 创建事件队列
    ec11_event_queue = xQueueCreate(20, sizeof(ec11_event_t));
    
    // 配置GPIO
    gpio_config_t io_conf = {};
    
    // 配置A、B相
    io_conf.intr_type = GPIO_INTR_ANYEDGE;  // 双边沿触发
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << EC11_A_PIN) | (1ULL << EC11_B_PIN);
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    gpio_config(&io_conf);
    
    // 配置按键
    io_conf.intr_type = GPIO_INTR_ANYEDGE;
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pin_bit_mask = (1ULL << GPIO_NUM_32);
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);
    
    // 安装GPIO中断服务
    gpio_install_isr_service(0);
    
    // 注册中断处理函数
    gpio_isr_handler_add(EC11_A_PIN, ec11_isr_handler, NULL);
    gpio_isr_handler_add(EC11_B_PIN, ec11_isr_handler, NULL);
    gpio_isr_handler_add(GPIO_NUM_32, ec11_btn_isr_handler, NULL);
   // ESP_LOGE(TAG1, "EC11 initialized");
}


