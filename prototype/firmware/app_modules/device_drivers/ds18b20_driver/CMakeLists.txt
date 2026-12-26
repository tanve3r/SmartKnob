idf_component_register(SRCS "ds18b20_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_rom freertos esp_driver_gpio)
