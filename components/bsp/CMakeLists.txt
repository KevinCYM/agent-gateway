idf_component_register(
    SRCS
        "src/bsp_log.c"
        "src/bsp_platform.c"
        "src/bsp_storage.c"
        "src/bsp_gpio.c"
        "src/bsp_ble.c"
        "src/bsp_net.c"
    INCLUDE_DIRS "include"
    REQUIRES driver nvs_flash esp_timer esp_hw_support
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
