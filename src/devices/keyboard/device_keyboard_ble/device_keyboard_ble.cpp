#include "applicationInternal/commandHandler.h"
#include "applicationInternal/omote_log.h"
#include "device_keyboard_ble.h"
#include "applicationInternal/hardware/hardwarePresenter.h"

#if (ENABLE_KEYBOARD_BLE == 1)

// commands without a specific address
uint16_t KEYBOARD_BLE_FREEBOX_UP                  ; //"Keyboard_ble_up";
uint16_t KEYBOARD_BLE_FREEBOX_DOWN                ; //"Keyboard_ble_down";
uint16_t KEYBOARD_BLE_FREEBOX_RIGHT               ; //"Keyboard_ble_right";
uint16_t KEYBOARD_BLE_FREEBOX_LEFT                ; //"Keyboard_ble_left";
uint16_t KEYBOARD_BLE_FREEBOX_SELECT              ; //"Keyboard_ble_select";
uint16_t KEYBOARD_BLE_FREEBOX_SENDSTRING          ; //"Keyboard_ble_sendstring";
uint16_t KEYBOARD_BLE_FREEBOX_BACK                ; //"Keyboard_ble_back";
uint16_t KEYBOARD_BLE_FREEBOX_HOME                ; //"Keyboard_ble_home";
uint16_t KEYBOARD_BLE_FREEBOX_MENU                ; //"Keyboard_ble_menu";
uint16_t KEYBOARD_BLE_FREEBOX_SCAN_PREVIOUS_TRACK ; //"Keyboard_ble_scan_previous_track";
uint16_t KEYBOARD_BLE_FREEBOX_REWIND_LONG         ; //"Keyboard_ble_rewind_long";
uint16_t KEYBOARD_BLE_FREEBOX_REWIND              ; //"Keyboard_ble_rewind";
uint16_t KEYBOARD_BLE_FREEBOX_PLAYPAUSE           ; //"Keyboard_ble_playpause";
uint16_t KEYBOARD_BLE_FREEBOX_FASTFORWARD         ; //"Keyboard_ble_fastforward";
uint16_t KEYBOARD_BLE_FREEBOX_FASTFORWARD_LONG    ; //"Keyboard_ble_fastforward_long";
uint16_t KEYBOARD_BLE_FREEBOX_SCAN_NEXT_TRACK     ; //"Keyboard_ble_scan_next_track";
uint16_t KEYBOARD_BLE_FREEBOX_MUTE                ; //"Keyboard_ble_mute";
uint16_t KEYBOARD_BLE_FREEBOX_VOLUME_INCREMENT    ; //"Keyboard_ble_volume_increment";
uint16_t KEYBOARD_BLE_FREEBOX_VOLUME_DECREMENT    ; //"Keyboard_ble_volume_decrement";
uint16_t KEYBOARD_BLE_FREEBOX_NUM_1               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_2               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_3               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_4               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_5               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_6               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_7               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_8               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_9               ;
uint16_t KEYBOARD_BLE_FREEBOX_NUM_0               ;
uint16_t KEYBOARD_BLE_FREEBOX_CHANNEL_UP          ;
uint16_t KEYBOARD_BLE_FREEBOX_CHANNEL_DOWN        ;
uint16_t KEYBOARD_BLE_FREEBOX_GUIDE               ;
uint16_t KEYBOARD_BLE_FREEBOX_SEARCH              ;
uint16_t KEYBOARD_BLE_FREEBOX_STOP                ;
uint16_t KEYBOARD_BLE_FREEBOX_POWER               ;

// commands with specific address
uint16_t KEYBOARD_BLE_RIGHT_FIRETV;
uint16_t KEYBOARD_BLE_LEFT_NVIDIASHIELD;
// not an address, but the name of the Freebox in the commandData. Its address is learned when pairing it,
// see keyboard_ble_startFreeboxPairing()
const std::string freebox = "freebox";
// address of the Freebox as long as it has not been paired with "pair Freebox"
static const std::string DEFAULT_FREEBOX_ADDRESS = "64:bb:1e:5f:41:61";

std::string keyboard_ble_getFreeboxAddress() {
  std::string address = get_freeboxBLEAddress();
  return (address != "") ? address : DEFAULT_FREEBOX_ADDRESS;
}

