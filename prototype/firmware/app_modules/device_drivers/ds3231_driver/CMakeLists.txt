#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (DS3) DS3231 Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for DS3231 Driver
#*******************************************************************************

idf_component_register(SRCS "ds3231_driver.cpp" INCLUDE_DIRS "." PRIV_REQUIRES i2c_bus)
