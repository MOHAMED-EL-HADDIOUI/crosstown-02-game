// ============================================================================
//  1. CORE MATH
// ============================================================================

static const float PI = 3.14159265358979f, TAU = 6.28318530717959f;

struct vec2 {
  float x = 0, y = 0;
};
struct vec3 {
  float x = 0, y = 0, z = 0;
};
struct vec4 {
  float x = 0, y = 0, z = 0, w = 0;
};
struct quat {
  float x = 0, y = 0, z = 0, w = 1;
};

static inline vec2 operator+(vec2 a, vec2 b) { return {a.x + b.x, a.y + b.y}; }
static inline vec2 operator-(vec2 a, vec2 b) { return {a.x - b.x, a.y - b.y}; }
static inline vec2 operator*(vec2 a, float s) { return {a.x * s, a.y * s}; }
static inline vec3 operator+(vec3 a, vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
static inline vec3 operator-(vec3 a, vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
static inline vec3 operator-(vec3 a) { return {-a.x, -a.y, -a.z}; }
static inline vec3 operator*(vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
static inline vec3 operator*(vec3 a, vec3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static inline vec3 operator/(vec3 a, float s) { return a * (1.0f / s); }
static inline vec3 &operator+=(vec3 &a, vec3 b) {
  a = a + b;
  return a;
}
static inline vec3 &operator-=(vec3 &a, vec3 b) {
  a = a - b;
  return a;
}
static inline vec3 &operator*=(vec3 &a, float s) {
  a = a * s;
  return a;
}
static inline float dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }
static inline float dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline vec3 cross(vec3 a, vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static inline float len(vec2 a) { return sqrtf(dot(a, a)); }
static inline float len(vec3 a) { return sqrtf(dot(a, a)); }
static inline vec3 norm(vec3 a) {
  float l = len(a);
  return l > 1e-8f ? a / l : vec3{0, 1, 0};
}
static inline vec2 norm(vec2 a) {
  float l = len(a);
  return l > 1e-8f ? a * (1 / l) : vec2{1, 0};
}
static inline float clampf(float v, float a, float b) { return !(v >= a) ? a : v > b ? b : v; }  // what is no number becomes a: it may be used as an index
static inline float sat(float v) { return clampf(v, 0, 1); }
static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
static inline vec3 lerp(vec3 a, vec3 b, float t) { return a + (b - a) * t; }
static inline float smooth(float a, float b, float x) {
  float t = sat((x - a) / (b - a));
  return t * t * (3 - 2 * t);
}
static inline float damp(float a, float b, float k, float dt) { return lerp(b, a, expf(-k * dt)); }
static inline vec3 damp(vec3 a, vec3 b, float k, float dt) { return lerp(b, a, expf(-k * dt)); }
static inline float wrapPi(float a) {
  a = fmodf(a + PI, TAU);
  if (a < 0) a += TAU;
  return a - PI;
}
static inline float sgn(float v) { return v < 0 ? -1.f : 1.f; }
static inline vec3 yawDir(float y) { return {cosf(y), 0, sinf(y)}; }  // heading on the ground plane
static inline vec3 flat(vec3 a) { return {a.x, 0, a.z}; }
static inline vec3 projPlane(vec3 v, vec3 n) { return v - n * dot(v, n); }
static inline vec3 rgb(unsigned h) { return {((h >> 16) & 255) / 255.f, ((h >> 8) & 255) / 255.f, (h & 255) / 255.f}; }

static inline quat qmul(quat a, quat b) {
  return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
          a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
static inline quat qaxis(vec3 ax, float a) {
  float s = sinf(a * .5f);
  return {ax.x * s, ax.y * s, ax.z * s, cosf(a * .5f)};
}
static inline quat qnorm(quat q) {
  float l = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  return {q.x / l, q.y / l, q.z / l, q.w / l};
}
static inline vec3 qrot(quat q, vec3 v) {
  vec3 u{q.x, q.y, q.z};
  vec3 t = cross(u, v) * 2.f;
  return v + t * q.w + cross(u, t);
}
static inline quat qconj(quat q) { return {-q.x, -q.y, -q.z, q.w}; }
static inline quat qlerp(quat a, quat b, float t) {
  float d = a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w, s = d < 0 ? -1.f : 1.f;
  return qnorm({lerp(a.x, b.x * s, t), lerp(a.y, b.y * s, t), lerp(a.z, b.z * s, t), lerp(a.w, b.w * s, t)});
}
// Rotation whose local +x is f, +y is close to u.
static inline quat qbasis(vec3 f, vec3 u) {
  f = norm(f);
  vec3 r = norm(cross(f, u));
  u = cross(r, f);
  float m00 = f.x, m10 = f.y, m20 = f.z, m01 = u.x, m11 = u.y, m21 = u.z, m02 = r.x, m12 = r.y, m22 = r.z;
  float tr = m00 + m11 + m22;
  quat q;
  if (tr > 0) {
    float s = sqrtf(tr + 1) * 2;
    q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, .25f * s};
  } else if (m00 > m11 && m00 > m22) {
    float s = sqrtf(1 + m00 - m11 - m22) * 2;
    q = {.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
  } else if (m11 > m22) {
    float s = sqrtf(1 + m11 - m00 - m22) * 2;
    q = {(m01 + m10) / s, .25f * s, (m12 + m21) / s, (m02 - m20) / s};
  } else {
    float s = sqrtf(1 + m22 - m00 - m11) * 2;
    q = {(m02 + m20) / s, (m12 + m21) / s, .25f * s, (m10 - m01) / s};
  }
  return qnorm(q);
}

struct mat4 {
  float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // column major
};
static mat4 operator*(const mat4 &a, const mat4 &b) {
  mat4 r;
  for (int c = 0; c < 4; c++)
    for (int i = 0; i < 4; i++) {
      float s = 0;
      for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k];
      r.m[c * 4 + i] = s;
    }
  return r;
}
static inline vec3 xform(const mat4 &m, vec3 p) {
  return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12], m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
          m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]};
}
static inline vec3 xdir(const mat4 &m, vec3 p) {
  return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z, m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z, m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z};
}
static mat4 mTrans(vec3 t) {
  mat4 r;
  r.m[12] = t.x;
  r.m[13] = t.y;
  r.m[14] = t.z;
  return r;
}
static mat4 mQuat(quat q) {
  vec3 a = qrot(q, {1, 0, 0}), b = qrot(q, {0, 1, 0}), c = qrot(q, {0, 0, 1});
  mat4 r;
  r.m[0] = a.x;
  r.m[1] = a.y;
  r.m[2] = a.z;
  r.m[4] = b.x;
  r.m[5] = b.y;
  r.m[6] = b.z;
  r.m[8] = c.x;
  r.m[9] = c.y;
  r.m[10] = c.z;
  return r;
}
static mat4 mYaw(float a) { return mQuat(qaxis({0, 1, 0}, -a)); }  // local +x points along yawDir(a)
static mat4 mAt(vec3 p, float yaw = 0) { return mTrans(p) * mYaw(yaw); }
static mat4 mPersp(float fovy, float asp, float n, float f) {
  mat4 r;
  memset(r.m, 0, sizeof r.m);
  float t = 1 / tanf(fovy * .5f);
  r.m[0] = t / asp;
  r.m[5] = t;
  r.m[10] = (f + n) / (n - f);
  r.m[11] = -1;
  r.m[14] = 2 * f * n / (n - f);
  return r;
}
static mat4 mOrtho(float l, float r_, float b, float t, float n, float f) {
  mat4 r;
  r.m[0] = 2 / (r_ - l);
  r.m[5] = 2 / (t - b);
  r.m[10] = -2 / (f - n);
  r.m[12] = -(r_ + l) / (r_ - l);
  r.m[13] = -(t + b) / (t - b);
  r.m[14] = -(f + n) / (f - n);
  return r;
}
static mat4 mLook(vec3 e, vec3 c, vec3 up) {
  vec3 f = norm(c - e), s = norm(cross(f, up)), u = cross(s, f);
  mat4 r;
  r.m[0] = s.x;
  r.m[4] = s.y;
  r.m[8] = s.z;
  r.m[1] = u.x;
  r.m[5] = u.y;
  r.m[9] = u.z;
  r.m[2] = -f.x;
  r.m[6] = -f.y;
  r.m[10] = -f.z;
  r.m[12] = -dot(s, e);
  r.m[13] = -dot(u, e);
  r.m[14] = dot(f, e);
  return r;
}
static mat4 mInv(const mat4 &a) {
  const float *m = a.m;
  mat4 o;
  float *v = o.m;
  float s0 = m[0] * m[5] - m[4] * m[1], s1 = m[0] * m[6] - m[4] * m[2], s2 = m[0] * m[7] - m[4] * m[3], s3 = m[1] * m[6] - m[5] * m[2],
        s4 = m[1] * m[7] - m[5] * m[3], s5 = m[2] * m[7] - m[6] * m[3];
  float c5 = m[10] * m[15] - m[14] * m[11], c4 = m[9] * m[15] - m[13] * m[11], c3 = m[9] * m[14] - m[13] * m[10], c2 = m[8] * m[15] - m[12] * m[11],
        c1 = m[8] * m[14] - m[12] * m[10], c0 = m[8] * m[13] - m[12] * m[9];
  float id = 1 / (s0 * c5 - s1 * c4 + s2 * c3 + s3 * c2 - s4 * c1 + s5 * c0);
  v[0] = (m[5] * c5 - m[6] * c4 + m[7] * c3) * id;
  v[1] = (-m[1] * c5 + m[2] * c4 - m[3] * c3) * id;
  v[2] = (m[13] * s5 - m[14] * s4 + m[15] * s3) * id;
  v[3] = (-m[9] * s5 + m[10] * s4 - m[11] * s3) * id;
  v[4] = (-m[4] * c5 + m[6] * c2 - m[7] * c1) * id;
  v[5] = (m[0] * c5 - m[2] * c2 + m[3] * c1) * id;
  v[6] = (-m[12] * s5 + m[14] * s2 - m[15] * s1) * id;
  v[7] = (m[8] * s5 - m[10] * s2 + m[11] * s1) * id;
  v[8] = (m[4] * c4 - m[5] * c2 + m[7] * c0) * id;
  v[9] = (-m[0] * c4 + m[1] * c2 - m[3] * c0) * id;
  v[10] = (m[12] * s4 - m[13] * s2 + m[15] * s0) * id;
  v[11] = (-m[8] * s4 + m[9] * s2 - m[11] * s0) * id;
  v[12] = (-m[4] * c3 + m[5] * c1 - m[6] * c0) * id;
  v[13] = (m[0] * c3 - m[1] * c1 + m[2] * c0) * id;
  v[14] = (-m[12] * s3 + m[13] * s1 - m[14] * s0) * id;
  v[15] = (m[8] * s3 - m[9] * s1 + m[10] * s0) * id;
  return o;
}

