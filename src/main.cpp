// OMOTE firmware for ESP32
// 2023-2025 Maximilian Kern, Klaus Musch

#include "applicationInternal/omote_log.h"
// init hardware and hardware loop
#include "applicationInternal/hardware/hardwarePresenter.h"
// register devices and their commands
//   special
#include "devices/misc/device_specialCommands.h"
#include "applicationInternal/commandHandler.h"
#include "devices/misc/device_serial/device_serial.h"
//   keyboards
#if (ENABLE_KEYBOARD_MQTT == 1)
#include "devices/keyboard/device_keyboard_mqtt/device_keyboard_mqtt.h"
#endif // ENABLE_KEYBOARD_MQTT
#if (ENABLE_KEYBOARD_BLE == 1)
#include "devices/keyboard/device_keyboard_ble/device_keyboard_ble.h"
#endif // ENABLE_KEYBOARD_BLE
//   TV
#include "devices/TV/device_samsungTV/device_samsungTV.h"
//#include "devices/TV/device_lgTV/device_lgTV.h"
//#include "devices/TV/device_sonyTV/device_sonyTV.h.h"
//   AV receiver
#include "devices/AVreceiver/device_yamahaAmp/device_yamahaAmp.h"
//#include "devices/AVreceiver/device_boseAmp/device_boseAmp.h"
//#include "devices/AVreceiver/device_denonAvr/device_denonAvr.h"
//#include "devices/AVreceiver/device_lgsoundbar/device_lgsoundbar.h"
//   media player
#include "devices/mediaPlayer/device_appleTV/device_appleTV.h"
//#include "devices/mediaPlayer/device_lgbluray/device_lgbluray.h"
//#include "devices/mediaPlayer/device_samsungbluray/device_samsungbluray.h"
//#include "devices/mediaPlayer/device_shield/device_shield.h"
//   misc
#include "devices/misc/device_smarthome/device_smarthome.h"
//#include "devices/misc/device_airconditioner/device_airconditioner.h"
// keys
#include "applicationInternal/keys.h"
#include "applicationInternal/memoryUsage.h"
// register scenes
#include "scenes/scene__default.h"
#include "scenes/scene_allOff.h"
#include "scenes/scene_TV.h"
#include "scenes/scene_fireTV.h"
#include "scenes/scene_chromecast.h"
#include "scenes/scene_appleTV.h"
#include "applicationInternal/scenes/sceneHandler.h"
// battery state shown with the keyboard backlight
#include "applicationInternal/backlightSignal.h"
#if defined(WIN32) || defined(__linux__) || defined(__APPLE__)
#include "windows_linux/simulator_state.h"
#endif

