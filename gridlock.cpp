// ============================================================================
//  CROSSTOWN '02  -  an open-world driving, stealing and skating game
//
//  Midtown Manhattan in the fall of 2002, a suspension bridge and a piece of New
//  Jersey. Steal any car, ride motorcycles and BMX bikes, skate the old block,
//  wreck soft-body cars, run from the police, or work through twelve jobs.
//
//  Build & run (macOS, nothing to install beyond Apple's compiler):
//
//    clang++ -std=c++17 -O2 gridlock.cpp -o gridlock -framework Cocoa -framework OpenGL -framework CoreText -framework CoreGraphics -framework AudioToolbox
//    ./gridlock
//
//  No external assets or libraries: every street, car, person, sign, sound and
//  song is generated at start-up. The game is one C++ translation unit:
//  gridlock.cpp holds the platform layer and includes the ordered system
//  modules in src/ (01_core_math.inc through 24_game_loop_window.inc).
//  Windowing goes through the Objective-C runtime on macOS and Win32 on Windows.
//  Progress is kept in ~/Library/Application Support/CROSSTOWN 02/save.txt
//
//  CONTROLS (always listed at the bottom of the screen; TAB shows all of them)
//    W A S D / arrows  walk, drive, ride, steer      MOUSE ... look around
//    F ............... get in, steal it, get out     G ....... skateboard on / off
//    SPACE ........... jump, handbrake, ollie, hop   SHIFT ... sprint, manual, wheelie
//    J K L U I O N M . tricks on board, BMX and motorcycle
//    J or left click . punch, swing, fire            Q or right click ... aim
//    1 2 3 4 ......... fists, bat, pistol, SMG       X ....... crouch
//    E ............... talk, buy, answer the phone, grab a bumper on the board
//    Z ............... cinematic replay of the last trick, stunt or crash
//    H horn, siren     B radio, music     V look back     C camera     R back on the wheels
//    M city map        P or ESC pause     CMD F full screen
//
//  GAMEPAD (XInput on Windows, GameController on macOS)
//    left stick / D-pad  move, steer, menus         right stick ....... look around
//    A .................. jump, ollie, handbrake    B ................. talk, buy, answer, confirm
//    X .................. tricks, punch, fire       Y ................. get in or out of a vehicle
//    LB / RB ............ skateboard on/off / replay
//    LT / RT ............ sprint, manual, wheelie / accelerate, push
//    Back ............... city map                  Start ............. pause
//    LS click ........... back on the wheels        RS click .......... camera
//
//  SECTIONS, in this order
//    core math - renderer and shaders - lettering - the map - the world (streets,
//    landmarks, bridge, New Jersey) and its streaming - people - vehicles - sound -
//    crash physics - two-wheelers - crowd - traffic - police - skating - the player -
//    replays - pickups - jobs - screens and saved progress - game loop and window
// ============================================================================

#if defined(_WIN32)
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#ifndef WINVER
#define WINVER 0x0A00
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#endif

#if !defined(__APPLE__) && !defined(_WIN32)
#error "This build targets macOS (Cocoa + OpenGL + Core Audio) or Windows 11 (Win32 + WGL + GDI+ + WinMM)."
#endif

#if defined(__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <AudioToolbox/AudioToolbox.h>
#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <OpenGL/OpenGL.h>
#include <OpenGL/gl3.h>
#include <OpenGL/gl3ext.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <mach/mach_time.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <pwd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlobj.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#include <mmsystem.h>
#undef near
#undef far
#undef small
#undef FAR
#undef NEAR
#undef KP_X
#undef KP_Y
#undef KP_RP
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// ============================================================================
//  PLATFORM RUNTIME HELPERS (shared)
// ============================================================================

static void fatalError(const char *fmt, ...) {
  char b[8192];
  va_list a;
  va_start(a, fmt);
  vsnprintf(b, sizeof b, fmt, a);
  va_end(a);
  fprintf(stderr, "Crosstown '02: %s\n", b);
#ifdef _WIN32
  MessageBoxA(nullptr, b, "Crosstown '02", MB_OK | MB_ICONERROR);
#endif
}

#ifdef _WIN32
static std::once_flag gPlatformOnce;
static std::atomic<bool> gGdiplusStarted{false};
static ULONG_PTR gGdiplusToken = 0;

static void platformInit() {
  std::call_once(gPlatformOnce, [] {
    Gdiplus::GdiplusStartupInput in;
    if (Gdiplus::GdiplusStartup(&gGdiplusToken, &in, nullptr) != Gdiplus::Ok) {
      fatalError("GDI+ could not be initialized.");
      exit(1);
    }
    gGdiplusStarted.store(true);
    timeBeginPeriod(1);
  });
}
static void platformShutdown() {
  if (gGdiplusStarted.exchange(false)) {
    timeEndPeriod(1);
    Gdiplus::GdiplusShutdown(gGdiplusToken);
    gGdiplusToken = 0;
  }
}
static double platformNow() {
  static LARGE_INTEGER f = {};
  if (!f.QuadPart) QueryPerformanceFrequency(&f);
  LARGE_INTEGER c;
  QueryPerformanceCounter(&c);
  return (double)c.QuadPart / (double)f.QuadPart;
}
static void platformSleepUs(long long us) {
  if (us <= 0) return;
  std::this_thread::sleep_for(std::chrono::microseconds(us));
}
static void *platformAllocPages(size_t bytes) { return VirtualAlloc(nullptr, bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE); }
static void platformFreePages(void *p, size_t) { if (p) VirtualFree(p, 0, MEM_RELEASE); }
#else
static void platformInit() {}
static void platformShutdown() {}
static double platformNow() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom) mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}
static void platformSleepUs(long long us) {
  if (us > 0) usleep((useconds_t)us);
}
static void *platformAllocPages(size_t bytes) {
  void *p = mmap(nullptr, bytes, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0);
  return p == MAP_FAILED ? nullptr : p;
}
static void platformFreePages(void *p, size_t bytes) { if (p) munmap(p, bytes); }
#endif

