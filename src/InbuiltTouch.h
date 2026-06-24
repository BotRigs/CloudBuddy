#pragma once
// ============================================================
//  InbuiltTouch.h  —  DeskBuddy Capacitive Touch (ESP32-S3)
// ============================================================
//
//  ESP32-S3 has up to 14 capacitive touch-capable pins.
//  No external component needed — just a wire or pad.
//
//  HOW TO WIRE:
//    Attach a small metal pad / wire to the chosen GPIO.
//    Touch pins on ESP32-S3: GPIO 1–14 (T0–T13)
//
//  HOW TO CALL:
//    dock_touch(2, 0);              // GPIO 2, touch channel 0
//    dock_test_touch();             // prints raw readings to Serial
//    int t = touch_read_taps();     // returns 0,1,2,3 taps detected
//    bool touched = touch_is_active(); // true if finger is detected
//
//  TAP DETECTION LOGIC:
//    Single tap  → 1
//    Double tap  → 2
//    Triple tap  → 3  (used for Settings mode)
//    Long press  → 10 (hold 1 s+)
//
// ============================================================

#include <Arduino.h>

// ── tunables ─────────────────────────────────────────────────
#define TOUCH_THRESHOLD   30000  // below this raw value = touched
#define TAP_WINDOW_MS       400    // ms to wait for more taps after first
#define DEBOUNCE_MS          50    // ignore noise shorter than this
#define LONG_PRESS_MS      1000    // hold this long = long-press

static int  _touch_pin     = -1;
static int  _touch_channel =  0;

// ── dock_touch ───────────────────────────────────────────────
inline void dock_touch(int gpio_pin, int touch_channel) {
    _touch_pin     = gpio_pin;
    _touch_channel = touch_channel;
    // No pinMode needed for capacitive touch
    Serial.println("[TOUCH] Touch ready on GPIO " + String(gpio_pin)
                   + " (channel " + String(touch_channel) + ")");
}

// ── touch_raw ────────────────────────────────────────────────
// Returns raw capacitive reading. Lower = more touch.
inline uint16_t touch_raw() {
    if (_touch_pin < 0) return 9999;
    return touchRead(_touch_pin);
}

// ── touch_is_active ──────────────────────────────────────────
inline bool touch_is_active() {
    return touch_raw() > TOUCH_THRESHOLD;
}

// ── touch_read_taps ──────────────────────────────────────────
// Blocking tap counter. Call in loop() when you detect first touch.
// Returns: 1, 2, 3 = tap count  |  10 = long press  |  0 = nothing
inline int touch_read_taps() {
    if (!touch_is_active()) return 0;

    // ── wait for finger to lift (debounce) ───────────────────
    unsigned long touch_start = millis();
    while (touch_is_active()) {
        delay(10);
        if (millis() - touch_start > LONG_PRESS_MS) {
            // Long press detected — wait for release
            while (touch_is_active()) delay(10);
            Serial.println("[TOUCH] Long press");
            return 10;
        }
    }
    delay(DEBOUNCE_MS);

    // ── count additional taps within window ──────────────────
    int taps = 1;
    unsigned long window_start = millis();

    while (millis() - window_start < TAP_WINDOW_MS) {
        if (touch_is_active()) {
            taps++;
            while (touch_is_active()) delay(10);   // wait release
            delay(DEBOUNCE_MS);
            window_start = millis();               // reset window
            if (taps >= 3) break;                  // max taps = 3
        }
        delay(5);
    }

    Serial.println("[TOUCH] Taps: " + String(taps));
    return taps;
}

// ── dock_test_touch ──────────────────────────────────────────
// Print raw touch values to Serial for 5 seconds. 
// Watch the number drop when you touch the pad.
inline void dock_test_touch() {
    Serial.println("[TOUCH] Test: printing raw values for 5 s (touch the pad)...");
    unsigned long end = millis() + 5000;
    while (millis() < end) {
        Serial.println("  raw = " + String(touch_raw())
                       + (touch_is_active() ? "  << TOUCHED" : ""));
        delay(100);
    }
    Serial.println("[TOUCH] Test done.");
}
