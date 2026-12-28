# The hardware

| | |
| --- | --- |
| Z80 | 3.579545MHz, with a wait at each opcode |
| TMS9918A, or 9929A in Europe | 256 x 192, 16K of its own memory. Its interrupt is the Z80's NMI |
| SN76489A | Three tones and noise, on the same clock |
| Memory | 1K |
| A frame | 262 lines of 228 cycles : 59736. In Europe 313 : 71364 |

| Memory | |
| --- | --- |
| `0000` | The console's ROM, 8K |
| `2000` | Nothing. The socket at the front has it |
| `6000` | 1K of RAM, eight times. Programs use `7000` |
| `8000` | The cartridge, 32K |

A MegaCart has its last 16K at `8000`, and at `C000` the bank that was chosen by reading `FFC0` to `FFFF`.

| Ports | Write | Read |
| --- | --- | --- |
| `80` to `9F` | The controllers' keypads next | |
| `A0` to `BF` | The picture chip : even is data, odd is its registers | The same : odd is its status |
| `C0` to `DF` | The controllers' sticks next | |
| `E0` to `FF` | The sound chip | A controller : A1 is which |

## A controller

Everything is 0 when it is pressed.

| | The stick | The keypad |
| --- | --- | --- |
| Bits 0 to 3 | Up, right, down, left | The key's code |
| Bit 6 | The left button | The right button |
| Bits 4, 5 | The spinner | |

The codes of 0 to 9 are `A D 7 C 2 3 E 5 1 B`, `*` is `9` and `#` is `6`. Purple is `8` and blue is `4`.
