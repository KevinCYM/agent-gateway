/**
 * @file    bsp_net.c
 * @brief   Wi-Fi / MQTT / HTTPS 传输——第一阶段桩实现。
 * @note    入网后需要真实 SSID/密码与服务器地址才能联调，当前只保证接口可链接。
 *          真机阶段替换步骤：
 *            1. esp_netif_init() + esp_event_loop_create_default() + esp_wifi_init()
 *            2. esp_mqtt_client_init() 配置 uri="mqtts://host:port" 与 client_id=did
 *            3. esp_http_client 做 HTTPS POST（登录）
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_net.h"

#include <string.h>

#include "esp_err.h"

#include "board_config.h"
#include "bsp_log.h"

#define TAG                 "bsp_net"
#define NET_STUB_ERR        (ESP_ERR_NOT_SUPPORTED)

static bsp_net_evt_cb_t s_evt_cb = NULL;

int bsp_net_init(bsp_net_evt_cb_t cb)
{
    s_evt_cb = cb;
    BSP_LOGW(TAG, "network stub: wifi/mqtt not started");
    return 0;
}

int bsp_net_wifi_connect(const char *ssid, const char *password, uint32_t timeout_ms)
{
    if (ssid == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "wifi_connect stub, ssid=%s pwd_len=%u timeout=%u ms", ssid,
             (unsigned)((password != NULL) ? strlen(password) : 0u), (unsigned)timeout_ms);
    return NET_STUB_ERR;
}

int bsp_net_wifi_disconnect(void)
{
    return NET_STUB_ERR;
}

int bsp_net_mqtt_connect(const bsp_net_mqtt_cfg_t *cfg)
{
    if ((cfg == NULL) || (cfg->host == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "mqtt_connect stub, host=%s port=%u", cfg->host, (unsigned)cfg->port);
    return NET_STUB_ERR;
}

int bsp_net_mqtt_disconnect(void)
{
    return NET_STUB_ERR;
}

int bsp_net_mqtt_publish(const char *topic, const uint8_t *data, size_t len, uint8_t qos,
                         bool retain)
{
    if ((topic == NULL) || (data == NULL)) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "publish stub, topic=%s len=%u qos=%u retain=%d", topic, (unsigned)len,
             (unsigned)qos, (int)retain);
    return NET_STUB_ERR;
}

int bsp_net_mqtt_subscribe(const char *topic, uint8_t qos)
{
    if (topic == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    BSP_LOGD(TAG, "subscribe stub, topic=%s qos=%u", topic, (unsigned)qos);
    return NET_STUB_ERR;
}

int bsp_net_http_post(const char *host, uint16_t port, const char *path, const char *body,
                      char *resp, size_t resp_cap, uint32_t timeout_ms)
{
    (void)host;
    (void)port;
    (void)path;
    (void)body;
    (void)resp;
    (void)resp_cap;
    (void)timeout_ms;
    return NET_STUB_ERR;
}

void bsp_net_stub_emit(const bsp_net_evt_param_t *param)
{
    if ((s_evt_cb != NULL) && (param != NULL)) {
        s_evt_cb(param);
    }
}
