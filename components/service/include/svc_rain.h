/**
 * @file    svc_rain.h
 * @brief   雨水传感器接入：EVECCA 状态广播与 EveccaBeacon 上报转 DP。
 *
 * 支持的设备与取值（《二代蓝牙协议 附录 O》+《DPID 协议表》）：
 *   雨水传感器 3/3S（model 153 / BLE 类型 0x99）：0x00 无雨、0x01 有雨
 *   雨水传感器 4（model 40 / 0x28）与广播款（model 317/318）：0x64 无雨、0x65 小雨、
 *   0x66 中雨、0x67 大雨
 * 上报的 DP：0x1019 雨量等级（0 无雨 / 1 小雨 / 2 中雨 / 3 大雨 / 4 暴雨）、
 *          0x101A 原始雨量（mm）、0x101C 阳光状态、0x102B 雨量等级同步码（100/101）
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_RAIN_H
#define SVC_RAIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_adv.h"
#include "mqtt_proto.h"
#include "proto_types.h"

#define RAIN_DP_LEVEL           0x00001019u  /**< 雨量等级 0~4 */
#define RAIN_DP_RAW_MM          0x0000101Au  /**< 原始雨量 mm */
#define RAIN_DP_SUN             0x0000101Cu  /**< 阳光状态 */
#define RAIN_DP_LEVEL_SYNC      0x0000102Bu  /**< 雨量等级同步码 100/101 */

#define RAIN_LEVEL_NONE         0u
#define RAIN_LEVEL_LIGHT        1u
#define RAIN_LEVEL_MIDDLE       2u
#define RAIN_LEVEL_HEAVY        3u
#define RAIN_LEVEL_STORM        4u
#define RAIN_LEVEL_MAX          RAIN_LEVEL_STORM

#define RAIN_MODEL_RAIN3        153u
#define RAIN_MODEL_RAIN4        40u
#define RAIN_MODEL_RAIN3_ADV    317u
#define RAIN_MODEL_RAIN4_ADV    318u

typedef struct {
    uint32_t did;
    uint16_t model;
    uint8_t  mac[6];
    bool     online;
    uint8_t  rain_level;      /**< 0~4 */
    uint32_t rain_raw_mm;
    bool     sun;
    uint32_t last_rx_ms;
    uint32_t last_report_ms;
    bool     dirty;           /**< 有未上报的变化 */
    bool     keepalive_due;   /**< 到达周期同步时刻 */
} rain_sensor_t;

void rain_init(rain_sensor_t *s, uint32_t did, uint16_t model, const uint8_t mac[6]);

/** 状态广播（EVECCA state==0x07）解析。返回 true 表示状态发生变化 */
bool rain_on_status_broadcast(rain_sensor_t *s, uint8_t status, uint32_t now_ms);

/** Beacon 对象解析（Object 已解密且通过 CRC） */
int rain_on_beacon_object(rain_sensor_t *s, const beacon_object_t *obj, uint32_t now_ms);

/** 是否需要向上报（变化或周期同步到期） */
bool rain_need_report(const rain_sensor_t *s, uint32_t now_ms);

/** 生成待上报的 DP 参数列表，返回条数或 proto_err_t */
int rain_build_report(const rain_sensor_t *s, mqtt_param_t *out, uint16_t cap);

/** 上报完成后调用，清脏标记并刷新上报时间 */
void rain_mark_reported(rain_sensor_t *s, uint32_t now_ms);

/** 设备侧状态值 -> 云端雨量等级；无法识别返回 0xFF */
uint8_t rain_level_from_status(uint16_t model, uint8_t status);

/** 雨量等级 -> 同步码（100 无雨 / 101 有雨） */
int32_t rain_level_to_sync_code(uint8_t level);

#endif /* SVC_RAIN_H */
