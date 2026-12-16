#include "face.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <limits.h>

static Robot bot;
static int16_t input[BLOCK], output[BLOCK];
static uint32_t now;
static const uint8_t test_clip[] = {0x00,0x80,0xff,0x7f,2,0};
static void frames(int n, bool talk, bool side) {
    while (n--) {
        now += BLOCK_MS;
        robot_step(&bot, now, talk, side, input, output);
    }
}
static void reset(void) {
    Clip c={test_clip,sizeof test_clip};
    memset(input,0,sizeof input);
    robot_init(&bot,(Prompts){c,c,c},now);
    frames(1,0,0);
    assert(output[0]==INT16_MIN && output[1]==INT16_MAX && output[2]==2 && output[3]==0);
    frames(1,0,0);
    assert(bot.mode==IDLE);
}
static void side_key(int count) { frames(count,0,1); frames(3,0,0); }

static void test_controls(void) {
    reset();
    frames(1,1,0); frames(5,0,0);
    assert(bot.mode==IDLE); // bounce
    frames(10,1,0); frames(3,0,0);
    assert(bot.mode==HELLO);
    frames(1,0,0);
    frames(40,1,0); frames(3,0,0);
    assert(bot.mode==TURN);
    frames(TURN_MS/BLOCK_MS,0,0);
    assert(bot.mode==QUIET);
    frames(1,0,0);
    frames(40,1,0); frames(3,0,0); frames(3,1,0);
    assert(bot.mode==IDLE); // cancel during turn
    frames(50,1,0); frames(3,0,0);
    assert(bot.mode==IDLE && !bot.frames);
    puts("OK  debounce, hello, quiet and turn cancellation");
}
static void test_audio(void) {
    reset();
    const int16_t wave[]={0,1530,2828,3696,4000,3696,2828,1530,0,-1530,-2828,-3696,-4000,-3696,-2828,-1530};
    for (int i=0; i<BLOCK; ++i) input[i]=wave[i%16];
    frames(200,1,0);
    assert(bot.mode==LISTEN && bot.level>0);
    frames(3,0,0);
    assert(bot.mode==TURN && bot.frames==200);
    frames(TURN_MS/BLOCK_MS,0,0);
    assert(bot.mode==ECHO && bot.level>0);
    unsigned blocks=1;
    long long abs_error=0;
    while (bot.mode==ECHO) {
        frames(1,0,0);
        if (bot.mode==IDLE) break;
        for (int i=0; i<BLOCK; ++i) {
            int err=output[i]-input[i]; abs_error+=err<0?-err:err;
        }
        ++blocks;
        assert(blocks<=200);
    }
    assert(blocks==200 && abs_error<200LL*199*BLOCK);
    for (size_t i=0; i<sizeof bot.memo; ++i) assert(!bot.memo[i]);
    frames(MAX_FRAMES+2,1,0);
    assert(bot.mode==TURN && bot.frames==MAX_FRAMES);
    frames(TURN_MS/BLOCK_MS,1,0); frames(3,0,0);
    assert(bot.mode==ECHO);
    frames(3,1,0);
    assert(bot.mode==IDLE && bot.frames==0);
    for (int i=0; i<BLOCK; ++i) assert(output[i]==0);
    assert(mic_to_pcm(INT32_MIN,12)==INT16_MIN && mic_to_pcm(INT32_MAX,12)==INT16_MAX);
    assert(mic_to_pcm(65536,12)==12 && mic_to_pcm(-65536,12)==-12);
    printf("OK  2s echo, mean sample error %lld, 15s cap, interrupt, saturation, erase\n",abs_error/(199*BLOCK));
}
static void test_timer(void) {
    now=UINT32_MAX-5000;
    reset();
    side_key(8);
    assert(robot_face(&bot).seconds_left==1500);
    side_key(8);
    assert(!bot.timer_length);
    frames(130,0,1); assert(robot_face(&bot).quick_hint); frames(3,0,0);
    assert(robot_face(&bot).seconds_left==10);
    frames(980,0,0); frames(30,1,0);
    assert(bot.pending && !bot.timer_length && bot.mode==LISTEN);
    frames(3,0,0); frames(TURN_MS/BLOCK_MS+2,0,0);
    assert(bot.mode==REST && !bot.pending);
    frames(50,0,0); assert(bot.mode==IDLE);
    side_key(8);
    now+=FOCUS_MS-BLOCK_MS;
    frames(1,0,0); assert(bot.mode==REST);
    puts("OK  25min, cancel, 10s demo, wraparound, deferred reminder");
}
static void test_tiles(void) {
    unsigned long colors[REST+1]={0};
    for (int m=IDLE; m<=REST; ++m) {
        for (int i=0;i<80;++i) {
            Face f={.mode=(Mode)m,.now_ms=(uint32_t)(i*197),.seconds_left=(uint16_t)(i%2?0:1500),
                    .recorded=(uint16_t)(i*17),.level=(uint8_t)(i*7)};
            for (int y=0;y<HEIGHT;y+=ROWS) {
                uint16_t tile[WIDTH*ROWS+2];
                memset(tile,0,sizeof tile);
                face_draw(&f,y,tile+1);
                assert(!tile[0] && !tile[WIDTH*ROWS+1]);
                for (int j=1;j<=WIDTH*ROWS;++j) {
                    assert(tile[j]!=0);
                    colors[m]+=tile[j]!=tile[1];
                }
            }
        }
        assert(colors[m]>10000);
    }
    puts("OK  560 screen frames, all strips filled, guards intact");
}
int main(void) {
    test_controls(); test_audio(); test_timer(); test_tiles();
    printf("PASS. Robot size %zu bytes\n",sizeof bot);
}
