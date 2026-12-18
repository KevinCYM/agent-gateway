/**
 * @file    mqtt_proto.c
 * @brief   MQTT 主题与 JSON-RPC 报文编解码实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "mqtt_proto.h"

#include <stdio.h>

#include "json_reader.h"
#include "json_writer.h"

#define MQTT_TOPIC_MAX_PARTS    4u
#define MQTT_TOPIC_SLASH        '/'
#define MQTT_ATTR_MASK          0x0000FFFFu

static const char *const s_type_names[MQTT_TOPIC_MAX] = {
    "control", "query", "info", "report", "log",
    "upgrade", "online", "config", "utc", "ntf",
};

typedef struct {
    mqtt_topic_type_t type;
    mqtt_topic_role_t role;
    uint8_t qos;
    bool retain;
} mqtt_topic_rule_t;

/* 顺序与 s_type_names 一致，索引即 mqtt_topic_type_t */
static const mqtt_topic_rule_t s_topic_rules[MQTT_TOPIC_MAX] = {
    {MQTT_TOPIC_CONTROL, MQTT_ROLE_PLAIN, 2u, false},
    {MQTT_TOPIC_QUERY,   MQTT_ROLE_PLAIN, 0u, false},
    {MQTT_TOPIC_INFO,    MQTT_ROLE_PLAIN, 0u, false},
    {MQTT_TOPIC_REPORT,  MQTT_ROLE_PLAIN, 0u, false},
    {MQTT_TOPIC_LOG,     MQTT_ROLE_PLAIN, 0u, false},
    {MQTT_TOPIC_UPGRADE, MQTT_ROLE_PLAIN, 1u, false},
    {MQTT_TOPIC_ONLINE,  MQTT_ROLE_PLAIN, 0u, true},
    {MQTT_TOPIC_CONFIG,  MQTT_ROLE_PLAIN, 1u, false},
    {MQTT_TOPIC_UTC,     MQTT_ROLE_PLAIN, 0u, false},
    {MQTT_TOPIC_NTF,     MQTT_ROLE_PLAIN, 0u, false},
};

const char *mqtt_topic_type_name(mqtt_topic_type_t type)
{
    if (type >= MQTT_TOPIC_MAX) {
        return "";
    }
    return s_type_names[type];
}

uint8_t mqtt_topic_qos(mqtt_topic_type_t type, mqtt_topic_role_t role)
{
    switch (type) {
        case MQTT_TOPIC_CONTROL:
            return (role == MQTT_ROLE_ACK) ? 1u : 2u;
        case MQTT_TOPIC_UPGRADE:
            return (role == MQTT_ROLE_PLAIN) ? 1u : 0u;
        case MQTT_TOPIC_CONFIG:
            return 1u;
        default:
            return 0u;
    }
}

bool mqtt_topic_retain(mqtt_topic_type_t type)
{
    if (type >= MQTT_TOPIC_MAX) {
        return false;
    }
    return s_topic_rules[type].retain;
}

int mqtt_topic_build(char *buf, size_t cap, const char *fid, uint32_t device_id,
                     mqtt_topic_type_t type, mqtt_topic_role_t role)
{
    int n;

    if ((buf == NULL) || (fid == NULL) || (type >= MQTT_TOPIC_MAX) || (cap < 2u)) {
        return PROTO_ERR_ARG;
    }
    if ((fid[0] == '\0') || (strchr(fid, MQTT_TOPIC_SLASH) != NULL)) {
        return PROTO_ERR_ARG;
    }

    switch (role) {
        case MQTT_ROLE_ACK:
            n = snprintf(buf, cap, "%s/%lu/%s/ack", fid, (unsigned long)device_id,
                         s_type_names[type]);
            break;
        case MQTT_ROLE_REPORT:
            n = snprintf(buf, cap, "%s/%lu/%s/report", fid, (unsigned long)device_id,
                         s_type_names[type]);
            break;
        case MQTT_ROLE_PLAIN:
        default:
            n = snprintf(buf, cap, "%s/%lu/%s", fid, (unsigned long)device_id,
                         s_type_names[type]);
            break;
    }
    if ((n < 0) || ((size_t)n >= cap)) {
        buf[0] = '\0';
        return PROTO_ERR_OVERFLOW;
    }
    return n;
}

