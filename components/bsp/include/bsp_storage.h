/**
 * @file    bsp_storage.h
 * @brief   掉电存储抽象（NVS）。只做定长键值的读写，不含业务语义。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BSP_STORAGE_H
#define BSP_STORAGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    BSP_STORAGE_OK = 0,
    BSP_STORAGE_ERR_NOT_FOUND = -1,
    BSP_STORAGE_ERR_NO_SPACE  = -2,
    BSP_STORAGE_ERR_IO        = -3,
    BSP_STORAGE_ERR_INVALID   = -4
} bsp_storage_err_t;

/** 初始化存储子系统 */
int bsp_storage_init(void);

/** 写入二进制块，长度上限由具体实现约束（NVS 单键 4000 字节） */
int bsp_storage_write(const char *key, const void *data, size_t len);

/** 读取二进制块；cap 为缓冲区容量，out_len 返回实际长度 */
int bsp_storage_read(const char *key, void *buf, size_t cap, size_t *out_len);

/** 删除单个键，不存在视为成功 */
int bsp_storage_erase(const char *key);

/** 擦除整个命名空间（恢复出厂） */
int bsp_storage_erase_all(void);

#endif /* BSP_STORAGE_H */
