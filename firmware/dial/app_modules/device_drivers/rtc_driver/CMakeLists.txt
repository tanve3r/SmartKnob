#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (RTC) RTC Driver
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for RTC Driver
#*******************************************************************************

idf_component_register(SRCS "rtc_driver.cpp" INCLUDE_DIRS "."
                       PRIV_REQUIRES board_config M5GFX)
