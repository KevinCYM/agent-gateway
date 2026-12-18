/**
 * @file    json_writer.h
 * @brief   定长缓冲 JSON 写入器（无动态内存，溢出即失败）。
 * @note    只支持对象/数组/标量，够 JSON-RPC 报文使用；不追求通用性。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef JSON_WRITER_H
#define JSON_WRITER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define JW_MAX_DEPTH    8u

typedef struct {
    char   *buf;
    size_t  cap;
    size_t  len;
    uint8_t depth;
    bool    need_comma[JW_MAX_DEPTH + 1u];
    bool    after_key;
    bool    failed;
} jw_t;

void   jw_init(jw_t *w, char *buf, size_t cap);

/** 写入是否仍然有效（无溢出、无结构错误） */
bool   jw_ok(const jw_t *w);

/** 当前已写入字节数（不含结尾 '\0'） */
size_t jw_len(const jw_t *w);

/** 补 '\0'，返回写入长度；缓冲区不足返回 0 */
size_t jw_finish(jw_t *w);

void   jw_obj_begin(jw_t *w);
void   jw_obj_end(jw_t *w);
void   jw_arr_begin(jw_t *w);
void   jw_arr_end(jw_t *w);

void   jw_key(jw_t *w, const char *key);
void   jw_str(jw_t *w, const char *s);
void   jw_int(jw_t *w, int64_t v);
void   jw_uint(jw_t *w, uint64_t v);
void   jw_bool(jw_t *w, bool v);
void   jw_null(jw_t *w);

#endif /* JSON_WRITER_H */
