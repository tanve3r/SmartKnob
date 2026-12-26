#pragma once

enum class Led { Green, Orange, Red, White };

void indicatorDriverInit();
void indicatorDriverLed(Led led, bool on);
void indicatorDriverBeep(int times);
void indicatorDriverAllOff();
