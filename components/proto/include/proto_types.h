/**
 * @file    proto_types.h
 * @brief   协议层公共类型与字节序工具。协议内所有多字节整数均为小端。
 * @note    本层为纯 C99，不依赖 ESP-IDF，可在主机侧直接编译与单测。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef PROTO_TYPES_H
#define PROTO_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef enum {
    PROTO_OK            = 0,
    PROTO_ERR_ARG       = -1,   /**< 入参非法 */
    PROTO_ERR_SHORT     = -2,   /**< 数据长度不足 */
    PROTO_ERR_HEADER    = -3,   /**< 报文头不合法 */
    PROTO_ERR_LENGTH    = -4,   /**< 长度字段与实际不符 */
    PROTO_ERR_OVERFLOW  = -5,   /**< 目标缓冲区不足 */
    PROTO_ERR_FORMAT    = -6,   /**< 语法错误 */
    PROTO_ERR_RANGE     = -7,   /**< 取值越界 */
    PROTO_ERR_NOT_FOUND = -8,   /**< 未找到 */
    PROTO_ERR_CRC       = -9,   /**< 校验失败 */
    PROTO_ERR_UNSUPPORTED = -10 /**< 当前阶段未支持 */
} proto_err_t;

#define PROTO_U16_MAX_VAL   0xFFFFu
#define PROTO_U32_MAX_VAL   0xFFFFFFFFu

static inline void proto_put_u8(uint8_t *p, uint8_t v)
{
    p[0] = v;
}

static inline void proto_put_u16_le(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static inline void proto_put_u32_le(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static inline uint8_t proto_get_u8(const uint8_t *p)
{
    return p[0];
}

static inline uint16_t proto_get_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
}

static inline uint32_t proto_get_u32_le(const uint8_t *p)
{
    return ((uint32_t)p[0]) | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

/** 把 6 字节 MAC 字节序转成协议要求的可读顺序（EC CA A5 5A 21 30） */
static inline void proto_mac_to_str(const uint8_t mac[6], char out[18])
{
    static const char hex[] = "0123456789ABCDEF";
    size_t i;

    if ((mac == NULL) || (out == NULL)) {
        return;
    }
    for (i = 0u; i < 6u; i++) {
        out[i * 3u] = hex[(mac[i] >> 4) & 0x0Fu];
        out[i * 3u + 1u] = hex[mac[i] & 0x0Fu];
        out[i * 3u + 2u] = (i == 5u) ? '\0' : ':';
    }
    out[17] = '\0';
}

#endif /* PROTO_TYPES_H */
