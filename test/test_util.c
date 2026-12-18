/**
 * @file    test_util.c
 * @brief   测试框架实现 + 主机侧日志底座。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "test_util.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "bsp_log.h"

#define TEST_MAX_CASES      64u
#define TAG_WIDTH           34

typedef struct {
    const char *name;
    test_fn_t   fn;
} test_entry_t;

static test_entry_t s_cases[TEST_MAX_CASES];
static size_t s_case_count = 0u;
static const char *s_current = NULL;
static size_t s_current_failed = 0u;
static size_t s_total_failed = 0u;
static size_t s_soft_failed = 0u;

void test_register(const char *name, test_fn_t fn)
{
    if ((name == NULL) || (fn == NULL) || (s_case_count >= TEST_MAX_CASES)) {
        return;
    }
    s_cases[s_case_count].name = name;
    s_cases[s_case_count].fn = fn;
    s_case_count++;
}

void test_begin_case(const char *name)
{
    s_current = name;
    s_current_failed = 0u;
}

void test_end_case(void)
{
    if (s_current == NULL) {
        return;
    }
    if (s_current_failed == 0u) {
        (void)printf("  [PASS] %s\n", s_current);
    } else {
        (void)printf("  [FAIL] %s (%u assertion(s))\n", s_current,
                     (unsigned)s_current_failed);
        s_total_failed++;
    }
    s_current = NULL;
}

void test_fail(const char *file, int line, const char *expr)
{
    s_current_failed++;
    (void)printf("    %s:%d assertion failed: %s\n", file, line, expr);
}

void test_fail_soft(const char *file, int line, const char *expr)
{
    s_soft_failed++;
    (void)printf("    %s:%d soft assertion failed: %s\n", file, line, expr);
}

int test_run_all(void)
{
    size_t i;
    size_t passed;

    (void)printf("running %u test case(s)\n", (unsigned)s_case_count);
    for (i = 0u; i < s_case_count; i++) {
        test_begin_case(s_cases[i].name);
        s_cases[i].fn();
        test_end_case();
    }
    passed = s_case_count - s_total_failed;
    (void)printf("-------------------------------\n");
    (void)printf("cases: %u passed, %u failed, soft-asserts failed: %u\n",
                 (unsigned)passed, (unsigned)s_total_failed, (unsigned)s_soft_failed);
    return (s_total_failed == 0u) ? 0 : 1;
}

/*------------------------------------------------------------------------------
 * 主机侧日志底座：实现 bsp_log_write，输出到 stderr 避免与测试结果混排
 *----------------------------------------------------------------------------*/
void bsp_log_write(bsp_log_level_t level, const char *tag, const char *fmt, ...)
{
    static const char level_char[] = {'-', 'E', 'W', 'I', 'D', 'V'};
    va_list ap;

    if (level == BSP_LOG_LEVEL_NONE) {
        return;
    }
    (void)fprintf(stderr, "[%c][%-12s] ", level_char[level], (tag != NULL) ? tag : "?");
    va_start(ap, fmt);
    (void)vfprintf(stderr, fmt, ap);
    va_end(ap);
    (void)fputc('\n', stderr);
}
