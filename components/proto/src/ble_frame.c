/**
 * @file    ble_frame.c
 * @brief   二代蓝牙报文编解码实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "ble_frame.h"

#define BLE_OFF_HEADER      0u
#define BLE_OFF_MSG_ID      1u
#define BLE_OFF_SRC_ID      2u
#define BLE_OFF_DST_ID      6u
#define BLE_OFF_DEV_TYPE    10u
#define BLE_OFF_CMD         11u
#define BLE_OFF_DATA_LEN    12u

#define BLE_BLOCK_HDR_LEN   1u

/* 附录 E 中已明确的固定长度块（未列出的块按可变长度处理） */
typedef struct {
    uint8_t type;
    uint8_t len;
} ble_block_fixed_t;

static const ble_block_fixed_t s_fixed_blocks[] = {
    {1u, 8u},   {2u, 6u},   {3u, 4u},   {4u, 2u},   {5u, 1u},   {6u, 4u},
    {7u, 1u},   {8u, 1u},   {9u, 4u},   {10u, 8u},  {11u, 16u},
    {65u, 4u},  {66u, 1u},  {67u, 1u},  {68u, 1u},  {69u, 1u},  {70u, 4u},
    {71u, 1u},  {72u, 1u},  {73u, 1u},  {74u, 1u},  {75u, 1u},  {76u, 1u},
    {77u, 32u}, {78u, 0u},  {79u, 0u},  {80u, 0u},  {81u, 8u},  {82u, 1u},
    {83u, 1u},  {84u, 1u},  {85u, 1u},  {86u, 90u}, {87u, 0u},  {88u, 0u},
    {89u, 1u},  {90u, 4u},  {91u, 1u},  {92u, 1u},  {93u, 20u},
    {94u, 0u},  {95u, 1u},  {96u, 4u},  {97u, 2u},  {98u, 0u},  {99u, 0u},
    {100u, 1u}, {101u, 2u}, {102u, 1u}, {103u, 4u}, {104u, 4u}, {105u, 4u},
    {106u, 1u}, {107u, 1u}, {108u, 85u}, {109u, 1u}, {110u, 1u}, {111u, 4u},
    {112u, 4u}, {113u, 4u},
    {129u, 4u}, {130u, 1u}, {131u, 1u}, {132u, 1u}, {133u, 4u}, {134u, 2u},
    {135u, 1u}, {136u, 38u}, {137u, 120u}, {138u, 4u}, {139u, 1u},
    {140u, 21u}, {141u, 97u},
};

static bool ble_hdr_is_valid(uint8_t header)
{
    return (header == BLE_HDR_SET) || (header == BLE_HDR_RET) || (header == BLE_HDR_MES) ||
           (header == BLE_HDR_ROUTE_SET) || (header == BLE_HDR_ROUTE_RET) ||
           (header == BLE_HDR_ROUTE_MES) || (header == BLE_HDR_SPLIT);
}

