/**
 * @file    test_mqtt.c
 * @brief   MQTT 主题、JSON-RPC 报文与登录鉴权单测。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <stdio.h>
#include <string.h>

#include "auth_proto.h"
#include "board_config.h"
#include "mqtt_proto.h"
#include "test_util.h"

TEST_CASE(tc_mqtt_topic_build_report)
{
    char buf[CFG_MQTT_TOPIC_STR_MAX];
    int n;

    n = mqtt_topic_build(buf, sizeof(buf), "3527193", 12064662u, MQTT_TOPIC_REPORT,
                         MQTT_ROLE_PLAIN);
    TEST_ASSERT_EQ(23, n);
    TEST_ASSERT_STR("3527193/12064662/report", buf);

    (void)mqtt_topic_build(buf, sizeof(buf), "3527193", 12064662u, MQTT_TOPIC_CONTROL,
                           MQTT_ROLE_ACK);
    TEST_ASSERT_STR("3527193/12064662/control/ack", buf);

    (void)mqtt_topic_build(buf, sizeof(buf), "3527193", 12064662u, MQTT_TOPIC_INFO,
                           MQTT_ROLE_REPORT);
    TEST_ASSERT_STR("3527193/12064662/info/report", buf);
}

TEST_CASE(tc_mqtt_topic_build_overflow)
{
    char buf[8];

    TEST_ASSERT_EQ(PROTO_ERR_OVERFLOW,
                   mqtt_topic_build(buf, sizeof(buf), "3527193", 12064662u, MQTT_TOPIC_REPORT,
                                    MQTT_ROLE_PLAIN));
}

TEST_CASE(tc_mqtt_topic_parse_ok)
{
    mqtt_topic_t t;

    TEST_ASSERT_EQ(PROTO_OK, mqtt_topic_parse("3527193/12064662/report", &t));
    TEST_ASSERT_STR("3527193", t.fid);
    TEST_ASSERT_EQ(12064662, t.device_id);
    TEST_ASSERT_EQ(MQTT_TOPIC_REPORT, t.type);
    TEST_ASSERT_EQ(MQTT_ROLE_PLAIN, t.role);

    TEST_ASSERT_EQ(PROTO_OK, mqtt_topic_parse("3527193/12064662/control", &t));
    TEST_ASSERT_EQ(MQTT_TOPIC_CONTROL, t.type);

    TEST_ASSERT_EQ(PROTO_OK, mqtt_topic_parse("3527193/12064662/control/ack", &t));
    TEST_ASSERT_EQ(MQTT_ROLE_ACK, t.role);

    TEST_ASSERT_EQ(PROTO_OK, mqtt_topic_parse("3527193/12064662/info/report", &t));
    TEST_ASSERT_EQ(MQTT_TOPIC_INFO, t.type);
    TEST_ASSERT_EQ(MQTT_ROLE_REPORT, t.role);
}

TEST_CASE(tc_mqtt_topic_parse_bad)
{
    mqtt_topic_t t;

    TEST_ASSERT_EQ(PROTO_ERR_FORMAT, mqtt_topic_parse("3527193/report", &t));
    TEST_ASSERT_EQ(PROTO_ERR_FORMAT, mqtt_topic_parse("3527193/abc/report", &t));
    TEST_ASSERT_EQ(PROTO_ERR_FORMAT, mqtt_topic_parse("/12064662/report", &t));
    TEST_ASSERT_EQ(PROTO_ERR_NOT_FOUND, mqtt_topic_parse("3527193/12064662/unknown", &t));
    TEST_ASSERT_EQ(PROTO_ERR_UNSUPPORTED, mqtt_topic_parse("3527193/12064662/report/xx", &t));
}

TEST_CASE(tc_mqtt_topic_qos_and_retain)
{
    TEST_ASSERT_EQ(2, mqtt_topic_qos(MQTT_TOPIC_CONTROL, MQTT_ROLE_PLAIN));
    TEST_ASSERT_EQ(1, mqtt_topic_qos(MQTT_TOPIC_CONTROL, MQTT_ROLE_ACK));
    TEST_ASSERT_EQ(1, mqtt_topic_qos(MQTT_TOPIC_CONFIG, MQTT_ROLE_ACK));
    TEST_ASSERT_EQ(0, mqtt_topic_qos(MQTT_TOPIC_REPORT, MQTT_ROLE_PLAIN));
    TEST_ASSERT(mqtt_topic_retain(MQTT_TOPIC_ONLINE));
    TEST_ASSERT(!mqtt_topic_retain(MQTT_TOPIC_REPORT));
}

TEST_CASE(tc_mqtt_parse_attr_ctrl)
{
    const char *json =
        "{\"id\":12010001,\"method\":\"attr_ctrl\","
        "\"params\":[{\"did\":12064662,\"attr_type\":33619,\"value\":3}]}";
    mqtt_msg_t msg;

    TEST_ASSERT_EQ(PROTO_OK, mqtt_msg_parse(json, strlen(json), &msg));
    TEST_ASSERT_EQ(12010001, msg.id);
    TEST_ASSERT_EQ(MQTT_METHOD_ATTR_CTRL, msg.method);
    TEST_ASSERT_EQ(1, msg.n_params);
    TEST_ASSERT_EQ(12064662, msg.params[0].did);
    TEST_ASSERT_EQ(33619, msg.params[0].attr_type);
    TEST_ASSERT_EQ(0x8353, msg.params[0].dpid);
    TEST_ASSERT_EQ(3, msg.params[0].value);
    TEST_ASSERT_EQ(MQTT_KEY_ATTR_TYPE, msg.params[0].key_style);
}

TEST_CASE(tc_mqtt_parse_attr_set_dpid)
{
    const char *json =
        "{\"id\":1750410947,\"method\":\"attr_set\","
        "\"params\":[{\"did\":12064662,\"dpid\":50397,\"value\":5}]}";
    mqtt_msg_t msg;

    TEST_ASSERT_EQ(PROTO_OK, mqtt_msg_parse(json, strlen(json), &msg));
    TEST_ASSERT_EQ(MQTT_METHOD_ATTR_SET, msg.method);
    TEST_ASSERT_EQ(50397, msg.params[0].dpid);
    TEST_ASSERT_EQ(50397, msg.params[0].attr_type);
    TEST_ASSERT_EQ(MQTT_KEY_DPID, msg.params[0].key_style);
    TEST_ASSERT_EQ(5, msg.params[0].value);
}

TEST_CASE(tc_mqtt_parse_multi_params)
{
    const char *json =
        "{\"id\":1,\"pid\":2,\"method\":\"attr_changed\",\"params\":["
        "{\"did\":3909179,\"attr_type\":57639,\"value\":0},"
        "{\"did\":3909179,\"attr_type\":57640,\"value\":1}]}";
    mqtt_msg_t msg;

    TEST_ASSERT_EQ(PROTO_OK, mqtt_msg_parse(json, strlen(json), &msg));
    TEST_ASSERT_EQ(2, msg.n_params);
    TEST_ASSERT_EQ(57639, msg.params[0].attr_type);
    TEST_ASSERT_EQ(57640, msg.params[1].attr_type);
    TEST_ASSERT_EQ(1, msg.params[1].value);
}

TEST_CASE(tc_mqtt_parse_rejects_bad_param)
{
    mqtt_msg_t msg;

    /* 缺少 did */
    TEST_ASSERT(mqtt_msg_parse("{\"id\":1,\"params\":[{\"attr_type\":1}]}",
                               strlen("{\"id\":1,\"params\":[{\"attr_type\":1}]}"),
                               &msg) != PROTO_OK);
    /* 既无 dpid 也无 attr_type */
    TEST_ASSERT(mqtt_msg_parse("{\"id\":1,\"params\":[{\"did\":2}]}",
                               strlen("{\"id\":1,\"params\":[{\"did\":2}]}"),
                               &msg) != PROTO_OK);
    /* 非法 JSON */
    TEST_ASSERT(mqtt_msg_parse("not json", 8u, &msg) != PROTO_OK);
}

