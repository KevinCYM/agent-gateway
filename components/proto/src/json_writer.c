/**
 * @file    json_writer.c
 * @brief   定长缓冲 JSON 写入器实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "json_writer.h"

#include "proto_types.h"

static void jw_put_char(jw_t *w, char c)
{
    if ((w == NULL) || w->failed) {
        return;
    }
    if ((w->len + 1u) >= w->cap) {
        w->failed = true;
        return;
    }
    w->buf[w->len] = c;
    w->len++;
    w->buf[w->len] = '\0';
}

static void jw_put_mem(jw_t *w, const char *s, size_t n)
{
    size_t i;

    if ((w == NULL) || (s == NULL)) {
        if (w != NULL) {
            w->failed = true;
        }
        return;
    }
    if (w->failed) {
        return;
    }
    for (i = 0u; i < n; i++) {
        jw_put_char(w, s[i]);
        if (w->failed) {
            return;
        }
    }
}

static void jw_put_cstr(jw_t *w, const char *s)
{
    if (s == NULL) {
        w->failed = true;
        return;
    }
    jw_put_mem(w, s, strlen(s));
}

static void jw_put_escaped(jw_t *w, const char *s)
{
    const unsigned char *p = (const unsigned char *)s;
    char esc[7];

    if (s == NULL) {
        w->failed = true;
        return;
    }
    jw_put_char(w, '"');
    while ((*p != 0u) && (!w->failed)) {
        switch (*p) {
            case '"':
                jw_put_mem(w, "\\\"", 2u);
                break;
            case '\\':
                jw_put_mem(w, "\\\\", 2u);
                break;
            case '\n':
                jw_put_mem(w, "\\n", 2u);
                break;
            case '\r':
                jw_put_mem(w, "\\r", 2u);
                break;
            case '\t':
                jw_put_mem(w, "\\t", 2u);
                break;
            default:
                if (*p < 0x20u) {
                    static const char hex[] = "0123456789abcdef";
                    esc[0] = '\\';
                    esc[1] = 'u';
                    esc[2] = '0';
                    esc[3] = '0';
                    esc[4] = hex[(*p >> 4) & 0x0Fu];
                    esc[5] = hex[*p & 0x0Fu];
                    esc[6] = '\0';
                    jw_put_mem(w, esc, 6u);
                } else {
                    jw_put_char(w, (char)*p);
                }
                break;
        }
        p++;
    }
    jw_put_char(w, '"');
}

/** 值的公共前缀处理：对象的键之后不加逗号，其余按需补逗号 */
static void jw_value_prefix(jw_t *w)
{
    if ((w == NULL) || w->failed) {
        return;
    }
    if (w->after_key) {
        w->after_key = false;
        return;
    }
    if (w->depth > JW_MAX_DEPTH) {
        w->failed = true;
        return;
    }
    if (w->need_comma[w->depth]) {
        jw_put_char(w, ',');
    }
    w->need_comma[w->depth] = true;
}

void jw_init(jw_t *w, char *buf, size_t cap)
{
    uint8_t i;

    if (w == NULL) {
        return;
    }
    (void)memset(w, 0, sizeof(*w));
    w->buf = buf;
    w->cap = cap;
    for (i = 0u; i <= JW_MAX_DEPTH; i++) {
        w->need_comma[i] = false;
    }
    w->after_key = false;
    w->failed = (buf == NULL) || (cap < 2u);
    if (!w->failed) {
        buf[0] = '\0';
    }
}

bool jw_ok(const jw_t *w)
{
    return (w != NULL) && (!w->failed);
}

size_t jw_len(const jw_t *w)
{
    return (w == NULL) ? 0u : w->len;
}

size_t jw_finish(jw_t *w)
{
    if ((w == NULL) || w->failed) {
        return 0u;
    }
    if (w->len < w->cap) {
        w->buf[w->len] = '\0';
    }
    return w->len;
}

void jw_obj_begin(jw_t *w)
{
    jw_value_prefix(w);
    jw_put_char(w, '{');
    if (w->failed) {
        return;
    }
    if (w->depth >= JW_MAX_DEPTH) {
        w->failed = true;
        return;
    }
    w->depth++;
    w->need_comma[w->depth] = false;
}

void jw_obj_end(jw_t *w)
{
    if ((w == NULL) || w->failed || (w->depth == 0u)) {
        w->failed = true;
        return;
    }
    w->depth--;
    jw_put_char(w, '}');
    w->need_comma[w->depth] = (w->depth > 0u);
    w->after_key = false;
}

void jw_arr_begin(jw_t *w)
{
    jw_value_prefix(w);
    jw_put_char(w, '[');
    if (w->failed) {
        return;
    }
    if (w->depth >= JW_MAX_DEPTH) {
        w->failed = true;
        return;
    }
    w->depth++;
    w->need_comma[w->depth] = false;
}

void jw_arr_end(jw_t *w)
{
    if ((w == NULL) || w->failed || (w->depth == 0u)) {
        w->failed = true;
        return;
    }
    w->depth--;
    jw_put_char(w, ']');
    w->need_comma[w->depth] = (w->depth > 0u);
    w->after_key = false;
}

void jw_key(jw_t *w, const char *key)
{
    if ((w == NULL) || w->failed) {
        return;
    }
    if (w->after_key || (w->depth == 0u) || (key == NULL)) {
        w->failed = true;
        return;
    }
    if (w->need_comma[w->depth]) {
        jw_put_char(w, ',');
    }
    jw_put_escaped(w, key);
    jw_put_char(w, ':');
    w->after_key = true;
    /* 键已消费一个成员位，下一个键需要补逗号；值写入时不再重复处理 */
    w->need_comma[w->depth] = true;
}

void jw_str(jw_t *w, const char *s)
{
    jw_value_prefix(w);
    jw_put_escaped(w, s);
}

void jw_int(jw_t *w, int64_t v)
{
    char tmp[24];
    uint64_t mag;
    uint8_t i = 0u;
    uint8_t n = 0u;

    jw_value_prefix(w);
    if (v < 0) {
        jw_put_char(w, '-');
        mag = (uint64_t)(-(v + 1)) + 1u;
    } else {
        mag = (uint64_t)v;
    }
    do {
        tmp[i] = (char)('0' + (char)(mag % 10u));
        mag /= 10u;
        i++;
    } while ((mag > 0u) && (i < sizeof(tmp)));
    for (n = i; n > 0u; n--) {
        jw_put_char(w, tmp[n - 1u]);
    }
}

void jw_uint(jw_t *w, uint64_t v)
{
    if (v > (uint64_t)INT64_MAX) {
        jw_value_prefix(w);
        jw_put_cstr(w, "18446744073709551615");
        return;
    }
    jw_int(w, (int64_t)v);
}

void jw_bool(jw_t *w, bool v)
{
    jw_value_prefix(w);
    jw_put_cstr(w, v ? "true" : "false");
}

void jw_null(jw_t *w)
{
    jw_value_prefix(w);
    jw_put_cstr(w, "null");
}
