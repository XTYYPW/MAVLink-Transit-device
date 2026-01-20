// Dri_http.c
#include <string.h>
#include <ctype.h>
#include "esp_log.h"
#include "esp_http_server.h"
#include "esp_wifi.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "Dri_http.h"
#include "Dri_wifi.h"
#include "App_OLED.h"
#include "Com_Config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdlib.h>  
#include "Dri_wifi.h"
static const char *TAG = "web_server";
static httpd_handle_t server = NULL;

// WiFi配置缓存（外部定义）
extern wifi_stru_t wifi_config_cache;


// HTML 配置页面
static const char *html_config_page =
    "<!DOCTYPE html>"
    "<html lang='zh-cn'>"
    "<head>"
    "    <meta charset='UTF-8'>"
    "    <meta name='viewport' content='width=device-width, initial-scale=1.0'>"
    "    <title>ESP32-C5 网络配置</title>"
    "    <link rel='icon' href='data:,'>"
    "    <style>"
    "        * { box-sizing: border-box; font-family: 'Segoe UI', Arial, sans-serif; }"
    "        body { background: linear-gradient(135deg, #6a11cb 0%, #2575fc 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; margin: 0; padding: 28px; }"
    "        .card { background: rgba(255, 255, 255, 0.95); border-radius: 16px; box-shadow: 0 8px 32px rgba(31, 38, 135, 0.37); backdrop-filter: blur(4px); width: 100%; max-width: 480px; padding: 40px 48px; }"
    "        .header { text-align: center; margin-bottom: 25px; }"
    "        .header h1 { color: #2c3e50; margin: 0 0 8px; font-weight: 600; }"
    "        .header p { color: #7f8c8d; margin: 0; font-size: 14px; }"
    "        .form-group { margin-bottom: 20px; position: relative; }"
    "        label { display: block; margin-bottom: 6px; color: #34495e; font-weight: 500; font-size: 14px; }"
    "        input { width: 100%; padding: 12px 15px; border: 2px solid #ede7ff; border-radius: 10px; font-size: 15px; outline: none; }"
    "        input:focus { border-color: #4d7cfe; box-shadow: 0 0 3px rgba(77, 124, 254, 0.2); }"
    "        input[type='password'] { letter-spacing: 2px; }"
    "        .btn { background: #4d7cfe; color: white; border: none; border-radius: 50px; padding: 14px 28px; font-size: 16px; font-weight: 600; cursor: pointer; display: block; width: 100%; margin-top: 10px; box-shadow: 0 4px 15px rgba(77, 124, 254, 0.3); }"
    "        .btn:hover { background: #3a6bff; transform: translateY(-2px); box-shadow: 0 6px 20px rgba(77, 124, 254, 0.4); }"
    "        .btn:active { transform: translateY(0); }"
    "        @media (max-width: 480px) { .card { padding: 30px 20px; } }"
    "    </style>"
    "</head>"
    "<body>"
    "    <div class='card'>"
    "        <div class='header'>"
    "            <h1>Wi-Fi 配置</h1>"
    "            <p>请为 ESP32-C5 配置网络连接</p>"
    "        </div>"
    "        <form action='/save' method='GET'>"
    "            <div class='form-group'>"
    "                <label for='ssid'>网络名称 (SSID)</label>"
    "                <input type='text' id='ssid' name='ssid' placeholder='输入您的 Wi-Fi 名称' required autofocus>"
    "            </div>"
    "            <div class='form-group'>"
    "                <label for='pass'>密码</label>"
    "                <input type='password' id='pass' name='pass' placeholder='输入 Wi-Fi 密码' required>"
    "            </div>"
    "            <div class='form-group'>"
    "                <label for='IP'>Target IP</label>"
    "                <input type='text' id='IP' name='IP' placeholder='输入 IP 标识'>"
    "            </div>"
    "            <button type='submit' class='btn'>连接网络</button>"
    "        </form>"
    "    </div>"
    "</body>"
    "</html>";

