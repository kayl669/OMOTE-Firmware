#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/gui/guiMemoryOptimizer.h"
#include <lvgl.h>
#include "applicationInternal/gui/guiBase.h"
#include "applicationInternal/gui/guiRegistry.h"
#include "applicationInternal/commandHandler.h"
#include "devices/TV/device_sonyTV/device_sonyTV.h"
#include "devices/AVreceiver/device_boseAmp/device_boseAmp.h"
#include "devices/misc/device_home/device_home.h"
#include "guis/gui_tv.h"
#include "scenes/scene_console.h"
#include "scenes/scene__default.h"

#include "devices/mediaPlayer/device_samsungbluray/device_samsungbluray.h"
#include "ESP32/preferencesStorage_hal_esp32.h"

#ifndef dimof
    #define dimof(__array)     (sizeof(__array) / sizeof(__array[0]))
#endif

static const char * tab_names[] = {"TV", "Bose", "Maison", "Freebox", "Bluray", "Console"};
// what the tab bar shows for each tab: an icon for TV, Maison and Bluray (the title keeps the name)
#if (GUI_THEME_OPENREMOTE == 1)
static const char * tab_labels[] = {" ", LV_SYMBOL_AUDIO, LV_SYMBOL_HOME, LV_SYMBOL_PLAY, LV_SYMBOL_VIDEO, " "};
#else
static const char * const * const tab_labels = tab_names;
#endif
// accent color of each tab, same order as tab_names
static const uint32_t tab_colors[] = {BUTTON_BLUE, BUTTON_ORANGE, BUTTON_GREEN, BUTTON_PINK, BUTTON_PURPLE, BUTTON_TEAL};
const int maxTab = 3;
static lv_obj_t* tabIcons[maxTab] = {NULL};   // drawn icons over the tabs of the tab bar
int currentStartTab = 0;
int currentIndex = 0;
lv_obj_t* tv_tabview = NULL;
lv_obj_t* tabContainer = NULL;
static lv_obj_t* prevButton = NULL;
static lv_obj_t* nextButton = NULL;

void fillTabTV(lv_obj_t *tab);
void fillTabBose(lv_obj_t *tab);
void fillTabHome(lv_obj_t *tab);
void fillTabBluray(lv_obj_t *tab);
void fillTabFreebox(lv_obj_t *tab);
void fillTabConsole(lv_obj_t *tab);

