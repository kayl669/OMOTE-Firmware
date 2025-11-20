#include <map>
#include "scenes/scene_console.h"
#include "applicationInternal/keys.h"
#include "applicationInternal/scenes/sceneRegistry.h"
#include "applicationInternal/hardware/hardwarePresenter.h"
#include "applicationInternal/gui/guiMemoryOptimizer.h"
// devices
#include "devices/TV/device_sonyTV/device_sonyTV.h"
#include "devices/AVreceiver/device_boseAmp/device_boseAmp.h"
#include "applicationInternal/commandHandler.h"
// guis
#include "guis/gui_tv.h"

uint16_t SCENE_CONSOLE         ; //"Scene_console"
uint16_t SCENE_CONSOLE_FORCE   ; //"Scene_console_force"

const std::string console_ps4 = "PS4";
const std::string console_ps3 = "PS3";
const std::string console_switch = "Switch";

std::map<char, repeatModes> key_repeatModes_console;
std::map<char, uint16_t> key_commands_short_console;
std::map<char, uint16_t> key_commands_long_console;

void scene_setKeys_console() {
  key_repeatModes_console = {
    {KEY_STOP  , SHORT_REPEATED   },  {KEY_REWI  , SHORT            },  {KEY_PLAY  , SHORT            },  {KEY_FORW  , SHORT_REPEATED   },
    {KEY_CONF  , SHORT            },                                                                      {KEY_INFO  , SHORT            },
                                                        {KEY_UP   , SHORT_REPEATED   },
                       {KEY_LEFT , SHORT_REPEATED   },  {KEY_OK   , SHORT            },  {KEY_RIGHT, SHORT_REPEATED   },
                                                        {KEY_DOWN , SHORT_REPEATED   },
    {KEY_BACK  , SHORT            },                                                                       {KEY_SRC,   SHORT            },
    {KEY_VOLUP , SHORT            },                    {KEY_MUTE   , SHORT          },                    {KEY_CHUP , SHORT            },
    {KEY_VOLDO , SHORT            },                    {KEY_REC    , SHORT          },                    {KEY_CHDOW, SHORT            },
  };

  // The default keys are used for all consoles. They are sent by infrared to the TV, which can pass them on
  // over HDMI-CEC
  key_commands_short_console = {
  };

  key_commands_long_console = {
  };

}

void scene_start_sequence_console(void) {
  // the console is selected afterwards, with the buttons on the screen
  executeCommand(SONY_POWER_ON);
  delay(500);
  executeCommand(BOSE_POWER_ON);
  // show the tab with the buttons of the consoles
  currentStartTab = 3;
  currentIndex = 2;
}

void scene_end_sequence_console(void) {
}

std::string scene_name_console = "Jouer a la console"; // the font has no accented characters

void scene_console_select(const std::string &console) {
  if (gui_memoryOptimizer_getActiveSceneName() != scene_name_console) {
    executeCommand(SCENE_CONSOLE);
    delay(500);
  }

  executeCommand(SONY_POWER_ON);
  delay(500);
  executeCommand(SONY_INPUT_HDMI_3);
  delay(500);
  executeCommand(BOSE_POWER_ON);
  delay(500);
  if (console == console_ps4) {
    executeCommand(BOSE_GAME);
  } else if (console == console_ps3) {
    executeCommand(BOSE_DVR);
  } else {
    executeCommand(BOSE_CBL_SAT);
  }
}

void register_scene_console(void) {
  register_command(&SCENE_CONSOLE,       makeCommandData(SCENE, {scene_name_console}));
  register_command(&SCENE_CONSOLE_FORCE, makeCommandData(SCENE, {scene_name_console, "FORCE"}));

  // no scene specific gui list: the main gui list is used, so that sliding between the screens works

  register_scene(
    scene_name_console,
    & scene_setKeys_console,
    & scene_start_sequence_console,
    & scene_end_sequence_console,
    & key_repeatModes_console,
    & key_commands_short_console,
    & key_commands_long_console,
    NULL,
    SCENE_CONSOLE);
}
