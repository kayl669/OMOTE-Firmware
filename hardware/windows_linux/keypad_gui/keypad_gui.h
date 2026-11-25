#pragma once

#include <SDL2/SDL.h>
#include <queue>

enum guiKeyStates {IDLE_SIMULATOR, PRESSED_SIMULATOR, RELEASED_SIMULATOR};

const char NO_KEY = '\0';
struct KeyEvent {
  char keyChar;
  int keyCode;
  guiKeyStates keyState;
};

// creates the window of the remote: upper keys, screen, lower keys
SDL_Window* keypad_gui_setup();

// A queue for all mouse events between two loops
extern std::queue<KeyEvent> keyEventsQueue;

// lights the outline of the keys, level 0 (off) to 255 (full): the backlight of the keyboard
void keypad_gui_showBacklight(int level);

// handles the events of the window (mouse, close)
void keypad_gui_pumpEvents(void);
