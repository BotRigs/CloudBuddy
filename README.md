# CloudBuddy — ESP32-S3 Cloud DeskCompanion Bot- Powered By Ai

A tap-controlled desk robot with OLED emoji display, speaker sound effects, capacitive touch input, timers, alarms, Pomodoro, eye rest reminders, and personality modes.

---

## File Structure

```
DeskBuddy/
├── DeskBuddy.ino          ← Main sketch (open this in Arduino IDE)
└── src/
    ├── speaker.h          ← PWM speaker driver
    ├── oled.h             ← SSD1306 OLED driver
    ├── InbuiltTouch.h     ← Capacitive touch reader
    ├── audio_waves.h      ← Sound effects (happy, sad, gunshot…)
    ├── oled_emoji.h       ← Emoji bitmaps + GIF-style animations
    └── miniOS.h           ← Mode engine, timer, alarm, Pomodoro, all logic
```

---

## Wiring

| ESP32-S3 GPIO | Connected To        |
|---------------|---------------------|
| GPIO 7        | Speaker (+)         |
| GND           | Speaker (-)         |
| GPIO 4        | OLED SDA            |
| GPIO 5        | OLED SCL            |
| 3.3V          | OLED VCC            |
| GND           | OLED GND            |
| GPIO 2        | Touch pad / wire    |

> Add a 100Ω resistor in series with the speaker to protect the GPIO.

---

## Arduino IDE Setup

### Step 1 — Add ESP32 board support
1. Open **Arduino IDE**
2. Go to **File → Preferences**
3. Paste in *Additional Boards Manager URLs*:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
4. Go to **Tools → Board → Boards Manager**
5. Search **"esp32"** → install **"esp32 by Espressif Systems"**