// color the selected tab and the navigation arrows with the accent color of the tab
static void applyTabColor(int index) {
  uint32_t color = tab_colors[index];
  lv_obj_t * btns = lv_tabview_get_tab_btns(tv_tabview);
  lv_obj_set_style_bg_color(btns, lv_color_hex(color), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(btns, lv_color_hex(color), LV_PART_ITEMS | LV_STATE_FOCUSED);
#if (GUI_THEME_OPENREMOTE == 1)
  // the selected tab looks like the action buttons (gradient, rounded) without the border
  for (lv_state_t state : {LV_STATE_CHECKED, LV_STATE_FOCUSED}) {
    lv_obj_set_style_bg_grad_color(btns, lv_color_darken(lv_color_hex(color), LV_OPA_40), LV_PART_ITEMS | state);
    lv_obj_set_style_bg_grad_dir(btns, LV_GRAD_DIR_VER, LV_PART_ITEMS | state);
    lv_obj_set_style_radius(btns, 12, LV_PART_ITEMS | state);
    lv_obj_set_style_border_width(btns, 0, LV_PART_ITEMS | state);
    lv_obj_set_style_shadow_width(btns, 0, LV_PART_ITEMS | state);
  }
#endif
  setButtonColor(prevButton, color);
  setButtonColor(nextButton, color);
}

const char* gui_tv_getSelectedTabName(void) {
  return tab_names[currentStartTab + currentIndex];
}

void changed_event_cb(lv_event_t* e) {
    if (tabContainer == NULL) {
      return;
    }

    lv_obj_t * parent = lv_obj_get_parent(tabContainer);

    lv_obj_del(tabContainer);
    tabContainer = NULL;
    tabContainer = lv_obj_create(parent);
    lv_obj_set_size(tabContainer, SCR_WIDTH, tabviewHeight - 35);
    lv_obj_align(tabContainer, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(tabContainer, lv_color_black(), LV_PART_MAIN);
    guiTheme_makeTransparent(tabContainer);
    lv_obj_set_scrollbar_mode(tabContainer, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_pad_row(tabContainer, 5, LV_PART_MAIN);   // tighter rows: all the buttons fit without scrolling

    currentIndex = lv_tabview_get_tab_act(tv_tabview);
    int index = currentStartTab + currentIndex;
    set_activeTab_HAL(index);
    applyTabColor(index);
    // the page title is the text of the selected tab
    if (gui_memoryOptimizer_getActiveGUIname() == tabName_tv) {
      guiTheme_setTitle(tab_names[index], 0);
    }
    switch(index) {
      case 0: {
        fillTabTV(tabContainer);
        break;
      }
      case 1: {
        fillTabBose(tabContainer);
        break;
      }
      case 2: {
        fillTabHome(tabContainer);
        break;
      }
      case 3: {
        fillTabFreebox(tabContainer);
        break;
      }
      case 4: {
        fillTabBluray(tabContainer);
        break;
      }
      case 5: {
        fillTabConsole(tabContainer);
        break;
      }
    }
}

void updateTab() {
  int saveIndex = get_activeTab_HAL();
  if (saveIndex >= maxTab && currentStartTab == 0) {
    currentStartTab = saveIndex - maxTab + 1;
    currentIndex = saveIndex - currentStartTab;
  }
  for (int i = 0; i < maxTab; i++) {
    lv_tabview_rename_tab(tv_tabview, i, tab_labels[currentStartTab + i]);
  }
#if (GUI_THEME_OPENREMOTE == 1)
  // the TV and Bose tabs show a drawn icon put over their (empty) button
  for (int i = 0; i < maxTab; i++) {
    if (tabIcons[i] != NULL && lv_obj_is_valid(tabIcons[i])) lv_obj_del(tabIcons[i]);
    tabIcons[i] = NULL;
    const char* name = tab_names[currentStartTab + i];
    lv_obj_t* btns = lv_tabview_get_tab_btns(tv_tabview);
    const int slotWidth = (SCR_WIDTH - 70) / maxTab;
    const int size = 30;
    if (strcmp(name, "TV") == 0) tabIcons[i] = guiTheme_createTvIcon(btns, size);
    else if (strcmp(name, "Console") == 0) tabIcons[i] = guiTheme_createGamepadIcon(btns, size);
    if (tabIcons[i] != NULL) {
      lv_obj_set_pos(tabIcons[i], i * slotWidth + (slotWidth - size) / 2, (35 - size) / 2);
      lv_obj_move_foreground(tabIcons[i]);
    }
  }
#endif
  lv_tabview_set_act(tv_tabview, currentIndex, LV_ANIM_ON);
  changed_event_cb(NULL);
}

// selecting a console can activate its activity, which rebuilds the screen. This must not happen
// while the button still handles the click, so it is done shortly afterwards
static void select_console_timer_cb(lv_timer_t *timer) {
  scene_console_select(*static_cast<const std::string *>(timer->user_data));
}

static void selectConsoleLater(const std::string &console) {
  // the address of the console name stays valid, it is a global constant
  lv_timer_t *timer = lv_timer_create(select_console_timer_cb, 50, (void *)&console);
  lv_timer_set_repeat_count(timer, 1);
}

// showing the scene selection deletes this screen, so it must not happen while a button still handles the click
static void show_scene_selection_timer_cb(lv_timer_t *timer) {
  executeCommand(SCENE_SELECTION);
}

static void showSceneSelectionLater() {
  lv_timer_t *timer = lv_timer_create(show_scene_selection_timer_cb, 50, NULL);
  lv_timer_set_repeat_count(timer, 1);
}

void button_clicked_event_cb(lv_event_t* e) {
  int user_data = (intptr_t)(e->user_data);

  std::string payload = "";
  switch (user_data) {
    case 0: {
      executeCommand(SONY_POWER_TOGGLE);
      break;
    }
    case 1: {
      executeCommand(SONY_MENU);
      break;
    }
    case 2: {
      executeCommand(SONY_GUIDE);
      break;
    }
    case 3: {
      executeCommand(SONY_INPUT_TV);
      break;
    }
    case 4: {
      executeCommand(SONY_OPTIONS);
      break;
    }
    case 5: {
      executeCommand(SONY_INPUT_HDMI_1);
      break;
    }
    case 6: {
      executeCommand(SONY_INPUT_HDMI_2);
      break;
    }
    case 7: {
      executeCommand(SONY_INPUT_HDMI_3);
      break;
    }
    case 8: {
      executeCommand(SONY_INPUT_HDMI_4);
      break;
    }
    case 10: {
      executeCommand(SONY_NUM_0);
      break;
    }
    case 11: {
      executeCommand(SONY_NUM_1);
      break;
    }
    case 12: {
      executeCommand(SONY_NUM_2);
      break;
    }
    case 13: {
      executeCommand(SONY_NUM_3);
      break;
    }
    case 14: {
      executeCommand(SONY_NUM_4);
      break;
    }
    case 15: {
      executeCommand(SONY_NUM_5);
      break;
    }
    case 16: {
      executeCommand(SONY_NUM_6);
      break;
    }
    case 17: {
      executeCommand(SONY_NUM_7);
      break;
    }
    case 18: {
      executeCommand(SONY_NUM_8);
      break;
    }
    case 19: {
      executeCommand(SONY_NUM_9);
      break;
    }
    case 20: {
      executeCommand(BOSE_POWER_ON);
      break;
    }
    case 21: {
      executeCommand(BOSE_CBL_SAT);
      break;
    }
    case 22: {
      executeCommand(BOSE_BD_DVD);
      break;
    }
    case 23: {
      executeCommand(BOSE_GAME);
      break;
    }
    case 24: {
      executeCommand(BOSE_TV);
      break;
    }
    case 25: {
      executeCommand(BOSE_BLUETOOTH);
      break;
    }
    case 26: {
      executeCommand(BOSE_AUX);
      break;
    }
    case 27: {
      executeCommand(BOSE_INPUT);
      break;
    }
    case 28: {
      executeCommand(BOSE_SOURCE);
      break;
    }
    case 31: {
      payload +="open:" + cover_list_home[0];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 32: {
      payload +="stop:" + cover_list_home[0];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 33: {
      payload +="close:" + cover_list_home[0];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 34: {
      payload +="open:" + cover_list_home[1];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 35: {
      payload +="stop:" + cover_list_home[1];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 36: {
      payload +="close:" + cover_list_home[1];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 37: {
      payload +="open:";
      for (int i = 0; i < cover_list_home.size(); i++) {
        payload += cover_list_home[i];
        if (i < cover_list_home.size() - 1) {
          payload +=",";
        }
      }
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 38: {
      payload +="stop:";
      for (int i = 0; i < cover_list_home.size(); i++) {
        payload += cover_list_home[i];
        if (i < cover_list_home.size() - 1) {
          payload +=",";
        }
      }
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 39: {
      payload +="close:";
      for (int i = 0; i < cover_list_home.size(); i++) {
        payload += cover_list_home[i];
        if (i < cover_list_home.size() - 1) {
          payload +=",";
        }
      }
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 40: {
      payload +="open:" + cover_list_home[2];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 41: {
      payload +="stop:" + cover_list_home[2];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 42: {
      payload +="close:" + cover_list_home[2];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 43: {
      payload +="open:" + cover_list_home[3];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 44: {
      payload +="stop:" + cover_list_home[3];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 45: {
      payload +="close:" + cover_list_home[3];
      executeCommand(HOME_MQTT_COMMAND, payload);
      break;
    }
    case 46: {
      executeCommand(HOME_HOOD_POWER);
      break;
    }
    case 47: {
      executeCommand(HOME_HOOD_PLUS);
      break;
    }
    case 48: {
      executeCommand(HOME_HOOD_MINUS);
      break;
    }
    case 49: {
      executeCommand(HOME_HOOD_FAN_MAX);
      break;
    }
    case 50: {
      executeCommand(HOME_HOOD_LIGHT);
      break;
    }
    case 51: {
      executeCommand(SAMSUNGBLURAY_POWER);
      break;
    }
    case 52: {
      executeCommand(SAMSUNGBLURAY_OPEN_CLOSE);
      break;
    }
    case 53: {
      executeCommand(SAMSUNGBLURAY_DISC_MENU);
      break;
    }
    case 54: {
      executeCommand(SAMSUNGBLURAY_HOME);
      break;
    }
    case 55: {
      executeCommand(SAMSUNGBLURAY_SUBTITLE);
      break;
    }
    case 56: {
      executeCommand(SAMSUNGBLURAY_TOOLS);
      break;
    }
    case 57: {
      executeCommand(SAMSUNGBLURAY_INFO);
      break;
    }
    case 60: {
      executeCommand(KEYBOARD_BLE_FREEBOX_HOME);
      break;
    }
    case 61: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_1);
      break;
    }
    case 62: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_2);
      break;
    }
    case 63: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_3);
      break;
    }
    case 64: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_4);
      break;
    }
    case 65: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_5);
      break;
    }
    case 66: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_6);
      break;
    }
    case 67: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_7);
      break;
    }
    case 68: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_8);
      break;
    }
    case 69: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_9);
      break;
    }
    case 70: {
      executeCommand(KEYBOARD_BLE_FREEBOX_NUM_0);
      break;
    }
    case 71: {
      executeCommand(KEYBOARD_BLE_FREEBOX_UP);
      break;
    }
    case 72: {
      executeCommand(KEYBOARD_BLE_FREEBOX_LEFT);
      break;
    }
    case 73: {
      executeCommand(KEYBOARD_BLE_FREEBOX_SELECT);
      break;
    }
    case 74: {
      executeCommand(KEYBOARD_BLE_FREEBOX_RIGHT);
      break;
    }
    case 75: {
      executeCommand(KEYBOARD_BLE_FREEBOX_DOWN);
      break;
    }
    case 76: {
      executeCommand(KEYBOARD_BLE_FREEBOX_BACK);
      break;
    }
    case 77: {
      executeCommand(KEYBOARD_BLE_FREEBOX_MENU);
      break;
    }
    case 78: {
      executeCommand(KEYBOARD_BLE_FREEBOX_POWER);
      break;
    }
    case 80: {
      selectConsoleLater(console_switch);
      break;
    }
    case 81: {
      selectConsoleLater(console_ps4);
      break;
    }
    case 82: {
      selectConsoleLater(console_ps3);
      break;
    }
    case 100: {
      int index = lv_tabview_get_tab_act(tv_tabview);
      // there is no tab before the first one: go back to the scenes
      if (currentStartTab + index <= 0) {
        showSceneSelectionLater();
        break;
      }
      index--;
      if (index < 0) {
        index = 0;
        currentStartTab--;
      }
      if (currentStartTab < 0) {
        currentStartTab = 0;
      }
      currentIndex = index;
      set_activeTab_HAL(currentStartTab + index);
      updateTab();
      break;
    }
    case 101: {
      int index = lv_tabview_get_tab_act(tv_tabview);
      // there is no tab after the last one: go back to the scenes
      if (currentStartTab + index >= (int)dimof(tab_names) - 1) {
        showSceneSelectionLater();
        break;
      }
      index++;
      if (index == maxTab) {
        index = maxTab - 1;
        currentStartTab++;
      }
      if (currentStartTab >= dimof(tab_names) - maxTab) {
        currentStartTab = dimof(tab_names) - maxTab;
      }
      currentIndex = index;
      set_activeTab_HAL(currentStartTab + index);
      updateTab();
      break;
    }
    default: {
      break;
    }
  }
}

