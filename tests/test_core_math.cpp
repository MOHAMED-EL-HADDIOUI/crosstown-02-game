// Unit tests for the pure core-math module (src/01_core_math.inc).
// Build: g++ -std=c++17 -O2 tests/test_core_math.cpp -o test_core_math && ./test_core_math
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/01_core_math.inc"

static int failures = 0;
#define CHECK(cond)                                                              \
  do {                                                                           \
    if (!(cond)) {                                                               \
      std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);               \
      failures++;                                                                \
    }                                                                            \
  } while (0)

static bool nearf(float a, float b, float eps = 1e-4f) { return fabsf(a - b) <= eps; }
static bool near3(vec3 a, vec3 b, float eps = 1e-4f) {
  return nearf(a.x, b.x, eps) && nearf(a.y, b.y, eps) && nearf(a.z, b.z, eps);
}

static void testVectors() {
  const vec3 a{1, 2, 3}, b{4, -5, 6};
  CHECK(near3(a + b, {5, -3, 9}));
  CHECK(near3(a - b, {-3, 7, -3}));
  CHECK(near3(a * 2.f, {2, 4, 6}));
  CHECK(near3(b * a, {4, -10, 18}));
  CHECK(near3(cross({1, 0, 0}, {0, 1, 0}), {0, 0, 1}));
  CHECK(nearf(dot(a, b), 12.f));
  CHECK(nearf(len({3, 4, 0}), 5.f));
  CHECK(near3(norm({0, 0, 0}), {0, 1, 0}));
  CHECK(nearf(len(norm({1, 2, 3})), 1.f));
  CHECK(near3(flat({1, 9, -2}), {1, 0, -2}));
  CHECK(near3(projPlane({2, 3, 4}, {0, 1, 0}), {2, 0, 4}));
  CHECK(near3(yawDir(0), {1, 0, 0}));
  CHECK(nearf(clampf(5, 0, 1), 1.f));
  CHECK(nearf(clampf(-5, 0, 1), 0.f));
  CHECK(nearf(clampf(NAN, 2, 3), 2.f));
  CHECK(nearf(sat(2.f), 1.f));
  CHECK(nearf(lerp(2.f, 6.f, .25f), 3.f));
  CHECK(nearf(smooth(0, 1, .5f), .5f));
  CHECK(nearf(damp(10, 0, 5, 0), 10.f));
  CHECK(fabsf(damp(10, 0, 5, 1) - 0.f) < 0.1f);
  CHECK(nearf(wrapPi(PI + .25f), -PI + .25f));
  CHECK(nearf(sgn(-.1f), -1.f));
  CHECK(nearf(sgn(0.f), 1.f));
  CHECK(nearf(sgn(.1f), 1.f));
  const vec3 c = rgb(0xFF8000);
  CHECK(nearf(c.x, 1.f) && nearf(c.y, 128.f / 255.f) && nearf(c.z, 0.f));
}

static void testQuaternions() {
  const quat q = qaxis({0, 1, 0}, PI * .5f);
  CHECK(near3(qrot(q, {1, 0, 0}), {0, 0, -1}));
  CHECK(near3(qrot(qconj(q), qrot(q, {1, 2, 3})), {1, 2, 3}));
  CHECK(nearf(len({q.x, q.y, q.z}), 0.70710678f));
  CHECK(nearf(q.w, 0.70710678f));
  const quat b = qbasis({0, 0, 1}, {0, 1, 0});
  CHECK(near3(qrot(b, {1, 0, 0}), {0, 0, 1}));
  CHECK(near3(qrot(b, {0, 1, 0}), {0, 1, 0}));
  const quat h = qlerp(qaxis({0, 1, 0}, 0), qaxis({0, 1, 0}, PI * .5f), .5f);
  CHECK(nearf(h.x * h.x + h.y * h.y + h.z * h.z + h.w * h.w, 1.f));
  CHECK(near3(qrot(h, {1, 0, 0}), {0.70710678f, 0, -0.70710678f}, 1e-3f));
}

static void testMatrices() {
  CHECK(near3(xform(mTrans({2, 3, 4}), {1, 1, 1}), {3, 4, 5}));
  CHECK(near3(xdir(mTrans({2, 3, 4}), {1, 1, 1}), {1, 1, 1}));
  CHECK(near3(xform(mYaw(PI * .5f), {1, 0, 0}), yawDir(PI * .5f)));
  CHECK(near3(xform(mAt({5, 1, -2}, PI * .5f), {1, 0, 0}), {5, 1, -1}));
  const mat4 a = mTrans({1, 2, 3}) * mYaw(.7f);
  const mat4 inv = mInv(a);
  const mat4 id = a * inv;
  for (int i = 0; i < 16; i++) CHECK(nearf(id.m[i], i % 5 == 0 ? 1.f : 0.f, 1e-4f));
  CHECK(nearf(mPersp(1.f, 16.f / 9.f, .1f, 100.f).m[11], -1.f));
  CHECK(nearf(mOrtho(-1, 1, -1, 1, 1, 10).m[0], 1.f));
  const mat4 lk = mLook({0, 0, 5}, {0, 0, 0}, {0, 1, 0});
  CHECK(near3(xform(lk, {0, 0, 0}), {0, 0, -5}));
}

static void testRngAndText() {
  Rng a(123), b(123), c(124);
  bool same = true, diff = false;
  for (int i = 0; i < 20; i++) {
    const uint32_t x = a.next(), y = b.next();
    same &= x == y;
    diff |= x != c.next();
  }
  Rng d(321);
  for (int i = 0; i < 20; i++) {
    const float f = d.f();
    CHECK(f >= 0.f && f < 1.f);
    const float r = d.r(5, 6);
    CHECK(r >= 5.f && r < 6.f);
    const int k = d.i(4);
    CHECK(k >= 0 && k < 4);
    const vec3 v = d.dir();
    CHECK(nearf(len(v), 1.f, 1e-3f));
  }
  CHECK(same);
  CHECK(diff);
  CHECK(!d.chance(0));
  CHECK(d.chance(1));
  Rng r(99);
  CHECK(r.i(1) == 0);
  CHECK(fmt("%d %s %.1f", 7, "ok", 2.5f) == "7 ok 2.5");
  CHECK(fmt("%s", "hello") == "hello");
  CHECK(commas(0) == "0");
  CHECK(commas(999) == "999");
  CHECK(commas(1000) == "1,000");
  CHECK(commas(1234567) == "1,234,567");
  CHECK(commas(-1234) == "-1,234");
  Input in;
  for (int i = 0; i < K_COUNT; i++) CHECK(!in.down[i] && !in.hit[i] && !in.rel[i]);
  CHECK(!in.any);
  CHECK(in.mx == 0 && in.my == 0);
  CHECK(gRng.f() >= 0.f && gRng.f() < 1.f);
  CHECK(gTime == 0.f);
}

int main() {
  testVectors();
  testQuaternions();
  testMatrices();
  testRngAndText();
  if (failures) {
    std::printf("%d FAILURES\n", failures);
    return 1;
  }
  std::printf("core_math: all tests passed\n");
  return 0;
}
