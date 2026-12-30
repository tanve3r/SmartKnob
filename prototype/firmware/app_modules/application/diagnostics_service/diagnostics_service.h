/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (DIA) Diagnostics Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  APPLICATION
 *
 *  \brief    Public definitions and declarations for the Diagnostics Service module
 */

#pragma once
#include "user_input.h"

// One screen per part of the board; each is called repeatedly while open.
void diagI2cScan(const Input &in);
void diagSensors(const Input &in);
void diagIndicators(const Input &in);
void diagKnob(const Input &in);
void diagRemote(const Input &in);
void diagFanSteps(const Input &in);
void diagTriac(const Input &in);
void diagRadio(const Input &in);
void diagFanKind(const Input &in);