TEST_CASE(tc_mqtt_build_attr_changed)
{
    char buf[256];
    mqtt_param_t p;
    int n;

    (void)memset(&p, 0, sizeof(p));
    p.did = 12064662u;
    p.dpid = 50397u;
    p.attr_type = 50397u;
    p.value = 1;
    p.key_style = MQTT_KEY_ATTR_TYPE;

    n = mqtt_build_attr_changed(buf, sizeof(buf), 1750431609u, 69299441u, &p, 1u);
    TEST_ASSERT(n > 0);
    TEST_ASSERT_STR("{\"id\":1750431609,\"method\":\"attr_changed\",\"pid\":69299441,"
                    "\"params\":[{\"did\":12064662,\"attr_type\":50397,\"value\":1}]}",
                    buf);
}

TEST_CASE(tc_mqtt_build_attr_set_result)
{
    char buf[256];
    mqtt_param_t p;
    int32_t codes[1] = {0};
    const char *descs[1] = {"Success"};
    int n;

    (void)memset(&p, 0, sizeof(p));
    p.did = 200001u;
    p.dpid = 3345345636u;
    p.key_style = MQTT_KEY_DPID;

    n = mqtt_build_attr_set_result(buf, sizeof(buf), 123456789u, 123456789u, &p, codes, descs,
                                   1u);
    TEST_ASSERT(n > 0);
    TEST_ASSERT(strstr(buf, "\"method\":\"attr_set\"") != NULL);
    TEST_ASSERT(strstr(buf, "\"value\":0") != NULL);
    TEST_ASSERT(strstr(buf, "\"description\":\"Success\"") != NULL);
    TEST_ASSERT(strstr(buf, "\"dpid\":3345345636") != NULL);
}