### Step 2 — Select board and settings
| Setting          | Value                    |
|------------------|--------------------------|
| Board            | ESP32S3 Dev Module       |
| USB Mode         | Hardware CDC and OTG     |
| CPU Frequency    | 240 MHz                  |
| Flash Size       | 4MB (or your board's size)|
| Upload Speed     | 921600                   |
| Port             | COMx / /dev/ttyUSB0      |

### Step 3 — Install libraries
Go to **Tools → Manage Libraries**, search and install:
- `Adafruit SSD1306` (installs GFX too)
- `Adafruit GFX Library`

### Step 4 — Upload
1. Hold the **BOOT** button on the ESP32-S3
2. Press **RESET** once (or plug USB while holding BOOT)
3. Release BOOT
4. Click **Upload (→)** in Arduino IDE
5. After "Connecting…" appears, release buttons
6. Wait for "Done uploading"
7. Press **RESET** to start the program

> On some S3 boards with USB CDC, the port auto-resets. If upload fails, try the BOOT button method above.

---

## Tap Guide

| Taps          | Action                          |
|---------------|---------------------------------|
| 1 tap         | Action in current mode          |
| 2 taps        | Next mode →                     |
| 3 taps        | Enter / exit Settings           |
| Long press 1s | Previous mode ←                 |

---

## Mode List

| Mode # | Name      | 1-tap action               |
|--------|-----------|----------------------------|
| 0      | Clock     | Show uptime clock          |
| 1      | Timer     | Start / stop countdown     |
| 2      | Alarm     | Set / cancel alarm         |
| 3      | Pomodoro  | Start / stop work sessions |
| 4      | Eye Rest  | Toggle 20-min eye reminder |
| 5      | Happy     | Smile emoji + happy sound  |
| 6      | Cool      | Sunglasses + level-up chime|
| 7      | Gunshot   | Gun animation + crack sound|

### Settings Mode (3 taps)
- **1 tap** = increase value (+5 min for timer, +10 min for alarm)
- **2 taps** = confirm and go to next setting
- After step 2 confirm → saves and exits settings

---

## How to Add a New Sound

Open `src/audio_waves.h`, add at the bottom:

```cpp
// My new sound
inline void audio_mysound() {
    const int notes[]     = {440, 880, 1320};   // frequencies in Hz
    const int durations[] = {100, 100, 300};    // ms per note
    spk_play_melody(notes, durations, 3);
}
```

Then call `audio_mysound()` anywhere.

---

## How to Add a New Emoji

### Single-frame emoji
1. Draw 32×32 black-and-white pixel art
2. Convert with [image2cpp](https://javl.github.io/image2cpp):
   - Canvas: 32×32
   - Background: white
   - Output format: Arduino, horizontal
3. Paste the byte array into `src/oled_emoji.h`:
```cpp
const uint8_t PROGMEM emoji_robot[] = { /* paste here */ };
```
4. Add to `EmojiID` enum:
```cpp
EMOJI_ROBOT = 10,
```
5. Add a case in `oled_show_emoji()`:
```cpp
case EMOJI_ROBOT: bmp = emoji_robot; break;
```

### Animated emoji (multi-frame)
1. Make 4–8 frames, each 32×32, named `emoji_myface_f0[]` … `emoji_myface_f5[]`
2. Build a pointer array:
```cpp
const uint8_t* myface_frames[] = {
    emoji_myface_f0, emoji_myface_f1, emoji_myface_f2
};
```
3. Call from a personality function:
```cpp
inline void myface() {
    oled_animate((const uint8_t**)myface_frames, 3, 32, 32, 10, 2);
    audio_mysound();
}
```

---

## How to Add a New Mode

1. In `src/miniOS.h`, add to the `Mode` enum:
```cpp
MODE_MYMODE = 8,
```
2. Update the count:
```cpp
MODE_COUNT = 9
```
3. Add the display name:
```cpp
const char* MODE_NAMES[] = { ..., "MyMode" };
```
4. Add the tap action in `process_mode_action()`:
```cpp
case MODE_MYMODE:
    mymode_function();
    break;
```
5. Add the idle display in `miniOS_tick()`:
```cpp
case MODE_MYMODE:
    oled_show_text_big("MyMode", "tap me");
    break;
```

---

## Serial Monitor Debug

Open **Tools → Serial Monitor** at **115200 baud**. You'll see:
```
=== DeskBuddy Booting ===
[SPK] Speaker ready on pin 7
[OLED] Ready — 0.96" at 0x3C
[TOUCH] Touch ready on GPIO 2 (channel 0)
[OS] miniOS ready. Mode: Clock
=== DeskBuddy Ready ===
[TOUCH] Taps: 2
[OS] Mode → Timer
```

Self-test functions (uncomment in `setup()` to test each component):
```cpp
dock_test_speaker();   // 1s beep → confirms speaker wiring
dock_test_oled();      // "OLED OK" for 2s → confirms I2C + display
dock_test_touch();     // raw values for 5s → watch number drop when you touch
```

---

## Future: Edge Impulse ML Integration

This section is a roadmap for upgrading DeskBuddy to recognize touch gestures and sounds using a trained neural network.

### Why / What it enables
- Instead of counting taps, the model learns your unique swipe, tap, and hold patterns
- Recognize spoken commands ("hey buddy", "start timer") via the microphone
- Detect emotions from touch pressure patterns

### Phase 1 — Data collection (v2)
Add a microphone (e.g. INMP441 I2S mic) to the ESP32-S3. Log raw touch readings and audio samples to SD card or Serial, label them (happy_tap, alarm_tap, voice_start…).

### Phase 2 — Train on Edge Impulse
1. Create a free account at [edgeimpulse.com](https://edgeimpulse.com)
2. Upload your labeled CSV/WAV data
3. Create an Impulse:
   - Input: time-series (touch) or audio (spectral features)
   - Processing: Raw data or MFCC
   - Learning: Neural Network (Classification)
4. Train → Test → Deploy as **Arduino library**

### Phase 3 — Integrate into DeskBuddy
```cpp
#include <DeskBuddy_inferencing.h>   // Edge Impulse generated lib

// In process_input():
//   1. Collect touch samples into a float array
//   2. Run ei_impulse_run() to get classification
//   3. Replace tap_count routing with class label routing
```

### Phase 4 — Continuous learning
- Add new labeled samples from Serial logger
- Re-upload to Edge Impulse, retrain
- Flash new model — the rest of the code stays the same

This design was intentionally built so all mode logic is isolated in `miniOS.h` — swapping out the `process_input()` source (taps → ML class labels) requires touching only one function.

---

## Quick Reference Card

```
dock_speaker(pin, rate, bits)    Init speaker
dock_oled(size, addr, sda, scl)  Init OLED
dock_touch(pin, channel)         Init touch
dock_miniOS()                    Init everything + boot animation

spk_beep(freq, ms)               Play beep
spk_play_melody(notes, durs, n)  Play melody
audio_happy() / audio_sad()…     Play named effects

oled_show_emoji(EMOJI_HAPPY)     Show emoji
oled_animate_emoji(EMOJI_GUNSHOT) Animate emoji
oled_show_text_big("Hi", "!")    Big text

touch_read_taps()                Returns 1/2/3 or 10 (long press)
process_input(taps)              Route tap to current mode
miniOS_tick()                    Must be called every loop()
```
