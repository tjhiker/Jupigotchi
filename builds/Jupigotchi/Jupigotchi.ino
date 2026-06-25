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

// Menu-state globals are referenced by transition() below, so declare early.
static uint8_t  g_menuIdx          = 0;
static uint32_t g_menuLastInputMs  = 0;

static void tick_mood();
static void tick_menu();
static void tick_interaction();
static void tick_need_trng();
static void tick_status();
static void tick_sleep();
static void tick_confirm_reset();

// ---- Mood animation state (used in setup() + tick_mood()) ----

// Idle mood actions: hold the base frame, then occasionally blink (any mood,
// eye overlay) or bounce (Happy only — swaps in the dedicated bounce frame).
constexpr uint8_t MOOD_ACT_NONE   = 0;
constexpr uint8_t MOOD_ACT_BLINK  = 1;
constexpr uint8_t MOOD_ACT_BOUNCE = 2;

struct MoodAnim {
  uint8_t  action;
  uint32_t nextActionMs;
  uint32_t actionEndMs;
};
static MoodAnim g_mood;
static MoodId   g_lastMood = MOOD_HAPPY;

static void mood_roll_next_action(uint32_t nowMs) {
  g_mood.nextActionMs = nowMs + 4000UL + (uint32_t)lrand_range(6000);
}

static void mood_start_action(uint32_t nowMs, MoodId mood) {
  // ~30% bounce when Happy; everything else (and all other moods) blinks.
  if (mood == MOOD_HAPPY && lrand_range(10) >= 7) {
    g_mood.action      = MOOD_ACT_BOUNCE;
    g_mood.actionEndMs = nowMs + 600;
  } else {
    g_mood.action      = MOOD_ACT_BLINK;
    g_mood.actionEndMs = nowMs + 250;
  }
}

