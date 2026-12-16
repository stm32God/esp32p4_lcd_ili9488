#ifndef __EC11_H__  
#define __EC11_H__  
#include "nvs.h"
#include "nvs_flash.h"
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "shared.h"
#define NVS_NAMESPACE       "my_config"
#define NVS_KEY_EC11        "ec11_set"
//================= 根据硬件修改引脚 =================
#define EC11_A_PIN     GPIO_NUM_6//B
#define EC11_B_PIN     GPIO_NUM_5//A
#define EC11_KEY_PIN   GPIO_NUM_3//KEY32

#define EC11_MIN_VAL   0
#define EC11_MAX_VAL   10


// 旋转方向
typedef enum {
    EC11_ROTATE_CW = 1,     // 顺时针
    EC11_ROTATE_CCW = -1,   // 逆时针
    EC11_ROTATE_NONE = 0    // 无旋转
} ec11_rotate_dir_t;

// 事件类型
typedef enum {
    EC11_EVT_ROTATE,
    EC11_EVT_BTN_PRESS,
    EC11_EVT_BTN_RELEASE
} ec11_evt_type_t;

// 事件结构体
typedef struct {
    ec11_evt_type_t type;
    union {
        ec11_rotate_dir_t direction;  // 旋转方向
        uint32_t press_duration;      // 按键按下时长(ms)
    };
} ec11_event_t;



void ec11_task(void *arg);
esp_err_t nvs_save_ec11_value(int32_t val);
esp_err_t nvs_read_ec11_value(int32_t *p_val);
void ec11_init(void);


#endif
