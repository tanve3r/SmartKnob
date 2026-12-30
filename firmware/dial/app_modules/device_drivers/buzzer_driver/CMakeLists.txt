#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (BUZ) Buzzer Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Buzzer Driver
#*******************************************************************************

idf_component_register(SRCS "buzzer_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_ledc esp_timer)
