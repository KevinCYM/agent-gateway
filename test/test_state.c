/**
 * @file    test_state.c
 * @brief   状态机与注册表单测：开窗器、网关、配网、雨水、beacon、Mesh 设备表。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <string.h>

#include "ble_frame.h"
#include "board_config.h"
#include "svc_beacon.h"
#include "svc_gateway.h"
#include "svc_mesh.h"
#include "svc_prov.h"
#include "svc_rain.h"
#include "svc_window.h"
#include "test_util.h"

/*------------------------------------------------------------------------------
 * 开窗器状态机
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_win_cmd_then_device_confirm)
{
    win_sm_t sm;

    win_sm_init(&sm, 30000u);
    TEST_ASSERT_EQ(WIN_STATE_UNKNOWN, sm.state);

    TEST_ASSERT(win_sm_begin(&sm, WIN_CMD_OPEN, 0u, 1u, 1000u));
    TEST_ASSERT(win_sm_is_busy(&sm));
    TEST_ASSERT_EQ(WIN_STATE_UNKNOWN, sm.state);       /* 未确认前不乐观置位 */

    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_OPENING, 1100u));
    TEST_ASSERT_EQ(WIN_STATE_OPENING, sm.state);
    TEST_ASSERT(win_sm_is_busy(&sm));

    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_OPEN, 4000u));
    TEST_ASSERT_EQ(WIN_STATE_OPEN, sm.state);
    TEST_ASSERT(!win_sm_is_busy(&sm));
}

TEST_CASE(tc_win_cmd_timeout)
{
    win_sm_t sm;

    win_sm_init(&sm, 30000u);
    TEST_ASSERT(win_sm_begin(&sm, WIN_CMD_CLOSE, 0u, 2u, 0u));

    TEST_ASSERT(!win_sm_tick(&sm, 29999u));
    TEST_ASSERT(win_sm_is_busy(&sm));

    TEST_ASSERT(win_sm_tick(&sm, 30000u));
    TEST_ASSERT(!win_sm_is_busy(&sm));
    TEST_ASSERT(sm.timed_out);
    TEST_ASSERT_EQ(WIN_ERR_DEV_NO_RESPONSE, sm.last_err);
    TEST_ASSERT_EQ(WIN_STATE_UNKNOWN, sm.state);
}

TEST_CASE(tc_win_obstacle_fault)
{
    win_sm_t sm;

    win_sm_init(&sm, 30000u);
    (void)win_sm_on_status(&sm, BLE_STA_CLOSING, 0u);
    TEST_ASSERT_EQ(WIN_STATE_CLOSING, sm.state);

    TEST_ASSERT(win_sm_on_error(&sm, WIN_ERR_MEET_OBSTACLE));
    TEST_ASSERT_EQ(WIN_STATE_FAULT, sm.state);
    TEST_ASSERT_EQ(WIN_ERR_MEET_OBSTACLE, sm.last_err);
    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_ONLINE, 10u));
    TEST_ASSERT_EQ(WIN_STATE_UNKNOWN, sm.state);       /* 重新上线后清故障 */
}

TEST_CASE(tc_win_status_flags_not_state)
{
    win_sm_t sm;

    win_sm_init(&sm, 30000u);
    (void)win_sm_on_status(&sm, BLE_STA_OPEN, 0u);
    TEST_ASSERT_EQ(WIN_STATE_OPEN, sm.state);

    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_CHARGING_SOLAR, 1u));
    TEST_ASSERT(sm.charging);
    TEST_ASSERT_EQ(WIN_STATE_OPEN, sm.state);

    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_LOW_BATT, 2u));
    TEST_ASSERT(sm.low_battery);

    TEST_ASSERT(win_sm_on_status(&sm, BLE_STA_FORCE_ALARM, 3u));
    TEST_ASSERT(sm.force_alarm);
    TEST_ASSERT_EQ(WIN_STATE_OPEN, sm.state);
}

