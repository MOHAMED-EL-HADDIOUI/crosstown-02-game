# GRIDLOCK '02 — Windows 11 Native Backend Design Review

- **Date:** 2026-12-23
- **Design reviewed:** `docs/superpowers/specs/2026-12-23-windows-11-native-backend-design.md`
- **Source audited:** `gridlock.cpp` (3,406,385 bytes, 74,537 lines), `README.md`, `AGENTS.md`
- **Review type:** Source-level audit with local toolchain probes plus an independent source-review subagent
- **Verdict:** **APPROVE WITH CONDITIONS**

> This review does not modify the design specification. Proposed corrections are recorded here separately.

---

## 1. Executive Summary

The proposed native Win32 backend is the right architecture and is feasible for this repository. The macOS dependencies are concentrated in a small number of platform boundaries: the final window/input layer (section 24), CoreGraphics/CoreText drawing for signs/HUD/Ink (sections 3, 4/5, 19), CoreAudio output (section 8), and the save-file/time/memory helpers. The gameplay, simulation, renderer, and GLSL can remain unchanged.

No architectural blocker was found. However, the design is missing or imprecise on several concrete requirements that would cause link failures, invisible errors, blank/corrupted textures, bad HUD layout, pacing problems, or broken `GAME_TEST` runs if left to implementation time.

Local probes on this Windows 11 machine confirmed:

| Probe | Result |
|---|---|
| OS / compiler | Windows 11 Pro N 10.0.26300, TDM-GCC 10.3.0, x86_64-w64-mingw32, posix threads |
| Entry point / subsystem | `wWinMain` + `-mwindows` fails to link without `-municode`; adding `-municode` and `-static` links a GUI-subsystem executable |
| Runtime dependencies | `objdump -p` on the static probe showed only system DLL imports (`gdiplus.dll`, `KERNEL32.dll`, `msvcrt.dll`, `OPENGL32.dll`) — no libgcc/libstdc++/winpthread DLLs |
| Alternative entry points | `main()` or `WinMain()` with `-mwindows` links without `-municode` |
| WGL | Legacy-context bootstrap created a 4.1 core context on Intel Iris Xe: `GL_VERSION=4.1.0 - Build 31.0.101.5333`, `GLSL=4.10` |
| GL surface | 84 distinct `gl*` game entry points; GL 1.1 exports plus runtime-loaded GL 2–4.1 entry points |
| GDI+ headers | With `WIN32_LEAN_AND_MEAN`, including `<gdiplus.h>` directly fails with `'PROPID' does not name a type`; `<objidl.h>` before `<gdiplus.h>` fixes it |
| `_WIN32_WINNT` | TDM-GCC defaults to `0x502`; `SetProcessDPIAware`, `SHGetKnownFolderPath`, `SetProcessDpiAwarenessContext` are undeclared until `_WIN32_WINNT`/`WINVER` are set to `0x0A00` |
| GDI+ memory | `PixelFormat32bppARGB` scan0 is **BGRA premultiplied**; `CompositingModeSourceCopy` with transparent black clears pixels to zero |
| GDI+ lifetime | A probe crashed when GDI+ objects were destroyed after `GdiplusShutdown`; shutdown must follow all GDI+ object destruction |
| Audio devices | 3 `waveOut` devices available |
| Display | 1536×864 desktop; refresh-rate probing is still required for the game's `Pacer` |
| Fonts installed | Arial, Arial Black, Arial Narrow, Bahnschrift, Brush Script MT, Comic Sans MS, Consolas, Georgia, Impact, Ink Free, Rockwell, Segoe Print, Segoe Script. **Copperplate Gothic is absent** on this machine |
| Repository path | Actual repo is `D:\my workspaces\game`; prompt's `D:\my workspaces\gridlock-02` does not exist | 

---

## 2. Verified Assumptions

