#include "shared.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "key_ctrl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include <esp_lcd_ili9488.h>
#include "upload.h"
#include <string.h>
#include "ui_watertank.h"

static const char *TAG = "button";
uint8_t valve_feedback = 1;
uint8_t     gation_mode=1;
uint8_t     app_mode=2;
bool lcd_open_flag = true;
bool gation_tmp = false;
volatile bool ui_switch_pending = false;   // ← 新增定义

static void button_init(void)
{
gpio_config_t io_conf = {0};

    // ========== 输出引脚配置：open_valve、close_valve、relay_output ==========
    io_conf.mode = GPIO_MODE_OUTPUT;
    io_conf.pull_up_en = GPIO_PULLUP_DISABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.pin_bit_mask =(1ULL << relay_output)|
                          (1ULL << restart_output);  //继电器和重启输出
    gpio_config(&io_conf);
    gpio_set_level(relay_output, 0); //上电继电器关闭
    gpio_set_level(restart_output, 0); //上电重启关闭
    // ========== 输入引脚配置：按钮 + 反馈（内部上拉，适合常开按钮） ==========
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    io_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    io_conf.intr_type = GPIO_INTR_DISABLE;
    io_conf.pin_bit_mask = (1ULL << open_valve) |       //打开阀门输入
                            (1ULL << close_valve) |     //关闭阀门输入
                            (1ULL << open_lcd) |        //打开背光按钮输入
                            (1ULL << close_lcd) |       //关闭背光按钮输入
                            (1ULL << relay_feedback) |   //relay反馈输入
                            (1ULL << screen_switch_key);//界面切换按键输入
    gpio_config(&io_conf);
gpio_set_direction(relay_feedback, GPIO_MODE_INPUT);
gpio_set_pull_mode(relay_feedback, GPIO_PULLUP_ONLY);



}
void button_driver_task(void *pvParam)
{
    button_init();
   // uint8_t    button_feedback;
    uint8_t   error = 0;
    ESP_LOGI(TAG, "hardware driver task init ok");

    uint8_t key_button_on_last = 1;//打开背光按钮状态上一次记录
    uint8_t key_button_off_last = 1;//关闭背光按钮状态上一次记录
    uint8_t key_valve_open_last =  1;//打开阀门按钮状态上一次记录
    uint8_t key_valve_close_last = 1;//关闭阀门按钮状态上一次记录


    uint8_t key_button_on_now;//打开背光按钮状态当前记录
    uint8_t key_button_off_now;//关闭背光按钮状态当前记录
    uint8_t key_valve_open_now;//打开阀门按钮状态当前记录
    uint8_t key_valve_close_now;//关闭阀门按钮状态当前记录
    //uint8_t key_relay_feedback_now;//继电器反馈状态当前记录
    while (1)
    { 
              
        key_button_on_now       = gpio_get_level(open_lcd);//打开背光按钮状态当前记录
        key_button_off_now      = gpio_get_level(close_lcd);//关闭背光按钮状态当前记录
        key_valve_open_now      = gpio_get_level(open_valve);//打开阀门按钮状态当前记录
        key_valve_close_now     = gpio_get_level(close_valve);//关闭阀门按钮状态当前记录  
        vTaskDelay(pdMS_TO_TICKS(10));
      //  key_relay_feedback_now  = gpio_get_level(relay_feedback);//继电器反馈状态当前记录  
            //==================== 阀门按键：防同时按下 
if(key_valve_open_now == 0 && key_valve_open_last ==0 && key_valve_close_now == 0 && key_valve_close_last ==0)
        {       gation_mode = 3;
                 error = 1;
          //  ESP_LOGW(TAG,"开阀关阀按键同时按下，忽略动作");
        }
else
        {


            //上升沿：KEY3 打开阀门 GPIO_NUM_9
            if(key_valve_open_now ==0 && key_valve_open_last ==1)
            { 
                
                relay_open_valve();

        }
            //上升沿：KEY4 关闭阀门 GPIO_NUM_10
            if(key_valve_close_now ==0 && key_valve_close_last ==1)
            { 
                relay_close_valve();
            }      
        }


                    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                local_data_recv_cmd->close_open_ok = valve_feedback;
                xSemaphoreGive(xMutex_button);
            }

//==================== 背光按键 ====================
//              上升沿：KEY1 打开背光
        if(key_button_on_now ==0 && key_button_on_last ==1){ 
           
              display_brightness_set(100);
              lcd_open_flag = true;
          lcd_send_ack(lcd_open_flag);
            
        }
        if(key_button_off_now ==0 && key_button_off_last ==1){ 
            display_brightness_set(0);
            lcd_open_flag = false;
            lcd_send_ack(lcd_open_flag);
           // ESP_LOGI(TAG,"KEY2按下:关闭LCD背光");
        }

       //保存电平，用于下一轮边沿检测
        key_button_on_last   = key_button_on_now;
        key_button_off_last  = key_button_off_now;
        key_valve_open_last  = key_valve_open_now;
        key_valve_close_last = key_valve_close_now;
      //  local_data_recv_cmd->valve_switch=gation_mode;
       // vTaskDelay(pdMS_TO_TICKS(100));
    }  
}
/**
 * @brief 开阀  
 * @param none
 * @return none 
 * 
 */

