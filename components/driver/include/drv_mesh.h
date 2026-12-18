/**
 * @file    drv_mesh.h
 * @brief   Mesh 传输驱动（配网器 + 属性收发）。
 * @note    第一阶段为桩：Mesh Provisioner 需要真实射频与 netkey/appkey 才能联调。
 *          真机阶段替换步骤：
 *            1. 用登录下发的 netkey/appkey/ivindex 初始化配网器
 *            2. 入网：PB-GATT / PB-ADV 配网流程，写入网关作为配网器的地址
 *            3. 属性下发：opcode = 0xD1/0xD2，用户数据 = mesh_payload_encode() 结果
 *            4. 属性上报：监听 0xD3/0xD4/0xD6，回调 mesh_attr_msg_t
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DRV_MESH_H
#define DRV_MESH_H

#include <stdbool.h>
#include <stdint.h>

#include "mesh_proto.h"
#include "proto_types.h"

typedef void (*drv_mesh_report_cb_t)(uint16_t addr, uint8_t op_byte, const mesh_attr_msg_t *msg);

/** 初始化配网器与上报回调 */
int drv_mesh_init(drv_mesh_report_cb_t cb, const char *netkey_hex, const char *appkey_hex,
                  uint16_t ivindex);

/**
 * @brief 下发一条属性写。
 * @param need_ack true 用 0xD1（SetState），false 用 0xD2（SetStateUnack）
 */
int drv_mesh_send_attr(uint16_t addr, const mesh_attr_msg_t *msg, bool need_ack);

/** 读取一条属性（0xD0 GetState） */
int drv_mesh_get_attr(uint16_t addr, uint16_t attr_type, uint8_t tid);

#endif /* DRV_MESH_H */