struct Rng {  // xorshift, deterministic per seed
  uint32_t s;
  explicit Rng(uint32_t seed = 1) : s(seed * 2654435761u + 0x9E3779B9u) {
    if (!s) s = 1;
    next();
    next();
  }
  uint32_t next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  float f() { return (next() & 0xFFFFFF) / 16777216.f; }
  float r(float a, float b) { return a + (b - a) * f(); }
  int i(int n) { return (int)(next() % (uint32_t)n); }
  bool chance(float p) { return f() < p; }
  vec3 dir() {
    float z = r(-1, 1), a = r(0, TAU), q = sqrtf(1 - z * z);
    return {q * cosf(a), z, q * sinf(a)};
  }
};
static Rng gRng(77);

static std::string fmt(const char *f, ...) {
  char b[512];
  va_list a;
  va_start(a, f);
  vsnprintf(b, sizeof b, f, a);
  va_end(a);
  return b;
}
static std::string commas(long v) {
  std::string s = std::to_string(v < 0 ? -v : v);
  for (int i = (int)s.size() - 3; i > 0; i -= 3) s.insert(i, ",");
  return v < 0 ? "-" + s : s;
}

// Controls, indexed by game key. `hit` is true for exactly one simulation tick. A key means different things on foot, on a board and at the wheel.
enum Key {
  K_UP,
  K_DOWN,
  K_LEFT,
  K_RIGHT,
  K_OLLIE,
  K_KICK,
  K_HEEL,
  K_SHOVE,
  K_TRE,
  K_HARD,
  K_IMP,
  K_INDY,
  K_METHOD,
  K_MANUAL,  // W S A D  SPACE  J K L U I O  N M  SHIFT
  K_REPLAY,
  K_CAM,
  K_RESET,
  K_MUSIC,
  K_PAUSE,
  K_FULL,
  K_HELP,  // Z C R B P/ESC cmd-F TAB
  K_ENTER,
  K_BOARD,
  K_HORN,
  K_ACT,
  K_Q,
  K_X,
  K_V,
  K_T,
  K_1,
  K_2,
  K_3,
  K_4,
  K_5,
  K_OK,
  K_FIRE,
  K_AIM,
  K_COUNT
};  // F G H E Q X V T 1-5 RETURN, left mouse (or ctrl), right mouse
struct Input {
  bool down[K_COUNT] = {}, hit[K_COUNT] = {}, rel[K_COUNT] = {};
  bool any = false;
  float mx = 0, my = 0;
};  // mx, my: mouse travel since the last tick, points

static float gTime = 0;  // world time in seconds; drives water, signs and signals (rewinds during replay)

