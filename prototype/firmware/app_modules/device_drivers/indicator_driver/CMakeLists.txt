#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (IND) Indicator Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Indicator Driver
#*******************************************************************************

idf_component_register(SRCS "indicator_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_gpio freertos)
