/*
 * DasBeep - Header-only audio debugging library for embedded systems
 * Generates beep patterns for error codes and debugging
 *
 * Pattern format: ".-= " where:
 *   '.' = short beep (100ms) + auto gap
 *   '-' = long beep (400ms) + auto gap
 *   '=' = sustained beep segment (400ms, NO gap)
 *   ' ' = silence (100ms)
 *
 * Auto gap: 50ms silence inserted after '.' and '-' automatically
 *
 * Example patterns:
 *   "."       = single short beep
 *   ".."      = two short beeps (with gaps)
 *   ".-"      = short-long (with gaps)
 *   "---"     = three long beeps (with gaps)
 *   "==="     = sustained long beep (no gaps, 1200ms)
 *   ". . ."   = three short beeps with long pauses
 */

#ifndef DASBEEP_H
#define DASBEEP_H

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif


// Timing constants (in milliseconds)
#define BEEP_SHORT_MS   100
#define BEEP_LONG_MS    400
#define BEEP_SILENCE_MS 100
#define BEEP_GAP_MS     50   // Gap between beeps in sequence


// Beep state (opaque to user)
typedef struct {
    const char* pattern;      // Pattern string
    uint8_t pattern_pos;      // Current position in pattern
    float phase;              // Oscillator phase
    uint32_t sample_count;    // Samples in current segment
    uint32_t segment_samples; // Total samples for current segment
    float frequency;          // Beep frequency (default 1000Hz)
    float amplitude;          // Beep amplitude (default 0.3)
    float sample_rate;        // Sample rate
    uint32_t dit_ms;          // Short beep duration (configurable)
    uint32_t dah_ms;          // Long beep duration (configurable)
    uint32_t gap_ms;          // Gap duration (configurable)
    uint32_t silence_ms;      // Space duration (configurable)
    bool active;              // Is beep playing?
    bool in_gap;              // Currently in automatic gap after beep
} DasBeep;


// Common patterns (optional)
#ifdef DASBEEP_WITH_PATTERNS
#define DASBEEP_ERROR_GENERAL    "."
#define DASBEEP_ERROR_DOUBLE     ".."
#define DASBEEP_ERROR_TRIPLE     "..."
#define DASBEEP_ERROR_LOAD       ".-"
#define DASBEEP_ERROR_SAVE       "-."
#define DASBEEP_ERROR_CRITICAL   "---"
#define DASBEEP_ERROR_SECTION    ". ."
#define DASBEEP_ERROR_DESERIAL   ".. ."
#define DASBEEP_SUCCESS          ".-."
#define DASBEEP_WARNING          ".--"
#endif

// Morse code lookup tables (optional)
#ifdef DASBEEP_WITH_MORSE
static const char* dasbeep_morse_alphabet[] = {
    ".-",    // A
    "-...",  // B
    "-.-.",  // C
    "-..",   // D
    ".",     // E
    "..-.",  // F
    "--.",   // G
    "....",  // H
    "..",    // I
    ".---",  // J
    "-.-",   // K
    ".-..",  // L
    "--",    // M
    "-.",    // N
    "---",   // O
    ".--.",  // P
    "--.-",  // Q
    ".-.",   // R
    "...",   // S
    "-",     // T
    "..-",   // U
    "...-",  // V
    ".--",   // W
    "-..-",  // X
    "-.--",  // Y
    "--..",  // Z
};

static const char* dasbeep_morse_numbers[] = {
    "-----",  // 0
    ".----",  // 1
    "..---",  // 2
    "...--",  // 3
    "....-",  // 4
    ".....",  // 5
    "-....",  // 6
    "--...",  // 7
    "---..",  // 8
    "----.",  // 9
};
#endif


