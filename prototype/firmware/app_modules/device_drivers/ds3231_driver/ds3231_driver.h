#pragma once
#include <time.h>

/// Clock kept in UTC. False if the module does not answer or holds no valid date.
bool ds3231DriverGet(struct tm &out);
bool ds3231DriverSet(const struct tm &value);
