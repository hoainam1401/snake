# Snake Xenzia — Classic Nokia 1280 Snake for the Terminal

A classic brick-phone Snake for your terminal, built with C++ and ncurses:
monochrome LCD colors, chunky block pixels, wrap-around edges, and a snake that
gets faster every time it eats.

![Snake Xenzia gameplay](docs/media/gameplay.png)

## Short demo

![Animated demo of Snake Xenzia](docs/media/gameplay.gif)

[Watch the short demo (MP4)](docs/media/gameplay.mp4) ·
[Full UI verification and captured frames](docs/UI_PROOF.md)

> All screenshots, the GIF and the MP4 are rendered from a real `./snake`
> session running in an 80×24 pseudo-terminal — no mockups.

## Screens

| Title screen | Game over |
| --- | --- |
| ![Title screen](docs/media/title.png) | ![Game over screen](docs/media/gameover.png) |

## Classic Snake Xenzia rules

- **Wrap-around walls** — leaving one edge enters from the opposite edge
  (right → left, top → bottom). The box is just a frame, not a deadly wall.
- **Only your own body can end the round** — bump into yourself and it is game
  over; the moving tail cell is safe to enter.
- **Score and high score only** — eat `()` balls for **+10 points** each and
  grow one segment. The HUD shows `SCORE` and `HI`; there are no stages or
  levels to worry about.
- **Faster every food** — each ball shortens the movement tick by 5 ms, from
  185 ms at the start down to a 65 ms floor.
- **High score is saved** — written to `~/.snake_highscore` when a new best is
  reached at game over and again on quit.
- **Complete flow** — title screen, pause overlay, game-over / win screens,
  retry and back-to-menu.

## Features

- Nokia-style monochrome LCD palette: deep green on pale green, 2-column block
  cells, box-drawn arena and reverse-video overlays. Falls back to ASCII and
  plain attributes on non-UTF-8 or non-color terminals.
- Survives terminal resizing: below 54×20 it pauses with a size notice, and
  resizing back restores play without losing the run.
- Forgiving controls: 180° reversals are rejected, even with rapid key presses
  between ticks; both CSI and application-mode arrow sequences work.
- Clean terminal restore on quit, `Ctrl+C` or SIGTERM.

## Play in your own terminal

`./snake` runs inside the terminal window you start it from — it does **not**
open a separate app or terminal window. The screenshots and demo above are
just captures of that same terminal output.

Open Terminal.app / iTerm2 / your IDE terminal, then:

```sh
cd /path/to/snake
make
./snake
```

The game takes over the current terminal, needs at least **54×20** cells, and
restores your terminal when you quit with `Q` or `Ctrl+C`. If you launch it
from a pipe or a non-interactive task runner, it prints a short reminder
instead of starting, because ncurses needs a real TTY.

Other Makefile targets: `make run`, `make clean`.

Manual build without `make`:

```sh
g++ -std=c++17 -O2 -Wall -Wextra -o snake main.cpp game.cpp ui.cpp -lncurses
```

## Requirements

- C++17 compiler (`g++` or `clang++`)
- ncurses (`libncurses-dev` on Debian/Ubuntu, `ncurses-devel` on Fedora,
  preinstalled on macOS)
- Terminal of at least **54 columns × 20 rows** (80×24 recommended)
- UTF-8 locale recommended for block graphics (ASCII fallback is automatic)

## Controls

| Key | Action |
| --- | --- |
| `Enter` | Start game / play again / resume from pause |
| `W` `A` `S` `D`, arrow keys, numpad `2` `4` `6` `8` | Turn (up / left / down / right) |
| `P`, `Space`, `5` | Pause / resume |
| `R` | Retry from game over / win screen |
| `Esc` | Back to title from game over / win; quit from title or pause |
| `Q` | Quit from any screen (high score is saved) |

## Terminal elements

- `██` snake body, `▓▓` snake head (`##` / `@@` in ASCII fallback)
- `()` food balls
- `╔═╗║╚╝` arena border (`+ - |` in ASCII fallback)
- LCD palette: `#005f00` on `#d7ffd7` on 256-color terminals; black on green on
  8-color terminals

## Project layout

| File | Responsibility |
| --- | --- |
| `main.cpp` | ncurses setup, terminal check, key mapping, application loop and resize handling |
| `game.hpp`, `game.cpp` | Pure game rules: wrapping snake state, self-collision, speed-up, high-score persistence |
| `ui.hpp`, `ui.cpp` | Theme, layout, screens, overlays and all ncurses drawing |
| `Makefile` | Build and run targets |
| `docs/UI_PROOF.md` | PTY verification checklist and captured text frames |
| `docs/media/` | Screenshots and demo GIF/MP4 used in this README |