1. **macOS code stays isolated.** Cocoa/Objective-C runtime usage, `CFRunLoop`, `NSApplication`, `NSOpenGL`, and the Apple menu bar live inside section 24 under `#ifndef GAME_TEST` (lines 74089–74537). CoreGraphics/CoreText calls outside that block are `Paint`/`Atlas`/`UI` (lines 3504–3750) and `Ink::bake` (lines 69150–69262). CoreAudio calls live in `Mixer`/`Audio` (lines 42327, 43355–43402).
2. **Platform guard change is correct.** The current `#ifndef __APPLE__` error at lines 37–39 must become an allow-list for `__APPLE__` or `_WIN32`; the Apple headers at lines 42–57 must be inside the Apple branch.
3. **The renderer is Windows-compatible in principle.** Shaders use `#version 410 core` (line 1393), the game uses 84 distinct `gl*` entry points, and the requested 4.1 core context was created successfully on the local GPU.
4. **`GAME_TEST` guard is a useful boundary.** `-DGAME_TEST` currently removes the entire Cocoa window layer and `main()` (lines 74089–74537). `Game::init()` / `Game::advance()` are defined outside that guard (lines 73552 onward) and can be driven by a harness.
5. **Audio mixer is portable.** `Mixer::render(float *L, float *R, int n)` (line 42416) synthesizes stereo float audio and only needs a Windows output device. `Audio::prepare()` already generates sounds on worker threads (line 43270).
6. **Save format is portable.** `SaveData::each()` (line 72273) is the single field list; text parsing/writing is standard C++ strings. Only file-system calls and `Saves::folder()` need Windows branches.
7. **Game logic does not depend on Apple APIs.** POSIX/macOS calls outside the platform layers are limited to `mmap`/`munmap` for atlas pages (lines 3600, 3647), `usleep` in the window loop/show path (lines 74418, 74487, 74493), save file calls, and the `__attribute__((section(...)))` plist blob (line 74117). `__builtin_popcount`/`popcountll` is supported by MinGW GCC.
8. **Font fallback is necessary and viable.** The listed Windows fonts cover all aliases except Copperplate Gothic; fallback to Georgia/Times New Roman Bold is required and acceptable (visual difference is expected).

---

## 3. Confirmed Technical Gaps

### Critical / implementation-blocking if unresolved

**G1. `wWinMain` needs `-municode` (build line is incomplete).**
- Design §8 says `wWinMain` under `-mwindows` with static flags "if needed", but omits `-municode`.
- Probe: `g++ -mwindows probe.cpp` with `wWinMain` fails at link with `undefined reference to WinMain`; adding `-municode` succeeds and produces a Windows GUI subsystem binary.
- Acceptable resolutions: keep `wWinMain` and add `-municode`; or use `WinMain`/`main`, which also link under `-mwindows` (verified).
- Static runtime flags `-static -static-libgcc -static-libstdc++` (or at minimum `-static`) are required for a no-extra-DLL result because this toolchain uses posix threads.

**G2. GDI+ readback contract is not explicit, and `Atlas::finish` reads pixels before context release.**
- `Atlas::turn()` creates an RGBA page context around `page.back()` (line 3602). `Atlas::finish()` reads and uploads `px` **before** calling `CGContextRelease(ctx[k])` (lines 3637–3647).
- If the Windows shim renders into an internal 32bpp GDI+ bitmap and flushes on `CGContextRelease` (which works for `UI::init`, `UI::words`, and `Ink::bake` where release happens before the buffer is read — lines 3678–3747 and 69231–69234), every atlas sign/poster will upload zeros or stale bytes.
- The shim needs an explicit flush/readback contract at all four sites, or RGBA atlas pages should be backed directly by GDI+ BGRA buffers and swizzled before the existing unpremultiply loop.
- `Atlas::finish()` unpremultiplies assuming RGBA order (line 3634 comment / 3637–3641); GDI+ `PixelFormat32bppARGB` memory is BGRA premultiplied. The swizzle must happen before/inside that loop or colors will swap red/blue.

**G3. GDI+ uses 8-bit grayscale buffers that cannot be used as GDI+ drawing surfaces.**
- `UI::init()` (line 3680), `UI::words()` (line 3733), and every `Ink::bake` job (line 69231) create `kCGImageAlphaNone` 8-bit gray contexts.
- GDI+ has no drawing surface in that format. The shim must render to a 32bpp backing buffer and extract grayscale **luminance/coverage**, not alpha, because `bridges()` draws black onto a transparent/white context and calls `CGContextSetGrayFillColor(g, 0, 1)`.
- Probe confirmed GDI+ fills are premultiplied BGRA; extracting R/G/B luminance after rendering matches CG's white-on-black coverage (alpha extraction would break black bridge/text operations).

