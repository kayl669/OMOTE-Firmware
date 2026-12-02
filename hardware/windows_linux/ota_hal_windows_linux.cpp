#include "ota_hal_windows_linux.h"

#if (ENABLE_OTA == 1)

#include <stddef.h>
#include "simulator_state.h"
#include "guis/gui_ota.h"

// There is no firmware to receive in the simulator: the "OMOTE hardware" window asks for the start, the progress
// or the failure of an update, and this loop (in the main thread, where lvgl can be used) forwards it to the screen.
static tOtaStartCallback otaStartCb = NULL;
static tOtaProgressCallback otaProgressCb = NULL;

void set_ota_start_cb_HAL(tOtaStartCallback cb) { otaStartCb = cb; }
void set_ota_progress_cb_HAL(tOtaProgressCallback cb) { otaProgressCb = cb; }
void init_ota_HAL(void) {}

void ota_loop_HAL(void) {
  // the screen of the update is opened by the start, or by the first progress (so the progress bar and the failure work alone)
  static bool screenOpen = false;
  if (simState.otaStartRequested) {
    simState.otaStartRequested = false;
    if (otaStartCb != NULL) otaStartCb();
    screenOpen = true;
  }
  int progress = simState.otaProgressRequested;
  if (progress != -2) {
    simState.otaProgressRequested = -2;
    if (!screenOpen && otaStartCb != NULL) {
      otaStartCb();
      screenOpen = true;
    }
    if (otaProgressCb != NULL) otaProgressCb(progress);
  }
  if (simState.otaCloseRequested) {
    simState.otaCloseRequested = false;
    ota_gui_close();
    screenOpen = false;
  }
}

#endif
