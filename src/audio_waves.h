#pragma once
// ============================================================
//  audio_waves.h  —  DeskBuddy Sound Effects
// ============================================================
//
//  Built on top of speaker.h (must be included first / via miniOS.h)
//  Each function plays a short sound effect using PWM tones.
//
//  HOW TO CALL:
//    audio_happy();       // cheerful rising tones
//    audio_sad();         // falling wah-wah
//    audio_gunshot();     // short crack + rumble
//    audio_alarm();       // urgent repeating beep
//    audio_success();     // victory jingle
//    audio_level_up();    // retro videogame chime
//    audio_error();       // descending blip
//    audio_notification();// gentle ping
//
//  ── HOW TO ADD A NEW SOUND ───────────────────────────────────
//    1. Create a function: inline void audio_mysound() { ... }
//    2. Fill notes[] and durations[] arrays.
//    3. Call spk_play_melody(notes, durations, count);
//    4. Register it in miniOS.h if it needs a mode.
//
// ============================================================

#include "speaker.h"

// ── audio_happy ──────────────────────────────────────────────
// Bright, bouncy rising melody.
inline void audio_happy() {
    const int n[] = {523, 659, 784, 1047};          // C5 E5 G5 C6
    const int d[] = {120, 120, 120, 250};
    spk_play_melody(n, d, 4);
}

// ── audio_sad ────────────────────────────────────────────────
// Descending minor notes — classic sad trombone feel.
inline void audio_sad() {
    const int n[] = {494, 440, 392, 330};            // B4 A4 G4 E4
    const int d[] = {200, 200, 250, 400};
    spk_play_melody(n, d, 4);
}

// ── audio_gunshot ────────────────────────────────────────────
// Sharp crack + low rumble.
inline void audio_gunshot() {
    // Crack: very high freq burst
    spk_tone(3000); delay(30); spk_stop(); delay(20);
    spk_tone(2000); delay(20); spk_stop(); delay(10);
    // Rumble: sweep down
    for (int f = 800; f > 80; f -= 40) {
        spk_tone(f); delay(8);
    }
    spk_stop();
}

// ── audio_alarm ──────────────────────────────────────────────
// Repeating urgent two-tone alert. Plays 6 cycles.
inline void audio_alarm() {
    for (int i = 0; i < 6; i++) {
        spk_beep(1400, 150);
        spk_stop(); delay(60);
        spk_beep(1000, 150);
        spk_stop(); delay(60);
    }
}

// ── audio_success ────────────────────────────────────────────
// Short victory fanfare.
inline void audio_success() {
    const int n[] = {523, 523, 523, 659, 784, 0, 784, 1047};
    const int d[] = {100, 100, 100, 200, 200, 80, 100, 400};
    spk_play_melody(n, d, 8);
}

// ── audio_level_up ───────────────────────────────────────────
// Retro videogame chime sweep.
inline void audio_level_up() {
    const int n[] = {262, 330, 392, 523, 659, 784, 1047};
    const int d[] = {80,  80,  80,  80,  80,  80,  300};
    spk_play_melody(n, d, 7);
}

// ── audio_error ──────────────────────────────────────────────
inline void audio_error() {
    const int n[] = {440, 370, 330};
    const int d[] = {150, 150, 400};
    spk_play_melody(n, d, 3);
}

// ── audio_notification ───────────────────────────────────────
// Soft single ping.
inline void audio_notification() {
    spk_beep(1760, 80);   // A6 — bright but short
    delay(50);
    spk_beep(1760, 40);
}

// ── audio_power_on ───────────────────────────────────────────
// Startup welcome sweep.
inline void audio_power_on() {
    const int n[] = {330, 523, 784, 1047};
    const int d[] = {100, 100, 100, 300};
    spk_play_melody(n, d, 4);
}

// ── audio_click ──────────────────────────────────────────────
// Tactile UI confirmation click.
inline void audio_click() {
    spk_beep(1200, 30);
}

// ── audio_timer_done ─────────────────────────────────────────
// Calm three-tone signal — Pomodoro/timer complete.
inline void audio_timer_done() {
    const int n[] = {784, 784, 1047};
    const int d[] = {200, 200, 500};
    spk_play_melody(n, d, 3);
}

// ── audio_reminder ───────────────────────────────────────────
// Gentle two-ping reminder.
inline void audio_reminder() {
    spk_beep(1047, 100);
    delay(100);
    spk_beep(1047, 100);
}
