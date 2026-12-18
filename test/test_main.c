/**
 * @file    test_main.c
 * @brief   主机侧单元测试入口。仅依赖标准 C 库，可直接 gcc/clang 编译运行。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <stdio.h>

#include "test_util.h"

void test_json_register(void);
void test_mqtt_register(void);
void test_ble_register(void);
void test_dp_register(void);
void test_state_register(void);

int main(void)
{
    (void)printf("=== evecca gateway host tests ===\n");

    test_json_register();
    test_mqtt_register();
    test_ble_register();
    test_dp_register();
    test_state_register();

    return test_run_all();
}
