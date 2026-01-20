// Dri_http.h
#ifndef __DRI_HTTP_H__
#define __DRI_HTTP_H__

#include <esp_err.h>
#include "esp_http_server.h"
#include "Com_Config.h"

// 外部变量声明
extern wifi_stru_t wifi_config_cache;


// 函数声明
esp_err_t Dri_start_webserver(void);
void Dri_stop_webserver(void);
void Dri_trigger_disable_ap(void);

#endif /* __DRI_HTTP_H__ */