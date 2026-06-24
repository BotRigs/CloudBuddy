#pragma once
// ============================================================
//  miniOS.h  —  DeskBuddy Mode Engine + All Features
// ============================================================
//
//  This is the brain of DeskBuddy. It handles:
//    • Mode switching (8 modes, tap to cycle)
//    • Settings mode (3-tap to enter)
//    • Timer / Alarm / Pomodoro / Eye Rest / Reminder / Clock
//    • All personality functions (happy, sad, gunshot, cool…)
//    • Easy upgrade path — add modes, sounds, emojis at the bottom
//
//  HOW TO CALL:
//    dock_miniOS();          // call in setup() after all dock_ calls
//    miniOS_tick();          // call every loop() iteration
//    process_input(taps);    // call when touch fires
//
//  ── MODE LIST (cycle with 1 tap) ─────────────────────────────
//    0 → Clock face
//    1 → Timer (countdown)
//    2 → Alarm
//    3 → Pomodoro
//    4 → Eye Rest reminder
//    5 → Happy mood
//    6 → Cool mood
//    7 → Gunshot effect
//    ── ADD MORE at the bottom following the pattern ──
//
// ============================================================

#include <Arduino.h>
#include "oled.h"
#include "oled_emoji.h"
#include "audio_waves.h"

// ── Mode IDs ─────────────────────────────────────────────────
typedef enum {
    MODE_CLOCK       = 0,
    MODE_TIMER       = 1,
    MODE_ALARM       = 2,
    MODE_POMODORO    = 3,
    MODE_EYEREST     = 4,
    MODE_HAPPY       = 5,
    MODE_COOL        = 6,
    MODE_GUNSHOT     = 7,
    // ── ADD NEW MODES HERE ────────────────────────────────────
    // MODE_MYMODE   = 8,    // then add case in process_mode_action()
    MODE_COUNT       = 8    // ← update this when you add modes
} Mode;

// ── Mode names (shown on OLED when switching) ────────────────
const char* MODE_NAMES[] = {
    "Clock",
    "Timer",
    "Alarm",
    "Pomodoro",
    "Eye Rest",
    "Happy :)",
    "Cool :D",
    "BANG!",
    // "MyMode",   ← add matching name here
};

// ── internal state ───────────────────────────────────────────
static Mode    _current_mode      = MODE_CLOCK;
static bool    _settings_mode     = false;
static uint32_t _mode_show_until  = 0;    // when to stop showing mode name

// Timer state
static bool    _timer_running     = false;
static uint32_t _timer_end_ms     = 0;
static uint32_t _timer_duration_ms= 25UL * 60 * 1000; // default 25 min

// Pomodoro state
static int     _pomo_session      = 0;    // 0-3 = work, then break
static bool    _pomo_on_break     = false;
#define POMO_WORK_MS   (25UL * 60 * 1000)
#define POMO_BREAK_MS  (5UL  * 60 * 1000)

// Eye rest state
static uint32_t _eyerest_next_ms  = 0;
#define EYEREST_INTERVAL_MS  (20UL * 60 * 1000)  // every 20 min

// Alarm (simple offset from now, set via settings)
static bool    _alarm_set         = false;
static uint32_t _alarm_fire_ms    = 0;

// Settings sub-mode
static int     _settings_step     = 0;


// ============================================================
//  PERSONALITY FUNCTIONS
//  Called directly from modes or from process_input().
//  Each shows an emoji AND plays a sound — easy to read.
// ============================================================

// ── happy ────────────────────────────────────────────────────
// Smile face + cheerful melody.
inline void happy() {
    oled_show_emoji(EMOJI_HAPPY);
    audio_happy();
    delay(1000);
}

// ── sad ──────────────────────────────────────────────────────
inline void sad() {
    oled_show_emoji(EMOJI_SAD);
    audio_sad();
    delay(1000);
}

// ── surprised ────────────────────────────────────────────────
inline void surprised() {
    oled_show_emoji(EMOJI_SURPRISED);
    spk_beep(2000, 50);
    delay(800);
}

// ── cool ─────────────────────────────────────────────────────
// Sunglasses emoji + level-up chime.
inline void cool() {
    oled_show_emoji(EMOJI_COOL);
    audio_level_up();
    delay(1500);
}

// ── gunshot ──────────────────────────────────────────────────
// Animated gun frames + gunshot sound simultaneously.
// (Sound runs first because animation is blocking; interleave if needed)
inline void gunshot() {
    audio_gunshot();                           // play sound
    oled_animate_emoji(EMOJI_GUNSHOT, 2);      // then animate
}

