FILE(GLOB_RECURSE app_sources ${CMAKE_SOURCE_DIR}/src/*.*)

idf_component_register(
    SRCS "main.c" "bt_manager.c"
    INCLUDE_DIRS "."
    REQUIRES bt nvs_flash
)