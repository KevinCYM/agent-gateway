/**
 * @file    auth_proto.c
 * @brief   登录鉴权报文编解码实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "auth_proto.h"

#include <stdio.h>

#include "json_reader.h"
#include "json_writer.h"

#define AUTH_CODE_OK        200
#define AUTH_MAX_NODES      128u

static jr_doc_t s_doc;

int auth_build_login_body(char *buf, size_t cap, const char *hid, uint32_t brand, uint32_t model)
{
    jw_t w;

    if ((buf == NULL) || (hid == NULL)) {
        return PROTO_ERR_ARG;
    }
    jw_init(&w, buf, cap);
    jw_obj_begin(&w);
    jw_key(&w, "hid");
    jw_str(&w, hid);
    jw_key(&w, "brand");
    jw_uint(&w, brand);
    jw_key(&w, "model");
    jw_uint(&w, model);
    jw_obj_end(&w);
    if (!jw_ok(&w)) {
        return PROTO_ERR_OVERFLOW;
    }
    return (int)jw_finish(&w);
}

static bool auth_copy_str(const jr_node_t *node, char *dst, size_t cap)
{
    if ((node == NULL) || (dst == NULL) || (cap == 0u)) {
        return false;
    }
    if (node->type != JR_TYPE_STRING) {
        return false;
    }
    return jr_get_str(node, dst, cap);
}

static bool auth_read_u32(const jr_node_t *obj, const char *key, uint32_t *out, bool required)
{
    const jr_node_t *n = jr_obj_get(obj, key);

    if (n == NULL) {
        return !required;
    }
    return jr_get_u32(n, out);
}

/* 服务器下发的部分字段是数字字符串（如 Mesh.ivindex: "1"），两种形式都接受 */
static bool auth_read_u32_loose(const jr_node_t *obj, const char *key, uint32_t *out)
{
    const jr_node_t *n = jr_obj_get(obj, key);
    char buf[12];
    uint32_t v = 0u;
    size_t i;

    if (n == NULL) {
        return false;
    }
    if (jr_get_u32(n, out)) {
        return true;
    }
    if (!jr_get_str(n, buf, sizeof(buf))) {
        return false;
    }
    if (buf[0] == '\0') {
        return false;
    }
    for (i = 0u; buf[i] != '\0'; i++) {
        if ((buf[i] < '0') || (buf[i] > '9')) {
            return false;
        }
        v = v * 10u + (uint32_t)(buf[i] - '0');
    }
    *out = v;
    return true;
}

bool auth_parse_login_response(const char *json, size_t len, auth_session_t *out, char *reason,
                               size_t reason_cap)
{
    const jr_node_t *root;
    const jr_node_t *result;
    const jr_node_t *mqtt;
    const jr_node_t *mesh;
    int64_t code = 0;
    uint32_t port = 0u;
    uint32_t iv = 0u;

    if ((json == NULL) || (out == NULL)) {
        return false;
    }
    (void)memset(out, 0, sizeof(*out));
    if (reason != NULL) {
        reason[0] = '\0';
    }

    if (!jr_parse(&s_doc, json, len)) {
        return false;
    }
    root = jr_root(&s_doc);
    if ((root == NULL) || (root->type != JR_TYPE_OBJECT)) {
        return false;
    }

    if (!jr_get_i64(jr_obj_get(root, "code"), &code) || (code != AUTH_CODE_OK)) {
        const jr_node_t *msg = jr_obj_get(root, "msg");

        if ((reason != NULL) && (reason_cap > 0u) && (msg != NULL)) {
            (void)auth_copy_str(msg, reason, reason_cap);
        }
        return false;
    }

    result = jr_obj_get(root, "result");
    if ((result == NULL) || (result->type != JR_TYPE_OBJECT)) {
        return false;
    }

    if (!auth_read_u32(result, "did", &out->did, true)) {
        return false;
    }
    if (!auth_read_u32(result, "fid", &out->fid, true)) {
        return false;
    }
    if (!auth_copy_str(jr_obj_get(result, "familyId"), out->family_id, sizeof(out->family_id))) {
        return false;
    }
    (void)auth_read_u32(result, "dpcfg_ver", &out->dpcfg_ver, false);
    (void)auth_read_u32(result, "time", &out->server_time, false);
    (void)auth_copy_str(jr_obj_get(result, "token"), out->token, sizeof(out->token));
    (void)auth_copy_str(jr_obj_get(result, "name"), out->name, sizeof(out->name));

    mqtt = jr_obj_get(result, "mqtt");
    if ((mqtt == NULL) || (mqtt->type != JR_TYPE_OBJECT)) {
        return false;
    }
    if (!auth_copy_str(jr_obj_get(mqtt, "ip"), out->mqtt_host, sizeof(out->mqtt_host))) {
        return false;
    }
    if (!auth_read_u32(mqtt, "port", &port, true) || (port == 0u) || (port > PROTO_U16_MAX_VAL)) {
        return false;
    }
    out->mqtt_port = (uint16_t)port;
    if (!auth_copy_str(jr_obj_get(mqtt, "user"), out->mqtt_user, sizeof(out->mqtt_user))) {
        return false;
    }
    (void)auth_copy_str(jr_obj_get(mqtt, "pwd"), out->mqtt_pwd, sizeof(out->mqtt_pwd));

    mesh = jr_obj_get(result, "Mesh");
    if (mesh == NULL) {
        mesh = jr_obj_get(result, "mesh");
    }
    if ((mesh != NULL) && (mesh->type == JR_TYPE_OBJECT)) {
        (void)auth_copy_str(jr_obj_get(mesh, "appkey"), out->mesh_appkey,
                            sizeof(out->mesh_appkey));
        (void)auth_copy_str(jr_obj_get(mesh, "netkey"), out->mesh_netkey,
                            sizeof(out->mesh_netkey));
        if (auth_read_u32_loose(mesh, "ivindex", &iv)) {
            out->mesh_ivindex = (uint16_t)(iv & PROTO_U16_MAX_VAL);
        }
    }
    return true;
}

int auth_fill_mqtt_cfg(const auth_session_t *session, char *client_id, size_t client_id_cap,
                       char *host, size_t host_cap, uint16_t *port, char *user, size_t user_cap,
                       char *pwd, size_t pwd_cap)
{
    int n;

    if ((session == NULL) || (client_id == NULL) || (host == NULL) || (port == NULL) ||
        (user == NULL) || (pwd == NULL)) {
        return PROTO_ERR_ARG;
    }
    n = snprintf(client_id, client_id_cap, "%lu", (unsigned long)session->did);
    if ((n < 0) || ((size_t)n >= client_id_cap)) {
        return PROTO_ERR_OVERFLOW;
    }
    n = snprintf(host, host_cap, "%s", session->mqtt_host);
    if ((n < 0) || ((size_t)n >= host_cap)) {
        return PROTO_ERR_OVERFLOW;
    }
    *port = session->mqtt_port;
    n = snprintf(user, user_cap, "%s", session->mqtt_user);
    if ((n < 0) || ((size_t)n >= user_cap)) {
        return PROTO_ERR_OVERFLOW;
    }
    n = snprintf(pwd, pwd_cap, "%s", session->mqtt_pwd);
    if ((n < 0) || ((size_t)n >= pwd_cap)) {
        return PROTO_ERR_OVERFLOW;
    }
    return PROTO_OK;
}