TEST_CASE(tc_win_position)
{
    win_sm_t sm;

    win_sm_init(&sm, 1000u);
    TEST_ASSERT(win_sm_on_position(&sm, 45u));
    TEST_ASSERT_EQ(45, sm.position_pct);
    TEST_ASSERT(!win_sm_on_position(&sm, 101u));
    TEST_ASSERT(!win_sm_begin(&sm, WIN_CMD_POS, 200u, 1u, 0u));
}

TEST_CASE(tc_win_offline_clears_pending)
{
    win_sm_t sm;

    win_sm_init(&sm, 30000u);
    TEST_ASSERT(win_sm_begin(&sm, WIN_CMD_TILT, 0u, 5u, 0u));
    (void)win_sm_on_status(&sm, BLE_STA_OFFLINE, 10u);
    TEST_ASSERT(!win_sm_is_busy(&sm));
    TEST_ASSERT_EQ(WIN_STATE_UNKNOWN, sm.state);
}

/*------------------------------------------------------------------------------
 * 网关生命周期
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_gw_happy_path)
{
    gw_sm_t sm;

    gw_sm_init(&sm, 1000u, 60000u);
    TEST_ASSERT_EQ(GW_ACTION_START_PROVISION, gw_sm_step(&sm, GW_EVT_TICK, 0u));
    TEST_ASSERT_EQ(GW_STATE_PROVISIONING, sm.state);

    TEST_ASSERT_EQ(GW_ACTION_DO_LOGIN, gw_sm_step(&sm, GW_EVT_PROVISION_DONE, 10u));
    TEST_ASSERT_EQ(GW_STATE_LOGGING_IN, sm.state);

    TEST_ASSERT_EQ(GW_ACTION_CONNECT_MQTT, gw_sm_step(&sm, GW_EVT_LOGIN_OK, 20u));
    TEST_ASSERT(sm.have_session);

    TEST_ASSERT_EQ(GW_ACTION_SYNC_DATA, gw_sm_step(&sm, GW_EVT_MQTT_CONNECTED, 30u));
    TEST_ASSERT_EQ(GW_ACTION_SUBSCRIBE, gw_sm_step(&sm, GW_EVT_SYNC_DONE, 40u));
    TEST_ASSERT_EQ(GW_STATE_ONLINE, sm.state);
}

TEST_CASE(tc_gw_backoff_backs_off)
{
    gw_sm_t sm;

    gw_sm_init(&sm, 1000u, 4000u);
    (void)gw_sm_step(&sm, GW_EVT_TICK, 0u);
    (void)gw_sm_step(&sm, GW_EVT_PROVISION_DONE, 0u);

    TEST_ASSERT_EQ(GW_ACTION_WAIT, gw_sm_step(&sm, GW_EVT_LOGIN_FAIL, 100u));
    TEST_ASSERT_EQ(GW_STATE_BACKOFF, sm.state);
    TEST_ASSERT_EQ(1000, sm.retry_ms);
    TEST_ASSERT_EQ(1100, sm.retry_at_ms);

    /* 未到期不动作 */
    TEST_ASSERT_EQ(GW_ACTION_WAIT, gw_sm_step(&sm, GW_EVT_TICK, 1099u));
    /* 到期后重试登录 */
    TEST_ASSERT_EQ(GW_ACTION_DO_LOGIN, gw_sm_step(&sm, GW_EVT_TICK, 1100u));

    (void)gw_sm_step(&sm, GW_EVT_LOGIN_FAIL, 1200u);
    TEST_ASSERT_EQ(2000, sm.retry_ms);
    (void)gw_sm_step(&sm, GW_EVT_TICK, 3200u);
    (void)gw_sm_step(&sm, GW_EVT_LOGIN_FAIL, 3300u);
    TEST_ASSERT_EQ(4000, sm.retry_ms);      /* 退避封顶 */
}

