/**
 * @file    drv_http.h
 * @brief   HTTPS 登录驱动。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DRV_HTTP_H
#define DRV_HTTP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "auth_proto.h"
#include "proto_types.h"

/** 初始化（服务器地址来自 board_config 或上次登录缓存） */
int drv_http_init(const char *host, uint16_t port);

/** 执行登录：组装请求体、POST、解析响应。成功返回 PROTO_OK */
int drv_http_login(const char *hid, uint32_t brand, uint32_t model, auth_session_t *session,
                   uint32_t timeout_ms);

#endif /* DRV_HTTP_H */
