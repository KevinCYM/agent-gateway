/**
 * @file    test_dp.c
 * @brief   DPID 转换框架与 DP 桥接单测。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <string.h>

#include "dp_map_config.h"
#include "dpid.h"
#include "mqtt_proto.h"
#include "svc_dp.h"
#include "test_util.h"

#define DPID_RAIN_LEVEL     0x04011019u
#define DPID_VERSION        0x04010002u
#define DPID_UPGRADE        0x04010008u
#define DPID_LEVEL_SYNC     0x0401102Bu

TEST_CASE(tc_dpid_default_rule)
{
    uint32_t dpid = 0u;
    uint16_t attr = 0u;

    dp_table_bind(dp_map_config_table());

    TEST_ASSERT(dp_attr_to_dpid(0x1019u, &dpid));
    TEST_ASSERT_EQ(DPID_RAIN_LEVEL, dpid);

    TEST_ASSERT(dp_dpid_to_attr(DPID_RAIN_LEVEL, &attr));
    TEST_ASSERT_EQ(0x1019, attr);

    /* 高 16 位不参与换算，只取低两字节 */
    TEST_ASSERT(dp_dpid_to_attr(0xDEADBEEFu, &attr));
    TEST_ASSERT_EQ(0xBEEF, attr);

    TEST_ASSERT(!dp_dpid_to_attr(0u, &attr));
}

TEST_CASE(tc_dpid_lookup_meta)
{
    dp_meta_t meta;

    dp_table_bind(dp_map_config_table());

    TEST_ASSERT(dp_lookup_attr(0x1019u, &meta));
    TEST_ASSERT_EQ(DPID_RAIN_LEVEL, meta.dpid);
    TEST_ASSERT_EQ(DP_VAL_U8, meta.val_type);
    TEST_ASSERT(meta.perm & DP_PERM_READ);
    TEST_ASSERT(meta.perm & DP_PERM_PUSH);
    TEST_ASSERT(!(meta.perm & DP_PERM_WRITE));

    TEST_ASSERT(dp_lookup_dpid(DPID_UPGRADE, &meta));
    TEST_ASSERT_EQ(0x0008, meta.attr_type);
    TEST_ASSERT(meta.perm & DP_PERM_WRITE);
}

TEST_CASE(tc_dpid_unknown_fallback)
{
    dp_meta_t meta;
    uint32_t dpid = 0u;

    dp_table_bind(dp_map_config_table());

    /* 未登记的功能点仍能按默认规则换算，保证向前兼容 */
    TEST_ASSERT(dp_attr_to_dpid(0x7777u, &dpid));
    TEST_ASSERT_EQ(0x04017777u, dpid);
    TEST_ASSERT(dp_lookup_attr(0x7777u, &meta));
    TEST_ASSERT_EQ(DP_VAL_U32, meta.val_type);
}

TEST_CASE(tc_dpid_exception_value_map)
{
    dp_meta_t meta;

    dp_table_bind(dp_map_config_table());

    /* 0x102B：设备侧 100/101 -> 云端 0/1 */
    TEST_ASSERT_EQ(0, dp_value_to_cloud(0x102Bu, 100));
    TEST_ASSERT_EQ(1, dp_value_to_cloud(0x102Bu, 101));
    TEST_ASSERT_EQ(7, dp_value_to_cloud(0x102Bu, 7));      /* 未命中保留原值 */

    TEST_ASSERT_EQ(100, dp_value_from_cloud(0x102Bu, 0));
    TEST_ASSERT_EQ(101, dp_value_from_cloud(0x102Bu, 1));

    /* 无映射的功能点原样返回 */
    TEST_ASSERT_EQ(2, dp_value_to_cloud(0x1019u, 2));

    TEST_ASSERT(dp_lookup_dpid(DPID_LEVEL_SYNC, &meta));
    TEST_ASSERT_EQ(0x102B, meta.attr_type);
}

