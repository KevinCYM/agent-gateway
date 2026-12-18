/**
 * @file    svc_beacon.h
 * @brief   Beacon 子设备注册表：去重、在线/离线判定。
 *
 * 规则（《EVECCABeacon 协议 设备管理》）：
 *   - 新加入与同步列表内的设备默认在线，重启后默认离线
 *   - 在线状态下连续 1 小时未收到任何消息 -> 离线
 *   - 离线状态下收到任意消息 -> 在线
 *   - 同一设备重复包按 Frame Counter 过滤
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_BEACON_H
#define SVC_BEACON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "board_config.h"

#define BEACON_MAC_LEN      6u

typedef struct {
    bool     used;
    uint32_t did;
    uint16_t model;
    uint8_t  mac[BEACON_MAC_LEN];
    bool     online;
    bool     has_counter;
    uint8_t  last_counter;
    uint32_t last_rx_ms;
} beacon_dev_t;

typedef struct {
    beacon_dev_t dev[CFG_GW_MAX_BEACON_DEV];
    uint8_t      count;
} beacon_registry_t;

void beacon_registry_init(beacon_registry_t *reg);

beacon_dev_t *beacon_add(beacon_registry_t *reg, uint32_t did, uint16_t model,
                         const uint8_t mac[BEACON_MAC_LEN], uint32_t now_ms);

bool beacon_remove(beacon_registry_t *reg, uint32_t did);

beacon_dev_t *beacon_find_did(beacon_registry_t *reg, uint32_t did);
beacon_dev_t *beacon_find_mac(beacon_registry_t *reg, const uint8_t mac[BEACON_MAC_LEN]);

/**
 * @brief 收到一包广播。
 * @param fresh 输出：是否为需要处理的新包（重复包/未知设备为 false）
 * @param became_online 输出：是否由离线转在线
 */
bool beacon_on_rx(beacon_registry_t *reg, const uint8_t mac[BEACON_MAC_LEN], uint8_t frame_counter,
                  uint32_t now_ms, bool *fresh, bool *became_online);

/** 周期扫描超时。返回转为离线的设备数 */
uint8_t beacon_scan_offline(beacon_registry_t *reg, uint32_t now_ms, uint32_t offline_ms);

#endif /* SVC_BEACON_H */
