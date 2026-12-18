# 易慧家蓝牙 MESH 网关固件（第一阶段）

ESP-IDF 工程骨架 + 协议编解码 + 状态机。第一阶段只做**不依赖硬件**的部分：所有射频、网络、引脚相关实现都是桩，接口与调用链完整，硬件到位后只补实现、不改上层。

- 范围：雨水传感器接入、Mesh 开窗器控制、网关本地入网、MQTT 上云
- 明确不做：OTA（含 `0xECCE` DFU 通道）、配网 UI
- 协议依据：`MQTT协议V2.0`、`易慧家二代蓝牙协议文档3.9`、`易慧家蓝牙MESH网关通用协议文档`、`EVECCABeacon协议v1.0.1`、`易慧家DPID协议表-Mesh协议兼容服务.csv`、`易慧家体系设备Model.xlsx`

---

## 1. 分层结构

```
gateway/
├── main/                       IDF 入口，仅调用 app
├── components/
│   ├── bsp/                    板级与平台：board_config.h、日志、时基、NVS、GPIO、BLE、网络
│   ├── driver/                 链路驱动：帧完整性 + 加解密 + 主题拼装
│   ├── proto/                  协议编解码（纯 C99，零 ESP-IDF 依赖，可主机侧直编）
│   ├── service/                业务状态机（纯逻辑，时间由调用方注入）
│   │   └── config/             DPID 映射表（纯数据，配置层）
│   └── app/                    装配层：把 service 与 driver 接起来
└── test/                       主机侧单元测试（64 例，无外部依赖）
```

依赖方向严格单向，不允许回指：

```
app → service → proto
app → driver  → bsp, proto
service → bsp（仅 board_config.h 宏与 bsp_log.h）
```

**硬件隔离**：所有引脚、BLE 控制器调用、Wi-Fi/MQTT/HTTPS 调用都在 `bsp/`。`proto/` 与 `service/` 不包含任何 ESP-IDF 头文件，因此可以脱离硬件编译与测试。

---

## 2. 已完成

### 2.1 BSP 与配置层

| 文件 | 内容 |
| --- | --- |
| `bsp/include/board_config.h` | 唯一配置入口：引脚、NVS 键名、BLE 参数、缓冲容量、超时、任务栈。全部引脚为 `BOARD_PIN_NC(-1)` 占位 |
| `bsp/src/bsp_log.c` | 统一 `LOG_x`，按级别过滤，TAG 栈内拷贝保证 `ESP_LOGx` 生命周期安全 |
| `bsp/src/bsp_platform.c` | 单调毫秒时基、随机数、芯片 UID |
| `bsp/src/bsp_storage.c` | NVS 读写，分区损坏自动擦除重建 |
| `bsp/src/bsp_gpio.c` | LED/按键，引脚为 `-1` 时自动跳过 |
| `bsp/src/bsp_ble.c` | **桩**：接口齐全，返回 `ESP_ERR_NOT_SUPPORTED`，文件头写明 NimBLE 替换步骤 |
| `bsp/src/bsp_net.c` | **桩**：同上，写明 `esp_wifi`/`esp_mqtt_client`/`esp_http_client` 替换步骤 |
| `driver/src/drv_mesh.c` | **桩**：Mesh 配网器与属性收发（opcode 0xD0–0xD7），载荷编解码已可用 |

### 2.2 MQTT 协议编解码（`proto/mqtt_proto.*`、`proto/auth_proto.*`）

- **主题**：`{fid}/{did}/{type}[/ack|/report]`，10 种类型（control/query/info/report/log/upgrade/online/config/utc/ntf），内置 QoS 与 retain 规则（control=2、control/ack=1、config=1、online 带 retain）。
- **JSON-RPC 2.0**：识别 `attr_set`/`attr_ctrl`/`attr_changed`/`get_properties`/`event_report`，同时接受 V2.0 标准命名 `set_properties`/`properties_changed`。
- **字段名**：上报默认发 `attr_type`；收到请求带 `dpid` 时按请求原文回显 `dpid`，避免与云端实现不一致。
- **鉴权**：`auth_build_login_body()` 生成 `{"hid","brand","model"}`；`auth_parse_login_response()` 解析 did/fid/familyId/mqtt/mesh/token/dpcfg_ver，兼容 `Mesh` 首字母大写与 `ivindex` 为字符串（文档原文如此）。
- **JSON 底座**：自写定长缓冲写入器 `json_writer` 与节点池解析器 `json_reader`（128 节点、8 层嵌套），**全程无 malloc**；溢出、超容量、尾随脏数据一律失败，不静默截断。

