/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SMS) Smart Mode Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Public definitions and declarations for the Smart Mode Service module
 */

#pragma once
#include "user_input.h"

/// The product screen: shows what the fan controller is doing and lets the knob change it.
void smartModeStep(const Input &in);
