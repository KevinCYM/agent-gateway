idf_component_register(
    SRCS
        "src/drv_ble_link.c"
        "src/drv_mqtt.c"
        "src/drv_mesh.c"
        "src/drv_http.c"
    INCLUDE_DIRS "include"
    REQUIRES bsp proto
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
