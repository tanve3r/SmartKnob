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
// Pin map of the prototype motherboard (prototype/design.py).
#include "driver/gpio.h"

namespace board {

constexpr gpio_num_t Sda = GPIO_NUM_8, Scl = GPIO_NUM_9;
constexpr gpio_num_t EncoderA = GPIO_NUM_4, EncoderB = GPIO_NUM_5, KnobSwitch = GPIO_NUM_6;
constexpr gpio_num_t Button = GPIO_NUM_7, BootButton = GPIO_NUM_0;
constexpr gpio_num_t Ds18b20 = GPIO_NUM_15, IrRx = GPIO_NUM_16, IrTx = GPIO_NUM_17, Buzzer = GPIO_NUM_18;
constexpr gpio_num_t LedGreen = GPIO_NUM_10, LedOrange = GPIO_NUM_11, LedRed = GPIO_NUM_12,
                     LedWhite = GPIO_NUM_13;
constexpr gpio_num_t Triac = GPIO_NUM_14, ZeroCross = GPIO_NUM_21;
constexpr gpio_num_t Relays[] = {GPIO_NUM_39, GPIO_NUM_40, GPIO_NUM_41, GPIO_NUM_42};
constexpr bool RelayActiveLow = true;  // most 5 V relay modules; change if relays are on at start-up

}  // namespace board
