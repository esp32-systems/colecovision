# Sources

| Source | |
| --- | --- |
| Texas Instruments' TMS9918A and SN76489AN data manuals | The picture and the sound |
| [Recreating the ColecoVision](https://www.kernelcrash.com/blog/recreating-the-colecovision/2016/01/27/) | The wait for the sound chip |
| [AtariAge's forum](https://atariage.com/forums/topic/286986-m1-delay/) | The wait at each opcode |
| The console's own ROM, disassembled | The keypad's codes, the spinner, 50 or 60Hz, and how a cartridge starts |
| [MAME](https://github.com/mamedev/mame/blob/master/src/devices/video/tms9928a.cpp) and [openMSX](https://github.com/openMSX/openMSX/blob/master/src/video/VDP.cc) | That register 3 masks the patterns. No code was copied |
| MAME 0.289, running | Pictures and memory of some games, to compare with |
| ZEXDOC and ZEXALL, by Frank Cringle | The Z80. They aren't here |

## Code from the owner's other projects

| | |
| --- | --- |
| `nes`, and the shared `components` | Everything that isn't here |
| `genesis` | `z80` |
| `msx-turbor` | The Z80's debugger, and `z80gen.py` |
| `ti99-4a` | `tms9918`, `sn76489`, and how lines are queued for the display |
| `amstrad-cpc` | The program that runs ZEXDOC |

`colecovision` is new.

## Code by others

| | |
| --- | --- |
| `display/src/lt8912b.c`, `esp_lcd_lt8912b.h` | Espressif's HDMI bridge driver, Apache 2.0 |
| `common/src/font.c` | From the Neo6502 firmware, MIT |
| `storage/src/usbkey.c` | By Veselin Sladkov and the owner. It has no licence notice |
| TinyUSB, ESP-IDF, esp_codec_dev | Downloaded when building |

**The licence is MIT** (`LICENSE`), with the parts by others in `NOTICE`.
