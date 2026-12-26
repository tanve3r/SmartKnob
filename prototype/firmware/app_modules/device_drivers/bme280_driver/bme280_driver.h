#pragma once

/// Returns false if no BME280 answers on 0x76 or 0x77.
bool bme280DriverInit();
bool bme280DriverRead(float &temperatureC, float &humidity, float &pressureHpa);
