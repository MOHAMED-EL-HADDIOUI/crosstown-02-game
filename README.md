<p align="center">
  <img src="crosstown-02-logo.png" width="168" alt="CROSSTOWN '02 app icon: a Night tile with a yellow checker roundel, red STOP spray and a white '02 marker">
</p>

<h1 align="center">CROSSTOWN '02</h1>

<p align="center"><strong>A whole New York City in one C++ build.</strong><br>
Open-world driving and skating in the fall of 2002.</p>

<p align="center">
  <img src="https://img.shields.io/badge/platform-macOS%20%7C%20Windows%2011-fbb51c?style=flat-square&labelColor=0f0d13" alt="Platforms: macOS and Windows 11">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?style=flat-square&logo=cplusplus&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/OpenGL-4.1-5586A4?style=flat-square&logo=opengl&logoColor=white" alt="OpenGL 4.1">
  <img src="https://img.shields.io/badge/jobs-12-e5361f?style=flat-square&labelColor=0f0d13" alt="12 jobs">
  <img src="https://img.shields.io/badge/source-24%20modules-f7f0de?style=flat-square&labelColor=0f0d13" alt="24 source modules">
</p>

<p align="center">
  <a href="#run-it"><strong>Run it</strong></a> &middot;
  <a href="#first-ride"><strong>Controls</strong></a> &middot;
  <a href="#under-the-hood"><strong>How it works</strong></a>
</p>

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>
<p align="center"><sub>Block Party ’02 in Hell’s Kitchen &middot; Midtown at dusk</sub></p>

**CROSSTOWN '02** is an open-world driving and skating game set in New York City in the fall of 2002. Work your way through twelve jobs across Hell’s Kitchen, Midtown and New Jersey, or take the long way home past hot dog carts, storefronts and yellow cabs.

Everything you see and hear runs from one C++ translation unit: [`gridlock.cpp`](gridlock.cpp) holds the platform layer and includes 24 system modules in [`src/`](src) (~77,000 lines total). Streets, buildings, vehicles, people, textures, sound effects and music are generated at startup. The only build-time asset is the app icon.

