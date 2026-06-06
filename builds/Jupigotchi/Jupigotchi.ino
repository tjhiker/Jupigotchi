#include <Arduino.h>
#include "jupi_pins.h"
#include "jupi_display.h"
#include "jupi_leds.h"
#include "jupi_buttons.h"
#include "jupi_anim.h"
#include "jupi_state.h"
#include "jupi_eeprom.h"
#include "jupi_text.h"
#include "jupi_visuals.h"

using namespace jupi;

enum AppState : uint8_t {
  STATE_MOOD,
  STATE_MENU,
  STATE_INTERACTION,
  STATE_NEED_TRNG,
  STATE_STATUS,
  STATE_SLEEP,
  STATE_CONFIRM_RESET,
};

static AppState g_appState = STATE_MOOD;
static uint32_t g_stateEntryMs = 0;

static void tick_mood();
static void tick_menu();
static void tick_interaction();
static void tick_need_trng();
static void tick_status();
static void tick_sleep();
static void tick_confirm_reset();

// ---- Mood animation state (used in setup() + tick_mood()) ----

constexpr uint8_t MOOD_FRAME_FORWARD   = 0;
constexpr uint8_t MOOD_FRAME_BLINK     = 1;
constexpr uint8_t MOOD_FRAME_LOOK_LEFT = 2;

struct MoodAnim {
  uint8_t  currentFrame;
  uint32_t nextActionMs;
  uint32_t actionEndMs;
};
static MoodAnim g_mood;
static MoodId   g_lastMood = MOOD_HAPPY;

static void mood_roll_next_action(uint32_t nowMs) {
  g_mood.nextActionMs = nowMs + 4000UL + (uint32_t)random(0, 6000);
}

static void mood_start_action(uint32_t nowMs) {
  if (random(0, 10) < 7) {
    g_mood.currentFrame = MOOD_FRAME_BLINK;
    g_mood.actionEndMs  = nowMs + 250;
  } else {
    g_mood.currentFrame = MOOD_FRAME_LOOK_LEFT;
    g_mood.actionEndMs  = nowMs + 1000UL + (uint32_t)random(0, 1000);
  }
}

static void mood_reset_to_forward(uint32_t nowMs) {
  g_mood.currentFrame = MOOD_FRAME_FORWARD;
  g_mood.actionEndMs  = 0;
  mood_roll_next_action(nowMs);
}

static const uint8_t* mood_frame_ptr(MoodId m, uint8_t idx) {
  return (m == MOOD_HAPPY) ? happy_frames[idx] : sad_frames[idx];
}

inline void transition(AppState s) {
  g_appState = s;
  g_stateEntryMs = millis();
}

inline uint32_t state_elapsed() { return millis() - g_stateEntryMs; }

void setup() {
  display_init();
  leds_init();
  buttons_init();
  buttons_calibrate();

  if (!state_load()) {
    state_reset_initial();
    state_save();
  } else {
    g_state.lastDecayMs = millis();
  }

  randomSeed(analogRead(PIN_BTN_MODE));
  mood_reset_to_forward(millis());
  g_lastMood = state_current_mood();
  transition(STATE_MOOD);
}

void loop() {
  state_tick_decay(millis(), g_appState == STATE_SLEEP);

  switch (g_appState) {
    case STATE_MOOD:           tick_mood();           break;
    case STATE_MENU:           tick_menu();           break;
    case STATE_INTERACTION:    tick_interaction();    break;
    case STATE_NEED_TRNG:      tick_need_trng();      break;
    case STATE_STATUS:         tick_status();         break;
    case STATE_SLEEP:          tick_sleep();          break;
    case STATE_CONFIRM_RESET:  tick_confirm_reset();  break;
  }
}

// ---- Stub tick implementations (replaced in Tasks 12–18) ----

static void tick_mood() {
  uint32_t now = millis();

  MoodId cur = state_current_mood();
  if (cur != g_lastMood) {
    g_lastMood = cur;
    mood_reset_to_forward(now);
  }

  if (g_mood.currentFrame == MOOD_FRAME_FORWARD) {
    if (now >= g_mood.nextActionMs) mood_start_action(now);
  } else {
    if (now >= g_mood.actionEndMs) mood_reset_to_forward(now);
  }

  display_clear();
  u8g2.drawXBMP(16, 0, HAPPY_FRAME_W, HAPPY_FRAME_H,
                mood_frame_ptr(cur, g_mood.currentFrame));
  display_send();

  if (buttons_pressed(BTN_IDX_MODE)) transition(STATE_MENU);
}
static void tick_menu() {
  display_clear();
  draw_centered_text(12, "MENU STUB");
  display_send();
  if (state_elapsed() > 10000) transition(STATE_MOOD);
}
static void tick_interaction()   { transition(STATE_MOOD); }
static void tick_need_trng()     { transition(STATE_MENU); }
static void tick_status()        { transition(STATE_MOOD); }
static void tick_sleep()         { transition(STATE_MOOD); }
static void tick_confirm_reset() { transition(STATE_MOOD); }
