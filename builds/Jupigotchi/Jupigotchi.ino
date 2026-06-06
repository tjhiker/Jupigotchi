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
  display_clear();
  draw_centered_text(12, "MOOD STUB");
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