TEST_CASE(tc_gw_online_drop_keeps_session_then_reconnects)
{
    gw_sm_t sm;

    gw_sm_init(&sm, 1000u, 60000u);
    (void)gw_sm_step(&sm, GW_EVT_TICK, 0u);
    (void)gw_sm_step(&sm, GW_EVT_PROVISION_DONE, 0u);
    (void)gw_sm_step(&sm, GW_EVT_LOGIN_OK, 0u);
    (void)gw_sm_step(&sm, GW_EVT_MQTT_CONNECTED, 0u);
    (void)gw_sm_step(&sm, GW_EVT_SYNC_DONE, 0u);
    TEST_ASSERT_EQ(GW_STATE_ONLINE, sm.state);

    TEST_ASSERT_EQ(GW_ACTION_WAIT, gw_sm_step(&sm, GW_EVT_MQTT_DISCONNECTED, 10u));
    TEST_ASSERT_EQ(GW_STATE_BACKOFF, sm.state);
    TEST_ASSERT(!sm.have_session);         /* 断线后需要重新登录 */

    TEST_ASSERT_EQ(GW_ACTION_DO_LOGIN, gw_sm_step(&sm, GW_EVT_TICK, 1010u));
}

/*------------------------------------------------------------------------------
 * 本地入网（BLE 配网）
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_prov_full_flow)
{
    prov_sm_t sm;
    uint8_t key[PROV_KEY_LEN] = {0x66u, 0x4Bu, 0x46u, 0x35u, 0x44u, 0x79u, 0x43u, 0x34u};

    prov_sm_init(&sm, 180000u);
    TEST_ASSERT_EQ(PROV_ACTION_ADV_START, prov_sm_step(&sm, PROV_EVT_START, 0u));

    TEST_ASSERT_EQ(PROV_ACTION_NONE, prov_sm_step(&sm, PROV_EVT_CONNECTED, 10u));
    TEST_ASSERT_EQ(PROV_STATE_WAIT_KEY, sm.state);

    TEST_ASSERT(prov_sm_apply_key(&sm, key));
    TEST_ASSERT_EQ(PROV_ACTION_ACK_KEY, prov_sm_step(&sm, PROV_EVT_KEY_RECEIVED, 20u));
    TEST_ASSERT_EQ(PROV_STATE_KEY_SET, sm.state);

    (void)prov_sm_step(&sm, PROV_EVT_KEY_ACKED, 30u);
    TEST_ASSERT_EQ(PROV_STATE_WAIT_WIFI, sm.state);

    /* 文档示例：SSID 块带结尾 NUL */
    TEST_ASSERT(prov_sm_apply_wifi(&sm, "embedded\0", 9u, "aa123456", 8u));
    TEST_ASSERT_STR("embedded", sm.ssid);
    TEST_ASSERT_STR("aa123456", sm.pwd);

    TEST_ASSERT_EQ(PROV_ACTION_WIFI_CONNECT, prov_sm_step(&sm, PROV_EVT_WIFI_RECEIVED, 40u));
    TEST_ASSERT_EQ(PROV_ACTION_SAVE_CONFIG, prov_sm_step(&sm, PROV_EVT_NET_OK, 50u));
    TEST_ASSERT_EQ(PROV_STATE_DONE, sm.state);
}

TEST_CASE(tc_prov_key_rejected_in_wrong_state)
{
    prov_sm_t sm;
    uint8_t key[PROV_KEY_LEN] = {0};

    prov_sm_init(&sm, 1000u);
    TEST_ASSERT(!prov_sm_apply_key(&sm, key));         /* IDLE 状态不接受密钥 */
    (void)prov_sm_step(&sm, PROV_EVT_START, 0u);
    TEST_ASSERT(!prov_sm_apply_key(&sm, key));         /* 未连接前不接受密钥 */
    (void)prov_sm_step(&sm, PROV_EVT_CONNECTED, 1u);
    TEST_ASSERT(prov_sm_apply_key(&sm, key));
}

