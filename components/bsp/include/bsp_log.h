/**
 * @file    bsp_log.h
 * @brief   统一日志接口（ECS-001 第 12 章）。
 * @note    proto/service 层只依赖本头文件与 bsp_log_write() 一个符号，便于主机侧单测。
 *          ISR 与临界区内禁止使用带格式化的 LOG_x（会进 vprintf，阻塞且不可重入）。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_LOG_H
#define BSP_LOG_H

#include <stdarg.h>

typedef enum {
    BSP_LOG_LEVEL_NONE  = 0,   /**< 全关，发布版可用 */
    BSP_LOG_LEVEL_ERROR = 1,
    BSP_LOG_LEVEL_WARN  = 2,
    BSP_LOG_LEVEL_INFO  = 3,
    BSP_LOG_LEVEL_DEBUG = 4,
    BSP_LOG_LEVEL_VERB  = 5
} bsp_log_level_t;

/**
 * @brief 日志输出底座，由平台层实现（目标板走 ESP_LOGx，主机侧走 vprintf）。
 * @param level 级别，取值见 bsp_log_level_t
 * @param tag   模块 TAG，不超过 15 字符
 * @param fmt   格式串
 */
void bsp_log_write(bsp_log_level_t level, const char *tag, const char *fmt, ...);

/** 运行时日志级别过滤，默认 INFO，发布版关闭 DEBUG/VERB */
void bsp_log_set_level(bsp_log_level_t level);
bsp_log_level_t bsp_log_get_level(void);

#define BSP_LOGE(tag, fmt, ...) \
    bsp_log_write(BSP_LOG_LEVEL_ERROR, (tag), (fmt), ##__VA_ARGS__)
#define BSP_LOGW(tag, fmt, ...) \
    bsp_log_write(BSP_LOG_LEVEL_WARN, (tag), (fmt), ##__VA_ARGS__)
#define BSP_LOGI(tag, fmt, ...) \
    bsp_log_write(BSP_LOG_LEVEL_INFO, (tag), (fmt), ##__VA_ARGS__)
#define BSP_LOGD(tag, fmt, ...) \
    bsp_log_write(BSP_LOG_LEVEL_DEBUG, (tag), (fmt), ##__VA_ARGS__)

#endif /* BSP_LOG_H */
