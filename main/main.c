
 #include "driver/gpio.h"
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "App_wifi.h"
#include "Dri/Dri_wifi.h"
#include "Dri/Dri_http.h"
#include "App_OLED.h"
#include "esp_log.h"
#include "App_MAVLink.h"

//验证消息FD 06 00 00 E3 FF BE 42 00 00 02 00 01 01 02 01 A8 22


void app_main(void)
{
    App_OLED_Init();
    // 初始化 WiFi
    App_Wifi_Run();

    printf("WiFi初始化完成\n");
    // 初始化 MAVLink 通信
    udp_input_mavlink();
    mavlink_output_uart();
}

