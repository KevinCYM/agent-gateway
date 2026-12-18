/**
 * @file    svc_gateway.c
 * @brief   网关生命周期状态机实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_gateway.h"

#include "proto_types.h"

#define GW_RETRY_CNT_MAX    6u

static uint32_t gw_backoff_next(const gw_sm_t *sm)
{
    uint32_t next = (sm->retry_ms == 0u) ? sm->retry_base_ms : (sm->retry_ms * 2u);

    if (next < sm->retry_base_ms) {
        next = sm->retry_base_ms;
    }
    if (next > sm->retry_max_ms) {
        next = sm->retry_max_ms;
    }
    return next;
}

void gw_sm_init(gw_sm_t *sm, uint32_t retry_base_ms, uint32_t retry_max_ms)
{
    if (sm == NULL) {
        return;
    }
    (void)memset(sm, 0, sizeof(*sm));
    sm->state = GW_STATE_INIT;
    sm->retry_base_ms = (retry_base_ms == 0u) ? 1u : retry_base_ms;
    sm->retry_max_ms = (retry_max_ms < sm->retry_base_ms) ? sm->retry_base_ms : retry_max_ms;
    sm->retry_ms = 0u;
    sm->retry_at_ms = 0u;
    sm->retry_cnt = 0u;
    sm->have_session = false;
}

static gw_action_t gw_enter_backoff(gw_sm_t *sm, uint32_t now_ms)
{
    sm->retry_ms = gw_backoff_next(sm);
    sm->retry_at_ms = now_ms + sm->retry_ms;
    if (sm->retry_cnt < GW_RETRY_CNT_MAX) {
        sm->retry_cnt++;
    }
    sm->state = GW_STATE_BACKOFF;
    return GW_ACTION_WAIT;
}

gw_action_t gw_sm_step(gw_sm_t *sm, gw_evt_t evt, uint32_t now_ms)
{
    if (sm == NULL) {
        return GW_ACTION_NONE;
    }

    switch (sm->state) {
        case GW_STATE_INIT:
            if (evt == GW_EVT_TICK) {
                sm->state = GW_STATE_PROVISIONING;
                return GW_ACTION_START_PROVISION;
            }
            return GW_ACTION_NONE;

        case GW_STATE_PROVISIONING:
            if (evt == GW_EVT_PROVISION_DONE) {
                sm->state = GW_STATE_LOGGING_IN;
                return GW_ACTION_DO_LOGIN;
            }
            if (evt == GW_EVT_NET_LOST) {
                return GW_ACTION_WAIT;
            }
            return GW_ACTION_NONE;

        case GW_STATE_LOGGING_IN:
            if (evt == GW_EVT_LOGIN_OK) {
                sm->have_session = true;
                sm->retry_ms = 0u;
                sm->retry_cnt = 0u;
                sm->state = GW_STATE_MQTT_CONNECTING;
                return GW_ACTION_CONNECT_MQTT;
            }
            if (evt == GW_EVT_LOGIN_FAIL) {
                sm->have_session = false;
                return gw_enter_backoff(sm, now_ms);
            }
            return GW_ACTION_NONE;

        case GW_STATE_MQTT_CONNECTING:
            if (evt == GW_EVT_MQTT_CONNECTED) {
                sm->state = GW_STATE_SYNCING;
                return GW_ACTION_SYNC_DATA;
            }
            if ((evt == GW_EVT_MQTT_DISCONNECTED) || (evt == GW_EVT_NET_LOST)) {
                return gw_enter_backoff(sm, now_ms);
            }
            return GW_ACTION_NONE;

        case GW_STATE_SYNCING:
            if (evt == GW_EVT_SYNC_DONE) {
                sm->retry_ms = 0u;
                sm->retry_cnt = 0u;
                sm->state = GW_STATE_ONLINE;
                return GW_ACTION_SUBSCRIBE;
            }
            if ((evt == GW_EVT_MQTT_DISCONNECTED) || (evt == GW_EVT_NET_LOST)) {
                return gw_enter_backoff(sm, now_ms);
            }
            return GW_ACTION_NONE;

        case GW_STATE_ONLINE:
            if ((evt == GW_EVT_MQTT_DISCONNECTED) || (evt == GW_EVT_NET_LOST)) {
                sm->have_session = false;
                return gw_enter_backoff(sm, now_ms);
            }
            return GW_ACTION_NONE;

        case GW_STATE_BACKOFF:
            if (evt == GW_EVT_NET_UP) {
                /* 网络恢复不必等退避计时 */
            } else if ((evt != GW_EVT_TICK) ||
                       ((int32_t)(now_ms - sm->retry_at_ms) < 0)) {
                return GW_ACTION_WAIT;
            }
            if (sm->have_session) {
                sm->state = GW_STATE_MQTT_CONNECTING;
                return GW_ACTION_CONNECT_MQTT;
            }
            sm->state = GW_STATE_LOGGING_IN;
            return GW_ACTION_DO_LOGIN;

        default:
            sm->state = GW_STATE_INIT;
            return GW_ACTION_NONE;
    }
}

const char *gw_state_name(gw_state_t state)
{
    switch (state) {
        case GW_STATE_INIT:
            return "init";
        case GW_STATE_PROVISIONING:
            return "provisioning";        case GW_STATE_LOGGING_IN:
            return "logging_in";
        case GW_STATE_MQTT_CONNECTING:
            return "mqtt_connecting";
        case GW_STATE_SYNCING:
            return "syncing";
        case GW_STATE_ONLINE:
            return "online";
        case GW_STATE_BACKOFF:
            return "backoff";
        default:
            return "unknown";
    }
}
