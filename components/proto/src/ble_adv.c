/**
 * @file    ble_adv.c
 * @brief   广播解析实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "ble_adv.h"

#define CRC16_CCITT_POLY    0x1021u
#define CRC16_CCITT_INIT    0xFFFFu

int ble_evecca_adv_parse(const uint8_t *mfg, size_t len, ble_evecca_adv_t *out)
{
    if ((mfg == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (len < BLE_EVECCA_MFG_LEN) {
        return PROTO_ERR_SHORT;
    }

    out->state = mfg[BLE_EVECCA_OFF_STATE];
    out->model = proto_get_u16_le(&mfg[BLE_EVECCA_OFF_MODEL]);
    out->model_eff = out->model;
    (void)memcpy(out->mac, &mfg[BLE_EVECCA_OFF_MAC], sizeof(out->mac));
    out->status = 0u;
    out->has_status = false;

    if (out->state == BLE_ADV_STATE_STATUS) {
        /* 附录 O：状态字段占用制造商数据第 3 字节，与 model 高字节重叠 */
        out->status = mfg[BLE_EVECCA_OFF_STATUS];
        out->has_status = true;
        out->model_eff = (uint16_t)mfg[BLE_EVECCA_OFF_MODEL];
    } else if ((out->state == BLE_ADV_STATE_BEACON) && (len >= BEACON_MFG_MIN_LEN)) {
        /* 同一制造商数据字段在 beacon 模式下换用新格式，交由 ble_beacon_adv_parse 处理 */
        out->model_eff = 0u;
    } else {
        out->model_eff = out->model;
    }

    return PROTO_OK;
}

uint16_t ble_crc16(const uint8_t *data, size_t len)
{
    uint16_t crc = CRC16_CCITT_INIT;
    size_t i;
    uint8_t bit;

    if (data == NULL) {
        return crc;
    }
    for (i = 0u; i < len; i++) {
        crc ^= (uint16_t)((uint16_t)data[i] << 8);
        for (bit = 0u; bit < 8u; bit++) {
            if ((crc & 0x8000u) != 0u) {
                crc = (uint16_t)((uint16_t)(crc << 1) ^ CRC16_CCITT_POLY);
            } else {
                crc = (uint16_t)(crc << 1);
            }
        }
    }
    return crc;
}

int ble_beacon_adv_parse(const uint8_t *mfg, size_t len, ble_beacon_adv_t *out)
{
    size_t off;

    if ((mfg == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (len < BEACON_MFG_MIN_LEN) {
        return PROTO_ERR_SHORT;
    }
    if (mfg[0] != BEACON_DEV_STA_BEACON) {
        return PROTO_ERR_HEADER;
    }

    (void)memset(out, 0, sizeof(*out));
    out->dev_sta = mfg[0];
    out->product_id = proto_get_u16_le(&mfg[1]);
    out->frame_ctrl = proto_get_u16_le(&mfg[3]);
    out->frame_counter = mfg[5];
    off = 6u;

    if ((out->frame_ctrl & BEACON_FC_MAC_INC) != 0u) {
        if ((off + sizeof(out->mac)) > len) {
            return PROTO_ERR_SHORT;
        }
        (void)memcpy(out->mac, &mfg[off], sizeof(out->mac));
        out->has_mac = true;
        off += sizeof(out->mac);
    }
    if ((out->frame_ctrl & BEACON_FC_CAP_INC) != 0u) {
        if (off >= len) {
            return PROTO_ERR_SHORT;
        }
        out->capability = mfg[off];
        out->has_capability = true;
        off++;
    }
    if ((out->frame_ctrl & BEACON_FC_OBJ_INC) != 0u) {
        if (off >= len) {
            return PROTO_ERR_SHORT;
        }
        out->object = &mfg[off];
        out->object_len = len - off;
        out->has_object = true;
    }
    return PROTO_OK;
}

int ble_beacon_object_parse(const uint8_t *obj, size_t len, beacon_object_t *out)
{
    uint16_t crc_calc;
    uint16_t crc_recv;
    size_t need;

    if ((obj == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (len < (BEACON_OBJ_HDR_LEN + BEACON_OBJ_CRC_LEN)) {
        return PROTO_ERR_SHORT;
    }
    if (obj[BEACON_OBJ_HDR_LEN - 1u] > BEACON_OBJ_VALUE_MAX) {
        return PROTO_ERR_RANGE;
    }

    need = (size_t)BEACON_OBJ_HDR_LEN + (size_t)obj[BEACON_OBJ_HDR_LEN - 1u] + BEACON_OBJ_CRC_LEN;
    if (len < need) {
        return PROTO_ERR_SHORT;
    }

    crc_calc = ble_crc16(obj, need - BEACON_OBJ_CRC_LEN);
    crc_recv = proto_get_u16_le(&obj[need - BEACON_OBJ_CRC_LEN]);
    if (crc_calc != crc_recv) {
        return PROTO_ERR_CRC;
    }

    out->tid = obj[0];
    out->dpid = proto_get_u32_le(&obj[1]);
    out->type = obj[5];
    out->len = obj[6];
    if (out->len > 0u) {
        (void)memcpy(out->value, &obj[BEACON_OBJ_HDR_LEN], out->len);
    }
    return PROTO_OK;
}