**G4. Destructive clear must not be alpha-composited.**
- `CGContextClearRect` (lines 5035, 5058) and `kCGBlendModeClear` (lines 5700–5714) must erase to transparent black, bypassing SourceOver compositing.
- Probe confirmed GDI+ `CompositingModeSourceCopy` + transparent brush zeroes pixels. The mode must be part of the saved graphics state and restored on `CGContextRestoreGState`.

**G5. `GAME_TEST` on Windows lacks GDI+ and loader initialization.**
- Design §2 places `GdiplusStartup` in `wWinMain`, which is compiled out under `-DGAME_TEST`; however `Game::init()` immediately calls `ink.init()` → `Ink::bake()` (GDI+ on worker threads) and GL-using initialization.
- An external harness calling `Game::init()` would run with uninitialized GDI+ (and potentially uninitialized function pointers) unless platform initialization is available outside the window guard.
- Required: idempotent platform init (e.g., `std::call_once`) compiled in both modes and invoked at the top of `Game::init()`; shutdown must occur after all GDI+ objects are destroyed.

**G6. WGL/GL loader error handling is underspecified and GUI-subsystem errors are invisible.**
- `wglGetProcAddress` can return `NULL` or sentinel values `1, 2, 3, -1`; the loader must validate before falling back to `GetProcAddress(opengl32, ...)`.
- The design says "fall back to the highest obtainable profile"; WGL has no such implicit fallback. Request explicit 4.1 core attributes and fail if context creation fails (shaders require `#version 410 core`).
- `compileStage()`/`makeProg()` print failures to `stderr` and call `exit(1)` (lines 1400–1402, 1417–1419); the Cocoa error path also uses `fprintf(stderr)` (line 74228). Under `-mwindows` there is no console, so these failures are silent. Add a `MessageBoxA` (and/or log file) for startup/shader/loader failures.
- The 84-function list contains game calls only; diagnostic helpers such as `glGetString` are not among them. If startup diagnostics query GL version, load those separately rather than silently assuming they exist.

### High priority

**G7. MinGW header/API configuration is missing from the design.**
- `<objidl.h>` must precede `<gdiplus.h>` when `WIN32_LEAN_AND_MEAN` is defined (probe error: missing `PROPID`).
- `_WIN32_WINNT`/`WINVER` must be `0x0A00` (or APIs resolved dynamically) because TDM-GCC defaults to `0x502`, hiding `SetProcessDPIAware`, `SHGetKnownFolderPath`, and `SetProcessDpiAwarenessContext`.
- `NOMINMAX` and `#undef near`, `#undef far`, `#undef small` are required: `near`/`far` are empty macros in Win32 headers and appear as real C++ identifiers (e.g., lines 3149, 4729, 42331); `small` is a real identifier (lines 2889, 2984, 12433) and some MinGW headers may define it.
- Do not use `using namespace Gdiplus`; the game already has global `enum Font` (line 3663), `struct Pen` (line 31417), and `struct Rect` (line 24515). Qualify GDI+ names.
- Link `-lshell32` if `SHGetKnownFolderPath` is used (missing from design §8); `-lole32 -luuid` cover `CoTaskMemFree` and `FOLDERID_RoamingAppData`. Alternatively use `GetEnvironmentVariableW(L"APPDATA")` and avoid shell32.

