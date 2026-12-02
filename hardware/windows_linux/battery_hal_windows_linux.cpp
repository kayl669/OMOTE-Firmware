#include "simulator_state.h"

void init_battery_HAL(void) {};

void get_battery_status_HAL(int *battery_voltage, int *battery_percentage, bool *battery_ischarging) {
  // the values come from the "OMOTE hardware" window of the simulator
  *battery_percentage = simState.batteryPercent;
  *battery_voltage = 3300 + simState.batteryPercent * 9;
  *battery_ischarging = simState.charging;
}