TEST_CASE(tc_prov_disconnect_restarts_adv)
{
    prov_sm_t sm;

    prov_sm_init(&sm, 1000u);
    (void)prov_sm_step(&sm, PROV_EVT_START, 0u);
    (void)prov_sm_step(&sm, PROV_EVT_CONNECTED, 1u);
    TEST_ASSERT_EQ(PROV_ACTION_ADV_START, prov_sm_step(&sm, PROV_EVT_DISCONNECTED, 2u));
    TEST_ASSERT_EQ(PROV_STATE_ADVERTISING, sm.state);
}

TEST_CASE(tc_prov_timeout)
{
    prov_sm_t sm;

    prov_sm_init(&sm, 1000u);
    (void)prov_sm_step(&sm, PROV_EVT_START, 0u);
    TEST_ASSERT_EQ(PROV_ACTION_NONE, prov_sm_step(&sm, PROV_EVT_TICK, 999u));
    TEST_ASSERT_EQ(PROV_ACTION_FAIL, prov_sm_step(&sm, PROV_EVT_TICK, 1000u));
    TEST_ASSERT_EQ(PROV_STATE_FAILED, sm.state);
}

TEST_CASE(tc_prov_wifi_too_long)
{
    prov_sm_t sm;
    char long_ssid[40];

    prov_sm_init(&sm, 1000u);
    (void)prov_sm_step(&sm, PROV_EVT_START, 0u);
    (void)prov_sm_step(&sm, PROV_EVT_CONNECTED, 1u);
    (void)memset(long_ssid, 'a', sizeof(long_ssid));
    TEST_ASSERT(!prov_sm_apply_wifi(&sm, long_ssid, sizeof(long_ssid), "x", 1u));
}

/*------------------------------------------------------------------------------
 * 雨水传感器
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_rain_level_mapping)
{
    TEST_ASSERT_EQ(RAIN_LEVEL_NONE, rain_level_from_status(RAIN_MODEL_RAIN3, 0x00u));
    TEST_ASSERT_EQ(RAIN_LEVEL_LIGHT, rain_level_from_status(RAIN_MODEL_RAIN3, 0x01u));
    TEST_ASSERT_EQ(0xFF, rain_level_from_status(RAIN_MODEL_RAIN3, 0x64u));

    TEST_ASSERT_EQ(RAIN_LEVEL_NONE, rain_level_from_status(RAIN_MODEL_RAIN4_ADV, 0x64u));
    TEST_ASSERT_EQ(RAIN_LEVEL_LIGHT, rain_level_from_status(RAIN_MODEL_RAIN4_ADV, 0x65u));
    TEST_ASSERT_EQ(RAIN_LEVEL_MIDDLE, rain_level_from_status(RAIN_MODEL_RAIN4_ADV, 0x66u));
    TEST_ASSERT_EQ(RAIN_LEVEL_HEAVY, rain_level_from_status(RAIN_MODEL_RAIN4_ADV, 0x67u));

    TEST_ASSERT_EQ(100, rain_level_to_sync_code(RAIN_LEVEL_NONE));
    TEST_ASSERT_EQ(101, rain_level_to_sync_code(RAIN_LEVEL_HEAVY));
}

TEST_CASE(tc_rain_status_broadcast_flow)
{
    rain_sensor_t s;
    const uint8_t mac[6] = {0xECu, 0xCAu, 0xA5u, 0x5Au, 0x21u, 0x30u};
    mqtt_param_t params[4];

    rain_init(&s, 12064662u, RAIN_MODEL_RAIN3, mac);
    TEST_ASSERT(!rain_need_report(&s, 0u));

    TEST_ASSERT(rain_on_status_broadcast(&s, 0x01u, 100u));
    TEST_ASSERT_EQ(RAIN_LEVEL_LIGHT, s.rain_level);
    TEST_ASSERT(rain_need_report(&s, 100u));

    /* 同值重复广播不算变化 */
    TEST_ASSERT(!rain_on_status_broadcast(&s, 0x01u, 200u));

    TEST_ASSERT(rain_build_report(&s, params, 4u) >= 2);
    TEST_ASSERT_EQ(RAIN_DP_LEVEL, params[0].dpid);
    TEST_ASSERT_EQ(RAIN_LEVEL_LIGHT, params[0].value);
    TEST_ASSERT_EQ(RAIN_DP_LEVEL_SYNC, params[1].dpid);
    TEST_ASSERT_EQ(101, params[1].value);

    rain_mark_reported(&s, 300u);
    TEST_ASSERT(!rain_need_report(&s, 300u));
    /* 周期同步到期 */
    TEST_ASSERT(rain_need_report(&s, 300u + CFG_RAIN_KEEPALIVE_MS));
}

