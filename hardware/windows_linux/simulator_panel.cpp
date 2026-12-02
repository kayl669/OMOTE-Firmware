#include "simulator_state.h"

#include <string.h>

SimulatorState simState = {50, false, 0, -60, "OMOTE-Wifi", true, false, false, -2, 255, false, false, false, false, false, false, false};

#ifdef _WIN32

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

// ---- a small window with native controls, running in its own thread --------------------------------------------

enum {
  ID_BATTERY = 101, ID_BATTERY_TEXT, ID_CHARGING,
  ID_WIFI_MODE, ID_WIFI_SSID, ID_WIFI_RSSI, ID_WIFI_RSSI_TEXT,
  ID_BLE,
  ID_OTA_AUTO, ID_OTA_FAIL, ID_OTA_PROGRESS, ID_OTA_TEXT,
  ID_KEYLIGHT, ID_KEYLIGHT_TEXT, ID_SLEEP_STATE, ID_SLEEP_NOW, ID_WAKE, ID_SLEEP_AUTO,
  ID_TELNET_STATE, ID_CONSOLE
};

static HWND hBatteryText = NULL;
static HWND hRssiText = NULL;
static HWND hOtaText = NULL;
static HWND hKeylightText = NULL;
static HWND hSleepState = NULL;
static HWND hTelnetState = NULL;
static int otaAutoPosition = -1;   // the automatic update is running when >= 0
static int startX = CW_USEDEFAULT;
static int startY = CW_USEDEFAULT;

static HWND addLabel(HWND parent, const wchar_t* text, int x, int y, int w, int h, int id = 0) {
  HWND label = CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, parent, (HMENU)(INT_PTR)id, NULL, NULL);
  return label;
}

static HWND addTrackbar(HWND parent, int id, int x, int y, int w, int minimum, int maximum, int position) {
  HWND bar = CreateWindowExW(0, TRACKBAR_CLASSW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | TBS_AUTOTICKS,
                             x, y, w, 30, parent, (HMENU)(INT_PTR)id, NULL, NULL);
  SendMessageW(bar, TBM_SETRANGE, TRUE, MAKELONG(minimum, maximum));
  SendMessageW(bar, TBM_SETPOS, TRUE, position);
  SendMessageW(bar, TBM_SETTICFREQ, (maximum - minimum) / 10, 0);
  return bar;
}

static void showBattery() {
  wchar_t text[64];
  int voltage = 3300 + simState.batteryPercent * 9;
  swprintf(text, 64, L"%d %%   (%d mV)", simState.batteryPercent, voltage);
  SetWindowTextW(hBatteryText, text);
}

static void showRssi() {
  wchar_t text[64];
  swprintf(text, 64, L"%d dBm", simState.wifiRssi);
  SetWindowTextW(hRssiText, text);
}

static void showOta(int position) {
  wchar_t text[64];
  swprintf(text, 64, L"%d %%", position);
  SetWindowTextW(hOtaText, text);
}

static void showKeylight(int level) {
  wchar_t text[64];
  swprintf(text, 64, L"%d %%", level * 100 / 255);
  SetWindowTextW(hKeylightText, text);
}

