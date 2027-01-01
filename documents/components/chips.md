# The chips

## `z80`

The Genesis's and the MSX's, in `source/shared/parts/z80-msx`. Every opcode, documented or not. `z80_execute.h` is included by the machine, which says how to read, write and use ports. Here each opcode fetched costs a cycle more, as the ColecoVision waits then : a prefix is one too. `z80/debugger` is its part of the debugger.

## `tms9918`

The TI-99/4A's, a line at a time. Graphics I and II, text, multicolour, 32 sprites and 4 in a line, the fifth's number, and two touching.

These are different from the TI-99/4A's :

- **Writing a register changes the address too**, as the chip has one place for both.
- **In Graphics II, the lowest five bits of register 3 mask the patterns**, and not only the colours.

A sprite that is transparent doesn't hide one under it.

## `sn76489`

The TI-99/4A's. It is worked out for each sample, with the average of what the chip did in it, so high notes don't whistle. A tone of 0 is 1024, and the noise's register is 15 bits.
