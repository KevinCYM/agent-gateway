/**
 * @file    drv_mqtt.c
 * @brief   MQTT 驱动实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "drv_mqtt.h"

#include <string.h>

#include "board_config.h"
#include "bsp_log.h"
#include "bsp_net.h"

#define TAG             "drv_mqtt"

/* 网关需要订阅的下行主题（《MQTT 协议 V2.0》3.1 表格第 1/3/5/12/13/15/17 行） */
static const mqtt_topic_type_t s_downlink[] = {
    MQTT_TOPIC_CONTROL, MQTT_TOPIC_QUERY, MQTT_TOPIC_INFO,
    MQTT_TOPIC_CONFIG,  MQTT_TOPIC_UTC,   MQTT_TOPIC_NTF,
};

static drv_mqtt_route_t s_route;
static bool s_inited = false;
static char s_topic[CFG_MQTT_TOPIC_STR_MAX];

int drv_mqtt_init(const char *fid, uint32_t device_id)
{
    if (fid == NULL) {
        return PROTO_ERR_ARG;
    }
    if (strlen(fid) >= sizeof(s_route.fid)) {
        return PROTO_ERR_OVERFLOW;
    }
    (void)memset(&s_route, 0, sizeof(s_route));
    (void)memcpy(s_route.fid, fid, strlen(fid));
    s_route.device_id = device_id;
    s_inited = true;
    return PROTO_OK;
}

int drv_mqtt_connect(const char *host, uint16_t port, const char *client_id, const char *user,
                     const char *pwd, uint16_t keepalive_s)
{
    bsp_net_mqtt_cfg_t cfg;

    if ((host == NULL) || (client_id == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (!s_inited) {
        return PROTO_ERR_ARG;
    }
    (void)memset(&cfg, 0, sizeof(cfg));
    cfg.host = host;
    cfg.port = port;
    cfg.client_id = client_id;
    cfg.username = user;
    cfg.password = pwd;
    cfg.keepalive_s = (keepalive_s == 0u) ? CFG_MQTT_KEEPALIVE_S : keepalive_s;
    return bsp_net_mqtt_connect(&cfg);
}

int drv_mqtt_disconnect(void)
{
    return bsp_net_mqtt_disconnect();
}

int drv_mqtt_subscribe_downlink(void)
{
    size_t i;
    int rc;

    if (!s_inited) {
        return PROTO_ERR_ARG;
    }
    for (i = 0u; i < (sizeof(s_downlink) / sizeof(s_downlink[0])); i++) {
        rc = mqtt_topic_build(s_topic, sizeof(s_topic), s_route.fid, s_route.device_id,
                              s_downlink[i], MQTT_ROLE_PLAIN);
        if (rc < 0) {
            BSP_LOGE(TAG, "topic build failed: %d", rc);
            return rc;
        }
        rc = bsp_net_mqtt_subscribe(s_topic, mqtt_topic_qos(s_downlink[i], MQTT_ROLE_PLAIN));
        if (rc != 0) {
            BSP_LOGE(TAG, "subscribe %s failed: %d", s_topic, rc);
            return rc;
        }
        BSP_LOGI(TAG, "subscribed %s", s_topic);
    }
    return PROTO_OK;
}

int drv_mqtt_publish(mqtt_topic_type_t type, mqtt_topic_role_t role, const char *payload,
                     size_t len)
{
    int rc;

    if (!s_inited) {
        return PROTO_ERR_ARG;
    }
    if ((payload == NULL) || (len == 0u) || (len > CFG_MQTT_PAYLOAD_MAX)) {
        return PROTO_ERR_ARG;
    }
    rc = mqtt_topic_build(s_topic, sizeof(s_topic), s_route.fid, s_route.device_id, type, role);
    if (rc < 0) {
        return rc;
    }
    return bsp_net_mqtt_publish(s_topic, (const uint8_t *)payload, len,
                                mqtt_topic_qos(type, role), mqtt_topic_retain(type));
}
