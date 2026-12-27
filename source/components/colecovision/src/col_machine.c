// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_machine.c
//      Purpose :   The ColecoVision's memory, ports, interrupts, and its frames
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Memory :    $0000-$1FFF     The console's ROM
//                  $2000-$5FFF     Nothing : it is for what is joined to the expansion connector
//                  $6000-$7FFF     RAM : 1K, 8 times
//                  $8000-$FFFF     The cartridge. A bigger one has its last 16K at $8000, and any other at $C000 : reading $FFC0-$FFFF
//                                  chooses which, by the address
//
//      Ports :     $80-$9F         Writing : the controllers' keypads are to be read
//                  $A0-$BF         The video chip : even is its memory, odd its control
//                  $C0-$DF         Writing : their sticks are to be read
//                  $E0-$FF         Writing : the sound chip. Reading : a controller, the second if A1 is 1
//
//      Everything is timed in the Z80's cycles, 3579545 a second. A line of the picture is 228 of them, exactly. The display's 240
//      lines are first here, 24 of them the top border. The video chip's interrupt is as the picture's last line ends, and is
//      the Z80's NMI : as that is an edge, a second one needs the chip's status to be read. The controllers' spinners have the other interrupt.
//
//      The Z80 waits a cycle at each opcode (z80_execute.h), and until the sound chip has taken what is written to it : it holds
//      its READY line, which is the Z80's WAIT, for 32 cycles from being selected. That is 31 more than the port takes anyway.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "col_module.h"
#ifdef CPU_DEBUGGER
#include "z80_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define LAST_LINE       (TMS_TOP_BORDER + TMS_ACTIVE_LINES)
#define RAM_SIZE        (0x400)
#define PART_BITS       (10)                                                        // The memory map is in 1Ks
#define PARTS           (0x10000 >> PART_BITS)
#define SOUND_WAIT      (31)
#define ROM_RATE        (0x69)                                                      // Where the ROM has the frames in a second
#define TITLE_FRAMES    (1000)                                                      // The console's title is less than this

static uint8_t *ram,*rom;
static uint8_t *base[PARTS],*writeBase[PARTS];                                      // Less the part's address. NULL : nothing, or look closely
static uint8_t *code[8];                                                            // Where 8Ks are, if they are in one piece
static bool hasROM = false,isOn = false;
static int is50Hz = 0,isQuick = 0;
static bool isTitle = false;                                                        // The console's own ROM is running, before the game
static int64_t lineEnd = 0,ranFrom = 0;                                             // ranFrom : when this call of the Z80 began
static bool wasInterrupt = false;                                                   // The video chip's
static uint32_t framesOn = 0;
static int lineNow = 0;

int64_t KEEPINRAM(MCHNow)(void) { return ranFrom + z80.elapsed; }
int64_t MCHClock(void) { return lineEnd; }
int MCHLineNow(void) { return lineNow; }
uint32_t MCHFrames(void) { return framesOn; }

// *******************************************************************************************
//
//                                   Ports, and the Z80
//
// *******************************************************************************************

/**
 * @brief      The video chip's interrupt may have changed : only its beginning does anything.
 */
static void KEEPINRAM(_VideoInterrupt)(void) {
    const bool is = TMSInterrupt();
    if (is && !wasInterrupt) Z80NMI();
    wasInterrupt = is;
}

static uint8_t KEEPINRAM(_In)(uint8_t port) {
    if ((port & 0xE0) == 0xE0) return PADRead((port >> 1) & 1);
    if ((port & 0xE0) != 0xA0) return 0xFF;
    const uint8_t data = TMSRead(port & 1);
    if (port & 1) _VideoInterrupt();
    return data;
}

static void KEEPINRAM(_Out)(uint8_t port,uint8_t data) {
    switch (port >> 5) {
        case 4: PADSelect(false);break;
        case 5: TMSWrite(port & 1,data);if (port & 1) _VideoInterrupt();break;
        case 6: PADSelect(true);break;
        case 7: AUDWrite(data,MCHNow());break;
    }
}

/**
 * @brief      Memory that isn't there, or the cartridge's last 1K when it has banks.
 */
