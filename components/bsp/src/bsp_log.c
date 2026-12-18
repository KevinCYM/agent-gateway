/**
 * @file    bsp_log.c
 * @brief   日志输出实现（ESP-IDF 侧）。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_log.h"

#include <stdio.h>
#include <string.h>

#include "esp_log.h"

#define BSP_LOG_LINE_MAX        256u
#define BSP_LOG_TAG_MAX         16u

static bsp_log_level_t s_log_level = BSP_LOG_LEVEL_INFO;

void bsp_log_set_level(bsp_log_level_t level)
{
    s_log_level = level;
}

bsp_log_level_t bsp_log_get_level(void)
{
    return s_log_level;
}

void bsp_log_write(bsp_log_level_t level, const char *tag, const char *fmt, ...)
{
    char line[BSP_LOG_LINE_MAX];
    char safe_tag[BSP_LOG_TAG_MAX];
    va_list ap;

    if ((level == BSP_LOG_LEVEL_NONE) || (level > s_log_level)) {
        return;
    }
    if ((tag == NULL) || (fmt == NULL)) {
        return;
    }

    /* ESP_LOGx 要求 TAG 生命周期覆盖整条日志，这里复制到栈上 */
    (void)strncpy(safe_tag, tag, sizeof(safe_tag) - 1u);
    safe_tag[sizeof(safe_tag) - 1u] = '\0';

    va_start(ap, fmt);
    (void)vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    line[sizeof(line) - 1u] = '\0';

    switch (level) {
        case BSP_LOG_LEVEL_ERROR:
            ESP_LOGE(safe_tag, "%s", line);
            break;
        case BSP_LOG_LEVEL_WARN:
            ESP_LOGW(safe_tag, "%s", line);
            break;
        case BSP_LOG_LEVEL_DEBUG:
            ESP_LOGD(safe_tag, "%s", line);
            break;
        case BSP_LOG_LEVEL_VERB:
            ESP_LOGV(safe_tag, "%s", line);
            break;
        case BSP_LOG_LEVEL_INFO:
        default:
            ESP_LOGI(safe_tag, "%s", line);
            break;
    }
}