#if defined(ARDUINO)
// in case of Arduino we have a setup() and a loop()
void setup() {

#elif defined(WIN32) || defined(__linux__) || defined(__APPLE__)
// in case of Windows/Linux, we have only a main() function, no setup() and loop(), so we have to simulate them
// forward declaration of loop()
void loop(unsigned long *pIMUTaskTimer, unsigned long *pUpdateStatusTimer);
// main function as usual in C
int main(int argc, char *argv[]) {
#endif

  // --- Startup ---
  Serial.begin(115200);
  // do some general hardware setup, like powering the TFT, I2C, ...
  init_hardware_general();
  // get wakeup reason
  init_sleep();
  // Restore settings from internal flash memory
  init_preferences();
  // blinking led
  init_userled();
  // startup SD card
  #if(OMOTE_HARDWARE_REV >= 5)
  // SD card is currently not used, so save some time on startup and don't init the SD card
  // init_SD_card();
  #endif

  // setup IR sender
  init_infraredSender();
  register_device_serial();

  // register commands for the devices
  register_specialCommands();
  //   TV
  register_device_samsungTV();
  //register_device_lgTV();
  //register_device_sonyTV();
  //   AV receiver
  register_device_yamahaAmp();
  //register_device_boseAmp();
  //register_device_denonAvr();
  //register_device_lgsoundbar();
  //   media player
  register_device_appleTV();
  //register_device_lgbluray();
  //register_device_samsungbluray();
  //register_device_shield();
  //   misc
  register_device_smarthome();
  //register_device_airconditioner();

  #if (ENABLE_KEYBOARD_MQTT == 1)
  register_device_keyboard_mqtt();
  #endif
  #if (ENABLE_KEYBOARD_BLE == 1)
  register_device_keyboard_ble();
  #endif
  register_keyboardCommands();

  // register the scenes and their key_commands_*
  register_scene_defaultKeys();
  register_scene_TV();
  register_scene_fireTV();
  register_scene_chromecast();
  register_scene_appleTV();
  register_scene_allOff();

  // Power Pin and battery monitor definition
  init_battery();

  // init BLE keyboard. Has to be after init_gui (because of powered I2C) and after init_battery (because of fuel gauge init)
  #if (ENABLE_KEYBOARD_BLE == 1)
  init_keyboardBLE();
  #endif

  // setup keyboard matrix driver
  init_keys();

  // setup the Inertial Measurement Unit (IMU) for motion detection. Has to be after init_i2cBus(), otherwise I2C will not work
  init_IMU();

  // init WiFi
  #if (ENABLE_WIFI_AND_MQTT == 1)
  init_mqtt();
  // telnet server for the same commands as on the serial port
  init_telnet();
  #endif

  #if (ENABLE_OTA == 1)
  init_ota();
  #endif

  // has to be at the end of setup, because the blinking is done in loop()
  #if(OMOTE_HARDWARE_REV >= 5)
  warnIfBatteryLowOnPickUp();
  #endif

  omote_log_i("Setup finished in %lu ms.\r\n", millis());

  #if defined(WIN32) || defined(__linux__) || defined(__APPLE__)
  // In Windows/Linux there is no loop function that is automatically being called. So we have to do this on our own infinitely here in main()
  unsigned long IMUTaskTimer = 0;
  unsigned long updateStatusTimer = 0;
  while (1)
    loop(&IMUTaskTimer, &updateStatusTimer);
  #endif

}

// Loop ------------------------------------------------------------------------------------------------------------------------------------
#if defined(ARDUINO)
unsigned long IMUTaskTimer = 0;
unsigned long updateStatusTimer = 0;
unsigned long *pIMUTaskTimer = &IMUTaskTimer;
unsigned long *pUpdateStatusTimer = &updateStatusTimer;
void loop() {
#elif defined(WIN32) || defined(__linux__) || defined(__APPLE__)
void loop(unsigned long *pIMUTaskTimer, unsigned long *pUpdateStatusTimer) {
#endif

  // --- do as often as possible --------------------------------------------------------
  // update keyboard brightness. Fade in on startup
  #if(OMOTE_HARDWARE_REV >= 5)
    update_keyboardBrightness();
  #endif
  // keypad handling: get key states from hardware and process them
  keypad_loop();
  // process IR receiver, if activated
  if (get_irReceiverEnabled()) {
    infraredReceiver_loop();
  }
  // call mqtt loop to receive mqtt messages, if you are subscribed to some topics
  #if (ENABLE_WIFI_AND_MQTT == 1)
  mqtt_loop();
  #endif

  #if (ENABLE_OTA == 1)
  ota_loop();
  #endif

  // --- every 100 ms -------------------------------------------------------------------
  // Refresh IMU data (motion detection) every 100 ms
  // If no action (key or motion), then go to sleep
  if(millis() - *pIMUTaskTimer >= 100){
    *pIMUTaskTimer = millis();

    check_activity();

  }

  // --- every 1000 ms ------------------------------------------------------------------
  if(millis() - *pUpdateStatusTimer >= 1000) {
    *pUpdateStatusTimer = millis();

    update_userled();
    #if(OMOTE_HARDWARE_REV >= 5)
    showChargingState();
    #endif
    doLogMemoryUsage();
  }

  handleSerialInput();

  // simulator: the "Pick up" button of the hardware window shows the low battery warning
  #if (defined(WIN32) || defined(__linux__) || defined(__APPLE__)) && (OMOTE_HARDWARE_REV >= 5)
  if (simState.pickUpWarning) {
    simState.pickUpWarning = false;
    warnIfBatteryLowOnPickUp();
  }
  #endif
}
