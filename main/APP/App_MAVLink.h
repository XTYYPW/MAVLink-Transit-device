#ifndef __APP_MAVLINK_H__
#define __APP_MAVLINK_H__

#include "Dri_MAVLink_UART.h"
#include "Dri_UDP_MAVLink.h"
#include <esp_netif.h>  // 添加网络接口头文件
#include <esp_wifi.h>   // 添加WiFi头文件
#include "esp_task_wdt.h"   
#include <math.h>
#include "App_OLED.h"
#include "Dri_nvs.h"
#include "Com_Config.h"

// MAVLink 通过串口输出
void mavlink_output_uart(void);
// MAVLink 通过 UDP 输入
void udp_input_mavlink(void);



#endif /* __APP_MAVLINK_H__ */