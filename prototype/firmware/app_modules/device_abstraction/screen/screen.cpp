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

#include <stdio.h>
#include <string.h>

#include "oled_driver.h"

static char shown[200];

void screenInit() { oledDriverInit(); }

void screenShow(const char *title, const char *const *lines, int count) {
  char text[200];
  int used = snprintf(text, sizeof(text), "%s", title);
  for (int i = 0; i < count && used < static_cast<int>(sizeof(text)); i++) {
    used += snprintf(text + used, sizeof(text) - used, " | %s", lines[i]);
  }
  if (strcmp(text, shown) == 0) return;
  strcpy(shown, text);
  printf("%s\n", text);
  oledDriverClear();
  oledDriverText(0, title);
  for (int i = 0; i < count && i < 6; i++) oledDriverText(2 + i, lines[i]);
  oledDriverFlush();
}