static LRESULT CALLBACK panelProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    case WM_CREATE: {
      HFONT font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
      const int margin = 12;
      const int width = 296;
      int y = 10;

      addLabel(window, L"Battery", margin, y, width, 18);
      y += 20;
      addTrackbar(window, ID_BATTERY, margin, y, width - 90, 0, 100, simState.batteryPercent);
      hBatteryText = addLabel(window, L"", margin + width - 85, y + 6, 100, 18, ID_BATTERY_TEXT);
      y += 34;
      CreateWindowExW(0, L"BUTTON", L"Charging (USB plugged in)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                      margin, y, width, 22, window, (HMENU)(INT_PTR)ID_CHARGING, NULL, NULL);
      y += 32;

      addLabel(window, L"Keyboard backlight (set by the remote)", margin, y, width, 18);
      y += 20;
      HWND keylight = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD | WS_VISIBLE,
                                      margin, y + 2, width - 90, 14, window, (HMENU)(INT_PTR)ID_KEYLIGHT, NULL, NULL);
      SendMessageW(keylight, PBM_SETRANGE, 0, MAKELPARAM(0, 255));
      hKeylightText = addLabel(window, L"", margin + width - 85, y, 100, 18, ID_KEYLIGHT_TEXT);
      y += 30;

      addLabel(window, L"Wi-Fi", margin, y, width, 18);
      y += 20;
      HWND mode = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST,
                                  margin, y, width, 120, window, (HMENU)(INT_PTR)ID_WIFI_MODE, NULL, NULL);
      SendMessageW(mode, CB_ADDSTRING, 0, (LPARAM)L"Automatic (MQTT connection)");
      SendMessageW(mode, CB_ADDSTRING, 0, (LPARAM)L"Connected");
      SendMessageW(mode, CB_ADDSTRING, 0, (LPARAM)L"Disconnected");
      SendMessageW(mode, CB_SETCURSEL, simState.wifiMode, 0);
      y += 30;
      addLabel(window, L"Network", margin, y + 3, 60, 18);
      wchar_t ssid[64];
      MultiByteToWideChar(CP_UTF8, 0, simState.wifiSsid, -1, ssid, 64);
      CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", ssid, WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
                      margin + 64, y, width - 64, 22, window, (HMENU)(INT_PTR)ID_WIFI_SSID, NULL, NULL);
      y += 30;
      addLabel(window, L"Signal", margin, y + 6, 50, 18);
      addTrackbar(window, ID_WIFI_RSSI, margin + 50, y, width - 140, -100, -30, simState.wifiRssi);
      hRssiText = addLabel(window, L"", margin + width - 85, y + 6, 100, 18, ID_WIFI_RSSI_TEXT);
      y += 40;

      addLabel(window, L"Bluetooth", margin, y, width, 18);
      y += 20;
      HWND ble = CreateWindowExW(0, L"BUTTON", L"Device connected and ready", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                                 margin, y, width, 22, window, (HMENU)(INT_PTR)ID_BLE, NULL, NULL);
      SendMessageW(ble, BM_SETCHECK, simState.bleReady ? BST_CHECKED : BST_UNCHECKED, 0);
      y += 38;

      addLabel(window, L"Firmware update (OTA)", margin, y, width, 18);
      y += 22;
      CreateWindowExW(0, L"BUTTON", L"Full simulation", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                      margin, y, 190, 26, window, (HMENU)(INT_PTR)ID_OTA_AUTO, NULL, NULL);
      CreateWindowExW(0, L"BUTTON", L"Failure", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                      margin + 196, y, 100, 26, window, (HMENU)(INT_PTR)ID_OTA_FAIL, NULL, NULL);
      y += 34;
      addLabel(window, L"Progress", margin, y + 6, 70, 18);
      addTrackbar(window, ID_OTA_PROGRESS, margin + 70, y, width - 150, 0, 100, 0);
      hOtaText = addLabel(window, L"", margin + width - 75, y + 6, 80, 18, ID_OTA_TEXT);
      y += 40;

      addLabel(window, L"Sleep", margin, y, 60, 18);
      hSleepState = addLabel(window, L"", margin + 60, y, width - 60, 18, ID_SLEEP_STATE);
      y += 22;
      CreateWindowExW(0, L"BUTTON", L"Go to sleep", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                      margin, y, 140, 26, window, (HMENU)(INT_PTR)ID_SLEEP_NOW, NULL, NULL);
      CreateWindowExW(0, L"BUTTON", L"Wake up (pick up)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                      margin + 146, y, 150, 26, window, (HMENU)(INT_PTR)ID_WAKE, NULL, NULL);
      y += 34;
      CreateWindowExW(0, L"BUTTON", L"Automatic sleep (timeout of the settings)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX,
                      margin, y, width, 22, window, (HMENU)(INT_PTR)ID_SLEEP_AUTO, NULL, NULL);
      y += 36;

      addLabel(window, L"Console", margin, y + 5, 60, 18);
      hTelnetState = addLabel(window, L"", margin + 60, y + 5, 100, 18, ID_TELNET_STATE);
      CreateWindowExW(0, L"BUTTON", L"Open the console", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                      margin + 160, y, 136, 26, window, (HMENU)(INT_PTR)ID_CONSOLE, NULL, NULL);

      // the font of the windows dialogs for every control
      EnumChildWindows(window, [](HWND child, LPARAM f) -> BOOL { SendMessageW(child, WM_SETFONT, (WPARAM)f, TRUE); return TRUE; }, (LPARAM)font);
      showBattery();
      showRssi();
      showOta(0);
      showKeylight(simState.keyboardLevel);
      SetTimer(window, 2, 300, NULL);
      return 0;
    }
    case WM_HSCROLL: {
      HWND source = (HWND)lParam;
      if (source == GetDlgItem(window, ID_BATTERY)) {
        simState.batteryPercent = (int)SendMessageW(source, TBM_GETPOS, 0, 0);
        showBattery();
      } else if (source == GetDlgItem(window, ID_WIFI_RSSI)) {
        simState.wifiRssi = (int)SendMessageW(source, TBM_GETPOS, 0, 0);
        showRssi();
      } else if (source == GetDlgItem(window, ID_OTA_PROGRESS)) {
        int position = (int)SendMessageW(source, TBM_GETPOS, 0, 0);
        simState.otaProgressRequested = position;
        showOta(position);
        KillTimer(window, 3);
        if (position >= 100) SetTimer(window, 3, 2000, NULL);
      }
      return 0;
    }
    case WM_COMMAND: {
      int id = LOWORD(wParam);
      int code = HIWORD(wParam);
      if (id == ID_CHARGING && code == BN_CLICKED) {
        simState.charging = SendMessageW((HWND)lParam, BM_GETCHECK, 0, 0) == BST_CHECKED;
      } else if (id == ID_BLE && code == BN_CLICKED) {
        simState.bleReady = SendMessageW((HWND)lParam, BM_GETCHECK, 0, 0) == BST_CHECKED;
      } else if (id == ID_CONSOLE && code == BN_CLICKED) {
        simulator_console_open();
      } else if (id == ID_SLEEP_NOW && code == BN_CLICKED) {
        simState.sleepRequested = true;
      } else if (id == ID_WAKE && code == BN_CLICKED) {
        simState.pickUpRequested = true;
        simState.wakeRequested = true;
      } else if (id == ID_SLEEP_AUTO && code == BN_CLICKED) {
        simState.autoSleep = SendMessageW((HWND)lParam, BM_GETCHECK, 0, 0) == BST_CHECKED;
      } else if (id == ID_OTA_AUTO && code == BN_CLICKED) {
        // start, then 2 % every quarter of a second until the end
        KillTimer(window, 3);
        otaAutoPosition = 0;
        simState.otaStartRequested = true;
        simState.otaProgressRequested = 0;
        SendMessageW(GetDlgItem(window, ID_OTA_PROGRESS), TBM_SETPOS, TRUE, 0);
        showOta(0);
        SetTimer(window, 1, 250, NULL);
      } else if (id == ID_OTA_FAIL && code == BN_CLICKED) {
        KillTimer(window, 1);
        otaAutoPosition = -1;
        simState.otaProgressRequested = -1;
        SetTimer(window, 3, 3000, NULL);   // the simulator has no reboot: the screen closes by itself
      } else if (id == ID_WIFI_MODE && code == CBN_SELCHANGE) {
        simState.wifiMode = (int)SendMessageW((HWND)lParam, CB_GETCURSEL, 0, 0);
      } else if (id == ID_WIFI_SSID && code == EN_CHANGE) {
        wchar_t ssid[64];
        GetWindowTextW((HWND)lParam, ssid, 64);
        char utf8[sizeof(simState.wifiSsid)];
        WideCharToMultiByte(CP_UTF8, 0, ssid, -1, utf8, sizeof(utf8), NULL, NULL);
        utf8[sizeof(utf8) - 1] = 0;
        strncpy(simState.wifiSsid, utf8, sizeof(simState.wifiSsid));
      }
      return 0;
    }
    case WM_TIMER:
      if (wParam == 2) {
        // what the remote does by itself: sleep, backlight of the keyboard
        SetWindowTextW(hSleepState, simState.sleeping ? L"asleep" : L"awake");
        SetWindowTextW(hTelnetState, simState.telnetConnected ? L"open" : L"closed");
        SendMessageW(GetDlgItem(window, ID_KEYLIGHT), PBM_SETPOS, simState.keyboardLevel, 0);
        showKeylight(simState.keyboardLevel);
        return 0;
      }
      if (wParam == 3) {
        // end of an update (or failure): the screen closes, there is no reboot in the simulator
        KillTimer(window, 3);
        simState.otaCloseRequested = true;
        SendMessageW(GetDlgItem(window, ID_OTA_PROGRESS), TBM_SETPOS, TRUE, 0);
        showOta(0);
        return 0;
      }
      if (otaAutoPosition >= 0) {
        otaAutoPosition = otaAutoPosition + 2 > 100 ? 100 : otaAutoPosition + 2;
        simState.otaProgressRequested = otaAutoPosition;
        SendMessageW(GetDlgItem(window, ID_OTA_PROGRESS), TBM_SETPOS, TRUE, otaAutoPosition);
        showOta(otaAutoPosition);
        if (otaAutoPosition >= 100) {
          KillTimer(window, 1);
          otaAutoPosition = -1;
          SetTimer(window, 3, 2000, NULL);
        }
      }
      return 0;
    case WM_CLOSE:
      // closing the window of the hardware closes the whole simulator, like the window of the remote does
      fflush(stdout);
      // not exit(): its cleanup of the streams can block, because the thread reading the console holds stdin
      _Exit(0);
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(window, message, wParam, lParam);
}

