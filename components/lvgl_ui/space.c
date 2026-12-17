#include "space.h"
#include "lvgl.h"
#include "ui_watertank.h"
#include "lvgl.h"
#include "esp_timer.h"

LV_IMG_DECLARE(space_0);
LV_IMG_DECLARE(space_1);
LV_IMG_DECLARE(space_2);
LV_IMG_DECLARE(space_3);
LV_FONT_DECLARE(lv_font_Chinese_24);
const lv_img_dsc_t *space_frames[] = {
    &space_0,
    &space_1,
    &space_2,
    &space_3,
};

void boot_screen_create(void)
{
   // LVGL_LOCK();
    scr_boot = lv_obj_create(NULL);
    lv_obj_set_size(scr_boot, 480, 320);
    lv_obj_set_style_bg_color(scr_boot, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(scr_boot, LV_OPA_COVER, 0);

        // ========= 后创建动画（底层背景，不遮挡进度条文字） =========
    animimg_space = lv_animimg_create(scr_boot);
    lv_animimg_set_src(animimg_space, (const void **)space_frames, 4);
    lv_obj_align(animimg_space, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_size(animimg_space, 480, 320);
    lv_animimg_set_duration(animimg_space, 1000);
    lv_animimg_set_repeat_count(animimg_space, LV_ANIM_REPEAT_INFINITE);
    lv_animimg_start(animimg_space);

    // 第二步：中间百分比文字
    lab_percent = lv_label_create(scr_boot);
    lv_label_set_text(lab_percent, "0%");
    lv_obj_align(lab_percent, LV_ALIGN_CENTER, 10, 100);
    lv_obj_set_style_text_color(lab_percent, lv_color_hex(0x222222), 0);
    lv_obj_set_style_text_font(lab_percent, &lv_font_Chinese_24, 0);
    // ========= 先创建进度条、文字（下层） =========
    bar_boot = lv_bar_create(scr_boot);
    lv_obj_set_size(bar_boot, 300, 16);
    lv_obj_align(bar_boot, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_bar_set_range(bar_boot, 0, 100);
    lv_bar_set_value(bar_boot, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar_boot, lv_color_hex(0x222222), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar_boot, lv_color_hex(0x00bbff), LV_PART_INDICATOR);//进度条指示器颜色

    lab_tip = lv_label_create(scr_boot);
    lv_label_set_text(lab_tip, "System Starting...");
    lv_obj_align(lab_tip, LV_ALIGN_BOTTOM_MID, 30, -70);
    lv_obj_set_style_text_font(lab_tip, &lv_font_Chinese_24, 0);
    lv_obj_set_style_text_color(lab_tip, lv_color_hex(0x00bbff), 0);
    lv_scr_load(scr_boot);
  //  LVGL_UNLOCK();

}


void boot_screen_update(int val, const char *tip)
{    if(!scr_boot || !bar_boot || !lab_tip || !lab_percent) return;
    char buf[16];
    snprintf(buf, sizeof(buf), "%d%%", val);
   // LVGL_LOCK();
    lv_label_set_text(lab_percent, buf);
    lv_bar_set_value(bar_boot, val, LV_ANIM_OFF);
    lv_label_set_text(lab_tip, tip);
   // LVGL_UNLOCK();
}
// 开机结束，销毁启动页、动画一起释放，进入主界面
void boot_screen_finish(void)
{
if(scr_boot == NULL) return;
    
     ui_watertank_create();//UI创建初始化
     my_demo();
     if(ui_scr_watertank == NULL)
    {
        ESP_LOGE("BOOT", "ui_scr_watertank is NULL!");
        return;
    }
    
     lv_scr_load(ui_scr_watertank);//加载UI界面
   
     if(animimg_space != NULL)
        {
        lv_obj_del(animimg_space);
        animimg_space = NULL;
            }
        lv_obj_del(scr_boot);
        scr_boot = NULL;
        animimg_space = NULL;
        bar_boot = NULL;
        lab_tip = NULL;
        lab_percent = NULL;
     vTaskDelay(pdMS_TO_TICKS(100));
}