// ── heart ────────────────────────────────────────────────────
inline void heart() {
    oled_show_emoji(EMOJI_HEART);
    spk_beep(880, 100); delay(50); spk_beep(1047, 200);
    delay(1000);
}

// ── sleep_mode ───────────────────────────────────────────────
inline void sleep_mode() {
    oled_show_emoji(EMOJI_SLEEP);
    spk_beep(300, 500);
    delay(1000);
}

// ── boot_sequence ────────────────────────────────────────────
inline void boot_sequence() {
    oled_show_text_big("Desk", "Buddy!");
    audio_power_on();
    delay(1500);
    happy();
}

// ── fire_alarm ───────────────────────────────────────────────
// Called when any alarm/timer fires.
inline void fire_alarm(const char* label) {
    oled_show_text_big(label, "!!");
    audio_alarm();
    delay(2000);
}


// ============================================================
//  TIMER / CLOCK HELPERS
// ============================================================

// ── format_ms_to_mmss ────────────────────────────────────────
// Convert milliseconds to "MM:SS" string.
inline void format_ms_to_mmss(uint32_t ms, char* buf) {
    int total_s = ms / 1000;
    int m = total_s / 60;
    int s = total_s % 60;
    sprintf(buf, "%02d:%02d", m, s);
}

// ── show_timer_display ───────────────────────────────────────
inline void show_timer_display(const char* label, uint32_t remaining_ms) {
    char buf[8];
    format_ms_to_mmss(remaining_ms, buf);
    oled_show_text_big(label, buf);
}

// ── show_clock ───────────────────────────────────────────────
// Shows runtime uptime as a fake clock (no RTC fitted).
// For real time: add DS3231 RTC module and replace millis() logic.
inline void show_clock() {
    uint32_t s  = millis() / 1000;
    uint32_t m  = s / 60;
    uint32_t h  = m / 60;
    char buf[10];
    sprintf(buf, "%02lu:%02lu:%02lu", h % 24, m % 60, s % 60);
    oled_show_text_big("Time", buf);
}

// ── start_timer ──────────────────────────────────────────────
// duration_ms : how long the timer runs
inline void start_timer(uint32_t duration_ms) {
    _timer_duration_ms = duration_ms;
    _timer_end_ms      = millis() + duration_ms;
    _timer_running     = true;
    audio_click();
    oled_show_text_big("Timer", "START");
    delay(600);
}

// ── set_alarm ─────────────────────────────────────────────────
// offset_ms : time from NOW until alarm fires
inline void set_alarm(uint32_t offset_ms) {
    _alarm_fire_ms = millis() + offset_ms;
    _alarm_set     = true;
    audio_notification();
    oled_show_text_big("Alarm", "SET");
    delay(800);
}

// ── start_pomodoro ───────────────────────────────────────────
inline void start_pomodoro() {
    _pomo_session  = 0;
    _pomo_on_break = false;
    start_timer(POMO_WORK_MS);
    oled_show_text_big("Pomo", "GO!");
    delay(800);
}

// ── start_eye_rest ───────────────────────────────────────────
inline void start_eye_rest() {
    _eyerest_next_ms = millis() + EYEREST_INTERVAL_MS;
    oled_show_text_big("Eye Rest", "ON");
    audio_notification();
    delay(800);
}


// ============================================================
//  SETTINGS MODE
//  Entered by 3 taps. Walks through sub-steps:
//    Step 0 : Set timer duration (1-tap = +5 min, 2-tap = confirm)
//    Step 1 : Set alarm (+10 min per tap, 2-tap = confirm)
//    Step 2 : Exit settings
// ============================================================

static uint32_t _settings_timer_mins = 25;  // default
static uint32_t _settings_alarm_mins = 30;

inline void settings_show_current() {
    char buf[20];
    switch (_settings_step) {
        case 0:
            sprintf(buf, "%lum", _settings_timer_mins);
            oled_show_text_big("Timer", buf);
            break;
        case 1:
            sprintf(buf, "%lum", _settings_alarm_mins);
            oled_show_text_big("Alarm", buf);
            break;
        case 2:
            oled_show_text_big("Save?", "2-tap");
            break;
    }
}

inline void enter_settings() {
    _settings_mode = true;
    _settings_step = 0;
    audio_click();
    oled_show_text_big("SETTINGS", "");
    delay(800);
    settings_show_current();
    Serial.println("[OS] Entered settings");
}

