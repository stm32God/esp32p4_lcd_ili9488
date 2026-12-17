#include "ui_watertank.h"
#include "lvgl.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/adc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "shared.h"
#include "sensor.h"
#include <esp_lcd_ili9488.h>
#include "esp_idf_version.h"
#include "ec11.h"
#include "key_ctrl.h"
#include <math.h>
#include "lv_conf.h"
#include "ui_anim_gif.h"
#include "space.h"
#include <inttypes.h>
/***
 * /LVGL 
 * 图片要白底否则不成功
 * 图像转换为 CF_TRUE_COLOR_ALPHA 转换！
 * 否则不成功这点透明
***/
LV_FONT_DECLARE(lv_font_dejavu_mono_14);
LV_FONT_DECLARE(lv_font_Chinese_36);
LV_FONT_DECLARE(lv_font_Chinese_24);
LV_FONT_DECLARE(lv_font_Chinese_20);
LV_FONT_DECLARE(iconfont_24);
LV_FONT_DECLARE(lv_font_24);


QueueHandle_t  g_sensor_queue = NULL;
lv_obj_t * ui_scr_watertank;
lv_obj_t * ui_water_gauge;
lv_obj_t * ui_label_in_valve;
lv_obj_t * ui_label_out_valve;
lv_obj_t * ui_label_flow;
lv_obj_t * ui_label_level;
lv_obj_t * tank_water_fill;//水位填充

lv_obj_t * gauge_text;
lv_obj_t * gauge_num;
lv_obj_t * gauge_tip;
lv_obj_t * gauge_tmp;
lv_obj_t * ui_water_height_label;
// ====================== LVGL控件句柄 ======================
static lv_meter_indicator_t * indic_val_global = NULL;
static lv_obj_t * ui_solar_voltage_label = NULL;
//static lv_obj_t * ui_battery_voltage_label = NULL;
static lv_obj_t * ui_temperature_label = NULL;
static lv_obj_t * ui_soil_moisture_label = NULL;
static lv_obj_t * ui_humidity_label = NULL;
static lv_obj_t * ui_irrigation_label = NULL;
static lv_obj_t * g_frosted_label = NULL;
 lv_meter_indicator_t * needle=NULL;
static lv_obj_t * ui_valve_status_label = NULL;//阀门状态标签
static lv_obj_t * ui_lcd_status_label = NULL;//LCD状态标签
static lv_obj_t * ui_device_status_label = NULL;//设备状态标签
static lv_obj_t * ui_dev_status_label = NULL;//设备状态标签

static lv_obj_t * water_slider;
static lv_obj_t * label_water;
// static lv_obj_t * capsule_water_bar = NULL;
// static lv_style_t style_bar_bg;
// static lv_style_t style_bar_indic;
uint16_t last_level = 0;
uint8_t stable_cnt = 0;
bool ui_ready = false;
static int last_water_percent = -1;
static float last_water_height = -9999;

//一下卡片代码控件定义

static lv_obj_t *lab_dev_stat;
static lv_obj_t *lab_dev_light;
 static lv_obj_t *lab_title;
 static lv_obj_t *lab_valve_stat;
 static lv_obj_t *card_top;      
// 顶部卡片：设备+标题+阀门

// 中部主卡片：水位+环形仪表
static lv_obj_t *card_main;       // 中部主卡片：水位+环形仪表
 static lv_obj_t *water_container;
 static lv_obj_t *water_fill;
 static lv_obj_t *lab_water_inside;
 static lv_obj_t *arc_depth;
// static lv_obj_t *lab_arc1, *lab_arc2, *lab_arc3, *lab_arc4;
// static lv_obj_t *card_bat, *card_temp, *card_hum, *card_soil;
 static lv_obj_t *lab_bat, *lab_temp, *lab_hum, *lab_soil;
static lv_obj_t *ui_title_label;
static lv_obj_t *icon_dev_stat = NULL;
//static lv_obj_t *icon_valve = NULL;
static lv_obj_t *icon_light = NULL;
static lv_obj_t *ui_status_gps = NULL;//GPS状态标签
static lv_obj_t *icon_gps = NULL;//GPS图标
static lv_obj_t * animimg = NULL;  // 放在最顶部，函数外面
static lv_obj_t * animation = NULL;//灌溉图标
lv_obj_t * ui_scr_setting = NULL;
bool ui_screen_flag = true;   // false=主界面 true=设置界面
static lv_obj_t * lab_task_list_label = NULL;
static volatile bool g_task_dirty = false;
//static char g_task_buf[2048] = {0};
static char g_tasklist_buf[2048] = {0};
static uint8_t g_tasklist_update_flag = 0;
lv_obj_t *row_label[8];

/***
 * @brief 创建UI界面 LVGL 8.3.11
 * @param none  
 * @return none  
 * @note 创建UI界面，包括标题、
 * 水位表盘、水位百分比、DTU通信成功标签、
 * DTU通信失败标签、设备状态标签、设备状态标签、
 * 水肥管理按钮
 */
