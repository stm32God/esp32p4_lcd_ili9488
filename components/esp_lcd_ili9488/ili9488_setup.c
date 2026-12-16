/*
 * SPDX-FileCopyrightText: 2022 atanisoft (github.com/atanisoft)
 *
 * SPDX-License-Identifier: MIT
 */

#include <driver/gpio.h>
#include <driver/ledc.h>
#include <driver/spi_master.h>
#include <esp_err.h>
#include <esp_freertos_hooks.h>
#include <esp_log.h>
#include <esp_lcd_panel_io.h>
#include <esp_lcd_panel_vendor.h>
#include <esp_lcd_panel_ops.h>
#include <esp_lcd_ili9488.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <lvgl.h>
#include <stdio.h>
#include "sdkconfig.h"
#include "spilcdfont.h"
#include "space.h"
#define DISPLAY_LANDSCAPE   1  //横屏配置
// Uncomment the following line to enable using double buffering of LVGL color
// data.
DRAM_ATTR void *lcd_buffer1[2];              /* 指向屏幕双缓存 */
DRAM_ATTR uint8_t buffer_sw = 0;            /* 当前使用的缓冲区索引 */
DRAM_ATTR uint8_t refresh_done_flag = 0;    /* 缓存切换索引 */
//DRAM_ATTR _lcd_dev lcddev;                  /* 管理LCD重要参数 */
uint32_t g_back_color  = 0xFFFF;            /* 背景色 */



LV_FONT_DECLARE(font_64); 


#define ESP_IDF_VERSION_MAJOR   5
static const char *TAG = "main";
#define ESP_IDF_VERSION_MINOR   4
#define ESP_IDF_VERSION_PATCH   3
static const int DISPLAY_HORIZONTAL_PIXELS = 320;
static const int DISPLAY_VERTICAL_PIXELS = 480;
static const int DISPLAY_COMMAND_BITS = 8;
static const int DISPLAY_PARAMETER_BITS = 8;
// Some developers have needed to reduce this value to avoid screen artifacts. It seems related to the # of SPI devices connected and/or wire lengths.
// If you see artifacts, try a low value, like 4 * 1000 * 1000, then increase until artifacts disappear.
static const unsigned int DISPLAY_REFRESH_HZ = 60000000;//60000000
static const int DISPLAY_SPI_QUEUE_LEN = 7;
//static const int DISPLAY_SPI_QUEUE_LEN = 10;
//static const int SPI_MAX_TRANSFER_SIZE =DISPLAY_VERTICAL_PIXELS*DISPLAY_HORIZONTAL_PIXELS*2;
static const int SPI_MAX_TRANSFER_SIZE =DISPLAY_VERTICAL_PIXELS * 80 * sizeof(uint16_t);








#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 3, 0)
static const lcd_rgb_element_order_t TFT_COLOR_MODE = LCD_RGB_ELEMENT_ORDER_BGR;
#else
//static const lcd_rgb_element_order_t TFT_COLOR_MODE = COLOR_RGB_ELEMENT_ORDER_BGR;

static const lcd_rgb_element_order_t TFT_COLOR_MODE = COLOR_RGB_ELEMENT_ORDER_RGB;



#endif

// Default to 25 lines of color data
static const size_t LV_BUFFER_SIZE = DISPLAY_HORIZONTAL_PIXELS * 25;
static const int LVGL_UPDATE_PERIOD_MS = 5;

static const ledc_mode_t BACKLIGHT_LEDC_MODE = LEDC_LOW_SPEED_MODE;
static const ledc_channel_t BACKLIGHT_LEDC_CHANNEL = LEDC_CHANNEL_0;
static const ledc_timer_t BACKLIGHT_LEDC_TIMER = LEDC_TIMER_1;
static const ledc_timer_bit_t BACKLIGHT_LEDC_TIMER_RESOLUTION = LEDC_TIMER_10_BIT;
static const uint32_t BACKLIGHT_LEDC_FRQUENCY = 5000;

static esp_lcd_panel_io_handle_t lcd_io_handle = NULL;
static esp_lcd_panel_handle_t lcd_handle = NULL;
static lv_disp_draw_buf_t lv_disp_buf;
static lv_disp_drv_t lv_disp_drv;
static lv_disp_t *lv_display = NULL;
static lv_color_t *lv_buf_1 = NULL;
static lv_color_t *lv_buf_2 = NULL;
static lv_obj_t *meter = NULL;
static lv_style_t style_screen;





