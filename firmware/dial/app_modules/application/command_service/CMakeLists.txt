#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (CMD) Command Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Command Service
#*******************************************************************************

idf_component_register(SRCS "command_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES fan_controller_service room_pod pod_store ble_service wifi_service web_service
                                     mqtt_service ota_service clock_service settings_store knobcore cjson
                                     esp_app_format esp_hw_support esp_timer freertos)
