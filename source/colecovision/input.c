// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, gamepads, the mouse, and starting cartridges
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Escape     Turn it off and on
//      Ctrl-F1         The reset button
//      Ctrl-F12        Turbo
//
//      A gamepad's bottom and right buttons are the left and right fire buttons, and its left and top ones the Super Action Controller's
//      purple and blue. Menu is 1, as that starts most games, and View is *, which plays most again. While a shoulder button is held the keypad is
//      shown beside the picture : the stick chooses a key, and any of the four buttons presses it. The right stick turns the spinner.
//
//      -press is for tests : "60:1 70:- 100:ra/l" holds player 1's key 1 from frame 60 to 70, then right and the left fire button from frame
//      100, when player 2 has left. The letters are u r d l, a b (fire) p c (purple, blue), and 0-9 * #. < and > turn the spinner, 8 steps at once.
//

#include <stdlib.h>
#include <string.h>
#include "colecovision.h"
#include "col_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define DEAD            (64)                                                        // A stick this near its middle is there
#define SPIN_DEAD       (24)
#define SPIN_SLOWER     (400)                                                       // The stick * frames for a step
#define PRESSED_SPIN    (8)
#define CHOOSE          (HIDPAD_A | HIDPAD_B | HIDPAD_X | HIDPAD_Y)
#define SHOULDERS       (HIDPAD_LB | HIDPAD_RB)

static volatile bool powerWanted = false,resetWanted = false,turboWanted = false;
static const char *presses = NULL;                                                  // What is left of -press

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) powerWanted = true;
    if (code == KEY_F1 && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

bool INPStartFile(const char *name) {
    if (!CARInsert(name)) return false;
    MCHPower();
    return true;
}

static const char letters[] = "urdlabpc0123456789*#";                               // PAD_xxx, from bit 0

bool INPSetPresses(const char *text) {
    for (const char *p = text;*p != '\0';) {
        if (strtol(p,(char **)&p,10) < 0 || *p++ != ':') return false;
        p += strspn(p,"urdlabpc0123456789*#/-<>");
        if (*p != '\0' && *p++ != ' ') return false;
    }
    presses = text;
    return true;
}

void INPFrame(uint32_t frame) {
    while (presses != NULL && *presses != '\0') {
        char *p;
        if (frame < strtoul(presses,&p,10)) return;
        uint32_t held[PAD_PLAYERS] = { 0 };
        int n = 0;
        for (p++;*p != '\0' && *p != ' ';p++) {
            if (*p == '/' && n < PAD_PLAYERS - 1) n++;
            if (*p == '<' || *p == '>') PADTurn(n,(*p == '<') ? -PRESSED_SPIN : PRESSED_SPIN);
            const char *letter = strchr(letters,*p);
            if (letter != NULL) held[n] |= 1 << (letter - letters);
        }
        for (int i = 0;i < PAD_PLAYERS;i++) PADHold(i,held[i]);
        presses = (*p == ' ') ? p + 1 : p;
    }
}

/**
 * @brief      The mouse is a spinner, or the ball.
 */
static void _Mouse(void) {
    static int lastX = 0,lastY = 0;
    static bool isKnown = false;
    int32_t x,y,px,py,buttons;
    if (!HIDGetMouseMovement(&x,&y)) return;
    HIDGetMouseStatus(&px,&py,&buttons);
    if (isKnown) PADMouse(x - lastX,y - lastY,((buttons & 1) ? PAD_FIRE : 0) | ((buttons & 2) ? PAD_FIRE2 : 0));
    isKnown = true;lastX = x;lastY = y;
}

/**
 * @brief      The keypad at the side, while a shoulder button is held.
 *
 * @return     The key that is pressed, as PAD_KEY()
 */
static uint32_t _Keypad(int n,uint32_t stick,bool isPressed) {
    static int chosen[PAD_PLAYERS] = { 0,0 };                                       // 0-11, across and then down
    static uint32_t last[PAD_PLAYERS];
    static const uint8_t keys[12] = { 1,2,3,4,5,6,7,8,9,PAD_STAR,0,PAD_HASH };
    const uint32_t moved = stick & ~last[n];
    last[n] = stick;
    if ((moved & PAD_LEFT) && chosen[n] % 3 > 0) chosen[n]--;
    if ((moved & PAD_RIGHT) && chosen[n] % 3 < 2) chosen[n]++;
    if ((moved & PAD_UP) && chosen[n] >= 3) chosen[n] -= 3;
    if ((moved & PAD_DOWN) && chosen[n] < 9) chosen[n] += 3;
    PADShowKeypad(n,chosen[n] + 1);
    return isPressed ? PAD_KEY(keys[chosen[n]]) : 0;
}

static void _Gamepad(int n) {
    static int turned[PAD_PLAYERS];
    static uint32_t lastFrame[PAD_PLAYERS];
    const HIDGAMEPAD *p = HIDReadGamepad(n);
    if (p == NULL || !p->connected) { PADSetGamepad(n,0);PADShowKeypad(n,0);return; }
    const int x = (p->dx != 0) ? p->dx * 128 : p->lx,y = (p->dy != 0) ? p->dy * 128 : p->ly;
    const uint32_t stick = ((x < -DEAD) ? PAD_LEFT : 0) | ((x > DEAD) ? PAD_RIGHT : 0) | ((y < -DEAD) ? PAD_UP : 0) | ((y > DEAD) ? PAD_DOWN : 0);
    if (p->buttons & SHOULDERS) { PADSetGamepad(n,_Keypad(n,stick,(p->buttons & CHOOSE) != 0));return; }
    PADShowKeypad(n,0);
    PADSetGamepad(n,stick | ((p->buttons & HIDPAD_A) ? PAD_FIRE : 0) | ((p->buttons & HIDPAD_B) ? PAD_FIRE2 : 0) |
                  ((p->buttons & HIDPAD_X) ? PAD_PURPLE : 0) |
                  ((p->buttons & HIDPAD_Y) ? PAD_BLUE : 0) | ((p->buttons & HIDPAD_MENU) ? PAD_KEY(1) : 0) | ((p->buttons & HIDPAD_VIEW) ? PAD_KEY(PAD_STAR) : 0));
    const uint32_t frame = MCHGetStatistics()->frames;
    if (frame == lastFrame[n]) return;                                              // The spinner turns so far each frame
    lastFrame[n] = frame;
    if (!cartridge.usesSpinner || abs(p->rx) < SPIN_DEAD) { turned[n] = 0;return; }
    turned[n] += p->rx * PRESSED_SPIN;
    PADTurn(n,turned[n] / SPIN_SLOWER);turned[n] %= SPIN_SLOWER;
}

void INPUpdate(void) {
    for (int i = 0;i < PAD_PLAYERS;i++) _Gamepad(i);
    _Mouse();
    if (turboWanted) { turboWanted = false;MCHSetTurbo(!MCHGetTurbo()); }
    if (powerWanted) { powerWanted = false;MCHPower(); }
    if (resetWanted) { resetWanted = false;MCHReset(); }
}
