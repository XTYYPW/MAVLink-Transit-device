// Dri_NVS.c
#include "Dri_nvs.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "Dri_NVS";
static const char *WIFI_NAMESPACE = "wifi_config";
static const char *SYS_NAMESPACE = "system";

bool Dri_NVS_Init(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS初始化失败: %s", esp_err_to_name(ret));
        return false;
    }
    
    ESP_LOGI(TAG, "NVS初始化成功");
    return true;
}

bool Dri_NVS_WriteWiFiConfig(const wifi_stru_t *config)
{
    if (!config) return false;
    
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WIFI_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "打开NVS失败: %s", esp_err_to_name(err));
        return false;
    }
    
    // 保存SSID
    err = nvs_set_str(handle, "ssid", config->ssid);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存SSID失败: %s", esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }
    
    // 保存密码
    err = nvs_set_str(handle, "password", config->password);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存密码失败: %s", esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }
    
    // 保存Target IP
    err = nvs_set_str(handle, "target_ip", config->target_ip);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "保存Target IP失败: %s", esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }
    
    // 提交更改
    err = nvs_commit(handle);
    nvs_close(handle);
    
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "提交NVS更改失败: %s", esp_err_to_name(err));
        return false;
    }
    
    ESP_LOGI(TAG, "WiFi配置已保存: SSID=%s", config->ssid);
    return true;
}

bool Dri_NVS_ReadWiFiConfig(wifi_stru_t *config)
{
    if (!config) return false;
    
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WIFI_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "未找到WiFi配置");
        return false;
    }
    
    size_t required_size;
    
    // 读取SSID
    err = nvs_get_str(handle, "ssid", NULL, &required_size);
    if (err != ESP_OK || required_size > sizeof(config->ssid)) {
        ESP_LOGE(TAG, "读取SSID失败: %s", esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }
    nvs_get_str(handle, "ssid", config->ssid, &required_size);
    
    // 读取密码
    err = nvs_get_str(handle, "password", NULL, &required_size);
    if (err != ESP_OK || required_size > sizeof(config->password)) {
        ESP_LOGE(TAG, "读取密码失败: %s", esp_err_to_name(err));
        nvs_close(handle);
        return false;
    }
    nvs_get_str(handle, "password", config->password, &required_size);
    
    // 读取Target IP
    err = nvs_get_str(handle, "target_ip", NULL, &required_size);
    if (err != ESP_OK) {
        // Target IP可能不存在，设为空
        config->target_ip[0] = '\0';
    } else {
        nvs_get_str(handle, "target_ip", config->target_ip, &required_size);
    }
    
    nvs_close(handle);
    ESP_LOGI(TAG, "读取WiFi配置: SSID=%s", config->ssid);
    return true;
}

bool Dri_NVS_ClearWiFiConfig(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(WIFI_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return false;
    }
    
    err = nvs_erase_all(handle);
    nvs_commit(handle);
    nvs_close(handle);
    
    if (err == ESP_OK) {
        ESP_LOGI(TAG, "WiFi配置已清除");
        return true;
    }
    
    return false;
}

bool Dri_NVS_WriteBool(const char *key, const char *field, bool value)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(key, NVS_READWRITE, &handle);
    if (err != ESP_OK) return false;
    
    err = nvs_set_u8(handle, field, value ? 1 : 0);
    nvs_commit(handle);
    nvs_close(handle);
    
    return err == ESP_OK;
}

bool Dri_NVS_ReadBool(const char *key, const char *field, bool *value, bool default_val)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(key, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        *value = default_val;
        return false;
    }
    
    uint8_t val;
    err = nvs_get_u8(handle, field, &val);
    nvs_close(handle);
    
    if (err == ESP_OK) {
        *value = (val == 1);
        return true;
    }
    
    *value = default_val;
    return false;
}

bool Dri_NVS_EraseAll(void)
{
    esp_err_t ret = nvs_flash_erase();
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "NVS全部数据已清除");
        return true;
    }
    return false;
}