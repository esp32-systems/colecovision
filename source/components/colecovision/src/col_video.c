// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_video.c
//      Purpose :   Turning lines into the picture, on core 1
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//      The machine queues each line, as colour numbers. A task on core 1 makes the display's lines from it. The PC does it at once. A
//      line the same as it was in the last frame isn't drawn.
//
//      It is 256 x 192 with 32 of the border each side and 24 above and below, shown 3 lines for each. A television's pixels are wider than they
//      are high, 8 to 7 : 7 of the display's for every 2 is about that. (The queue is the TI-99/4A's.)
//
//      For a gamepad, the keys of a controller's keypad can be shown at the side of the picture : the first's on the left, the
//      second's on the right. They are over the border if it is there. Each line has which key is chosen, so they are drawn, and go, with the picture.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "col_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define SCALE           (3)
#define TOP             ((DSP_HEIGHT - TMS_DISPLAY_LINES * SCALE) / 2)
#define CELL_WIDTH      (24)                                                        // The keypad's keys, in the display's pixels,
#define CELL_LINES      (12)                                                        // and in lines
#define KEYPAD_TOP      ((TMS_DISPLAY_LINES - 4 * CELL_LINES) / 2)
#define KEYPAD_EDGE     (4)                                                         // From the side of the display
#define KEYPAD_PAPER    (0x202030)
#define KEYPAD_INK      (0xFFFFFF)
#define KEYPAD_CHOSEN   (0xFFD800)

static const struct { const char *name;int width; } shapes[VID_SHAPES] = {
    { "Square pixels",960 },{ "Television's",1120 },{ "All the width",1280 }
};
static volatile int wanted = 1;
static int shape = 1;
static volatile bool redraw = true;                                                 // The next frame, all of it
static MCHLINE *seen;                                                               // What is on the display
static uint32_t colours[16];

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static void _MakeColours(void) { for (int i = 0;i < 16;i++) colours[i] = TMSGetColour(i); }

/**
 * @brief      4 of the display's pixels, in 3 words
 */
#define PACK(to,a,b,c,d)    { (to)[0] = (a) | ((b) << 24);(to)[1] = ((b) >> 8) | ((c) << 16);(to)[2] = ((c) >> 16) | ((d) << 8);(to) += 3; }
#define BETWEEN(a,b)        ((((a) & 0xFEFEFE) >> 1) + (((b) & 0xFEFEFE) >> 1))
#define TWO(a,b)            const uint32_t a = colours[*p >> 4],b = colours[*p & 15];p++;

static inline void _Pixels(uint32_t *to,const uint8_t *p) {
    const uint8_t *const end = p + TMS_LINE_PIXELS / 2;
    if (shape == 0) while (p < end) {
        TWO(a,b);TWO(c,d);
        PACK(to,a,a,a,b);PACK(to,b,b,c,c);PACK(to,c,d,d,d);
    } else if (shape == 1) while (p < end) {
        TWO(a,b);TWO(c,d);TWO(e,f);TWO(g,h);
        PACK(to,a,a,a,BETWEEN(a,b));PACK(to,b,b,b,c);PACK(to,c,c,BETWEEN(c,d),d);PACK(to,d,d,e,e);
        PACK(to,e,BETWEEN(e,f),f,f);PACK(to,f,g,g,g);PACK(to,BETWEEN(g,h),h,h,h);
    } else while (p < end) {
        TWO(a,b);
        PACK(to,a,a,a,a);PACK(to,b,b,b,b);
    }
}

/**
 * @brief      A line of a keypad.
 */
static void _Keypad(uint8_t *buffer,int n,int line,int chosen) {
    static const char keys[] = "123456789*0#";
    line -= KEYPAD_TOP;
    if (chosen == 0 || line < 0 || line >= 4 * CELL_LINES) return;
    uint8_t *p = buffer + ((n == 0) ? KEYPAD_EDGE : DSP_WIDTH - KEYPAD_EDGE - 3 * CELL_WIDTH) * DSP_BYTES_PER_PIXEL;
    const int bit = line % CELL_LINES - (CELL_LINES - 8) / 2;
    for (int column = 0;column < 3;column++) {
        const int key = line / CELL_LINES * 3 + column;
        const bool isChosen = key + 1 == chosen;
        const uint8_t *glyph = commonFont + (keys[key] - 0x20) * 5;
        for (int x = 0;x < CELL_WIDTH;x++) {
            const int across = x / SCALE - 1;
            const bool on = across >= 0 && across < 5 && bit >= 0 && bit < 8 && (glyph[across] & (1 << bit));
            const uint32_t c = isChosen ? (on ? KEYPAD_PAPER : KEYPAD_CHOSEN) : on ? KEYPAD_INK : KEYPAD_PAPER;
            *p++ = c;*p++ = c >> 8;*p++ = c >> 16;
        }
    }
}

/**
 * @brief      Draw a line, if it isn't what is there already.
 */
static void KEEPINRAM(_Do)(const MCHLINE *l) {
    static bool all = false;
    if (l->line == 0) { all = redraw;redraw = false;shape = wanted; }
    MCHLINE *s = &seen[l->line];
    if (!all && memcmp(s,l,sizeof(MCHLINE)) == 0) return;
    const bool isWhole = all || ((l->keypad[0] | l->keypad[1] | s->keypad[0] | s->keypad[1]) != 0);
    memcpy(s,l,sizeof(MCHLINE));
    uint8_t *buffer = DSPRowBuffer();
    const int width = shapes[shape].width * DSP_BYTES_PER_PIXEL,left = (DSP_WIDTH * DSP_BYTES_PER_PIXEL - width) / 2;
    _Pixels((uint32_t *)(buffer + left),l->pixels);                                 // (It is always on a word.)
    if (isWhole) {
        memset(buffer,0,left);memset(buffer + left + width,0,left);
        for (int n = 0;n < PAD_PLAYERS;n++) _Keypad(buffer,n,l->line,l->keypad[n]);
        DSPRowOutput(buffer,0,DSP_WIDTH * DSP_BYTES_PER_PIXEL,TOP + l->line * SCALE,SCALE);
    } else DSPRowOutput(buffer,left,width,TOP + l->line * SCALE,SCALE);
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
void VIDLine(const MCHLINE *l) { _Do(l); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS            (256)                                                       // More than a frame, and a power of 2
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static MCHLINE *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

void KEEPINRAM(VIDLine)(const MCHLINE *l) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    memcpy(&jobs[added % JOBS],l,sizeof(MCHLINE));
    SET(added,added + 1);
    if (l->line == TMS_DISPLAY_LINES - 1 || added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(MCHLINE));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = _Allocate(TMS_DISPLAY_LINES * sizeof(MCHLINE));
    _MakeColours();
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }

int VIDGetShape(void) { return wanted; }
const char *VIDShapeName(int n) { return shapes[n].name; }
void VIDSetShape(int n) { wanted = n;redraw = true; }
