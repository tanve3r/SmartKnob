#pragma once

void screenInit();
/// Title plus up to six lines. Changes are also printed on the serial console.
void screenShow(const char *title, const char *const *lines, int count);