### 2.3 BLE 帧与广播（`proto/ble_frame.*`、`proto/ble_ad.*`、`proto/ble_adv.*`）

- **帧结构**：13 字节头（报文头/消息号/发送方 ID/接收方 ID/设备类型/指令/数据长度）+ 数据段，全小端；支持 `0xEA/0xEB/0xEC/0xFA/0xFB/0xFC/0xCA` 七种报文头，已用文档日志帧 `EB 00 FF..FF 0A 8D 03 86 00 00` 做定点验证。
- **数据块 TLV**：内置 73 条固定长度块表（属性 1–11、配置 65–113、状态 129–141），未登记类型按变长块解析（首字节为长度）；支持变长字符串块，SSID 块带结尾 `\0` 的文档行为已单测覆盖。
- **EVECCA 广播**：`state(1) + model(2) + MAC(6)`，状态码 0x00–0x08 全定义（普通/入网/升级/直连/快捷配置/断线/入网2/状态广播/Beacon）。
- **EveccaBeacon 广播**：`Device Sta(1)=8 + ProductID(2) + FrameControl(2) + FrameCounter(1) [+MAC] [+Capability] [+Object]`，按 Frame Control 位动态解析可选段。
- **Beacon Object**：`TID + DPID(4) + Type + Len + Value + CRC16`，CRC 覆盖 TID..Value，篡改即报 `PROTO_ERR_CRC`。
- **AD 解析**：`ble_ad_find()` 按 Length/Type/Value 遍历，支持完整名 `EVECCA` 与 16 位 UUID 列表匹配。

### 2.4 DPID 转换框架（`proto/dpid.*` + `service/config/dp_map_config.c` + `service/svc_dp.*`）

- **规则**：`attr_type = dpid & 0xFFFF`；反向 `dpid = 0x04010000 | attr_type`。已验证 `0x1019 → 0x04011019`。
- **配置化**：78 条功能点表由 DPID CSV 生成（dpid / attr_type / 值类型 / 读写推送权限），放在 `service/config/`，改表不动框架。
- **例外清单**：`dp_exception_t` 支持 dpid 覆盖、值类型覆盖、权限覆盖、值域映射。当前登记两条：
  - `0x102B` 雨量等级同步码：设备侧 100/101 → 云端 0/1（双向映射）
  - `0x1025` 协议表中重复定义，按"仅写 + 原始数据"处理
- **值编解码**：U8/U16/U32/I32 小端，上限 5 字节（Mesh 载荷约束）；未知功能点按 U32 兜底，保证向前兼容。
- **桥接**：`svc_dp_from_uplink()` / `svc_dp_to_downlink()` / `svc_dp_from_beacon()` 统一在出口处应用例外清单，业务模块不各写一套换算。

### 2.5 状态机（`service/svc_*.c`，全部可主机侧测试）

| 状态机 | 关键行为 |
| --- | --- |
| `svc_window` | 开窗器：状态以设备 `STATUS_NOWSTA` 为准，不做乐观置位；指令登记"待确认"，30 s 未确认置 `timed_out` + `ERR_DEV_NO_RESPONSE(4202)`；遇阻停 `4601` 进 `FAULT`，重新上线后恢复；充电/低电/强制开窗告警只更新标志不改运行态 |
| `svc_gateway` | 入网→登录→MQTT→同步→在线，退避 1 s 起翻倍封顶 60 s；断线后清会话走重登，网络恢复可跳过退避 |
| `svc_prov` | 本地入网：广播→等待 8 字节明文密钥→回加密 `STATUS_ERR`→收 SSID/密码→连网→完成；断链回广播，整体超时失败 |
| `svc_mesh` | 子设备注册表（32 条），did/MAC/主元素地址三向查找，5 分钟无消息判离线 |
| `svc_beacon` | Beacon 注册表（16 条），Frame Counter 去重，1 小时无消息判离线（文档要求），离线收到任意包即上线 |
| `svc_rain` | 雨水接入：雨水 3/3S（model 153，0x00/0x01 两态）与雨水 4 系列（model 40/317/318，0x64–0x67 四档）分别映射到 DP 0x1019 雨量等级；支持 Beacon Object 直传 0x1019/0x101A/0x101C；每 30 分钟同步一次（文档要求） |

### 2.6 装配层（`app/app_gateway.c`）

