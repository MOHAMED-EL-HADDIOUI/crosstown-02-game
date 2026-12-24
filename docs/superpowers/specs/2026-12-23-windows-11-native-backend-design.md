# GRIDLOCK '02 — Native Windows 11 Backend Design

Date: 2026-12-23
Status: Proposed — awaiting human approval

## Intent and why

GRIDLOCK '02 currently builds and runs only on macOS because the platform boundary is written against Cocoa, CoreGraphics/CoreText, AudioToolbox, and a few POSIX/macOS helpers. The goal is a native Windows 11 build of the same game, launched from this repository, with no gameplay or renderer rewrite.

The chosen direction is a **native Win32 backend inside `gridlock.cpp`**, selected by the user over a Windows-only fork and an SDL3/Cairo/miniaudio rewrite. It keeps macOS support, adds no third-party libraries or runtime asset files, and uses only DLLs shipped with Windows 11.

## Goals

- Build `gridlock.exe` on Windows 11 with the installed TDM-GCC/MinGW `g++` (C++17, 64-bit) and run it natively without a VM, WSL, or console window.
- Preserve the existing macOS build path under `__APPLE__`.
- Keep the game logic, simulation, renderer, GLSL, and asset generation unchanged; only the platform layer and a few portable file/time helpers change.
- Support the complete playable loop on Windows: window creation, loading/warm-up, title/front-end, gameplay input, mouse look/capture, pause/menu, replay, fullscreen toggle, audio output, and saving progress.
- Leave the repository with a working Windows build command/script and updated docs (`README.md`, `AGENTS.md`).

## Non-goals

- No gameplay balance, physics, renderer, shader, or mission changes.
- No new external libraries, package manager, CMake/Vcpkg setup, downloaded font files, or asset files.
- No pixel-identical typography: macOS-only fonts are replaced by installed Windows equivalents.
- No MSVC-specific project files or multi-platform CI in this change; the target toolchain is the local MinGW `g++`. (Code should avoid gratuitous MSVC-incompatible constructs where practical.)
- No redesign of the audio mixer or OpenGL rendering pipeline.

## Anti-goals

- Making the game Windows-only or deleting the Cocoa backend.
- Shipping a build that opens a console window or requires the user to edit the source to compile.
- Faking Windows support with a wrapper script/WSL or by stubbing out audio/text/window behavior so the game is not actually playable.
- Letting Windows macros (`min`, `max`, `near`, `far`, `small`) corrupt existing game identifiers.

## Constraints and findings

- `gridlock.cpp` is ~74.5k lines / 3.4 MB; sections 1–23 are mostly portable C++17, with macOS dependencies concentrated in:
  - top-of-file includes and the `#error` guard;
  - section 3 (`Paint`, `Atlas`, HUD `UI` text) and section 19 (`Ink`) using CoreGraphics/CoreText;
  - section 8 `Mixer`/`Audio` output, which already renders float stereo itself and only needs an output device;
  - section 22 `Saves`, which uses POSIX file calls and `~/Library/Application Support`;
  - section 24 `Window`/`Game` loop, which uses Cocoa through `objc_msgSend`, plus `GAME_TEST` exclusion.
- The game uses 84 distinct OpenGL entry points and requests OpenGL 4.1 core (`#version 410 core` shaders). Windows `opengl32.dll` only exports OpenGL 1.1, so GL 3/4 functions must be loaded at runtime.
- The local environment has TDM-GCC 10.3.0 (`g++`, posix threads, x86_64-w64-mingw32) with Win32, GDI+, WGL, and WinMM headers/libraries. The machine is Windows 11, so the build and runtime can be verified locally.
- No build files, tests, or CI exist. The existing macOS-only `README.md` and `AGENTS.md` must be updated; `AGENTS.md` currently states the project is macOS-only.

## Approaches considered

1. **Native Win32 backend in `gridlock.cpp` (chosen).** Use `#ifdef _WIN32` branches for a Win32/WGL window, an embedded OpenGL loader, a GDI+ compatibility layer for the used CoreGraphics/CoreText subset, WinMM `waveOut` for audio, and Win32 file/time helpers. No third-party dependencies; macOS path stays compiled under `__APPLE__`. Cost: a larger single file and a sizeable platform implementation, but contained to the boundary.
2. **Windows-only fork.** Same backend, but delete the Cocoa code. Simpler source, but loses macOS support; rejected because the user chose to preserve macOS.
3. **SDL3 + GLAD + Cairo/Skia + miniaudio.** Cleaner multi-platform libraries, but requires CMake and bundled/installed dependencies plus font assets, breaks the single-file/zero-dependency setup, and is a much larger rewrite. Rejected.