static void update_meter_value(void *indic, int32_t v)
{
    lv_meter_set_indicator_end_value(meter, indic, v);
}

static bool notify_lvgl_flush_ready(esp_lcd_panel_io_handle_t panel_io,
    esp_lcd_panel_io_event_data_t *edata, void *user_ctx)
{
    lv_disp_drv_t *disp_driver = (lv_disp_drv_t *)user_ctx;
    lv_disp_flush_ready(disp_driver);
    return false;
}

static void lvgl_flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_map)
{
    esp_lcd_panel_handle_t panel_handle = (esp_lcd_panel_handle_t) drv->user_data;

    int offsetx1 = area->x1;
    int offsetx2 = area->x2;
    int offsety1 = area->y1;
    int offsety2 = area->y2;
    esp_lcd_panel_draw_bitmap(panel_handle, offsetx1, offsety1, offsetx2 + 1, offsety2 + 1, color_map);
}

static void IRAM_ATTR lvgl_tick_cb(void *param)
{
	lv_tick_inc(LVGL_UPDATE_PERIOD_MS);
}

void display_brightness_init(void)
{
    const ledc_channel_config_t LCD_backlight_channel =
    {
        .gpio_num = TFT_BACKLIGHT,
        .speed_mode = BACKLIGHT_LEDC_MODE,
        .channel = BACKLIGHT_LEDC_CHANNEL,
        .intr_type = LEDC_INTR_DISABLE,
        .timer_sel = BACKLIGHT_LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
        .flags = 
        {
            .output_invert = 0
        }
    };
    const ledc_timer_config_t LCD_backlight_timer =
    {
        .speed_mode = BACKLIGHT_LEDC_MODE,
        .duty_resolution = BACKLIGHT_LEDC_TIMER_RESOLUTION,
        .timer_num = BACKLIGHT_LEDC_TIMER,
        .freq_hz = BACKLIGHT_LEDC_FRQUENCY,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ESP_LOGI(TAG, "Initializing LEDC for backlight pin: %d", TFT_BACKLIGHT);

    ESP_ERROR_CHECK(ledc_timer_config(&LCD_backlight_timer));
    ESP_ERROR_CHECK(ledc_channel_config(&LCD_backlight_channel));
   // boot_screen_update(20, "display_brightness_init ok...");
   // vTaskDelay(pdMS_TO_TICKS(1500));
}
/**
 * 
 * 关闭背光功能
 * 
 * 
 */
void display_brightness_set(int brightness_percentage)
{
    if (brightness_percentage > 100)
    {
        brightness_percentage = 100;
    }    
    else if (brightness_percentage < 0)
    {
        brightness_percentage = 0;
    }
   // ESP_LOGI(TAG, "Setting backlight to %d%%", brightness_percentage);

    // LEDC resolution set to 10bits, thus: 100% = 1023
    uint32_t duty_cycle = (1023 * brightness_percentage) / 100;
    ESP_ERROR_CHECK(ledc_set_duty(BACKLIGHT_LEDC_MODE, BACKLIGHT_LEDC_CHANNEL, duty_cycle));
    ESP_ERROR_CHECK(ledc_update_duty(BACKLIGHT_LEDC_MODE, BACKLIGHT_LEDC_CHANNEL));
}


void initialize_spi()
{
    ESP_LOGI(TAG, "Initializing SPI bus (MOSI:%d, MISO:%d, CLK:%d)",
             SPI_MOSI, SPI_MISO, SPI_CLOCK);
    spi_bus_config_t bus =
    {
        .mosi_io_num = SPI_MOSI,
        .miso_io_num = SPI_MISO, 
        .sclk_io_num = SPI_CLOCK, 
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .data4_io_num =-1,
        .data5_io_num = -1,
        .data6_io_num = -1,
        .data7_io_num = -1,
        .max_transfer_sz = SPI_MAX_TRANSFER_SIZE,
        .flags = SPICOMMON_BUSFLAG_SCLK | SPICOMMON_BUSFLAG_MISO |
                 SPICOMMON_BUSFLAG_MOSI | SPICOMMON_BUSFLAG_MASTER,
        .intr_flags = ESP_INTR_FLAG_LOWMED | ESP_INTR_FLAG_IRAM
    };

 //   ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO));
       ESP_ERROR_CHECK(spi_bus_initialize(SPI3_HOST, &bus, SPI_DMA_CH_AUTO));
      // boot_screen_update(35, "initialize_spi ok...");
      // vTaskDelay(pdMS_TO_TICKS(1500));


}

void initialize_display()
{
    const esp_lcd_panel_io_spi_config_t io_config = 
    {
        .cs_gpio_num = TFT_CS,
        .dc_gpio_num = TFT_DC,
        .spi_mode = 0,
        .pclk_hz = DISPLAY_REFRESH_HZ,
        .trans_queue_depth = DISPLAY_SPI_QUEUE_LEN,
        .on_color_trans_done = notify_lvgl_flush_ready,
        .user_ctx = &lv_disp_drv,
        .lcd_cmd_bits = DISPLAY_COMMAND_BITS,
        .lcd_param_bits = DISPLAY_PARAMETER_BITS,

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5,4,0)
      .cs_ena_pretrans = 0,
      .cs_ena_posttrans = 0,
#endif
        .flags =
        {
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 0, 0)
            .dc_as_cmd_phase = 0,
            .dc_low_on_data = 0,
            .octal_mode = 0,
            .lsb_first = 0
#else
            .dc_low_on_data = 0,
            .octal_mode = 0,
            .sio_mode = 0,
            .lsb_first = 0,
            .cs_high_active = 0
#endif
        }
    
    
    
    };

    const esp_lcd_panel_dev_config_t lcd_config = 
    {
        .reset_gpio_num = TFT_RESET,
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(6, 0, 0)
        .color_space = TFT_COLOR_MODE,
#else
        .rgb_ele_order = TFT_COLOR_MODE,
#endif
        .bits_per_pixel = 18,
        .flags =
        {
            .reset_active_high = 0
        },
        .vendor_config = NULL
    };

    ESP_ERROR_CHECK(
    //    esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &io_config, &lcd_io_handle)); 
        esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI3_HOST, &io_config, &lcd_io_handle)); 

    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9488(lcd_io_handle, &lcd_config, LV_BUFFER_SIZE, &lcd_handle));

    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_invert_color(lcd_handle, false));
    ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(lcd_handle, true));
    ESP_ERROR_CHECK(esp_lcd_panel_mirror(lcd_handle, true, false));
    //   ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(lcd_handle, false));
   // ESP_ERROR_CHECK(esp_lcd_panel_mirror(lcd_handle, true, false));
    ESP_ERROR_CHECK(esp_lcd_panel_set_gap(lcd_handle, 0, 0));
  //  ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(lcd_handle, true));
