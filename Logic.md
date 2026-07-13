# 🧠 Logic.md — How Snakes & Ladders Works

This document explains **how the project is built and how the logic flows**, from
the raw board data to the pixels on screen. It is meant for anyone reviewing or
extending the code (and for our own future reference).

---

## 1. Big picture: logic vs. presentation

The project is split into two clean halves so the **rules** can be tested
without a screen:

```
        Board data files                 Pure logic                Front-ends
     ┌──────────────────┐        ┌────────────────────────┐    ┌──────────────┐
     │  Snakes.txt       │──────▶ │  game.h  +  game.cpp    │──▶ │  main.cpp    │  (Raylib GUI)
     │  Ladders.txt      │        │  (dice, moves, win)     │    │  final.cpp   │  (console)
     └──────────────────┘        └────────────────────────┘    └──────────────┘
```

- **`game.h` / `game.cpp`** — the *only* place the rules live. No drawing, no
  OS calls. Both front-ends `#include "game.h"` and call the same functions.
- **`main.cpp`** — the Raylib GUI. It *never* re-implements a rule; it just
  calls `applyMove()` and animates whatever the result says happened.
- **`final.cpp`** — a console driver that exercises the exact same logic in
  text, so we can verify behaviour quickly.

**Rule of thumb:** if it decides *what happens*, it belongs in `game.cpp`. If it
decides *how it looks*, it belongs in `main.cpp`.

---

## 2. The board model

The board is squares **1 → 100**. Positions are stored as plain integers:

- A player at square `0` has not started yet (start is "off the board").
- The win square is `100` (`WIN_SQUARE` in `game.h`).

### Snakes and ladders as data, not code

Snakes and ladders are **loaded from text files at runtime**, so the board can
change without recompiling:

```
Snakes.txt          Ladders.txt
4                   4
18 5                6 20
43 23               30 40
56 26               55 63
99 50               45 90
```

- First line = **number of pairs**.
- Each following line is a **`from to`** pair.
  - Snake: `head tail` → land on `head`, slide down to `tail` (`head > tail`).
  - Ladder: `bottom top` → land on `bottom`, climb up to `top` (`bottom < top`).

`loadPairs()` in `game.cpp` reads a file into a small dynamic 2-D array:

```
snakes[0][i] = head    ladders[0][i] = bottom
snakes[1][i] = tail    ladders[1][i] = top
```

> **Design rule (important):** a single square must **never** be both a snake
> head and a ladder bottom. Drawing both on one cell looks like a bug (a snake
> and a ladder stacked on the same box). The shipped `Snakes.txt` / `Ladders.txt`
> keep these sets disjoint. `resolvePosition()` still checks snakes first as a
> *safety net* for hand-edited boards, but we do not rely on that overlap.

---

## 3. The core turn logic (`game.cpp`)

Everything a turn needs is a few small functions:

| Function                | What it does                                                        |
| ----------------------- | ------------------------------------------------------------------- |
| `initGame()`            | Load both files, allocate player positions, reset turn/winner.      |
| `resetGame()`           | Put both players back to `0`, clear the winner, player 0 to move.    |
| `rollDice()`            | Return `rand() % 6 + 1` → a value in **1..6**.                       |
| `resolvePosition(sq)`   | Apply snake/ladder to a square and return the final square.          |
| `checkWin(pos)`         | `true` when `pos == 100`.                                            |
| `applyMove(dice)`       | The heart of a turn — see below.                                    |
| `cleanupGame()`         | Free the dynamic arrays.                                            |

### `applyMove(dice)` step by step

`applyMove` is the single source of truth for a move. It fills a `MoveResult`
struct (see `game.h`) describing exactly what happened, then advances the turn:

```
from      = playerPos[currentTurn]      // where we started
rawTarget = from + dice                 // where the die lands us (pre snake/ladder)

if rawTarget > 100:                      // OVERSHOOT
    to    = from                         //   must land exactly on 100 → stay put
    event = EVENT_OVERSHOOT
else:
    landed   = rawTarget
    resolved = resolvePosition(landed)   // snake? ladder? or same square
    to       = resolved

    if resolved < landed:  event = EVENT_SNAKE    // slid down
    if resolved > landed:  event = EVENT_LADDER   // climbed up

    playerPos[currentTurn] = to
    if to == 100:          event = EVENT_WIN, winner = currentTurn

if not won:
    currentTurn = (currentTurn + 1) % NUM_PLAYERS   // hand over to the other player
```