inline void settings_handle_taps(int taps) {
    if (taps == 1) {
        // Single tap = increment value
        if (_settings_step == 0) {
            _settings_timer_mins = (_settings_timer_mins >= 60) ? 5 : _settings_timer_mins + 5;
        } else if (_settings_step == 1) {
            _settings_alarm_mins = (_settings_alarm_mins >= 120) ? 10 : _settings_alarm_mins + 10;
        }
        audio_click();
        settings_show_current();

    } else if (taps == 2) {
        // Double tap = confirm and move to next step
        _settings_step++;
        if (_settings_step >= 3) {
            // Save and exit
            _timer_duration_ms = _settings_timer_mins * 60000UL;
            set_alarm(_settings_alarm_mins * 60000UL);
            _settings_mode = false;
            audio_success();
            oled_show_text_big("Saved!", "");
            delay(1000);
            Serial.println("[OS] Settings saved. Timer=" + String(_settings_timer_mins)
                           + "m, Alarm=" + String(_settings_alarm_mins) + "m");
        } else {
            audio_click();
            settings_show_current();
        }
    }
}


// ============================================================
//  dock_miniOS  —  INIT
// ============================================================

inline void dock_miniOS() {
    _current_mode    = MODE_CLOCK;
    _settings_mode   = false;
    _timer_running   = false;
    _alarm_set       = false;
    _eyerest_next_ms = millis() + EYEREST_INTERVAL_MS;
    boot_sequence();
    Serial.println("[OS] miniOS ready. Mode: Clock");
}


// ============================================================
//  PROCESS MODE ACTION
//  What happens when you tap in each mode.
// ============================================================

inline void process_mode_action(int taps) {
    switch (_current_mode) {
        // ── Mode 0: Clock ──────────────────────────────────────
        case MODE_CLOCK:
            if (taps == 2) { audio_notification(); }
            break;

        // ── Mode 1: Timer ──────────────────────────────────────
        case MODE_TIMER:
            if (taps == 1) {
                if (_timer_running) {
                    // Stop
                    _timer_running = false;
                    audio_error();
                    oled_show_text_big("Timer", "STOP");
                    delay(800);
                } else {
                    start_timer(_timer_duration_ms);
                }
            }
            break;

        // ── Mode 2: Alarm ──────────────────────────────────────
        case MODE_ALARM:
            if (taps == 1) {
                set_alarm(_settings_alarm_mins * 60000UL);
            } else if (taps == 2) {
                _alarm_set = false;
                audio_error();
                oled_show_text_big("Alarm", "OFF");
                delay(800);
            }
            break;

        // ── Mode 3: Pomodoro ───────────────────────────────────
        case MODE_POMODORO:
            if (taps == 1) {
                if (_timer_running) {
                    _timer_running = false;
                    audio_error();
                    oled_show_text_big("Pomo", "STOP");
                    delay(800);
                } else {
                    start_pomodoro();
                }
            }
            break;

        // ── Mode 4: Eye Rest ───────────────────────────────────
        case MODE_EYEREST:
            if (taps == 1) { start_eye_rest(); }
            if (taps == 2) {
                _eyerest_next_ms = 0;
                oled_show_text_big("Eye Rest", "OFF");
                audio_error();
                delay(800);
            }
            break;

        // ── Mode 5: Happy ──────────────────────────────────────
        case MODE_HAPPY:
            happy();
            break;

        // ── Mode 6: Cool ───────────────────────────────────────
        case MODE_COOL:
            cool();
            break;

        // ── Mode 7: Gunshot ────────────────────────────────────
        case MODE_GUNSHOT:
            gunshot();
            break;

        // ── ADD NEW MODE CASES HERE ────────────────────────────
        // case MODE_MYMODE:
        //     mymode_action();
        //     break;

        default: break;
    }
}


// ============================================================
//  process_input  —  MAIN TAP HANDLER
//  Call this from loop() when touch fires.
// ============================================================

