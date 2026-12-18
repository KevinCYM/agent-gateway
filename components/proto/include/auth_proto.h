/**
 * @file    auth_proto.h
 * @brief   登录鉴权报文编解码。
 *
 * 流程（《MESH 网关通用协议文档》网关入网通信流程）：
 *   POST https://{host}:{port}/login  {"hid":"...","brand":4294967295,"model":304}
 *   -> {"code":200,"result":{"did":..,"familyId":"32字节","fid":..,
 *        "mqtt":{"ip","port","user","pwd","topic"},
 *        "mesh":{"ivindex","appkey","netkey"},"token":"..","dpcfg_ver":..}}
 * MQTT 登录：client_id 使用 did，用户名/密码来自登录响应。
 *
 * ！did 与 hid 的生成规则文档未给出（hid 为 40 位十六进制，疑似 SHA1(芯片唯一 ID)），
 *   本阶段从掉电存储读取，首次入网时由服务器配发，待与服务器侧确认后补实现。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef AUTH_PROTO_H
#define AUTH_PROTO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mqtt_proto.h"
#include "proto_types.h"

#define AUTH_HOST_STR_MAX       64u
#define AUTH_USER_STR_MAX       32u
#define AUTH_PWD_STR_MAX        64u
#define AUTH_TOKEN_STR_MAX      40u
#define AUTH_KEY_HEX_MAX        33u     /**< 16 字节 key 的十六进制串 + 1 */
#define AUTH_NAME_STR_MAX       24u
#define AUTH_HID_STR_MAX        48u

typedef struct {
    uint32_t did;
    uint32_t fid;
    char     family_id[MQTT_FAMILY_ID_MAX];

    char     mqtt_host[AUTH_HOST_STR_MAX];
    uint16_t mqtt_port;
    char     mqtt_user[AUTH_USER_STR_MAX];
    char     mqtt_pwd[AUTH_PWD_STR_MAX];

    char     mesh_appkey[AUTH_KEY_HEX_MAX];
    char     mesh_netkey[AUTH_KEY_HEX_MAX];
    uint16_t mesh_ivindex;

    char     token[AUTH_TOKEN_STR_MAX];
    char     name[AUTH_NAME_STR_MAX];
    uint32_t dpcfg_ver;
    uint32_t server_time;
} auth_session_t;

/** 构造登录请求体，返回字节数或 proto_err_t */
int auth_build_login_body(char *buf, size_t cap, const char *hid, uint32_t brand, uint32_t model);

/** 解析登录响应。code != 200 或字段缺失返回 false，reason 回填服务端 msg */
bool auth_parse_login_response(const char *json, size_t len, auth_session_t *out, char *reason,
                               size_t reason_cap);

/** 由登录结果生成 MQTT 连接参数（client_id = did 十进制串） */
int auth_fill_mqtt_cfg(const auth_session_t *session, char *client_id, size_t client_id_cap,
                       char *host, size_t host_cap, uint16_t *port, char *user, size_t user_cap,
                       char *pwd, size_t pwd_cap);

#endif /* AUTH_PROTO_H */
