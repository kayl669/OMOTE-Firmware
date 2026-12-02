// Page swipe styles (Glide, None, Snap, Stack, Fade), ported from LORDSn1per/OpenRemote-Firmware.
//
// OpenRemote draws its transitions with snapshots of the pages. OMOTE always keeps the previous, the
// current and the next page alive in the tabview, so the transitions here move those live pages.
// Glide is the native scrolling of the tabview. For the other styles the tabview content does not scroll by
// itself: a horizontal flick starts an animation, and when it is over the tabview is switched to the new
// page without animation, which makes OMOTE rebuild its three pages as it always does.
#include <lvgl.h>
#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/gui/guiBase.h"
#include "applicationInternal/gui/guiMemoryOptimizer.h"

extern lv_obj_t* tabview;

#if (GUI_THEME_OPENREMOTE == 1)

static bool transitionActive = false;
static lv_obj_t* fromTab = NULL;
static lv_obj_t* toTab = NULL;
static int transitionDirection = 1;
static int transitionTarget = 0;
static int transitionFrom = 0;

// the tabview content scrolls by itself only in Glide
void guiTheme_applySwipeStyleToTabview(void) {
  if (tabview == NULL || !lv_obj_is_valid(tabview)) return;
  lv_obj_t* content = lv_tabview_get_content(tabview);
  if (guiTheme_settings().swipeStyle == SWIPE_GLIDE) {
    lv_obj_add_flag(content, LV_OBJ_FLAG_SCROLLABLE);
  } else {
    lv_obj_clear_flag(content, LV_OBJ_FLAG_SCROLLABLE);
  }
}

static void resetTab(lv_obj_t* tab) {
  if (tab == NULL || !lv_obj_is_valid(tab)) return;
  lv_obj_set_style_translate_x(tab, 0, 0);
  lv_obj_set_style_opa(tab, LV_OPA_COVER, 0);
}

static void switchTimerCb(lv_timer_t* timer) {
  // the tabview is rebuilt by this call: nothing of the old pages may be used afterwards
  fromTab = NULL;
  toTab = NULL;
  transitionActive = false;
  if (tabview != NULL && lv_obj_is_valid(tabview)) {
    lv_tabview_set_act(tabview, transitionTarget, LV_ANIM_OFF);
  }
}

static void animExec(void* var, int32_t value) {
  if (fromTab == NULL || toTab == NULL || !lv_obj_is_valid(fromTab) || !lv_obj_is_valid(toTab)) return;
  float t = (float)value / 1024.0f;   // can go a little over 1.0 with an overshoot
  float held = t > 1.0f ? 1.0f : t;
  int width = SCR_WIDTH;
  switch (guiTheme_settings().swipeStyle) {
    case SWIPE_SNAP:
      // both pages move together, with an ease out
      lv_obj_set_style_translate_x(fromTab, (lv_coord_t)(-transitionDirection * width * t), 0);
      lv_obj_set_style_translate_x(toTab, (lv_coord_t)(-transitionDirection * width * t), 0);
      break;
    case SWIPE_STACK:
      // the old page backs off a quarter of the way, the new one arrives over it
      lv_obj_set_style_translate_x(fromTab, (lv_coord_t)(-transitionDirection * width * 0.25f * held), 0);
      lv_obj_set_style_translate_x(toTab, (lv_coord_t)(-transitionDirection * width * t), 0);
      break;
    case SWIPE_FADE:
      lv_obj_set_style_opa(toTab, (lv_opa_t)(255.0f * held), 0);
      break;
    default:
      break;
  }
}

static void animReady(lv_anim_t* a) {
  resetTab(fromTab);
  resetTab(toTab);
  // let the animation finish before the pages are destroyed
  lv_timer_t* timer = lv_timer_create(switchTimerCb, 1, NULL);
  lv_timer_set_repeat_count(timer, 1);
}

static void startTransition(int direction) {
  if (transitionActive || tabview == NULL || !lv_obj_is_valid(tabview)) return;
  int active = gui_memoryOptimizer_getActiveTabID();
  int target = active + direction;
  if (!gui_memoryOptimizer_isTabIDInMemory(target)) return;
  lv_obj_t* content = lv_tabview_get_content(tabview);
  fromTab = lv_obj_get_child(content, active);
  toTab = lv_obj_get_child(content, target);
  if (fromTab == NULL || toTab == NULL) return;
  transitionDirection = direction;
  transitionTarget = target;
  transitionFrom = active;

  std::string name = gui_memoryOptimizer_getTabGUIname(target);
  if (name != "") guiTheme_setTitleForGui(name.c_str(), direction);

  int style = guiTheme_settings().swipeStyle;
  if (style == SWIPE_NONE) {
    transitionActive = true;
    lv_timer_t* timer = lv_timer_create(switchTimerCb, 1, NULL);
    lv_timer_set_repeat_count(timer, 1);
    return;
  }
  transitionActive = true;
  // the page that arrives must be drawn on top
  lv_obj_move_foreground(toTab);
  if (style == SWIPE_FADE) {
    lv_obj_set_style_translate_x(toTab, -direction * SCR_WIDTH, 0);
    lv_obj_set_style_opa(toTab, LV_OPA_TRANSP, 0);
  }

  lv_anim_t a;
  lv_anim_init(&a);
  lv_anim_set_var(&a, toTab);
  lv_anim_set_values(&a, 0, 1024);
  lv_anim_set_exec_cb(&a, animExec);
  lv_anim_set_ready_cb(&a, animReady);
  lv_anim_set_time(&a, guiTheme_settings().swipeMs);
  switch (style) {
    case SWIPE_SNAP:  lv_anim_set_path_cb(&a, lv_anim_path_ease_out); break;
    case SWIPE_STACK: lv_anim_set_path_cb(&a, lv_anim_path_overshoot); break;
    default:          lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out); break;
  }
  lv_anim_start(&a);
}

// called by the gesture handler of the screen. Returns true if the gesture was used
bool guiTheme_onSwipeGesture(lv_dir_t dir) {
  if (guiTheme_settings().swipeStyle == SWIPE_GLIDE) return false;
  if (dir != LV_DIR_LEFT && dir != LV_DIR_RIGHT) return false;
  // a flick to the left shows the page on the right, like Glide does
  startTransition(dir == LV_DIR_LEFT ? 1 : -1);
  return true;
}

#else

void guiTheme_applySwipeStyleToTabview(void) {}
bool guiTheme_onSwipeGesture(lv_dir_t dir) { return false; }

#endif
