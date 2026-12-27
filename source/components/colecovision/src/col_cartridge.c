// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      col_cartridge.c
//      Purpose :   Cartridges
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A file is what is in the ROMs, from $8000, with nothing before it. It may be in a ZIP. $AA55 there, either way round, says that it is
//      a game, and the console's ROM starts it : some test programs haven't got it, and with those the console says that there is no cartridge.
//
//      Up to 32K is an ordinary one. A bigger one is a "MegaCart", made since : 64K to 1MB, in banks of 16K. The last of them
//      is always at $8000, so has the $AA55.
//
//      The game's interrupt routine, from $801E, is looked at to see if it uses the spinner : it then reads the
//      controllers itself, or calls the console's routine to. With one that doesn't, an interrupt might stop the game, so the mouse isn't used.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "storage_module.h"
#include "archive_module.h"
#include "col_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define BANK            (0x4000)
#define ORDINARY        (0x8000)
#define MOST_FILE       (1024 * 1024)
#define SLACK           (256)                                                       // A file of 32K can have this much rubbish after it
#define READ_SIZE       (65536)
#define VECTOR          (0x1E)                                                      // $801E, the interrupt routine
#define LOOK            (96)                                                        // How much of that is looked at

CARTRIDGE cartridge;
static uint8_t *image = NULL;
static char where[FS_MAXFILENAMESIZE+1] = "";
static char problem[96] = "";

static const uint32_t rollers[] = { 0x53D2651C,0x5CDB00D3,0x5F20BF49,0 };           // Slither, both of it, and Victory

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    void *p = (size <= ORDINARY) ? heap_caps_malloc(size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL) : NULL; // (Quicker, if there is room)
    return (p != NULL) ? p : heap_caps_malloc(size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static void _Remove(void) {
    memset(image,0xFF,ORDINARY);
    cartridge = (CARTRIDGE){ .data = image,.size = ORDINARY };
    where[0] = '\0';
}

bool CARInitialise(void) {
    image = _Allocate(ORDINARY);
    if (image != NULL) _Remove();
    return image != NULL;
}

const char *CARWhere(void) { return where; }
const char *CARProblem(void) { return problem; }
static bool _Fails(const char *why) { snprintf(problem,sizeof(problem),"%s",why);LOG("%s",problem);return false; }

static uint32_t _Check(const uint8_t *data,int size) {
    uint32_t crc = 0xFFFFFFFF;
    for (int i = 0;i < size;i++) { crc ^= data[i];for (int b = 0;b < 8;b++) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0); }
    return ~crc;
}

static bool _IsGame(const uint8_t *d) { return (d[0] == 0xAA && d[1] == 0x55) || (d[0] == 0x55 && d[1] == 0xAA); }

/**
 * @brief      Whether the interrupt routine has IN A,($FC) or ($FF), or calls the console's routine that does.
 */
static bool _UsesSpinner(const uint8_t *d,int size) {
    int at = VECTOR;
    if (d[at] == 0xC3) {                                                            // JP
        const int to = d[at+1] | (d[at+2] << 8);
        if (to == 0x1F88) return true;
        if (to < 0x8000) return false;
        at = to - 0x8000;
    }
    for (int i = at;i < at + LOOK && i + 2 < size;i++) {
        if (d[i] == 0xDB && d[i+1] >= 0xE0) return true;
        if ((d[i] == 0xCD || d[i] == 0xC3) && ((d[i+1] == 0x88 && d[i+2] == 0x1F) || (d[i+1] == 0x6A && d[i+2] == 0x11))) return true;
        if (d[i] == 0xED && d[i+1] == 0x4D) return false;                           // RETI : that is all of it.
        if (d[i] == 0xC9 && i <= at + 1) return false;
    }
    return false;
}

static bool _IsWanted(const char *name,uint32_t size) {
    const char *dot = strrchr(name,'.');
    return dot != NULL && size <= MOST_FILE && (strcasecmp(dot,".col") == 0 || strcasecmp(dot,".rom") == 0 || strcasecmp(dot,".bin") == 0);
}

bool CARInsertData(const char *name,const uint8_t *data,int size) {
    if (size > 4 && memcmp(data,"PK\x03\x04",4) == 0) {
        ARCENTRY entry;
        if (!ARCFind(data,size,0,_IsWanted,&entry)) return _Fails("There is no .col, .rom or .bin file in the ZIP");
        uint8_t *file = ARCExtract(data,size,&entry);
        if (file == NULL) return _Fails("The ZIP is damaged");
        const bool ok = (entry.size < 4 || memcmp(file,"PK\x03\x04",4) != 0) && CARInsertData(name,file,entry.size);
        free(file);
        return ok;
    }
    CARTRIDGE c = { .isIn = true };
    if (size < 4 || size > MOST_FILE) return _Fails("It isn't the size of a cartridge");
    if (size > ORDINARY && size <= ORDINARY + SLACK && _IsGame(data)) size = ORDINARY;
    if (size > ORDINARY) {
        for (c.banks = 4;c.banks * BANK < size;c.banks *= 2) { }
        if (c.banks * BANK != size || !_IsGame(data + size - BANK)) return _Fails("It is too big, and isn't a MegaCart");
    }
    c.size = (size <= ORDINARY) ? ORDINARY : size;
    uint8_t *p = _Allocate(c.size);
    if (p == NULL) return _Fails("There isn't enough memory for it");
    memset(p,0xFF,c.size);memcpy(p,data,size);
    free(image);image = p;
    c.data = p;c.check = _Check(data,size);
    c.usesSpinner = _UsesSpinner((c.banks == 0) ? p : p + size - BANK,(c.banks == 0) ? ORDINARY : BANK);
    for (int i = 0;rollers[i] != 0;i++) if (rollers[i] == c.check) c.isRoller = true;
    cartridge = c;
    snprintf(where,sizeof(where),"%s",name);
    problem[0] = '\0';
    LOG("%dK, %08X%s%s%s",(size + 1023) / 1024,(unsigned)c.check,c.banks ? ", a MegaCart" : "",c.usesSpinner ? ", with a spinner" : "",
        _IsGame((c.banks == 0) ? p : p + size - BANK) ? "" : ". The console won't start it");
    return true;
}

bool CARInsert(const char *name) {
    if (name[0] == '\0') { _Remove();return true; }
    const int32_t h = FSOpenMode((char *)name,FSMODE_READ);
    if (h < 0) return _Fails("It can't be read");
    const int32_t size = FSSize(h);
    uint8_t *data = (size > 0 && size <= MOST_FILE) ? _Allocate(size) : NULL;
    bool ok = data != NULL;
    for (int32_t at = 0;at < size && ok;at += READ_SIZE) {
        const int32_t count = (size - at < READ_SIZE) ? size - at : READ_SIZE;
        STGLoading();                                                               // Flash the LED
        ok = FSRead(h,data + at,count) == count;
    }
    FSClose(h);
    ok = ok ? CARInsertData(name,data,size) : _Fails("It can't be read");
    free(data);
    return ok;
}
