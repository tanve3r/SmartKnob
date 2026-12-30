#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (DSB) Ds18b20 Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Ds18b20 Driver
#*******************************************************************************

idf_component_register(SRCS "ds18b20_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_rom freertos esp_driver_gpio)
