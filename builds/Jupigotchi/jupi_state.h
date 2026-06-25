#pragma once
#include <Arduino.h>

namespace jupi {

enum MoodId : uint8_t { MOOD_HAPPY = 0, MOOD_NEUTRAL = 1, MOOD_SAD = 2 };

struct GameState {
  uint8_t  happiness;     // 1..20
  uint8_t  training;      // 0..20
  uint8_t  experience;    // 0..20
  uint32_t lastDecayMs;   // RAM only, resets on power cycle
};

static GameState g_state;

constexpr uint32_t DECAY_INTERVAL_MS = 600000UL;  // 10 minutes

inline bool state_locked_happy() { return g_state.experience >= 20; }

inline MoodId state_current_mood() {
  if (state_locked_happy()) return MOOD_HAPPY;
  return (g_state.happiness >= 5) ? MOOD_HAPPY : MOOD_SAD;
}

inline void state_add_happiness(uint8_t n) {
  uint16_t v = (uint16_t)g_state.happiness + n;
  g_state.happiness = (v > 20) ? 20 : (uint8_t)v;
}
inline void state_add_training(uint8_t n) {
  uint16_t v = (uint16_t)g_state.training + n;
  g_state.training = (v > 20) ? 20 : (uint8_t)v;
}
inline void state_sub_training(uint8_t n) {
  g_state.training = (g_state.training > n) ? (g_state.training - n) : 0;
}
inline void state_add_experience(uint8_t n) {
  uint16_t v = (uint16_t)g_state.experience + n;
  g_state.experience = (v > 20) ? 20 : (uint8_t)v;
}

inline void state_tick_decay(uint32_t nowMs, bool paused) {
  if (state_locked_happy()) return;
  if (paused) return;
  if (g_state.happiness <= 1) return;
  if (nowMs - g_state.lastDecayMs < DECAY_INTERVAL_MS) return;
  g_state.happiness--;
  g_state.lastDecayMs = nowMs;
}

inline void state_reset_initial() {
  g_state.happiness = 20;
  g_state.training = 0;
  g_state.experience = 0;
  g_state.lastDecayMs = millis();
}

} // namespace jupi
