/**
 * @file    main.c
 * @brief   ESP-IDF 程序入口。仅负责装配层启动，不含业务逻辑。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "app_gateway.h"
#include "bsp_log.h"

#define TAG     "main"

void app_main(void)
{
    if (app_gateway_init() != 0) {
        BSP_LOGE(TAG, "gateway init failed");
        return;
    }
    if (app_gateway_start() != 0) {
        BSP_LOGE(TAG, "gateway start failed");
        return;
    }
    BSP_LOGI(TAG, "gateway started");
}
