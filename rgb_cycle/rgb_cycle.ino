// RGB LED Rainbow Cycler for Adafruit Feather ESP32-S3 (No PSRAM)
// ---------------------------------------------------------------
// Smoothly cycles the onboard NeoPixel through a continuous HSV rainbow.
// Hue sweeps 0..359 forever at full saturation; brightness held at ~50%.
//
// Built with the official ESP32 Arduino core's built-in rgbLedWrite() only --
// no third-party libraries (no Adafruit NeoPixel).
//
// The Feather ESP32-S3's onboard NeoPixel is powered through NEOPIXEL_POWER,
// which must be driven HIGH or the LED stays dark.

// ---- Configuration ----
static const uint8_t  BRIGHTNESS    = 128;  // peak channel value, ~50% of 255
static const uint16_t HUE_STEP      = 1;    // hue advance per frame (degrees)
static const uint8_t  STEP_DELAY_MS = 5;    // pause between frames (smaller = faster)

static uint16_t hue = 0;

// HSV -> RGB. h in [0,360), s and v in [0,255]. Outputs r,g,b in [0,255].
static void hsvToRgb(uint16_t h, uint8_t s, uint8_t v,
                     uint8_t& r, uint8_t& g, uint8_t& b) {
  uint8_t region = h / 60;
  uint8_t rem    = (h % 60) * 255 / 60;  // position within the 60-degree region
  uint8_t p = (uint16_t)v * (255 - s) / 255;
  uint8_t q = (uint16_t)v * (255 - (uint16_t)s * rem / 255) / 255;
  uint8_t t = (uint16_t)v * (255 - (uint16_t)s * (255 - rem) / 255) / 255;
  switch (region) {
    case 0:  r = v; g = t; b = p; break;
    case 1:  r = q; g = v; b = p; break;
    case 2:  r = p; g = v; b = t; break;
    case 3:  r = p; g = q; b = v; break;
    case 4:  r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
  }
}

void setup() {
#if defined(NEOPIXEL_POWER)
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);  // enable power to the onboard NeoPixel
#endif
}

void loop() {
  uint8_t r, g, b;
  hsvToRgb(hue, 255, BRIGHTNESS, r, g, b);
  rgbLedWrite(PIN_NEOPIXEL, r, g, b);
  hue = (hue + HUE_STEP) % 360;
  delay(STEP_DELAY_MS);
}