**G8. CoreFoundation/CoreText shim surface is larger than the design states.**
- `Paint::text()` (lines 3552–3589), `UI::init()` (lines 3685–3718), and `Ink::bake()` (lines 69153–69258) also call CoreFoundation APIs (`CFStringCreateWithCString`, `CFDictionaryCreate`, `CFAttributedStringCreate`, `CFRelease`, `kCFStringEncodingUTF8`, `kCFBooleanTrue`, `kCFTypeDictionary*`) and `CTLineCreateWithAttributedString`, `CTLineGetTypographicBounds`, `CTLineDraw`, `CTFontCreateWithName`, `CTFontGetCapHeight`, `CTFontGetGlyphsForCharacters`, `CTFontGetBoundingRectsForGlyphs`, `CTFontGetAdvancesForGlyphs`, `CTFontDrawGlyphs`.
- The Windows layer must either provide small CF/CT wrappers or refactor these three text sites behind a platform-neutral text API. The design only mentions the CG/CT subset generally.
- Text must be rendered as glyph outlines transformed by the current CTM, not via layout-managed `DrawString`, because `Paint::text()` rotates/translates and applies fill+stroke outlines (`kCGTextFillStroke`, line 3572), and `Ink::bake()` scales 2× and measures glyph boxes. Rotated/outlined text is used across the atlas (e.g., lines 5682, 5875–5906, 14675–15087).
- Cap height (`cap[]` at lines 3689 and 69161) controls vertical centering in `UI::text()` / `Ink::text()`; GDI+ `FontFamily::GetCellAscent()/GetEmHeight()` is not cap height. Measure from rendered path bounds (e.g., glyph `'H'`) or calibrate per font.
- Use grayscale antialiasing (e.g., `TextRenderingHintAntiAlias`), not ClearType, on alpha/gray surfaces.
- The icon-only CG APIs (`CGPathCreateWithRoundedRect`, `CGContextSetShadow`, `CGBitmapContextCreateImage`, `CGImage*`) are confined to `Window::icon()` (lines 74268–74298), which is called only from Cocoa `open()` (line 74241). Guard that function out on Windows and do not implement those APIs in the shim.

**G9. Frame pacing and refresh-rate integration are missing.**
- macOS `place()` queries the screen refresh rate, calls `pace.screen(hz)`, and sets `R.budget` (lines 74391–74411). The design does not define the Windows equivalent. Windows must query the monitor refresh (e.g., `EnumDisplaySettingsW(..., ENUM_CURRENT_SETTINGS)` or `GetDeviceCaps(VREFRESH)`) and refresh it on `WM_DISPLAYCHANGE`, or 120/144 Hz displays are paced as 60 Hz.
- `Pacer::wait()` and `show()` rely on sub-frame sleeping (`usleep`, lines 74418); default `Sleep(1)` can overshoot due to the 15.6 ms timer tick. Use `timeBeginPeriod(1)`/`timeEndPeriod(1)` (winmm is already linked) or a high-resolution waitable timer/short spin, then verify `Pacer` behavior with `SwapBuffers` and `wglSwapIntervalEXT`.
- `place()` must guard minimized/zero-size client areas (`pw/ph` must stay ≥ 1) and handle `WM_SIZE`/`WM_PAINT`/`WM_ERASEBKGND` without re-entering `picture()` recursively (existing `busy` flag can guard).

**G10. Resize/move modal loop and window lifecycle details are missing.**
- A pure `PeekMessage` loop stops while Windows' modal sizing/moving loop runs inside `DefWindowProc`; the picture would freeze while dragging borders. macOS solves this with a CFRunLoop timer in `NSEventTrackingRunLoopMode` (lines 74462–74465). Windows needs `WM_ENTERSIZEMOVE`/`WM_EXITSIZEMOVE` + `SetTimer` redraw, or synchronous `WM_PAINT` rendering while resizing.
- `WM_CLOSE` must mirror `sure()` (lines 74163–74173): in `PLAY`/`REPLAY`, end replay if needed, call `away()` (pause + open pause menu), set `front.sel` to the last entry and `front.asked = true`, and do not close; in `TITLE`/`PAUSE`, closing can proceed. Do not call `DestroyWindow` before `leave()` cleanup (save, audio stop, GL teardown at lines 74178–74187).
- Close during loading must be honored (`loading()` checks `quit`, lines 74437–74450).
- Fullscreen transitions should set `turning = true` so transient focus/activate messages do not trigger `away()` (lines 74154–74156).
- Match the existing initial sizing formula (`min(1440, 0.92 * screenWidth)`, 16:9, 90% height; lines 74210–74215) and minimum client size 640×360 rather than hard-coding 1280×720.
- `seen()` on Windows can only approximate occlusion; `active()` (foreground check) already covers background audio/render pause via `away()`. Document the approximation.

