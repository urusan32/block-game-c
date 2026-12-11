# Block Game

An original falling-block puzzle game written in C, with chiptune music
synthesized in code. The full rules are in [design.txt](design.txt).

## Requirements

- A C compiler, `make` and `pkg-config`
- SDL2 development files
- [behave](https://behave.readthedocs.io/), only to run the tests

On Linux Mint, Ubuntu or Debian:

```
sudo apt install build-essential pkg-config libsdl2-dev python3-behave
```

## Build

```
make
```

This creates `./block-game`. Use `make clean` to remove everything that was built.

## Run

```
make run
```

or start `./block-game` directly. High scores are saved in `scores.txt` next to
the program; delete that file to reset them.

## Test

```
make test
```

This runs the Gherkin scenarios in `features/`. They need no window or sound device.

## Controls

| Key            | Action                                   |
|----------------|------------------------------------------|
| Left / Right   | Move (hold to repeat)                    |
| Down           | Soft drop (hold)                         |
| Space          | Hard drop                                |
| Z              | Rotate counter-clockwise                 |
| X or Up        | Rotate clockwise                         |
| Esc or P       | Pause / resume                           |
| Q              | Quit to the main menu (while paused)     |

In menus, use Up / Down to choose, Enter to select and Esc to go back. On the
options screen, Left / Right change a value.
