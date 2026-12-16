#ifndef ESP_LCD_ILI9488_H
#define ESP_LCD_ILI9488_H
#include "esp_lcd_panel_vendor.h"
//#define TFT_CS          5  以前成功代码

#define TFT_CS          15  // 以前成功代码
#define SPI_CLOCK       18
#define SPI_MOSI        23//23
#define SPI_MISO        19
#define TFT_DC          21//27
#define TFT_RESET       22//26
#define TFT_BACKLIGHT   20







/* 非常用颜色 */
#define BROWN           0XBC40      /* 棕色 */
#define BRRED           0XFC07      /* 棕红色 */
#define GRAY            0X8430      /* 灰色 */ 
#define DARKBLUE        0X01CF      /* 深蓝色 */
#define LIGHTBLUE       0X7D7C      /* 浅蓝色 */ 
#define GRAYBLUE        0X5458      /* 灰蓝色 */ 
#define LIGHTGREEN      0X841F      /* 浅绿色 */  
#define LGRAY           0XC618      /* 浅灰色(PANNEL),窗体背景色 */ 
#define LGRAYBLUE       0XA651      /* 浅灰蓝色(中间层颜色) */ 
#define LBBLUE          0X2B12      /* 浅棕蓝色(选择条目的反色) */ 

/** 
static const gpio_num_t SPI_CLOCK = GPIO_NUM_14;
static const gpio_num_t SPI_MOSI = GPIO_NUM_15;
static const gpio_num_t SPI_MISO = GPIO_NUM_2;
static const gpio_num_t TFT_CS = GPIO_NUM_16;
static const gpio_num_t TFT_RESET = GPIO_NUM_NC;
static const gpio_num_t TFT_DC = GPIO_NUM_17;
static const gpio_num_t TFT_BACKLIGHT = GPIO_NUM_18;
***/
/* 常用颜色值 */
#define WHITE               0xFFFF      /* 白色 */
#define BLACK               0x0000      /* 红色色 */
#define RED                 0xF800      /* 白色 */
#define GREEN               0x07E0      /* 绿色 */
#define BLUE                0x001F      /* 蓝色 */ 
#define MAGENTA             0XF81F      /* 洋红色 */
#define YELLOW              0XFFE0      /* 黄色 */
#define CYAN                0X07FF      /* 蓝绿色 */





esp_err_t esp_lcd_new_panel_ili9488(const esp_lcd_panel_io_handle_t io,
                                    const esp_lcd_panel_dev_config_t *panel_dev_config,
                                    const size_t buffer_size,
                                    esp_lcd_panel_handle_t *ret_panel);
void lcd_clear(uint16_t color);
void lv_color_test();
void initialize_display();
void initialize_spi();
void display_brightness_init(void);
void display_brightness_set(int brightness_percentage);
void initialize_lvgl();
void create_demo_ui();
void print_lvgl_version(void);
void spilcd_show_char(uint16_t x, uint16_t y, uint8_t chr, uint8_t size, uint8_t mode, uint16_t color);
void spilcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color);
void spilcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t color);
void spilcd_draw_circle(uint16_t x0, uint16_t y0, uint16_t r, uint16_t color);
void spilcd_draw_point(uint16_t x, uint16_t y, uint16_t color);
void spilcd_draw_rectangle(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1,uint16_t color);
void spilcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void update_speed_dashboard(int new_speed_kmh) ;
static void create_styles(void) ;
void spilcd_show_Printf(uint16_t X, uint16_t Y,uint16_t width, uint16_t height, uint8_t size,uint16_t color,char *format, ...);





#endif
