/**
 * @file    app_gateway.c
 * @brief   应用装配层：把 service 状态机与 driver 传输接起来，并提供周期任务。
 * @note    本层只做"编排"，不含协议细节；所有协议逻辑在 proto/service。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "app_gateway.h"

#include <stdio.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "ble_ad.h"
#include "ble_adv.h"
#include "ble_frame.h"
#include "ble_tea.h"
#include "board_config.h"
#include "bsp_gpio.h"
#include "bsp_log.h"
#include "bsp_net.h"
#include "bsp_platform.h"
#include "bsp_storage.h"
#include "dp_map_config.h"
#include "dpid.h"
#include "drv_ble_link.h"
#include "drv_http.h"
#include "drv_mesh.h"
#include "drv_mqtt.h"
#include "mesh_proto.h"
#include "mqtt_proto.h"
#include "svc_beacon.h"
#include "svc_dp.h"
#include "svc_gateway.h"
#include "svc_mesh.h"
#include "svc_prov.h"
#include "svc_rain.h"
#include "svc_window.h"

#define TAG                     "app_gw"
#define APP_TICK_MS             100u
#define MQTT_ID_BASE            1000u
#define TID_MASK                0xFFu

typedef struct {
    gw_sm_t          gw;
    prov_sm_t        prov;
    mesh_registry_t  mesh;
    beacon_registry_t beacon;
    rain_sensor_t    rain[CFG_GW_MAX_BEACON_DEV];
    auth_session_t   session;
    uint8_t          tid;
    uint32_t         msg_id;
    uint16_t         conn_handle;
    bool             ble_connected;
} app_ctx_t;

static app_ctx_t s_ctx;
static char s_payload[CFG_MQTT_PAYLOAD_MAX];

/*------------------------------------------------------------------------------
 * 上行：DP 变化 -> MQTT
 *----------------------------------------------------------------------------*/
static void app_report_dp(const mqtt_param_t *params, uint16_t n)
{
    int len;

    if (n == 0u) {
        return;
    }
    s_ctx.msg_id++;
    len = mqtt_build_attr_changed(s_payload, sizeof(s_payload), s_ctx.msg_id, s_ctx.session.did,
                                  params, n);
    if (len < 0) {
        BSP_LOGE(TAG, "build attr_changed failed: %d", len);
        return;
    }
    if (drv_mqtt_publish(MQTT_TOPIC_REPORT, MQTT_ROLE_PLAIN, s_payload, (size_t)len) < 0) {
        BSP_LOGW(TAG, "report publish failed");
    }
}

/*------------------------------------------------------------------------------
 * 下行：control / config / query
 *----------------------------------------------------------------------------*/
static void app_handle_attr_set(const mqtt_msg_t *msg)
{
    mqtt_param_t echo[MQTT_MAX_PARAMS];
    int32_t codes[MQTT_MAX_PARAMS];
    const char *descs[MQTT_MAX_PARAMS];
    uint16_t i;
    int len;

    if (msg->n_params > MQTT_MAX_PARAMS) {
        return;
    }
    for (i = 0u; i < msg->n_params; i++) {
        mesh_dev_t *dev = mesh_find_did(&s_ctx.mesh, msg->params[i].did);
        mesh_attr_msg_t attr;

        echo[i] = msg->params[i];
        codes[i] = 0;
        descs[i] = "Success";

        if (dev == NULL) {
            codes[i] = -1;
            descs[i] = "device not found";
            continue;
        }
        if (svc_dp_to_downlink(&msg->params[i], s_ctx.tid++, &attr) != PROTO_OK) {
            codes[i] = -2;
            descs[i] = "unsupported dp";
            continue;
        }
        /* Mesh 子设备走 Mesh 传输（opcode 0xD1），不走 BLE GATT 帧 */
        if (drv_mesh_send_attr(dev->addr, &attr, true) != PROTO_OK) {
            codes[i] = -3;
            descs[i] = "mesh transport not ready";
        }
    }

    len = mqtt_build_attr_set_result(s_payload, sizeof(s_payload), msg->id, s_ctx.session.did,
                                     echo, codes, descs, msg->n_params);
    if (len > 0) {
        (void)drv_mqtt_publish(MQTT_TOPIC_CONTROL, MQTT_ROLE_ACK, s_payload, (size_t)len);
    }
}

