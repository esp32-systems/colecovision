# The machine

`source/components/colecovision`. `col_module.h` is all of it, by what each function starts with.

| | |
| --- | --- |
| `col_machine.c` `MCH` | Memory, ports, interrupts, and a frame. The Z80 is included here, so that its memory is quick |
| `col_run.c` `MCH` | When to run a frame, speed, turbo, pausing, statistics |
| `col_cartridge.c` `CAR` | Files, ZIPs, MegaCarts, and what a game wants from the mouse |
| `col_pads.c` `PAD` | The controllers : keys, gamepads, spinners |
| `col_video.c` `VID` | Lines to the display. On the board they are drawn by the other core |
| `col_sound.c` `AUD` | Writes to the sound chip, kept with their times, and played by the sound's task |

## A frame

262 lines of 228 cycles, or 313. For each : the line is drawn, the spinners are moved on, and the Z80 runs until its end. The interrupt is before line 216, which is after the 192 of the picture and the border below.

Memory is in 1K parts, with a pointer to each. One without a pointer is read slowly : nothing is there, or it is the last 1K of a MegaCart, where reading changes the bank.

The sound chip stops the Z80 for 31 cycles at each write, so that is added to the instruction.

## Spinners

A step is a pulse of four lines, in which bit 4 of the controller's port is low, and bit 5 is the direction. It interrupts the Z80, to `0038`, and the console's ROM counts it. A second controller's steps are between the first's. The mouse is only used if the cartridge's jump at `801E` goes somewhere, as an interrupt would crash other games.

## The title

The console's ROM shows it for 12 seconds, if the cartridge starts with `AA55` and not `55AA`. "Quick" runs flat out until the Z80 is in the cartridge.
