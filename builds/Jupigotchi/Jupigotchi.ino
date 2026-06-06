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
  if (s == STATE_MENU) {
    g_menuIdx = 0;
    g_menuLastInputMs = millis();
  }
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

// ---- Menu state ----

constexpr uint8_t MENU_COUNT = 6;
static const char* const MENU_LABELS[MENU_COUNT] = {
  "TRAIN", "HACK", "PATCH", "STATUS", "SLEEP", "RESET"
};

static uint8_t  g_menuIdx         = 0;
static uint32_t g_menuLastInputMs = 0;
static uint8_t  g_needAmount      = 0;

// Forward declarations for state transitions used by tick_menu.
// Real implementations land in Tasks 14 and 17; provide minimal stubs here so
// the file still compiles.
static void start_interaction(uint8_t kind);
static void enter_sleep();

static void start_interaction(uint8_t kind) { (void)kind; transition(STATE_INTERACTION); }
static void enter_sleep()                   { transition(STATE_SLEEP); }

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
  uint32_t now = millis();

  if (buttons_pressed(BTN_IDX_MODE)) {
    g_menuIdx = (g_menuIdx + 1) % MENU_COUNT;
    g_menuLastInputMs = now;
  }
  if (buttons_pressed(BTN_IDX_SELECT)) {
    switch (g_menuIdx) {
      case 0: start_interaction(0); return;
      case 1:
        if (g_state.training >= 20) start_interaction(1);
        else { g_needAmount = 20; transition(STATE_NEED_TRNG); }
        return;
      case 2:
        if (g_state.training >= 4) start_interaction(2);
        else { g_needAmount = 4; transition(STATE_NEED_TRNG); }
        return;
      case 3: transition(STATE_STATUS); return;
      case 4: enter_sleep();          return;
      case 5: transition(STATE_CONFIRM_RESET); return;
    }
  }

  if (now - g_menuLastInputMs > 10000) {
    transition(STATE_MOOD);
    return;
  }

  const char* name = MENU_LABELS[g_menuIdx];
  char line[16];
  char* p = line;
  *p++ = '<'; *p++ = ' ';
  strcpy(p, name);
  p += strlen(name);
  *p++ = ' '; *p++ = '>'; *p = 0;

  display_clear();
  draw_centered_text(8, line);
  char page[6];
  page[0] = '1' + g_menuIdx;
  page[1] = '/';
  page[2] = '6';
  page[3] = 0;
  draw_centered_text(22, page);
  display_send();
}
static void tick_interaction()   { transition(STATE_MOOD); }
static void tick_need_trng()     { transition(STATE_MENU); }
static void tick_status()        { transition(STATE_MOOD); }
static void tick_sleep()         { transition(STATE_MOOD); }
static void tick_confirm_reset() { transition(STATE_MOOD); }
