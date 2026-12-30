#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (RSN) Room Sensors
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Room Sensors
#*******************************************************************************

idf_component_register(SRCS "room_sensors.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES bme280_driver ds18b20_driver scd41_driver esp_timer)
