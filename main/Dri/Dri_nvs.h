#ifndef __DRI_NVS_H__
#define __DRI_NVS_H__

#include <stdbool.h>
#include <stdint.h>
#include <esp_err.h>
#include "Com_Config.h"

bool Dri_NVS_Init(void);
bool Dri_NVS_WriteWiFiConfig(const wifi_stru_t *config);
bool Dri_NVS_ReadWiFiConfig(wifi_stru_t *config);
bool Dri_NVS_ClearWiFiConfig(void);
bool Dri_NVS_WriteBool(const char *key, const char *field, bool value);
bool Dri_NVS_ReadBool(const char *key, const char *field, bool *value, bool default_val);
bool Dri_NVS_EraseAll(void);

#endif