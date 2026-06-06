# Jupigotchi
This project is a Tomigotchi-style play system where we will have a simple character that we will develop, feed, and train.

---
## Hardware
This is a MiniBadge Design for SAINTCON, so the platform is small and compact.  We are using the Standard MiniBadge form-factor including the following major components.
- ATTINY 1614 MicroController
	- 16KB Flash
	- 2KB SRAM
	- 256B EEPROM
- 3x Amber LED (Indicator)
- 2x Exposed Copper Pad (Capacitive Touch)
- SSD 1306 OLED Screen 64x32 LxW (I2C)
## Connections
### OLED Screen
The OLED Screen is connected via I2C to the ATTINY.
> for compatibility, lets use `_1F_` variant of the U8g2 library `U8G2_SSD1306_64X32_1F_F_SW_I2C`
- `SDA <--> PB1`
- `SCL <--> PA3`
### LEDs
LEDs are connected to the ATTINY on individual Pins
- `LED1 <--> PA2` Left-Side Placement
- `LED2 <--> PA6` Center-Top Placement
- `LED3 <--> PA1` Right-Side Placement
### Button (Capacitive Touch)
There are two connected Capacitive Touch buttons using exposed copper pads on the PCB.  These will need to use the ATTINY native touch capability, with internal PULLUP required as necessary.
- `BTN1 <--> PA4` Left-Side Placement — role: **MODE** (cycle / next)
- `BTN2 <--> PA5` Right-Side Placement — role: **SELECT** (confirm / enter)

> Navigation convention reads left-to-right: tap MODE to advance a highlight, tap SELECT to commit.

---
## Software
We will be using the following Software for Programming and Troubleshooting
- Arduino IDE
### Structure
A single Arduino sketch per build with purpose-built sub-libraries (headers) for use across several versions of the application code.  Phase 2 reuses the same headers and only adds gameplay logic.
- `jupi_pins.h` — central pin map (source of truth for PA1..PA6)
- `jupi_display.h` — U8g2 init + drawing helpers (centered text, bars, etc.)
- `jupi_leds.h` — LED on/off + named blink patterns (Hacking/Patching/Training)
- `jupi_buttons.h` — capacitive touch read, auto-baseline, debounce
- `jupi_eeprom.h` — state persistence helpers
- `jupi_anim.h` — `AnimFrame { const uint8_t* xbmp; uint16_t holdMs; }` struct
- `jupi_visuals.h` — Animation/Visual Header Library (all bitmaps in PROGMEM, see below)

> Arduino caveat: any C++ struct used in a function signature MUST live in a header file, not inside the `.ino`.  The Arduino IDE auto-generates forward declarations at the top of the sketch before user code, so a struct defined in the `.ino` is invisible to those auto-generated prototypes.  This is why `AnimFrame` lives in `jupi_anim.h` instead of next to the animation tables.

---
## Moods
The Pet should support the following Moods:
### Happy
This is the primary and default mood that will display the most.  Happiness has 20 levels.  Happy is the state if Happiness Level `>= 5`.
### Sad
This mode is the one where the Pet appears sad, and is triggered by lack of attention, training, data, or hacking. Sad is the state if Happiness Level `< 5`.

> Bored mood is intentionally NOT implemented.  An earlier design considered a "bored" intermediate state for Happiness 5–17, but it was dropped to save flash and simplify the mood selector.

---
## Interactions
Interactions are how we change the state of our pet.  Each Interaction type will be represented by a total max value of `20`

The pet should have the following interaction modes:
### Training
We will be able to Train our pet.  We will support (20) levels of Training.
- Each Training will increase Happiness value by `2`.
- Each Training will increase Training value by `4`. ()
Training never diminishes automatically, it is used up by Hacking and Patching.
### Hacking
We will be able to have the pet do Hacking.  Hacking increases happiness the fastest.  
- Hacking costs `20` Training Points. 
- Hacking Interaction will increase Happiness to `20` (Max)
- Hacking Interaction will increase Experience by `2`
Hacking consumes/costs Training Points.
### Patching
We will have an interaction called Patching.  Patching increases happiness.
- Patching costs `4` Training Points.
- Patching interaction will increase Happiness by `8`
- Patching Interaction will increase Experience by `1`
Patching consumes/costs Training Points.

---
## Experience
Experience is the goal of the Jupigotchi.  Getting to 20 Experience will make the Jupigotchi permanently happy. 
- Experience starts at `0` and climbs after Patching and Hacking Interaction.

---
## Visuals
You will need to generate multiple BITMAP images, one for each mood (Happy, Sad), and one for Hacking, and Patching.   We will base our animations on the popular "Pwnagotchi" character.

