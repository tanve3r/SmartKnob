#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (WIF) Wi-Fi Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Wi-Fi Service
#*******************************************************************************

idf_component_register(SRCS "wifi_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_wifi esp_netif esp_event settings_store esp_timer)