**G11. Input edge cases are only partially covered.**
- Physical scan-code mapping is the right choice (this machine likely uses a French/AZERTY layout; verify `labels()`). Need exact table including extended arrows/keypad Enter; collisions through low 7 bits are acceptable if actions match (e.g., numpad arrows).
- Recentering with `SetCursorPos` generates a synthetic `WM_MOUSEMOVE`; suppress it or deltas will spike. Re-apply `ClipCursor` after focus gain, resize, and fullscreen; balance `ShowCursor`; keep `full()` in sync for the 6px edge test (line 74384).
- Alt+Enter arrives as `WM_SYSKEYDOWN` (not `WM_KEYDOWN`); ignore repeat (bit 30) and swallow `WM_SYSCHAR` to avoid the beep. AltGr sends Ctrl+Alt on many layouts and can trigger `SRC_CTRL → K_FIRE`; document/mitigate.
- `labels()` should use `MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, layout)` + `MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout)` with `GetKeyboardLayout(0)` (or `ToUnicodeEx` with non-mutating flag); avoid changing dead-key state. Fallback A–Z.
- Wheel deltas: Windows reports `WHEEL_DELTA` units of 120; scale to the canvas units expected by `Front::wheel` (lines 72707, 72879) and verify sign/direction.

**G12. Font fallback details.**
- `Copperplate Gothic Bold` is not installed on this machine; fallback to Georgia Bold/Times New Roman Bold is needed.
- `Bahnschrift` is a variable font; GDI+ may not reliably select its condensed bold instance. Prefer Arial Narrow Bold/Impact as primary or test `Bahnschrift` explicitly.
- Rockwell is present here (`ROCK*.TTF`) but may be an Office-provided font on other systems; resolve every alias through `InstalledFontCollection`/`FontFamily::IsAvailable` and use the full chain.
- `F_CHALK` (Chalkduster) is used in about a dozen atlas signs (lines 5967–6141, 10307–10309) in addition to Ink faces; it must map to Ink Free or Segoe Print.

### Medium / low priority

**G13. Audio design needs exact Windows lifecycle details.**
- Keep the existing `AudioUnit unit` member and CoreAudio methods under `__APPLE__` rather than changing the shared type; add Windows-specific device state and feeder thread under `_WIN32`. `Audio::render()` (lines 43355–43358) waits on `unit` for CoreAudio callback timing; the Windows feeder should call `Mixer::render` directly.
- Use `waveOutOpen(WAVE_MAPPER, 44.1 kHz/16-bit/2ch, CALLBACK_EVENT)`, preallocated `WAVEHDR` ring, wait event, check `WHDR_DONE`, refill. Design's 4×1024 frames is ~93 ms total latency; 4×512 (~46 ms) is preferable for crashes/gunshots.
- Shutdown is called from both `leave()` (line 74185) and `~Audio()` (line 43401); it must be idempotent: stop flag → `waveOutReset` → join feeder → unprepare all headers until not `WAVERR_STILLPLAYING` → `waveOutClose` → close event → existing `job = SX_N + 3; join(); radio.stop()`.
- Convert float to int16 with clamp `[-1,1]`, round, and NaN→0. On `waveOutOpen` failure, start no feeder and leave device inactive so the game runs silently. If `waveOutWrite` fails mid-run (device removal), exit the feeder cleanly and clear the live flag rather than spinning.

**G14. Save/file handling edge cases.**
- Preserve `Saves::open()` invariants (lines 72503–72529): regular-file check, `< 1<<18` size cap, and moving invalid files to `save.bad.txt`. On Windows use `MoveFileExW(..., MOVEFILE_REPLACE_EXISTING)` for both `save.txt` replacement and `save.bad.txt` move, because C `rename()` fails when the destination exists. Read/write/stat using wide paths.
- `Saves::write()` (lines 72481–72500) only splits directories on `'/'`; the Windows helper must normalize separators and create directories recursively. Use `GetCurrentProcessId()` (plus thread/uniqueness component) for temp names instead of `getpid`; `FlushFileBuffers` before close; delete temp on failure. Existing design mentions atomic replace but not all invariants.
- `%APPDATA%` can contain non-ASCII characters (accented user names). Use UTF-8↔UTF-16 helpers around wide APIs, or keep the Windows save dir as `std::wstring`; test with a non-ASCII profile path.
- `Front::note()` says "The save file cannot be written on this Mac." (line 72844); make it platform-neutral (e.g., "on this PC").

