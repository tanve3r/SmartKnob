#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (IRD) IR Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for IR Driver
#*******************************************************************************

idf_component_register(SRCS "ir_driver.cpp" INCLUDE_DIRS "."
                       REQUIRES esp_driver_rmt
                       PRIV_REQUIRES board_config freertos)
