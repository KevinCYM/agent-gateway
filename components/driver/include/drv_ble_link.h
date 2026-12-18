/**
 * @file    drv_ble_link.h
 * @brief   BLE 链路驱动：在 bsp_ble 之上完成组帧/加解密/事件分发。
 * @note    本层不做协议语义判断（不解析 attr_type、不认 DP），只保证帧完整进出。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DRV_BLE_LINK_H
#define DRV_BLE_LINK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_frame.h"
#include "ble_tea.h"
#include "proto_types.h"

typedef enum {
    DRV_BLE_LINK_EVT_ADV = 0,     /**< 扫描到广播（AD 原文） */
    DRV_BLE_LINK_EVT_FRAME,       /**< 收到完整明文帧 */
    DRV_BLE_LINK_EVT_RAW,         /**< 收到非帧数据（配网首包的 8 字节裸密钥） */
    DRV_BLE_LINK_EVT_CONNECTED,
    DRV_BLE_LINK_EVT_DISCONNECTED
} drv_ble_link_evt_t;

typedef struct {
    drv_ble_link_evt_t evt;
    uint8_t  addr[6];
    int8_t   rssi_dbm;
    uint16_t conn_handle;
    const uint8_t *adv;
    size_t   adv_len;
    const ble_frame_t *frame;     /**< EVT_FRAME 时有效，回调返回后失效 */
    const uint8_t *raw;           /**< EVT_RAW 时有效，未解密 */
    size_t   raw_len;
} drv_ble_link_evt_t_param;

typedef void (*drv_ble_link_cb_t)(const drv_ble_link_evt_t_param *param);

/** 初始化。密钥为 NULL 时按明文收发（入网阶段使用） */
int drv_ble_link_init(drv_ble_link_cb_t cb, const ble_tea_key_t *key);

/** 更新会话密钥（配网密钥交换完成后调用） */
void drv_ble_link_set_key(const ble_tea_key_t *key);

/** 组装并发送一帧。加密开关与初始化时的密钥一致 */
int drv_ble_link_send(uint16_t conn_handle, ble_frame_t *frame);

/** 广播：入网广播使用短名"设备类型十六进制"，普通模式短名固定 "00" */
int drv_ble_link_adv_start_joining(uint8_t ble_dev_type);
int drv_ble_link_adv_start_normal(void);
int drv_ble_link_adv_stop(void);

int drv_ble_link_scan_start(bool active);
int drv_ble_link_scan_stop(void);

int drv_ble_link_connect(const uint8_t addr[6], uint32_t timeout_ms);
int drv_ble_link_disconnect(uint16_t conn_handle);

#endif /* DRV_BLE_LINK_H */
