/**
 * @file    svc_prov.c
 * @brief   网关本地入网状态机实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_prov.h"

#define PROV_SSID_FIELD_MAX     32u     /**< Wi-Fi SSID 有效字符数 */
#define PROV_PWD_FIELD_MAX      64u
#define PROV_KEY_BYTES          8u

void prov_sm_init(prov_sm_t *sm, uint32_t timeout_ms)
{
    if (sm == NULL) {
        return;
    }
    (void)memset(sm, 0, sizeof(*sm));
    sm->state = PROV_STATE_IDLE;
    sm->timeout_ms = (timeout_ms == 0u) ? 1u : timeout_ms;
    sm->key_ready = false;
    ble_tea_key_init(&sm->tea);
}

static void prov_reset_credentials(prov_sm_t *sm)
{
    (void)memset(sm->ssid, 0, sizeof(sm->ssid));
    (void)memset(sm->pwd, 0, sizeof(sm->pwd));
}

bool prov_sm_apply_key(prov_sm_t *sm, const uint8_t key[PROV_KEY_LEN])
{
    if ((sm == NULL) || (key == NULL)) {
        return false;
    }
    if (sm->state != PROV_STATE_WAIT_KEY) {
        return false;
    }
    ble_tea_key_init(&sm->tea);
    ble_tea_key_set_dynamic(&sm->tea, key);
    sm->key_ready = true;
    return true;
}

static bool prov_copy_field(const char *src, size_t src_len, char *dst, size_t dst_cap,
                            size_t field_max)
{
    if ((src == NULL) || (dst == NULL) || (field_max >= dst_cap)) {
        return false;
    }
    if (src_len > field_max) {
        return false;
    }
    (void)memset(dst, 0, dst_cap);
    if (src_len > 0u) {
        (void)memcpy(dst, src, src_len);
    }
    dst[src_len] = '\0';
    return true;
}

bool prov_sm_apply_wifi(prov_sm_t *sm, const char *ssid, size_t ssid_len, const char *pwd,
                        size_t pwd_len)
{
    if (sm == NULL) {
        return false;
    }
    if ((sm->state != PROV_STATE_WAIT_WIFI) && (sm->state != PROV_STATE_KEY_SET)) {
        return false;
    }
    /* 文档示例中 SSID 块带结尾 '\0'，下发长度可能含 NUL，这里统一剥掉 */
    while ((ssid_len > 0u) && (ssid[ssid_len - 1u] == '\0')) {
        ssid_len--;
    }
    while ((pwd_len > 0u) && (pwd[pwd_len - 1u] == '\0')) {
        pwd_len--;
    }
    if (ssid_len == 0u) {
        return false;
    }
    if (!prov_copy_field(ssid, ssid_len, sm->ssid, sizeof(sm->ssid), PROV_SSID_FIELD_MAX)) {
        return false;
    }
    if (!prov_copy_field(pwd, pwd_len, sm->pwd, sizeof(sm->pwd), PROV_PWD_FIELD_MAX)) {
        return false;
    }
    return true;
}

prov_action_t prov_sm_step(prov_sm_t *sm, prov_evt_t evt, uint32_t now_ms)
{
    if (sm == NULL) {
        return PROV_ACTION_NONE;
    }

    switch (sm->state) {
        case PROV_STATE_IDLE:
            if (evt == PROV_EVT_START) {
                sm->started_ms = now_ms;
                prov_reset_credentials(sm);
                sm->key_ready = false;
                sm->state = PROV_STATE_ADVERTISING;
                return PROV_ACTION_ADV_START;
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_ADVERTISING:
            if (evt == PROV_EVT_CONNECTED) {
                sm->state = PROV_STATE_WAIT_KEY;
            } else if (evt == PROV_EVT_TICK) {
                if ((uint32_t)(now_ms - sm->started_ms) >= sm->timeout_ms) {
                    sm->state = PROV_STATE_FAILED;
                    return PROV_ACTION_FAIL;
                }
            } else {
                /* 其他事件忽略 */
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_WAIT_KEY:
            if (evt == PROV_EVT_KEY_RECEIVED) {
                sm->state = PROV_STATE_KEY_SET;
                return PROV_ACTION_ACK_KEY;
            }
            if (evt == PROV_EVT_DISCONNECTED) {
                sm->state = PROV_STATE_ADVERTISING;
                return PROV_ACTION_ADV_START;
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_KEY_SET:
            if (evt == PROV_EVT_KEY_ACKED) {
                sm->state = PROV_STATE_WAIT_WIFI;
            } else if (evt == PROV_EVT_DISCONNECTED) {
                sm->state = PROV_STATE_ADVERTISING;
                sm->key_ready = false;
                ble_tea_key_init(&sm->tea);
                return PROV_ACTION_ADV_START;
            } else {
                /* 其他事件忽略 */
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_WAIT_WIFI:
            if (evt == PROV_EVT_WIFI_RECEIVED) {
                if (sm->ssid[0] == '\0') {
                    return PROV_ACTION_NONE;
                }
                sm->state = PROV_STATE_NET_CONNECTING;
                return PROV_ACTION_WIFI_CONNECT;
            }
            if (evt == PROV_EVT_DISCONNECTED) {
                sm->state = PROV_STATE_ADVERTISING;
                sm->key_ready = false;
                ble_tea_key_init(&sm->tea);
                return PROV_ACTION_ADV_START;
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_NET_CONNECTING:
            if (evt == PROV_EVT_NET_OK) {
                sm->state = PROV_STATE_DONE;
                return PROV_ACTION_SAVE_CONFIG;
            }
            if (evt == PROV_EVT_NET_FAIL) {
                sm->state = PROV_STATE_WAIT_WIFI;
                return PROV_ACTION_NONE;
            }
            if (evt == PROV_EVT_TICK) {
                if ((uint32_t)(now_ms - sm->started_ms) >= sm->timeout_ms) {
                    sm->state = PROV_STATE_FAILED;
                    return PROV_ACTION_FAIL;
                }
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_DONE:
            if (evt == PROV_EVT_START) {
                prov_reset_credentials(sm);
                sm->key_ready = false;
                sm->started_ms = now_ms;
                sm->state = PROV_STATE_ADVERTISING;
                return PROV_ACTION_ADV_START;
            }
            return PROV_ACTION_NONE;

        case PROV_STATE_FAILED:
            if (evt == PROV_EVT_START) {
                prov_reset_credentials(sm);
                sm->key_ready = false;
                sm->started_ms = now_ms;
                sm->state = PROV_STATE_ADVERTISING;
                return PROV_ACTION_ADV_START;
            }
            return PROV_ACTION_NONE;

        default:
            sm->state = PROV_STATE_IDLE;
            return PROV_ACTION_NONE;
    }
}

const char *prov_state_name(prov_state_t state)
{
    switch (state) {
        case PROV_STATE_IDLE:
            return "idle";
        case PROV_STATE_ADVERTISING:
            return "advertising";
        case PROV_STATE_WAIT_KEY:
            return "wait_key";
        case PROV_STATE_KEY_SET:
            return "key_set";
        case PROV_STATE_WAIT_WIFI:
            return "wait_wifi";
        case PROV_STATE_NET_CONNECTING:
            return "net_connecting";
        case PROV_STATE_DONE:
            return "done";
        case PROV_STATE_FAILED:
            return "failed";
        default:
            return "unknown";
    }
}
