#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (PST) Pod Store
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Pod Store
#*******************************************************************************

idf_component_register(SRCS "pod_store.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_partition esp_app_format bootloader_support esp_timer freertos)