static void mood_reset_to_forward(uint32_t nowMs) {
  g_mood.action      = MOOD_ACT_NONE;
  g_mood.actionEndMs = 0;
  mood_roll_next_action(nowMs);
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

  lseed((uint16_t)analogRead(PIN_BTN_MODE));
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

// g_menuIdx and g_menuLastInputMs are hoisted to the top of the file
// (above transition()).  Only g_needAmount lives here.
static uint8_t  g_needAmount      = 0;

// Forward declarations for state transitions used by tick_menu.
// Real implementations land in Tasks 14 and 17; provide minimal stubs here so
// the file still compiles.
static void start_interaction(uint8_t kind);
static void enter_sleep();

constexpr uint8_t INTER_TRAIN = 0;
constexpr uint8_t INTER_HACK  = 1;
constexpr uint8_t INTER_PATCH = 2;

struct InterAnim {
  uint8_t  kind;
  uint8_t  cyclesLeft;
  uint8_t  frame;
  uint32_t frameUntilMs;
  uint8_t  ledStep;
  uint8_t  ledPrev;
};
static InterAnim g_inter;

static const uint8_t* inter_frame_ptr(uint8_t kind, uint8_t idx) {
  const uint8_t* const* table;
  switch (kind) {
    case INTER_HACK:  table = hack_frames;  break;
    case INTER_PATCH: table = patch_frames; break;
    default:          table = train_frames; break;
  }
  return (const uint8_t*)pgm_read_ptr(&table[idx]);
}

static uint16_t inter_frame_hold_ms(uint8_t kind) {
  return (kind == INTER_HACK) ? 250 : 400;
}

// inter_step_leds inlined into call sites below.
// state_locked_happy() check dropped — add_experience already caps at 20 so
// experience never overflows, and happiness is bumped only by interactions
// which all clamp at 20 anyway.

static void inter_apply_state_changes(uint8_t kind) {
  switch (kind) {
    case INTER_TRAIN:
      state_add_happiness(2);
      state_add_training(4);
      break;
    case INTER_HACK:
      g_state.happiness = 20;
      state_add_experience(2);
      state_sub_training(20);
      break;
    case INTER_PATCH:
      state_add_happiness(8);
      state_add_experience(1);
      state_sub_training(4);
      break;
  }
}

static void start_interaction(uint8_t kind) {
  g_inter.kind         = kind;
  g_inter.cyclesLeft   = 4;
  g_inter.frame        = 0;
  g_inter.frameUntilMs = millis() + inter_frame_hold_ms(kind);
  g_inter.ledStep      = 0;
  g_inter.ledPrev      = 255;
  switch (kind) {
    case INTER_TRAIN: leds_pattern_training_step(0); break;
    case INTER_PATCH: leds_pattern_patching_step(0); break;
    case INTER_HACK:  leds_pattern_hacking_step(&g_inter.ledPrev); break;
  }
  transition(STATE_INTERACTION);
}
static void enter_sleep() {
  state_save();
  display_clear();
  display_send();
  leds_all_off();
  transition(STATE_SLEEP);
}

// ---- Stub tick implementations (replaced in Tasks 12–18) ----

static void tick_mood() {
  uint32_t now = millis();

  MoodId cur = state_current_mood();
  if (cur != g_lastMood) {
    g_lastMood = cur;
    mood_reset_to_forward(now);
  }

  if (g_mood.action == MOOD_ACT_NONE) {
    if (now >= g_mood.nextActionMs) mood_start_action(now, cur);
  } else {
    if (now >= g_mood.actionEndMs) mood_reset_to_forward(now);
  }

  display_clear();
  const uint8_t* base = (g_mood.action == MOOD_ACT_BOUNCE)
      ? bounce_frame
      : (const uint8_t*)pgm_read_ptr(&mood_frames[cur]);
  draw_frame64(base);
  if (g_mood.action == MOOD_ACT_BLINK) {
    // Moods are inverted (lit field): fill the eye box lit, then stamp the
    // blink arcs dark so the eyes read as closed.
    u8g2.setDrawColor(1);
    u8g2.drawBox(BLINK_X, BLINK_Y, BLINK_W, BLINK_H);
    u8g2.setDrawColor(0);
    u8g2.drawXBMP(BLINK_X, BLINK_Y, BLINK_W, BLINK_H, blink_bits);
    u8g2.setDrawColor(1);
  }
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

  display_clear();
  // Action name in big 6x10 bold font, centered
  uint8_t w = big_text_width(name);
  uint8_t x = (w < 64) ? (64 - w) / 2 : 0;
  draw_big_text(x, 8, name);
  // Page indicator in small default font
  char page[6];
  page[0] = '1' + g_menuIdx;
  page[1] = '/';
  page[2] = '6';
  page[3] = 0;
  draw_centered_text(28, page);
  display_send();
}
static void tick_interaction() {
  uint32_t now = millis();

  if (now >= g_inter.frameUntilMs) {
    g_inter.frame++;
    g_inter.ledStep++;
    if (g_inter.frame >= 3) {
      g_inter.frame = 0;
      g_inter.cyclesLeft--;
      if (g_inter.cyclesLeft == 0) {
        leds_all_off();
        inter_apply_state_changes(g_inter.kind);
        state_save();
        transition(STATE_MOOD);
        return;
      }
    }
    g_inter.frameUntilMs = now + inter_frame_hold_ms(g_inter.kind);
    switch (g_inter.kind) {
      case INTER_TRAIN: leds_pattern_training_step(g_inter.ledStep); break;
      case INTER_PATCH: leds_pattern_patching_step(g_inter.ledStep); break;
      case INTER_HACK:  leds_pattern_hacking_step(&g_inter.ledPrev); break;
    }
  }

  display_clear();
  draw_frame64(inter_frame_ptr(g_inter.kind, g_inter.frame));
  display_send();
}
constexpr uint32_t NEED_TRNG_DURATION_MS = 1500;

static void tick_need_trng() {
  display_clear();
  char line[12];
  strcpy(line, "NEED ");
  fmt_u16(line + 5, g_needAmount);
  draw_centered_text(16, line);
  display_send();

  if (state_elapsed() >= NEED_TRNG_DURATION_MS) {
    // Return to menu WITHOUT resetting g_menuIdx (preserve user's position).
    g_appState = STATE_MENU;
    g_stateEntryMs = millis();
    g_menuLastInputMs = millis();
  }
}

// Fill one bar inside the Status card's outline.  Inner region (from the art):
// x=21, width 41, height 3.  Bars at y=15 (MOOD), 21 (EXP), 27 (SKILL).
static void status_fill(uint8_t y, uint8_t value) {
  if (value > 20) value = 20;
  uint8_t fill = (uint8_t)(((uint16_t)41 * value + 10) / 20);
  if (fill) u8g2.drawBox(21, y, fill, 3);
}

static void tick_status() {
  display_clear();
  draw_frame64(status_card);
  status_fill(15, g_state.happiness);   // MOOD
  status_fill(21, g_state.experience);  // EXP
  status_fill(27, g_state.training);    // SKILL
  display_send();

  if (buttons_pressed(BTN_IDX_SELECT)) { transition(STATE_MOOD); return; }
  if (state_elapsed() > 10000) { transition(STATE_MOOD); return; }
}

static void tick_sleep() {
  if (buttons_pressed(BTN_IDX_MODE) || buttons_pressed(BTN_IDX_SELECT)) {
    transition(STATE_MOOD);
    g_state.lastDecayMs = millis();
  }
}

static uint8_t g_resetChoice = 0;

static void tick_confirm_reset() {
  uint32_t now = millis();

  if (state_elapsed() < 50) g_resetChoice = 0;

  if (buttons_pressed(BTN_IDX_MODE)) {
    g_resetChoice ^= 1;
    g_stateEntryMs = now;
  }
  if (buttons_pressed(BTN_IDX_SELECT)) {
    if (g_resetChoice == 1) {
      state_reset_initial();
      state_save();
    }
    transition(STATE_MOOD);
    return;
  }
  if (state_elapsed() > 10000) { transition(STATE_MOOD); return; }

  display_clear();
  draw_centered_text(8, "RESET PET?");
  if (g_resetChoice == 0) {
    u8g2.drawStr(4,  24, "> NO <");
    u8g2.drawStr(40, 24, "YES");
  } else {
    u8g2.drawStr(4,  24, "NO");
    u8g2.drawStr(32, 24, "> YES <");
  }
  display_send();
}
