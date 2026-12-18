/**
 * @file    ble_ad.c
 * @brief   BLE AD 结构解析实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "ble_ad.h"

#include "proto_types.h"

#define BLE_AD_LEN_FIELD_SIZE   1u
#define BLE_AD_TYPE_FIELD_SIZE  1u
#define BLE_AD_HEADER_SIZE      (BLE_AD_LEN_FIELD_SIZE + BLE_AD_TYPE_FIELD_SIZE)

bool ble_ad_find(const uint8_t *ad, size_t ad_len, uint8_t type, const uint8_t **payload,
                 size_t *payload_len)
{
    size_t off = 0u;

    if ((ad == NULL) || (payload == NULL) || (payload_len == NULL)) {
        return false;
    }
    while ((off + BLE_AD_LEN_FIELD_SIZE) <= ad_len) {
        uint8_t field_len = ad[off];

        if (field_len == 0u) {
            break; /* 后续为填充 */
        }
        /* field_len 包含类型字节，因此字段总长为 1 + field_len */
        if ((off + BLE_AD_LEN_FIELD_SIZE + field_len) > ad_len) {
            return false;
        }
        if ((field_len >= BLE_AD_TYPE_FIELD_SIZE) && (ad[off + 1u] == type)) {
            *payload = &ad[off + BLE_AD_HEADER_SIZE];
            *payload_len = (size_t)(field_len - BLE_AD_TYPE_FIELD_SIZE);
            return true;
        }
        off += (size_t)BLE_AD_LEN_FIELD_SIZE + (size_t)field_len;
    }
    return false;
}

bool ble_ad_name_is_evecca(const uint8_t *ad, size_t ad_len)
{
    static const char name[] = "EVECCA";
    const uint8_t *p = NULL;
    size_t len = 0u;
    size_t expect = sizeof(name) - 1u;

    if (!ble_ad_find(ad, ad_len, BLE_AD_TYPE_COMPLETE_NAME, &p, &len)) {
        return false;
    }
    if (len != expect) {
        return false;
    }
    return (memcmp(p, name, expect) == 0);
}

bool ble_ad_has_uuid16(const uint8_t *ad, size_t ad_len, uint16_t uuid)
{
    const uint8_t *p = NULL;
    size_t len = 0u;
    size_t off;

    if (!ble_ad_find(ad, ad_len, BLE_AD_TYPE_UUID16_COMPLETE, &p, &len)) {
        if (!ble_ad_find(ad, ad_len, BLE_AD_TYPE_UUID16_MORE, &p, &len)) {
            return false;
        }
    }
    for (off = 0u; (off + 2u) <= len; off += 2u) {
        if (proto_get_u16_le(&p[off]) == uuid) {
            return true;
        }
    }
    return false;
}
