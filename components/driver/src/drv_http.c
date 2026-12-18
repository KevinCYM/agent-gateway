/**
 * @file    drv_http.c
 * @brief   HTTPS 登录驱动实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "drv_http.h"

#include <string.h>

#include "board_config.h"
#include "bsp_log.h"
#include "bsp_net.h"

#define TAG                 "drv_http"
#define HTTP_BODY_MAX       256u
#define HTTP_RESP_MAX       1024u

static char s_host[AUTH_HOST_STR_MAX];
static uint16_t s_port = 0u;
static char s_body[HTTP_BODY_MAX];
static char s_resp[HTTP_RESP_MAX];

int drv_http_init(const char *host, uint16_t port)
{
    if (host == NULL) {
        return PROTO_ERR_ARG;
    }
    if (strlen(host) >= sizeof(s_host)) {
        return PROTO_ERR_OVERFLOW;
    }
    (void)memset(s_host, 0, sizeof(s_host));
    (void)memcpy(s_host, host, strlen(host));
    s_port = (port == 0u) ? CFG_SERVER_PORT_DEFAULT : port;
    return PROTO_OK;
}

int drv_http_login(const char *hid, uint32_t brand, uint32_t model, auth_session_t *session,
                   uint32_t timeout_ms)
{
    int n;
    int rc;
    char reason[32];

    if ((hid == NULL) || (session == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (s_host[0] == '\0') {
        return PROTO_ERR_ARG;
    }

    n = auth_build_login_body(s_body, sizeof(s_body), hid, brand, model);
    if (n < 0) {
        return n;
    }
    rc = bsp_net_http_post(s_host, s_port, CFG_SERVER_PATH_LOGIN, s_body, s_resp, sizeof(s_resp),
                           timeout_ms);
    if (rc <= 0) {
        BSP_LOGE(TAG, "post login failed: %d", rc);
        return (rc == 0) ? PROTO_ERR_SHORT : rc;
    }
    if (!auth_parse_login_response(s_resp, (size_t)rc, session, reason, sizeof(reason))) {
        BSP_LOGE(TAG, "login rejected: %s", reason);
        return PROTO_ERR_FORMAT;
    }
    BSP_LOGI(TAG, "login ok, did=%lu fid=%lu", (unsigned long)session->did,
             (unsigned long)session->fid);
    return PROTO_OK;
}
