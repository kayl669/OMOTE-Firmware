#pragma once

#include <string>
#include "applicationInternal/backlightSignal.h"

BacklightSignalSettings get_backlightSignalSettings_HAL();
void set_backlightSignalSettings_HAL(BacklightSignalSettings aSettings);

void init_preferences_HAL(void);
void save_preferences_HAL(void);

std::string get_activeScene_HAL();
void set_activeScene_HAL(std::string anActiveScene);
std::string get_activeGUIname_HAL();
void set_activeGUIname_HAL(std::string anActiveGUIname);
int get_activeGUIlist_HAL();
void set_activeGUIlist_HAL(int anActiveGUIlist);
int get_activeTab_HAL();
void set_activeTab_HAL(int anActiveTab);
std::string get_freeboxBLEAddress_HAL();
void set_freeboxBLEAddress_HAL(std::string anAddress);
int get_lastActiveGUIlistIndex_HAL();
void set_lastActiveGUIlistIndex_HAL(int aGUIlistIndex);

// small integer settings of the user interface (theme, swipe style...). Saved immediately in their own namespace
int get_uiSetting_HAL(const char* key, int defaultValue);
void set_uiSetting_HAL(const char* key, int value);
