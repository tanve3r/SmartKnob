idf_component_register(SRCS "user_input.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config input_driver esp_driver_uart esp_timer)
