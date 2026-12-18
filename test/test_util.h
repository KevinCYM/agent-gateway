/**
 * @file    test_util.h
 * @brief   极简主机侧测试框架（无外部依赖，便于 CI 直接跑）。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef TEST_UTIL_H
#define TEST_UTIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TEST_CASE(name) static void name(void)

typedef void (*test_fn_t)(void);

void test_register(const char *name, test_fn_t fn);

/** 断言失败：打印位置并结束当前用例 */
void test_fail(const char *file, int line, const char *expr);

/** 断言失败但继续（用于统计多个字段） */
void test_fail_soft(const char *file, int line, const char *expr);

void test_begin_case(const char *name);
void test_end_case(void);

int test_run_all(void);

#define TEST_REGISTER(fn) test_register(#fn, fn)

#define TEST_ASSERT(expr)                                    \
    do {                                                     \
        if (!(expr)) {                                       \
            test_fail(__FILE__, __LINE__, #expr);            \
            return;                                          \
        }                                                    \
    } while (0)

#define TEST_ASSERT_MSG(cond, msg)                           \
    do {                                                     \
        if (!(cond)) {                                       \
            test_fail(__FILE__, __LINE__, (msg));            \
            return;                                          \
        }                                                    \
    } while (0)

#define TEST_ASSERT_EQ(expect, actual)                       \
    do {                                                     \
        long long e_ = (long long)(expect);                   \
        long long a_ = (long long)(actual);                   \
        if (e_ != a_) {                                       \
            test_fail(__FILE__, __LINE__, #actual " == " #expect); \
            return;                                          \
        }                                                    \
    } while (0)

#define TEST_ASSERT_STR(expect, actual)                      \
    do {                                                     \
        const char *e_ = (expect);                            \
        const char *a_ = (actual);                            \
        if ((e_ == NULL) || (a_ == NULL) || (strcmp(e_, a_) != 0)) { \
            test_fail(__FILE__, __LINE__, #actual " == " #expect); \
            return;                                          \
        }                                                    \
    } while (0)

#endif /* TEST_UTIL_H */