## Design

### 1. Platform selection and source layout

- Replace the top guard with `#if !defined(__APPLE__) && !defined(_WIN32) #error ... #endif`.
- Keep existing macOS code in place, guarded by `#ifdef __APPLE__` where needed; add a Windows compatibility/platform block guarded by `#ifdef _WIN32`.
- On Windows, include Win32/GDI+/OpenGL/WinMM headers with `NOMINMAX` and `WIN32_LEAN_AND_MEAN`, then `#undef near`, `far`, `small` (and any other macro that collides with game identifiers). Existing standard headers remain available.
- Do not split the game into new translation units. The Windows-only additions live in `gridlock.cpp`; a small `build-win.bat` and docs are added separately.
- `-DGAME_TEST` must continue to compile out the window entry point and `main()`/`wWinMain()`.

### 2. Windowing, event loop, input, and fullscreen (`Window`)

- Implement the `Window` operations currently backed by Cocoa with Win32:
  - `open()`: register a window class, create a WS_OVERLAPPEDWINDOW window (client area 1280×720, capped to the work area, minimum 640×360), centered; title `Gridlock '02`; set `SetProcessDPIAware()` so client pixels are physical pixels.
  - `wWinMain` (inside `#ifndef GAME_TEST`): initialize GDI+, run `window.run()`, shut down GDI+.
  - `now()`: `QueryPerformanceCounter`/`QueryPerformanceFrequency`.
  - `active()`: foreground/active window check; `seen()`: visible and not minimized; `full()`: a Windows fullscreen-state flag.
  - Event loop: Win32 message pump (`PeekMessage`/`TranslateMessage`/`DispatchMessage`) replacing `pump()`/`CFRunLoop`. Frame rendering keeps the existing `Pacer`; `show()` presents with `SwapBuffers` and paces with the existing wait/sleep logic. `WM_SIZE`/`WM_PAINT` update `pw`/`ph`/`fresh` and trigger a redraw when ready (guarded against re-entrancy with the existing `busy` flag). Loading-screen pumping continues through `loading()`.
  - Focus loss (`WM_ACTIVATE`/`WM_KILLFOCUS`): release mouse capture and call the existing `away()` behavior (pause gameplay, clear held inputs). Minimize/occlusion feeds the existing `R.dozing`/hidden-window logic.
  - Quit: `WM_CLOSE`/Alt+F4 follows the existing intent: if in active gameplay/replay, first end replay/pause and open the existing quit-confirmation menu instead of closing; once paused/confirmed, close and run `leave()` cleanup (save, stop audio, release capture, destroy window).
- Mouse/key input:
  - Replace macOS virtual key codes with a Windows source table. Map physical QWERTY positions via keyboard scan codes (including extended arrows/keypad Enter) plus Shift/Ctrl/mouse buttons to the existing `K_*` actions. `Held` and `mapKey` semantics (multiple sources per action, `hit` edge, release cleanup) stay intact.
  - Default source layout mirrors macOS: WASD/arrows, Space, Shift, J/K/L/U/I/O/N/M, Z/C/R/B/P/Esc/Tab/Enter/F/G/H/E/Q/X/V/T/1–5, Ctrl/left mouse for fire, right mouse for aim.
  - Mouse motion while captured: clip cursor to the client area, hide the cursor, compute deltas from client-center recentering, and feed the existing `in.mx`/`in.my`. In menus/title, release capture, show the cursor, pass normalized top-left coordinates to `front.point`, convert wheel delta into `front.wheel` units, and send press/click as the current Cocoa path does.
  - `labels()`: fill `ink.label[]` from the active keyboard layout where possible (scan code → VK → character), falling back to US letters.
  - Fullscreen: F11 and Alt+Enter toggle a borderless fullscreen state using the monitor rect; save/restore the windowed style and placement. `K_FULL` remains consumed by the menu as before.
  - Replace the Dock icon code with no Windows equivalent initially; a window icon is optional. Skip macOS menu bar APIs on Windows.

### 3. OpenGL 4.1 context and loader

- Create a legacy WGL context on the window DC first to obtain `wglCreateContextAttribsARB`/`wglSwapIntervalEXT`, then create and make current an OpenGL 4.1 core context (fall back to the highest obtainable profile only if needed; the game shaders require 4.1). Enable vsync via `wglSwapIntervalEXT(1)`.
- Replace `<OpenGL/gl3.h>` on Windows with `<GL/gl.h>` + `<GL/glext.h>`/`<GL/wglext.h>`.
- Embed a generated loader for exactly the 84 GL functions the game calls. Use a macro list declaring typed function pointers, resolving each through `wglGetProcAddress`, then `GetProcAddress(opengl32.dll, ...)` for GL 1.1 entry points. Map `gl*` calls to those pointers after the system headers.
- If OpenGL 4.1 cannot be created, show a visible Windows error (message box/stderr as appropriate) and exit, mirroring the current startup error.
- Do not change shader source or requested GLSL version.

