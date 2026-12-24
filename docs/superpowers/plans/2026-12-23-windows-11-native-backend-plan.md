# GRIDLOCK '02 Native Windows 11 Backend Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build and run GRIDLOCK '02 natively on Windows 11 from the existing single-file C++17 game while preserving the macOS backend and all gameplay.

**Architecture:** Add a `_WIN32` native platform backend inside `gridlock.cpp`: Win32 window/message loop and scan-code input, WGL OpenGL 4.1 core context plus an embedded 84-function loader, a GDI+ compatibility layer for the used CoreGraphics/CoreText subset (with Windows font fallbacks), WinMM `waveOut` audio output, and wide Win32 save/file helpers. Keep all `__APPLE__` code paths intact and share only small platform helpers. No new translation units, third-party libraries, or runtime assets.

**Tech Stack:** C++17, TDM-GCC/MinGW-w64 `g++` 10.3.0 (x86_64, posix threads), Win32, WGL/OpenGL 4.1 core, GDI+, WinMM, macOS Cocoa/CoreGraphics/CoreText/AudioToolbox (preserved).

**Spec:** `docs/superpowers/specs/2026-12-23-windows-11-native-backend-design.md`  
**Review conditions:** `docs/superpowers/reviews/2026-12-23-windows-11-design-review.md`

## Global Constraints

- Target: Windows 11 x64, local TDM-GCC 10.3.0 `g++`; build from any cwd via `build-win.bat` using `%~dp0`.
- Build flags: `-std=c++17 -O2 -mwindows -municode -static -static-libgcc -static-libstdc++`; required system libraries only (`-lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32`; trim only if link/unused analysis proves unused). Output: `gridlock.exe`, Windows GUI subsystem, no console, only Windows system DLL imports.
- Platform guards: `__APPLE__` preserves original Cocoa/CoreGraphics/CoreText/CoreAudio code; `_WIN32` contains the Windows backend; any other target still hits `#error`. Keep all game code in `gridlock.cpp`; no new translation units or headers.
- Do not change gameplay, physics, renderer, shaders/GLSL, missions, save format, or existing controls. Do not add third-party dependencies, downloaded fonts, or runtime assets.
- Windows save location: `%APPDATA%\GRIDLOCK 02\save.txt` via Known Folder (`FOLDERID_RoamingAppData`) with `APPDATA`/`USERPROFILE` fallbacks; keep `save.bad.txt` handling and the existing versioned text format.
- Visible failures: under `-mwindows`, GL/context/shader/link failures must produce a `MessageBoxA` (and stderr where available), not silent `fprintf(stderr)` only.
- Validate all 84 GL entry points (`wglGetProcAddress` sentinel rejection + `opengl32` fallback) and request OpenGL 4.1 core explicitly. No lower-profile fallback.
- GDI+ lifecycle: `platformInit()` is idempotent, compiled regardless of `GAME_TEST`, and called at the top of `Game::init()`; all GDI+ objects must be destroyed before `GdiplusShutdown()`. `Ink::bake` parallel workers must use per-call/per-context GDI+ objects only.
- Audio failures (no device/open failure) must not prevent the game from running or block shutdown; stop order must be idempotent.
- Never report unexecuted tests as successful. The repository is not a git repo; there are no commit steps—record changed files and verification outputs instead.

## Review Focus

The five failure modes the spec implies but no single feature task's tests fully cover:

1. **Atlas sign/poster color or alpha corruption:** GDI+ premultiplied BGRA vs RGBA swizzle, parity with the existing unpremultiply loop, and `kCGBlendModeClear` stripes must leave correct colors/transparency in uploaded atlas pages.
2. **HUD/Ink typography misalignment or clipping:** cap height, baseline, rotation, outlined text, grayscale glyph orientation, and ASCII coverage across the font aliases must render legibly and centered.
3. **Input mismatch on non-US layouts, mouse-look spikes, or fullscreen toggles:** physical scan codes and relabeled keycaps must work on the local French/AZERTY system; recentering must not add a synthetic delta; Alt+Enter must toggle once without beeping.
4. **Save loss/corruption or hangs on edge paths:** accented `%APPDATA%` paths, pre-existing `save.bad.txt`, oversized/invalid saves, read-only paths, and close during play/loading must not corrupt saves or hang the app.
5. **Sound/device failure or teardown races:** missing/invalid audio device, double `stop()`, and app exit must stay silent-but-playable or exit cleanly, without deadlock or crash.

Each focus item is pinned to concrete tests in Tasks 3–4, 6–7, and 9–10.

## Phase 3 Technical Refinements (probe-backed)

- **Use `PixelFormat32bppPARGB`, not `ARGB`, for premultiplied shim buffers.** Local probe: external `PixelFormat32bppARGB` scan0 stored straight BGRA (`Color(128,255,0,0)` over clear → `00 00 FF 80`), while `PixelFormat32bppPARGB` stored premultiplied BGRA (`00 00 80 80`; white at alpha 128 → `80 80 80 80`). `SourceCopy` + transparent brush on PARGB zeroed pixels. Therefore:
  - RGBA pages (`kCGImageAlphaPremultipliedLast`) are backed directly by a GDI+ `Bitmap` using the caller's page buffer as `PixelFormat32bppPARGB`; `winCGSwapBGRA()` swaps R/B in place before the existing unpremultiply loop in `Atlas::finish()`.
  - Grayscale contexts (`kCGImageAlphaNone`) render into an internal `PixelFormat32bppPARGB` buffer; `winCGReadGray()` copies the premultiplied R channel (coverage) to the caller's byte buffer.
  - GDI+ objects must be destroyed before `GdiplusShutdown`; a probe crashed when GDI+ wrappers outlived shutdown.
- **Fonts:** `Arial Narrow Bold` is the primary condensed face instead of variable `Bahnschrift`; `Copperplate-Bold` falls back to Georgia Bold (Copperplate Gothic absent on this machine). All aliases resolve through installed-font checks.
- **Compiler flags:** `-municode` is required for `wWinMain` under `-mwindows` (probe without it failed with undefined `WinMain`); `-static` probe produced GUI-subsystem exe with only system DLL imports.
- **First full compile timing:** Tasks 1–5 add platform layers validated by focused probes because the single translation unit still contains unresolved Apple calls until all layers exist. Task 6 ends with the first compile of the real `gridlock.cpp` via `-DGAME_TEST -c`; Task 7 produces the first full Windows link/run. Every task after Task 6 compiles the full source.

## Task Map and Dependencies

| Task | Output | Depends on |
|---|---|---|
| 1 | Platform preamble, shared runtime helpers, visible fatal errors, `GAME_TEST` init hook | — |
| 2 | WGL 4.1 core bootstrap + validated 84-function GL loader | 1 |
| 3 | GDI+ compatibility core (contexts, state, paths, clears, readback) | 1 |
| 4 | CF/CT text + font aliases; Atlas/UI/Ink integration | 1, 3 |
| 5 | WinMM `waveOut` backend (`WinWave`) + `Audio` Windows branch | 1 |
| 6 | Windows save/filesystem helpers, platform-neutral note; **Gate A** `-DGAME_TEST` compile | 1–5 |
| 7 | Win32 `Window`, input/fullscreen/pacing/lifecycle, `wWinMain`; first full build/run | 2–6 |
| 8 | `build-win.bat`, static dependency verification | 7 |
| 9 | Startup/rendering/input/gameplay runtime verification + fixes | 7, 8 |
| 10 | Resize/fullscreen/focus/close/audio/persistence runtime verification + fixes | 7, 8 |
| 11 | README/AGENTS updates, macOS guard audit, final clean build/report | 1–10 |

Probe directory (temporary, outside repo): `C:\Users\asus\AppData\Local\Temp\opencode\gridlock-win-probes` (Git Bash: `/c/Users/asus/AppData/Local/Temp/opencode/gridlock-win-probes`). Add marker comments around extractable blocks (`// WIN-GL-BEGIN`/`END`, `WIN-CG`, `WIN-TEXT`, `WIN-WAVE`, `WIN-FS`) so probes can compile the exact implemented code via `sed -n '/MARKER-BEGIN/,/MARKER-END/p' gridlock.cpp`.

---

### Task 1: Platform Preamble, Shared Helpers, Visible Fatal Errors, `platformInit()`

**Files affected:**
- Modify `gridlock.cpp`: lines 1–80 (guard/includes), new shared platform block before section 1, shader error sites around lines 1396–1422, `Game::init()` start around line 73552.

**Dependencies:** None.

**Interfaces:**
- `static void fatalError(const char *fmt, ...);`
- `static void platformInit();` / `static void platformShutdown();`
- `static double platformNow();`
- `static void platformSleepUs(long long us);`
- `static void *platformAllocPages(size_t bytes);` / `static void platformFreePages(void *p, size_t bytes);`

**Technical implementation details:**
- Preamble before any include on Windows: `_WIN32_WINNT 0x0A00`, `WINVER 0x0A00`, `NOMINMAX`, `WIN32_LEAN_AND_MEAN` (only if not already defined). Replace the current guard with `#if !defined(__APPLE__) && !defined(_WIN32) #error ... #endif`.
- Apple branch: keep all current framework includes (`AudioToolbox`, `CoreFoundation`, `CoreGraphics`, `CoreText`, `OpenGL`, `dlfcn`, `fcntl`, `mach`, `objc`, `pwd`, `sys/mman`, `sys/stat`, `unistd`).
- Windows branch include order: `<windows.h>`, `<objidl.h>` (required before GDI+ under `WIN32_LEAN_AND_MEAN`; probe without it failed on `PROPID`), `<gdiplus.h>`, `<shlobj.h>`, `<GL/gl.h>`, `<GL/glext.h>`, `<GL/wglext.h>`, `<mmsystem.h>`. Do not define `GL_GLEXT_PROTOTYPES`; never `using namespace Gdiplus`. After Windows headers: `#undef near`, `#undef far`, `#undef small`. Standard C++ includes remain common.
- `fatalError`: `vsnprintf` into a fixed buffer; on Windows call `MessageBoxA(nullptr, msg, "Gridlock '02", MB_OK | MB_ICONERROR)` and also `fprintf(stderr, ...)`; on Apple `fprintf(stderr, ...)`. Callers still `exit(1)`. Replace shader compile/link `fprintf(stderr, ...)` calls at lines ~1401/1418 with `fatalError("shader %s failed:\n%s", name, log)` / `fatalError("link %s failed:\n%s", name, log)` followed by `exit(1)`.
- `platformInit`/`platformShutdown`: Windows uses `std::once_flag`/`std::atomic<bool>`; `GdiplusStartup` (fail visibly if not `Ok`), `timeBeginPeriod(1)`; shutdown `timeEndPeriod(1)` then `GdiplusShutdown(token)` only if started. Apple implementations are no-ops. Call `platformInit()` as the first statement of `Game::init()` (before `ink.init()`).
- `platformNow`: Windows `QueryPerformanceCounter`/`QueryPerformanceFrequency`; Apple keeps `mach_absolute_time` conversion (move/mirror the existing logic, leaving Cocoa `now()` untouched until replaced or delegating it).
- `platformSleepUs`: Windows `std::this_thread::sleep_for(std::chrono::microseconds(us))` for `us > 0`; Apple `usleep((useconds_t)us)` (only used by Windows window in Task 7; Apple code may keep existing `usleep`).
- `platformAllocPages`: Windows `VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)`; Apple `mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0)` returning `nullptr` on `MAP_FAILED`. `platformFreePages`: `VirtualFree(p, 0, MEM_RELEASE)` / `munmap(p, bytes)`.

