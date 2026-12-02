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

// the screen of the remote, in the middle of the window: lvgl draws an area (the whole screen is shown after the last one),
// and the mouse is its touch panel
void simulator_screen_update(int x1, int y1, int x2, int y2, const void* pixels, bool last);
void simulator_screen_getPointer(int* x, int* y, bool* pressed);

// A queue for all mouse events between two loops
extern std::queue<KeyEvent> keyEventsQueue;

// lights the outline of the keys, level 0 (off) to 255 (full): the backlight of the keyboard
void keypad_gui_showBacklight(int level);

// redraws the window when the remote went to sleep or woke up
void keypad_gui_refresh(void);
