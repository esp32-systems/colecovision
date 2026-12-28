# Plans

## What was asked for

The owner, 27th December 2026 : a ColecoVision, like the other emulators.

- The Z80 at 3.579545MHz with its cycles right, and the wait at each opcode ; the TMS9918A and its NMI ; the SN76489 ; 1K of RAM ; 60Hz and 50Hz.
- Cartridges up to 32K, and MegaCarts : `.col`, `.rom`, `.bin`, and in a `.zip`.
- Two controllers, on gamepads and the keyboard, with the keypads. The Super Action Controller, steering wheel and Roller Controller if they are easy.
- The Super Game Module only if a game in the TOSEC file needs it. The Adam isn't wanted.
- On the PC only for now. The board isn't to be used.

## Phases

- [x] The framework, copied and renamed
- [x] The Z80, with the waits
- [x] Memory, ports, interrupts, picture : the console's title shows
- [x] Controllers, menu, settings, `control.py`
- [x] The Z80, sprites, sound and spinners tested
- [x] All the games in the TOSEC file run, and their pictures looked at
- [x] Built for the board, with no warnings
- [x] The documents
- [x] On the board, on 28th December 2026 : full speed, with 31% of core 0 used by Donkey Kong. The owner tried it, and passed it

## What is reused

Commits and licences are in [sources.md](sources.md). The framework is the shared components', by way of the NES's ; the Z80 is the Genesis's, with its debugger from the MSX Turbo R ; the TMS9918, the SN76489 and the picture's queue are the TI-99/4A's.

## Decisions

- Turbo is the whole machine going faster, as in the NES's, and not only the Z80 : the games wait for the picture.
- The mouse only turns the spinner in games whose interrupt routine reads the controllers. In others an interrupt could stop the game.
- 50Hz uses the same ROM, with the one byte that says 50 or 60 changed.

## Put off till later

- The Super Game Module : no game in the TOSEC file uses its ports.
- MegaCarts of a real game : there were none to try.
- Cartridges that save : Black Onyx's first three versions may stop at Sega's name for want of it, and do so in MAME too.
- Whether the driving games' levels should be on player 1's keypad as well. It is as real for now.
