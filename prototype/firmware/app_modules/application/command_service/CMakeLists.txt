#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (CMD) Command Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Command Service
#*******************************************************************************

idf_component_register(SRCS "command_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES cjson ble_service wifi_service web_service ota_service clock_service
                                     fan_controller_service fan_output room_sensors esp_app_format esp_hw_support
                                     esp_timer freertos)
