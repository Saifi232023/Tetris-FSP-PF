# The Tetris Challenge

A native C++/CMake Windows GUI Tetris project for Programming Fundamentals.

## Build

```powershell
cmake -S . -B build
cmake --build build
```

Run the executable from the build folder:

```powershell
.\build\Debug\TetrisChallenge.exe
```

With MinGW Makefiles or Ninja, the executable may instead be at
`.\build\TetrisChallenge.exe`.

## Controls

- Left / Right: move the current block
- Up or Z: rotate
- Down: soft drop
- Space: hard drop
- P: pause / resume
- Esc: pause or go back

## Project Features

- Random generation of I, O, L, J, S, Z, and T blocks
- Matrix-based grid management with full-line clearing
- Rotation, gravity, soft drop, and hard drop
- Score increases by cleared lines: 10, 30, 60, or 100 points multiplied by level
- Speed increases as the level rises
- Top 10 high scores saved in `highscores.txt` beside the executable
