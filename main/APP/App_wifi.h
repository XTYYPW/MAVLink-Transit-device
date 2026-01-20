#ifndef __APP_WIFI_H__
#define __APP_WIFI_H__


#include <stdbool.h>

void App_Wifi_Run(void);
bool App_Wifi_IsFirstBoot(void);
void App_Wifi_SetFirstBoot(bool first);


#endif /* __APP_WIFI_H__ */