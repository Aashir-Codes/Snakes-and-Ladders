# 🐍 Snakes & Ladders 🪜

A cross-platform **Snakes and Ladders** game written in C++ with a
[Raylib](https://www.raylib.com/) graphical interface. Built as a
**Programming Fundamentals** project.

Runs on **Linux, macOS, and Windows**.

---

## ✨ Features

- **Two game modes** from the main menu:
  - **AI vs Human** — the computer auto-rolls on its turn.
  - **Human vs Human** — two players share the keyboard.
- **Game Instructions** screen explaining the rules and controls.
- Colourful cartoon board (10×10) with:
  - Red snake-head cells, blue ladders, cream/green/blue squares.
  - Hand-drawn snakes (heads, eyes, forked tongues) and rung ladders.
- **Bold sans-serif font** (Roboto Bold) for all text.
- **Sound effects** for dice rolls, snakes, ladders, wins, and clicks.
- **Maximized, resizable window** — the board scales and stays centered.
- Animated dice roll and token movement.

---

## 🎮 Controls

| Input                         | Action                         |
| ----------------------------- | ------------------------------ |
| **SPACE** or **click the die**| Roll the dice (on human turns) |
| **R**                         | Restart the current match      |
| **M**                         | Return to the main menu        |
| **ESC**                       | Quit the game                  |

---

## 📜 Rules

- Players take turns rolling a die (1–6) and move forward that many squares.
- Land on the **bottom of a ladder** → climb **up** to its top.
- Land on the **head of a snake** → slide **down** to its tail.
- You must land **exactly on 100** to win.
- Rolling **past 100** forfeits that move (your token stays put).

> A single square is never both a snake head and a ladder bottom. As a safety
> net, if a hand-edited board ever creates such an overlap, the **snake wins**.

---

## 🗂️ Project Structure

```
Snakes AND Ladders/
├── main.cpp          # Raylib GUI (menu, board, animation, sound)
├── game.cpp          # Core game logic (dice, moves, snakes/ladders, win)
├── game.h            # Shared declarations for the logic
├── final.cpp         # Console test driver (text version of the logic)
├── CMakeLists.txt    # Cross-platform build configuration
├── Snakes.txt        # Snake positions  (first line = count, then "head tail")
├── Ladders.txt       # Ladder positions (first line = count, then "bottom top")
├── resources/        # Font + sound assets
│   ├── Roboto-Bold.ttf
│   ├── sound.wav     # dice roll
│   ├── weird.wav     # snake bite
│   ├── spring.wav    # ladder climb
│   ├── target.ogg    # win fanfare
│   └── coin.wav      # button click
├── .gitignore        # Ignores build/ and other generated files
├── LICENSE           # MIT License
└── README.md
```

### Board data format

`Snakes.txt` and `Ladders.txt` start with the **number of pairs**, then one
`from to` pair per line:

```
4
18 5
43 23
56 26
99 50
```

Edit these files to change the board — no recompiling of logic needed.

---

## 🔧 Building & Running

You need a C++11 compiler, **CMake 3.16+**, and **git**. If Raylib is not
already installed, CMake fetches and builds it from source on the **first**
build (this needs an internet connection and takes a few minutes; later
builds are fast).

### Prerequisites

**Linux (Debian / Ubuntu)** — Raylib is compiled from source, so it needs the
graphics/dev headers:

```bash
sudo apt update
sudo apt install build-essential cmake git \
     libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev \
     libxinerama-dev libxcursor-dev libwayland-dev libxkbcommon-dev
```

**Linux (Fedora)**

```bash
sudo dnf install gcc-c++ cmake git \
     mesa-libGL-devel libX11-devel libXrandr-devel libXi-devel \
     libXinerama-devel libXcursor-devel wayland-devel libxkbcommon-devel
```

**macOS** — install the Xcode command-line tools and CMake:

```bash
xcode-select --install
brew install cmake
```

**Windows** — install [CMake](https://cmake.org/download/), [git](https://git-scm.com/),
and **Visual Studio** with the "Desktop development with C++" workload.

### Linux / macOS

```bash
cmake -S . -B build       # configure (fetches Raylib on first run)
cmake --build build       # compile
cd build
./snakes_ladders
```

### Windows (Visual Studio)

```bash
cmake -S . -B build
cmake --build build --config Release
cd build/Release
snakes_ladders.exe
```

> **Note:** run the game from the folder that contains `resources/`,
> `Snakes.txt`, and `Ladders.txt`. CMake copies these next to the executable
> automatically, so running from the `build/` directory works out of the box.

### Console version (text only, for testing the logic)

```bash
./snakes_console      # built alongside the GUI
```

---

## 🧱 Architecture

The game logic is kept **separate** from the graphics:

- `game.h` / `game.cpp` — pure logic, no rendering or OS-specific code.
- `main.cpp` — the Raylib front-end that draws the state.
- `final.cpp` — a small console front-end that drives the same logic.

This means the rules are tested independently of the GUI, and the same core
powers both the graphical and console versions.

---

## 📦 Dependencies

- [Raylib](https://www.raylib.com/) 5.5+ (auto-fetched by CMake if missing)
- A C++11 compiler (g++, clang, or MSVC)
- CMake 3.16+

## 🎨 Credits

- Font: **Roboto Bold** (Apache License 2.0, Google Fonts)
- Sound effects: Raylib example resources (free to use)
