// Tiny, allocation-free bridge to the very same firmware core.
#include "face.h"

static Robot bot;
static uint8_t clips[3][98304];
static int16_t mic[BLOCK], speaker[BLOCK];
static uint16_t screen[WIDTH*HEIGHT];

#define API(name) __attribute__((export_name(#name)))
API(address) void *address(int item) {
    if (item < 3 && item >= 0) return clips[item];
    if (item == 3) return mic;
    if (item == 4) return speaker;
    return screen;
}
API(reset) void reset(unsigned a, unsigned b, unsigned c, uint32_t now, int greet) {
    Prompts voices={{clips[0],a},{clips[1],b},{clips[2],c}};
    robot_init(&bot,voices,now);
    if (!greet) bot.mode = IDLE;
}
API(tick) int tick(uint32_t now, int top, int side) {
    robot_step(&bot,now,top,side,mic,speaker);
    return bot.mode;
}
API(paint) int paint(void) {
    Face f=robot_face(&bot);
    for(int y=0;y<HEIGHT;y+=ROWS) face_draw(&f,y,screen+y*WIDTH);
    return f.seconds_left;
}
API(level) int level(void) { return bot.level; }
API(frames) int frames(void) { return bot.mode==LISTEN ? bot.frames : 0; }

void *memset(void *p, int x, size_t n) {
    unsigned char *s=p;
    while(n--) *s++=(unsigned char)x;
    return p;
}
void *memcpy(void *to, const void *from, size_t n) {
    unsigned char *dst=to;
    const unsigned char *src=from;
    while(n--) *dst++=*src++;
    return to;
}
