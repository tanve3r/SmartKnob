idf_component_register(SRCS "oled_driver.cpp" INCLUDE_DIRS "."
                       PRIV_INCLUDE_DIRS "../../../third_party/font5x7"
                       PRIV_REQUIRES i2c_bus)
