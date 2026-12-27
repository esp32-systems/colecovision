// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_pads.c
//      Purpose :   The two controllers, and their spinners
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A controller has two halves, and the last write to $80-$9F or $C0-$DF chooses which is read. 0 is pressed :
//
//          The stick       Bits 0-3 up, right, down, left ; bit 6 the left fire button
//          The keypad      Bits 0-3 a code ; bit 6 the right fire button
//
//      Keys pressed together pull down the same four lines, so they make some other code. The Super Action Controller's third and
//      fourth buttons, purple and blue, are two codes that no key has.
//
//      A spinner (the Super Action Controller's, the steering wheel, or one direction of the Roller Controller's ball) pulls bit 4 down at each
//      step, and interrupts the Z80. Bit 5 then says which way : 1 is right, or down. Each step here is 4 lines long and the next is at least 4
//      after, so there can be 32 of them in a frame. The interrupt goes when the controller has been read, or the step ends.
//

#include "common_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "col_module.h"

#define STEP_LINES      (8)                                                         // A power of 2 : half of it on
#define MOST_STEPS      (40)                                                        // Waiting to be done
#define MOUSE_STEP      (4)                                                         // The mouse's pixels for a step
#define KEY_STEPS       (4)                                                         // In a frame, while a key turns it

typedef struct { uint8_t code;uint32_t button; } KEYBUTTON;

static const KEYBUTTON arrows[] = {
    { KEY_LEFT,PAD_LEFT },{ KEY_RIGHT,PAD_RIGHT },{ KEY_UP,PAD_UP },{ KEY_DOWN,PAD_DOWN },
    { KEY_Z,PAD_FIRE },{ KEY_SPACE,PAD_FIRE },{ KEY_X,PAD_FIRE2 },{ KEY_C,PAD_PURPLE },{ KEY_V,PAD_BLUE },{ 0,0 }
};
static const KEYBUTTON letters[] = {
    { KEY_A,PAD_LEFT },{ KEY_D,PAD_RIGHT },{ KEY_W,PAD_UP },{ KEY_S,PAD_DOWN },
    { KEY_G,PAD_FIRE },{ KEY_H,PAD_FIRE2 },{ KEY_J,PAD_PURPLE },{ KEY_K,PAD_BLUE },{ 0,0 }
};
static const KEYBUTTON keypads[PAD_PLAYERS][25] = {{                                // The first's are always there
    { KEY_0,PAD_KEY(0) },{ KEY_1,PAD_KEY(1) },{ KEY_2,PAD_KEY(2) },{ KEY_3,PAD_KEY(3) },{ KEY_4,PAD_KEY(4) },{ KEY_5,PAD_KEY(5) },
    { KEY_6,PAD_KEY(6) },{ KEY_7,PAD_KEY(7) },{ KEY_8,PAD_KEY(8) },{ KEY_9,PAD_KEY(9) },{ KEY_MINUS,PAD_KEY(PAD_STAR) },{ KEY_EQUAL,PAD_KEY(PAD_HASH) },
    { KEY_KP0,PAD_KEY(0) },{ KEY_KP1,PAD_KEY(1) },{ KEY_KP2,PAD_KEY(2) },{ KEY_KP3,PAD_KEY(3) },{ KEY_KP4,PAD_KEY(4) },{ KEY_KP5,PAD_KEY(5) },
    { KEY_KP6,PAD_KEY(6) },{ KEY_KP7,PAD_KEY(7) },{ KEY_KP8,PAD_KEY(8) },{ KEY_KP9,PAD_KEY(9) },{ KEY_KPASTERISK,PAD_KEY(PAD_STAR) },
    { KEY_KPDOT,PAD_KEY(PAD_HASH) },{ 0,0 }
},{
    { KEY_F1,PAD_KEY(1) },{ KEY_F2,PAD_KEY(2) },{ KEY_F3,PAD_KEY(3) },{ KEY_F4,PAD_KEY(4) },{ KEY_F5,PAD_KEY(5) },{ KEY_F6,PAD_KEY(6) },
    { KEY_F7,PAD_KEY(7) },{ KEY_F8,PAD_KEY(8) },{ KEY_F9,PAD_KEY(9) },{ KEY_F10,PAD_KEY(0) },{ KEY_F11,PAD_KEY(PAD_STAR) },{ KEY_F12,PAD_KEY(PAD_HASH) },{ 0,0 }
}};
static const struct { const char *name;const KEYBUTTON *keys[PAD_PLAYERS]; } layouts[PAD_LAYOUTS] = {
    { "Arrows 1, WASD 2",{ arrows,letters } },
    { "WASD 1, arrows 2",{ letters,arrows } },
    { "Only the keypad",{ NULL,NULL } }
};
static const char *const mice[PAD_MICE] = { "Automatic","Spinner, wheel","Roller","Not used" };

static const uint8_t codes[12] = { 0x0A,0x0D,0x07,0x0C,0x02,0x03,0x0E,0x05,0x01,0x0B,0x09,0x06 }; // 0-9, * and #
#define NO_CODE         (0x0F)
#define PURPLE_CODE     (0x08)
#define BLUE_CODE       (0x04)

