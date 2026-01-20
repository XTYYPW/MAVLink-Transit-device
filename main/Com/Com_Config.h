#ifndef __COM_CONFIG_H__
#define __COM_CONFIG_H__

#include "driver/gpio.h"


//OLED屏幕配置---------------------
#define SDA_PIN  GPIO_NUM_5
#define SCL_PIN  GPIO_NUM_4
#define I2C_ADDR SH1106_DEFAULT_ADDR
#define I2C_PORT SH1106_DEFAULT_PORT



// MAVLink UART 配置
#define MAVLINK_UART_NUM   UART_NUM_1
#define MAVLINK_BAUDRATE   115200 
#define MAVLINK_UART_TX_PIN 14
#define MAVLINK_UART_RX_PIN 13

//定义一个结构体用来存储WiFi STA配置，包括SSID、密码和目标IP
typedef struct {
    char ssid[33];
    char password[65];
    char target_ip[33];

} wifi_stru_t;

// VICON位置估计数据结构体
typedef struct {
    float x;             // X位置（米）
    float y;             // Y位置（米）
    float z;             // Z位置（米）
    float roll;          // Roll角度（弧度）
    float pitch;         // Pitch角度（弧度）
    float yaw;           // Yaw角度（弧度）
} mavlink_vicon_data_t;

// 显示页面枚举
typedef enum {
    DISPLAY_PAGE_WIFI_CONFIG = 0,  // WiFi配置页面
    DISPLAY_PAGE_VICON_DATA = 1    // VICON数据页面
} display_page_t;
#endif /* __COM_CONFIG_H__ */