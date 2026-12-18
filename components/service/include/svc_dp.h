/**
 * @file    svc_dp.h
 * @brief   DP 桥接：MESH 载荷 / Beacon 对象 <-> 云端 mqtt_param_t。
 * @note    统一在这里应用 DPID 映射表与例外清单，避免业务模块各写一套换算。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_DP_H
#define SVC_DP_H

#include <stdbool.h>
#include <stdint.h>

#include "ble_adv.h"
#include "mesh_proto.h"
#include "mqtt_proto.h"
#include "proto_types.h"

/** 设备上报 -> 云端参数。返回 PROTO_OK 或 proto_err_t */
int svc_dp_from_uplink(uint32_t did, const mesh_attr_msg_t *msg, mqtt_param_t *out);

/** 云端参数 -> 设备下发载荷 */
int svc_dp_to_downlink(const mqtt_param_t *param, uint8_t tid, mesh_attr_msg_t *out);

/** Beacon Object -> 云端参数 */
int svc_dp_from_beacon(uint32_t did, const beacon_object_t *obj, mqtt_param_t *out);

/** 直接按 attr_type + 原始小端字节生成云端参数（Beacon Object 已带 DPID 时使用） */
int svc_dp_from_raw(uint32_t did, uint32_t dpid, const uint8_t *raw, uint8_t len,
                    mqtt_param_t *out);

#endif /* SVC_DP_H */
