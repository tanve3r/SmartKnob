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

struct Input {
  int turn;    // clicks of the ring, positive clockwise
  bool click;  // short press, reported on release
  bool hold;   // press longer than half a second
};

void userInputInit();
Input userInputPoll();
