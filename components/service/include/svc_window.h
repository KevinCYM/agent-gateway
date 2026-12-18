/**
 * @file    svc_window.h
 * @brief   开窗器（Mesh 子设备）状态机。纯逻辑，时间由调用方注入，便于主机侧单测。
 *
 * 状态来源：二代蓝牙 STATUS_NOWSTA（附录 I）与 STATUS_ERR（附录 G）。
 * 设计原则：状态以设备上报为准，网关不做乐观置位；指令只登记"待确认"，
 *          超时未确认则置 timed_out 并回填 ERR_DEV_NO_RESPONSE。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef SVC_WINDOW_H
#define SVC_WINDOW_H

#include <stdbool.h>
#include <stdint.h>

#include "proto_types.h"

#define WIN_ERR_DEV_NO_RESPONSE     4202u   /**< 附录 G：设备无响应 */
#define WIN_ERR_MEET_OBSTACLE       4601u   /**< 附录 G：遇阻停 */
#define WIN_ERR_DEVICE_BUSY         4203u   /**< 附录 G：设备正忙 */

typedef enum {
    WIN_STATE_UNKNOWN = 0,
    WIN_STATE_CLOSED,
    WIN_STATE_OPENING,
    WIN_STATE_OPEN,
    WIN_STATE_CLOSING,
    WIN_STATE_STOPPED,
    WIN_STATE_TILT,
    WIN_STATE_STUDYING,
    WIN_STATE_FAULT
} win_state_t;

typedef enum {
    WIN_CMD_NONE = 0,
    WIN_CMD_OPEN,
    WIN_CMD_CLOSE,
    WIN_CMD_STOP,
    WIN_CMD_TILT,
    WIN_CMD_POS          /**< 按百分比行程运行 */
} win_cmd_t;

typedef struct {
    win_state_t state;
    win_cmd_t   pending_cmd;
    uint32_t    pending_tid;
    uint32_t    pending_since_ms;
    uint32_t    timeout_ms;
    uint8_t     position_pct;
    uint8_t     target_pct;
    uint16_t    last_err;
    bool        force_alarm;
    bool        low_battery;
    bool        charging;
    bool        timed_out;
} win_sm_t;

void win_sm_init(win_sm_t *sm, uint32_t timeout_ms);

/** 登记一条待确认指令。target_pct 仅 WIN_CMD_POS 使用 */
bool win_sm_begin(win_sm_t *sm, win_cmd_t cmd, uint8_t target_pct, uint32_t tid,
                  uint32_t now_ms);

/** 收到设备状态码（STATUS_NOWSTA） */
bool win_sm_on_status(win_sm_t *sm, uint8_t nowsta, uint32_t now_ms);

/** 收到设备行程（STATUS_WIDTH，已换算为百分比） */
bool win_sm_on_position(win_sm_t *sm, uint8_t position_pct);

/** 收到设备错误码（STATUS_ERR） */
bool win_sm_on_error(win_sm_t *sm, uint16_t err_code);

/** 周期检查超时，返回 true 表示本次调用产生了超时事件 */
bool win_sm_tick(win_sm_t *sm, uint32_t now_ms);

/** 是否存在未确认指令 */
bool win_sm_is_busy(const win_sm_t *sm);

const char *win_state_name(win_state_t state);
const char *win_cmd_name(win_cmd_t cmd);

#endif /* SVC_WINDOW_H */
