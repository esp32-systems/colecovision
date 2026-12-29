#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Check the memory, frames, interrupts, picture, sound, controllers and cartridges
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py              It needs nothing else, and not the console's ROM : there is a small one here instead.
#
#       A test is a program in a cartridge, as bytes : there are few enough of them. It leaves its answers in RAM, from $7000, or in the
#       picture or the sound, which are saved when the emulator ends.
#
# *******************************************************************************************
# *******************************************************************************************

import math,os,struct,subprocess,sys,tempfile,zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE,"../../../build/colecovision")
CLOCK = 3579545
RATE = 48000
wrong = 0

def Check(name,ok,why = ""):
    global wrong
    wrong += not ok
    print("{0:<56} {1} {2}".format(name,"ok" if ok else "WRONG","" if ok else why))

# *******************************************************************************************
#
#                                    Making programs
#
# *******************************************************************************************

class Code:
    """Bytes from an address. A string is a label's address, as a word, and Label() says where it is. Rel() is a jump back."""
    def __init__(self,at):
        self.at,self.data,self.labels,self.wanted = at,bytearray(),{},[]
    def __call__(self,*items):
        for i in items:
            if isinstance(i,str): self.wanted.append((len(self.data),i));self.data += b"\0\0"
            else: self.data.append(i & 0xFF)
        return self
    def Label(self,name): self.labels[name] = self.at + len(self.data);return self
    def Rel(self,opcode,name): return self(opcode,self.labels[name] - (self.at + len(self.data) + 2))
    def Bytes(self):
        d = bytearray(self.data)
        for at,name in self.wanted: struct.pack_into("<H",d,at,self.labels[name])
        return bytes(d)

def ROM():                                                                      # Starts the cartridge as the real one does with $55AA
    r = bytearray(b"\xFF" * 0x2000)
    r[0:10] = bytes([ 0x31,0xB9,0x73,0x2A,0x0A,0x80,0xE9,0,0,0 ])               # ld sp : ld hl,($800A) : jp (hl)
    r[0x38:0x3B] = b"\xC3\x1E\x80";r[0x66:0x69] = b"\xC3\x21\x80";r[0x69] = 60
    return bytes(r)

NOTHING = [ 0xED,0x4D ]

def Cartridge(program,nmi = [ 0xED,0x45 ],interrupt = NOTHING,size = 0x8000):
    """program(c) adds to the code. The NMI and interrupt routines are bytes."""
    c = Code(0x8000)
    c(0x55,0xAA,0,0,0,0,0,0,0,0,"start",*[ 0 ] * 18)                            # $801E : the interrupts
    c(0xC3,"int",0xC3,"nmi")
    c.Label("nmi")(*nmi).Label("int")(*interrupt).Label("start")
    program(c)
    c.Label("stop").Rel(0x18,"stop")
    return c.Bytes().ljust(size,b"\xFF")

def Registers(c,values):                                                        # The video chip's
    for r,v in values.items(): c(0x3E,v,0xD3,0xBF,0x3E,0x80 | r,0xD3,0xBF)

def Put(c,address,data):                                                        # In its memory
    c(0x3E,address & 0xFF,0xD3,0xBF,0x3E,0x40 | (address >> 8),0xD3,0xBF)
    for b in data: c(0x3E,b,0xD3,0xBE)