TEST_CASE(tc_mqtt_build_error)
{
    char buf[128];

    TEST_ASSERT(mqtt_build_error(buf, sizeof(buf), 7u, -32601, "method not found") > 0);
    TEST_ASSERT_STR("{\"id\":7,\"error\":{\"code\":-32601,\"message\":\"method not found\"}}",
                    buf);
}

TEST_CASE(tc_mqtt_build_overflow)
{
    char buf[24];
    mqtt_param_t p;

    (void)memset(&p, 0, sizeof(p));
    p.did = 1u;
    p.dpid = 2u;
    TEST_ASSERT_EQ(PROTO_ERR_OVERFLOW, mqtt_build_attr_changed(buf, sizeof(buf), 1u, 2u, &p, 1u));
}

TEST_CASE(tc_auth_build_login_body)
{
    char buf[128];

    TEST_ASSERT(auth_build_login_body(buf, sizeof(buf), "efb9ec4e78cc56f59b19eecf7a34fe6032fd4a93",
                                      0xFFFFFFFFu, 304u) > 0);
    TEST_ASSERT_STR("{\"hid\":\"efb9ec4e78cc56f59b19eecf7a34fe6032fd4a93\","
                    "\"brand\":4294967295,\"model\":304}",
                    buf);
}

TEST_CASE(tc_auth_parse_login_response)
{
    const char *json =
        "{\"code\":200,\"msg\":\"设备登录成功\",\"result\":{"
        "\"did\":69299441,\"familyId\":\"d8bd2bac698e409f986ec324b1d9a2a7\",\"fid\":3527193,"
        "\"mqtt\":{\"ip\":\"mqtt.evecca.cn\",\"port\":5623,\"pwd\":\"10s756\","
        "\"topic\":\"3527193\",\"user\":\"10984\"},"
        "\"Mesh\":{\"ivindex\":\"1\",\"appkey\":\"6861697338686f63757436393736656c\","
        "\"netkey\":\"6671347371766e666b31346d62333761\"},"
        "\"name\":\"蓝牙网关\",\"time\":1750687328,\"token\":\"fea2f1b6-9068-4e8c-b6fb-470225ca7760\","
        "\"dpcfg_ver\":1001},\"success\":true}";
    auth_session_t s;
    char reason[32];

    TEST_ASSERT(auth_parse_login_response(json, strlen(json), &s, reason, sizeof(reason)));
    TEST_ASSERT_EQ(69299441, s.did);
    TEST_ASSERT_EQ(3527193, s.fid);
    TEST_ASSERT_STR("d8bd2bac698e409f986ec324b1d9a2a7", s.family_id);
    TEST_ASSERT_STR("mqtt.evecca.cn", s.mqtt_host);
    TEST_ASSERT_EQ(5623, s.mqtt_port);
    TEST_ASSERT_STR("10984", s.mqtt_user);
    TEST_ASSERT_STR("10s756", s.mqtt_pwd);
    TEST_ASSERT_STR("6861697338686f63757436393736656c", s.mesh_appkey);
    TEST_ASSERT_EQ(1001, s.dpcfg_ver);
    TEST_ASSERT_EQ(1, s.mesh_ivindex);
}

