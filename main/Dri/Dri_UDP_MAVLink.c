#include "Dri_UDP_MAVLink.h"
#include <lwip/err.h>
#include <lwip/sockets.h>
#include <lwip/sys.h>       
#include <lwip/netdb.h>
#include <lwip/dns.h>
#include <string.h>

static const char *TAG = "MAVLINK_UDP";

// 内部函数：UDP数据接收与处理
static int _udp_read_bytes(mavlink_udp_t *udp, uint8_t *buf, size_t len) {
    if (!udp->is_open || xSemaphoreTake(udp->lock, (TickType_t)10 / portTICK_PERIOD_MS) != pdTRUE) {
        return 0; // 无法获取锁或未打开
    }

    struct sockaddr_in source_addr; // 源地址
    socklen_t socklen = sizeof(source_addr);
    int bytes_received = recvfrom(udp->socket_fd, buf, len, 0, (struct sockaddr *)&source_addr, &socklen);
    
    xSemaphoreGive(udp->lock);
    return bytes_received;
}

static int _udp_write_bytes(mavlink_udp_t *udp, const uint8_t *buf, size_t len) {
    if (!udp->is_open || xSemaphoreTake(udp->lock, (TickType_t)10 / portTICK_PERIOD_MS) != pdTRUE) {
        return 0; // 无法获取锁或未打开
    }

    int bytes_sent = sendto(udp->socket_fd, buf, len, 0, (struct sockaddr *)&udp->dest_addr, sizeof(udp->dest_addr));
    
    xSemaphoreGive(udp->lock);
    return bytes_sent;
}
/**
 * @brief 初始化并启动UDP MAVLink通信
 * 
 * 该函数负责创建UDP套接字、配置目标地址、设置非阻塞模式，并为MAVLink协议
 * 提供网络通信基础。包含错误处理和线程安全保护机制。
 * 
 * @param udp 指向mavlink_udp_t结构体的指针，用于存储UDP通信状态和配置
 * @param dest_ip 目标（远端）IP地址字符串（如"192.168.1.100"）
 * @param dest_port 目标（远端）端口号（如14550）
 * @param local_port 本地绑定端口号，0表示不绑定
 * @return bool 初始化成功返回true，失败返回false
 */
bool mavlink_udp_start(mavlink_udp_t *udp, const char *dest_ip, int dest_port, int local_port) {
    // 初始化结构体成员，确保干净的初始状态
    udp->is_open = false;        // 标记UDP连接为未打开状态
    udp->socket_fd = -1;         // 设置无效的文件描述符
    memset(&udp->dest_addr, 0, sizeof(udp->dest_addr));      // 清空目标地址结构体
    memset(&udp->last_status, 0, sizeof(mavlink_status_t));  // 清空MAVLink状态信息

    // 创建互斥锁，确保多线程环境下的线程安全
    udp->lock = xSemaphoreCreateMutex();
    if (udp->lock == NULL) {
        ESP_LOGE(TAG, "Failed to create mutex.");
        return false;  // 互斥锁创建失败，返回错误
    }

    // 配置UDP目标地址信息
    udp->dest_addr.sin_addr.s_addr = inet_addr(dest_ip);  // 将字符串IP转换为网络字节序
    udp->dest_addr.sin_family = AF_INET;                  // 设置地址族为IPv4
    udp->dest_addr.sin_port = htons(dest_port);          // 将端口号转换为网络字节序

    // 创建UDP套接字
    udp->socket_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (udp->socket_fd < 0) {
        ESP_LOGE(TAG, "Failed to create socket: %s", strerror(errno));
        return false;  // 套接字创建失败，返回错误
    }

    // 设置套接字为非阻塞模式，避免读写操作阻塞线程
    int flags = fcntl(udp->socket_fd, F_GETFL, 0);  // 获取当前套接字标志
    if (flags < 0) {
        ESP_LOGE(TAG, "Failed to get socket flags: %s", strerror(errno));
        close(udp->socket_fd);  // 关闭已创建的套接字
        return false;           // 获取标志失败，返回错误
    }
    if (fcntl(udp->socket_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        ESP_LOGE(TAG, "Failed to set socket non-blocking: %s", strerror(errno));
        close(udp->socket_fd);  // 关闭已创建的套接字
        return false;           // 设置非阻塞模式失败，返回错误
    }

    // 绑定本地端口（可选功能，用于接收数据）
    if (local_port > 0) {
        struct sockaddr_in local_addr;
        local_addr.sin_addr.s_addr = htonl(INADDR_ANY);  // 监听所有网络接口
        local_addr.sin_family = AF_INET;                 // IPv4地址族
        local_addr.sin_port = htons(local_port);         // 绑定到指定本地端口
        
        if (bind(udp->socket_fd, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0) {
            ESP_LOGE(TAG, "Failed to bind socket: %s", strerror(errno));
            close(udp->socket_fd);  // 关闭已创建的套接字
            return false;           // 绑定端口失败，返回错误
        }
    }

    // 标记UDP连接为已打开状态，并输出初始化成功日志
    udp->is_open = true;
    ESP_LOGI(TAG, "UDP socket initialized, sending to %s:%d", dest_ip, dest_port);
    return true;  // 初始化成功
}

void mavlink_udp_stop(mavlink_udp_t *udp) {
    if (udp->is_open) {
        close(udp->socket_fd);
        udp->is_open = false;
        ESP_LOGI(TAG, "UDP socket closed.");
    }
    if (udp->lock != NULL) {
        vSemaphoreDelete(udp->lock);
    }
}

int mavlink_udp_read_message(mavlink_udp_t *udp, mavlink_message_t *message) {
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    int bytes_received = _udp_read_bytes(udp, buf, sizeof(buf));
    int success = 0;
    
    if (bytes_received > 0) {
        // 解析接收到的数据
        for (int i = 0; i < bytes_received; i++) {
            if (mavlink_parse_char(MAVLINK_COMM_0, buf[i], message, &udp->last_status)) {
                success = 1; // 成功解析一条完整的消息
                break;
            }
        }
    }
    
    return success; // 返回是否成功解析到消息
}

int mavlink_udp_write_message(mavlink_udp_t *udp, const mavlink_message_t *message) {
    if (!udp->is_open) return 0;
    
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    // 将 MAVLink 消息序列化
    int len = mavlink_msg_to_send_buffer(buf, message);

    return _udp_write_bytes(udp, buf, len);
}

// 连续读取多个消息（用于批量处理）
int mavlink_udp_read_messages(mavlink_udp_t *udp, mavlink_message_t *messages, int max_messages) {
    uint8_t buf[MAVLINK_MAX_PACKET_LEN * 2]; // 接收缓冲区
    int bytes_received = _udp_read_bytes(udp, buf, sizeof(buf));
    int message_count = 0;
    
    if (bytes_received > 0) {
        // 解析接收到的数据
        for (int i = 0; i < bytes_received && message_count < max_messages; i++) {
            if (mavlink_parse_char(MAVLINK_COMM_0, buf[i], &messages[message_count], &udp->last_status)) {
                message_count++; // 成功解析一条完整的消息
            }
        }
    }
    
    return message_count; // 返回解析到的消息数量
}