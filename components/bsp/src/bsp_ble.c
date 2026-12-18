/**
 * @file    bsp_ble.c
 * @brief   BLE 控制器抽象——第一阶段桩实现。
 * @note    硬件与天线未确认，本文件只保证接口可链接、可上电自检，不做任何射频动作。
 *          真机阶段替换步骤（NimBLE，ESP-IDF 5.x）：
 *            1. nimble_port_init() / nimble_port_freertos_init()
 *            2. ble_hs_cfg.sync_cb 中调用 ble_gap_adv_set_fields() 下发广播
 *            3. 扫描：ble_gap_disc()，回调 ble_gap_event_cb 里处理 BLE_GAP_EVENT_DISC
 *            4. 连接：ble_gap_connect()
 *            5. 写：ble_gattc_write_flat()（0xECCD）；通知：ble_gatts_notify_custom()（0xECCF）
 *            6. MTU：ble_att_set_preferred_mtu(BLE_MTU_PREFERRED)
 *          GATT 角色配置见 board_config.h 第 5 节。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_ble.h"

#include <string.h>

#include "esp_err.h"

#include "board_config.h"
#include "bsp_log.h"

#define TAG                 "bsp_ble"
#define BLE_STUB_ERR        (ESP_ERR_NOT_SUPPORTED)

static bsp_ble_evt_cb_t s_evt_cb = NULL;

int bsp_ble_init(bsp_ble_evt_cb_t cb)
{
    s_evt_cb = cb;
    BSP_LOGW(TAG, "BLE stub: controller not started (mtu=%u, svc=0x%04X/0x%04X/0x%04X)",
             (unsigned)BLE_MTU_PREFERRED,
             (unsigned)BLE_UUID_SVC_LEGACY,
             (unsigned)BLE_UUID_SVC_NEW,
             (unsigned)BLE_UUID_PROFILE);
    return 0;
}

int bsp_ble_adv_start(const char *name, const uint8_t *mfg, size_t mfg_len, uint32_t interval_ms)
{
    (void)name;
    (void)mfg;
    (void)mfg_len;
    BSP_LOGD(TAG, "adv_start stub, interval=%u ms", (unsigned)interval_ms);
    return BLE_STUB_ERR;
}

int bsp_ble_adv_start_raw(const uint8_t *ad, size_t ad_len, uint32_t interval_ms)
{
    if ((ad == NULL) || (ad_len == 0u)) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "adv_start_raw stub, len=%u interval=%u ms", (unsigned)ad_len,
             (unsigned)interval_ms);
    return BLE_STUB_ERR;
}

int bsp_ble_adv_stop(void)
{
    BSP_LOGD(TAG, "adv_stop stub");
    return BLE_STUB_ERR;
}

int bsp_ble_scan_start(bool active)
{
    BSP_LOGD(TAG, "scan_start stub, active=%d", (int)active);
    return BLE_STUB_ERR;
}

int bsp_ble_scan_stop(void)
{
    BSP_LOGD(TAG, "scan_stop stub");
    return BLE_STUB_ERR;
}

int bsp_ble_connect(const uint8_t addr[6], uint8_t addr_type, uint32_t timeout_ms)
{
    if (addr == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "connect stub, addr_type=%u timeout=%u ms", (unsigned)addr_type,
             (unsigned)timeout_ms);
    return BLE_STUB_ERR;
}

int bsp_ble_disconnect(uint16_t conn_handle)
{
    BSP_LOGD(TAG, "disconnect stub, conn=%u", (unsigned)conn_handle);
    return BLE_STUB_ERR;
}

int bsp_ble_gattc_write(uint16_t conn_handle, const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0u)) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "write stub, conn=%u len=%u", (unsigned)conn_handle, (unsigned)len);
    return BLE_STUB_ERR;
}

int bsp_ble_gattc_notify(uint16_t conn_handle, const uint8_t *data, size_t len)
{
    if ((data == NULL) || (len == 0u)) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "notify stub, conn=%u len=%u", (unsigned)conn_handle, (unsigned)len);
    return BLE_STUB_ERR;
}

int bsp_ble_request_mtu(uint16_t conn_handle, uint16_t mtu)
{
    BSP_LOGD(TAG, "request_mtu stub, conn=%u mtu=%u", (unsigned)conn_handle, (unsigned)mtu);
    return BLE_STUB_ERR;
}

/** 事件回调保留给真机实现，桩实现下不会触发，此处仅防止未使用告警 */
void bsp_ble_stub_emit(const bsp_ble_evt_param_t *param)
{
    if ((s_evt_cb != NULL) && (param != NULL)) {
        s_evt_cb(param);
    }
}
