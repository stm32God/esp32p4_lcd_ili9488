#ifndef __KEY_CTRL_H__
#define __KEY_CTRL_H__  
#include "shared.h"
#include "driver/gpio.h"
#define open_lcd     GPIO_NUM_7//打开背光按钮输入
#define close_lcd    GPIO_NUM_8//关闭背光按钮输入
#define open_valve   GPIO_NUM_9//打开阀门输出
#define close_valve  GPIO_NUM_10//关闭阀门输出
#define relay_output GPIO_NUM_31//继电器输出
#define relay_feedback GPIO_NUM_11//relay反馈输入
#define restart_output GPIO_NUM_29//重启输出
#define screen_switch_key GPIO_NUM_33//界面切换按键输入(专用GPIO33)
#define button_high  1//按钮高电平有效
#define button_low   0//按钮低电平有效

// 反馈：低电平有效，0=阀门闭合，1=阀门断开
#define RELAY_FB_ON     0
#define RELAY_FB_OFF    1
void auto_reboot_task(void *arg);
static void button_init(void);
void button_driver_task(void *pvParam);
extern uint8_t valve_close_ok;
extern uint8_t valve_open_ok;
extern uint8_t valve_feedback;
extern volatile bool ui_switch_pending;
extern void relay_open_valve(void);
extern void relay_close_valve(void);
extern void    restart(void);
void act_task(void *arg);
void lcd_task(void *arg);
void restart_task(void *arg);
void ui_screen_switch_task(void *arg);

#endif
