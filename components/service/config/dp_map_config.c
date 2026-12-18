/**
 * @file    dp_map_config.c
 * @brief   DPID 映射表（配置层，纯数据）。由《易慧家DPID协议表-Mesh协议兼容服务.csv》生成。
 *
 * 维护约定：
 *   - 本文件只放业务映射数据，不含逻辑；换算规则在 proto/src/dpid.c。
 *   - DPID 与 attr_type 的默认关系为 dpid = 0x04010000 | attr_type，
 *     表中逐条显式列出是为了让"值类型/权限"可配置，而不是靠代码推断。
 *   - 协议表中无法按默认规则换算、或取值语义不同的功能点，登记到 s_dp_exceptions。
 *   - 修改本文件不需要动框架代码，属于配置变更。
 *
 * @author  固件工程师
 * @version 0.1.0
 */
#include "dp_map_config.h"

#include "dpid.h"

/* 通用功能区 0x04010001 ~ 0x0401A00F，共 78 条 */
static const dp_meta_t s_dp_meta[] = {
    {0x04018000u, 0x8000u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 指示灯 */
    {0x04018001u, 0x8001u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 按键提示音 */
    {0x04018002u, 0x8002u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 使能开关 */
    {0x04018003u, 0x8003u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 手拉启动开关 */
    {0x04018004u, 0x8004u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 防夹开关 */
    {0x04018005u, 0x8005u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 充电时允许动作 */
    {0x04018006u, 0x8006u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 童锁开关 */
    {0x04018007u, 0x8007u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 自动升级 */
    {0x04018008u, 0x8008u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 运行提示音 */
    {0x04018009u, 0x8009u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 电子阻尼 */
    {0x0401800Au, 0x800Au, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 防夹启用 */
    {0x0401800Bu, 0x800Bu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 标定光点 */
    {0x0401800Cu, 0x800Cu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 防夹感应 */
    {0x04010001u, 0x0001u, DP_VAL_U8, DP_PERM_WRITE}, /* 查询全参 */
    {0x04010002u, 0x0002u, DP_VAL_U32, DP_PERM_READ | DP_PERM_PUSH}, /* 版本号 */
    {0x04010003u, 0x0003u, DP_VAL_U32, DP_PERM_READ | DP_PERM_PUSH}, /* 接收能力（RX ON/OFF） */
    {0x04010004u, 0x0004u, DP_VAL_U8, DP_PERM_WRITE}, /* 缓存指令发送开始 */
    {0x04010005u, 0x0005u, DP_VAL_U8, DP_PERM_WRITE}, /* 缓存指令发送结束 */
    {0x04010006u, 0x0006u, DP_VAL_U16, DP_PERM_WRITE}, /* 网关地址 */
    {0x04010007u, 0x0007u, DP_VAL_U16, DP_PERM_READ | DP_PERM_PUSH}, /* 设备地址 */
    {0x04010008u, 0x0008u, DP_VAL_U8, DP_PERM_WRITE}, /* 设备升级 */
    {0x04010009u, 0x0009u, DP_VAL_U16, DP_PERM_READ | DP_PERM_WRITE}, /* 左侧距离 */
    {0x0401000Au, 0x000Au, DP_VAL_U16, DP_PERM_READ | DP_PERM_WRITE}, /* 右侧距离 */
    {0x0401000Bu, 0x000Bu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE}, /* 高度测定 */
    {0x04011001u, 0x1001u, DP_VAL_U32, DP_PERM_READ | DP_PERM_PUSH}, /* UID高4位 */
    {0x04011002u, 0x1002u, DP_VAL_U32, DP_PERM_READ | DP_PERM_PUSH}, /* UID低4位 */
    {0x04011003u, 0x1003u, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 电池剩余电量百分比 */
    {0x04011004u, 0x1004u, DP_VAL_RAW, DP_PERM_READ | DP_PERM_PUSH}, /*  */
    {0x04011005u, 0x1005u, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 运行模式 */
    {0x04011006u, 0x1006u, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 低电量告警 */
    {0x04011007u, 0x1007u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 目标闭合度 */
    {0x04011008u, 0x1008u, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 当前闭合度 */
    {0x04011009u, 0x1009u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 电机运行 */
    {0x0401100Au, 0x100Au, DP_VAL_U8, DP_PERM_WRITE}, /* 边界测量 */
    {0x0401100Cu, 0x100Cu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 开合方向 */
    {0x0401100Du, 0x100Du, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 开合速度 */
    {0x0401100Eu, 0x100Eu, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 电池充电状态 */
    {0x0401100Fu, 0x100Fu, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 强制开窗器告警 */
    {0x04011011u, 0x1011u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 开合力矩 */
    {0x04011012u, 0x1012u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 设防模式 */
    {0x04011013u, 0x1013u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 自动测量行程 */
    {0x04011015u, 0x1015u, DP_VAL_U16, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 设置行程长度 */
    {0x04011017u, 0x1017u, DP_VAL_U16, DP_PERM_READ | DP_PERM_PUSH}, /* 当前最大行程 */
    {0x04011018u, 0x1018u, DP_VAL_RAW, DP_PERM_READ | DP_PERM_PUSH}, /*  */
    {0x04011019u, 0x1019u, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 雨量等级 */
    {0x0401101Au, 0x101Au, DP_VAL_U32, DP_PERM_READ | DP_PERM_PUSH}, /* 雨量原始数据 */
    {0x0401101Bu, 0x101Bu, DP_VAL_U32, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 运行次数 */
    {0x0401101Cu, 0x101Cu, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 阳光状态 */
    {0x0401101Du, 0x101Du, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 防夹安装模式 */
    {0x0401101Eu, 0x101Eu, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 开窗器开合状态 */
    {0x0401101Fu, 0x101Fu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 自动测量内倒行程 */
    {0x04011020u, 0x1020u, DP_VAL_U16, DP_PERM_READ | DP_PERM_PUSH}, /* 内倒最大行程 */
    {0x04011021u, 0x1021u, DP_VAL_U16, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 设置内倒行程长度 */
    {0x04011022u, 0x1022u, DP_VAL_U8, DP_PERM_WRITE}, /* 设备重启 */
    {0x04011023u, 0x1023u, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器列表 */
    {0x04011024u, 0x1025u, DP_VAL_RAW, DP_PERM_WRITE}, /* 解绑广播遥控器(控制器) */
    {0x04011026u, 0x1026u, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器1 */
    {0x04011027u, 0x1027u, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器2 */
    {0x04011028u, 0x1028u, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器3 */
    {0x04011029u, 0x1029u, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器4 */
    {0x0401102Au, 0x102Au, DP_VAL_RAW, DP_PERM_PUSH}, /* 上报广播遥控器5 */
    {0x0401102Bu, 0x102Bu, DP_VAL_U8, DP_PERM_PUSH}, /* 雨量等级 */
    {0x0401102Cu, 0x102Cu, DP_VAL_RAW, DP_PERM_READ | DP_PERM_PUSH}, /* 查询动画状态 */
    {0x0401A001u, 0xA001u, DP_VAL_U8, DP_PERM_PUSH}, /* OTA请求 */
    {0x0401A002u, 0xA002u, DP_VAL_U16, DP_PERM_PUSH}, /* 故障码 */
    {0x0401A003u, 0xA003u, DP_VAL_U8, DP_PERM_PUSH}, /* OTA请求(缓存指令) */
    {0x0401A004u, 0xA004u, DP_VAL_RAW, DP_PERM_PUSH}, /* 打点推送 */
    {0x0401A005u, 0xA005u, DP_VAL_U32, DP_PERM_PUSH}, /* 设备主动删除其子设备 */
    {0x0401A006u, 0xA006u, DP_VAL_U32, DP_PERM_PUSH}, /* 打开远程调试端口 */
    {0x0401A007u, 0xA007u, DP_VAL_RAW, DP_PERM_READ | DP_PERM_WRITE}, /* 遥控器id匹配名称 */
    {0x0401A008u, 0xA008u, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH}, /* 防夹策略 */
    {0x0401A009u, 0xA009u, DP_VAL_RAW, DP_PERM_READ | DP_PERM_WRITE}, /* 遥控器密钥 */
    {0x0401A00Au, 0xA00Au, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* 防夹配件（antiPincheType） */
    {0x0401A00Bu, 0xA00Bu, DP_VAL_RAW, DP_PERM_READ | DP_PERM_PUSH}, /* 广播列表（beaconList） */
    {0x0401A00Cu, 0xA00Cu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH},
    /* closeAnti/关门触发防夹 */
    {0x0401A00Du, 0xA00Du, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH},
    /* openAnti/开门触发防夹 */
    {0x0401A00Eu, 0xA00Eu, DP_VAL_U8, DP_PERM_READ | DP_PERM_WRITE | DP_PERM_PUSH},
    /* closeLaser/关门触发激光 */
    {0x0401A00Fu, 0xA00Fu, DP_VAL_U8, DP_PERM_READ | DP_PERM_PUSH}, /* powerType/电源类型 */
};

/*
 * 例外清单
 *   1) 0x1025 在协议表中出现两次（解绑广播遥控器 / 解绑广播遥控器-控制器），
 *      语义与长度不同（字符串 MAC 与 2 字节 MAC 后两字节），此处按"仅写、原始数据"处理，
 *      实际报文需由调用方按上下文区分。
 *   2) 0x102B 为雨量等级同步码：设备侧枚举 100 无雨 / 101 有雨，
 *      云端语义只需要 0/1，故用值映射收敛。
 */
static const dp_enum_map_t s_map_level_sync[] = {
    {100, 0},
    {101, 1},
};

static const dp_exception_t s_dp_exceptions[] = {
    /* attr_type, dpid 覆盖, 值类型覆盖, 权限覆盖, 值映射, 映射条数 */
    {0x1025u, 0u, DP_VAL_RAW, DP_PERM_WRITE, NULL, 0u},
    {0x102Bu, 0u, 0u,         0u,            s_map_level_sync,
     (uint8_t)(sizeof(s_map_level_sync) / sizeof(s_map_level_sync[0]))},
};

static const dp_table_t s_dp_table = {
    s_dp_meta,
    (uint16_t)(sizeof(s_dp_meta) / sizeof(s_dp_meta[0])),
    s_dp_exceptions,
    (uint16_t)(sizeof(s_dp_exceptions) / sizeof(s_dp_exceptions[0])),
};

const dp_table_t *dp_map_config_table(void)
{
    return &s_dp_table;
}
