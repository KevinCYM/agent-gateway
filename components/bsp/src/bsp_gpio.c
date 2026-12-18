/**
 * @file    bsp_gpio.c
 * @brief   LED 与按键实现。引脚为 BOARD_PIN_NC 时视为未装配，仅记录日志不报错。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_gpio.h"

#include "driver/gpio.h"

#include "board_config.h"
#include "bsp_log.h"

#define TAG                 "bsp_gpio"
#define GPIO_PIN_INVALID    (-1)

typedef struct {
    int pin;
    bool installed;
    bool active_high;      /* 按下时为高电平 */
    bool stable_pressed;
    bool last_raw;
    uint32_t last_change_ms;
    uint32_t press_start_ms;
} key_ctx_t;

static const int s_led_pins[BSP_LED_MAX] = {
    BOARD_PIN_LED_RED,
    BOARD_PIN_LED_GREEN,
    BOARD_PIN_LED_BLUE,
};

static const int s_key_pins[BSP_KEY_MAX] = {
    BOARD_PIN_KEY_RESET,
    BOARD_PIN_KEY_PAIR,
};

static bool s_led_on[BSP_LED_MAX];
static key_ctx_t s_keys[BSP_KEY_MAX];

static void led_apply(bsp_led_t led)
{
    int level;

    if ((led >= BSP_LED_MAX) || (s_led_pins[led] == GPIO_PIN_INVALID)) {
        return;
    }
    level = s_led_on[led] ? BOARD_LED_ACTIVE_LEVEL : (1 - BOARD_LED_ACTIVE_LEVEL);
    (void)gpio_set_level((gpio_num_t)s_led_pins[led], level);
}

int bsp_gpio_init(void)
{
    gpio_config_t cfg = {0};
    uint8_t i;

    for (i = 0u; i < (uint8_t)BSP_LED_MAX; i++) {
        s_led_on[i] = false;
        if (s_led_pins[i] == GPIO_PIN_INVALID) {
            continue;
        }
        cfg.pin_bit_mask = (1ULL << (uint32_t)s_led_pins[i]);
        cfg.mode = GPIO_MODE_OUTPUT;
        cfg.pull_up_en = GPIO_PULLUP_DISABLE;
        cfg.pull_down_en = GPIO_PULLDOWN_DISABLE;
        cfg.intr_type = GPIO_INTR_DISABLE;
        (void)gpio_config(&cfg);
        led_apply((bsp_led_t)i);
    }

    for (i = 0u; i < (uint8_t)BSP_KEY_MAX; i++) {
        s_keys[i].pin = s_key_pins[i];
        s_keys[i].installed = (s_key_pins[i] != GPIO_PIN_INVALID);
        s_keys[i].active_high = (BOARD_KEY_ACTIVE_LEVEL != 0);
        s_keys[i].stable_pressed = false;
        s_keys[i].last_raw = false;
        s_keys[i].last_change_ms = 0u;
        s_keys[i].press_start_ms = 0u;
        if (!s_keys[i].installed) {
            continue;
        }
        cfg.pin_bit_mask = (1ULL << (uint32_t)s_key_pins[i]);
        cfg.mode = GPIO_MODE_INPUT;
        cfg.pull_up_en = (BOARD_KEY_ACTIVE_LEVEL == 0) ? GPIO_PULLUP_ENABLE : GPIO_PULLUP_DISABLE;
        cfg.pull_down_en = (BOARD_KEY_ACTIVE_LEVEL == 0) ? GPIO_PULLDOWN_DISABLE
                                                         : GPIO_PULLDOWN_ENABLE;
        cfg.intr_type = GPIO_INTR_DISABLE;
        (void)gpio_config(&cfg);
    }

    BSP_LOGI(TAG, "gpio init done (placeholder pins: led=%d key=%d)",
             s_led_pins[BSP_LED_RED], s_key_pins[BSP_KEY_RESET]);
    return 0;
}

void bsp_led_set(bsp_led_t led, bool on)
{
    if (led >= BSP_LED_MAX) {
        return;
    }
    s_led_on[led] = on;
    led_apply(led);
}

bool bsp_key_is_pressed(bsp_key_t key)
{
    if (key >= BSP_KEY_MAX) {
        return false;
    }
    return s_keys[key].stable_pressed;
}

void bsp_gpio_poll(uint32_t now_ms)
{
    uint8_t i;

    for (i = 0u; i < (uint8_t)BSP_KEY_MAX; i++) {
        key_ctx_t *k = &s_keys[i];
        int level;
        bool raw;

        if (!k->installed) {
            continue;
        }
        level = gpio_get_level((gpio_num_t)k->pin);
        raw = ((level != 0) == k->active_high);
        if (raw != k->last_raw) {
            k->last_raw = raw;
            k->last_change_ms = now_ms;
            continue;
        }
        if ((raw != k->stable_pressed) &&
            ((uint32_t)(now_ms - k->last_change_ms) >= BOARD_KEY_DEBOUNCE_MS)) {
            k->stable_pressed = raw;
            k->press_start_ms = now_ms;
        }
    }
}
