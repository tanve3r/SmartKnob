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
 *  \brief    Screen source file
 */

#include "screen.h"

static M5GFX display;
static M5Canvas canvas(&display);
static constexpr uint8_t Bright = 150, Dimmed = 25;

void screenInit() {
  display.init();  // M5GFX recognises the Dial
  display.setBrightness(Bright);
  canvas.setColorDepth(8);  // no PSRAM: keep the frame buffer small
  canvas.createSprite(240, 240);
  canvas.setTextDatum(lgfx::middle_center);
}

M5Canvas &screenCanvas() { return canvas; }
void screenShow() { canvas.pushSprite(0, 0); }
void screenDim(bool dim) { display.setBrightness(dim ? Dimmed : Bright); }
