#include "simulator_state.h"

#include <string.h>
#include <string>
#include <vector>
#include <deque>

#ifdef _WIN32

#include <windows.h>

// The console of the remote (the commands of the serial port and of telnet) in a terminal window which looks like PuTTY:
// one black area, light grey text in Courier New, the commands are typed right after the prompt, block cursor.
// Mouse wheel and Page Up / Page Down scroll the history, right click or Ctrl+V pastes.

static const char* PROMPT = "OMOTE> ";
static const COLORREF FOREGROUND = RGB(187, 187, 187);   // the colors of PuTTY
static const COLORREF BACKGROUND = RGB(0, 0, 0);
static const size_t MAX_LINES = 5000;
static const int START_COLUMNS = 80;
static const int START_ROWS = 24;

static CRITICAL_SECTION lock;
static bool lockReady = false;
static std::string pendingOutput;           // text to show, waiting for the window thread
static std::deque<std::string> typedLines;  // lines to execute, waiting for the main thread

// everything below is used by the window thread only
static HWND consoleWindow = NULL;
static HFONT terminalFont = NULL;
static int charWidth = 8;
static int charHeight = 16;
static std::vector<std::wstring> lines(1);  // the output. The last line is the one which is being written
static std::wstring typed;                  // what is typed after the prompt, not yet sent
static int scrollBack = 0;                  // number of rows the view is scrolled up

static void ensureLock() {
  if (!lockReady) {
    InitializeCriticalSection(&lock);
    lockReady = true;
  }
}

static void appendOutput(const std::string& text) {
  ensureLock();
  EnterCriticalSection(&lock);
  pendingOutput += text;
  LeaveCriticalSection(&lock);
}

static std::wstring toWide(const std::string& text) {
  if (text.empty()) return L"";
  int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), NULL, 0);
  std::wstring wide(length, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &wide[0], length);
  return wide;
}

static std::string toUtf8(const std::wstring& text) {
  if (text.empty()) return "";
  int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), NULL, 0, NULL, NULL);
  std::string utf8(length, '\0');
  WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &utf8[0], length, NULL, NULL);
  return utf8;
}

// puts what is waiting into the lines (window thread only)
static void flushOutput() {
  std::string text;
  EnterCriticalSection(&lock);
  text.swap(pendingOutput);
  LeaveCriticalSection(&lock);
  if (text.empty() || consoleWindow == NULL) return;

  for (wchar_t c : toWide(text)) {
    if (c == L'\n') {
      lines.push_back(L"");
    } else if (c == L'\r') {
      // the line feed is enough
    } else if (c == L'\t') {
      do { lines.back() += L' '; } while (lines.back().size() % 8 != 0);
    } else {
      lines.back() += c;
    }
  }
  if (lines.size() > MAX_LINES) lines.erase(lines.begin(), lines.begin() + (lines.size() - MAX_LINES));
  scrollBack = 0;
  InvalidateRect(consoleWindow, NULL, FALSE);
}

// the rows of a line, cut at the width of the window. A line which fills the last row exactly gets one more empty row for the cursor
static void wrapLine(const std::wstring& line, int columns, bool forCursor, std::vector<std::wstring>& rows) {
  size_t position = 0;
  do {
    rows.push_back(line.substr(position, columns));
    position += columns;
  } while (position < line.size());
  if (forCursor && !line.empty() && line.size() % columns == 0) rows.push_back(L"");
}

