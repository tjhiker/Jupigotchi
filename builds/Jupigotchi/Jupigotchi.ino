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
  g_mood.nextActionMs = nowMs + 4000UL + (uint32_t)lrand_range(6000);
}

static void mood_start_action(uint32_t nowMs) {
  if (lrand_range(10) < 7) {
    g_mood.currentFrame = MOOD_FRAME_BLINK;
    g_mood.actionEndMs  = nowMs + 250;
  } else {
    g_mood.currentFrame = MOOD_FRAME_LOOK_LEFT;
    g_mood.actionEndMs  = nowMs + 1000UL + (uint32_t)lrand_range(1000);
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
  switch (kind) {
    case INTER_TRAIN: return train_frames[idx];
    case INTER_HACK:  return hack_frames[idx];
    case INTER_PATCH: return patch_frames[idx];
  }
  return train_frames[idx];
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
  g_inter.cyclesLeft   = 2;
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
  u8g2.drawXBMP(0, 0, INTERACTION_FRAME_W, INTERACTION_FRAME_H,
                inter_frame_ptr(g_inter.kind, g_inter.frame));
  display_send();
}
constexpr uint32_t NEED_TRNG_DURATION_MS = 1500;

static void tick_need_trng() {
  display_clear();
  char line[12];
  strcpy(line, "NEED ");
  fmt_u16(line + 5, g_needAmount);
  uint8_t w = big_text_width(line);
  uint8_t x = (w < 64) ? (64 - w) / 2 : 0;
  draw_big_text(x, 11, line);   // y=11..20, vertically centered on 32-tall screen
  display_send();

  if (state_elapsed() >= NEED_TRNG_DURATION_MS) {
    // Return to menu WITHOUT resetting g_menuIdx (preserve user's position).
    g_appState = STATE_MENU;
    g_stateEntryMs = millis();
    g_menuLastInputMs = millis();
  }
}

static void status_draw_bar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t value, uint8_t maxValue) {
  u8g2.drawFrame(x, y, w, h);
  if (value > maxValue) value = maxValue;
  uint8_t fill = (uint16_t)(w - 2) * value / maxValue;
  if (fill > 0) u8g2.drawBox(x + 1, y + 1, fill, h - 2);
}

static void tick_status() {
  display_clear();
  u8g2.drawXBMP(0, 0, MINI_JUPPY_W, MINI_JUPPY_H, mini_juppy);
  u8g2.drawStr(20, 9, "JUPPY");
  draw_tiny_text(0, 14, "MOOD");
  status_draw_bar(18, 15, 46, 2, g_state.happiness, 20);
  draw_tiny_text(0, 20, "TRNG");
  status_draw_bar(18, 21, 46, 2, g_state.training, 20);
  draw_tiny_text(0, 26, "EXPR");
  status_draw_bar(18, 27, 46, 3, g_state.experience, 20);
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