inline void process_input(int taps) {
    Serial.println("[OS] Input: " + String(taps) + " tap(s)");

    // ── 3 taps = settings ────────────────────────────────────
    if (taps == 3) {
        if (_settings_mode) {
            // Already in settings — exit
            _settings_mode = false;
            audio_error();
            oled_show_text_big("EXIT", "settings");
            delay(800);
        } else {
            enter_settings();
        }
        return;
    }

    // ── In settings mode ─────────────────────────────────────
    if (_settings_mode) {
        settings_handle_taps(taps);
        return;
    }

    // ── Long press (10) = previous mode ──────────────────────
    if (taps == 10) {
        _current_mode = (Mode)(((int)_current_mode - 1 + MODE_COUNT) % MODE_COUNT);
        audio_click();
        oled_show_text_big(MODE_NAMES[_current_mode], "");
        _mode_show_until = millis() + 1200;
        Serial.println("[OS] Mode ← " + String(MODE_NAMES[_current_mode]));
        return;
    }

    // ── 2 taps = next mode ───────────────────────────────────
    //    (unless overridden inside process_mode_action)
    // Actually: single tap acts IN the current mode.
    // Double tap = advance mode. Override in process_mode_action if needed.
    if (taps == 2) {
        // Check if mode wants to handle it first
        // Some modes override 2-tap (e.g., Alarm off)
        bool mode_override = (_current_mode == MODE_ALARM ||
                              _current_mode == MODE_EYEREST);
        if (!mode_override) {
            _current_mode = (Mode)(((int)_current_mode + 1) % MODE_COUNT);
            audio_click();
            oled_show_text_big(MODE_NAMES[_current_mode], "");
            _mode_show_until = millis() + 1200;
            Serial.println("[OS] Mode → " + String(MODE_NAMES[_current_mode]));
            return;
        }
    }

    // ── Route tap to current mode ─────────────────────────────
    process_mode_action(taps);
}


// ============================================================
//  miniOS_tick  —  BACKGROUND TIMER/EVENT LOOP
//  Call this every loop() iteration. Non-blocking.
// ============================================================

inline void miniOS_tick() {
    uint32_t now = millis();

    // ── Timer countdown ──────────────────────────────────────
    if (_timer_running) {
        if (now >= _timer_end_ms) {
            _timer_running = false;

            // Pomodoro auto-switch between work and break
            if (_current_mode == MODE_POMODORO) {
                if (!_pomo_on_break) {
                    _pomo_session++;
                    _pomo_on_break = true;
                    fire_alarm("Break!");
                    start_timer(POMO_BREAK_MS);
                } else {
                    _pomo_on_break = false;
                    fire_alarm("Work!");
                    if (_pomo_session < 4) start_timer(POMO_WORK_MS);
                    else {
                        _pomo_session = 0;
                        oled_show_text_big("Pomo", "Done!");
                        audio_success();
                        delay(2000);
                    }
                }
            } else {
                fire_alarm("Timer");
            }
        }
    }

    // ── Alarm fire ───────────────────────────────────────────
    if (_alarm_set && now >= _alarm_fire_ms) {
        _alarm_set = false;
        fire_alarm("ALARM!");
    }

    // ── Eye rest reminder ────────────────────────────────────
    if (_eyerest_next_ms > 0 && now >= _eyerest_next_ms) {
        _eyerest_next_ms = now + EYEREST_INTERVAL_MS;
        oled_show_emoji(EMOJI_SLEEP);
        oled_show_text_big("Eyes!", "20s rest");
        audio_reminder();
        delay(3000);
    }

    // ── Mode-name display timeout ────────────────────────────
    if (_mode_show_until > 0 && now < _mode_show_until) {
        return;   // still showing mode name, skip normal update
    }

    // ── Normal display update (when not in settings) ─────────
    if (_settings_mode) return;

    switch (_current_mode) {
        case MODE_CLOCK:
            show_clock();
            break;

        case MODE_TIMER:
        case MODE_POMODORO:
            if (_timer_running) {
                uint32_t remain = (_timer_end_ms > now) ? (_timer_end_ms - now) : 0;
                const char* label = (_current_mode == MODE_POMODORO)
                    ? (_pomo_on_break ? "Break" : "Work")
                    : "Timer";
                show_timer_display(label, remain);
            } else {
                char buf[8];
                format_ms_to_mmss(_timer_duration_ms, buf);
                oled_show_text_big(
                    (_current_mode == MODE_POMODORO) ? "Pomo" : "Timer",
                    "tap-go");
            }
            break;

        case MODE_ALARM:
            oled_show_text_big("Alarm", _alarm_set ? "SET" : "off");
            break;

        case MODE_EYEREST:
            oled_show_text_big("EyeRst", _eyerest_next_ms ? "ON" : "OFF");
            break;

        case MODE_HAPPY:
            oled_show_emoji(EMOJI_HAPPY);
            break;

        case MODE_COOL:
            oled_show_emoji(EMOJI_COOL);
            break;

        case MODE_GUNSHOT:
            oled_show_text_big("BANG!", "tap me");
            break;

        // ── ADD NEW MODE DISPLAY HERE ──────────────────────────
        // case MODE_MYMODE:
        //     oled_show_text_big("MyMode", "...");
        //     break;

        default: break;
    }
}
