#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MAIN) Main Application
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Main Application
#*******************************************************************************

idf_component_register(SRCS "main.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES nvs_flash settings_store menu_service)
