#pragma once
#include <lvgl.h>
#include <stdint.h>
#include <string>

// Visual theme ported from LORDSn1per/OpenRemote-Firmware: wallpaper behind the
// whole UI, translucent "glass" cards, a rounded status pill.
// Set to 0 to get the original OMOTE look back (black background, plain buttons).
#ifndef GUI_THEME_OPENREMOTE
#define GUI_THEME_OPENREMOTE 1
#endif

// ---- theme presets and user settings (guiThemeSettings.cpp) ---------------------------------------
enum GuiSwipeStyle { SWIPE_GLIDE = 0, SWIPE_NONE, SWIPE_SNAP, SWIPE_STACK, SWIPE_FADE, SWIPE_STYLE_COUNT };
constexpr uint16_t GUI_SWIPE_MS_MIN = 50;
constexpr uint16_t GUI_SWIPE_MS_MAX = 800;
#define GUI_SWIPE_STYLE_OPTIONS "Glide\nNone\nSnap\nStack\nFade"

// look of the wallpaper and of the glass cards. Selectable in the settings
struct GuiThemePreset {
  const char* name;
  uint8_t wallpaper;          // 0: plain colour, 1: cinema picture, 2: vertical gradient
  uint32_t backgroundTop;     // plain colour or gradient start
  uint32_t backgroundBottom;  // gradient end
  uint32_t glassColor;
  uint8_t glassOpacity;
  bool glassEnabled;          // false: cards have no box, only their content
};
constexpr int GUI_THEME_PRESET_COUNT = 3;
#define GUI_THEME_PRESET_OPTIONS "Cinema\nStormy\nMidnight"

struct GuiThemeSettings {
  uint8_t preset = 0;
  uint8_t swipeStyle = SWIPE_GLIDE;
  uint16_t swipeMs = 250;
  bool activityBoxes = true;      // glass box behind every activity card
  uint8_t activityTextSize = 1;   // 0: 12pt, 1: 16pt, 2: 20pt
  uint8_t tileSize = 1;           // 0: small, 1: normal, 2: large
  bool showClock = true;          // clock in the status pill
  uint8_t menuStyle = 0;          // settings pages: 0 Stormy (blue), 1 Classic (original grey)
};

GuiThemeSettings& guiTheme_settings(void);
const GuiThemePreset& guiTheme_preset(void);
void guiTheme_loadSettings(void);
// all setters save immediately
void guiTheme_setPreset(int preset);          // rebuilds the wallpaper and the visible pages
void guiTheme_setSwipeStyle(int style);       // applies to the current pages at once
void guiTheme_setSwipeMs(int ms);
void guiTheme_setActivityBoxes(bool enabled); // takes effect at the next rebuild of the scene list
void guiTheme_setActivityTextSize(int size);
void guiTheme_setTileSize(int size);
void guiTheme_setShowClock(bool show);
void guiTheme_setMenuStyle(int style);
// rebuilds the pages in memory, so that new colours and sizes show up
void guiTheme_rebuildPages(void);

// Puts the wallpaper behind everything else on the active screen. Safe to call more than once.
void guiTheme_applyWallpaper(void);

// Makes a container (tabview, tab page...) let the wallpaper show through.
void guiTheme_makeTransparent(lv_obj_t* obj);

// Translucent glass panel with a thin white border.
void guiTheme_styleGlassCard(lv_obj_t* obj);

// Rounded dark pill used behind the clock and the battery in the status bar.
void guiTheme_stylePill(lv_obj_t* obj);

void guiTheme_removeWallpaper(void);
// height of an activity card with the current tile size
int guiTheme_activityCardHeight(void);
// symbol shown in the tile of a scene, chosen from its name
const char* guiTheme_iconForName(const char* name);

// One activity-style row: coloured tile with a play symbol, title, subtitle and chevrons.
// Fills `card` (already sized by the caller, expected to be wide 224..240 and ~48 high).
// Returns the coloured tile (the part that is slid to activate).
lv_obj_t* guiTheme_fillActivityCard(lv_obj_t* card, const char* title, const char* subtitle, uint32_t tileColor);
// logo, title and subtitle centred in `parent`, for a page without content
void guiTheme_createEmptyState(lv_obj_t* parent, const char* title, const char* subtitle);