int mqtt_topic_parse(const char *topic, mqtt_topic_t *out)
{
    const char *parts[MQTT_TOPIC_MAX_PARTS];
    size_t lens[MQTT_TOPIC_MAX_PARTS];
    uint8_t count = 0u;
    const char *p;
    uint32_t did = 0u;
    size_t i;
    bool digits;

    if ((topic == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }

    p = topic;
    while ((*p != '\0') && (count < MQTT_TOPIC_MAX_PARTS)) {
        parts[count] = p;
        while ((*p != '\0') && (*p != MQTT_TOPIC_SLASH)) {
            p++;
        }
        lens[count] = (size_t)(p - parts[count]);
        if (lens[count] == 0u) {
            return PROTO_ERR_FORMAT;
        }
        count++;
        if (*p == MQTT_TOPIC_SLASH) {
            p++;
            if (*p == '\0') {
                return PROTO_ERR_FORMAT;
            }
        }
    }
    if ((count < 3u) || (count > MQTT_TOPIC_MAX_PARTS)) {
        return PROTO_ERR_FORMAT;
    }
    if (lens[0] >= sizeof(out->fid)) {
        return PROTO_ERR_RANGE;
    }

    (void)memset(out, 0, sizeof(*out));
    (void)memcpy(out->fid, parts[0], lens[0]);
    out->fid[lens[0]] = '\0';

    /* did 必须为纯数字 */
    digits = (lens[1] > 0u) && (lens[1] <= 10u);
    for (i = 0u; (i < lens[1]) && digits; i++) {
        if ((parts[1][i] < '0') || (parts[1][i] > '9')) {
            digits = false;
            break;
        }
        did = did * 10u + (uint32_t)(parts[1][i] - '0');
    }
    if (!digits) {
        return PROTO_ERR_FORMAT;
    }
    out->device_id = did;

    for (i = 0u; i < (size_t)MQTT_TOPIC_MAX; i++) {
        if ((strlen(s_type_names[i]) == lens[2]) &&
            (strncmp(parts[2], s_type_names[i], lens[2]) == 0)) {
            out->type = (mqtt_topic_type_t)i;
            break;
        }
    }
    if (i == (size_t)MQTT_TOPIC_MAX) {
        return PROTO_ERR_NOT_FOUND;
    }

    if (count == 3u) {
        out->role = MQTT_ROLE_PLAIN;
        return PROTO_OK;
    }
    if ((lens[3] == 3u) && (strncmp(parts[3], "ack", 3u) == 0)) {
        out->role = MQTT_ROLE_ACK;
        return PROTO_OK;
    }
    if ((lens[3] == 6u) && (strncmp(parts[3], "report", 6u) == 0)) {
        out->role = MQTT_ROLE_REPORT;
        return PROTO_OK;
    }
    return PROTO_ERR_UNSUPPORTED;
}

const char *mqtt_method_name(mqtt_method_t method)
{
    switch (method) {
        case MQTT_METHOD_ATTR_SET:
            return "attr_set";
        case MQTT_METHOD_ATTR_CTRL:
            return "attr_ctrl";
        case MQTT_METHOD_ATTR_CHANGED:
            return "attr_changed";
        case MQTT_METHOD_GET_PROPERTIES:
            return "get_properties";
        case MQTT_METHOD_EVENT_REPORT:
            return "event_report";
        default:
            return "";
    }
}

static mqtt_method_t mqtt_method_parse(const char *s, size_t len)
{
    static const struct {
        const char *name;
        mqtt_method_t method;
    } map[] = {
        {"attr_set", MQTT_METHOD_ATTR_SET},
        {"set_properties", MQTT_METHOD_ATTR_SET},
        {"attr_ctrl", MQTT_METHOD_ATTR_CTRL},
        {"attr_changed", MQTT_METHOD_ATTR_CHANGED},
        {"properties_changed", MQTT_METHOD_ATTR_CHANGED},
        {"get_properties", MQTT_METHOD_GET_PROPERTIES},
        {"event_report", MQTT_METHOD_EVENT_REPORT},
    };
    size_t i;

    for (i = 0u; i < (sizeof(map) / sizeof(map[0])); i++) {
        if ((strlen(map[i].name) == len) && (strncmp(s, map[i].name, len) == 0)) {
            return map[i].method;
        }
    }
    return MQTT_METHOD_UNKNOWN;
}

static bool mqtt_parse_param(const jr_node_t *node, mqtt_param_t *out)
{
    const jr_node_t *did = jr_obj_get(node, "did");
    const jr_node_t *dpid = jr_obj_get(node, "dpid");
    const jr_node_t *attr = jr_obj_get(node, "attr_type");
    const jr_node_t *value = jr_obj_get(node, "value");
    int64_t tmp;

    if ((node == NULL) || (out == NULL) || (node->type != JR_TYPE_OBJECT)) {
        return false;
    }
    (void)memset(out, 0, sizeof(*out));

    if (!jr_get_u32(did, &out->did)) {
        return false;
    }
    if (attr != NULL) {
        if (!jr_get_u32(attr, &out->dpid)) {
            return false;
        }
        out->attr_type = (uint16_t)(out->dpid & MQTT_ATTR_MASK);
        out->key_style = MQTT_KEY_ATTR_TYPE;
    } else if (dpid != NULL) {
        if (!jr_get_u32(dpid, &out->dpid)) {
            return false;
        }
        out->attr_type = (uint16_t)(out->dpid & MQTT_ATTR_MASK);
        out->key_style = MQTT_KEY_DPID;
    } else {
        return false;
    }

    if (value != NULL) {
        if (jr_get_i64(value, &tmp)) {
            if ((tmp < (int64_t)INT32_MIN) || (tmp > (int64_t)INT32_MAX)) {
                return false;
            }
            out->value = (int32_t)tmp;
            out->value_is_string = false;
        } else if (value->type == JR_TYPE_STRING) {
            if (!jr_get_str(value, out->value_str, sizeof(out->value_str))) {
                return false;
            }
            out->value_is_string = true;
            out->value = 0;
        } else if (value->type == JR_TYPE_BOOL) {
            out->value = value->bval ? 1 : 0;
            out->value_is_string = false;
        } else {
            return false;
        }
    }
    return true;
}

static bool mqtt_parse_param_list(const jr_node_t *arr, mqtt_msg_t *out)
{
    const jr_node_t *it;
    uint16_t n = 0u;

    if ((arr == NULL) || (out == NULL)) {
        return true;
    }
    if (arr->type != JR_TYPE_ARRAY) {
        return false;
    }
    for (it = jr_arr_first(arr); it != NULL; it = jr_next(it)) {
        if (n >= MQTT_MAX_PARAMS) {
            return false; /* 超容量直接失败，不静默截断 */
        }
        if (!mqtt_parse_param(it, &out->params[n])) {
            return false;
        }
        n++;
    }
    out->n_params = n;
    return true;
}

int mqtt_msg_parse(const char *json, size_t len, mqtt_msg_t *out)
{
    static jr_doc_t s_doc;
    const jr_node_t *root;
    const jr_node_t *method;
    const jr_node_t *id;
    const jr_node_t *pid;
    const jr_node_t *params;
    const jr_node_t *result;
    const jr_node_t *error;

    if ((json == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    (void)memset(out, 0, sizeof(*out));

    if (!jr_parse(&s_doc, json, len)) {
        return PROTO_ERR_FORMAT;
    }
    root = jr_root(&s_doc);
    if ((root == NULL) || (root->type != JR_TYPE_OBJECT)) {
        return PROTO_ERR_FORMAT;
    }

    id = jr_obj_get(root, "id");
    if (id != NULL) {
        if (!jr_get_u32(id, &out->id)) {
            return PROTO_ERR_FORMAT;
        }
    }
    pid = jr_obj_get(root, "pid");
    if (pid != NULL) {
        (void)jr_get_u32(pid, &out->pid);
    }

    error = jr_obj_get(root, "error");
    if ((error != NULL) && (error->type == JR_TYPE_OBJECT)) {
        /* 云端返回的错误响应：method 可能缺省，交由调用方按 id 匹配 */
        return PROTO_ERR_RANGE;
    }

    method = jr_obj_get(root, "method");
    if ((method != NULL) && (method->type == JR_TYPE_STRING)) {
        out->method = mqtt_method_parse(method->str, method->str_len);
    }

    params = jr_obj_get(root, "params");
    result = jr_obj_get(root, "result");
    if (!mqtt_parse_param_list(params, out)) {
        return PROTO_ERR_FORMAT;
    }
    if ((params == NULL) && (!mqtt_parse_param_list(result, out))) {
        return PROTO_ERR_FORMAT;
    }
    return PROTO_OK;
}

int mqtt_build_attr_changed(char *buf, size_t cap, uint32_t id, uint32_t pid,
                            const mqtt_param_t *params, uint16_t n_params)
{
    jw_t w;
    uint16_t i;

    if ((buf == NULL) || ((params == NULL) && (n_params > 0u))) {
        return PROTO_ERR_ARG;
    }
    if (n_params > MQTT_MAX_PARAMS) {
        return PROTO_ERR_RANGE;
    }
    jw_init(&w, buf, cap);
    jw_obj_begin(&w);
    jw_key(&w, "id");
    jw_uint(&w, id);
    jw_key(&w, "method");
    jw_str(&w, mqtt_method_name(MQTT_METHOD_ATTR_CHANGED));
    jw_key(&w, "pid");
    jw_uint(&w, pid);
    jw_key(&w, "params");
    jw_arr_begin(&w);
    for (i = 0u; i < n_params; i++) {
        jw_obj_begin(&w);
        jw_key(&w, "did");
        jw_uint(&w, params[i].did);
        if (params[i].key_style == MQTT_KEY_DPID) {
            jw_key(&w, "dpid");
            jw_uint(&w, params[i].dpid);
        } else {
            jw_key(&w, "attr_type");
            jw_uint(&w, params[i].attr_type);
        }
        jw_key(&w, "value");
        if (params[i].value_is_string) {
            jw_str(&w, params[i].value_str);
        } else {
            jw_int(&w, params[i].value);
        }
        jw_obj_end(&w);
    }
    jw_arr_end(&w);
    jw_obj_end(&w);
    if (!jw_ok(&w)) {
        return PROTO_ERR_OVERFLOW;
    }
    return (int)jw_finish(&w);
}

int mqtt_build_attr_set_result(char *buf, size_t cap, uint32_t id, uint32_t pid,
                               const mqtt_param_t *params, const int32_t *codes,
                               const char *const *descs, uint16_t n_params)
{
    jw_t w;
    uint16_t i;

    if ((buf == NULL) || (params == NULL) || (codes == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (n_params > MQTT_MAX_PARAMS) {
        return PROTO_ERR_RANGE;
    }
    jw_init(&w, buf, cap);
    jw_obj_begin(&w);
    jw_key(&w, "id");
    jw_uint(&w, id);
    jw_key(&w, "method");
    jw_str(&w, mqtt_method_name(MQTT_METHOD_ATTR_SET));
    jw_key(&w, "pid");
    jw_uint(&w, pid);
    jw_key(&w, "result");
    jw_arr_begin(&w);
    for (i = 0u; i < n_params; i++) {
        jw_obj_begin(&w);
        jw_key(&w, "did");
        jw_uint(&w, params[i].did);
        if (params[i].key_style == MQTT_KEY_DPID) {
            jw_key(&w, "dpid");
            jw_uint(&w, params[i].dpid);
        } else {
            jw_key(&w, "attr_type");
            jw_uint(&w, params[i].attr_type);
        }
        jw_key(&w, "value");
        jw_int(&w, codes[i]);
        jw_key(&w, "description");
        jw_str(&w, ((descs != NULL) && (descs[i] != NULL)) ? descs[i] : "Success");
        jw_obj_end(&w);
    }
    jw_arr_end(&w);
    jw_obj_end(&w);
    if (!jw_ok(&w)) {
        return PROTO_ERR_OVERFLOW;
    }
    return (int)jw_finish(&w);
}

int mqtt_build_query_result(char *buf, size_t cap, uint32_t id, const mqtt_param_t *params,
                            uint16_t n_params)
{
    jw_t w;
    uint16_t i;

    if ((buf == NULL) || ((params == NULL) && (n_params > 0u))) {
        return PROTO_ERR_ARG;
    }
    if (n_params > MQTT_MAX_PARAMS) {
        return PROTO_ERR_RANGE;
    }
    jw_init(&w, buf, cap);
    jw_obj_begin(&w);
    jw_key(&w, "id");
    jw_uint(&w, id);
    jw_key(&w, "result");
    jw_arr_begin(&w);
    for (i = 0u; i < n_params; i++) {
        jw_obj_begin(&w);
        jw_key(&w, "did");
        jw_uint(&w, params[i].did);
        jw_key(&w, "dpid");
        jw_uint(&w, params[i].dpid);
        jw_key(&w, "value");
        if (params[i].value_is_string) {
            jw_str(&w, params[i].value_str);
        } else {
            jw_int(&w, params[i].value);
        }
        jw_obj_end(&w);
    }
    jw_arr_end(&w);
    jw_obj_end(&w);
    if (!jw_ok(&w)) {
        return PROTO_ERR_OVERFLOW;
    }
    return (int)jw_finish(&w);
}

int mqtt_build_error(char *buf, size_t cap, uint32_t id, int32_t code, const char *message)
{
    jw_t w;

    if (buf == NULL) {
        return PROTO_ERR_ARG;
    }
    jw_init(&w, buf, cap);
    jw_obj_begin(&w);
    jw_key(&w, "id");
    jw_uint(&w, id);
    jw_key(&w, "error");
    jw_obj_begin(&w);
    jw_key(&w, "code");
    jw_int(&w, (int64_t)code);
    jw_key(&w, "message");
    jw_str(&w, (message != NULL) ? message : "error");
    jw_obj_end(&w);
    jw_obj_end(&w);
    if (!jw_ok(&w)) {
        return PROTO_ERR_OVERFLOW;
    }
    return (int)jw_finish(&w);
}