**Expected outcome:** All future Windows code sees a clean, macro-safe header preamble; GL/shader failures can be shown under `-mwindows`; GDI+ starts before any game drawing and works under `GAME_TEST`.

**Validation command/test:**
- Build a temp probe using the exact preamble + `wWinMain` calling GDI+ startup/shutdown, compile/link with `g++ -std=c++17 -O2 -mwindows -municode -static -static-libgcc -static-libstdc++ probe.cpp -o probe.exe -lgdiplus -lole32 -luuid -lshell32 -lopengl32 -lgdi32 -luser32 -lwinmm`, run, expect `PREAMBLE_OK`; `objdump -p probe.exe | grep -E "Subsystem|DLL Name"` shows Windows GUI and no libgcc/stdC++/winpthread DLLs.
- `grep -nE 'usleep|fprintf\\(stderr' gridlock.cpp` confirms shader paths no longer use raw stderr; `grep -n 'platformInit' gridlock.cpp` shows the call inside `Game::init()`.
- Preprocessor guard check: `grep -nE '^#(if|elif|else|endif).*APPLE|_WIN32|error' gridlock.cpp | head -20` shows Apple headers only in `__APPLE__`.

**Completion criteria:** Preamble probe passes; `Game::init()` starts with `platformInit()`; `fatalError` is used by shader compile/link failures; helper signatures exist outside `GAME_TEST`; no Apple include is reachable on Windows.

---

### Task 2: WGL OpenGL 4.1 Core Bootstrap and Validated 84-Function Loader

**Files affected:**
- Modify `gridlock.cpp`: add `// WIN-GL-BEGIN`…`// WIN-GL-END` after the Task 1 platform block; add loader call in `Game::init()` under `_WIN32`; Task 7's `Window::open()` will call the context helper.

**Dependencies:** Task 1 (preamble, `fatalError`, `platformInit`).

**Interfaces:**
- `struct WinGL` holding typed function pointers `p_gl<Name>` for the 84 functions below plus `std::string missing`; `static WinGL winGL;`.
- `static void *winGLProc(const char *name);`
- `static bool winLoadGL();` — idempotent; requires a current WGL context; populates `winGL.missing`; returns true only if all 84 resolve.
- `static bool winCreateGLContext(HWND hwnd, HDC &dc, HGLRC &hrc, std::string &error);`
- `static void winDestroyGLContext(HWND hwnd, HDC dc, HGLRC hrc);`
- After the loader block: `#define gl<Name> winGL.p_gl<Name>` for all 84 names (object-like macros; never before GL headers). Do not add `GL_GLEXT_PROTOTYPES`.

**Technical implementation details:**
- Exact 84 entry points to load (typed via matching `PFNGL...PROC` typedefs from `<GL/glext.h>`): `glActiveTexture, glAttachShader, glBeginQuery, glBindBuffer, glBindBufferBase, glBindFramebuffer, glBindRenderbuffer, glBindTexture, glBindVertexArray, glBlendFunc, glBlendFuncSeparate, glBlitFramebuffer, glBufferData, glClear, glClearColor, glCompileShader, glCreateProgram, glCreateShader, glDeleteBuffers, glDeleteFramebuffers, glDeleteRenderbuffers, glDeleteShader, glDeleteTextures, glDeleteVertexArrays, glDepthFunc, glDepthMask, glDisable, glDrawArrays, glDrawBuffer, glDrawElements, glDrawElementsInstanced, glEnable, glEnableVertexAttribArray, glEndQuery, glFinish, glFlush, glFramebufferRenderbuffer, glFramebufferTexture2D, glFramebufferTextureLayer, glFrontFace, glGenBuffers, glGenerateMipmap, glGenFramebuffers, glGenQueries, glGenRenderbuffers, glGenTextures, glGenVertexArrays, glGetProgramInfoLog, glGetProgramiv, glGetQueryObjectiv, glGetQueryObjectui64v, glGetShaderInfoLog, glGetShaderiv, glGetUniformBlockIndex, glGetUniformLocation, glLinkProgram, glMultiDrawArrays, glPixelStorei, glPolygonOffset, glReadBuffer, glRenderbufferStorageMultisample, glSampleMaski, glScissor, glShaderSource, glTexImage2D, glTexImage2DMultisample, glTexImage3D, glTexParameterf, glTexParameteri, glTexSubImage2D, glTexSubImage3D, glUniform1f, glUniform1i, glUniform2f, glUniform3f, glUniform4fv, glUniformBlockBinding, glUniformMatrix4fv, glUseProgram, glVertexAttrib1f, glVertexAttrib4f, glVertexAttribDivisor, glVertexAttribPointer, glViewport`.
- `winGLProc`: call `wglGetProcAddress(name)`; reject `nullptr` and sentinels `1, 2, 3, (void *)-1` using `uintptr_t`; then fall back to `GetProcAddress(GetModuleHandleA("opengl32.dll"), name)`. Return validated pointer or `nullptr`. Diagnostic helpers like `glGetString` are not in the 84; load them separately via `winGLProc` where needed.
- `winLoadGL`: on first call resolve all 84; collect failures into `winGL.missing` (comma-separated names); cache result (`static bool tried/ok`). An unresolved name later fails via visible error, not a null jump.
- `winCreateGLContext`: `GetDC(hwnd)`; fill `PIXELFORMATDESCRIPTOR` with `PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER`, `PFD_TYPE_RGBA`, 32 color bits, 24 depth bits; `ChoosePixelFormat`/`SetPixelFormat` once; legacy `wglCreateContext` + `wglMakeCurrent`; resolve `wglCreateContextAttribsARB` and `wglSwapIntervalEXT` via `winGLProc`; create explicit `{4, 1, WGL_CONTEXT_PROFILE_MASK_ARB = WGL_CONTEXT_CORE_PROFILE_BIT_ARB}` context; make new context current; delete legacy context; call `wglSwapIntervalEXT(1)` if available; call `winLoadGL()` and fail with missing list if false. On any failure clean up and return `false` with a descriptive `error`. No "highest available profile" fallback.
- `winDestroyGLContext`: `wglMakeCurrent(nullptr, nullptr)`, `wglDeleteContext(hrc)` if non-null, `ReleaseDC(hwnd, dc)`.
- In `Game::init()` on `_WIN32`, after `platformInit()`: call `winLoadGL()`; on failure `fatalError("OpenGL 4.1 functions could not be loaded:\n%s", winGL.missing.c_str()); exit(1);`. In the normal app Task 7 `Window::open()` creates the context and calls `winLoadGL()` first; `winLoadGL()` is idempotent. `GAME_TEST` harnesses must provide/create a current GL context before `Game::init()`; loader initialization then works without `wWinMain`.

**Expected outcome:** On this machine, a hidden Win32 window creates an OpenGL 4.1 core context, resolves all 84 game entry points, rejects extension-lookup sentinels, and fails visibly with exact missing names if anything is unavailable.

**Validation command/test:**
- Generate `wgl_probe.cpp` in the probe dir: standard Win32/GL headers + `sed -n '/WIN-GL-BEGIN/,/WIN-GL-END/p' gridlock.cpp` + a `main` that registers a hidden window, calls `winCreateGLContext`, asserts `winGL.missing.empty()`, loads `glGetString` via `winGLProc`, prints `loaded=84`, `GL_VERSION`, `GLSL`, asserts `winGLProc("glNotARealFunction") == nullptr`, calls `winDestroyGLContext`; compile: `g++ -std=c++17 -O2 wgl_probe.cpp -o wgl_probe.exe -lopengl32 -lgdi32 -luser32`; run `./wgl_probe.exe`.
- Expected: exit 0; output contains `loaded=84`, `GL_VERSION=4.1.0`, `GLSL=4.10` (observed local: `Intel(R) Iris(R) Xe Graphics`, driver `31.0.101.5333`).
- Macro-count check: `grep -oE '^#define (gl[A-Za-z0-9_]+) ' gridlock.cpp | awk '{print $2}' | sort -u | wc -l` = `84`.

**Completion criteria:** Probe passes with 84/84 functions; sentinel/fallback path returns null for a nonexistent function; explicit 4.1 core request only; `Game::init()` contains the guarded loader check; no GL macro is defined before the GL headers.

---

### Task 3: GDI+ Compatibility Core (`WIN-CG`)

**Files affected:**
- Modify `gridlock.cpp`: add `// WIN-CG-BEGIN`…`// WIN-CG-END` before section 3 (`Paint`, after core math is fine; no dependency on game math types).

**Dependencies:** Task 1 (headers, GDI+ startup via `platformInit`).