def Run(cartridge,*options,frames = 60,name = "test.col",ok = True):
    """Run it, and what it left : the Z80's memory, the picture as 1280 x 720 of 3 bytes, the samples, and what it said."""
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(d + "/systems/roms/colecovision")
        with open(d + "/systems/roms/colecovision/313_10031-4005_73108a.u2","wb") as h: h.write(ROM())
        with open(os.path.join(d,name),"wb") as h: h.write(cartridge)
        r = subprocess.run([ PROGRAM,"-storage",d,"-headless","-speed","0","-frames",str(frames),"-load",os.path.join(d,name),"-dump",d + "/m",
                             "-screenshot",d + "/p","-samples",d + "/s","-shape","0" ] + list(options),capture_output = True,text = True,timeout = 60)
        if r.returncode != 0:
            if ok: sys.exit("It failed : " + r.stdout + r.stderr)
            return None,None,None,r.stdout
        memory,picture,sound = [ open(d + "/" + f,"rb").read() for f in "mps" ]
        s = struct.unpack("<{0}h".format(len(sound) // 2),sound)[::2]
        return memory,picture[picture.index(b"255\n") + 4:],s,r.stdout

def Pixel(picture,x,y):                                                         # Of the 256 x 192
    at = ((y + 24) * 3 + 1) * 1280 + 160 + (x + 32) * 3 + 1
    return picture[at * 3:at * 3 + 3].hex()

# *******************************************************************************************
#
#                                         Memory, and time
#
# *******************************************************************************************

def Memory():
    def Program(c):
        c(0x3E,0x5A,0x32,0x00,0x60,0x3A,0x00,0x7C,0x32,0x00,0x70)               # RAM : $6000 is $7C00 and $7000
        c(0x3E,0x12,0x32,0x00,0x90,0x3A,0x00,0x90,0x32,0x01,0x70)               # ROM can't be written
        c(0x3A,0x00,0x30,0x32,0x02,0x70)                                        # Nothing is at $3000
        c(0x3A,0x69,0x00,0x32,0x03,0x70)
    m,p,s,t = Run(Cartridge(Program))
    Check("RAM is there 8 times",m[0x7000] == 0x5A and m[0x6C00] == 0x5A)
    Check("A cartridge can't be written, and nothing is at $3000",m[0x7001] == 0xFF and m[0x7002] == 0xFF)
    m2,p,s,t = Run(Cartridge(Program),"-50hz")
    Check("The ROM says 60, and 50 at 50Hz",(m[0x7003],m2[0x7003]) == (60,50),str((m[0x7003],m2[0x7003])))

def Frames():
    # Each NMI keeps what a loop has counted. The loop is inc de (7) : jp (11), so 18 cycles ; the NMI takes 12 + 11 for its jump, and the rest.
    nmi = [ 0xF5,0xDB,0xBF,0x7B,0x32,0x00,0x70,0x7A,0x32,0x01,0x70,0x11,0x00,0x00,0x3A,0x02,0x70,0x3C,0x32,0x02,0x70,0xF1,0xED,0x45 ]
    taken = 12 + 11 + 11 + 12 + 12 + 5 + 14 + 5 + 14 + 11 + 14 + 5 + 14 + 11 + 16
    def Program(c):
        Registers(c,{ 1:0x20 })
        c(0x11,0,0).Label("loop")(0x13,0xC3,"loop")
    for options,lines in (([],262),([ "-50hz" ],313)):
        m,p,s,t = Run(Cartridge(Program,nmi),*options)
        cycles = (m[0x7000] | (m[0x7001] << 8)) * 18 + taken
        Check("A frame is {0} lines of 228 cycles".format(lines),abs(cycles - lines * 228) <= 18,"{0}, not {1}".format(cycles,lines * 228))
        # (The picture that is saved at the end is a frame more.)
        Check("There is one NMI in each",m[0x7002] == 61,str(m[0x7002]))

    def Sound(c):                                                               # The same, with one byte for the sound chip in the loop
        Registers(c,{ 1:0x20 })
        c(0x11,0,0,0x3E,0x9F).Label("loop")(0xD3,0xFF,0x13,0xC3,"loop")
    m,p,s,t = Run(Cartridge(Sound,nmi))
    cycles = (m[0x7000] | (m[0x7001] << 8)) * (18 + 12 + 31) + taken
    Check("The sound chip holds the Z80 for 31 more cycles",abs(cycles - 262 * 228) <= 61,str(cycles))

    def Edge(c):                                                                # The interrupt is turned on when F is already set
        Registers(c,{ 1:0x00 })
        c(0x01,0,0).Label("wait")(0x0B,0x78,0xB1).Rel(0x20,"wait")              # (More than a frame)
        Registers(c,{ 1:0x20 })
        c(0x01,0,0).Label("more")(0x0B,0x78,0xB1).Rel(0x20,"more")
        Registers(c,{ 1:0x00 });Registers(c,{ 1:0x20 })                         # Off and on again is another edge
    m,p,s,t = Run(Cartridge(Edge,[ 0x3A,0x00,0x70,0x3C,0x32,0x00,0x70,0xED,0x45 ]),frames = 200)
    Check("The NMI is an edge, and needs F to be read",m[0x7000] == 2,str(m[0x7000]))

# *******************************************************************************************
#
#                                            The picture
#
# *******************************************************************************************

SCREEN = { 0:0,1:0xC2,2:6,3:0x80,4:0,5:0x36,6:7,7:1 }                           # 16 x 16 sprites, from $1B00 and $3800

def Sprites():
    def Program(c):
        Registers(c,{ **SCREEN,1:0x82 })
        Put(c,0x1B00,[ 49,50,0,0, 49,50,0,8, 49,58,0,3, 99,10,0,2, 99,40,0,4, 99,70,0,5, 99,100,0,7, 99,130,0,8, 0xD0,0,0,0, 149,100,0,15 ])
        Put(c,0x3800,[ 0xFF ] * 32)
        c(0xDB,0xBF)
        Registers(c,{ 1:0xC2 })
        c(0x01,0,0).Label("wait")(0x0B,0x78,0xB1).Rel(0x20,"wait")
        c(0xDB,0xBF,0x32,0x00,0x70)
    m,p,s,t = Run(Cartridge(Program),frames = 200)
    Check("One sprite shows through a transparent one",Pixel(p,52,55) == "fc5554",Pixel(p,52,55))
    Check("and is over a later one",Pixel(p,60,55) == "fc5554" and Pixel(p,70,55) == "5edc78",Pixel(p,70,55))
    Check("It is from the line after its Y",Pixel(p,52,49) == "000000" and Pixel(p,52,50) == "fc5554" and Pixel(p,52,65) == "fc5554" and Pixel(p,52,66) == "000000")
    Check("The fifth in a line isn't there",Pixel(p,105,105) == "42ebf5" and Pixel(p,135,105) == "000000",Pixel(p,135,105))
    Check("A Y of $D0 ends them",Pixel(p,105,155) == "000000")
    Check("The status has the fifth's number, and that two touched",m[0x7000] & 0x7F == 0x67,"{0:02X}".format(m[0x7000]))

    def Early(c):
        Registers(c,{ **SCREEN,1:0xC3 })                                  # Twice the size, and 32 to the left
        Put(c,0x1B00,[ 49,40,0,0x89, 0xE0,100,0,6, 0xF0,200,0,6, 0xD0 ])
        Put(c,0x3800,[ 0xFF ] * 32)
    m,p,s,t = Run(Cartridge(Early))
    Check("Twice the size, and 32 to the left",[ Pixel(p,x,60) for x in (7,8,39,40) ] == [ "000000","ff7978","ff7978","000000" ])
    Check("From above the top",Pixel(p,110,0) == "d4524d" and Pixel(p,110,1) == "000000" and Pixel(p,210,15) != "000000" and Pixel(p,210,17) == "000000",
          str([ Pixel(p,110,0),Pixel(p,110,1),Pixel(p,210,15),Pixel(p,210,17) ]))

def Masks():
    def Program(c):                                                             # Graphics II, with R3's mask at its least : only 8 characters
        Registers(c,{ 0:2,1:0x80,2:6,3:0x80,4:0,5:0x36,6:7,7:1 })
        Put(c,0x1800,[ 8,9 ]);Put(c,0x1B00,[ 0xD0 ])
        Put(c,0x0000,[ 0xFF ] * 8 + [ 0 ] * 8);Put(c,0x0040,[ 0 ] * 8 + [ 0xFF ] * 8);Put(c,0x2000,[ 0x64 ] * 16)
        Registers(c,{ 1:0xC0 })
    m,p,s,t = Run(Cartridge(Program))
    Check("Graphics II : R3 masks the patterns as well",Pixel(p,3,3) == "d4524d" and Pixel(p,11,3) == "5455ed",Pixel(p,3,3) + " " + Pixel(p,11,3))
    def Address(c):                                                             # $1234 is the address, then R7 = 1 makes it $0701
        Put(c,0x1234,[]);Registers(c,{ 7:1 });c(0x3E,0x99,0xD3,0xBE)            # The byte goes there
        Registers(c,{ 7:1 });c(0x3E,0x01,0xD3,0xBF,0x3E,0x07,0xD3,0xBF,0xDB,0xBE,0x32,0x00,0x70)
    Check("Writing a register moves the address too",Run(Cartridge(Address))[0][0x7000] == 0x99)

# *******************************************************************************************
#
#                                             The sound
#
# *******************************************************************************************

def Pitch(s):                                                                   # How often it goes up through its middle, a second
    middle = (max(s) + min(s)) / 2
    ups = [ i + (middle - s[i]) / (s[i + 1] - s[i]) for i in range(len(s) - 1) if s[i] < middle <= s[i + 1] ]
    return 0 if len(ups) < 2 else (len(ups) - 1) * RATE / (ups[-1] - ups[0])

def Play(*data):
    def Program(c):
        for b in [ 0x9F,0xBF,0xDF,0xFF ] + list(data): c(0x3E,b,0xD3,0xFF)
    return Run(Cartridge(Program),frames = 90)[2][RATE // 4:RATE * 5 // 4]

def Tone(channel,n,volume = 0): return [ 0x80 | (channel << 5) | (n & 15),n >> 4,0x90 | (channel << 5) | volume ]

def Sound():
    for channel,n in ((0,254),(1,1000),(2,40),(0,0)):
        is_,should = Pitch(Play(*Tone(channel,n))),CLOCK / 32 / (n or 1024)
        Check("Tone {0} at {1} is {2:.1f}Hz".format(channel + 1,n,should),abs(is_ - should) < should * 0.001,"{0:.1f}".format(is_))
    loud = [ max(s) - min(s) for s in (Play(*Tone(0,254,v)) for v in range(16)) ]
    steps = [ 20 * math.log10(loud[v] / loud[v + 1]) for v in range(14) ]
    Check("Each volume is 2dB less, and 15 is off",all(abs(d - 2) < 0.05 for d in steps) and loud[15] == 0,str([ round(d,2) for d in steps ]))
    s = [ v for v in Play(*Tone(0,254),*Tone(1,254),*Tone(2,254),0xE4,0xF0) ]
    Check("All four at their loudest fit",max(s) < 32767 and min(s) > -32768 and max(s) - min(s) > 50000,"{0} {1}".format(min(s),max(s)))
    for rate,clocks in ((0,512),(1,1024),(2,2048)):                             # Periodic : 1 in 15 of the noise's steps
        is_,should = Pitch(Play(0xE0 | rate,0xF0)),CLOCK / clocks / 15
        Check("Periodic noise {0} is {1:.1f}Hz".format(rate,should),abs(is_ - should) < should * 0.002,"{0:.1f}".format(is_))
    is_,should = Pitch(Play(*Tone(2,100,15),0xE3,0xF0)),CLOCK / 32 / 100 / 15
    Check("Periodic noise from tone 3 is {0:.1f}Hz".format(should),abs(is_ - should) < should * 0.002,"{0:.1f}".format(is_))
    s = Play(0xE6,0xF0)                                                         # White : 15 bits, so 32767 steps, the next from bits 0 and 1
    step = RATE * 2048 / CLOCK
    middle = (max(s) + min(s)) / 2
    start = next(i for i in range(1,len(s)) if (s[i - 1] > middle) != (s[i] > middle))
    bits = [ int(s[int(start + (k + 0.5) * step)] > middle) for k in range(1500) ]
    follows = sum(bits[k + 15] == bits[k] ^ bits[k + 1] for k in range(1485))
    Check("White noise is the chip's : each bit is from the 15th and 14th before",follows == 1485,"{0} of 1485".format(follows))
    s = Play(*Tone(0,1,5))
    Check("A tone of 1 is steady, for playing samples",max(s) == min(s) and max(s) > 0,"{0} {1}".format(min(s),max(s)))

# *******************************************************************************************
#
#                                 Controllers, and cartridges
#
# *******************************************************************************************

def Controllers():
    nmi = [ 0xF5,0xDB,0xBF,0xD3,0x80,0xDB,0xFC,0x32,0x00,0x70,0xDB,0xFF,0x32,0x01,0x70,0xD3,0xC0,0xDB,0xFC,0x32,0x02,0x70,0xDB,0xFF,0x32,0x03,0x70,0xF1,0xED,0x45 ]
    def Program(c): Registers(c,{ 1:0x20 })
    def Held(text): return Run(Cartridge(Program,nmi),"-press","10:" + text,frames = 20)[0][0x7000:0x7004]
    codes = { "0":10,"1":13,"2":7,"3":12,"4":2,"5":3,"6":14,"7":5,"8":1,"9":11,"*":9,"#":6,"p":8,"c":4 }
    Check("Nothing is held",Held("-") == b"\x7F\x7F\x7F\x7F",Held("-").hex())
    Check("The keypad's codes",all(Held(k)[0] == 0x70 | v for k,v in codes.items()))
    Check("and the second's",all(Held("/" + k) == bytes([ 0x7F,0x70 | v,0x7F,0x7F ]) for k,v in codes.items()))
    sticks = { "u":1,"r":2,"d":4,"l":8,"a":0x40 }
    Check("The stick, and the left button",all(Held(k)[2] == 0x7F - v for k,v in sticks.items()))
    Check("and the second's",all(Held("/" + k)[3] == 0x7F - v for k,v in sticks.items()))
    Check("The right button is with the keypad",Held("b") == b"\x3F\x7F\x7F\x7F")

    interrupt = [ 0xF5,0xE5 ]                                                   # As the console's ROM does : bit 4 is which, bit 5 is left
    for port,at in ((0xFC,0x00),(0xFF,0x01)):
        interrupt += [ 0xDB,port,0x21,at,0x70,0xCB,0x67,0x20,0x07,0x34,0xCB,0x6F,0x20,0x02,0x35,0x35 ]
    interrupt += [ 0xE1,0xF1,0xFB,0xED,0x4D ]
    def Spin(c): c(0xD3,0xC0,0xED,0x56,0xFB)
    for text,should in ((">>",(240,0)),("<",(8,0)),("/>",(0,248)),("/<<<",(0,24)),("<</>",(16,248))):
        m = Run(Cartridge(Spin,interrupt = interrupt),"-press","10:" + text,frames = 30)[0]
        Check("The spinner turns : " + text,(m[0x7000],m[0x7001]) == should,str((m[0x7000],m[0x7001])))

def Cartridges():
    def Program(c):                                                             # Each bank's first byte is its number
        for i in range(8): c(0x3A,0xC0 + i,0xFF,0x3A,0x00,0xC0,0x32,i,0x70)
        c(0x3A,0xC3,0xFF,0x3A,0xC1,0xFF,0x3A,0xC5,0xFF,0x3A,0x00,0xC0,0x32,8,0x70)
        c(0x21,0x00,0xC0,0x7E,0x32,9,0x70)
    last = Cartridge(Program,size = 0x4000)
    big = b"".join(bytes([ i ]) * 0x4000 for i in range(7)) + last
    m,p,s,t = Run(big,name = "mega.rom")
    Check("A MegaCart of 128K : its banks",list(m[0x7000:0x7008]) == [ 0,1,2,3,4,5,6,0x55 ] and m[0x7008] == 5 and m[0x7009] == 5,m[0x7000:0x700A].hex())
    Check("The same of 64K",list(Run(big[-0x10000:],name = "mega.rom")[0][0x7000:0x7008]) == [ 4,5,6,0x55 ] * 2)
    def Small(c): c(0x3E,0x77,0x32,0x00,0x70)
    small = Cartridge(Small)
    for name in ("a.col","a.rom","A.BIN"): Check(name + " runs",Run(small,name = name)[0][0x7000] == 0x77)
    with tempfile.TemporaryDirectory() as d:
        for packed,how in (("stored",zipfile.ZIP_STORED),("deflated",zipfile.ZIP_DEFLATED)):
            with zipfile.ZipFile(d + "/z","w",how) as z: z.writestr("readme.txt","Not this one");z.writestr("game/a.col",small)
            with open(d + "/z","rb") as h: Check("A ZIP, " + packed,Run(h.read(),name = "a.zip")[0][0x7000] == 0x77)
    Check("16K is only at $8000",Run(small[:0x4000])[0][0xC000:] == b"\xFF" * 0x4000)
    for name,data in (("of 40000 bytes",small + b"1" * 7232),("a ZIP that is damaged",b"PK\x03\x04" + b"1" * 1000),("empty",b"")):
        Check("It won't take one " + name,Run(data,ok = False)[0] is None)

for part in (Memory,Frames,Sprites,Masks,Sound,Controllers,Cartridges): part()
print("All of it is right" if wrong == 0 else "{0} are wrong".format(wrong))
sys.exit(wrong != 0)
