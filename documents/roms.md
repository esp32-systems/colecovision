# The ROM, and games

**It needs the console's own ROM**, 8K. It is Coleco's, so it isn't here, and has to come from somewhere else. MAME's `coleco.zip` has it.

| | |
| --- | --- |
| Name | `313_10031-4005_73108a.u2` |
| CRC-32 | `3AA93EF3` |
| SHA-256 | `990bf1956f10207d8781b619eb74f89b00d921c8d45c95c334c16c8cceca09ad` |
| On the board's SD card | `/systems/roms/colecovision` |
| On a PC | The same on its storage, or `build/roms/colecovision` |

`python3 source/scripts/getroms.py <directory or .zip>` finds it in files that you have, whatever it is called, and puts it in `build/roms/colecovision`. Then `control.py roms` sends it to the board. If it isn't there the emulator says so, and waits for it.

A European console's differs only in a number that says 50 or 60. The emulator changes that by itself.

## Games

None are here. Nearly all are still somebody's, even if they can't be bought. Some new ones, called homebrew, are free, and say so where their authors have put them.

| | |
| --- | --- |
| `.col` `.rom` `.bin` | What is in the cartridge, from `8000`. Up to 32K |
| The same, 64K to 1MB | A MegaCart : 16K banks, the last always at `8000` |
| `.zip` | With one of those in it. The first is used |

**If a game shows nothing, try another copy of it.** One with `[b]` in its name is bad.
