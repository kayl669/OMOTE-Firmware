#pragma once

#include <list>
#include <string>
#include "applicationInternal/hardware/IRremoteProtocols.h"
#include "applicationInternal/hardware/arduinoLayer.h"
#include "applicationInternal/backlightSignal.h"

// --- hardware general -------------------------------------------------------
void init_hardware_general(void);

// --- preferences ------------------------------------------------------------
void init_preferences(void);
void save_preferences(void);
// BLE address of the Freebox, learned when pairing it. Empty if not paired. Saved immediately
// small integer settings of the user interface, saved immediately
int get_uiSetting(const char* key, int defaultValue);
void set_uiSetting(const char* key, int value);
std::string get_freeboxBLEAddress();
void set_freeboxBLEAddress(std::string anAddress);
std::string get_activeScene();
void set_activeScene(std::string anActiveScene);
std::string get_activeGUIname();
void set_activeGUIname(std::string anActiveGUIname);
int get_activeGUIlist();
void set_activeGUIlist(int anActiveGUIlist);
int get_lastActiveGUIlistIndex();
void set_lastActiveGUIlistIndex(int aGUIlistIndex);
BacklightSignalSettings get_backlightSignalSettings();
void set_backlightSignalSettings(BacklightSignalSettings aSettings);

// --- user led ---------------------------------------------------------------
void init_userled(void);
void update_userled();

// --- battery ----------------------------------------------------------------
void init_battery(void);
void get_battery_status(int *battery_voltage, int *battery_percentage, bool *battery_ischarging);

// --- sleep / IMU ------------------------------------------------------------
void init_sleep();
void init_IMU();
void check_activity();
void setLastActivityTimestamp();
// true if the device was woken up from sleep because it was moved, e.g. picked up
bool get_wokenUpByMotion();
uint32_t get_sleepTimeout();
void set_sleepTimeout(uint32_t aSleepTimeout);
bool get_wakeupByIMUEnabled();
void set_wakeupByIMUEnabled(bool aWakeupByIMUEnabled);
uint8_t get_motionThreshold();
void set_motionThreshold(uint8_t aMotionThreshold);

// --- keypad -----------------------------------------------------------------
void init_keys(void);
const char NO_KEY = '\0';
// -- has to be exactly the same structure as in the hardware implementations, because only a pointer is passed
const uint8_t keypadROWS = 5; //five rows
const uint8_t keypadCOLS = 5; //five columns
enum keypad_rawKeyStates {IDLE_RAW, PRESSED_RAW,       RELEASED_RAW};
struct rawKey {
  unsigned long timestampReceived;
  char keyChar;
  keypad_rawKeyStates rawKeyState;
};
// --
extern rawKey rawKeys[][keypadCOLS];
void getKeys(rawKey (*rawKeys)[keypadCOLS], unsigned long currentMillis);
#if(OMOTE_HARDWARE_REV >= 5)
void update_keyboardBrightness(void);
// blinks the keyboard backlight. Non blocking, update_keyboardBrightness() has to be called in the main loop
void blink_keyboardBacklight(uint32_t durationMs, uint16_t phaseMs, uint8_t brightness);
// slow blinking of the keyboard backlight, until disabled again. Has priority over blink_keyboardBacklight()
void set_keyboardBacklightLongBlink(bool enabled, uint16_t phaseMs, uint8_t brightness);
uint8_t get_keyboardBrightness();
void set_keyboardBrightness(uint8_t aKeyboardBrightness);
#endif

// --- SD card ----------------------------------------------------------------
#if(OMOTE_HARDWARE_REV >= 5)
void init_SD_card(void);
#endif

// --- IR sender --------------------------------------------------------------
void init_infraredSender(void);
void sendIRcode(int protocol, std::list<std::string> commandPayloads, std::string additionalPayload);

// --- IR receiver ------------------------------------------------------------
void start_infraredReceiver(void);
void shutdown_infraredReceiver(void);
void infraredReceiver_loop(void);
bool get_irReceiverEnabled();
void set_irReceiverEnabled(bool aIrReceiverEnabled);

