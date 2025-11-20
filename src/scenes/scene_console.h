#pragma once

#include <string>
#include <stdint.h>

extern uint16_t SCENE_CONSOLE;
// FORCE sends the start sequence again even if scene is already active
extern uint16_t SCENE_CONSOLE_FORCE;

extern std::string scene_name_console;
void register_scene_console(void);

// the consoles which can be selected in this activity
extern const std::string console_ps4;
extern const std::string console_ps3;
extern const std::string console_switch;
// activates the activity if needed and sets up the TV and the Bose for the console.
// Must not be called while the screen handles a touch event, as activating the activity rebuilds the screen
void scene_console_select(const std::string &console);