void createButton(lv_obj_t *tab, uint8_t col, uint8_t col_span, uint8_t row, uint8_t row_span, std::string text, uint8_t user_data, uint32_t color) {
  lv_obj_t* obj = lv_btn_create(tab);
  lv_obj_set_grid_cell(obj, LV_GRID_ALIGN_STRETCH, col, col_span, LV_GRID_ALIGN_STRETCH, row, row_span);
  lv_obj_set_style_radius(obj, 7, LV_PART_MAIN);
  setButtonColor(obj, color);
  lv_obj_add_event_cb(obj, button_clicked_event_cb, LV_EVENT_CLICKED, (void *)(intptr_t)user_data);
#ifdef drawRedBorderAroundMainWidgets
  lv_obj_add_style(obj, &style_red_border, LV_PART_MAIN);
#endif
  if (text.rfind("Hdmi", 0) == 0 && text.size() > 4) {
    // the word HDMI in a small font just above the number of the socket
    lv_obj_set_layout(obj, LV_LAYOUT_FLEX);
    lv_obj_set_flex_flow(obj, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(obj, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_row(obj, -1, LV_PART_MAIN);
    lv_obj_t* hdmiWord = lv_label_create(obj);
    lv_label_set_text(hdmiWord, "HDMI");
    lv_obj_set_style_text_font(hdmiWord, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_t* hdmiNumber = lv_label_create(obj);
    lv_label_set_text(hdmiNumber, text.c_str() + 4);
    return;
  }
  lv_obj_t* label = lv_label_create(obj);
  lv_label_set_text(label, text.c_str());
  lv_obj_center(label);
}

void fillTabTV(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_TEMPLATE_LAST
  }; // equal x distribution
  static lv_coord_t row_dsc[] = {0, 29, 29, 29, 29, 29, 29, 29, LV_GRID_TEMPLATE_LAST};
  // manual y distribution to compress the grid a bit
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_style_translate_x(tab, -3, LV_PART_MAIN);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 16, LV_GRID_ALIGN_STRETCH, 0, 1);
  createButton(tab, 13, 3, 1, 1,  LV_SYMBOL_POWER, 0, BUTTON_RED);

  createButton(tab, 3,  4, 2, 1,  "1", 11, BUTTON_INDIGO);
  createButton(tab, 7,  4, 2, 1,  "2", 12, BUTTON_INDIGO);
  createButton(tab, 11, 4, 2, 1,  "3", 13, BUTTON_INDIGO);
  createButton(tab, 3,  4, 3, 1,  "4", 14, BUTTON_INDIGO);
  createButton(tab, 7,  4, 3, 1,  "5", 15, BUTTON_INDIGO);
  createButton(tab, 11, 4, 3, 1,  "6", 16, BUTTON_INDIGO);
  createButton(tab, 3,  4, 4, 1,  "7", 17, BUTTON_INDIGO);
  createButton(tab, 7,  4, 4, 1,  "8", 18, BUTTON_INDIGO);
  createButton(tab, 11, 4, 4, 1,  "9", 19, BUTTON_INDIGO);
  createButton(tab, 7,  4, 5, 1,  "0", 10, BUTTON_INDIGO);

  createButton(tab, 1, 8, 6, 1,  "Menu", 1, BUTTON_TEAL);
  createButton(tab, 9, 8, 6, 1,  "Options", 4, BUTTON_PURPLE);

  createButton(tab, 1,  4, 7, 1, "Hdmi1", 5, BUTTON_BLUE);
  createButton(tab, 5,  4, 7, 1, "Hdmi2", 6, BUTTON_GREEN);
  createButton(tab, 9,  4, 7, 1, "Hdmi3", 7, BUTTON_ORANGE);
  createButton(tab, 13, 4, 7, 1, "Hdmi4", 8, BUTTON_PINK);
}

void fillTabBose(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {
    0, LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), 0, LV_GRID_TEMPLATE_LAST
  }; // equal x distribution
  static lv_coord_t row_dsc[] = {5, 30, 30, 30, 30, 30, LV_GRID_TEMPLATE_LAST};
  // manual y distribution to compress the grid a bit
  lv_obj_set_align(tab, LV_ALIGN_TOP_MID);
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 6, LV_GRID_ALIGN_STRETCH, 0, 1);

  createButton(tab, 5, 1, 1, 1, LV_SYMBOL_POWER, 20, BUTTON_RED);
  createButton(tab, 1, 2, 2, 1, "Cable", 21, BUTTON_BLUE);
  createButton(tab, 3, 2, 2, 1, "Bluray", 22, BUTTON_PURPLE);
  createButton(tab, 5, 2, 2, 1, "Jeux", 23, BUTTON_GREEN);
  createButton(tab, 1, 2, 3, 1, "TV", 24, BUTTON_ORANGE);
  createButton(tab, 3, 2, 3, 1, LV_SYMBOL_BLUETOOTH, 25, BUTTON_BLUE);
  createButton(tab, 5, 2, 3, 1, "Aux", 26, BUTTON_TEAL);
  createButton(tab, 2, 2, 4, 1, "Entree", 27, BUTTON_AMBER);
  createButton(tab, 4, 2, 4, 1, "Source", 28, BUTTON_SLATE);
}

