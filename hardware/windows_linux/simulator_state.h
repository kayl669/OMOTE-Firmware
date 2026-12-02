#pragma once

#include <stddef.h>

// What the simulator pretends the hardware is doing. The values are changed from the "OMOTE hardware" window
// (simulator_panel.cpp) and read by the simulated hardware layer, so every screen of the remote can be reached.
struct SimulatorState {
  volatile int batteryPercent;   // 0 to 100
  volatile bool charging;        // plugged to USB and charging
  volatile int wifiMode;         // 0 = like the MQTT connection, 1 = connected, 2 = disconnected
  volatile int wifiRssi;         // dBm, about -100 (weak) to -30 (strong)
  char wifiSsid[64];
  volatile bool bleReady;        // a Bluetooth device is connected and ready
  // firmware update: requests of the window, taken by the simulated OTA hardware layer in the main loop
  volatile bool otaStartRequested;
  volatile bool otaCloseRequested;
  volatile int otaProgressRequested;   // -2 = nothing, -1 = error, 0 to 100 = progress
  // backlight of the keyboard, 0 to 255: what the remote lights now (blinks included)
  volatile int keyboardLevel;
  // sleep: the remote is asleep (dark screen) until a wake request or a key
  volatile bool sleeping;
  volatile bool sleepRequested;
  volatile bool wakeRequested;    // a key, a touch or the window wakes the remote
  volatile bool pickUpRequested;  // the wake up is a pick up (button of the window): shows the low battery warning
  volatile bool pickUpWarning;    // taken by the main loop, which calls warnIfBatteryLowOnPickUp()
  volatile bool autoSleep;       // go to sleep after the sleep timeout of the settings, like the real remote
  volatile bool telnetConnected; // the console window of the simulator is open
};

extern SimulatorState simState;


// the console of the remote in its own window (commands of the serial port and of telnet)
void simulator_console_open(void);
void simulator_console_close(void);
void simulator_console_write(const char* text);
bool simulator_console_readLine(char* buf, size_t maxLen);   // true when a command was typed

// opens the window with the controls, at the given position on the screen. Does nothing outside of Windows
void simulator_panel_start(int x, int y);
