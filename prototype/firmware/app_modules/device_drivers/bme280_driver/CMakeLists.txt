#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (BME) BME280 Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for BME280 Driver
#*******************************************************************************

idf_component_register(SRCS "bme280_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES bosch_bme280 i2c_bus esp_rom freertos)