void fillTabHome(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {0, 30, 30, 30, 45, 45, 0, LV_GRID_TEMPLATE_LAST};
  // equal x distribution
  static lv_coord_t row_dsc[] = {5, 30, 30, 30, 30, 30, 16, 30, 30, LV_GRID_TEMPLATE_LAST};
  // manual y distribution to compress the grid a bit

  lv_obj_set_align(tab, LV_ALIGN_TOP_MID);
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_style_translate_x(tab, 3, LV_PART_MAIN);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 5, LV_GRID_ALIGN_STRETCH, 0, 1);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Salon");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 3, LV_GRID_ALIGN_STRETCH, 1, 1);
  createButton(tab, 4, 1, 1, 1, LV_SYMBOL_UP, 31, BUTTON_CYAN);
  createButton(tab, 5, 1, 1, 1, LV_SYMBOL_DOWN, 33, BUTTON_INDIGO);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Salle");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 3, LV_GRID_ALIGN_STRETCH, 2, 1);
  createButton(tab, 4, 1, 2, 1, LV_SYMBOL_UP, 34, BUTTON_CYAN);
  createButton(tab, 5, 1, 2, 1, LV_SYMBOL_DOWN, 36, BUTTON_INDIGO);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Cuisine");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 3, LV_GRID_ALIGN_STRETCH, 3, 1);
  createButton(tab, 4, 1, 3, 1, LV_SYMBOL_UP, 40, BUTTON_CYAN);
  createButton(tab, 5, 1, 3, 1, LV_SYMBOL_DOWN, 42, BUTTON_INDIGO);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Store Cuisine");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 3, LV_GRID_ALIGN_STRETCH, 4, 1);
  createButton(tab, 4, 1, 4, 1, LV_SYMBOL_UP, 43, BUTTON_CYAN);
  createButton(tab, 5, 1, 4, 1, LV_SYMBOL_DOWN, 45, BUTTON_INDIGO);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Tous");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 3, LV_GRID_ALIGN_STRETCH, 5, 1);
  createButton(tab, 4, 1, 5, 1, LV_SYMBOL_UP, 37, BUTTON_CYAN);
  createButton(tab, 5, 1, 5, 1, LV_SYMBOL_DOWN, 39, BUTTON_INDIGO);

  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "Hotte");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 5, LV_GRID_ALIGN_STRETCH, 6, 1);

  createButton(tab, 1, 1, 7, 1, LV_SYMBOL_POWER, 46, BUTTON_RED);
  createButton(tab, 2, 1, 7, 1, LV_SYMBOL_PLUS, 47, BUTTON_GREEN);
  createButton(tab, 3, 1, 7, 1, LV_SYMBOL_MINUS, 48, BUTTON_ORANGE);
  createButton(tab, 4, 1, 7, 1, "Max", 49, BUTTON_PINK);
  createButton(tab, 5, 1, 7, 1, "Lum", 50, BUTTON_AMBER);
  menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 5, LV_GRID_ALIGN_STRETCH, 9, 1);
}

