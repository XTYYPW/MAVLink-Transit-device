#include "Dri_MAVLink_UART.h"

static const char *TAG = "MAVLINK_UART";

// ---------------------------------------------------------------------
// 内部函数：读取/写入单个字节，带互斥锁保护
// ---------------------------------------------------------------------

// 从 UART 读取单个字节
static int _uart_read_byte(mavlink_serial_t *serial, uint8_t *cp) {
    if (!serial->is_open || xSemaphoreTake(serial->lock, (TickType_t)10 / portTICK_PERIOD_MS) != pdTRUE) {
        return 0; // 无法获取锁或未打开
    }

    // 尝试读取 1 字节，超时 10ms
    int result = uart_read_bytes(serial->uart_num, cp, 1, 10 / portTICK_PERIOD_MS); 
    
    xSemaphoreGive(serial->lock);
    return result;
}

// 写入数据到 UART
static int _uart_write_bytes(mavlink_serial_t *serial, const uint8_t *buf, size_t len) {
    if (!serial->is_open || xSemaphoreTake(serial->lock, (TickType_t)10 / portTICK_PERIOD_MS) != pdTRUE) {
        return 0; // 无法获取锁或未打开
    }

    int bytes_written = uart_write_bytes(serial->uart_num, (const char*)buf, len);
    // 等待传输完成
    uart_wait_tx_done(serial->uart_num, 100 / portTICK_PERIOD_MS); 
    
    xSemaphoreGive(serial->lock);
    return bytes_written;
}


// ---------------------------------------------------------------------
// 外部函数：启动/停止/读/写 MAVLink 消息
// ---------------------------------------------------------------------

bool mavlink_serial_start(mavlink_serial_t *serial, uart_port_t uart_num, int baudrate, int tx_pin, int rx_pin) {
    
    // 1. 初始化结构体成员
    serial->uart_num = uart_num;
    serial->baudrate = baudrate;
    serial->tx_pin = tx_pin;
    serial->rx_pin = rx_pin;
    serial->is_open = false;
    memset(&serial->last_status, 0, sizeof(mavlink_status_t));

    // 2. 创建互斥锁
    serial->lock = xSemaphoreCreateMutex();
    if (serial->lock == NULL) {
        ESP_LOGE(TAG, "Failed to create mutex.");
        return false;
    }

    // 3. 配置 UART 驱动
    uart_config_t uart_config = {
        .baud_rate = baudrate,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    if (uart_driver_install(uart_num, MAVLINK_UART_RX_BUF_SIZE, MAVLINK_UART_TX_BUF_SIZE, 0, NULL, 0) != ESP_OK) {
        ESP_LOGE(TAG, "Driver install failed for UART %d", uart_num);
        return false;
    }

    uart_param_config(uart_num, &uart_config);
    uart_set_pin(uart_num, tx_pin, rx_pin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    serial->is_open = true;
    ESP_LOGI(TAG, "UART %d initialized at %d Baud", uart_num, baudrate);
    return true;
}

void mavlink_serial_stop(mavlink_serial_t *serial) {
    if (serial->is_open) {
        uart_driver_delete(serial->uart_num);
        serial->is_open = false;
        ESP_LOGI(TAG, "UART %d closed.", serial->uart_num);
    }
    if (serial->lock != NULL) {
        vSemaphoreDelete(serial->lock);
    }
}

int mavlink_serial_read_message(mavlink_serial_t *serial, mavlink_message_t *message) {
    uint8_t cp;
    int success = 0;
    
    // 循环读取直到缓冲区清空或解析成功
    while (_uart_read_byte(serial, &cp) > 0) {
        // 使用 MAVLink 库函数解析字节
        success = mavlink_parse_char(MAVLINK_COMM_0, cp, message, &serial->last_status);
        
        if (success) {
            return 1; // 成功解析一条完整的消息
        }
    }
    
    return 0; // 没有新的消息
}


/**
 * @brief 将MAVLink消息通过串口发送
 * 
 * 该函数负责将MAVLink消息序列化并通过UART串口发送出去。
 * 包含串口状态检查、消息序列化和数据发送三个主要步骤。
 * 
 * @param serial 指向mavlink_serial_t结构体的指针，包含串口配置和状态信息
 * @param message 指向要发送的MAVLink消息的指针
 * @return int 实际发送的字节数，如果串口未打开或发送失败则返回0
 */
int mavlink_serial_write_message(mavlink_serial_t *serial, const mavlink_message_t *message) {
    // 检查串口是否已打开，如果未打开则直接返回0
    if (!serial->is_open) return 0;
    
    // 定义缓冲区，用于存储序列化后的MAVLink数据包
    // MAVLINK_MAX_PACKET_LEN定义了MAVLink协议的最大包长度
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    
    // 将MAVLink消息序列化为字节流
    // mavlink_msg_to_send_buffer函数将message结构体转换为字节数组
    int len = mavlink_msg_to_send_buffer(buf, message);

    // 调用内部函数_uart_write_bytes将序列化后的数据通过串口发送
    // 该函数包含互斥锁保护，确保线程安全
    return _uart_write_bytes(serial, buf, len);
}