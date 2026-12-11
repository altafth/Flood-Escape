# Flood Escape – 2D Flood Simulation & Safe Route Finder

A 2D interactive flood simulation and safe route-finding game built with **C++**, **OpenGL**, **FreeGLUT**, and **WinMM procedural audio** for the **Computer Graphics & Image Processing Lab (CSE 402)** course.

## Play Online (No Installation Required)

[![Play Flood Escape Online](https://img.shields.io/badge/▶_Play_Online-Flood_Escape-2ea44f?style=for-the-badge)](https://flood-escaper.netlify.app/)

**[Play Flood Escape directly in your browser (PC & Mobile)](https://flood-escaper.netlify.app/)**

*Controls: Arrow keys / WASD to move, `P` to pause, `M` to mute, `R` to restart, `F` for fullscreen (touch controls included on mobile).*

---

## Game Trailer

[![Watch Flood Escape Trailer](assets/gameplay.jpeg)](https://drive.google.com/file/d/17KYX8HsY-zCA68tR9QvaLY9aPuEwxxYy/view?usp=sharing)

**[Watch the Flood Escape Game Trailer on Google Drive](https://drive.google.com/file/d/17KYX8HsY-zCA68tR9QvaLY9aPuEwxxYy/view?usp=sharing)**

*Click the banner above to watch the short game trailer.*

---

## Presentation & Full Demo

- **Presentation Slides:** [Flood-Escape.pptx](docs/Flood-Escape.pptx)
- **Full Presentation & Demo Video:** [Watch the Full Presentation & Live Demo on Google Drive](https://drive.google.com/file/d/11gEgIFTLCydh0m6Cmj3ymY95IdlEcOQq/view?usp=sharing)

> The full demo video (Bangla voice-over) demonstrates opening and building the project in Code::Blocks (0 errors, 0 warnings) and walks through every feature: the 15×15 cartoon map, rising flood, real-time BFS safe path, dynamic navbar indicators, overhead contextual signs, procedural sound effects, pause & info panel, game over/restart, and escaping to the shelter.

---

## Project Information
- **Project Title:** Flood Escape – Flood Simulation and Safe Route Finder
- **Student Name:** Altaf Hosen
- **Student ID:** 231-115-108
- **Batch & Section:** 58th Batch, Section (C)
- **Department:** Computer Science & Engineering, Metropolitan University, Bangladesh
- **Course:** Computer Graphics & Image Processing Lab (CSE 402)
- **Submitted to:** Shrabanti Chowdhury, Lecturer, Department of CSE

---

## Overview
Floods are a recurring challenge in Bangladesh, especially in the Sylhet region. **Flood Escape** simulates a rising flood across a **15×15 cartoonized 2D town map** with houses, branching roads, open ground, and an elevated flood shelter. The flood rises one row from the bottom **every 5 seconds**. The player must reach the shelter before the water blocks the way, guided in real time by the shortest safe path found with **Breadth-First Search (BFS)**.

### Map & Interface Overview
![Flood Escape Map & Interface Overview](assets/map.jpeg)

---

## Key Features
- **15×15 Cartoonized 2D Map:** Procedural OpenGL drawings — cartoon houses, connected roads with lane markings, grass and flowers, animated flood waves with foam, an elevated stilt flood shelter with a waving flag, and an animated player.
- **Rising Flood:** Water rises one row every 5 seconds; stepping into or being caught by flooded cells ends the game.
- **Real-Time BFS Safe Pathfinding:** The shortest dry path to the shelter is drawn as pulsing guide dots and recomputed after **every move** and **every flood rise**.
- **Random Spawn:** Every new game or restart spawns the player at a valid position guaranteed to have a reachable safe path.
- **Dynamic Navbar Indicators:**
  - **SAFE LEVEL:** `MAXIMUM` inside the shelter, `PROXIMITY SAFE` when aligned with the shelter row, otherwise `HIGH` / `MEDIUM` / `LOW` / `FAR` based on path length.
  - **DANGER LEVEL:** `HIGH`, `MEDIUM`, `LOW`, or `NEUTRAL` based on distance from the rising water line.
- **1-Second Overhead Signs:** A red **No-Move (`⊘`)** sign when blocked by a house or map boundary, and a yellow **Warning (`!`)** sign when moving downward toward the flood.
- **Procedural Sound Effects (WinMM):** Footsteps, blocked thud, danger chirp, flood surge, button click, win fanfare, and lose tones — synthesized in memory with no external `.wav` files required (toggle with `M`).
- **Pause / Resume & Info Panel:** Pause anytime (`P` key, top-bar `P` button, or clickable prompt) and toggle the live Info Panel (`STATUS`, `MAP GUIDE`, `CONTROLS`) using the top-right **Play (`▶`)** button.
- **Win / Game Over Cards:** Centered modal cards with a pulsing clickable restart button.
- **Presentation-Ready Display:** DPI-aware window that fits any screen, maintains aspect ratio on resize/maximize, and supports fullscreen mode (`F`) with scaled text.

---

## Controls
| Input | Action |
| :--- | :--- |
| **Arrow keys** (`↑` `↓` `←` `→`) | Move the character |
| **`P`** or top-bar **`P` button** | Pause / Resume |
| Top-bar **Play (`▶`) button** | Show / hide the Info Panel |
| **`M`** | Sound on / off |
| **`F`** | Fullscreen on / off |
| **`R`** or click the restart prompt | Restart with a new random spawn |
| **`Esc`** | Quit |

---

## Quick Start (Code::Blocks)

1. Clone this repository or download and extract the ZIP:
   ```bash
   git clone [https://github.com/altafth/Flood-Escape.git](https://github.com/altafth/Flood-Escape.git)
   ```
2. Open the **`Flood-Escape`** folder and double-click **`flood5.cbp`** (or in Code::Blocks: **File → Open… → `flood5.cbp`**).
3. Press **`F9`** (**Build → Build and run**).
4. Once the game window opens, click the **Play (`▶`)** button at the top-right to view the live guide panel.

### Requirements
| Item | Version Used to Test |
| :--- | :--- |
| OS | Windows 10 / 11 (64-bit) |
| IDE | Code::Blocks 25.03 with bundled MinGW-w64 (GCC 14.2) |
| Graphics | OpenGL (`opengl32`, `glu32`, included in Windows) |
| Windowing | **FreeGLUT** 3.x, 64-bit (`GL/glut.h`, `libfreeglut.a`, `freeglut.dll`) |
| Sound | WinMM (`winmm`, included in Windows) — no `.wav` files needed |

### One-Time FreeGLUT Setup (if `GL/glut.h` or `freeglut.dll` is missing)
Download the 64-bit **FreeGLUT MinGW package** (containing `include`, `lib/x64`, `bin/x64`):
1. Copy `include/GL/*.h` → `<CodeBlocks>\MinGW\x86_64-w64-mingw32\include\GL\`
2. Copy `lib/x64/libfreeglut.a` → `<CodeBlocks>\MinGW\x86_64-w64-mingw32\lib\`
3. Copy `bin/x64/freeglut.dll` → `C:\Windows\System32\` (or place it beside the built `flood5.exe`).

The project file uses the `$(CODEBLOCKS)` macro for include/library paths, so it works regardless of where Code::Blocks is installed.

### Build via Command Line (MinGW g++)
```bash
g++ main.cpp -o flood5.exe -static -lfreeglut -lopengl32 -lglu32 -lwinmm -lgdi32
flood5.exe
```

---

## How It Works
- **Grid Model:** `cellType[x][y]` stores `GROUND`, `HOUSE`, `ROAD`, or `SHELTER`; `flooded[x][y]` tracks submerged tiles (`y = 0` is the bottom row).
- **Flood Timer:** `glutTimerFunc` ticks every 1000 ms; every 5 ticks, `riseWater()` floods the next row (the elevated shelter never floods).
- **BFS (`findPath`):** Expands from the player to the 4 orthogonal neighbors that are inside the grid, walkable, and dry; records parent nodes and backtracks from the shelter to highlight the shortest path.
- **Rendering:** `display()` renders tiles → flood overlay → BFS path dots → player → overhead sign → navbar → overlays inside a `15 × 16.2` orthographic world (`gluOrtho2D`) with double buffering (`GLUT_DOUBLE`).
- **Animation:** A 50 ms timer increments `animTime`, animating wave ripples, foam, waving flag, pulsing guide dots, and player movement.

### Why BFS Instead of A*?
Every walkable cell has a uniform movement cost of **1 step** (unweighted grid), where **BFS guarantees the exact shortest path**. On a 15×15 (225-cell) grid, BFS executes in microseconds with simpler queue logic and zero priority-queue overhead.

---

## Project Structure
```text
Flood-Escape/
├── main.cpp                  # Complete C++/OpenGL game source (logic, rendering, WinMM audio)
├── flood5.cbp                # Code::Blocks project file (Debug / Release targets)
├── .gitignore                # Excludes local build outputs (bin/, obj/, .exe, .dll)
├── README.md                 # Project documentation
├── web/
│   └── index.html            # Standalone HTML5 Canvas + Web Audio browser port
├── assets/
│   ├── gameplay.jpeg         # Game banner & trailer thumbnail
│   └── map.jpeg              # Annotated 15x15 map & UI overview
└── docs/
    └── Flood-Escape.pptx     # Final project presentation slides
```

---

## Troubleshooting
| Problem | Fix |
| :--- | :--- |
| `GL/glut.h: No such file or directory` | Complete the one-time FreeGLUT header setup above. |
| `cannot find -lfreeglut` | Copy 64-bit `libfreeglut.a` to `<CodeBlocks>\MinGW\x86_64-w64-mingw32\lib\`. |
| `freeglut.dll was not found` | Place 64-bit `freeglut.dll` next to `flood5.exe` or in `C:\Windows\System32\`. |
| "An Application Control policy has blocked this file" | Windows Smart App Control blocks unsigned local binaries; run on a PC with it disabled or in Windows Sandbox. |
| No sound | Press `M` to unmute in-game audio and check your Windows system volume. |