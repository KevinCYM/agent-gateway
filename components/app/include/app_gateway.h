/**
 * @file    app_gateway.h
 * @brief   应用装配层入口。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef APP_GATEWAY_H
#define APP_GATEWAY_H

/** 初始化全部子系统。返回 0 成功 */
int app_gateway_init(void);

/** 启动周期任务。返回 0 成功 */
int app_gateway_start(void);

#endif /* APP_GATEWAY_H */