- 100 ms 周期任务：GPIO 轮询、网关状态机推进、配网超时、子设备离线扫描。
- 下行：`control/attr_set` → DP 换算 → BLE 帧下发 → `control/ack` 回结果码；`query` → `query/ack`。
- 上行：BLE 状态块 / Beacon Object → DP 参数 → `report` 主题 `attr_changed`。
- 配网首包按"8 字节裸密钥"处理（`DRV_BLE_LINK_EVT_RAW`），确认帧先用新密钥加密再发出，顺序与文档一致。
- 下行分流：Mesh 子设备走 Mesh 传输（0xD1），直连设备才走 BLE GATT 帧，两条路径不混用。
- 主题第一层使用 `fid`（数字），`familyId`（32 字节）单独保留给 TEA 密钥派生 —— 两者在文档里都叫 FamilyId，代码里已分开。

### 2.7 单元测试（64 例，全通过）

```bash
./test/run_tests.sh                      # 自动探测 gcc/clang
ZIGCC=/path/to/zig ./test/run_tests.sh   # 没有 gcc 时用 zig cc
```

覆盖：JSON 写入/解析（含溢出与脏数据拒绝）、主题构造/解析/QoS、JSON-RPC 解析与构造、登录报文、BLE 帧定点验证（文档日志帧）、块 TLV（含文档 SSID 示例）、EVECCA 广播、Beacon 广播与 CRC、TEA 密钥派生（文档 `h28lH806dZou65B20n7W3EFw0OpKDE6u → hHd6030D`）、Mesh 载荷、DPID 映射与例外清单、6 个状态机全流程。

最近一次结果：

```
cases: 64 passed, 0 failed, soft-asserts failed: 0
```

编译选项：`-std=c99 -Wall -Wextra -Werror -Wshadow -Wpointer-arith -Wcast-qual -Wstrict-prototypes`。

---

## 3. 占位项（硬件/服务端到位后替换）

| 项目 | 位置 | 现状 | 替换方式 |
| --- | --- | --- | --- |
| 全部引脚 | `board_config.h` §2 | `BOARD_PIN_NC(-1)` | 按原理图填 GPIO 编号 |
| 芯片型号 | `sdkconfig.defaults` | 按 ESP32-S3 通用配置 | 改 `CONFIG_IDF_TARGET` |
| BLE 控制器 | `bsp_ble.c` | 桩，返回 `ESP_ERR_NOT_SUPPORTED` | 按文件头 6 步换 NimBLE |
| GATT 服务 | `board_config.h` §5 | 0xECCA/ECCB/ECCC，写 0xECCD，通知 0xECCF，DFU 0xECCE，MTU 247 | 已按需求固化，真机核对属性权限后微调 |
| Wi-Fi/MQTT/HTTPS | `bsp_net.c` | 桩 | `esp_wifi` + `esp_mqtt_client` + `esp_http_client` |
| `hid` 生成 | `app_gateway.c: app_do_login()` | 传 `"placeholder-hid"` | 见 §4 待确认项 |
| 设备列表同步 | `app_gateway.c: GW_ACTION_SYNC_DATA` | 直接视为同步完成 | 接 `getDPCfg`/`getMeshList`/`getGBLEList` |
| Mesh 传输 | `driver/drv_mesh.c` | 桩；属性载荷可编解码，射频路径未通 | 接 Mesh Provisioner（PB-GATT/PB-ADV） |
| 多属性 TLV 上报 | `mesh_proto` | 单属性（tid+attr_type+data ≤ 8 字节） | 见 §4 |
| OTA / DFU | 未实现 | 按范围排除 | 后续阶段 |
| 配网 UI | 未实现 | 按范围排除 | 后续阶段 |

> 说明：因为 BLE 与网络都是桩，当前固件**能编译、能启动、能跑状态机与单元测试，但不会真正收发射频与网络报文**。这是第一阶段的预期状态。

---

## 4. 待确认问题（需硬件或服务端答复，未擅自实现）

