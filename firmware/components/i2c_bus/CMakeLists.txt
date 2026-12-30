#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (I2C) I2c Bus
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for I2c Bus
#*******************************************************************************

idf_component_register(SRCS "i2c_bus.cpp" INCLUDE_DIRS "." REQUIRES esp_driver_i2c)
