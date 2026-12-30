#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (DIA) Diagnostics Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Diagnostics Service
#*******************************************************************************

idf_component_register(SRCS "diagnostics_service.cpp" INCLUDE_DIRS "."
                       REQUIRES user_input
                       PRIV_REQUIRES board_config i2c_bus ds3231_driver input_driver indicator_driver triac_driver
                                     screen room_sensors fan_output wifi_service ble_service ota_service
                                     clock_service fan_controller_service knobcore esp_timer)
