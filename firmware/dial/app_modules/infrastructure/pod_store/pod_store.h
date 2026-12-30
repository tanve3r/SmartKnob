/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (PST) Pod Store
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  INFRASTRUCTURE
 *
 *  \brief    Public definitions and declarations for the Pod Store module
 */

#pragma once
// Holds an uploaded room-pod image in the "podfw" partition until it has been sent on.
#include <stddef.h>
#include <stdint.h>

void podStoreInit();
/// Each returns nullptr on success, else a reason.
const char *podStoreBegin(size_t size);
const char *podStoreWrite(const uint8_t *data, size_t length);
const char *podStoreEnd();  // checks it is a room-pod image
void podStoreAbort();
bool podStoreReceiving();
size_t podStoreWritten();
size_t podStoreExpected();
/// Once after a successful upload: gives its size and version.
bool podStoreTakeReady(size_t &size, char *version, size_t versionSize);
bool podStoreRead(size_t offset, void *data, size_t length);
