# Installing the ColecoVision emulator

The emulator runs on the Olimex ESP32-P4-PC board, or on a Windows or Linux PC. It needs the console's ROM, which isn't included : `roms.md`. Games are extra.

## Installing it on the board

You need the file `colecovision-board.bin`. You copy it to the board over USB with a program called esptool.

1. Go to https://github.com/espressif/esptool/releases and download the file for your computer. Its name includes `windows`, `linux` or `macos`.
2. Unpack it into a folder, and copy `colecovision-board.bin` into the folder that contains the esptool program.
3. Plug a USB cable into your PC and the board's USB-C socket.
4. Open a terminal in that folder. On Windows, open the folder in Explorer, type `cmd` in the address bar and press Enter.
5. On Windows, type:

   ```
   esptool.exe write-flash 0 colecovision-board.bin
   ```

   On Linux or a Mac, type:

   ```
   ./esptool write-flash 0 colecovision-board.bin
   ```

When it has finished, the board restarts and runs the emulator.

If you build it yourself, the file is `source/colecovision/build/board/p4/firmware.factory.bin`.

### The ROM, and games

Put the board's SD card in your PC. Make a folder `roms` on it, and `colecovision` in that, and copy the ROM there as `313_10031-4005_73108a.u2`. Make another folder `colecovision`, not in `roms`, and copy games (`.col`, `.rom`, `.bin`, or `.zip` files with one in each) there. Put the card back in the board and restart it. It shows a list of them.

### If it doesn't work

**esptool can't find the board.** Check that the cable is in the USB-C socket, and that it isn't a cable that only charges. If it still fails, tell esptool which port to use, by putting `--port COM3` (or whichever it is) before `write-flash`. On Windows, Device Manager shows this under "Ports".

**Linux says "Permission denied".** Type the command below, then log out and log in again:

```
sudo usermod -aG dialout $USER
```

**The port is busy.** Close any other program that is using the board, such as a serial terminal.

## Installing it on Windows

There is nothing to install: the emulator runs from its own folder.

1. Unpack the Windows download into a folder, such as `C:\colecovision`. Keep `colecovision.exe` and `SDL3.dll` together.
2. Make a folder `roms` in it, and `colecovision` in that, and copy the ROM there as `313_10031-4005_73108a.u2`.
3. Copy some games (`.col`, `.rom`, `.bin` or `.zip`) beside `colecovision.exe`.
4. Double-click `colecovision.exe`. It shows a list of them. Choose one with the arrow keys, and press Return.

`usage.md` has the keys.
