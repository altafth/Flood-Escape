# Flood Escape – 2D Flood Simulation & Safe Route Finder

A 2D interactive flood simulation and safe route-finding game built with **C++**, **OpenGL** and **FreeGLUT** for the **Computer Graphics & Image Processing Lab (CSE 402)** course.

## Project Walkthrough & DemoVideo
[![Watch Flood Escape Demo](assets/gameplay.jpeg)]([YOUR_GOOGLE_DRIVE_LINK](https://drive.google.com/file/d/11gEgIFTLCydh0m6Cmj3ymY95IdlEcOQq/view?usp=sharing))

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
Floods are a recurring challenge in Bangladesh, especially in the Sylhet region. **Flood Escape** simulates a rising flood across a **15×15 cartoonized 2D town map** with houses, branching roads, open ground and an elevated flood shelter. The flood rises one row from the bottom **every 5 seconds**. The player must reach the shelter before the water blocks the way, guided in real time by the shortest safe path found with **Breadth-First Search (BFS)**.

---

## Quick Start (Code::Blocks)

1. Unzip the project and open the **`flood5`** folder.
2. Double-click **`flood5.cbp`** (or in Code::Blocks: **File → Open… → `flood5.cbp`**).
3. Press **`F9`** (**Build → Build and run**).
4. The game window opens. Press the **Play (`▶`) button** at the top-right to see the guide panel.

A ready-built copy is also included: `bin/Release/flood5.exe` (with `freeglut.dll` beside it).

### Requirements
| Item | Version used to test |
| :--- | :--- |
| OS | Windows 10 / 11 (64-bit) |
| IDE | Code::Blocks 25.03 with its bundled MinGW-w64 (GCC 14.2) |
| Graphics | OpenGL (`opengl32`, `glu32`, part of Windows) |
| Windowing | **FreeGLUT** 3.x, 64-bit (`GL/glut.h`, `libfreeglut.a`, `freeglut.dll`) |
| Sound | WinMM (`winmm`, part of Windows) – no `.wav` files needed |

### One-time FreeGLUT setup (only if Code::Blocks says `GL/glut.h: No such file`)
Using the 64-bit **freeglut MSVC/MinGW package** (folders `include`, `lib/x64`, `bin/x64`):
1. Copy `include/GL/*.h` → `<CodeBlocks>\MinGW\x86_64-w64-mingw32\include\GL\`
2. Copy `lib/x64/libfreeglut.a` → `<CodeBlocks>\MinGW\x86_64-w64-mingw32\lib\`
3. `freeglut.dll` is **already shipped** in this project (project root, `bin/Debug`, `bin/Release`), so no system copy is required.

The project file uses the `$(CODEBLOCKS)` macro for include/library folders, so it works wherever Code::Blocks is installed (`C:\Program Files\CodeBlocks`, `D:\CodeBlocks`, …).

### Command line (MinGW g++)
```bash
g++ main.cpp -o flood5.exe -static -lfreeglut -lopengl32 -lglu32 -lwinmm -lgdi32
flood5.exe
```

---

## Key Features
- **15×15 Cartoonized 2D Map:** procedural OpenGL drawings – cartoon houses, connected roads with lane markings, grass and flowers, animated flood waves with foam, an elevated stilt flood shelter with a waving flag, and an animated player.
- **Rising Flood:** water rises one row every 5 seconds; a cell under water is deadly.
- **Real-Time BFS Safe Pathfinding:** the shortest dry path to the shelter is drawn as pulsing guide dots and re-computed after **every move** and **every flood rise**.
- **Random Spawn:** every new game / restart starts from a new valid position that is guaranteed to have a safe path.
- **Navbar Indicators:**
  - **SAFE LEVEL:** `MAXIMUM` inside the shelter, `PROXIMITY SAFE` when level with the shelter, otherwise `HIGH` / `MEDIUM` / `LOW` / `FAR` by path length.
  - **DANGER LEVEL:** `HIGH`, `MEDIUM`, `LOW` or `NEUTRAL` by distance from the water line.
- **1-Second Overhead Signs:** a red **No-Move** sign when blocked by a house or the map edge, a yellow **Danger** sign when moving down towards the flood.
- **Procedural Sound Effects:** footsteps, blocked thud, danger chirp, flood surge, button click, win fanfare and lose tones – synthesized in memory with WinMM (toggle with `M`).
- **Pause / Resume** (`P` key, top-bar `P` button, or the clickable prompt) and a **toggleable Info Panel** (`STATUS`, `MAP GUIDE`, `CONTROLS`) drawn above the pause overlay.
- **Win / Game Over cards** with a pulsing clickable restart button.
- **Presentation-ready window (new):** DPI-aware, sized to fit any screen, keeps its aspect ratio when resized, and `F` toggles fullscreen with larger text.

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

## How It Works
- **Grid model:** `cellType[x][y]` holds `GROUND`, `HOUSE`, `ROAD` or `SHELTER`; `flooded[x][y]` marks water. Row `y = 0` is the bottom.
- **Flood timer:** `glutTimerFunc` ticks once per second; every 5 ticks `riseWater()` floods the next row (the shelter is elevated and never floods).
- **BFS (`findPath`)**: starts at the player, expands to the 4 neighbours that are inside the map, not a house and not flooded, stores parents, then walks back from the shelter to mark the path.
- **Rendering:** `display()` draws tiles → flood overlay → path dots → player → overhead sign → navbar → overlays, all in a 15 × 16.2 world (`gluOrtho2D`).
- **Animation:** a 50 ms timer advances `animTime`, which drives waves, foam, flag, path pulse and the player's bob.

### Why BFS instead of A*?
Every walkable cell costs exactly **1 step** (an unweighted grid), where **BFS is guaranteed to find the shortest path**. On a 225-cell grid it runs in microseconds and is simpler than A*.

---

## Project Structure
```
flood5/
├── main.cpp            # complete game source (logic, rendering, sound, input)
├── flood5.cbp          # Code::Blocks project (Debug / Release targets)
├── flood5.layout       # Code::Blocks editor layout
├── freeglut.dll        # FreeGLUT runtime (64-bit)
├── README.md
└── bin/
    ├── Debug/   flood5.exe + freeglut.dll
    └── Release/ flood5.exe + freeglut.dll
```

---

## Improvements in this version
- Window now **fits the screen** (the old fixed 780×840 window was taller than a 1080p laptop screen at 150% scaling) and is centred.
- **Aspect ratio kept** on resize/maximize (letterboxing); mouse clicks and centred text follow the new viewport, so buttons stay clickable.
- **DPI-aware** rendering for sharp output on high-DPI laptops; **`F` fullscreen** with larger fonts for projector demos.
- Project file is **portable** (`$(CODEBLOCKS)` paths instead of a fixed install path) and links the C/C++ runtime **statically**, so only `freeglut.dll` is needed – and it is shipped with the project.
- README: correct project file name (`flood5.cbp`), `M`/`F` keys, setup and troubleshooting.

---

## Troubleshooting
| Problem | Fix |
| :--- | :--- |
| `GL/glut.h: No such file or directory` | Do the one-time FreeGLUT setup above. |
| `cannot find -lfreeglut` | Copy `libfreeglut.a` (64-bit) to `<CodeBlocks>\MinGW\x86_64-w64-mingw32\lib`. |
| `freeglut.dll was not found` when running | Keep `freeglut.dll` next to `flood5.exe` (already in `bin/Debug` and `bin/Release`). |
| “An Application Control policy has blocked this file” | Windows **Smart App Control** blocks newly built, unsigned programs. Run on a PC where it is off, or in Windows Sandbox. |
| No sound | Press `M` (sound may be muted) and check the Windows volume. |

---

## Demo Video
`Flood-Escape-Demo-4K.mp4` (3840×2160, 16:9, Bangla voice-over) is submitted with this project. It shows the project opened and built in Code::Blocks (0 errors, 0 warnings), then walks through every feature: the map, the rising flood, BFS safe path, navbar levels, overhead signs, pause and info panel, game over / restart and escaping to the shelter.
