/**
 * @file    bsp_gpio.h
 * @brief   LED 与按键抽象。引脚全部来自 board_config.h，本层不含业务含义。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_GPIO_H
#define BSP_GPIO_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    BSP_LED_RED = 0,
    BSP_LED_GREEN,
    BSP_LED_BLUE,
    BSP_LED_MAX
} bsp_led_t;

typedef enum {
    BSP_KEY_RESET = 0,
    BSP_KEY_PAIR,
    BSP_KEY_MAX
} bsp_key_t;

/** 初始化 LED 与按键（引脚为 BOARD_PIN_NC 时自动跳过，不报错） */
int bsp_gpio_init(void);

/** 设置 LED 亮灭 */
void bsp_led_set(bsp_led_t led, bool on);

/** 读取按键当前电平（已做消抖），true 表示按下 */
bool bsp_key_is_pressed(bsp_key_t key);

/** 轮询式按键扫描，需按 BSP_GPIO_POLL_MS 周期调用 */
void bsp_gpio_poll(uint32_t now_ms);

#endif /* BSP_GPIO_H */