// HTML 处理中页面
static const char *html_processing_page =
    "<!DOCTYPE html>"
    "<html lang='zh-CN'>"
    "<head>"
    "    <meta charset='UTF-8'>"
    "    <meta name='viewport' content='width=device-width, initial-scale=1.0'>"
    "    <meta http-equiv='refresh' content='4;url=/status'>"
    "    <title>网络配置中</title>"
    "    <link rel='icon' href='data:,'>"
    "    <style>"
    "        * { box-sizing: border-box; margin: 0; padding: 0; font-family: 'Segoe UI', 'PingFang SC', sans-serif; }"
    "        body { background: linear-gradient(135deg, #6a11cb 0%, #2575fc 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 28px; }"
    "        .card { background: rgba(255, 255, 255, 0.95); border-radius: 20px; box-shadow: 0 15px 38px rgba(0, 0, 0, 0.15); max-width: 500px; width: 100%; padding: 48px; text-align: center; }"
    "        h1 { color: #2c3e50; margin-bottom: 28px; font-weight: 600; }"
    "        p { color: #7f8c8d; margin-bottom: 38px; line-height: 1.6; }"
    "        .loader { width: 80px; height: 80px; margin: 0 auto 30px; position: relative; }"
    "        .loader-circle { position: absolute; width: 100%; height: 100%; border: 6px solid transparent; border-top-color: #4d7cfe; border-radius: 50%; animation: spin 1.5s cubic-bezier(0.4, 0.1, 0.2, 0.8) infinite; }"
    "        .loader-circle:nth-child(2) { border-top-color: #6a11cb; animation-delay: -0.5s; }"
    "        @keyframes spin { 0% { transform: rotate(0deg); } 100% { transform: rotate(360deg); } }"
    "        .status-bar { height: 8px; background: #e0e7ff; border-radius: 4px; margin: 25px 0; overflow: hidden; }"
    "        .progress { height: 100%; width: 45%; background: linear-gradient(90deg, #4d7cfe, #6a11cb); border-radius: 4px; animation: pulse 2s infinite; }"
    "        @keyframes pulse { 0% { opacity: 0.9; } 50% { opacity: 0.6; } 100% { opacity: 0.9; } }"
    "        .tip { background: #f0f8ff; border-left: 4px solid #4d7cfe; padding: 12px; text-align: left; border-radius: 0 8px 8px 0; margin-top: 25px; }"
    "        @media (max-width: 480px) { .card { padding: 38px 20px; } }"
    "    </style>"
    "</head>"
    "<body>"
    "    <div class='card'>"
    "        <div class='loader'>"
    "            <div class='loader-circle'></div>"
    "            <div class='loader-circle'></div>"
    "        </div>"
    "        <h1>网络配置中，请稍候</h1>"
    "        <p>设备正在连接您指定的 Wi-Fi 网络，此过程可能需要 3-5 秒</p>"
    "        <div class='status-bar'><div class='progress'></div></div>"
    "        <div class='tip'>"
    "            <strong>小提示</strong> 连接成功后本页面将自动关闭。长时间未响应，请检查密码是否正确或重启设备。"
    "        </div>"
    "    </div>"
    "</body>"
    "</html>";

// HTML 成功页面
static const char *html_success_page =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "    <meta charset='utf-8'>"
    "    <title>连接成功</title>"
    "    <meta http-equiv='refresh' content='10;url=/close'>"
    "    <style>"
    "        body { font-family: Arial; text-align: center; margin-top: 15%; background: linear-gradient(135deg, #6a11cb 0%, #2575fc 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 20px; }"
    "        .card { background: white; padding: 40px; border-radius: 20px; box-shadow: 0 15px 38px rgba(0, 0, 0, 0.15); max-width: 500px; }"
    "        h2 { color: #2ecc71; margin-bottom: 20px; }"
    "        p { color: #7f8c8d; margin-bottom: 30px; }"
    "        .btn { background: #4d7cfe; color: white; border: none; border-radius: 50px; padding: 12px 24px; font-size: 16px; cursor: pointer; margin: 10px; }"
    "        .btn:hover { background: #3a6bff; }"
    "        .countdown { color: #e74c3c; font-weight: bold; margin-top: 20px; }"
    "    </style>"
    "</head>"
    "<body>"
    "    <div class='card'>"
    "        <h2>🎉 Wi-Fi 连接成功！</h2>"
    "        <p>设备已成功连接到网络，AP热点将在10秒后关闭。</p>"
    "        <button class='btn' onclick='window.close()'>立即关闭</button>"
    "        <div class='countdown'>自动关闭倒计时: <span id='timer'>10</span>秒</div>"
    "    </div>"
    "    <script>"
    "        var count = 10;"
    "        var timer = document.getElementById('timer');"
    "        var countdown = setInterval(function() {"
    "            count--;"
    "            timer.textContent = count;"
    "            if (count <= 0) {"
    "                clearInterval(countdown);"
    "                window.close();"
    "            }"
    "        }, 1000);"
    "    </script>"
    "</body>"
    "</html>";

