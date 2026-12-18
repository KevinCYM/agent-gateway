idf_component_register(
    SRCS "app_gateway.c"
    INCLUDE_DIRS "include"
    REQUIRES bsp proto service driver
)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wall -Wextra -Werror)
