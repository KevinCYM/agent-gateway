/**
 * @file    dpid.h
 * @brief   DPID 转换框架。attr_type 与 DPID 的互转、值编解码、例外清单。
 *
 * 规则（《MESH 网关通用协议文档 附录 A》+《DPID 协议表》）：
 *   - MESH 载荷中的 attr_type 为 2 字节，等于 DPID 的低两字节。
 *   - 默认反向映射：dpid = 0x04010000 | attr_type（对应 DPID 4010001 起的通用功能区）。
 *   - 协议表里存在少数不能按默认规则换算、或取值语义不同的功能点，
 *     统一放进"例外清单"（dp_exception_t），由配置提供，框架本身不含业务常量。
 *
 * 本模块为纯逻辑，映射表由使用方通过 dp_table_bind() 注入，便于主机侧单测。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DPID_H
#define DPID_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

#define DPID_BASE_MESH          0x04010000u
#define DPID_ATTR_MASK          0x0000FFFFu
#define DP_VALUE_BUF_MAX        5u      /**< MESH 体系 DP 数据上限 5 字节 */

/** 属性值类型。数值即编码字节数标识，不直接等于长度 */
typedef enum {
    DP_VAL_NONE = 0,
    DP_VAL_U8   = 1,
    DP_VAL_U16  = 2,
    DP_VAL_U32  = 3,
    DP_VAL_I32  = 4,
    DP_VAL_RAW  = 5      /**< 不定长原始数据，由调用方按 len 处理 */
} dp_val_type_t;

#define DP_PERM_READ            0x01u
#define DP_PERM_WRITE           0x02u
#define DP_PERM_PUSH            0x04u

typedef struct {
    uint32_t dpid;
    uint16_t attr_type;
    uint8_t  val_type;   /**< dp_val_type_t */
    uint8_t  perm;       /**< DP_PERM_* 位或 */
} dp_meta_t;

/** 取值映射项，用于"设备侧枚举值 != 云端枚举值"的功能点 */
typedef struct {
    int32_t from;
    int32_t to;
} dp_enum_map_t;

/**
 * @brief 例外项。所有 override 为 0 表示不覆盖默认规则。
 */
typedef struct {
    uint16_t attr_type;
    uint32_t dpid_override;
    uint8_t  val_type_override;
    uint8_t  perm_override;
    const dp_enum_map_t *value_map;
    uint8_t  value_map_len;
} dp_exception_t;

typedef struct {
    const dp_meta_t      *meta;
    uint16_t              meta_len;
    const dp_exception_t *exceptions;
    uint16_t              exception_len;
} dp_table_t;

/** 绑定映射表（配置层提供），返回绑定的表指针 */
const dp_table_t *dp_table_bind(const dp_table_t *table);
const dp_table_t *dp_table_bound(void);

/** attr_type -> dpid；未在表中登记时按默认规则换算 */
bool dp_attr_to_dpid(uint16_t attr_type, uint32_t *dpid);

/** dpid -> attr_type（低两字节）；dpid 为 0 返回 false */
bool dp_dpid_to_attr(uint32_t dpid, uint16_t *attr_type);

/** 查表取元数据（含例外覆盖后的结果） */
bool dp_lookup_attr(uint16_t attr_type, dp_meta_t *out);
bool dp_lookup_dpid(uint32_t dpid, dp_meta_t *out);

/** 值类型对应的字节数；DP_VAL_RAW/NONE 返回 0 */
uint8_t dp_val_type_size(dp_val_type_t type);

/** 按类型把小端数据编码到 buf，返回值长度或 proto_err_t */
int dp_value_encode(dp_val_type_t type, int32_t value, uint8_t *buf, size_t cap);

/** 按类型解码小端数据，成功返回 true */
bool dp_value_decode(const uint8_t *buf, size_t len, dp_val_type_t type, int32_t *out);

/** 设备侧取值 -> 云端取值（应用例外清单），无映射时原样返回 */
int32_t dp_value_to_cloud(uint16_t attr_type, int32_t device_value);

/** 云端取值 -> 设备侧取值（应用例外清单的反向映射） */
int32_t dp_value_from_cloud(uint16_t attr_type, int32_t cloud_value);

#endif /* DPID_H */
