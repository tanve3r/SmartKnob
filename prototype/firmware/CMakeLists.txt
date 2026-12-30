#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (PRF) Prototype Firmware
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Prototype Firmware
#*******************************************************************************

# SmartKnob proof of concept for the prototype motherboard (ESP32-S3-DevKitC-1-N8R8)
#   idf.py build flash monitor
cmake_minimum_required(VERSION 3.22)

set(APP ${CMAKE_CURRENT_LIST_DIR}/app_modules)
set(FINAL ${CMAKE_CURRENT_LIST_DIR}/../../firmware)  # code shared with the final firmware
set(EXTRA_COMPONENT_DIRS
    ${APP}/config
    ${APP}/device_drivers
    ${APP}/device_abstraction
    ${APP}/application
    ${APP}/infrastructure
    ${CMAKE_CURRENT_LIST_DIR}/third_party
    ${FINAL}/components
    ${FINAL}/third_party/cjson
    ${FINAL}/libraries/knobcore)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(PROJECT_VER "1.1.0")  # shown in the app; raise it before an update over the air
set(COMPONENTS main)
project(smartknob_poc)
