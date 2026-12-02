#include <lvgl.h>
#include <stdio.h>
#include <string>
#include "applicationInternal/hardware/hardwarePresenter.h"
#include "applicationInternal/memoryUsage.h"
#include "applicationInternal/gui/guiBase.h"
#include "applicationInternal/gui/guiRegistry.h"
#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/commandHandler.h"
#include "applicationInternal/scenes/sceneRegistry.h"
#include "applicationInternal/keys.h"
#include "applicationInternal/omote_log.h"
#include "guis/gui_settings.h"

// The settings are a home page (battery card and a list of rows) and sub pages, in the style of the "Stormy"
// settings of OpenRemote. Everything lives in one tab; going to a sub page rebuilds the content of the tab.
// With the original look (GUI_THEME_OPENREMOTE 0) the same pages are shown, only the colours change.

lv_obj_t* objBattSettingsVoltage;
lv_obj_t* objBattSettingsPercentage;

enum SettingsPage {
  PAGE_HOME,
  PAGE_WIFI,
  PAGE_DISPLAY,
  PAGE_APPEARANCE,
  PAGE_KEYBOARD,
  PAGE_BATTERY,
  PAGE_DEBUG,
  PAGE_ABOUT,
};

#define STR__(x) #x
#define STR_(x) STR__(x)

static lv_obj_t* settingsTab = NULL;
static int currentPage = PAGE_HOME;
static int nextPage = PAGE_HOME;
static int batteryRange = 0;
static lv_obj_t* batteryChart = NULL;
static lv_obj_t* batteryStatsLabel = NULL;

static void buildPage(int page);

// ---- event handlers of the controls ----------------------------------------------------------------------

static void bl_slider_event_cb(lv_event_t* e) {
  int32_t value = lv_slider_get_value(lv_event_get_target(e));
  if (value < 60)  value = 60;
  if (value > 255) value = 255;
  set_backlightBrightness(value);
}

#if (OMOTE_HARDWARE_REV >= 5)
static void kb_slider_event_cb(lv_event_t* e) {
  int32_t value = lv_slider_get_value(lv_event_get_target(e));
  if (value < 0)   value = 0;
  if (value > 255) value = 255;
  set_keyboardBrightness(value);
}
#endif

static void WakeEnableSetting_event_cb(lv_event_t* e) {
  set_wakeupByIMUEnabled(lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED));
}

static void timout_event_cb(lv_event_t* e) {
  uint16_t selected = lv_dropdown_get_selected(lv_event_get_target(e));
  switch (selected) {
    case 0: {set_sleepTimeout(  10000); break;}
    case 1: {set_sleepTimeout(  20000); break;}
    case 2: {set_sleepTimeout(  40000); break;}
    case 3: {set_sleepTimeout(  60000); break;}
    case 4: {set_sleepTimeout( 180000); break;}
    case 5: {set_sleepTimeout( 600000); break;}
    case 6: {set_sleepTimeout(3600000); break;}
  }
  omote_log_v("New timeout: %lu ms\r\n", get_sleepTimeout());
  setLastActivityTimestamp();
  // save preferences now, otherwise if you set a very big timeout and upload your firmware again, it never got saved
  save_preferences();
}

static void motion_threshold_event_cb(lv_event_t* e) {
  uint16_t selected = lv_dropdown_get_selected(lv_event_get_target(e));
  switch (selected) {
    case 0: {set_motionThreshold(120); break;}
    case 1: {set_motionThreshold( 80); break;}
    case 2: {set_motionThreshold( 50); break;}
  }
  omote_log_v("New motion threshold: %lu\r\n", get_motionThreshold());
  save_preferences();
}

static void showMemoryUsage_event_cb(lv_event_t* e) {
  setShowMemoryUsage(lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED));
}