static uint8_t KEEPINRAM(_ReadSlow)(uint16_t a) {
    if (a < 0xFC00 || cartridge.banks == 0) return 0xFF;
    if (a >= 0xFFC0 && (a & (cartridge.banks - 1)) != cartridge.bank) {
        cartridge.bank = a & (cartridge.banks - 1);
        MCHBank();
        z80.attention = true;
    }
    return cartridge.data[cartridge.bank * 0x4000 + (a & 0x3FFF)];
}

#define Z80_NAME                Z80ExecuteInstructions
#define Z80_CODE(a)             (code[(a) >> 13])
#define Z80_READ_BASE(a)        (base[(a) >> PART_BITS])
#define Z80_WRITE_BASE(a)       (writeBase[(a) >> PART_BITS])
#define Z80_READ_SLOW(a)        _ReadSlow(a)
#define Z80_WRITE_SLOW(a,d)     { (void)(d); }                                      // (There is nothing else to write to.)
#define Z80_WRITE_IS_SLOW(a)    (false)
#define Z80_IN(p)               _In(p)
#define Z80_OUT(p,d)            { _Out(p,d);if (((p) & 0xE0) == 0xE0) cycles += SOUND_WAIT; }
#define Z80_TRAP()              { }
#include "z80_execute.h"

int KEEPINRAM(Z80Execute)(int cycles) {
    #ifdef CPU_DEBUGGER
    return DBGExecute(cycles);
    #else
    return Z80ExecuteInstructions(cycles);
    #endif
}

// *******************************************************************************************
//
//                                          Memory
//
// *******************************************************************************************

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    #endif
}

/**
 * @brief      Put memory somewhere, in 8Ks.
 */
static void _Map(int from,int to,const uint8_t *data) {
    for (int a = from;a < to;a += 1 << PART_BITS) base[a >> PART_BITS] = (data == NULL) ? NULL : (uint8_t *)((uintptr_t)data - from);
    for (int a = from;a < to;a += 0x2000) code[a >> 13] = (data == NULL) ? NULL : (uint8_t *)data + a - from;
}

void MCHBank(void) {
    const uint8_t *d = cartridge.data;
    if (cartridge.banks == 0) { _Map(0x8000,0x10000,d);return; }
    _Map(0x8000,0xC000,d + (cartridge.banks - 1) * 0x4000);
    _Map(0xC000,0x10000,d + cartridge.bank * 0x4000);
    base[PARTS - 1] = NULL;code[7] = NULL;                                          // (So that every read there is seen.)
}

uint8_t MCHPeek(uint16_t a) {
    const uint8_t *p = base[a >> PART_BITS];
    if (p != NULL) return p[a];
    return (a >= 0xFC00 && cartridge.banks != 0) ? cartridge.data[cartridge.bank * 0x4000 + (a & 0x3FFF)] : 0xFF;
}

void MCHPoke(uint16_t a,uint8_t d) {
    uint8_t *p = base[a >> PART_BITS];
    if (p != NULL && a >= MCH_ROM_SIZE) p[a] = d;
}

void MCHSetROM(const uint8_t *data) {
    memcpy(rom,data,MCH_ROM_SIZE);hasROM = true;
    MCHSet50Hz(is50Hz);
}

// *******************************************************************************************
//
//                                     The machine itself
//
// *******************************************************************************************

#ifdef CPU_DEBUGGER
static void _DebuggerLines(int line,char *buffer) {
    static const char *const names[] = { "GI","GII","MC","?","TXT","?","?","?" };
    const int mode = ((TMSGetRegister(1) & 0x10) >> 2) | ((TMSGetRegister(1) & 0x08) >> 2) | ((TMSGetRegister(0) & 2) >> 1);
    buffer[0] = '\0';
    if (line == 0) sprintf(buffer,"LN\t%d\tVA\t%04X",lineNow,TMSGetAddress());
    if (line == 1) sprintf(buffer,"BK\t%d\tVM\t%s",cartridge.bank,names[mode]);
}
#endif

