#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

enum { SAMPLE_RATE = 16000, BLOCK = 160, BLOCK_MS = 10, MAX_SECONDS = 15,
       MAX_FRAMES = MAX_SECONDS * SAMPLE_RATE / BLOCK, FOCUS_MS = 25 * 60000,
       DEMO_MS = 10000, LONG_KEY_MS = 1200, TURN_MS = 220 };

typedef enum { IDLE, LISTEN, TURN, ECHO, HELLO, QUIET, REST } Mode;
typedef struct { const uint8_t *bytes; uint32_t size; } Clip;
typedef struct { Clip hello, quiet, rest; } Prompts;
typedef struct { int value, index; } Codec;
typedef struct { uint32_t changed; bool raw, down; } Button;
typedef struct {
    Mode mode;
    uint32_t now_ms;
    uint16_t seconds_left, recorded;
    uint8_t level;
    bool pending, quick_hint;
} Face;

typedef struct {
    Prompts prompts;
    Button talk, focus;
    Mode mode;
    uint32_t now, changed, focus_pressed, timer_start, timer_length, cursor;
    uint16_t frames, heard;
    uint8_t level;
    bool pending;
    Codec codec;
    // One independent recording per turn, two 4-bit IMA ADPCM samples per byte.
    uint8_t memo[MAX_SECONDS * SAMPLE_RATE / 2];
} Robot;

void robot_init(Robot *bot, Prompts prompts, uint32_t now);
void robot_step(Robot *bot, uint32_t now, bool talk, bool focus,
                const int16_t in[BLOCK], int16_t out[BLOCK]);
Face robot_face(const Robot *bot);
int16_t mic_to_pcm(int32_t sample, int gain);
