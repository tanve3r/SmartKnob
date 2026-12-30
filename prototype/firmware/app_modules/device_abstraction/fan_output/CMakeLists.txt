#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (FOA) Fan Output
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Fan Output
#*******************************************************************************

idf_component_register(SRCS "fan_output.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore
                       PRIV_REQUIRES relay_driver triac_driver ir_driver settings_store esp_timer)