// --- BLE keyboard -----------------------------------------------------------
#if (ENABLE_KEYBOARD_BLE == 1)
void init_keyboardBLE();
// used by "device_keyboard_ble.cpp", "sleep.cpp"
typedef uint8_t MediaKeyReport[2];
const uint8_t BLE_KEY_UP_ARROW = 0xDA;
const uint8_t BLE_KEY_DOWN_ARROW = 0xD9;
const uint8_t BLE_KEY_RIGHT_ARROW = 0xD7;
const uint8_t BLE_KEY_LEFT_ARROW = 0xD8;
const uint8_t BLE_KEY_RETURN = 0xB0;
const MediaKeyReport BLE_KEY_MEDIA_WWW_BACK = {0, 32};
const MediaKeyReport BLE_KEY_MEDIA_WWW_HOME = {128, 0};
const MediaKeyReport BLE_KEY_MEDIA_PREVIOUS_TRACK = {2, 0};
const MediaKeyReport BLE_KEY_MEDIA_REWIND = {0, 128};
const MediaKeyReport BLE_KEY_MEDIA_PLAY_PAUSE = {8, 0};
const MediaKeyReport BLE_KEY_MEDIA_FASTFORWARD = {0, 2};
const MediaKeyReport BLE_KEY_MEDIA_NEXT_TRACK = {1, 0};
const MediaKeyReport BLE_KEY_MEDIA_MUTE = {16, 0};
const MediaKeyReport BLE_KEY_MEDIA_VOLUME_UP = {32, 0};
const MediaKeyReport BLE_KEY_MEDIA_VOLUME_DOWN = {64, 0};
const MediaKeyReport BLE_KEY_MEDIA_STOP = {4, 0};
const MediaKeyReport BLE_KEY_MEDIA_WWW_SEARCH = {0, 8};
const MediaKeyReport BLE_KEY_MEDIA_CHANNEL_UP = {0, 1};
const MediaKeyReport BLE_KEY_MEDIA_CHANNEL_DOWN = {0, 4};
const MediaKeyReport BLE_KEY_MEDIA_GUIDE = {0, 16};
const MediaKeyReport BLE_KEY_MEDIA_POWER = {0, 64};
void keyboardBLE_startAdvertisingForAll();
void keyboardBLE_startAdvertisingWithWhitelist(std::string peersAllowed);
void keyboardBLE_startAdvertisingDirected(std::string peerAddress, bool isRandomAddress);
void keyboardBLE_stopAdvertising();
std::string keyboardBLE_printDevices();
std::string keyboardBLE_printConnectedClients();
void keyboardBLE_disconnectAllClients();
std::string keyboardBLE_printBonds();
std::string keyboardBLE_getBonds();
// also forgets the address of the Freebox
void keyboardBLE_deleteBonds();
void keyboardBLE_deleteBond(int index);
// true if a key can be sent to the address now. If not, the connection is prepared without waiting for it
bool keyboardBLE_forceConnectionToAddress(std::string peerAddress);
// true if a key can be sent to the address now
bool keyboardBLE_isReady(std::string peerAddress);
// ends the pairing of a new device, bonded devices can still connect
void keyboardBLE_stopPairing();
// address of a bonded device, other than the excluded one, which keys can be sent to now. Empty if there is none
std::string keyboardBLE_findReadyPeer(std::string excludedAddress);
bool keyboardBLE_isAdvertising();
bool keyboardBLE_isConnected();
void keyboardBLE_shutdown();
void keyboardBLE_write(uint8_t c);
void keyboardBLE_longpress(uint8_t c);
void keyboardBLE_home();
void keyboardBLE_sendString(const std::string &s);
void consumerControlBLE_write(const MediaKeyReport value);
void consumerControlBLE_longpress(const MediaKeyReport value);
#endif

// --- tft --------------------------------------------------------------------
void update_backlightBrightness(void);
uint8_t get_backlightBrightness();
void set_backlightBrightness(uint8_t aBacklightBrightness);

// --- lvgl -------------------------------------------------------------------
void init_lvgl_hardware();

// --- WiFi / MQTT ------------------------------------------------------------
#if (ENABLE_WIFI_AND_MQTT == 1)
void init_mqtt(void);
// used by "commandHandler.cpp", "sleep.cpp"
bool getIsWifiConnected();
std::string getWifiSsid();
std::string getLocalIp();
int getWifiRssi();
void mqtt_loop();
bool publishMQTTMessage(const char *topic, const char *payload);
void wifi_shutdown();
#endif

// --- telnet -----------------------------------------------------------------
#if (ENABLE_WIFI_AND_MQTT == 1)
// has to be called after init_mqtt()
void init_telnet(void);
void telnet_loop(void);
bool telnet_readLine(char* buf, size_t maxLen);
void telnet_endOfCommand(void);
void telnet_write(const char* text);
void telnet_notify(const char* text);
void telnet_close(void);
#endif

// --- OTA --------------------------------------------------------------------
#if (ENABLE_OTA == 1)
typedef void (*tOtaStartCallback)(void);
typedef void (*tOtaProgressCallback)(int pct);
void
set_ota_start_cb(tOtaStartCallback cb);
void
set_ota_progress_cb(tOtaProgressCallback cb);
void
init_ota(void);
void
ota_loop(void);
#endif

// --- memory usage -----------------------------------------------------------
void get_heapUsage(unsigned long *heapSize, unsigned long *freeHeap, unsigned long *maxAllocHeap, unsigned long *minFreeHeap);