void register_device_keyboard_ble() {
  // The commandData should either
  // a) contain nothing, which means no specific address the command has to be sent to. You can also use this if you only have one single peer.
  // b) or contain an address of the peer the BleKeyboard should sent the command to. You need to use addresses if you have more than one peer.
  // c) or contain the address, another command to be sent, and optionally the text for it, e.g. for SENDSTRING
  // Take care: a command cannot put its own ID into its commandData, because it gets the ID only by being registered
  register_command(&KEYBOARD_BLE_FREEBOX_UP                  , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_DOWN                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_RIGHT               , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_LEFT                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_SELECT              , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_SENDSTRING          , makeCommandData(BLE_KEYBOARD, {freebox})); // payload must be set when calling commandHandler
  register_command(&KEYBOARD_BLE_FREEBOX_BACK                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_HOME                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_MENU                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_SCAN_PREVIOUS_TRACK , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_REWIND_LONG         , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_REWIND              , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_PLAYPAUSE           , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_FASTFORWARD         , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_FASTFORWARD_LONG    , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_SCAN_NEXT_TRACK     , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_MUTE                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_VOLUME_INCREMENT    , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_VOLUME_DECREMENT    , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_1               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "1"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_2               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "2"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_3               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "3"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_4               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "4"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_5               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "5"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_6               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "6"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_7               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "7"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_8               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "8"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_9               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "9"}));
  register_command(&KEYBOARD_BLE_FREEBOX_NUM_0               , makeCommandData(BLE_KEYBOARD, {freebox, std::to_string(KEYBOARD_BLE_FREEBOX_SENDSTRING), "0"}));
  register_command(&KEYBOARD_BLE_FREEBOX_CHANNEL_UP          , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_CHANNEL_DOWN        , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_GUIDE               , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_SEARCH              , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_STOP                , makeCommandData(BLE_KEYBOARD, {freebox}));
  register_command(&KEYBOARD_BLE_FREEBOX_POWER               , makeCommandData(BLE_KEYBOARD, {freebox}));

// commands with specific address
// In the commandData, both the address and the command to be sent have to be provided.
//   In the commandData, only provide a command that already has received its uniqueCommandID. So don't provide the same command as first parameter AND in the commandData.
  //register_command(&KEYBOARD_BLE_RIGHT_FIRETV        , makeCommandData(BLE_KEYBOARD, {"11:22:33:44:55:66", std::to_string(KEYBOARD_BLE_RIGHT)}));
  //register_command(&KEYBOARD_BLE_LEFT_NVIDIASHIELD   , makeCommandData(BLE_KEYBOARD, {"77:88:99:aa:bb:cc", std::to_string(KEYBOARD_BLE_LEFT)}));
}

// A key which could not be sent yet, because there is no connection. Only the last one is kept.
static const unsigned long PENDING_KEY_TIMEOUT_MS = 30000;
// have to wait a little bit after connecting before sending the first key, otherwise they sometimes do not work
static const unsigned long PENDING_KEY_DELAY_MS = 2000;
struct PendingKey {
  bool waiting;
  std::string address;
  uint16_t command;
  std::list<std::string> commandPayloads;
  std::string additionalPayload;
  unsigned long since;
  unsigned long readySince; // 0 = the connection is not ready yet
};
static PendingKey pendingKey = {};

// Pairing of the Freebox: it is the first bonded device which can be reached
static const unsigned long PAIRING_TIMEOUT_MS = 180000;
static const unsigned long PAIRING_CHECK_MS = 500;
static bool freeboxPairing = false;
static unsigned long pairingSince = 0;
static unsigned long pairingLastCheck = 0;

void keyboard_ble_startFreeboxPairing() {
  freeboxPairing = true;
  pairingSince = millis();
  pairingLastCheck = pairingSince;
  keyboardBLE_startAdvertisingForAll();
}

void keyboard_ble_cancelPairing() {
  freeboxPairing = false;
}

static void pairingLoop() {
  if (!freeboxPairing || millis() - pairingLastCheck < PAIRING_CHECK_MS) {return;}
  pairingLastCheck = millis();

  std::string address = keyboardBLE_findReadyPeer("");
  if (address != "") {
    freeboxPairing = false;
    set_freeboxBLEAddress(address);
    keyboardBLE_stopPairing();
    receiveBLEmessage_cb("Freebox paired, address " + address + " saved");
  } else if (millis() - pairingSince > PAIRING_TIMEOUT_MS) {
    freeboxPairing = false;
    keyboardBLE_stopPairing();
    receiveBLEmessage_cb("no Freebox found, pairing stopped");
  }
}

