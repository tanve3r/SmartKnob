idf_component_register(SRCS "smart_mode_service.cpp" INCLUDE_DIRS "."
                       REQUIRES user_input
                       PRIV_REQUIRES knobcore screen room_sensors fan_controller_service)