static void paint(HWND window) {
  PAINTSTRUCT paintStruct;
  HDC screen = BeginPaint(window, &paintStruct);
  RECT client;
  GetClientRect(window, &client);

  // drawn in a bitmap first, no flicker
  HDC dc = CreateCompatibleDC(screen);
  HBITMAP bitmap = CreateCompatibleBitmap(screen, client.right, client.bottom);
  HGDIOBJ oldBitmap = SelectObject(dc, bitmap);
  HBRUSH background = CreateSolidBrush(BACKGROUND);
  FillRect(dc, &client, background);
  DeleteObject(background);
  HGDIOBJ oldFont = SelectObject(dc, terminalFont);
  SetBkMode(dc, TRANSPARENT);

  int columns = client.right / charWidth;
  int visibleRows = client.bottom / charHeight;
  if (columns < 1) columns = 1;
  if (visibleRows < 1) visibleRows = 1;

  // the rows, from the bottom of the window upwards (rowsFromBottom[0] is the last row)
  std::vector<std::wstring> rowsFromBottom;
  int wanted = visibleRows + scrollBack;
  {
    std::vector<std::wstring> rows;
    wrapLine(lines.back() + typed, columns, true, rows);
    for (size_t i = rows.size(); i > 0; i--) rowsFromBottom.push_back(rows[i - 1]);
  }
  for (size_t index = lines.size() - 1; index > 0 && (int)rowsFromBottom.size() < wanted; index--) {
    std::vector<std::wstring> rows;
    wrapLine(lines[index - 1], columns, false, rows);
    for (size_t i = rows.size(); i > 0; i--) rowsFromBottom.push_back(rows[i - 1]);
  }
  int maxScroll = (int)rowsFromBottom.size() - visibleRows;
  if (maxScroll < 0) maxScroll = 0;
  if (scrollBack > maxScroll) scrollBack = maxScroll;

  SetTextColor(dc, FOREGROUND);
  for (int row = 0; row < visibleRows; row++) {
    int index = scrollBack + row;                 // from the bottom
    if (index >= (int)rowsFromBottom.size()) break;
    const std::wstring& text = rowsFromBottom[index];
    TextOutW(dc, 0, (visibleRows - 1 - row) * charHeight, text.c_str(), (int)text.size());
  }

  // block cursor, at the end of what is typed
  if (scrollBack == 0 && !rowsFromBottom.empty()) {
    std::wstring last = lines.back() + typed;
    int cursorColumn = (int)(last.size() % columns);
    RECT cursor = {cursorColumn * charWidth, (visibleRows - 1) * charHeight, (cursorColumn + 1) * charWidth, visibleRows * charHeight};
    HBRUSH foreground = CreateSolidBrush(FOREGROUND);
    FillRect(dc, &cursor, foreground);
    DeleteObject(foreground);
  }

  BitBlt(screen, 0, 0, client.right, client.bottom, dc, 0, 0, SRCCOPY);
  SelectObject(dc, oldFont);
  SelectObject(dc, oldBitmap);
  DeleteObject(bitmap);
  DeleteDC(dc);
  EndPaint(window, &paintStruct);
}

// the typed line is sent to the main thread, which executes it. The command stays on screen, like in a terminal
static void enterLine() {
  lines.back() += typed;
  lines.push_back(L"");
  std::string line = toUtf8(typed);
  typed.clear();
  scrollBack = 0;
  if (line.empty()) {
    appendOutput(PROMPT);
    return;
  }
  EnterCriticalSection(&lock);
  typedLines.push_back(line);
  LeaveCriticalSection(&lock);
}

static void addCharacter(wchar_t c) {
  if (c == L'\r' || c == L'\n') {
    enterLine();
  } else if (c == L'\b') {
    if (!typed.empty()) typed.pop_back();
  } else if (c >= 32 && typed.size() < 500) {
    typed += c;
  }
}

static void paste() {
  if (!OpenClipboard(consoleWindow)) return;
  HANDLE data = GetClipboardData(CF_UNICODETEXT);
  if (data != NULL) {
    const wchar_t* text = (const wchar_t*)GlobalLock(data);
    if (text != NULL) {
      std::wstring copy(text);
      GlobalUnlock(data);
      for (size_t i = 0; i < copy.size(); i++) {
        if (copy[i] == L'\r' && i + 1 < copy.size() && copy[i + 1] == L'\n') continue;   // CRLF is one Enter
        addCharacter(copy[i]);
      }
    }
  }
  CloseClipboard();
  scrollBack = 0;
  InvalidateRect(consoleWindow, NULL, FALSE);
}

static void scrollRows(int rows) {
  scrollBack += rows;
  if (scrollBack < 0) scrollBack = 0;
  InvalidateRect(consoleWindow, NULL, FALSE);   // paint() limits it to the size of the history
}