// Initialize dasbeep
static inline void dasbeep_init(DasBeep* beep, float sample_rate) {
    memset(beep, 0, sizeof(DasBeep));
    beep->sample_rate = sample_rate;
    beep->frequency = 1000.0f;  // 1kHz default
    beep->amplitude = 0.3f;     // -10dB-ish
    beep->dit_ms = BEEP_SHORT_MS;
    beep->dah_ms = BEEP_LONG_MS;
    beep->gap_ms = BEEP_GAP_MS;
    beep->silence_ms = BEEP_SILENCE_MS;
    beep->active = false;
    beep->in_gap = false;
}


// Start playing a pattern
static inline void dasbeep_start(DasBeep* beep, const char* pattern) {
    if (!beep || !pattern || pattern[0] == '\0') return;

    beep->pattern = pattern;
    beep->pattern_pos = 0;
    beep->phase = 0.0f;
    beep->sample_count = 0;
    beep->active = true;

    // Calculate duration for first segment
    char c = pattern[0];
    uint32_t duration_ms = 0;

    switch (c) {
        case '.': duration_ms = beep->dit_ms; break;
        case '-': duration_ms = beep->dah_ms; break;
        case '=': duration_ms = beep->dah_ms; break;  // Sustained (no gap after)
        case ' ': duration_ms = beep->silence_ms; break;
        default: duration_ms = beep->gap_ms; break;
    }

    beep->segment_samples = (uint32_t)((duration_ms / 1000.0f) * beep->sample_rate);
}


// Process one sample (returns audio sample)
static inline float dasbeep_process(DasBeep* beep) {
    if (!beep || !beep->active) return 0.0f;

    // Get current pattern character
    char c = beep->pattern[beep->pattern_pos];

    // End of pattern
    if (c == '\0') {
        beep->active = false;
        return 0.0f;
    }

    float sample = 0.0f;

    // Generate audio based on pattern character (but not if in automatic gap)
    if (!beep->in_gap && (c == '.' || c == '-' || c == '=')) {
        // Generate sine wave
        sample = beep->amplitude * sinf(beep->phase);
        beep->phase += 2.0f * M_PI * beep->frequency / beep->sample_rate;

        // Wrap phase
        if (beep->phase >= 2.0f * M_PI) {
            beep->phase -= 2.0f * M_PI;
        }
    }
    // else silence (sample stays 0.0f)


    // Advance sample counter
    beep->sample_count++;

    // Check if segment complete
    if (beep->sample_count >= beep->segment_samples) {
        // If we just finished a beep (. or -) and not already in gap, insert automatic gap
        // NOTE: '=' does NOT get automatic gap - it's for sustained tones
        if (!beep->in_gap && (c == '.' || c == '-')) {
            // Enter gap mode - play silence before next character
            beep->in_gap = true;
            beep->sample_count = 0;
            beep->phase = 0.0f;
            beep->segment_samples = (uint32_t)((beep->gap_ms / 1000.0f) * beep->sample_rate);
        } else {
            // Gap finished or this was a space/other - move to next pattern character
            beep->in_gap = false;
            beep->pattern_pos++;
            beep->sample_count = 0;
            beep->phase = 0.0f;  // Reset phase for clean beeps

            // Calculate duration for next segment
            char next = beep->pattern[beep->pattern_pos];
            if (next != '\0') {
                uint32_t duration_ms = 0;

                switch (next) {
                    case '.': duration_ms = beep->dit_ms; break;
                    case '-': duration_ms = beep->dah_ms; break;
                    case '=': duration_ms = beep->dah_ms; break;  // Sustained
                    case ' ': duration_ms = beep->silence_ms; break;
                    default:  duration_ms = beep->gap_ms; break;
                }

                beep->segment_samples = (uint32_t)((duration_ms / 1000.0f) * beep->sample_rate);
            }
        }
    }

    return sample;
}


// Check if pattern is still playing
static inline bool dasbeep_is_active(DasBeep* beep) {
    return beep && beep->active;
}


// Stop current pattern
static inline void dasbeep_stop(DasBeep* beep) {
    if (beep) {
        beep->active = false;
        beep->phase = 0.0f;
    }
}

#ifdef __cplusplus
}
#endif

#endif // DASBEEP_H
