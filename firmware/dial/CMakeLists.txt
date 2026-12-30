#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (KNB) Knob Firmware
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Knob Firmware
#*******************************************************************************

# SmartKnob knob firmware for the M5Stack Dial (ESP32-S3, 8 MB).
#   idf.py build flash monitor      first time over USB; later updates come from SmartKnob Studio
cmake_minimum_required(VERSION 3.22)

set(APP ${CMAKE_CURRENT_LIST_DIR}/app_modules)
set(SHARED ${CMAKE_CURRENT_LIST_DIR}/../components)
set(THIRD ${CMAKE_CURRENT_LIST_DIR}/../third_party)
if(NOT EXISTS ${THIRD}/M5GFX/CMakeLists.txt)
  message(FATAL_ERROR "Libraries are missing. Run: git submodule update --init")
endif()
set(EXTRA_COMPONENT_DIRS
    ${APP}/config
    ${APP}/device_drivers
    ${APP}/device_abstraction
    ${APP}/application
    ${APP}/infrastructure
    ${SHARED}/ble_service
    ${SHARED}/clock_service
    ${SHARED}/ota_service
    ${SHARED}/radio_link
    ${SHARED}/settings_store
    ${SHARED}/wifi_service
    ${THIRD}/M5GFX
    ${THIRD}/mqtt
    ${THIRD}/cjson
    ${CMAKE_CURRENT_LIST_DIR}/../libraries/knobcore)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(PROJECT_VER "2.0.0")  # shown in the app; raise it before an update
set(COMPONENTS main)
project(smartknob_dial)
