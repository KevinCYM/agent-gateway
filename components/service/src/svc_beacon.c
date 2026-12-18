/**
 * @file    svc_beacon.c
 * @brief   Beacon 子设备注册表实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_beacon.h"

#include <string.h>

void beacon_registry_init(beacon_registry_t *reg)
{
    if (reg == NULL) {
        return;
    }
    (void)memset(reg, 0, sizeof(*reg));
    reg->count = 0u;
}

beacon_dev_t *beacon_add(beacon_registry_t *reg, uint32_t did, uint16_t model,
                         const uint8_t mac[BEACON_MAC_LEN], uint32_t now_ms)
{
    uint8_t i;

    if ((reg == NULL) || (mac == NULL) || (did == 0u)) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            return &reg->dev[i];
        }
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        beacon_dev_t *dev = &reg->dev[i];

        if (dev->used) {
            continue;
        }
        (void)memset(dev, 0, sizeof(*dev));
        dev->used = true;
        dev->did = did;
        dev->model = model;
        (void)memcpy(dev->mac, mac, BEACON_MAC_LEN);
        dev->online = true;
        dev->last_rx_ms = now_ms;
        dev->has_counter = false;
        reg->count++;
        return dev;
    }
    return NULL;
}

bool beacon_remove(beacon_registry_t *reg, uint32_t did)
{
    uint8_t i;

    if (reg == NULL) {
        return false;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            (void)memset(&reg->dev[i], 0, sizeof(reg->dev[i]));
            if (reg->count > 0u) {
                reg->count--;
            }
            return true;
        }
    }
    return false;
}

beacon_dev_t *beacon_find_did(beacon_registry_t *reg, uint32_t did)
{
    uint8_t i;

    if (reg == NULL) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        if (reg->dev[i].used && (reg->dev[i].did == did)) {
            return &reg->dev[i];
        }
    }
    return NULL;
}

beacon_dev_t *beacon_find_mac(beacon_registry_t *reg, const uint8_t mac[BEACON_MAC_LEN])
{
    uint8_t i;

    if ((reg == NULL) || (mac == NULL)) {
        return NULL;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        if (reg->dev[i].used && (memcmp(reg->dev[i].mac, mac, BEACON_MAC_LEN) == 0)) {
            return &reg->dev[i];
        }
    }
    return NULL;
}

bool beacon_on_rx(beacon_registry_t *reg, const uint8_t mac[BEACON_MAC_LEN], uint8_t frame_counter,
                  uint32_t now_ms, bool *fresh, bool *became_online)
{
    beacon_dev_t *dev;

    if (fresh != NULL) {
        *fresh = false;
    }
    if (became_online != NULL) {
        *became_online = false;
    }
    if ((reg == NULL) || (mac == NULL)) {
        return false;
    }

    dev = beacon_find_mac(reg, mac);
    if (dev == NULL) {
        /* 未在同步列表内：不算错误，交由上层决定是否注册 */
        return false;
    }

    if (dev->has_counter && (dev->last_counter == frame_counter)) {
        /* 同一包重复广播，直接丢弃 */
        dev->last_rx_ms = now_ms;
        return false;
    }
    dev->last_counter = frame_counter;
    dev->has_counter = true;
    dev->last_rx_ms = now_ms;

    if (!dev->online) {
        dev->online = true;
        if (became_online != NULL) {
            *became_online = true;
        }
    }
    if (fresh != NULL) {
        *fresh = true;
    }
    return true;
}

uint8_t beacon_scan_offline(beacon_registry_t *reg, uint32_t now_ms, uint32_t offline_ms)
{
    uint8_t i;
    uint8_t changed = 0u;

    if ((reg == NULL) || (offline_ms == 0u)) {
        return 0u;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        beacon_dev_t *dev = &reg->dev[i];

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
