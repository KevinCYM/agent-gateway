/**
 * @file    drv_ble_link.c
 * @brief   BLE 链路驱动实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "drv_ble_link.h"

#include <string.h>

#include "ble_ad.h"
#include "ble_adv.h"
#include "board_config.h"
#include "bsp_ble.h"
#include "bsp_log.h"

#define TAG                 "drv_ble"
#define ADV_SHORT_NAME_LEN  2u
#define ADV_NAME_MAX        9u      /**< "EVECCA" + NUL */
#define ADV_MFG_MAX         16u
#define ADV_BUF_MAX         40u

static drv_ble_link_cb_t s_cb = NULL;
static ble_tea_key_t s_key;
static bool s_encrypted = false;
static uint8_t s_rx_buf[BLE_FRAME_TOTAL_MAX];
static ble_frame_t s_frame;
static uint8_t s_mfg[ADV_MFG_MAX];
static uint8_t s_adv[ADV_BUF_MAX];

static void drv_ble_hex_nibble(uint8_t v, char out[2])
{
    static const char hex[] = "0123456789ABCDEF";

    out[0] = hex[(v >> 4) & 0x0Fu];
    out[1] = hex[v & 0x0Fu];
}

/** 组装 AD：短名 + 制造商数据 + 16 位 UUID 列表（0xECCA/0xECCB/0xECCC） */
static size_t drv_ble_build_adv(uint8_t *buf, size_t cap, const char short_name[2],
                                const uint8_t *mfg, size_t mfg_len)
{
    size_t off = 0u;
    size_t need;

    /* 短名：AD 长度 3 = type + 2 字符 */
    need = 1u + 1u + ADV_SHORT_NAME_LEN;
    if ((off + need) > cap) {
        return 0u;
    }
    buf[off++] = (uint8_t)(1u + ADV_SHORT_NAME_LEN);
    buf[off++] = BLE_AD_TYPE_SHORT_NAME;
    buf[off++] = (uint8_t)short_name[0];
    buf[off++] = (uint8_t)short_name[1];

    /* 制造商数据：type + (企业 ID 2 + payload) */
    if ((mfg != NULL) && (mfg_len > 0u)) {
        need = 1u + 1u + 2u + mfg_len;
        if ((off + need) > cap) {
            return 0u;
        }
        buf[off++] = (uint8_t)(1u + 2u + mfg_len);
        buf[off++] = BLE_AD_TYPE_MFG_DATA;
        proto_put_u16_le(&buf[off], BLE_ADV_COMPANY_ID);
        off += 2u;
        (void)memcpy(&buf[off], mfg, mfg_len);
        off += mfg_len;
    }

    /* 16 位 UUID：Profile 0xECCA + 服务 0xECCB/0xECCC */
    need = 1u + 1u + 6u;
    if ((off + need) > cap) {
        return 0u;
    }
    buf[off++] = (uint8_t)(1u + 6u);
    buf[off++] = BLE_AD_TYPE_UUID16_COMPLETE;
    proto_put_u16_le(&buf[off], BLE_UUID_PROFILE);
    proto_put_u16_le(&buf[off + 2u], BLE_UUID_SVC_LEGACY);
    proto_put_u16_le(&buf[off + 4u], BLE_UUID_SVC_NEW);
    off += 6u;

    return off;
}

static void drv_ble_on_evt(const bsp_ble_evt_param_t *param)
{
    drv_ble_link_evt_t_param evt;
    int n;

    if ((param == NULL) || (s_cb == NULL)) {
        return;
    }
    (void)memset(&evt, 0, sizeof(evt));
    (void)memcpy(evt.addr, param->addr, sizeof(evt.addr));
    evt.rssi_dbm = param->rssi_dbm;
    evt.conn_handle = param->conn_handle;

    switch (param->evt) {
        case BSP_BLE_EVT_ADV_REPORT:
            evt.evt = DRV_BLE_LINK_EVT_ADV;
            evt.adv = param->data;
            evt.adv_len = param->data_len;
            s_cb(&evt);
            break;
        case BSP_BLE_EVT_WRITE_RX: {
            size_t len = param->data_len;

            if ((param->data == NULL) || (len > sizeof(s_rx_buf))) {
                BSP_LOGW(TAG, "rx too long: %u", (unsigned)len);
                return;
            }
            (void)memcpy(s_rx_buf, param->data, len);
            if (s_encrypted) {
                if (ble_tea_decrypt(&s_key, s_rx_buf, len) < 0) {
                    BSP_LOGW(TAG, "decrypt failed, len=%u", (unsigned)len);
                    return;
                }
            }
            n = ble_frame_decode(s_rx_buf, len, &s_frame);
            if (n < 0) {
                /* 配网首包是 8 字节明文随机数，不含任何协议信息，按原始数据上抛 */
                evt.evt = DRV_BLE_LINK_EVT_RAW;
                evt.raw = s_rx_buf;
                evt.raw_len = len;
                s_cb(&evt);
                return;
            }
            evt.evt = DRV_BLE_LINK_EVT_FRAME;
            evt.frame = &s_frame;
            s_cb(&evt);
            break;
        }
        case BSP_BLE_EVT_CONNECTED:
            evt.evt = DRV_BLE_LINK_EVT_CONNECTED;
            s_cb(&evt);
            (void)bsp_ble_request_mtu(param->conn_handle, BLE_MTU_PREFERRED);
            break;
        case BSP_BLE_EVT_DISCONNECTED:
            evt.evt = DRV_BLE_LINK_EVT_DISCONNECTED;
            s_cb(&evt);
            break;
        default:
            break;
    }
}