#if ESP_IDF_VERSION < ESP_IDF_VERSION_VAL(5, 0, 0)
    ESP_ERROR_CHECK(esp_lcd_panel_disp_off(lcd_handle, false));
#else
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(lcd_handle, true));
#endif
}

void initialize_lvgl()
{
    ESP_LOGI(TAG, "Initializing LVGL");
   // boot_screen_update(40, "initialize_lvgl ok...");
   // vTaskDelay(pdMS_TO_TICKS(1500));
    lv_init();
    ESP_LOGI(TAG, "Allocating %zu bytes for LVGL buffer", LV_BUFFER_SIZE * sizeof(lv_color_t));
    lv_buf_1 = (lv_color_t *)heap_caps_malloc(LV_BUFFER_SIZE * sizeof(lv_color_t), MALLOC_CAP_DMA);
#if USE_DOUBLE_BUFFERING
    ESP_LOGI(TAG, "Allocating %zu bytes for second LVGL buffer", LV_BUFFER_SIZE * sizeof(lv_color_t));
    lv_buf_2 = (lv_color_t *)heap_caps_malloc(LV_BUFFER_SIZE * sizeof(lv_color_t), MALLOC_CAP_DMA);
#endif
    ESP_LOGI(TAG, "Creating LVLG display buffer");
   lv_disp_draw_buf_init(&lv_disp_buf, lv_buf_1, lv_buf_2, LV_BUFFER_SIZE);

    ESP_LOGI(TAG, "Initializing %dx%d display", DISPLAY_HORIZONTAL_PIXELS, DISPLAY_VERTICAL_PIXELS);
    lv_disp_drv_init(&lv_disp_drv);

#if DISPLAY_LANDSCAPE
/**
 * 
 * 竖屏默认
 * 
 */

    lv_disp_drv.hor_res = DISPLAY_VERTICAL_PIXELS;
    lv_disp_drv.ver_res =   DISPLAY_HORIZONTAL_PIXELS;
#else
    lv_disp_drv.hor_res = DISPLAY_HORIZONTAL_PIXELS;
    lv_disp_drv.ver_res = DISPLAY_VERTICAL_PIXELS;
#endif

    lv_disp_drv.flush_cb = lvgl_flush_cb;
    lv_disp_drv.draw_buf = &lv_disp_buf;
    lv_disp_drv.user_data = lcd_handle;
    lv_display = lv_disp_drv_register(&lv_disp_drv);

    ESP_LOGI(TAG, "Creating LVGL tick timer");
    const esp_timer_create_args_t lvgl_tick_timer_args =
    {
        .callback = &lvgl_tick_cb,
        .name = "lvgl_tick"
    };
    esp_timer_handle_t lvgl_tick_timer = NULL;
    ESP_ERROR_CHECK(esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(lvgl_tick_timer, LVGL_UPDATE_PERIOD_MS * 1000));
}




