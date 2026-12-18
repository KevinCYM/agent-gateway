/**
 * @file    bsp_platform.c
 * @brief   平台时基与芯片信息实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_platform.h"

#include <string.h>

#include "esp_mac.h"
#include "esp_random.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "sdkconfig.h"

#include "bsp_log.h"

#define TAG                     "bsp_platform"
#define US_PER_MS               1000LL

int bsp_platform_init(void)
{
    bsp_log_set_level(BSP_LOG_LEVEL_INFO);
    BSP_LOGI(TAG, "platform init, target=%s", bsp_chip_name());
    return 0;
}

uint32_t bsp_uptime_ms(void)
{
    int64_t us = esp_timer_get_time();

    if (us < 0) {
        return 0u;
    }
    return (uint32_t)(us / US_PER_MS);
}

uint32_t bsp_random_u32(void)
{
    return esp_random();
}

const char *bsp_chip_name(void)
{
    return CONFIG_IDF_TARGET;
}

size_t bsp_chip_unique_id(uint8_t *buf, size_t cap)
{
    uint8_t mac[6] = {0};

    if ((buf == NULL) || (cap < sizeof(mac))) {
        return 0u;
    }
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        return 0u;
    }
    (void)memcpy(buf, mac, sizeof(mac));
    return sizeof(mac);
}

void bsp_system_restart(void)
{
    BSP_LOGW(TAG, "system restart requested");
    esp_restart();
}