**Interfaces (Windows-only, global names matching existing calls):**
- `struct CGPoint { float x, y; }; struct CGSize { float width, height; }; struct CGRect { CGPoint origin; CGSize size; };` with `CGRectMake`, `CGSizeMake`.
- `struct CGColorSpace; typedef CGColorSpace* CGColorSpaceRef; struct CGContext; typedef CGContext* CGContextRef;` with `CGColorSpaceCreateDeviceRGB/Gray`, `CGColorSpaceRelease`.
- `CGBitmapContextCreate(void *data, int w, int h, int bitsPerComponent, int bytesPerRow, CGColorSpaceRef cs, int alphaInfo)`; `CGContextRelease`.
- Constants: `kCGImageAlphaNone`, `kCGImageAlphaPremultipliedLast`, `kCGBlendModeClear`, `kCGLineCapRound`, `kCGLineJoinRound`, `kCGTextFill`, `kCGTextFillStroke`, `CGAffineTransformIdentity`.
- Core functions used by sections 3–5/19: `CGContextSaveGState`, `CGContextRestoreGState`, `CGContextTranslateCTM`, `CGContextRotateCTM`, `CGContextScaleCTM`, `CGContextClipToRect`, `CGContextSetRGBFillColor`, `CGContextSetRGBStrokeColor`, `CGContextSetGrayFillColor`, `CGContextFillRect`, `CGContextStrokeRect`, `CGContextFillEllipseInRect`, `CGContextStrokeEllipseInRect`, `CGContextSetLineWidth`, `CGContextSetLineCap`, `CGContextSetLineJoin`, `CGContextMoveToPoint`, `CGContextAddLineToPoint`, `CGContextAddQuadCurveToPoint`, `CGContextClosePath`, `CGContextFillPath`, `CGContextStrokePath`, `CGContextClearRect`, `CGContextSetBlendMode`, `CGContextSetTextDrawingMode`, `CGContextSetTextMatrix`, `CGContextSetTextPosition`.
- Readback helpers: `void winCGSwapBGRA(uint8_t *buf, size_t pixels)` (swaps byte 0 and byte 2 in each 4-byte pixel); `void winCGReadGray(CGContextRef ctx, uint8_t *dst)` (copies the premultiplied R channel of each internal PARGB pixel).

**Technical implementation details:**
- Use `Gdiplus::Graphics`/`Gdiplus::Bitmap`/`Gdiplus::GraphicsPath`/`Pen`/`SolidBrush` qualified with `Gdiplus::` (no `using namespace Gdiplus`). GDI+ is already started by `platformInit()`.
- RGBA (`kCGImageAlphaPremultipliedLast`): create `Gdiplus::Bitmap(w, h, bytesPerRow, PixelFormat32bppPARGB, (BYTE*)data)` and draw directly into the caller buffer. Raw bytes are BGRA premultiplied until `winCGSwapBGRA`; do not use `PixelFormat32bppARGB` for premultiplied backing (probe showed it stores straight alpha). If `data == nullptr`, allocate an internal backing buffer (not needed by Windows game paths).
- Grayscale (`kCGImageAlphaNone`): allocate internal `std::vector<uint8_t>` of `w*h*4`; use `PixelFormat32bppPARGB`; external `data` is ignored until `winCGReadGray(ctx, dst)`. This preserves white coverage (antialiased white pixels have R=coverage) and black bridge fills (R=0), avoiding alpha pitfalls.
- `Graphics` setup: `SetPageUnit(UnitPixel)`, `SetSmoothingMode(SmoothingModeAntiAlias)`, `SetCompositingMode(SourceOver)`, `SetTextRenderingHint(TextRenderingHintAntiAlias)` (never ClearType on alpha/gray). Base world transform maps CG y-up user space to top-left GDI+ pixels: matrix `(1, 0, 0, -1, 0, h)`; CTM operations compose in CG order (`Translate(x,y)`, `Rotate(rad)`, `Scale(sx,sy)`), verified by pixel-orientation probe (rect at `y=0..10` appears in bottom rows of the buffer).
- Graphics state stack: each `CGContextSaveGState` stores a GDI+ `GraphicsState` from `Graphics::Save()` plus custom fields (fill RGBA, stroke RGBA, line width, cap, join, blend mode, text drawing mode, text position, text matrix). `Restore` restores GDI+ transform/clip and reapplies custom fields. Clip uses `GraphicsPath` rectangles in current user space with `CombineModeIntersect`.
- Drawing: per-call `SolidBrush`/`Pen`; map caps/joins (`LineCapRound`, `LineJoinRound`), line width in user units. Rect/ellipse/line/path coordinates are in current user space so the GDI+ world transform applies. Paths: keep a current `GraphicsPath`; `MoveToPoint` starts a subpath; `AddQuadCurveToPoint` converts to cubic (`cp1 = p0 + 2/3*(ctrl-p0)`, `cp2 = p1 + 2/3*(ctrl-p1)`) and calls `AddBezier`; `ClosePath` closes figure; `FillPath`/`StrokePath` consume and clear the current path. Paths clip/transform per current gstate.
- Clear semantics: `CGContextClearRect` and `kCGBlendModeClear` draws use `CompositingModeSourceCopy` with `Color(0,0,0,0)`; restore `CompositingModeSourceOver` after the operation / on gstate restore. This must bypass SourceOver.
- Text state: `SetTextDrawingMode` stores fill/fill+stroke; `SetTextPosition` stores user-space baseline; `SetTextMatrix` stores identity/current; Task 4's `CTLineDraw`/`CTFontDrawGlyphs` consume these.
- Scope excludes icon-only APIs (`CGPathCreateWithRoundedRect`, `CGContextSetShadow`, `CGContextAddPath`, `CGContextClip`, `CGImage*`, rounded rects); `Window::icon()` is not built on Windows. `CGContextClip`/path clipping may be omitted unless a non-icon call appears in grep.
- `CGBitmapContextCreate` validates bits=8, non-null data for RGBA, known alpha/space; `CGBitmapContextRelease` deletes `Graphics` and `Bitmap` before freeing internal buffers (never free caller `data`).

**Expected outcome:** Existing CoreGraphics call sites compile on Windows and produce pixel-correct premultiplied RGBA atlas pages, grayscale coverage buffers, transforms/clips, destructive clears, and save/restore state.

**Validation command/test:**
- Build `cg_probe.cpp` in the probe dir extracting `WIN-CG` (plus minimal `platformInit`/GDI+ startup in the probe; start GDI+ before creating contexts, delete all contexts before `GdiplusShutdown`). Compile `g++ -std=c++17 -O2 cg_probe.cpp -o cg_probe.exe -lgdiplus -lole32 -luuid`; run.
- Assertions (exact):
  1. RGBA 2×2 buffer: `SetRGBFillColor(1,0,0,0.5)`, fill rect; raw bytes = `00 00 80 80` (PARGB BGRA); after `winCGSwapBGRA` = `80 00 00 80`; applying `Atlas::finish` unpremultiply yields `FF 00 00 80`.
  2. Clear: fill opaque green, then `SetBlendMode(kCGBlendModeClear)` + fill 1×1, restore; cleared pixel is `00 00 00 00`, neighbor stays green (after swap/format).
  3. Save/restore + clip: save, clip to half, fill red, restore, fill blue; clipped half remains red, other half blue.
  4. Gray 4×4: create gray context, `SetGrayFillColor(1,1)` fill 2×2, `SetGrayFillColor(0,1)` fill 1×1 inside; `winCGReadGray` yields 255 in white area, 0 in background and black square.
  5. Ellipse/quadratic path produces nonzero alpha coverage; print `CG_CORE_OK`.
- `grep -n 'WIN-CG-BEGIN\\|WIN-CG-END' gridlock.cpp` exists; no `using namespace Gdiplus`.

**Completion criteria:** `cg_probe.exe` prints `CG_CORE_OK`, exit 0; all five assertions pass; no GDI+ objects survive across `GdiplusShutdown`; Task 4 can call the listed CG APIs unchanged.

---

### Task 4: Windows Fonts, CF/CT Text Compatibility, Atlas/UI/Ink Integration

**Files affected:**
- Modify `gridlock.cpp`: add `// WIN-TEXT-BEGIN`…`// WIN-TEXT-END` after `WIN-CG`; integrate in section 3 (`Atlas::turn`/`finish`, `UI::init`, `UI::words`) and section 19 (`Ink::bake`).

**Dependencies:** Tasks 1 and 3 (`WIN-CG`, `platformAllocPages`/`platformFreePages`, `fatalError`).

**Interfaces (Windows-only, using Task 3 CG types):**
- `typedef void *CFTypeRef; typedef CFTypeRef CFStringRef, CFDictionaryRef, CFAttributedStringRef;`
- `typedef void *CTFontRef; typedef void *CTLineRef; typedef uint16_t UniChar; typedef uint16_t CGGlyph;`
- Constants: `kCFStringEncodingUTF8`, `kCFBooleanTrue`, `kCFTypeDictionaryKeyCallBacks`, `kCFTypeDictionaryValueCallBacks`, `kCTFontAttributeName`, `kCTForegroundColorFromContextAttributeName`, `kCTFontOrientationHorizontal`.
- CF/CT functions actually called: `CFStringCreateWithCString`, `CFDictionaryCreate`, `CFAttributedStringCreate`, `CFRelease`, `CTFontCreateWithName`, `CTLineCreateWithAttributedString`, `CTLineGetTypographicBounds`, `CTLineDraw`, `CTFontGetCapHeight`, `CTFontGetGlyphsForCharacters`, `CTFontGetBoundingRectsForGlyphs`, `CTFontGetAdvancesForGlyphs`, `CTFontDrawGlyphs`.
- Internal helper: `static std::string winResolveFontFamily(const char *name, bool &boldOut);` (resolves via installed font collection once; fallback chain below).

**Technical implementation details:**
- **Wrappers:** minimal STL-backed CF/CT objects: CFString owns `std::string`; CFDictionary stores key/value pointers (only the two text attributes are used); CFAttributedString owns string + `CTFontRef`; CTFontRef is an immutable handle `{std::string family; float size; bool bold;}` holding **no GDI+ objects**; CTLine stores string + CTFontRef. `CFRelease` frees these wrappers.
- **Font alias table** (primary → fallbacks; pick first installed family; use bold style where source name requests bold/black/extra or family supports it; unknown names → Arial → Segoe UI):
  - `HelveticaNeue-CondensedBlack` → Arial Black → Arial Bold → Arial
  - `HelveticaNeue-CondensedBold` → Arial Narrow Bold → Arial Bold → Arial
  - `Helvetica-Bold` → Arial Bold → Arial
  - `MarkerFelt-Wide` → Segoe Print Bold → Comic Sans MS Bold → Segoe Print
  - `Impact` → Impact → Arial Black
  - `Futura-CondensedExtraBold` → Arial Narrow Bold → Impact → Arial Black
  - `Copperplate-Bold` → Georgia Bold → Times New Roman Bold → Georgia
  - `BrushScriptMT` → Brush Script MT → Segoe Script → Segoe Print
  - `Rockwell-Bold` → Rockwell Bold → Georgia Bold → Times New Roman Bold
  - `Chalkduster` → Ink Free → Segoe Print → Comic Sans MS
  - `Menlo-Bold` → Consolas Bold → Lucida Console → Courier New
  - `DINCondensed-Bold` → Arial Narrow Bold → Impact → Arial Bold
  - Do not rely on variable-font `Bahnschrift`. Resolve installed families with `Gdiplus::InstalledFontCollection`/`FontFamily::IsAvailable` once during `platformInit()` or guarded init before workers; store only resolved family names/bold flags in the alias table.
