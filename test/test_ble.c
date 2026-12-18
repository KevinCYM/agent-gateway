/**
 * @file    test_ble.c
 * @brief   BLE 帧、数据块、广播、Beacon、TEA、Mesh 载荷单测。
 * @author  固件工程师
 * @version 0.1.0
 */
#include <string.h>

#include "ble_ad.h"
#include "ble_adv.h"
#include "ble_frame.h"
#include "ble_tea.h"
#include "mesh_proto.h"
#include "test_util.h"

#define TEST_DPID_RAIN_LEVEL    0x04011019u

TEST_CASE(tc_ble_frame_decode_doc_log)
{
    /* MESH 网关文档日志：EB 00 FF..FF 0A 8D 03 86 00 00（密钥同步的加密确认帧） */
    const uint8_t raw[] = {0xEBu, 0x00u, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu,
                           0xFFu, 0xFFu, 0x0Au, 0x8Du, 0x03u, 0x86u, 0x00u, 0x00u};
    ble_frame_t f;
    ble_block_t blk;
    int n;

    n = ble_frame_decode(raw, sizeof(raw), &f);
    TEST_ASSERT_EQ(16, n);
    TEST_ASSERT_EQ(BLE_HDR_RET, f.header);
    TEST_ASSERT_EQ(0, f.msg_id);
    TEST_ASSERT_EQ(0xFFFFFFFFu, f.src_id);
    TEST_ASSERT_EQ(0xFFFFFFFFu, f.dst_id);
    TEST_ASSERT_EQ(0x0A, f.dev_type);
    TEST_ASSERT_EQ(BLE_CMD_MES_KEY, f.cmd);
    TEST_ASSERT_EQ(3, f.data_len);
    TEST_ASSERT(ble_block_find(f.data, f.data_len, BLE_BLK_STA_ERR, &blk));
    TEST_ASSERT_EQ(2, blk.len);
    TEST_ASSERT_EQ(0x0000, proto_get_u16_le(blk.data));
}

TEST_CASE(tc_ble_frame_encode_roundtrip)
{
    uint8_t buf[BLE_FRAME_TOTAL_MAX];
    uint8_t data[2] = {0x86u, 0x00u};
    ble_frame_t f;
    ble_frame_t out;
    int n;

    ble_frame_init(&f, BLE_HDR_SET, 7u, BLE_ID_GATEWAY, BLE_ID_APP, BLE_DEV_GATEWAY,
                   BLE_CMD_QUERY_ATTRIB);
    f.data_len = (uint16_t)sizeof(data);
    f.data = data;

    n = ble_frame_encode(buf, sizeof(buf), &f);
    TEST_ASSERT_EQ(BLE_FRAME_HDR_LEN + 2, n);
    TEST_ASSERT_EQ(BLE_HDR_SET, buf[0]);
    TEST_ASSERT_EQ(7u, buf[1]);
    TEST_ASSERT_EQ(0xFCu, buf[2]);   /* 网关 ID 小端 */

    TEST_ASSERT_EQ(n, ble_frame_decode(buf, (size_t)n, &out));
    TEST_ASSERT_EQ(BLE_HDR_SET, out.header);
    TEST_ASSERT_EQ(7, out.msg_id);
    TEST_ASSERT_EQ(BLE_ID_GATEWAY, out.src_id);
    TEST_ASSERT_EQ(BLE_ID_APP, out.dst_id);
    TEST_ASSERT_EQ(BLE_DEV_GATEWAY, out.dev_type);
    TEST_ASSERT_EQ(BLE_CMD_QUERY_ATTRIB, out.cmd);
    TEST_ASSERT_EQ(2, out.data_len);
}

TEST_CASE(tc_ble_frame_rejects_bad_input)
{
    uint8_t good[BLE_FRAME_HDR_LEN] = {0xEAu, 0x01u, 0, 0, 0, 0, 0, 0, 0, 0, 0x02u, 0x02u, 0x00u};
    ble_frame_t f;

    TEST_ASSERT_EQ(PROTO_ERR_ARG, ble_frame_decode(NULL, 16u, &f));
    TEST_ASSERT_EQ(PROTO_ERR_SHORT, ble_frame_decode(good, 5u, &f));

    good[0] = 0x11u;
    TEST_ASSERT_EQ(PROTO_ERR_HEADER, ble_frame_decode(good, sizeof(good), &f));

    good[0] = 0xEAu;
    good[12] = 0x20u;   /* 声明 32 字节但实际没有 */
    TEST_ASSERT_EQ(PROTO_ERR_LENGTH, ble_frame_decode(good, sizeof(good), &f));
}

