#*******************************************************************************
#  PROJECT          SmartKnob
#  COMP_ABBREV      (RPF) Room Pod Firmware
#  AUTHOR           Tanveer
#*******************************************************************************
#  Description      Build file for Room Pod Firmware
#*******************************************************************************

# SmartKnob room pod (hardware/room-pod, ESP32-C3): sensors and remote blaster.
#   idf.py build flash monitor      first time over USB; later updates go through the knob
cmake_minimum_required(VERSION 3.22)

set(APP ${CMAKE_CURRENT_LIST_DIR}/app_modules)
set(SHARED ${CMAKE_CURRENT_LIST_DIR}/../components)
set(EXTRA_COMPONENT_DIRS
    ${APP}/config
    ${APP}/device_drivers
    ${APP}/application
    ${SHARED}/i2c_bus
    ${SHARED}/scd41_driver
    ${SHARED}/ota_service
    ${SHARED}/settings_store
    ${SHARED}/radio_link
    ${CMAKE_CURRENT_LIST_DIR}/../libraries/knobcore)

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
set(PROJECT_VER "2.0.0")  # shown in the app; raise it before an update
set(COMPONENTS main)
project(smartknob_pod)
