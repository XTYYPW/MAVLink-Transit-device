// Dri_WiFi.c - 修复版本
#include "Dri_WiFi.h"
#include "Dri_NVS.h"        
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"      
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include <string.h>

static const char *TAG = "Dri_WiFi";

// ==== 全局变量定义 ====
wifi_stru_t wifi_config_cache = {0};      
     

static EventGroupHandle_t s_wifi_event_group = NULL;
static const int WIFI_CONNECTED_BIT = BIT0;
static const int WIFI_FAIL_BIT = BIT1;
static const int WIFI_CONFIG_RECEIVED_BIT = BIT2;

static wifi_state_t s_wifi_state = WIFI_STATE_INIT;
static wifi_stru_t s_current_config;

static esp_netif_t *sta_netif = NULL;
static esp_netif_t *ap_netif = NULL;
// AP配置
#define AP_SSID "ESP32-C5_Config"
#define AP_PASSWORD "12345678"
#define AP_CHANNEL 1
#define MAX_STA_CONN 4

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_AP_START:
                ESP_LOGI(TAG, "AP模式启动");
                s_wifi_state = WIFI_STATE_AP_MODE;
                break;
                
            case WIFI_EVENT_AP_STOP:
                ESP_LOGI(TAG, "AP模式停止");
                break;
                
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "STA模式启动");
                break;
                
            case WIFI_EVENT_STA_DISCONNECTED:
         
                ESP_LOGW(TAG, "STA断开连接");
                
                if (s_wifi_event_group) {
                    xEventGroupSetBits(s_wifi_event_group, WIFI_FAIL_BIT);
                }
                s_wifi_state = WIFI_STATE_STA_FAILED;
                break;
                
            case WIFI_EVENT_AP_STACONNECTED:
                ESP_LOGI(TAG, "设备连接到AP");
                break;
        }
    } else if (event_base == IP_EVENT) {
        if (event_id == IP_EVENT_STA_GOT_IP) {
         
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "获取到IP: " IPSTR, IP2STR(&event->ip_info.ip));
            
            s_wifi_state = WIFI_STATE_STA_CONNECTED; // 必须手动更新这个内部状态

            // 将IP地址转换为字符串
            char ip_str[16];
            snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&event->ip_info.ip));
            ESP_LOGI(TAG, "获取到IP: %s", ip_str);
            
            // 在OLED上显示所有网络信息
            App_OLED_ShowNetworkInfo(ip_str);
            if (s_wifi_event_group) {
                xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
            }
        }
    }
}

void Dri_WiFi_Init(void)
{
    ESP_LOGI(TAG, "初始化WiFi...");
    
    // 1. 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());
    
    // 2. 创建事件循环
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // 3. 创建事件组
    s_wifi_event_group = xEventGroupCreate();
    if (!s_wifi_event_group) {
        ESP_LOGE(TAG, "创建事件组失败");
        return;
    }
    
    // 4. 注册事件处理器
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                    ESP_EVENT_ANY_ID,
                    &wifi_event_handler,
                    NULL,
                    NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                    IP_EVENT_STA_GOT_IP,
                    &wifi_event_handler,
                    NULL,
                    NULL));
    
    // 5. 初始化WiFi驱动
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    

    sta_netif = esp_netif_create_default_wifi_sta();
    ap_netif = esp_netif_create_default_wifi_ap();
    ESP_LOGI(TAG, "WiFi初始化完成");
}

