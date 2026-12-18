/**
 * @file    bsp_net.h
 * @brief   Wi-Fi / MQTT / HTTPS 传输抽象。仅做字节搬运与连接管理。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_NET_H
#define BSP_NET_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BSP_NET_EVT_STA_CONNECTED = 0,
    BSP_NET_EVT_STA_DISCONNECTED,
    BSP_NET_EVT_MQTT_CONNECTED,
    BSP_NET_EVT_MQTT_DISCONNECTED,
    BSP_NET_EVT_MQTT_DATA,
} bsp_net_evt_t;

typedef struct {
    bsp_net_evt_t evt;
    const char *topic;        /**< BSP_NET_EVT_MQTT_DATA 时有值 */
    const uint8_t *payload;   /**< BSP_NET_EVT_MQTT_DATA 时有值，回调返回后失效 */
    size_t payload_len;
} bsp_net_evt_param_t;

typedef void (*bsp_net_evt_cb_t)(const bsp_net_evt_param_t *param);

typedef struct {
    const char *host;
    uint16_t    port;
    const char *client_id;
    const char *username;
    const char *password;
    uint16_t    keepalive_s;
} bsp_net_mqtt_cfg_t;

/** 初始化 Wi-Fi STA 与网络事件回调 */
int bsp_net_init(bsp_net_evt_cb_t cb);

/** 连接 AP，阻塞直到成功或超时 */
int bsp_net_wifi_connect(const char *ssid, const char *password, uint32_t timeout_ms);

/** 断开 AP */
int bsp_net_wifi_disconnect(void);

/** 建立 MQTT 连接（TLS），异步结果通过事件上报 */
int bsp_net_mqtt_connect(const bsp_net_mqtt_cfg_t *cfg);

/** 断开 MQTT */
int bsp_net_mqtt_disconnect(void);

/** 发布消息 */
int bsp_net_mqtt_publish(const char *topic, const uint8_t *data, size_t len, uint8_t qos,
                         bool retain);

/** 订阅主题 */
int bsp_net_mqtt_subscribe(const char *topic, uint8_t qos);

/** HTTPS POST，响应写入调用方缓冲区，返回实际长度或负错误码 */
int bsp_net_http_post(const char *host, uint16_t port, const char *path,
                      const char *body, char *resp, size_t resp_cap, uint32_t timeout_ms);

#endif /* BSP_NET_H */
