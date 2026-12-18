/**
 * @file    json_reader.c
 * @brief   非动态分配 JSON 解析器实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "json_reader.h"

#include "proto_types.h"

#define JR_NULL_LITERAL_LEN     4u
#define JR_FALSE_LITERAL_LEN    5u

typedef struct {
    const char *p;
    const char *end;
    jr_doc_t   *doc;
} jr_ctx_t;

static void jr_skip_ws(jr_ctx_t *c)
{
    while ((c->p < c->end) &&
           ((*c->p == ' ') || (*c->p == '\t') || (*c->p == '\r') || (*c->p == '\n'))) {
        c->p++;
    }
}

static jr_node_t *jr_alloc(jr_ctx_t *c)
{
    jr_node_t *n;

    if (c->doc->used >= JR_MAX_NODES) {
        c->doc->failed = true;
        return NULL;
    }
    n = &c->doc->nodes[c->doc->used];
    c->doc->used++;
    (void)memset(n, 0, sizeof(*n));
    return n;
}

static bool jr_parse_string_raw(jr_ctx_t *c, const char **s, size_t *len)
{
    const char *start;

    if ((c->p >= c->end) || (*c->p != '"')) {
        return false;
    }
    c->p++;
    start = c->p;
    while (c->p < c->end) {
        char ch = *c->p;
        if (ch == '\\') {
            c->p++;
            if (c->p >= c->end) {
                return false;
            }
            c->p++;
            continue;
        }
        if (ch == '"') {
            *s = start;
            *len = (size_t)(c->p - start);
            c->p++;
            return true;
        }
        if ((unsigned char)ch < 0x20u) {
            return false;
        }
        c->p++;
    }
    return false;
}

static jr_node_t *jr_parse_value(jr_ctx_t *c, uint8_t depth);

static bool jr_parse_object(jr_ctx_t *c, jr_node_t *node, uint8_t depth)
{
    jr_node_t *last = NULL;

    if (*c->p != '{') {
        return false;
    }
    c->p++;
    jr_skip_ws(c);
    if ((c->p < c->end) && (*c->p == '}')) {
        c->p++;
        return true;
    }
    for (;;) {
        const char *key = NULL;
        size_t key_len = 0u;
        jr_node_t *child;

        jr_skip_ws(c);
        if (!jr_parse_string_raw(c, &key, &key_len)) {
            return false;
        }
        jr_skip_ws(c);
        if ((c->p >= c->end) || (*c->p != ':')) {
            return false;
        }
        c->p++;
        child = jr_parse_value(c, depth + 1u);
        if (child == NULL) {
            return false;
        }
        child->key = key;
        child->key_len = key_len;
        if (last == NULL) {
            node->child = child;
        } else {
            last->next = child;
        }
        last = child;

        jr_skip_ws(c);
        if ((c->p < c->end) && (*c->p == ',')) {
            c->p++;
            continue;
        }
        if ((c->p < c->end) && (*c->p == '}')) {
            c->p++;
            return true;
        }
        return false;
    }
}

static bool jr_parse_array(jr_ctx_t *c, jr_node_t *node, uint8_t depth)
{
    jr_node_t *last = NULL;

    if (*c->p != '[') {
        return false;
    }
    c->p++;
    jr_skip_ws(c);
    if ((c->p < c->end) && (*c->p == ']')) {
        c->p++;
        return true;
    }
    for (;;) {
        jr_node_t *child = jr_parse_value(c, depth + 1u);

        if (child == NULL) {
            return false;
        }
        if (last == NULL) {
            node->child = child;
        } else {
            last->next = child;
        }
        last = child;

        jr_skip_ws(c);
        if ((c->p < c->end) && (*c->p == ',')) {
            c->p++;
            continue;
        }
        if ((c->p < c->end) && (*c->p == ']')) {
            c->p++;
            return true;
        }
        return false;
    }
}

static bool jr_parse_number(jr_ctx_t *c, int64_t *out)
{
    bool neg = false;
    bool has_digit = false;
    int64_t v = 0;

    if ((c->p < c->end) && ((*c->p == '-') || (*c->p == '+'))) {
        neg = (*c->p == '-');
        c->p++;
    }
    while ((c->p < c->end) && (*c->p >= '0') && (*c->p <= '9')) {
        int digit = (int)(*c->p - '0');

        if (v > (INT64_MAX - (int64_t)digit) / 10) {
            return false;
        }
        v = v * 10 + (int64_t)digit;
        has_digit = true;
        c->p++;
    }
    /* 小数与指数：DP 取值均为整型，遇到即判为不支持，避免静默截断 */
    if ((c->p < c->end) && ((*c->p == '.') || (*c->p == 'e') || (*c->p == 'E'))) {
        return false;
    }
    if (!has_digit) {
        return false;
    }
    *out = neg ? -v : v;
    return true;
}