void ui_watertank_create(void)
{


ui_scr_watertank = lv_obj_create(NULL);
lv_obj_set_size(ui_scr_watertank, 480, 320);
// 先清除全部样式，再设置属性！顺序很关键
lv_obj_remove_style_all(ui_scr_watertank);
lv_obj_set_style_bg_color(ui_scr_watertank, lv_color_hex(0xFFFFFF), 0);
lv_obj_set_style_bg_opa(ui_scr_watertank, LV_OPA_COVER, 0);
lv_obj_set_style_border_width(ui_scr_watertank, 0, 0);
lv_obj_set_style_outline_width(ui_scr_watertank, 0, 0);
lv_obj_set_style_shadow_width(ui_scr_watertank, 0, 0);

lv_obj_add_flag(ui_scr_watertank, LV_OBJ_FLAG_CLICKABLE);
lv_obj_clear_flag(ui_scr_watertank, LV_OBJ_FLAG_SCROLLABLE);


lv_obj_t *full_bg = lv_obj_create(ui_scr_watertank);
lv_obj_remove_style_all(full_bg);
lv_obj_set_style_pad_all(full_bg, 0, 0); // 底板也清padding
lv_obj_set_size(full_bg, 480, 320);
lv_obj_set_pos(full_bg, -10, 0);
lv_obj_set_style_bg_color(full_bg, lv_color_hex(0xFFFFFF), 0);
lv_obj_set_style_bg_opa(full_bg, LV_OPA_COVER, 0);
lv_obj_set_style_radius(full_bg, 0, 0);
lv_obj_set_style_border_width(full_bg, 0, 0);
     // ========== 顶部卡片（设备 + 标题 + 阀门 同卡） ==========
     card_top = ui_create_card(ui_scr_watertank, 480, 70, 28);
     lv_obj_clear_flag(card_top, LV_OBJ_FLAG_SCROLLABLE);
     lv_obj_set_pos(card_top, -10, -10);
     lv_obj_set_style_radius(card_top, 40, 0);// 圆角40
   // lv_obj_set_style_scrollbar_width(full_bg, 0, 0);
lv_obj_set_style_border_width(card_top, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(card_top, lv_color_hex(0x39ff14), 0); // 蓝色示例lv_color_hex(0x39ff14)
lv_obj_set_style_border_opa(card_top, LV_OPA_COVER, 0);

     // 左侧：设备状态
     lab_dev_stat = lv_label_create(card_top);
     lv_label_set_text(lab_dev_stat, "设备:");
     lv_obj_set_pos(lab_dev_stat, 0, -12);//18
     lv_obj_set_style_text_font(lab_dev_stat, &lv_font_Chinese_24, 0);
     lv_obj_set_style_text_color(lab_dev_stat, lv_color_hex(0x001F), 0);
    ui_dev_status_label = lv_label_create(ui_scr_watertank);
    lv_label_set_text(ui_dev_status_label, "\xEE\x9D\x97"); //  EE9D97
    lv_obj_set_style_text_font(ui_dev_status_label, &iconfont_24, 0);
    lv_obj_set_style_text_color(ui_dev_status_label, lv_color_hex(0x39ff14), 0);
     lv_obj_set_pos(ui_dev_status_label, 75, -5);

     lab_dev_light = lv_label_create(card_top);
     lv_label_set_text(lab_dev_light, "照明:");
     lv_obj_set_pos(lab_dev_light, 0, 18);//18
     lv_color_t c_blue = lv_color_make(0, 0, 255);
     lv_obj_set_style_text_font(lab_dev_light, &lv_font_Chinese_24, 0);
     lv_obj_set_style_text_color(lab_dev_light, c_blue, 0);

     icon_light = lv_animimg_create(card_top);
    lv_animimg_set_src(icon_light, (const void **)light_gif, 10);
    lv_obj_align(icon_light, LV_ALIGN_BOTTOM_LEFT, 62, 5); 
    lv_obj_set_size(icon_light, 24, 24);//320,24
    lv_animimg_set_duration(icon_light, 1000);
    lv_animimg_set_repeat_count(icon_light, LV_ANIM_REPEAT_INFINITE);
    lv_animimg_start(icon_light);
     // 中间：标题
     lab_title = lv_label_create(card_top);
     lv_label_set_text(lab_title, "智能水肥管理");
    // lv_obj_center(lab_title);
     lv_obj_align(lab_title,LV_ALIGN_TOP_MID, 0, -12);//-12
     lv_obj_set_style_text_font(lab_title, &lv_font_Chinese_36, 0);
     lv_obj_set_style_text_color(lab_title, lv_color_hex(0x39ff14), 0);
    //进度动态条
     animation = lv_animimg_create(card_top);
    lv_animimg_set_src(animation, (const void **)frames_gif, 54);
    lv_obj_align_to(animation, lab_title, LV_ALIGN_OUT_BOTTOM_MID, -130, -1);
    lv_obj_set_size(animation, 320, 24);//320,24
    lv_animimg_set_duration(animation, 10000);
    lv_animimg_set_repeat_count(animation, LV_ANIM_REPEAT_INFINITE);
    lv_animimg_start(animation);


     //灌溉图标
     ui_valve_status_label = lv_label_create(card_top);
     lv_label_set_text(ui_valve_status_label, "阀门:");
     lv_obj_set_pos(ui_valve_status_label, 345, 0);
     lv_color_t c_green = lv_color_make(0, 0, 255);
     lv_obj_set_style_text_font(ui_valve_status_label, &lv_font_Chinese_24, 0);
     lv_obj_set_style_text_color(ui_valve_status_label, c_green, 0);
// 灌溉图标
     animimg = lv_animimg_create(card_top);
    lv_animimg_set_src(animimg, (const void **)anim_frames, 12);
    lv_obj_align(animimg, LV_ALIGN_TOP_RIGHT, 15, -20);
    lv_obj_set_size(animimg, 64, 64);
    lv_animimg_set_duration(animimg, 1000);
    lv_animimg_set_repeat_count(animimg, LV_ANIM_REPEAT_INFINITE);
   // lv_animimg_start(animimg);

     // ========== 中部主卡片（水位椭圆 + 环形仪表 同卡） ==========
     card_main = ui_create_card(ui_scr_watertank, 238, 150, 28);
     lv_obj_clear_flag(card_main, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
     lv_obj_set_pos(card_main, -10, 65);
     lv_obj_set_style_radius(card_main, 40, 0);// 圆角40

lv_obj_set_style_border_width(card_main, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(card_main,lv_color_make(0, 0, 255), 0); // 蓝色示例
lv_obj_set_style_border_opa(card_main, LV_OPA_COVER, 0);


// 环形仪表
    arc_depth= ui_create_card(ui_scr_watertank, 238, 150, 28);
    lv_obj_clear_flag(arc_depth, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
    lv_obj_set_pos(arc_depth, 230, 65);
    lv_obj_set_style_radius(arc_depth, 40, 0);// 圆角40

   lv_obj_set_style_border_width(arc_depth, 2, 0);        // 边框粗细
    lv_obj_set_style_border_color(arc_depth,lv_color_make(0, 255, 0), 0); // 绿色示例
    lv_obj_set_style_border_opa(arc_depth, LV_OPA_COVER, 0);

 
    // 水位表盘
ui_water_gauge = lv_meter_create(ui_scr_watertank);
lv_obj_set_size(ui_water_gauge, 150, 150);
lv_obj_align(ui_water_gauge, LV_ALIGN_TOP_RIGHT, 5, 65);
lv_obj_set_style_pad_all(ui_water_gauge, 0, 0);
lv_obj_set_style_border_width(ui_water_gauge, 3, 0);
// 边框颜色，示例：灰色
lv_obj_set_style_border_color(ui_water_gauge, lv_color_hex(0x39ff14), 0);
// 边框不透明
lv_obj_set_style_border_opa(ui_water_gauge, LV_OPA_COVER, 0);
lv_meter_scale_t * scale = lv_meter_add_scale(ui_water_gauge);
// 下半圆，0~100，跨度180，起始180
lv_meter_set_scale_range(ui_water_gauge, scale, 0, 10, 180, 180);
lv_meter_set_scale_ticks(ui_water_gauge, scale, 11, 5, 10, lv_color_hex(0XFFE0));
needle = lv_meter_add_needle_line(ui_water_gauge, scale, 3, lv_color_hex(0x39ff14), -8);


lv_obj_t *pivot_dot = lv_obj_create(ui_water_gauge);
lv_obj_set_size(pivot_dot, 10, 10);
lv_obj_center(pivot_dot);
lv_obj_set_style_radius(pivot_dot, LV_RADIUS_CIRCLE, 0);
lv_obj_set_style_bg_color(pivot_dot, lv_color_hex(0x39ff14), 0);
lv_obj_set_style_bg_opa(pivot_dot, LV_OPA_COVER, 0);
lv_obj_set_style_border_width(pivot_dot,0,0);


lv_meter_set_indicator_value(ui_water_gauge, needle, 0);
lv_obj_remove_style(ui_water_gauge,NULL,LV_PART_INDICATOR);
    indic_val_global = lv_meter_add_arc(ui_water_gauge, scale, 8, lv_color_hex(0x001F), 0);
    lv_meter_set_indicator_end_value(ui_water_gauge, indic_val_global, 60);
    //显示水位百分比
gauge_num = lv_label_create(ui_scr_watertank);
lv_obj_set_style_text_align(gauge_num, LV_TEXT_ALIGN_CENTER, 0);
lv_obj_align_to(gauge_num, ui_water_gauge, LV_ALIGN_CENTER, -115, -35);//x较少向左,y0XFFE0
lv_obj_set_style_text_font(gauge_num, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(gauge_num, lv_color_hex(0x39ff14), 0);
lv_label_set_text(gauge_num, "0 %");

lv_obj_t *icon_gauge_num = lv_label_create(ui_scr_watertank);
lv_label_set_text(icon_gauge_num, "\xEE\x98\x9F"); // "\xEE\x98\x85" EE9885
lv_obj_set_style_text_font(icon_gauge_num, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_gauge_num, lv_color_hex(0x39ff14), 0);
lv_obj_set_pos(icon_gauge_num, 235, 95);
//光照太阳
lv_obj_t *icon_light = lv_label_create(ui_scr_watertank);
lv_label_set_text(icon_light, "\xEE\x99\x87"); // EE9987
lv_obj_set_style_text_font(icon_light, &lv_font_24, 0);
lv_obj_set_style_text_color(icon_light, lv_color_hex(0x001F), 0);
lv_obj_set_pos(icon_light, 300, 70);

// ===== 新增：水位高度标签 =====
ui_water_height_label = lv_label_create(ui_scr_watertank);
lv_obj_set_style_text_align(ui_water_height_label, LV_TEXT_ALIGN_CENTER, 0);
// 往下偏移一点，在百分比下面
lv_obj_align_to(ui_water_height_label, ui_water_gauge, LV_ALIGN_CENTER, -123, 5);
// 可以换小一号字体，比如 &lv_font_Chinese_16 ui_water_height_label
lv_obj_set_style_text_font(ui_water_height_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_water_height_label, lv_color_hex(0xcc0000), 0);

lv_obj_t *icon_height = lv_label_create(ui_scr_watertank);
lv_label_set_text(icon_height, "\xEE\x98\xA0"); // EE98A0
lv_obj_set_style_text_font(icon_height, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_height, lv_color_hex(0xcc0000), 0);
// 直接指定坐标：x=20, y=20
lv_obj_set_pos(icon_height, 230, 132);

//临时数据
gauge_tmp= lv_label_create(ui_scr_watertank);
lv_obj_set_style_text_align(gauge_tmp, LV_TEXT_ALIGN_CENTER, 0);
lv_obj_align_to(gauge_tmp, ui_water_gauge, LV_ALIGN_CENTER, -15, 30);//x较少向左,y0XFFE0-20
lv_obj_set_style_text_font(gauge_tmp, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(gauge_tmp, lv_color_hex(0x001F), 0);

// 2. 文字标签（小字，独立位置）
gauge_tip = lv_label_create(ui_scr_watertank);
lv_obj_set_style_text_align(gauge_tip, LV_TEXT_ALIGN_CENTER, 0);
lv_obj_align_to(gauge_tip, ui_water_gauge, LV_ALIGN_CENTER, -115, 40);//33
lv_obj_set_style_text_font(gauge_tip, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(gauge_tip, lv_color_hex(0x00bb00), 0);
//水塔图标
lv_obj_t *icon_gauge_tip = lv_label_create(ui_scr_watertank);
lv_label_set_text(icon_gauge_tip, "\xEE\x98\xA2"); // EE98A2
lv_obj_set_style_text_font(icon_gauge_tip, &lv_font_24, 0);
lv_obj_set_style_text_color(icon_gauge_tip, lv_color_hex(0x00bb00), 0);
// 直接指定坐标：x=20, y=20
lv_obj_set_pos(icon_gauge_tip, 235, 170);

/*****************************************************
 * ***********@brief 水位滑动条
 * @param water_slider 水位滑动条
 * @param label_water 水位标签
 * @param icon_valve 水箱图标
 * 一下代码都是水位滑动条的代码
 ****************************************************/
//水位滑动条
    water_slider = lv_bar_create(ui_scr_watertank);
    lv_obj_set_size(water_slider, 238, 100);//238, 100
    lv_obj_align(water_slider, LV_ALIGN_LEFT_MID, -10, 10);//-10
    lv_slider_set_range(water_slider, 0, 100);
    lv_obj_set_style_pad_all(water_slider, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(water_slider, 0, LV_PART_INDICATOR);

    // ===== 重点！加宽指示条！垂直slider默认indicator很细，看不见 =====
    lv_obj_set_style_width(water_slider, 3, LV_PART_INDICATOR);//32
    lv_obj_set_style_border_color(water_slider, lv_color_hex(0x00bb00), LV_PART_MAIN);
    lv_obj_set_style_border_width(water_slider, 3, LV_PART_MAIN);
    lv_obj_set_style_border_opa(water_slider, LV_OPA_COVER, LV_PART_MAIN);
    lv_bar_set_range(water_slider, 0, 100);
    // 水位标签
    label_water = lv_label_create(ui_scr_watertank);
    lv_obj_set_style_text_font(label_water, &lv_font_Chinese_24, 0);
    lv_obj_align_to(label_water, water_slider, LV_ALIGN_LEFT_MID, 50, -70);
    lv_slider_set_value(water_slider, 0, LV_ANIM_OFF);// 初始化值为0   "💧当前容量: 0 %"
    lv_label_set_text_static(label_water,"容量: 0 %");  // 初始化文本为0%  "\xF0\x9F\x92\xA7"
    lv_obj_set_style_text_color(label_water, lv_color_hex(0x39ff14), 0);

 //水箱ui---------------
//动态水位gif格式
    lv_obj_t *icon_valve_animimg = lv_animimg_create(ui_scr_watertank);
    lv_animimg_set_src(icon_valve_animimg, (const void **)water_gif, 50);
    lv_obj_set_size(icon_valve_animimg, 32, 32);
    lv_obj_set_pos(icon_valve_animimg, 180, 75);
    lv_animimg_set_duration(icon_valve_animimg, 1000);
    lv_animimg_set_repeat_count(icon_valve_animimg, LV_ANIM_REPEAT_INFINITE);
    lv_animimg_start(icon_valve_animimg);


// 电压参数标签
lv_obj_t *lab_bat = ui_create_card(ui_scr_watertank, 118, 93, 28);
lv_obj_clear_flag(lab_bat, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
lv_obj_set_pos(lab_bat, -10, 217);
lv_obj_set_style_radius(lab_bat, 20, 0);

lv_obj_set_style_border_width(lab_bat, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(lab_bat, lv_color_hex(0xff3333), 0); // 蓝色示例
lv_obj_set_style_border_opa(lab_bat, LV_OPA_COVER, 0);


lv_obj_t *icon_voltage = lv_label_create(lab_bat);
lv_label_set_text(icon_voltage, "\xEE\x9D\xB4");//EE9DB4
lv_obj_set_style_text_font(icon_voltage, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_voltage, lv_color_hex(0xff3333), 0);
lv_obj_align(icon_voltage, LV_ALIGN_LEFT_MID, -18, 5);


ui_title_label = lv_label_create(lab_bat);
lv_label_set_text(ui_title_label, "电压 [V]");
lv_label_set_long_mode(ui_title_label, LV_LABEL_LONG_WRAP);
lv_obj_set_style_text_font(ui_title_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_title_label, lv_color_hex(0xff3333), 0);
lv_obj_align(ui_title_label, LV_ALIGN_TOP_MID, 0, -12);

ui_solar_voltage_label = lv_label_create(lab_bat);
lv_obj_set_style_text_font(ui_solar_voltage_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_solar_voltage_label, lv_color_hex(0xff3333), 0);
lv_obj_align(ui_solar_voltage_label, LV_ALIGN_BOTTOM_MID, 0, 10);
lv_obj_align_to(ui_solar_voltage_label, lab_bat, LV_ALIGN_CENTER, 0, 10);//165

// 温度参数标签
lv_obj_t *card2 = ui_create_card(ui_scr_watertank, 118, 93, 28);
lv_obj_clear_flag(card2, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
lv_obj_set_pos(card2, 110, 217);
lv_obj_set_style_radius(card2, 20, 0);

lv_obj_set_style_border_width(card2, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(card2, lv_color_hex(0x0088ff), 0); // 蓝色示例
lv_obj_set_style_border_opa(card2, LV_OPA_COVER, 0);


lv_obj_t *icon_temperature = lv_label_create(card2);
lv_label_set_text(icon_temperature, "\xEE\x98\x9E");//EE989E
lv_obj_set_style_text_font(icon_temperature, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_temperature, lv_color_hex(0x0088ff), 0);
lv_obj_align(icon_temperature, LV_ALIGN_LEFT_MID, -18, 5);

ui_temperature_label = lv_label_create(card2);
lv_label_set_text(ui_temperature_label, "温度 [℃]");
lv_label_set_long_mode(ui_temperature_label, LV_LABEL_LONG_WRAP);//LV_LABEL_LONG_WRAP
lv_obj_set_style_text_font(ui_temperature_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_temperature_label, lv_color_hex(0x0088ff), 0);
lv_obj_align(ui_temperature_label, LV_ALIGN_TOP_MID, 0, -12);

ui_temperature_label = lv_label_create(card2);
lv_label_set_long_mode(ui_temperature_label, LV_LABEL_LONG_WRAP);
lv_obj_set_style_text_font(ui_temperature_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_temperature_label, lv_color_hex(0x0088ff), 0);
lv_obj_align(ui_temperature_label, LV_ALIGN_BOTTOM_MID, 0, 10);//LV_ALIGN_BOTTOM_MID
lv_obj_align_to(ui_temperature_label, card2, LV_ALIGN_CENTER, 0, 10);//165


// 环境湿度参数标签
lv_obj_t *card3 = ui_create_card(ui_scr_watertank, 118, 93, 28);
lv_obj_clear_flag(card3, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
lv_obj_set_pos(card3, 230, 217);
lv_obj_set_style_radius(card3, 20, 0);

lv_obj_set_style_border_width(card3, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(card3, lv_color_hex(0x39ff14), 0); // 蓝色示例
lv_obj_set_style_border_opa(card3, LV_OPA_COVER, 0);

lv_obj_t *icon_humidity = lv_label_create(card3);
lv_label_set_text(icon_humidity, "\xEE\x98\xBD");// EE98BD
lv_obj_set_style_text_font(icon_humidity, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_humidity, lv_color_hex(0x39ff14), 0);
lv_obj_align(icon_humidity, LV_ALIGN_LEFT_MID, -18, 5);

ui_humidity_label = lv_label_create(card3);
lv_label_set_text(ui_humidity_label, "湿度 [%]");
lv_label_set_long_mode(ui_humidity_label, LV_LABEL_LONG_WRAP);//LV_LABEL_LONG_WRAP
lv_obj_set_style_text_font(ui_humidity_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_humidity_label, lv_color_hex(0x39ff14), 0);
lv_obj_align(ui_humidity_label, LV_ALIGN_TOP_MID, 0, -12);

ui_humidity_label = lv_label_create(card3);
lv_obj_set_style_text_font(ui_humidity_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_humidity_label, lv_color_hex(0x39ff14), 0);
lv_obj_align(ui_humidity_label, LV_ALIGN_BOTTOM_MID, 0, 10);//LV_ALIGN_BOTTOM_MID EE989F
lv_obj_align_to(ui_humidity_label, card3, LV_ALIGN_CENTER, 0, 10);//165
//土壤湿度参数标签
lv_obj_t *card4 = ui_create_card(ui_scr_watertank, 118, 93, 28);
lv_obj_clear_flag(card4, LV_OBJ_FLAG_SCROLLABLE);//消除右侧滚动条
lv_obj_set_pos(card4, 350, 217);//360
lv_obj_set_style_radius(card4, 20, 0);
// 边框：宽度 + 颜色
lv_obj_set_style_border_width(card4, 2, 0);        // 边框粗细
lv_obj_set_style_border_color(card4, lv_color_hex(0x001F), 0); // 蓝色示例
lv_obj_set_style_border_opa(card4, LV_OPA_COVER, 0);

lv_obj_t *icon_soil_moisture = lv_label_create(card4);
lv_label_set_text(icon_soil_moisture, "\xEE\x98\xBD");// EE98BD
lv_obj_set_style_text_font(icon_soil_moisture, &iconfont_24, 0);
lv_obj_set_style_text_color(icon_soil_moisture, lv_color_hex(0x001F), 0);
lv_obj_align(icon_soil_moisture, LV_ALIGN_LEFT_MID, -18, 5);

ui_soil_moisture_label = lv_label_create(card4);
lv_label_set_text(ui_soil_moisture_label, "土壤 [%]");
lv_label_set_long_mode(ui_soil_moisture_label, LV_LABEL_LONG_WRAP);//LV_LABEL_LONG_WRAP
lv_obj_set_style_text_font(ui_soil_moisture_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_soil_moisture_label, lv_color_hex(0x001F), 0);
lv_obj_align(ui_soil_moisture_label, LV_ALIGN_TOP_MID, 0, -12);


ui_soil_moisture_label = lv_label_create(card4);
lv_obj_set_style_text_font(ui_soil_moisture_label, &lv_font_Chinese_24, 0);
lv_obj_set_style_text_color(ui_soil_moisture_label, lv_color_hex(0x001F), 0);
lv_obj_align(ui_soil_moisture_label, LV_ALIGN_BOTTOM_MID, 0, 10);//LV_ALIGN_BOTTOM_MID
lv_obj_align_to(ui_soil_moisture_label, card4, LV_ALIGN_CENTER, 0, 10);//165


}





/***
 * 
 * 
 * 
 * 【加锁读取，只拷贝数据，尽快释放锁】
 * 
 */
// ====================== 【LVGL定时器：统一刷新全部UI】 ======================
//void sensor_ui_timer_cb(lv_timer_t * timer)
void sensor_ui_timer_cb(lv_timer_t * timer)
{
    // 线程安全切屏：专用任务只置标志，真正切屏在LVGL上下文执行
    if(ui_switch_pending)
    {
        ui_switch_pending = false;
        ui_screen_switch();
    }


    if(ui_screen_flag)   // 当前在设置页面才刷新
    {
        print_task_list();
    }

    char buf[40];  
    char buf_tmp[32];
    char buf_tmp2[32];
    char wate_tmp[32];
    float temp_val  = 0;
    float final_val = 0;
char buf_water[32];
bool get_lock = false;// 拿不到锁，直接退出，不刷新，避免卡死
local_data tmp_data = {0};// 临时结构体，用于存储传感器数据
/***************
 * UI只能读临时结构体不能写结构体
 * 临时结构体用于存储传感器数据，避免直接操作共享数据，导致数据不一致
 * @warning     数据共享，需要在任务之间同步数据
 *********************/
if(xMutex_button != NULL && xSemaphoreTake(xMutex_button, pdMS_TO_TICKS(10)) == pdTRUE)
    {
        tmp_data = *local_data_recv_cmd;   // 一次性拷贝整个结构体
        get_lock = true;
        xSemaphoreGive(xMutex_button);
    }
    // 拿不到锁，直接退出，不刷新，避免卡死
    if(get_lock == false)
    {return;
    }
if( xMutex_ec11 != NULL && xSemaphoreTake(xMutex_ec11, pdMS_TO_TICKS(10)) == pdTRUE){

    // 【重点】读全局结构体前加锁
    temp_val  = g_ec11_data.ec11_temp_set;
    final_val = g_ec11_data.ec11_final_set;
    xSemaphoreGive(xMutex_ec11);
}
    snprintf(buf_tmp2, sizeof(buf_tmp2), "%.1fm", temp_val);
    lv_label_set_text(gauge_tmp, buf_tmp2);
    lv_meter_set_indicator_value(ui_water_gauge, needle, temp_val);


    // 显示格式：临时值 | 确认值，旋转时前面数字动，按下确认后面跟着变
snprintf(buf_tmp, sizeof(buf_tmp), "%.1fm", final_val);
lv_label_set_text(gauge_tip, buf_tmp);//确认值

// 电池电压
    if(ui_solar_voltage_label != NULL)
    {
        snprintf(buf, sizeof(buf), "%.2f", tmp_data.bat_voltage);

       lv_label_set_text(ui_solar_voltage_label, buf);

    }
    // 环境温度
    if(ui_temperature_label != NULL)
    {
        snprintf(buf, sizeof(buf), "%.1f", tmp_data.temp);
        lv_label_set_text(ui_temperature_label, buf);
    }
    // 环境湿度
    if(ui_humidity_label != NULL)
    {
        snprintf(buf, sizeof(buf), "%.1f", tmp_data.hum);
        lv_label_set_text(ui_humidity_label, buf);
    }  
    // 土壤湿度
    if(ui_soil_moisture_label != NULL)
    {
        snprintf(buf, sizeof(buf), "%.1f", tmp_data.soil_moisture);
        lv_label_set_text(ui_soil_moisture_label, buf);
    }
// 设备状态
if(ui_dev_status_label != NULL)
{ 
   if(tmp_data.rsp_success_flag == 1)
    {   

            lv_label_set_text(ui_dev_status_label, "\xEE\x99\x98"); //  EE9998
            lv_obj_set_style_text_color(ui_dev_status_label, lv_color_hex(0x0088ff), 0);
    }
    else if(tmp_data.rsp_success_flag == 0)
    {   
            lv_label_set_text(ui_dev_status_label, "\xEE\x9D\x97"); //  EE9D97
            lv_obj_set_style_text_color(ui_dev_status_label, lv_color_hex(0x39ff14), 0);

    }
}
  if(ui_valve_status_label != NULL){

                if(tmp_data.close_open_ok==0){
                  //  ui_screen_switch();
                   // lv_label_set_text(icon_valve, "\xEE\x99\xB3"); //  EE99B3
                    lv_obj_set_style_text_color(animimg, lv_color_hex(0x0088ff), 0);                   
}
        else if(tmp_data.close_open_ok==1)
        {               lv_animimg_start(animimg);
                 //   lv_label_set_text(icon_valve, "\xEE\x98\x84"); //  EE9884
                  //  lv_obj_set_style_text_color(icon_valve, lv_color_hex(0x39ff14), 0);
}

  }




if(ui_water_gauge != NULL && gauge_num != NULL && water_slider != NULL&&ui_water_height_label != NULL){       
    lv_meter_set_indicator_end_value(ui_water_gauge, indic_val_global, temp_val);
    //snprintf(wate_tmp, sizeof(wate_tmp), "%.1fm", tmp_data.water_sr04_height);
   // lv_label_set_text(ui_water_height_label, wate_tmp);
  //  snprintf(buf, sizeof(buf), "%d%% ", tmp_data.water_percent);
   // lv_label_set_text(gauge_num, buf);
/**
 * @brief 更新水位显示
 * @param percent 水位百分比
 * */
    snprintf(buf_water, sizeof(buf_water), "容量: %d %%",tmp_data.water_percent);
    lv_label_set_text(label_water, buf_water);
    
 if(tmp_data.water_sr04_height != last_water_height)
    {      
        
           last_water_height = tmp_data.water_sr04_height;
           snprintf(wate_tmp, sizeof(wate_tmp), "%.1fm", tmp_data.water_sr04_height);
           lv_label_set_text(ui_water_height_label, wate_tmp);

    }
if(tmp_data.water_percent != last_water_percent){
 
            last_water_percent = tmp_data.water_percent;
            snprintf(buf, sizeof(buf), "%d%% ", tmp_data.water_percent);
            lv_label_set_text(gauge_num, buf);
    if(tmp_data.water_percent < 20)
    {       
        lv_bar_set_value(water_slider, tmp_data.water_percent, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(water_slider, lv_color_hex(0x39ff14), LV_PART_INDICATOR);
    }
    else if(tmp_data.water_percent < 60)
    {       
            lv_bar_set_value(water_slider, tmp_data.water_percent, LV_ANIM_OFF);
            lv_obj_set_style_bg_color(water_slider, lv_color_hex(0xff3333), LV_PART_INDICATOR);
    }
    else
    {          
            lv_bar_set_value(water_slider, tmp_data.water_percent, LV_ANIM_OFF);
            lv_obj_set_style_bg_color(water_slider, lv_color_hex(0x0088ff), LV_PART_INDICATOR);
    }

    
}





    }
}
 // 刷新接口
 static lv_obj_t *ui_create_card(lv_obj_t *parent, int w, int h, int radius)
 {
     lv_obj_t *card = lv_obj_create(parent);
     lv_obj_set_size(card, w, h);
     lv_obj_set_style_radius(ui_scr_watertank, radius, 0);
     lv_obj_set_style_bg_color(ui_scr_watertank, lv_color_hex(0x182235), 0);
     lv_obj_set_style_bg_opa(ui_scr_watertank, LV_OPA_90, 0);
     lv_obj_set_style_border_width(ui_scr_watertank, 2, 0);
     lv_obj_set_style_border_color(ui_scr_watertank, lv_color_white(), 0);
     lv_obj_set_style_border_opa(ui_scr_watertank, LV_OPA_70, 0);
     lv_obj_set_style_pad_all(ui_scr_watertank, 8, 0);
     lv_obj_set_style_shadow_width(ui_scr_watertank, 8, 0);
     lv_obj_set_style_shadow_opa(ui_scr_watertank, LV_OPA_10, 0);
     // 关闭内部滚动
     lv_obj_set_scrollbar_mode(ui_scr_watertank, LV_SCROLLBAR_MODE_OFF);
     return card;
 }

void my_demo(void)
{
    ui_scr_setting = lv_obj_create(NULL);
    lv_obj_set_size(ui_scr_setting, 480, 320);
    lv_obj_set_style_radius(ui_scr_setting, 40, 0);// 圆角40
    lv_obj_set_style_bg_opa(ui_scr_setting, LV_OPA_TRANSP, 0);// 想设置背景透明（screen不生效）
    lv_obj_set_style_border_color(ui_scr_setting, lv_color_hex(0x05070d), 0);
    lv_obj_set_style_border_width(ui_scr_setting, 2, 0);
    lv_obj_set_style_border_opa(ui_scr_setting, LV_OPA_COVER, 0);// 边框完全不透明
    lv_obj_add_flag(ui_scr_setting, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(ui_scr_setting, LV_OBJ_FLAG_SCROLLABLE);


    // ===== 【只在这里创建一次label！！】=====
    lab_task_list_label = lv_label_create(ui_scr_setting);
    lv_obj_set_width(lab_task_list_label, 400);
    lv_label_set_recolor(lab_task_list_label, true);
    lv_label_set_long_mode(lab_task_list_label, LV_LABEL_LONG_WRAP);
    lv_obj_align(lab_task_list_label, LV_ALIGN_TOP_MID,0,10);
    lv_obj_set_style_text_font(lab_task_list_label, &lv_font_dejavu_mono_14,0);
  //  lv_obj_set_style_text_color(lab_task_list_label, lv_color_hex(0x00bbff),0);
    lv_obj_set_style_text_line_space(lab_task_list_label,1,0);

}

void print_task_list(void)
{
    if(lab_task_list_label == NULL)
        return;
    if(g_task_dirty)
    {
   //        lv_obj_set_style_text_color(lab_task_list_label, draw_color, 0);
        lv_label_set_text(lab_task_list_label, g_tasklist_buf);
        g_task_dirty = false;
    }
}

void ui_screen_switch(void)
{
    if(ui_scr_setting == NULL || ui_scr_watertank == NULL) return;
    ui_screen_flag = !ui_screen_flag;
    lv_scr_load(ui_screen_flag ? ui_scr_setting : ui_scr_watertank);

   // print_task_list();
}

void task_collect_tasklist(void *arg)
{
    (void)arg;
    while(1)
    {
      //  vTaskList(g_tasklist_buf);
       print_task_list_pretty();
        g_task_dirty = true;
       //  ESP_LOGI("ipc1_task","%s", g_tasklist_buf);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
// xTaskCreate(task_collect_tasklist, "tsk_collect", 2048, NULL, 1, NULL);
 
static void print_task_list_pretty(void)
{
    TaskStatus_t *pxTaskStatusArray;
    UBaseType_t uxArraySize, x;
    uint32_t ulTotalRunTime;
    char line_buf[128];
    uxArraySize = uxTaskGetNumberOfTasks();
    pxTaskStatusArray = pvPortMalloc(uxArraySize * sizeof(TaskStatus_t));
    if (pxTaskStatusArray == NULL) return;
    uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxArraySize, &ulTotalRunTime);
    memset(g_tasklist_buf, 0, sizeof(g_tasklist_buf));
    strcat(g_tasklist_buf, "#39ff14 Name                   St   Prio    Stack      Num\n");
    for (x = 0; x < uxArraySize; x++)
    {   
        const char *print_name = pxTaskStatusArray[x].pcTaskName;
        if(strcmp(pxTaskStatusArray[x].pcTaskName, "ipc1") == 0)
    {
        print_name = "task_ipc1";
        // ESP_LOGI("ipc1_task","%s", print_name);
    }else if(strcmp(pxTaskStatusArray[x].pcTaskName, "ipc0") == 0)
    {  // ESP_LOGI("ipc0_task","%s", print_name);
        print_name = "task_ipc0";
    }else if(strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE0") == 0)
    {
        print_name = "task_ide0";
    }else if(strcmp(pxTaskStatusArray[x].pcTaskName, "IDLE1") == 0)
    {
        print_name = "task_ide1";
    }

        char cState;
        switch (pxTaskStatusArray[x].eCurrentState)
        {
            case eRunning:   
                            cState = 'X'; //黄色
                            break;
            case eReady:     
                            cState = 'R'; //绿色
                            break;
            case eBlocked:   
                            cState = 'B'; //红色
                            break;
            case eSuspended: 
                            cState = 'S'; //白色
                            break;
            case eDeleted:   
                            cState = 'D'; //灰色
                            break;
            default:         
                            cState = '?'; 
                            break;
        }
        const char *row_color = (x % 3 == 0) ? "#ff4444 " : "#4488ff ";
 
        snprintf(line_buf, sizeof(line_buf),
        //          "%-20s %c   %s %4lu %10lu %#888888 8lu\n",
         "%s%-20s   %c %4lu %10lu %8lu#\n",
            row_color,
            print_name,
            cState,
            (unsigned long)pxTaskStatusArray[x].uxCurrentPriority,
            (unsigned long)pxTaskStatusArray[x].usStackHighWaterMark,
            (unsigned long)pxTaskStatusArray[x].xTaskNumber
        );

       // strncat(g_tasklist_buf, line_buf, sizeof(g_tasklist_buf)-1);
        size_t remain = sizeof(g_tasklist_buf) - strlen(g_tasklist_buf) - 1;
        if (remain > 0)
        {
            strncat(g_tasklist_buf, line_buf, remain);
        }
        else
        {
            ESP_LOGW("tasklist", "buffer full, discard line");
            break;
        }
    }
        //    lv_label_set_text(lab_task_list_label, g_tasklist_buf);
    vPortFree(pxTaskStatusArray);
    g_tasklist_update_flag = 1;
}

void test(void){

lv_obj_t *full_bg = lv_obj_create(ui_scr_watertank);
lv_obj_remove_style_all(full_bg);
// 用百分比铺满，比写死坐标更稳
lv_obj_set_size(full_bg, LV_PCT(400), LV_PCT(400));
lv_obj_set_pos(full_bg, 0, 0);
lv_obj_set_style_bg_color(full_bg, lv_color_hex(0xFFFFFF), 0);
lv_obj_set_style_bg_opa(full_bg, LV_OPA_COVER, 0);
lv_obj_set_style_radius(full_bg,0,0);
lv_obj_set_style_border_width(full_bg,0,0);

}