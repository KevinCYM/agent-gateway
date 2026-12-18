/**
 * @file    board_config.h
 * @brief   板级配置唯一入口。硬件相关参数全部集中在此，后续硬件到位只改本文件。
 * @note    当前所有引脚为占位值（BOARD_PIN_NC），不得据此投板。
 *          所有尺寸类常量后缀：_ms（毫秒）、_pct（百分比）、_mm（毫米）、_byte（字节）。
 * @author  固件工程师
 * @version 0.1.0
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <stddef.h>
#include <stdint.h>

/*==============================================================================
 * 1. 板卡标识
 *============================================================================*/
#define BOARD_ID_STR                "EVECCA-GW-P0"   /**< 工程板标识，占位 */
#define BOARD_HW_REV                0u               /**< 硬件版本，占位 */
#define BOARD_CFG_VERSION           1u               /**< 配置结构版本，升级时比对 */

/*==============================================================================
 * 2. GPIO 占位（BOARD_PIN_NC = 未连接，待原理图确认）
 *============================================================================*/
#define BOARD_PIN_NC                (-1)

/* 状态指示 LED：入网流程红/绿，三色灯全占位 */
#define BOARD_PIN_LED_RED           BOARD_PIN_NC
#define BOARD_PIN_LED_GREEN         BOARD_PIN_NC
#define BOARD_PIN_LED_BLUE          BOARD_PIN_NC
#define BOARD_LED_ACTIVE_LEVEL      0                /**< 低电平点亮，占位 */

/* 按键 */
#define BOARD_PIN_KEY_RESET         BOARD_PIN_NC     /**< 长按恢复出厂 */
#define BOARD_PIN_KEY_PAIR          BOARD_PIN_NC     /**< 短按进入配网广播 */
#define BOARD_KEY_ACTIVE_LEVEL      0                /**< 低电平有效，占位 */
#define BOARD_KEY_DEBOUNCE_MS       30u              /**< 按键消抖窗口 */
#define BOARD_KEY_LONG_PRESS_MS     5000u            /**< 长按判定 */

/* 电池采样（预留，本阶段不实现） */
#define BOARD_PIN_VBAT_ADC          BOARD_PIN_NC
#define BOARD_VBAT_DIVIDER_X100     200u             /**< 分压比 *100，占位 2.0 */

/*==============================================================================
 * 3. 串口（调试台 + 预留 MCU 通信）
 *============================================================================*/
#define BOARD_UART_CONSOLE_NUM      0                /**< 日志控制台，ESP32 默认 UART0 */
#define BOARD_UART_CONSOLE_TX       BOARD_PIN_NC
#define BOARD_UART_CONSOLE_RX       BOARD_PIN_NC
#define BOARD_UART_CONSOLE_BAUD     115200u

#define BOARD_UART_MCU_NUM          1                /**< 预留：与外部 MCU 通信，本阶段不用 */
#define BOARD_UART_MCU_TX           BOARD_PIN_NC
#define BOARD_UART_MCU_RX           BOARD_PIN_NC
#define BOARD_UART_MCU_BAUD         921600u

/*==============================================================================
 * 4. 存储（NVS）
 *============================================================================*/
#define BOARD_NVS_NAMESPACE         "evecca_gw"      /**< NVS 命名空间 */
#define BOARD_NVS_KEY_FID           "fid"            /**< 家庭 ID（主题第一层） */
#define BOARD_NVS_KEY_DID           "did"            /**< 网关 did */
#define BOARD_NVS_KEY_FAMILY_ID     "family_id"      /**< 32 字节 familyId（TEA 动态密钥来源） */
#define BOARD_NVS_KEY_HID           "hid"            /**< 登录用的设备指纹 */
#define BOARD_NVS_KEY_MQTT          "mqtt"           /**< MQTT 接入参数（地址/端口/账号/密码） */
#define BOARD_NVS_KEY_MESH_KEYS     "mesh_keys"      /**< Mesh netkey/appkey/ivindex */
#define BOARD_NVS_KEY_BEACON_LIST   "beacon_list"    /**< beacon 设备列表 */
#define BOARD_NVS_KEY_DP_CFG_VER    "dp_cfg_ver"     /**< dp_cfg.json 版本号 */
#define BOARD_NVS_KEY_PROV_FLAG     "prov_flag"      /**< 是否已完成入网 */

/*==============================================================================
 * 5. BLE 参数
 *============================================================================*/
/* GATT 服务与特征（文档：Profile 0xECCA，服务 0xECCB/0xECCC，写 0xECCD，DFU 0xECCE，通知 0xECCF） */
#define BLE_UUID_PROFILE            0xECCAu
#define BLE_UUID_SVC_LEGACY         0xECCBu          /**< 老版本兼容服务 */
#define BLE_UUID_SVC_NEW            0xECCCu          /**< 新协议服务 */
#define BLE_UUID_CHR_WRITE          0xECCDu          /**< 主机 -> 网关，写 */
#define BLE_UUID_CHR_DFU            0xECCEu          /**< DFU 特征（本阶段不做 OTA） */
#define BLE_UUID_CHR_NOTIFY         0xECCFu          /**< 网关 -> 主机，notify */

