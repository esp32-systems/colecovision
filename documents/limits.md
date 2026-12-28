# What it doesn't do

## What it hasn't got

- The Super Game Module, the Adam, and the module that played Atari 2600 games.
- Cartridges that save.
- The CBS Monitor Test cartridge, which was for repairing them. The console says that there is no cartridge.

## What differs

- **The picture changes a line at a time.** A game that changes the colours inside a line would look different. None is known.
- **Writing to the picture chip too quickly always works.** A real one loses some of it.
- **Nothing is at `2000` to `5FFF`, and it reads as `FF`.** On a real one it is whatever was left on the wires.
- **Its memory is empty when it is turned on.** A real one's isn't.
- **The colours** are from the chip's data sheet. Every television showed them a little differently.
- **The spinner's speed** is a guess, as is how far the mouse moves for each step.

## Programs that show nothing

These are the files that did so of those tried, and MAME shows nothing either :

- Bad copies : Facemaker `[b]`, Nim `[b]`, a Grog's Revenge `[o]`, Game Pack Demo 2, and Donkey Kong Arcade's five versions.
- Made on an emulator that wasn't like the real picture chip : MazezaM 1.0 (1.1 is right), Adventurium 3, Pere Noel, Music Vol 1, Sound FX Vol 1 and 2.
- Black Onyx's versions 1 to 3 stop at Sega's name. Version 4 and later run.
- Space Fury `[a]`, a bad copy, stops when a game is chosen, and the prototype of Dragon's Lair goes back to its menu. In MAME they stop differently, as it has 0 where nothing is.
- The Super Controller Test Cartridge's screen is mostly rubbish, as in MAME.
- Conway's Game of Life, Puzzle Panic and Coleco Adam have no cartridge's start, so the console doesn't see them.
