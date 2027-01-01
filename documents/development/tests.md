# The tests

`make -C source/tests/colecovision` needs `build/colecovision`, and nothing else : not even the ROM, as it has a small one of its own. It takes 15 seconds. GitHub runs most of it too (`run.py`). It checks :

- Memory : the RAM's eight places, that nothing else can be written, and 50 or 60.
- The length of a frame, one NMI in each, that it is an edge, and the sound chip's wait.
- Sprites : a transparent one over another, the fifth, two touching, `D0`, twice the size, and off the edges.
- The picture chip's masks, and that writing a register moves its address.
- The sound : the pitch of each channel, every volume, both noises, and all of them at their loudest.
- Every key and button of both controllers, and both spinners each way.
- Files : MegaCarts, `.zip`, each kind of name, and rubbish.
- Gamepads, the keypad at the side, and the mouse (`gamepad.c`).

`make -C source/shared/parts/z80-msx/test` checks how long 63 instructions take, and the interrupts. `make -C source/shared/parts/z80-msx/test zex` runs ZEXDOC, if it is `disks/z80/zexdoc.com`, in 10 seconds.

## Trying a game

```
build/colecovision -headless -speed 0 -frames 1300 -load game.col -press "800:1 810:-" -screenshot 1.ppm
```

The title is over by frame 760.

## Comparing with MAME

`mame coleco -cart game.col`, with `coleco.zip`. A Lua script can press a key, and save the picture chip's memory at a frame, to compare with `-dumpvram`. If they are the same and the pictures aren't, it is the drawing that differs.
