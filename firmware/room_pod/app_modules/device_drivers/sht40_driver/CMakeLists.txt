#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (SHT) SHT40 Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for SHT40 Driver
#*******************************************************************************

idf_component_register(SRCS "sht40_driver.cpp" INCLUDE_DIRS "." PRIV_REQUIRES i2c_bus freertos)
