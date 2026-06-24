#pragma once
// ============================================================
//  oled.h  —  DeskBuddy OLED Display Driver (SSD1306, 0.96")
// ============================================================
//
//  REQUIRES (install via Arduino Library Manager):
//    • Adafruit SSD1306
//    • Adafruit GFX Library
//
//  HOW TO WIRE (I2C):
//    OLED VCC  → 3.3 V
//    OLED GND  → GND
//    OLED SDA  → GPIO 4  (or your chosen pin)
//    OLED SCL  → GPIO 5  (or your chosen pin)
//
//  HOW TO CALL:
//    dock_oled(0.96, 0x3C, 4, 5);     // size, I2C address, SDA, SCL
//    dock_test_oled();                 // shows "OLED OK" for 2 s
//    oled_clear();
//    oled_print("Hello!", 0, 0, 2);   // text, x, y, textSize
//    oled_center_text("Hi", 20, 2);   // centered text at y=20, size 2
//    oled_draw_bitmap(bmp, w, h, x, y); // raw 1-bit bitmap
//
// ============================================================

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ── display dimensions (0.96" SSD1306 is always 128×64) ─────
#define OLED_W  128
#define OLED_H   64

static Adafruit_SSD1306* _display = nullptr;
static bool _oled_ok = false;

// ── dock_oled ────────────────────────────────────────────────
// Call once in setup().
// size_inch : pass 0.96 (only used for documentation here)
// i2c_addr  : usually 0x3C
// sda_pin   : I2C data pin
// scl_pin   : I2C clock pin
inline void dock_oled(float size_inch, uint8_t i2c_addr, int sda_pin, int scl_pin) {
    Wire.begin(sda_pin, scl_pin);

    if (_display) { delete _display; }
    _display = new Adafruit_SSD1306(OLED_W, OLED_H, &Wire, -1);

    if (!_display->begin(SSD1306_SWITCHCAPVCC, i2c_addr)) {
        Serial.println("[OLED] ERROR: display not found at 0x" + String(i2c_addr, HEX));
        _oled_ok = false;
        return;
    }
    _display->clearDisplay();
    _display->display();
    _oled_ok = true;
    Serial.println("[OLED] Ready — " + String(size_inch) + "\" at 0x" + String(i2c_addr, HEX));
}

// ── oled_clear ───────────────────────────────────────────────
inline void oled_clear() {
    if (!_oled_ok) return;
    _display->clearDisplay();
    _display->display();
}

// ── oled_print ───────────────────────────────────────────────
// text : what to show
// x, y : pixel position (top-left of text)
// size  : 1 = tiny (6×8 px/char), 2 = medium, 3 = large
inline void oled_print(const char* text, int x = 0, int y = 0, int size = 1) {
    if (!_oled_ok) return;
    _display->setTextSize(size);
    _display->setTextColor(SSD1306_WHITE);
    _display->setCursor(x, y);
    _display->print(text);
    _display->display();
}

// ── oled_center_text ─────────────────────────────────────────
// Calculates x so text is horizontally centered.
inline void oled_center_text(const char* text, int y = 28, int size = 1) {
    if (!_oled_ok) return;
    int16_t x1, y1; uint16_t w, h;
    _display->setTextSize(size);
    _display->getTextBounds(text, 0, y, &x1, &y1, &w, &h);
    int cx = (OLED_W - w) / 2;
    _display->clearDisplay();
    oled_print(text, cx, y, size);
}

// ── oled_draw_bitmap ─────────────────────────────────────────
// Draw a raw PROGMEM 1-bit bitmap (use LCD Image Converter to generate).
// bitmap : pointer to byte array (PROGMEM)
// w, h   : bitmap pixel dimensions
// x, y   : top-left corner on screen
inline void oled_draw_bitmap(const uint8_t* bitmap, int w, int h, int x = 0, int y = 0) {
    if (!_oled_ok) return;
    _display->clearDisplay();
    _display->drawBitmap(x, y, bitmap, w, h, SSD1306_WHITE);
    _display->display();
}

// ── oled_animate ─────────────────────────────────────────────
// Cycles through an array of frames like a GIF.
// frames[]   : array of bitmap pointers
// frame_count: how many frames
// w, h       : frame pixel size
// fps        : frames per second (1–30)
// loops      : how many times to repeat (0 = forever until interrupted)
inline void oled_animate(const uint8_t** frames, int frame_count, int w, int h, int fps = 10, int loops = 3) {
    if (!_oled_ok) return;
    int frame_ms = 1000 / fps;
    int total = (loops == 0) ? 9999 : loops;
    for (int l = 0; l < total; l++) {
        for (int f = 0; f < frame_count; f++) {
            oled_draw_bitmap(frames[f], w, h);
            delay(frame_ms);
        }
    }
}

// ── dock_test_oled ───────────────────────────────────────────
inline void dock_test_oled() {
    Serial.println("[OLED] Test: displaying 'OLED OK' for 2 seconds...");
    oled_center_text("OLED OK", 24, 2);
    delay(2000);
    oled_clear();
    Serial.println("[OLED] Test done.");
}

// ── oled_raw ─────────────────────────────────────────────────
// Returns raw display pointer if you need advanced Adafruit GFX calls.
inline Adafruit_SSD1306* oled_raw() { return _display; }