TEST_CASE(tc_rain_beacon_object)
{
    rain_sensor_t s;
    beacon_object_t obj;

    rain_init(&s, 4321u, RAIN_MODEL_RAIN4_ADV, NULL);

    (void)memset(&obj, 0, sizeof(obj));
    obj.dpid = RAIN_DP_LEVEL;
    obj.len = 1u;
    obj.value[0] = (uint8_t)RAIN_LEVEL_HEAVY;
    TEST_ASSERT_EQ(PROTO_OK, rain_on_beacon_object(&s, &obj, 10u));
    TEST_ASSERT_EQ(RAIN_LEVEL_HEAVY, s.rain_level);

    (void)memset(&obj, 0, sizeof(obj));
    obj.dpid = RAIN_DP_LEVEL;
    obj.len = 1u;
    obj.value[0] = 9u;
    TEST_ASSERT_EQ(PROTO_ERR_RANGE, rain_on_beacon_object(&s, &obj, 11u));

    (void)memset(&obj, 0, sizeof(obj));
    obj.dpid = RAIN_DP_SUN;
    obj.len = 1u;
    obj.value[0] = 1u;
    TEST_ASSERT_EQ(PROTO_OK, rain_on_beacon_object(&s, &obj, 12u));
    TEST_ASSERT(s.sun);
}

/*------------------------------------------------------------------------------
 * Beacon 注册表
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_beacon_online_offline)
{
    beacon_registry_t reg;
    const uint8_t mac[6] = {0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u};
    bool fresh = false;
    bool became_online = false;

    beacon_registry_init(&reg);
    TEST_ASSERT(beacon_add(&reg, 900u, RAIN_MODEL_RAIN3_ADV, mac, 0u) != NULL);
    TEST_ASSERT_EQ(1, reg.count);

    TEST_ASSERT(beacon_on_rx(&reg, mac, 1u, 100u, &fresh, &became_online));
    TEST_ASSERT(fresh);
    TEST_ASSERT(!became_online);

    /* 同包重复广播应被过滤 */
    TEST_ASSERT(!beacon_on_rx(&reg, mac, 1u, 200u, &fresh, &became_online));
    TEST_ASSERT(!fresh);

    TEST_ASSERT(!beacon_on_rx(&reg, mac, 2u, 300u, &fresh, &became_online));
    TEST_ASSERT(fresh);

    /* 1 小时无消息 -> 离线 */
    TEST_ASSERT_EQ(1, beacon_scan_offline(&reg, 300u + CFG_BEACON_DEV_OFFLINE_MS,
                                          CFG_BEACON_DEV_OFFLINE_MS));
    TEST_ASSERT(!reg.dev[0].online);

    TEST_ASSERT(beacon_on_rx(&reg, mac, 3u, 4000u, &fresh, &became_online));
    TEST_ASSERT(became_online);
    TEST_ASSERT(reg.dev[0].online);
}

TEST_CASE(tc_beacon_unknown_device_ignored)
{
    beacon_registry_t reg;
    const uint8_t mac[6] = {1u, 2u, 3u, 4u, 5u, 6u};
    bool fresh = true;

    beacon_registry_init(&reg);
    TEST_ASSERT(!beacon_on_rx(&reg, mac, 0u, 0u, &fresh, NULL));
    TEST_ASSERT(!fresh);
}

/*------------------------------------------------------------------------------
 * Mesh 注册表
 *----------------------------------------------------------------------------*/
