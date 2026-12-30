#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (ATB) Atomberg Client
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Atomberg Client
#*******************************************************************************

idf_component_register(SRCS "atomberg_client.cpp" INCLUDE_DIRS "." PRIV_REQUIRES lwip freertos)
