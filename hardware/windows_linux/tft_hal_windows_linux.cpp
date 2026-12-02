#include <stdio.h>
#include <stdint.h>

#include "keypad_gui/keypad_gui.h"

uint8_t backlightBrightness = 255;

void update_backlightBrightness_HAL(void) {
  keypad_gui_refresh();
};
uint8_t get_backlightBrightness_HAL() {
  return backlightBrightness;
};
void set_backlightBrightness_HAL(uint8_t aBacklightBrightness) {
  backlightBrightness = aBacklightBrightness;
  printf("backlight brightness set to %u\r\n", aBacklightBrightness);
};