// HTML 失败页面
static const char *html_fail_page =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "    <meta charset='utf-8'>"
    "    <title>连接失败</title>"
    "    <style>"
    "        body { font-family: Arial; text-align: center; margin-top: 15%; background: linear-gradient(135deg, #6a11cb 0%, #2575fc 100%); min-height: 100vh; display: flex; justify-content: center; align-items: center; padding: 20px; }"
    "        .card { background: white; padding: 40px; border-radius: 20px; box-shadow: 0 15px 38px rgba(0, 0, 0, 0.15); max-width: 500px; }"
    "        h2 { color: #e74c3c; margin-bottom: 20px; }"
    "        p { color: #7f8c8d; margin-bottom: 30px; }"
    "        .btn { background: #4d7cfe; color: white; border: none; border-radius: 50px; padding: 12px 24px; font-size: 16px; cursor: pointer; margin: 10px; }"
    "        .btn:hover { background: #3a6bff; }"
    "    </style>"
    "</head>"
    "<body>"
    "    <div class='card'>"
    "        <h2>❌ 连接失败</h2>"
    "        <p>请检查密码是否正确，或信号是否太弱。</p>"
    "        <button class='btn' onclick='location.href=\"/home\"'>重新配置</button>"
    "    </div>"
    "</body>"
    "</html>";

// HTML 关闭页面
static const char *html_close_page =
    "<!DOCTYPE html>"
    "<html>"
    "<head>"
    "    <meta charset='utf-8'>"
    "    <title>页面已关闭</title>"
    "    <script>"
    "        setTimeout(function() { window.close(); }, 1000);"
    "    </script>"
    "</head>"
    "<body>"
    "    <p>页面即将关闭...</p>"
    "</body>"
    "</html>";

// URL解码函数
static void url_decode(char *str) {
    if (!str) return;
    
    char *src = str;
    char *dst = str;
    
     while (*src) {
        if (*src == '+') {
            *dst = ' ';
        } else if (*src == '%') {
            // 检查后面两个字符是否为十六进制数字
            unsigned char c1 = (unsigned char)src[1];
            unsigned char c2 = (unsigned char)src[2];
            
            if (isxdigit(c1) && isxdigit(c2)) {
                char hex[3];
                hex[0] = (char)c1;
                hex[1] = (char)c2;
                hex[2] = '\0';
                
                char *endptr;
                unsigned long val = strtoul(hex, &endptr, 16);
                
                if (endptr != hex) {  // 确保转换成功
                    *dst = (char)val;
                } else {
                    *dst = *src;  // 转换失败，保留原字符
                }
                src += 2;
            } else {
                *dst = *src;  // 格式错误，保留原字符
            }
        } else {
            *dst = *src;
        }
        dst++;
        if (*src) src++;
    }
    *dst = '\0';
}

