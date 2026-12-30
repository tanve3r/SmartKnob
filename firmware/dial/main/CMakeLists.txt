#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MAIN) Main Application
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Main Application
#*******************************************************************************

idf_component_register(SRCS "main.cpp"
                       PRIV_REQUIRES board_config nvs_flash esp_driver_gpio esp_timer freertos
                                     relay_driver buzzer_driver rtc_driver screen user_input fan_output room_pod
                                     settings_store clock_service wifi_service ota_service
                                     fan_controller_service command_service ui_service)
