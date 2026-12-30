#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (MQT) MQTT Service
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for MQTT Service
#*******************************************************************************

idf_component_register(SRCS "mqtt_service.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES mqtt cjson freertos)