int ble_frame_decode(const uint8_t *buf, size_t len, ble_frame_t *out)
{
    uint16_t data_len;

    if ((buf == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (len < BLE_FRAME_HDR_LEN) {
        return PROTO_ERR_SHORT;
    }
    if (!ble_hdr_is_valid(buf[BLE_OFF_HEADER])) {
        return PROTO_ERR_HEADER;
    }
    data_len = (uint16_t)buf[BLE_OFF_DATA_LEN];
    if ((size_t)data_len > BLE_FRAME_DATA_MAX) {
        return PROTO_ERR_LENGTH;
    }
    if ((BLE_FRAME_HDR_LEN + (size_t)data_len) > len) {
        return PROTO_ERR_LENGTH;
    }

    out->header = buf[BLE_OFF_HEADER];
    out->msg_id = buf[BLE_OFF_MSG_ID];
    out->src_id = proto_get_u32_le(&buf[BLE_OFF_SRC_ID]);
    out->dst_id = proto_get_u32_le(&buf[BLE_OFF_DST_ID]);
    out->dev_type = buf[BLE_OFF_DEV_TYPE];
    out->cmd = buf[BLE_OFF_CMD];
    out->data_len = data_len;
    out->data = (data_len > 0u) ? &buf[BLE_FRAME_HDR_LEN] : NULL;

    return (int)(BLE_FRAME_HDR_LEN + (size_t)data_len);
}

int ble_frame_encode(uint8_t *buf, size_t cap, const ble_frame_t *frame)
{
    size_t total;

    if ((buf == NULL) || (frame == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (frame->data_len > BLE_FRAME_DATA_MAX) {
        return PROTO_ERR_LENGTH;
    }
    if ((frame->data_len > 0u) && (frame->data == NULL)) {
        return PROTO_ERR_ARG;
    }
    total = BLE_FRAME_HDR_LEN + (size_t)frame->data_len;
    if (cap < total) {
        return PROTO_ERR_OVERFLOW;
    }

    buf[BLE_OFF_HEADER] = frame->header;
    buf[BLE_OFF_MSG_ID] = frame->msg_id;
    proto_put_u32_le(&buf[BLE_OFF_SRC_ID], frame->src_id);
    proto_put_u32_le(&buf[BLE_OFF_DST_ID], frame->dst_id);
    buf[BLE_OFF_DEV_TYPE] = frame->dev_type;
    buf[BLE_OFF_CMD] = frame->cmd;
    buf[BLE_OFF_DATA_LEN] = (uint8_t)frame->data_len;
    if (frame->data_len > 0u) {
        (void)memcpy(&buf[BLE_FRAME_HDR_LEN], frame->data, frame->data_len);
    }
    return (int)total;
}

void ble_frame_init(ble_frame_t *frame, uint8_t header, uint8_t msg_id, uint32_t src_id,
                    uint32_t dst_id, uint8_t dev_type, uint8_t cmd)
{
    if (frame == NULL) {
        return;
    }
    (void)memset(frame, 0, sizeof(*frame));
    frame->header = header;
    frame->msg_id = msg_id;
    frame->src_id = src_id;
    frame->dst_id = dst_id;
    frame->dev_type = dev_type;
    frame->cmd = cmd;
}

uint8_t ble_block_fixed_len(uint8_t type)
{
    size_t i;

    for (i = 0u; i < (sizeof(s_fixed_blocks) / sizeof(s_fixed_blocks[0])); i++) {
        if (s_fixed_blocks[i].type == type) {
            return s_fixed_blocks[i].len;
        }
    }
    return 0u;
}

int ble_block_next(const uint8_t *data, uint16_t data_len, uint16_t *off, ble_block_t *out)
{
    uint8_t type;
    uint8_t fixed;
    uint16_t avail;
    uint16_t body_len;

    if ((data == NULL) || (off == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (*off >= data_len) {
        return 0;
    }
    if (((uint16_t)(data_len - *off)) < BLE_BLOCK_HDR_LEN) {
        return PROTO_ERR_SHORT;
    }

    type = data[*off];
    avail = (uint16_t)(data_len - *off - BLE_BLOCK_HDR_LEN);
    fixed = ble_block_fixed_len(type);

    if (fixed > 0u) {
        body_len = fixed;
    } else {
        if (avail < 1u) {
            return PROTO_ERR_SHORT;
        }
        body_len = data[*off + BLE_BLOCK_HDR_LEN];
        if ((uint16_t)(body_len + 1u) > avail) {
            return PROTO_ERR_LENGTH;
        }
        /* 可变长度块：长度字节本身也计入块数据 */
        out->type = type;
        out->data = &data[*off + BLE_BLOCK_HDR_LEN + 1u];
        out->len = body_len;
        *off = (uint16_t)(*off + BLE_BLOCK_HDR_LEN + 1u + body_len);
        return 1;
    }

    if (body_len > avail) {
        return PROTO_ERR_LENGTH;
    }
    out->type = type;
    out->data = (body_len > 0u) ? &data[*off + BLE_BLOCK_HDR_LEN] : NULL;
    out->len = body_len;
    *off = (uint16_t)(*off + BLE_BLOCK_HDR_LEN + body_len);
    return 1;
}

int ble_block_encode(uint8_t *buf, size_t cap, uint8_t type, const void *payload, uint16_t len)
{
    uint8_t fixed = ble_block_fixed_len(type);
    size_t need;

    if (buf == NULL) {
        return PROTO_ERR_ARG;
    }
    if ((len > 0u) && (payload == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (fixed > 0u) {
        if (len != (uint16_t)fixed) {
            return PROTO_ERR_LENGTH;
        }
        need = (size_t)BLE_BLOCK_HDR_LEN + len;
    } else {
        if (len > 0xFFu) {
            return PROTO_ERR_RANGE;
        }
        need = (size_t)BLE_BLOCK_HDR_LEN + 1u + len;
    }
    if (cap < need) {
        return PROTO_ERR_OVERFLOW;
    }

    buf[0] = type;
    if (fixed > 0u) {
        if (len > 0u) {
            (void)memcpy(&buf[BLE_BLOCK_HDR_LEN], payload, len);
        }
    } else {
        buf[BLE_BLOCK_HDR_LEN] = (uint8_t)len;
        if (len > 0u) {
            (void)memcpy(&buf[BLE_BLOCK_HDR_LEN + 1u], payload, len);
        }
    }
    return (int)need;
}

bool ble_block_find(const uint8_t *data, uint16_t data_len, uint8_t type, ble_block_t *out)
{
    uint16_t off = 0u;
    ble_block_t blk;

    if ((data == NULL) || (out == NULL)) {
        return false;
    }
    while (ble_block_next(data, data_len, &off, &blk) > 0) {
        if (blk.type == type) {
            *out = blk;
            return true;
        }
    }
    return false;
}
