#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (CLK) Clock Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Clock Service
#*******************************************************************************

idf_component_register(SRCS "clock_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES settings_store esp_netif lwip)