TEST_CASE(tc_dpid_value_codec)
{
    uint8_t buf[DP_VALUE_BUF_MAX];
    int32_t out = 0;

    TEST_ASSERT_EQ(1, dp_value_encode(DP_VAL_U8, 0xAB, buf, sizeof(buf)));
    TEST_ASSERT_EQ(0xAB, buf[0]);

    TEST_ASSERT_EQ(2, dp_value_encode(DP_VAL_U16, 300, buf, sizeof(buf)));
    TEST_ASSERT_EQ(0x2C, buf[0]);
    TEST_ASSERT_EQ(0x01, buf[1]);
    TEST_ASSERT(dp_value_decode(buf, 2u, DP_VAL_U16, &out));
    TEST_ASSERT_EQ(300, out);

    TEST_ASSERT_EQ(4, dp_value_encode(DP_VAL_U32, 0x12345678, buf, sizeof(buf)));
    TEST_ASSERT_EQ(0x78, buf[0]);
    TEST_ASSERT(dp_value_decode(buf, 4u, DP_VAL_U32, &out));
    TEST_ASSERT_EQ(0x12345678, out);

    TEST_ASSERT_EQ(PROTO_ERR_UNSUPPORTED, dp_value_encode(DP_VAL_RAW, 1, buf, sizeof(buf)));
    TEST_ASSERT(!dp_value_decode(buf, 1u, DP_VAL_U16, &out));
}

TEST_CASE(tc_svc_dp_uplink)
{
    mesh_attr_msg_t msg;
    mqtt_param_t p;

    dp_table_bind(dp_map_config_table());

    (void)memset(&msg, 0, sizeof(msg));
    msg.tid = 1u;
    msg.attr_type = 0x1019u;
    msg.data[0] = 0x02u;
    msg.data_len = 1u;

    TEST_ASSERT_EQ(PROTO_OK, svc_dp_from_uplink(12064662u, &msg, &p));
    TEST_ASSERT_EQ(12064662, p.did);
    TEST_ASSERT_EQ(DPID_RAIN_LEVEL, p.dpid);
    TEST_ASSERT_EQ(0x1019, p.attr_type);
    TEST_ASSERT_EQ(2, p.value);
    TEST_ASSERT_EQ(MQTT_KEY_ATTR_TYPE, p.key_style);
}

TEST_CASE(tc_svc_dp_downlink)
{
    mqtt_param_t p;
    mesh_attr_msg_t msg;

    dp_table_bind(dp_map_config_table());

    (void)memset(&p, 0, sizeof(p));
    p.did = 12064662u;
    p.dpid = DPID_UPGRADE;
    p.value = 1;

    TEST_ASSERT_EQ(PROTO_OK, svc_dp_to_downlink(&p, 0x09u, &msg));
    TEST_ASSERT_EQ(0x09, msg.tid);
    TEST_ASSERT_EQ(0x0008, msg.attr_type);
    TEST_ASSERT_EQ(1, msg.data_len);
    TEST_ASSERT_EQ(1, msg.data[0]);
}

TEST_CASE(tc_svc_dp_downlink_permission)
{
    mqtt_param_t p;
    mesh_attr_msg_t msg;

    dp_table_bind(dp_map_config_table());

    /* 0x1002 版本号只有读/推送权限，不允许下发 */
    (void)memset(&p, 0, sizeof(p));
    p.did = 1u;
    p.dpid = DPID_VERSION;
    p.value = 1;
    TEST_ASSERT_EQ(PROTO_ERR_UNSUPPORTED, svc_dp_to_downlink(&p, 1u, &msg));

    /* 字符串类功能点不走属性载荷 */
    p.dpid = DPID_UPGRADE;
    p.value_is_string = true;
    TEST_ASSERT_EQ(PROTO_ERR_UNSUPPORTED, svc_dp_to_downlink(&p, 1u, &msg));
}

TEST_CASE(tc_svc_dp_beacon_object)
{
    beacon_object_t obj;
    mqtt_param_t p;

    dp_table_bind(dp_map_config_table());

    (void)memset(&obj, 0, sizeof(obj));
    obj.tid = 3u;
    obj.dpid = DPID_RAIN_LEVEL;
    obj.type = 0x01u;
    obj.len = 1u;
    obj.value[0] = 3u;

    TEST_ASSERT_EQ(PROTO_OK, svc_dp_from_beacon(789u, &obj, &p));
    TEST_ASSERT_EQ(789, p.did);
    TEST_ASSERT_EQ(DPID_RAIN_LEVEL, p.dpid);
    TEST_ASSERT_EQ(0x1019, p.attr_type);
    TEST_ASSERT_EQ(3, p.value);
}

void test_dp_register(void)
{
    TEST_REGISTER(tc_dpid_default_rule);
    TEST_REGISTER(tc_dpid_lookup_meta);
    TEST_REGISTER(tc_dpid_unknown_fallback);
    TEST_REGISTER(tc_dpid_exception_value_map);
    TEST_REGISTER(tc_dpid_value_codec);
    TEST_REGISTER(tc_svc_dp_uplink);
    TEST_REGISTER(tc_svc_dp_downlink);
    TEST_REGISTER(tc_svc_dp_downlink_permission);
    TEST_REGISTER(tc_svc_dp_beacon_object);
}
