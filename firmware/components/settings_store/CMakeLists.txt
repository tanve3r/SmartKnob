#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (SET) Settings Store
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Settings Store
#*******************************************************************************

idf_component_register(SRCS "settings_store.cpp" INCLUDE_DIRS "." PRIV_REQUIRES nvs_flash)
