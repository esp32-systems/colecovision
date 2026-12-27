// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      gamepad.c
//      Purpose :   Check what gamepads and the mouse do (input.c), without having any
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      input.c is included here, and what it calls is below. "make -C source/tests/colecovision" runs it.
//

#include <stdio.h>
#include "../../colecovision/input.c"

CARTRIDGE cartridge;
static HIDGAMEPAD pad = { .connected = true };
static MCHSTATISTICS statistics;
static uint32_t held = 0,mouseHeld = 0;
static int shown = 0,turned = 0,across = 0,down = 0,mouseX = 0,mouseY = 0;

HIDGAMEPAD *HIDReadGamepad(uint32_t n) { return n == 0 ? &pad : NULL; }
bool HIDGetMouseMovement(int32_t *x,int32_t *y) { *x = mouseX;*y = mouseY;return true; }
void HIDGetMouseStatus(int32_t *x,int32_t *y,int32_t *b) { *x = *y = 0;*b = 1; }
void PADSetGamepad(int n,uint32_t buttons) { if (n == 0) held = buttons; }
void PADShowKeypad(int n,int key) { if (n == 0) shown = key; }
void PADTurn(int n,int steps) { if (n == 0) turned += steps; }
void PADMouse(int x,int y,uint32_t b) { across += x;down += y;mouseHeld = b; }
void PADHold(int n,uint32_t buttons) { }
MCHSTATISTICS *MCHGetStatistics(void) { return &statistics; }
void MCHPower(void) { }
void MCHReset(void) { }
void MCHSetTurbo(int on) { }
int MCHGetTurbo(void) { return 0; }
bool MENKey(uint8_t code) { return false; }
void KBDSetKeyHandler(KBDKEYHANDLER handler) { }
bool CARInsert(const char *name) { return true; }

static int wrong = 0;
static void _Check(const char *name,int is,int should) { if (is != should) { wrong++;printf("%s : %x, and it should be %x\n",name,is,should); } }
static void _Buttons(uint32_t buttons,int dx,int dy) { pad.buttons = buttons;pad.dx = dx;pad.dy = dy;statistics.frames++;INPUpdate(); }

int main(void) {
    static const struct { uint32_t button,is; } buttons[] = { { HIDPAD_A,PAD_FIRE },{ HIDPAD_B,PAD_FIRE2 },{ HIDPAD_X,PAD_PURPLE },{ HIDPAD_Y,PAD_BLUE },
                                                              { HIDPAD_MENU,PAD_KEY(1) },{ HIDPAD_VIEW,PAD_KEY(PAD_STAR) } };
    for (int i = 0;i < 6;i++) { _Buttons(buttons[i].button,0,0);_Check("A button",held,buttons[i].is); }
    _Buttons(0,1,-1);_Check("Up and right",held,PAD_UP | PAD_RIGHT);
    _Buttons(0,-1,1);_Check("Down and left",held,PAD_DOWN | PAD_LEFT);
    _Buttons(0,0,0);pad.lx = 100;_Buttons(0,0,0);_Check("The stick",held,PAD_RIGHT);pad.lx = 40;_Buttons(0,0,0);_Check("The stick, near the middle",held,0);pad.lx = 0;
    _Check("No keypad",shown,0);
    static const uint8_t order[12] = { 1,2,3,6,5,4,7,8,9,PAD_HASH,0,PAD_STAR };     // To and fro, down the keypad
    static const int8_t moves[12] = { 0,1,1,2,-1,-1,2,1,1,2,-1,-1 };                // 2 is down
    for (int i = 0;i < 12;i++) {
        _Buttons(HIDPAD_LB,moves[i] == 2 ? 0 : moves[i],moves[i] == 2 ? 1 : 0);
        _Check("Only moving",held,0);
        _Buttons(HIDPAD_LB,0,0);_Buttons(HIDPAD_LB | HIDPAD_A,0,0);_Check("A key",held,PAD_KEY(order[i]));
    }
    _Check("It is shown",shown,10);
    _Buttons(0,0,0);_Check("and goes",shown,0);
    pad.rx = 127;for (int i = 0;i < 60;i++) _Buttons(0,0,0);
    _Check("No spinner in this game",turned,0);
    cartridge.usesSpinner = true;for (int i = 0;i < 60;i++) _Buttons(0,0,0);
    _Check("The right stick turns it",turned > 100 && turned < 200,1);
    mouseX = 7;mouseY = -3;INPUpdate();
    _Check("The mouse",across == 7 && down == -3 && mouseHeld == PAD_FIRE,1);
    printf(wrong == 0 ? "The gamepad and mouse are right\n" : "%d are wrong\n",wrong);
    return wrong != 0;
}
