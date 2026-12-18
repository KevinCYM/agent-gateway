/**
 * @file    ble_adv.h
 * @brief   广播解析：EVECCA 入网/状态广播，以及 EveccaBeacon 无连接广播。
 *
 * EVECCA 传统广播（《二代蓝牙协议 3.2》，制造商数据不含 2 字节 CID）：
 *   [0] 广播状态 | [1..2] model（小端） | [3..8] MAC
 *   ！状态广播（0x07）时，按附录 O 状态字段占"第 3 字节"，与 model 高字节重叠，
 *     此时 model 只能按低字节解释（见 model_eff）。此点文档自相矛盾，已在 README 标注待确认。
 *
 * EveccaBeacon（《EVECCABeacon 协议 v1.0.1》第 3 章）：
 *   Device Sta(1)=8 | Product ID(2) | Frame Control(2) | Frame Counter(1)
 *   | [MAC(6)] | [Capability(1)] | [Object(n)]，各段是否出现由 Frame Control 决定。
 *   Object = TID(1) + DPID(4) + Type(1) + Len(1) + Value(n) + CRC16(2)，CRC 覆盖 TID..Value。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BLE_ADV_H
#define BLE_ADV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

/*------------------------------------------------------------------------------
 * EVECCA 传统广播
 *----------------------------------------------------------------------------*/
#define BLE_EVECCA_MFG_LEN      9u      /**< 状态1 + model2 + MAC6 */
#define BLE_EVECCA_OFF_STATE    0u
#define BLE_EVECCA_OFF_MODEL    1u
#define BLE_EVECCA_OFF_MAC      3u
#define BLE_EVECCA_OFF_STATUS   2u      /**< 状态广播字段（第 3 字节，1 起始） */

#define BLE_ADV_STATE_NORMAL    0x00u   /**< 普通模式 */
#define BLE_ADV_STATE_JOINING   0x01u   /**< 入网模式（配网） */
#define BLE_ADV_STATE_UPDATING  0x02u   /**< 升级模式 */
#define BLE_ADV_STATE_DIRECT    0x03u   /**< 直连广播 */
#define BLE_ADV_STATE_QUICK_CFG 0x04u   /**< 快捷配置（产测） */
#define BLE_ADV_STATE_NET_LOST  0x05u   /**< 网络断线（批量改密） */
#define BLE_ADV_STATE_JOINING2  0x06u   /**< 入网模式 2（控制器 4） */
#define BLE_ADV_STATE_STATUS    0x07u   /**< 状态广播（雨水 3S 离线） */
#define BLE_ADV_STATE_BEACON    0x08u   /**< beacon 广播（本协议） */

typedef struct {
    uint8_t  state;         /**< 见 BLE_ADV_STATE_* */
    uint16_t model;         /**< 原始 2 字节小端 */
    uint16_t model_eff;     /**< 实际生效 model（状态广播下按低字节） */
    uint8_t  mac[6];
    uint8_t  status;        /**< 状态广播值，仅 state==0x07 有效 */
    bool     has_status;
} ble_evecca_adv_t;

/** 解析 EVECCA 制造商数据（调用方需先剥掉 2 字节企业 ID） */
int ble_evecca_adv_parse(const uint8_t *mfg, size_t len, ble_evecca_adv_t *out);

/*------------------------------------------------------------------------------
 * EveccaBeacon 无连接广播
 *----------------------------------------------------------------------------*/
#define BEACON_DEV_STA_BEACON   0x08u

#define BEACON_FC_ENCRYPTED     (1u << 0)
#define BEACON_FC_MAC_INC       (1u << 1)
#define BEACON_FC_CAP_INC       (1u << 2)
#define BEACON_FC_OBJ_INC       (1u << 3)
#define BEACON_FC_VERSION_SHIFT 12u
#define BEACON_FC_VERSION_MASK  0x0Fu

#define BEACON_OBJ_VALUE_MAX    8u      /**< 属性值上限（MESH 体系 DP 数据 <=5 字节，留余量） */
#define BEACON_OBJ_HDR_LEN      7u      /**< TID1 + DPID4 + Type1 + Len1 */
#define BEACON_OBJ_CRC_LEN      2u

typedef struct {
    uint8_t  dev_sta;
    uint16_t product_id;
    uint16_t frame_ctrl;
    uint8_t  frame_counter;
    uint8_t  mac[6];
    bool     has_mac;
    uint8_t  capability;
    bool     has_capability;
    const uint8_t *object;   /**< 指向输入缓冲区，未解密 */
    size_t   object_len;
    bool     has_object;
} ble_beacon_adv_t;

typedef struct {
    uint8_t  tid;
    uint32_t dpid;
    uint8_t  type;
    uint8_t  len;
    uint8_t  value[BEACON_OBJ_VALUE_MAX];
} beacon_object_t;

/** 解析 beacon 制造商数据（调用方需先剥掉 2 字节企业 ID） */
int ble_beacon_adv_parse(const uint8_t *mfg, size_t len, ble_beacon_adv_t *out);

/** 解析 Object（已解密后的明文），含 CRC16 校验 */
int ble_beacon_object_parse(const uint8_t *obj, size_t len, beacon_object_t *out);

/**
 * @brief CRC16（覆盖 TID..Value）。
 * @note  文档只写"algorithm.h 标准函数"，未给多项式。此处按 CRC-16/CCITT-FALSE
 *        实现（poly 0x1021，init 0xFFFF，不反转），真机对数后如有差异只改本函数。
 */
uint16_t ble_crc16(const uint8_t *data, size_t len);

/** beacon 制造商数据的最小长度（不含可选段） */
#define BEACON_MFG_MIN_LEN      (1u + 2u + 2u + 1u)

#endif /* BLE_ADV_H */
