#include <stdio.h>
#include <stdint.h>
#include <SDL2/SDL.h>
#include <lvgl.h>

#include "simulator_state.h"

static Uint64 lastActivity = 0;

int DEFAULT_MOTION_THRESHOLD = 80; // motion above threshold keeps device awake
int DEFAULT_SLEEP_TIMEOUT = 20000; // default time until device enters sleep mode in milliseconds. Can be overridden.

// is "lift to wake" enabled
bool wakeupByIMUEnabled = true;
// timeout before going to sleep
uint32_t sleepTimeout;
// threshold for motion detection
uint8_t motionThreshold;

void init_sleep_HAL() {
  // will be called after boot or wakeup. Releases GPIO hold and sets wakeup_reason
  if (sleepTimeout == 0){
    sleepTimeout = DEFAULT_SLEEP_TIMEOUT;
  }
  if (motionThreshold == 0){
    motionThreshold = DEFAULT_MOTION_THRESHOLD;
  }
  lastActivity = SDL_GetTicks64();
}
void init_IMU_HAL(void) {}

// The remote goes to sleep after the sleep timeout without activity (only if the "OMOTE hardware" window asks for it),
// or when the window asks. A wake request (or a key) wakes it. There is no reboot in the simulator.

void check_activity_HAL() {
  Uint64 now = SDL_GetTicks64();
  if (simState.wakeRequested) {
    simState.wakeRequested = false;
    // every wake up (button, key, touch) is handled the same way, like picking up the remote: the low battery warning is shown.
    // The button also does it when the remote is already awake.
    if (simState.sleeping) {
      simState.sleeping = false;
      lastActivity = now;
      lv_disp_trig_activity(NULL);
      simState.pickUpWarning = true;
    }
    if (simState.pickUpRequested) {
      simState.pickUpRequested = false;
      simState.pickUpWarning = true;
    }
  }
  if (simState.sleepRequested) {
    simState.sleepRequested = false;
    simState.sleeping = true;
  }
  if (simState.sleeping || !simState.autoSleep || sleepTimeout == 0) return;
  Uint64 idle = now - lastActivity;
  Uint64 touchIdle = lv_disp_get_inactive_time(NULL);   // the touches are not reported by setLastActivityTimestamp
  if (touchIdle < idle) idle = touchIdle;
  if (idle > sleepTimeout) simState.sleeping = true;
}
void setLastActivityTimestamp_HAL() {
  lastActivity = SDL_GetTicks64();
}
bool get_wokenUpByMotion_HAL() {
  return true;   // the wake up button of the hardware window stands for a pick up
}

uint32_t get_sleepTimeout_HAL() {
  return sleepTimeout;
}
void set_sleepTimeout_HAL(uint32_t aSleepTimeout) {
  sleepTimeout = aSleepTimeout;
  printf("sleep timeout set to %u ms\r\n", aSleepTimeout);
}
bool get_wakeupByIMUEnabled_HAL() {
  return wakeupByIMUEnabled;
}
void set_wakeupByIMUEnabled_HAL(bool aWakeupByIMUEnabled) {
  wakeupByIMUEnabled = aWakeupByIMUEnabled;
  printf("lift to wake set to %d\r\n", aWakeupByIMUEnabled);
}
uint8_t get_motionThreshold_HAL() {
  return motionThreshold;
}
void set_motionThreshold_HAL(uint8_t aMotionThreshold) {
  motionThreshold = aMotionThreshold;
  printf("motion threshold set to %u\r\n", aMotionThreshold);
}
