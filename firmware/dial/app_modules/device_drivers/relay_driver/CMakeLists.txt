#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (RLY) Relay Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Relay Driver
#*******************************************************************************

idf_component_register(SRCS "relay_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config knobcore esp_driver_gpio)