static jr_node_t *jr_parse_value(jr_ctx_t *c, uint8_t depth)
{
    jr_node_t *node;

    if (depth > JR_MAX_DEPTH) {
        c->doc->failed = true;
        return NULL;
    }
    jr_skip_ws(c);
    if (c->p >= c->end) {
        return NULL;
    }

    node = jr_alloc(c);
    if (node == NULL) {
        return NULL;
    }

    switch (*c->p) {
        case '{':
            node->type = JR_TYPE_OBJECT;
            if (!jr_parse_object(c, node, depth)) {
                return NULL;
            }
            return node;
        case '[':
            node->type = JR_TYPE_ARRAY;
            if (!jr_parse_array(c, node, depth)) {
                return NULL;
            }
            return node;
        case '"':
            node->type = JR_TYPE_STRING;
            if (!jr_parse_string_raw(c, &node->str, &node->str_len)) {
                return NULL;
            }
            return node;
        case 't':
            if ((size_t)(c->end - c->p) < JR_NULL_LITERAL_LEN) {
                return NULL;
            }
            if (strncmp(c->p, "true", JR_NULL_LITERAL_LEN) != 0) {
                return NULL;
            }
            node->type = JR_TYPE_BOOL;
            node->bval = true;
            c->p += JR_NULL_LITERAL_LEN;
            return node;
        case 'f':
            if ((size_t)(c->end - c->p) < JR_FALSE_LITERAL_LEN) {
                return NULL;
            }
            if (strncmp(c->p, "false", JR_FALSE_LITERAL_LEN) != 0) {
                return NULL;
            }
            node->type = JR_TYPE_BOOL;
            node->bval = false;
            c->p += JR_FALSE_LITERAL_LEN;
            return node;
        case 'n':
            if ((size_t)(c->end - c->p) < JR_NULL_LITERAL_LEN) {
                return NULL;
            }
            if (strncmp(c->p, "null", JR_NULL_LITERAL_LEN) != 0) {
                return NULL;
            }
            node->type = JR_TYPE_NULL;
            c->p += JR_NULL_LITERAL_LEN;
            return node;
        default:
            node->type = JR_TYPE_INT;
            if (!jr_parse_number(c, &node->num)) {
                return NULL;
            }
            return node;
    }
}

bool jr_parse(jr_doc_t *doc, const char *json, size_t len)
{
    jr_ctx_t c;
    jr_node_t *root;

    if ((doc == NULL) || (json == NULL)) {
        return false;
    }
    doc->used = 0u;
    doc->failed = false;

    c.p = json;
    c.end = json + len;
    c.doc = doc;

    root = jr_parse_value(&c, 0u);
    if ((root == NULL) || doc->failed) {
        return false;
    }
    jr_skip_ws(&c);
    if (c.p != c.end) {
        /* 允许尾随空白，其他内容视为脏数据 */
        return false;
    }
    return true;
}

const jr_node_t *jr_root(const jr_doc_t *doc)
{
    if ((doc == NULL) || (doc->used == 0u)) {
        return NULL;
    }
    return &doc->nodes[0];
}

