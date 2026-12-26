idf_component_register(SRCS "clock_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES ds3231_driver settings_store esp_netif lwip)
