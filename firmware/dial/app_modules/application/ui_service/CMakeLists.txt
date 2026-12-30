#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (UIS) UI Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for UI Service
#*******************************************************************************

idf_component_register(SRCS "ui_service.cpp" INCLUDE_DIRS "."
                       REQUIRES user_input
                       PRIV_REQUIRES screen buzzer_driver fan_controller_service command_service room_pod
                                     wifi_service knobcore esp_timer)
