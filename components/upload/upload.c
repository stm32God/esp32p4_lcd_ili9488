#include "upload.h"
#include "uart.h"
#include "cJSON.h"
#include "esp_log.h"
#include "sensor.h"
#include <string.h>
#include "cJSON.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_log.h"
static const char *TAG = "UPLOAD";
bool valve_open_flag = false;
void upload_task(void *arg)
{
     
    cJSON *root;
    char json_buf[512]; // 预留足够缓冲区
    //init_upload();

    while(1)
    {
        sensor_data_t sensor_buf = {0}; //每次都要清理数据更新新数据
        // 加锁，拷贝一份到本地，快速释放锁，减少阻塞
    if(xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(20)) == pdTRUE)
        {      
    sensor_buf.temp              = local_data_recv_cmd->temp;
    sensor_buf.hum               = local_data_recv_cmd->hum;
    sensor_buf.water_percent     = local_data_recv_cmd->water_percent;
    sensor_buf.soil_moisture     = local_data_recv_cmd->soil_moisture;
    sensor_buf.bat_voltage       = local_data_recv_cmd->bat_voltage;
    sensor_buf.solar_voltage      = local_data_recv_cmd->solar_voltage;
    sensor_buf.water_sr04_height = local_data_recv_cmd->water_sr04_height;
    sensor_buf.irrigation_mode   = local_data_recv_cmd->close_open_ok;
    sensor_buf.rsp_success_flag  = local_data_recv_cmd->rsp_success_flag;  
    sensor_buf.lcd_switch = local_data_recv_cmd->lcd_switch;
    //sensor_buf.valve_open_ok = local_data_recv_cmd->valve_open_ok;
        
          xSemaphoreGive(xMutex_button);
        }


        else
        {
            ESP_LOGW(TAG, "get sensor mutex timeout");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
     root = cJSON_CreateObject();
        if(root == NULL)
        {
            ESP_LOGE(TAG, "cJSON create fail");
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }
        cJSON_Delete(root); // ！！你漏了 delete！这里如果保留，内存泄漏！
        root = NULL;
  //  ESP_LOGI(TAG, "[UPLOAD] solar_voltage=%.1f V", sensor_buf.solar_voltage);

int ret_len =snprintf(json_buf, sizeof(json_buf),
    "attributes,{"
        "\"temperature\":%.1f,"        // 环境温度（℃）
        "\"humidity\":%.1f,"           // 环境湿度（%）
        "\"water_level\":%u,"          // 水位高度（cm）
        "\"soil_moisture\":%.1f,"      // 土壤湿度（%）
        "\"battery_voltage\":%.1f,"    // 电池电压（V）
        "\"solar_voltage\":%.1f,"      // 太阳能电压（V）
        "\"water_depth\":%.1f,"        // 水位深度（cm）
        "\"status\":%u,"                 // 响应成功标志
        "\"reset\":%s"             // 重启状态：true / false 【新增布尔】
    "}\r\n",
    sensor_buf.temp,//环境温度（℃）
    sensor_buf.hum,//环境湿度（%）
    sensor_buf.water_percent,//水位高度（cm）
    sensor_buf.soil_moisture,//土壤湿度（%）
    sensor_buf.bat_voltage,//电池电压（V）
    sensor_buf.solar_voltage,//太阳能电压（V）
    sensor_buf.water_sr04_height,//水位高度（cm）
    sensor_buf.rsp_success_flag,//响应成功标志
    valve_open_flag ? "true" : "false"    // 必须带上这一段！

);
// ESP_LOGI(TAG, "[UPLOAD] solar_voltage=%.1f V", sensor_buf.solar_voltage); 
// 关键调试 + 溢出告警
if(ret_len >= sizeof(json_buf))
{
    ESP_LOGE("JSON", "!!! BUFFER OVERFLOW !!! json_buf truncated");
}
        ESP_LOGI(TAG, "Send JSON: %s", json_buf);
        vTaskDelay(pdMS_TO_TICKS(240000));//120000秒
        dtu_send_string(json_buf);
       // vTaskDelay(pdMS_TO_TICKS(120000));//120000秒
    }
}

//reset
void relay_send_ack(uint8_t state, bool trigger)
{
    cJSON *obj = cJSON_CreateObject();
    cJSON_AddNumberToObject(obj, "irrigation_mode", state);
    cJSON_AddBoolToObject(obj, "valve1", trigger);
    char *json_buf = cJSON_PrintUnformatted(obj);
    if(json_buf != NULL)
    {char send_buf[256];
int len = snprintf(send_buf, sizeof(send_buf), "attributes,%s", json_buf);
if(len > 0 && len < sizeof(send_buf))
        {
            dtu_send_string(send_buf);
            ESP_LOGI(TAG, "上报：%s", send_buf);
        }
        free(json_buf);
    }
    cJSON_Delete(obj);


}


void lcd_send_ack(bool lcd_switch){
    char send_buf_lcd[256];
    cJSON *obj = cJSON_CreateObject();
    cJSON_AddBoolToObject(obj, "lcd_switch", lcd_switch);
    char *json_buf_lcd = cJSON_PrintUnformatted(obj);
    if(json_buf_lcd != NULL)
    {
       
int len = snprintf(send_buf_lcd, sizeof(send_buf_lcd), "attributes,%s", json_buf_lcd);
        if(len > 0 && len < sizeof(send_buf_lcd))
        {
            dtu_send_string(send_buf_lcd);
            ESP_LOGI(TAG, "上报：%s", send_buf_lcd);
        }
        free(json_buf_lcd);
    }
    cJSON_Delete(obj);
}

void init_upload(void){
char send_buf_tmp[256];
    cJSON *obj = cJSON_CreateObject();
    cJSON_AddNumberToObject(obj, "irrigation_mode", 0);
    cJSON_AddBoolToObject(obj, "lcd_switch", true);
    cJSON_AddBoolToObject(obj, "valve1", false);
    char *json_buf_tmp = cJSON_PrintUnformatted(obj);
    if(json_buf_tmp != NULL)
    {
      //  attributes,{"status":"off"}  字符串

int len = snprintf(send_buf_tmp, sizeof(send_buf_tmp), "attributes,%s", json_buf_tmp);
        if(len > 0 && len < sizeof(send_buf_tmp))
        {
            dtu_send_string(send_buf_tmp);
            ESP_LOGI(TAG, "上报：%s", send_buf_tmp);
        }
        free(json_buf_tmp);
    }
    cJSON_Delete(obj);
}