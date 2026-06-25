// btntest.ino — Capacitive touch pad diagnostic for Jupigotchi (ATtiny1614)
// ------------------------------------------------------------------------
// Self-contained test sketch (does not depend on the jupi_*.h headers).
//
// v3: charge-SHARING sense method (default). On this board the old timed-RC
// method railed: the pad charges to VCC before the ADC samples, so baseline =
// 1023 and a touch only claws it down ~30 counts against the rail. Charge
// sharing instead reads the RATIO of pad capacitance to the ADC sample/hold
// cap, so the resting value lands mid-scale (NOT railed) and a finger moves it
// by a much larger margin — no extra components needed.
//
// How charge sharing works (SENSE_CHARGE_SHARE = 1):
//   1. drive pad OUTPUT HIGH -> pad capacitance charges to VCC
//   2. analogRead(ADC_GROUND) -> dumps the ADC sample/hold cap to ~0 V
//   3. set pad INPUT (high-Z, no pullup) and analogRead it -> the pad's charge
//      redistributes into the S/H cap. A finger adds capacitance, so the shared
//      voltage RISES -> reading goes UP (so a touch shows as a NEGATIVE d here,
//      since d = baseline - raw; we detect on |d| so the sign doesn't matter).
//
// Set SENSE_CHARGE_SHARE to 0 to fall back to the original timed-RC method for
// an on-device A/B comparison.
//
// Display, per pad: r = raw ADC, b = baseline, d = signed delta. A bar shows
// |d| with a tick at the threshold; the matching LED lights when |d| >= TH.
// Footer shows peak |d| (= sensitivity) per pad and the threshold.
//
// Tuning the firmware: touch each pad normally, read its peak (pk). Set
// BTN_DEFAULT_DELTA to roughly half the typical peak.
//
// Recalibrate baselines + reset peaks: hold BOTH pads together ~1.5 s.
//
// Pin map mirrors jupi_pins.h (new board: OLED SDA on PB0).

#include <Arduino.h>
#include <U8g2lib.h>

// ---- Sense method ----
#define SENSE_CHARGE_SHARE 1   // 1 = charge sharing (recommended), 0 = timed RC

// ---- Pins (match jupi_pins.h) ----
#define PIN_OLED_SDA    PIN_PB1
#define PIN_OLED_SCL    PIN_PB0
#define PIN_BTN_MODE    PIN_PA4   // left pad
#define PIN_BTN_SELECT  PIN_PA5   // right pad
#define PIN_LED_L       PIN_PA2   // lights with MODE
#define PIN_LED_R       PIN_PA1   // lights with SELECT

// ---- Tunables (#define so they survive Arduino's auto-prototype insertion) ----
#define NUM_PADS          2
#define THRESHOLD         20    // |delta| that counts as a touch
#define BAR_MAX_DELTA     120   // full-scale of the on-screen |delta| bar
#define CAL_SAMPLES       64    // averaged readings per baseline calibration
#define PAD_CHARGE_US     20    // charge-share: time to charge pad to VCC
#define SAMPLE_CHARGE_US  2     // timed-RC: mid-charge sample point
#define OVERSAMPLE        16    // reads averaged per displayed value (noise rejection)
#define PEAK_DECAY_MS     150UL // how often peak bleeds down by 1
#define BOTH_HOLD_CAL_MS  1500UL// hold both pads this long to recalibrate

static const uint8_t PAD_PINS[NUM_PADS] = { PIN_BTN_MODE, PIN_BTN_SELECT };
static const uint8_t PAD_LEDS[NUM_PADS] = { PIN_LED_L, PIN_LED_R };
static const char     PAD_TAG[NUM_PADS] = { 'M', 'S' };

// 64x32, software I2C, full buffer (same driver as the main firmware)
static U8G2_SSD1306_64X32_1F_F_SW_I2C u8g2(U8G2_R0, PIN_OLED_SCL, PIN_OLED_SDA, U8X8_PIN_NONE);

struct Pad {
  uint16_t baseline;
  uint16_t raw;
  int16_t  delta;     // baseline - raw (signed: shows touch direction)
  int16_t  peak;      // peak |delta| seen (decays slowly)
  bool     pressed;   // |delta| >= THRESHOLD
};
static Pad pad[NUM_PADS];

static uint32_t g_lastPeakDecayMs = 0;
static uint32_t g_bothHeldStartMs = 0;
static uint32_t g_calFlashUntilMs = 0;