#ifdef _WIN32
// WIN-GL-BEGIN
// GL 1.1 entry points are exported by opengl32.dll but MinGW's glext.h does not typedef them.
typedef void (WINAPI *PFNGLCLEARPROC)(GLbitfield);
typedef void (WINAPI *PFNGLCLEARCOLORPROC)(GLclampf, GLclampf, GLclampf, GLclampf);
typedef void (WINAPI *PFNGLENABLEPROC)(GLenum);
typedef void (WINAPI *PFNGLDISABLEPROC)(GLenum);
typedef void (WINAPI *PFNGLFINISHPROC)(void);
typedef void (WINAPI *PFNGLFLUSHPROC)(void);
typedef void (WINAPI *PFNGLVIEWPORTPROC)(GLint, GLint, GLsizei, GLsizei);
typedef void (WINAPI *PFNGLSCISSORPROC)(GLint, GLint, GLsizei, GLsizei);
typedef void (WINAPI *PFNGLBLENDFUNCPROC)(GLenum, GLenum);
typedef void (WINAPI *PFNGLDEPTHFUNCPROC)(GLenum);
typedef void (WINAPI *PFNGLDEPTHMASKPROC)(GLboolean);
typedef void (WINAPI *PFNGLFRONTFACEPROC)(GLenum);
typedef void (WINAPI *PFNGLDRAWARRAYSPROC)(GLenum, GLint, GLsizei);
typedef void (WINAPI *PFNGLDRAWBUFFERPROC)(GLenum);
typedef void (WINAPI *PFNGLDRAWELEMENTSPROC)(GLenum, GLsizei, GLenum, const void *);
typedef void (WINAPI *PFNGLREADBUFFERPROC)(GLenum);
typedef void (WINAPI *PFNGLPIXELSTOREIPROC)(GLenum, GLint);
typedef void (WINAPI *PFNGLPOLYGONOFFSETPROC)(GLfloat, GLfloat);
typedef void (WINAPI *PFNGLTEXPARAMETERFPROC)(GLenum, GLenum, GLfloat);
typedef void (WINAPI *PFNGLTEXPARAMETERIPROC)(GLenum, GLenum, GLint);
typedef void (WINAPI *PFNGLBINDTEXTUREPROC)(GLenum, GLuint);
typedef void (WINAPI *PFNGLGENTEXTURESPROC)(GLsizei, GLuint *);
typedef void (WINAPI *PFNGLDELETETEXTURESPROC)(GLsizei, const GLuint *);
typedef void (WINAPI *PFNGLTEXIMAGE2DPROC)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *);
typedef void (WINAPI *PFNGLTEXSUBIMAGE2DPROC)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *);
struct WinGL {
  PFNGLACTIVETEXTUREPROC p_glActiveTexture = nullptr;
  PFNGLATTACHSHADERPROC p_glAttachShader = nullptr;
  PFNGLBEGINQUERYPROC p_glBeginQuery = nullptr;
  PFNGLBINDBUFFERPROC p_glBindBuffer = nullptr;
  PFNGLBINDBUFFERBASEPROC p_glBindBufferBase = nullptr;
  PFNGLBINDFRAMEBUFFERPROC p_glBindFramebuffer = nullptr;
  PFNGLBINDRENDERBUFFERPROC p_glBindRenderbuffer = nullptr;
  PFNGLBINDTEXTUREPROC p_glBindTexture = nullptr;
  PFNGLBINDVERTEXARRAYPROC p_glBindVertexArray = nullptr;
  PFNGLBLENDFUNCPROC p_glBlendFunc = nullptr;
  PFNGLBLENDFUNCSEPARATEPROC p_glBlendFuncSeparate = nullptr;
  PFNGLBLITFRAMEBUFFERPROC p_glBlitFramebuffer = nullptr;
  PFNGLBUFFERDATAPROC p_glBufferData = nullptr;
  PFNGLCLEARPROC p_glClear = nullptr;
  PFNGLCLEARCOLORPROC p_glClearColor = nullptr;
  PFNGLCOMPILESHADERPROC p_glCompileShader = nullptr;
  PFNGLCREATEPROGRAMPROC p_glCreateProgram = nullptr;
  PFNGLCREATESHADERPROC p_glCreateShader = nullptr;
  PFNGLDELETEBUFFERSPROC p_glDeleteBuffers = nullptr;
  PFNGLDELETEFRAMEBUFFERSPROC p_glDeleteFramebuffers = nullptr;
  PFNGLDELETERENDERBUFFERSPROC p_glDeleteRenderbuffers = nullptr;
  PFNGLDELETESHADERPROC p_glDeleteShader = nullptr;
  PFNGLDELETETEXTURESPROC p_glDeleteTextures = nullptr;
  PFNGLDELETEVERTEXARRAYSPROC p_glDeleteVertexArrays = nullptr;
  PFNGLDEPTHFUNCPROC p_glDepthFunc = nullptr;
  PFNGLDEPTHMASKPROC p_glDepthMask = nullptr;
  PFNGLDISABLEPROC p_glDisable = nullptr;
  PFNGLDRAWARRAYSPROC p_glDrawArrays = nullptr;
  PFNGLDRAWBUFFERPROC p_glDrawBuffer = nullptr;
  PFNGLDRAWELEMENTSPROC p_glDrawElements = nullptr;
  PFNGLDRAWELEMENTSINSTANCEDPROC p_glDrawElementsInstanced = nullptr;
  PFNGLENABLEPROC p_glEnable = nullptr;
  PFNGLENABLEVERTEXATTRIBARRAYPROC p_glEnableVertexAttribArray = nullptr;
  PFNGLENDQUERYPROC p_glEndQuery = nullptr;
  PFNGLFINISHPROC p_glFinish = nullptr;
  PFNGLFLUSHPROC p_glFlush = nullptr;
  PFNGLFRAMEBUFFERRENDERBUFFERPROC p_glFramebufferRenderbuffer = nullptr;
  PFNGLFRAMEBUFFERTEXTURE2DPROC p_glFramebufferTexture2D = nullptr;
  PFNGLFRAMEBUFFERTEXTURELAYERPROC p_glFramebufferTextureLayer = nullptr;
  PFNGLFRONTFACEPROC p_glFrontFace = nullptr;
  PFNGLGENBUFFERSPROC p_glGenBuffers = nullptr;
  PFNGLGENERATEMIPMAPPROC p_glGenerateMipmap = nullptr;
  PFNGLGENFRAMEBUFFERSPROC p_glGenFramebuffers = nullptr;
  PFNGLGENQUERIESPROC p_glGenQueries = nullptr;
  PFNGLGENRENDERBUFFERSPROC p_glGenRenderbuffers = nullptr;
  PFNGLGENTEXTURESPROC p_glGenTextures = nullptr;
  PFNGLGENVERTEXARRAYSPROC p_glGenVertexArrays = nullptr;
  PFNGLGETPROGRAMINFOLOGPROC p_glGetProgramInfoLog = nullptr;
  PFNGLGETPROGRAMIVPROC p_glGetProgramiv = nullptr;
  PFNGLGETQUERYOBJECTIVPROC p_glGetQueryObjectiv = nullptr;
  PFNGLGETQUERYOBJECTUI64VPROC p_glGetQueryObjectui64v = nullptr;
  PFNGLGETSHADERINFOLOGPROC p_glGetShaderInfoLog = nullptr;
  PFNGLGETSHADERIVPROC p_glGetShaderiv = nullptr;
  PFNGLGETUNIFORMBLOCKINDEXPROC p_glGetUniformBlockIndex = nullptr;
  PFNGLGETUNIFORMLOCATIONPROC p_glGetUniformLocation = nullptr;
  PFNGLLINKPROGRAMPROC p_glLinkProgram = nullptr;
  PFNGLMULTIDRAWARRAYSPROC p_glMultiDrawArrays = nullptr;
  PFNGLPIXELSTOREIPROC p_glPixelStorei = nullptr;
  PFNGLPOLYGONOFFSETPROC p_glPolygonOffset = nullptr;
  PFNGLREADBUFFERPROC p_glReadBuffer = nullptr;
  PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC p_glRenderbufferStorageMultisample = nullptr;
  PFNGLSAMPLEMASKIPROC p_glSampleMaski = nullptr;
  PFNGLSCISSORPROC p_glScissor = nullptr;
  PFNGLSHADERSOURCEPROC p_glShaderSource = nullptr;
  PFNGLTEXIMAGE2DPROC p_glTexImage2D = nullptr;
  PFNGLTEXIMAGE2DMULTISAMPLEPROC p_glTexImage2DMultisample = nullptr;
  PFNGLTEXIMAGE3DPROC p_glTexImage3D = nullptr;
  PFNGLTEXPARAMETERFPROC p_glTexParameterf = nullptr;
  PFNGLTEXPARAMETERIPROC p_glTexParameteri = nullptr;
  PFNGLTEXSUBIMAGE2DPROC p_glTexSubImage2D = nullptr;
  PFNGLTEXSUBIMAGE3DPROC p_glTexSubImage3D = nullptr;
  PFNGLUNIFORM1FPROC p_glUniform1f = nullptr;
  PFNGLUNIFORM1IPROC p_glUniform1i = nullptr;
  PFNGLUNIFORM2FPROC p_glUniform2f = nullptr;
  PFNGLUNIFORM3FPROC p_glUniform3f = nullptr;
  PFNGLUNIFORM4FVPROC p_glUniform4fv = nullptr;
  PFNGLUNIFORMBLOCKBINDINGPROC p_glUniformBlockBinding = nullptr;
  PFNGLUNIFORMMATRIX4FVPROC p_glUniformMatrix4fv = nullptr;
  PFNGLUSEPROGRAMPROC p_glUseProgram = nullptr;
  PFNGLVERTEXATTRIB1FPROC p_glVertexAttrib1f = nullptr;
  PFNGLVERTEXATTRIB4FPROC p_glVertexAttrib4f = nullptr;
  PFNGLVERTEXATTRIBDIVISORPROC p_glVertexAttribDivisor = nullptr;
  PFNGLVERTEXATTRIBPOINTERPROC p_glVertexAttribPointer = nullptr;
  PFNGLVIEWPORTPROC p_glViewport = nullptr;
  std::string missing;
};
static WinGL winGL;

static void *winGLProc(const char *name) {
  void *p = reinterpret_cast<void *>(wglGetProcAddress(name));
  const uintptr_t bad = reinterpret_cast<uintptr_t>(p);
  if (p == nullptr || bad == 1 || bad == 2 || bad == 3 || bad == static_cast<uintptr_t>(-1)) {
    HMODULE gl = GetModuleHandleA("opengl32.dll");
    p = gl ? reinterpret_cast<void *>(GetProcAddress(gl, name)) : nullptr;
  }
  return p;
}