TEST_CASE(tc_ble_block_var_len_field)
{
    /* 文档示例：0x57 09 "embedded\0" + 0x58 08 "aa123456" */
    const uint8_t data[] = {0x57u, 0x09u, 'e',  'm',  'b',  'e',  'd',  'd',  'e',
                            'd',  0x00u, 0x58u, 0x08u, 'a',  'a',  '1',  '2',  '3',
                            '4',  '5',  '6'};
    ble_block_t blk;
    uint16_t off = 0u;

    TEST_ASSERT_EQ(1, ble_block_next(data, (uint16_t)sizeof(data), &off, &blk));
    TEST_ASSERT_EQ(BLE_BLK_CFG_SSID, blk.type);
    TEST_ASSERT_EQ(9, blk.len);
    TEST_ASSERT_EQ(0, memcmp(blk.data, "embedded\0", 9u));

    TEST_ASSERT_EQ(1, ble_block_next(data, (uint16_t)sizeof(data), &off, &blk));
    TEST_ASSERT_EQ(BLE_BLK_CFG_WIFIPWD, blk.type);
    TEST_ASSERT_EQ(8, blk.len);
    TEST_ASSERT_EQ(0, memcmp(blk.data, "aa123456", 8u));

    TEST_ASSERT_EQ(0, ble_block_next(data, (uint16_t)sizeof(data), &off, &blk));
}

TEST_CASE(tc_ble_block_encode_fixed_and_var)
{
    uint8_t buf[32];
    uint8_t mac[6] = {0xECu, 0xCAu, 0xA5u, 0x5Au, 0x21u, 0x30u};
    int n;

    n = ble_block_encode(buf, sizeof(buf), BLE_BLK_ATTR_MAC, mac, 6u);
    TEST_ASSERT_EQ(7, n);
    TEST_ASSERT_EQ(BLE_BLK_ATTR_MAC, buf[0]);
    TEST_ASSERT_EQ(0, memcmp(&buf[1], mac, 6u));

    /* 固定长度块长度不符应报错 */
    TEST_ASSERT_EQ(PROTO_ERR_LENGTH, ble_block_encode(buf, sizeof(buf), BLE_BLK_ATTR_MAC, mac, 4u));

    n = ble_block_encode(buf, sizeof(buf), BLE_BLK_CFG_SSID, "embedded\0", 9u);
    TEST_ASSERT_EQ(11, n);
    TEST_ASSERT_EQ(9, buf[1]);
}

TEST_CASE(tc_ble_ad_find_fields)
{
    /* AD：完整名 EVECCA + 制造商数据 */
    const uint8_t ad[] = {0x07u, 0x09u, 'E',  'V',  'E',  'C',  'C',  'A',  0x0Cu,
                          0xFFu, 0xE5u, 0x02u, 0x01u, 0x34u, 0x00u, 0xECu, 0xCAu,
                          0xA5u, 0x5Au, 0x21u, 0x30u};
    const uint8_t *payload = NULL;
    size_t len = 0u;

    TEST_ASSERT(ble_ad_name_is_evecca(ad, sizeof(ad)));
    /* 返回的是完整制造商数据（含 2 字节企业 ID），调用方需自行剥掉 */
    TEST_ASSERT(ble_ad_find(ad, sizeof(ad), BLE_AD_TYPE_MFG_DATA, &payload, &len));
    TEST_ASSERT_EQ(11, len);
    TEST_ASSERT_EQ(0xE5, payload[0]);
    TEST_ASSERT_EQ(0x02, payload[1]);
    TEST_ASSERT_EQ(0x01, payload[2]);
}

TEST_CASE(tc_ble_evecca_adv_join_mode)
{
    /* 文档示例：0x013400ECCAA55A2130 -> 入网广播，model 0x0034，MAC EC:CA:A5:5A:21:30 */
    const uint8_t mfg[BLE_EVECCA_MFG_LEN] = {0x01u, 0x34u, 0x00u, 0xECu, 0xCAu,
                                             0xA5u, 0x5Au, 0x21u, 0x30u};
    ble_evecca_adv_t adv;

    TEST_ASSERT_EQ(PROTO_OK, ble_evecca_adv_parse(mfg, sizeof(mfg), &adv));
    TEST_ASSERT_EQ(BLE_ADV_STATE_JOINING, adv.state);
    TEST_ASSERT_EQ(0x0034, adv.model);
    TEST_ASSERT_EQ(0x0034, adv.model_eff);
    TEST_ASSERT(!adv.has_status);
    TEST_ASSERT_EQ(0xEC, adv.mac[0]);
    TEST_ASSERT_EQ(0x30, adv.mac[5]);
}

