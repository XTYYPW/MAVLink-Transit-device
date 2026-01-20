#ifndef __DRI_MAVLINK_UART_H__
#define __DRI_MAVLINK_UART_H__

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include <string.h>
#include "Com_Config.h"
#include "common/mavlink.h" // MAVLink 协议头文件

// 定义 UART 配置常量
#define MAVLINK_UART_RX_BUF_SIZE 1024
#define MAVLINK_UART_TX_BUF_SIZE 1024

// MAVLink 串口通信结构体
typedef struct {
    uart_port_t uart_num;
    int baudrate;
    int tx_pin;
    int rx_pin;
    
    // FreeRTOS Mutex 用于线程安全访问串口
    SemaphoreHandle_t lock;
    
    // MAVLink 消息解析状态
    mavlink_status_t last_status;
    
    bool is_open;
} mavlink_serial_t;

// ---------------------------------------------------------------------
// 串口操作函数原型
// ---------------------------------------------------------------------

/**
 * @brief 初始化 MAVLink 串口结构体
 * * @param serial 指向 mavlink_serial_t 结构体的指针
 * @param uart_num 要使用的 UART 端口号 (e.g., UART_NUM_1)
 * @param baudrate 波特率 (e.g., 115200)
 * @param tx_pin TX 引脚
 * @param rx_pin RX 引脚
 * @return true 成功初始化并打开端口
 * @return false 初始化或打开端口失败
 */
bool mavlink_serial_start(mavlink_serial_t *serial, uart_port_t uart_num, int baudrate, int tx_pin, int rx_pin);

/**
 * @brief 停止并关闭 MAVLink 串口
 * * @param serial 指向 mavlink_serial_t 结构体的指针
 */
void mavlink_serial_stop(mavlink_serial_t *serial);

/**
 * @brief 从串口读取一个 MAVLink 消息
 * * @param serial 结构体指针
 * @param message 用于存储读取到的 MAVLink 消息
 * @return int 1 如果成功读取并解析一条完整的消息, 0 否则
 */
int mavlink_serial_read_message(mavlink_serial_t *serial, mavlink_message_t *message);

/**
 * @brief 通过串口发送一个 MAVLink 消息
 * * @param serial 结构体指针
 * @param message 要发送的 MAVLink 消息
 * @return int 实际写入的字节数, 0 否则
 */
int mavlink_serial_write_message(mavlink_serial_t *serial, const mavlink_message_t *message);


#endif /* __APP_MAVLINK_H__ */