void keyboard_ble_loop() {
  pairingLoop();

  if (!pendingKey.waiting) {return;}

  if (millis() - pendingKey.since > PENDING_KEY_TIMEOUT_MS) {
    pendingKey.waiting = false;
    receiveBLEmessage_cb("the connection was not ready in time, the key was not sent");
    return;
  }
  if (!keyboardBLE_isReady(pendingKey.address)) {
    pendingKey.readySince = 0;
    return;
  }
  if (pendingKey.readySince == 0) {
    pendingKey.readySince = millis();
  } else if (millis() - pendingKey.readySince >= PENDING_KEY_DELAY_MS) {
    pendingKey.waiting = false;
    keyboard_ble_executeCommand(pendingKey.command, pendingKey.commandPayloads, pendingKey.additionalPayload);
  }
}

void keyboard_ble_executeCommand(uint16_t command, std::list<std::string> commandPayloads, std::string additionalPayload) {
  bool doLog = false;

  // in the commandPayloads, we either have
  // a) nothing
  // b) or the address of the device this command has to be sent to
  // c) or the address, the command that shall be sent instead, and optionally the text for it
  std::string address = "";
  uint16_t commandToBeSent = command;
  auto payload = commandPayloads.begin();
  if (payload != commandPayloads.end()) {
    address = *payload++;
  }
  if (payload != commandPayloads.end()) {
    commandToBeSent = std::stoi(*payload++);
  }
  if (payload != commandPayloads.end() && additionalPayload == "") {
    additionalPayload = *payload;
  }
  if (address == freebox) {
    address = keyboard_ble_getFreeboxAddress();
  }
  omote_log_v("  command          : %d\r\n", command);
  omote_log_v("  commandToBeSent  : %d\r\n", commandToBeSent);
  omote_log_v("  address          : %s\r\n", address.c_str());
  omote_log_v("  additionalPayload: %s\r\n", additionalPayload.c_str());

  // connect to a specific address. This does not wait for the connection, which would freeze the remote
  if (!keyboardBLE_forceConnectionToAddress(address)) {
    // keep the key and send it as soon as the connection is established, see keyboard_ble_loop()
    pendingKey = {true, address, command, commandPayloads, additionalPayload, millis(), 0};
    receiveBLEmessage_cb("connection not ready, the key is sent if it is ready within 30 s");
    return;
  }
  // an older waiting key must not follow the one sent now
  pendingKey.waiting = false;

  if (commandToBeSent == KEYBOARD_BLE_FREEBOX_UP) {
    if (doLog) {omote_log_d("UP received\r\n");}
    keyboardBLE_write(BLE_KEY_UP_ARROW);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_DOWN) {
    if (doLog) {omote_log_d("DOWN received\r\n");}
    keyboardBLE_write(BLE_KEY_DOWN_ARROW);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_RIGHT) {
    if (doLog) {omote_log_d("RIGHT received\r\n");}
    keyboardBLE_write(BLE_KEY_RIGHT_ARROW);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_LEFT) {
    if (doLog) {omote_log_d("LEFT received\r\n");}
    keyboardBLE_write(BLE_KEY_LEFT_ARROW);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_SELECT) {
    if (doLog) {omote_log_d("SELECT received\r\n");}
    keyboardBLE_write(BLE_KEY_RETURN);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_SENDSTRING) {
    if (doLog) {omote_log_d("SENDSTRING received\r\n");}
    if (additionalPayload != "") {
      keyboardBLE_sendString(additionalPayload.c_str());
    }



  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_BACK) {
    if (doLog) {omote_log_d("BACK received\r\n");}
    // test which one works best for your device
    // keyboardBLE_write(KEY_ESC);
    consumerControlBLE_write(BLE_KEY_MEDIA_WWW_BACK);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_HOME) {
    if (doLog) {omote_log_d("HOME received\r\n");}
    // test which one works best for your device
    // keyboardBLE_home();
    consumerControlBLE_write(BLE_KEY_MEDIA_WWW_HOME);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_MENU) {
    if (doLog) {omote_log_d("MENU received\r\n");}
    keyboardBLE_write(0xED); // 0xDA + 13 = 0xED



  // for more consumerControl codes see
  // https://github.com/espressif/arduino-esp32/blob/master/libraries/USB/src/USBHIDConsumerControl.h
  // https://github.com/adafruit/Adafruit_CircuitPython_HID/blob/main/adafruit_hid/consumer_control_code.py
  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_SCAN_PREVIOUS_TRACK) {
    if (doLog) {omote_log_d("SCAN_PREVIOUS_TRACK received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_PREVIOUS_TRACK);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_REWIND_LONG) {
    if (doLog) {omote_log_d("REWIND_LONG received\r\n");}
    //keyboardBLE_longpress(KEY_LEFT_ARROW);
    consumerControlBLE_longpress(BLE_KEY_MEDIA_REWIND);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_REWIND) {
    if (doLog) {omote_log_d("REWIND received\r\n");}
    //keyboardBLE_write(KEY_LEFT_ARROW);
    consumerControlBLE_write(BLE_KEY_MEDIA_REWIND);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_PLAYPAUSE) {
    if (doLog) {omote_log_d("PLAYPAUSE received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_PLAY_PAUSE);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_FASTFORWARD) {
    if (doLog) {omote_log_d("FASTFORWARD received\r\n");}
    //keyboardBLE_write(KEY_RIGHT_ARROW);
    consumerControlBLE_write(BLE_KEY_MEDIA_FASTFORWARD);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_FASTFORWARD_LONG) {
    if (doLog) {omote_log_d("FASTFORWARD_LONG received\r\n");}
    //keyboardBLE_longpress(KEY_RIGHT_ARROW);
    consumerControlBLE_longpress(BLE_KEY_MEDIA_FASTFORWARD);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_SCAN_NEXT_TRACK) {
    if (doLog) {omote_log_d("SCAN_NEXT_TRACK received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_NEXT_TRACK);



  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_MUTE) {
    if (doLog) {omote_log_d("MUTE received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_MUTE);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_VOLUME_INCREMENT) {
    if (doLog) {omote_log_d("VOLUME_INCREMENT received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_VOLUME_UP);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_VOLUME_DECREMENT) {
    if (doLog) {omote_log_d("VOLUME_DECREMENT received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_VOLUME_DOWN);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_CHANNEL_UP) {
    if (doLog) {omote_log_d("CHANNEL_UP received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_CHANNEL_UP);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_CHANNEL_DOWN) {
    if (doLog) {omote_log_d("CHANNEL_DOWN received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_CHANNEL_DOWN);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_GUIDE) {
    if (doLog) {omote_log_d("GUIDE received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_GUIDE);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_SEARCH) {
    if (doLog) {omote_log_d("SEARCH received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_WWW_SEARCH);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_STOP) {
    if (doLog) {omote_log_d("STOP received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_STOP);

  } else if (commandToBeSent == KEYBOARD_BLE_FREEBOX_POWER) {
    if (doLog) {omote_log_d("POWER received\r\n");}
    consumerControlBLE_write(BLE_KEY_MEDIA_POWER);

  }
}

/*
const MediaKeyReport KEY_MEDIA_NEXT_TRACK = {1, 0};
const MediaKeyReport KEY_MEDIA_PREVIOUS_TRACK = {2, 0};
const MediaKeyReport KEY_MEDIA_STOP = {4, 0};
const MediaKeyReport KEY_MEDIA_PLAY_PAUSE = {8, 0};
const MediaKeyReport KEY_MEDIA_MUTE = {16, 0};
const MediaKeyReport KEY_MEDIA_VOLUME_UP = {32, 0};
const MediaKeyReport KEY_MEDIA_VOLUME_DOWN = {64, 0};
const MediaKeyReport KEY_MEDIA_WWW_HOME = {128, 0};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_LOCAL_MACHINE_BROWSER = {0, 1}; // Opens "My Computer" on Windows
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_CHANNEL_UP = {0, 1};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_CALCULATOR = {0, 2};
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_FASTFORWARD = {0, 2};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_WWW_BOOKMARKS = {0, 4};
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_CHANNEL_DOWN = {0, 4};
const MediaKeyReport KEY_MEDIA_WWW_SEARCH = {0, 8};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_WWW_STOP = {0, 16};
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_GUIDE = {0, 16};
const MediaKeyReport KEY_MEDIA_WWW_BACK = {0, 32};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_CONSUMER_CONTROL_CONFIGURATION = {0, 64}; // Media Selection
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_POWER = {0, 64};
// original from BLE-Keyboard
// const MediaKeyReport KEY_MEDIA_EMAIL_READER = {0, 128};
// changed for usage in OMOTE
const MediaKeyReport KEY_MEDIA_REWIND = {0, 128};
*/

#endif