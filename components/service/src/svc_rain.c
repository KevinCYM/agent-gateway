/**
 * @file    svc_rain.c
 * @brief   雨水传感器接入实现。
 * @author  固件工程师
 * @version 0.1.0
 */
#include "svc_rain.h"

#include "board_config.h"

#define RAIN_STATUS_LEVEL_UNKNOWN   0xFFu

/* 雨水 3/3S 状态广播取值 */
#define RAIN3_STATUS_NONE           0x00u
#define RAIN3_STATUS_RAIN           0x01u

/* 雨水 4 系列状态广播取值 */
#define RAIN4_STATUS_NONE           0x64u
#define RAIN4_STATUS_LIGHT          0x65u
#define RAIN4_STATUS_MIDDLE         0x66u
#define RAIN4_STATUS_HEAVY          0x67u

#define RAIN_SYNC_NONE              100
#define RAIN_SYNC_RAIN              101

void rain_init(rain_sensor_t *s, uint32_t did, uint16_t model, const uint8_t mac[6])
{
    if (s == NULL) {
        return;
    }
    (void)memset(s, 0, sizeof(*s));
    s->did = did;
    s->model = model;
    if (mac != NULL) {
        (void)memcpy(s->mac, mac, sizeof(s->mac));
    }
    s->rain_level = RAIN_LEVEL_NONE;
    s->online = true;
}

uint8_t rain_level_from_status(uint16_t model, uint8_t status)
{
    if ((model == RAIN_MODEL_RAIN3) || (model == RAIN_MODEL_RAIN3_ADV)) {
        switch (status) {
            case RAIN3_STATUS_NONE:
                return RAIN_LEVEL_NONE;
            case RAIN3_STATUS_RAIN:
                /* 3/3S 只有"有雨/无雨"两态，按小雨上报，避免与 4 系列语义混淆 */
                return RAIN_LEVEL_LIGHT;
            default:
                return RAIN_STATUS_LEVEL_UNKNOWN;
        }
    }
    switch (status) {
        case RAIN4_STATUS_NONE:
            return RAIN_LEVEL_NONE;
        case RAIN4_STATUS_LIGHT:
            return RAIN_LEVEL_LIGHT;
        case RAIN4_STATUS_MIDDLE:
            return RAIN_LEVEL_MIDDLE;
        case RAIN4_STATUS_HEAVY:
            return RAIN_LEVEL_HEAVY;
        default:
            return RAIN_STATUS_LEVEL_UNKNOWN;
    }
}

int32_t rain_level_to_sync_code(uint8_t level)
{
    return (level == RAIN_LEVEL_NONE) ? RAIN_SYNC_NONE : RAIN_SYNC_RAIN;
}

bool rain_on_status_broadcast(rain_sensor_t *s, uint8_t status, uint32_t now_ms)
{
    uint8_t level;

    if (s == NULL) {
        return false;
    }
    level = rain_level_from_status(s->model, status);
    if (level == RAIN_STATUS_LEVEL_UNKNOWN) {
        return false;
    }

    s->last_rx_ms = now_ms;
    s->online = true;
    if (level == s->rain_level) {
        return false;
    }
    s->rain_level = level;
    s->dirty = true;
    return true;
}

int rain_on_beacon_object(rain_sensor_t *s, const beacon_object_t *obj, uint32_t now_ms)
{
    int32_t value = 0;
    bool changed = false;

    if ((s == NULL) || (obj == NULL)) {
        return PROTO_ERR_ARG;
    }
    if ((obj->len == 0u) || (obj->len > 4u)) {
        return PROTO_ERR_LENGTH;
    }
    /* Object 内数值为小端 */
    {
        uint8_t i;
        for (i = 0u; i < obj->len; i++) {
            value |= (int32_t)((uint32_t)obj->value[i] << (8u * i));
        }
    }

    switch (obj->dpid) {
        case RAIN_DP_LEVEL:
            if ((value < 0) || (value > (int32_t)RAIN_LEVEL_MAX)) {
                return PROTO_ERR_RANGE;
            }
            if ((uint8_t)value != s->rain_level) {
                s->rain_level = (uint8_t)value;
                changed = true;
            }
            break;
        case RAIN_DP_RAW_MM:
            if (value < 0) {
                return PROTO_ERR_RANGE;
            }
            if ((uint32_t)value != s->rain_raw_mm) {
                s->rain_raw_mm = (uint32_t)value;
                changed = true;
            }
            break;
        case RAIN_DP_SUN:
            if ((value != 0) && (value != 1)) {
                return PROTO_ERR_RANGE;
            }
            if ((value != 0) != s->sun) {
                s->sun = (value != 0);
                changed = true;
            }
            break;
        default:
            return PROTO_ERR_NOT_FOUND;
    }

    s->last_rx_ms = now_ms;
    s->online = true;
    if (changed) {
        s->dirty = true;
    }
    return PROTO_OK;
}

bool rain_need_report(const rain_sensor_t *s, uint32_t now_ms)
{
    if (s == NULL) {
        return false;
    }
    if (s->dirty) {
        return true;
    }
    if ((uint32_t)(now_ms - s->last_report_ms) >= CFG_RAIN_KEEPALIVE_MS) {
        return true;
    }
    return false;
}

int rain_build_report(const rain_sensor_t *s, mqtt_param_t *out, uint16_t cap)
{
    uint16_t n = 0u;

    if ((s == NULL) || (out == NULL)) {
        return PROTO_ERR_ARG;
    }
    if (cap < 2u) {
        return PROTO_ERR_OVERFLOW;
    }

    (void)memset(&out[n], 0, sizeof(out[n]));
    out[n].did = s->did;
    out[n].dpid = RAIN_DP_LEVEL;
    out[n].attr_type = (uint16_t)(RAIN_DP_LEVEL & 0xFFFFu);
    out[n].value = (int32_t)s->rain_level;
    out[n].key_style = MQTT_KEY_ATTR_TYPE;
    n++;

    (void)memset(&out[n], 0, sizeof(out[n]));
    out[n].did = s->did;
    out[n].dpid = RAIN_DP_LEVEL_SYNC;
    out[n].attr_type = (uint16_t)(RAIN_DP_LEVEL_SYNC & 0xFFFFu);
    out[n].value = rain_level_to_sync_code(s->rain_level);
    out[n].key_style = MQTT_KEY_ATTR_TYPE;
    n++;

    if ((s->rain_raw_mm > 0u) && (n < cap)) {
        (void)memset(&out[n], 0, sizeof(out[n]));
        out[n].did = s->did;
        out[n].dpid = RAIN_DP_RAW_MM;
        out[n].attr_type = (uint16_t)(RAIN_DP_RAW_MM & 0xFFFFu);
        out[n].value = (int32_t)((s->rain_raw_mm > (uint32_t)INT32_MAX) ? INT32_MAX
                                                                        : s->rain_raw_mm);
        out[n].key_style = MQTT_KEY_ATTR_TYPE;
        n++;
    }
    if ((s->sun) && (n < cap)) {
        (void)memset(&out[n], 0, sizeof(out[n]));
        out[n].did = s->did;
        out[n].dpid = RAIN_DP_SUN;
        out[n].attr_type = (uint16_t)(RAIN_DP_SUN & 0xFFFFu);
        out[n].value = 1;
        out[n].key_style = MQTT_KEY_ATTR_TYPE;
        n++;
    }
    return (int)n;
}

void rain_mark_reported(rain_sensor_t *s, uint32_t now_ms)
{
    if (s == NULL) {
        return;
    }
    s->dirty = false;
    s->last_report_ms = now_ms;
}