- **Glyph/text semantics:** all text is drawn as outlined glyph paths transformed by the active CG context transform, never via GDI+ `DrawString` layout:
  - `CTFontCreateWithName` maps alias, stores size in pixels; if family unavailable continue fallback chain.
  - `CTLineCreateWithAttributedString`: parse the CFAttributedString's font; `CTLineGetTypographicBounds` returns advance width for the string at `size` using a local `Gdiplus::GraphicsPath`/`Font`; optional ascent/descent/leading pointers may be filled with reasonable positive values. `CTLineDraw`: create a path for the string with local GDI+ objects in em coordinates at baseline `(0,0)`, map GDI+ y-down path points to CG y-up (`y -> -y` + baseline ascent correction so baseline sits at `CGContext`'s text position), then draw under the context transform at the stored text position; if text mode is `kCGTextFillStroke`, first stroke with current stroke color/line width/round join, then fill with fill color. Respect current clip/CTM/colors and save/restore.
  - `CTFontGetCapHeight`: measure rendered `'H'` path bounds height at this font/size (local `GraphicsPath`); cache only the float result (not GDI+ objects) or recompute per call; return positive pixels.
  - `CTFontGetGlyphsForCharacters`: map characters 32–126 to nonzero `CGGlyph` values (store char code); return `false` for unsupported; `CTFontGetBoundingRectsForGlyphs`: local path bounds per glyph (CG y-up relative to baseline origin); `CTFontGetAdvancesForGlyphs`: advance width.
  - `CTFontDrawGlyphs`: for each glyph, build local outline path at each `CGPoint` position (CG y-up coordinates), draw filled into current context (respect clip/CTM/color; no stroke). Used by `UI::init` and `Ink::bake` on grayscale contexts.
  - Thread safety: every metric/draw call creates its own `Gdiplus::FontFamily`/`Font`/`GraphicsPath` locals; `CTFontRef`/`CTLineRef` contain no GDI+ handles; no locks needed. This makes `Ink::bake`'s `World::parallel` workers safe.
  - Text AA uses `TextRenderingHintAntiAlias` set in Task 3; coverage from PARGB R channel.
- **Integration edits (minimal, guarded):**
  - `Atlas::turn()` line ~3600: replace `(uint8_t*)mmap(...)` with `(uint8_t*)platformAllocPages(BYTES)`; if null `fatalError("Could not allocate atlas page")` + `exit(1)`.
  - `Atlas::finish()` page loop ~3637: under `#ifdef _WIN32`, call `winCGSwapBGRA(px, (size_t)N * N);` **before** the existing premultiplied-alpha unpremultiply loop; keep upload `GL_RGBA`; replace `munmap(px, BYTES)` with `platformFreePages(px, BYTES)`.
  - `UI::init()` after all glyph drawing and before `CGContextRelease(g)` (~3720): `#ifdef _WIN32 winCGReadGray(g, px.data()); #endif`.
  - `UI::words()` after drawing words and before `CGContextRelease(g)` (~3745): same readback call.
  - `Ink::bake()` worker lambda after `j.draw(g);` and before `CGContextRelease(g)` (~69233): `#ifdef _WIN32 winCGReadGray(g, a.data()); #endif`.
  - `Paint::text`, `UI::init` font-name list, `Ink::bake` font-name list remain textually unchanged; Windows aliases handle mapping. `Window::icon()` remains Cocoa-only.
- **Scope check:** ensure `grep -nE 'mmap\\(|munmap\\(' gridlock.cpp` finds only the Apple branch inside `platformAllocPages`/`platformFreePages` after this task.

**Expected outcome:** All atlas signage/HUD/Ink text draws through GDI+ into correct formats; 2048×2048 pages swap to premultiplied RGBA before unpremultiply/upload; HUD glyph and Ink distance-field buffers receive luminance coverage; Windows fonts substitute cleanly; `Ink::bake` workers use no shared GDI+ handles.

**Validation command/test:**
- Build `text_probe.cpp` extracting `WIN-CG` + `WIN-TEXT` blocks, starting GDI+ in the probe, GDI+ objects released before shutdown. Asserts:
  - `CTFontCreateWithName("Impact", 100, nullptr)` + `CTFontGetCapHeight` returns `> 40 && < 100`; all alias names return a non-null font; unknown name falls back.
  - `CTFontGetGlyphsForCharacters` maps `'A'` true/nonzero and rejects a non-ASCII char; `CTLineGetTypographicBounds` > 0.
  - Draw `"GRID"` into a gray 256×64 context; `winCGReadGray` has >100 nonzero pixels, includes intermediate AA values (not only 0/255), and rotated `"LOCK"` with `kCGTextFillStroke` also yields nonzero coverage; print `TEXT_OK`.
  - Atlas format simulation: 2×2 PARGB buffer red α=0.5 → `winCGSwapBGRA` → unpremultiply → `FF 00 00 80`; print `ATLAS_OK`.
- Compile `g++ -std=c++17 -O2 text_probe.cpp -o text_probe.exe -lgdiplus -lole32 -luuid`; run; expect exit 0 with both OK markers.
- `grep -nE 'winCGSwapBGRA|winCGReadGray|platformAllocPages|platformFreePages' gridlock.cpp` shows calls at Atlas turn/finish, UI init/words, Ink bake; `grep -nE '\\b(mmap|munmap)\\(' gridlock.cpp` shows only platform helper Apple branch.

**Completion criteria:** Probe prints `TEXT_OK`/`ATLAS_OK`; all integration call sites present; no shared GDI+ font objects in `Ink::bake`; mmap/munmap only inside Apple helper branch; no font assets or third-party libraries added.

---

### Task 5: WinMM `waveOut` Audio Backend (`WinWave`) and `Audio` Windows Branch

**Files affected:**
- Modify `gridlock.cpp`: add `// WIN-WAVE-BEGIN`…`// WIN-WAVE-END` before `struct Mixer` (or in platform block); wrap existing `AudioUnit unit`/`wire`/`cb`/CoreAudio `start`/`stop` path under `__APPLE__`; add `_WIN32` `Audio` members/functions around lines 42327 and 43355–43402.

**Dependencies:** Task 1 (headers, `platformInit` links winmm).

**Interfaces:**
- `struct WinWave` (self-contained, in `// WIN-WAVE-BEGIN`…`// WIN-WAVE-END`):
  - `static constexpr int BUFFERS = 4, FRAMES = 512;`
  - `using Fill = std::function<void(int16_t *dst, int frames)>;` (callback fills interleaved 16-bit stereo `frames * 2` samples).
  - `bool start(UINT deviceId, DWORD sampleRate, Fill fill);` (`WAVE_MAPPER` for the real device; arbitrary id allowed for failure probes).
  - `void stop();` (idempotent), `bool live() const;` (atomic state), non-copyable/non-movable after start.
  - Fields: `HWAVEOUT dev`, `HANDLE ev`, `std::thread worker`, `std::atomic<bool> alive{false}, stopReq{false}`, `WAVEHDR hdr[BUFFERS]`, `int16_t pcm[BUFFERS][FRAMES*2]`, `std::atomic<unsigned> buffersFilled{0}` (diagnostic/test counter).
- `Audio` Windows branch:
  - `#ifdef __APPLE__`: keep `AudioUnit unit = nullptr;`, `static OSStatus cb(...)`, `wire(AudioUnit)`, CoreAudio `start`/`stop` body unchanged.
  - `#ifdef _WIN32`: `WinWave wave; bool audioDone = false;`; `start()` calls `prepare(); radio.start((double)(time(nullptr) % 90000)); wave.start(WAVE_MAPPER, SR, 2, [this](int16_t *dst, int frames){ ... });` — `Mixer::render` directly (no `unit` wait); `stop()` calls `wave.stop()` then one-time `job = SX_N + 3; join(); radio.stop();` guarded by `audioDone` so `leave()` + destructor double-stop is safe.
  - Lambda: local fixed `float L[WinWave::FRAMES], R[WinWave::FRAMES]` (assert/guard `frames <= FRAMES`); `Mixer::render(L, R, frames);` for each sample `x = std::isfinite(x) ? clamp(x, -1, 1) : 0`, `dst[2*i] = (int16_t)lrintf(L[i]*32767.f)`, `dst[2*i+1] = (int16_t)lrintf(R[i]*32767.f)`.
  - `Audio::render(float*, float*, int)` (line ~43355): under `_WIN32`, call `Mixer::render` directly without the `unit` wait; Apple path unchanged.
  - `Audio::start()` on Windows: no error dialog on waveOut failure; game continues silently (radio/crew still start as existing). `stop()` must remain safe when start failed (no feeder, wave.dev null).

**Technical implementation details:**
- `WinWave::start`: create auto-reset event `CreateEventW(nullptr, FALSE, FALSE, nullptr)`; `WAVEFORMATEX` = `WAVE_FORMAT_PCM`, 2 channels, `sampleRate` (44100), 16 bits, blockAlign 4, avgBytesPerSec `sampleRate*4`; `waveOutOpen(&dev, deviceId, &fmt, (DWORD_PTR)ev, 0, CALLBACK_EVENT)`. On failure close event, null fields, return false.
- Worker thread: prime all 4 buffers (`fill` → `waveOutPrepareHeader` → `waveOutWrite`); wait on `ev` with 50 ms timeout while !stopReq; for each header with `WHDR_DONE` after `waveOutReset`/normal completion: `waveOutUnprepareHeader` (retry briefly if `WAVERR_STILLPLAYING`), fill, prepare, write; on any `waveOutWrite`/prepare error set `alive=false`, break. Increment `buffersFilled` after each filled buffer. Keep `hdr` zeroed before prepare and track prepared flags. Use `waveOutReset` in `stop()` to wake worker.
- `WinWave::stop`: idempotent; `stopReq = true; alive = false; if (dev) waveOutReset(dev); if (ev) SetEvent(ev); if (worker.joinable()) worker.join();` then unprepare any prepared headers, `waveOutClose(dev)`, `CloseHandle(ev)`, reset state (stopReq false for potential reuse). Do not call `waveOutWrite` from `WOM_DONE` callback thread (event+feeder avoids callback restrictions).
- Do not use `Audio::render` wait in Windows feeder; preserve existing `AudioUnit` code textually on macOS. Existing `Audio` destructor `~Audio() { stop(); }` stays.

