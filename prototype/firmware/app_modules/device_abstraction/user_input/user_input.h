#pragma once

/// One poll of the knob, buttons and serial console.
struct Input {
  int turn = 0;
  bool select = false, back = false;
};

void userInputInit();
Input userInputPoll();
