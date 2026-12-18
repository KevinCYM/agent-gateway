/**
 * @file    ble_tea.c
 * @brief   TEA 加解密与密钥派生实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "ble_tea.h"

#define TEA_DELTA               0x9E3779B9u
#define TEA_SHIFT_LEFT          4u
#define TEA_SHIFT_RIGHT         5u
#define TEA_SUM_KEY_SHIFT       11u
#define TEA_FAMILY_STRIDE       4u       /**< 动态密钥取样步长 */
#define TEA_FIXED_HEAD_LEN      4u
#define TEA_FIXED_TAIL_LEN      4u

static const uint8_t s_fixed_head[TEA_FIXED_HEAD_LEN] = {0x35u, 0xB7u, 0x68u, 0x47u};
static const uint8_t s_fixed_tail[TEA_FIXED_TAIL_LEN] = {0xA6u, 0x9Fu, 0x40u, 0xE2u};

static uint32_t tea_load_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static void tea_store_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)((v >> 24) & 0xFFu);
    p[1] = (uint8_t)((v >> 16) & 0xFFu);
    p[2] = (uint8_t)((v >> 8) & 0xFFu);
    p[3] = (uint8_t)(v & 0xFFu);
}

void ble_tea_key_init(ble_tea_key_t *key)
{
    uint8_t raw[TEA_KEY_LEN];
    uint8_t i;

    if (key == NULL) {
        return;
    }
    for (i = 0u; i < TEA_FIXED_HEAD_LEN; i++) {
        raw[i] = s_fixed_head[i];
    }
    for (i = 0u; i < TEA_DYNAMIC_KEY_LEN; i++) {
        raw[TEA_FIXED_HEAD_LEN + i] = 0u;
    }
    for (i = 0u; i < TEA_FIXED_TAIL_LEN; i++) {
        raw[TEA_FIXED_HEAD_LEN + TEA_DYNAMIC_KEY_LEN + i] = s_fixed_tail[i];
    }
    ble_tea_key_import(key, raw);
}

void ble_tea_key_set_dynamic(ble_tea_key_t *key, const uint8_t dynamic_key[TEA_DYNAMIC_KEY_LEN])
{
    uint8_t raw[TEA_KEY_LEN];
    uint8_t i;

    if ((key == NULL) || (dynamic_key == NULL)) {
        return;
    }
    ble_tea_key_export(key, raw);
    for (i = 0u; i < TEA_DYNAMIC_KEY_LEN; i++) {
        raw[TEA_FIXED_HEAD_LEN + i] = dynamic_key[i];
    }
    ble_tea_key_import(key, raw);
}

int ble_tea_key_from_family_id(const char *family_id, ble_tea_key_t *key)
{
    uint8_t dynamic_key[TEA_DYNAMIC_KEY_LEN];
    uint8_t i;

    if ((family_id == NULL) || (key == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (strlen(family_id) != (size_t)TEA_FAMILY_ID_LEN) {
        return PROTO_ERR_RANGE;
    }
    for (i = 0u; i < TEA_DYNAMIC_KEY_LEN; i++) {
        dynamic_key[i] = (uint8_t)family_id[(size_t)i * TEA_FAMILY_STRIDE];
    }
    ble_tea_key_init(key);
    ble_tea_key_set_dynamic(key, dynamic_key);
    return PROTO_OK;
}

void ble_tea_key_import(ble_tea_key_t *key, const uint8_t raw[TEA_KEY_LEN])
{
    uint8_t i;

    if ((key == NULL) || (raw == NULL)) {
        return;
    }
    for (i = 0u; i < 4u; i++) {
        key->words[i] = tea_load_be32(&raw[i * 4u]);
    }
}

void ble_tea_key_export(const ble_tea_key_t *key, uint8_t raw[TEA_KEY_LEN])
{
    uint8_t i;

    if ((key == NULL) || (raw == NULL)) {
        return;
    }
    for (i = 0u; i < 4u; i++) {
        tea_store_be32(&raw[i * 4u], key->words[i]);
    }
}

void ble_tea_encrypt_block(const ble_tea_key_t *key, uint8_t block[TEA_BLOCK_LEN])
{
    uint32_t v0;
    uint32_t v1;
    uint32_t sum = 0u;
    uint32_t i;

    if ((key == NULL) || (block == NULL)) {
        return;
    }
    v0 = tea_load_be32(&block[0]);
    v1 = tea_load_be32(&block[4]);

    for (i = 0u; i < TEA_ROUNDS; i++) {
        sum += TEA_DELTA;
        v0 += (((v1 << TEA_SHIFT_LEFT) ^ (v1 >> TEA_SHIFT_RIGHT)) + v1) ^
              (sum + key->words[sum & 3u]);
        v1 += (((v0 << TEA_SHIFT_LEFT) ^ (v0 >> TEA_SHIFT_RIGHT)) + v0) ^
              (sum + key->words[(sum >> TEA_SUM_KEY_SHIFT) & 3u]);
    }

    tea_store_be32(&block[0], v0);
    tea_store_be32(&block[4], v1);
}

void ble_tea_decrypt_block(const ble_tea_key_t *key, uint8_t block[TEA_BLOCK_LEN])
{
    uint32_t v0;
    uint32_t v1;
    uint32_t sum;
    uint32_t i;

    if ((key == NULL) || (block == NULL)) {
        return;
    }
    v0 = tea_load_be32(&block[0]);
    v1 = tea_load_be32(&block[4]);
    sum = TEA_DELTA * TEA_ROUNDS;

    for (i = 0u; i < TEA_ROUNDS; i++) {
        v1 -= (((v0 << TEA_SHIFT_LEFT) ^ (v0 >> TEA_SHIFT_RIGHT)) + v0) ^
              (sum + key->words[(sum >> TEA_SUM_KEY_SHIFT) & 3u]);
        v0 -= (((v1 << TEA_SHIFT_LEFT) ^ (v1 >> TEA_SHIFT_RIGHT)) + v1) ^
              (sum + key->words[sum & 3u]);
        sum -= TEA_DELTA;
    }

    tea_store_be32(&block[0], v0);
    tea_store_be32(&block[4], v1);
}

static int tea_crypt(const ble_tea_key_t *key, uint8_t *buf, size_t len, bool encrypt)
{
    size_t off;

    if ((key == NULL) || (buf == NULL)) {
        return PROTO_ERR_ARG;
    }
    if ((len == 0u) || ((len % TEA_BLOCK_LEN) != 0u)) {
        return PROTO_ERR_LENGTH;
    }
    for (off = 0u; off < len; off += TEA_BLOCK_LEN) {
        if (encrypt) {
            ble_tea_encrypt_block(key, &buf[off]);
        } else {
            ble_tea_decrypt_block(key, &buf[off]);
        }
    }
    return (int)len;
}

int ble_tea_encrypt(const ble_tea_key_t *key, uint8_t *buf, size_t len)
{
    return tea_crypt(key, buf, len, true);
}

int ble_tea_decrypt(const ble_tea_key_t *key, uint8_t *buf, size_t len)
{
    return tea_crypt(key, buf, len, false);
}
