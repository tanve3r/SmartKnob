#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (RAD) Radio Link
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Radio Link
#*******************************************************************************

idf_component_register(SRCS "radio_link.cpp" INCLUDE_DIRS "."
                       REQUIRES knobcore
                       PRIV_REQUIRES esp_wifi mbedtls nvs_flash freertos)
