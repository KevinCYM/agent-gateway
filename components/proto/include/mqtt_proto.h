/**
 * @file    mqtt_proto.h
 * @brief   MQTT 协议编解码：主题构造/解析 + JSON-RPC 2.0 报文。
 *
 * 主题（《MQTT 协议 V2.0》3.1）：{FamilyId}/{DeviceId}/{TopicType}[/ack|report]
 *   例：3527193/12064662/report、3527193/12064662/control/ack
 *   FamilyId 段实际使用 fid（数字），32 字节 familyId 另用于 TEA 密钥派生。
 *
 * 报文（5.1 / 5.2）：完全遵循 JSON-RPC 2.0，method 取值
 *   set_properties(get) / properties_changed(event_report) 为 V2.0 标准命名，
 *   attr_set / attr_ctrl / attr_changed 为 MESH 兼容服务命名，本实现两者都识别。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef MQTT_PROTO_H
#define MQTT_PROTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

#ifndef MQTT_MAX_PARAMS
#define MQTT_MAX_PARAMS     16u
#endif
#ifndef MQTT_MAX_NODES
#define MQTT_MAX_NODES      128u
#endif

#define MQTT_FID_STR_MAX        20u   /**< fid 数字串上限 + 1 */
#define MQTT_FAMILY_ID_MAX      40u   /**< 32 字节 familyId + 1 */
#define MQTT_VALUE_STR_MAX      24u
#define MQTT_DESC_STR_MAX       32u

typedef enum {
    MQTT_TOPIC_CONTROL = 0,
    MQTT_TOPIC_QUERY,
    MQTT_TOPIC_INFO,
    MQTT_TOPIC_REPORT,
    MQTT_TOPIC_LOG,
    MQTT_TOPIC_UPGRADE,
    MQTT_TOPIC_ONLINE,
    MQTT_TOPIC_CONFIG,
    MQTT_TOPIC_UTC,
    MQTT_TOPIC_NTF,
    MQTT_TOPIC_MAX
} mqtt_topic_type_t;

typedef enum {
    MQTT_ROLE_PLAIN = 0,   /**< 无后缀 */
    MQTT_ROLE_ACK,         /**< "/ack" */
    MQTT_ROLE_REPORT       /**< "/report"（info、upgrade 的返回） */
} mqtt_topic_role_t;

typedef struct {
    char              fid[MQTT_FID_STR_MAX];
    uint32_t          device_id;
    mqtt_topic_type_t type;
    mqtt_topic_role_t role;
} mqtt_topic_t;

typedef enum {
    MQTT_METHOD_UNKNOWN = 0,
    MQTT_METHOD_ATTR_SET,        /**< "attr_set" / "set_properties" */
    MQTT_METHOD_ATTR_CTRL,       /**< "attr_ctrl" */
    MQTT_METHOD_ATTR_CHANGED,    /**< "attr_changed" / "properties_changed" */
    MQTT_METHOD_GET_PROPERTIES,  /**< "get_properties" */
    MQTT_METHOD_EVENT_REPORT     /**< "event_report" */
} mqtt_method_t;

/** 参数里属性标识用哪个字段名。云端两种都在用，按请求原文回显 */
typedef enum {
    MQTT_KEY_DPID = 0,
    MQTT_KEY_ATTR_TYPE
} mqtt_key_style_t;

typedef struct {
    uint32_t        did;
    uint32_t        dpid;
    uint16_t        attr_type;
    int32_t         value;
    bool            value_is_string;
    char            value_str[MQTT_VALUE_STR_MAX];
    mqtt_key_style_t key_style;
} mqtt_param_t;

typedef struct {
    uint32_t     id;
    uint32_t     pid;
    mqtt_method_t method;
    uint16_t     n_params;
    mqtt_param_t params[MQTT_MAX_PARAMS];
} mqtt_msg_t;

/*------------------------------------------------------------------------------
 * 主题
 *----------------------------------------------------------------------------*/
int mqtt_topic_build(char *buf, size_t cap, const char *fid, uint32_t device_id,
                     mqtt_topic_type_t type, mqtt_topic_role_t role);
int mqtt_topic_parse(const char *topic, mqtt_topic_t *out);
const char *mqtt_topic_type_name(mqtt_topic_type_t type);

/** 主题对应的 QoS（按协议 V2.0 第 3.2 节表格） */
uint8_t mqtt_topic_qos(mqtt_topic_type_t type, mqtt_topic_role_t role);

/** 主题是否使用 retain（仅 online） */
bool mqtt_topic_retain(mqtt_topic_type_t type);

/*------------------------------------------------------------------------------
 * JSON-RPC 报文
 *----------------------------------------------------------------------------*/
const char *mqtt_method_name(mqtt_method_t method);

/** 解析下行/上行报文。成功返回 PROTO_OK，失败返回 proto_err_t */
int mqtt_msg_parse(const char *json, size_t len, mqtt_msg_t *out);

/** 构造 properties_changed / attr_changed 上报 */
int mqtt_build_attr_changed(char *buf, size_t cap, uint32_t id, uint32_t pid,
                            const mqtt_param_t *params, uint16_t n_params);

/** 构造 attr_set 执行结果（result 中 value 为结果码，description 为描述） */
int mqtt_build_attr_set_result(char *buf, size_t cap, uint32_t id, uint32_t pid,
                               const mqtt_param_t *params, const int32_t *codes,
                               const char *const *descs, uint16_t n_params);

/** 构造 get_properties 查询结果 */
int mqtt_build_query_result(char *buf, size_t cap, uint32_t id, const mqtt_param_t *params,
                            uint16_t n_params);

/** 构造 JSON-RPC 错误响应 */
int mqtt_build_error(char *buf, size_t cap, uint32_t id, int32_t code, const char *message);

#endif /* MQTT_PROTO_H */
