#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (INP) Input Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Input Driver
#*******************************************************************************

idf_component_register(SRCS "input_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_gpio)
