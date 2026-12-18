/**
 * @file    svc_mesh.c
 * @brief   Mesh 子设备注册表实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_mesh.h"

#include "board_config.h"

void mesh_registry_init(mesh_registry_t *reg)
{
    uint8_t i;

    if (reg == NULL) {
        return;
    }
    (void)memset(reg, 0, sizeof(*reg));
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        reg->dev[i].addr = MESH_ADDR_INVALID;
    }
    reg->count = 0u;
}

mesh_dev_t *mesh_add(mesh_registry_t *reg, uint32_t did, uint16_t addr, const uint8_t mac[6],
                     uint16_t model, uint8_t ble_dev_type, uint32_t now_ms)
{
    uint8_t i;

    if ((reg == NULL) || (mac == NULL) || (did == 0u)) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            return &reg->dev[i];
        }
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        mesh_dev_t *dev = &reg->dev[i];

        if (dev->used) {
            continue;
        }
        (void)memset(dev, 0, sizeof(*dev));
        dev->used = true;
        dev->did = did;
        dev->addr = addr;
        (void)memcpy(dev->mac, mac, MESH_MAC_LEN);
        dev->model = model;
        dev->ble_dev_type = ble_dev_type;
        dev->online = false;
        dev->last_rx_ms = now_ms;
        win_sm_init(&dev->win, CFG_WIN_CMD_TIMEOUT_MS);
        reg->count++;
        return dev;
    }
    return NULL;
}

bool mesh_remove(mesh_registry_t *reg, uint32_t did)
{
    uint8_t i;

    if (reg == NULL) {
        return false;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            (void)memset(&reg->dev[i], 0, sizeof(reg->dev[i]));
            reg->dev[i].addr = MESH_ADDR_INVALID;
            if (reg->count > 0u) {
                reg->count--;
            }
            return true;
        }
    }
    return false;
}

mesh_dev_t *mesh_find_did(mesh_registry_t *reg, uint32_t did)
{
    uint8_t i;

    if (reg == NULL) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            return &reg->dev[i];
        }
    }
    return NULL;
}

mesh_dev_t *mesh_find_mac(mesh_registry_t *reg, const uint8_t mac[6])
{
    uint8_t i;

    if ((reg == NULL) || (mac == NULL)) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && (memcmp(reg->dev[i].mac, mac, MESH_MAC_LEN) == 0)) {
            return &reg->dev[i];
        }
    }
    return NULL;
}

mesh_dev_t *mesh_find_addr(mesh_registry_t *reg, uint16_t addr)
{
    uint8_t i;

    if (reg == NULL) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].addr == addr)) {
            return &reg->dev[i];
        }
    }
    return NULL;
}

bool mesh_mark_rx(mesh_dev_t *dev, uint32_t now_ms)
{
    bool was_offline;

    if (dev == NULL) {
        return false;
    }
    was_offline = !dev->online;
    dev->online = true;
    dev->last_rx_ms = now_ms;
    return was_offline;
}

uint8_t mesh_scan_offline(mesh_registry_t *reg, uint32_t now_ms, uint32_t offline_ms)
{
    uint8_t i;
    uint8_t changed = 0u;

    if ((reg == NULL) || (offline_ms == 0u)) {
        return 0u;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        mesh_dev_t *dev = &reg->dev[i];

        if ((!dev->used) || (!dev->online)) {
            continue;
        }
        if ((uint32_t)(now_ms - dev->last_rx_ms) >= offline_ms) {
            dev->online = false;
            changed++;
        }
    }
    return changed;
}

uint8_t mesh_count_online(const mesh_registry_t *reg)
{
    uint8_t i;
    uint8_t n = 0u;

    if (reg == NULL) {
        return 0u;
    }
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        if (reg->dev[i].used && reg->dev[i].online) {
            n++;
        }
    }
    return n;
}
