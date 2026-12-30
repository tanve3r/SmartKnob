#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (SCD) SCD41 Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for SCD41 Driver
#*******************************************************************************

idf_component_register(SRCS "scd41_driver.cpp" INCLUDE_DIRS "." PRIV_REQUIRES i2c_bus freertos)
