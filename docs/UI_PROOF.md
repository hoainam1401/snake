# Terminal UI Proof

This document records how the terminal UI and gameplay rules of `./snake` were verified and shows frames captured from the real program.

## How it was captured

- Built binary: `make` (`g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic`, modules `main.cpp`, `game.cpp`, `ui.cpp`)
- Ran `./snake` in a real pseudo-terminal (PTY) sized **80×24** with `TERM=xterm-256color`, `LANG=en_US.UTF-8`
- Fed real keystrokes through the PTY (`Enter`, `w/a/s/d`, `p`, `q`, `Esc`, arrow key escape sequences in both CSI and application SS3 form, and Nokia keypad digits `2`/`6`)
- Terminal output was parsed with `pyte` and rendered back to text frames
- The player bot steered to food using BFS on the rendered grid, then ran straight through an edge to prove wrapping and turned into itself to trigger game over
- Speed was measured from real head-movement timestamps: average tick 189 ms at start vs 170 ms at score 40 (4 foods eaten)
- `HOME` was pointed at a temporary directory to test `~/.snake_highscore`
- Running `./snake` from a non-interactive shell prints a friendly "play in your own terminal" reminder and exits with status 1 instead of letting ncurses fail
- All frames below are plain-text captures, so colors/attributes are not shown; the palette was checked separately: foreground `#005f00` on background `#d7ffd7`, with reverse-video selection bar and overlays

## Verification results (34/34 passed)

| Check | Result |
| --- | --- |
| Title screen renders Snake Xenzia logo and menu | PASS |
| Monochrome LCD palette active (256-color) — `fg=005f00 bg=d7ffd7` | PASS |
| Reverse-video selection bar | PASS |
| ENTER starts game with 3-segment snake and SCORE/HI header — `head=(13, 7) len=3` | PASS |
| P shows PAUSED overlay | PASS |
| 180-degree reversal is rejected (no self-kill) — `(14, 7) -> (16, 7)` | PASS |
| Snake eats food, grows and updates SCORE + HI — `score=20 length=5` | PASS |
| Pause overlay shown mid-game with score — `score=20` | PASS |
| Paused game is frozen (frame unchanged after 0.65s) | PASS |
| Self collision triggers GAME OVER overlay | PASS |
| NEW HIGH SCORE badge shown when beating previous best | PASS |
| High score persisted immediately on game over — `file=20 score=20` | PASS |
| ENTER restarts from game over | PASS |
| Too-small terminal shows size notice | PASS |
| Resize back restores playfield without losing game | PASS |
| Q exits cleanly — `exit=0` | PASS |
| High score survives restart of game process — `expected 20` | PASS |
| Title -> small shows notice | PASS |
| Small notice updates live dimensions | PASS |
| Title redraws after resizing back from too small | PASS |
| ASCII fallback (C locale) renders without UTF-8 | PASS |
| ASCII gameplay uses @@ head / ## body / () food | PASS |
| Keyboard test starts at expected head — `head=(13, 7)` | PASS |
| Arrow Up moves snake up — `(13, 7) -> (13, 6)` | PASS |
| Arrow Left moves snake left — `(13, 6) -> (12, 6)` | PASS |
| Keypad 2 moves snake down — `(12, 6) -> (12, 7)` | PASS |
| Keypad 6 moves snake right — `(12, 7) -> (13, 7)` | PASS |
| Arrow/keypad steering did not crash | PASS |
| Snake wraps through right/left edge without dying | PASS |
| Snake wraps through top/bottom edge without dying | PASS |
| Snake speeds up after eating (tick interval decreases) — `avg 189 ms -> 170 ms at score 40` | PASS |
| Starts safely on too-small terminal | PASS |
| Ignores game keys while too small | PASS |
| Q quits from too-small notice | PASS |

## Captured frames

### Title screen (80×24)

