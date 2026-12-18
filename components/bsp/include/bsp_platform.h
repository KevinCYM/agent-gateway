/**
 * @file    bsp_platform.h
 * @brief   平台时基与芯片信息抽象。业务层只使用本接口，不直接调用 esp_timer。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_PLATFORM_H
#define BSP_PLATFORM_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/** 单次初始化：时钟、日志级别、时基。返回 0 成功，负值为错误码 */
int bsp_platform_init(void);

/** 单调递增毫秒计时，溢出回绕由调用方用差值比较处理 */
uint32_t bsp_uptime_ms(void);

/** 随机数（用于消息 id、tid 初始化） */
uint32_t bsp_random_u32(void);

/** 芯片型号字符串 */
const char *bsp_chip_name(void);

/** 芯片唯一 ID（用于生成 hid），返回实际长度 */
size_t bsp_chip_unique_id(uint8_t *buf, size_t cap);

/** 软复位 */
void bsp_system_restart(void);

#endif /* BSP_PLATFORM_H */
