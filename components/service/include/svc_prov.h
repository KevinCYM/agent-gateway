/**
 * @file    svc_prov.h
 * @brief   网关本地入网（BLE 配网）状态机。
 *
 * 流程（《MESH 网关通用协议文档》网关入网通信流程）：
 *   1. 重置后进入入网广播（二代蓝牙入网模式 2，同控制器 4）
 *   2. APP 连接，先发 8 字节明文随机数作为 TEA 动态密钥
 *   3. 网关更新密钥，回一帧加密的 STATUS_ERR(0) 确认
 *   4. APP 下发 CONFIG_SSID / CONFIG_WIFIPWD（加密帧，0xEA + 0x65）
 *   5. 网关连 Wi-Fi，推送 STATUS_NOWSTA=0x1D(连接中) / 0x1E(成功)
 *   6. 联网成功后进入登录流程
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_PROV_H
#define SVC_PROV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ble_tea.h"
#include "proto_types.h"

#define PROV_SSID_MAX       33u     /**< Wi-Fi SSID 32 + NUL */
#define PROV_PWD_MAX        65u     /**< Wi-Fi 密码 64 + NUL */
#define PROV_KEY_LEN        8u      /**< 动态密钥长度 */

typedef enum {
    PROV_STATE_IDLE = 0,
    PROV_STATE_ADVERTISING,
    PROV_STATE_WAIT_KEY,
    PROV_STATE_KEY_SET,
    PROV_STATE_WAIT_WIFI,
    PROV_STATE_NET_CONNECTING,
    PROV_STATE_DONE,
    PROV_STATE_FAILED
} prov_state_t;

typedef enum {
    PROV_EVT_START = 0,
    PROV_EVT_CONNECTED,
    PROV_EVT_KEY_RECEIVED,
    PROV_EVT_KEY_ACKED,
    PROV_EVT_WIFI_RECEIVED,
    PROV_EVT_NET_OK,
    PROV_EVT_NET_FAIL,
    PROV_EVT_DISCONNECTED,
    PROV_EVT_TICK
} prov_evt_t;

typedef enum {
    PROV_ACTION_NONE = 0,
    PROV_ACTION_ADV_START,
    PROV_ACTION_ACK_KEY,
    PROV_ACTION_WIFI_CONNECT,
    PROV_ACTION_SAVE_CONFIG,
    PROV_ACTION_FAIL
} prov_action_t;

typedef struct {
    prov_state_t state;
    uint32_t     started_ms;
    uint32_t     timeout_ms;
    char         ssid[PROV_SSID_MAX];
    char         pwd[PROV_PWD_MAX];
    ble_tea_key_t tea;
    bool         key_ready;
} prov_sm_t;

void prov_sm_init(prov_sm_t *sm, uint32_t timeout_ms);

/** 处理事件，返回需要执行的动作 */
prov_action_t prov_sm_step(prov_sm_t *sm, prov_evt_t evt, uint32_t now_ms);

/** 收到 8 字节明文动态密钥：更新 TEA 密钥 */
bool prov_sm_apply_key(prov_sm_t *sm, const uint8_t key[PROV_KEY_LEN]);

/** 收到 SSID / 密码（已解密后的明文，长度不含结尾 NUL） */
bool prov_sm_apply_wifi(prov_sm_t *sm, const char *ssid, size_t ssid_len, const char *pwd,
                        size_t pwd_len);

const char *prov_state_name(prov_state_t state);

#endif /* SVC_PROV_H */
