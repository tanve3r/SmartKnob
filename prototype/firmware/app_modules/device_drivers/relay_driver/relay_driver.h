#pragma once
#include <stdint.h>

void relayDriverInit();
void relayDriverWrite(uint8_t mask);  // bit 0 = module input IN1
