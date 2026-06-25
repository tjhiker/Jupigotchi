// Central pin map. Every other module references these macros.
#pragma once

// OLED (software I2C; U8g2 SW_I2C variant)
#define PIN_OLED_SDA  PIN_PB1
#define PIN_OLED_SCL  PIN_PB0

// LEDs (active-high)
#define PIN_LED_L     PIN_PA2   // left
#define PIN_LED_C     PIN_PA6   // center
#define PIN_LED_R     PIN_PA1   // right

// Capacitive touch pads
#define PIN_BTN_MODE    PIN_PA4 // BTN1, left, MODE/cycle
#define PIN_BTN_SELECT  PIN_PA5 // BTN2, right, SELECT/confirm

#define NUM_LEDS    3
#define NUM_BUTTONS 2
