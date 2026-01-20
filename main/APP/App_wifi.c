#include "App_wifi.h"
#include "Dri_nvs.h"
#include "Dri_wifi.h"
#include "Int_Key.h"
#include "Dri_HTTP.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_wifi.h"

static const char *TAG = "App_Wifi";
// 新增WiFi管理任务函数
static void wifi_manager_task(void *pvParameter)
{
    while (1)
    {
        wifi_state_t state = Dri_WiFi_GetState();

        if (state == WIFI_STATE_STA_CONNECTED)
        {
            // 已连接，什么都不做
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
        else if (state == WIFI_STATE_STA_FAILED)
        {
            ESP_LOGW(TAG, "WiFi失败状态，开始重连流程...");

            static int reconnect_attempts = 0;
            reconnect_attempts++;

            if (reconnect_attempts <= 3)
            {
                ESP_LOGI(TAG, "第 %d 次重连尝试", reconnect_attempts);
                Dri_WiFi_ConnectFromNVS();
                vTaskDelay(pdMS_TO_TICKS(20000));
            }
            else if (reconnect_attempts <= 10)
            {
                ESP_LOGW(TAG, "第 %d 次重连尝试（长间隔）", reconnect_attempts);
                Dri_WiFi_ConnectFromNVS();
                vTaskDelay(pdMS_TO_TICKS(60000));
            }
            else
            {
                ESP_LOGE(TAG, "重连失败次数过多，进入AP配网模式");

                reconnect_attempts = 0;

                Dri_NVS_ClearWiFiConfig();
                App_Wifi_SetFirstBoot(true);

                Dri_trigger_disable_ap();

                Dri_WiFi_WaitForConfig();
            }
        }
        else
        {
            // INIT / CONNECTING / AP_MODE
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

void App_Wifi_Run(void)
{
    ESP_LOGI(TAG, "========== 系统启动 ==========");

    // 1. 初始化NVS
    if (!Dri_NVS_Init()) {
        ESP_LOGE(TAG, "NVS初始化失败，重启系统");
        esp_restart();
    }

    // 2. 初始化WiFi
    Dri_WiFi_Init();

    // 3. 初始化按键
    Int_key_init();

    // 4. 配网逻辑块
    if (App_Wifi_IsFirstBoot()) 
    {
        ESP_LOGI(TAG, "首次启动或配置已清除，进入AP配网模式");
        
        // 4.1 启动配网环境（只启动一次）
        Dri_WiFi_StartAP();
        Dri_start_webserver();

        // 4.2 使用循环，直到配网成功为止
        while (1) 
        {
            // ESP_LOGI(TAG, "等待用户通过网页提交配置并连接...");
            
            // 等待连接结果（此函数内部应等待 WIFI_CONNECTED_BIT 或 WIFI_FAIL_BIT）
            // 注意：当用户在网页点“提交”时，Dri_WiFi_SetConfig 会触发底层连接
            if (Dri_WiFi_WaitConnectResult(60000)) // 给用户60秒时间操作
            { 
                ESP_LOGI(TAG, "检测到连接成功，准备进入正常模式");
                
                // 成功后才标记非首次启动
                App_Wifi_SetFirstBoot(false);

                vTaskDelay(pdMS_TO_TICKS(5000)); // 让用户看清成功页面

                // 清场：关闭配网专用的热点和服务器
                Dri_stop_webserver();
                Dri_WiFi_StopAP();
                
                break; //配网成功，跳出 while 循环
            } 
             else 
            {
                //延时
                vTaskDelay(pdMS_TO_TICKS(1000));
                ESP_LOGW(TAG, "连接未成功，继续等待用户配置...");
                // 可以在这里添加一些超时处理逻辑
            } 
        }
    } 
    else 
    {
        // 5. 非首次启动，直接尝试连接
        ESP_LOGI(TAG, "非首次启动，尝试连接保存的WiFi");
        Dri_WiFi_ConnectFromNVS();
        // 注意：非首次启动不需要 WaitConnectResult，因为后台有 wifi_manager_task 负责监控
    }

    ESP_LOGI(TAG, "========== 系统启动完成 ==========");

    // 6. 创建WiFi管理任务（监控连接、掉线重连）
    xTaskCreate(wifi_manager_task, "wifi_manager", 4096, NULL, 5, NULL);
}
bool App_Wifi_IsFirstBoot(void)
{
    bool first_boot = false;
    Dri_NVS_ReadBool("sys", "first_boot", &first_boot, true);
    return first_boot;
}

void App_Wifi_SetFirstBoot(bool first)
{
    Dri_NVS_WriteBool("sys", "first_boot", first);
}