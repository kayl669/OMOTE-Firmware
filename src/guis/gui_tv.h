#pragma once

#include <lvgl.h>

const char * const tabName_tv = "TV";
void register_gui_tv(void);
// text of the selected tab (TV, Bose, ...), shown as the page title
const char* gui_tv_getSelectedTabName(void);
extern int currentStartTab;
extern int currentIndex;
