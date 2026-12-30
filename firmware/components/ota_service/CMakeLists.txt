#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (OTA) OTA Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for OTA Service
#*******************************************************************************

idf_component_register(SRCS "ota_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES app_update esp_app_format esp_timer freertos)
