#pragma once
#include <Arduino.h>
#include "jupi_pins.h"
#include "jupi_text.h"   // for lrand_range()

namespace jupi {

static const uint8_t LED_PINS[NUM_LEDS] = { PIN_LED_L, PIN_LED_C, PIN_LED_R };

inline void leds_init() {
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    pinMode(LED_PINS[i], OUTPUT);
    digitalWrite(LED_PINS[i], LOW);
  }
}

inline void led_set(uint8_t idx, bool on) {
  if (idx >= NUM_LEDS) return;
  digitalWrite(LED_PINS[idx], on ? HIGH : LOW);
}

inline void leds_all_off() {
  for (uint8_t i = 0; i < NUM_LEDS; i++) led_set(i, false);
}

// Training: L -> LC -> LCR -> off (fill, then reset). 4 steps.
inline void leds_pattern_training_step(uint8_t step) {
  step %= 4;
  led_set(0, step >= 1);
  led_set(1, step >= 2);
  led_set(2, step >= 3);
}

// Patching: outer pair vs center, alternating. 2 steps.
inline void leds_pattern_patching_step(uint8_t step) {
  step %= 2;
  led_set(0, step == 0);
  led_set(2, step == 0);
  led_set(1, step == 1);
}

// Hacking: random non-repeating single LED. Caller passes a previous-index
// pointer that the function updates.
inline void leds_pattern_hacking_step(uint8_t* prevIdx) {
  uint8_t next;
  do { next = (uint8_t)lrand_range(NUM_LEDS); } while (next == *prevIdx);
  leds_all_off();
  led_set(next, true);
  *prevIdx = next;
}

} // namespace jupi
