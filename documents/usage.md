# Using it

It is a ColecoVision : a Z80 at 3.58MHz, Texas Instruments' picture and sound chips, and two controllers, each with a stick, buttons and a keypad.

## On a PC

```
make -C source/colecovision emulator
build/colecovision -load game.col
```

It needs a C compiler, CMake, SDL3, and the console's ROM : [roms.md](roms.md). `build/colecovision --help` lists the options.

| | |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | A cartridge on the storage |
| `-load <file>` | One from anywhere on the PC |
| `-50hz` `-60hz` | A European one, or an American |
| `-quicktitle` | Hurry through the console's title |
| `-shape <n>` | Pixels : 0 square, 1 as wide as a television's, 2 all the width |
| `-mouse <n>` | 0 for the games that use it, 1 a spinner, 2 the Roller Controller, 3 not used |
| `-turbo` | As fast as it can go |
| `-speed <n>` | Times real speed, 1 to 16. 0 is flat out |
| `-press <text>` | Hold controllers' buttons, for tests. `--help` has an example |
| `-frames <n>` `-screenshot <file>` `-dump <file>` `-dumpvram <file>` `-samples <file>` | Run for so long, then save the picture, the memory, the picture chip's memory or the sound |
| `-storage <dir>` `-headless` `-control [port]` `-debug` | Where the "SD card" is, no window, `control.py`, and start in the debugger |

## Starting a game

A game is a `.col`, `.rom` or `.bin` file, or a `.zip` with one in it. On the board's SD card, put them in `/software/colecovision`. On a PC, they can be anywhere below the directory that it is started from, which is its "SD card".

If there isn't one in, it shows a list to choose from. After that Ctrl-F11 opens the menu, and "Cartridge" has the same list. A letter goes to the next name that starts with it. The game that was in is there again the next time.

**Then wait 12 seconds, and press 1.** The console shows its title for that long, and most games then ask which level, on the keypad. "Console's title" in the menu can hurry it. After a game, `*` usually plays it again, and `#` goes back to the levels. In some, `*` is a pause, which makes the picture black.

## The controllers

| | Player 1 | Player 2 | A USB gamepad |
| --- | --- | --- | --- |
| Stick | Arrows | W A S D | Its pad, or left stick |
| Left fire (yellow) | Z, or the space bar | G | The bottom button |
| Right fire (orange) | X | H | The right button |
| Purple | C | J | The left button |
| Blue | V | K | The top button |
| 1 to 9 | 1 to 9 | F1 to F9 | See below. Menu is 1 |
| 0 | 0 | F10 | |
| `*` | `-` | F11 | View, or Back |
| `#` | `=` | F12 | |

The numbers at the right of the keyboard are player 1's too, with `*` for `*` and `.` for `#`.

**On a gamepad, hold a shoulder button for the keypad.** It appears at the side of the picture. The stick chooses a key, and any of the four buttons presses it.

"Keys" in the menu changes the two players over, or turns the keys off. The first USB gamepad is player 1, and works as well as the keys.

**Turbo, Destructor and other driving games choose the level on player 2's keypad** : F1. The wheel was in the first socket, and a controller in the second was the gears : W and S.

## The spinner, wheel and ball

The Super Action Controller had a wheel at its top, the steering wheel is the same to a game, and the Roller Controller was a ball. **All are the mouse**, and its buttons fire. `,` and `.` and a gamepad's right stick turn the spinner too.

The mouse is used by itself in the games that can use it, and is a ball in Slither and Victory. "Mouse" in the menu can say otherwise.

## The emulator's own keys

| | |
| --- | --- |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-Escape | Turn it off and on |
| Ctrl-F1 | Its reset button |
| Ctrl-F12 | Turbo |

## The menu

Arrow keys move and change, and Return chooses. What you choose is kept in `colecovision.cfg`, which is in `/software/colecovision` on the board.

- **Television** : American, 60 pictures a second, or European, 50. Nearly all games were made for 60, and are slower at 50.
- **Console's title** : "Quick" hurries through the 12 seconds.
- **Pixels** : square, as wide as a television's, or all the display.
- **Turbo** is as fast as it can go. **Volume**, and **Speed**.

## The debugger

Scroll Lock stops it, and shows the instructions, registers and memory. Its keys are the same in all of these emulators.

| | |
| --- | --- |
| Scroll Lock | Stop, and go on |
| F5 or Escape | Go on |
| F7, F8 | One instruction, or over a `call` |
| F9 | A breakpoint at the address at the top, or none |
| F1 | Its reset button |
| F2 | Back to the PC |
| 0 to 9, A to F | Type the address of the instructions. With Shift, of the memory |
| Up, Down | The memory shown, a screenful back or on |
| F3 | Memory that the processor can't see. Again : as it sees it |
| F4, F6 | With F3, the page before, and after |
| Tab | Hold it to see the game |

Page 0 of F3 is the picture chip's memory.

| | |
| --- | --- |
| `LN` `CY` | The line that the picture has got to, and the Z80's cycles since this frame began |
| `VA` `VM` | The picture chip's address, and its mode |
| `BK` | A MegaCart's bank at `C000` |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts games, presses buttons, turns the spinner, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
