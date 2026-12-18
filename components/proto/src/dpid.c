/**
 * @file    dpid.c
 * @brief   DPID 转换框架实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "dpid.h"

static const dp_table_t *s_table = NULL;

static const dp_exception_t *dp_find_exception(uint16_t attr_type)
{
    uint16_t i;

    if ((s_table == NULL) || (s_table->exceptions == NULL)) {
        return NULL;
    }
    for (i = 0u; i < s_table->exception_len; i++) {
        if (s_table->exceptions[i].attr_type == attr_type) {
            return &s_table->exceptions[i];
        }
    }
    return NULL;
}

const dp_table_t *dp_table_bind(const dp_table_t *table)
{
    s_table = table;
    return s_table;
}

const dp_table_t *dp_table_bound(void)
{
    return s_table;
}

bool dp_attr_to_dpid(uint16_t attr_type, uint32_t *dpid)
{
    const dp_exception_t *exc;

    if (dpid == NULL) {
        return false;
    }
    exc = dp_find_exception(attr_type);
    if ((exc != NULL) && (exc->dpid_override != 0u)) {
        *dpid = exc->dpid_override;
        return true;
    }
    *dpid = DPID_BASE_MESH | (uint32_t)attr_type;
    return true;
}

bool dp_dpid_to_attr(uint32_t dpid, uint16_t *attr_type)
{
    if (attr_type == NULL) {
        return false;
    }
    if (dpid == 0u) {
        return false;
    }
    *attr_type = (uint16_t)(dpid & DPID_ATTR_MASK);
    return true;
}

static bool dp_fill_meta(uint16_t attr_type, const dp_meta_t *base, dp_meta_t *out)
{
    const dp_exception_t *exc;

    if (out == NULL) {
        return false;
    }
    exc = dp_find_exception(attr_type);

    if (base != NULL) {
        *out = *base;
    } else {
        out->dpid = 0u;
        out->attr_type = attr_type;
        out->val_type = (uint8_t)DP_VAL_U32;   /* 未知功能点按 4 字节整型，保守可用 */
        out->perm = (uint8_t)(DP_PERM_READ | DP_PERM_PUSH);
    }

    if (exc != NULL) {
        if (exc->dpid_override != 0u) {
            out->dpid = exc->dpid_override;
        }
        if (exc->val_type_override != 0u) {
            out->val_type = exc->val_type_override;
        }
        if (exc->perm_override != 0u) {
            out->perm = exc->perm_override;
        }
    }
    if (out->dpid == 0u) {
        (void)dp_attr_to_dpid(attr_type, &out->dpid);
    }
    out->attr_type = attr_type;
    return true;
}

bool dp_lookup_attr(uint16_t attr_type, dp_meta_t *out)
{
    const dp_meta_t *base = NULL;
    uint16_t i;

    if (out == NULL) {
        return false;
    }
    if (s_table != NULL) {
        for (i = 0u; i < s_table->meta_len; i++) {
            if (s_table->meta[i].attr_type == attr_type) {
                base = &s_table->meta[i];
                break;
            }
        }
    }
    return dp_fill_meta(attr_type, base, out);
}

bool dp_lookup_dpid(uint32_t dpid, dp_meta_t *out)
{
    uint16_t attr_type;

    if (!dp_dpid_to_attr(dpid, &attr_type)) {
        return false;
    }
    if (!dp_lookup_attr(attr_type, out)) {
        return false;
    }
    out->dpid = dpid;
    return true;
}

uint8_t dp_val_type_size(dp_val_type_t type)
{
    switch (type) {
        case DP_VAL_U8:
            return 1u;
        case DP_VAL_U16:
            return 2u;
        case DP_VAL_U32:
        case DP_VAL_I32:
            return 4u;
        case DP_VAL_RAW:
        case DP_VAL_NONE:
        default:
            return 0u;
    }
}

int dp_value_encode(dp_val_type_t type, int32_t value, uint8_t *buf, size_t cap)
{
    uint8_t size = dp_val_type_size(type);
    uint32_t raw = (uint32_t)value;

    if (buf == NULL) {
        return PROTO_ERR_ARG;
    }
    if ((size == 0u) || (size > DP_VALUE_BUF_MAX)) {
        return PROTO_ERR_UNSUPPORTED;
    }
    if (cap < (size_t)size) {
        return PROTO_ERR_OVERFLOW;
    }
    switch (size) {
        case 1u:
            buf[0] = (uint8_t)(raw & 0xFFu);
            break;
        case 2u:
            proto_put_u16_le(buf, (uint16_t)(raw & 0xFFFFu));
            break;
        default:
            proto_put_u32_le(buf, raw);
            break;
    }
    return (int)size;
}

bool dp_value_decode(const uint8_t *buf, size_t len, dp_val_type_t type, int32_t *out)
{
    uint8_t size = dp_val_type_size(type);

    if ((buf == NULL) || (out == NULL)) {
        return false;
    }
    if ((size == 0u) || (len < (size_t)size)) {
        return false;
    }
    switch (size) {
        case 1u:
            *out = (int32_t)buf[0];
            break;
        case 2u:
            *out = (int32_t)proto_get_u16_le(buf);
            break;
        default:
            *out = (int32_t)proto_get_u32_le(buf);
            break;
    }
    return true;
}

int32_t dp_value_to_cloud(uint16_t attr_type, int32_t device_value)
{
    const dp_exception_t *exc = dp_find_exception(attr_type);
    uint8_t i;

    if ((exc == NULL) || (exc->value_map == NULL)) {
        return device_value;
    }
    for (i = 0u; i < exc->value_map_len; i++) {
        if (exc->value_map[i].from == device_value) {
            return exc->value_map[i].to;
        }
    }
    return device_value;
}

int32_t dp_value_from_cloud(uint16_t attr_type, int32_t cloud_value)
{
    const dp_exception_t *exc = dp_find_exception(attr_type);
    uint8_t i;

    if ((exc == NULL) || (exc->value_map == NULL)) {
        return cloud_value;
    }
    for (i = 0u; i < exc->value_map_len; i++) {
        if (exc->value_map[i].to == cloud_value) {
            return exc->value_map[i].from;
        }
    }
    return cloud_value;
}
