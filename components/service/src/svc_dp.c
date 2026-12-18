/**
 * @file    svc_dp.c
 * @brief   DP 桥接实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_dp.h"

#include "dpid.h"

int svc_dp_from_raw(uint32_t did, uint32_t dpid, const uint8_t *raw, uint8_t len,
                    mqtt_param_t *out)
{
    dp_meta_t meta;
    int32_t value = 0;
    dp_val_type_t type;
    uint8_t size;

    if ((out == NULL) || ((raw == NULL) && (len > 0u))) {
        return PROTO_ERR_ARG;
    }
    if (!dp_lookup_dpid(dpid, &meta)) {
        return PROTO_ERR_NOT_FOUND;
    }

    type = (dp_val_type_t)meta.val_type;
    size = dp_val_type_size(type);
    if (size == 0u) {
        return PROTO_ERR_UNSUPPORTED;
    }
    if (len < size) {
        return PROTO_ERR_SHORT;
    }
    if (!dp_value_decode(raw, len, type, &value)) {
        return PROTO_ERR_FORMAT;
    }

    (void)memset(out, 0, sizeof(*out));
    out->did = did;
    out->dpid = dpid;
    out->attr_type = meta.attr_type;
    out->key_style = MQTT_KEY_ATTR_TYPE;
    out->value_is_string = false;
    out->value = dp_value_to_cloud(meta.attr_type, value);
    return PROTO_OK;
}

int svc_dp_from_uplink(uint32_t did, const mesh_attr_msg_t *msg, mqtt_param_t *out)
{
    uint32_t dpid;

    if ((msg == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (!dp_attr_to_dpid(msg->attr_type, &dpid)) {
        return PROTO_ERR_NOT_FOUND;
    }
    return svc_dp_from_raw(did, dpid, msg->data, msg->data_len, out);
}

int svc_dp_to_downlink(const mqtt_param_t *param, uint8_t tid, mesh_attr_msg_t *out)
{
    dp_meta_t meta;
    int32_t device_value;
    int n;

    if ((param == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (param->value_is_string) {
        /* 字符串类功能点（IP、密码等）走可变长度配置块，不走 Mesh 属性载荷 */
        return PROTO_ERR_UNSUPPORTED;
    }
    if (!dp_lookup_dpid(param->dpid, &meta)) {
        return PROTO_ERR_NOT_FOUND;
    }
    if ((meta.perm & DP_PERM_WRITE) == 0u) {
        return PROTO_ERR_UNSUPPORTED;
    }

    device_value = dp_value_from_cloud(meta.attr_type, param->value);
    (void)memset(out, 0, sizeof(*out));
    out->tid = tid;
    out->attr_type = meta.attr_type;
    n = dp_value_encode((dp_val_type_t)meta.val_type, device_value, out->data,
                        sizeof(out->data));
    if (n < 0) {
        return n;
    }
    out->data_len = (uint8_t)n;
    return PROTO_OK;
}

int svc_dp_from_beacon(uint32_t did, const beacon_object_t *obj, mqtt_param_t *out)
{
    if ((obj == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (obj->len == 0u) {
        return PROTO_ERR_SHORT;
    }
    return svc_dp_from_raw(did, obj->dpid, obj->value, obj->len, out);
}
