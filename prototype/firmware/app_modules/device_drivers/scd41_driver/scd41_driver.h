#pragma once
#include <stdint.h>

/// Starts periodic measurement (one reading every 5 s). False if no SCD41 answers.
bool scd41DriverInit();
/// True when a new CO2 reading was fetched.
bool scd41DriverRead(uint16_t &co2ppm);