TEST_CASE(tc_ble_evecca_adv_status_broadcast)
{
    /* 雨水 3/3S 状态广播：state=0x07，model 低字节 0x99，状态 0x01 有雨 */
    const uint8_t mfg[BLE_EVECCA_MFG_LEN] = {0x07u, 0x99u, 0x01u, 0xECu, 0xCAu,
                                             0xA5u, 0x5Au, 0x21u, 0x30u};
    ble_evecca_adv_t adv;

    TEST_ASSERT_EQ(PROTO_OK, ble_evecca_adv_parse(mfg, sizeof(mfg), &adv));
    TEST_ASSERT_EQ(BLE_ADV_STATE_STATUS, adv.state);
    TEST_ASSERT(adv.has_status);
    TEST_ASSERT_EQ(0x01, adv.status);
    TEST_ASSERT_EQ(0x99, adv.model_eff);
}

TEST_CASE(tc_beacon_adv_parse_sections)
{
    uint8_t mfg[16];
    ble_beacon_adv_t adv;

    mfg[0] = BEACON_DEV_STA_BEACON;
    proto_put_u16_le(&mfg[1], 317u);                    /* Product ID */
    proto_put_u16_le(&mfg[3], BEACON_FC_MAC_INC | BEACON_FC_OBJ_INC);
    mfg[5] = 0x42u;                                     /* Frame Counter */
    (void)memcpy(&mfg[6], "\xEC\xCA\xA5\x5A\x21\x30", 6u);
    mfg[12] = 0xAAu;                                    /* Object 首字节 */

    TEST_ASSERT_EQ(PROTO_OK, ble_beacon_adv_parse(mfg, 13u, &adv));
    TEST_ASSERT_EQ(317, adv.product_id);
    TEST_ASSERT_EQ(0x42, adv.frame_counter);
    TEST_ASSERT(adv.has_mac);
    TEST_ASSERT_EQ(0xEC, adv.mac[0]);
    TEST_ASSERT(adv.has_object);
    TEST_ASSERT_EQ(1, adv.object_len);
    TEST_ASSERT_EQ(0xAA, adv.object[0]);

    /* 状态字节不是 8 -> 不是 beacon 广播 */
    mfg[0] = 0x07u;
    TEST_ASSERT_EQ(PROTO_ERR_HEADER, ble_beacon_adv_parse(mfg, 13u, &adv));
}

TEST_CASE(tc_ble_beacon_object_crc)
{
    uint8_t obj[16];
    beacon_object_t out;
    size_t len;
    uint16_t crc;

    obj[0] = 0x21u;                                     /* TID */
    proto_put_u32_le(&obj[1], TEST_DPID_RAIN_LEVEL);
    obj[5] = 0x01u;                                     /* Type */
    obj[6] = 0x01u;                                     /* Len */
    obj[7] = 0x02u;                                     /* Value = 2 */
    len = 8u;
    crc = ble_crc16(obj, len);
    proto_put_u16_le(&obj[len], crc);
    len += 2u;

    TEST_ASSERT_EQ(PROTO_OK, ble_beacon_object_parse(obj, len, &out));
    TEST_ASSERT_EQ(0x21, out.tid);
    TEST_ASSERT_EQ(TEST_DPID_RAIN_LEVEL, out.dpid);
    TEST_ASSERT_EQ(1, out.len);
    TEST_ASSERT_EQ(2, out.value[0]);

    obj[7] = 0x03u;                                     /* 篡改数值，CRC 必须失配 */
    TEST_ASSERT_EQ(PROTO_ERR_CRC, ble_beacon_object_parse(obj, len, &out));
}

TEST_CASE(tc_ble_tea_family_id_dynamic_key)
{
    /* 文档 4.2.2 示例：FamilyID -> 动态密钥 hHd6030D */
    ble_tea_key_t key;
    uint8_t raw[TEA_KEY_LEN];

    TEST_ASSERT_EQ(PROTO_OK, ble_tea_key_from_family_id("h28lH806dZou65B20n7W3EFw0OpKDE6u", &key));
    ble_tea_key_export(&key, raw);
    TEST_ASSERT_EQ(0x35, raw[0]);
    TEST_ASSERT_EQ(0xB7, raw[1]);
    TEST_ASSERT_EQ('h', raw[4]);
    TEST_ASSERT_EQ('H', raw[5]);
    TEST_ASSERT_EQ('d', raw[6]);
    TEST_ASSERT_EQ('6', raw[7]);
    TEST_ASSERT_EQ('0', raw[8]);
    TEST_ASSERT_EQ('3', raw[9]);
    TEST_ASSERT_EQ('0', raw[10]);
    TEST_ASSERT_EQ('D', raw[11]);
    TEST_ASSERT_EQ(0xA6, raw[12]);
    TEST_ASSERT_EQ(0xE2, raw[15]);
}

TEST_CASE(tc_ble_tea_family_id_length_check)
{
    ble_tea_key_t key;

    TEST_ASSERT_EQ(PROTO_ERR_RANGE, ble_tea_key_from_family_id("tooshort", &key));
}

