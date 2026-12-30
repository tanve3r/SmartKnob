#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (BLE) BLE Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for BLE Service
#*******************************************************************************

idf_component_register(SRCS "ble_service.cpp" INCLUDE_DIRS "." PRIV_REQUIRES bt esp_hw_support esp_timer freertos)
