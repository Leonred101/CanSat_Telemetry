idf_component_register(
    SRCS "main.c" "bt_manager.c" "joystick_adc.c"
    INCLUDE_DIRS "."
    REQUIRES bt nvs_flash esp_adc
)