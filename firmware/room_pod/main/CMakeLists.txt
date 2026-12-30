#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MAIN) Main Application
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Main Application
#*******************************************************************************

idf_component_register(SRCS "main.cpp"
                       PRIV_REQUIRES nvs_flash settings_store pod_service)
