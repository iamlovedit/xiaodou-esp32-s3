#include "robot.h"

// Left-aligned 24-bit INMP441 sample in a 32-bit Philips I2S slot.
int16_t mic_to_pcm(int32_t slot, int gain) {
    int32_t s = ((slot >> 8) * gain) >> 8;
    return (int16_t)(s < -32768 ? -32768 : s > 32767 ? 32767 : s);
}

static const int steps[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,
    50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,
    253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,
    1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,
    3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,
    10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,
    27086,29794,32767
};

static int16_t expand(Codec *c, unsigned code) {
    static const int8_t adjust[] = {-1,-1,-1,-1,2,4,6,8};
    int step = steps[c->index];
    int diff = (step >> 3) + ((code & 4) ? step : 0) +
               ((code & 2) ? step >> 1 : 0) + ((code & 1) ? step >> 2 : 0);
    c->value += (code & 8) ? -diff : diff;
    if (c->value > 32767) c->value = 32767;
    if (c->value < -32768) c->value = -32768;
    c->index += adjust[code & 7];
    if (c->index < 0) c->index = 0;
    if (c->index > 88) c->index = 88;
    return (int16_t)c->value;
}

static uint8_t compress(Codec *c, int sample) {
    int diff = sample - c->value, step = steps[c->index];
    unsigned code = 0;
    if (diff < 0) { diff = -diff; code = 8; }
    if (diff >= step) { code |= 4; diff -= step; }
    if (diff >= (step >> 1)) { code |= 2; diff -= step >> 1; }
    if (diff >= (step >> 2)) code |= 1;
    expand(c, code);
    return (uint8_t)code;
}

// Use unsigned elapsed time throughout. The monotonic ms counter wraps after ~49 days.
static int edge(Button *b, bool raw, uint32_t now) {
    if (raw != b->raw) { b->raw = raw; b->changed = now; }
    if (raw == b->down || now - b->changed < 20) return 0;
    b->down = raw;
    return raw ? 1 : -1;
}

static void change(Robot *b, Mode mode) {
    b->mode = mode;
    b->changed = b->now;
    b->cursor = 0;
    b->level = 0;
    b->codec = (Codec){0};
    if (mode == IDLE || mode == LISTEN) {
        for (size_t i = 0; i < (size_t)b->frames * BLOCK / 2; ++i) b->memo[i] = 0;
        b->frames = b->heard = 0;
    }
}

void robot_init(Robot *b, Prompts prompts, uint32_t now) {
    // Avoid a large compound literal on the ESP task's stack.
    uint8_t *p = (uint8_t *)b;
    for (size_t i = 0; i < sizeof(*b); ++i) p[i] = 0;
    b->prompts = prompts;
    b->now = now;
    change(b, HELLO);
}

static void keys(Robot *b, bool talk, bool focus) {
    int top = edge(&b->talk, talk, b->now);
    int side = edge(&b->focus, focus, b->now);
    if (b->timer_length && b->now - b->timer_start >= b->timer_length) {
        b->timer_length = 0;
        b->pending = true;
    }
    if (side > 0) b->focus_pressed = b->now;
    if (side < 0) {
        if (b->timer_length || b->pending || b->mode == REST) {
            b->timer_length = 0;
            b->pending = false;
            if (b->mode == REST) change(b, IDLE);
        } else {
            b->timer_start = b->now;
            b->timer_length = b->now - b->focus_pressed >= LONG_KEY_MS ? DEMO_MS : FOCUS_MS;
        }
    }
    if (top > 0) change(b, b->mode == IDLE ? LISTEN : IDLE);
    if (top < 0 && b->mode == LISTEN)
        change(b, b->frames < 20 ? HELLO : TURN);
    if (b->mode == IDLE && b->pending) {
        b->pending = false;
        change(b, REST);
    }
}

static void meter(Robot *b, const int16_t *pcm) {
    unsigned sum = 0;
    for (int i = 0; i < BLOCK; ++i) {
        int sample = pcm[i];
        sum += (unsigned)(sample < 0 ? -sample : sample);
    }
    unsigned mean = sum / BLOCK;
    if (b->mode == LISTEN && mean > 100) b->heard++;
    unsigned target = mean / (b->mode == LISTEN || b->mode == ECHO ? 8 : 22);
    if (target > 255) target = 255;
    b->level = (uint8_t)(target > b->level ? target : (b->level * 7u + target) / 8u);
}

static void record(Robot *b, const int16_t *in) {
    uint8_t *dst = b->memo + b->frames * (BLOCK / 2);
    for (int i = 0; i < BLOCK; i += 2) {
        uint8_t first = compress(&b->codec, in[i]);
        dst[i / 2] = (uint8_t)(first | (compress(&b->codec, in[i+1]) << 4));
    }
    meter(b, in);
    if (++b->frames == MAX_FRAMES) change(b, TURN);
}

static void play(Robot *b, int16_t *out) {
    if (b->mode == ECHO) {
        if (b->cursor == b->frames) { change(b, IDLE); return; }
        const uint8_t *src = b->memo + b->cursor++ * (BLOCK / 2);
        for (int i = 0; i < BLOCK; i += 2) {
            out[i] = expand(&b->codec, src[i / 2] & 15);
            out[i+1] = expand(&b->codec, src[i / 2] >> 4);
        }
    } else {
        Clip clip = b->mode == HELLO ? b->prompts.hello :
                    b->mode == REST ? b->prompts.rest : b->prompts.quiet;
        if (b->cursor >= clip.size / 2) { change(b, IDLE); return; }
        for (int i = 0; i < BLOCK && b->cursor < clip.size / 2; ++i) {
            const uint8_t *p = clip.bytes + 2 * b->cursor++;
            out[i] = (int16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8));
        }
    }
    meter(b, out);
}

void robot_step(Robot *b, uint32_t now, bool talk, bool focus,
                const int16_t in[BLOCK], int16_t out[BLOCK]) {
    b->now = now;
    for (int i = 0; i < BLOCK; ++i) out[i] = 0;
    keys(b, talk, focus);
    if (b->mode == TURN && b->now - b->changed >= TURN_MS)
        change(b, b->heard >= 4 ? ECHO : QUIET);
    if (b->mode == LISTEN) record(b, in);
    else if (b->mode != IDLE && b->mode != TURN) play(b, out);
}

Face robot_face(const Robot *b) {
    uint32_t left = b->timer_length ? b->timer_length - (b->now - b->timer_start) : 0;
    return (Face){.mode=b->mode, .now_ms=b->now, .level=b->level,
                  .recorded=b->mode == LISTEN ? b->frames : 0,
                  .seconds_left=(uint16_t)((left+999)/1000), .pending=b->pending,
                  .quick_hint=b->focus.down && !b->timer_length && !b->pending &&
                              b->now-b->focus_pressed >= LONG_KEY_MS};
}
