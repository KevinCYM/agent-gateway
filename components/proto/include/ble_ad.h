/**
 * @file    ble_ad.h
 * @brief   BLE 广播 AD 结构（Length/Type/Value 序列）解析辅助。
 * @note    BLE 扫描回调给出的是原始 AD 结构，本模块只做结构遍历，不含协议语义。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BLE_AD_H
#define BLE_AD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* AD 类型：来自 Bluetooth Assigned Numbers */
#define BLE_AD_TYPE_FLAGS           0x01u
#define BLE_AD_TYPE_UUID16_COMPLETE 0x03u
#define BLE_AD_TYPE_UUID16_MORE     0x02u
#define BLE_AD_TYPE_SHORT_NAME      0x08u
#define BLE_AD_TYPE_COMPLETE_NAME   0x09u
#define BLE_AD_TYPE_SVC_DATA16      0x16u
#define BLE_AD_TYPE_MFG_DATA        0xFFu

/** 在 AD 结构中查找指定类型的第一个字段；返回 payload 指针与长度 */
bool ble_ad_find(const uint8_t *ad, size_t ad_len, uint8_t type, const uint8_t **payload,
                 size_t *payload_len);

/** 判断完整名是否为 "EVECCA"（易慧家二代蓝牙协议固定广播名） */
bool ble_ad_name_is_evecca(const uint8_t *ad, size_t ad_len);

/** 在 AD 结构中查找 16 位 UUID 列表，判断是否包含指定 UUID */
bool ble_ad_has_uuid16(const uint8_t *ad, size_t ad_len, uint16_t uuid);

#endif /* BLE_AD_H */
