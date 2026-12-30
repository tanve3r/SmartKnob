/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (UIS) UI Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Public definitions and declarations for the UI Service module
 */

#pragma once
// Screens and menu of the round display: turn = speed or target, press = mode, hold = menu.
#include "user_input.h"

void uiServiceInit();
void uiServiceTick(const Input &input);
