/**
 * @file    ble_tea.h
 * @brief   二代蓝牙协议 TEA 加解密与密钥派生。
 *
 * 密钥结构（《二代蓝牙协议 4.1》）：16 字节 = 固定头 4 + 动态 8 + 固定尾 4。
 *   固定头：35 B7 68 47
 *   固定尾：A6 9F 40 E2
 *   动态段：注册模式由主机下发 8 字节随机数；连接模式由 FamilyID 生成。
 * 连接模式动态密钥规则（4.2.2）：取 FamilyID 下标为 4 的倍数的 8 个字符。
 *   例：FamilyID = h28lH806dZou65B20n7W3EFw0OpKDE6u -> "hHd6030D"
 *
 * ！验证状态：密钥派生规则已用文档示例验证；分组算法（TEA 32 轮、字字节序）
 *   文档未给测试向量，且 MESH 网关文档中的抓包日志无法与本文档示例互相印证，
 *   当前仅保证"加密-解密往返一致"，必须以实机对帧确认后再发布。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BLE_TEA_H
#define BLE_TEA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "proto_types.h"

#define TEA_KEY_LEN             16u
#define TEA_BLOCK_LEN           8u
#define TEA_DYNAMIC_KEY_LEN     8u
#define TEA_ROUNDS              32u
#define TEA_FAMILY_ID_LEN       32u

typedef struct {
    uint32_t words[4];
} ble_tea_key_t;

/** 用固定头/尾初始化密钥，动态段清零 */
void ble_tea_key_init(ble_tea_key_t *key);

/** 写入动态段（8 字节） */
void ble_tea_key_set_dynamic(ble_tea_key_t *key, const uint8_t dynamic_key[TEA_DYNAMIC_KEY_LEN]);

/** 由 FamilyID 生成动态段并组装完整密钥。长度必须为 32 */
int ble_tea_key_from_family_id(const char *family_id, ble_tea_key_t *key);

/** 直接导入 16 字节原始密钥（调试与实机对帧用） */
void ble_tea_key_import(ble_tea_key_t *key, const uint8_t raw[TEA_KEY_LEN]);

/** 导出 16 字节原始密钥（日志脱敏前请勿打印） */
void ble_tea_key_export(const ble_tea_key_t *key, uint8_t raw[TEA_KEY_LEN]);

/** 单块加/解密，buf 长度必须为 8 */
void ble_tea_encrypt_block(const ble_tea_key_t *key, uint8_t block[TEA_BLOCK_LEN]);
void ble_tea_decrypt_block(const ble_tea_key_t *key, uint8_t block[TEA_BLOCK_LEN]);

/** 整段加/解密，len 必须为 8 的整数倍 */
int ble_tea_encrypt(const ble_tea_key_t *key, uint8_t *buf, size_t len);
int ble_tea_decrypt(const ble_tea_key_t *key, uint8_t *buf, size_t len);

#endif /* BLE_TEA_H */
