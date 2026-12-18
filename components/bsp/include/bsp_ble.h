/**
 * @file    bsp_ble.h
 * @brief   BLE 控制器抽象（NimBLE 实现，桩实现可编译通过）。
 * @note    本层只负责"收发字节 + 事件上报"，不做任何协议解析。
 *          GATT 角色：网关对子设备是中心（client），对手机是外设（server）。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_BLE_H
#define BSP_BLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BSP_BLE_EVT_ADV_REPORT = 0,   /**< 扫描到广播 */
    BSP_BLE_EVT_SCAN_DONE,        /**< 扫描窗口结束 */
    BSP_BLE_EVT_CONNECTED,        /**< 链路建立 */
    BSP_BLE_EVT_DISCONNECTED,     /**< 链路断开 */
    BSP_BLE_EVT_MTU_UPDATED,      /**< MTU 协商结果 */
    BSP_BLE_EVT_NOTIFY_TX_DONE,   /**< 主动通知发送完成 */
    BSP_BLE_EVT_WRITE_RX,         /**< 收到主机写入数据 */
} bsp_ble_evt_t;

typedef struct {
    bsp_ble_evt_t evt;
    uint8_t  addr[6];             /**< 对端 MAC，小端序（与协议一致：0xECCAA55A2130 -> EC CA A5 5A 21 30） */
    uint8_t  addr_type;           /**< 0 公共地址，1 随机地址 */
    int8_t   rssi_dbm;
    uint16_t conn_handle;
    uint16_t mtu;
    const uint8_t *data;          /**< ADV_REPORT: AD 结构原文；WRITE_RX: 明文载荷 */
    size_t   data_len;
} bsp_ble_evt_param_t;

typedef void (*bsp_ble_evt_cb_t)(const bsp_ble_evt_param_t *param);

/** 初始化控制器并注册事件回调（回调在 BLE 宿主任务上下文执行，禁止阻塞） */
int bsp_ble_init(bsp_ble_evt_cb_t cb);

/** 广播开关。name 为 NULL 时使用默认全名 EVECCA */
int bsp_ble_adv_start(const char *name, const uint8_t *mfg, size_t mfg_len, uint32_t interval_ms);

/**
 * @brief 用完整 AD 结构启动广播（需要精确控制短名/UUID 列表时使用）。
 * @note  ad 为 Length/Type/Value 序列原文，控制器不再追加或裁剪。
 */
int bsp_ble_adv_start_raw(const uint8_t *ad, size_t ad_len, uint32_t interval_ms);

int bsp_ble_adv_stop(void);

/** 扫描开关。active=true 时请求扫描响应（需要完整名/制造商数据时使用） */
int bsp_ble_scan_start(bool active);
int bsp_ble_scan_stop(void);

/** 建立链路。超时由本层保证，异步结果通过 BSP_BLE_EVT_CONNECTED 上报 */
int bsp_ble_connect(const uint8_t addr[6], uint8_t addr_type, uint32_t timeout_ms);
int bsp_ble_disconnect(uint16_t conn_handle);

/** 向对端写数据（走 0xECCD 写特征），返回 0 表示已入队 */
int bsp_ble_gattc_write(uint16_t conn_handle, const uint8_t *data, size_t len);

/** 向对端发通知（走 0xECCF 通知特征），返回 0 表示已入队 */
int bsp_ble_gattc_notify(uint16_t conn_handle, const uint8_t *data, size_t len);

/** 协商 MTU，默认请求 BLE_MTU_PREFERRED */
int bsp_ble_request_mtu(uint16_t conn_handle, uint16_t mtu);

#endif /* BSP_BLE_H */
