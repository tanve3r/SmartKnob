#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (UIN) User Input
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for User Input
#*******************************************************************************

idf_component_register(SRCS "user_input.cpp" INCLUDE_DIRS "." PRIV_REQUIRES encoder_driver esp_timer)
