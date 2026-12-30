/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (IRD) IR Driver
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  DEVICE_DRIVERS
 *
 *  \brief    Public definitions and declarations for the IR Driver module
 */

#pragma once
#include <stdint.h>

#include "driver/rmt_types.h"

constexpr int IrMaxSymbols = 128;

/// A learned remote frame, stored with "carrier on" as level 1.
struct IrCode {
  uint16_t count;
  rmt_symbol_word_t symbols[IrMaxSymbols];
};

void irDriverInit();
/// Waits for one key press on a remote. False on timeout or if only noise arrived.
bool irDriverLearn(IrCode &code, uint32_t timeoutMs);
void irDriverSend(const IrCode &code);
