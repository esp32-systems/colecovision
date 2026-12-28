# Where it has got to

For whoever picks this up. Read it first, then `plans.md`.

**It works on the PC and the board**, at full speed. The owner has passed it for release as version 1.0. `../validation.md` has what became of 499 files of games.

## The rules

- `/aux/systems/common/reference.md` is how everything is done here.
- **The board isn't yours.** The owner has to say, each time.
- **No ROM or games are in the repository, nor pictures of them.** The owner's are for testing only.
- MAME may be run to compare with. Its source isn't copied.

## Things that would catch you out

- `*` is a pause in many of Coleco's games, and the picture goes black. It isn't a fault.
- Turbo and the other driving games read player 2's keypad : `-press "900:/1"`.
- The spinner's right is the count going down.
- When "Quick" has hurried the title, the time has to be counted again (`_StartAgain()`), or it stops for as long as it saved.
- The sound has a task of its own on the board, and none on the PC. A fault in the queue between them only shows on the board.
- The interrupt is an edge. A game that turns it on when the flag is already set gets one at once.
