/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (SET) Settings Store
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  SHARED
 *
 *  \brief    Public definitions and declarations for the Settings Store module
 */

#pragma once
#include <stddef.h>
#include <stdint.h>

void settingsInit(const char *space = "poc");
uint32_t settingsGet(const char *key, uint32_t fallback);
void settingsSet(const char *key, uint32_t value);
/// Returns false if `key` is missing or larger than `size`.
bool settingsGetBlob(const char *key, void *data, size_t size);
void settingsSetBlob(const char *key, const void *data, size_t size);
