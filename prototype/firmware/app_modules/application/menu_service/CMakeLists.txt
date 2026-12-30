#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MNU) Menu Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Menu Service
#*******************************************************************************

idf_component_register(SRCS "menu_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES user_input screen room_sensors fan_output indicator_driver i2c_bus
                                     smart_mode_service diagnostics_service fan_controller_service command_service
                                     ble_service clock_service board_config ds3231_driver freertos)