**Expected outcome:** On a machine with a default output device, game audio plays via WinMM; no-device/open failure leaves the game running silently; stop is safe on real/failed/double-stopped instances; CoreAudio path untouched.

**Validation command/test:**
- Build `wave_probe.cpp` extracting `WIN-WAVE` only; compile `g++ -std=c++17 -O2 wave_probe.cpp -o wave_probe.exe -lwinmm`; run.
- Assertions: `WinWave w; auto cb=[](int16_t*d,int n){ static int phase; for ... sine/ramp; };` `w.start(WAVE_MAPPER, 44100, 2, cb)` returns true on this machine (3 devices observed); sleep 300 ms; assert `w.live()` true and `w.buffersFilled.load() > 0`; `w.stop(); w.stop();` returns and completes in <2 s; `WinWave bad; assert(!bad.start(0xFFFF, 44100, 2, cb)); assert(!bad.live()); bad.stop();` prints `WAVE_OK`, exit 0.
- `grep -nE 'AudioUnit|winmm|WinWave|waveOut' gridlock.cpp` confirms Apple CoreAudio code still present under `__APPLE__` and Windows branch present; actual `Audio` integration compiles in Task 6 gate.
- Note: audible sound content is not judged by this probe; human/loopback audibility is covered in Task 10 and reported honestly.

**Completion criteria:** `wave_probe.exe` prints `WAVE_OK`; invalid-device start fails cleanly; double stop does not hang/crash; `Mixer::render` feeds WinMM directly on Windows; Apple `AudioUnit` code preserved.

---

### Task 6: Windows Filesystem/Saves, Platform-Neutral Note, **Gate A** (`-DGAME_TEST` Compile)

**Files affected:**
- Modify `gridlock.cpp`: add `// WIN-FS-BEGIN`…`// WIN-FS-END` helpers in platform block; modify `Saves::folder()` (~72443), `Saves::write()` (~72481), `Saves::open()` (~72503) with Windows branches while preserving Apple/POSIX code; modify `Front::note()` line ~72844.

**Dependencies:** Tasks 1–5 (this task ends the platform-layer sequence and unlocks the first compile of the real source).

**Interfaces:**
- `static std::wstring winUtf8ToWide(const std::string &s);` / `static std::string winWideToUtf8(const std::wstring &s);`
- `static std::string winRoamingAppData();`
- `static bool winMakeDirs(const std::string &dir);`
- `static bool winReadSaveFile(const std::string &path, bool &exists, bool &regular, uint64_t &size, std::string &data);` — if regular and `size < (1u << 18)`, reads all bytes into `data`; never reads oversized/non-regular files.
- `static bool winWriteFileAtomic(const std::string &dir, const char *name, const std::string &data);`
- `static bool winMoveReplace(const std::string &from, const std::string &to);`

**Technical implementation details:**
- Convert UTF-8↔UTF-16 with `MultiByteToWideChar(CP_UTF8, ...)` / `WideCharToMultiByte(CP_UTF8, ...)`; handle empty strings and conversion failures safely (return empty/false).
- `winRoamingAppData`: `SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p)` → `winWideToUtf8(p)`, `CoTaskMemFree(p)`; fallback `GetEnvironmentVariableW(L"APPDATA", ...)`; fallback `USERPROFILE` + `\AppData\Roaming`; return `""` if none.
- `winMakeDirs`: normalize `/` to `\`; walk path components skipping drive prefix (`C:`), call `CreateDirectoryW` for each; succeed if `ERROR_ALREADY_EXISTS` and target is a directory; fail on file conflict.
- `winReadSaveFile`: `CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr)`; if `ERROR_FILE_NOT_FOUND`/`ERROR_PATH_NOT_FOUND` set `exists=false` return true; `GetFileInformationByHandle` or `GetFileAttributesExW` to detect directory/non-regular (`FILE_ATTRIBUTE_DIRECTORY`) and size; if non-regular return with flags (exists=true, regular=false); if `size >= (1u << 18)` return without reading; otherwise `ReadFile` loop into `data`; close handle. Errors return false.
- `winWriteFileAtomic`: ensure `winMakeDirs(dir)`; target `path = dir + "\\" + name`; temp path `path + "." + GetCurrentProcessId() + "." + GetCurrentThreadId() + "." + counter` (same directory); `CreateFileW(temp, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr)`; write loop with `WriteFile`; `FlushFileBuffers`; `CloseHandle`; `MoveFileExW(temp, target, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)`; on any failure close handle, `DeleteFileW(temp)`, return false. This is the atomic save operation used for both `save.txt` and `save.bad.txt` copies.
- `winMoveReplace`: convert both paths, `MoveFileExW(from, to, MOVEFILE_REPLACE_EXISTING)`; returns success.
- `Saves::folder()`: wrap current body in `#ifdef __APPLE__`; Windows:
  ```cpp
  std::string base = winRoamingAppData();
  return base.empty() ? std::string() : base + "\\GRIDLOCK 02";
  ```
  so final path is `%APPDATA%\GRIDLOCK 02` (roaming AppData).
- `Saves::write`: `#ifdef _WIN32 return winWriteFileAtomic(dir, name, s); #else` existing POSIX body `#endif`.
- `Saves::open`: Windows branch unfolds the existing logic:
  - `f = dir + "\\save.txt"`, `aside = dir + "\\save.bad.txt"`.
  - If `!dir.empty()`, call `winReadSaveFile(f, exists, regular, size, s)`. If the read returns false or (exists and (`!regular || size >= (1u << 18)`)) → `winMoveReplace(f, aside)` (invalid/unreadable file set aside).
  - Else if exists: compute `blank = s.find_first_not_of(" \t\r\n") == npos`; if `!blank && !parse(s, q)` → `winMoveReplace(f, aside)`; else if `!blank`: `held = q`; if `text(q) != s` → `write(dir, "save.bad.txt", s)`.
  - Preserve trailing existing logic (`ours = !held.begun(); on = lost = told = false; due = -1; t = 0; last = text(held); ... options();`). Apple/POSIX body stays under `#else`.
  - Keep file-size cap `< 262144` and regular-file requirement exactly.
- `Front::note()`: replace string `"The save file cannot be written on this Mac."` with `"The save file cannot be written on this computer."` (platform-neutral; only this text changes).
- `platformSleepUs` from Task 1 is available for Task 7; no `getpid`/`open`/`rename`/`stat` remain in the Windows branch.

**Expected outcome:** Saves use wide UTF-8-safe paths under `%APPDATA%\GRIDLOCK 02`, preserve all existing save invariants, handle invalid/oversized files safely, and the complete game translation unit compiles for Windows under `GAME_TEST`.

**Validation command/test:**
- **Gate A compile (must pass):**
  `g++ -std=c++17 -O2 -DGAME_TEST -c gridlock.cpp -o /c/Users/asus/AppData/Local/Temp/opencode/gridlock-win-probes/gridlock_test.o`
  Expected: exit 0, no undeclared Apple types/functions. Fix all errors in this task before continuing.
- Save-helper probe: extract `WIN-FS` block into `fs_probe.cpp` (needs `<windows.h>`, `<shlobj.h>`, `<string>`, `<vector>`, `<cstdint>`, `<cstdio>`; link `-lshell32 -lole32 -luuid`). Test under `C:\Users\asus\AppData\Local\Temp\opencode\gridlock-win-probes\saves-é2`:
  1. `winWriteFileAtomic(dir,"save.txt","A\n")` true; read back `A\n`; overwrite with `"B\n"` true; read `B\n`; directory contains only `save.txt` (no temp leftovers).
  2. `winMoveReplace` moves bad file over pre-existing `save.bad.txt` successfully.
  3. `winReadSaveFile` on a >262144-byte file reports `exists=true, regular=true, size>262144` and leaves `data` empty; on a directory named `save.txt` reports `regular=false`.
  4. `winRoamingAppData()` returns non-empty path; `winWriteFileAtomic` creates nested missing directories. Print `FS_OK`, exit 0.
- `grep -n 'on this Mac' gridlock.cpp` returns no matches.

**Completion criteria:** Gate A compiles cleanly; `fs_probe.exe` prints `FS_OK`; invalid/oversized save handling matches existing logic by inspection; Windows save path is `%APPDATA%\GRIDLOCK 02`; `on this Mac` removed.

---

### Task 7: Native Win32 Window, Input, Fullscreen, Pacing, Lifecycle, and `wWinMain`

**Files affected:**
- Modify `gridlock.cpp`: section 24 (~73544–74537) — wrap existing Cocoa helpers/`Window`/`main()` under `#if defined(__APPLE__) && !defined(GAME_TEST)`; add `#if defined(_WIN32) && !defined(GAME_TEST)` Win32 implementation; Windows key table near `mapKey()` (~73973–73985); leave `Held` and `Pacer` logic unchanged.

**Dependencies:** Tasks 1–6 (all platform layers; Gate A passed). Uses `platformInit/Now/SleepUs/Shutdown`, `winCreateGLContext/winDestroyGLContext/winLoadGL`, `fatalError`, `platformSleepUs`, `Saves`, audio, and CG/text shims.

**Interfaces (Windows `Window`, matching Apple method names where practical):**
- `struct Window` fields: `HINSTANCE inst; HWND hwnd; HDC hdc; HGLRC hrc; bool quit, ready, fresh, grabbed, busy, menus, turning, fullscreen; int pw, ph; float scale; double hidden, touched; WINDOWPLACEMENT windowedPlace; LONG_PTR windowedStyle; bool skipMove; int centerX, centerY; Held held; Pacer pace;`.
- Methods: `open()`, `grab(bool)`, `full() const`, `seen() const`, `inside(int x, int y, float edge) const`, `away()`, `sure()`, `active() const`, `come()`, `leave()`, `pump()`, `proc(HWND, UINT, WPARAM, LPARAM)`, `place()`, `show()`, `picture()`, `loading(float)`, `run()`, `labels()`, `toggleFullscreen()`.
- Static callback: `static LRESULT CALLBACK winProc(HWND, UINT, WPARAM, LPARAM);` forwarding to `window.proc(...)`.
- Entry: `int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int)` setting `window.inst = hInstance`, calling `window.run()`, returning 0. `static Window window;` defined before `wWinMain`.
- Input helpers: `static int winSourceForKey(WORD scan, bool extended, UINT vk);` and Windows `static int mapKey(int src)`; `static void winFillKeyLabels();` writing `ink.label[26]`.

