#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (SCR) Screen
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Screen
#*******************************************************************************

idf_component_register(SRCS "screen.cpp" INCLUDE_DIRS "." PRIV_REQUIRES oled_driver)