void fillTabBluray(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {
    0, LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), 0, LV_GRID_TEMPLATE_LAST
  }; // equal x distribution
  static lv_coord_t row_dsc[] = {5, 30, 30, 30, 30, 30, LV_GRID_TEMPLATE_LAST};
  // manual y distribution to compress the grid a bit
  lv_obj_set_align(tab, LV_ALIGN_TOP_MID);
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 4, LV_GRID_ALIGN_STRETCH, 0, 1);

  createButton(tab, 4, 1, 1, 1, LV_SYMBOL_POWER, 51, BUTTON_RED);
  createButton(tab, 1, 2, 2, 1, LV_SYMBOL_EJECT, 52, BUTTON_ORANGE);
  createButton(tab, 3, 2, 2, 1, "Disque", 53, BUTTON_PURPLE);
  createButton(tab, 1, 2, 3, 1, LV_SYMBOL_HOME, 54, BUTTON_BLUE);
  createButton(tab, 3, 2, 3, 1, "Sous-titre", 55, BUTTON_TEAL);
  createButton(tab, 1, 2, 4, 1, "Outils", 56, BUTTON_SLATE);
  createButton(tab, 3, 2, 4, 1, "Info", 57, BUTTON_CYAN);
}

void fillTabFreebox(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1),
    LV_GRID_TEMPLATE_LAST
  }; // equal x distribution
  static lv_coord_t row_dsc[] = {5, 30, 30, 30, 30, 30, 30, 30, 30, 30, LV_GRID_TEMPLATE_LAST};
  // manual y distribution to compress the grid a bit
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_style_translate_x(tab, -3, LV_PART_MAIN);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 16, LV_GRID_ALIGN_STRETCH, 0, 1);
  createButton(tab, 13, 3, 1, 1,  LV_SYMBOL_POWER, 78, BUTTON_RED);

  createButton(tab, 3,  4, 2, 1,  "1", 61, BUTTON_INDIGO);
  createButton(tab, 7,  4, 2, 1,  "2", 62, BUTTON_INDIGO);
  createButton(tab, 11, 4, 2, 1,  "3", 63, BUTTON_INDIGO);
  createButton(tab, 3,  4, 3, 1,  "4", 64, BUTTON_INDIGO);
  createButton(tab, 7,  4, 3, 1,  "5", 65, BUTTON_INDIGO);
  createButton(tab, 11, 4, 3, 1,  "6", 66, BUTTON_INDIGO);
  createButton(tab, 3,  4, 4, 1,  "7", 67, BUTTON_INDIGO);
  createButton(tab, 7,  4, 4, 1,  "8", 68, BUTTON_INDIGO);
  createButton(tab, 11, 4, 4, 1,  "9", 69, BUTTON_INDIGO);
  createButton(tab, 7,  4, 5, 1,  "0", 70, BUTTON_INDIGO);

  createButton(tab, 1, 8, 6, 1,  "Free", 77, BUTTON_PINK);
  createButton(tab, 9, 8, 6, 1,  LV_SYMBOL_HOME, 60, BUTTON_BLUE);

  createButton(tab, 7,  4, 7, 1,  LV_SYMBOL_UP, 71, BUTTON_TEAL);
  createButton(tab, 3,  4, 8, 1,  LV_SYMBOL_LEFT, 72, BUTTON_TEAL);
  createButton(tab, 7,  4, 8, 1,  LV_SYMBOL_OK, 73, BUTTON_GREEN);
  createButton(tab, 11,  4, 8, 1,  LV_SYMBOL_RIGHT, 74, BUTTON_TEAL);
  createButton(tab, 3,  4, 9, 1,  LV_SYMBOL_NEW_LINE, 76, BUTTON_ORANGE);
  createButton(tab, 7,  4, 9, 1,  LV_SYMBOL_DOWN, 75, BUTTON_TEAL);
}