**Technical implementation details:**
- **Key mapping:** keep `SRC_SHIFT=128, SRC_CTRL=129, SRC_LEFT=130, SRC_RIGHT=131`; assign physical keys compact source IDs `0..N` from a static table `(scanCode, extended, sourceId) -> game Key`; Windows `mapKey(src)` returns that key. Table (scan code hex; `ext` = E0 extended):
  - `01` Esc→K_PAUSE; `02..06` 1–5→K_1..K_5; `0F` Tab→K_HELP; `10` Q→K_Q; `11` W→K_UP; `12` E→K_ACT; `13` R→K_RESET; `14` T→K_T; `16` U→K_TRE; `17` I→K_HARD; `18` O→K_IMP; `19` P→K_PAUSE; `1C` Enter & `1C ext` keypad Enter→K_OK; `1D` Ctrl→SRC_CTRL; `1E` A→K_LEFT; `1F` S→K_DOWN; `20` D→K_RIGHT; `21` F→K_ENTER; `22` G→K_BOARD; `23` H→K_HORN; `24` J→K_KICK; `25` K→K_HEEL; `26` L→K_SHOVE; `2A`/`36` Shift→SRC_SHIFT; `2C` Z→K_REPLAY; `2D` X→K_X; `2E` C→K_CAM; `2F` V→K_V; `30` B→K_MUSIC; `31` N→K_INDY; `32` M→K_METHOD; `39` Space→K_OLLIE; `ext 48/50/4B/4D` Up/Down/Left/Right→K_UP/K_DOWN/K_LEFT/K_RIGHT.
  - `WM_KEYDOWN/UP`: derive `scan=(lParam>>16)&0xFF`, `ext=(lParam&(1<<24))!=0`; map to source/key; call `held.set(src, down, game.in)`; ignore auto-repeat safely (Held ignores duplicate state); do not consume unhandled keys; return 0 for handled game keys. AltGr mitigation: when scan `0x1D` Ctrl arrives with right Alt down (`GetKeyState(VK_RMENU) & 0x8000`), skip setting SRC_CTRL; release clears it.
- **Labels:** `winFillKeyLabels()` for each physical QWERTY letter scan code (A 0x1E … Z 0x2C) uses `HKL layout=GetKeyboardLayout(0); UINT vk=MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, layout); UINT ch=MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout);` uppercase ASCII else fallback A–Z. Do not mutate dead-key state. Call from `open()` and when `menus` changes (existing run loop).
- **Open:** set DPI awareness (`SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)` with `SetProcessDPIAware()` fallback); register class `"Gridlock02Window"` (`CS_OWNDC|CS_HREDRAW|CS_VREDRAW`, default icon, cursor null, `winProc`); compute initial client size from primary work area using macOS formula: `w = min(1440.0, workW*0.92); h = min(w*0.5625, workH*0.9); w = h/0.5625;` then `AdjustWindowRectEx`; center in work area; `CreateWindowExW(0, ..., L"Gridlock '02", WS_OVERLAPPEDWINDOW, ...)`; `SetWindowLongPtrW(hwnd, GWLP_USERDATA, ...)` or global; call `winCreateGLContext(hwnd, hdc, hrc, err)`; on failure `fatalError("OpenGL 4.1 could not be initialized:\n%s", err.c_str()); exit(1);`; `ShowWindow(hwnd, SW_SHOW)`, `UpdateWindow`, `labels()`, `SetForegroundWindow(hwnd)`. Min client via `WM_GETMINMAXINFO` (AdjustWindowRect for 640×360).
- **`wWinMain`/`run`:** `run()` mirrors Apple order: `open(); saves.open(Saves::folder()); game.init([this](float k){loading(k);}); game.warm(0, pw, ph, scale, ...); game.in = Input(); held.none(game.in); ready = true; picture(); snd.start();` then loop `while (!quit && !front.quit)`: `pump();` menus/grab transitions mirroring macOS (`menus = mode==TITLE||PAUSE`; if menus `grab(false)`; else if was menus reset `front.press=false` and if active & cursor inside client `grab(true)`; if changed `labels()`); `here=active(); see=seen(); ears.away=!here||...; if(!here) away(); R.dozing=...`; if `see` reset hidden and `if (R.dozing) platformSleepUs(40000); picture();` else hidden timing and `platformSleepUs(50000)` with `picture()` every 10th iteration; end loop; `leave();`. Ensure `picture()` guards `busy`.
- **Messages (`proc`):**
  - `WM_CLOSE`: if `sure()` then `DestroyWindow(hwnd)`; return 0. `sure()` Windows implementation: if `!ready || (mode != PLAY && mode != REPLAY)` return true; if `mode == REPLAY` `game.endReplay()`; `away(); front.sel=(int)front.items().size()-1; front.asked=true; return false;` (mirrors lines 74163–74173). `WM_DESTROY`: `quit = true; PostQuitMessage(0); return 0;`.
  - `WM_SIZE`: if `wParam == SIZE_MINIMIZED` set `fresh=true` return 0; else `fresh=true`; if `ready && !busy` call `picture()`; return 0. `WM_ERASEBKGND`: return 1. `WM_PAINT`: `BeginPaint/EndPaint`; if `ready && !busy` call `picture()`; else `ValidateRect`; return 0.
  - `WM_ENTERSIZEMOVE`: `SetTimer(hwnd, 1, 16, nullptr)`; `WM_TIMER` id 1: if `ready && !busy` `picture()`; `WM_EXITSIZEMOVE`: `KillTimer(hwnd, 1)`; `InvalidateRect(hwnd, nullptr, FALSE)`. `WM_DISPLAYCHANGE`: `fresh=true`; return 0 (refresh query in `place`).
  - `WM_GETMINMAXINFO`: set `ptMinTrackSize` to window size for 640×360 client using current style/window rect (`AdjustWindowRectEx`).
  - `WM_ACTIVATE`/`WM_KILLFOCUS`: on inactive/kill focus, if `grabbed` call `grab(false)`; if `ready` set `touched=platformNow()`; run loop's `active()` check calls `away()`; on activate set `touched=platformNow()`.
  - `WM_SETCURSOR`: if `LOWORD(lParam)==HTCLIENT`: if `grabbed` `SetCursor(nullptr); return TRUE;` else `SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;`; for non-client return `DefWindowProcW` (preserve resize cursors).
  - Mouse in gameplay: `WM_LBUTTONDOWN`: if menus → menu path; else if `!grabbed`: if `game.mode==PLAY && inside(x,y, full()?0:6)` `grab(true)` (first click only grabs; consume); else if `grabbed` set mouse left source via `held.set(SRC_LEFT, true, game.in)`, `SetCapture(hwnd)`; `WM_LBUTTONUP`: clear SRC_LEFT if grabbed, `ReleaseCapture` if owned. `WM_RBUTTONDOWN/UP`: if grabbed set `SRC_RIGHT` true/false and capture/release. `WM_MOUSEMOVE`: if grabbed: if `skipMove` { `skipMove=false`; return 0; } compute client center (stored on grab, updated on resize/fullscreen); `dx=x-centerX`, `dy=-(y-centerY)` (CG y-up sign; verify in Task 9); if nonzero add to `game.in.mx/in.my` and recenter via `SetCursorPos` + `skipMove=true`; else (menus) update `front.point((float)x/w, (float)y/h)` if active; return 0.
  - Menus/title mouse (`game.mode==TITLE||PAUSE`): on moves, LButton down, LButton up, wheel update normalized pointer with `front.point(x/w, y/h)`; on left down `front.press = inside(x,y,0)`; on left up update point then `front.click=front.press; front.press=false;`; wheel `front.point(...)` then `front.wheel += (float)GET_WHEEL_DELTA_WPARAM(wParam)/120.f`. Use current mouse client coordinates from `GetCursorPos`/`ScreenToClient` for wheel/press/click.
  - Fullscreen: `F11` (`WM_KEYDOWN`, ignore bit 30 repeat) and Alt+Enter (`WM_SYSKEYDOWN` VK_RETURN with Alt context bit 29, ignore repeat) → `toggleFullscreen(); return 0`; `WM_SYSCHAR` with VK_RETURN and Alt down → return 0 (suppress beep). `toggleFullscreen`: set `turning=true`; if entering, save `windowedPlace`/`windowedStyle`, `MONITORINFO` for `MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST)`, set `GWL_STYLE = WS_POPUP|WS_VISIBLE`, `SetWindowPos(HWND_TOP, mon.left, mon.top, width, height, SWP_FRAMECHANGED|SWP_NOOWNERZORDER)`, `fullscreen=true`; else restore style and `SetWindowPlacement`, `fullscreen=false`; `fresh=true`; re-clip/recenter if grabbed; `turning=false`. `full()` returns `fullscreen`. F11/Alt+Enter keys are not added to game key table.
  - `WM_INPUTLANGCHANGE`: `labels()`; return 0. `WM_GETMINMAXINFO` as above. Ignore `WM_CHAR`.
- **Grab/cursor:** `grab(bool on)`: `if (on == grabbed) return;` When on: update `centerX/Y` from client rect; build client screen rect and `ClipCursor`; `SetCursor(nullptr)`; `ShowCursor(FALSE)` once; `SetCursorPos(center)`; `skipMove=true`; `grabbed=true`. When off: `grabbed=false`; `ClipCursor(nullptr)`; `SetCursor(LoadCursor(nullptr, IDC_ARROW))`; `ShowCursor(TRUE)` once; `skipMove=false`. Re-call clip on resize/fullscreen if grabbed. `away()` mirrors Apple: `held.none(game.in); front.press=false; if (turning) return; grab(false); if (ready && mode==PLAY) { mode=PAUSE; front.openPause(); }`.
- **`place()`:** guard minimized/`GetClientRect` width/height ≤0 (keep `pw/ph` ≥1; if minimized skip). Compute `pw/ph` physical client pixels; `fresh` check; `scale=min(1.f,1700.f/pw)`; refresh Hz: `DEVMODEW dm{}; dm.dmSize=sizeof dm; EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm)` (or monitor-specific device via `MonitorFromWindow` + `EnumDisplaySettingsW(deviceName,...)`); fallback `GetDeviceCaps(hdc, VREFRESH)`, fallback 60 if `<24` or `>500`; call `pace.screen(hz)`; set `R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));`.
- **`show()`:** `double t=platformNow(); double due=t+pace.wait(t); if (due>t){ glFlush(); if (t=platformNow(); t<due) platformSleepUs((long long)((due-t)*1e6)); } SwapBuffers(hdc); pace.shown(t, platformNow());` (no `glFinish`). `picture()` sets busy, captures `t0=platformNow()`, `dt=pace.step(t0)`, `place()`, `game.frame(dt, 0, pw, ph, scale*R.scale)`, cost, `show()`, clears busy. `loading(k)` pumps messages, places, binds FB 0, draws `front.loading`, `SwapBuffers`, if `quit` calls `leave(); exit(0);`.
- **`leave()`:** idempotent (`static bool done`); `saves.quit(); grab(false); snd.stop(); W.shut(); if (hrc) winDestroyGLContext(hwnd, hdc, hrc); hrc=null; hdc=null; platformShutdown(); if (hwnd && IsWindow(hwnd)) DestroyWindow(hwnd); hwnd=null;` order ensures audio/world/GL/GDI+ cleanup; GDI+ shutdown last after all GDI+ objects are gone. Note `WM_DESTROY` already may have destroyed window via close path; `IsWindow` guard.
- **`pump()`:** `MSG msg; while (PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)) { if (msg.message==WM_QUIT) { quit=true; break; } TranslateMessage(&msg); DispatchMessageW(&msg); }`.