//注意，修改横屏竖屏，响应的lvgl显示X和Y最大值也需要对应调换
void lv_color_test()
{
 
lv_obj_t *rect_red = lv_obj_create(lv_scr_act());
lv_obj_set_size(rect_red, 150, 150);
lv_obj_align(rect_red, LV_ALIGN_TOP_LEFT, 10, 10);
lv_color_t c_red = lv_color_make(0xF8, 0x00, 0x00);
lv_obj_set_style_bg_color(rect_red, c_red, 0);
lv_obj_set_style_bg_opa(rect_red, LV_OPA_COVER, 0);
lv_obj_set_style_radius(rect_red, 8, 0);

lv_obj_t *rect_green = lv_obj_create(lv_scr_act());
lv_obj_set_size(rect_green, 150, 150);
lv_obj_align(rect_green, LV_ALIGN_TOP_LEFT, 170, 10);
lv_color_t c_green = lv_color_make(0x00, 0xFC, 0x00);
lv_obj_set_style_bg_color(rect_green, c_green, 0);
lv_obj_set_style_bg_opa(rect_green, LV_OPA_COVER, 0);
lv_obj_set_style_radius(rect_green, 8, 0);

lv_obj_t *rect_blue = lv_obj_create(lv_scr_act());
lv_obj_set_size(rect_blue, 150, 150);
lv_obj_align(rect_blue, LV_ALIGN_TOP_LEFT, 330, 10);
lv_color_t c_blue = lv_color_make(0x00, 0x00, 0x1F);
lv_obj_set_style_bg_color(rect_blue, c_blue, 0);
lv_obj_set_style_bg_opa(rect_blue, LV_OPA_COVER, 0);
lv_obj_set_style_radius(rect_blue, 8, 0);


}








void  lcd_clear(uint16_t color)
{
  

    /* 以40行作为缓冲,提高速率,若出现内存不足,可以减少缓冲行数 */
    uint16_t *buffer = heap_caps_malloc(320 * sizeof(uint16_t) * 40, MALLOC_CAP_DMA);

    if (NULL == buffer)
    {
        ESP_LOGE("TAG", "Memory for bitmap is not enough");
    }
    else
    {
        for (uint32_t i = 0; i < 320 * 40; i++)
        {
            buffer[i] = color;
        }
        
        for (uint16_t y = 0; y < 480; y++)
        {
            esp_lcd_panel_draw_bitmap(lcd_handle, y, 0,  y+40,320, buffer);
           //  esp_lcd_panel_draw_bitmap(panel_handle, 0, y, spilcddev.width, y + 40, buffer);
        }
    }

    heap_caps_free(buffer);
}

void spilcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color)
{
    uint8_t x0 = x;
    width += x;
    height += y;

    while ((*p <= '~') && (*p >= ' '))   /* 判断是不是非法字符! */
    {
        if (x >= width)
        {
            x = x0;
            y += size;
        }

        if (y >= height) break;  /* 退出 */

        spilcd_show_char(x, y, *p, size, 0, color);
        x += size / 2;
        p++;
    }


}