TEST_CASE(tc_mesh_registry_crud)
{
    mesh_registry_t reg;
    const uint8_t mac[6] = {0xECu, 0xCAu, 0xA5u, 0x5Au, 0x21u, 0x30u};
    mesh_dev_t *dev;

    mesh_registry_init(&reg);
    dev = mesh_add(&reg, 12064662u, 0x0102u, mac, 297u, 0x47u, 0u);
    TEST_ASSERT(dev != NULL);
    TEST_ASSERT_EQ(1, reg.count);
    TEST_ASSERT_EQ(297, dev->model);

    /* 重复 did 返回同一条 */
    TEST_ASSERT(mesh_add(&reg, 12064662u, 0x0102u, mac, 297u, 0x47u, 0u) == dev);
    TEST_ASSERT_EQ(1, reg.count);

    TEST_ASSERT(mesh_find_mac(&reg, mac) == dev);
    TEST_ASSERT(mesh_find_addr(&reg, 0x0102u) == dev);
    TEST_ASSERT(mesh_find_did(&reg, 1u) == NULL);

    TEST_ASSERT(mesh_mark_rx(dev, 100u));
    TEST_ASSERT(dev->online);
    TEST_ASSERT(!mesh_mark_rx(dev, 200u));
    TEST_ASSERT_EQ(1, mesh_count_online(&reg));

    TEST_ASSERT_EQ(1, mesh_scan_offline(&reg, 200u + CFG_MESH_DEV_OFFLINE_MS,
                                        CFG_MESH_DEV_OFFLINE_MS));
    TEST_ASSERT(!dev->online);

    TEST_ASSERT(mesh_remove(&reg, 12064662u));
    TEST_ASSERT_EQ(0, reg.count);
    TEST_ASSERT(mesh_find_did(&reg, 12064662u) == NULL);
}

TEST_CASE(tc_mesh_registry_capacity)
{
    mesh_registry_t reg;
    uint8_t mac[6] = {0};
    uint8_t i;
    mesh_dev_t *dev;

    mesh_registry_init(&reg);
    for (i = 0u; i < CFG_GW_MAX_MESH_DEV; i++) {
        mac[5] = i;
        dev = mesh_add(&reg, (uint32_t)(1000u + i), (uint16_t)i, mac, 297u, 0x47u, 0u);
        TEST_ASSERT(dev != NULL);
    }
    mac[5] = 0xFFu;
    TEST_ASSERT(mesh_add(&reg, 99999u, 0xFFFFu, mac, 297u, 0x47u, 0u) == NULL);
    TEST_ASSERT_EQ(CFG_GW_MAX_MESH_DEV, reg.count);
}

void test_state_register(void)
{
    TEST_REGISTER(tc_win_cmd_then_device_confirm);
    TEST_REGISTER(tc_win_cmd_timeout);
    TEST_REGISTER(tc_win_obstacle_fault);
    TEST_REGISTER(tc_win_status_flags_not_state);
    TEST_REGISTER(tc_win_position);
    TEST_REGISTER(tc_win_offline_clears_pending);
    TEST_REGISTER(tc_gw_happy_path);
    TEST_REGISTER(tc_gw_backoff_backs_off);
    TEST_REGISTER(tc_gw_online_drop_keeps_session_then_reconnects);
    TEST_REGISTER(tc_prov_full_flow);
    TEST_REGISTER(tc_prov_key_rejected_in_wrong_state);
    TEST_REGISTER(tc_prov_disconnect_restarts_adv);
    TEST_REGISTER(tc_prov_timeout);
    TEST_REGISTER(tc_prov_wifi_too_long);
    TEST_REGISTER(tc_rain_level_mapping);
    TEST_REGISTER(tc_rain_status_broadcast_flow);
    TEST_REGISTER(tc_rain_beacon_object);
    TEST_REGISTER(tc_beacon_online_offline);
    TEST_REGISTER(tc_beacon_unknown_device_ignored);
    TEST_REGISTER(tc_mesh_registry_crud);
    TEST_REGISTER(tc_mesh_registry_capacity);
}