### 4. 2D and text drawing compatibility layer (GDI+)

- Implement a compact `_WIN32` compatibility layer that provides the CoreGraphics/CoreText names used by sections 3, 4/5 textures, and 19 (`Paint`, `Atlas`, `UI`, `Ink`), backed by GDI+ (`Gdiplus::Graphics`, `Bitmap`, `GraphicsPath`, `FontFamily`):
  - Contexts: RGBA 2048×2048 atlas pages, 8-bit grayscale coverage buffers for HUD/Ink glyph baking, and RGBA icon-like contexts if needed.
  - Used CG subset: save/restore state, translate/scale/rotate CTM, clip/clip-to-rect, fill/stroke rect/ellipse/line/quadratic curve/paths, clear rect, `kCGBlendModeClear`, RGB/gray fill/stroke colors, line width/cap/join, text drawing mode (fill and fill+stroke).
  - Use a y-up base transform equivalent to CG's bottom-left origin so existing drawing coordinates keep working; convert colors/premultiplied alpha and readback buffers explicitly (BGRA↔RGBA, grayscale extraction) instead of assuming memory layout matches CG.
  - Text API used by `Paint`, `UI`, and `Ink`: create font, measure line/glyph bounds/advance/cap height, enumerate ASCII glyphs, draw text at a baseline/position, and draw glyphs into the grayscale bitmaps. Outline text is rendered as a filled GDI+ path plus stroked outline.
  - GDI+ objects are not shared unsafely across worker threads: `Ink::bake` runs jobs in parallel, so per-job/per-context GDI+ resources are created inside workers while `CTFontRef`-like handles hold only immutable identity/size data. `GdiplusStartup` runs once on the main thread before any drawing or worker starts.
- Atlas page allocation: replace `mmap`/`munmap` on Windows with a portable allocation helper; upload path and alpha unpremultiplication remain the same after buffer conversion.

### 5. Font mapping on Windows

- Introduce platform font aliases resolved at startup against installed Windows fonts, with fallbacks if a family is absent. Planned primary mappings:
  - `HelveticaNeue-CondensedBlack` / `HelveticaNeue-CondensedBold` → Arial Black / Arial Narrow Bold (fallback Arial Bold)
  - `Helvetica-Bold` → Arial Bold
  - `MarkerFelt-Wide` → Segoe Print Bold (fallback Comic Sans MS Bold)
  - `Impact` → Impact
  - `Futura-CondensedExtraBold` → Bahnschrift Condensed Bold or Arial Narrow Bold (fallback Impact)
  - `Copperplate-Bold` → Copperplate Gothic Bold (fallback Georgia Bold / Times New Roman Bold)
  - `BrushScriptMT` → Brush Script MT (fallback Segoe Script)
  - `Rockwell-Bold` → Rockwell Bold (fallback Georgia Bold)
  - `Chalkduster` → Ink Free / Segoe Print
  - `Menlo-Bold` → Consolas Bold (fallback Lucida Console Bold)
  - `DINCondensed-Bold` → Bahnschrift Condensed Bold / Arial Narrow Bold (fallback Impact)
- Keep the existing font-name constants and selection points unchanged; do the translation inside the Windows text shim.
- All HUD glyphs are ASCII 32–126; no new font assets are added.

### 6. Audio output

- Keep `Mixer` synthesis and `Ears` untouched. Replace only the CoreAudio output unit in `Audio`:
  - On Windows use WinMM `waveOut` with the default output device, 44.1 kHz, 16-bit stereo PCM, and a small ring of buffers (e.g. 4 × 1024 frames).
  - A feeder thread (or event-driven buffer refill) calls the existing `Mixer::render(float* L, float* R, int n)`, clamps/converts float stereo to interleaved int16, and submits completed buffers with `waveOutWrite`. Clean shutdown stops the device, unprepares/closes headers, joins the feeder, then stops the radio job as today.
  - Replace the `AudioUnit unit` started/null flag with a portable `std::atomic<bool>` (or equivalent) so the existing "wait until the device is live while offline preparation finishes" logic still works.
  - If no audio device can be opened, the game must continue silently (same behavior as a failed CoreAudio start) without crashing.

### 7. Filesystem, save path, time, and misc portability

