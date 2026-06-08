// BLE HID Keyboard for Adafruit Feather ESP32-S3 (No PSRAM)
// ---------------------------------------------------------
// Advertises as a Bluetooth Low Energy keyboard that an iPhone can pair with.
// Whatever text is sent to the board over USB serial (115200 baud) is typed
// out to the paired phone as keystrokes. Send a line ending in \n to also
// press Enter (configurable below).
//
// Built with the official ESP32 Arduino core's built-in BLE library only
// (BLEHIDDevice) -- no third-party libraries.
//
// iOS requires an encrypted/bonded BLE link for HID, so BLE security is set to
// Secure Connections + Bonding (Just Works, no PIN).

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLEHIDDevice.h>
#include <HIDTypes.h>

// ---- Configuration ----
static const char* DEVICE_NAME = "ESP32-S3 Keyboard";
static const bool  APPEND_ENTER_ON_NEWLINE = true;  // press Enter when a \n arrives
static const int   LED_PIN = LED_BUILTIN;           // heartbeat blink while running
// LED blink heartbeat: fast blink while waiting to pair, slow blink once paired.
static const unsigned long BLINK_MS_ADVERTISING = 150;
static const unsigned long BLINK_MS_CONNECTED   = 1000;

// ---- BLE globals ----
static BLEHIDDevice* hid = nullptr;
static BLECharacteristic* input = nullptr;   // input report (keystrokes -> host)
static BLEServer* server = nullptr;
static volatile bool connected = false;

// Standard 8-byte boot-keyboard report descriptor:
// [modifier][reserved][k1][k2][k3][k4][k5][k6]
static const uint8_t REPORT_MAP[] = {
  0x05, 0x01,        // Usage Page (Generic Desktop)
  0x09, 0x06,        // Usage (Keyboard)
  0xA1, 0x01,        // Collection (Application)
  0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
  0x19, 0xE0,        //   Usage Minimum (Left Control)
  0x29, 0xE7,        //   Usage Maximum (Right GUI)
  0x15, 0x00,        //   Logical Minimum (0)
  0x25, 0x01,        //   Logical Maximum (1)
  0x75, 0x01,        //   Report Size (1)
  0x95, 0x08,        //   Report Count (8)
  0x81, 0x02,        //   Input (Data, Var, Abs) ; modifier byte
  0x95, 0x01,        //   Report Count (1)
  0x75, 0x08,        //   Report Size (8)
  0x81, 0x01,        //   Input (Const) ; reserved byte
  0x95, 0x05,        //   Report Count (5)
  0x75, 0x01,        //   Report Size (1)
  0x05, 0x08,        //   Usage Page (LEDs)
  0x19, 0x01,        //   Usage Minimum (Num Lock)
  0x29, 0x05,        //   Usage Maximum (Kana)
  0x91, 0x02,        //   Output (Data, Var, Abs) ; LED report
  0x95, 0x01,        //   Report Count (1)
  0x75, 0x03,        //   Report Size (3)
  0x91, 0x01,        //   Output (Const) ; LED padding
  0x95, 0x06,        //   Report Count (6)
  0x75, 0x08,        //   Report Size (8)
  0x15, 0x00,        //   Logical Minimum (0)
  0x25, 0x65,        //   Logical Maximum (101)
  0x05, 0x07,        //   Usage Page (Keyboard/Keypad)
  0x19, 0x00,        //   Usage Minimum (0)
  0x29, 0x65,        //   Usage Maximum (101)
  0x81, 0x00,        //   Input (Data, Array) ; 6 key codes
  0xC0               // End Collection
};

// Map a printable ASCII char to {modifier, HID usage code}. Returns false if
// the char isn't supported.
static bool asciiToHid(char c, uint8_t& mod, uint8_t& key) {
  mod = 0; key = 0;
  if (c >= 'a' && c <= 'z') { key = 0x04 + (c - 'a'); return true; }
  if (c >= 'A' && c <= 'Z') { mod = 0x02; key = 0x04 + (c - 'A'); return true; } // Left Shift
  if (c >= '1' && c <= '9') { key = 0x1E + (c - '1'); return true; }
  if (c == '0') { key = 0x27; return true; }
  switch (c) {
    case '\n': key = 0x28; return true;  // Enter
    case '\r': key = 0x28; return true;  // Enter
    case '\t': key = 0x2B; return true;  // Tab
    case ' ':  key = 0x2C; return true;  // Space
    case '-':  key = 0x2D; return true;
    case '_':  mod = 0x02; key = 0x2D; return true;
    case '=':  key = 0x2E; return true;
    case '+':  mod = 0x02; key = 0x2E; return true;
    case '[':  key = 0x2F; return true;
    case '{':  mod = 0x02; key = 0x2F; return true;
    case ']':  key = 0x30; return true;
    case '}':  mod = 0x02; key = 0x30; return true;
    case '\\': key = 0x31; return true;
    case '|':  mod = 0x02; key = 0x31; return true;
    case ';':  key = 0x33; return true;
    case ':':  mod = 0x02; key = 0x33; return true;
    case '\'': key = 0x34; return true;
    case '"':  mod = 0x02; key = 0x34; return true;
    case '`':  key = 0x35; return true;
    case '~':  mod = 0x02; key = 0x35; return true;
    case ',':  key = 0x36; return true;
    case '<':  mod = 0x02; key = 0x36; return true;
    case '.':  key = 0x37; return true;
    case '>':  mod = 0x02; key = 0x37; return true;
    case '/':  key = 0x38; return true;
    case '?':  mod = 0x02; key = 0x38; return true;
    case '!':  mod = 0x02; key = 0x1E; return true;
    case '@':  mod = 0x02; key = 0x1F; return true;
    case '#':  mod = 0x02; key = 0x20; return true;
    case '$':  mod = 0x02; key = 0x21; return true;
    case '%':  mod = 0x02; key = 0x22; return true;
    case '^':  mod = 0x02; key = 0x23; return true;
    case '&':  mod = 0x02; key = 0x24; return true;
    case '*':  mod = 0x02; key = 0x25; return true;
    case '(':  mod = 0x02; key = 0x26; return true;
    case ')':  mod = 0x02; key = 0x27; return true;
  }
  return false;
}

