/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (CFG) Board Config
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  CONFIG
 *
 *  \brief    Public definitions and declarations for the Board Config module
 */

#pragma once
// M5Stack Dial pins. The fan-driver board plugs into PORT.A (J4) and PORT.B (J5).
// The screen, touch and backlight pins are handled by M5GFX.
#include "driver/gpio.h"

namespace board {
constexpr gpio_num_t RelayCapA = GPIO_NUM_13;
constexpr gpio_num_t RelayCapB = GPIO_NUM_15;
constexpr gpio_num_t RelayBypass = GPIO_NUM_1;
constexpr gpio_num_t EncoderA = GPIO_NUM_41;
constexpr gpio_num_t EncoderB = GPIO_NUM_40;
constexpr gpio_num_t Button = GPIO_NUM_42;  // press the screen
constexpr gpio_num_t Buzzer = GPIO_NUM_3;
constexpr gpio_num_t PowerHold = GPIO_NUM_46;
constexpr int InternalI2cPort = 1;  // as set up by M5GFX for touch and the clock chip
constexpr int InternalSda = 11;
constexpr int InternalScl = 12;
}  // namespace board
