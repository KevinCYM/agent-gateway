/**
 * @file    svc_window.c
 * @brief   开窗器状态机实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_window.h"

#include "ble_frame.h"

#define WIN_POSITION_MAX    100u
#define WIN_ERR_NONE        0u

static bool win_is_terminal(win_state_t state)
{
    return (state == WIN_STATE_OPEN) || (state == WIN_STATE_CLOSED) ||
           (state == WIN_STATE_STOPPED) || (state == WIN_STATE_TILT);
}

static win_state_t win_state_from_nowsta(uint8_t nowsta)
{
    switch (nowsta) {
        case BLE_STA_OPENING:
        case BLE_STA_OPENING_TO:
            return WIN_STATE_OPENING;
        case BLE_STA_CLOSING:
            return WIN_STATE_CLOSING;
        case BLE_STA_STOPPED:
            return WIN_STATE_STOPPED;
        case BLE_STA_OPEN:
            return WIN_STATE_OPEN;
        case BLE_STA_CLOSED:
            return WIN_STATE_CLOSED;
        case BLE_STA_TILT:
            return WIN_STATE_TILT;
        case BLE_STA_STUDYING:
            return WIN_STATE_STUDYING;
        case BLE_STA_STUDY_DONE:
            return WIN_STATE_STOPPED;
        default:
            /* 在线/离线/手动/充电/告警/复位类状态不改变运行态 */
            return WIN_STATE_UNKNOWN;
    }
}

void win_sm_init(win_sm_t *sm, uint32_t timeout_ms)
{
    if (sm == NULL) {
        return;
    }
    (void)memset(sm, 0, sizeof(*sm));
    sm->state = WIN_STATE_UNKNOWN;
    sm->pending_cmd = WIN_CMD_NONE;
    sm->timeout_ms = (timeout_ms == 0u) ? 1u : timeout_ms;
    sm->last_err = WIN_ERR_NONE;
}

bool win_sm_begin(win_sm_t *sm, win_cmd_t cmd, uint8_t target_pct, uint32_t tid,
                  uint32_t now_ms)
{
    if (sm == NULL) {
        return false;
    }
    if ((cmd == WIN_CMD_NONE) || (cmd > WIN_CMD_POS)) {
        return false;
    }
    if ((cmd == WIN_CMD_POS) && (target_pct > WIN_POSITION_MAX)) {
        return false;
    }

    sm->pending_cmd = cmd;
    sm->pending_tid = tid;
    sm->pending_since_ms = now_ms;
    sm->timed_out = false;
    sm->last_err = WIN_ERR_NONE;
    if (cmd == WIN_CMD_POS) {
        sm->target_pct = target_pct;
    }
    return true;
}

bool win_sm_on_status(win_sm_t *sm, uint8_t nowsta, uint32_t now_ms)
{
    win_state_t next;

    if (sm == NULL) {
        return false;
    }
    (void)now_ms;

    switch (nowsta) {
        case BLE_STA_FORCE_ALARM:
            sm->force_alarm = true;
            return true;
        case BLE_STA_FORCE_CLEAR:
            sm->force_alarm = false;
            return true;
        case BLE_STA_LOW_BATT:
            sm->low_battery = true;
            return true;
        case BLE_STA_LOW_BATT_CLEAR:
            sm->low_battery = false;
            return true;
        case BLE_STA_CHARGING_TYPEC:
        case BLE_STA_CHARGING_SOLAR:
            sm->charging = true;
            return true;
        case BLE_STA_NOT_CHARGING:
            sm->charging = false;
            return true;
        case BLE_STA_ONLINE:
            /* 上线不代表运行态，避免把未知状态覆盖成已知 */
            if (sm->state == WIN_STATE_FAULT) {
                sm->state = WIN_STATE_UNKNOWN;
            }
            return true;
        case BLE_STA_OFFLINE:
            sm->state = WIN_STATE_UNKNOWN;
            sm->pending_cmd = WIN_CMD_NONE;
            return true;
        default:
            break;
    }

    next = win_state_from_nowsta(nowsta);
    if (next == WIN_STATE_UNKNOWN) {
        return false;
    }
    sm->state = next;
    if ((win_is_terminal(next)) && (sm->pending_cmd != WIN_CMD_NONE)) {
        /* 设备已给出终态，视为指令已确认 */
        sm->pending_cmd = WIN_CMD_NONE;
        sm->timed_out = false;
    }
    return true;
}

bool win_sm_on_position(win_sm_t *sm, uint8_t position_pct)
{
    if (sm == NULL) {
        return false;
    }
    if (position_pct > WIN_POSITION_MAX) {
        return false;
    }
    sm->position_pct = position_pct;
    return true;
}

bool win_sm_on_error(win_sm_t *sm, uint16_t err_code)
{
    if (sm == NULL) {
        return false;
    }
    if (err_code == WIN_ERR_NONE) {
        return false;
    }
    sm->last_err = err_code;
    sm->pending_cmd = WIN_CMD_NONE;

    if (err_code == WIN_ERR_MEET_OBSTACLE) {
        sm->state = WIN_STATE_FAULT;
    } else if (err_code == WIN_ERR_DEV_NO_RESPONSE) {
        sm->state = WIN_STATE_UNKNOWN;
    } else {
        /* 其余错误只记录，不改运行态（例如保存配置失败） */
    }
    return true;
}

bool win_sm_tick(win_sm_t *sm, uint32_t now_ms)
{
    if (sm == NULL) {
        return false;
    }
    if (sm->pending_cmd == WIN_CMD_NONE) {
        return false;
    }
    if ((uint32_t)(now_ms - sm->pending_since_ms) < sm->timeout_ms) {
        return false;
    }

    sm->pending_cmd = WIN_CMD_NONE;
    sm->timed_out = true;
    sm->last_err = WIN_ERR_DEV_NO_RESPONSE;
    sm->state = WIN_STATE_UNKNOWN;
    return true;
}

bool win_sm_is_busy(const win_sm_t *sm)
{
    return (sm != NULL) && (sm->pending_cmd != WIN_CMD_NONE);
}

const char *win_state_name(win_state_t state)
{
    switch (state) {
        case WIN_STATE_CLOSED:
            return "closed";
        case WIN_STATE_OPENING:
            return "opening";
        case WIN_STATE_OPEN:
            return "open";
        case WIN_STATE_CLOSING:
            return "closing";
        case WIN_STATE_STOPPED:
            return "stopped";
        case WIN_STATE_TILT:
            return "tilt";
        case WIN_STATE_STUDYING:
            return "studying";
        case WIN_STATE_FAULT:
            return "fault";
        case WIN_STATE_UNKNOWN:
        default:
            return "unknown";
    }
}

const char *win_cmd_name(win_cmd_t cmd)
{
    switch (cmd) {
        case WIN_CMD_OPEN:
            return "open";
        case WIN_CMD_CLOSE:
            return "close";
        case WIN_CMD_STOP:
            return "stop";
        case WIN_CMD_TILT:
            return "tilt";
        case WIN_CMD_POS:
            return "pos";
        case WIN_CMD_NONE:
        default:
            return "none";
    }
}
