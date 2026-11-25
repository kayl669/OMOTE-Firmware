#include <stdint.h>
#include <SDL2/SDL.h>

#include "keypad_gui/keypad_gui.h"
#include "simulator_state.h"

void init_keys_HAL(void) {
}

// has to be exactly the same structure as in hardwarePresenter.h
const uint8_t keypadROWS = 5; //five rows
const uint8_t keypadCOLS = 5; //five columns
enum keypad_rawKeyStates {IDLE_RAW, PRESSED_RAW,       RELEASED_RAW};
struct rawKey {
  unsigned long timestampReceived;
  char keyChar;
  keypad_rawKeyStates rawKeyState;
};
#if(OMOTE_HARDWARE_REV >= 5)
uint8_t keyboardBrightness = 255;
#endif

void keys_getKeys_HAL(void* ptr, unsigned long currentMillis) {

  // the mouse clicks on the window of the keypad arrive here
  keypad_gui_pumpEvents();

  if (keyEventsQueue.empty()) {
    return;
  }

  // https://stackoverflow.com/questions/68788080/is-it-possible-to-pass-a-2d-array-using-a-void-pointer-in-c
  // https://www.geeksforgeeks.org/pass-2d-array-parameter-c/
  // https://stackoverflow.com/questions/16724368/how-to-pass-a-2d-array-by-pointer-in-c
  // cast the pointer to the same structure as in hardwarePresenter.h
  rawKey (*rawKeys)[keypadCOLS] = static_cast<rawKey (*)[keypadCOLS]>(ptr);

  // a key wakes the remote, and is not used for anything else, like on the device
  if (simState.sleeping) {
    simState.wakeRequested = true;
    keyEventsQueue.pop();
    return;
  }

  // get first event in queue
  KeyEvent event = keyEventsQueue.front();

  // get the row and col from the lastActiveKey
  uint8_t row = event.keyCode / keypadROWS;
  uint8_t col = event.keyCode % keypadCOLS;

  rawKeys[row][col].timestampReceived = currentMillis;

  rawKeys[row][col].keyChar = event.keyChar;
  if (event.keyState == PRESSED_SIMULATOR) {
    rawKeys[row][col].rawKeyState = PRESSED_RAW;

  } else if (event.keyState == RELEASED_SIMULATOR) {
    rawKeys[row][col].rawKeyState = RELEASED_RAW;
  }

  // printf("simulator key event: %c, %d %d, %d, removed from queue\r\n", rawKeys[row][col].keyChar, row, col, rawKeys[row][col].rawKeyState);
  // remove first event
  keyEventsQueue.pop();
}

#if(OMOTE_HARDWARE_REV >= 5)
// The keyboard backlight of the device is shown by lighting the outline of the keys. Same behaviour as the device:
// a short blink that ends by itself, a long blink that lasts until it is disabled (it has priority).
static unsigned long blinkStartTime = 0;
static unsigned long blinkDurationMs = 0; // 0 means that there is no blinking in progress
static uint16_t blinkPhaseMs = 1;         // duration of each "on" and each "off" phase
static uint8_t blinkBrightness = 0;
static unsigned long longBlinkStartTime = 0;
static bool longBlinkEnabled = false;
static uint16_t longBlinkPhaseMs = 1;
static uint8_t longBlinkBrightness = 0;

static unsigned long nowMs() { return SDL_GetTicks64(); }

void blink_keyboardBacklight_HAL(uint32_t durationMs, uint16_t phaseMs, uint8_t brightness) {
  blinkStartTime = nowMs();
  blinkDurationMs = durationMs;
  blinkPhaseMs = phaseMs < 1 ? 1 : phaseMs;
  blinkBrightness = brightness;
}

void set_keyboardBacklightLongBlink_HAL(bool enabled, uint16_t phaseMs, uint8_t brightness) {
  // only restart the blink cycle when it gets enabled, not every time this is called
  if (enabled && !longBlinkEnabled) {
    longBlinkStartTime = nowMs();
  }
  longBlinkEnabled = enabled;
  longBlinkPhaseMs = phaseMs < 1 ? 1 : phaseMs;
  longBlinkBrightness = brightness;
}

void update_keyboardBrightness_HAL(void) {
  int level;
  if (simState.sleeping) {
    level = 0;
  } else if (longBlinkEnabled) {
    level = (((nowMs() - longBlinkStartTime) / longBlinkPhaseMs) % 2 == 0) ? longBlinkBrightness : 0;
  } else if (blinkDurationMs > 0 && nowMs() - blinkStartTime < blinkDurationMs) {
    level = (((nowMs() - blinkStartTime) / blinkPhaseMs) % 2 == 0) ? blinkBrightness : 0;
  } else {
    blinkDurationMs = 0;
    level = keyboardBrightness;
  }
  simState.keyboardLevel = level;
  // redraw only when the level changed, in steps of 4 to keep the drawing cheap while it blinks or fades
  static int shownLevel = -1;
  if (level / 4 != shownLevel / 4 || shownLevel < 0) {
    shownLevel = level;
    keypad_gui_showBacklight(level);
  }
}

uint8_t get_keyboardBrightness_HAL() {
  return keyboardBrightness;
};
void set_keyboardBrightness_HAL(uint8_t aKeyboardBrightness) {
  keyboardBrightness = aKeyboardBrightness;
};
#endif