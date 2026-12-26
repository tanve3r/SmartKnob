idf_component_register(SRCS "bme280_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES bosch_bme280 i2c_bus esp_rom freertos)
