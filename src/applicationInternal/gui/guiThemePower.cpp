// Battery history and the "Power" widgets (home widget and chart of the battery page).
// Ported in spirit from the Power widget of LORDSn1per/OpenRemote-Firmware: OpenRemote logs the battery on
// its SD card, here a small ring buffer is kept in RTC memory, which survives the deep sleep of the remote
// (but not a power loss or a flash).
#include <string.h>
#include <lvgl.h>
#include "applicationInternal/gui/guiTheme.h"

#if defined(ARDUINO)
  #include <Arduino.h>
  #define POWER_RTC_ATTR RTC_DATA_ATTR
#else
  #define POWER_RTC_ATTR
#endif

#if (GUI_THEME_OPENREMOTE == 1)

static const int HISTORY_SIZE = 672;               // one week at one sample every 15 minutes
static const unsigned long SAMPLE_PERIOD_MS = 15UL * 60UL * 1000UL;

// bit 7: charging, bits 0-6: percentage. 255: no sample
POWER_RTC_ATTR static uint8_t history[HISTORY_SIZE];
POWER_RTC_ATTR static uint16_t historyCount = 0;   // number of valid samples (max HISTORY_SIZE)
POWER_RTC_ATTR static uint16_t historyHead = 0;    // where the next sample goes
POWER_RTC_ATTR static uint32_t historyMagic = 0;
static unsigned long lastSampleMs = 0;
static bool sampledOnce = false;

static void ensureHistory() {
  if (historyMagic != 0x50575231) {   // first boot, or RTC memory lost
    memset(history, 255, sizeof(history));
    historyCount = 0;
    historyHead = 0;
    historyMagic = 0x50575231;
  }
}

void guiTheme_powerSample(int percentage, bool charging) {
  ensureHistory();
  unsigned long now = lv_tick_get();
  if (sampledOnce && (now - lastSampleMs) < SAMPLE_PERIOD_MS) return;
  sampledOnce = true;
  lastSampleMs = now;
  int pct = percentage < 0 ? 0 : (percentage > 100 ? 100 : percentage);
  history[historyHead] = (uint8_t)(pct | (charging ? 0x80 : 0));
  historyHead = (historyHead + 1) % HISTORY_SIZE;
  if (historyCount < HISTORY_SIZE) historyCount++;
}

// number of samples covered by a range: 0 = one day, 1 = three days, 2 = one week
static int rangeSamples(int range) { return range == 0 ? 96 : (range == 1 ? 288 : 672); }

// the sample "age" samples ago (0 = the latest). Returns -1 if there is none
static int sampleAt(int age) {
  if (age >= historyCount) return -1;
  int index = ((int)historyHead - 1 - age + 2 * HISTORY_SIZE) % HISTORY_SIZE;
  return history[index] == 255 ? -1 : history[index];
}

#define CHART_POINTS 96

void guiTheme_powerFillChart(lv_obj_t* chart, int range) {
  ensureHistory();
  lv_chart_series_t* series = lv_chart_get_series_next(chart, NULL);
  if (series == NULL) return;
  int samples = rangeSamples(range);
  int perPoint = samples / CHART_POINTS;   // samples averaged into one point
  for (int point = 0; point < CHART_POINTS; point++) {
    // the last point of the chart is the most recent bucket
    int bucket = CHART_POINTS - 1 - point;
    int sum = 0, count = 0;
    for (int k = 0; k < perPoint; k++) {
      int value = sampleAt(bucket * perPoint + k);
      if (value >= 0) { sum += (value & 0x7F); count++; }
    }
    series->y_points[point] = count ? (lv_coord_t)(sum / count) : LV_CHART_POINT_NONE;
  }
  lv_chart_refresh(chart);
}

lv_obj_t* guiTheme_createPowerChart(lv_obj_t* parent, int width, int height, int range) {
  lv_obj_t* chart = lv_chart_create(parent);
  lv_obj_set_size(chart, width, height);
  lv_chart_set_type(chart, LV_CHART_TYPE_LINE);
  lv_chart_set_point_count(chart, CHART_POINTS);
  lv_chart_set_range(chart, LV_CHART_AXIS_PRIMARY_Y, 0, 100);
  lv_chart_set_div_line_count(chart, 3, 0);
  lv_obj_set_style_bg_opa(chart, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_border_width(chart, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_all(chart, 0, LV_PART_MAIN);
  lv_obj_set_style_line_color(chart, lv_color_make(27, 40, 66), LV_PART_MAIN);   // grid
  lv_obj_set_style_line_width(chart, 2, LV_PART_ITEMS);
  lv_obj_set_style_size(chart, 0, LV_PART_INDICATOR);                           // no dots
  lv_obj_clear_flag(chart, LV_OBJ_FLAG_CLICKABLE);
  lv_chart_add_series(chart, lv_color_make(90, 162, 255), LV_CHART_AXIS_PRIMARY_Y);
  guiTheme_powerFillChart(chart, range);
  return chart;
}

// lowest, highest and average percentage of a range. Returns false if there is no sample
bool guiTheme_powerStats(int range, int* minimum, int* maximum, int* average) {
  ensureHistory();
  int samples = rangeSamples(range);
  int lo = 101, hi = -1, sum = 0, count = 0;
  for (int age = 0; age < samples; age++) {
    int value = sampleAt(age);
    if (value < 0) continue;
    value &= 0x7F;
    if (value < lo) lo = value;
    if (value > hi) hi = value;
    sum += value;
    count++;
  }
  if (count == 0) return false;
  *minimum = lo;
  *maximum = hi;
  *average = sum / count;
  return true;
}

#else

void guiTheme_powerSample(int percentage, bool charging) {}
void guiTheme_powerFillChart(lv_obj_t* chart, int range) {}
lv_obj_t* guiTheme_createPowerChart(lv_obj_t* parent, int width, int height, int range) { return NULL; }
bool guiTheme_powerStats(int range, int* minimum, int* maximum, int* average) { return false; }

#endif