void relay_open_valve(void)
{
    gpio_set_level(relay_output, button_high); // 输出开阀信号
    const TickType_t wait_timeout = pdMS_TO_TICKS(50);
    TickType_t start_tick = xTaskGetTickCount();
    int app_feedback = 0;

    while (1)
    {
        app_feedback = gpio_get_level(relay_feedback);
        // 开阀成功条件：反馈为0
        if (app_feedback == 0)
        {
            gation_mode = 1;
            valve_feedback = 0;
            gation_tmp = true;
            if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                local_data_cmd.close_open_ok = valve_feedback;
                xSemaphoreGive(xMutex_button);
            }        
            relay_send_ack(gation_mode, gation_tmp);
            break;
        }
 
        if (xTaskGetTickCount() - start_tick >= wait_timeout)
        {
            valve_feedback = app_feedback;
            if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
            {
              local_data_recv_cmd->close_open_ok = valve_feedback;
                xSemaphoreGive(xMutex_button);
            }
            relay_send_ack(gation_mode, gation_tmp);
            break;
        }

    

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
/**
 * @brief 关阀  
 * @param none
 * @return none 
 * 
 */ 
void relay_close_valve(void)
{
    gpio_set_level(relay_output, button_low); // 输出关阀信号

    const TickType_t wait_timeout = pdMS_TO_TICKS(20); // 最大等待200ms
    TickType_t start_tick = xTaskGetTickCount();
    
    int app_feedback = 0;
    while (1)
    {
        app_feedback = gpio_get_level(relay_feedback);

        // 关阀成功条件：反馈为0
        if (app_feedback == 1)
        {
            gation_mode = 0;
            valve_feedback = 1;
            gation_tmp = false;
            if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                local_data_recv_cmd->close_open_ok = valve_feedback;
                xSemaphoreGive(xMutex_button);
            }
            relay_send_ack(gation_mode, gation_tmp);
            break;
        }
ESP_LOGW("FEED", "local_data_recv_cmd->close_ok:%d", local_data_recv_cmd->close_open_ok);          

        // 超时保护，防止反馈断线卡死任务
        if (xTaskGetTickCount() - start_tick >= wait_timeout)
        {
            valve_feedback = app_feedback;
            if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
            {
                local_data_recv_cmd->close_open_ok = valve_feedback;
                xSemaphoreGive(xMutex_button);
            }
            relay_send_ack(gation_mode, gation_tmp);
            break;
        }



        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
/**
 * @brief 重启  
 * @param none
 * @return none 
 * 
 */     
void    restart(void){

    gpio_set_level(restart_output, button_high);//根据目标值控制重启输出
    vTaskDelay(pdMS_TO_TICKS(10));
}


/***
 * 
 * @brief       动作任务
 * @note        动作任务，用于执行动作
 * @details     动作任务，用于执行动作，包括阀门开闭、LCD显示、系统重启等
 * @param       无
 * @retval      无
 */

void act_task(void *arg)
{
    local_data local_data_cmd;          // 当前读取副本
    static local_data last_data = {0};  // 上一次状态
    while (1)
    {
        
        if (xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            memcpy(&local_data_cmd, local_data_recv_cmd, sizeof(local_data));
            xSemaphoreGive(xMutex_button);
        }
        else
        {
            ESP_LOGW("ACT_TASK", "mutex take timeout");
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        // 只判断需要执行动作的字段，温湿度电压变化不触发继电器/重启
        uint8_t valve_changed    = (local_data_cmd.switch_valve != last_data.switch_valve);//阀门状态变化
      //  if (valve_changed || lcd_changed || reset_changed)
      if (valve_changed)
        {
            // 更新备份状态
            last_data.switch_valve = local_data_cmd.switch_valve;
            ESP_LOGI("ACT_TASK", "action trigger, switch_valve:%d", local_data_cmd.switch_valve);

            if (local_data_cmd.switch_valve == 1)
            {
                relay_open_valve();
               // last_data.switch_valve = local_data_cmd.switch_valve;
            }
            else if(local_data_cmd.switch_valve == 0)
            {
                relay_close_valve();
               // last_data.switch_valve = local_data_cmd.switch_valve;
            }

        }

        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

/***
 * 
 * @brief       LCD任务
 * @param       无
 * @retval      无
 * @details     LCD任务，用于控制LCD显示
 * @warning     数据共享，需要在任务之间同步数据
 */

void lcd_task(void *arg){


    local_data local_data_cmd;          // 当前读取副本
    static local_data last_data_lcd = {0};  // 上一次状态
    while (1)
    {
        
        if (xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            memcpy(&local_data_cmd, local_data_recv_cmd, sizeof(local_data));
            xSemaphoreGive(xMutex_button);
        }
        else
        {
            ESP_LOGW("ACT_TASK", "mutex take timeout");
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        // 只判断需要执行动作的字段，温湿度电压变化不触发继电器/重启
        uint8_t lcd_changed      = (local_data_cmd.lcd_switch != last_data_lcd.lcd_switch);//LCD状态变化
if (lcd_changed)
{
           last_data_lcd.lcd_switch   = local_data_cmd.lcd_switch;
            // LCD 开关
            if(local_data_cmd.lcd_switch == 1)
            {
                display_brightness_set(100);
                lcd_send_ack(true);
            }
            else if(local_data_cmd.lcd_switch == 0)
            {
                display_brightness_set(0);
                lcd_send_ack(false);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}


/***
 * 
 * @brief       重启任务
 * @param       无
 * @retval      无
 * @note        重启任务，用于重启系统
 * @details     重启任务，用于重启系统，包括系统重置、系统重启等
 * @warning     数据共享，需要在任务之间同步数据
 */

void restart_task(void *arg)
{
    local_data local_data_cmd;          // 当前读取副本
    static local_data last_data = {0};  // 上一次状态
    while (1)
    {
        
        if (xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
        {
            memcpy(&local_data_cmd, local_data_recv_cmd, sizeof(local_data));
            xSemaphoreGive(xMutex_button);
        }
        else
        {
            ESP_LOGW("ACT_TASK", "mutex take timeout");
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        // 只判断需要执行动作的字段，温湿度电压变化不触发继电器/重启
        uint8_t reset_changed    = (local_data_cmd.switch_reset != last_data.switch_reset);//系统重启状态变化
if (reset_changed)
{            last_data.switch_reset = local_data_cmd.switch_reset;
            // 系统重启
            if(local_data_cmd.switch_reset == 1)
            {
                ESP_LOGI("ACT_TASK", "received reset cmd, restart");
                vTaskDelay(pdMS_TO_TICKS(200));
                restart();
            }

}
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}



// ============ 【专门界面切换任务】============
/**
 * @brief 界面切换专用任务：检测 GPIO33，来回切换主界面/设置界面
 * @note  只置 ui_switch_pending 标志，不直接调 LVGL API；
 *        真正的 lv_scr_load() 由 LVGL 定时器(sensor_ui_timer_cb)在 LVGL 上下文执行，线程安全
 * @param  arg 未使用
 */
void ui_screen_switch_task(void *arg)
{
    uint8_t key_screen_switch_last = 1;//界面切换按键状态上一次记录
    while(1)
    {
        uint8_t key_screen_switch_now = gpio_get_level(screen_switch_key);//当前电平
        //上升沿：IO33 按下(低有效)触发一次切换
        if(key_screen_switch_now == 0 && key_screen_switch_last == 1)
        {
            ui_switch_pending = true;   //通知LVGL定时器执行切屏
        }
        key_screen_switch_last = key_screen_switch_now;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}