static LRESULT CALLBACK consoleProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
  switch (message) {
    case WM_CREATE:
      SetTimer(window, 1, 50, NULL);
      return 0;
    case WM_PAINT:
      paint(window);
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_SIZE:
      InvalidateRect(window, NULL, FALSE);
      return 0;
    case WM_CHAR:
      if (wParam == 22) {   // Ctrl+V
        paste();
        return 0;
      }
      addCharacter((wchar_t)wParam);
      scrollBack = 0;
      InvalidateRect(window, NULL, FALSE);
      return 0;
    case WM_KEYDOWN:
      if (wParam == VK_PRIOR) scrollRows(START_ROWS - 1);
      else if (wParam == VK_NEXT) scrollRows(-(START_ROWS - 1));
      return 0;
    case WM_MOUSEWHEEL:
      scrollRows((GET_WHEEL_DELTA_WPARAM(wParam) / WHEEL_DELTA) * 3);
      return 0;
    case WM_RBUTTONUP:
      paste();
      return 0;
    case WM_TIMER:
      flushOutput();
      return 0;
    case WM_DESTROY:
      KillTimer(window, 1);
      simState.telnetConnected = false;
      consoleWindow = NULL;
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(window, message, wParam, lParam);
}

static DWORD WINAPI consoleThread(LPVOID) {
  terminalFont = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Courier New");
  HDC screen = GetDC(NULL);
  HGDIOBJ oldFont = SelectObject(screen, terminalFont);
  TEXTMETRICW metrics;
  GetTextMetricsW(screen, &metrics);
  charWidth = metrics.tmAveCharWidth;
  charHeight = metrics.tmHeight;
  SelectObject(screen, oldFont);
  ReleaseDC(NULL, screen);

  WNDCLASSW windowClass = {};
  windowClass.lpfnWndProc = consoleProc;
  windowClass.hInstance = GetModuleHandleW(NULL);
  windowClass.hCursor = LoadCursor(NULL, IDC_IBEAM);
  windowClass.lpszClassName = L"OmoteSimulatorConsole";
  RegisterClassW(&windowClass);

  // 80 columns x 24 rows, like a new PuTTY window
  RECT frame = {0, 0, START_COLUMNS * charWidth, START_ROWS * charHeight};
  AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, FALSE);
  HWND window = CreateWindowExW(0, windowClass.lpszClassName, L"OMOTE console", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
                                CW_USEDEFAULT, CW_USEDEFAULT, frame.right - frame.left, frame.bottom - frame.top,
                                NULL, NULL, windowClass.hInstance, NULL);
  if (window == NULL) return 1;
  consoleWindow = window;
  simState.telnetConnected = true;

  MSG message;
  while (GetMessageW(&message, NULL, 0, 0) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  DeleteObject(terminalFont);
  terminalFont = NULL;
  return 0;
}

void simulator_console_open(void) {
  ensureLock();
  if (consoleWindow != NULL) {
    ShowWindow(consoleWindow, SW_RESTORE);
    return;
  }
  // a new window starts with an empty screen
  lines.assign(1, L"");
  typed.clear();
  scrollBack = 0;
  appendOutput(std::string("OMOTE console (simulator)\nType 'help' to list commands, 'exit' to close the window.\n") + PROMPT);
  CreateThread(NULL, 0, consoleThread, NULL, 0, NULL);
}

void simulator_console_close(void) {
  if (consoleWindow != NULL) PostMessageW(consoleWindow, WM_CLOSE, 0, 0);
}

void simulator_console_write(const char* text) {
  if (!simState.telnetConnected) return;
  appendOutput(text);
}

bool simulator_console_readLine(char* buf, size_t maxLen) {
  if (!lockReady) return false;
  std::string line;
  EnterCriticalSection(&lock);
  if (!typedLines.empty()) {
    line = typedLines.front();
    typedLines.pop_front();
  } else {
    LeaveCriticalSection(&lock);
    return false;
  }
  LeaveCriticalSection(&lock);
  strncpy(buf, line.c_str(), maxLen - 1);
  buf[maxLen - 1] = '\0';
  return true;
}

#else

void simulator_console_open(void) {}
void simulator_console_close(void) {}
void simulator_console_write(const char* text) {}
bool simulator_console_readLine(char* buf, size_t maxLen) { return false; }

#endif