bool MCHInitialise(void) {
    ram = _Allocate(RAM_SIZE);rom = _Allocate(MCH_ROM_SIZE);
    if (ram == NULL || rom == NULL || !CARInitialise()) return false;
    TMSInitialise();
    _Map(0,MCH_ROM_SIZE,rom);
    for (int a = 0x6000;a < 0x8000;a += RAM_SIZE) base[a >> PART_BITS] = writeBase[a >> PART_BITS] = (uint8_t *)((uintptr_t)ram - a);
    MCHBank();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(MCHPeek,_DebuggerLines,MCHReset);
    #endif
    return VIDInitialise();
}

/**
 * @brief      The reset button. The video chip is reset too, and the sound chip can't be.
 */
void MCHReset(void) {
    isOn = hasROM;isTitle = true;
    cartridge.bank = 0;MCHBank();
    TMSReset();PADReset();Z80Reset();
    wasInterrupt = false;framesOn = 0;
    VIDRedraw();
}

/**
 * @brief      Turn it off and on. Its time goes on.
 */
void MCHPower(void) {
    memset(ram,0,RAM_SIZE);
    for (int a = 0;a < TMS_VRAM_SIZE;a++) TMSPokeVRAM(a,0);
    AUDReset(MCHNow());
    MCHReset();
}

/**
 * @brief      At 50Hz the console's ROM says so to the game, in one byte. A European one is the same as an American in all else that is used.
 */
void MCHSet50Hz(int on) { is50Hz = on != 0;if (hasROM) rom[ROM_RATE] = is50Hz ? 50 : 60; }
int KEEPINRAM(MCHGet50Hz)(void) { return is50Hz; }
int KEEPINRAM(MCHFrameTime)(void) { return (int)((int64_t)(is50Hz ? MCH_LINES_50 : MCH_LINES_60) * MCH_LINE * 1000000 / MCH_CLOCK); }

void MCHSetQuickTitle(int on) { isQuick = on != 0; }
int MCHGetQuickTitle(void) { return isQuick; }
bool KEEPINRAM(MCHIsHurrying)(void) { return isQuick && isTitle && cartridge.isIn; }

/**
 * @brief      The Z80, until the line's end.
 */
static void KEEPINRAM(_RunLine)(void) {
    static int64_t now = 0;
    lineEnd += MCH_LINE;
    while (now < lineEnd) {
        ranFrom = now;z80.elapsed = 0;
        now += Z80Execute(lineEnd - now);
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) return;                                               // (The debugger has it stopped, and it is being closed.)
        #endif
    }
    ranFrom = now;z80.elapsed = 0;
}

static void KEEPINRAM(_Draw)(int row) {
    static uint8_t pixels[TMS_LINE_PIXELS];
    static MCHLINE job;
    TMSDrawLine(row,pixels);
    const uint8_t back = TMSGetRegister(7) & 15;
    job.line = row;
    for (int i = 0;i < PAD_PLAYERS;i++) job.keypad[i] = PADGetKeypad(i);
    for (int x = 0;x < TMS_LINE_PIXELS;x += 2) {
        const uint8_t a = pixels[x] ? pixels[x] : back,b = pixels[x+1] ? pixels[x+1] : back;
        job.pixels[x >> 1] = (a << 4) | b;
    }
    VIDLine(&job);
}

void KEEPINRAM(MCHRunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    if (!isOn) return;
    const uint64_t before = z80.totalCycles;
    const int lines = is50Hz ? MCH_LINES_50 : MCH_LINES_60;
    PADUpdate();
    for (int line = 0;line < lines;line++) {
        lineNow = line;
        if (line < TMS_DISPLAY_LINES) { if (draw) _Draw(line); else TMSSkipLine(line); }
        if (line == LAST_LINE) { TMSEndOfPicture();_VideoInterrupt(); }
        PADLine(line);
        _RunLine();
        AUDAdvance(lineEnd);
        #ifdef CPU_DEBUGGER
        if (!COMAppRunning()) break;
        #endif
    }
    if (++framesOn > TITLE_FRAMES || z80.pc >= 0x8000) isTitle = false;
    MCHGetStatistics()->cycles += z80.totalCycles - before;
}
