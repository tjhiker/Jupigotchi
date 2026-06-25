#pragma once
#include <Arduino.h>
#include "jupi_pins.h"

namespace jupi {

static const uint8_t BUTTON_PINS[NUM_BUTTONS] = { PIN_BTN_MODE, PIN_BTN_SELECT };

constexpr uint8_t  BTN_IDX_MODE   = 0;
constexpr uint8_t  BTN_IDX_SELECT = 1;
constexpr uint16_t BTN_BASELINE_SAMPLES = 16;     // baseline = average of this many (already-averaged) reads
constexpr uint8_t  BTN_OVERSAMPLE       = 16;     // charge-share reads averaged per sample (noise rejection)
constexpr uint16_t BTN_PAD_CHARGE_US    = 20;     // time to charge the pad to VCC before sharing
constexpr uint16_t BTN_DEFAULT_DELTA    = 20;     // ADC counts ABOVE baseline that count as a touch.
                                                  // Charge-sharing sense (pads under soldermask): a touch
                                                  // RAISES the reading. Tune via test/btntest 'pk' readout —
                                                  // set to roughly half the typical touch peak.
constexpr uint16_t BTN_DEBOUNCE_MS = 50;

struct ButtonState {
  uint16_t baseline;
  uint16_t delta;
  uint16_t lastRaw;
  bool     pressed;
  uint32_t lastEdgeMs;
};

static ButtonState g_btn[NUM_BUTTONS];

inline uint16_t buttons_sample_one(uint8_t pin) {
  // Charge-sharing capacitive read (validated in test/btntest on the soldermasked
  // board). Charge the pad to VCC, dump the ADC sample/hold cap to ground, then
  // read the pad high-Z so its charge redistributes into the S/H cap. A finger
  // adds capacitance, raising the shared voltage — so a touch reads ABOVE baseline.
  // Averaging BTN_OVERSAMPLE reads suppresses mains-hum noise.
  uint32_t sum = 0;
  for (uint8_t i = 0; i < BTN_OVERSAMPLE; i++) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);            // charge pad cap to VCC
    delayMicroseconds(BTN_PAD_CHARGE_US);
    (void)analogRead(ADC_GROUND);       // dump ADC sample/hold cap to ~0 V
    pinMode(pin, INPUT);                // release pad: high-Z, NO pullup (holds charge)
    sum += analogRead(pin);             // charge shares Cpad<->Csh; finger raises reading
  }
  return (uint16_t)(sum / BTN_OVERSAMPLE);
}

inline void buttons_init() {
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    g_btn[i] = { 0, BTN_DEFAULT_DELTA, 0, false, 0 };
  }
}

inline void buttons_calibrate() {
  for (uint8_t i = 0; i < NUM_BUTTONS; i++) {
    uint32_t sum = 0;
    for (uint16_t s = 0; s < BTN_BASELINE_SAMPLES; s++) {
      sum += buttons_sample_one(BUTTON_PINS[i]);
    }
    g_btn[i].baseline = sum / BTN_BASELINE_SAMPLES;
  }
}

inline uint16_t buttons_raw(uint8_t idx) {
  if (idx >= NUM_BUTTONS) return 0;
  uint16_t v = buttons_sample_one(BUTTON_PINS[idx]);
  g_btn[idx].lastRaw = v;
  return v;
}

inline uint16_t buttons_baseline(uint8_t idx) { return g_btn[idx].baseline; }
inline uint16_t buttons_threshold(uint8_t idx) { return g_btn[idx].baseline + g_btn[idx].delta; }
inline void     buttons_set_delta(uint8_t idx, uint16_t delta) { g_btn[idx].delta = delta; }

inline bool buttons_pressed(uint8_t idx) {
  uint16_t v = buttons_raw(idx);
  uint16_t th = buttons_threshold(idx);
  uint32_t now = millis();
  ButtonState& s = g_btn[idx];
  bool nowTouched = v > th;   // charge-sharing: a touch raises the reading
  if (nowTouched && !s.pressed && (now - s.lastEdgeMs) > BTN_DEBOUNCE_MS) {
    s.pressed = true;
    s.lastEdgeMs = now;
    return true;
  }
  // Release threshold = midpoint between baseline and press threshold (i.e.
  // baseline + DELTA/2). It always sits ABOVE baseline but below the press
  // point, so a finger-off reading clears the press regardless of how DELTA
  // is tuned, with hysteresis to avoid chatter.
  uint16_t releaseTh = (th + s.baseline) / 2;
  if (!nowTouched && s.pressed && v < releaseTh) {
    s.pressed = false;
    s.lastEdgeMs = now;
  }
  return false;
}

inline bool buttons_held(uint8_t idx, uint32_t holdMs) {
  buttons_raw(idx);
  if (!g_btn[idx].pressed) return false;
  return (millis() - g_btn[idx].lastEdgeMs) >= holdMs;
}

inline bool both_held(uint32_t holdMs) {
  return buttons_held(BTN_IDX_MODE, holdMs) && buttons_held(BTN_IDX_SELECT, holdMs);
}

} // namespace jupi
