# AGENTS.md

## Project

- **CROSSTOWN '02** is an open-world driving/skating game. [`gridlock.cpp`](gridlock.cpp) (~1.4k lines) is the entry point and platform layer; it includes 24 ordered system modules in [`src/`](src) (~77k lines total). The source and binary keep their original `gridlock.cpp` / `gridlock.exe` names. The README images are screenshots only.
- **Two native backends, one translation unit:** macOS (Cocoa/Objective-C runtime, OpenGL 4.1, CoreGraphics/CoreText, CoreAudio) under `__APPLE__`, and Windows 11 (Win32/WGL, GDI+, WinMM) under `_WIN32`. Any other target hits `#error`.
- **No package manager or external runtime assets.** Streets, vehicles, people, textures, sound effects, and music are generated procedurally at startup. Do not add third-party dependencies or asset files unless the task requires it; `gridlock.ico`/`gridlock.rc` are the only approved build-time assets (embedded Windows executable icon). Tests live in `tests/`, CI in `.github/workflows/ci.yml`.

## Build and run

### Windows 11 (x64, TDM-GCC/MinGW-w64 `g++` 10.3.0)

```bat
build-win.bat
.\gridlock.exe
```

Direct command (same steps as the script):

```bat
windres gridlock.rc -O coff -o gridlock.res.o
g++ -std=c++17 -O2 -Wa,-mbig-obj -mwindows -municode -static -static-libgcc -static-libstdc++ gridlock.cpp gridlock.res.o -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32
```

- Output is `gridlock.exe`, a console-free GUI-subsystem executable with the embedded icon resource (`.rsrc` section from `gridlock.res.o`). `-municode` is required for `wWinMain`; without it linking fails. `-Wa,-mbig-obj` avoids the COFF section limit on this large single translation unit (required for `-O0` builds; keep it).
- `build-win.bat` locates `g++` and `windres` on `PATH` or falls back to `C:\TDM-GCC-64\bin\g++.exe` / `windres.exe`, compiles `gridlock.rc` (which references `gridlock.ico`, a 16/24/32/48/64/128/256 multi-size icon), then links `gridlock.res.o`, using `%~dp0`.
- Full `-O2` builds are slow (~10+ minutes) in this environment; use targeted probes/runtime checks before triggering a full rebuild. A successful build should import only Windows system DLLs (`objdump -p gridlock.exe | grep "DLL Name"`): no `libgcc`, `libstdc++`, or `libwinpthread`.
- OpenGL 4.1 core is required; startup shows a `MessageBoxA` and exits if context/loader/shader setup fails.
- `-DGAME_TEST` compiles out both window backends and entry points (`wWinMain`/`main`). `platformInit()` and `winLoadGL()` are called from `Game::init()`; a runtime harness must provide a current OpenGL 4.1 context. Quick compile gate: `g++ -std=c++17 -O0 -DGAME_TEST -fsyntax-only gridlock.cpp` (use `-municode -DUNICODE -D_UNICODE` for a full-window-backend syntax check without `-DGAME_TEST`).
- Standalone tests: `sh tests/run_tests.sh` builds and runs `tests/test_core_math.cpp` against `src/01_core_math.inc`.

### macOS

Requires Apple Command Line Tools (`xcode-select --install`):

```sh
clang++ -std=c++17 -O2 gridlock.cpp -o gridlock \
  -framework Cocoa -framework OpenGL -framework CoreText \
  -framework CoreGraphics -framework AudioToolbox
./gridlock
```

- This Windows machine has no macOS toolchain; macOS compatibility is maintained by keeping Apple code under `__APPLE__` and can only be source-inspected here. Do not claim a macOS build was tested unless it actually ran on macOS.

## Navigating the source

Use the numbered section modules (`src/NN_*.inc`) rather than reading the translation unit end-to-end; gameplay and shader code is dense and many lines are very long.

