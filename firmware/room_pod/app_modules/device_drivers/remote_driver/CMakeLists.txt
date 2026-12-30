#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (REM) Remote Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Remote Driver
#*******************************************************************************

idf_component_register(SRCS "remote_driver.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore
                       PRIV_REQUIRES board_config settings_store esp_driver_rmt freertos)
