/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (WEB) Web Service
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Public definitions and declarations for the Web Service module
 */

#pragma once
/// HTTP upload of new firmware over Wi-Fi: POST /ota with the token the app received over
/// Bluetooth. Only reachable by someone who has that token.
void webServiceStart();
const char *webServiceOtaToken();
