// Placeholder entry point so the device env builds before Task 6 wires up the real loop.
#include <Arduino.h>
#include <lvgl.h>

#include "ui/flap_row.h"

void setup() { lv_init(); }
void loop() { delay(1000); }
