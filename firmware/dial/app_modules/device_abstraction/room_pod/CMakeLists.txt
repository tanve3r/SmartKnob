#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (POD) Room Pod
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Room Pod
#*******************************************************************************

idf_component_register(SRCS "room_pod.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore
                       PRIV_REQUIRES radio_link pod_store settings_store esp_timer esp_hw_support)
