#pragma once
#include <stdint.h>
#include <time.h>

/// Loads the time kept by the DS3231, so schedules work straight after power-up.
void clockInit();
/// Time sent by the app: seconds since 1970 (UTC) and the local offset in minutes.
void clockSet(int64_t utcSeconds, int offsetMinutes);
/// Starts internet time sync once Wi-Fi is connected.
void clockStartSync();
/// Local time; false until the clock has been set.
bool clockLocal(struct tm &out);