- `01_core_math`, `02_renderer` (+ embedded GLSL), `03_signage_text`, `04_map`, `05_world` (+ streaming), `06_characters`, `07_vehicles`, `08_audio`, `09_driving_crash`, `10_computer_drivers`, `11_street_life`, `12_police_armed`, `13_skating`, `14_player`, `15_replay_camera`, `16_traffic`, `17_collectibles_places`, `18_missions`, `19_ink`, `20_hud`, `21_city_plan`, `22_saves`, `23_front_end`, `24_game_loop_window`.
- The `.inc` files are included by `gridlock.cpp` in numeric order and are not standalone translation units; keep dependencies in that order and preserve the exact include sequence. `gridlock.cpp` holds the shared includes, platform compatibility blocks and platform helpers. Windows blocks are marked `// WIN-GL-BEGIN`, `WIN-CG`, `WIN-TEXT`, `WIN-WAVE`, `WIN-FS` at the top of `gridlock.cpp`; the Win32 `Window` block is in `src/24_game_loop_window.inc`. Focused probes can extract these blocks with `sed`/Python and compile them against the real code.
- No formatter or linter is configured. Match the surrounding compact style (2-space indentation, dense one-line blocks) and avoid reformatting unrelated code.

## Platform and architecture gotchas

- **Headers/macros (Windows):** `_WIN32_WINNT`/`WINVER` must be `0x0A00`; `NOMINMAX` and `WIN32_LEAN_AND_MEAN` are defined before includes; `<objidl.h>` must precede `<gdiplus.h>` under `WIN32_LEAN_AND_MEAN`; never use `using namespace Gdiplus` (game has `Font`, `Pen`, `Rect` types). After Windows headers, `near`, `far`, `small`, `FAR`, `NEAR`, and `KP_X/KP_Y/KP_RP` are `#undef`ed because they collide with real game identifiers. Add `#undef` for any further Win32 macro collisions.
- **Loop:** simulation is fixed 120 Hz (`DT = 1.f / 120` in section 13). `Game::tick(bool control)` advances one tick; `Game::advance(float dt, bool fixed)` accumulates up to 8 ticks/frame and interpolates `Snap` states; replay rewinds `gTime`/`gEnv`. `Game::frame()`/`Game::warm()` render; `platformInit()` starts GDI+/1 ms timer resolution; `platformNow()`/`platformSleepUs()` are the portable clock/sleep helpers.
- **OpenGL:** 84 GL entry points are loaded after an explicit WGL 4.1 core context via validated `wglGetProcAddress` (sentinel rejection + `opengl32.dll` fallback). `winLoadGL()` must succeed before any GL call; `Game::init()` and `Window::open()` enforce it. No lower-profile fallback. GLSL lives in raw strings in section 2 (plus ink in 19, city plan in 21); keep C++ uniform packing and `GLSL_COMMON` in sync.
- **GDI+ compatibility (`WIN-CG`/`WIN-TEXT`):** premultiplied contexts use `PixelFormat32bppPARGB` (not `ARGB`, which stores straight alpha in external buffers). RGBA atlas pages are backed directly by GDI+ as premultiplied BGRA; `Atlas::finish()` calls `winCGSwapBGRA()` before the existing unpremultiply loop and `GL_RGBA` upload. Grayscale contexts render into an internal PARGB buffer; `winCGReadGray()` copies the premultiplied R channel (coverage) and must be called before release in `UI::init`, `UI::words`, and `Ink::bake`. Clear operations use `CompositingModeSourceCopy`. Text is drawn as outlined glyph paths under the current CTM, with grayscale AA (never ClearType), cap height measured from rendered `'H'` bounds, and per-call GDI+ objects so `Ink::bake` parallel workers share no GDI+ handles. `GdiplusShutdown` runs in `platformShutdown()` only after all GDI+ objects are destroyed.
- **Fonts:** macOS names are mapped at runtime to installed Windows families with fallbacks (e.g. Arial Narrow Bold for condensed faces, Georgia Bold for Copperplate, Ink Free/Segoe Print for Chalkduster, Consolas for Menlo). `Copperplate Gothic` is absent on the test machine; minor typography differences are expected. No font files are bundled.
- **Win32 window/input:** WGL bootstrap is in `winCreateGLContext()`. Two top-level windows are created at startup: the normal windowed `hwnd` and a hidden borderless `WS_POPUP` fullscreen `fswnd`, sharing the same OpenGL context; F11/Alt+Enter switch the active window/DC instead of changing window styles (style changes under per-monitor DPI awareness left the WGL backbuffer at its old size on the test GPU). Keep `activeWnd()`/`activeDC()` in sync when editing window code. Raw mouse input is registered with a NULL target so `WM_INPUT` follows keyboard focus to whichever window is active; while grabbed, relative look deltas come from `WM_INPUT` (`mx += dx`, `my -= dy`), the cursor is clipped/hidden, and `WM_MOUSEMOVE` recenter noise is ignored. Keyboard input uses physical scan codes (so controls keep QWERTY positions on AZERTY/QWERTZ); keycaps relabel from the active layout via `MapVirtualKeyExW`. Minimize/restore skip rendering while minimized, `WM_CLOSE` mirrors the game's two-step quit confirmation, and `WM_ENTERSIZEMOVE` uses a 16 ms timer for live resize repaint. `place()` feeds monitor refresh rate to `Pacer` and `R.budget`.
- **Audio:** macOS keeps CoreAudio under `__APPLE__`. Windows uses `WinWave` (WinMM `waveOut`, 44.1 kHz 16-bit stereo, 4×512-frame event-driven ring) on a feeder thread calling `Mixer::render` directly with NaN-safe clamp/round conversion. Open failure is silent (game continues); `stop()` is idempotent and called from `leave()` and `~Audio()`.
- **Persistence:** macOS saves to `~/Library/Application Support/CROSSTOWN 02/save.txt`; Windows saves to `%APPDATA%\CROSSTOWN 02\save.txt` (Known Folder `FOLDERID_RoamingAppData` with `APPDATA`/`USERPROFILE` fallbacks, wide Win32 file APIs, atomic temp-file + `FlushFileBuffers` + `MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`). Both preserve `SaveData::each()` as the single field list and existing invariants: regular file, `< 1<<18` bytes, invalid files moved to `save.bad.txt`, mismatched known saves copied there. Saves in the legacy `GRIDLOCK 02` folder (and its old `GRIDLOCK 02 SAVE` header) are still accepted when no current save exists, without a `save.bad.txt` copy; the next write goes to `CROSSTOWN 02`. Add save fields to `SaveData::each()` and keep `SaveData`/`SaveOut`/`SaveIn` compatible.
- **Branding and icons:** user-visible title, window class/titles, macOS plist/menu strings, and save header live under the `CROSSTOWN '02` name. `Front::logo` (section 23) draws the procedural wordmark and checker/crosswalk medallion in `Ink`; there are no logo asset files. Approved app icon is the **Night tile + roundel**: `0x0f0d13` rounded tile (480x480 at 16,16, radius 108, `0x3c362c` 4 px rim) with a centred checker roundel (cx 256, cy 212, R 154; `0xf7f0de` paper rim, `.885R` CAB/NIGHT checker annulus, `0xfbb51c` disc `.53R`, `0x0f0d13` disc `.47R`, four CAB receding bars), white `'02` marker at (302,386) rotated +5.5° with NIGHT outline, `0xe5361f` spray around (350,392) R150 (900 deterministic dots, xorshift seed 5), and a 2-row CAB/NIGHT checker strip at bottom (70,443, 372x40, cell 20, radius 6; y-up CG y=29). Windows paints this at startup in GDI+ (`winIconMaster`/`winIconHicon`, 1024 master resampled to 256 big + 32 small HICONs), sets `wc.hIcon` and sends `WM_SETICON` (`ICON_BIG`/`ICON_SMALL`) to both `hwnd` and `fswnd`, destroys owned HICONs in `Window::leave()` after the windows, and falls back to the embedded resource `ID 1` (then `IDI_APPLICATION`). macOS `Front::icon()` paints the same design in y-up CoreGraphics (512 canvas, +0.096 rad marker rotation) and passes an `NSImage` to `setApplicationIconImage:`. `fatalError` dialogs use `Crosstown '02`.
- **Controls docs:** the README control and gamepad tables cover the main inputs. The top-of-file comment lists more controls (tricks, weapons, aim, horn/radio/camera/reset); `Key` + input handling in `src/24_game_loop_window.inc` is the executable source of truth. Gamepad sources use `SRC_PAD_*` in `Held`; apply the same source through `applyPad` rather than touching `Input` directly.

## Reference docs

- Design: `docs/superpowers/specs/2026-12-23-windows-11-native-backend-design.md`
- Design review: `docs/superpowers/reviews/2026-12-23-windows-11-design-review.md`
- Implementation plan: `docs/superpowers/plans/2026-12-23-windows-11-native-backend-plan.md`