static bool winLoadGL() {
  static bool tried = false, ok = false;
  if (tried) return ok;
  tried = true;
  winGL.missing.clear();
#define WIN_GL_LOAD(fn, type) \
  winGL.p_##fn = reinterpret_cast<type>(winGLProc(#fn)); \
  if (!winGL.p_##fn) { if (!winGL.missing.empty()) winGL.missing += ", "; winGL.missing += #fn; }
  WIN_GL_LOAD(glActiveTexture, PFNGLACTIVETEXTUREPROC);
  WIN_GL_LOAD(glAttachShader, PFNGLATTACHSHADERPROC);
  WIN_GL_LOAD(glBeginQuery, PFNGLBEGINQUERYPROC);
  WIN_GL_LOAD(glBindBuffer, PFNGLBINDBUFFERPROC);
  WIN_GL_LOAD(glBindBufferBase, PFNGLBINDBUFFERBASEPROC);
  WIN_GL_LOAD(glBindFramebuffer, PFNGLBINDFRAMEBUFFERPROC);
  WIN_GL_LOAD(glBindRenderbuffer, PFNGLBINDRENDERBUFFERPROC);
  WIN_GL_LOAD(glBindTexture, PFNGLBINDTEXTUREPROC);
  WIN_GL_LOAD(glBindVertexArray, PFNGLBINDVERTEXARRAYPROC);
  WIN_GL_LOAD(glBlendFunc, PFNGLBLENDFUNCPROC);
  WIN_GL_LOAD(glBlendFuncSeparate, PFNGLBLENDFUNCSEPARATEPROC);
  WIN_GL_LOAD(glBlitFramebuffer, PFNGLBLITFRAMEBUFFERPROC);
  WIN_GL_LOAD(glBufferData, PFNGLBUFFERDATAPROC);
  WIN_GL_LOAD(glClear, PFNGLCLEARPROC);
  WIN_GL_LOAD(glClearColor, PFNGLCLEARCOLORPROC);
  WIN_GL_LOAD(glCompileShader, PFNGLCOMPILESHADERPROC);
  WIN_GL_LOAD(glCreateProgram, PFNGLCREATEPROGRAMPROC);
  WIN_GL_LOAD(glCreateShader, PFNGLCREATESHADERPROC);
  WIN_GL_LOAD(glDeleteBuffers, PFNGLDELETEBUFFERSPROC);
  WIN_GL_LOAD(glDeleteFramebuffers, PFNGLDELETEFRAMEBUFFERSPROC);
  WIN_GL_LOAD(glDeleteRenderbuffers, PFNGLDELETERENDERBUFFERSPROC);
  WIN_GL_LOAD(glDeleteShader, PFNGLDELETESHADERPROC);
  WIN_GL_LOAD(glDeleteTextures, PFNGLDELETETEXTURESPROC);
  WIN_GL_LOAD(glDeleteVertexArrays, PFNGLDELETEVERTEXARRAYSPROC);
  WIN_GL_LOAD(glDepthFunc, PFNGLDEPTHFUNCPROC);
  WIN_GL_LOAD(glDepthMask, PFNGLDEPTHMASKPROC);
  WIN_GL_LOAD(glDisable, PFNGLDISABLEPROC);
  WIN_GL_LOAD(glDrawArrays, PFNGLDRAWARRAYSPROC);
  WIN_GL_LOAD(glDrawBuffer, PFNGLDRAWBUFFERPROC);
  WIN_GL_LOAD(glDrawElements, PFNGLDRAWELEMENTSPROC);
  WIN_GL_LOAD(glDrawElementsInstanced, PFNGLDRAWELEMENTSINSTANCEDPROC);
  WIN_GL_LOAD(glEnable, PFNGLENABLEPROC);
  WIN_GL_LOAD(glEnableVertexAttribArray, PFNGLENABLEVERTEXATTRIBARRAYPROC);
  WIN_GL_LOAD(glEndQuery, PFNGLENDQUERYPROC);
  WIN_GL_LOAD(glFinish, PFNGLFINISHPROC);
  WIN_GL_LOAD(glFlush, PFNGLFLUSHPROC);
  WIN_GL_LOAD(glFramebufferRenderbuffer, PFNGLFRAMEBUFFERRENDERBUFFERPROC);
  WIN_GL_LOAD(glFramebufferTexture2D, PFNGLFRAMEBUFFERTEXTURE2DPROC);
  WIN_GL_LOAD(glFramebufferTextureLayer, PFNGLFRAMEBUFFERTEXTURELAYERPROC);
  WIN_GL_LOAD(glFrontFace, PFNGLFRONTFACEPROC);
  WIN_GL_LOAD(glGenBuffers, PFNGLGENBUFFERSPROC);
  WIN_GL_LOAD(glGenerateMipmap, PFNGLGENERATEMIPMAPPROC);
  WIN_GL_LOAD(glGenFramebuffers, PFNGLGENFRAMEBUFFERSPROC);
  WIN_GL_LOAD(glGenQueries, PFNGLGENQUERIESPROC);
  WIN_GL_LOAD(glGenRenderbuffers, PFNGLGENRENDERBUFFERSPROC);
  WIN_GL_LOAD(glGenTextures, PFNGLGENTEXTURESPROC);
  WIN_GL_LOAD(glGenVertexArrays, PFNGLGENVERTEXARRAYSPROC);
  WIN_GL_LOAD(glGetProgramInfoLog, PFNGLGETPROGRAMINFOLOGPROC);
  WIN_GL_LOAD(glGetProgramiv, PFNGLGETPROGRAMIVPROC);
  WIN_GL_LOAD(glGetQueryObjectiv, PFNGLGETQUERYOBJECTIVPROC);
  WIN_GL_LOAD(glGetQueryObjectui64v, PFNGLGETQUERYOBJECTUI64VPROC);
  WIN_GL_LOAD(glGetShaderInfoLog, PFNGLGETSHADERINFOLOGPROC);
  WIN_GL_LOAD(glGetShaderiv, PFNGLGETSHADERIVPROC);
  WIN_GL_LOAD(glGetUniformBlockIndex, PFNGLGETUNIFORMBLOCKINDEXPROC);
  WIN_GL_LOAD(glGetUniformLocation, PFNGLGETUNIFORMLOCATIONPROC);
  WIN_GL_LOAD(glLinkProgram, PFNGLLINKPROGRAMPROC);
  WIN_GL_LOAD(glMultiDrawArrays, PFNGLMULTIDRAWARRAYSPROC);
  WIN_GL_LOAD(glPixelStorei, PFNGLPIXELSTOREIPROC);
  WIN_GL_LOAD(glPolygonOffset, PFNGLPOLYGONOFFSETPROC);
  WIN_GL_LOAD(glReadBuffer, PFNGLREADBUFFERPROC);
  WIN_GL_LOAD(glRenderbufferStorageMultisample, PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC);
  WIN_GL_LOAD(glSampleMaski, PFNGLSAMPLEMASKIPROC);
  WIN_GL_LOAD(glScissor, PFNGLSCISSORPROC);
  WIN_GL_LOAD(glShaderSource, PFNGLSHADERSOURCEPROC);
  WIN_GL_LOAD(glTexImage2D, PFNGLTEXIMAGE2DPROC);
  WIN_GL_LOAD(glTexImage2DMultisample, PFNGLTEXIMAGE2DMULTISAMPLEPROC);
  WIN_GL_LOAD(glTexImage3D, PFNGLTEXIMAGE3DPROC);
  WIN_GL_LOAD(glTexParameterf, PFNGLTEXPARAMETERFPROC);
  WIN_GL_LOAD(glTexParameteri, PFNGLTEXPARAMETERIPROC);
  WIN_GL_LOAD(glTexSubImage2D, PFNGLTEXSUBIMAGE2DPROC);
  WIN_GL_LOAD(glTexSubImage3D, PFNGLTEXSUBIMAGE3DPROC);
  WIN_GL_LOAD(glUniform1f, PFNGLUNIFORM1FPROC);
  WIN_GL_LOAD(glUniform1i, PFNGLUNIFORM1IPROC);
  WIN_GL_LOAD(glUniform2f, PFNGLUNIFORM2FPROC);
  WIN_GL_LOAD(glUniform3f, PFNGLUNIFORM3FPROC);
  WIN_GL_LOAD(glUniform4fv, PFNGLUNIFORM4FVPROC);
  WIN_GL_LOAD(glUniformBlockBinding, PFNGLUNIFORMBLOCKBINDINGPROC);
  WIN_GL_LOAD(glUniformMatrix4fv, PFNGLUNIFORMMATRIX4FVPROC);
  WIN_GL_LOAD(glUseProgram, PFNGLUSEPROGRAMPROC);
  WIN_GL_LOAD(glVertexAttrib1f, PFNGLVERTEXATTRIB1FPROC);
  WIN_GL_LOAD(glVertexAttrib4f, PFNGLVERTEXATTRIB4FPROC);
  WIN_GL_LOAD(glVertexAttribDivisor, PFNGLVERTEXATTRIBDIVISORPROC);
  WIN_GL_LOAD(glVertexAttribPointer, PFNGLVERTEXATTRIBPOINTERPROC);
  WIN_GL_LOAD(glViewport, PFNGLVIEWPORTPROC);
#undef WIN_GL_LOAD
  ok = winGL.missing.empty();
  return ok;
}

struct WinGLBootstrap {
  std::string name;
  void *p = nullptr;
  explicit WinGLBootstrap(const char *n) : name(n), p(winGLProc(n)) {}
  operator void *() const { return p; }
};

static bool winCreateGLContext(HWND hwnd, HDC &dc, HGLRC &hrc, std::string &error) {
  dc = nullptr;
  hrc = nullptr;
  error.clear();
  dc = GetDC(hwnd);
  if (!dc) { error = "Could not get the window device context."; return false; }
  PIXELFORMATDESCRIPTOR pfd = {};
  pfd.nSize = sizeof pfd;
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 24;
  pfd.cStencilBits = 8;
  int pf = ChoosePixelFormat(dc, &pfd);
  if (!pf || !SetPixelFormat(dc, pf, &pfd)) {
    error = "Could not select an OpenGL pixel format.";
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  HGLRC legacy = wglCreateContext(dc);
  if (!legacy || !wglMakeCurrent(dc, legacy)) {
    error = "Could not create a legacy WGL context for bootstrap.";
    if (legacy) wglDeleteContext(legacy);
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  WinGLBootstrap create("wglCreateContextAttribsARB");
  WinGLBootstrap swapInterval("wglSwapIntervalEXT");
  if (!create.p) {
    error = "wglCreateContextAttribsARB is not available (OpenGL 4.1 is required).";
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(legacy);
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  const int attribs[] = {WGL_CONTEXT_MAJOR_VERSION_ARB, 4,
                         WGL_CONTEXT_MINOR_VERSION_ARB, 1,
                         WGL_CONTEXT_PROFILE_MASK_ARB, WGL_CONTEXT_CORE_PROFILE_BIT_ARB,
                         0};
  auto fn = reinterpret_cast<HGLRC(WINAPI *)(HDC, HGLRC, const int *)>(create.p);
  hrc = fn(dc, nullptr, attribs);
  if (!hrc) {
    error = "OpenGL 4.1 core could not be created.";
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(legacy);
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  wglMakeCurrent(nullptr, nullptr);
  wglDeleteContext(legacy);
  if (!wglMakeCurrent(dc, hrc)) {
    error = "Could not make the OpenGL 4.1 context current.";
    wglDeleteContext(hrc);
    hrc = nullptr;
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  if (swapInterval.p) {
    auto swap = reinterpret_cast<BOOL(WINAPI *)(int)>(swapInterval.p);
    swap(1);
  }
  if (!winLoadGL()) {
    error = "Missing OpenGL 4.1 functions: " + winGL.missing;
    wglMakeCurrent(nullptr, nullptr);
    wglDeleteContext(hrc);
    hrc = nullptr;
    ReleaseDC(hwnd, dc);
    dc = nullptr;
    return false;
  }
  return true;
}

static void winDestroyGLContext(HWND hwnd, HDC dc, HGLRC hrc) {
  wglMakeCurrent(nullptr, nullptr);
  if (hrc) wglDeleteContext(hrc);
  if (dc && hwnd) ReleaseDC(hwnd, dc);
}
// WIN-GL-END
#define glActiveTexture winGL.p_glActiveTexture
#define glAttachShader winGL.p_glAttachShader
#define glBeginQuery winGL.p_glBeginQuery
#define glBindBuffer winGL.p_glBindBuffer
#define glBindBufferBase winGL.p_glBindBufferBase
#define glBindFramebuffer winGL.p_glBindFramebuffer
#define glBindRenderbuffer winGL.p_glBindRenderbuffer
#define glBindTexture winGL.p_glBindTexture
#define glBindVertexArray winGL.p_glBindVertexArray
#define glBlendFunc winGL.p_glBlendFunc
#define glBlendFuncSeparate winGL.p_glBlendFuncSeparate
#define glBlitFramebuffer winGL.p_glBlitFramebuffer
#define glBufferData winGL.p_glBufferData
#define glClear winGL.p_glClear
#define glClearColor winGL.p_glClearColor
#define glCompileShader winGL.p_glCompileShader
#define glCreateProgram winGL.p_glCreateProgram
#define glCreateShader winGL.p_glCreateShader
#define glDeleteBuffers winGL.p_glDeleteBuffers
#define glDeleteFramebuffers winGL.p_glDeleteFramebuffers
#define glDeleteRenderbuffers winGL.p_glDeleteRenderbuffers
#define glDeleteShader winGL.p_glDeleteShader
#define glDeleteTextures winGL.p_glDeleteTextures
#define glDeleteVertexArrays winGL.p_glDeleteVertexArrays
#define glDepthFunc winGL.p_glDepthFunc
#define glDepthMask winGL.p_glDepthMask
#define glDisable winGL.p_glDisable
#define glDrawArrays winGL.p_glDrawArrays
#define glDrawBuffer winGL.p_glDrawBuffer
#define glDrawElements winGL.p_glDrawElements
#define glDrawElementsInstanced winGL.p_glDrawElementsInstanced
#define glEnable winGL.p_glEnable
#define glEnableVertexAttribArray winGL.p_glEnableVertexAttribArray
#define glEndQuery winGL.p_glEndQuery
#define glFinish winGL.p_glFinish
#define glFlush winGL.p_glFlush
#define glFramebufferRenderbuffer winGL.p_glFramebufferRenderbuffer
#define glFramebufferTexture2D winGL.p_glFramebufferTexture2D
#define glFramebufferTextureLayer winGL.p_glFramebufferTextureLayer
#define glFrontFace winGL.p_glFrontFace
#define glGenBuffers winGL.p_glGenBuffers
#define glGenerateMipmap winGL.p_glGenerateMipmap
#define glGenFramebuffers winGL.p_glGenFramebuffers
#define glGenQueries winGL.p_glGenQueries
#define glGenRenderbuffers winGL.p_glGenRenderbuffers
#define glGenTextures winGL.p_glGenTextures
#define glGenVertexArrays winGL.p_glGenVertexArrays
#define glGetProgramInfoLog winGL.p_glGetProgramInfoLog
#define glGetProgramiv winGL.p_glGetProgramiv
#define glGetQueryObjectiv winGL.p_glGetQueryObjectiv
#define glGetQueryObjectui64v winGL.p_glGetQueryObjectui64v
#define glGetShaderInfoLog winGL.p_glGetShaderInfoLog
#define glGetShaderiv winGL.p_glGetShaderiv
#define glGetUniformBlockIndex winGL.p_glGetUniformBlockIndex
#define glGetUniformLocation winGL.p_glGetUniformLocation
#define glLinkProgram winGL.p_glLinkProgram
#define glMultiDrawArrays winGL.p_glMultiDrawArrays
#define glPixelStorei winGL.p_glPixelStorei
#define glPolygonOffset winGL.p_glPolygonOffset
#define glReadBuffer winGL.p_glReadBuffer
#define glRenderbufferStorageMultisample winGL.p_glRenderbufferStorageMultisample
#define glSampleMaski winGL.p_glSampleMaski
#define glScissor winGL.p_glScissor
#define glShaderSource winGL.p_glShaderSource
#define glTexImage2D winGL.p_glTexImage2D
#define glTexImage2DMultisample winGL.p_glTexImage2DMultisample
#define glTexImage3D winGL.p_glTexImage3D
#define glTexParameterf winGL.p_glTexParameterf
#define glTexParameteri winGL.p_glTexParameteri
#define glTexSubImage2D winGL.p_glTexSubImage2D
#define glTexSubImage3D winGL.p_glTexSubImage3D
#define glUniform1f winGL.p_glUniform1f
#define glUniform1i winGL.p_glUniform1i
#define glUniform2f winGL.p_glUniform2f
#define glUniform3f winGL.p_glUniform3f
#define glUniform4fv winGL.p_glUniform4fv
#define glUniformBlockBinding winGL.p_glUniformBlockBinding
#define glUniformMatrix4fv winGL.p_glUniformMatrix4fv
#define glUseProgram winGL.p_glUseProgram
#define glVertexAttrib1f winGL.p_glVertexAttrib1f
#define glVertexAttrib4f winGL.p_glVertexAttrib4f
#define glVertexAttribDivisor winGL.p_glVertexAttribDivisor
#define glVertexAttribPointer winGL.p_glVertexAttribPointer
#define glViewport winGL.p_glViewport
#endif


#ifdef _WIN32
// WIN-CG-BEGIN
struct CGPoint { float x = 0, y = 0; };
struct CGSize { float width = 0, height = 0; };
struct CGRect { CGPoint origin; CGSize size; };
static CGRect CGRectMake(float x, float y, float w, float h) { return CGRect{{x, y}, {w, h}}; }
static CGSize CGSizeMake(float w, float h) { return CGSize{w, h}; }
struct CGColorSpace { bool gray = false; };
typedef CGColorSpace *CGColorSpaceRef;
struct CGContext;
typedef CGContext *CGContextRef;
static const int kCGImageAlphaNone = 0, kCGImageAlphaPremultipliedLast = 1;
static const int kCGBlendModeNormal = 0, kCGBlendModeClear = 1;
static const int kCGLineCapButt = 0, kCGLineCapRound = 1, kCGLineCapSquare = 2;
static const int kCGLineJoinMiter = 0, kCGLineJoinRound = 1, kCGLineJoinBevel = 2;
static const int kCGTextFill = 0, kCGTextStroke = 1, kCGTextFillStroke = 2;
struct CGAffineTransform { float a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0; };
static const CGAffineTransform CGAffineTransformIdentity = {1, 0, 0, 1, 0, 0};

struct CGContext {
  int w = 0, h = 0;
  bool gray = false;
  Gdiplus::Bitmap *bmp = nullptr;
  Gdiplus::Graphics *g = nullptr;
  std::vector<uint8_t> owned;
  bool ownsData = false;
  struct State {
    Gdiplus::GraphicsState gdpi = 0;
    float fr = 0, fg = 0, fb = 0, fa = 1, sr = 0, sg = 0, sb = 0, sa = 1;
    float lw = 1;
    int cap = kCGLineCapButt, join = kCGLineJoinMiter, blend = kCGBlendModeNormal;
    int textMode = kCGTextFill;
    CGPoint textPos{0, 0};
    CGAffineTransform textMat = CGAffineTransformIdentity;
  };
  std::vector<State> stack;
  float fr = 0, fg = 0, fb = 0, fa = 1, sr = 0, sg = 0, sb = 0, sa = 1;
  float lw = 1;
  int cap = kCGLineCapButt, join = kCGLineJoinMiter, blend = kCGBlendModeNormal;
  int textMode = kCGTextFill;
  CGPoint textPos{0, 0};
  CGAffineTransform textMat = CGAffineTransformIdentity;
  Gdiplus::GraphicsPath path;
  bool pathActive = false, figureEmpty = true;
  CGPoint lastPt{0, 0};
  ~CGContext() {
    delete g;
    delete bmp;
  }
};

static CGColorSpaceRef CGColorSpaceCreateDeviceRGB() { CGColorSpace *c = new CGColorSpace(); c->gray = false; return c; }
static CGColorSpaceRef CGColorSpaceCreateDeviceGray() { CGColorSpace *c = new CGColorSpace(); c->gray = true; return c; }
static void CGColorSpaceRelease(CGColorSpaceRef c) { delete c; }

static Gdiplus::Color cgColor(float r, float g, float b, float a) {
  auto q = [](float v) { return (BYTE)((v < 0 ? 0 : v > 1 ? 1 : v) * 255.f + .5f); };
  return Gdiplus::Color(q(a), q(r), q(g), q(b));
}

static CGContextRef CGBitmapContextCreate(void *data, int w, int h, int bpc, int stride, CGColorSpaceRef cs, int alpha) {
  if (w <= 0 || h <= 0 || bpc != 8) return nullptr;
  const bool isGray = (alpha == kCGImageAlphaNone) || (cs && cs->gray);
  if (!isGray && stride < w * 4) return nullptr;
  CGContext *c = new CGContext();
  c->w = w;
  c->h = h;
  c->gray = isGray;
  try {
    if (c->gray) {
      c->owned.assign((size_t)w * h * 4, 0);
      c->ownsData = true;
      c->bmp = new Gdiplus::Bitmap(w, h, w * 4, PixelFormat32bppPARGB, c->owned.data());
    } else if (!data) {
      c->owned.assign((size_t)stride * h, 0);
      c->ownsData = true;
      c->bmp = new Gdiplus::Bitmap(w, h, stride, PixelFormat32bppPARGB, c->owned.data());
    } else {
      c->bmp = new Gdiplus::Bitmap(w, h, stride, PixelFormat32bppPARGB, (BYTE *)data);
    }
    if (!c->bmp || c->bmp->GetLastStatus() != Gdiplus::Ok) {
      delete c;
      return nullptr;
    }
    c->g = new Gdiplus::Graphics(c->bmp);
    if (!c->g || c->g->GetLastStatus() != Gdiplus::Ok) {
      delete c;
      return nullptr;
    }
    c->g->SetPageUnit(Gdiplus::UnitPixel);
    c->g->SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    c->g->SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    c->g->SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    Gdiplus::Matrix base(1, 0, 0, -1, 0, (Gdiplus::REAL)h);
    c->g->SetTransform(&base);
  } catch (...) {
    delete c;
    return nullptr;
  }
  return c;
}

static void CGContextRelease(CGContextRef c) {
  if (!c) return;
  if (c->g) c->g->Flush(Gdiplus::FlushIntentionSync);
  delete c;
}

static void winCGSwapBGRA(uint8_t *buf, size_t pixels) {
  if (!buf) return;
  for (size_t i = 0; i < pixels; i++) std::swap(buf[i * 4], buf[i * 4 + 2]);
}

static void winCGReadGray(CGContextRef c, uint8_t *dst) {
  if (!c || !c->gray || !dst || c->owned.empty()) return;
  const size_t n = (size_t)c->w * c->h;
  for (size_t i = 0; i < n; i++) dst[i] = c->owned[i * 4 + 2];
}

static void CGContextSaveGState(CGContextRef c) {
  if (!c) return;
  CGContext::State st;
  st.gdpi = c->g->Save();
  st.fr = c->fr; st.fg = c->fg; st.fb = c->fb; st.fa = c->fa;
  st.sr = c->sr; st.sg = c->sg; st.sb = c->sb; st.sa = c->sa;
  st.lw = c->lw; st.cap = c->cap; st.join = c->join; st.blend = c->blend;
  st.textMode = c->textMode; st.textPos = c->textPos; st.textMat = c->textMat;
  c->stack.push_back(st);
}
static void CGContextRestoreGState(CGContextRef c) {
  if (!c || c->stack.empty()) return;
  CGContext::State st = c->stack.back();
  c->stack.pop_back();
  c->g->Restore(st.gdpi);
  c->fr = st.fr; c->fg = st.fg; c->fb = st.fb; c->fa = st.fa;
  c->sr = st.sr; c->sg = st.sg; c->sb = st.sb; c->sa = st.sa;
  c->lw = st.lw; c->cap = st.cap; c->join = st.join; c->blend = st.blend;
  c->textMode = st.textMode; c->textPos = st.textPos; c->textMat = st.textMat;
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
}

static void CGContextTranslateCTM(CGContextRef c, float x, float y) {
  if (c) c->g->TranslateTransform(x, y, Gdiplus::MatrixOrderAppend);
}
static void CGContextRotateCTM(CGContextRef c, float rad) {
  if (c) c->g->RotateTransform(rad * 180.f / 3.14159265358979f, Gdiplus::MatrixOrderAppend);
}
static void CGContextScaleCTM(CGContextRef c, float x, float y) {
  if (c) c->g->ScaleTransform(x, y, Gdiplus::MatrixOrderAppend);
}

static void CGContextClipToRect(CGContextRef c, CGRect r) {
  if (!c) return;
  const float x0 = std::min(r.origin.x, r.origin.x + r.size.width), x1 = std::max(r.origin.x, r.origin.x + r.size.width);
  const float y0 = std::min(r.origin.y, r.origin.y + r.size.height), y1 = std::max(r.origin.y, r.origin.y + r.size.height);
  Gdiplus::Matrix wm;
  c->g->GetTransform(&wm);
  Gdiplus::PointF pts[4] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
  wm.TransformPoints(pts, 4);
  Gdiplus::GraphicsPath clip;
  clip.AddPolygon(pts, 4);
  Gdiplus::Matrix id;
  c->g->SetTransform(&id);
  c->g->SetClip(&clip, Gdiplus::CombineModeIntersect);
  c->g->SetTransform(&wm);
}

static void CGContextSetRGBFillColor(CGContextRef c, float r, float g, float b, float a) {
  if (c) { c->fr = r; c->fg = g; c->fb = b; c->fa = a; }
}
static void CGContextSetRGBStrokeColor(CGContextRef c, float r, float g, float b, float a) {
  if (c) { c->sr = r; c->sg = g; c->sb = b; c->sa = a; }
}
static void CGContextSetGrayFillColor(CGContextRef c, float gray, float a) {
  if (c) { c->fr = c->fg = c->fb = gray; c->fa = a; }
}
static void CGContextSetLineWidth(CGContextRef c, float w) { if (c) c->lw = std::max(.01f, w); }
static void CGContextSetLineCap(CGContextRef c, int cap) { if (c) c->cap = cap; }
static void CGContextSetLineJoin(CGContextRef c, int join) { if (c) c->join = join; }
static void CGContextSetBlendMode(CGContextRef c, int mode) { if (c) c->blend = mode; }
static void CGContextSetTextDrawingMode(CGContextRef c, int mode) { if (c) c->textMode = mode; }
static void CGContextSetTextPosition(CGContextRef c, float x, float y) { if (c) c->textPos = {x, y}; }
static void CGContextSetTextMatrix(CGContextRef c, CGAffineTransform m) { if (c) c->textMat = m; }

static Gdiplus::LineCap cgLineCap(int cap) {
  return cap == kCGLineCapRound ? Gdiplus::LineCapRound : cap == kCGLineCapSquare ? Gdiplus::LineCapSquare : Gdiplus::LineCapFlat;
}
static Gdiplus::LineJoin cgLineJoin(int join) {
  return join == kCGLineJoinRound ? Gdiplus::LineJoinRound : join == kCGLineJoinBevel ? Gdiplus::LineJoinBevel : Gdiplus::LineJoinMiter;
}
static void cgPenCap(Gdiplus::Pen &pen, int cap) {
  Gdiplus::LineCap c = cgLineCap(cap);
  pen.SetStartCap(c);
  pen.SetEndCap(c);
}

static void CGContextFillRect(CGContextRef c, CGRect r) {
  if (!c) return;
  const bool clear = c->blend == kCGBlendModeClear;
  Gdiplus::SolidBrush br(clear ? Gdiplus::Color(0, 0, 0, 0) : cgColor(c->fr, c->fg, c->fb, c->fa));
  c->g->SetCompositingMode(clear ? Gdiplus::CompositingModeSourceCopy : Gdiplus::CompositingModeSourceOver);
  c->g->FillRectangle(&br, r.origin.x, r.origin.y, r.size.width, r.size.height);
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
}
static void CGContextStrokeRect(CGContextRef c, CGRect r) {
  if (!c) return;
  Gdiplus::Pen pen(cgColor(c->sr, c->sg, c->sb, c->sa), c->lw);
  cgPenCap(pen, c->cap);
  pen.SetLineJoin(cgLineJoin(c->join));
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
  c->g->DrawRectangle(&pen, r.origin.x, r.origin.y, r.size.width, r.size.height);
}
static void CGContextFillEllipseInRect(CGContextRef c, CGRect r) {
  if (!c) return;
  Gdiplus::SolidBrush br(cgColor(c->fr, c->fg, c->fb, c->fa));
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
  c->g->FillEllipse(&br, r.origin.x, r.origin.y, r.size.width, r.size.height);
}
static void CGContextStrokeEllipseInRect(CGContextRef c, CGRect r) {
  if (!c) return;
  Gdiplus::Pen pen(cgColor(c->sr, c->sg, c->sb, c->sa), c->lw);
  cgPenCap(pen, c->cap);
  pen.SetLineJoin(cgLineJoin(c->join));
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
  c->g->DrawEllipse(&pen, r.origin.x, r.origin.y, r.size.width, r.size.height);
}
static void CGContextClearRect(CGContextRef c, CGRect r) {
  if (!c) return;
  Gdiplus::SolidBrush br(Gdiplus::Color(0, 0, 0, 0));
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
  c->g->FillRectangle(&br, r.origin.x, r.origin.y, r.size.width, r.size.height);
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
}

static void cgBeginFigure(CGContextRef c) {
  if (!c->pathActive) { c->path.Reset(); c->pathActive = true; c->figureEmpty = true; }
  if (c->figureEmpty) { c->path.StartFigure(); c->figureEmpty = false; }
}
static void CGContextMoveToPoint(CGContextRef c, float x, float y) {
  if (!c) return;
  if (!c->pathActive) { c->path.Reset(); c->pathActive = true; }
  else if (!c->figureEmpty) c->path.StartFigure();
  c->figureEmpty = true;
  c->lastPt = {x, y};
}
static void CGContextAddLineToPoint(CGContextRef c, float x, float y) {
  if (!c) return;
  cgBeginFigure(c);
  c->path.AddLine(c->lastPt.x, c->lastPt.y, x, y);
  c->lastPt = {x, y};
}
static void CGContextAddQuadCurveToPoint(CGContextRef c, float cx, float cy, float x, float y) {
  if (!c) return;
  cgBeginFigure(c);
  const float p0x = c->lastPt.x, p0y = c->lastPt.y;
  const float c1x = p0x + 2.f / 3.f * (cx - p0x), c1y = p0y + 2.f / 3.f * (cy - p0y);
  const float c2x = x + 2.f / 3.f * (cx - x), c2y = y + 2.f / 3.f * (cy - y);
  c->path.AddBezier(p0x, p0y, c1x, c1y, c2x, c2y, x, y);
  c->lastPt = {x, y};
}
static void CGContextClosePath(CGContextRef c) {
  if (!c || !c->pathActive) return;
  c->path.CloseFigure();
  c->figureEmpty = true;
}
static void CGContextFillPath(CGContextRef c) {
  if (!c) return;
  if (c->pathActive && c->path.GetPointCount() > 0) {
    Gdiplus::SolidBrush br(cgColor(c->fr, c->fg, c->fb, c->fa));
    c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    c->g->FillPath(&br, &c->path);
  }
  c->path.Reset(); c->pathActive = false; c->figureEmpty = true;
}
static void CGContextStrokePath(CGContextRef c) {
  if (!c) return;
  if (c->pathActive && c->path.GetPointCount() > 0) {
    Gdiplus::Pen pen(cgColor(c->sr, c->sg, c->sb, c->sa), c->lw);
    cgPenCap(pen, c->cap);
    pen.SetLineJoin(cgLineJoin(c->join));
    c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    c->g->DrawPath(&pen, &c->path);
  }
  c->path.Reset(); c->pathActive = false; c->figureEmpty = true;
}
// WIN-CG-END
#endif

#ifdef _WIN32
// WIN-TEXT-BEGIN
struct CFBase {
  virtual ~CFBase() {}
};
typedef void *CFTypeRef;
typedef CFTypeRef CFStringRef;
typedef CFTypeRef CFDictionaryRef;
typedef CFTypeRef CFAttributedStringRef;
typedef CFTypeRef CTFontRef;
typedef CFTypeRef CTLineRef;
typedef uint16_t UniChar;
typedef uint16_t CGGlyph;
static const uint32_t kCFStringEncodingUTF8 = 0x08000100;
static const void *const kCFBooleanTrue = reinterpret_cast<const void *>(1);
static const int kCFTypeDictionaryKeyCallBacks = 0, kCFTypeDictionaryValueCallBacks = 0;
static const char *const kCTFontAttributeName = "CTFont";
static const char *const kCTForegroundColorFromContextAttributeName = "CTForegroundColorFromContext";
static const int kCTFontOrientationHorizontal = 0;

struct CFStr : CFBase {
  std::string s;
  explicit CFStr(const char *p) : s(p ? p : "") {}
};
struct CFDict : CFBase {
  const void *font = nullptr;
};
struct WinFontFace {
  std::wstring family;
  bool bold = false;
};
struct CTFontData : CFBase {
  std::wstring family;
  bool bold = false;
  float size = 24;
  std::string src;
};
struct CFAttr : CFBase {
  std::string s;
  CTFontData *font = nullptr;
};
struct CTLineData : CFBase {
  std::string s;
  std::wstring family;
  bool bold = false;
  float size = 24;
};

static std::wstring winWiden(const std::string &s) {
  if (s.empty()) return std::wstring();
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
  if (n <= 0) {
    std::wstring w;
    for (unsigned char c : s) w.push_back(c);
    return w;
  }
  std::wstring w((size_t)n, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
  return w;
}

static bool winPickFace(std::initializer_list<std::pair<const wchar_t *, bool>> list, WinFontFace &out) {
  for (const auto &c : list) {
    Gdiplus::FontFamily ff(c.first);
    if (ff.GetLastStatus() == Gdiplus::Ok) {
      out.family = c.first;
      out.bold = c.second;
      return true;
    }
  }
  out.family = L"Arial";
  out.bold = false;
  return false;
}

static WinFontFace winResolveFace(const std::string &src) {
  static std::mutex mx;
  static std::vector<std::pair<std::string, WinFontFace>> cache;
  {
    std::lock_guard<std::mutex> lk(mx);
    for (const auto &q : cache)
      if (q.first == src) return q.second;
  }
  WinFontFace f;
  if (src == "HelveticaNeue-CondensedBlack") winPickFace({{L"Arial Black", false}, {L"Arial", true}, {L"Arial", false}}, f);
  else if (src == "HelveticaNeue-CondensedBold") winPickFace({{L"Arial Narrow", true}, {L"Arial", true}}, f);
  else if (src == "Helvetica-Bold") winPickFace({{L"Arial", true}, {L"Arial", false}}, f);
  else if (src == "MarkerFelt-Wide") winPickFace({{L"Segoe Print", true}, {L"Comic Sans MS", true}, {L"Segoe Print", false}}, f);
  else if (src == "Impact") winPickFace({{L"Impact", false}, {L"Arial Black", false}}, f);
  else if (src == "Futura-CondensedExtraBold") winPickFace({{L"Arial Narrow", true}, {L"Impact", false}, {L"Arial Black", false}}, f);
  else if (src == "Copperplate-Bold") winPickFace({{L"Georgia", true}, {L"Times New Roman", true}, {L"Georgia", false}}, f);
  else if (src == "BrushScriptMT") winPickFace({{L"Brush Script MT", false}, {L"Segoe Script", false}, {L"Segoe Print", false}}, f);
  else if (src == "Rockwell-Bold") winPickFace({{L"Rockwell", true}, {L"Georgia", true}, {L"Times New Roman", true}}, f);
  else if (src == "Chalkduster") winPickFace({{L"Ink Free", false}, {L"Segoe Print", false}, {L"Comic Sans MS", false}}, f);
  else if (src == "Menlo-Bold") winPickFace({{L"Consolas", true}, {L"Lucida Console", false}, {L"Courier New", true}}, f);
  else if (src == "DINCondensed-Bold") winPickFace({{L"Arial Narrow", true}, {L"Impact", false}, {L"Arial", true}}, f);
  else winPickFace({{L"Arial", false}, {L"Segoe UI", false}}, f);
  {
    std::lock_guard<std::mutex> lk(mx);
    cache.push_back({src, f});
  }
  return f;
}

static bool winBuildPath(const std::wstring &family, bool bold, float size, const std::wstring &text, Gdiplus::GraphicsPath &path) {
  Gdiplus::FontFamily ff(family.c_str());
  if (ff.GetLastStatus() != Gdiplus::Ok) return false;
  const Gdiplus::StringFormat *fmt = Gdiplus::StringFormat::GenericTypographic();
  Gdiplus::Status st = path.AddString(text.c_str(), (INT)text.size(), &ff, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, size,
                                      Gdiplus::PointF(0, 0), fmt);
  return st == Gdiplus::Ok;
}

// GenericTypographic drops trailing spaces (a lone space measures 0), so words run together in per-glyph layout.
static void winMeasureText(Gdiplus::Graphics &mg, const wchar_t *text, INT len, const Gdiplus::Font &font, Gdiplus::RectF &out) {
  Gdiplus::StringFormat fmt(Gdiplus::StringFormat::GenericTypographic());
  fmt.SetFormatFlags(fmt.GetFormatFlags() | Gdiplus::StringFormatFlagsMeasureTrailingSpaces);
  mg.MeasureString(text, len, &font, Gdiplus::PointF(0, 0), &fmt, &out);
}

static float winFontBaseline(const std::wstring &family, bool bold, float size) {
  Gdiplus::GraphicsPath hp;
  if (!winBuildPath(family, bold, size, L"H", hp)) return size * .8f;
  Gdiplus::RectF b;
  if (hp.GetBounds(&b) != Gdiplus::Ok || b.Height <= 0) return size * .8f;
  return b.GetBottom();
}

static CFStringRef CFStringCreateWithCString(const void *, const char *s, uint32_t) { return new CFStr(s); }
static CFDictionaryRef CFDictionaryCreate(const void *, const void **keys, const void **vals, long n, const void *, const void *) {
  CFDict *d = new CFDict();
  for (long i = 0; i < n; i++)
    if (keys[i] == reinterpret_cast<const void *>(kCTFontAttributeName)) d->font = vals[i];
  return d;
}
static CFAttributedStringRef CFAttributedStringCreate(const void *, CFStringRef str, CFDictionaryRef attrs) {
  CFAttr *a = new CFAttr();
  a->s = static_cast<CFStr *>(str)->s;
  a->font = static_cast<CTFontData *>(const_cast<void *>(static_cast<CFDict *>(attrs)->font));
  return a;
}
static void CFRelease(CFTypeRef p) { delete static_cast<CFBase *>(p); }

static CTFontRef CTFontCreateWithName(CFStringRef name, float size, const void *) {
  CTFontData *f = new CTFontData();
  f->src = static_cast<CFStr *>(name)->s;
  WinFontFace face = winResolveFace(f->src);
  f->family = face.family;
  f->bold = face.bold;
  f->size = size;
  return f;
}
static float CTFontGetCapHeight(CTFontRef fp) {
  CTFontData *f = static_cast<CTFontData *>(fp);
  Gdiplus::GraphicsPath hp;
  if (!winBuildPath(f->family, f->bold, f->size, L"H", hp)) return f->size * .7f;
  Gdiplus::RectF b;
  if (hp.GetBounds(&b) != Gdiplus::Ok) return f->size * .7f;
  return b.Height;
}
static bool CTFontGetGlyphsForCharacters(CTFontRef, const UniChar *chars, CGGlyph *glyphs, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (chars[i] < 32 || chars[i] > 126) return false;
    glyphs[i] = chars[i];
  }
  return true;
}
static CGRect CTFontGetBoundingRectsForGlyphs(CTFontRef fp, int, const CGGlyph *glyphs, CGRect *rects, size_t n) {
  CTFontData *f = static_cast<CTFontData *>(fp);
  if (n == 0) return CGRectMake(0, 0, 0, 0);
  const float baseline = winFontBaseline(f->family, f->bold, f->size);
  for (size_t i = 0; i < n; i++) {
    wchar_t wc[2] = {(wchar_t)glyphs[i], 0};
    Gdiplus::GraphicsPath p;
    if (!winBuildPath(f->family, f->bold, f->size, std::wstring(wc, 1), p)) {
      rects[i] = CGRectMake(0, 0, 0, 0);
      continue;
    }
    Gdiplus::RectF b;
    p.GetBounds(&b);
    rects[i] = CGRectMake(b.X, baseline - b.GetBottom(), b.Width, b.Height);
  }
  return rects[0];
}
static void CTFontGetAdvancesForGlyphs(CTFontRef fp, int, const CGGlyph *glyphs, CGSize *adv, size_t n) {
  CTFontData *f = static_cast<CTFontData *>(fp);
  for (size_t i = 0; i < n; i++) {
    Gdiplus::Bitmap bmp(1, 1, PixelFormat32bppPARGB);
    Gdiplus::Graphics mg(&bmp);
    mg.SetPageUnit(Gdiplus::UnitPixel);
    Gdiplus::FontFamily ff(f->family.c_str());
    Gdiplus::Font font(&ff, f->size, f->bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
    wchar_t wc[2] = {(wchar_t)glyphs[i], 0};
    Gdiplus::RectF out;
    winMeasureText(mg, wc, 1, font, out);
    adv[i] = CGSizeMake(out.Width, 0);
  }
}
static void CTFontDrawGlyphs(CTFontRef fp, const CGGlyph *glyphs, const CGPoint *pos, size_t n, CGContextRef c) {
  CTFontData *f = static_cast<CTFontData *>(fp);
  if (!c) return;
  const float baseline = winFontBaseline(f->family, f->bold, f->size);
  for (size_t i = 0; i < n; i++) {
    if (glyphs[i] == ' ') continue;
    wchar_t wc[2] = {(wchar_t)glyphs[i], 0};
    Gdiplus::GraphicsPath p;
    if (!winBuildPath(f->family, f->bold, f->size, std::wstring(wc, 1), p)) continue;
    Gdiplus::Matrix m(1, 0, 0, -1, pos[i].x, baseline + pos[i].y);
    p.Transform(&m);
    Gdiplus::SolidBrush br(cgColor(c->fr, c->fg, c->fb, c->fa));
    c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
    c->g->FillPath(&br, &p);
  }
}
static CTLineRef CTLineCreateWithAttributedString(CFAttributedStringRef ap) {
  CFAttr *a = static_cast<CFAttr *>(ap);
  CTLineData *l = new CTLineData();
  l->s = a->s;
  if (a->font) {
    l->family = a->font->family;
    l->bold = a->font->bold;
    l->size = a->font->size;
  } else {
    WinFontFace f = winResolveFace("Helvetica-Bold");
    l->family = f.family;
    l->bold = f.bold;
    l->size = 24;
  }
  return l;
}
static float CTLineGetTypographicBounds(CTLineRef lp, float *ascent, float *descent, float *leading) {
  CTLineData *l = static_cast<CTLineData *>(lp);
  Gdiplus::Bitmap bmp(1, 1, PixelFormat32bppPARGB);
  Gdiplus::Graphics mg(&bmp);
  mg.SetPageUnit(Gdiplus::UnitPixel);
  Gdiplus::FontFamily ff(l->family.c_str());
  Gdiplus::Font font(&ff, l->size, l->bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
  std::wstring w = winWiden(l->s);
  Gdiplus::RectF out;
  winMeasureText(mg, w.c_str(), (INT)w.size(), font, out);
  if (ascent) *ascent = winFontBaseline(l->family, l->bold, l->size);
  if (descent) *descent = l->size * .25f;
  if (leading) *leading = 0;
  return out.Width;
}
static void CTLineDraw(CTLineRef lp, CGContextRef c) {
  CTLineData *l = static_cast<CTLineData *>(lp);
  if (!c) return;
  std::wstring w = winWiden(l->s);
  Gdiplus::GraphicsPath p;
  if (!winBuildPath(l->family, l->bold, l->size, w, p)) return;
  const float baseline = winFontBaseline(l->family, l->bold, l->size);
  Gdiplus::Matrix m(1, 0, 0, -1, c->textPos.x, baseline + c->textPos.y);
  p.Transform(&m);
  c->g->SetCompositingMode(Gdiplus::CompositingModeSourceOver);
  if (c->textMode == kCGTextFillStroke || c->textMode == kCGTextStroke) {
    Gdiplus::Pen pen(cgColor(c->sr, c->sg, c->sb, c->sa), c->lw);
    cgPenCap(pen, c->cap);
    pen.SetLineJoin(cgLineJoin(c->join));
    c->g->DrawPath(&pen, &p);
  }
  if (c->textMode == kCGTextFill || c->textMode == kCGTextFillStroke) {
    Gdiplus::SolidBrush br(cgColor(c->fr, c->fg, c->fb, c->fa));
    c->g->FillPath(&br, &p);
  }
}
// WIN-TEXT-END
#endif

#ifdef _WIN32
// WIN-WAVE-BEGIN
struct WinWave {
  static constexpr int BUFFERS = 4, FRAMES = 512;
  using Fill = std::function<void(int16_t *dst, int frames)>;
  HWAVEOUT dev = nullptr;
  HANDLE ev = nullptr;
  std::thread worker;
  std::atomic<bool> alive{false}, stopReq{false};
  std::atomic<unsigned> buffersFilled{0};
  WAVEHDR hdr[BUFFERS] = {};
  bool prepared[BUFFERS] = {};
  int16_t pcm[BUFFERS][FRAMES * 2] = {};
  Fill callback;

  WinWave() = default;
  WinWave(const WinWave &) = delete;
  WinWave &operator=(const WinWave &) = delete;
  ~WinWave() { stop(); }

  bool live() const { return alive.load(); }

  void fillOne(int i) {
    if (callback) callback(pcm[i], FRAMES);
    buffersFilled.fetch_add(1, std::memory_order_relaxed);
  }
  bool sendOne(int i) {
    memset(&hdr[i], 0, sizeof hdr[i]);
    hdr[i].lpData = reinterpret_cast<LPSTR>(pcm[i]);
    hdr[i].dwBufferLength = (DWORD)(FRAMES * 2 * sizeof(int16_t));
    if (waveOutPrepareHeader(dev, &hdr[i], sizeof hdr[i]) != MMSYSERR_NOERROR) return false;
    prepared[i] = true;
    if (waveOutWrite(dev, &hdr[i], sizeof hdr[i]) != MMSYSERR_NOERROR) {
      waveOutUnprepareHeader(dev, &hdr[i], sizeof hdr[i]);
      prepared[i] = false;
      return false;
    }
    return true;
  }
  void workerLoop() {
    for (int i = 0; i < BUFFERS && !stopReq.load(); i++) {
      fillOne(i);
      if (!sendOne(i)) { alive.store(false); return; }
    }
    while (!stopReq.load()) {
      WaitForSingleObject(ev, 50);
      if (stopReq.load()) break;
      for (int i = 0; i < BUFFERS && !stopReq.load(); i++) {
        if (!prepared[i] || !(hdr[i].dwFlags & WHDR_DONE)) continue;
        for (int k = 0; k < 50; k++) {
          MMRESULT r = waveOutUnprepareHeader(dev, &hdr[i], sizeof hdr[i]);
          if (r != WAVERR_STILLPLAYING) break;
          Sleep(1);
        }
        prepared[i] = false;
        if (stopReq.load()) break;
        fillOne(i);
        if (!sendOne(i)) { alive.store(false); return; }
      }
    }
  }
  bool start(UINT deviceId, DWORD sampleRate, Fill fill) {
    if (dev || worker.joinable() || alive.load()) return false;
    ev = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!ev) return false;
    WAVEFORMATEX fmt = {};
    fmt.wFormatTag = WAVE_FORMAT_PCM;
    fmt.nChannels = 2;
    fmt.nSamplesPerSec = sampleRate;
    fmt.wBitsPerSample = 16;
    fmt.nBlockAlign = (WORD)(fmt.nChannels * fmt.wBitsPerSample / 8);
    fmt.nAvgBytesPerSec = fmt.nSamplesPerSec * fmt.nBlockAlign;
    MMRESULT r = waveOutOpen(&dev, deviceId, &fmt, (DWORD_PTR)ev, 0, CALLBACK_EVENT);
    if (r != MMSYSERR_NOERROR) {
      dev = nullptr;
      CloseHandle(ev);
      ev = nullptr;
      return false;
    }
    callback = std::move(fill);
    stopReq.store(false);
    buffersFilled.store(0);
    memset(prepared, 0, sizeof prepared);
    alive.store(true);
    worker = std::thread([this] { workerLoop(); });
    return true;
  }
  void stop() {
    stopReq.store(true);
    alive.store(false);
    if (dev) waveOutReset(dev);
    if (ev) SetEvent(ev);
    if (worker.joinable()) worker.join();
    if (dev) {
      for (int i = 0; i < BUFFERS; i++) {
        if (!prepared[i]) continue;
        for (int k = 0; k < 100; k++) {
          MMRESULT r = waveOutUnprepareHeader(dev, &hdr[i], sizeof hdr[i]);
          if (r != WAVERR_STILLPLAYING) break;
          Sleep(1);
        }
        prepared[i] = false;
      }
      waveOutClose(dev);
      dev = nullptr;
    }
    if (ev) {
      CloseHandle(ev);
      ev = nullptr;
    }
    callback = nullptr;
    stopReq.store(false);
  }
};
// WIN-WAVE-END
#endif
#ifdef _WIN32
// WIN-FS-BEGIN
static std::wstring winUtf8ToWide(const std::string &s) {
  if (s.empty()) return std::wstring();
  int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
  if (n <= 0) return std::wstring();
  std::wstring w((size_t)n, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
  return w;
}
static std::string winWideToUtf8(const std::wstring &w) {
  if (w.empty()) return std::string();
  int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
  if (n <= 0) return std::string();
  std::string s((size_t)n, '\0');
  WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
  return s;
}
static std::string winRoamingAppData() {
  PWSTR p = nullptr;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p)) && p) {
    std::string r = winWideToUtf8(p);
    CoTaskMemFree(p);
    if (!r.empty()) return r;
  } else if (p) {
    CoTaskMemFree(p);
  }
  DWORD n = GetEnvironmentVariableW(L"APPDATA", nullptr, 0);
  if (n > 0) {
    std::wstring w(n, L'\0');
    DWORD got = GetEnvironmentVariableW(L"APPDATA", &w[0], n);
    if (got > 0 && got < n) {
      w.resize(got);
      std::string r = winWideToUtf8(w);
      if (!r.empty()) return r;
    }
  }
  DWORD m = GetEnvironmentVariableW(L"USERPROFILE", nullptr, 0);
  if (m > 0) {
    std::wstring w(m, L'\0');
    DWORD got = GetEnvironmentVariableW(L"USERPROFILE", &w[0], m);
    if (got > 0 && got < m) {
      w.resize(got);
      w += L"\\AppData\\Roaming";
      return winWideToUtf8(w);
    }
  }
  return std::string();
}
static bool winMakeDirs(const std::string &dirIn) {
  std::wstring dir = winUtf8ToWide(dirIn);
  if (dir.empty()) return false;
  for (auto &c : dir)
    if (c == L'/') c = L'\\';
  while (dir.size() > 3 && (dir.back() == L'\\' || dir.back() == L'/')) dir.pop_back();
  for (size_t i = 1; i <= dir.size(); i++) {
    if (i != dir.size() && dir[i] != L'\\') continue;
    if (i == 2 && dir[1] == L':') continue;
    std::wstring part = dir.substr(0, i);
    if (part.empty() || (part.size() == 2 && part[1] == L':')) continue;
    if (CreateDirectoryW(part.c_str(), nullptr)) continue;
    DWORD e = GetLastError();
    if (e == ERROR_ALREADY_EXISTS) {
      DWORD a = GetFileAttributesW(part.c_str());
      if (a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY)) continue;
    }
    return false;
  }
  return true;
}
static bool winReadSaveFile(const std::string &pathIn, bool &exists, bool &regular, uint64_t &size, std::string &data) {
  exists = regular = false;
  size = 0;
  data.clear();
  std::wstring path = winUtf8ToWide(pathIn);
  if (path.empty()) return false;
  DWORD attrs = GetFileAttributesW(path.c_str());
  if (attrs != INVALID_FILE_ATTRIBUTES) {
    exists = true;
    regular = !(attrs & FILE_ATTRIBUTE_DIRECTORY);
    if (!regular) return true;
  }
  HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) {
    DWORD e = GetLastError();
    if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return true;
    return false;
  }
  exists = true;
  attrs = GetFileAttributesW(path.c_str());
  regular = attrs != INVALID_FILE_ATTRIBUTES && !(attrs & FILE_ATTRIBUTE_DIRECTORY);
  LARGE_INTEGER li = {};
  if (!GetFileSizeEx(h, &li)) {
    CloseHandle(h);
    return false;
  }
  size = (uint64_t)li.QuadPart;
  if (!regular || size >= (1u << 18)) {
    CloseHandle(h);
    return true;
  }
  data.resize((size_t)size);
  size_t done = 0;
  while (done < data.size()) {
    DWORD got = 0;
    DWORD want = (DWORD)std::min<size_t>(data.size() - done, 1u << 20);
    if (!ReadFile(h, &data[done], want, &got, nullptr) || got == 0) {
      CloseHandle(h);
      data.clear();
      return false;
    }
    done += got;
  }
  CloseHandle(h);
  return true;
}
static bool winWriteFileAtomic(const std::string &dirIn, const char *name, const std::string &data) {
  if (dirIn.empty() || !name || !*name) return false;
  if (!winMakeDirs(dirIn)) return false;
  static std::atomic<unsigned> seq{0};
  std::string dir = dirIn;
  while (dir.size() > 1 && (dir.back() == '\\' || dir.back() == '/')) dir.pop_back();
  std::string target = dir + "\\" + name;
  std::string temp = target + "." + std::to_string((unsigned long)GetCurrentProcessId()) + "." + std::to_string((unsigned long)GetCurrentThreadId()) + "." +
                     std::to_string(seq.fetch_add(1, std::memory_order_relaxed));
  std::wstring wtarget = winUtf8ToWide(target), wtemp = winUtf8ToWide(temp);
  if (wtarget.empty() || wtemp.empty()) return false;
  HANDLE h = CreateFileW(wtemp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (h == INVALID_HANDLE_VALUE) return false;
  bool ok = true;
  size_t done = 0;
  while (done < data.size()) {
    DWORD wrote = 0;
    DWORD want = (DWORD)std::min<size_t>(data.size() - done, 1u << 20);
    if (!WriteFile(h, data.data() + done, want, &wrote, nullptr) || wrote != want) { ok = false; break; }
    done += wrote;
  }
  if (ok && !FlushFileBuffers(h)) ok = false;
  if (!CloseHandle(h)) ok = false;
  if (ok) ok = MoveFileExW(wtemp.c_str(), wtarget.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
  if (!ok) DeleteFileW(wtemp.c_str());
  return ok;
}
static bool winMoveReplace(const std::string &fromIn, const std::string &toIn) {
  std::wstring from = winUtf8ToWide(fromIn), to = winUtf8ToWide(toIn);
  if (from.empty() || to.empty()) return false;
  return MoveFileExW(from.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
// WIN-FS-END
#endif

#include "src/01_core_math.inc"
#include "src/02_renderer.inc"
#include "src/03_signage_text.inc"
#include "src/04_map.inc"
#include "src/05_world.inc"
#include "src/06_characters.inc"
#include "src/07_vehicles.inc"
#include "src/08_audio.inc"
#include "src/09_driving_crash.inc"
#include "src/10_computer_drivers.inc"
#include "src/11_street_life.inc"
#include "src/12_police_armed.inc"
#include "src/13_skating.inc"
#include "src/14_player.inc"
#include "src/15_replay_camera.inc"
#include "src/16_traffic.inc"
#include "src/17_collectibles_places.inc"
#include "src/18_missions.inc"
#include "src/19_ink.inc"
#include "src/20_hud.inc"
#include "src/21_city_plan.inc"
#include "src/22_saves.inc"
#include "src/23_front_end.inc"
#include "src/24_game_loop_window.inc"
