idf_component_register(
    SRCS
        "src/svc_gateway.c"
        "src/svc_prov.c"
        "src/svc_mesh.c"
        "src/svc_window.c"
        "src/svc_rain.c"
        "src/svc_beacon.c"
        "src/svc_dp.c"
        "config/dp_map_config.c"
    INCLUDE_DIRS "include"
    REQUIRES bsp proto
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror -Wshadow)
