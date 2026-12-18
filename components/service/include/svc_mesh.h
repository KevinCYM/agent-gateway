/**
 * @file    svc_mesh.h
 * @brief   Mesh 子设备注册表与在线判定。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_MESH_H
#define SVC_MESH_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "board_config.h"
#include "svc_window.h"

#define MESH_MAC_LEN        6u
#define MESH_ADDR_INVALID   0xFFFFu

typedef struct {
    bool     used;
    uint32_t did;
    uint16_t addr;          /**< Mesh 主元素地址 */
    uint8_t  mac[MESH_MAC_LEN];
    uint16_t model;         /**< 体系 model（见设备 Model 表） */
    uint8_t  ble_dev_type;  /**< 二代蓝牙设备类型（附录 B） */
    bool     online;
    uint32_t last_rx_ms;
    win_sm_t win;           /**< 仅开窗器类设备有效 */
} mesh_dev_t;

typedef struct {
    mesh_dev_t dev[CFG_GW_MAX_MESH_DEV];
    uint8_t    count;
} mesh_registry_t;

void mesh_registry_init(mesh_registry_t *reg);

/** 新增子设备；did 重复返回已存在项，容量满返回 NULL */
mesh_dev_t *mesh_add(mesh_registry_t *reg, uint32_t did, uint16_t addr, const uint8_t mac[6],
                     uint16_t model, uint8_t ble_dev_type, uint32_t now_ms);

bool mesh_remove(mesh_registry_t *reg, uint32_t did);

mesh_dev_t *mesh_find_did(mesh_registry_t *reg, uint32_t did);
mesh_dev_t *mesh_find_mac(mesh_registry_t *reg, const uint8_t mac[6]);
mesh_dev_t *mesh_find_addr(mesh_registry_t *reg, uint16_t addr);

/** 收到该设备任意消息：刷新时间戳并置在线。返回 true 表示由离线变在线 */
bool mesh_mark_rx(mesh_dev_t *dev, uint32_t now_ms);

/** 周期扫描超时设备。返回本次转为离线的设备数 */
uint8_t mesh_scan_offline(mesh_registry_t *reg, uint32_t now_ms, uint32_t offline_ms);

uint8_t mesh_count_online(const mesh_registry_t *reg);

#endif /* SVC_MESH_H */
