/**
 * @file    mesh_proto.c
 * @brief   MESH 载荷编解码实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "mesh_proto.h"

#define MESH_OFF_TID        0u
#define MESH_OFF_ATTR_TYPE  1u
#define MESH_OFF_DATA       3u
#define MESH_OPCODE_SHIFT   16u

uint32_t mesh_opcode_full(uint8_t op_byte)
{
    return ((uint32_t)op_byte << MESH_OPCODE_SHIFT) | (uint32_t)MESH_OPCODE_CID;
}

int mesh_payload_encode(uint8_t *buf, size_t cap, const mesh_attr_msg_t *msg)
{
    size_t need;

    if ((buf == NULL) || (msg == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (msg->data_len > MESH_ATTR_DATA_MAX) {
        return PROTO_ERR_RANGE;
    }
    need = (size_t)MESH_OFF_DATA + (size_t)msg->data_len;
    if (need > MESH_PAYLOAD_MAX) {
        return PROTO_ERR_RANGE;
    }
    if (cap < need) {
        return PROTO_ERR_OVERFLOW;
    }

    buf[MESH_OFF_TID] = msg->tid;
    proto_put_u16_le(&buf[MESH_OFF_ATTR_TYPE], msg->attr_type);
    if (msg->data_len > 0u) {
        (void)memcpy(&buf[MESH_OFF_DATA], msg->data, msg->data_len);
    }
    return (int)need;
}

int mesh_payload_decode(const uint8_t *buf, size_t len, mesh_attr_msg_t *out)
{
    size_t data_len;

    if ((buf == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (len < MESH_PAYLOAD_MIN) {
        return PROTO_ERR_SHORT;
    }
    if (len > MESH_PAYLOAD_MAX) {
        return PROTO_ERR_LENGTH;
    }
    data_len = len - (size_t)MESH_OFF_DATA;
    if (data_len > MESH_ATTR_DATA_MAX) {
        return PROTO_ERR_LENGTH;
    }

    out->tid = buf[MESH_OFF_TID];
    out->attr_type = proto_get_u16_le(&buf[MESH_OFF_ATTR_TYPE]);
    out->data_len = (uint8_t)data_len;
    if (data_len > 0u) {
        (void)memcpy(out->data, &buf[MESH_OFF_DATA], data_len);
    } else {
        (void)memset(out->data, 0, sizeof(out->data));
    }
    return (int)len;
}

bool mesh_op_is_device_tx(uint8_t op_byte)
{
    switch (op_byte) {
        case MESH_OP_SET_STATE_STATUS:
        case MESH_OP_NOTIFY:
        case MESH_OP_NOTIFY_UNACK:
        case MESH_OP_GET_STATE_STATUS:
            return true;
        default:
            return false;
    }
}

bool mesh_op_is_gateway_tx(uint8_t op_byte)
{
    switch (op_byte) {
        case MESH_OP_GET_STATE:
        case MESH_OP_SET_STATE:
        case MESH_OP_SET_STATE_UNACK:
        case MESH_OP_NOTIFY_STATUS:
            return true;
        default:
            return false;
    }
}
