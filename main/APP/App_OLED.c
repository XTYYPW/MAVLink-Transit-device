#include "App_OLED.h"
sh1106_t oled;
void App_OLED_Init(void)
{

    oled.i2c_port = I2C_NUM_0,
    oled.sda_io = SDA_PIN,
    oled.scl_io = SCL_PIN,
    oled.clk_speed = 400000;
    sh1106_init(&oled);
    sh1106_clear(&oled);
    // sh1106_show_string(&oled, 0, 4, "Waiting to configure...", FONT_6x8);
    
}
/**
 * @brief 显示字符串
 *
 * @param x 起始x坐标
 * @param y 起始y坐标（8:0-7/16:0、2、4、6）
 * @param str 字符串指针
 * @param size 字体大小(8/16) 6*8/8*16
 */
void App_OLED_ShowString(uint8_t x, uint8_t y, const char *str, uint8_t size)
{
    if (str == NULL)
        return; // 防止空指针
    if (size == 8)
    {
        sh1106_show_string(&oled, x, y, str, FONT_6x8);
    }
    else if (size == 16)
    {
        sh1106_show_string(&oled, x, y, str, FONT_8x16);
    }
}
void App_OLED_Clear(uint8_t start_page, uint8_t end_page)
{
    sh1106_clear_pages(&oled, start_page, end_page);
}
/**
 * @brief 在OLED上显示图标
 *
 * 使用8x16像素的图标在OLED屏幕的左上角(0,0)位置显示预设图标
 */
void App_OLED_ShowIcon(void)
{
    sh1106_show_icon_8x16(&oled, 0, 0);
}
void App_OLED_ShowNetworkInfo(const char *ip)
{
    // 清除整个屏幕
    sh1106_clear(&oled);
    
    
    
    // 读取并显示WiFi配置
    nvs_handle_t nvs_handle;
    esp_err_t err = nvs_open("wifi_config", NVS_READONLY, &nvs_handle);
    
    if (err == ESP_OK) {
        char ssid[33] = {0};
        char password[33] = {0};
        char target_ip[33] = {0};
        
        // 读取所有配置
        size_t len;
        
        // 读取SSID
        len = sizeof(ssid);
        err = nvs_get_str(nvs_handle, "ssid", ssid, &len);
        if (err != ESP_OK) strcpy(ssid, "N/A");
        
        // 读取密码
        len = sizeof(password);
        err = nvs_get_str(nvs_handle, "password", password, &len);
        if (err != ESP_OK) strcpy(password, "N/A");
        
        // 读取目标IP
        len = sizeof(target_ip);
        err = nvs_get_str(nvs_handle, "target_ip", target_ip, &len);
        if (err != ESP_OK) strcpy(target_ip, "N/A");
        
        nvs_close(nvs_handle);
        
        // 格式化显示缓冲区
        char buffer[64];
        
        // 第2行：SSID（截断显示）
        snprintf(buffer, sizeof(buffer), "ID:%.14s", ssid);
        App_OLED_ShowString(0, 0, buffer, 8);
        
        // 第3行：密码（安全显示）
        if (strlen(password) > 0) {
            snprintf(buffer, sizeof(buffer), "PWD:%.14s", password);
        } 
        App_OLED_ShowString(0, 1, buffer, 8);
        // 第4行：目标IP
        snprintf(buffer, sizeof(buffer), "T_IP:%.14s", target_ip);
        App_OLED_ShowString(0, 2, buffer, 8);
    }
    
    // 第5行：IP地址
    if (ip != NULL) {
        char ip_buffer[32];
        snprintf(ip_buffer, sizeof(ip_buffer), "IP:%.15s", ip);
        App_OLED_ShowString(0, 3, ip_buffer, 8);
    } 
}
// OLED显示VICON位置和姿态数据函数
void App_OLED_ShowViconData(mavlink_vicon_data_t *vicon_data)
{
    char buffer[64];

  
    // 显示位置数据（第5-7行）
    snprintf(buffer, sizeof(buffer), "X:%.2f Roll:%.2f", vicon_data->x, vicon_data->roll);
    App_OLED_ShowString(0, 5, buffer, 8);

    snprintf(buffer, sizeof(buffer), "Y:%.2f Pitch:%.2f", vicon_data->y, vicon_data->pitch);
    App_OLED_ShowString(0, 6, buffer, 8);

    snprintf(buffer, sizeof(buffer), "Z:%.2f Yaw:%.2f", vicon_data->z, vicon_data->yaw);
    App_OLED_ShowString(0, 7, buffer, 8);
}