Key rules encoded here:

1. **Exact finish** — rolling past 100 forfeits the move (token stays put).
2. **Snake/ladder resolution** happens on the landing square only.
3. **Turn advance** — the turn flips *unless* someone just won (winner keeps the
   spotlight; the loop ends).

The `MoveResult` it returns carries `from`, `rawTarget`, `to`, and an `event`
code (`EVENT_NONE / OVERSHOOT / SNAKE / LADDER / WIN`). The front-ends read those
fields — they never recompute the outcome.

---

## 4. From logic to screen (`main.cpp`)

The GUI is a Raylib loop running at 60 FPS. It has three **screens**
(`SCREEN_MENU`, `SCREEN_GAME`, `SCREEN_INSTRUCTIONS`) and, within a game, a small
**per-turn phase machine**:

```
PH_IDLE  ──roll──▶  PH_DICE  ──0.5s spin──▶  PH_MOVE  ──walk (+ jump)──▶  PH_IDLE
```

- **`PH_IDLE`** — waiting for a roll.
  - Human: `SPACE` or a click on the die.
  - AI (in *AI vs Human*, player index 1): auto-rolls after a ~1 second timer.
- **`PH_DICE`** — the die spins random faces for 0.5s, then snaps to the real
  value. If the move was an overshoot, we show the message and go straight back
  to `PH_IDLE`.
- **`PH_MOVE`** — the token animates:
  - `animPhase 0`: walk from `from` → `rawTarget` (the plain dice move).
  - `animPhase 1`: if a snake/ladder applies, then slide/climb `rawTarget` → `to`.
  - On arrival, play the matching sound, write the status message, and (if
    `EVENT_WIN`) show the win banner.

Crucially, the **roll is fully resolved before the animation starts**:
`applyMove()` is called the instant the roll begins, and the stored
`from / rawTarget / to` fields drive the visuals. The animation is just a replay
of a decision already made in the logic layer.

### Board rendering

- `squareCenter(square, L)` maps `1..100` to a pixel centre using a
  **boustrophedon** (snake-wise) layout: square 1 is bottom-left, rows alternate
  left-to-right / right-to-left, and 100 ends top-left.
- `drawBoard` colours cells (cream/green/blue by a `(row+col) % 3` pattern) and
  paints snake-head cells red.
- `drawLadder` / `drawSnake` draw the rails+rungs and the wobbly cartoon snake
  bodies between the two mapped square centres.
- `drawToken` draws each player's disc (`X` = player 0, `O` = player 1), offset
  slightly so two tokens on one square don't fully overlap.

---

## 5. The console driver (`final.cpp`)

Same logic, no graphics. It asks for names/symbols, then loops:

```
while winner == -1:
    wait for ENTER
    dice = rollDice()
    m    = applyMove(dice)
    reportMove(m)          // prints from -> to plus any snake/ladder/win note
```

Because it calls the identical `applyMove()`, any rule verified in the console is
guaranteed to behave the same in the GUI.

---

## 6. Data flow, end to end

```
   File (Snakes.txt / Ladders.txt)
            │  loadPairs()
            ▼
   snakes[][] / ladders[][]  (in memory)
            │
   user rolls ──▶ rollDice() ──▶ applyMove(dice)
                                     │  uses resolvePosition(), checkWin()
                                     ▼
                              MoveResult { from, rawTarget, to, event, won }
                                     │
              ┌──────────────────────┴───────────────────────┐
              ▼                                               ▼
   main.cpp animates it                        final.cpp prints it
   (PH_DICE → PH_MOVE)                          (reportMove)
```

One decision, two presentations. That separation is the whole point of the
design: **the rules are written once, tested in text, and shown in graphics.**

---

## 7. Extending the game

- **Change the board:** edit `Snakes.txt` / `Ladders.txt`. Keep snake heads and
  ladder bottoms on *different* squares (see the design rule in §2).
- **More players:** bump `NUM_PLAYERS` in `game.h`; the turn logic already uses
  `% NUM_PLAYERS`, but the GUI panel/tokens assume two and would need updating.
- **New rules (e.g. roll-again on a 6):** add them inside `applyMove()` so both
  front-ends inherit them automatically — never in `main.cpp`.
