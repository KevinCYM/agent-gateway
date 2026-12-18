/**
 * @file    dp_map_config.h
 * @brief   DPID 映射表访问接口（配置层）。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef DP_MAP_CONFIG_H
#define DP_MAP_CONFIG_H

#include "dpid.h"

/** 取得编译期固化的映射表。app 启动时调用 dp_table_bind() 绑定 */
const dp_table_t *dp_map_config_table(void);

#endif /* DP_MAP_CONFIG_H */