static int layout = 0,mouse = MOUSE_AUTOMATIC;
static uint32_t pads[PAD_PLAYERS],held[PAD_PLAYERS],mouseHeld;
static uint8_t halves[PAD_PLAYERS][2];                                              // The keypad's bits, and the stick's
static uint8_t spinner[PAD_PLAYERS] = { 0x30,0x30 };                                // Bits 4 and 5
static int waiting[PAD_PLAYERS];                                                    // Steps to do
static int parts[PAD_PLAYERS];                                                      // The mouse's, less than a step
static int isStick = 0;
static int keypad[PAD_PLAYERS];

void PADSetGamepad(int n,uint32_t b) { pads[n] = b; }
void PADHold(int n,uint32_t b) { held[n] = b; }
void PADSetKeys(int n) { layout = n; }
int PADGetKeys(void) { return layout; }
const char *PADKeysName(int n) { return layouts[n].name; }
void PADSetMouse(int n) { mouse = n;mouseHeld = 0; }
int PADGetMouse(void) { return mouse; }
const char *PADMouseName(int n) { return mice[n]; }
void PADShowKeypad(int n,int key) { keypad[n] = key; }
int KEEPINRAM(PADGetKeypad)(int n) { return keypad[n]; }

void PADTurn(int n,int steps) {
    waiting[n] += steps;
    if (waiting[n] > MOST_STEPS) waiting[n] = MOST_STEPS;
    if (waiting[n] < -MOST_STEPS) waiting[n] = -MOST_STEPS;
}

static bool _HasSpinner(void) { return (mouse == MOUSE_AUTOMATIC) ? cartridge.usesSpinner : mouse != MOUSE_NOT; }

void PADMouse(int across,int down,uint32_t buttons) {
    if (!_HasSpinner()) return;
    mouseHeld = buttons;
    const bool isRoller = mouse == MOUSE_ROLLER || (mouse == MOUSE_AUTOMATIC && cartridge.isRoller);
    parts[0] += across;PADTurn(0,parts[0] / MOUSE_STEP);parts[0] %= MOUSE_STEP;
    if (isRoller) { parts[1] -= down;PADTurn(1,parts[1] / MOUSE_STEP);parts[1] %= MOUSE_STEP; }
}

static void _MakeHalves(int n,uint32_t b) {
    if ((b & (PAD_LEFT | PAD_RIGHT)) == (PAD_LEFT | PAD_RIGHT)) b &= ~(PAD_LEFT | PAD_RIGHT); // (A stick can't. A keyboard can.)
    if ((b & (PAD_UP | PAD_DOWN)) == (PAD_UP | PAD_DOWN)) b &= ~(PAD_UP | PAD_DOWN);
    uint8_t code = NO_CODE;
    for (int i = 0;i < 12;i++) if (b & PAD_KEY(i)) code &= codes[i];
    if (b & PAD_PURPLE) code &= PURPLE_CODE;
    if (b & PAD_BLUE) code &= BLUE_CODE;
    halves[n][0] = code | ((b & PAD_FIRE2) ? 0 : 0x40);
    halves[n][1] = (~b & 15) | ((b & PAD_FIRE) ? 0 : 0x40);
}

static uint32_t _Keys(const KEYBUTTON *k) {
    uint32_t b = 0;
    for (;k != NULL && k->code != 0;k++) if (KBDIsUSBKeyDown(k->code)) b |= k->button;
    return b;
}

void PADUpdate(void) {
    const bool isCommand = KBDIsUSBKeyDown(KEY_LEFTCTRL) || KBDIsUSBKeyDown(KEY_RIGHTCTRL); // (Ctrl-F1 and others are the emulator's.)
    for (int n = 0;n < PAD_PLAYERS;n++) {
        uint32_t b = pads[n] | held[n] | ((n == 0) ? mouseHeld : 0);
        if (!isCommand) b |= _Keys(layouts[layout].keys[n]) | _Keys(keypads[n]);
        _MakeHalves(n,b);
    }
    if (_HasSpinner()) PADTurn(0,(KBDIsUSBKeyDown(KEY_DOT) ? KEY_STEPS : 0) - (KBDIsUSBKeyDown(KEY_COMMA) ? KEY_STEPS : 0));
}

void PADReset(void) {
    isStick = 0;
    for (int n = 0;n < PAD_PLAYERS;n++) { waiting[n] = 0;spinner[n] = 0x30;_MakeHalves(n,0); }
}

void KEEPINRAM(PADLine)(int line) {
    for (int isStart = 0;isStart < 2;isStart++) for (int n = 0;n < PAD_PLAYERS;n++) { // One ends as the other's starts, so ends are first.
        const int part = (line + n * STEP_LINES / 2) & (STEP_LINES - 1);
        if (!isStart && part == STEP_LINES / 2 && spinner[n] != 0x30) { spinner[n] = 0x30;Z80SetIRQ(false); }
        if (!isStart || part != 0 || waiting[n] == 0) continue;
        spinner[n] = (waiting[n] > 0) ? 0x00 : 0x20;                                // (Turbo goes right with the count falling.)
        waiting[n] += (waiting[n] > 0) ? -1 : 1;
        Z80SetIRQ(true);
    }
}

void KEEPINRAM(PADSelect)(bool stick) { isStick = stick; }

uint8_t KEEPINRAM(PADRead)(int port) {
    if (z80.irq && spinner[port] != 0x30) Z80SetIRQ(false);
    return halves[port][isStick] | spinner[port];
}
