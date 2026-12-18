/**
 * @file    drv_mesh.c
 * @brief   Mesh 传输驱动——第一阶段桩实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "drv_mesh.h"

#include <string.h>

#include "esp_err.h"

#include "bsp_log.h"

#define TAG                 "drv_mesh"
#define MESH_STUB_ERR       (ESP_ERR_NOT_SUPPORTED)

static drv_mesh_report_cb_t s_cb = NULL;

int drv_mesh_init(drv_mesh_report_cb_t cb, const char *netkey_hex, const char *appkey_hex,
                  uint16_t ivindex)
{
    s_cb = cb;
    BSP_LOGW(TAG, "mesh stub: provisioner not started (ivindex=%u, netkey=%s)",
             (unsigned)ivindex, ((netkey_hex != NULL) && (netkey_hex[0] != '\0')) ? "set" : "empty");
    (void)appkey_hex;
    return 0;
}

int drv_mesh_send_attr(uint16_t addr, const mesh_attr_msg_t *msg, bool need_ack)
{
    uint8_t payload[MESH_PAYLOAD_MAX];
    int n;

    if (msg == NULL) {
        return PROTO_ERR_ARG;
    }
    n = mesh_payload_encode(payload, sizeof(payload), msg);
    if (n < 0) {
        return n;
    }
    BSP_LOGD(TAG, "send stub: addr=0x%04X op=0x%02X tid=%u len=%d ack=%d", (unsigned)addr,
             (unsigned)(need_ack ? MESH_OP_SET_STATE : MESH_OP_SET_STATE_UNACK),
             (unsigned)msg->tid, n, (int)need_ack);
    return MESH_STUB_ERR;
}

int drv_mesh_get_attr(uint16_t addr, uint16_t attr_type, uint8_t tid)
{
    BSP_LOGD(TAG, "get stub: addr=0x%04X attr=0x%04X tid=%u", (unsigned)addr,
             (unsigned)attr_type, (unsigned)tid);
    return MESH_STUB_ERR;
}

void drv_mesh_stub_emit(uint16_t addr, uint8_t op_byte, const mesh_attr_msg_t *msg)
{
    if ((s_cb != NULL) && (msg != NULL)) {
        s_cb(addr, op_byte, msg);
    }
}
