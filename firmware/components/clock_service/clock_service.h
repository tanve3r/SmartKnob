/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (CLK) Clock Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the Clock Service module
 */

#pragma once
#include <stdint.h>
#include <time.h>

/// A battery-backed clock chip holding UTC.
struct ClockRtc {
  bool (*get)(struct tm &utc);
  bool (*set)(const struct tm &utc);
};

/// Loads the time kept by the RTC, so schedules work straight after power-up.
void clockInit(const ClockRtc &rtc);
/// Time sent by the app: seconds since 1970 (UTC) and the local offset in minutes.
void clockSet(int64_t utcSeconds, int offsetMinutes);
/// Starts internet time sync once Wi-Fi is connected.
void clockStartSync();
/// Local time; false until the clock has been set.
bool clockLocal(struct tm &out);
