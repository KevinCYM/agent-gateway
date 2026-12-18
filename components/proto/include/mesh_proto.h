/**
 * @file    mesh_proto.h
 * @brief   易慧家蓝牙 MESH 网关自定义载荷编解码。
 *
 * 载荷（《MESH 网关通用协议文档》）：
 *   tid(1) + attr_type(2，小端) + data(N)；自定义数据总长不得超过 8 字节，
 *   因此 data 上限 5 字节。attr_type 低两字节即 DPID 的低两字节（见 dpid.h）。
 *
 * 操作码：三字节自定义操作码，高两字节固定 0x02E5，首字节见 MESH_OP_*。
 *   0xD0 GetState / 0xD1 SetState / 0xD2 SetStateUnack / 0xD3 SetStateStatus
 *   0xD4 StateChangeNotify / 0xD5 NotifyStatus / 0xD6 NotifyUnack / 0xD7 GetStateStatus
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef MESH_PROTO_H
#define MESH_PROTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

#define MESH_OP_GET_STATE               0xD0u
#define MESH_OP_SET_STATE               0xD1u
#define MESH_OP_SET_STATE_UNACK         0xD2u
#define MESH_OP_SET_STATE_STATUS        0xD3u
#define MESH_OP_NOTIFY                  0xD4u
#define MESH_OP_NOTIFY_STATUS           0xD5u
#define MESH_OP_NOTIFY_UNACK            0xD6u
#define MESH_OP_GET_STATE_STATUS        0xD7u

#define MESH_OPCODE_CID                 0x02E5u
#define MESH_PAYLOAD_MAX                8u      /**< Mesh 自定义数据上限 */
#define MESH_ATTR_DATA_MAX              5u      /**< 载荷中属性值上限 */
#define MESH_PAYLOAD_MIN                3u      /**< tid + attr_type */

typedef struct {
    uint8_t  tid;
    uint16_t attr_type;
    uint8_t  data[MESH_ATTR_DATA_MAX];
    uint8_t  data_len;
} mesh_attr_msg_t;

/** 封装三字节操作码（用于日志/抓包对照） */
uint32_t mesh_opcode_full(uint8_t op_byte);

/** 编码载荷，返回字节数或 proto_err_t */
int mesh_payload_encode(uint8_t *buf, size_t cap, const mesh_attr_msg_t *msg);

/** 解码载荷（buf 为 Mesh 消息的用户数据部分） */
int mesh_payload_decode(const uint8_t *buf, size_t len, mesh_attr_msg_t *out);

/** 设备侧 -> 网关侧的操作码（0xD3/0xD4/0xD6/0xD7） */
bool mesh_op_is_device_tx(uint8_t op_byte);

/** 网关侧 -> 设备侧的操作码（0xD0/0xD1/0xD2/0xD5） */
bool mesh_op_is_gateway_tx(uint8_t op_byte);

#endif /* MESH_PROTO_H */