TEST_CASE(tc_ble_tea_roundtrip)
{
    ble_tea_key_t key;
    uint8_t block[TEA_BLOCK_LEN] = {0xEBu, 0x00u, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu, 0xFFu};
    uint8_t saved[TEA_BLOCK_LEN];

    (void)memcpy(saved, block, sizeof(block));
    ble_tea_key_init(&key);
    ble_tea_encrypt_block(&key, block);
    TEST_ASSERT(memcmp(saved, block, sizeof(block)) != 0);
    ble_tea_decrypt_block(&key, block);
    TEST_ASSERT_EQ(0, memcmp(saved, block, sizeof(block)));
}

TEST_CASE(tc_ble_tea_length_check)
{
    ble_tea_key_t key;
    uint8_t buf[13] = {0};

    ble_tea_key_init(&key);
    TEST_ASSERT_EQ(PROTO_ERR_LENGTH, ble_tea_encrypt(&key, buf, sizeof(buf)));
}

TEST_CASE(tc_mesh_payload_roundtrip)
{
    mesh_attr_msg_t msg;
    mesh_attr_msg_t out;
    uint8_t buf[MESH_PAYLOAD_MAX];
    int n;

    (void)memset(&msg, 0, sizeof(msg));
    msg.tid = 0x05u;
    msg.attr_type = 0x8353u;
    msg.data[0] = 0x03u;
    msg.data_len = 1u;

    n = mesh_payload_encode(buf, sizeof(buf), &msg);
    TEST_ASSERT_EQ(4, n);
    TEST_ASSERT_EQ(0x05, buf[0]);
    TEST_ASSERT_EQ(0x53, buf[1]);
    TEST_ASSERT_EQ(0x83, buf[2]);
    TEST_ASSERT_EQ(0x03, buf[3]);

    TEST_ASSERT_EQ(n, mesh_payload_decode(buf, (size_t)n, &out));
    TEST_ASSERT_EQ(0x05, out.tid);
    TEST_ASSERT_EQ(0x8353, out.attr_type);
    TEST_ASSERT_EQ(1, out.data_len);
    TEST_ASSERT_EQ(3, out.data[0]);
}

TEST_CASE(tc_mesh_payload_limits)
{
    mesh_attr_msg_t msg;
    uint8_t buf[MESH_PAYLOAD_MAX];
    mesh_attr_msg_t out;

    (void)memset(&msg, 0, sizeof(msg));
    msg.data_len = MESH_ATTR_DATA_MAX;

    TEST_ASSERT_EQ(MESH_PAYLOAD_MAX, mesh_payload_encode(buf, sizeof(buf), &msg));

    TEST_ASSERT_EQ(PROTO_ERR_SHORT, mesh_payload_decode(buf, 2u, &out));
    TEST_ASSERT_EQ(PROTO_ERR_LENGTH, mesh_payload_decode(buf, MESH_PAYLOAD_MAX + 1u, &out));
}

TEST_CASE(tc_mesh_opcode_helpers)
{
    TEST_ASSERT_EQ(0xD002E5u, mesh_opcode_full(MESH_OP_GET_STATE));
    TEST_ASSERT_EQ(0xD702E5u, mesh_opcode_full(MESH_OP_GET_STATE_STATUS));
    TEST_ASSERT(mesh_op_is_device_tx(MESH_OP_NOTIFY));
    TEST_ASSERT(mesh_op_is_device_tx(MESH_OP_NOTIFY_UNACK));
    TEST_ASSERT(mesh_op_is_gateway_tx(MESH_OP_SET_STATE));
    TEST_ASSERT(!mesh_op_is_gateway_tx(MESH_OP_NOTIFY));
}

void test_ble_register(void)
{
    TEST_REGISTER(tc_ble_frame_decode_doc_log);
    TEST_REGISTER(tc_ble_frame_encode_roundtrip);
    TEST_REGISTER(tc_ble_frame_rejects_bad_input);
    TEST_REGISTER(tc_ble_block_var_len_field);
    TEST_REGISTER(tc_ble_block_encode_fixed_and_var);
    TEST_REGISTER(tc_ble_ad_find_fields);
    TEST_REGISTER(tc_ble_evecca_adv_join_mode);
    TEST_REGISTER(tc_ble_evecca_adv_status_broadcast);
    TEST_REGISTER(tc_beacon_adv_parse_sections);
    TEST_REGISTER(tc_ble_beacon_object_crc);
    TEST_REGISTER(tc_ble_tea_family_id_dynamic_key);
    TEST_REGISTER(tc_ble_tea_family_id_length_check);
    TEST_REGISTER(tc_ble_tea_roundtrip);
    TEST_REGISTER(tc_ble_tea_length_check);
    TEST_REGISTER(tc_mesh_payload_roundtrip);
    TEST_REGISTER(tc_mesh_payload_limits);
    TEST_REGISTER(tc_mesh_opcode_helpers);
}