void fillTabConsole(lv_obj_t *tab) {
  static lv_coord_t col_dsc[] = {
    40, LV_GRID_FR(1), 40, LV_GRID_TEMPLATE_LAST
  }; // narrower buttons, centred
  static lv_coord_t row_dsc[] = {5, 44, 44, 44, LV_GRID_TEMPLATE_LAST};
  // smaller buttons with more space between them
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_row(tab, 18, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_grid_column_dsc_array(tab, col_dsc, 0);
  lv_obj_set_style_grid_row_dsc_array(tab, row_dsc, 0);
  lv_obj_set_layout(tab, LV_LAYOUT_GRID);

  lv_obj_t *menuLabel = lv_label_create(tab);
  lv_label_set_text(menuLabel, "");
  lv_obj_set_grid_cell(menuLabel, LV_GRID_ALIGN_STRETCH, 1, 1, LV_GRID_ALIGN_STRETCH, 0, 1);

  createButton(tab, 1, 1, 1, 1, "Switch", 80, BUTTON_ORANGE);
  createButton(tab, 1, 1, 2, 1, "PS4", 81, BUTTON_BLUE);
  createButton(tab, 1, 1, 3, 1, "PS3", 82, BUTTON_PURPLE);
}

void notify_tab_before_delete_tv(void) {
  //currentIndex = lv_tabview_get_tab_act(tv_tabview);
}

void create_tab_content_tv(lv_obj_t* tab) {
  lv_obj_set_style_pad_all(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(tab, 0, LV_PART_MAIN);
  lv_obj_set_style_border_width(tab, 0, LV_PART_MAIN);
  lv_obj_clear_flag(tab, LV_OBJ_FLAG_SCROLLABLE);

  tv_tabview = lv_tabview_create(tab, LV_DIR_TOP, 35);
  lv_obj_add_event_cb(tv_tabview, changed_event_cb, LV_EVENT_VALUE_CHANGED, NULL);

  lv_obj_align(tv_tabview, LV_ALIGN_TOP_LEFT, 35, tabviewHeight - 35);
  lv_obj_set_size(tv_tabview, SCR_WIDTH - 35 - 35, tabviewHeight - 35);
  lv_obj_align(tab, LV_ALIGN_TOP_LEFT, 0, 0);

  {
    lv_obj_t* prev = lv_btn_create(tab);
    prevButton = prev;
    lv_obj_set_style_radius(prev, 0, LV_PART_MAIN);
    lv_obj_add_event_cb(prev, button_clicked_event_cb, LV_EVENT_CLICKED, (void *)(intptr_t)100);
    lv_obj_set_size(prev, 35, 35);
    lv_obj_align(prev, LV_ALIGN_TOP_LEFT, 0, tabviewHeight - 35);
#ifdef drawRedBorderAroundMainWidgets
    lv_obj_add_style(prev, &style_red_border, LV_PART_MAIN);
#endif
    lv_obj_t* label = lv_label_create(prev);
    lv_label_set_text(label, LV_SYMBOL_LEFT);
    lv_obj_center(label);
  }

  {
    lv_obj_t* next = lv_btn_create(tab);
    nextButton = next;
    lv_obj_set_style_radius(next, 0, LV_PART_MAIN);
    lv_obj_add_event_cb(next, button_clicked_event_cb, LV_EVENT_CLICKED, (void *)(intptr_t)101);
    lv_obj_set_size(next, 35, 35);
    lv_obj_align(next, LV_ALIGN_TOP_LEFT, SCR_WIDTH - 35, tabviewHeight - 35);
#ifdef drawRedBorderAroundMainWidgets
    lv_obj_add_style(next, &style_red_border, LV_PART_MAIN);
#endif
    lv_obj_t* label = lv_label_create(next);
    lv_label_set_text(label, LV_SYMBOL_RIGHT);
    lv_obj_center(label);
  }

  for (int i = 0; i < dimof(tab_names) && i < maxTab; i++) {
    lv_tabview_add_tab(tv_tabview, std::to_string(i).c_str());
  }

  lv_obj_t * btns = lv_tabview_get_tab_btns(tv_tabview);

  lv_obj_set_style_text_color(btns, lv_color_white(), LV_PART_ITEMS | LV_STATE_DEFAULT);
  lv_obj_set_style_text_color(btns, lv_color_white(), LV_PART_ITEMS | LV_STATE_FOCUSED);
  lv_obj_set_style_text_color(btns, lv_color_white(), LV_PART_ITEMS | LV_STATE_CHECKED);

  // the background color of the selected tab is set in applyTabColor()
  lv_obj_set_style_bg_color(btns, color_primary, LV_PART_ITEMS | LV_STATE_DEFAULT);
  lv_obj_set_style_bg_opa(btns, LV_OPA_COVER, LV_PART_ITEMS | LV_STATE_CHECKED);

  lv_obj_set_style_bg_color(btns, lv_color_black(), 0);
  lv_obj_set_style_text_color(btns, color_primary, 0);
  #if (GUI_THEME_OPENREMOTE == 1)
  // the wallpaper shows through the tab bar and the pages; the bar itself is transparent
  guiTheme_makeTransparent(tv_tabview);
  guiTheme_makeTransparent(lv_tabview_get_content(tv_tabview));
  lv_obj_set_style_bg_opa(btns, LV_OPA_TRANSP, 0);
  lv_obj_set_style_text_color(btns, lv_color_make(190, 202, 222), 0);
  #endif
  lv_obj_set_style_border_side(btns, LV_BORDER_SIDE_NONE, LV_PART_ITEMS | LV_STATE_CHECKED);

  for (int i = 0; i < maxTab; i++) tabIcons[i] = NULL;
  tabContainer = lv_obj_create(tab);
  lv_obj_set_size(tabContainer, SCR_WIDTH, tabviewHeight - 35);
  lv_obj_align(tabContainer, LV_ALIGN_TOP_LEFT, 0, 0);
  lv_obj_set_style_bg_color(tabContainer, lv_color_black(), LV_PART_MAIN);
  guiTheme_makeTransparent(tabContainer);
  lv_obj_set_scrollbar_mode(tabContainer, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_row(tabContainer, 5, LV_PART_MAIN);
  updateTab();
}

void register_gui_tv(void){
  register_gui(std::string(tabName_tv), & create_tab_content_tv, & notify_tab_before_delete_tv);
}