static void preset_event_cb(lv_event_t* e)       { guiTheme_setPreset(lv_dropdown_get_selected(lv_event_get_target(e))); }
static void swipeStyle_event_cb(lv_event_t* e)   { guiTheme_setSwipeStyle(lv_dropdown_get_selected(lv_event_get_target(e))); }
static void swipeMs_event_cb(lv_event_t* e)      { guiTheme_setSwipeMs(lv_slider_get_value(lv_event_get_target(e))); }
static void boxes_event_cb(lv_event_t* e)        { guiTheme_setActivityBoxes(lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED)); }
static void textSize_event_cb(lv_event_t* e)     { guiTheme_setActivityTextSize(lv_dropdown_get_selected(lv_event_get_target(e))); }
static void tileSize_event_cb(lv_event_t* e)     { guiTheme_setTileSize(lv_dropdown_get_selected(lv_event_get_target(e))); }
static void showClock_event_cb(lv_event_t* e)    { guiTheme_setShowClock(lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED)); }
static void menuStyle_event_cb(lv_event_t* e) {
  guiTheme_setMenuStyle(lv_dropdown_get_selected(lv_event_get_target(e)));
  buildPage(currentPage);
}

static void updateBatteryStats() {
  if (batteryStatsLabel == NULL) return;
  int minimum, maximum, average;
  if (guiTheme_powerStats(batteryRange, &minimum, &maximum, &average)) {
    lv_label_set_text_fmt(batteryStatsLabel, "Min %d%%   Max %d%%   Avg %d%%", minimum, maximum, average);
  } else {
    lv_label_set_text(batteryStatsLabel, "Not enough history yet");
  }
}

static void batteryRange_event_cb(lv_event_t* e) {
  batteryRange = lv_dropdown_get_selected(lv_event_get_target(e));
  if (batteryChart != NULL) guiTheme_powerFillChart(batteryChart, batteryRange);
  updateBatteryStats();
}

// ---- navigation --------------------------------------------------------------------------------------------

static void navigateAsync(void*) {
  if (settingsTab != NULL) buildPage(nextPage);
}

// not from inside the event of an object that is going to be deleted: do it a moment later
static void goToPage(int page) {
  nextPage = page;
  lv_async_call(navigateAsync, NULL);
}

static void rowClicked_cb(lv_event_t* e) {
  goToPage((int)(intptr_t)lv_event_get_user_data(e));
}

static void backClicked_cb(lv_event_t* e) {
  goToPage(PAGE_HOME);
}

static void focusBack() {
  if (currentPage != PAGE_HOME) goToPage(PAGE_HOME);
}

// ---- building blocks ----------------------------------------------------------------------------------------

static lv_color_t textColor() { return lv_color_white(); }

