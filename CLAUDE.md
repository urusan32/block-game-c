# Block Game

An original falling-block puzzle game.
`design.txt` is the spec. When a game rule changes, update `design.txt` and the
feature files along with the code.

## Working with the user

- Don't install packages. Tell the user what to run (e.g. `sudo apt install ...`).
- Tests are high-level Gherkin scenarios. Add or change scenarios for any rule change.
- Commit only when asked.
- Keep it original: no "Tetris" name and no recognizable existing music or artwork.

## Commands

- `make` builds `./block-game`; `make test` runs all scenarios (under a second).
- One scenario: `make build/driver && behave features -n "part of its name"`.
  Plain `behave` does not rebuild the driver.
- No-window smoke test: `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 3 ./block-game`
  (exit status 124 just means the timeout ended it).

## Code

- `src/game.c` rules, `src/app.c` screens and keys, `src/scores.c` high scores.
  Keep these three free of SDL: the test driver links them without it.
- `src/render.c`, `src/audio.c`, `src/main.c` are the SDL side. No scenarios cover
  them. To see a visual change, link `render.c` into a throwaway program with an SDL
  software renderer, save a BMP of each screen and look at it.
- The built-in font in `render.c` has only A-Z, 0-9 and `: - / < > _ .`; any other
  character, including lowercase, draws as blank.
- Rows and columns count from 0 at the top left. The I piece spawns with its box at
  row -1, which puts it in board row 0; that is why it can't stand up until it falls a row.
- `game.c` only sets `EV_*` bits in `Game.events`; `main.c` plays and clears them.
- Lead notes in `audio.c` use one-digit lengths, and each tune's lengths must add up
  to 16 sixteenths per chord.

## Tests

- `features/steps/steps.py` sends text commands to `build/driver` (`tests/driver.c`),
  which replies to each with one line of JSON state. New state to check goes in
  `print_state`; new setup goes in the driver's command list.
- behave rejects step patterns that overlap: `presses {keys}` takes a list of keys,
  so repeats use `taps {key} N times`.
