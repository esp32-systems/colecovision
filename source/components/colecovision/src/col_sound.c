// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_sound.c
//      Purpose :   From the sound chip's registers to samples, on core 1
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine puts what happens in a queue, with the time of each, and the sound's own task does it that much later. (The queue
//      is the TI-99/4A's.)
//

#include <stdlib.h>
#include "common_module.h"
#include "col_module.h"
#include "sn76489_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define EVENTS          (8192)                                                      // A power of 2
#define BEHIND_MS       (36)                                                        // More than a frame and a block
#define MOST_MS         (120)                                                       // Any more, and miss some out
#define RESET           (0x100)                                                     // Not a byte for the chip : turn it off and on

typedef struct { uint32_t time;uint16_t data; } EVENT;

static EVENT *events;
static uint32_t in = 0,out = 0;
static uint32_t machineTime = 0;                                                    // How far the machine has got
static uint32_t playTime = 0;                                                       // How far the sound has
static float playPart = 0.0f;                                                       // and part of a cycle
static int rate = 48000;

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

bool AUDInitialise(int sampleRate) {
    #ifdef RUNTIME
    events = malloc(sizeof(EVENT) * EVENTS);
    #else
    events = heap_caps_malloc(sizeof(EVENT) * EVENTS,MALLOC_CAP_SPIRAM);
    #endif
    rate = sampleRate;
    SN76Reset();SN76SetSampleRate(rate);
    return events != NULL;
}

static void KEEPINRAM(_Queue)(uint16_t data,int64_t now) {
    if (events == NULL || in - GET(out) >= EVENTS) return;                          // (Full : it is running flat out.)
    events[in % EVENTS] = (EVENT){ (uint32_t)now,data };
    SET(in,in + 1);
}

void KEEPINRAM(AUDWrite)(uint8_t data,int64_t now) { _Queue(data,now); }
void AUDReset(int64_t now) { _Queue(RESET,now); }
void KEEPINRAM(AUDAdvance)(int64_t now) { SET(machineTime,(uint32_t)now); }

static void _Do(const EVENT *e) { if (e->data == RESET) SN76Reset(); else SN76Write(e->data); }

/**
 * @brief      A sample, with all that has happened before then.
 */
static float KEEPINRAM(_Sample)(uint32_t until) {
    while (out != GET(in) && (int32_t)(events[out % EVENTS].time - until) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
    playTime = until;
    return SN76GetSample();
}

void AUDFill(int16_t *stereo,int frames) {
    static float average = 0.0f,steady = 0.0f;
    const uint32_t now = GET(machineTime);
    const float usual = (float)MCH_CLOCK * BEHIND_MS / 1000;
    int32_t behind = (int32_t)(now - playTime);
    if (behind > MCH_CLOCK / 1000 * MOST_MS || behind < 0 || average == 0.0f) {     // Faster than real, or restarted
        playTime = now - (uint32_t)usual;
        while (out != GET(in) && (int32_t)(events[out % EVENTS].time - playTime) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
        behind = usual;average = usual;
    }
    average += ((float)behind - average) * 0.02f;
    float change = (average - usual) * (0.015f / (usual / 2));
    change = (change > 0.015f) ? 0.015f : (change < -0.015f) ? -0.015f : change;
    const float step = (float)MCH_CLOCK / rate * (1.0f + change);
    for (;frames > 0;frames--) {
        playPart += step;
        const uint32_t cycles = playPart;
        playPart -= cycles;
        const bool isRunning = (int32_t)(now - playTime) > (int32_t)cycles;         // (Stopped : the same goes on.)
        const float y = isRunning ? _Sample(playTime + cycles) : SN76GetSample();
        steady += (y - steady) * 0.002f;                                            // Nothing below about 15Hz
        const float s = y - steady;
        const int16_t v = (s > 32000.0f) ? 32000 : (s < -32000.0f) ? -32000 : s;
        *stereo++ = v;*stereo++ = v;
    }
}

/**
 * @brief      The samples as far as the machine has got, at exactly their rate, and with nothing filtered : for tests.
 */
int AUDTake(int16_t *stereo,int most) {
    int count = 0;
    for (;count < most;count++) {
        const float next = playPart + (float)MCH_CLOCK / rate;
        const uint32_t cycles = next;
        if ((int32_t)(GET(machineTime) - playTime) <= (int32_t)cycles) break;
        playPart = next - cycles;
        stereo[count * 2] = stereo[count * 2 + 1] = _Sample(playTime + cycles);
    }
    return count;
}