**Expected outcome:** The first complete Windows executable builds and opens a responsive `Gridlock '02` window with a 4.1 core context, playable keyboard/mouse input, borderless fullscreen, proper focus/close/save behavior, and no console.

**Validation command/test:**
- Link manually with the exact final command:
  `g++ -std=c++17 -O2 -mwindows -municode -static -static-libgcc -static-libstdc++ gridlock.cpp -o gridlock.exe -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32`
  Expected: exit 0, warnings triaged; `gridlock.exe` created.
- `objdump -p gridlock.exe | grep -E 'Subsystem|DLL Name'` → `Subsystem 00000002 (Windows GUI)`; only system DLLs (e.g., KERNEL32, msvcrt, USER32, GDI32, OPENGL32, gdiplus, winmm, SHELL32, ole32); no `libgcc`, `libstdc++`, `libwinpthread`.
- Smoke run: `powershell.exe -NoProfile -Command "$p=Start-Process -FilePath .\gridlock.exe -PassThru; Start-Sleep -Seconds 15; $q=Get-Process -Id $p.Id -ErrorAction SilentlyContinue; if(-not $q){exit 1}; $q.Refresh(); Write-Output ('TITLE='+$q.MainWindowTitle+' RESPONDING='+$q.Responding); $q.CloseMainWindow() | Out-Null; Start-Sleep -Seconds 3; if(-not $q.HasExited){ $q.CloseMainWindow() | Out-Null; Start-Sleep -Seconds 2 }; if(-not $q.HasExited){ Stop-Process -Id $q.Id -Force; exit 2 }"`; expected output `TITLE=Gridlock '02 RESPONDING=True` and graceful exit (or explicit confirmation pause on first close; close twice to exit).
- `grep -nE 'AudioUnit|NSOpenGL|objc_msgSend' gridlock.cpp` shows them only in Apple sections; `grep -n 'ifndef GAME_TEST' gridlock.cpp` shows both Cocoa and Win32 blocks excluded by `GAME_TEST`.

**Completion criteria:** Manual link succeeds; GUI subsystem and DLL checks pass; window opens, remains responsive for 15 s, and closes cleanly; title/GL context creation exercises the loader self-check; no compile errors.

---

### Task 8: `build-win.bat` and Static Dependency Verification

**Files affected:**
- Create `build-win.bat` in repository root.

**Dependencies:** Task 7 (verified compile/link command and working `gridlock.exe`).

**Interfaces / exact behavior:**
- Batch script locates repo root via `%~dp0`, works when invoked from any cwd, uses local `g++` (`where g++`, fallback `C:\TDM-GCC-64\bin\g++.exe`), compiles `gridlock.cpp` to `gridlock.exe` with the exact flags/libs from Task 7, prints a clear error and exits nonzero on missing compiler, compile/link failure, or missing output. Required core lines:
  ```bat
  @echo off
  setlocal EnableExtensions
  cd /d "%~dp0"
  set "CXX=g++"
  where g++ >nul 2>nul || if exist "C:\TDM-GCC-64\bin\g++.exe" set "CXX=C:\TDM-GCC-64\bin\g++.exe"
  "%CXX%" --version >nul 2>nul || (echo ERROR: g++ not found & exit /b 1)
  "%CXX%" -std=c++17 -O2 -mwindows -municode -static -static-libgcc -static-libstdc++ "gridlock.cpp" -o "gridlock.exe" -lopengl32 -lgdi32 -luser32 -lole32 -luuid -lgdiplus -lwinmm -lshell32
  if errorlevel 1 (echo ERROR: build failed & exit /b 1)
  if not exist "gridlock.exe" (echo ERROR: gridlock.exe was not produced & exit /b 1)
  echo Built "%~dp0gridlock.exe"
  exit /b 0
  ```

**Expected outcome:** `build-win.bat` builds a standalone GUI `gridlock.exe` with only Windows system DLL dependencies.

**Validation command/test:**
- From repo root: delete `gridlock.exe` (if present), run `cmd.exe //c build-win.bat`; expect exit 0 and `gridlock.exe` exists.
- From another directory: `cmd.exe //c "cd /d C:\\Users\\asus\\AppData\\Local\\Temp\\opencode && \"D:\\my workspaces\\game\\build-win.bat\""` (Git Bash quoting adjusted) succeeds and writes repo-root `gridlock.exe`.
- `objdump -p gridlock.exe | grep -E 'Subsystem|DLL Name'` → GUI subsystem and only Windows system DLLs; assert no `libgcc`, `libstdc++`, `libwinpthread` entries.
- Launch smoke again via PowerShell as in Task 7; window title/responsive/close.

**Completion criteria:** Script builds from clean state and foreign cwd with correct exit codes; DLL/subsystem checks pass.

---

### Task 9: Runtime Verification — Startup, Rendering, Input, and Core Gameplay Loop

