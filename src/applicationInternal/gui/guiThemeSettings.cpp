// User settings of the OpenRemote look: preset (wallpaper + glass), swipe style, activity card options.
// Everything is saved immediately in its own preferences namespace.
#include <lvgl.h>
#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/gui/guiBase.h"
#include "applicationInternal/hardware/hardwarePresenter.h"

void guiTheme_rebuildPages(void) { guis_doTabRecreation(); }

static GuiThemeSettings settings;

static const GuiThemePreset presets[GUI_THEME_PRESET_COUNT] = {
  // name,     wallpaper, top,      bottom,   glass,    opa, box
  {"Cinema",   1,         0x000000, 0x000000, 0x5C2E1C, 58,  true},
  {"Stormy",   2,         0x091224, 0x12367F, 0x0D162A, 150, true},
  {"Midnight", 0,         0x000000, 0x000000, 0x202020, 110, true},
};

GuiThemeSettings& guiTheme_settings(void) { return settings; }

const GuiThemePreset& guiTheme_preset(void) {
  int index = settings.preset;
  if (index < 0 || index >= GUI_THEME_PRESET_COUNT) index = 0;
  return presets[index];
}

static int clampInt(int value, int low, int high) { return value < low ? low : (value > high ? high : value); }

void guiTheme_loadSettings(void) {
  settings.preset = clampInt(get_uiSetting("preset", 0), 0, GUI_THEME_PRESET_COUNT - 1);
  settings.swipeStyle = clampInt(get_uiSetting("swipeStyle", SWIPE_GLIDE), 0, SWIPE_STYLE_COUNT - 1);
  settings.swipeMs = clampInt(get_uiSetting("swipeMs", 250), GUI_SWIPE_MS_MIN, GUI_SWIPE_MS_MAX);
  settings.activityBoxes = get_uiSetting("actBoxes", 1) != 0;
  settings.activityTextSize = clampInt(get_uiSetting("actText", 1), 0, 2);
  settings.tileSize = clampInt(get_uiSetting("tileSize", 1), 0, 2);
  settings.showClock = get_uiSetting("showClock", 1) != 0;
  settings.menuStyle = clampInt(get_uiSetting("menuStyle", 0), 0, 1);
}

void guiTheme_setPreset(int preset) {
  settings.preset = clampInt(preset, 0, GUI_THEME_PRESET_COUNT - 1);
  set_uiSetting("preset", settings.preset);
  guiTheme_removeWallpaper();
  guiTheme_applyWallpaper();
  guiTheme_rebuildPages();
}

void guiTheme_setSwipeStyle(int style) {
  settings.swipeStyle = clampInt(style, 0, SWIPE_STYLE_COUNT - 1);
  set_uiSetting("swipeStyle", settings.swipeStyle);
  guiTheme_applySwipeStyleToTabview();
}

void guiTheme_setSwipeMs(int ms) {
  settings.swipeMs = clampInt((ms + 5) / 10 * 10, GUI_SWIPE_MS_MIN, GUI_SWIPE_MS_MAX);
  set_uiSetting("swipeMs", settings.swipeMs);
}

void guiTheme_setActivityBoxes(bool enabled) {
  settings.activityBoxes = enabled;
  set_uiSetting("actBoxes", enabled ? 1 : 0);
}

void guiTheme_setActivityTextSize(int size) {
  settings.activityTextSize = clampInt(size, 0, 2);
  set_uiSetting("actText", settings.activityTextSize);
}

void guiTheme_setTileSize(int size) {
  settings.tileSize = clampInt(size, 0, 2);
  set_uiSetting("tileSize", settings.tileSize);
}

void guiTheme_setShowClock(bool show) {
  settings.showClock = show;
  set_uiSetting("showClock", show ? 1 : 0);
  guiTheme_applyClockVisibility();
}

void guiTheme_setMenuStyle(int style) {
  settings.menuStyle = clampInt(style, 0, 1);
  set_uiSetting("menuStyle", settings.menuStyle);
  guiTheme_rebuildPages();
}