static void sendReport(uint8_t mod, uint8_t key) {
  uint8_t report[8] = {mod, 0, key, 0, 0, 0, 0, 0};
  input->setValue(report, sizeof(report));
  input->notify();
}

static void releaseKeys() {
  uint8_t report[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  input->setValue(report, sizeof(report));
  input->notify();
}

// Type one character: key down, then key up.
static void typeChar(char c) {
  uint8_t mod, key;
  if (!asciiToHid(c, mod, key)) return;
  sendReport(mod, key);
  delay(8);
  releaseKeys();
  delay(8);
}

static void typeString(const String& s) {
  if (!connected) {
    Serial.println("[skip] not connected to a host yet");
    return;
  }
  for (size_t i = 0; i < s.length(); i++) {
    typeChar(s[i]);
  }
  Serial.printf("[typed] %u chars\n", (unsigned)s.length());
}

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* s) override {
    connected = true;
    Serial.println("[ble] host connected");
  }
  void onDisconnect(BLEServer* s) override {
    connected = false;
    Serial.println("[ble] host disconnected -- re-advertising");
    BLEDevice::startAdvertising();
  }
};

// Non-blocking heartbeat: toggles the LED so you can see the program is alive.
// Blinks fast while advertising, slow once a host is connected.
static void updateHeartbeat() {
  static unsigned long lastToggle = 0;
  static bool ledState = false;
  unsigned long interval = connected ? BLINK_MS_CONNECTED : BLINK_MS_ADVERTISING;
  unsigned long now = millis();
  if (now - lastToggle >= interval) {
    lastToggle = now;
    ledState = !ledState;
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
  }
}

void setup() {
  // Proof-of-life FIRST, before any Serial/BLE calls, so we can tell setup ran
  // even if something later hangs. 3 quick blinks at boot.
  pinMode(LED_PIN, OUTPUT);
  for (int i = 0; i < 3; i++) {
    digitalWrite(LED_PIN, HIGH); delay(120);
    digitalWrite(LED_PIN, LOW);  delay(120);
  }

  Serial.begin(115200);
  // CRITICAL on USBMode=hwcdc: make TX non-blocking so Serial.print() does NOT
  // hang forever when no USB terminal is attached. Without this, setup() blocks
  // on the first print and the firmware never reaches loop()/advertising.
  Serial.setTxTimeoutMs(0);
  delay(300);
  Serial.println();
  Serial.println("=== BLE HID Keyboard starting ===");

  BLEDevice::init(DEVICE_NAME);
  server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  hid = new BLEHIDDevice(server);
  input = hid->inputReport(1);           // report ID 1

  hid->manufacturer()->setValue("Espressif");
  hid->pnp(0x02, 0x05ac, 0x820a, 0x0001); // vendor source/IDs; Apple-friendly
  hid->hidInfo(0x00, 0x01);

  // Secure Connections + bonding (iOS requires an encrypted HID link).
  BLESecurity* security = new BLESecurity();
  security->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);

  hid->reportMap((uint8_t*)REPORT_MAP, sizeof(REPORT_MAP));
  hid->startServices();

  // Advertise as a keyboard so iOS shows the keyboard icon.
  BLEAdvertising* adv = server->getAdvertising();
  adv->setAppearance(0x03C1);  // HID Keyboard appearance -> keyboard icon on iOS
  adv->addServiceUUID(hid->hidService()->getUUID());
  adv->start();

  hid->setBatteryLevel(100);

  Serial.print("Advertising as: ");
  Serial.println(DEVICE_NAME);
  Serial.println("Pair from iPhone: Settings > Bluetooth > tap the device.");
  Serial.println("Then send text over this serial port to type it on the phone.");
}

void loop() {
  updateHeartbeat();  // blink LED to show the program is running

  // Bridge: read everything available on serial and type it to the phone.
  if (Serial.available()) {
    String chunk = "";
    while (Serial.available()) {
      char c = (char)Serial.read();
      if (c == '\n' && !APPEND_ENTER_ON_NEWLINE) continue;
      chunk += c;
      delay(2);
    }
    if (chunk.length() > 0) typeString(chunk);
  }
  delay(10);
}