int drv_ble_link_init(drv_ble_link_cb_t cb, const ble_tea_key_t *key)
{
    s_cb = cb;
    if (key != NULL) {
        s_key = *key;
        s_encrypted = true;
    } else {
        ble_tea_key_init(&s_key);
        s_encrypted = false;
    }
    return bsp_ble_init(drv_ble_on_evt);
}

void drv_ble_link_set_key(const ble_tea_key_t *key)
{
    if (key == NULL) {
        s_encrypted = false;
        return;
    }
    s_key = *key;
    s_encrypted = true;
}

int drv_ble_link_send(uint16_t conn_handle, ble_frame_t *frame)
{
    uint8_t buf[BLE_FRAME_TOTAL_MAX];
    int n;

    if (frame == NULL) {
        return PROTO_ERR_ARG;
    }
    n = ble_frame_encode(buf, sizeof(buf), frame);
    if (n < 0) {
        return n;
    }
    if (s_encrypted) {
        /* TEA 按 8 字节分组，不足补零后按补齐长度发送 */
        size_t padded = ((size_t)n + TEA_BLOCK_LEN - 1u) / TEA_BLOCK_LEN * TEA_BLOCK_LEN;

        if (padded > sizeof(buf)) {
            return PROTO_ERR_OVERFLOW;
        }
        (void)memset(&buf[n], 0, padded - (size_t)n);
        if (ble_tea_encrypt(&s_key, buf, padded) < 0) {
            return PROTO_ERR_FORMAT;
        }
        n = (int)padded;
    }
    return bsp_ble_gattc_write(conn_handle, buf, (size_t)n);
}

int drv_ble_link_adv_start_joining(uint8_t ble_dev_type)
{
    char short_name[ADV_SHORT_NAME_LEN];

    drv_ble_hex_nibble((uint8_t)((ble_dev_type >> 4) & 0x0Fu), &short_name[0]);
    drv_ble_hex_nibble((uint8_t)(ble_dev_type & 0x0Fu), &short_name[1]);

    /* 制造商数据：状态 01 入网模式 + model 2 字节 + MAC（由控制器补齐，此处给占位） */
    (void)memset(s_mfg, 0, sizeof(s_mfg));
    s_mfg[0] = BLE_ADV_STATE_JOINING;
    proto_put_u16_le(&s_mfg[1], (uint16_t)CFG_DEVICE_MODEL_GATEWAY);

    {
        size_t len = drv_ble_build_adv(s_adv, sizeof(s_adv), short_name, s_mfg, 3u);

        if (len == 0u) {
            return PROTO_ERR_OVERFLOW;
        }
        return bsp_ble_adv_start_raw(s_adv, len, BLE_ADV_INTERVAL_FAST_MS);
    }
}

int drv_ble_link_adv_start_normal(void)
{
    char short_name[ADV_SHORT_NAME_LEN] = {'0', '0'};
    size_t len;

    (void)memset(s_mfg, 0, sizeof(s_mfg));
    s_mfg[0] = BLE_ADV_STATE_NORMAL;
    proto_put_u16_le(&s_mfg[1], (uint16_t)CFG_DEVICE_MODEL_GATEWAY);

    len = drv_ble_build_adv(s_adv, sizeof(s_adv), short_name, s_mfg, 3u);
    if (len == 0u) {
        return PROTO_ERR_OVERFLOW;
    }
    return bsp_ble_adv_start_raw(s_adv, len, BLE_ADV_INTERVAL_SLOW_MS);
}

int drv_ble_link_adv_stop(void)
{
    return bsp_ble_adv_stop();
}

int drv_ble_link_scan_start(bool active)
{
    return bsp_ble_scan_start(active);
}

int drv_ble_link_scan_stop(void)
{
    return bsp_ble_scan_stop();
}

int drv_ble_link_connect(const uint8_t addr[6], uint32_t timeout_ms)
{
    if (addr == NULL) {
        return PROTO_ERR_ARG;
    }
    return bsp_ble_connect(addr, 0u, timeout_ms);
}

int drv_ble_link_disconnect(uint16_t conn_handle)
{
    return bsp_ble_disconnect(conn_handle);
}