static void app_handle_query(const mqtt_msg_t *msg)
{
    mqtt_param_t out[MQTT_MAX_PARAMS];
    uint16_t n = 0u;
    uint16_t i;
    int len;

    for (i = 0u; (i < msg->n_params) && (n < MQTT_MAX_PARAMS); i++) {
        mesh_dev_t *dev = mesh_find_did(&s_ctx.mesh, msg->params[i].did);

        if (dev == NULL) {
            continue;
        }
        (void)memset(&out[n], 0, sizeof(out[n]));
        out[n].did = dev->did;
        out[n].dpid = msg->params[i].dpid;
        out[n].value = (int32_t)dev->win.position_pct;
        n++;
    }
    len = mqtt_build_query_result(s_payload, sizeof(s_payload), msg->id, out, n);
    if (len > 0) {
        (void)drv_mqtt_publish(MQTT_TOPIC_QUERY, MQTT_ROLE_ACK, s_payload, (size_t)len);
    }
}

static void app_on_mqtt_data(const char *topic, const uint8_t *data, size_t len)
{
    mqtt_topic_t t;
    mqtt_msg_t msg;

    if ((topic == NULL) || (data == NULL) || (len == 0u) || (len > CFG_MQTT_PAYLOAD_MAX)) {
        return;
    }
    if (mqtt_topic_parse(topic, &t) != PROTO_OK) {
        BSP_LOGW(TAG, "bad topic: %s", topic);
        return;
    }
    if (mqtt_msg_parse((const char *)data, len, &msg) != PROTO_OK) {
        BSP_LOGW(TAG, "bad payload on %s", topic);
        return;
    }

    switch (msg.method) {
        case MQTT_METHOD_ATTR_SET:
            app_handle_attr_set(&msg);
            break;
        case MQTT_METHOD_ATTR_CTRL:
            /* 无回复的控制：按 attr_set 下发但不回 ack */
            app_handle_attr_set(&msg);
            break;
        case MQTT_METHOD_GET_PROPERTIES:
            app_handle_query(&msg);
            break;
        default:
            BSP_LOGD(TAG, "unhandled method %d on %s", (int)msg.method, topic);
            break;
    }
}

/*------------------------------------------------------------------------------
 * BLE：广播与帧
 *----------------------------------------------------------------------------*/
static void app_handle_beacon_adv(const uint8_t *mfg, size_t len, uint32_t now_ms)
{
    ble_beacon_adv_t adv;
    beacon_object_t obj;
    bool fresh = false;
    bool became_online = false;
    uint8_t i;
    int rc;

    if (ble_beacon_adv_parse(mfg, len, &adv) != PROTO_OK) {
        return;
    }
    if (!adv.has_mac) {
        /* 无 MAC 无法关联设备，按协议要求用 MAC 过滤 */
        return;
    }
    (void)beacon_on_rx(&s_ctx.beacon, adv.mac, adv.frame_counter, now_ms, &fresh,
                       &became_online);
    if (!fresh || (!adv.has_object)) {
        return;
    }
    rc = ble_beacon_object_parse(adv.object, adv.object_len, &obj);
    if (rc != PROTO_OK) {
        BSP_LOGD(TAG, "beacon object err %d", rc);
        return;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        rain_sensor_t *r = &s_ctx.rain[i];

        if ((r->did == 0u) || (memcmp(r->mac, adv.mac, sizeof(r->mac)) != 0)) {
            continue;
        }
        if (rain_on_beacon_object(r, &obj, now_ms) == PROTO_OK) {
            mqtt_param_t params[MQTT_MAX_PARAMS];
            int n = rain_build_report(r, params, MQTT_MAX_PARAMS);

            if (n > 0) {
                app_report_dp(params, (uint16_t)n);
                rain_mark_reported(r, now_ms);
            }
        }
        break;
    }
}