> Art commitment: ship final Pwnagotchi-style pixel art for all frames.  Frames should be reviewed and approved before being committed to the visuals header.

> NOTE: All Visuals should be stored in a separate SSD1306 Header File so that we can load different visuals without impacting core code.

> IMPORTANT: All visuals should be a reverse (inverse) with white background and black character and animations.

### Character "Juppy"
"Juppy" is short for Jupiter.  The character itself is intentionally simple and non-planetary in appearance.
- **Body**: a 34×24 squircle (rounded rectangle, corner radius `8`) centered horizontally on the 64×32 frame.  Outline is **2 px thick**, hollow interior.  No ears.
- **Eyes**: two filled "goggle" circles (radius `3`) with a single white highlight pixel for a glossy look.  A 1 px bridge connects the goggles on the Forward frame.
- **Mouth**: small 7-pixel smile (Happy default), inverted frown (Sad).
- **Sunglasses**: appear ONLY during Hacking (full-fill) and Training (interlaced fill).  All other states use the goggle eyes.
- **Background**: three single 5-pixel cross "stars" in the corners (top-left, top-right, bottom-right) — the only background elements; same on every frame.

Animations should rely on random calling of "Action" frames periodically.
### Mood Animations
Bitmaps should be **3 frames** each **Mood**.  Each Frame is **32×32** (just big enough to fit Juppy), drawn centered on the 64×32 OLED at runtime (the renderer offsets the bitmap by x=16, y=0).
- First Frame should be the Primary frame where the pet is looking forward.
- Second Frame is Action "EyeBlink" Frame (Fast Transition 250ms)
- Third Frame is Action "Look Left" frame (Slow Transition 1-2sec)

> The "Look Up" action frame was intentionally removed to save flash.  Mood loops now run Forward → Blink → Forward → Look Left → Forward, then repeat.

> 32×32 mood frame layout:
> - Squircle body shrinks to **28×22** with corner radius **7** to leave 2 px of margin inside the 32×32 frame.
> - Face center moves to `(16, 16)` (the center of the 32×32 frame).
> - Eye offset shrinks from `±6` to `±5`; eyes sit at `(11, 14)` and `(21, 14)` with radius 3 (same as 64×32).
> - The 3 background "cross stars" are dropped — no room for them in a 32×32 frame.

> Mood expression notes:
> - **Happy** uses goggle eyes + smile.  "Look Left" shifts both goggles 2 px left and flips the highlight to the opposite side.
> - **Sad** uses smaller (radius `2`) drooping goggles sitting 1 px lower, outer-eyelid droop, downturned frown.  No tear drop.
### Interaction Animations
Bitmaps should be 3 Frames for each Interaction. Each frame should be 64x32
- First Frame set should be "Hacking Animation" (Digital data exiting screen, Pet Happy with sunglasses.)
- Second Frame set should be "Patching Animation" (Digital Data flowing around pet, Pet looking left and right)
- Third Frame set should be "Training Animation" (Digital data flowing into pet, Pet sunglasses filling up (interlaced))

> Interaction animation notes:
> - **Hacking** is highly active.  Four columns of 3 px tall binary "rain" (alternating `1` and `0` glyphs) scroll downward — two columns on each side of the body.  Each of the 3 frames shifts the digit positions noticeably so the cascade reads as constant motion.  Pet wears solid-fill sunglasses with a smug grin.
> - **Patching** is subtle but animated.  The pet pans Left → Forward → Right across the 3 frames while six single-pixel "orbit" dots rotate ~20° around the body on an ellipse.  No chunky bit clusters.
> - **Training** uses outline-only sunglasses that fill via an interlaced (dotted) pattern across the 3 frames: empty → bottom-half → fully interlaced.  A few bit dots stream IN toward the body, getting closer each frame.
### Hatch Animation (REMOVED)
The hatch sequence and pre-hatch egg bounce were intentionally cut.  Reason: a multi-frame hatch animation costs ~1.3 KB of flash for an effect that plays exactly once in the device's lifetime.  On boot / first power-on the badge goes directly into the Happy primary frame with Happiness = 20.

### LED Animations
Lets create several LED blink Modes that we will use during interactions.
#### Hacking Blink Pattern
- Random Blinking pattern with 250ms delay between blinks
- Never blink the same LED twice
#### Patching Blink Pattern
- Outer-Center blink pattern with 400ms delay between blinks
#### Training Blink Pattern
- Left to right Fill pattern with 250ms delay between transition

---

## Gameplay Details
The Jupigotchi is generally simple.  You train it, and use training points to spend on Hacking and Patching to gain experience.  All the while this helps manage the Mood of the pet.  