**G15. `mmap` replacements and misc.**
- Replace `mmap`/`munmap` at lines 3600/3647 with an aligned allocation helper (`VirtualAlloc` or aligned new/vector); atlas page lifetime should still release memory after upload.
- `Front::note()`/README/AGENTS docs need Windows path/build updates during implementation.
- Actual repository path is `D:\my workspaces\game`, not `D:\my workspaces\gridlock-02`; docs should refer to repo-relative paths/root, not a hard-coded `gridlock-02` directory.

---

## 4. Critical Blockers

**No architectural blocker.** The chosen native Win32 approach is approved in direction.

The following are **critical pre-implementation conditions** (unresolved, they would block implementation or make the result broken):

1. **Entry-point/build flags:** add `-municode` for `wWinMain` (verified required), or switch to `WinMain`/`main`; add `-static -static-libgcc -static-libstdc++`.
2. **GDI+ buffer contract:** define explicit readback/swizzle points for `Atlas::finish`, `UI::init`, `UI::words`, and `Ink::bake`; BGRA-premultiplied to RGBA; grayscale luminance extraction; SourceCopy clears; state-stack semantics.
3. **Windows text/metrics:** CF/CT shim or three-site refactor, path-based outlined text under CTM, cap-height measurement from rendered bounds, no ClearType on alpha/gray buffers.
4. **Platform init under `GAME_TEST`:** GDI+ startup and GL loader init must be callable without `wWinMain`, and GDI+ shutdown must follow object destruction.
5. **MinGW header/API setup:** `<objidl.h>` before `<gdiplus.h>`, `_WIN32_WINNT`/`WINVER=0x0A00`, `NOMINMAX`, `#undef near/far/small`, qualified `Gdiplus::`, required `-lshell32` (if known-folder path is used).
6. **GL failure handling:** sentinel-checked `wglGetProcAddress`, null-check all 84 pointers, explicit 4.1 core request, visible `MessageBox` on context/shader failures.

---

## 5. Recommended Corrections to the Design

