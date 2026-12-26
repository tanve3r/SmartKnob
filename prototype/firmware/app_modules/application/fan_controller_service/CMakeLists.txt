idf_component_register(SRCS "fan_controller_service.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore fan_output
                       PRIV_REQUIRES room_sensors indicator_driver settings_store clock_service esp_timer)