1. **TEA 分组参数**：文档给了密钥结构（头 `35B76847` / 尾 `A69F40E2`）与动态密钥规则，但没给测试向量；用 `MESH 网关通用协议文档` 里的抓包日志（明文 `EB 00 FF…`、密钥 `35B7…E2`）反推，与 TEA 32 轮任何字节序组合都对不上。当前实现**只保证加密-解密往返一致**，必须实机对帧后再定字节序/轮数。在确认前，`drv_ble_link` 可用明文模式联调。
2. **状态广播字节位置**：附录 O 说状态值占"制造商数据第 3 字节"，但同一字段的 `model` 也是 2 字节，两者重叠。当前实现：`state==0x07` 时状态取 `mfg[2]`、`model` 只取低字节 `mfg[1]`（见 `ble_adv.c` 注释）。需硬件确认雨水 3S 实际广播内容。
3. **Beacon CRC 多项式**：文档只写"`algorithm.h` 标准实现"，未给参数。当前用 CRC-16/CCITT-FALSE（poly 0x1021，init 0xFFFF，不反转），实机对包后如不符只改 `ble_crc16()`。
4. **`hid` 与初次 `did`**：`hid` 为 40 位十六进制，疑似 SHA1(芯片唯一 ID)，规则未给；没有它就无法登录拿 `did`。需要服务端提供生成规则或提供产线写入方案。
5. **Mesh 全参上报格式**：文档示例 `01 00 02 00 00 02 3c 21 00 22 01 4c …` 超过 8 字节，与"自定义数据不超过 8 字节"矛盾，疑为多属性 TLV 拼接。当前只实现单属性载荷，全参需要云端给出确切编码。
6. **协议表重复项**：`0x1025` 解绑广播遥控器出现两次（字符串 MAC / 2 字节 MAC 后两字节），语义取决于上下文，现按"仅写 + 原始数据"占位。
7. **网关自身 BLE 设备类型**：文档示例日志里网关设备类型为 `0x0A`，附录 B 中 `0x0A` 未定义。当前 `board_config.h` 用 `BLE_DEV_GATEWAY(0xFD)`，需确认。

---

## 5. 下一步

**阻塞项（等确认）**

1. 补齐 §4 的 7 个待确认项，其中 TEA 参数与 `hid` 规则是联调硬门槛。

**第二阶段（硬件到位后）**

2. `bsp_ble.c` 接 NimBLE：广播、扫描、GATT client（写 0xECCD / 通知 0xECCF）、MTU 247 协商。
3. `bsp_net.c` 接 Wi-Fi + MQTT(TLS) + HTTPS，打通登录→订阅→上报闭环。
4. Mesh Provisioner 接入，完成子设备入网、注册 `newDev`、下发网关地址。
5. 与嵌入测试工程师对齐测试用例：帧边界（0/210 字节）、加密失败、断链重连、退避上限、1 小时离线判定。

**第三阶段**

6. DP 配置表在线更新（`dp_cfg.json` 下载与版本比对）。
7. OTA 与 DFU（`0xECCE` 通道）、配网 UI。

---

## 6. ECS-001 符合性说明

| 条款 | 落实 |
| --- | --- |
| 命名与单位后缀 | `_ms`/`_pct`/`_mm`/`_len`/`_max` 统一；模块前缀 `bsp_`/`drv_`/`svc_`，协议层以文件名区分（`mqtt_proto`/`ble_frame`/`dpid`） |
| 缩进 4 空格、行宽 ≤ 100 | 全部文件已检查（中文字符按字符计） |
| 定长类型 | 宽度敏感处只用 `uint8_t/uint16_t/uint32_t/int32_t` |
| 禁止裸魔法数 | 指令码、块类型、状态码、状态机事件、超时全部具名宏/枚举 |
| 动态内存 | 全工程无 `malloc/free`；JSON 用调用方提供的节点池，缓冲全为静态定长 |
| 返回值检查 | 所有 `proto_err_t`/`bsp_*` 返回值均有分支；无空错误分支 |
| 超时 | 连接、登录、配网、指令确认、HTTP 全部带超时；退避有上限 |
| 外部输入校验 | 帧头、长度字段、块长度、CRC、JSON 语法、参数数量全部校验，越界直接失败 |
| 日志 | 统一 `BSP_LOGx`，带 TAG；默认 INFO，D/V 可运行期关闭；临界区/ISR 无格式化日志（本阶段无 ISR） |
| 编译质量 | 组件级 `-Wall -Wextra -Werror`；协议层与测试另加 `-Wshadow -Wcast-qual -Wstrict-prototypes` |
| 尺寸余量 | 静态 RAM 占用以节点池为主（`jr_doc_t` 约 5 KB，按任务持有）；栈预留见 `board_config.h` §9，真机需用 `uxTaskGetStackHighWaterMark` 复核 30% 余量 |

> 待真机阶段补充：RAM/栈实测余量、静态分析报告、HardFault 处理与看门狗喂狗点（当前桩实现无阻塞路径，未启用看门狗）。
