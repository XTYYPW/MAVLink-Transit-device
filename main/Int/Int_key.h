#ifndef __INT_KEY_H__
#define __INT_KEY_H__

#include <driver/gpio.h>
#include "wifi_provisioning/manager.h"
#include "nvs_flash.h"
#include "App_MAVLink.h"
#include "App_OLED.h"
#include "Com_Config.h"
#include <esp_log.h>

// wifi_stru_t wifi_config;

#define KEY_OPEN_WIFI  GPIO_NUM_10
#define KEY_WIFI_NUM  GPIO_NUM_37
#define KEY_OLED_NUM  GPIO_NUM_38



// 全局变量声明
// extern display_page_t current_display_page;
// extern bool is_vicon_data_received;
// extern mavlink_vicon_data_t latest_vicon_data;


void Int_key_init(void);
// void update_display(void);


#endif /* __INT_KEY_H__ */