static void app_handle_evecca_adv(const uint8_t *mfg, size_t len, uint32_t now_ms)
{
    ble_evecca_adv_t adv;
    uint8_t i;

    if (ble_evecca_adv_parse(mfg, len, &adv) != PROTO_OK) {
        return;
    }
    if (adv.state != BLE_ADV_STATE_STATUS) {
        return;
    }
    for (i = 0u; i < CFG_GW_MAX_BEACON_DEV; i++) {
        rain_sensor_t *r = &s_ctx.rain[i];

        if ((r->did == 0u) || (memcmp(r->mac, adv.mac, sizeof(r->mac)) != 0)) {
            continue;
        }
        if (rain_on_status_broadcast(r, adv.status, now_ms)) {
            mqtt_param_t params[MQTT_MAX_PARAMS];
            int n = rain_build_report(r, params, MQTT_MAX_PARAMS);

            if (n > 0) {
                app_report_dp(params, (uint16_t)n);
                rain_mark_reported(r, now_ms);
            }
        }
        break;
    }
}

/**
 * @brief 入网首包：8 字节明文动态密钥。
 * @note  该包不含报文头，必须按原始字节处理；确认帧用新密钥加密后再发。
 */
static void app_handle_prov_key(const uint8_t *raw, size_t len, uint32_t now_ms)
{
    ble_frame_t ack;
    uint8_t data[3] = {BLE_BLK_STA_ERR, 0x00u, 0x00u};

    if ((raw == NULL) || (len != PROV_KEY_LEN)) {
        BSP_LOGW(TAG, "bad dynamic key len %u", (unsigned)len);
        return;
    }
    if (s_ctx.prov.state != PROV_STATE_WAIT_KEY) {
        return;
    }
    if (!prov_sm_apply_key(&s_ctx.prov, raw)) {
        return;
    }
    drv_ble_link_set_key(&s_ctx.prov.tea);
    if (prov_sm_step(&s_ctx.prov, PROV_EVT_KEY_RECEIVED, now_ms) != PROV_ACTION_ACK_KEY) {
        return;
    }
    ble_frame_init(&ack, BLE_HDR_RET, 0x00u, s_ctx.session.did, BLE_ID_APP, BLE_DEV_GATEWAY,
                   BLE_CMD_MES_KEY);
    ack.data = data;
    ack.data_len = sizeof(data);
    if (drv_ble_link_send(s_ctx.conn_handle, &ack) < 0) {
        BSP_LOGW(TAG, "send key ack failed");
    }
    (void)prov_sm_step(&s_ctx.prov, PROV_EVT_KEY_ACKED, now_ms);
}

static void app_handle_prov_frame(const ble_frame_t *frame, uint32_t now_ms)
{
    ble_block_t blk;

    if (frame->cmd != BLE_CMD_MODIFY_CFG) {
        return;
    }
    if (ble_block_find(frame->data, frame->data_len, BLE_BLK_CFG_SSID, &blk)) {
        ble_block_t pwd;
        const char *pwd_str = "";
        size_t pwd_len = 0u;

        if (ble_block_find(frame->data, frame->data_len, BLE_BLK_CFG_WIFIPWD, &pwd)) {
            pwd_str = (const char *)pwd.data;
            pwd_len = pwd.len;
        }
        if (!prov_sm_apply_wifi(&s_ctx.prov, (const char *)blk.data, blk.len, pwd_str, pwd_len)) {
            BSP_LOGW(TAG, "wifi params rejected");
            return;
        }
        if (prov_sm_step(&s_ctx.prov, PROV_EVT_WIFI_RECEIVED, now_ms) == PROV_ACTION_WIFI_CONNECT) {
            BSP_LOGI(TAG, "connecting wifi %s", s_ctx.prov.ssid);
            /* 真机阶段：调用 bsp_net_wifi_connect()，结果通过 BSP_NET_EVT_STA_* 回来 */
        }
    }
}

