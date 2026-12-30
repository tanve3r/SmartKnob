/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SCR) Screen
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_ABSTRACTION
 *
 *  \brief    Public definitions and declarations for the Screen module
 */

#pragma once
// The round 240 x 240 screen, drawn off-screen and then shown in one go.
#include <M5GFX.h>

void screenInit();
/// Draw here, then call screenShow().
M5Canvas &screenCanvas();
void screenShow();
void screenDim(bool dim);
