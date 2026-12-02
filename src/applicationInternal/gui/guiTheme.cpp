#include <string>
#include <string.h>
#include <ctype.h>
#include "applicationInternal/gui/guiTheme.h"
#include "applicationInternal/gui/guiTheme_wallpaper.h"

static lv_obj_t* wallpaper = NULL;

static void wallpaperDeleteCb(lv_event_t* e) { wallpaper = NULL; }

void guiTheme_applyWallpaper(void) {
#if (GUI_THEME_OPENREMOTE == 1)
  lv_obj_t* screen = lv_scr_act();
  const GuiThemePreset& preset = guiTheme_preset();
  // the screen can have been replaced since the last call: the old wallpaper is then already gone
  if (wallpaper != NULL && lv_obj_is_valid(wallpaper) && lv_obj_get_parent(wallpaper) == screen) {
    lv_obj_move_background(wallpaper);
    return;
  }
  if (preset.wallpaper == 1) {
    wallpaper = lv_img_create(screen);
    lv_img_set_src(wallpaper, &cinemaWallpaper);
  } else {
    wallpaper = lv_obj_create(screen);
    lv_obj_remove_style_all(wallpaper);
    lv_obj_set_size(wallpaper, SCR_WIDTH, SCR_HEIGHT);
    lv_obj_set_style_bg_color(wallpaper, lv_color_hex(preset.backgroundTop), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(wallpaper, LV_OPA_COVER, LV_PART_MAIN);
    if (preset.wallpaper == 2) {
      lv_obj_set_style_bg_grad_color(wallpaper, lv_color_hex(preset.backgroundBottom), LV_PART_MAIN);
      lv_obj_set_style_bg_grad_dir(wallpaper, LV_GRAD_DIR_VER, LV_PART_MAIN);
    }
  }
  lv_obj_set_pos(wallpaper, 0, 0);
  lv_obj_clear_flag(wallpaper, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(wallpaper, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(wallpaper, wallpaperDeleteCb, LV_EVENT_DELETE, NULL);
  lv_obj_move_background(wallpaper);
#endif
}

void guiTheme_removeWallpaper(void) {
  if (wallpaper != NULL && lv_obj_is_valid(wallpaper)) lv_obj_del(wallpaper);
  wallpaper = NULL;
}

void guiTheme_makeTransparent(lv_obj_t* obj) {
#if (GUI_THEME_OPENREMOTE == 1)
  if (obj == NULL) return;
  lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN);
#endif
}

void guiTheme_styleGlassCard(lv_obj_t* obj) {
  const GuiThemePreset& preset = guiTheme_preset();
  bool box = preset.glassEnabled && guiTheme_settings().activityBoxes;
  lv_obj_set_style_bg_color(obj, lv_color_hex(preset.glassColor), LV_PART_MAIN);
  lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_NONE, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(obj, box ? preset.glassOpacity : LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_color(obj, lv_color_white(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(obj, box ? LV_OPA_50 : LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(obj, box ? 1 : 0, LV_PART_MAIN);
  lv_obj_set_style_radius(obj, 9, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
}

void guiTheme_stylePill(lv_obj_t* obj) {
  lv_obj_set_style_radius(obj, 16, LV_PART_MAIN);
  lv_obj_set_style_bg_color(obj, lv_color_black(), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(obj, 115, LV_PART_MAIN);
  lv_obj_set_style_border_color(obj, lv_color_white(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(obj, 64, LV_PART_MAIN);
  lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
  lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

// ---- activity cards -------------------------------------------------------------------------------

static int tileSizePixels() {
  switch (guiTheme_settings().tileSize) {
    case 0: return 30;
    case 2: return 44;
    default: return 38;
  }
}
int guiTheme_activityCardHeight(void) { return tileSizePixels() + 10; }

static const lv_font_t* activityFont() {
  switch (guiTheme_settings().activityTextSize) {
    case 0: return &lv_font_montserrat_12;
    case 2: return &lv_font_montserrat_20;
    default: return &lv_font_montserrat_14;
  }
}

// symbol of the tile, chosen from the name of the scene
const char* guiTheme_iconForName(const char* name) {
  std::string n(name);
  for (auto& c : n) c = tolower((unsigned char)c);
  if (n.find("off") != std::string::npos) return LV_SYMBOL_POWER;
  if (n.find("freebox") != std::string::npos) return LV_SYMBOL_PLAY;
  if (n.find("tv") != std::string::npos) return LV_SYMBOL_VIDEO;
  if (n.find("film") != std::string::npos || n.find("blu") != std::string::npos || n.find("dvd") != std::string::npos) return LV_SYMBOL_VIDEO;
  if (n.find("console") != std::string::npos || n.find("game") != std::string::npos) return LV_SYMBOL_KEYBOARD;
  if (n.find("music") != std::string::npos || n.find("amp") != std::string::npos || n.find("audio") != std::string::npos) return LV_SYMBOL_AUDIO;
  if (n.find("light") != std::string::npos || n.find("home") != std::string::npos) return LV_SYMBOL_HOME;
  return LV_SYMBOL_PLAY;
}

// game controller icon (the lvgl symbol font has none), drawn with shapes in the tile
static bool isGamepadName(const char* name) {
  std::string n(name);
  for (auto& ch : n) ch = tolower((unsigned char)ch);
  return n.find("console") != std::string::npos || n.find("game") != std::string::npos;
}

static lv_obj_t* addShape(lv_obj_t* parent, int x, int y, int w, int h, int radius, bool filled) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_pos(o, x, y);
  lv_obj_set_size(o, w, h);
  lv_obj_set_style_radius(o, radius, LV_PART_MAIN);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  if (filled) {
    lv_obj_set_style_bg_color(o, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN);
  }
  return o;
}

static bool isTvName(const char* name) {
  std::string n(name);
  for (auto& ch : n) ch = tolower((unsigned char)ch);
  return n == "tv" || n.find("tele") != std::string::npos || n.find("television") != std::string::npos;
}

// television icon: a screen with a border, a stand and two antennas
static void drawTv(lv_obj_t* tile, lv_color_t tileColor, int tileSize) {
  const int w = tileSize * 24 / 38;
  const int h = tileSize * 16 / 38;
  const int x0 = (tileSize - w) / 2;
  const int y0 = (tileSize - h) / 2 - tileSize / 38 - 1;
  lv_obj_t* screen = addShape(tile, x0, y0, w, h, 3, true);
  lv_obj_t* glass = addShape(tile, x0 + 2, y0 + 2, w - 4, h - 4, 2, true);
  lv_obj_set_style_bg_color(glass, tileColor, LV_PART_MAIN);
  (void)screen;
  // stand
  const int sw = w / 2;
  addShape(tile, (tileSize - sw) / 2, y0 + h + 1, sw, 2, 1, true);
  // antennas
  lv_obj_t* a1 = addShape(tile, tileSize / 2 - 5, y0 - 4, 2, 5, 1, true);
  lv_obj_t* a2 = addShape(tile, tileSize / 2 + 3, y0 - 4, 2, 5, 1, true);
  lv_obj_set_style_transform_angle(a1, -300, LV_PART_MAIN);
  lv_obj_set_style_transform_angle(a2, 300, LV_PART_MAIN);
}

// the television icon alone (transparent screen), to put over a tab of the tab bar
lv_obj_t* guiTheme_createTvIcon(lv_obj_t* parent, int size) {
  lv_obj_t* icon = lv_obj_create(parent);
  lv_obj_remove_style_all(icon);
  lv_obj_set_size(icon, size, size);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_SCROLLABLE);
  drawTv(icon, lv_color_black(), size);
  // the screen (1st child) is only an outline and the glass (2nd child) is removed, so the background of the
  // tab shows through, like the coloured tile does in the activity
  lv_obj_t* screen = lv_obj_get_child(icon, 0);
  lv_obj_t* glass = lv_obj_get_child(icon, 1);
  if (glass != NULL) lv_obj_del(glass);
  if (screen != NULL) {
    lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, LV_PART_MAIN);
    lv_obj_set_style_border_color(screen, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_border_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_width(screen, 2, LV_PART_MAIN);
  }
  return icon;
}

static void drawGamepad(lv_obj_t* tile, lv_color_t tileColor, int tileSize);

// the game controller of the activity, to put over a tab of the tab bar
lv_obj_t* guiTheme_createGamepadIcon(lv_obj_t* parent, int size) {
  lv_obj_t* icon = lv_obj_create(parent);
  lv_obj_remove_style_all(icon);
  lv_obj_set_size(icon, size, size);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(icon, LV_OBJ_FLAG_SCROLLABLE);
  // the same drawing as the activity; its cut-outs are a dark colour that suits any tab background
  drawGamepad(icon, lv_color_hex(0x20283a), size);
  return icon;
}

static void drawGamepad(lv_obj_t* tile, lv_color_t tileColor, int tileSize) {
  const int w = tileSize * 24 / 38;           // body
  const int h = tileSize * 15 / 38;
  const int x0 = (tileSize - w) / 2;
  const int y0 = (tileSize - h) / 2;
  lv_obj_t* body = addShape(tile, x0, y0, w, h, h / 2, true);
  // grips: the body is rounder at the bottom
  const int g = h / 2;
  addShape(tile, x0 + w / 10, y0 + h / 2, g, g + 2, g / 2, true);
  addShape(tile, x0 + w - w / 10 - g, y0 + h / 2, g, g + 2, g / 2, true);
  (void)body;
  // cross on the left, in the colour of the tile
  const int cx = x0 + w / 4 + 1;
  const int cy = y0 + h / 2 - 1;
  const int arm = h / 2;
  const int th = (h / 5 > 2) ? h / 5 : 2;
  lv_obj_t* a = addShape(tile, cx - arm / 2, cy - th / 2, arm, th, 1, true);
  lv_obj_t* b2 = addShape(tile, cx - th / 2, cy - arm / 2, th, arm, 1, true);
  lv_obj_set_style_bg_color(a, tileColor, LV_PART_MAIN);
  lv_obj_set_style_bg_color(b2, tileColor, LV_PART_MAIN);
  // two buttons on the right
  const int d = (h / 4 > 3) ? h / 4 : 3;
  const int bx = x0 + w * 3 / 4;
  lv_obj_t* b1 = addShape(tile, bx - d, cy - d / 2 - 1, d, d, LV_RADIUS_CIRCLE, true);
  lv_obj_t* b3 = addShape(tile, bx + 1, cy - d / 2 + 2, d, d, LV_RADIUS_CIRCLE, true);
  lv_obj_set_style_bg_color(b1, tileColor, LV_PART_MAIN);
  lv_obj_set_style_bg_color(b3, tileColor, LV_PART_MAIN);
}

lv_obj_t* guiTheme_fillActivityCard(lv_obj_t* card, const char* title, const char* subtitle, uint32_t tileColor) {
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
  const int tileSize = tileSizePixels();
  const int cardHeight = tileSize + 10;

  lv_obj_t* tile = lv_obj_create(card);
  lv_obj_remove_style_all(tile);
  lv_obj_set_pos(tile, 4, 4);
  lv_obj_set_size(tile, tileSize, tileSize);
  lv_obj_set_style_radius(tile, 8, LV_PART_MAIN);
  lv_obj_set_style_bg_color(tile, lv_color_hex(tileColor), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(tile, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_clear_flag(tile, LV_OBJ_FLAG_SCROLLABLE);
  if (isGamepadName(title)) {
    drawGamepad(tile, lv_color_hex(tileColor), tileSize);
  } else if (isTvName(title)) {
    drawTv(tile, lv_color_hex(tileColor), tileSize);
  } else {
    lv_obj_t* icon = lv_label_create(tile);
    lv_label_set_text(icon, guiTheme_iconForName(title));
    lv_obj_set_style_text_font(icon, &lv_font_montserrat_16, LV_PART_MAIN);
    lv_obj_set_style_text_color(icon, lv_color_white(), LV_PART_MAIN);
    lv_obj_center(icon);
  }

  const int textX = tileSize + 14;
  const lv_font_t* font = activityFont();
  // the name must fit on one line: a smaller font if it would not
  const int nameWidth = 210 - textX;
  lv_point_t textSize;
  lv_txt_get_size(&textSize, title, font, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  if (textSize.x > nameWidth && font != &lv_font_montserrat_12) font = &lv_font_montserrat_12;
  const int nameHeight = lv_font_get_line_height(font);
  const bool hasSubtitle = subtitle != NULL && subtitle[0] != 0;
  const int blockHeight = hasSubtitle ? nameHeight + 12 : nameHeight;
  const int nameY = (cardHeight - blockHeight) / 2 - 1;
  lv_obj_t* name = lv_label_create(card);
  lv_label_set_text(name, title);
  lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
  lv_obj_set_width(name, nameWidth);
  lv_obj_set_pos(name, textX, nameY);
  lv_obj_set_style_text_font(name, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(name, lv_color_white(), LV_PART_MAIN);
  lv_obj_clear_flag(name, LV_OBJ_FLAG_CLICKABLE);

  if (hasSubtitle) {
    lv_obj_t* hint = lv_label_create(card);
    lv_label_set_text(hint, subtitle);
    lv_obj_set_pos(hint, textX, nameY + nameHeight);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_10, LV_PART_MAIN);
    lv_obj_set_style_text_color(hint, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_opa(hint, 166, LV_PART_MAIN);
    lv_obj_clear_flag(hint, LV_OBJ_FLAG_CLICKABLE);
  }

  return tile;
}

void guiTheme_createEmptyState(lv_obj_t* parent, const char* title, const char* subtitle) {
  lv_obj_t* box = lv_obj_create(parent);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, lv_pct(100), 200);
  lv_obj_clear_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  // the OpenRemote emblem: a blue ring around a blue dot
  lv_obj_t* ring = lv_obj_create(box);
  lv_obj_remove_style_all(ring);
  lv_obj_set_size(ring, 76, 76);
  lv_obj_align(ring, LV_ALIGN_TOP_MID, 0, 16);
  lv_obj_set_style_radius(ring, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_border_width(ring, 10, 0);
  lv_obj_set_style_border_color(ring, lv_color_make(0x2F, 0x8C, 0xFF), 0);
  lv_obj_set_style_border_opa(ring, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_opa(ring, LV_OPA_TRANSP, 0);
  lv_obj_t* dot = lv_obj_create(ring);
  lv_obj_remove_style_all(dot);
  lv_obj_set_size(dot, 28, 28);
  lv_obj_center(dot);
  lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
  lv_obj_set_style_bg_color(dot, lv_color_make(0x2F, 0x8C, 0xFF), 0);
  lv_obj_set_style_bg_opa(dot, LV_OPA_COVER, 0);

  lv_obj_t* heading = lv_label_create(box);
  lv_label_set_text(heading, title);
  lv_obj_set_style_text_font(heading, &lv_font_montserrat_16, 0);
  lv_obj_set_style_text_color(heading, lv_color_white(), 0);
  lv_obj_align(heading, LV_ALIGN_TOP_MID, 0, 112);
  lv_obj_t* hint = lv_label_create(box);
  lv_label_set_text(hint, subtitle);
  lv_obj_set_width(hint, 200);
  lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(hint, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);
  lv_obj_set_style_text_color(hint, lv_color_white(), 0);
  lv_obj_set_style_text_opa(hint, LV_OPA_60, 0);
  lv_obj_align(hint, LV_ALIGN_TOP_MID, 0, 138);
}

// ---- settings pages ----------------------------------------------------------------------------

static inline lv_color_t rgb(uint8_t r, uint8_t g, uint8_t b) { return lv_color_make(r, g, b); }

void guiTheme_applySettingsBackground(lv_obj_t* page) {
#if (GUI_THEME_OPENREMOTE == 1)
  lv_obj_set_style_bg_color(page, rgb(9, 18, 36), LV_PART_MAIN);
  lv_obj_set_style_bg_grad_color(page, rgb(18, 54, 127), LV_PART_MAIN);
  lv_obj_set_style_bg_grad_dir(page, LV_GRAD_DIR_VER, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(page, LV_OPA_COVER, LV_PART_MAIN);
#endif
}

void guiTheme_styleSettingsCard(lv_obj_t* card) {
  lv_obj_set_style_bg_color(card, rgb(13, 22, 42), LV_PART_MAIN);
  lv_obj_set_style_bg_grad_dir(card, LV_GRAD_DIR_NONE, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(card, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_color(card, rgb(34, 54, 92), LV_PART_MAIN);
  lv_obj_set_style_border_opa(card, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(card, 1, LV_PART_MAIN);
  lv_obj_set_style_radius(card, 14, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(card, 0, LV_PART_MAIN);
  lv_obj_set_style_clip_corner(card, false, LV_PART_MAIN);
  lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
}

void guiTheme_styleSectionLabel(lv_obj_t* label) {
  lv_obj_set_style_text_font(label, &lv_font_montserrat_14, LV_PART_MAIN);
  lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
  lv_obj_set_style_pad_left(label, 4, LV_PART_MAIN);
}

lv_color_t guiTheme_mutedTextColor(void) { return rgb(142, 155, 180); }

void guiTheme_styleSwitch(lv_obj_t* sw) {
  lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sw, rgb(38, 50, 76), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(sw, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sw, rgb(38, 50, 76), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sw, rgb(58, 139, 255), LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_grad_color(sw, rgb(31, 99, 232), LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_grad_dir(sw, LV_GRAD_DIR_VER, LV_PART_INDICATOR | LV_STATE_CHECKED);
  lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sw, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(sw, LV_OPA_COVER, LV_PART_KNOB);
  // negative pad keeps the knob inside the track
  lv_obj_set_style_pad_all(sw, -3, LV_PART_KNOB);
}

void guiTheme_styleSlider(lv_obj_t* sl) {
  lv_obj_set_style_radius(sl, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_bg_color(sl, rgb(30, 42, 68), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(sl, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(sl, LV_RADIUS_CIRCLE, LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(sl, rgb(31, 99, 232), LV_PART_INDICATOR);
  lv_obj_set_style_bg_grad_color(sl, rgb(90, 162, 255), LV_PART_INDICATOR);
  lv_obj_set_style_bg_grad_dir(sl, LV_GRAD_DIR_HOR, LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(sl, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(sl, LV_RADIUS_CIRCLE, LV_PART_KNOB);
  lv_obj_set_style_bg_color(sl, lv_color_white(), LV_PART_KNOB);
  lv_obj_set_style_bg_opa(sl, LV_OPA_COVER, LV_PART_KNOB);
  lv_obj_set_style_border_width(sl, 0, LV_PART_KNOB);
  lv_obj_set_style_pad_all(sl, 6, LV_PART_KNOB);
  // generous touch target around the track
  lv_obj_set_ext_click_area(sl, 10);
}

void guiTheme_styleDropdown(lv_obj_t* dropdown) {
  lv_obj_set_style_text_font(dropdown, &lv_font_montserrat_12, LV_PART_MAIN);
  lv_obj_set_style_text_color(dropdown, lv_color_white(), LV_PART_MAIN);
  lv_obj_set_style_bg_color(dropdown, rgb(20, 34, 62), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(dropdown, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(dropdown, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(dropdown, rgb(52, 88, 150), LV_PART_MAIN);
  lv_obj_set_style_border_opa(dropdown, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(dropdown, 11, LV_PART_MAIN);   // a pill at 22px tall
  lv_obj_set_style_pad_left(dropdown, 10, LV_PART_MAIN);
  lv_obj_set_style_pad_right(dropdown, 8, LV_PART_MAIN);
  lv_obj_set_style_text_color(dropdown, rgb(90, 162, 255), LV_PART_INDICATOR);
  lv_dropdown_set_selected_highlight(dropdown, true);
  lv_obj_t* list = lv_dropdown_get_list(dropdown);
  lv_obj_set_style_bg_color(list, rgb(13, 22, 42), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_border_width(list, 1, LV_PART_MAIN);
  lv_obj_set_style_border_color(list, rgb(52, 88, 150), LV_PART_MAIN);
  lv_obj_set_style_radius(list, 12, LV_PART_MAIN);
  lv_obj_set_style_text_font(list, &lv_font_montserrat_12, LV_PART_MAIN);
  lv_obj_set_style_text_color(list, rgb(190, 202, 222), LV_PART_MAIN);
  lv_obj_set_style_bg_color(list, rgb(43, 123, 255), LV_PART_SELECTED);
  lv_obj_set_style_bg_opa(list, LV_OPA_COVER, LV_PART_SELECTED);
  lv_obj_set_style_text_color(list, lv_color_white(), LV_PART_SELECTED);
}

// ---- global lvgl theme -----------------------------------------------------------------------------------

#if (GUI_THEME_OPENREMOTE == 1)

static lv_theme_t openremoteTheme;
static lv_style_t styleButton, styleButtonPressed, styleFocus;
static lv_style_t styleSliderMain, styleSliderIndicator, styleSliderKnob;
static lv_style_t styleSwitchMain, styleSwitchIndicator, styleSwitchChecked, styleSwitchKnob;
static lv_style_t styleDropdown, styleDropdownList, styleDropdownSelected;
static lv_style_t styleBarMain, styleBarIndicator;
static bool themeStylesReady = false;

static lv_color_t rgbc(uint8_t r, uint8_t g, uint8_t b) { return lv_color_make(r, g, b); }

static void initThemeStyles() {
  if (themeStylesReady) return;
  themeStylesReady = true;
  // buttons without a colour of their own: navy glass
  lv_style_init(&styleButton);
  lv_style_set_radius(&styleButton, 12);
  lv_style_set_bg_color(&styleButton, rgbc(22, 36, 66));
  lv_style_set_bg_opa(&styleButton, LV_OPA_COVER);
  lv_style_set_border_color(&styleButton, rgbc(52, 88, 150));
  lv_style_set_border_width(&styleButton, 1);
  lv_style_set_shadow_width(&styleButton, 0);
  lv_style_set_text_color(&styleButton, lv_color_white());
  lv_style_init(&styleButtonPressed);
  lv_style_set_bg_color(&styleButtonPressed, rgbc(43, 123, 255));
  // keyboard focus: red outline
  lv_style_init(&styleFocus);
  lv_style_set_outline_color(&styleFocus, rgbc(255, 69, 58));
  lv_style_set_outline_width(&styleFocus, 2);
  lv_style_set_outline_pad(&styleFocus, 1);
  lv_style_set_outline_opa(&styleFocus, LV_OPA_COVER);
  // sliders
  lv_style_init(&styleSliderMain);
  lv_style_set_radius(&styleSliderMain, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleSliderMain, rgbc(30, 42, 68));
  lv_style_set_bg_opa(&styleSliderMain, LV_OPA_COVER);
  lv_style_init(&styleSliderIndicator);
  lv_style_set_radius(&styleSliderIndicator, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleSliderIndicator, rgbc(31, 99, 232));
  lv_style_set_bg_grad_color(&styleSliderIndicator, rgbc(90, 162, 255));
  lv_style_set_bg_grad_dir(&styleSliderIndicator, LV_GRAD_DIR_HOR);
  lv_style_set_bg_opa(&styleSliderIndicator, LV_OPA_COVER);
  lv_style_init(&styleSliderKnob);
  lv_style_set_radius(&styleSliderKnob, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleSliderKnob, lv_color_white());
  lv_style_set_bg_opa(&styleSliderKnob, LV_OPA_COVER);
  lv_style_set_border_width(&styleSliderKnob, 0);
  lv_style_set_pad_all(&styleSliderKnob, 6);
  // switches
  lv_style_init(&styleSwitchMain);
  lv_style_set_radius(&styleSwitchMain, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleSwitchMain, rgbc(38, 50, 76));
  lv_style_set_bg_opa(&styleSwitchMain, LV_OPA_COVER);
  lv_style_init(&styleSwitchIndicator);
  lv_style_set_radius(&styleSwitchIndicator, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleSwitchIndicator, rgbc(38, 50, 76));
  lv_style_set_bg_opa(&styleSwitchIndicator, LV_OPA_COVER);
  lv_style_init(&styleSwitchChecked);
  lv_style_set_bg_color(&styleSwitchChecked, rgbc(58, 139, 255));
  lv_style_set_bg_grad_color(&styleSwitchChecked, rgbc(31, 99, 232));
  lv_style_set_bg_grad_dir(&styleSwitchChecked, LV_GRAD_DIR_VER);
  lv_style_init(&styleSwitchKnob);
  lv_style_set_bg_color(&styleSwitchKnob, lv_color_white());
  lv_style_set_bg_opa(&styleSwitchKnob, LV_OPA_COVER);
  lv_style_set_pad_all(&styleSwitchKnob, -3);
  // dropdowns
  lv_style_init(&styleDropdown);
  lv_style_set_bg_color(&styleDropdown, rgbc(20, 34, 62));
  lv_style_set_bg_opa(&styleDropdown, LV_OPA_COVER);
  lv_style_set_border_color(&styleDropdown, rgbc(52, 88, 150));
  lv_style_set_border_width(&styleDropdown, 1);
  lv_style_set_radius(&styleDropdown, 11);
  lv_style_set_text_color(&styleDropdown, lv_color_white());
  lv_style_init(&styleDropdownList);
  lv_style_set_bg_color(&styleDropdownList, rgbc(13, 22, 42));
  lv_style_set_bg_opa(&styleDropdownList, LV_OPA_COVER);
  lv_style_set_border_color(&styleDropdownList, rgbc(52, 88, 150));
  lv_style_set_border_width(&styleDropdownList, 1);
  lv_style_set_radius(&styleDropdownList, 12);
  lv_style_set_text_color(&styleDropdownList, rgbc(190, 202, 222));
  lv_style_init(&styleDropdownSelected);
  lv_style_set_bg_color(&styleDropdownSelected, rgbc(43, 123, 255));
  lv_style_set_bg_opa(&styleDropdownSelected, LV_OPA_COVER);
  lv_style_set_text_color(&styleDropdownSelected, lv_color_white());
  // progress bars
  lv_style_init(&styleBarMain);
  lv_style_set_radius(&styleBarMain, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleBarMain, rgbc(30, 42, 68));
  lv_style_set_bg_opa(&styleBarMain, LV_OPA_COVER);
  lv_style_init(&styleBarIndicator);
  lv_style_set_radius(&styleBarIndicator, LV_RADIUS_CIRCLE);
  lv_style_set_bg_color(&styleBarIndicator, rgbc(31, 99, 232));
  lv_style_set_bg_grad_color(&styleBarIndicator, rgbc(90, 162, 255));
  lv_style_set_bg_grad_dir(&styleBarIndicator, LV_GRAD_DIR_HOR);
  lv_style_set_bg_opa(&styleBarIndicator, LV_OPA_COVER);
}

static void themeApplyCb(lv_theme_t* theme, lv_obj_t* obj) {
  (void)theme;
  if (lv_obj_check_type(obj, &lv_btn_class)) {
    lv_obj_add_style(obj, &styleButton, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleButtonPressed, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_add_style(obj, &styleFocus, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  } else if (lv_obj_check_type(obj, &lv_slider_class)) {
    lv_obj_add_style(obj, &styleSliderMain, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleSliderIndicator, LV_PART_INDICATOR);
    lv_obj_add_style(obj, &styleSliderKnob, LV_PART_KNOB);
    lv_obj_add_style(obj, &styleFocus, LV_PART_KNOB | LV_STATE_FOCUS_KEY);
  } else if (lv_obj_check_type(obj, &lv_switch_class)) {
    lv_obj_add_style(obj, &styleSwitchMain, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleSwitchIndicator, LV_PART_INDICATOR);
    lv_obj_add_style(obj, &styleSwitchChecked, LV_PART_INDICATOR | LV_STATE_CHECKED);
    lv_obj_add_style(obj, &styleSwitchKnob, LV_PART_KNOB);
    lv_obj_add_style(obj, &styleFocus, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  } else if (lv_obj_check_type(obj, &lv_dropdown_class)) {
    lv_obj_add_style(obj, &styleDropdown, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleFocus, LV_PART_MAIN | LV_STATE_FOCUS_KEY);
  } else if (lv_obj_check_type(obj, &lv_dropdownlist_class)) {
    lv_obj_add_style(obj, &styleDropdownList, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleDropdownSelected, LV_PART_SELECTED);
  } else if (lv_obj_check_type(obj, &lv_bar_class)) {
    lv_obj_add_style(obj, &styleBarMain, LV_PART_MAIN);
    lv_obj_add_style(obj, &styleBarIndicator, LV_PART_INDICATOR);
  }
}

void guiTheme_installLvglTheme(void) {
  initThemeStyles();
  lv_theme_t* parent = lv_disp_get_theme(NULL);
  lv_theme_set_parent(&openremoteTheme, parent);
  lv_theme_set_apply_cb(&openremoteTheme, themeApplyCb);
  lv_disp_set_theme(NULL, &openremoteTheme);
}

void guiTheme_styleActionButton(lv_obj_t* button) {
  lv_obj_set_style_radius(button, 12, LV_PART_MAIN);
  lv_obj_set_style_border_color(button, lv_color_white(), LV_PART_MAIN);
  lv_obj_set_style_border_opa(button, 60, LV_PART_MAIN);
  lv_obj_set_style_border_width(button, 1, LV_PART_MAIN);
  lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN);
}

#else

void guiTheme_installLvglTheme(void) {}
void guiTheme_styleActionButton(lv_obj_t* button) {}
lv_obj_t* guiTheme_createTvIcon(lv_obj_t* parent, int size) { return NULL; }
lv_obj_t* guiTheme_createGamepadIcon(lv_obj_t* parent, int size) { return NULL; }

#endif
