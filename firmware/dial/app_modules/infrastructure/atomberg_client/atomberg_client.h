/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (ATB) Atomberg Client
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Public definitions and declarations for the Atomberg Client module
 */

#pragma once
// Local UDP control of Atomberg smart fans (no cloud). Needs Wi-Fi.

void atombergClientInit();
/// Remembers the address of fans that broadcast on the network.
void atombergClientTick();
/// Uses `ip`, or if it is empty the last fan heard.
bool atombergClientSend(const char *ip, int level);