void spilcd_show_char(uint16_t x, uint16_t y, uint8_t chr, uint8_t size, uint8_t mode, uint16_t color)
{
    const uint8_t *ch_code;     /* 存放chr字符对应数组的首地址 */
    uint8_t ch_width;           /* 字符的宽度 */
    uint8_t ch_height;          /* 字符的高度 */
    uint8_t ch_size;            /* 字符的大小(字节) */
    uint8_t ch_offset;          /* 字符在字库的相对位置 */
    uint8_t byte_index;         /* 字符对应数据的索引值 */
    uint8_t byte_code;          /* 字符对应数据 */
    uint8_t bit_index;          /* 字符对应字节数据的位索引 */
    uint16_t colortemp = 0;     /* 颜色数据 */
    uint16_t pix_index = 0;
    uint16_t *pcolor = NULL;


    uint16_t temp;
     uint32_t tempfont64;
   uint8_t pos,f,t;

    /* 字体大小(字节) =       字体宽度占用字体大小              * 字体高度 */
    ch_size = ((size / 2) / 8 +  (((size / 2) % 8) ? 1 : 0)) * size;        /* 得到字体一个字符对应点阵集所占的字节数 */

    pcolor = heap_caps_malloc(size * size * 2, MALLOC_CAP_INTERNAL);        /* 申请大小 */
    if (NULL == pcolor)
    {
        ESP_LOGE("TAG", "Memory for bitmap is not enough");
    }

    ch_offset = chr - ' ';                                          /* 得到偏移后的值（ASCII字库是从空格开始取模，所以-' '就是对应字符的字库） */
        
    switch (size)
    {
        case 12:
            ch_code = (uint8_t *)asc2_1206[ch_offset];              /* 调用1206字体 */
            ch_width = 6;
            ch_height = 12;
            break;

        case 16:
            ch_code = (uint8_t *)asc2_1608[ch_offset];              /* 调用1608字体 */
            ch_width = 8;
            ch_height = 16;
            break;

        case 24:
            ch_code = (uint8_t *)asc2_2412[ch_offset];              /* 调用2412字体 */
            ch_width = 12;
            ch_height = 24;
            break;

case 64:
            ch_code = (uint8_t *)asc2_6432[ch_offset];              /* 调用3216字体 */
            ch_width = 32;
            ch_height = 64;
            break;


        case 32:
            ch_code = (uint8_t *)asc2_3216[ch_offset];              /* 调用3216字体 */
            ch_width = 16;
            ch_height = 32;
            break;

        default:
            return ;
    }

    if ((x + ch_width > 320) || (y + ch_height > 480))
    {
        return;
    }

if(size<64){
    for (byte_index = 0; byte_index < ch_size; byte_index++)
    {   
        byte_code = ch_code[byte_index];  /* 获取字符的点阵数据 */

        for (bit_index = 0; bit_index < 8; bit_index++)   /* 一个字节8个点 */
        {
            if ((byte_code & 0x80) != 0)                  /* 有效点,需要显示 */
            {   
                colortemp = color;    
            }
            else if (mode == 0)
            { //  colortemp = color; 
                colortemp = 0xFFFF;
            }
            
            pcolor[pix_index] = colortemp;
            pix_index++;

            if ((size == 24) && (byte_index % 2))   /* 24号字体比较特殊,奇数字节只有四位有效 */
            {
                if (bit_index == 3)
                {
                    break;
                }
            }

            byte_code <<= 1;                    /* 移位, 以便获取下一个位的状态 */
        }
    }   
}
else{
      if(size==64){

    for(pos=0;pos<size;pos++)//字体32*16
		{ 
           
 tempfont64 = (asc2_6432[ch_offset][pos*4]<<24)|(asc2_6432[ch_offset][pos*4+1]<<16)|(asc2_6432[ch_offset][pos*4+2]<<8)|asc2_6432[ch_offset][pos*4+3];           
            for(t=0;t<size/2;t++) //16
            {               

			//	POINT_COLOR=fc;              
		        if(tempfont64&0x80000000){
                    
                    
               colortemp = color;   

                }//画一个点

                else if (mode == 0)
            { //  colortemp = color; 
                colortemp = 0xFFFF;
            }
               pcolor[pix_index] =colortemp;
                pix_index++;
               tempfont64<<=1;
		    
		}
    }
     

    
      }



}
//uint16_t colortemp=POINT_COLOR;  





    esp_lcd_panel_draw_bitmap(lcd_handle, x, y, x + ch_width, y + ch_height, (uint16_t *)pcolor);

    heap_caps_free(pcolor);
}


void spilcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color)
{
    uint16_t width = ex - sx + 1;
    uint16_t height = ey - sy + 1;

    uint16_t *buffer = heap_caps_malloc(320 * sizeof(uint16_t), MALLOC_CAP_DMA);
    if (NULL == buffer)
    {
        ESP_LOGE("TAG", "Memory for bitmap is not enough");
    }
    else
    {
        for (uint16_t i = 0; i < width; i++)
        {
            buffer[i] = color;
        }

        for (uint16_t y_index = sy; y_index < height; y_index++)
        {
            esp_lcd_panel_draw_bitmap(lcd_handle, sx, y_index, ex + 1, y_index + 1, buffer);
        }
    }

    heap_caps_free(buffer);
}
/**
 * @brief       画一个圆
 * @param       x0,y0   圆心坐标
 * @param       r   圆半径
 * @param       color 填充颜色
 * @retval      无
 */
