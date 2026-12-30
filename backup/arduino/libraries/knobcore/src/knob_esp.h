/*******************************************************************************
 *  PROJECT          SmartKnob
 *  COMP_ABBREV      (KNC) Knob Control Logic
 *  AUTHOR           Tanveer
 ******************************************************************************/

/******************************************************************************/
/* DOCUMENTATION                                                              */
/******************************************************************************/
/** \file
 *
 *  \ingroup  LIBRARY
 *
 *  \brief    Public definitions and declarations for the Knob Control Logic module
 */

#pragma once
// ESP32 helpers shared by the knob and pod sketches (not used by the PC tests).
#ifdef ARDUINO

#include <Preferences.h>
#include <mbedtls/md.h>
#include <string.h>

#include "knobcore.h"

namespace knob {

inline void hmacTag(const uint8_t *secret, const uint8_t *data, size_t len, uint8_t *tag) {
  uint8_t full[32];
  mbedtls_md_hmac(mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), secret, 16, data, len, full);
  memcpy(tag, full, TagLen);
}

/// Message counter that keeps increasing across reboots, so old frames cannot be replayed.
class SequenceCounter {
 public:
  void begin() {
    Preferences prefs;
    prefs.begin("seq", false);
    const uint32_t boot = prefs.getUInt("boot", 0) + 1;
    prefs.putUInt("boot", boot);
    prefs.end();
    value_ = static_cast<uint64_t>(boot) << 32;
  }
  uint64_t next() { return ++value_; }

 private:
  uint64_t value_ = 0;
};

}  // namespace knob
#endif