static void makeFocusable(lv_obj_t* obj) {
  // red outline when the object is selected with the keys of the remote
  lv_obj_set_style_outline_color(obj, lv_color_make(255, 69, 58), LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  lv_obj_set_style_outline_width(obj, 2, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  lv_obj_set_style_outline_pad(obj, 1, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  lv_obj_set_style_outline_opa(obj, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
}

static void addTitleSection(const char* text) {
  lv_obj_t* label = lv_label_create(settingsTab);
  lv_label_set_text(label, text);
#if (GUI_THEME_OPENREMOTE == 1)
  guiTheme_styleSectionLabel(label);
#endif
}

static lv_obj_t* addCard() {
  lv_obj_t* card = lv_obj_create(settingsTab);
  lv_obj_set_width(card, lv_pct(100));
  lv_obj_set_height(card, LV_SIZE_CONTENT);
#if (GUI_THEME_OPENREMOTE == 1)
  guiTheme_styleSettingsCard(card);
#else
  lv_obj_set_style_bg_color(card, color_primary, LV_PART_MAIN);
  lv_obj_set_style_border_width(card, 0, LV_PART_MAIN);
#endif
  lv_obj_set_style_pad_all(card, 6, LV_PART_MAIN);
  lv_obj_set_style_pad_row(card, 2, LV_PART_MAIN);
  lv_obj_set_layout(card, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  return card;
}

static lv_obj_t* addRowBase(lv_obj_t* card, const char* text) {
  lv_obj_t* row = lv_obj_create(card);
  lv_obj_remove_style_all(row);
  lv_obj_set_width(row, lv_pct(100));
  lv_obj_set_height(row, 32);
  lv_obj_set_layout(row, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(row, 8, LV_PART_MAIN);
  lv_obj_set_style_pad_hor(row, 4, LV_PART_MAIN);
  lv_obj_t* label = lv_label_create(row);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_color(label, textColor(), LV_PART_MAIN);
  return row;
}

// row that opens a sub page. value is shown on the right, followed by a chevron
static void addLinkRow(lv_obj_t* card, const char* text, const char* value, int page) {
  lv_obj_t* row = addRowBase(card, text);
  lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(row, lv_color_make(43, 123, 255), LV_PART_MAIN | LV_STATE_PRESSED);
  lv_obj_set_style_bg_opa(row, 90, LV_PART_MAIN | LV_STATE_PRESSED);
  makeFocusable(row);
  lv_obj_t* right = lv_label_create(row);
  lv_label_set_text_fmt(right, "%s %s", value, LV_SYMBOL_RIGHT);
  lv_obj_set_style_text_color(right, guiTheme_mutedTextColor(), LV_PART_MAIN);
  lv_obj_add_event_cb(row, rowClicked_cb, LV_EVENT_CLICKED, (void*)(intptr_t)page);
  guiTheme_focusAdd(row);
}

static void addInfoRow(lv_obj_t* card, const char* text, const char* value) {
  lv_obj_t* row = addRowBase(card, text);
  lv_obj_t* right = lv_label_create(row);
  lv_label_set_text(right, value);
  lv_obj_set_style_text_color(right, guiTheme_mutedTextColor(), LV_PART_MAIN);
}

static lv_obj_t* addSwitchRow(lv_obj_t* card, const char* text, bool checked, lv_event_cb_t cb) {
  lv_obj_t* row = addRowBase(card, text);
  lv_obj_t* toggle = lv_switch_create(row);
  lv_obj_set_size(toggle, 40, 22);
  guiTheme_styleSwitch(toggle);
  if (checked) lv_obj_add_state(toggle, LV_STATE_CHECKED);
  lv_obj_add_event_cb(toggle, cb, LV_EVENT_VALUE_CHANGED, NULL);
  guiTheme_focusAdd(toggle);
  return toggle;
}

static lv_obj_t* addDropdownRow(lv_obj_t* card, const char* text, const char* options, int selected, lv_event_cb_t cb) {
  lv_obj_t* row = addRowBase(card, text);
  lv_obj_t* drop = lv_dropdown_create(row);
  lv_dropdown_set_options(drop, options);
  lv_dropdown_set_selected(drop, selected);
  lv_dropdown_set_selected_highlight(drop, true);
  lv_obj_set_size(drop, 90, 24);
  lv_obj_set_style_pad_top(drop, 1, LV_PART_MAIN);
  guiTheme_styleDropdown(drop);
  lv_obj_add_event_cb(drop, cb, LV_EVENT_VALUE_CHANGED, NULL);
  guiTheme_focusAdd(drop);
  return drop;
}

static lv_obj_t* addSliderRow(lv_obj_t* card, const char* text, int minimum, int maximum, int value, lv_event_cb_t cb, lv_event_code_t code) {
  lv_obj_t* row = addRowBase(card, text);
  lv_obj_t* slider = lv_slider_create(row);
  lv_slider_set_range(slider, minimum, maximum);
  lv_slider_set_value(slider, value, LV_ANIM_OFF);
  lv_obj_set_size(slider, 110, 10);
  guiTheme_styleSlider(slider);
  lv_obj_add_event_cb(slider, cb, code, NULL);
  guiTheme_focusAdd(slider);
  return slider;
}

static lv_obj_t* addBackRow(const char* title) {
  lv_obj_t* card = addCard();
  lv_obj_t* row = addRowBase(card, "");
  lv_obj_t* label = lv_obj_get_child(row, 0);
  lv_label_set_text_fmt(label, "%s  %s", LV_SYMBOL_LEFT, title);
  lv_obj_add_flag(row, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(row, lv_color_make(43, 123, 255), LV_PART_MAIN | LV_STATE_PRESSED);
  lv_obj_set_style_bg_opa(row, 90, LV_PART_MAIN | LV_STATE_PRESSED);
  makeFocusable(row);
  lv_obj_add_event_cb(row, backClicked_cb, LV_EVENT_CLICKED, NULL);
  guiTheme_focusAdd(row);
  return card;
}

static int timeoutIndex() {
  switch (get_sleepTimeout()) {
    case   10000: return 0;
    case   20000: return 1;
    case   40000: return 2;
    case   60000: return 3;
    case  180000: return 4;
    case  600000: return 5;
    case 3600000: return 6;
  }
  return 3;
}

static int motionIndex() {
  switch (get_motionThreshold()) {
    case 120: return 0;
    case  80: return 1;
    case  50: return 2;
  }
  return 1;
}

// ---- the pages -----------------------------------------------------------------------------------------------

static void buildHome() {
  // battery, updated live from guiStatusUpdate.cpp
  addTitleSection("Battery");
  lv_obj_t* card = addCard();
  lv_obj_t* row = addRowBase(card, "");
  objBattSettingsPercentage = lv_obj_get_child(row, 0);
  lv_label_set_text(objBattSettingsPercentage, "Percentage:");
  row = addRowBase(card, "");
  objBattSettingsVoltage = lv_obj_get_child(row, 0);
  lv_label_set_text(objBattSettingsVoltage, "Voltage:");
  lv_obj_set_style_text_color(objBattSettingsVoltage, guiTheme_mutedTextColor(), LV_PART_MAIN);
  addLinkRow(card, "Battery history", "", PAGE_BATTERY);

  addTitleSection("Settings");
  card = addCard();
#if (ENABLE_WIFI_AND_MQTT == 1)
  addLinkRow(card, "Wi-Fi", getIsWifiConnected() ? "Connected" : "Off", PAGE_WIFI);
#endif
  addLinkRow(card, "Display", "", PAGE_DISPLAY);
  addLinkRow(card, "Appearance", "", PAGE_APPEARANCE);
#if (OMOTE_HARDWARE_REV >= 5)
  addLinkRow(card, "Keyboard backlight", "", PAGE_KEYBOARD);
#endif
  addLinkRow(card, "Debug", "", PAGE_DEBUG);
  addLinkRow(card, "About", "", PAGE_ABOUT);
}

static void buildWifi() {
  addBackRow("Wi-Fi");
  lv_obj_t* card = addCard();
#if (ENABLE_WIFI_AND_MQTT == 1)
  bool connected = getIsWifiConnected();
  addInfoRow(card, "Status", connected ? "Connected" : "Not connected");
  if (connected) {
    addInfoRow(card, "Network", getWifiSsid().c_str());
    addInfoRow(card, "IP address", getLocalIp().c_str());
    char buffer[16];
    snprintf(buffer, sizeof(buffer), "%d dBm", getWifiRssi());
    addInfoRow(card, "Signal", buffer);
  }
#else
  addInfoRow(card, "Status", "Disabled");
#endif
}

static void buildDisplay() {
  addBackRow("Display");
  lv_obj_t* card = addCard();
  addSliderRow(card, "Brightness", 60, 255, get_backlightBrightness(), bl_slider_event_cb, LV_EVENT_VALUE_CHANGED);
  addSwitchRow(card, "Lift to Wake", get_wakeupByIMUEnabled(), WakeEnableSetting_event_cb);
  addDropdownRow(card, "Sensitivity", "low\nmid\nhigh", motionIndex(), motion_threshold_event_cb);
  // if you add more options here, do the same in timout_event_cb()
  addDropdownRow(card, "Timeout", "10s\n20s\n40s\n1m\n3m\n10m\n1h", timeoutIndex(), timout_event_cb);
}

static void buildAppearance() {
  addBackRow("Appearance");
  GuiThemeSettings& settings = guiTheme_settings();
  addTitleSection("Theme");
  lv_obj_t* card = addCard();
  addDropdownRow(card, "Theme", GUI_THEME_PRESET_OPTIONS, settings.preset, preset_event_cb);
  addDropdownRow(card, "Menu style", "Stormy\nClassic", settings.menuStyle, menuStyle_event_cb);
  addSwitchRow(card, "Show clock", settings.showClock, showClock_event_cb);

  addTitleSection("Swipe");
  card = addCard();
  addDropdownRow(card, "Style", GUI_SWIPE_STYLE_OPTIONS, settings.swipeStyle, swipeStyle_event_cb);
  addSliderRow(card, "Time", GUI_SWIPE_MS_MIN, GUI_SWIPE_MS_MAX, settings.swipeMs, swipeMs_event_cb, LV_EVENT_RELEASED);

  addTitleSection("Activities");
  card = addCard();
  addSwitchRow(card, "Boxes", settings.activityBoxes, boxes_event_cb);
  addDropdownRow(card, "Text size", "Small\nMedium\nLarge", settings.activityTextSize, textSize_event_cb);
  addDropdownRow(card, "Tile size", "Small\nMedium\nLarge", settings.tileSize, tileSize_event_cb);
}

static void buildKeyboard() {
  addBackRow("Keyboard backlight");
#if (OMOTE_HARDWARE_REV >= 5)
  lv_obj_t* card = addCard();
  addSliderRow(card, "Brightness", 0, 255, get_keyboardBrightness(), kb_slider_event_cb, LV_EVENT_VALUE_CHANGED);
#endif
}

static void buildBattery() {
  addBackRow("Battery");
  lv_obj_t* card = addCard();
  lv_obj_t* row = addRowBase(card, "");
  objBattSettingsPercentage = lv_obj_get_child(row, 0);
  lv_label_set_text(objBattSettingsPercentage, "Percentage:");
  row = addRowBase(card, "");
  objBattSettingsVoltage = lv_obj_get_child(row, 0);
  lv_label_set_text(objBattSettingsVoltage, "Voltage:");

  card = addCard();
  addDropdownRow(card, "Range", "Day\n3 days\nWeek", batteryRange, batteryRange_event_cb);
  batteryChart = guiTheme_createPowerChart(card, 200, 90, batteryRange);
  row = addRowBase(card, "");
  batteryStatsLabel = lv_obj_get_child(row, 0);
  lv_obj_set_style_text_font(batteryStatsLabel, &lv_font_montserrat_10, LV_PART_MAIN);
  updateBatteryStats();
}

static void buildDebug() {
  addBackRow("Debug");
  lv_obj_t* card = addCard();
  addSwitchRow(card, "Show mem usage", getShowMemoryUsage(), showMemoryUsage_event_cb);
}

static void buildAbout() {
  addBackRow("About");
  lv_obj_t* card = addCard();
  addInfoRow(card, "Firmware", "OMOTE");
  addInfoRow(card, "Hardware", "Rev " STR_(OMOTE_HARDWARE_REV));
  addInfoRow(card, "Display", "240 x 320");
}

static void buildPage(int page) {
  if (settingsTab == NULL) return;
  currentPage = page;
  guiTheme_focusEnd();
  objBattSettingsVoltage = NULL;
  objBattSettingsPercentage = NULL;
  batteryChart = NULL;
  batteryStatsLabel = NULL;
  lv_obj_clean(settingsTab);
  lv_obj_scroll_to_y(settingsTab, 0, LV_ANIM_OFF);
  guiTheme_focusBegin();
  guiTheme_focusSetBackHandler(focusBack);
  switch (page) {
    case PAGE_WIFI:       buildWifi();       break;
    case PAGE_DISPLAY:    buildDisplay();    break;
    case PAGE_APPEARANCE: buildAppearance(); break;
    case PAGE_KEYBOARD:   buildKeyboard();   break;
    case PAGE_BATTERY:    buildBattery();    break;
    case PAGE_DEBUG:      buildDebug();      break;
    case PAGE_ABOUT:      buildAbout();      break;
    default:              buildHome();       break;
  }
}

void create_tab_content_settings(lv_obj_t* tab) {
  settingsTab = tab;
  // With a flex layout, the cards position themselves automatically
  lv_obj_set_layout(tab, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tab, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scrollbar_mode(tab, LV_SCROLLBAR_MODE_ACTIVE);
  guiTheme_applySettingsBackground(tab);
  buildPage(PAGE_HOME);
}

void notify_tab_before_delete_settings(void) {
  // remember to set all pointers to lvgl objects to NULL if they might be accessed from outside.
  // They must check if object is NULL and must not use it if so
  objBattSettingsVoltage = NULL;
  objBattSettingsPercentage = NULL;
  batteryChart = NULL;
  batteryStatsLabel = NULL;
  settingsTab = NULL;
  guiTheme_focusEnd();
}

// ---- keys of the remote while the settings are shown: up/down select, left/right change, OK press, back ----

uint16_t SETTINGS_FOCUS_PREV;
uint16_t SETTINGS_FOCUS_NEXT;
uint16_t SETTINGS_FOCUS_LEFT;
uint16_t SETTINGS_FOCUS_RIGHT;
uint16_t SETTINGS_FOCUS_PRESS;
uint16_t SETTINGS_FOCUS_BACK;

static std::map<char, repeatModes> key_repeatModes_settings = {};
static std::map<char, uint16_t> key_commands_short_settings = {};
static std::map<char, uint16_t> key_commands_long_settings = {};

static void gui_setKeys_settings() {
  key_repeatModes_settings = {
    {KEY_UP, SHORT}, {KEY_DOWN, SHORT}, {KEY_LEFT, SHORT_REPEATED}, {KEY_RIGHT, SHORT_REPEATED}, {KEY_OK, SHORT}, {KEY_BACK, SHORT},
  };
  key_commands_short_settings = {
    {KEY_UP, SETTINGS_FOCUS_PREV}, {KEY_DOWN, SETTINGS_FOCUS_NEXT}, {KEY_LEFT, SETTINGS_FOCUS_LEFT},
    {KEY_RIGHT, SETTINGS_FOCUS_RIGHT}, {KEY_OK, SETTINGS_FOCUS_PRESS}, {KEY_BACK, SETTINGS_FOCUS_BACK},
  };
}

void register_gui_settings(void) {
  register_gui(
    std::string(tabName_settings),
    & create_tab_content_settings,
    & notify_tab_before_delete_settings,
    & gui_setKeys_settings,
    & key_repeatModes_settings,
    & key_commands_short_settings,
    & key_commands_long_settings
    );
  register_command(&SETTINGS_FOCUS_PREV , makeCommandData(SPECIAL, {"focus", "prev"}));
  register_command(&SETTINGS_FOCUS_NEXT , makeCommandData(SPECIAL, {"focus", "next"}));
  register_command(&SETTINGS_FOCUS_LEFT , makeCommandData(SPECIAL, {"focus", "left"}));
  register_command(&SETTINGS_FOCUS_RIGHT, makeCommandData(SPECIAL, {"focus", "right"}));
  register_command(&SETTINGS_FOCUS_PRESS, makeCommandData(SPECIAL, {"focus", "press"}));
  register_command(&SETTINGS_FOCUS_BACK , makeCommandData(SPECIAL, {"focus", "back"}));
  // the commands now have their ids: fill the key maps again
  setKeysForAllRegisteredGUIsAndScenes();
}
