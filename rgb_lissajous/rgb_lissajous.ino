// RGB LED Lissajous Cycler for Adafruit Feather ESP32-S3 (No PSRAM)
// -----------------------------------------------------------------
// Drives the onboard NeoPixel along a 3D Lissajous path: each color channel
// (R, G, B) is its own sinusoid of time. The per-channel frequencies are
// mutually INCOMMENSURATE (irrational ratios), so the curve is quasi-periodic
// -- it wanders through the interior of the RGB cube and never exactly repeats.
//
// Contrast with rgb_cycle.ino, which sweeps HSV hue around the saturated rim at
// constant brightness. This version instead drifts through pastels, muted tones,
// and the occasional vivid color, with a gently pulsing brightness.
//
// Built with the official ESP32 Arduino core's built-in rgbLedWrite() only --
// no third-party libraries. The onboard NeoPixel is powered via NEOPIXEL_POWER.

#include <math.h>

// ---- Configuration ----
static const uint8_t BRIGHTNESS = 128;  // peak channel value, ~50% of 255
static const uint8_t STEP_DELAY_MS = 10;

// Base wander speed (Hz). Higher = faster drift through the pattern.
static const float BASE_FREQ = 0.11f;

// Per-channel frequency multipliers. Chosen irrational and mutually
// incommensurate (1, golden ratio, e) so no two channels ever resync ->
// the figure never closes into a repeating loop.
static const float FREQ_R = 1.0f;
static const float FREQ_G = 1.6180339887f;  // golden ratio
static const float FREQ_B = 2.7182818285f;  // e

// Phase offsets (radians) so the channels start spread apart, not all at once.
static const float PHASE_R = 0.0f;
static const float PHASE_G = 2.0f;
static const float PHASE_B = 4.0f;

static uint8_t chan(float freqMult, float phase, float t) {
  float s = sinf(TWO_PI * BASE_FREQ * freqMult * t + phase);  // -1..1
  return (uint8_t)((0.5f + 0.5f * s) * BRIGHTNESS);           // 0..BRIGHTNESS
}

void setup() {
#if defined(NEOPIXEL_POWER)
  pinMode(NEOPIXEL_POWER, OUTPUT);
  digitalWrite(NEOPIXEL_POWER, HIGH);  // enable power to the onboard NeoPixel
#endif
}

void loop() {
  float t = millis() / 1000.0f;
  uint8_t r = chan(FREQ_R, PHASE_R, t);
  uint8_t g = chan(FREQ_G, PHASE_G, t);
  uint8_t b = chan(FREQ_B, PHASE_B, t);
  rgbLedWrite(PIN_NEOPIXEL, r, g, b);
  delay(STEP_DELAY_MS);
}