static bool jr_key_eq(const jr_node_t *n, const char *key)
{
    size_t klen;

    if ((n->key == NULL) || (key == NULL)) {
        return false;
    }
    klen = strlen(key);
    return (klen == n->key_len) && (strncmp(n->key, key, klen) == 0);
}

const jr_node_t *jr_obj_get(const jr_node_t *obj, const char *key)
{
    const jr_node_t *it;

    if ((obj == NULL) || (key == NULL)) {
        return NULL;
    }
    if (obj->type != JR_TYPE_OBJECT) {
        return NULL;
    }
    for (it = obj->child; it != NULL; it = it->next) {
        if (jr_key_eq(it, key)) {
            return it;
        }
    }
    return NULL;
}

const jr_node_t *jr_arr_first(const jr_node_t *arr)
{
    if ((arr == NULL) || (arr->type != JR_TYPE_ARRAY)) {
        return NULL;
    }
    return arr->child;
}

const jr_node_t *jr_next(const jr_node_t *node)
{
    return (node == NULL) ? NULL : node->next;
}

bool jr_get_i64(const jr_node_t *node, int64_t *out)
{
    if ((node == NULL) || (out == NULL)) {
        return false;
    }
    if (node->type != JR_TYPE_INT) {
        return false;
    }
    *out = node->num;
    return true;
}

bool jr_get_u32(const jr_node_t *node, uint32_t *out)
{
    int64_t v;

    if (out == NULL) {
        return false;
    }
    if (!jr_get_i64(node, &v)) {
        return false;
    }
    if ((v < 0) || (v > (int64_t)PROTO_U32_MAX_VAL)) {
        return false;
    }
    *out = (uint32_t)v;
    return true;
}

bool jr_get_bool(const jr_node_t *node, bool *out)
{
    if ((node == NULL) || (out == NULL) || (node->type != JR_TYPE_BOOL)) {
        return false;
    }
    *out = node->bval;
    return true;
}

static int jr_hex_val(char c)
{
    if ((c >= '0') && (c <= '9')) {
        return (int)(c - '0');
    }
    if ((c >= 'a') && (c <= 'f')) {
        return (int)(c - 'a') + 10;
    }
    if ((c >= 'A') && (c <= 'F')) {
        return (int)(c - 'A') + 10;
    }
    return -1;
}

bool jr_get_str(const jr_node_t *node, char *buf, size_t cap)
{
    size_t i = 0u;
    size_t o = 0u;

    if ((node == NULL) || (buf == NULL) || (cap == 0u)) {
        return false;
    }
    if (node->type != JR_TYPE_STRING) {
        return false;
    }
    while (i < node->str_len) {
        char ch = node->str[i];

        if (ch == '\\') {
            char esc;
            if ((i + 1u) >= node->str_len) {
                return false;
            }
            esc = node->str[i + 1u];
            i += 2u;
            switch (esc) {
                case '"':
                case '\\':
                case '/':
                    ch = esc;
                    break;
                case 'n':
                    ch = '\n';
                    break;
                case 'r':
                    ch = '\r';
                    break;
                case 't':
                    ch = '\t';
                    break;
                case 'b':
                    ch = '\b';
                    break;
                case 'f':
                    ch = '\f';
                    break;
                case 'u': {
                    int v;

                    if ((i + 3u) >= node->str_len) {
                        return false;
                    }
                    /* 仅支持 ASCII 范围 \u00XX，其他码点统一替换为 '?' */
                    if ((node->str[i] != '0') || (node->str[i + 1u] != '0')) {
                        v = (int)'?';
                    } else {
                        v = jr_hex_val(node->str[i + 2u]);
                        if (v < 0) {
                            return false;
                        }
                        if (jr_hex_val(node->str[i + 3u]) < 0) {
                            return false;
                        }
                    }
                    i += 4u;
                    ch = (char)v;
                    break;
                }
                default:
                    return false;
            }
        } else {
            i++;
        }
        if ((o + 1u) >= cap) {
            return false;
        }
        buf[o] = ch;
        o++;
    }
    buf[o] = '\0';
    return true;
}