```text
             ╔════════════════════════════════════════════════════╗
             ║                                                    ║
             ║    ██████  ██    ██    ████    ██    ██  ████████  ║
             ║  ██        ████  ██  ██    ██  ██  ██    ██        ║
             ║    ████    ██  ████  ████████  ████      ██████    ║
             ║        ██  ██    ██  ██    ██  ██  ██    ██        ║
             ║  ██████    ██    ██  ██    ██  ██    ██  ████████  ║
             ║                                                    ║
             ║                   XENZIA CLASSIC                   ║
             ║                                                    ║
             ║                   HIGH SCORE  0                    ║
             ║                                                    ║
             ║                 ENTER  START GAME                  ║
             ║                                                    ║
             ║           EDGES WRAP  SPEED UP EACH FOOD           ║
             ║                                                    ║
             ╚════════════════════════════════════════════════════╝
                     WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT
```

### Gameplay after eating 2 foods (`SCORE 20`, `HI 20`, length 5)

```text
             SCORE 20                                        HI 20

             ╔════════════════════════════════════════════════════╗
             ║                                                    ║
             ║                                                    ║
             ║                    ▓▓████████                      ║
             ║                                                    ║
             ║                                              ()    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ╚════════════════════════════════════════════════════╝
                     WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT
```

### Paused overlay

```text
             SCORE 20                                        HI 20

             ╔════════════════════════════════════════════════════╗
             ║                                                    ║
             ║                                                    ║
             ║                    ▓▓████████                      ║
             ║                                                    ║
             ║                                              ()    ║
             ║                                                    ║
             ║                    P A U S E D                     ║
             ║                                                    ║
             ║                 P / SPACE  RESUME                  ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ╚════════════════════════════════════════════════════╝
                          P / SPACE  RESUME   Q  QUIT
```

### Wrap-around walls: head exits top edge and enters bottom edge

The head (`▓▓`) is at the bottom-left while the body still trails from the top edge — walls do not kill.

```text
             SCORE 0                                         HI 20

             ╔════════════════════════════════════════════════════╗
             ║██                                                  ║
             ║██                                                  ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║▓▓                    ()                            ║
             ╚════════════════════════════════════════════════════╝
                     WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT
```

### Game over after biting itself (new high score)

```text
             SCORE 20                                        HI 20

             ╔════════════════════════════════════════════════════╗
             ║                                                    ║
             ║                  ██▓▓                              ║
             ║                  ██████                            ║
             ║                                                    ║
             ║                     GAME OVER                ()    ║
             ║                                                    ║
             ║                     SCORE  20                      ║
             ║                  NEW HIGH SCORE!                   ║
             ║                                                    ║
             ║                 ENTER  PLAY AGAIN                  ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ║                                                    ║
             ╚════════════════════════════════════════════════════╝
                              ESC  MENU   Q  QUIT
```

### Title screen after restarting the game process (high score persisted)

```text
             ╔════════════════════════════════════════════════════╗
             ║                                                    ║
             ║    ██████  ██    ██    ████    ██    ██  ████████  ║
             ║  ██        ████  ██  ██    ██  ██  ██    ██        ║
             ║    ████    ██  ████  ████████  ████      ██████    ║
             ║        ██  ██    ██  ██    ██  ██  ██    ██        ║
             ║  ██████    ██    ██  ██    ██  ██    ██  ████████  ║
             ║                                                    ║
             ║                   XENZIA CLASSIC                   ║
             ║                                                    ║
             ║                   HIGH SCORE  20                   ║
             ║                                                    ║
             ║                 ENTER  START GAME                  ║
             ║                                                    ║
             ║           EDGES WRAP  SPEED UP EACH FOOD           ║
             ║                                                    ║
             ╚════════════════════════════════════════════════════╝
                     WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT
```

### Too-small terminal notice (40×12)

```text
           TERMINAL TOO SMALL
        NEED 54x20  (NOW 40x12)
       RESIZE OR PRESS Q TO QUIT
```

### ASCII fallback (C locale, gameplay)

```text
             SCORE 0                                         HI 20

             +----------------------------------------------------+
             |        ()                                          |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                        ####@@                      |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             |                                                    |
             +----------------------------------------------------+
                     WASD/ARROWS/2468 TURN  P PAUSE  Q QUIT
```
