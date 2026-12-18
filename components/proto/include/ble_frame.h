/**
 * @file    ble_frame.h
 * @brief   易慧家二代蓝牙协议报文编解码（报文头 0xEA/0xEB/0xEC/0xFA..0xFC/0xCA）。
 *
 * 报文格式（《易慧家二代蓝牙协议文档 3.9》2.1/2.2）：
 *   报文头(1) + 消息号(1) + 发送方ID(4) + 接收方ID(4) + 设备类型(1) + 操作指令(1)
 *   + 数据长度(1) + 数据块(N)，多字节均为小端。
 * 数据块为 TLV：(块类型1 + 数据N)，可变长度块首字节为长度。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BLE_FRAME_H
#define BLE_FRAME_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

#define BLE_FRAME_HDR_LEN       13u     /**< 报文头 + 消息号 + 双 ID + 类型 + 指令 + 长度 */
#define BLE_FRAME_DATA_MAX      210u    /**< 文档规定单帧数据段上限 */
#define BLE_FRAME_TOTAL_MAX     (BLE_FRAME_HDR_LEN + BLE_FRAME_DATA_MAX)

/* 报文头 */
#define BLE_HDR_SET             0xEAu    /**< 设置类报文（发起端 -> 执行端） */
#define BLE_HDR_RET             0xEBu    /**< 返回类报文 */
#define BLE_HDR_MES             0xECu    /**< 推送类报文 */
#define BLE_HDR_ROUTE_SET       0xFAu
#define BLE_HDR_ROUTE_RET       0xFBu
#define BLE_HDR_ROUTE_MES       0xFCu
#define BLE_HDR_SPLIT           0xCAu    /**< 分包报文 */

/* 特殊 ID（附录 H） */
#define BLE_ID_ANY              0xFFFFFFFFu
#define BLE_ID_APP              0xFFFFFFFEu
#define BLE_ID_SERVER           0xFFFFFFFDu
#define BLE_ID_GATEWAY          0xFFFFFFFCu
#define BLE_ID_UNKNOWN          0x00000000u

/* 设备类型（附录 B 常用子集） */
#define BLE_DEV_CTRLBOX          0x01u
#define BLE_DEV_OPENER           0x02u
#define BLE_DEV_NETGENIE         0x03u
#define BLE_DEV_CTRLBOX2         0x05u
#define BLE_DEV_CTRLBOX4         0x1Au
#define BLE_DEV_SENSOR_RAIN4     0x28u   /**< 雨水传感器 4 */
#define BLE_DEV_CTRL_AIR_IR      0x34u   /**< 空调精灵 */
#define BLE_DEV_OPENER_IN4PRO    0x47u   /**< 内开开窗器 4 Pro */
#define BLE_DEV_OPENER_CASE4PRO  0x48u   /**< 平开开窗器 4 Pro */
#define BLE_DEV_SENSOR_PIR       0x97u
#define BLE_DEV_SENSOR_RAIN      0x98u
#define BLE_DEV_SENSOR_RAIN3     0x99u   /**< 雨水传感器 3/3S */
#define BLE_DEV_SENSOR_RAIN4S    0x9Au
#define BLE_DEV_SENSOR_RAIN3_ADV 0x9Bu   /**< 太阳能雨水传感器 3S（广播款） */
#define BLE_DEV_SENSOR_RAIN4_ADV 0x9Cu   /**< 太阳能雨水传感器 4（广播款） */
#define BLE_DEV_THIRD_PARTY      0xFAu
#define BLE_DEV_SCENE            0xFBu
#define BLE_DEV_SERVER           0xFCu
#define BLE_DEV_GATEWAY          0xFDu
#define BLE_DEV_PHONE            0xFEu
#define BLE_DEV_HELPER           0xFFu

/* 操作指令（附录 N 常用子集） */
#define BLE_CMD_NONE             0x00u
#define BLE_CMD_UPDATE           0x01u
#define BLE_CMD_OPEN             0x02u
#define BLE_CMD_CLOSE            0x03u
#define BLE_CMD_STOP             0x04u
#define BLE_CMD_OPENTILT         0x05u
#define BLE_CMD_LOCK             0x06u
#define BLE_CMD_UNLOCK           0x07u
#define BLE_CMD_OPENCLOSE        0x0Bu
#define BLE_CMD_OPER             0x13u   /**< 行程控制 */
#define BLE_CMD_STUDY            0x12u   /**< 行程学习 */
#define BLE_CMD_SYN_TIME         0x1Eu
#define BLE_CMD_MODIFY_ATTR      0x64u
#define BLE_CMD_MODIFY_CFG       0x65u
#define BLE_CMD_MODIFY_FAMILYID  0x67u
#define BLE_CMD_DELETE_DEVICE    0x6Fu
#define BLE_CMD_QUERY_BATT       0x79u
#define BLE_CMD_QUERY_STATUS     0x7Au
#define BLE_CMD_QUERY_CONFIG     0x7Bu
#define BLE_CMD_QUERY_ATTRIB     0x7Cu
#define BLE_CMD_QUERY_ALL        0x8Cu
#define BLE_CMD_MES_KEY          0x8Du
#define BLE_CMD_MES_BATT         0x8Eu
#define BLE_CMD_MES_CFG          0x8Fu
#define BLE_CMD_MES_STATUS       0x90u
#define BLE_CMD_MES_ATTRIB       0x91u
#define BLE_CMD_MES_VALUE        0x92u
#define BLE_CMD_MES_ERR          0x93u
#define BLE_CMD_MES_SENSOR       0x94u
#define BLE_CMD_MES_NEWDEV       0x95u
#define BLE_CMD_MES_SYNC         0x97u
#define BLE_CMD_HANDSHAKE        0xFAu

