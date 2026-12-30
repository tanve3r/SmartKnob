#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (ENC) Encoder Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Encoder Driver
#*******************************************************************************

idf_component_register(SRCS "encoder_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config esp_driver_pcnt esp_driver_gpio)
