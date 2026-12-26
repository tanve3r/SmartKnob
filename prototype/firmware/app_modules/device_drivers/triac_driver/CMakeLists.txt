idf_component_register(SRCS "triac_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_gpio esp_driver_gptimer esp_timer)
