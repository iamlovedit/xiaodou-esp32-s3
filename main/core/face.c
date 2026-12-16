#include "face.h"

// All primitives clip to one 20-row tile. No full-screen framebuffer on the S3.
typedef struct { int top; uint16_t *pixels; } Tile;
enum { NIGHT=0x08e4, MINT=0x8ffb, BLUSH=0xfd13, AMBER=0xfe4a,
       TEAL=0x24f1, RAIL=0x11e8 };

static void rect(Tile t, int x, int y, int w, int h, uint16_t ink) {
    int end = y+h, right=x+w;
    if (y<t.top) y=t.top;
    if (end>t.top+ROWS) end=t.top+ROWS;
    if (x<0) x=0;
    if (right>WIDTH) right=WIDTH;
    for (int row=y; row<end; ++row) {
        uint16_t *p=t.pixels+(row-t.top)*WIDTH;
        for (int i=x; i<right; ++i) p[i]=ink;
    }
}

static void pill(Tile t, int cx, int cy, int w, int h, uint16_t ink) {
    int r=(w<h?w:h)/2;
    int y0=cy-h/2, y1=y0+h;
    if (y1<=t.top || y0>=t.top+ROWS) return;
    for (int y=y0>t.top?y0:t.top; y<y1 && y<t.top+ROWS; ++y) {
        int dy = (y<cy) ? y0+r-y-1 : y-(y1-r);
        int cut=0;
        if (dy>0) while ((r-cut)*(r-cut)+dy*dy>r*r) ++cut;
        rect(t,cx-w/2+cut,y,w-2*cut,1,ink);
    }
}

static void curve(Tile t, int x, int y, int radius, int depth, int thick, uint16_t color) {
    for (int u=-radius; u<=radius; ++u) {
        int v=depth-depth*u*u/(radius*radius);
        pill(t,x+u,y+v,thick,thick,color);
    }
}

static void digit(Tile t, int x, int y, unsigned n) {
    static const uint8_t mask[10]={63,6,91,79,102,109,125,7,127,111};
    uint8_t m=mask[n%10];
    if (m&1)  rect(t,x+2,y,10,3,MINT);
    if (m&2)  rect(t,x+11,y+2,3,9,MINT);
    if (m&4)  rect(t,x+11,y+12,3,9,MINT);
    if (m&8)  rect(t,x+2,y+20,10,3,MINT);
    if (m&16) rect(t,x,y+12,3,9,MINT);
    if (m&32) rect(t,x,y+2,3,9,MINT);
    if (m&64) rect(t,x+2,y+10,10,3,MINT);
}

static void timer(Tile t, unsigned seconds) {
    const int y=194;
    if (t.top+ROWS<=y) return;
    digit(t,81,y,seconds/600); digit(t,100,y,seconds/60);
    digit(t,126,y,seconds%60/10); digit(t,145,y,seconds%10);
    rect(t,118,y+5,4,4,MINT); rect(t,118,y+14,4,4,MINT);
}

void face_draw(const Face *f, unsigned y, uint16_t *strip) {
    Tile t={(int)y,strip};
    rect(t,0,t.top,WIDTH,ROWS,NIGHT);
    const unsigned ms=f->now_ms;
    const bool focus=f->mode==IDLE && f->seconds_left;
    const bool listening=f->mode==LISTEN, waiting=f->mode==TURN;
    const bool quiet=f->mode==QUIET;
    int dx=0, dy=0;
    unsigned blink=ms%4970;
    int eye=56;
    if (f->mode==IDLE) {
        dx=(ms%12000>8200 && ms%12000<9250)?-9:0;
        if (blink<130) eye=6;
        else if (blink<190) eye=6+(int)(blink-130)*50/60;
        else if (blink>4900) eye=6+(int)(4970-blink)*50/70;
    } else if (waiting) { dx=12; dy=-12; eye=42; }
    else if (listening) eye=66;
    else if (quiet) eye=26;
    for (int side=-1; side<=1; side+=2) {
        int x=120+side*52+dx;
        if (focus) curve(t,x,93,17,9,8,MINT);
        else if (f->mode==REST) curve(t,x,101,17,-15,9,MINT);
        else pill(t,x,96+dy,30,eye,MINT);
        pill(t,120+side*68,144,25,9,BLUSH);
    }
    if (listening) {
        for (int i=-2; i<=2; ++i) {
            int variation=(int)((ms/65+(i+2)*5u)%12);
            if (variation>6) variation=12-variation;
            pill(t,120+12*i,146,6,6+(f->level*(variation+3))/54,MINT);
        }
        pill(t,120,27,12,12,BLUSH);
        rect(t,44,177,152,4,RAIL);
        rect(t,44,177,(int)f->recorded*152/MAX_FRAMES,4,AMBER);
    } else if (waiting) {
        for (int i=0;i<3;++i) pill(t,102+i*18,148,9,9,((ms/85)%3)==(unsigned)i ? MINT : TEAL);
    } else if (f->mode==IDLE || f->level<8) {
        curve(t,120,143,16,quiet?-7:11,6,MINT);
    } else {
        pill(t,120,149,33-(f->level/32),7+f->level/8,MINT);
    }
    if (f->pending) pill(t,120,205,34,7,AMBER);
    else if (f->seconds_left || f->quick_hint) timer(t,f->quick_hint?10:f->seconds_left);
    else if (f->mode==REST) {
        for (int i=0; i<3; ++i) pill(t,96+i*24,35,8,8+(i==1?10:3),AMBER);
    }
}
