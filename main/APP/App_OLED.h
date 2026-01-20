#ifndef __APP_OLED_H__
#define __APP_OLED_H__

#include "Int_SH1106.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Com_Config.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <math.h>

void App_OLED_Init(void);
void App_OLED_ShowString(uint8_t x, uint8_t y, const char *str, uint8_t size);
/**
 * @brief 清除OLED指定页面区域
 * 
 * @param start_page 开始页面（0-7）
 * @param end_page 结束页面（0-7）
 */
void App_OLED_Clear(uint8_t start_page, uint8_t end_page);
void App_OLED_ShowIcon(void);

void App_OLED_ShowNetworkInfo(const char *ip);

// OLED显示VICON位置和姿态数据函数
void App_OLED_ShowViconData(mavlink_vicon_data_t* vicon_data);


#endif /* __APP_OLED_H__ */