bool Dri_WiFi_StartAP(void)
{
    ESP_LOGI(TAG, "启动AP模式...");

    //清理屏幕显示未连接
    App_OLED_Clear(0,7);
    App_OLED_ShowString(20, 0, "APWifi MODE", 16);
    App_OLED_ShowString(0, 3, "APID:ESP32-C5_Config", 8);
    App_OLED_ShowString(0, 5, "APPassword:12345678", 8);

    
    // 1. 创建AP网络接口

    if (!ap_netif) {
        ESP_LOGE(TAG, "创建AP网络接口失败");
        return false;
    }
    
    // 2. 设置AP配置
    wifi_config_t ap_config = {
        .ap = {
            .ssid = AP_SSID,
            .ssid_len = strlen(AP_SSID),
            .channel = AP_CHANNEL,
            .password = AP_PASSWORD,
            .max_connection = MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA2_PSK,
            .pmf_cfg = {
                .required = false,
            },
        },
    };
    
    // 3. 设置WiFi为APSTA模式（允许同时运行AP和STA）
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_APSTA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置WiFi模式失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    // 4. 设置AP配置
    ret = esp_wifi_set_config(WIFI_IF_AP, &ap_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置AP配置失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    // 5. 启动WiFi
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "启动WiFi失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    ESP_LOGI(TAG, "AP热点启动: SSID=%s, Password=%s", AP_SSID, AP_PASSWORD);
    return true;
}

void Dri_WiFi_StopAP(void)
{
    /* ESP_LOGI(TAG, "准备停止AP热点，延时10秒显示成功页面...");
    
    // 延时10秒，让用户有足够时间看到成功的HTML页面
    vTaskDelay(pdMS_TO_TICKS(10000)); */
    
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "AP热点已停止，切换到纯STA模式");
    } else {
        ESP_LOGE(TAG, "停止AP模式失败: %s", esp_err_to_name(ret));
    }
}

bool Dri_WiFi_ConnectFromNVS(void)
{
    ESP_LOGI(TAG, "尝试从NVS连接WiFi...");
    
    // 从NVS读取配置
    wifi_stru_t config;
    if (!Dri_NVS_ReadWiFiConfig(&config)) {
        ESP_LOGE(TAG, "未找到WiFi配置");
        return false;
    }
    
    // 检查配置有效性
    if (strlen(config.ssid) == 0) {
        ESP_LOGE(TAG, "SSID为空");
        return false;
    }
    
    ESP_LOGI(TAG, "读取到配置: SSID=%s, 密码长度=%d", 
             config.ssid, strlen(config.password));
    
    // ==== 重要：先停止WiFi，然后重新初始化 ====
    ESP_LOGI(TAG, "停止WiFi...");
    esp_wifi_stop();
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // ==== 重新初始化网络接口 ====
    ESP_LOGI(TAG, "重新初始化网络接口...");
    
    // 销毁现有的STA接口（如果存在）
    esp_netif_t *sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (sta_netif) {
        esp_netif_destroy(sta_netif);
        ESP_LOGI(TAG, "销毁旧的STA接口");
    }
    
    // 创建新的STA网络接口
    esp_netif_create_default_wifi_sta();
    ESP_LOGI(TAG, "创建新的STA接口");
    
    // 设置STA配置
    wifi_config_t sta_config = {
        .sta = {
            .ssid = {0},
            .password = {0},
            .threshold = {
                .authmode = WIFI_AUTH_WPA2_PSK,
            },
            .pmf_cfg = {
                .capable = true,
                .required = false
            },
            .failure_retry_cnt = 3,  // 增加重试次数
        },
    };
    
    // 复制SSID和密码
    strncpy((char *)sta_config.sta.ssid, config.ssid, sizeof(sta_config.sta.ssid) - 1);
    strncpy((char *)sta_config.sta.password, config.password, sizeof(sta_config.sta.password) - 1);
    
    ESP_LOGI(TAG, "设置STA配置: SSID=%s", config.ssid);
    
    // 设置WiFi为STA模式
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置STA模式失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    // 设置STA配置
    ret = esp_wifi_set_config(WIFI_IF_STA, &sta_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置STA配置失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    // 启动WiFi
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "启动WiFi失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    ESP_LOGI(TAG, "WiFi已启动，开始连接...");
    
    // 连接WiFi
    ret = esp_wifi_connect();
if (ret == ESP_ERR_WIFI_CONN) {
    ESP_LOGI(TAG, "STA 已在连接中，忽略本次 connect");
} else if (ret != ESP_OK) {
    ESP_LOGE(TAG, "esp_wifi_connect 失败: %s", esp_err_to_name(ret));
    return false;
}

    
    // 等待连接结果（增加等待时间）
    s_wifi_state = WIFI_STATE_STA_CONNECTING;
    ESP_LOGI(TAG, "等待WiFi连接和获取IP...");
    
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                          WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                          pdFALSE,
                                          pdFALSE,
                                          pdMS_TO_TICKS(20000)); // 增加为20秒
    
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "WiFi连接成功并获取到IP");
        s_wifi_state = WIFI_STATE_STA_CONNECTED;
       
       
        return true;
    } else if (bits & WIFI_FAIL_BIT) {
        ESP_LOGW(TAG, "WiFi连接失败");
        s_wifi_state = WIFI_STATE_STA_FAILED;
     
        return false;
    } else {
        ESP_LOGW(TAG, "WiFi连接超时");
        s_wifi_state = WIFI_STATE_STA_FAILED;
        
        return false;
    }
}

