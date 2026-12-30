#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (TRI) TRIAC Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for TRIAC Driver
#*******************************************************************************

idf_component_register(SRCS "triac_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_gpio esp_driver_gptimer esp_timer)
