idf_component_register(SRCS "ir_driver.cpp" INCLUDE_DIRS "."
                       REQUIRES esp_driver_rmt
                       PRIV_REQUIRES board_config freertos)
