# What was tried

28th December 2026, on the PC. **Nothing has been tried on the board**, though it is built for it with no warnings.

## The tests

All pass. `development/tests.md` says what they check. The Z80 passes ZEXDOC and ZEXALL, 67 tests in each, which are by others.

## Games

499 files, from TOSEC's collection of April 2012 : nearly all the American games, and many new ones. Each ran three times, for 700, 1300 and 2200 frames, with key 1, the fire buttons and the stick pressed on the way, and Claude looked at all the pictures.

| | |
| --- | --- |
| Run | 475, in play or in a menu |
| Show nothing, here and in MAME | 15 : [limits.md](limits.md) |
| Stop after their menu or first picture, and don't work in MAME | 5, there too |
| Not a cartridge as the console knows it | 4, and the title says that there isn't one |

Sixteen that stayed in a menu were tried again with `*`, `#`, or the second controller, and most went on. None was played through.

38 that looked odd were run in MAME 0.289 too. For 18 the picture chip's memory was compared after 1300 frames : in 12 it was the same to the byte, and the others were moving or changing colour. Two faults in the picture chip were found by this, and put right.

- The spinner turns the right way in Turbo and Slither.
- The gamepad and mouse were tried only by a test program, without real ones.
- MegaCarts were tried only with one made by the tests, as there were none.

## The sound

It was measured, not listened to : each channel's pitch, each volume, and the noise, against the chip's sums.

## Speed

On the PC it is about 200 times real speed. On the board it isn't known.

## The Windows version

It builds, and under Wine it drew the same picture of Donkey Kong as the Linux one, to the pixel.
