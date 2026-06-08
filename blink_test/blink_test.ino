// blink_test.ino - Absolute minimal sanity test.
// No Serial, no BLE, no USB tricks. Just toggle the built-in LED.
// Purpose: confirm the board actually runs flashed code at all.
//
// Feather ESP32-S3 built-in red LED is on GPIO13 (LED_BUILTIN).

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);

#ifdef NEOPIXEL_POWER
  // Some Feather S3 boards gate NeoPixel power behind a pin.
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);
#endif
}

void loop() {
  digitalWrite(LED_BUILTIN, HIGH);
#ifdef PIN_NEOPIXEL
  neopixelWrite(PIN_NEOPIXEL, 40, 0, 0);   // built-in core function: red
#endif
  delay(300);

  digitalWrite(LED_BUILTIN, LOW);
#ifdef PIN_NEOPIXEL
  neopixelWrite(PIN_NEOPIXEL, 0, 0, 40);   // blue
#endif
  delay(300);
}