static void app_handle_mesh_frame(const ble_frame_t *frame, uint32_t now_ms)
{
    ble_block_t blk;
    mesh_dev_t *dev;
    uint16_t off = 0u;
    mqtt_param_t params[MQTT_MAX_PARAMS];
    uint16_t n = 0u;

    dev = mesh_find_did(&s_ctx.mesh, frame->src_id);
    if (dev == NULL) {
        return;
    }
    (void)mesh_mark_rx(dev, now_ms);

    while (((ble_block_next(frame->data, frame->data_len, &off, &blk)) > 0) &&
           (n < MQTT_MAX_PARAMS)) {
        int32_t value = 0;

        switch (blk.type) {
            case BLE_BLK_STA_NOWSTA:
                (void)win_sm_on_status(&dev->win, blk.data[0], now_ms);
                continue;
            case BLE_BLK_STA_WIDTH:
                /* 行程：按百分比上报时高字节为百分比 */
                if (blk.len >= 4u) {
                    (void)win_sm_on_position(&dev->win, blk.data[0]);
                }
                continue;
            case BLE_BLK_STA_ERR:
                if (blk.len >= 2u) {
                    (void)win_sm_on_error(&dev->win, proto_get_u16_le(blk.data));
                }
                continue;
            case BLE_BLK_STA_VALUE:
            case BLE_BLK_STA_BATTERY: {
                dp_meta_t meta;

                /* 电量统一映射到 DP 4011003（电池剩余电量百分比） */
                if (!dp_lookup_attr(0x1003u, &meta)) {
                    continue;
                }
                (void)dp_value_decode(blk.data, blk.len, DP_VAL_U8, &value);
                (void)memset(&params[n], 0, sizeof(params[n]));
                params[n].did = dev->did;
                params[n].dpid = meta.dpid;
                params[n].attr_type = meta.attr_type;
                params[n].value = value;
                params[n].key_style = MQTT_KEY_ATTR_TYPE;
                n++;
                continue;
            }
            default:
                continue;
        }
    }
    if (n > 0u) {
        app_report_dp(params, n);
    }
}

static void app_on_ble_evt(const drv_ble_link_evt_t_param *param)
{
    const uint8_t *mfg = NULL;
    size_t mfg_len = 0u;
    uint32_t now_ms = bsp_uptime_ms();

    if (param == NULL) {
        return;
    }
    switch (param->evt) {
        case DRV_BLE_LINK_EVT_ADV:
            if (!ble_ad_find(param->adv, param->adv_len, BLE_AD_TYPE_MFG_DATA, &mfg, &mfg_len)) {
                return;
            }
            /* 制造商数据前 2 字节为企业 ID，协议字段从第 3 字节开始 */
            if ((mfg_len <= 2u) || (proto_get_u16_le(mfg) != BLE_ADV_COMPANY_ID)) {
                return;
            }
            if (mfg[2] == BEACON_DEV_STA_BEACON) {
                app_handle_beacon_adv(&mfg[2], mfg_len - 2u, now_ms);
            } else {
                app_handle_evecca_adv(&mfg[2], mfg_len - 2u, now_ms);
            }
            break;
        case DRV_BLE_LINK_EVT_RAW:
            app_handle_prov_key(param->raw, param->raw_len, now_ms);
            break;
        case DRV_BLE_LINK_EVT_FRAME:
            if (param->frame == NULL) {
                return;
            }
            if (s_ctx.prov.state != PROV_STATE_DONE) {
                app_handle_prov_frame(param->frame, now_ms);
            } else {
                app_handle_mesh_frame(param->frame, now_ms);
            }
            break;
        case DRV_BLE_LINK_EVT_CONNECTED:
            s_ctx.conn_handle = param->conn_handle;
            s_ctx.ble_connected = true;
            (void)prov_sm_step(&s_ctx.prov, PROV_EVT_CONNECTED, now_ms);
            break;
        case DRV_BLE_LINK_EVT_DISCONNECTED:
            s_ctx.ble_connected = false;
            (void)prov_sm_step(&s_ctx.prov, PROV_EVT_DISCONNECTED, now_ms);
            break;
        default:
            break;
    }
}