- Keep save format/version and `SaveData::each()` unchanged.
- Windows save directory: `%APPDATA%\GRIDLOCK 02` (known roaming AppData folder preferred; env fallback), with `save.txt` / `save.bad.txt`. README/AGENTS document the new path.
- Put file operations behind small platform helpers so both backends share save logic:
  - Windows: UTF-8→UTF-16 path conversion and wide Win32 calls; create directories recursively; read file via wide `CreateFileW`/`ReadFile` or `_wfopen`; atomic save via temp file in the same directory, `FlushFileBuffers`, then `MoveFileExW(MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`; invalid-save move via the replace flag; delete temp on failure.
  - macOS: keep the existing POSIX implementation.
- Replace `now()` with QPC on Windows; replace `usleep(...)` with a portable sleep helper (or `Sleep` wrapper) including in the event loop/loading path.
- `Saves::folder()`: macOS keeps `~/Library/Application Support/GRIDLOCK 02`; Windows returns the roaming AppData folder above.
- `getpid()`/`unlink`/`rename`/`stat`/`open`/etc. in `Saves` are replaced by the helpers above on both paths as appropriate; `__builtin_popcountll` can stay for MinGW or become a portable bit count.

### 8. Build and documentation

- Add `build-win.bat` using the local TDM-GCC-style compiler, compiling `gridlock.cpp` with `-std=c++17 -O2 -mwindows` (and static GCC/pthread runtime flags if needed for a standalone `.exe`) and linking system libraries for Win32/GDI+/OpenGL/WinMM: `-lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm` (exact minimal set verified at link time).
- Build output: `gridlock.exe` in the repo root. The batch file should fail loudly on compile/link errors and support being run from any current directory (use `%~dp0`).
- Update `README.md`: add Windows 11 build/run instructions, save path, and any platform notes; keep macOS instructions.
- Update `AGENTS.md`: dual-platform architecture, Windows build command, new section/platform gotchas, GDI+/WinMM/WGL constraints, and save-path distinction.

## Verification plan

1. Build from a clean state on this Windows 11 machine using `build-win.bat` (or the exact documented g++ command). Confirm `gridlock.exe` is produced.
2. Launch `gridlock.exe` and verify the window opens and the loading/warm-up path completes without crashing; capture screenshots if the desktop session permits.
3. Exercise the playable loop manually (or with available automation): title screen navigation, starting the game, WASD/arrow movement, skateboard/vehicle actions, J/K/L/U/I/O/N/M tricks, mouse look while captured, firing/aim buttons, Esc/P pause, Tab help, Z replay, M map, fullscreen toggle, window resize, focus loss pause/resume, and exit with save confirmation.
4. Verify audio starts and the game remains stable if audio initialization fails or no output device is present.
5. Verify progress is written to `%APPDATA%\GRIDLOCK 02\save.txt`, survives restart, and malformed saves produce `save.bad.txt` while the game still starts.
6. Re-check guard conditions: non-Apple/non-Windows still errors; `__APPLE__` code paths remain intact by inspection (no macOS toolchain available here); `-DGAME_TEST` still excludes the window entry point.
7. Update docs and re-read `AGENTS.md` against the final source/build steps.

## Risks and limitations

- **Typography:** Windows font substitutes change lettering widths/weights; text layout is fitted to width as before, but screenshots will not match macOS exactly.
- **GDI+ performance/memory:** Startup texture/atlas baking uses CPU GDI+ rendering and additional bitmap copies; this is startup-only and acceptable, but may add a few seconds or memory versus CoreGraphics.
- **Input feel:** Mouse delta scaling and acceleration on Windows differ from macOS; sensitivity may need a small tuning factor after a manual play test.
- **Frame pacing:** Win32/DWM presentation and `SwapBuffers` behavior differ from Cocoa; existing `Pacer` remains the source of truth, with a simple fallback if vsync is unavailable.
- **Non-ASCII save paths:** handled by using wide Win32 file APIs behind UTF-8 helpers; must be verified carefully.
- **macOS regression risk:** changes to shared sections (Saves, Atlas, audio start/stop, Game/window split) are kept minimal and `#ifdef`-scoped, but cannot be compile-verified on this Windows-only machine.

## What is left to the builder

- Exact Win32 message handling and timer/pacing mechanics, including resize/move-modal behavior and clean shutdown ordering.
- Exact GDI+ shim implementation details (state stack, path building, text layout/outline, readback conversions) and per-thread resource handling.
- Exact WGL context creation sequence and the generated 84-function GL loader list.
- Exact waveOut buffer/refill implementation and float→int16 conversion/clamping.
- Exact font fallback resolution algorithm and any sensitivity tuning for mouse look.
- Exact compiler/linker flags and any MinGW runtime DLL bundling/static-link needed for `gridlock.exe`.