**Files affected:**
- Modify `gridlock.cpp` and/or `build-win.bat` only for defects discovered during this task; no new features or unrelated refactors. Verification artifacts go in `C:\Users\asus\AppData\Local\Temp\opencode\gridlock-win-verify\` (not repo).

**Dependencies:** Tasks 7 and 8.

**Technical implementation details / checks to execute:**
- Launch `gridlock.exe` from repo root. Wait up to 60 s for loading/warm-up; poll `Get-Process` for `MainWindowTitle = "Gridlock '02"`, `Responding = True`. Save screenshot `01-title.png`; inspect image: title/menu and 3D city visible, not black/solid, text legible.
- Start gameplay: focus window, press `Enter`/`Space` on PLAY (or click PLAY menu) → capture `02-play.png`; verify HUD, world, player visible.
- Movement/controls using `SendInput`/`keybd_event` (scan-code injection) or `WScript.Shell.SendKeys` with verified focus; capture screenshots before/after each grouped check:
  - WASD + arrow keys move/steer; Shift sprint/manual.
  - `G` board on/off, `W` push, `Space` ollie, `J/K/L/U/I/O/N/M` tricks; `Z` replay after landing a trick/stunt (capture replay frame).
  - `F` enter/exit a vehicle; `E` interact (talk/buy/answer); vehicle controls W/S/A/D/Space/Shift.
  - Mouse look: click in gameplay to capture cursor; move mouse; verify camera yaw/pitch changes in screenshots and pointer hidden; `Esc`/`P` pauses and releases cursor; resume via menu. Verify no large first-frame jump (synthetic recenter suppression).
  - `1-4` weapons, left/Ctrl fire and right mouse aim (when grabbed) behave without crash; `X` crouch, `H` horn, `B` radio, `C` camera, `R` reset, `V` look back where applicable.
  - `Tab` toggles controls overlay; `M` opens city map; mouse wheel zooms map; `Esc` closes map; pause menu navigation with keyboard and mouse (hover/click), Options/Stats/Controls pages.
  - `Esc` pause menu two-step quit confirmation works (`QUIT` first press shows `SAVE AND QUIT?`/confirmation, second press exits).
- Inspect atlas visuals in screenshots: signage text not mirrored/red-blue swapped, icons/text not clipped/upside-down, HUD numerals/letters centered, no blank atlas signs.
- After each defect fix: rebuild via `build-win.bat` and rerun the affected check(s) plus a startup smoke.

**Expected outcome:** The game is playable through startup, title, movement, tricks, vehicles, mouse look, replay, map, and menus; rendering/text look correct.

**Validation command/test:** Execute the launch/screenshot/input checks above with actual commands (PowerShell `Start-Process`, P/Invoke `SetForegroundWindow`/`SendInput`, `System.Drawing` screenshot capture to PNG; read PNGs to inspect). Record each check as PASS/FAIL with artifact filename and observed behavior. Any check not actually executed must be listed as NOT VERIFIED, not passed.

**Completion criteria:** Every listed core loop check is executed and passes after fixes (or is explicitly reported NOT VERIFIED with reason); no crashes/hangs; screenshots confirm title, gameplay, HUD/Ink typography, and atlas sign rendering.

---

### Task 10: Runtime Verification — Window Behavior, Audio, Persistence, Failure Paths

**Files affected:**
- Modify `gridlock.cpp` / `build-win.bat` only for defects found; verification files in temp directory only.

**Dependencies:** Tasks 7–9.

**Technical implementation details / checks to execute:**
- **Resize / live modal resize:** focus game, resize client window via PowerShell P/Invoke (`MoveWindow`/`SetWindowPos`) to 960×540 and 1400×800; capture screenshots after each; verify responsive redraw and no blank frame/crash. Test resize painting path explicitly by sending `WM_ENTERSIZEMOVE`, calling `MoveWindow`, waiting for timer paints, sending `WM_EXITSIZEMOVE`; verify screenshot updates during the modal state (if true mouse drag cannot be automated, state that and document the message-level test plus code path inspection).
- **Fullscreen:** press `F11` → `GetWindowRect` equals monitor bounds; capture `fullscreen.png`; press `F11` → restored window rect; repeat with `Alt+Enter`; hold/repeat key to verify toggle happens once (window state stable after 1s); verify no beep is not machine-verifiable if audio not audible—report honestly; verify mouse look still captured and centered after toggle. Check borderless `full()` behavior in gameplay click rim.
- **Minimize/restore:** `ShowWindow(hwnd, SW_MINIMIZE)`; verify process alive/responding and CPU use drops (no crash); `ShowWindow(hwnd, SW_RESTORE)`; capture screenshot; confirm gameplay resumes.
- **Focus loss/restore:** start game in PLAY, focus another window (e.g., launch `notepad.exe` or minimize/focus another app); verify game pauses via `away()` (pause menu visible when re-focused) and mouse is released; refocus game; verify Resume works. Test Alt+Tab and `WM_ACTIVATE` path.
- **Close paths:** (a) launch and close during loading → exits cleanly promptly, no hang/crash, no temp save leftovers; (b) in PLAY, `CloseMainWindow`/Alt+F4 first time → game pauses/opens quit confirmation, process stays alive; second close → exits and saves; (c) in TITLE/PAUSE close → exits cleanly (pause menu QUIT/Save-and-Quit path also exits via `front.quit` and calls `leave()`); verify exit code/process gone and `WinWave`/world cleanup does not hang.
- **Audio:** `WAVE_OK` probe already verified device open/refill/stop/no-device/double-stop. In game, launch with output device and verify process stable; check whether audible title ambience/music/UI/vehicle sounds can be observed via actual listening or loopback capture; if neither is possible by the agent, mark audibility **NOT VERIFIED (requires human listening)** while recording what was executed (device open, buffer fill count, no crash). Do not claim music/sfx audibly passed without evidence. No-device/silent fallback is covered by the `WinWave` invalid-device test + code inspection.
- **Persistence (normal):** launch with `APPDATA` redirected to `C:\Users\asus\AppData\Local\Temp\opencode\gridlock-win-verify\appdata` via environment (use `Start-Process` with inherited env in PowerShell). Start NEW GAME, play briefly, pause → QUIT twice (confirm SAVE AND QUIT?). Verify `%APPDATA%\GRIDLOCK 02\save.txt` exists, starts `GRIDLOCK 02 SAVE 1`, contains `jobs`/`cash`/`seconds`, ends `end`; no temp files remain in the folder. Relaunch with same APPDATA; confirm title shows CONTINUE/existing save and resume preserves state (cash/time/options as observable).
- **Persistence edge cases:** with appdata redirected, (a) replace `save.txt` with garbage → launch → verify file moved to `save.bad.txt` (content preserved) and game starts fresh; (b) pre-create `save.bad.txt` with old text, then corrupt save.txt → launch → verify `save.bad.txt` overwritten with corrupt content and game starts; (c) >262144-byte `save.txt` → verify moved to `save.bad.txt`, game starts; (d) save.txt replaced by a directory → launch/close → process does not crash; verify graceful "NOT SAVED"/no-overwrite behavior and no hang; (e) launch with APPDATA path containing non-ASCII (`...\Configuré`) → save is created/read; (f) default `%APPDATA%` resolution: helper probe confirms `winRoamingAppData`/`Saves::folder`; optionally do one real launch/quit only if no existing user save would be overwritten (back up first).
- **Failure paths / resources:** `-DGAME_TEST` compile gate rerun; run `wave_probe` and `fs_probe` again; verify no leftover `gridlock.exe` child processes after tests; check imports via `objdump`.

**Expected outcome:** Window behavior, focus/fullscreen/minimize/close, persistence (including invalid/non-ASCII/oversized paths), and failure/cleanup paths behave correctly and are evidenced.

**Validation command/test:** Execute the PowerShell/P-Invoke checks and probes above; save screenshots and temp save trees under `gridlock-win-verify`; record PASS/FAIL/NOT VERIFIED with exact observed output. Never mark audio audibility or any unexecuted item as passed.

**Completion criteria:** All window/close/persistence checks pass after fixes; audio verification status is reported honestly (device/refill/no-crash/no-device fallback pass; audibility either actually observed or explicitly NOT VERIFIED); no hangs/orphan processes; edge-case saves handled safely.

---

### Task 11: Documentation Updates, macOS Guard Audit, Final Clean Verification, and Report Data

**Files affected:**
- Modify `README.md`; modify `AGENTS.md`; final verification may touch `gridlock.cpp`/`build-win.bat` only for critical fixes found in audit. No changes to design/review/plan docs.

**Dependencies:** Tasks 1–10.

**Technical implementation details:**
- `README.md`: keep macOS section; add **Run it on Windows 11** section with `build-win.bat` / exact `g++` command and `.\gridlock.exe`; list Windows save path `%APPDATA%\GRIDLOCK 02\save.txt`; note no external libraries/assets; control notes as needed.
- `AGENTS.md`: update project description (dual-platform, not macOS-only), build commands for both platforms, Windows architecture notes/gotchas:
  - single TU, platform guards, `platformInit()` + `GAME_TEST`, WGL 4.1 + 84-function loader self-check, GDI+ PARGB/Atlas swizzle/grayscale readback/text outline rules, font aliases, WinMM `WinWave`, wide-path atomic saves, scan-code input, pacing/timeBeginPeriod, static build flags and `objdump` import check, Windows save path, macOS can only be source-inspected on this machine.
  - Preserve existing macOS guidance; remove stale "macOS-only"/"no build system" claims where superseded.
- **macOS guard audit (source-level only; no Mac compiler available):**
  - Inspect `gridlock.cpp` conditional structure (`grep -nE '^#(if|ifdef|ifndef|elif|else|endif)'` in platform regions): Apple headers only under `__APPLE__`, Apple CoreAudio/`AudioUnit` under `__APPLE__`, Apple `Window`/`main()` under `__APPLE__ && !GAME_TEST`, Apple POSIX save body under `__APPLE__`, `platformAllocPages` Apple branch retains mmap. Verify no Windows-only types leak into Apple code and no gameplay/shader/simulation blocks were altered outside the integration points listed in Tasks 1–7. Record any deviations in final report.
  - Confirm `GAME_TEST` guard excludes both window backends/entry points and still supports `-DGAME_TEST` compile gate.
- **Clean final verification:**
  - Remove generated `gridlock.exe`; run `build-win.bat`; capture full compiler/linker output/exit code; run `-DGAME_TEST -c`; run `objdump -p gridlock.exe | grep -E 'Subsystem|DLL Name'`; run startup smoke and close cleanly.
  - Confirm repository files: `gridlock.cpp`, `gridlock.exe`, `build-win.bat`, `README.md`, `AGENTS.md`, `docs/superpowers/specs/...`, `docs/superpowers/reviews/...`, `docs/superpowers/plans/...`, original images; no probe files/temp saves/dlls inside repo.
- **Final engineering report data** (to present in Phase 6): implemented features, files created/modified, exact build command/compiler+linker results, runtime verification results (with PASS/NOT VERIFIED labels), known limitations, outstanding bugs, macOS compatibility assessment (source inspection only, not compiled).

**Expected outcome:** Docs match the working build; platform guards audited; clean build and verification evidence collected; repo contains only expected deliverables.

**Validation command/test:**
- `cmd.exe //c build-win.bat` from clean state → exit 0; `g++ -std=c++17 -O2 -DGAME_TEST -c gridlock.cpp -o "$TEMP/gridlock_test.o"` → exit 0.
- `objdump -p gridlock.exe | grep -E 'Subsystem|DLL Name'` expected as Task 8; `ls -la` / `find . -maxdepth 4 -type f` matches deliverables; `grep -nE 'on this Mac|https?://|vcpkg|cmake' AGENTS.md README.md build-win.bat` has no stale/injected dependency claims.
- Re-run Task 7/9/10 smoke steps after final edit; record results.

**Completion criteria:** README/AGENTS updated and accurate; guard audit notes recorded; final clean build, GAME_TEST compile, import check, launch/close smoke pass; repo clean of temp/probe artifacts; final report facts verified against actual outputs.

---

## Self-Review: Coverage Against Approved Design and Independent Review

**Spec section → task mapping:**
- Design §1 platform guard/source layout → Task 1; §2 windowing/loop/input/fullscreen → Task 7, verified Tasks 9–10; §3 WGL/GL loader → Task 2; §4 GDI+ CG layer → Task 3; §5 font aliases → Task 4; §6 audio → Task 5; §7 filesystem/save/time/mmap → Tasks 1, 4, 6; §8 build/docs → Tasks 8, 11.
- Review critical conditions: G1 `-municode`/static flags → Tasks 1, 7, 8; G2 Atlas readback/swizzle/clear → Tasks 3, 4, 9; G3 grayscale → Tasks 3, 4; G4 SourceCopy clear → Task 3 + Task 9 visuals; G5 `GAME_TEST` init → Tasks 1, 2, 6, 11; G6 WGL sentinel/4.1/visible errors → Tasks 1, 2, 7.
- Review high/medium items: G7 MinGW headers/API/libs/macros → Task 1 + Task 8; G8 CF/CT outlines/cap height/icon exclusion → Task 4; G9 pacing/refresh/timeBeginPeriod → Task 7 + Task 10; G10 lifecycle/resize/close/focus/fullscreen → Task 7 + Task 10; G11 scan-code/labels/mouse/wheel/Alt+Enter/AltGr → Task 7 + Task 9/10; G12 fonts → Task 4; G13 audio lifecycle/no-device → Task 5 + Task 10; G14 saves invariants/platform-neutral note → Tasks 6, 10; G15 mmap/docs path → Tasks 1, 4, 11.
- Review Focus tests: (1) atlas color/clear → Task 3 probe + Task 4 Atlas probe + Task 9 visual; (2) typography → Task 4 probe + Task 9 visual; (3) input/layout/mouse/Alt+Enter → Task 7 implementation + Tasks 9–10; (4) save edge cases → Task 6 probe + Task 10; (5) audio failure/teardown → Task 5 probe + Task 10.

**Interface consistency verified:** `platformInit/Now/SleepUs/Shutdown/AllocPages/FreePages`, `winLoadGL/winCreateGLContext/winDestroyGLContext`, `winCGSwapBGRA/winCGReadGray`, `platformAllocPages/platformFreePages`, `WinWave::{start,stop,live}`, `winWriteFileAtomic/winMoveReplace/winReadSaveFile/winRoamingAppData`, and `Window` method names are used consistently across tasks. No task adds an undefined symbol.

**Dependencies/order verified:** Task 6 is the first compile of the real single translation unit (`-DGAME_TEST -c`) after all non-window platform layers exist; Task 7 produces the first full link/run; Tasks 8–11 compile the real executable after each change. Early probe-backed tasks do not claim a full build.

**Proportion/self-check:** Plan avoids transcribing implementation bodies; it fixes files, interfaces, probe assertions, flags, save invariants, and acceptance criteria. The two known important refinements from Phase 3 probing (`PixelFormat32bppPARGB` vs straight-alpha ARGB; first-full-compile gate) are explicit above.

**No implementation has begun; this plan requires explicit Phase 3 approval before Task 1 starts.**