// 处理根页面请求
static esp_err_t handle_root(httpd_req_t *req) {
    ESP_LOGI(TAG, "处理根页面请求");
    httpd_resp_send(req, html_config_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// 处理配置保存请求
static esp_err_t handle_save_config(httpd_req_t *req) {
    ESP_LOGI(TAG, "处理配置保存请求");
    
    // 获取查询字符串
    char query[512] = {0};
    esp_err_t ret = httpd_req_get_url_query_str(req, query, sizeof(query));
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "获取查询字符串失败");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "无效请求");
        return ESP_FAIL;
    }
    
    // 初始化配置缓存
    memset(&wifi_config_cache, 0, sizeof(wifi_config_cache));
    
    // 解析SSID
    char ssid[64] = {0};
    if (httpd_query_key_value(query, "ssid", ssid, sizeof(ssid)) == ESP_OK) {
        url_decode(ssid);
        strncpy(wifi_config_cache.ssid, ssid, sizeof(wifi_config_cache.ssid) - 1);
        ESP_LOGI(TAG, "接收到SSID: %s", wifi_config_cache.ssid);
    } else {
        ESP_LOGE(TAG, "未找到SSID参数");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "缺少SSID参数");
        return ESP_FAIL;
    }
    
    // 解析密码
    char password[64] = {0};
    if (httpd_query_key_value(query, "pass", password, sizeof(password)) == ESP_OK) {
        url_decode(password);
        strncpy(wifi_config_cache.password, password, sizeof(wifi_config_cache.password) - 1);
        ESP_LOGI(TAG, "接收到密码");
    } else {
        ESP_LOGE(TAG, "未找到密码参数");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "缺少密码参数");
        return ESP_FAIL;
    }
    
    // 解析目标IP
    char target_ip[64] = {0};
    if (httpd_query_key_value(query, "IP", target_ip, sizeof(target_ip)) == ESP_OK) {
        url_decode(target_ip);
        strncpy(wifi_config_cache.target_ip, target_ip, sizeof(wifi_config_cache.target_ip) - 1);
        ESP_LOGI(TAG, "接收到目标IP: %s", wifi_config_cache.target_ip);
    } else {
        // 目标IP是可选的
        wifi_config_cache.target_ip[0] = '\0';
    }
    
    // 保存配置到NVS
    nvs_handle_t nvs_handle;
    ret = nvs_open("wifi_config", NVS_READWRITE, &nvs_handle);
    if (ret == ESP_OK) {
        nvs_set_str(nvs_handle, "ssid", wifi_config_cache.ssid);
        nvs_set_str(nvs_handle, "password", wifi_config_cache.password);
        if (strlen(wifi_config_cache.target_ip) > 0) {
            nvs_set_str(nvs_handle, "target_ip", wifi_config_cache.target_ip);
        }
        nvs_commit(nvs_handle);
        nvs_close(nvs_handle);
        ESP_LOGI(TAG, "WiFi配置已保存到NVS");
        Dri_WiFi_SetConfig(&wifi_config_cache);
    } else {
        ESP_LOGE(TAG, "NVS保存失败: %s", esp_err_to_name(ret));
    }
    
  
    
    // 返回处理中页面（会自动跳转到/status）
    httpd_resp_send(req, html_processing_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// 处理状态检查请求
// Dri_http.c

static esp_err_t handle_status_check(httpd_req_t *req) {
    ESP_LOGI(TAG, "正在检查 WiFi 连接状态...");

    // 调用包装好的接口，等待最多 15 秒
    if (Dri_WiFi_WaitConnectResult(15000)) {
        ESP_LOGI(TAG, "连接成功，跳转 success");
        httpd_resp_set_status(req, "302 Found");
        httpd_resp_set_hdr(req, "Location", "/success");
        httpd_resp_send(req, NULL, 0);
    } else {
        ESP_LOGW(TAG, "连接失败或超时，跳转 fail");
        httpd_resp_set_status(req, "302 Found");
        httpd_resp_set_hdr(req, "Location", "/fail");
        httpd_resp_send(req, NULL, 0);
    }
    return ESP_OK;
}


// 处理成功页面请求
static esp_err_t handle_success(httpd_req_t *req) {
    ESP_LOGI(TAG, "显示成功页面");
    httpd_resp_send(req, html_success_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}
 
// 处理失败页面请求
static esp_err_t handle_fail(httpd_req_t *req) {
    ESP_LOGI(TAG, "显示失败页面");
    httpd_resp_send(req, html_fail_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// 处理关闭页面请求
static esp_err_t handle_close(httpd_req_t *req) {
    ESP_LOGI(TAG, "关闭页面请求");
    httpd_resp_send(req, html_close_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

// 关闭AP模式的任务
static void disable_ap_task(void *pvParameters) {
    ESP_LOGI(TAG, "等待10秒后关闭AP模式...");
    vTaskDelay(pdMS_TO_TICKS(10000));
    
    // 获取WiFi模式
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) == ESP_OK) {
        if (mode == WIFI_MODE_APSTA) {
            // 切换到纯STA模式
            esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "AP模式已关闭，切换到纯STA模式");
            } else {
                ESP_LOGE(TAG, "AP模式关闭失败: %s", esp_err_to_name(ret));
            }
        }
    }
    
    // 停止HTTP服务器
    if (server) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "HTTP服务器已停止");
    }
    
    vTaskDelete(NULL);
}

// 启动Web服务器
esp_err_t Dri_start_webserver(void) {
    ESP_LOGI(TAG, "启动HTTP服务器...");
    
    // 配置HTTP服务器
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = 80;
    config.max_uri_handlers = 16;
    config.stack_size = 8192;
    config.lru_purge_enable = true;
    
    // 启动服务器
    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "HTTP服务器启动失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 注册URI处理器
    httpd_uri_t uri_handlers[] = {
        {.uri = "/", .method = HTTP_GET, .handler = handle_root},
        {.uri = "/home", .method = HTTP_GET, .handler = handle_root},
        {.uri = "/save", .method = HTTP_GET, .handler = handle_save_config},
        {.uri = "/status", .method = HTTP_GET, .handler = handle_status_check},
        {.uri = "/success", .method = HTTP_GET, .handler = handle_success},
        {.uri = "/fail", .method = HTTP_GET, .handler = handle_fail},
        {.uri = "/close", .method = HTTP_GET, .handler = handle_close}
    };
    
    for (int i = 0; i < sizeof(uri_handlers) / sizeof(uri_handlers[0]); i++) {
        ret = httpd_register_uri_handler(server, &uri_handlers[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "注册URI处理器失败: %s", esp_err_to_name(ret));
            httpd_stop(server);
            server = NULL;
            return ret;
        }
    }
    
    ESP_LOGI(TAG, "HTTP服务器启动成功，监听端口: %d", config.server_port);
    return ESP_OK;
}

// 停止Web服务器
void Dri_stop_webserver(void) {
    if (server) {
        httpd_stop(server);
        server = NULL;
        ESP_LOGI(TAG, "HTTP服务器已停止");
    }
}

// 触发关闭AP模式
void Dri_trigger_disable_ap(void) {
    xTaskCreate(disable_ap_task, "disable_ap_task", 4096, NULL, 5, NULL);
}