static DWORD WINAPI panelThread(LPVOID) {
  INITCOMMONCONTROLSEX controls = {sizeof(INITCOMMONCONTROLSEX), ICC_BAR_CLASSES | ICC_PROGRESS_CLASS};
  InitCommonControlsEx(&controls);

  WNDCLASSW windowClass = {};
  windowClass.lpfnWndProc = panelProc;
  windowClass.hInstance = GetModuleHandleW(NULL);
  windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
  windowClass.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
  windowClass.lpszClassName = L"OmoteSimulatorPanel";
  RegisterClassW(&windowClass);

  // the size of the client area is 320 x 610
  RECT frame = {0, 0, 320, 610};
  AdjustWindowRect(&frame, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE);
  HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"OMOTE hardware",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                startX, startY, frame.right - frame.left, frame.bottom - frame.top,
                                NULL, NULL, windowClass.hInstance, NULL);
  if (window == NULL) return 1;

  MSG message;
  while (GetMessageW(&message, NULL, 0, 0) > 0) {
    if (!IsDialogMessageW(window, &message)) {
      TranslateMessage(&message);
      DispatchMessageW(&message);
    }
  }
  return 0;
}

void simulator_panel_start(int x, int y) {
  startX = x;
  startY = y;
  CreateThread(NULL, 0, panelThread, NULL, 0, NULL);
}

#else

void simulator_panel_start(int x, int y) {}

#endif
