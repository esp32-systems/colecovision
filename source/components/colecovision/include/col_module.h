// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_module.h
//      Purpose :   The ColecoVision, interface
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "z80_module.h"
#include "tms9918_module.h"

#define MCH_NAME        "colecovision"                                              // Its directories on the storage
#define MCH_MAX_SPEED   (16)
#define MCH_CLOCK       (3579545)                                                   // The Z80's, and what all times here are in
#define MCH_LINE        (228)                                                       // A line of the picture
#define MCH_LINES_60    (262)                                                       // A TMS9928A's
#define MCH_LINES_50    (313)                                                       // and a TMS9929A's
#define MCH_ROM_SIZE    (0x2000)
#define MCH_ROM_FILE    "313_10031-4005_73108a.u2"

#define PAD_PLAYERS     (2)

//
//      A line to be drawn : the display's 240, two pixels to a byte, the left in the high half.
//
typedef struct {
    uint8_t line;
    uint8_t keypad[PAD_PLAYERS];                                                    // 0, or which key of it is chosen, from 1
    uint8_t pixels[TMS_LINE_PIXELS / 2];
} MCHLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // The Z80's, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} MCHSTATISTICS;

//      col_machine.c
bool MCHInitialise(void);                                                           // false if there isn't enough memory
void MCHSetROM(const uint8_t *rom);                                                 // It is copied
void MCHPower(void);                                                                // Turn it off, and on
void MCHReset(void);                                                                // The reset button : memory is kept
void MCHRunFrame(bool draw);
int64_t MCHClock(void);                                                             // Cycles since it was made, to the end of the last line
int64_t MCHNow(void);                                                               // and in the middle of a line
int MCHLineNow(void);
uint32_t MCHFrames(void);                                                           // Since it was last turned on
int MCHFrameTime(void);                                                             // Microseconds
void MCHSet50Hz(int on);
int MCHGet50Hz(void);
void MCHSetQuickTitle(int on);                                                      // Hurry through the 12 seconds of the console's title
int MCHGetQuickTitle(void);
bool MCHIsHurrying(void);                                                           // It is, now
uint8_t MCHPeek(uint16_t address);                                                  // As the Z80 sees it, with no effects
void MCHPoke(uint16_t address,uint8_t data);                                        // RAM, or the cartridge
void MCHBank(void);                                                                 // The cartridge's bank has changed, or the cartridge has
//      col_cartridge.c
typedef struct {
    bool isIn;
    const uint8_t *data;
    int size;                                                                       // A multiple of 16K
    int banks,bank;                                                                 // Of 16K, and which is at $C000. banks is 0 for an ordinary one
    uint32_t check;                                                                 // CRC-32 of its file
    bool usesSpinner;                                                               // Its interrupt routine reads the controllers
    bool isRoller;                                                                  // It is for the Roller Controller
} CARTRIDGE;
extern CARTRIDGE cartridge;
bool CARInitialise(void);
bool CARInsert(const char *name);                                                   // On the storage, or "" for none. Then turn it off and on
bool CARInsertData(const char *name,const uint8_t *data,int size);
const char *CARWhere(void);                                                         // Its name, or ""
const char *CARProblem(void);                                                       // Why it couldn't be
//      col_run.c
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int times);                                                        // 0 is flat out
int MCHGetSpeed(void);
void MCHSetTurbo(int on);                                                           // As fast as it can go, until it is turned off
int MCHGetTurbo(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//      col_video.c
#define VID_SHAPES      (3)
bool VIDInitialise(void);
void VIDLine(const MCHLINE *line);                                                  // It is copied
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDSetShape(int shape);                                                        // Square pixels, or as wide as a television's
int VIDGetShape(void);
const char *VIDShapeName(int shape);
//      col_sound.c
bool AUDInitialise(int sampleRate);
void AUDReset(int64_t now);
void AUDWrite(uint8_t data,int64_t now);
void AUDAdvance(int64_t now);                                                       // It can go as far as this
void AUDFill(int16_t *stereo,int frames);
int AUDTake(int16_t *stereo,int most);                                              // All there is, for -samples : not with AUDFill
//      col_pads.c
enum { PAD_UP = 1,PAD_RIGHT = 2,PAD_DOWN = 4,PAD_LEFT = 8,PAD_FIRE = 16,PAD_FIRE2 = 32,PAD_PURPLE = 64,PAD_BLUE = 128 };
#define PAD_KEY(n)      (0x100 << (n))                                              // The keypad : 0-9, and
#define PAD_STAR        (10)
#define PAD_HASH        (11)
#define PAD_ALL         (0xFFFFF)
#define PAD_LAYOUTS     (3)
#define PAD_MICE        (4)
enum { MOUSE_AUTOMATIC,MOUSE_SPINNER,MOUSE_ROLLER,MOUSE_NOT };
void PADReset(void);
void PADUpdate(void);                                                               // Once a frame
void PADLine(int line);                                                             // and at each line : the spinners
void PADSelect(bool isStick);                                                       // Which half of a controller is read
uint8_t PADRead(int port);
void PADSetGamepad(int n,uint32_t held);                                            // From a gamepad : PAD_xxx
void PADHold(int n,uint32_t held);                                                  // From control.py, and -press
void PADTurn(int n,int steps);                                                      // The spinner : it catches up
void PADMouse(int across,int down,uint32_t held);                                   // How far it has moved, in the display's pixels, and PAD_FIRE, PAD_FIRE2
void PADSetKeys(int layout);                                                        // Whose the keys are
int PADGetKeys(void);
const char *PADKeysName(int layout);
void PADSetMouse(int use);                                                          // MOUSE_xxx
int PADGetMouse(void);
const char *PADMouseName(int use);
void PADShowKeypad(int n,int key);                                                  // Beside the picture : which is chosen, from 1. 0 : not shown
int PADGetKeypad(int n);
