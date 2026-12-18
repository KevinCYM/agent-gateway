idf_component_register(
    SRCS
        "src/json_writer.c"
        "src/json_reader.c"
        "src/ble_ad.c"
        "src/ble_frame.c"
        "src/ble_adv.c"
        "src/ble_tea.c"
        "src/mesh_proto.c"
        "src/mqtt_proto.c"
        "src/auth_proto.c"
        "src/dpid.c"
    INCLUDE_DIRS "include"
    REQUIRES bsp
)

# 协议层为纯 C99，禁止依赖 ESP-IDF 头文件；-Werror 保证零告警
target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror -Wshadow)
