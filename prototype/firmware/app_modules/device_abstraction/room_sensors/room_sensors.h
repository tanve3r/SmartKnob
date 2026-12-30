/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (RSN) Room Sensors
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Public definitions and declarations for the Room Sensors module
 */

#pragma once
#include <math.h>
#include <stdint.h>

struct RoomReading {
  float bmeC = NAN, humidity = NAN, pressure = NAN, probeC = NAN;
  uint16_t co2 = 0;
  uint32_t co2Count = 0;  // increases with every new CO2 reading
  bool haveBme = false, haveScd = false;
  /// Room temperature from the BME280, else the DS18B20.
  float temperature() const { return isnan(bmeC) ? probeC : bmeC; }
};

void roomSensorsInit();
void roomSensorsTick();  // call often; reads every 2 s
const RoomReading &roomSensors();
