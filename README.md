<p align="center">
  <img src="crosstown-02-logo.png" width="176" alt="CROSSTOWN '02 app icon: Night tile with a checker roundel, STOP spray and '02 marker">
</p>

<h1 align="center">CROSSTOWN '02</h1>

<p align="center"><strong>New York City, fall 2002.</strong> Skate Hell’s Kitchen, hail a cab through Midtown, and cross the bridge into New Jersey.</p>

<p align="center">
  <a href="hells-kitchen.jpg"><img src="hells-kitchen.jpg" width="49%" alt="Skating toward a block party in Hell’s Kitchen"></a>
  <a href="midtown.jpg"><img src="midtown.jpg" width="49%" alt="Driving a yellow cab through Midtown at dusk"></a>
</p>

**CROSSTOWN '02** is an open-world driving and skating game set in New York City at the tail end of 2002. Work through twelve jobs across Hell’s Kitchen, Midtown and New Jersey, or spend the afternoon kickflipping past hot dog carts and yellow cabs.

The whole game lives in one C++ source file, [`gridlock.cpp`](gridlock.cpp). Streets, buildings, vehicles, people, textures, sound effects and music are generated at startup, which leaves the app icon as the only build-time asset.

This is the game from Bijan Bowen’s Claude Opus 5.6 test, running under the CROSSTOWN '02 name with native macOS and Windows 11 backends.

## What’s in the city

- **Twelve jobs** that take you from Hell’s Kitchen to Midtown and across the bridge into New Jersey.
- **Foot, board or wheel:** walk the sidewalks, grab your skateboard, or flag down a cab and drive.
- **Trick and crash replays:** stick a landing or wreck a car, then hit **Z** to watch the last few seconds again.
- **A busy street:** pedestrians, traffic, police, storefronts, street signs and a city map full of places to stop.
- **Nothing pre-baked:** every texture, building, vehicle, person, sound effect and song comes out of the code at runtime.

<p align="center">
  <a href="kickflip.jpg"><img src="kickflip.jpg" width="82%" alt="Ollieing through a crosswalk with a mission prompt and trick score on screen"></a>
</p>

## One file, two native backends

No engine, no package manager, no third-party runtime libraries. `gridlock.cpp` compiles straight into a native game on both platforms:

|  | macOS | Windows 11 |
| --- | --- | --- |
| Window and input | Cocoa / Objective-C runtime | Win32 / WGL, Raw Input |
| Graphics | OpenGL 4.1 | OpenGL 4.1 |
| Text and 2D | CoreText, CoreGraphics | GDI+ |
| Audio | CoreAudio | WinMM |

The Night tile and checker roundel logo in this README is also the app icon. On Windows, `gridlock.ico` is embedded into `gridlock.exe` through `gridlock.rc`, and the window and taskbar icons are painted procedurally at startup from the same design. On macOS, the Dock icon is drawn in code with CoreGraphics.

## Run it on macOS

You’ll need Apple’s Command Line Tools. If you don’t have them, run `xcode-select --install` in Terminal first.

Open Terminal in the folder containing `gridlock.cpp` and run:

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

The macOS build uses only system frameworks; the Dock icon is drawn in code.

## Run it on Windows 11

You’ll need 64-bit Windows 11, OpenGL 4.1 support, and the TDM-GCC/MinGW-w64 `g++` compiler (10.3.0 is what this port is built and tested with). From the folder containing `gridlock.cpp`:

```bat
build-win.bat
.\gridlock.exe
```

Or compile the embedded icon resource and link the executable directly:

```bat
windres gridlock.rc -O coff -o gridlock.res.o
g++ -std=c++17 -O2 -Wa,-mbig-obj -mwindows -municode -static -static-libgcc -static-libstdc++ gridlock.cpp gridlock.res.o -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32
```

`gridlock.exe` is a native Windows GUI application with no console window and no third-party runtime libraries; it imports only Windows system DLLs. `gridlock.ico` and `gridlock.rc` are the only build-time assets.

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

## Saves

Progress is saved in `~/Library/Application Support/CROSSTOWN 02/save.txt` on macOS and `%APPDATA%\CROSSTOWN 02\save.txt` on Windows. Saves from the earlier GRIDLOCK '02 name in the old `GRIDLOCK 02` folder are picked up automatically; the next save is written under the new name.