The **Mood Mode** is the **default** mode and will be the default fallback on any menu timeout or post interaction animation.  The only exception is the Status Screen (see below)

### Happiness Level
Happiness Level is dynamic and diminishes over time.  Lets set the rate of Happiness loss to 1 level every ~10 minutes.  Happiness Level never drops below 1.
#### Happy Definition
- Happiness Level `>= 5`
#### Sad Definition
- Happiness Level `< 5`

### First Boot
On first boot the badge skips any hatching ceremony and goes straight into the Happy primary frame.
#### Initial Happiness level
- Set initial Happiness Level to 20.
### Game State
We will save the state of the game to the 256Byte EEPROM space.   Plan this state efficiently based on all of the things we need to save.  (Mostly Levels).
### Menu
We will use a Mode/Select process to navigate through a Menu of Actions:
- Action 1 - Train Pet
- Action 2 - Hack The Planet (Hacking Interaction)
- Action 3 - Patch The Things (Patching Interaction)
- Action 4 - Status Screen (defined below)
- Action 5 - Sleep (blanks the screen, pauses Happiness diminish)
- Action 6 - Reset-Pet (asks to confirm) (Resets to Hatch Mode if confirmed)
### Status Screen
The Status Screen should show the Following Elements:
- Miniature version of the Pet (non-animated) (Position Upper Left)
- Large Bold "Pet Name" (Defined at the top of the Sketch) (Hardcoded)
	- Default to "JUPPY" (expect 5 Character Name)
- Horizontal Progress Bars for:
	- Happiness 0 to 20 (2px Height) (`MOOD` Label)
	- Training 0 to 20 (2px Height) (`TRNG` Label)
	- Experience 0 to 20 (3px Height) (`EXPR` Label)
Status Screen will remain active until the `SELECT` Button is pressed after the Status Menu is displayed.   Pressing `SELECT` Returns to Pet Mood Display "Default".

---
# Project

> Recommended Arduino core: **megaTinyCore** (not DxCore — DxCore targets the AVR-DA/DB/DD/EA families and does not support the ATtiny1614).

## Phase 1 - Hardware Test Code (BYPASSED)
The original plan was a dedicated hardware-test sketch with an auto-cycling demo of LEDs / screen / buttons / EEPROM / animations.  This phase is now **bypassed** — we are going straight to Phase 2 gameplay.  The Phase 1 artifacts that remain useful and are reused by Phase 2:
- All of `tools/gen_visuals/` (the Node bitmap generator + tests + snapshots).
- The six purpose-built sub-libraries (`jupi_pins.h`, `jupi_display.h`, `jupi_leds.h`, `jupi_buttons.h`, `jupi_eeprom.h`, `jupi_anim.h`).
- The generated `jupi_visuals.h` (regenerated after the Bored/Look-Up cuts).

Phase 1 test zips (`builds/Jupigotchi_Test*.zip`) are kept as historical references for hardware bring-up, but no further iteration on the test sketch is planned.

## Phase 2 - Build the Pet and all interactions
Build the actual gameplay sketch: mood mode, menu (6 actions), status screen, hatch state machine, interaction handlers, persistent state in EEPROM, happiness decay timer.  Reuse the Phase 1 modules listed above.

### Flash budget rules (apply to ALL Phase 2 code)
1. NEVER use `snprintf` / `printf`.  Use `utoa` + manual string concatenation (`fmt_u16`, `fmt_hex8` helpers).  Saves ~1.5 KB.
2. Bitmap set is fixed:
   - **Mood frames are 32×32** (128 B each): Happy 3 + Sad 3 = 768 B
   - **Interaction frames are 64×32** (256 B each): Hacking 3 + Patching 3 + Training 3 = 2304 B
   - **Mini-Juppy** (status screen icon, 16×12): 24 B
   - **Total: ~3.1 KB**.  No Bored mood.  No Look-Up action frame on any mood.  No Hatch or egg-bounce frames.
3. Stick to the U8g2 methods already in use (`drawXBMP`, `drawStr`, `drawPixel`, `drawBox`, `drawFrame`, `drawLine`); each new method costs ~100–300 B.
4. Reach for **bitmap RLE compression** as an escape hatch if the build doesn't fit.  After the 32×32 mood crop + hatch removal we expect ~1 KB of headroom, so RLE is held in reserve, not done up front.

### Memory
Maintain `Memory/` notes throughout the project so we can iterate on the software.

# Goals
The goals of this project are:
- Make an efficient and simple Tomigotchi-style Device
- Design must fit within the constraints of FLASH/SRAM/EEPROM of the ATTINY1614