// Driving a page with the keys of the remote: a red outline moves from one element to the next.
// Ported from the "physical navigation focus" of LORDSn1per/OpenRemote-Firmware.
#include <lvgl.h>
#include "applicationInternal/gui/guiTheme.h"

#if (GUI_THEME_OPENREMOTE == 1)

static lv_group_t* group = NULL;
static lv_obj_t* marked = NULL;
static GuiThemeBackHandler backHandler = NULL;

void guiTheme_focusSetBackHandler(GuiThemeBackHandler handler) { backHandler = handler; }

void guiTheme_focusBegin(void) {
  guiTheme_focusEnd();
  group = lv_group_create();
}

void guiTheme_focusAdd(lv_obj_t* obj) {
  if (group != NULL && obj != NULL) lv_group_add_obj(group, obj);
}

void guiTheme_focusEnd(void) {
  if (group != NULL) lv_group_del(group);
  group = NULL;
  marked = NULL;
}

// the red outline is the style of LV_STATE_FOCUS_KEY
static void mark(lv_obj_t* obj) {
  if (marked != NULL && lv_obj_is_valid(marked)) lv_obj_clear_state(marked, LV_STATE_FOCUS_KEY);
  marked = obj;
  if (obj != NULL) {
    lv_obj_add_state(obj, LV_STATE_FOCUS_KEY);
    lv_obj_scroll_to_view_recursive(obj, LV_ANIM_ON);
  }
}

static void sendChanged(lv_obj_t* obj) {
  lv_event_send(obj, LV_EVENT_VALUE_CHANGED, NULL);
}

static void stepObject(lv_obj_t* obj, int direction) {
  if (lv_obj_check_type(obj, &lv_slider_class)) {
    int minimum = lv_slider_get_min_value(obj);
    int maximum = lv_slider_get_max_value(obj);
    int step = (maximum - minimum) / 20;
    if (step < 1) step = 1;
    int value = lv_slider_get_value(obj) + direction * step;
    if (value < minimum) value = minimum;
    if (value > maximum) value = maximum;
    lv_slider_set_value(obj, value, LV_ANIM_OFF);
    sendChanged(obj);
    // pages save a slider when it is released
    lv_event_send(obj, LV_EVENT_RELEASED, NULL);
  } else if (lv_obj_check_type(obj, &lv_dropdown_class)) {
    int count = lv_dropdown_get_option_cnt(obj);
    if (count <= 0) return;
    int selected = ((int)lv_dropdown_get_selected(obj) + direction + count) % count;
    lv_dropdown_set_selected(obj, selected);
    sendChanged(obj);
  } else if (lv_obj_check_type(obj, &lv_switch_class)) {
    if (direction > 0) lv_obj_add_state(obj, LV_STATE_CHECKED);
    else lv_obj_clear_state(obj, LV_STATE_CHECKED);
    sendChanged(obj);
  }
}

void guiTheme_focusAction(const std::string& action) {
  if (action == "back") {
    if (backHandler != NULL) backHandler();
    return;
  }
  if (group == NULL) return;
  lv_obj_t* focused = lv_group_get_focused(group);
  if (action == "next" || action == "prev") {
    if (action == "next") lv_group_focus_next(group);
    else lv_group_focus_prev(group);
    mark(lv_group_get_focused(group));
    return;
  }
  if (focused == NULL) return;
  if (action == "left") {
    stepObject(focused, -1);
  } else if (action == "right") {
    stepObject(focused, 1);
  } else if (action == "press") {
    if (lv_obj_check_type(focused, &lv_switch_class)) {
      if (lv_obj_has_state(focused, LV_STATE_CHECKED)) lv_obj_clear_state(focused, LV_STATE_CHECKED);
      else lv_obj_add_state(focused, LV_STATE_CHECKED);
      sendChanged(focused);
    } else if (lv_obj_check_type(focused, &lv_dropdown_class)) {
      stepObject(focused, 1);
    } else if (!lv_obj_check_type(focused, &lv_slider_class)) {
      lv_event_send(focused, LV_EVENT_CLICKED, NULL);
    }
  }
}

#else

void guiTheme_focusBegin(void) {}
void guiTheme_focusAdd(lv_obj_t* obj) {}
void guiTheme_focusEnd(void) {}
void guiTheme_focusAction(const std::string& action) {}
void guiTheme_focusSetBackHandler(GuiThemeBackHandler handler) {}

#endif