#define BLE_MTU_PREFERRED           247u             /**< 协商 MTU 默认值，硬件确认后可调 */
#define BLE_MTU_MIN_ACCEPT          23u              /**< 低于此值视为协商失败 */

#define BLE_ADV_COMPANY_ID          0x02E5u          /**< 制造商数据企业 ID（乐鑫），小端下发 */
#define BLE_ADV_INTERVAL_FAST_MS    20u              /**< 入网广播间隔 */
#define BLE_ADV_INTERVAL_SLOW_MS    1000u            /**< 常规广播间隔 */
#define BLE_SCAN_INTERVAL_MS        100u             /**< 扫描窗口间隔 */
#define BLE_SCAN_WINDOW_MS          80u              /**< 扫描窗口宽度 */
#define BLE_CONN_MIN_INTERVAL_MS    15u
#define BLE_CONN_MAX_INTERVAL_MS    30u
#define BLE_CONN_TIMEOUT_MS         4000u

/*==============================================================================
 * 6. 协议缓冲与容量
 *============================================================================*/
#define CFG_MQTT_TOPIC_STR_MAX      96u              /**< 主题字符串最大长度 + 1 已包含 */
#define CFG_MQTT_PAYLOAD_MAX        1024u            /**< 单条 MQTT 负载上限 */
#define CFG_MQTT_MAX_PARAMS         16u              /**< 单条报文最多属性条目 */
#define CFG_JSON_MAX_NODES          128u             /**< JSON 解析节点池上限（无动态内存） */
#define CFG_BLE_FRAME_MAX           220u             /**< 单帧最大长度（文档：数据段 <= 210） */
#define CFG_BLE_TX_MTU              247u

#define CFG_GW_MAX_MESH_DEV         32u              /**< 网关可管理的 Mesh 子设备数 */
#define CFG_GW_MAX_BEACON_DEV       16u              /**< 网关可管理的 beacon 子设备数 */
#define CFG_GW_MAX_DIRECT_DEV       8u               /**< 蓝牙直连子设备数 */

/*==============================================================================
 * 7. 超时与周期
 *============================================================================*/
#define CFG_WIN_CMD_TIMEOUT_MS      30000u           /**< 开窗器指令等待设备确认超时 */
#define CFG_MESH_DEV_OFFLINE_MS     300000u          /**< Mesh 子设备无消息判定离线（5 分钟） */
#define CFG_BEACON_DEV_OFFLINE_MS   3600000u         /**< beacon 子设备无消息判定离线（1 小时，文档要求） */
#define CFG_MQTT_KEEPALIVE_S        60u              /**< MQTT 心跳周期 */
#define CFG_MQTT_RETRY_BASE_MS      1000u            /**< 重连退避基数 */
#define CFG_MQTT_RETRY_MAX_MS       60000u           /**< 重连退避上限 */
#define CFG_LOGIN_RETRY_BASE_MS     2000u
#define CFG_LOGIN_RETRY_MAX_MS      120000u
#define CFG_PROV_TIMEOUT_MS         180000u          /**< 配网流程整体超时 */
#define CFG_RAIN_REPORT_MIN_MS      1000u            /**< 雨水状态最小上报间隔（风控：100ms 限流更严，此处取业务值） */
#define CFG_RAIN_KEEPALIVE_MS       1800000u         /**< 雨水状态周期同步（文档：每半小时） */

/*==============================================================================
 * 8. 服务器接入（占位，实际值由登录接口下发）
 *============================================================================*/
#define CFG_SERVER_HOST_DEFAULT     "whaleapp.evecca.com"
#define CFG_SERVER_PORT_DEFAULT     5705u
#define CFG_SERVER_PATH_LOGIN       "/dev_test_v001/login"
#define CFG_SERVER_BRAND            0xFFFFFFFFu      /**< 品牌位，占位 */
#define CFG_DEVICE_MODEL_GATEWAY    304u             /**< 易慧家 MESH 网关 model */

/*==============================================================================
 * 9. 运行时任务配置（栈单位：字节）
 *============================================================================*/
#define CFG_TASK_APP_NAME           "app_main"
#define CFG_TASK_APP_STACK          4096u
#define CFG_TASK_APP_PRIO           5u

#define CFG_TASK_MQTT_NAME          "svc_mqtt"
#define CFG_TASK_MQTT_STACK         6144u
#define CFG_TASK_MQTT_PRIO          6u

#define CFG_TASK_BLE_NAME           "svc_ble"
#define CFG_TASK_BLE_STACK          6144u
#define CFG_TASK_BLE_PRIO           7u

#define CFG_TASK_BEACON_NAME        "svc_beacon"
#define CFG_TASK_BEACON_STACK       4096u
#define CFG_TASK_BEACON_PRIO        4u

#define CFG_QUEUE_DEPTH_RX          8u               /**< 上行消息队列深度 */
#define CFG_QUEUE_DEPTH_TX          8u               /**< 下行消息队列深度 */

#endif /* BOARD_CONFIG_H */