static void app_on_net_evt(const bsp_net_evt_param_t *param)
{
    if (param == NULL) {
        return;
    }
    switch (param->evt) {
        case BSP_NET_EVT_STA_CONNECTED:
            (void)prov_sm_step(&s_ctx.prov, PROV_EVT_NET_OK, bsp_uptime_ms());
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_PROVISION_DONE, bsp_uptime_ms());
            break;
        case BSP_NET_EVT_STA_DISCONNECTED:
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_NET_LOST, bsp_uptime_ms());
            break;
        case BSP_NET_EVT_MQTT_CONNECTED:
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_MQTT_CONNECTED, bsp_uptime_ms());
            break;
        case BSP_NET_EVT_MQTT_DISCONNECTED:
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_MQTT_DISCONNECTED, bsp_uptime_ms());
            break;
        case BSP_NET_EVT_MQTT_DATA:
            app_on_mqtt_data(param->topic, param->payload, param->payload_len);
            break;
        default:
            break;
    }
}

/*------------------------------------------------------------------------------
 * 网关动作分发
 *----------------------------------------------------------------------------*/
static void app_do_login(void)
{
    int rc;

    rc = drv_http_login("placeholder-hid", CFG_SERVER_BRAND, CFG_DEVICE_MODEL_GATEWAY,
                        &s_ctx.session, 10000u);
    if (rc != PROTO_OK) {
        (void)gw_sm_step(&s_ctx.gw, GW_EVT_LOGIN_FAIL, bsp_uptime_ms());
        return;
    }
    (void)drv_mqtt_init("0", s_ctx.session.did);
    (void)gw_sm_step(&s_ctx.gw, GW_EVT_LOGIN_OK, bsp_uptime_ms());
}

static void app_do_mqtt_connect(void)
{
    char client_id[16];
    char host[AUTH_HOST_STR_MAX];
    char user[AUTH_USER_STR_MAX];
    char pwd[AUTH_PWD_STR_MAX];
    uint16_t port = 0u;
    int rc;

    rc = auth_fill_mqtt_cfg(&s_ctx.session, client_id, sizeof(client_id), host, sizeof(host),
                            &port, user, sizeof(user), pwd, sizeof(pwd));
    if (rc != PROTO_OK) {
        (void)gw_sm_step(&s_ctx.gw, GW_EVT_MQTT_DISCONNECTED, bsp_uptime_ms());
        return;
    }
    /* 主题第一层是 fid（数字串），不是服务器地址 */
    {
        char fid_str[16];
        int n = snprintf(fid_str, sizeof(fid_str), "%lu", (unsigned long)s_ctx.session.fid);

        if (n <= 0) {
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_MQTT_DISCONNECTED, bsp_uptime_ms());
            return;
        }
        if (drv_mqtt_init(fid_str, s_ctx.session.did) != PROTO_OK) {
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_MQTT_DISCONNECTED, bsp_uptime_ms());
            return;
        }
    }
    if (drv_mqtt_connect(host, port, client_id, user, pwd, CFG_MQTT_KEEPALIVE_S) != 0) {
        BSP_LOGW(TAG, "mqtt connect stub returned error");
    }
}

static void app_dispatch_action(gw_action_t action)
{
    uint32_t now_ms = bsp_uptime_ms();

    switch (action) {
        case GW_ACTION_START_PROVISION:
            (void)prov_sm_step(&s_ctx.prov, PROV_EVT_START, now_ms);
            (void)drv_ble_link_adv_start_joining(BLE_DEV_GATEWAY);
            break;
        case GW_ACTION_DO_LOGIN:
            app_do_login();
            break;
        case GW_ACTION_CONNECT_MQTT:
            app_do_mqtt_connect();
            break;
        case GW_ACTION_SYNC_DATA:
            /* 本阶段不下载 dp_cfg.json / 设备列表，直接视为同步完成 */
            (void)gw_sm_step(&s_ctx.gw, GW_EVT_SYNC_DONE, now_ms);
            break;
        case GW_ACTION_SUBSCRIBE:
            (void)drv_mqtt_subscribe_downlink();
            (void)drv_ble_link_adv_start_normal();
            break;
        case GW_ACTION_WAIT:
        case GW_ACTION_NONE:
        default:
            break;
    }
}

