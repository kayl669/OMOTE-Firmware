#include "telnet_hal_windows_linux.h"

#if (ENABLE_WIFI_AND_MQTT == 1)

#include <stdint.h>
#include <string>

#include "simulator_state.h"
#include "sleep_hal_windows_linux.h"

// There is no network in the simulator: the telnet session is a console window, opened from the "OMOTE hardware"
// window. Same behaviour as a session on the device: it shows the output of the commands and the messages, and
// it keeps the remote awake while it is open.
static const char* PROMPT = "OMOTE> ";

void init_telnet_HAL(void) {}

void telnet_loop_HAL(void) {
  if (simState.telnetConnected) setLastActivityTimestamp_HAL();
}

bool telnet_readLine_HAL(char* buf, size_t maxLen) {
  return simulator_console_readLine(buf, maxLen);
}

void telnet_endOfCommand_HAL(void) {
  simulator_console_write(PROMPT);
}

void telnet_write_HAL(const char* text) {
  simulator_console_write(text);
}

void telnet_notify_HAL(const char* text) {
  if (!simState.telnetConnected) return;
  simulator_console_write("\n");
  simulator_console_write(text);
  simulator_console_write("\n");
  simulator_console_write(PROMPT);
}

void telnet_close_HAL(void) {
  simulator_console_close();
}

#endif
