/**
 * @file    test_json.c
 * @brief   JSON 写入/读取单测。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <stdio.h>
#include <string.h>

#include "json_reader.h"
#include "json_writer.h"
#include "test_util.h"

static jr_doc_t s_doc;

TEST_CASE(tc_json_write_basic)
{
    char buf[128];
    jw_t w;

    jw_init(&w, buf, sizeof(buf));
    jw_obj_begin(&w);
    jw_key(&w, "id");
    jw_uint(&w, 123456789u);
    jw_key(&w, "method");
    jw_str(&w, "attr_changed");
    jw_key(&w, "ok");
    jw_bool(&w, true);
    jw_key(&w, "neg");
    jw_int(&w, -7);
    jw_obj_end(&w);
    TEST_ASSERT(jw_ok(&w));
    TEST_ASSERT_EQ(strlen(buf), jw_finish(&w));
    TEST_ASSERT_STR("{\"id\":123456789,\"method\":\"attr_changed\",\"ok\":true,\"neg\":-7}", buf);
}

TEST_CASE(tc_json_write_nested)
{
    char buf[192];
    jw_t w;

    jw_init(&w, buf, sizeof(buf));
    jw_obj_begin(&w);
    jw_key(&w, "params");
    jw_arr_begin(&w);
    jw_obj_begin(&w);
    jw_key(&w, "did");
    jw_uint(&w, 12064662u);
    jw_obj_end(&w);
    jw_obj_begin(&w);
    jw_key(&w, "did");
    jw_uint(&w, 3909179u);
    jw_obj_end(&w);
    jw_arr_end(&w);
    jw_obj_end(&w);
    TEST_ASSERT(jw_ok(&w));
    TEST_ASSERT_STR("{\"params\":[{\"did\":12064662},{\"did\":3909179}]}", buf);
}

TEST_CASE(tc_json_write_escape)
{
    char buf[64];
    jw_t w;

    jw_init(&w, buf, sizeof(buf));
    jw_str(&w, "a\"b\\c\nd");
    TEST_ASSERT(jw_ok(&w));
    TEST_ASSERT_STR("\"a\\\"b\\\\c\\nd\"", buf);
}

TEST_CASE(tc_json_write_overflow_detected)
{
    char buf[10];
    jw_t w;

    jw_init(&w, buf, sizeof(buf));
    jw_obj_begin(&w);
    jw_key(&w, "aaaaaaaa");
    jw_uint(&w, 1u);
    jw_obj_end(&w);
    TEST_ASSERT(!jw_ok(&w));
    TEST_ASSERT_EQ(0, jw_finish(&w));
}

TEST_CASE(tc_json_read_doc_sample)
{
    const char *json =
        "{\"id\":1750431609,\"pid\":69299441,\"method\":\"attr_changed\","
        "\"params\":[{\"did\":12064662,\"attr_type\":50397,\"value\":1}]}";
    const jr_node_t *root;
    const jr_node_t *params;
    const jr_node_t *first;
    uint32_t v = 0u;
    int64_t id = 0;

    TEST_ASSERT(jr_parse(&s_doc, json, strlen(json)));
    root = jr_root(&s_doc);
    TEST_ASSERT(root != NULL);
    TEST_ASSERT(jr_get_i64(jr_obj_get(root, "id"), &id));
    TEST_ASSERT_EQ(1750431609, id);
    params = jr_obj_get(root, "params");
    TEST_ASSERT(params != NULL);
    TEST_ASSERT_EQ(JR_TYPE_ARRAY, params->type);
    first = jr_arr_first(params);
    TEST_ASSERT(first != NULL);
    TEST_ASSERT(first->type == JR_TYPE_OBJECT);
    TEST_ASSERT(jr_get_u32(jr_obj_get(first, "did"), &v));
    TEST_ASSERT_EQ(12064662, v);
    TEST_ASSERT(jr_get_u32(jr_obj_get(first, "attr_type"), &v));
    TEST_ASSERT_EQ(50397, v);
    TEST_ASSERT(jr_next(first) == NULL);
}

TEST_CASE(tc_json_read_rejects_garbage)
{
    TEST_ASSERT(!jr_parse(&s_doc, "{\"a\":1} trailing", 16u));
    TEST_ASSERT(!jr_parse(&s_doc, "{\"a\":}", 6u));
    TEST_ASSERT(!jr_parse(&s_doc, "", 0u));
    TEST_ASSERT(!jr_parse(&s_doc, "{\"a\":1.5}", 9u));   /* 小数不支持，避免静默截断 */
}

TEST_CASE(tc_json_read_string_unescape)
{
    char out[16];

    TEST_ASSERT(jr_parse(&s_doc, "{\"s\":\"a\\\"b\"}", 12u));
    TEST_ASSERT(jr_get_str(jr_obj_get(jr_root(&s_doc), "s"), out, sizeof(out)));
    TEST_ASSERT_STR("a\"b", out);
}

void test_json_register(void)
{
    TEST_REGISTER(tc_json_write_basic);
    TEST_REGISTER(tc_json_write_nested);
    TEST_REGISTER(tc_json_write_escape);
    TEST_REGISTER(tc_json_write_overflow_detected);
    TEST_REGISTER(tc_json_read_doc_sample);
    TEST_REGISTER(tc_json_read_rejects_garbage);
    TEST_REGISTER(tc_json_read_string_unescape);
}
