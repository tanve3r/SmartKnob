#pragma once

void ds18b20DriverInit();
/// Starts a conversion; the result is ready 750 ms later. False if no sensor answers.
bool ds18b20DriverStart();
bool ds18b20DriverRead(float &temperatureC);