/*------------------------------------------------------------------------------
 * 任务
 *----------------------------------------------------------------------------*/
static void app_tick_task(void *arg)
{
    TickType_t last = xTaskGetTickCount();
    uint32_t now_ms;
    gw_action_t action;

    (void)arg;
    for (;;) {
        now_ms = bsp_uptime_ms();
        bsp_gpio_poll(now_ms);

        action = gw_sm_step(&s_ctx.gw, GW_EVT_TICK, now_ms);
        if ((action != GW_ACTION_NONE) && (action != GW_ACTION_WAIT)) {
            app_dispatch_action(action);
        }

        if ((prov_sm_step(&s_ctx.prov, PROV_EVT_TICK, now_ms) == PROV_ACTION_FAIL)) {
            BSP_LOGW(TAG, "provisioning timeout");
            (void)drv_ble_link_adv_stop();
        }

        if (mesh_scan_offline(&s_ctx.mesh, now_ms, CFG_MESH_DEV_OFFLINE_MS) > 0u) {
            BSP_LOGI(TAG, "mesh devices online: %u", (unsigned)mesh_count_online(&s_ctx.mesh));
        }
        (void)beacon_scan_offline(&s_ctx.beacon, now_ms, CFG_BEACON_DEV_OFFLINE_MS);

        vTaskDelayUntil(&last, pdMS_TO_TICKS(APP_TICK_MS));
    }
}

/*------------------------------------------------------------------------------
 * 入口
 *----------------------------------------------------------------------------*/
int app_gateway_init(void)
{
    (void)memset(&s_ctx, 0, sizeof(s_ctx));
    gw_sm_init(&s_ctx.gw, CFG_MQTT_RETRY_BASE_MS, CFG_MQTT_RETRY_MAX_MS);
    prov_sm_init(&s_ctx.prov, CFG_PROV_TIMEOUT_MS);
    mesh_registry_init(&s_ctx.mesh);
    beacon_registry_init(&s_ctx.beacon);
    s_ctx.tid = 1u;
    s_ctx.msg_id = MQTT_ID_BASE;

    if (bsp_platform_init() != 0) {
        return -1;
    }
    if (bsp_storage_init() != BSP_STORAGE_OK) {
        BSP_LOGW(TAG, "storage init failed, run with defaults");
    }
    if (bsp_gpio_init() != 0) {
        BSP_LOGW(TAG, "gpio init failed");
    }

    (void)dp_table_bind(dp_map_config_table());

    if (bsp_net_init(app_on_net_evt) != 0) {
        BSP_LOGW(TAG, "net init failed");
    }
    if (drv_ble_link_init(app_on_ble_evt, NULL) != 0) {
        BSP_LOGW(TAG, "ble init failed");
    }
    if (drv_http_init(CFG_SERVER_HOST_DEFAULT, CFG_SERVER_PORT_DEFAULT) != PROTO_OK) {
        BSP_LOGW(TAG, "http init failed");
    }

    BSP_LOGI(TAG, "gateway app init done, board=%s rev=%u", BOARD_ID_STR, (unsigned)BOARD_HW_REV);
    return 0;
}

int app_gateway_start(void)
{
    BaseType_t ok;

    ok = xTaskCreate(app_tick_task, CFG_TASK_APP_NAME, CFG_TASK_APP_STACK, NULL,
                     CFG_TASK_APP_PRIO, NULL);
    if (ok != pdPASS) {
        BSP_LOGE(TAG, "create app task failed");
        return -1;
    }
    return 0;
}
