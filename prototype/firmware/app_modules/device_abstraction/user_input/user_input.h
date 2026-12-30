/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (UIN) User Input
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Public definitions and declarations for the User Input module
 */

#pragma once

/// One poll of the knob, buttons and serial console.
struct Input {
  int turn = 0;
  bool select = false, back = false;
};

void userInputInit();
Input userInputPoll();
