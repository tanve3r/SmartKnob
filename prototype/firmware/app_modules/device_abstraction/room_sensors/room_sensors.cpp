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
 *  \brief    Room Sensors source file
 */

#include "room_sensors.h"

#include "bme280_driver.h"
#include "ds18b20_driver.h"
#include "esp_timer.h"
#include "scd41_driver.h"

static RoomReading reading;

void roomSensorsInit() {
  reading.haveBme = bme280DriverInit();
  ds18b20DriverInit();
  ds18b20DriverStart();
  reading.haveScd = scd41DriverInit();
}

void roomSensorsTick() {
  static int64_t last = 0;
  if (esp_timer_get_time() - last < 2000000) return;
  last = esp_timer_get_time();

  float t, h, p;
  if (reading.haveBme && bme280DriverRead(t, h, p)) {
    reading.bmeC = t;
    reading.humidity = h;
    reading.pressure = p;
  } else {
    reading.bmeC = reading.humidity = reading.pressure = NAN;
  }
  // The conversion started 2 s ago is ready; start the next one.
  reading.probeC = ds18b20DriverRead(t) ? t : NAN;
  ds18b20DriverStart();
  uint16_t ppm;
  if (reading.haveScd && scd41DriverRead(ppm)) {
    reading.co2 = ppm;
    reading.co2Count++;
  }
}

const RoomReading &roomSensors() { return reading; }
