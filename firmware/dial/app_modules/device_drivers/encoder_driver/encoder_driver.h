/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (ENC) Encoder Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the Encoder Driver module
 */

#pragma once

void encoderDriverInit();
/// Quadrature counts since start-up (4 per click of the ring), positive clockwise.
int encoderDriverCount();
bool encoderDriverPressed();