// One capacitance sample of a pad.
static uint16_t sample_once(uint8_t pin) {
#if SENSE_CHARGE_SHARE
  pinMode(pin, OUTPUT);
  digitalWrite(pin, HIGH);            // charge pad cap to VCC
  delayMicroseconds(PAD_CHARGE_US);
  (void)analogRead(ADC_GROUND);       // dump ADC sample/hold cap to ~0 V
  pinMode(pin, INPUT);                // release pad: high-Z, NO pullup (holds charge)
  return analogRead(pin);             // charge shares Cpad<->Csh; finger raises reading
#else
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
  delayMicroseconds(10);
  pinMode(pin, INPUT_PULLUP);
  delayMicroseconds(SAMPLE_CHARGE_US);
  return analogRead(pin);
#endif
}

// Averaged sample — averaging cuts mains-hum noise so small swings are usable.
static uint16_t sample_pad(uint8_t pin, uint8_t n) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < n; i++) sum += sample_once(pin);
  return (uint16_t)(sum / n);
}

static void calibrate() {
  for (uint8_t i = 0; i < NUM_PADS; i++) {
    uint32_t sum = 0;
    for (uint16_t s = 0; s < CAL_SAMPLES; s++) sum += sample_once(PAD_PINS[i]);
    pad[i].baseline = (uint16_t)(sum / CAL_SAMPLES);
    pad[i].peak     = 0;
    pad[i].pressed  = false;
  }
  g_calFlashUntilMs = millis() + 600;
}

void setup() {
  u8g2.begin();
  u8g2.setFont(u8g2_font_4x6_tr);
  pinMode(PIN_LED_L, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT);
  digitalWrite(PIN_LED_L, LOW);
  digitalWrite(PIN_LED_R, LOW);
  calibrate();
}

static int16_t iabs16(int16_t v) { return v < 0 ? (int16_t)-v : v; }

// Bar of |delta| at y, with a vertical tick at the threshold.
static void draw_bar(uint8_t y, int16_t adelta) {
  u8g2.drawFrame(0, y, 64, 5);
  int tickX = 1 + (int)THRESHOLD * 62 / BAR_MAX_DELTA;
  if (tickX > 62) tickX = 62;
  u8g2.drawVLine(tickX, y + 1, 3);
  int fill = (int)adelta * 62 / BAR_MAX_DELTA;
  if (fill < 0) fill = 0;
  if (fill > 62) fill = 62;
  if (fill > 0) u8g2.drawBox(1, y + 1, fill, 3);
}

void loop() {
  uint32_t now = millis();

  // ---- sample both pads ----
  for (uint8_t i = 0; i < NUM_PADS; i++) {
    pad[i].raw     = sample_pad(PAD_PINS[i], OVERSAMPLE);
    pad[i].delta   = (int16_t)pad[i].baseline - (int16_t)pad[i].raw;
    int16_t mag    = iabs16(pad[i].delta);
    pad[i].pressed = mag >= (int16_t)THRESHOLD;
    if (mag > pad[i].peak) pad[i].peak = mag;
    digitalWrite(PAD_LEDS[i], pad[i].pressed ? HIGH : LOW);
  }

  // ---- peak slow decay (never below current magnitude) ----
  if (now - g_lastPeakDecayMs >= PEAK_DECAY_MS) {
    g_lastPeakDecayMs = now;
    for (uint8_t i = 0; i < NUM_PADS; i++) {
      int16_t mag = iabs16(pad[i].delta);
      if (pad[i].peak > mag && pad[i].peak > 0) pad[i].peak--;
    }
  }

  // ---- both-held recalibration gesture ----
  if (pad[0].pressed && pad[1].pressed) {
    if (g_bothHeldStartMs == 0) g_bothHeldStartMs = now;
    else if (now - g_bothHeldStartMs >= BOTH_HOLD_CAL_MS) {
      calibrate();
      g_bothHeldStartMs = 0;
    }
  } else {
    g_bothHeldStartMs = 0;
  }

  // ---- render ----
  char line[20];
  u8g2.clearBuffer();

  // MODE: numbers + bar (top)
  snprintf(line, sizeof(line), "%c r%u b%u d%+d", PAD_TAG[0], pad[0].raw, pad[0].baseline, pad[0].delta);
  u8g2.drawStr(0, 6, line);
  draw_bar(8, iabs16(pad[0].delta));

  // SELECT: numbers + bar (middle)
  snprintf(line, sizeof(line), "%c r%u b%u d%+d", PAD_TAG[1], pad[1].raw, pad[1].baseline, pad[1].delta);
  u8g2.drawStr(0, 19, line);
  draw_bar(21, iabs16(pad[1].delta));

  // Footer: peaks (sensitivity) + threshold, or CAL flash
  if (now < g_calFlashUntilMs) {
    u8g2.drawStr(0, 31, "** CALIBRATED **");
  } else {
    snprintf(line, sizeof(line), "pk%+d %+d TH%u", pad[0].peak, pad[1].peak, THRESHOLD);
    u8g2.drawStr(0, 31, line);
  }

  u8g2.sendBuffer();
}
