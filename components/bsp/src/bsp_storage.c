/**
 * @file    bsp_storage.c
 * @brief   NVS 存储实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "bsp_storage.h"

#include "nvs.h"
#include "nvs_flash.h"

#include "board_config.h"
#include "bsp_log.h"

#define TAG             "bsp_storage"

static bool s_ready = false;

int bsp_storage_init(void)
{
    esp_err_t err = nvs_flash_init();

    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        /* 分区被截断或版本升级，擦除后重建；失败则上报调用方 */
        err = nvs_flash_erase();
        if (err != ESP_OK) {
            BSP_LOGE(TAG, "nvs erase failed: %d", (int)err);
            return BSP_STORAGE_ERR_IO;
        }
        err = nvs_flash_init();
    }
    if (err != ESP_OK) {
        BSP_LOGE(TAG, "nvs init failed: %d", (int)err);
        return BSP_STORAGE_ERR_IO;
    }
    s_ready = true;
    return BSP_STORAGE_OK;
}

int bsp_storage_write(const char *key, const void *data, size_t len)
{
    nvs_handle_t handle;
    esp_err_t err;

    if ((!s_ready) || (key == NULL) || ((data == NULL) && (len > 0u))) {
        return BSP_STORAGE_ERR_INVALID;
    }
    err = nvs_open(BOARD_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return BSP_STORAGE_ERR_IO;
    }
    err = nvs_set_blob(handle, key, data, len);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    if (err != ESP_OK) {
        BSP_LOGE(TAG, "write %s failed: %d", key, (int)err);
        return BSP_STORAGE_ERR_IO;
    }
    return BSP_STORAGE_OK;
}

int bsp_storage_read(const char *key, void *buf, size_t cap, size_t *out_len)
{
    nvs_handle_t handle;
    esp_err_t err;
    size_t need = cap;

    if ((!s_ready) || (key == NULL) || (buf == NULL) || (out_len == NULL)) {
        return BSP_STORAGE_ERR_INVALID;
    }
    err = nvs_open(BOARD_NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return BSP_STORAGE_ERR_NOT_FOUND;
    }
    if (err != ESP_OK) {
        return BSP_STORAGE_ERR_IO;
    }
    err = nvs_get_blob(handle, key, buf, &need);
    nvs_close(handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return BSP_STORAGE_ERR_NOT_FOUND;
    }
    if (err == ESP_ERR_NVS_INVALID_LENGTH) {
        return BSP_STORAGE_ERR_NO_SPACE;
    }
    if (err != ESP_OK) {
        return BSP_STORAGE_ERR_IO;
    }
    *out_len = need;
    return BSP_STORAGE_OK;
}

int bsp_storage_erase(const char *key)
{
    nvs_handle_t handle;
    esp_err_t err;

    if ((!s_ready) || (key == NULL)) {
        return BSP_STORAGE_ERR_INVALID;
    }
    err = nvs_open(BOARD_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return BSP_STORAGE_ERR_IO;
    }
    err = nvs_erase_key(handle, key);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        nvs_close(handle);
        return BSP_STORAGE_OK;
    }
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return (err == ESP_OK) ? BSP_STORAGE_OK : BSP_STORAGE_ERR_IO;
}

int bsp_storage_erase_all(void)
{
    nvs_handle_t handle;
    esp_err_t err;

    if (!s_ready) {
        return BSP_STORAGE_ERR_INVALID;
    }
    err = nvs_open(BOARD_NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        return BSP_STORAGE_ERR_IO;
    }
    err = nvs_erase_all(handle);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return (err == ESP_OK) ? BSP_STORAGE_OK : BSP_STORAGE_ERR_IO;
}
