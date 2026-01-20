#include "App_MAVLink.h"
mavlink_serial_t mav_serial_port;

// 新增的全局变量
mavlink_udp_t mav_udp_port;

// VICON数据相关全局变量
mavlink_vicon_data_t latest_vicon_data = {0};
bool is_vicon_data_received = false;

mavlink_vicon_data_t vicon_data;

extern display_page_t current_display_page;
// extern void update_display(void);
// UDP读取任务
void mavlink_udp_read_task(void *pvParameters) {
    mavlink_message_t message;
    
    while (1) {
        // 1. 尝试从 UDP 接收 MAVLink 消息
        if (mavlink_udp_read_message(&mav_udp_port, &message)) {
            // 成功读取到一条 MAVLink 消息
            ESP_LOGI("UDP_READ_TASK", "Received MAVLink ID: %d, Seq: %d. Forwarding to UART.", message.msgid, message.seq);
             // 2. 检查是否为VICON_POSITION_ESTIMATE(104)消息
            if (message.msgid == MAVLINK_MSG_ID_VICON_POSITION_ESTIMATE) {
                mavlink_vicon_position_estimate_t vicon_msg;
                mavlink_msg_vicon_position_estimate_decode(&message, &vicon_msg);
                
                // 填充数据结构
                mavlink_vicon_data_t vicon_data;
                vicon_data.x = vicon_msg.x;
                vicon_data.y = vicon_msg.y;
                vicon_data.z = vicon_msg.z;
                vicon_data.roll = vicon_msg.roll;
                vicon_data.pitch = vicon_msg.pitch;
                vicon_data.yaw = vicon_msg.yaw;
                
                latest_vicon_data = vicon_data;
                is_vicon_data_received = true;
                
                // 如果当前显示的是VICON数据页面，则更新显示
        // if (current_display_page == DISPLAY_PAGE_VICON_DATA) {
        //         update_display();
        //      }
                App_OLED_ShowViconData(&vicon_data);
                ESP_LOGI("VICON", "VICON data: X=%.2f, Y=%.2f, Z=%.2f, R=%.2f, P=%.2f, Y=%.2f", 
                         vicon_data.x, vicon_data.y, vicon_data.z, 
                         vicon_data.roll, vicon_data.pitch, vicon_data.yaw);
            }
            // 2. 将接收到的 MAVLink 消息转发到 UART 
            //    使用全局的 mav_serial_port 结构体
            mavlink_serial_write_message(&mav_serial_port, &message);
            
        }
        vTaskDelay(pdMS_TO_TICKS(10)); // 稍微延时，避免空转占用 CPU
    }
    
}


//获取ESP32的IP地址
static const char* get_esp32_ip_address(void) {
    static char ip_str[16] = "192.168.4.255"; // 默认使用广播地址
    
    // 获取STA接口的IP地址
    esp_netif_t* sta_netif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (sta_netif) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(sta_netif, &ip_info) == ESP_OK) {
            if (ip_info.ip.addr != 0) {
                // 成功获取到IP地址
                snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&ip_info.ip));
                ESP_LOGI("UDP_MAVLINK", "Using ESP32 IP address: %s", ip_str);
                return ip_str;
            }
        }
    }
    
    // 如果STA没有IP，尝试获取AP接口的IP地址
    esp_netif_t* ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (ap_netif) {
        esp_netif_ip_info_t ip_info;
        if (esp_netif_get_ip_info(ap_netif, &ip_info) == ESP_OK) {
            snprintf(ip_str, sizeof(ip_str), IPSTR, IP2STR(&ip_info.ip));
            ESP_LOGI("UDP_MAVLINK", "Using AP IP address: %s", ip_str);
            return ip_str;
        }
    }
    
    // 如果都没有获取到IP，使用默认广播地址
    ESP_LOGW("UDP_MAVLINK", "No valid IP found, using broadcast address: %s", ip_str);
    return ip_str;
}

// UDP MAVLink初始化函数
// 修改后的UDP MAVLink初始化函数，从NVS读取目标IP
void udp_input_mavlink(void) {
    wifi_stru_t wifi_config;
    const char* dest_ip = "192.168.4.255"; // 默认使用广播地址
    
    // 1. 从NVS读取WiFi配置（包含目标IP）
    if (Dri_NVS_ReadWiFiConfig(&wifi_config)) {
        // 检查是否设置了目标IP
        if (strlen(wifi_config.target_ip) > 0) {
            dest_ip = wifi_config.target_ip;
            ESP_LOGI("UDP_MAVLINK", "使用NVS中存储的目标IP: %s", dest_ip);
        } else {
            ESP_LOGW("UDP_MAVLINK", "NVS中未找到目标IP，使用默认广播地址: %s", dest_ip);
        }
    } else {
        ESP_LOGW("UDP_MAVLINK", "无法读取NVS配置，使用默认广播地址: %s", dest_ip);
    }
    
    // 2. 启动 MAVLink UDP
    // 远程端口14555，本地端口14550
    if (!mavlink_udp_start(&mav_udp_port, dest_ip, 14550, 14555)) {
        ESP_LOGE("UDP_MAVLINK", "Failed to start UDP MAVLink");
        return;
    }
    
    // 3. 创建UDP读任务和写任务
    xTaskCreate(mavlink_udp_read_task, "MAVUdpRead", 4096, NULL, 5, NULL);
    // xTaskCreate(mavlink_udp_write_task, "MAVUdpWrite", 4096, NULL, 5, NULL);
    
    ESP_LOGI("UDP_MAVLINK", "UDP MAVLink started with target IP: %s", dest_ip);
}


// 一个发送消息的任务 (每秒一次)
void mavlink_write_task(void *pvParameters) {
    mavlink_message_t message;
    
    while (1) {
        // 1. 尝试从 UART 接收 MAVLink 消息
        if (mavlink_serial_read_message(&mav_serial_port, &message)) {
            // 成功读取到一条 MAVLink 消息，Seq 字段用于跟踪消息的发送顺序。每发送一个消息帧，Seq 的值会加1
            ESP_LOGI("UART_WRITE_TASK", "Received MAVLink ID: %d, Seq: %d. Forwarding to UDP.", message.msgid, message.seq);
            
            // 2. 将接收到的 MAVLink 消息转发到 UDP 
            mavlink_udp_write_message(&mav_udp_port, &message);

        }
        vTaskDelay(pdMS_TO_TICKS(1)); // 稍微延时，避免空转占用 CPU
    }
} 


void mavlink_output_uart(void)
{
    // 1. 启动 MAVLink 串口
    if (!mavlink_serial_start(&mav_serial_port, MAVLINK_UART_NUM, MAVLINK_BAUDRATE, MAVLINK_UART_TX_PIN, MAVLINK_UART_RX_PIN)) {
        return;
    }
    
    // 2. 创建写任务
    xTaskCreate(mavlink_write_task, "MAVWrite", 4096, NULL, 5, NULL);
}