// ---- settings pages: OpenRemote "Stormy" look --------------------------------------------------
// Deep storm-blue gradient behind the page, solid navy cards with a hairline blue border,
// one electric blue for everything active. Cards are solid (not translucent) on purpose:
// they scroll over the gradient and alpha-blending every frame would be slow.

// Storm gradient behind a settings page (apply it on the tab that scrolls).
void guiTheme_applySettingsBackground(lv_obj_t* page);

// Navy settings card (replaces the grey `color_primary` boxes).
void guiTheme_styleSettingsCard(lv_obj_t* card);

// Section title above a card.
void guiTheme_styleSectionLabel(lv_obj_t* label);

// Muted secondary text colour used for values and hints.
lv_color_t guiTheme_mutedTextColor(void);

void guiTheme_styleSwitch(lv_obj_t* sw);
// track: thickness of the slider track in px (the knob follows from it)
void guiTheme_styleSlider(lv_obj_t* slider);
// pill dropdown; its popup list is styled too
void guiTheme_styleDropdown(lv_obj_t* dropdown);

// ---- chrome (guiThemeChrome.cpp) ------------------------------------------------------------------
// Page title in the top bar, slides and fades when it changes. direction: +1 next page, -1 previous page.
void guiTheme_setTitle(const char* title, int direction);
lv_obj_t* guiTheme_createTitle(lv_obj_t* parent);
// Rounded pill with radio icons, clock and a drawn battery. Returns the pill; tapping it opens the brightness panel.
lv_obj_t* guiTheme_createStatusPill(lv_obj_t* parent, lv_obj_t** wifi, lv_obj_t** bluetooth, lv_obj_t** clock);
void guiTheme_updateBattery(int percentage, bool charging);
// the pill flashes red for a moment: a command is being sent
void guiTheme_flashCommand(void);
// to be called on every scroll event of the tabview content: updates title and page dots
void guiTheme_onTabScroll(int scrollX);
void guiTheme_toggleBrightnessPanel(void);
// keeps the dots and the brightness panel above the tabview (which is recreated after every swipe)
void guiTheme_raiseChrome(void);

// ---- page swipe (guiThemeSwipe.cpp) and misc ----------------------------------------------------
void guiTheme_applySwipeStyleToTabview(void);
// horizontal gesture on the screen. Returns true if it started a page transition (every style but Glide)
bool guiTheme_onSwipeGesture(lv_dir_t dir);
// title of a page, from the name of its GUI
void guiTheme_setTitleForGui(const char* guiName, int direction);
void guiTheme_applyClockVisibility(void);

// ---- battery history (guiThemePower.cpp) -------------------------------------------
// range: 0 one day, 1 three days, 2 one week
void guiTheme_powerSample(int percentage, bool charging);
void guiTheme_powerFillChart(lv_obj_t* chart, int range);
lv_obj_t* guiTheme_createPowerChart(lv_obj_t* parent, int width, int height, int range);
bool guiTheme_powerStats(int range, int* minimum, int* maximum, int* average);

// ---- global lvgl theme, buttons, USB screen -------------------------------------------------------------
// Makes every button, slider, switch and dropdown of every page follow the look, and gives the focused element
// (when the remote is driven with its keys) a red outline. Call once, after lvgl and the display are initialised.
void guiTheme_installLvglTheme(void);
// Coloured action button (remote pages): rounded, thin light border
void guiTheme_styleActionButton(lv_obj_t* button);
// the television icon of the activities, alone (to put over a tab of the tab bar); NULL without the theme
lv_obj_t* guiTheme_createTvIcon(lv_obj_t* parent, int size);
// a PS4 controller (drawn for size 30), same use
lv_obj_t* guiTheme_createGamepadIcon(lv_obj_t* parent, int size);
// Full screen shown for a moment when the USB cable is plugged in
void guiTheme_showUsbConnected(int percentage);

// ---- driving a page with the keys of the remote (guiThemeFocus.cpp) --------------------------------------
// The elements of a page are put in a group; up/down move a red outline from one to the next, left/right change
// a slider, a dropdown or a switch, OK presses.
void guiTheme_focusBegin(void);
void guiTheme_focusAdd(lv_obj_t* obj);
void guiTheme_focusEnd(void);
// action: "next", "prev", "press", "left", "right", "back"
void guiTheme_focusAction(const std::string& action);
// what the "back" key does while the focus is used (the settings pages go back to their home)
typedef void (*GuiThemeBackHandler)(void);
void guiTheme_focusSetBackHandler(GuiThemeBackHandler handler);
