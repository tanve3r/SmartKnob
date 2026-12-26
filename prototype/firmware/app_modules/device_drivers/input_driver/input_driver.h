#pragma once
#include "driver/gpio.h"

void inputDriverInit();  // encoder and buttons; installs the GPIO ISR service
int inputDriverEncoderSteps();  // total detents turned since start
bool inputDriverDown(gpio_num_t button);
