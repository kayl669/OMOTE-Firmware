#include <stdlib.h>
#include <lvgl.h>
#include "applicationInternal/hardware/hardwarePresenter.h"
#include "applicationInternal/gui/guiBase.h"
#include "applicationInternal/gui/guiRegistry.h"
#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/scenes/sceneRegistry.h"
#include "applicationInternal/commandHandler.h"
#include "applicationInternal/omote_log.h"
#include "guis/gui_sceneSelection.h"
#include "scenes/scene_allOff.h"

// colors are used in turn, red is reserved for the "all off" scene
static const uint32_t scene_colors[] = {BUTTON_BLUE, BUTTON_PURPLE, BUTTON_TEAL, BUTTON_ORANGE, BUTTON_GREEN, BUTTON_PINK};

static uint16_t activate_scene_command;
static bool doForceScene;
//void activate_scene_async(void *command) {
//  executeCommand(activate_scene_command);
//}
void activate_scene_cb(lv_timer_t *timer) {
  uint16_t scene_command_including_force = (uintptr_t)(timer->user_data);
  // get the force flag from the highest bit
  uint16_t activate_scene_command = scene_command_including_force & 0x7FFF;
  bool doForceScene = (scene_command_including_force & 0x8000) == 0x8000;
  if (doForceScene) {
    executeCommand(activate_scene_command, "FORCE");
  } else {
    executeCommand(activate_scene_command);
  }
}

// Activates the scene at this position of the scene list. force: send all the commands, even those
// which the remote thinks are not needed (what a long press did before)
static void activateSceneByIndex(int index, bool force) {
  std::string scene_name = get_scenes_on_sceneSelectionGUI()->at(index);

  activate_scene_command = get_activate_scene_command(scene_name);
  if (activate_scene_command != 0) {
    // this line is needed
    if (SceneLabel != NULL) {lv_label_set_text(SceneLabel, "changing...");}
    // Problem: screen will not get updated and show "changing..." if "executeCommand(activate_scene_command);" is called here
    // test 1 (does not work): call lv_timer_handler();
    // test 2 (does not work): async_call
    // test 3: lv_timer_create()
    // needs to run only once, and a very short period of 5 ms to wait until first run is enough

    uint16_t scene_command_including_force;
    if (force) {
      // put the force flag into the highest bit
      scene_command_including_force = activate_scene_command | 0x8000;
      omote_log_d("Scene with index %d and name %s was FORCE selected\r\n", index, scene_name.c_str());
    } else {
      scene_command_including_force = activate_scene_command;
      omote_log_d("Scene with index %d and name %s was selected\r\n", index, scene_name.c_str());
    }
    lv_timer_t *my_timer = lv_timer_create(activate_scene_cb, 50, (void *)(uintptr_t) scene_command_including_force);
    lv_timer_set_repeat_count(my_timer, 1);

  } else {
    omote_log_w("Cannot activate scene %s, because command was not found\r\n", scene_name.c_str());
  }
}

// ---- activation by a tap (the original behaviour) ---------------

static int lastShortClickedReceived;
static unsigned long int lastShortClickedReceivedTime;

static void sceneSelection_event_cb(lv_event_t* e) {

  int user_data = (intptr_t)(e->user_data);

  // we will receive the following events in that order:
  // LV_EVENT_PRESSED
  // LV_EVENT_RELEASED
  // only on short press: LV_EVENT_SHORT_CLICKED
  // both on short press and long press: LV_EVENT_CLICKED
  if (lv_event_get_code(e) == LV_EVENT_SHORT_CLICKED) {
    lastShortClickedReceived = user_data;
    lastShortClickedReceivedTime = millis();
    omote_log_v("short clicked, will see what happens next\r\n");
    return;

  } else if (lv_event_get_code(e) == LV_EVENT_CLICKED) {
    if ((lastShortClickedReceived == user_data) && (millis() - lastShortClickedReceivedTime < 10)) {
      omote_log_v("clicked, will send short click\r\n");
      doForceScene = false;
    } else {
      omote_log_v("clicked, will send long click\r\n");
      doForceScene = true;
    }
  } else {
    return;
  }
  activateSceneByIndex(user_data, doForceScene);
}

void create_tab_content_sceneSelection(lv_obj_t* tab) {

  // Add content to the sceneSelection tab

  lv_obj_set_layout(tab, LV_LAYOUT_FLEX);
  lv_obj_set_flex_flow(tab, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_scrollbar_mode(tab, LV_SCROLLBAR_MODE_ACTIVE);

  scene_list scenes = get_scenes_on_sceneSelectionGUI();

  // -- create a button for each scene ----------------------------------------
  if ((scenes != NULL) && (scenes->size() > 0)) {
    for (int i=0; i<scenes->size(); i++) {
      lv_obj_t* button = lv_btn_create(tab);
      uint32_t color = scenes->at(i) == scene_name_allOff
        ? BUTTON_RED
        : scene_colors[i % (sizeof(scene_colors) / sizeof(scene_colors[0]))];
#if (GUI_THEME_OPENREMOTE == 1)
      // OpenRemote look: translucent glass card, coloured tile, title and hint
      lv_obj_set_size(button, lv_pct(100), guiTheme_activityCardHeight());
      guiTheme_styleGlassCard(button);
      guiTheme_fillActivityCard(button, scenes->at(i).c_str(), "", color);
#else
      lv_obj_set_size(button, lv_pct(100), 42);
      lv_obj_set_style_radius(button, 30, LV_PART_MAIN);
      setButtonColor(button, color);
#endif
      lv_obj_add_event_cb(button, sceneSelection_event_cb, LV_EVENT_CLICKED,       (void *)(intptr_t)i);
      lv_obj_add_event_cb(button, sceneSelection_event_cb, LV_EVENT_SHORT_CLICKED, (void *)(intptr_t)i);

#if (GUI_THEME_OPENREMOTE != 1)
      lv_obj_t* label = lv_label_create(button);
      lv_label_set_text(label, scenes->at(i).c_str());
      lv_obj_center(label);
#endif
      }
  }

}

void notify_tab_before_delete_sceneSelection(void) {
  // remember to set all pointers to lvgl objects to NULL if they might be accessed from outside.
  // They must check if object is NULL and must not use it if so

}

void register_gui_sceneSelection(void){
  register_gui(std::string(tabName_sceneSelection), & create_tab_content_sceneSelection, & notify_tab_before_delete_sceneSelection);
}
