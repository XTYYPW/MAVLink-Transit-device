// Dri_WiFi.h
#ifndef __DRI_WIFI_H__
#define __DRI_WIFI_H__

#include <stdbool.h>
#include "Dri_NVS.h"
#include "Com_Config.h"
#include "App_OLED.h"

// WiFi状态枚举
typedef enum {
    WIFI_STATE_INIT,
    WIFI_STATE_AP_MODE,
    WIFI_STATE_STA_CONNECTING,
    WIFI_STATE_STA_CONNECTED,
    WIFI_STATE_STA_FAILED,
} wifi_state_t;

// 全局变量声明
extern wifi_stru_t wifi_config_cache;


void Dri_WiFi_Init(void);
bool Dri_WiFi_StartAP(void);
void Dri_WiFi_StopAP(void);
bool Dri_WiFi_ConnectFromNVS(void);
void Dri_WiFi_WaitForConfig(void);
wifi_state_t Dri_WiFi_GetState(void);
bool Dri_WiFi_IsConnected(void);
void Dri_WiFi_SetConfig(wifi_stru_t *config);
void Dri_WiFi_Reconnect(void);
bool Dri_WiFi_IsAPMode(void);
// Dri_wifi.h 中添加这行
void Dri_WiFi_PrintStatus(void);
bool Dri_WiFi_WaitConnectResult(uint32_t timeout_ms);
#endif