1. **Build/header preamble (design §1/§8):** before Windows headers define `_WIN32_WINNT 0x0A00`, `WINVER 0x0A00`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN`; include `<windows.h>`, `<objidl.h>`, `<gdiplus.h>`, `<shlobj.h>` (if needed), `<GL/gl.h>`, `<GL/glext.h>`, `<GL/wglext.h>`, `<mmsystem.h>`; do not define `GL_GLEXT_PROTOTYPES`; `#undef near/far/small`; never `using namespace Gdiplus`; map `gl*` names to loader pointers only after all GL headers.
2. **Build script:** `g++ -std=c++17 -O2 -mwindows -municode -static -static-libgcc -static-libstdc++ gridlock.cpp -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32` (trim unused libs after link; verify imports with `objdump -p`). Accept `WinMain`/`main` alternative if `-municode` is dropped.
3. **Platform init module:** idempotent `platformInit()` compiled regardless of `GAME_TEST`; starts GDI+ once and exposes loader readiness; called at top of `Game::init()`; shutdown managed so no GDI+ object outlives `GdiplusShutdown` (probe demonstrated crash otherwise).
4. **GDI+ shim requirements:** full graphics-state stack (CTM, clip, fill/stroke color, line width/cap/join, blend mode, text mode/position), y-up base transform, path support incl. quadratic→cubic conversion, round caps/joins, gray/RGB colors, SourceCopy clear/restore, outline text via `GraphicsPath` + CTM, cap height from measured 'H' path, grayscale AA, per-worker GDI+ resources in `Ink::bake`. Exclude icon-only APIs (`Window::icon()` not built on Windows).
5. **Atlas strategy:** either pre-allocate pages as GDI+ 32bpp BGRA, unpremultiply/swizzle in place before upload, or add a `readRGBA(ctx, buffer)` flush called at the top of each `Atlas::finish` page loop (and before `UI`/`Ink` uploads). Whichever is chosen, keep GDI+ buffers aligned and release contexts before shutdown.
6. **GL:** remove "highest obtainable profile" fallback; use the probe-verified WGL sequence (set pixel format once → legacy context → load `wglCreateContextAttribsARB`/`wglSwapIntervalEXT` → create 4.1 core → make current → delete legacy context). Validate sentinel returns and missing symbols; show a `MessageBoxA` naming failures; also route shader compile/link errors through a visible error path.
7. **Window/loop/pacing:** add `timeBeginPeriod(1)`/`timeEndPeriod(1)` around the loop; query monitor refresh and feed `pace.screen(hz)` + `R.budget`; handle `WM_DISPLAYCHANGE`, `WM_SIZE`/`WM_PAINT`/`WM_ERASEBKGND`, resize modal loop (`WM_ENTERSIZEMOVE` timer or synchronous paint), `WM_SYSKEYDOWN` Alt+Enter, `WM_SYSCHAR` suppression, fullscreen `turning` flag, `WM_CLOSE` == `sure()`, loading close handling, initial sizing formula and min 640×360.
8. **Input:** exact scan-code table with extended keys; label mapping via `MapVirtualKeyExW` (no dead-key mutation), fallback A–Z; recenter synthetic-move suppression, re-clip, `ShowCursor` balance, wheel scaling, menu coordinate/button semantics as specified (top-left normalized, press/click path).
9. **Audio:** preserve macOS code under `__APPLE__`; Windows event-driven `waveOut` feeder calls `Mixer::render` directly; 4×512 frames preferable; idempotent stop sequence; no-device silent fallback; NaN-safe clamp/round conversion; handle device loss.
10. **Saves:** Windows-only wide-path helpers preserving regular-file/size checks, replace semantics, recursive dir creation with normalized separators, process/thread-unique temp name, flush-before-close, temp deletion on failure; make pause-menu note platform-neutral; update save path docs (`%APPDATA%\GRIDLOCK 02`).
11. **Verification additions:** GL loader self-check; explicit `-DGAME_TEST` Windows compile/harness check; atlas/text visual inspection (color order, orientation, clipping, outline, cap centering, clear stripes); save edge cases (non-ASCII APPDATA, existing `save.bad.txt`, >256 KB save, read-only dir, save.txt as directory); no-device/double-stop/mid-run audio cases; live border-drag repaint; fullscreen while captured; minimize/restore/focus loss; AZERTY/QWERTZ labels and Alt+Enter/AltGr; `objdump -p` DLL check; 60 Hz and high-refresh pacing checks.

---

## 6. Implementation Risks

| Risk | Severity | Notes / mitigation |
|---|---|---|
| GDI+ typography/layout mismatch (cap height, glyph bounds, rotation, outline) | High | Most intricate part of the port; test every font alias and inspect HUD/Ink/map text visually; fallback chain for missing fonts. |
| GDI+ atlas memory/performance | Medium | 32bpp backing plus RGBA pages can peak at ~2× atlas memory during startup; prefer direct GDI+ BGRA page backing or flush/page-release; startup-only cost. |
| Frame pacing and vsync interaction | Medium–High | Verify `Pacer` with blocking `SwapBuffers`; use 1 ms timer resolution; feed monitor Hz and budget. |
| Windows modal resize/activation messages | Medium | Timer/paint during resize; `turning` guard for fullscreen; close/focus state parity. |
| Input feel and edge cases | Medium | Mouse recenter spikes, wheel units, AltGr Ctrl+Alt firing, dead keys in labels, AZERTY layout. |
| GDI+ process lifetime (global objects vs shutdown) | High if ignored | Probe crash confirms objects must be destroyed before `GdiplusShutdown`; explicit init/shutdown ordering. |
| Audio device loss / shutdown races | Medium | Event-driven ring, idempotent stop, feeder exits on write error; CoreAudio code untouched under `__APPLE__`. |
| Non-ASCII save paths / atomic replace | Medium | Wide Win32 APIs; `MoveFileExW` with replace; read-only/AV locks reported as save failure without crash. |
| macOS regression | Medium | Shared edits limited to platform guards/helpers; cannot compile macOS here, so guard review and line-by-line parity check required. |
| Single-TU compile time/memory at `-O2` | Low | 3.4 MB dense C++ file; use `-O0`/`-fsyntax-only` during iteration, final `-O2` build. |
| Hardware/driver coverage | Low | GL 4.1 core verified on Intel Iris Xe here; test AMD/NVIDIA if available; shader failures should be visible. |

