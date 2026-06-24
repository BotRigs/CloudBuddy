#pragma once
// ============================================================
//  speaker.h  —  DeskBuddy PWM Speaker Driver (ESP32-S3)
// ============================================================
//
//  HOW TO WIRE:
//    Speaker (+) → GPIO pin you choose (e.g. 7)
//    Speaker (-) → GND
//    (Optional) 100Ω resistor in series protects the GPIO
//
//  HOW TO CALL:
//    dock_speaker(7, 8000, 8);          // pin 7, 8 kHz, 8-bit
//    dock_test_speaker();               // plays 1-second test beep
//    spk_beep(1000, 200);               // 1 kHz tone for 200 ms
//    spk_play_melody(notes, lens, n);   // play note array
//    spk_stop();                        // silence immediately
//
// ============================================================

#include <Arduino.h>

// ── internal state ──────────────────────────────────────────
static int   _spk_pin       = -1;
static int   _spk_freq      = 8000;
static int   _spk_resolution = 8;
static int   _spk_channel   = 0;   // LEDC channel

// ── dock_speaker ────────────────────────────────────────────
// Call once in setup().
// pin        : GPIO connected to speaker
// sample_rate: PWM base freq (4000–44100). 8000 is fine for beeps.
// bit_depth  : 8 or 10. 8 is plenty for simple tones.
inline void dock_speaker(int pin, int sample_rate = 8000, int bit_depth = 8) {
    _spk_pin        = pin;
    _spk_freq       = sample_rate;
    _spk_resolution = bit_depth;

    ledcSetup(_spk_channel, _spk_freq, _spk_resolution);
    ledcAttachPin(_spk_pin, _spk_channel);
    ledcWrite(_spk_channel, 0);   // silent at start

    Serial.println("[SPK] Speaker ready on pin " + String(pin));
}

// ── spk_tone ─────────────────────────────────────────────────
// Low-level: sets PWM frequency and half-duty (50% = loudest).
inline void spk_tone(int freq_hz) {
    if (_spk_pin < 0) return;
    ledcWriteTone(_spk_channel, freq_hz);
}

// ── spk_stop ─────────────────────────────────────────────────
inline void spk_stop() {
    if (_spk_pin < 0) return;
    ledcWriteTone(_spk_channel, 0);
    ledcWrite(_spk_channel, 0);
}

// ── spk_beep ─────────────────────────────────────────────────
// freq_hz : tone pitch (e.g. 1000 = 1 kHz, nice beep)
// duration_ms: how long to beep
inline void spk_beep(int freq_hz = 1000, int duration_ms = 200) {
    spk_tone(freq_hz);
    delay(duration_ms);
    spk_stop();
}

// ── spk_play_melody ──────────────────────────────────────────
// notes[]    : array of frequencies (0 = rest)
// durations[]: array of durations in ms (same length as notes)
// count      : number of notes
inline void spk_play_melody(const int notes[], const int durations[], int count) {
    for (int i = 0; i < count; i++) {
        if (notes[i] == 0) {
            spk_stop();
        } else {
            spk_tone(notes[i]);
        }
        delay(durations[i]);
        spk_stop();
        delay(30);  // small gap between notes
    }
}

// ── dock_test_speaker ────────────────────────────────────────
// Quick self-test. Call after dock_speaker() to confirm wiring.
inline void dock_test_speaker() {
    Serial.println("[SPK] Test: playing 1-second beep at 1 kHz...");
    spk_beep(1000, 1000);
    Serial.println("[SPK] Test done.");
}
