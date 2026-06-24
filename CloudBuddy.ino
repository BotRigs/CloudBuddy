// ============================================================
//  DeskBuddy.ino  —  Main Sketch (ESP32-S3)
// ============================================================
//
//  ── LIBRARY DEPENDENCIES (install via Arduino Library Manager) ──
//    • Adafruit SSD1306        (search: "SSD1306 Adafruit")
//    • Adafruit GFX Library    (search: "Adafruit GFX")
//    Both install together when you install SSD1306.
//
//  ── BOARD SETUP ─────────────────────────────────────────────
//    1. Install ESP32 boards:
//         Arduino IDE → Preferences → Additional Board Manager URLs:
//         https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
//    2. Board Manager → search "ESP32" → install "esp32 by Espressif"
//    3. Select: Tools → Board → ESP32S3 Dev Module
//    4. Tools → USB Mode → Hardware CDC and OTG
//    5. Tools → Upload Speed → 921600
//
//  ── WIRING SUMMARY ──────────────────────────────────────────
//    Speaker:  GPIO 7  → Speaker (+)   │  GND → Speaker (-)
//    OLED SDA: GPIO 4                  │  OLED SCL: GPIO 5
//    OLED VCC: 3.3 V                   │  OLED GND: GND
//    Touch:    GPIO 2  (any metal pad / wire)
//
//  ── TAP GUIDE ───────────────────────────────────────────────
//    1 tap   → action in current mode (start/stop timer, play sound…)
//    2 taps  → next mode
//    3 taps  → enter/exit Settings
//    Hold 1s → previous mode
//
// ============================================================

#include "src/speaker.h"      // PWM speaker driver
#include "src/oled.h"         // SSD1306 OLED driver
#include "src/InbuiltTouch.h" // Capacitive touch reader
#include "src/audio_waves.h"  // Sound effects (happy, gunshot…)
#include "src/oled_emoji.h"   // Emoji bitmaps + animations
#include "src/miniOS.h"       // Mode engine, timer, alarm, all logic

// ── PIN DEFINITIONS ──────────────────────────────────────────
#define PIN_SPEAKER   7    // Speaker positive wire
#define PIN_OLED_SDA  4    // I2C data
#define PIN_OLED_SCL  5    // I2C clock
#define PIN_TOUCH     1    // Capacitive touch GPIO (any T-capable pin)
#define TOUCH_CHANNEL 2    // Touch channel matching the pin (T0 = GPIO1 on S3)
                           // For GPIO2 = T1, GPIO3 = T2… check your S3 pinout sheet

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== DeskBuddy Booting ===");
    //code change test................
    // ── 1. Init speaker ──────────────────────────────────────
    // dock_speaker(pin, sample_rate, bit_depth)
    dock_speaker(PIN_SPEAKER, 8000, 8);

    // ── 2. Init OLED ─────────────────────────────────────────
    // dock_oled(size_inch, i2c_address, sda, scl)
    dock_oled(0.96, 0x3C, PIN_OLED_SDA, PIN_OLED_SCL);

    // ── 3. Init touch ─────────────────────────────────────────
    // dock_touch(gpio_pin, touch_channel)
    dock_touch(PIN_TOUCH, TOUCH_CHANNEL);

    // ── 4. Init miniOS (runs boot sequence + happy animation) ─
    dock_miniOS();

    // ── OPTIONAL: Self-tests (uncomment one at a time to verify wiring)
    // dock_test_speaker();   // plays 1-second beep, logs to Serial
    // dock_test_oled();      // shows "OLED OK" for 2 seconds
    dock_test_touch();     // prints raw values for 5 seconds

    Serial.println("=== DeskBuddy Ready ===");
}

void loop() {
    // ── Background: timers, alarms, eye rest, display update ──
    miniOS_tick();

    // ── Check for touch input ─────────────────────────────────
    if (touch_is_active()) {
        int taps = touch_read_taps();   // blocks briefly to count taps
        if (taps > 0) {
            process_input(taps);        // route to mode logic
        }
    }

    // Small delay prevents display flicker from updating too fast.
    // Keep this 50–100 ms for smooth operation.
    delay(50);
}