void spilcd_draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color)
{
    int a, b;
    int di;
    a = 0;
    b = r;
    di = 3 - (r << 1);

    while (a <= b)
    {
        spilcd_draw_point(x0 - b, y0 - a, color);
        spilcd_draw_point(x0 + b, y0 - a, color);
        spilcd_draw_point(x0 - a, y0 + b, color);
        spilcd_draw_point(x0 - b, y0 - a, color);
        spilcd_draw_point(x0 - a, y0 - b, color);
        spilcd_draw_point(x0 + b, y0 + a, color);
        spilcd_draw_point(x0 + a, y0 - b, color);
        spilcd_draw_point(x0 + a, y0 + b, color);
        spilcd_draw_point(x0 - b, y0 + a, color);
        a++;

        if (di < 0)
        {
            di += 4 * a + 6;
        }
        else
        {
            di += 10 + 4 * (a - b);
            b--;
        }

        spilcd_draw_point(x0 + a, y0 + b, color);
    }
}
/**
 * @brief       绘画一个像素点
 * @param       x    : x轴坐标
 * @param       y    : y轴坐标
 * @param       color: 颜色值
 * @retval      无
 */
void spilcd_draw_point(uint16_t x, uint16_t y, uint16_t color)
{
    esp_lcd_panel_draw_bitmap(lcd_handle, x, y, x + 1, y + 1, &color);
}


/**
 * @brief       画一个矩形
 * @param       x1,y1   起点坐标
 * @param       x2,y2   终点坐标
 * @param       color 填充颜色
 * @retval      无
 */
void spilcd_draw_rectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,uint16_t color)
{
    spilcd_draw_line(x0, y0, x1, y0,color);
    spilcd_draw_line(x0, y0, x0, y1,color);
    spilcd_draw_line(x0, y1, x1, y1,color);
    spilcd_draw_line(x1, y0, x1, y1,color);
}

/**
 * @brief       画线函数(直线、斜线)
 * @param       x1,y1   起点坐标
 * @param       x2,y2   终点坐标
 * @param       color 填充颜色
 * @retval      无
 */
void spilcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    uint16_t t;
    int xerr = 0, yerr = 0, delta_x, delta_y, distance;
    int incx, incy, row, col;
    delta_x = x2 - x1;
    delta_y = y2 - y1;
    row = x1;
    col = y1;

    if (delta_x > 0)
    {
        incx = 5;
    }
    else if (delta_x == 0)
    {
        incx = 0;
    }
    else
    {
        incx = -1;
        delta_x = -delta_x;
    }

    if (delta_y > 0)
    {
        incy = 1;
    }
    else if (delta_y == 0)
    {
        incy = 0;
    }
    else
    {
        incy = -1;
        delta_y = -delta_y;
    }

    if ( delta_x > delta_y)
    {
        distance = delta_x;
    }
    else
    {
        distance = delta_y;
    }

    for (t = 0; t <= distance + 1; t++)
    {
        spilcd_draw_point(row, col, color);
        xerr += delta_x;
        yerr += delta_y;

        if (xerr > distance)
        {
            xerr -= distance;
            row += incx;
        }

        if (yerr > distance)
        {
            yerr -= distance;
            col += incy;
        }
    }
}


//spilcd_show_string(5, 115, 200, 64, 64, buffer, YELLOW);
//(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color)
// OLED_Printf(40, 13, 8, "%.4f",SUM1);//

void spilcd_show_Printf(uint16_t X, uint16_t Y,uint16_t width, uint16_t height, uint8_t size,uint16_t color,char *format, ...)
{
	char String[30];	
    memset(String, 0, sizeof(String));					//定义字符数组
	va_list arg;							//定义可变参数列表数据类型的变量arg
	va_start(arg, format);					//从format开始，接收参数列表到arg变量
	vsprintf(String, format, arg);			//使用vsprintf打印格式化字符串和参数列表到字符数组中
	va_end(arg);							//结束变量arg
	//OLED_ShowString(X, Y, String, FontSize);//OLED显示字符数组（字符串）

spilcd_show_string(X, Y, width, height, size, String, color);
}

// 静态分配，避免在循环中反复malloc/free

