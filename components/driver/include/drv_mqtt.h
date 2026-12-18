/**
 * @file    drv_mqtt.h
 * @brief   MQTT 驱动：在 bsp_net 之上完成主题拼装与订阅表管理。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DRV_MQTT_H
#define DRV_MQTT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "mqtt_proto.h"
#include "proto_types.h"

typedef struct {
    char     fid[MQTT_FID_STR_MAX];
    uint32_t device_id;
} drv_mqtt_route_t;

/** 初始化并保存本机路由信息 */
int drv_mqtt_init(const char *fid, uint32_t device_id);

/** 连接（TLS）。host/port/凭证来自登录响应 */
int drv_mqtt_connect(const char *host, uint16_t port, const char *client_id, const char *user,
                     const char *pwd, uint16_t keepalive_s);

/** 断开 */
int drv_mqtt_disconnect(void);

/** 订阅下行主题：control / query / info / config / utc / ntf */
int drv_mqtt_subscribe_downlink(void);

/** 按主题类型发布；role 决定 /ack 或 /report 后缀 */
int drv_mqtt_publish(mqtt_topic_type_t type, mqtt_topic_role_t role, const char *payload,
                     size_t len);

#endif /* DRV_MQTT_H */
