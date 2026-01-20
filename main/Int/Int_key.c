#include "Int_key.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

void Int_key_task(void *pvParameters)
{
    while(1) {
        if (gpio_get_level(KEY_OPEN_WIFI) == 0) // 按键按下
        {
            vTaskDelay(50 / portTICK_PERIOD_MS); // 简单消抖
            if (gpio_get_level(KEY_OPEN_WIFI) == 0) { // 再次确认按键按下
                /* 1. 清掉已保存的 STA 信息 */
                wifi_prov_mgr_reset_provisioning(); // 仅清标志
                nvs_flash_erase();                  // 如想连 NVS 也清空
                /* 2. 重启 */
                esp_restart();
            }
        }
        vTaskDelay(10 / portTICK_PERIOD_MS); // 适当延时减少CPU占用
    }
}


void Int_key_init(void)
{
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_NEGEDGE,        // 下降沿中断
        .mode = GPIO_MODE_INPUT,               // 输入模式
        .pin_bit_mask = (1ULL << KEY_OPEN_WIFI),     // 配置按键引脚
        .pull_down_en = GPIO_PULLDOWN_DISABLE, // 不使能下拉
        .pull_up_en = GPIO_PULLUP_ENABLE,      // 使能上拉
    };
    gpio_config(&io_conf);
  
    // 创建按键检测任务
    xTaskCreate(Int_key_task, "key_task", 2048, NULL, 5, NULL);
 
}
