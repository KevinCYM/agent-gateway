/**
 * @file    svc_gateway.h
 * @brief   网关生命周期状态机：入网 -> 登录 -> MQTT -> 同步 -> 在线。
 * @note    纯逻辑，所有动作以 gw_action_t 返回，由 app 层执行；时间由调用方注入。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_GATEWAY_H
#define SVC_GATEWAY_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    GW_STATE_INIT = 0,
    GW_STATE_PROVISIONING,   /**< 等待本地入网（BLE 配网） */
    GW_STATE_LOGGING_IN,     /**< HTTPS 登录 */
    GW_STATE_MQTT_CONNECTING,
    GW_STATE_SYNCING,        /**< 同步 DP 配置表与设备列表 */
    GW_STATE_ONLINE,
    GW_STATE_BACKOFF         /**< 退避重试 */
} gw_state_t;

typedef enum {
    GW_EVT_TICK = 0,
    GW_EVT_PROVISION_DONE,
    GW_EVT_LOGIN_OK,
    GW_EVT_LOGIN_FAIL,
    GW_EVT_MQTT_CONNECTED,
    GW_EVT_MQTT_DISCONNECTED,
    GW_EVT_SYNC_DONE,
    GW_EVT_NET_LOST,
    GW_EVT_NET_UP
} gw_evt_t;

typedef enum {
    GW_ACTION_NONE = 0,
    GW_ACTION_START_PROVISION,
    GW_ACTION_DO_LOGIN,
    GW_ACTION_CONNECT_MQTT,
    GW_ACTION_SUBSCRIBE,
    GW_ACTION_SYNC_DATA,
    GW_ACTION_WAIT
} gw_action_t;

typedef struct {
    gw_state_t state;
    uint32_t   retry_base_ms;
    uint32_t   retry_max_ms;
    uint32_t   retry_ms;        /**< 本次退避时长 */
    uint32_t   retry_at_ms;     /**< 退避到期时刻 */
    uint8_t    retry_cnt;
    bool       have_session;    /**< 已持有登录态，重试可直接建 MQTT 连接 */
} gw_sm_t;

void gw_sm_init(gw_sm_t *sm, uint32_t retry_base_ms, uint32_t retry_max_ms);

/** 推进一步。返回需要 app 层执行的动作 */
gw_action_t gw_sm_step(gw_sm_t *sm, gw_evt_t evt, uint32_t now_ms);

const char *gw_state_name(gw_state_t state);

#endif /* SVC_GATEWAY_H */
