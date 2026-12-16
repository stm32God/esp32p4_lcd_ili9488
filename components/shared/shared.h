#ifndef __SHARED_H_
#define	__SHARED_H_
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include <stdbool.h>
#include <stdint.h>
/************************
 * 
 * 传感器数据包
 * 数据共享结构体
 * 用于存储传感器数据
 * 包含温度、湿度、土壤湿度、电池电压、
 * 太阳能电压、水位百分比、阀门目标、
 * 阀门真实状态、LCD背光、灌溉状态、
 * 填充字段
 ***********************/

typedef struct
{
    float temp;                 //温度
    float hum;                  //湿度
    float soil_moisture;        //土壤湿度
    float bat_voltage;          //电池电压
    float solar_voltage;        //太阳能电压
    uint8_t water_percent;      //水位百分比
    uint8_t switch_valve;         // 阀门目标状态 1=打开 0=关闭
    uint8_t switch_reset;          // 重置状态 1=重启 0=正常
    float water_sr04_height;    // 水塔参考高度
    uint8_t dev_online;         // 设备状态 1=在线 0=关闭
    uint8_t irrigation_mode;    //灌溉模式
    uint8_t button_new_flag;    // 新指令标志位 1=新指令 0=旧指令
    uint8_t cmd_new_flag;       // 新指令标志位 1=新指令 0=旧指令
    uint8_t valve_switch;       // 1=打开 0=关闭
    uint8_t lcd_switch;         // 1=点亮 0=熄灭
    uint8_t close_open_ok;      // 1=打开 0=关闭
    uint8_t rsp_success_flag;   // 1=成功 0=失败 通信标志位

} sensor_data_t;
extern  SemaphoreHandle_t xMutex_send;   // 保护g_sys_data互斥锁
extern sensor_data_t send_data;//公用结构体，用于存储传感器数据
// 双队列：采集任务同时投递
extern sensor_data_t *dtu_send_data;
extern QueueHandle_t lvgl_ui;
extern QueueHandle_t q_upload;

// 控制指令结构体 DTU下发
/***
 * 控制指令结构体 DTU下发
 * 包含阀门目标、灌溉模式
 * 包含灌溉模式
 * 包含填充字段
 * 
 * */
typedef struct
{
    uint8_t cmd_new_flag;// 新指令标志位 1=新指令 0=旧指令
    uint8_t valve_switch;// 1=打开 0=关闭
    uint8_t lcd_switch;// 1=点亮 0=熄灭
    uint8_t water_height;      // 水塔参考高度
    uint8_t rsp_success_flag;// 1=成功 0=失败
    char irrigation_mode[16];
} irrigation_cmd_t;

extern irrigation_cmd_t recv_cmd;
extern irrigation_cmd_t *dtu_recv_cmd;
extern QueueHandle_t  g_cmd_queue;
extern SemaphoreHandle_t xMutex_recv;// 保护g_cmd_queue互斥锁


/***
 * 临时结构体
 * 
 * 
 * */
typedef struct
{
    float temp;                 //温度
    float hum;                  //湿度
    float soil_moisture;        //土壤湿度
    float bat_voltage;          //电池电压
    float solar_voltage;        //太阳能电压
    uint8_t water_percent;      //水位百分比
    uint8_t switch_valve;        // 阀门目标状态 1=打开 0=关闭
    uint8_t switch_reset;        // 断电重启系统状态 1=重启 0=正常
    float water_sr04_height;    // 水塔参考高度
    uint8_t dev_online;         // 设备状态 1=在线 0=关闭
    uint8_t irrigation_mode;    //灌溉模式
    uint8_t button_new_flag;    // 新指令标志位 1=新指令 0=旧指令
    uint8_t cmd_new_flag;       // 新指令标志位 1=新指令 0=旧指令
    uint8_t valve_switch;       // 1=打开 0=关闭
    uint8_t lcd_switch;         // 1=点亮 0=熄灭
    uint8_t close_open_ok;      // 1=打开 0=关闭
    uint8_t rsp_success_flag;   // 1=成功 0=失败 通信标志位

} local_data;


extern local_data local_data_cmd;
extern local_data *local_data_recv_cmd;
extern SemaphoreHandle_t xMutex_button;// 保护g_cmd_queue互斥锁

/***
 * EC11数据结构体
 * 包含EC11的临时预览值和确认保存后的数值
 * 用于存储EC11的临时预览值和确认保存后的数值
 * 临时预览值：用户在UI中输入的数值，用于预览
 */

typedef struct
{
   float ec11_temp_set;    //旋转临时预览值，UI读取这个
   float ec11_final_set;   //确认保存后的数值，存入NVS
}ec11_data_t;

extern ec11_data_t g_ec11_data;// 公共结构体，用于存储EC11数据结构体
extern ec11_data_t *ec11_data_recv_cmd;// 用于接收EC11数据的指针
extern SemaphoreHandle_t xMutex_ec11;/// 保护g_ec11_data互斥锁



void shared_data_init(void);// 初始化共享数据结构体



#endif