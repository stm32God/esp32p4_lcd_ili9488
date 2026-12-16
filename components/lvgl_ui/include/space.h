#ifndef __SPACE_H
#define __SPACE_H

#include <stdint.h>
#include <stdbool.h>
#include "lvgl.h"
#include "esp_timer.h"
#ifdef __cplusplus
extern "C" {
#endif


static lv_obj_t *lab_percent = NULL;
extern void boot_screen_create(void);
extern void boot_screen_finish(void);
extern void boot_screen_update(int val, const char *tip);
void del_boot_scr_timer_cb(lv_timer_t *timer);
static lv_obj_t *scr_boot = NULL;
static lv_obj_t *bar_boot = NULL;
static lv_obj_t *lab_tip = NULL;
static lv_obj_t *animimg_space = NULL;
extern const lv_img_dsc_t *space_frames[];

#ifdef __cplusplus
}
#endif

#endif
