#include <SDL2/SDL.h>

#include "hardware_general_hal_windows_linux.h"
#include "keypad_gui/keypad_gui.h"
#include "simulator_state.h"

// The remote has no display: the simulator shows the keypad (with the backlight of its keys) and, next to it, the window
// with the controls of the simulated hardware.
void init_hardware_general_HAL(void) {
  SDL_Init(SDL_INIT_VIDEO);
  SDL_Window *window = keypad_gui_setup();
  if (window == NULL) return;

  // Arrange our windows nicely: the keypad and the hardware window next to it, in the middle of the display
  SDL_Rect display;
  SDL_GetDisplayBounds(0, &display);
  int windowW, windowH;
  SDL_GetWindowSize(window, &windowW, &windowH);
  const int hardwareWindowW = 340;
  int x = display.x + (display.w - (windowW + 10 + hardwareWindowW)) / 2;
  int y = display.y + (display.h - windowH) / 2 - 20;
  if (y < display.y) y = display.y;
  SDL_SetWindowPosition(window, x, y);
  SDL_RaiseWindow(window);

  // The window with the controls of the simulated hardware (battery, Wi-Fi, Bluetooth), right of the remote
  simulator_panel_start(x + windowW + 10, y);
}

void init_i2cBus_HAL(void) {}
