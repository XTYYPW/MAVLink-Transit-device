#ifndef __SH1106_H__
#define __SH1106_H__

#include "driver/i2c.h"
#include "esp_err.h"
#include <stdint.h>
#include "Int_font.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

#define SH1106_I2C_ADDR  0x3C
#define SH1106_WIDTH     128
#define SH1106_HEIGHT    64

typedef enum {
    FONT_6x8, // 6x8 字体宽6高8
    FONT_8x16 // 8x16 字体宽8高16
} sh1106_font_t;

typedef struct {
    i2c_port_t i2c_port;
    gpio_num_t sda_io;
    gpio_num_t scl_io;
    uint32_t clk_speed;
} sh1106_t;

esp_err_t sh1106_init(sh1106_t *dev);
void sh1106_clear(sh1106_t *dev);
void sh1106_clear_pages(sh1106_t *dev, uint8_t start_page, uint8_t end_page);
void sh1106_show_char(sh1106_t *dev, uint8_t x, uint8_t y, char chr, sh1106_font_t font);
void sh1106_show_string(sh1106_t *dev, uint8_t x, uint8_t y, const char *str, sh1106_font_t font);
void sh1106_show_icon_8x16(sh1106_t *dev, uint8_t x, uint8_t y);
#endif /* __SH1106_H__ */