void Dri_WiFi_WaitForConfig(void)
{
    ESP_LOGI(TAG, "等待配网配置...");
    
    if (!s_wifi_event_group) {
        ESP_LOGE(TAG, "事件组未初始化");
        return;
    }
    
    // 等待收到配置信号
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                          WIFI_CONFIG_RECEIVED_BIT,
                                          pdFALSE,
                                          pdFALSE,
                                          portMAX_DELAY);
    
    if (bits & WIFI_CONFIG_RECEIVED_BIT) {
        ESP_LOGI(TAG, "收到WiFi配置");
    }
}

wifi_state_t Dri_WiFi_GetState(void)
{
    return s_wifi_state;
}

bool Dri_WiFi_IsConnected(void)
{
    return (s_wifi_state == WIFI_STATE_STA_CONNECTED);
}

void Dri_WiFi_SetConfig(wifi_stru_t *config)
{
    if (!config) return;
    
    // 1. 保存到 NVS 
    Dri_NVS_WriteWiFiConfig(config);
    
    // 2. 立即应用配置到 WiFi 硬件
    wifi_config_t sta_config = {0};
    strncpy((char *)sta_config.sta.ssid, config->ssid, sizeof(sta_config.sta.ssid));
    strncpy((char *)sta_config.sta.password, config->password, sizeof(sta_config.sta.password));
    
    esp_wifi_set_config(WIFI_IF_STA, &sta_config);
    esp_netif_t *sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    esp_netif_dhcpc_stop(sta_netif);
    esp_netif_dhcpc_start(sta_netif);
    esp_wifi_connect(); // 关键：立即触发连接动作
    
    // 3. 解除 App_wifi.c 的阻塞
    xEventGroupSetBits(s_wifi_event_group, IP_EVENT_STA_GOT_IP);
    
    ESP_LOGI(TAG, "WiFi配置已设置并保存: SSID=%s", config->ssid);
}

// 添加一个辅助函数：断开并重新连接
void Dri_WiFi_Reconnect(void)
{
    ESP_LOGI(TAG, "重新连接WiFi...");
    
    // 断开当前连接
    esp_wifi_disconnect();
    
    // 稍等片刻
    vTaskDelay(pdMS_TO_TICKS(100));
    
    // 重新连接
    esp_wifi_connect();
}

// 添加一个辅助函数：获取当前连接状态
bool Dri_WiFi_IsAPMode(void)
{
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) == ESP_OK) {
        return (mode == WIFI_MODE_APSTA || mode == WIFI_MODE_AP);
    }
    return false;
}


void Dri_WiFi_PrintStatus(void)
{
    wifi_ap_record_t ap_info;
    esp_err_t ret = esp_wifi_sta_get_ap_info(&ap_info);
    
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "=== WiFi状态 ===");
        ESP_LOGI(TAG, "已连接: %s", ap_info.ssid);
        ESP_LOGI(TAG, "信号: %d dBm", ap_info.rssi);
        
        // 获取IP地址
        esp_netif_t *sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
        if (sta_netif) {
            esp_netif_ip_info_t ip_info;
            if (esp_netif_get_ip_info(sta_netif, &ip_info) == ESP_OK) {
                ESP_LOGI(TAG, "IP: " IPSTR, IP2STR(&ip_info.ip));
            }
        }
    } else {
        ESP_LOGW(TAG, "WiFi未连接");
    }
}

bool Dri_WiFi_WaitConnectResult(uint32_t timeout_ms) {
    if (s_wifi_event_group == NULL) return false;

    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE, 
                                           pdFALSE, 
                                           pdMS_TO_TICKS(timeout_ms));
                                           
    return (bits & WIFI_CONNECTED_BIT) != 0;
}