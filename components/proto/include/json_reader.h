/**
 * @file    json_reader.h
 * @brief   非动态分配 JSON 解析器：定长节点池 + 递归下降。
 * @note    节点池由调用方提供（jr_doc_t），默认容量 CFG_JSON_MAX_NODES。
 *          超出池容量或嵌套过深一律返回失败，绝不截断后继续解析。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef JSON_READER_H
#define JSON_READER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifndef JR_MAX_NODES
#define JR_MAX_NODES    128u
#endif

#define JR_MAX_DEPTH    8u

typedef enum {
    JR_TYPE_NULL = 0,
    JR_TYPE_BOOL,
    JR_TYPE_INT,
    JR_TYPE_STRING,
    JR_TYPE_OBJECT,
    JR_TYPE_ARRAY
} jr_type_t;

typedef struct jr_node {
    jr_type_t       type;
    const char     *key;        /**< 对象成员名（原文，未反转义） */
    size_t          key_len;
    const char     *str;        /**< 字符串原文（未反转义），不含引号 */
    size_t          str_len;
    int64_t         num;
    bool            bval;
    struct jr_node *child;
    struct jr_node *next;
} jr_node_t;

typedef struct {
    jr_node_t nodes[JR_MAX_NODES];
    uint16_t  used;
    bool      failed;
} jr_doc_t;

/** 解析整段文本。成功返回 true，root 为顶层节点 */
bool jr_parse(jr_doc_t *doc, const char *json, size_t len);

/** 顶层节点；解析失败返回 NULL */
const jr_node_t *jr_root(const jr_doc_t *doc);

/** 取对象成员，未找到返回 NULL */
const jr_node_t *jr_obj_get(const jr_node_t *obj, const char *key);

/** 数组首元素 / 下一个兄弟 */
const jr_node_t *jr_arr_first(const jr_node_t *arr);
const jr_node_t *jr_next(const jr_node_t *node);

/** 标量取值，类型不符返回 false */
bool jr_get_i64(const jr_node_t *node, int64_t *out);
bool jr_get_u32(const jr_node_t *node, uint32_t *out);
bool jr_get_bool(const jr_node_t *node, bool *out);

/** 取字符串并完成反转义；缓冲区不足返回 false */
bool jr_get_str(const jr_node_t *node, char *buf, size_t cap);

#endif /* JSON_READER_H */