> **Origin and license:** CROSSTOWN '02 is a new edition of [GRIDLOCK '02](https://github.com/OminousIndustries/gridlock-02), the game from Bijan Bowen's Claude Opus 5.6 test, released under The Unlicense. This edition adds the native Windows 11 backend, the CROSSTOWN '02 identity and Night tile icon, build tooling, docs and refactoring by [EL HADDIOUI MOHAMED](https://github.com/MOHAMED-EL-HADDIOUI). See [CREDITS.md](CREDITS.md); all code is public domain under [The Unlicense](LICENSE).

## The city is yours

- **Twelve jobs.** A campaign that starts in Hell’s Kitchen, crosses Midtown and heads over the bridge into New Jersey.
- **Walk, skate or drive.** Hop on a board, flag down a cab, or take the wheel of the cars sharing the road.
- **Trick and crash replays.** Stick a landing or wreck a car, then hit **Z** to watch the last few seconds again.
- **Street life.** Pedestrians, traffic, police, storefronts, street signs and a city map full of places to stop.
- **Nothing pre-baked.** Geometry, textures, characters, sound effects and music are built in code at startup.

<p align="center">
  <a href="kickflip.jpg"><img src="kickflip.jpg" width="82%" alt="Kickflipping toward the blue rail with a mission prompt and trick score visible"></a>
</p>
<p align="center"><sub>Kickflip +80 on the way to the blue rail.</sub></p>

## Under the hood

No engine, no package manager, no third-party runtime libraries. `gridlock.cpp` and the ordered modules in `src/` compile directly for both platforms:

|  | macOS | Windows 11 |
| --- | --- | --- |
| Window and input | Cocoa / Objective-C runtime | Win32 / WGL, Raw Input |
| Graphics | OpenGL 4.1 | OpenGL 4.1 |
| Text and 2D | CoreText, CoreGraphics | GDI+ |
| Audio | CoreAudio | WinMM |

- **Deterministic 120 Hz simulation** with interpolated rendering and replays that rewind the world state.
- **Procedural content pipeline** covering city layout, geometry, signage, textures, characters, vehicles, synthesized audio and music.
- **Native app icon** embedded in the Windows executable and painted at runtime for window, taskbar and macOS Dock icons.
- **Portable saves** written atomically, with existing `GRIDLOCK '02` saves picked up automatically.

**Repository layout:** [`gridlock.cpp`](gridlock.cpp) is the entry point and platform layer; [`src/`](src) holds the 24 ordered systems (`01_core_math.inc` through `24_game_loop_window.inc`); [`tests/`](tests) holds the standalone math tests; [`.github/workflows/ci.yml`](.github/workflows/ci.yml) builds Windows and macOS and runs the tests; [`build-win.bat`](build-win.bat) drives the Windows build; `gridlock.ico` and `gridlock.rc` hold the embedded Windows icon.

## Run it

### macOS

**Requirements:** macOS with Apple’s Command Line Tools (`xcode-select --install`). From the repository root (keep `gridlock.cpp` and `src/` together):

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The build uses only system frameworks; the Dock icon is drawn in code.

### Windows 11

**Requirements:** 64-bit Windows 11, OpenGL 4.1, and TDM-GCC/MinGW-w64 `g++` 10.3.0 (the toolchain this port is built and tested with). From the repository root (keep `gridlock.cpp` and `src/` together):

```bat
build-win.bat
.\gridlock.exe
```

`build-win.bat` compiles `gridlock.rc` with `windres`, links the embedded icon and builds a console-free executable. To run the steps yourself:

```bat
windres gridlock.rc -O coff -o gridlock.res.o
g++ -std=c++17 -O2 -Wa,-mbig-obj -mwindows -municode -static -static-libgcc -static-libstdc++ gridlock.cpp gridlock.res.o -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32
```

`gridlock.exe` imports only Windows system DLLs. `gridlock.ico` and `gridlock.rc` are the only build-time assets.

## First ride

Press **G** to grab your skateboard, **W** to push and **Space** to ollie. Land a trick or wreck a car, then hit **Z** to watch the replay.

| Key | Action |
| --- | --- |
| WASD or arrow keys | Move or steer |
| Mouse | Look around |
| F | Get in or out of a vehicle |
| G | Get on or off the skateboard |
| Space | Jump, ollie, hop or use the handbrake |
| Shift | Sprint, manual or wheelie |
| E | Talk, buy something or answer the phone |
| M | Open the city map |
| Z | Replay the last trick, stunt or crash |
| Tab | Show all controls |
| Esc | Pause |
| F11 or Alt+Enter | Toggle fullscreen (Windows; on macOS use Cmd+F) |

### Gamepad

Plug in a controller and play without the keyboard. Windows reads Xbox-compatible controllers through XInput (loaded on demand); macOS supports extended GameController-compatible controllers.

| Input | Action |
| --- | --- |
| Left stick or D-pad | Move, steer, or choose a menu item |
| Right stick | Look around |
| A | Jump, ollie, handbrake or confirm |
| B | Talk, buy, answer the phone or confirm |
| X | Tricks, punch or fire |
| Y | Get in or out of a vehicle |
| LB / RB | Skateboard on / off / replay |
| LT / RT | Sprint, manual or wheelie / accelerate or push |
| Back / Start | City map / pause |
| Left / right stick click | Reset / camera |

## Checks

Run `sh tests/run_tests.sh` for the standalone core-math tests. GitHub Actions runs those tests and builds both the Windows executable and the macOS binary on every push and pull request.

## Saves

Progress is saved in `~/Library/Application Support/CROSSTOWN 02/save.txt` on macOS and `%APPDATA%\CROSSTOWN 02\save.txt` on Windows. Saves from the earlier GRIDLOCK '02 name in the old `GRIDLOCK 02` folder load automatically, and the next write goes to the new name.

---

<p align="center"><sub>CROSSTOWN '02 &middot; New York City, fall 2002 &middot; <a href="LICENSE">The Unlicense</a> &middot; <a href="CREDITS.md">Credits</a></sub></p>
