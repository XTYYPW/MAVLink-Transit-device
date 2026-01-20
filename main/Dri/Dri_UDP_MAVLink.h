#ifndef __DRI_UDP_MAVLINK_H__
#define __DRI_UDP_MAVLINK_H__

#include <stdint.h>
#include <lwip/sockets.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>
#include "common/mavlink.h" // MAVLink 协议头文件

// 定义 UDP 配置常量
#define MAVLINK_UDP_BUF_SIZE 1024

// MAVLink UDP通信结构体
typedef struct {
    int socket_fd;                     // UDP套接字文件描述符
    struct sockaddr_in dest_addr;      // 目标地址信息
    
    // FreeRTOS Mutex 用于线程安全访问UDP
    SemaphoreHandle_t lock;
    
    // MAVLink 消息解析状态
    mavlink_status_t last_status;
    
    bool is_open;                      // UDP是否已打开
} mavlink_udp_t;

// UDP操作函数原型
bool mavlink_udp_start(mavlink_udp_t *udp, const char *dest_ip, int dest_port, int local_port);
void mavlink_udp_stop(mavlink_udp_t *udp);
int mavlink_udp_read_message(mavlink_udp_t *udp, mavlink_message_t *message);
int mavlink_udp_write_message(mavlink_udp_t *udp, const mavlink_message_t *message);
int mavlink_udp_read_messages(mavlink_udp_t *udp, mavlink_message_t *messages, int max_messages);

#endif /* __DRI_UDP_MAVLINK_H__ */