TEST_CASE(tc_auth_parse_login_reject)
{
    const char *json = "{\"code\":401,\"msg\":\"hid 无效\",\"success\":false}";
    auth_session_t s;
    char reason[32];

    TEST_ASSERT(!auth_parse_login_response(json, strlen(json), &s, reason, sizeof(reason)));
    TEST_ASSERT_STR("hid 无效", reason);
}

TEST_CASE(tc_auth_fill_mqtt_cfg)
{
    auth_session_t s;
    char client_id[16];
    char host[32];
    char user[16];
    char pwd[16];
    uint16_t port = 0u;

    (void)memset(&s, 0, sizeof(s));
    s.did = 69299441u;
    s.mqtt_port = 5623u;
    (void)snprintf(s.mqtt_host, sizeof(s.mqtt_host), "%s", "mqtt.evecca.cn");
    (void)snprintf(s.mqtt_user, sizeof(s.mqtt_user), "%s", "10984");
    (void)snprintf(s.mqtt_pwd, sizeof(s.mqtt_pwd), "%s", "10s756");

    TEST_ASSERT_EQ(PROTO_OK, auth_fill_mqtt_cfg(&s, client_id, sizeof(client_id), host,
                                                sizeof(host), &port, user, sizeof(user), pwd,
                                                sizeof(pwd)));
    TEST_ASSERT_STR("69299441", client_id);
    TEST_ASSERT_STR("mqtt.evecca.cn", host);
    TEST_ASSERT_EQ(5623, port);
    TEST_ASSERT_STR("10984", user);
}

void test_mqtt_register(void)
{
    TEST_REGISTER(tc_mqtt_topic_build_report);
    TEST_REGISTER(tc_mqtt_topic_build_overflow);
    TEST_REGISTER(tc_mqtt_topic_parse_ok);
    TEST_REGISTER(tc_mqtt_topic_parse_bad);
    TEST_REGISTER(tc_mqtt_topic_qos_and_retain);
    TEST_REGISTER(tc_mqtt_parse_attr_ctrl);
    TEST_REGISTER(tc_mqtt_parse_attr_set_dpid);
    TEST_REGISTER(tc_mqtt_parse_multi_params);
    TEST_REGISTER(tc_mqtt_parse_rejects_bad_param);
    TEST_REGISTER(tc_mqtt_build_attr_changed);
    TEST_REGISTER(tc_mqtt_build_attr_set_result);
    TEST_REGISTER(tc_mqtt_build_error);
    TEST_REGISTER(tc_mqtt_build_overflow);
    TEST_REGISTER(tc_auth_build_login_body);
    TEST_REGISTER(tc_auth_parse_login_response);
    TEST_REGISTER(tc_auth_parse_login_reject);
    TEST_REGISTER(tc_auth_fill_mqtt_cfg);
}
