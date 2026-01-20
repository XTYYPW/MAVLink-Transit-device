#include "Int_SH1106.h"

static void sh1106_write_cmd(sh1106_t *dev, uint8_t cmd)
{
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (SH1106_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(handle, 0x00, true);
    i2c_master_write_byte(handle, cmd, true);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(dev->i2c_port, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);
}

static void sh1106_write_data(sh1106_t *dev, uint8_t data)
{
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (SH1106_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(handle, 0x40, true);
    i2c_master_write_byte(handle, data, true);
    i2c_master_stop(handle);
    i2c_master_cmd_begin(dev->i2c_port, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);
}

static void sh1106_write_data_bytes(sh1106_t *dev, const uint8_t *data, size_t len)
{
    i2c_cmd_handle_t handle = i2c_cmd_link_create();
    i2c_master_start(handle);
    i2c_master_write_byte(handle, (SH1106_I2C_ADDR << 1) | I2C_MASTER_WRITE, true);
    i2c_master_write_byte(handle, 0x40, true); // Data mode
    i2c_master_write(handle, data, len, true); // 连续写入
    i2c_master_stop(handle);
    i2c_master_cmd_begin(dev->i2c_port, handle, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete(handle);
}

esp_err_t sh1106_init(sh1106_t *dev)
{

    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = dev->sda_io,
        .scl_io_num = dev->scl_io,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = dev->clk_speed};
    i2c_param_config(dev->i2c_port, &conf);
    i2c_driver_install(dev->i2c_port, conf.mode, 0, 0, 0);

     // 软件复位（内部充电泵复位）
    sh1106_write_cmd(dev, 0xAE); // 显示关闭
    sh1106_write_cmd(dev, 0xAD); 
    sh1106_write_cmd(dev, 0x8B); // 内部电荷泵使能
    vTaskDelay(pdMS_TO_TICKS(20)); // 这里留时间

    // 初始化指令
    sh1106_write_cmd(dev, 0xAE); 
    sh1106_write_cmd(dev, 0x02); // 列偏移
    sh1106_write_cmd(dev, 0xD5); sh1106_write_cmd(dev, 0x80);
    sh1106_write_cmd(dev, 0xA8); sh1106_write_cmd(dev, 0x3F);
    sh1106_write_cmd(dev, 0xD3); sh1106_write_cmd(dev, 0x00);
    sh1106_write_cmd(dev, 0x40);
    sh1106_write_cmd(dev, 0xA1);
    sh1106_write_cmd(dev, 0xC8);
    sh1106_write_cmd(dev, 0xDA); sh1106_write_cmd(dev, 0x12);
    sh1106_write_cmd(dev, 0x81); sh1106_write_cmd(dev, 0x7F);
    sh1106_write_cmd(dev, 0xD9); sh1106_write_cmd(dev, 0xF1);
    sh1106_write_cmd(dev, 0xDB); sh1106_write_cmd(dev, 0x40);
    sh1106_write_cmd(dev, 0xA4);
    sh1106_write_cmd(dev, 0xA6);
    sh1106_write_cmd(dev, 0xAF); // 开启显示

    
    vTaskDelay(pdMS_TO_TICKS(20));
    sh1106_clear(dev);
    vTaskDelay(pdMS_TO_TICKS(10));

    return ESP_OK;
}

// 清除指定页范围的内容
void sh1106_clear_pages(sh1106_t *dev, uint8_t start_page, uint8_t end_page) {
    // 参数检查
    if (start_page > end_page || end_page >= 8) {
        return; // 无效参数
    }
    uint8_t zero[132] = {0}; // 一整行全 0
    for (uint8_t page = start_page; page <= end_page; page++) {
        sh1106_write_cmd(dev, 0xB0 + page); // 页地址
        sh1106_write_cmd(dev, 0x02);        // 列地址低位
        sh1106_write_cmd(dev, 0x10);        // 列地址高位
        sh1106_write_data_bytes(dev, zero, 132);
    }
}

// 清除整个屏幕（保持向后兼容）
void sh1106_clear(sh1106_t *dev) {
    sh1106_clear_pages(dev, 0, 7); // 清除所有8页
}


static void sh1106_set_pos(sh1106_t *dev, uint8_t x, uint8_t y)
{
    x += 2; // SH1106 偏移补偿
    sh1106_write_cmd(dev, 0xB0 + y);
    vTaskDelay(pdMS_TO_TICKS(5));
    sh1106_write_cmd(dev, ((x & 0x0F)));
    sh1106_write_cmd(dev, (((x & 0xF0) >> 4) | 0x10));
}

void sh1106_show_char(sh1106_t *dev, uint8_t x, uint8_t y, char chr, sh1106_font_t font)
{
    if (chr < 32 || chr > 127)
        return; // 忽略非法字符

    uint8_t c = chr - 32; // ASCII 偏移
    int index = chr - 32;
    if (index < 0 || index >= 96) return; // 防止越界
    
    if (font == FONT_6x8)
    {
        sh1106_set_pos(dev, x, y);
        sh1106_write_data_bytes(dev, asc_0806[c], 6);
    }
    else if (font == FONT_8x16)
        {
        sh1106_set_pos(dev, x, y);
    sh1106_write_data_bytes(dev, &asc_1608[index][0], 8); // 上半部分

    sh1106_set_pos(dev, x, y + 1);
    sh1106_write_data_bytes(dev, &asc_1608[index][8], 8); // 下半部分
    }
}

void sh1106_show_string(sh1106_t *dev, uint8_t x, uint8_t y, const char *str, sh1106_font_t font)
{
    while (*str)
    {
        sh1106_show_char(dev, x, y, *str, font);
        x += (font == FONT_6x8) ? 6 : 8;
        str++;
    }
}
void sh1106_show_icon_8x16(sh1106_t *dev, uint8_t x, uint8_t y)
{
        /* sh1106_set_pos(dev, x, y); // 设置位置
        sh1106_write_data_bytes(dev, BLE_FONT8, 6); // 每页8字节，显示一行 */
        // sh1106_set_pos(dev, x, y); // 设置位置
        // sh1106_write_data_bytes(dev,&BLE_FONT16[1][0], 16); // 每页8字节，显示一行
        // sh1106_set_pos(dev, x, y + 1); // 设置位置
        // sh1106_write_data_bytes(dev,&BLE_FONT16[1][16], 16); // 每页8字节，显示一行
        sh1106_set_pos(dev, x, y); // 设置位置
        sh1106_write_data_bytes(dev,&BLE_FONT16[0][0], 8); // 每页8字节，显示一行
        sh1106_set_pos(dev, x, y + 1); // 设置位置
        sh1106_write_data_bytes(dev,&BLE_FONT16[0][8], 8); // 每页8字节，显示一行
}