---

## 7. Independent Reviewer Feedback

An independent reviewer subagent inspected `gridlock.cpp`, the design, `README.md`, and `AGENTS.md` and returned **APPROVE WITH CONDITIONS**. Its main findings matched the audit above and added these specifics, incorporated into this review:

- Confirm 84 GL entry points; reject `wglGetProcAddress` sentinels; do not claim a "highest profile" fallback; request 4.1 core and fail visibly; add a loader self-check.
- Render text as glyph outlines under the CTM (not `DrawString`); use grayscale AA (not ClearType); derive cap height from rendered path bounds; convert quadratic curves to cubic for `GraphicsPath::AddBezier`.
- Guard out `Window::icon()` on Windows and omit rounded-rect/shadow/CGImage APIs from the shim.
- Keep `AudioUnit unit` and CoreAudio code under `__APPLE__`; feeder should call `Mixer::render` directly; prefer 4×512 buffers; explicit idempotent stop ordering; NaN-safe conversion.
- `main()`/`WinMain()` are simpler entry-point options under `-mwindows`; `wWinMain` requires `-municode`.
- Use `timeBeginPeriod(1)` for pacing; feed `Pacer` from monitor refresh; handle modal resize with timer paint; mirror `sure()` exactly for `WM_CLOSE`; use existing initial-size formula.
- Save invariants: preserve regular-file and `<1<<18` checks, `MOVEFILE_REPLACE_EXISTING` for `save.bad.txt`, normalized separators, unique temp name, `Front::note()` "this Mac" fix.
- Expand verification with `-DGAME_TEST` compile/harness check, atlas color/orientation/clear checks, save edge cases, audio no-device/double-stop/mid-run loss, live resize/fullscreen/focus tests, AZERTY labels, and DLL-dependency inspection.

No reviewer finding contradicts the chosen architecture.

---

## 8. Final Recommendation

**APPROVE WITH CONDITIONS.**

The native Win32 backend design is technically sound and should proceed once the following conditions are adopted into the implementation plan:

1. Fix the entry point/build line (`-municode` for `wWinMain`, or `WinMain`/`main`) with static runtime flags, and verify a console-free GUI-subsystem executable whose imports are system DLLs only.
2. Add the MinGW header/API preamble: `_WIN32_WINNT`/`WINVER=0x0A00`, `NOMINMAX`, `<objidl.h>` before `<gdiplus.h>`, no `using namespace Gdiplus`, safe Win32 macro undefs, and `-lshell32` if using Known Folder APIs.
3. Specify and implement the GDI+ readback/swizzle/grayscale/clear/state-stack/text-outline/cap-height/per-thread contracts, including explicit flushing for `Atlas::finish`.
4. Make platform initialization (GDI+ and loader) available under `-DGAME_TEST` and define safe GDI+ shutdown ordering after all GDI+ objects are destroyed.
5. Harden the WGL loader (sentinels, all 84 pointers, explicit 4.1 core request) and route GL/shader failures to a visible Windows error path.
6. Add pacing/refresh-rate/resize-modal/fullscreen/focus/input edge-case handling and the exact scan-code/label/mouse-recenter behavior.
7. Implement the Windows audio feeder and saves with explicit lifecycle, no-device fallback, idempotent shutdown, wide-path and atomic-replace invariants, and platform-neutral note text.
8. Expand the verification plan with the scenarios listed in §5.11 before declaring the port complete.

With these conditions, the design is ready to be converted into the implementation plan.
