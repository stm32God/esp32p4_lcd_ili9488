#ifndef UI_WATERTANK_H
#define UI_WATERTANK_H
#include "lvgl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_err.h"

#include "shared.h"
#ifdef __cplusplus
extern "C" {
#endif

#define LV_FONT_CUSTOM_DECLARE  LV_FONT_DECLARE(lv_font_Chinese_36) \
                                LV_FONT_DECLARE(lv_font_Chinese_20) \
                                LV_FONT_DECLARE(lv_font_Chinese_24) \
                                LV_FONT_DECLARE(iconfont_24)    \
                                LV_FONT_DECLARE(lv_font_dejavu_mono_14) 



extern lv_obj_t * ui_scr_watertank;
extern lv_obj_t * ui_water_gauge;
extern lv_obj_t * ui_scr_watertank;
extern lv_obj_t * ui_water_gauge;
extern lv_obj_t * gauge_text;
extern lv_obj_t * ui_label_in_valve;
extern lv_obj_t * ui_label_out_valve;
extern lv_obj_t * ui_label_flow;
extern lv_obj_t * ui_label_level;
extern lv_obj_t * tank_water_fill;
extern lv_obj_t * gauge_num;
extern lv_meter_indicator_t * needle;
extern bool ui_ready;





void ui_watertank_create(void);
void ui_set_water_level(uint8_t percent);
void ui_set_in_valve_state(bool on);
void ui_set_out_valve_state(bool on);
void ui_set_flow(float flow_val);
void water_gauge_update(uint16_t water_val);
void water_gpio_init(void);
void sensor_ui_timer_cb(lv_timer_t * timer);
void lv_draw_water_level(lv_draw_ctx_t * draw_ctx, lv_obj_t *obj, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint8_t percent, int16_t *phase);
void sensor_collect_task(void *arg);
void my_demo(void);
 static lv_obj_t *ui_create_card(lv_obj_t *parent, int w, int h, int radius);
void print_task_list(void);
void ui_screen_switch(void);
void task_collect_tasklist(void *arg);
static void print_task_list_pretty(void);
void test(void);



 
#ifdef __cplusplus
}
#endif
#endif
