#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (POS) Pod Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Pod Service
#*******************************************************************************

idf_component_register(SRCS "pod_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config i2c_bus sht40_driver scd41_driver remote_driver radio_link
                                     ota_service settings_store knobcore
                                     esp_wifi esp_netif esp_event esp_timer esp_app_format app_update
                                     esp_system esp_driver_gpio freertos)
