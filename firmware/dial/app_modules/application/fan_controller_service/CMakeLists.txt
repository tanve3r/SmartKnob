#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (FCS) Fan Controller Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Fan Controller Service
#*******************************************************************************

idf_component_register(SRCS "fan_controller_service.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore
                       PRIV_REQUIRES fan_output room_pod buzzer_driver settings_store clock_service esp_timer)