/* 块类型（附录 E 常用子集） */
#define BLE_BLK_ATTR_UID         1u
#define BLE_BLK_ATTR_MAC         2u
#define BLE_BLK_ATTR_INSIDE      3u
#define BLE_BLK_ATTR_ROMVER      4u
#define BLE_BLK_ATTR_WITHBATT    5u
#define BLE_BLK_ATTR_DEVID       6u
#define BLE_BLK_ATTR_TYPE        8u
#define BLE_BLK_CFG_MAX          65u
#define BLE_BLK_CFG_FAMILYID     77u
#define BLE_BLK_CFG_SSID         87u
#define BLE_BLK_CFG_WIFIPWD      88u
#define BLE_BLK_CFG_NETTYPE      89u
#define BLE_BLK_CFG_GATEWAYID    90u
#define BLE_BLK_STA_WIDTH        129u
#define BLE_BLK_STA_BATTERY      130u
#define BLE_BLK_STA_NOWSTA       131u
#define BLE_BLK_STA_NOWCMD       132u
#define BLE_BLK_STA_VALUE        133u
#define BLE_BLK_STA_ERR          134u
#define BLE_BLK_STA_SENSOR       135u
#define BLE_BLK_STA_SENSOR_LIST  140u

/* 常见状态码（附录 I） */
#define BLE_STA_ONLINE           0x01u
#define BLE_STA_OFFLINE          0x02u
#define BLE_STA_OPENING          0x03u
#define BLE_STA_CLOSING          0x04u
#define BLE_STA_OPENING_TO       0x05u
#define BLE_STA_STOPPED          0x06u
#define BLE_STA_STUDY_DONE       0x07u
#define BLE_STA_LOCKED           0x09u
#define BLE_STA_UNLOCKED         0x0Au
#define BLE_STA_OPEN             0x0Bu
#define BLE_STA_CLOSED           0x0Cu
#define BLE_STA_TILT             0x0Du
#define BLE_STA_MANUAL           0x0Eu
#define BLE_STA_MANUAL_RUN       0x0Fu
#define BLE_STA_RESET_DONE       0x10u
#define BLE_STA_STUDYING         0x11u
#define BLE_STA_FORCE_ALARM      0x12u
#define BLE_STA_FORCE_CLEAR      0x13u
#define BLE_STA_NOT_CHARGING     0x14u
#define BLE_STA_CHARGING_TYPEC   0x15u
#define BLE_STA_CHARGING_SOLAR   0x16u
#define BLE_STA_LOW_BATT         0x17u
#define BLE_STA_LOW_BATT_CLEAR   0x18u

/* 网关自身入网过程中的状态码（来源：MESH 网关通用协议文档 日志示例，附录 I 未收录） */
#define BLE_STA_GW_WIFI_LINKING  0x1Du
#define BLE_STA_GW_WIFI_OK       0x1Eu

typedef struct {
    uint8_t  header;        /**< 见 BLE_HDR_* */
    uint8_t  msg_id;
    uint32_t src_id;
    uint32_t dst_id;
    uint8_t  dev_type;
    uint8_t  cmd;
    uint16_t data_len;
    const uint8_t *data;    /**< 指向输入缓冲区，不拷贝 */
} ble_frame_t;

typedef struct {
    uint8_t   type;
    const uint8_t *data;
    uint16_t  len;
} ble_block_t;

/** 解码一帧。返回本帧总字节数（>0）或 proto_err_t（<0） */
int ble_frame_decode(const uint8_t *buf, size_t len, ble_frame_t *out);

/** 编码一帧。返回总字节数或 proto_err_t */
int ble_frame_encode(uint8_t *buf, size_t cap, const ble_frame_t *frame);

/** 便捷构造：只填头部字段，data 由调用方附加 */
void ble_frame_init(ble_frame_t *frame, uint8_t header, uint8_t msg_id, uint32_t src_id,
                    uint32_t dst_id, uint8_t dev_type, uint8_t cmd);

/** 遍历数据块。off 初值 0，返回 >0 表示取到一块，0 表示结束，<0 为错误 */
int ble_block_next(const uint8_t *data, uint16_t data_len, uint16_t *off, ble_block_t *out);

/** 块类型的固定数据长度；0 表示可变长度块（首字节为长度） */
uint8_t ble_block_fixed_len(uint8_t type);

/** 编码单个块到 buf，返回写入字节数或 proto_err_t */
int ble_block_encode(uint8_t *buf, size_t cap, uint8_t type, const void *payload, uint16_t len);

/** 在数据块序列中查找指定类型的块 */
bool ble_block_find(const uint8_t *data, uint16_t data_len, uint8_t type, ble_block_t *out);

#endif /* BLE_FRAME_H */
