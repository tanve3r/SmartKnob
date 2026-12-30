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
// Room-pod PCB pinout (hardware/room-pod).
#include "driver/gpio.h"

namespace board {
constexpr gpio_num_t Sda = GPIO_NUM_4;
constexpr gpio_num_t Scl = GPIO_NUM_5;
constexpr gpio_num_t LedGreen = GPIO_NUM_0;
constexpr gpio_num_t LedRed = GPIO_NUM_1;
constexpr gpio_num_t Button = GPIO_NUM_9;  // BOOT
constexpr gpio_num_t IrTx = GPIO_NUM_6;
constexpr gpio_num_t IrRx = GPIO_NUM_7;
constexpr gpio_num_t RfTx = GPIO_NUM_10;  // optional 433 MHz module on J2
constexpr gpio_num_t RfRx = GPIO_NUM_3;   // optional 433 MHz module on J3
// The SHT40 sits next to a 3.3 V regulator; adjust after comparing with a thermometer.
constexpr float TemperatureOffsetC = 0.0f;
}  // namespace board
