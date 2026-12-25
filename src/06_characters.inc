// ============================================================================
//  6. CHARACTERS
//     A person is 23 joint positions. The same representation is posed by the
//     animator, simulated by the bail ragdoll, recorded for replays and skinned
//     every frame, so all of those blend freely.
// ============================================================================

enum Joint {
  J_PELVIS,
  J_CHEST,
  J_NECK,
  J_HEAD,
  J_LOOK,
  J_SHL,
  J_ELL,
  J_HAL,
  J_SHR,
  J_ELR,
  J_HAR,
  J_HIPL,
  J_KNL,
  J_ANL,
  J_HIPR,
  J_KNR,
  J_ANR,
  J_TOEL,
  J_TOER,
  J_SOL,
  J_SOR,
  J_PML,
  J_PMR,
  J_N
};  // SO: sole under the ankle. PM: a point off the palm; the further out, the tighter the grip
struct Skel {
  vec3 j[J_N];
};
static const float THIGH = .43f, SHIN = .42f, UARM = .28f, FARM = .27f, ANKLE = .082f;

struct Look {
  vec3 skin, top, pants, shoe, hair, hat;
  int hatT = 0, topT = 0, hairT = 0, bag = 0;
  float baggy = 1, scale = 1, bulk = 1;
  vec3 bagC{.2f, .2f, .22f};
  vec3 top2{.80f, .78f, .72f}, sole{.86f, .84f, .78f}, trim{.8f, .8f, .8f};
  float belly = 0;
  int shoeT = 0, beard = 0, hold = 0;
  int wear = 0;
  bool longS = false, fem = false, skirt = false, stripes = false, open = false, glasses = false, phones = false, capBack = false, hero = false;
};  // topT 0 tee 1 hoodie 2 jacket 3 long coat 4 suit 5 puffer 6 track top   hatT 1 beanie 2 cap 3 bucket 4 fedora 5 hood up 6 peaked service cap 7 hard hat 8
    // cook's hat   bag 1 backpack 2 shopping 3 briefcase 4 shoulder bag hairT 0 short 1 long 2 afro 3 shaved 4 ponytail 5 bob 6 spiky 7 cornrows 8 receding 9
    // bun   shoeT 0 skate shoe 1 leather 2 boot   beard 1 goatee 2 full 3 stubble   hold 1 phone 2 coffee
enum Wear {
  WR_BELT = 1,
  WR_BADGE = 2,
  WR_VEST = 4,
  WR_APRON = 8,
  WR_CAMERA = 16,
  WR_SCARF = 32,
  WR_SHORTS = 64,
  WR_BRASS = 128,
  WR_POUCH = 256,
  WR_PATCH = 512,
  WR_TIE = 1024
};  // Look::wear, extras worn on top: duty belt with holster, badge, reflective vest, apron, camera round the neck, scarf, short trousers, two rows of brass
    // buttons, waist pouch, shoulder patches, collar and tie

static vec3 ik2(vec3 a, vec3 &c, float l1, float l2, vec3 pole) {  // middle joint of a two-bone limb; clamps the target to reach
  vec3 d = c - a;
  float L = len(d), mx = (l1 + l2) * .999f;
  if (L > mx) {
    c = a + d * (mx / L);
    d = c - a;
    L = mx;
  }
  if (L < 1e-3f) return a + norm(pole) * l1;
  vec3 u = d / L;
  float x = (l1 * l1 - l2 * l2 + L * L) / (2 * L), h = sqrtf(std::max(0.f, l1 * l1 - x * x));
  vec3 p = projPlane(pole, u);
  return a + u * x + norm(p) * h;
}
// Palm direction of a relaxed hand: the thumb side turns to the front of the body.
static vec3 restPalm(vec3 fd, vec3 front, vec3 spine, int q) {
  vec3 t = norm(projPlane(front + spine * .45f, fd));
  return q ? cross(t, fd) : cross(fd, t);
}
struct BodyIn {
  vec3 pelvis, up, hipR, spine, shR, anL, anR, toeL, toeR, haL, haR, look, kneeL, kneeR, elbL, elbR, upL{0, 1, 0}, upR{0, 1, 0}, pmL{0, 0, 0}, pmR{0, 0, 0};
  float shW = .185f, girth = 1;
};
static Skel solveBody(BodyIn b) {
  Skel s;
  vec3 *j = s.j;
  j[J_PELVIS] = b.pelvis;
  j[J_HIPL] = b.pelvis - b.hipR * .095f - b.up * .03f;
  j[J_HIPR] = b.pelvis + b.hipR * .095f - b.up * .03f;
  j[J_CHEST] = b.pelvis + b.spine * .36f;
  vec3 nk = norm(b.spine + b.up * .5f);
  j[J_NECK] = j[J_CHEST] + nk * .145f;
  vec3 hd = norm(nk + b.up * .8f + b.look * .25f);
  j[J_HEAD] = j[J_NECK] + hd * .140f;
  j[J_LOOK] = j[J_HEAD] + b.look * .2f;
  for (int q = 0; q < 2; q++) {  // the shoulder rises with a raised arm
    vec3 sh = j[J_CHEST] + nk * .085f + b.shR * (q ? b.shW : -b.shW), &ha = q ? b.haR : b.haL;
    {
      vec3 f = norm(cross(b.spine, b.hipR)), d = ha - b.pelvis;
      float x = dot(d, b.hipR) / (.235f * b.girth), z = dot(d, f) / (.190f * b.girth), y = dot(d, b.spine), r = sqrtf(x * x + z * z);
      if (r < 1 && r > .01f)
        ha += (b.hipR * (x * .235f) + f * (z * .190f)) * (b.girth * (1 / r - 1) * smooth(0, .5f, r) * smooth(-.38f, -.24f, y) * smooth(.45f, .30f, y));
    }  // hands stay outside the clothes
    sh += nk * (.045f * sat(dot(ha - sh, nk) * 2.4f));
    int S0 = q ? J_SHR : J_SHL;
    j[S0] = sh;
    j[S0 + 2] = ha;
    j[S0 + 1] = ik2(sh, j[S0 + 2], UARM, FARM, q ? b.elbR : b.elbL);
    vec3 pm = q ? b.pmR : b.pmL, fd = norm(j[S0 + 2] - j[S0 + 1]);
    if (len(pm) < .01f) pm = restPalm(fd, cross(b.spine, b.shR), b.spine, q) * .07f;
    j[q ? J_PMR : J_PML] = j[S0 + 2] + pm;
    int H = q ? J_HIPR : J_HIPL, T = q ? J_TOER : J_TOEL;
    vec3 an = q ? b.anR : b.anL;
    j[H + 2] = an;
    j[H + 1] = ik2(j[H], j[H + 2], THIGH, SHIN, q ? b.kneeR : b.kneeL);
    j[T] = j[H + 2] + ((q ? b.toeR : b.toeL) - an);
    j[q ? J_SOR : J_SOL] = j[H + 2] - (q ? b.upR : b.upL) * ANKLE;
  }
  return s;
}

// ---- rigid parts ----
// Heads, hair, hats, hands and shoes are modelled once in their own frame (x forward, y up, z right) and stamped with a palette;
// a template vertex stores (palette slot, shade) in its colour.
enum Slot { C_SKIN, C_LIP, C_GOAT, C_BEARD, C_WHITE, C_IRIS, C_HAIR, C_HAT, C_HAT2, C_SHOE, C_SOLE, C_TRIM, C_LACE, C_TIP, C_N };
static vec3 slot(int c, float shade = 1) { return {c / 255.f, shade * (180 / 255.f), 0}; }
static void stamp(MB &m, const Mesh &t, const mat4 &X, const Finish *pal) {
  auto &o = *m.out;
  uint32_t b = (uint32_t)o.v.size();
  o.v.resize(b + t.v.size());
  Vtx *d = &o.v[b];
  for (const Vtx &q : t.v) {
    const Finish &f = pal[q.c[0]];
    float s = q.c[1] / 180.f;
    *d++ = {xform(X, q.p), xdir(X, q.n), q.uv, {MB::b8(f.col.x * s), MB::b8(f.col.y * s), MB::b8(f.col.z * s), 255}, {f.mat, MB::b8(f.rough), 0, 0}};
  }
  size_t k = o.i.size();
  o.i.resize(k + t.i.size());
  for (uint32_t i : t.i) o.i[k++] = b + i;
}
static void sheet(Mesh &o, int nu, int nv, const std::function<vec3(float, float)> &P,
                  const std::function<vec3(float, float, vec3)> &C) {  // parametric surface over the unit square
  uint32_t b = (uint32_t)o.v.size();
  const float e = .012f;
  for (int j = 0; j <= nv; j++)
    for (int i = 0; i <= nu; i++) {
      float u = (float)i / nu, v = (float)j / nv;
      vec3 p = P(u, v), du = P(u + e, v) - P(u - e, v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)), n = cross(dv, du);
      if (len(n) < 1e-9f) n = p;
      vec3 c = C(u, v, p);
      Vtx x;
      x.p = p;
      x.n = norm(n);
      x.uv = {u * .8f, v * .5f};
      x.c[0] = MB::b8(c.x);
      x.c[1] = MB::b8(c.y);
      o.v.push_back(x);
    }
  for (int j = 0; j < nv; j++)
    for (int i = 0; i < nu; i++) {
      uint32_t k = b + j * (nu + 1) + i;
      for (uint32_t q : {k, k + nu + 1, k + nu + 2, k, k + nu + 2, k + 1}) o.i.push_back(q);
    }
}
static float curve(const float (*t)[2], int n, float x) {  // smooth lookup in a table of (x, y)
  if (x <= t[0][0]) return t[0][1];
  for (int i = 1; i < n; i++)
    if (x <= t[i][0]) {
      float h = t[i][0] - t[i - 1][0], u = (x - t[i - 1][0]) / h;
      auto sl = [&](int k) { return k <= 0 || k >= n - 1 ? 0.f : (t[k + 1][1] - t[k - 1][1]) / (t[k + 1][0] - t[k - 1][0]); };
      float a = t[i - 1][1], b = t[i][1], ma = i == 1 ? (b - a) / h : sl(i - 1), mb = i == n - 1 ? (b - a) / h : sl(i), u2 = u * u, u3 = u2 * u;
      return a * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
    }
  return t[n - 1][1];
}
// Skull and face: front, back and side profiles with the features pushed out of them. th = 0 is the nose, y runs chin to crown.
static vec3 headP(float th, float y, bool face) {
  static const float F[][2] = {{-.122f, .030f}, {-.116f, .060f}, {-.104f, .080f}, {-.085f, .082f}, {-.055f, .086f}, {-.02f, .087f},
                               {.015f, .085f},  {.04f, .092f},   {.07f, .091f},   {.10f, .076f},   {.122f, .045f},  {.134f, 0}},
                     B[][2] = {{-.122f, .005f}, {-.10f, .025f}, {-.07f, .054f}, {-.03f, .087f}, {.02f, .104f},
                               {.06f, .107f},   {.09f, .093f},  {.115f, .060f}, {.134f, 0}},
                     Wd[][2] = {{-.122f, .018f}, {-.112f, .036f}, {-.09f, .052f}, {-.06f, .061f}, {-.03f, .068f}, {0, .073f},
                                {.03f, .076f},   {.065f, .076f},  {.095f, .062f}, {.118f, .040f}, {.134f, 0}};
  float c = cosf(th), s = sinf(th), p = c > 0 ? .88f : 1.f;
  float x = powf(fabsf(c), p) * (c > 0 ? curve(F, 12, y) : -curve(B, 9, y)), z = sgn(s) * powf(fabsf(s), p) * curve(Wd, 11, y);
  if (!face || c < 0) return {x, y, z};
  auto g = [](float d, float w) { return expf(-d * d / (w * w)); };
  float az = fabsf(z);
  x -= .009f * g(y - .016f, .013f) * g(az - .031f, .016f);
  x += .004f * g(y - .038f, .010f) * g(az - .028f, .022f);
  z += sgn(z) * .004f * g(y + .012f, .018f) * g(az - .058f, .02f);
  x += .003f * g(y + .012f, .02f) * g(az - .04f, .016f);
  x += (.023f * smooth(.030f, -.022f, y) * smooth(-.043f, -.031f, y)) * g(z, y < -.012f ? .0135f : .0095f);
  x += .0055f * (g(y + .053f, .0055f) + g(y + .066f, .0065f)) * g(z, .021f);
  x -= .003f * g(y + .0592f, .0030f) * g(z, .024f);
  x += .006f * g(y + .102f, .014f) * g(z, .022f);
  return {x, y, z};
}
static float faceTh(float u) {
  float t = u * 2 - 1;
  return PI * t * (.52f + .48f * t * t);
}                                               // denser columns on the face
static const Mesh &headMesh(int q, bool fem) {  // women: finer nose and jaw, thinner higher brows, lashes
  static Mesh M[2][3];
  Mesh &o = M[fem][q];
  if (!o.v.empty()) return o;
  int nu = q == 2 ? 44 : q ? 26 : 10, nv = q == 2 ? 34 : q ? 19 : 7;
  MB b(&o);
  auto Y = [](float v) { return lerp(-.122f, .134f, v < .75f ? v * .92f : .69f + (v - .75f) * 1.24f); };
  sheet(
      o, nu, nv,
      [&](float u, float v) {
        vec3 p = headP(faceTh(u), Y(v), q > 0);
        if (fem) {
          float y = p.y;
          if (p.x > 0) p.x -= .009f * expf(-p.z * p.z * 5500) * smooth(.025f, -.018f, y) * smooth(-.043f, -.031f, y);
          p.z *= 1 - .13f * smooth(-.015f, -.105f, y);
          p.x *= 1 - .06f * smooth(-.05f, -.11f, y);
          p.y = y < -.03f ? -.03f + (y + .03f) * .93f : y;
        }
        return p;
      },
      [&](float u, float, vec3 p) {
        float th = fabsf(faceTh(u)), az = fabsf(p.z), y = p.y;
        if (q && y > -.071f && y < -.0465f && az < .025f && p.x > .06f) return slot(C_LIP);
        if (th < 1.0f && y < -.042f && az < .034f) return slot(C_GOAT);
        if (th < 1.75f && y < lerp(-.036f, .012f, smooth(.5f, 1.5f, th))) return slot(C_BEARD);
        return slot(C_SKIN, 1 - .22f * expf(-(y - .02f) * (y - .02f) * 5000) * expf(-(az - .031f) * (az - .031f) * 4000) * (p.x > 0));
      });
  for (float s : {-1.f, 1.f}) {
    b.st = S(slot(C_SKIN, .96f));
    b.ball({-.008f, .002f, s * .077f}, {.018f, .030f, .009f}, q ? 10 : 6, q ? 7 : 4);
    if (!q) continue;
    b.st = S(slot(C_SKIN, .70f));
    b.ball({-.006f, .003f, s * .0835f}, {.010f, .018f, .004f}, 7, 5);
    b.st = S(slot(C_WHITE));
    b.ball({.0635f, .015f, s * .031f}, {.0135f, .0088f, .0150f}, 10, 8);
    b.st = S(slot(C_IRIS));
    b.ball({.0720f, .0145f, s * .0305f}, {.0062f, .0066f, .0062f}, 8, 6);
    b.st = S(slot(fem ? C_IRIS : C_SKIN, fem ? 1 : .80f));
    b.ball({.0638f, .0212f, s * .0312f}, {.0148f, fem ? .0048f : .0058f, .0162f}, 10, 6);
    b.st = S(slot(C_SKIN, .80f));
    b.ball({.0632f, .0075f, s * .0312f}, {.0138f, .0042f, .0155f}, 10, 6);
    Ring br[5];
    const float bx[] = {.0905f, .0915f, .0885f, .0810f, .0700f}, by[] = {.0355f, .0385f, .0405f, .0390f, .0340f}, bz[] = {.011f, .020f, .031f, .043f, .054f},
                br_[] = {.0030f, .0044f, .0042f, .0034f, .0012f};
    for (int i = 0; i < 5; i++) br[i] = {{bx[i], by[i] + .003f * fem, s * bz[i]}, {.0042f, 0, 0}, {0, br_[i] * (fem ? .55f : 1), 0}, slot(C_HAIR)};
    b.loft(br, 5, 6);
  }
  return o;
}
static vec3 headOff(vec3 p, float t) { return p + norm(p - vec3{-.008f, std::min(p.y, .02f), 0}) * t; }
static const Mesh &hairMesh(int type, bool hat, bool lo) {
  static Mesh M[10][2][2];
  Mesh &o = M[type][hat][lo];
  if (!o.v.empty()) return o;
  MB b(&o);
  static const float HL[][2] = {{0, .084f},      {.45f, .081f},  {.75f, .064f},  {.98f, .040f},   {1.18f, .012f},  {1.33f, -.014f},
                                {1.50f, -.012f}, {1.64f, .032f}, {1.90f, .030f}, {2.12f, -.012f}, {2.45f, -.056f}, {3.15f, -.072f}};
  int nu = lo ? 12 : 40, nv = lo ? 5 : 11;
  static const float TH[] = {.011f, .017f, .055f, .003f, .009f, .018f, .012f, .007f, .008f, .010f};
  float T = TH[type];
  float top = type == 8 ? .070f : .1335f;
  auto wave = [](float a, float k) { return sinf(a * k) * .6f + sinf(a * k * 1.73f + 2) * .4f; };
  sheet(
      o, nu, nv,
      [=](float u, float v) {
        float th = u * TAU - PI, a = fabsf(wrapPi(th));
        float y0 = curve(HL, 12, a);
        if (type == 8) y0 = std::min(y0, .062f);
        float y = lerp(y0, std::max(top, y0), 1 - powf(1 - v, 1.5f));
        float t = T * smooth(-.02f, .22f, v);
        if (hat)
          t = type == 2 ? .034f * smooth(.05f, -.01f, y) * smooth(-.02f, .22f, v) : std::min(t, .007f);
        else if (type == 2)
          t += .005f * wave(th * 3 + v * 9, 2.3f) * smooth(0, .3f, v);
        else if (type == 6)
          t += .022f * smooth(.25f, .7f, v) * powf(fabsf(sinf(th * 5.5f + v * 2)), 2);
        else if (type == 7)
          t += .004f * cosf(headP(th, y, false).z * 330);
        else if (type != 3)
          t += T * .22f * wave(th + v * .8f, 7) * smooth(.1f, .4f, v);
        if (type == 8) t = t * smooth(1, .75f, v) - .022f * smooth(1.30f, 1.02f, a);
        return headOff(headP(th, y, false), t - (v < .001f ? .006f : 0));
      },
      [=](float u, float v, vec3) {
        float s = type == 7 ? 1 : .88f + .16f * wave(u * TAU, 11) + .10f * v;
        return slot(type == 6 && v > .45f && fabsf(sinf((u * TAU - PI) * 5.5f + v * 2)) > .55f ? C_TIP : C_HAIR, s);
      });
  if (type == 1 || type == 5) {
    float bot = type == 1 ? -.245f : -.085f;
    sheet(
        o, lo ? 10 : 30, lo ? 4 : 10,
        [=](float u, float v) {
          float a = lerp(1.12f, TAU - 1.12f, u), y = lerp(hat ? .04f : .075f, bot, v), k = smooth(-.03f, -.10f, y), back = fabsf(wrapPi(a - PI));
          vec3 p = headOff(headP(a, std::max(y, -.045f), false), .013f + .004f * wave(a, 9));
          vec3 q{-.045f + cosf(a) * (type == 1 ? .080f + .03f * smooth(-.12f, -.24f, y) : .066f), y, sinf(a) * (type == 1 ? .092f : .086f)};
          p = lerp({p.x, y, p.z}, q, k);
          p.y += .03f * smooth(1.f, 1.9f, back) * v;
          p.x += .006f * wave(a + v, 6) * v;
          return p;
        },
        [=](float u, float v, vec3) { return slot(C_HAIR, .86f + .2f * wave(u * 5, 9) - .1f * v); });
  }
  if (type == 4) {
    Ring g[] = {
        {{-.098f, .050f, 0}, {0, .014f, 0}, {0, 0, .014f}, slot(C_TRIM)},           {{-.118f, .052f, 0}, {.006f, .020f, 0}, {0, 0, .022f}, slot(C_HAIR)},
        {{-.145f, .020f, 0}, {.020f, .010f, 0}, {0, 0, .026f}, slot(C_HAIR, 1.1f)}, {{-.150f, -.045f, 0}, {.021f, 0, 0}, {0, 0, .025f}, slot(C_HAIR)},
        {{-.140f, -.11f, 0}, {.014f, 0, 0}, {0, 0, .017f}, slot(C_HAIR, .9f)},      {{-.133f, -.15f, 0}, {.003f, 0, 0}, {0, 0, .004f}, slot(C_HAIR, .8f)}};
    b.loft(g, 6, lo ? 6 : 12);
  }
  if (type == 9) {
    b.st = S(slot(C_HAIR, 1.05f));
    b.ball({-.118f, .062f, 0}, {.034f, .036f, .038f}, lo ? 7 : 14, lo ? 5 : 9);
  }
  return o;
}
static const Mesh &hatMesh(int type, int q) {
  static Mesh M[9][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  int nu = q == 2 ? 56 : q ? 28 : 12;
  auto rim = [](float th, float y, float t) {
    vec3 p = headP(th, std::min(y, .060f), false);
    return headOff({p.x, 0, p.z}, t) + vec3{0, y, 0};
  };
  // crown profile: rows of (height, offset from the skull, scale toward the crown, slot, shade)
  struct Row {
    float y, t, k;
    int c;
    float s;
  };
  auto crown = [&](const Row *r, int n, float tilt, float back, float rib) {
    sheet(
        o, nu, n - 1,
        [=](float u, float v) {
          float x = v * (n - 1);
          int i = std::min(n - 2, (int)x);
          float f = x - i;
          float th = u * TAU, y = lerp(r[i].y, r[i + 1].y, f), t = lerp(r[i].t, r[i + 1].t, f), k = lerp(r[i].k, r[i + 1].k, f);
          vec3 p = rim(th, y, t + rib * cosf(th * 28) * (k > .3f));
          return vec3{p.x * k - back * (1 - k), y + p.x * tilt * k, p.z * k};
        },
        [=](float, float v, vec3) {
          const Row &w = r[std::min(n - 1, (int)(v * (n - 1) + .5f))];
          return slot(w.c, w.s);
        });
  };
  if (type == 1) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT, .5f},      {.030f, .011f, 1, C_HAT, .84f},     {.044f, .0155f, 1, C_HAT, .96f},
                            {.064f, .0155f, 1, C_HAT, 1},       {.076f, .011f, 1, C_HAT, .60f},     {.081f, .009f, 1, C_HAT, .9f},
                            {.102f, .012f, .98f, C_HAT, 1},     {.128f, .012f, .88f, C_HAT, 1.02f}, {.152f, .012f, .68f, C_HAT, 1.05f},
                            {.169f, .012f, .38f, C_HAT, 1.05f}, {.175f, .012f, 0, C_HAT, .9f}};
    crown(r, 11, .24f, .040f, q == 2 ? .0020f : 0);
  }
  if (type == 2) {
    static const Row r[] = {{.034f, .004f, 1, C_HAT, .5f},      {.034f, .009f, 1, C_HAT, .9f},      {.075f, .012f, 1, C_HAT, 1},
                            {.108f, .013f, .92f, C_HAT, 1.02f}, {.135f, .013f, .74f, C_HAT, 1.04f}, {.152f, .013f, .44f, C_HAT, 1.04f},
                            {.158f, .013f, 0, C_HAT, 1.04f}};
    crown(r, 7, .10f, 0, 0);
    b.st = S(slot(C_HAT2));
    b.ball({0, .158f, 0}, {.007f, .005f, .007f}, 6, 4);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 2.0f;
            vec3 p = rim(a, .040f, .010f);
            float s = sinf(a);
            float out = .078f * v * sqrtf(std::max(0.f, 1 - s * s * .62f));
            return vec3{p.x + out, .052f + d - .030f * s * s * (.35f + v) - .012f * v * v, p.z * (1 + .04f * v)};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .55f : 1); });
  }
  if (type == 3) {
    static const Row r[] = {{.028f, .056f, 1, C_HAT, .80f},     {.030f, .058f, 1, C_HAT, .95f}, {.046f, .034f, 1, C_HAT, .92f},
                            {.058f, .013f, 1, C_HAT, .75f},     {.090f, .013f, .98f, C_HAT, 1}, {.132f, .012f, .88f, C_HAT, 1.02f},
                            {.146f, .012f, .70f, C_HAT, 1.05f}, {.148f, .012f, 0, C_HAT, 1.05f}};
    crown(r, 8, .04f, 0, 0);
  }
  if (type == 4) {
    static const Row r[] = {{.050f, .062f, 1, C_HAT, .7f},  {.053f, .066f, 1, C_HAT, 1},        {.046f, .036f, 1, C_HAT, .95f},
                            {.044f, .012f, 1, C_HAT2, .7f}, {.068f, .012f, 1, C_HAT2, 1},       {.072f, .013f, 1, C_HAT, .95f},
                            {.125f, .010f, .92f, C_HAT, 1}, {.160f, .006f, .76f, C_HAT, 1.03f}, {.150f, .002f, .30f, C_HAT, .85f},
                            {.146f, 0, 0, C_HAT, .8f}};
    crown(r, 10, .05f, 0, 0);
  }
  if (type == 6) {
    static const Row r[] = {{.034f, .003f, 1, C_HAT2, .7f},     {.032f, .011f, 1, C_HAT2, 1},      {.066f, .013f, 1, C_HAT2, 1.2f},
                            {.068f, .013f, 1, C_HAT, .9f},      {.094f, .027f, 1, C_HAT, 1},       {.112f, .040f, 1, C_HAT, 1.05f},
                            {.122f, .038f, .96f, C_HAT, 1.05f}, {.128f, .020f, .70f, C_HAT, 1.0f}, {.126f, .010f, 0, C_HAT, 1}};
    crown(r, 9, .16f, 0, 0);
    for (float d : {0.f, -.004f})
      sheet(
          o, q ? 14 : 6, q ? 4 : 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.9f;
            vec3 p = rim(a, .036f, .010f);
            float e = sinf(a), out = .058f * v * sqrtf(std::max(0.f, 1 - e * e * .75f));
            return vec3{p.x + out, .046f + d - .018f * e * e - .026f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT2, d < 0 ? .6f : 1.6f); });
    if (q) {
      b.st = S(slot(C_TRIM));
      b.ball({.118f, .092f, 0}, {.006f, .017f, .014f}, 8, 6);
    }
  }
  if (type == 7) {
    static const Row r[] = {{.030f, .030f, 1, C_HAT, .7f},      {.032f, .038f, 1, C_HAT, .95f}, {.044f, .024f, 1, C_HAT, .92f},
                            {.070f, .024f, 1, C_HAT, 1},        {.105f, .024f, .95f, C_HAT, 1}, {.140f, .022f, .78f, C_HAT, 1.02f},
                            {.163f, .020f, .48f, C_HAT, 1.05f}, {.172f, .020f, 0, C_HAT, 1.05f}};
    crown(r, 8, .06f, 0, 0);
    if (q) {
      b.st = S(slot(C_HAT, 1.06f));
      for (float z : {-.022f, 0.f, .022f}) {
        Ring g[7];
        for (int i = 0; i < 7; i++) {
          float a = lerp(.55f, 2.6f, i / 6.f);
          g[i] = {{.122f * cosf(a), .064f + .112f * sinf(a), z}, {0, 0, .005f}, vec3{cosf(a), sinf(a), 0} * .005f, slot(C_HAT, 1.06f)};
        }
        b.loft(g, 7, 5);
      }
      sheet(
          o, 12, 2,
          [=](float u, float v) {
            float a = (u - .5f) * 1.7f;
            vec3 p = rim(a, .034f, .034f);
            return vec3{p.x + .030f * v * cosf(a), .036f - .008f * v, p.z};
          },
          [=](float, float, vec3) { return slot(C_HAT, .97f); });
    }
  }
  if (type == 8) {
    static const Row r[] = {{.030f, .004f, 1, C_HAT, .7f}, {.030f, .012f, 1, C_HAT, .95f}, {.085f, .014f, 1, C_HAT, .98f}, {.094f, .020f, 1, C_HAT, .85f},
                            {.135f, .040f, 1, C_HAT, 1},   {.175f, .042f, .98f, C_HAT, 1}, {.198f, .030f, .80f, C_HAT, 1}, {.205f, .010f, 0, C_HAT, .95f}};
    crown(r, 8, .05f, .006f, q ? .004f : 0);
  }
  if (type == 5)
    sheet(
        o, q ? 22 : 10, q ? 9 : 5,
        [=](float u, float v) {
          float f = (u - .5f) * 4.7f, x = lerp(.082f, -.150f, v),
                k = v < .3f ? lerp(.94f, 1.06f, sinf(v / .3f * PI / 2)) : 1.06f * sqrtf(std::max(0.f, 1 - powf((v - .3f) / .7f, 2.4f)));
          float low = smooth(.30f, .5f, fabsf(u - .5f));
          return vec3{x + .02f * cosf(f) - low * .035f * (1 - v), .005f + cosf(f) * .148f * k - low * .035f, sinf(f) * .108f * k * (1 - .1f * low)};
        },
        [=](float, float v, vec3) { return slot(C_HAT, v < .08f ? .8f : 1); });
  return o;
}
// Left hand, wrist at the origin: x along the fingers, y off the back of the hand, z on the thumb side. Mirrored for the right.
static const Mesh &handMesh(int grip, int q) {
  static Mesh M[2][3];
  Mesh &o = M[grip][q];
  if (!o.v.empty()) return o;
  MB b(&o);
  auto R = [](vec3 c, vec3 d, float w, float t, float s = 1) {
    vec3 n = norm(vec3{-d.y, d.x, 0});
    return Ring{c, {0, 0, w}, n * t, slot(C_SKIN, s)};
  };
  if (!q) {
    float a = grip ? 1.5f : .4f;
    Ring g[] = {R({-.015f, 0, 0}, {1, 0, 0}, .024f, .017f), R({.05f, 0, 0}, {1, 0, 0}, .040f, .016f), R({.09f, -.004f, 0}, {1, -a * .5f, 0}, .039f, .013f),
                R(vec3{.09f, -.004f, 0} + vec3{cosf(a), -sinf(a), 0} * .06f, {cosf(a), -sinf(a), 0}, .030f, .010f)};
    b.loft(g, 4, 7);
    return o;
  }
  Ring p[] = {R({-.018f, 0, 0}, {1, 0, 0}, .023f, .018f), R({.008f, 0, 0}, {1, 0, 0}, .026f, .017f), R({.038f, 0, .001f}, {1, 0, 0}, .037f, .0165f),
              R({.068f, .001f, 0}, {1, 0, 0}, .041f, .015f), R({.088f, 0, 0}, {1, 0, 0}, .0395f, .0115f, .94f)};
  b.loft(p, 5, 12, true, .8f);
  for (int i = 0; i < 4; i++) {
    static const float Ln[] = {.069f, .077f, .072f, .057f};
    float z = .0295f - .0197f * i, r = i == 3 ? .0083f : .0095f, A = 0;
    vec3 c{.079f, 0, z};
    Ring g[6];
    for (int k = 0; k < 6; k++) {
      float s0 = grip ? (k == 1 ? 1.0f : k == 3 ? 1.25f : k == 4 ? .5f : 0) : (k == 1 ? .22f + .06f * i : k == 3 ? .36f : k == 4 ? .2f : 0);
      A += s0;
      vec3 d{cosf(A), -sinf(A), (1.5f - i) * (grip ? -.02f : .05f)};
      g[k] = R(c, d, r * (k == 5 ? .5f : k == 4 ? .9f : 1), r * (k == 5 ? .5f : k == 4 ? .88f : 1.02f), k == 2 ? .94f : 1);
      c += d * (Ln[i] * (k == 0 ? .10f : k == 4 ? .14f : .25f));
    }
    b.loft(g, 6, 7);
  }
  {
    vec3 c{.012f, -.004f, .020f}, d = grip ? norm(vec3{.62f, -.62f, .48f}) : norm(vec3{.72f, -.30f, .62f});
    Ring g[5];
    for (int k = 0; k < 5; k++) {
      if (k == 2) d = grip ? norm(vec3{.72f, -.66f, -.25f}) : norm(vec3{.93f, -.25f, .26f});
      float r = k == 4 ? .005f : k == 0 ? .0135f : .0112f;
      vec3 n = norm(cross(d, vec3{0, 1, 0}));
      g[k] = {c, n * r, cross(n, d) * r * .95f, slot(C_SKIN)};
      c += d * (k == 3 ? .010f : .022f);
    }
    b.loft(g, 5, 7);
  }
  return o;
}
// Shoes: ankle at the origin, toe along +x, sole at y = -ANKLE.
static const Mesh &shoeMesh(int type, int q) {
  static Mesh M[3][3];
  Mesh &o = M[type][q];
  if (!o.v.empty()) return o;
  bool dr = type == 1;
  int nu = q == 2 ? 26 : q ? 16 : 8, nv = q == 2 ? 22 : q ? 12 : 6;
  static const float TP[][2] = {{-.078f, -.030f}, {-.070f, .004f}, {-.05f, .020f},  {-.02f, .024f},  {.015f, .016f}, {.05f, -.010f},
                                {.09f, -.028f},   {.13f, -.034f},  {.165f, -.038f}, {.187f, -.050f}, {.198f, -.066f}},
                     WD[][2] = {{-.078f, .020f}, {-.068f, .034f}, {-.04f, .040f}, {.0f, .042f},  {.05f, .046f},
                                {.10f, .051f},   {.14f, .050f},   {.17f, .041f},  {.19f, .024f}, {.198f, .008f}};
  auto P = [=](float u, float v) {
    float x = lerp(-.078f, .198f, v), a = u * TAU, tp = curve(TP, 11, x), w = curve(WD, 10, x), c = cosf(a), s = sinf(a);
    if (dr) {
      w *= .84f;
      tp -= .012f * smooth(.02f, .1f, x);
      x *= 1.05f;
    }
    if (type == 2) tp += .035f * smooth(.04f, .0f, x);
    float y = lerp(-.070f, tp, .5f + .5f * sgn(s) * powf(fabsf(s), s > 0 ? .75f : .5f));
    if (x < 0) x *= 1 - (type ? .46f : .12f) * smooth(-.05f, .015f, y);
    return vec3{x, y, sgn(c) * powf(fabsf(c), .72f) * w};
  };
  sheet(o, nu, nv, P, [=](float u, float, vec3 p) {
    float s = sinf(u * TAU);
    if (type == 0) {
      if (s > .55f && p.x > .02f && p.x < .105f) return slot(C_LACE, .92f);
      float k = p.x - p.y * .9f;
      if (fabsf(s) < .55f && ((k > .055f && k < .080f) || (k > .098f && k < .118f))) return slot(C_TRIM);
      if (p.x > .135f) return slot(C_SHOE, 1.12f);
    }
    return slot(C_SHOE, p.x < -.04f ? .9f : 1);
  });
  float g = dr ? .0f : .005f, h0 = -ANKLE, h1 = dr ? -.068f : -.052f;
  sheet(
      o, nu, dr ? 3 : 4,
      [=](float u, float v) {
        float a = u * TAU, c = cosf(a), s = sinf(a), x = .060f + sgn(c) * powf(fabsf(c), .92f) * (c > 0 ? .145f + g : .142f + g),
              w = (curve(WD, 10, clampf(x, -.066f, .180f)) * (dr ? .84f : 1.f) + g) * powf(fabsf(s), .62f);
        if (dr) x *= 1.05f;
        float k = v < .2f ? v * 5 : v > .8f ? 1 - (v - .8f) * 5 * .5f : 1;
        k = lerp(v < .5f ? 0.f : .8f, 1.f, k);
        return vec3{lerp(.06f, x, k), v < .2f ? h0 : v > .8f ? h1 : lerp(h0, h1, (v - .2f) / .6f), sgn(s) * w * k};
      },
      [=](float, float v, vec3) {
        return slot(C_SOLE, v < .2f ? .5f : v > .45f && v < .6f && !dr ? .8f : 1);
      });
  MB b(&o);
  if (type == 0 && q) {
    b.st = S(slot(C_SHOE, 1.1f));
    b.ball({.012f, .022f, 0}, {.022f, .026f, .030f}, 10, 7);
    if (q == 2)
      for (int i = 0; i < 4; i++) {
        float x = .036f + .018f * i;
        b.st = S(slot(C_WHITE));
        b.X = mTrans({x, curve(TP, 11, x) + .001f, 0}) * mQuat(qaxis({0, 0, 1}, -.42f));
        b.roundBox({0, 0, 0}, {.0042f, .0032f, .021f}, .002f);
        b.X = mat4();
      }
  }
  return o;
}

// ---- skinning ----
struct Sec {
  vec3 c, a, b;
  float f = 1, k = 1;
  vec3 col;
  Mat mat = M_CLOTH;
  float sq = 0;
};             // cross-section: a = half width, b = half depth, f and k scale the front and back halves, sq squares off the front
struct Skin {  // lofted cloth and limbs, plus trim laid on the last tube
  MB *mb = nullptr;
  int n = 0, sg = 0, lap = 0;
  vec3 P[34 * 33], N[34 * 33], la[2], ld[2];
  float lr = 0, ll = 0;  // the first lap rows of a tube are kept off the thighs: start, direction, radius and length of each
  static const vec2 *circle(int seg, bool box) {
    static vec2 T[2][33][33];
    vec2 *t = T[box][seg];
    if (t[0].x == 0)
      for (int i = 0; i <= seg; i++) {
        float a = TAU * (i % seg) / seg, c = cosf(a), s = sinf(a), p = box ? .58f : 1;
        t[i] = {sgn(c) * powf(fabsf(c), p) + 1e-6f, sgn(s) * powf(fabsf(s), p)};
      }
    return t;
  }
  uint32_t put(vec3 p, vec3 nn, vec2 uv, vec3 c, Mat mt) {
    mb->out->v.push_back({p, nn, uv, {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), 255}, {mt, mt == M_SKIN ? (uint8_t)140 : (uint8_t)235, 0, 0}});
    return (uint32_t)mb->out->v.size() - 1;
  }
  void tube(const Sec *s, int n_, int seg, int c0 = 1, int c1 = 1) {  // caps: 0 open, 1 flat, 2 hollow and dark like a sleeve end
    n = n_;
    sg = seg;
    const vec2 *t = circle(seg, false), *t2 = circle(seg, true);
    int w = seg + 1;
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float q = t[i].y > 0 ? s[j].sq : 0, x = lerp(t[i].x, t2[i].x, q), y = lerp(t[i].y, t2[i].y, q);
        P[j * w + i] = s[j].c + s[j].a * x + s[j].b * (y * (y > 0 ? s[j].f : s[j].k));
      }
    for (int k = 0; k < lap * w; k++) {
      const Sec &c = s[k / w];
      vec3 o = P[k] - c.c, u = norm(cross(c.b, c.a));
      for (int q = 0; q < 2; q++) {
        vec3 d = P[k] - la[q];
        float t = clampf(dot(d, ld[q]), 0, ll), e;
        d -= ld[q] * t;
        e = len(d);
        if (e < lr)
          P[k] = la[q] + ld[q] * t + norm(projPlane(d + norm(o) * .05f - u * (.10f * std::max(0.f, dot(ld[q], c.b) / (len(c.b) + 1e-6f))), ld[q])) * lr;
      }
    }
    uint32_t base = (uint32_t)mb->out->v.size();
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        int jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * w + i], nn = cross(P[j * w + (i + 1) % seg] - P[j * w + (i + seg - 1) % seg], P[jp * w + i] - P[jm * w + i]), rad = q - s[j].c;
        if (dot(nn, nn) < 1e-16f) nn = rad;
        if (dot(nn, rad) < 0) nn = -nn;
        N[j * w + i] = nn = norm(nn);
        put(q, nn, {.9f * i / seg, .35f * j}, s[j].col, s[j].mat);
      }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * w + i;
        mb->tri(k, k + w, k + w + 1);
        mb->tri(k, k + w + 1, k + 1);
      }
    for (int e = 0; e < 2; e++)
      if (int c = e ? c1 : c0) {
        int j = e ? n - 1 : 0;
        vec3 nn = norm(s[j].c - s[e ? n - 2 : 1].c), col = c == 2 ? s[j].col * .34f : s[j].col;
        uint32_t k = put(s[j].c - nn * (c == 2 ? .03f : -.004f), nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i <= seg; i++) put(P[j * w + i], nn, {0, 0}, col, s[j].mat);
        for (int i = 0; i < seg; i++) mb->tri(k, k + 1 + i, k + 2 + i);
      }
  }
  vec3 at(int j, float u, vec3 &nn) const {
    float x = (u - floorf(u)) * sg;
    int i = std::min(sg - 1, (int)x), k = j * (sg + 1) + i;
    x -= i;
    nn = norm(lerp(N[k], N[k + 1], x));
    return lerp(P[k], P[k + 1], x);
  }
  void ribbon(int j0, int j1, float u0, float u1, float w0, float w1, vec3 col, float lift = .004f,
              Mat mt = M_CLOTH) {  // strip along the tube; u 0 right, .25 front, .5 left, .75 back
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++) {
      float t = (float)(j - j0) / std::max(1, j1 - j0), u = lerp(u0, u1, t);
      vec3 nn, x, p = at(j, u, nn), q = at(std::min(j + 1, n - 1), u, x) - at(std::max(j - 1, 0), u, x), sd = norm(cross(nn, q)) * lerp(w0, w1, t);
      uint32_t k = put(p + sd + nn * lift, nn, {.1f, t}, col, mt);
      put(p - sd + nn * lift, nn, {.2f, t}, col, mt);
      if (j == j0) b = k;
    }
    for (int j = 0; j < j1 - j0; j++) {
      uint32_t k = b + j * 2;
      mb->tri(k, k + 1, k + 3);
      mb->tri(k, k + 3, k + 2);
    }
  }
  void apron(int top, const Sec *low, int nl, vec3 col) {  // bib laid on rows top..0 of the shirt, then down over the lap along the sections low
    const int K = 8, m = top + 1 + nl;
    vec3 q[12][K + 1];
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++) {
        float x = 2.f * i / K - 1;
        if (j <= top) {
          vec3 nn;
          q[j][i] = at(top - j, .25f - x * lerp(.075f, .20f, smooth(0, .55f, (float)j / top)), nn);
          q[j][i] += nn * (.012f + (j == top) * .016f);
        } else {
          const Sec &c = low[j - top - 1];
          float a = x * 1.2f;
          q[j][i] = c.c + c.a * sinf(a) + c.b * (c.f * cosf(a));
        }
      }
    uint32_t b = (uint32_t)mb->out->v.size();
    for (int j = 0; j < m; j++)
      for (int i = 0; i <= K; i++)
        put(q[j][i], norm(cross(q[j][std::min(i + 1, K)] - q[j][std::max(i - 1, 0)], q[std::max(j - 1, 0)][i] - q[std::min(j + 1, m - 1)][i])),
            {.5f * i / K, .12f * j}, col, M_CLOTH);
    for (int j = 0; j + 1 < m; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + K + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + 1);
      }
  }
  void print(int j0, int j1, float u0, float u1, vec4 uv) {  // picture from the sign atlas wrapped onto the cloth
    const int K = 8;
    uint32_t b = 0;
    for (int j = j0; j <= j1; j++)
      for (int i = 0; i <= K; i++) {
        vec3 nn, p = at(j, lerp(u0, u1, (float)i / K), nn);
        uint32_t k = put(p + nn * .004f, nn, {lerp(uv.x, uv.z, (float)i / K), lerp(uv.y, uv.w, (float)(j - j0) / (j1 - j0))}, {.92f, .92f, .92f}, M_SIGN);
        if (j == j0 && !i) b = k;
      }
    for (int j = 0; j < j1 - j0; j++)
      for (int i = 0; i < K; i++) {
        uint32_t k = b + j * (K + 1) + i;
        mb->tri(k, k + 1, k + K + 2);
        mb->tri(k, k + K + 2, k + K + 1);
      }
  }
};
static vec3 limbAt(vec3 a, vec3 k, vec3 c, float t, vec3 &d) {  // t 0..1 along the first bone, 1..2 along the second, rounded at the joint
  const float w = .30f;
  if (t < 1 - w) {
    d = norm(k - a);
    return lerp(a, k, t);
  }
  if (t > 1 + w) {
    d = norm(c - k);
    return lerp(k, c, t - 1);
  }
  vec3 k0 = lerp(a, k, 1 - w), k1 = lerp(k, c, w);
  float q = (t - 1 + w) / (2 * w);
  d = norm(lerp(k - k0, k1 - k, q));
  return lerp(lerp(k0, k, q), lerp(k, k1, q), q);
}
struct LSec {
  float t, r, f, k;
  vec3 col;
  Mat mat;
};  // limb section: position along the limb, radius, front and back bulge
static void limb(Skin &sk, vec3 a, vec3 k, vec3 c, vec3 s0, vec3 s1, const LSec *q, int n, int seg, int c0, int c1) {
  Sec g[34];
  vec3 prev = s0;
  for (int i = 0; i < n; i++) {
    vec3 d, p = limbAt(a, k, c, q[i].t, d);
    vec3 s = norm(projPlane(q[i].t > 1.2f ? lerp(prev, s1, .35f) : prev, d));
    prev = s;
    g[i] = {p, s * q[i].r, cross(s, d) * q[i].r, q[i].f, q[i].k, q[i].col, q[i].mat};
  }
  sk.tube(g, n, seg, c0, c1);
}
static mat4 frame(vec3 x, vec3 y, vec3 z, vec3 p, float s = 1) {
  mat4 r;
  r.m[0] = x.x * s;
  r.m[1] = x.y * s;
  r.m[2] = x.z * s;
  r.m[4] = y.x * s;
  r.m[5] = y.y * s;
  r.m[6] = y.z * s;
  r.m[8] = z.x * s;
  r.m[9] = z.y * s;
  r.m[10] = z.z * s;
  r.m[12] = p.x;
  r.m[13] = p.y;
  r.m[14] = p.z;
  return r;
}

// Body silhouette by height above the pelvis: half width, front depth, back depth.
static vec3 torso(float v, bool fem) {
  static const float M_[][4] = {{-.17f, .080f, .050f, .055f}, {-.10f, .155f, .098f, .122f}, {0, .166f, .106f, .128f},    {.09f, .154f, .104f, .100f},
                                {.18f, .152f, .108f, .094f},  {.28f, .163f, .121f, .106f},  {.36f, .174f, .126f, .114f}, {.41f, .176f, .112f, .110f},
                                {.45f, .158f, .088f, .092f},  {.483f, .106f, .068f, .076f}, {.512f, .066f, .060f, .060f}},
                     F_[][4] = {{-.17f, .080f, .050f, .058f}, {-.10f, .165f, .094f, .128f}, {0, .164f, .094f, .126f},    {.09f, .138f, .088f, .092f},
                                {.18f, .128f, .092f, .083f},  {.28f, .142f, .128f, .092f},  {.36f, .150f, .118f, .100f}, {.41f, .150f, .098f, .098f},
                                {.45f, .134f, .078f, .084f},  {.483f, .090f, .060f, .068f}, {.512f, .055f, .050f, .052f}};
  const float(*t)[4] = fem ? F_ : M_;
  if (v <= t[0][0]) return {t[0][1], t[0][2], t[0][3]};
  for (int i = 1; i < 11; i++)
    if (v <= t[i][0]) {
      float k = (v - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
      return {lerp(t[i - 1][1], t[i][1], k), lerp(t[i - 1][2], t[i][2], k), lerp(t[i - 1][3], t[i][3], k)};
    }
  return {t[10][1], t[10][2], t[10][3]};
}
static int lodFor(float dist) { return dist < 12 ? 0 : dist < 34 ? 1 : 2; }  // which level of detail suits a person this far from the camera
static void drawPerson(MB &m, const Skel &s, const Look &L, int lod) {       // lod 0 near, 1 middle, 2 far
  const vec3 *j = s.j;
  static Skin sk;
  sk.mb = &m;
  const int Q = L.hero ? 2 : lod ? 0 : 1, sg = Q == 2 ? 20 : Q ? 14 : 8, tt = L.topT;
  const float bk = L.bulk;
  vec3 hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), up = norm(j[J_CHEST] - j[J_PELVIS]), nu = norm(j[J_NECK] - j[J_CHEST]),
       hf = norm(cross(up, hr)), sf = norm(cross(nu, sr)), pv = j[J_PELVIS], ch = j[J_CHEST], hd = j[J_HEAD];
  auto ring = [&](float v, float lo, float ex, vec3 col, Mat mt = M_CLOTH) {  // body cross-section at height v, loosened by a factor plus a margin
    float t = smooth(0, .34f, v);
    vec3 r = norm(lerp(hr, sr, t)), f = norm(lerp(hf, sf, t)), w = torso(v, L.fem);
    w.y += L.belly * .085f * expf(-(v - .13f) * (v - .13f) * 60);
    vec3 c = v < .36f ? pv + up * v : ch + nu * (v - .36f);
    float b = v > .44f ? lerp(1.f, bk, .4f) : bk;
    return Sec{c, r * (w.x * lo * b + ex), f, w.y * lo * b + ex, w.z * lo * b + ex, col, mt};
  };
  float lift = .50f * sat(1 + dot(up, norm(j[J_KNL] + j[J_KNR] - j[J_HIPL] - j[J_HIPR])) - .15f);  // the front of a top rides up as the hips fold
  auto over = [&](Sec c, float v) {  // a hem below the hips hangs over the thighs instead of cutting into them
    if (tt == 3) return c;
    for (int q = 0; q < 2 && v < .03f; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], d = norm(j[q ? J_KNR : J_KNL] - hp),
           o = hp + d * std::min(.22f, std::max(0.f, -v + .01f) / std::max(.35f, -dot(d, up))) - c.c;
      float r = lerp(.090f, .103f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .016f, fe = dot(o, hf) + r, w = len(c.a),
            we = std::min(fabsf(dot(o, hr)) + r, w + .05f);
      c.f = std::max(c.f, std::min(fe, c.f + .10f));
      if (we > w) c.a = c.a * (we / w);
    }
    c.sq = smooth(.06f, -.08f, v) * .9f;
    float up_ = lift * smooth(.10f, -.10f, v);
    c.b = c.b + up * up_;
    c.k *= 1 - .22f * up_;
    return c;
  };
  // a point on the pair of thighs and shins, for coats and skirts that hang around both
  auto drape = [&](float t, float r, vec3 col) {
    vec3 dl, dr, a = limbAt(j[J_HIPL], j[J_KNL], j[J_ANL], t, dl), b = limbAt(j[J_HIPR], j[J_KNR], j[J_ANR], t, dr), d = norm(dl + dr),
                 x = norm(projPlane(hr, d)), y = cross(x, d), q = b - a;
    float h = fabsf(dot(q, x)) * .5f + r, g = fabsf(dot(q, y)) * .5f + r * .92f;
    return Sec{(a + b) * .5f, x * h, y, g, g, col, M_CLOTH};
  };
  Sec g[34];
  LSec l[34];
  int n = 0;
  vec3 T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z))), dk = T * .82f;  // white cloth is kept below burning out in the sun
  sk.lr = lerp(.088f, .100f, sat((L.baggy - 1) / .55f)) * lerp(1.f, bk, .7f) + .012f;
  for (int q = 0; q < 2; q++) {
    sk.la[q] = j[q ? J_HIPR : J_HIPL];
    sk.ld[q] = norm(j[q ? J_KNR : J_KNL] - sk.la[q]);
  }

  if (lod > 1) {  // a small figure: six tubes, a head and whatever has a strong outline
    const bool bare_ = L.skirt || (L.wear & WR_SHORTS);
    vec3 body = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T;
    const float lo = tt == 0 ? 1.06f : tt == 5 ? 1.24f : 1.13f, hem = tt == 3 ? -.10f : tt == 4 ? -.16f : L.skirt ? -.02f : -.09f;
    g[n++] = ring(-.16f, .8f, 0, L.pants);
    g[n++] = ring(-.07f, 1.05f, .004f, L.pants);
    g[n++] = ring(.05f, 1, 0, L.pants);
    if (L.skirt) {
      g[0] = ring(.05f, 1.02f, .004f, L.pants);
      g[1] = drape(.45f, .10f, L.pants);
      g[2] = drape(1.05f, .11f, L.pants * .9f);
    }
    if (tt != 3) sk.tube(g, n, 6, 1, 0);
    n = 0;
    if (tt == 3) {
      g[n++] = drape(.95f, .115f, T * .85f);
      g[n++] = drape(.45f, .115f, T);
    }
    g[n++] = ring(hem, lo, .010f, body * .92f);
    g[n++] = ring(.14f, lo, .010f, body);
    g[n++] = ring(.33f, lo, .010f, body);
    g[n++] = ring(.44f, lo, .006f, T);
    g[n++] = ring(.515f, 1, .002f, T * .9f);
    sk.tube(g, n, 6, 0, 1);
    for (int q = 0; q < 2; q++) {
      vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], f = norm(j[q ? J_TOER : J_TOEL] - an),
           u = norm(projPlane(kn - an, f)), sd = cross(f, u);
      float w = sat((L.baggy - 1) / .55f), r = lerp(1.f, bk, .7f);
      vec3 c = L.skirt ? L.trim : L.pants, c2 = bare_ ? (L.skirt ? L.trim : L.skin) : L.pants;
      const LSec e[] = {{0, .080f * r, 1, 1.2f, c, M_CLOTH},
                        {.5f, lerp(.080f, .098f, w) * r, 1, 1, c, M_CLOTH},
                        {1, lerp(.064f, .087f, w) * r * (bare_ ? .85f : 1), 1, 1, c2, M_CLOTH},
                        {1.95f, (bare_ ? .040f : lerp(.057f, .100f, w)) * r, 1.1f, 1, c2, M_CLOTH}};
      limb(sk, hp, kn, an - u * .02f, hr, sd, e, 4, 5, 0, 0);
      vec3 so = an - u * .045f;
      Sec b[] = {{so - f * .07f, sd * .042f, u * .038f, 1, 1, L.shoe, M_CLOTH}, {so + f * .17f - u * .012f, sd * .044f, u * .022f, 1, 1, L.shoe, M_CLOTH}};
      sk.tube(b, 2, 4);
    }
    for (int q = 0; q < 2; q++) {
      vec3 sh = j[q ? J_SHR : J_SHL] - nu * .02f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f);
      float r = (tt == 0 ? 1.05f : tt == 5 ? 1.4f : 1.2f) * (L.fem ? .88f : 1.f);
      vec3 c = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
      const LSec e[] = {{0, .050f * r, 1, 1, T, M_CLOTH},
                        {.6f, .054f * r, 1, 1, T, M_CLOTH},
                        {1, .044f * r, 1, 1, c, M_CLOTH},
                        {1.7f, .036f * r, 1, 1, c, M_CLOTH},
                        {1.76f, .034f, 1, 1, L.skin, M_SKIN}};
      limb(sk, sh + in * .03f, el, ha, nu, nu, e, 5, 4, 1, 0);
      vec3 d = norm(ha - el);
      Sec h[] = {{ha - d * .05f, nu * .030f, sf * .028f, 1, 1, L.skin, M_SKIN}, {ha + d * .11f, nu * .030f, sf * .022f, 1, 1, L.skin * .95f, M_SKIN}};
      for (Sec &x : h) {
        x.a = norm(projPlane(sf, d)) * .036f;
        x.b = norm(cross(d, x.a)) * .026f;
      }
      sk.tube(h, 2, 4, 0, 1);
    }
    vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw));
    m.X = frame(fw, hu, cross(fw, hu), hd, L.fem ? .95f : 1);
    m.st = S(L.skin, M_SKIN, .55f);
    m.ball({.004f, -.010f, 0}, {.090f, .125f, .074f}, 7, 4);
    m.cyl({-.02f, -.17f, 0}, {-.01f, -.07f, 0}, .055f, .050f, 5, false);
    const float th = L.hairT == 2 ? 1.35f : L.hairT == 3 ? .97f : 1.05f;
    if (L.hatT) {
      m.st = S(L.hat, M_CLOTH, .9f);
      m.ball({-.012f, .062f, 0}, {.110f, L.hatT == 8 ? .16f : .105f, .096f}, 6, 4);
      if (L.hatT > 1 && L.hatT != 5 && L.hatT != 8)
        m.box({L.capBack                    ? -.10f
               : L.hatT == 4 || L.hatT == 3 ? 0
                                            : .10f,
               .040f, 0},
              {L.hatT == 3 || L.hatT == 4 ? .15f : .07f, .006f, L.hatT == 3 || L.hatT == 4 ? .14f : .07f});
    }
    if (!L.hatT || L.fem) {
      m.st = S(L.hair, M_CLOTH, .9f);
      m.ball({-.026f, .030f, 0}, {.088f * th, .108f * th, .082f * th}, 6, 4);
      if (L.hairT == 1 || L.hairT == 5) m.ball({-.050f, -.09f, 0}, {.050f, .13f, .078f}, 5, 3);
    }
    m.X = mat4();
    if (L.bag == 1) {
      m.X = frame(sf, nu, sr, ch);
      m.st = S(L.bagC, M_CLOTH, .9f);
      m.box({-.175f * bk, -.07f, 0}, {.065f, .185f, .135f});
      m.X = mat4();
    } else if (L.bag > 1 && L.bag < 4) {
      m.X = mTrans(j[J_HAR]) * mQuat(qbasis(norm(flat(hf)), {0, 1, 0}));
      m.st = S(L.bagC, M_PLAIN, .6f);
      m.box({0, -.22f, 0}, {.17f, .14f, .045f});
      m.X = mat4();
    }
    return;
  }

  // ---- hips, legs and shoes
  bool bare = L.skirt;
  vec3 pc = tt == 3 ? T : L.pants;
  {  // what a long coat hides has the coat's colour, so nothing dark shows through it in mid stride
    const float V[] = {-.182f, -.165f, -.135f, -.09f, -.03f, .04f, .10f};
    for (float v : V)
      g[n++] = ring(v, (1.02f + lift * (bare || tt == 3 ? 0 : 1.6f) * smooth(-.105f, -.16f, v)) * (v < -.17f ? .72f : 1), .002f, pc * (v < -.17f ? .7f : 1));
    sk.tube(g, n, sg);
    if (!bare && L.topT != 3 && Q) {
      sk.ribbon(5, 6, 0, 0, .012f, .012f, pc * .7f);
    }
  }
  for (int q = 0; q < 2; q++) {
    vec3 hp = j[q ? J_HIPR : J_HIPL], kn = j[q ? J_KNR : J_KNL], an = j[q ? J_ANR : J_ANL], to = j[q ? J_TOER : J_TOEL], leg = norm(an - kn), f = norm(to - an),
         uf = an - j[q ? J_SOR : J_SOL];
    float ul = len(uf);
    uf = ul > .06f && ul < .105f ? uf / ul : -leg;
    uf = norm(projPlane(uf, f));
    vec3 sd = cross(f, uf);
    float b = L.baggy, w = sat((b - 1) / .55f), th = lerp(1.f, bk, .7f) * (L.fem ? 1.03f : 1.f);
    vec3 c = bare ? L.trim : L.pants;
    Mat mt = bare && L.trim.x == L.skin.x ? M_SKIN : M_CLOTH;
    float bend_ = 1 - dot(norm(kn - hp), leg);
    n = 0;
    auto sec = [&](float t, float r, float fr, float kr, float sh) { l[n++] = {t, r, fr, kr, (tt == 3 && t < .7f ? T : c) * sh, mt}; };
    vec3 a0 = hp - norm(kn - hp) * .05f + hf * -.004f, end = an - uf * (bare ? -.01f : lerp(.030f, .046f, w)) + f * (bare ? 0 : .012f * w);
    auto lr = [&](float x, float y) { return lerp(x, y, w) * th; };
    const bool sh_ = L.wear & WR_SHORTS;
    if (bare || sh_) {
      if (sh_) {
        c = L.skin;
        mt = M_SKIN;
        end = an + uf * .01f;
      }
      sec(0, .075f, 1, 1, 1);
      sec(.5f, .072f, 1, 1, 1);
      sec(.85f, .057f, 1, 1, 1);
      sec(1.02f, .052f, 1.1f, .95f, 1);
      sec(1.3f, .050f, .9f, 1.25f, 1);
      sec(1.6f, .043f, .95f, 1.1f, 1);
      sec(1.88f, .034f, 1, 1, 1);
      sec(2, .034f, 1, 1, 1);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, 1);
    }
    if (sh_) {
      n = 0;
      c = L.pants;
      mt = M_CLOTH;
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .084f * th, .95f, 1.38f, 1);
      sec(.3f, lr(.090f, .098f), 1, 1.17f, 1);
      sec(.65f, lr(.086f, .104f), 1.05f, 1, 1);
      sec(.95f, lr(.082f, .110f), 1.08f, 1, .98f);
      sec(1.02f, lr(.083f, .112f), 1.08f, 1, .88f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q ? 14 : 8, 1, 2);
    } else if (!bare) {
      sec(0, .066f * th, 1, 1.35f, .96f);
      sec(.08f, .083f * th, .95f, 1.38f, 1);
      sec(.26f, lr(.088f, .096f), 1.0f, 1.17f, 1);
      sec(.55f, lr(.080f, .098f), 1.05f, 1, 1);
      if (Q) sec(.80f, lr(.070f, .092f), 1.04f, 1, 1);
      sec(1.0f, lr(.064f, .087f), 1.08f + .1f * bend_, .95f - .2f * bend_, 1.04f);
      if (Q) sec(1.2f, lr(.062f, .088f), 1, 1.04f, .98f);
      sec(1.45f, lr(.059f, .092f), .96f, 1.1f, .98f);
      if (Q) {
        float z = w * .006f + .001f;
        sec(1.60f, lr(.057f, .095f), 1, 1.03f, 1);
        sec(1.70f, lr(.056f, .095f) + z * .6f, 1.02f, 1.05f, 1.02f);
        sec(1.745f, lr(.055f, .093f) - z, 1.05f, .97f, .88f);
        sec(1.80f, lr(.055f, .097f) + z * .3f, 1.0f, 1.08f, 1.02f);
        sec(1.85f, lr(.055f, .098f) + z * .3f, 1.10f, 1.02f, 1);
        sec(1.89f, lr(.055f, .096f) - z, 1.12f, .94f, .86f);
      }
      sec(1.95f, lr(.057f, .101f), 1.14f, 1.03f, 1);
      sec(2.0f, lr(.057f, .102f), 1.17f, 1.02f, .92f);
      limb(sk, a0, kn, end, hr, sd, l, n, Q == 2 ? 20 : Q ? 14 : 8, 1, 2);
      if (L.stripes && Q)
        for (float o : {-.022f, .022f}) sk.ribbon(2, n - 1, (q ? 0 : .5f) + o, (q ? 0 : .5f) + o, .008f, .008f, L.trim);
    }
    Finish pal[C_N];
    pal[C_SHOE] = S(L.shoe, L.shoeT == 1 ? M_PLAIN : M_CLOTH, L.shoeT == 1 ? .35f : .8f);
    pal[C_SOLE] = S(L.sole, M_PLAIN, .7f);
    pal[C_TRIM] = S(L.trim, M_CLOTH, .8f);
    pal[C_LACE] = S(L.shoe * .8f, M_CLOTH, .9f);
    pal[C_WHITE] = S(0xeee9dc, M_CLOTH, .9f);
    stamp(m, shoeMesh(L.shoeT, Q), frame(f, uf, sd, an, L.fem ? .90f : 1), pal);
  }
  if (L.skirt) {
    n = 0;
    g[n++] = ring(.10f, 1.03f, .008f, T * .8f);
    g[n++] = ring(.02f, 1.0f, .004f, L.pants);
    g[n++] = ring(-.06f, 1.04f, .010f, L.pants);
    for (float t : {.35f, .65f, .92f, 1.12f}) g[n++] = drape(t, .085f + .022f * t, L.pants * (t > 1.1f ? .9f : 1));
    sk.lap = Q ? n : 0;
    sk.ll = .42f;
    sk.tube(g, n, sg + 2, 1, 2);
    sk.lap = 0;
  }

  // ---- torso
  float lo = 1, ex = .008f;
  const float *V;
  int nv;
  static const float VT[] = {-.125f, -.09f, -.04f, .03f, .10f, .18f, .26f, .33f, .39f, .43f, .462f, .488f, .508f},
                     VS[] = {-.13f, -.06f, .03f, .12f, .22f, .32f, .40f, .45f, .485f, .508f};
  V = Q ? VT : VS;
  nv = Q ? 13 : 10;
  n = 0;
  float hem = tt == 0 ? (L.skirt ? -.02f : -.090f) : tt == 1 ? -.075f : tt == 2 || tt == 3 ? -.10f : tt == 4 ? -.17f : tt == 5 ? -.045f : tt == 6 ? -.055f : 0;
  lo = tt == 0 ? 1.05f : tt == 1 ? 1.10f : tt == 2 ? 1.11f : tt == 3 ? 1.10f : tt == 4 ? 1.07f : tt == 5 ? 1.16f : 1.09f;
  ex = tt == 5 ? .022f : tt == 0 ? .008f + .010f * (L.baggy > 1.3f) : .012f;
  if (tt == 3) {
    for (float t : {.98f, .72f, .46f}) g[n++] = drape(t, .108f * lerp(1.f, bk, .8f) + .014f * t, T * (t > .9f ? .85f : 1));
  }
  if (tt == 5 && Q) {
    const int K = 8;
    for (int i = 0; i <= K; i++) {
      float v = lerp(-.045f, .455f, (float)i / K);
      Sec c = ring(v, lo, i && i < K ? .012f : .004f, T * .74f);
      g[n++] = c;
      if (i < K) {
        for (float o : {.3f, .7f}) g[n++] = ring(v + .0625f * o, lo, ex, T * 1.03f);
      }
    }
    g[n++] = ring(.478f, 1.2f, .024f, T);
    g[n++] = ring(.520f, 1.25f, .030f, T);
    g[n++] = ring(.545f, 1.2f, .022f, T * .9f);
  } else {
    if ((tt == 1 || tt == 6) && Q) {
      g[n++] = over(ring(hem - .012f, 1.03f, .004f, dk), hem);
      g[n++] = over(ring(hem + .028f, 1.03f, .005f, dk), hem + .03f);
    }  // ribbed waistband
    for (int i = 0; i < nv; i++) {
      float v = std::max(V[i], hem + .012f * i * (V[i] < hem));
      if (i && V[i] < hem) continue;
      float r = ex;
      if (tt == 0) r += (.010f - .012f * lift) * smooth(.10f, -.10f, v);
      if (tt == 1 || tt == 6) r += .016f * expf(-(v - .02f) * (v - .02f) * 180);
      if (tt == 4) r += .014f * smooth(.02f, -.17f, v);
      if (v > .47f) r *= .45f;
      g[n++] = over(ring(v, v > .47f ? lerp(lo, 1.f, .7f) : lo, r, T * (v < hem + .01f && tt != 3 ? .88f : 1)), v);
    }
    if (tt == 2 || tt == 3 || tt == 6) {
      g[n++] = ring(.535f, 1.12f, .008f, T * .95f);
      g[n++] = ring(.548f, 1.05f, .003f, T * .8f);
    }  // stand-up collar
  }
  sk.lap = Q ? 6 : 0;
  sk.ll = tt == 3 ? .42f : .24f;
  sk.tube(g, n, sg + 2, tt == 1 || tt == 6 ? 1 : 2, 1);
  sk.lap = 0;
  if ((L.wear & WR_APRON) && Q) {
    Sec c[] = {drape(.30f, .152f, L.trim), drape(.74f, .134f, L.trim)};
    sk.apron(7, c, 2, L.trim);
  }
  int jt = n - 1, bot = tt == 3 ? 2 : 0;
  if (tt == 0 && L.hero) sk.print(6, 8, .75f - .115f, .75f + .115f, Kit::tBoard);
  if (Q) {
    if (tt == 0) {
      Sec c[] = {ring(.500f, 1.06f, .006f, dk), ring(.512f, 1.06f, .007f, dk), ring(.517f, .72f, 0, dk)};
      sk.tube(c, 3, sg);
    } else if (tt == 4) {
      int a = n - 6;
      sk.ribbon(a, jt, .25f, .25f, .004f, .062f, {.86f, .86f, .84f});
      sk.ribbon(a, jt, .25f, .25f, .013f, .012f, L.trim, .009f);
      for (float o : {-1.f, 1.f}) sk.ribbon(a - 1, jt, .25f + o * .004f, .25f + o * .080f, .008f, .016f, T * .72f, .010f);
      sk.ribbon(bot, a, .25f, .25f, .003f, .003f, T * .55f);
    } else if (L.open && tt != 1) {
      sk.ribbon(bot, jt, .25f, .25f, .030f, .050f, L.top2);
      for (float o : {-1.f, 1.f}) sk.ribbon(bot, jt, .25f + o * .038f, .25f + o * .085f, .006f, .012f, T * .74f, .008f);
    } else if (tt != 1) {
      sk.ribbon(bot, jt, .25f, .25f, .006f, .006f, tt == 3 ? T * .6f : vec3{.55f, .55f, .56f}, .005f);
    }
    if (tt == 1 && Q) {
      sk.ribbon(2, 5, .165f, .20f, .004f, .004f, T * .68f);
      sk.ribbon(2, 5, .335f, .30f, .004f, .004f, T * .68f);
    }
    if (tt == 3)
      for (float o : {.13f, .37f}) sk.ribbon(4, 5, o, o, .055f, .055f, T * .8f, .006f);
  }
  if (tt == 1 && L.hatT != 5) {  // hood lying on the shoulders
    static const float H[][4] = {
        {.030f, .478f, .092f, .010f}, {.078f, .500f, .058f, .020f}, {.098f, .518f, .0f, .030f}, {.080f, .512f, -.062f, .042f}, {0, .490f, -.112f, .052f}};
    n = 0;
    for (int i = 0; i < 9; i++) {
      int k = i < 5 ? i : 8 - i;
      float sx = i < 4 ? 1.f : i > 4 ? -1.f : 0;
      vec3 c = ch + sr * (H[k][0] * sx) + nu * (H[k][1] - .36f) + sf * H[k][2];
      g[n].c = c;
      g[n].col = T * (i == 4 ? .92f : 1);
      g[n].a = {H[k][3], 0, 0};
      n++;
    }
    for (int i = 0; i < 9; i++) {
      vec3 d = norm(g[std::min(8, i + 1)].c - g[std::max(0, i - 1)].c), o = norm(projPlane(nu, d));
      float r = g[i].a.x;
      g[i].a = norm(cross(d, o)) * r;
      g[i].b = o * r * .85f;
    }
    sk.tube(g, 9, Q ? 9 : 6);
    if (Q)
      for (float o : {-1.f, 1.f}) {
        vec3 nn = sf;
        m.st = S(0xdedace, M_CLOTH);
        m.cyl(ch + sr * (o * .034f) + nu * .10f + nn * .118f * bk, ch + sr * (o * .040f) - nu * .06f + nn * .150f * bk, .0035f, .0035f, 5);
      }
  }

  // ---- arms and hands
  vec3 slv = tt == 0 ? (L.longS ? L.top2 : L.skin) : T;
  Mat sm = tt == 0 && !L.longS ? M_SKIN : M_CLOTH;
  float am = lerp(1.f, bk, .6f) * (L.fem ? .88f : 1.f), wide = tt == 0              ? (L.longS ? 1.06f : .94f)
                                                               : tt == 5            ? 1.42f
                                                               : tt == 1 || tt == 6 ? 1.26f
                                                               : tt == 4            ? 1.16f
                                                                                    : 1.24f;
  Finish pal[C_N];
  pal[C_SKIN] = S(L.skin, M_SKIN, .55f);
  for (int q = 0; q < 2; q++) {
    vec3 sh = j[q ? J_SHR : J_SHL] - nu * .020f, el = j[q ? J_ELR : J_ELL], ha = j[q ? J_HAR : J_HAL], in = sr * (q ? -1.f : 1.f), a0 = sh + in * .040f;
    vec3 fd = norm(ha - el);
    n = 0;
    bool cuff = sm == M_CLOTH;
    auto sec = [&](float t, float r, float shd = 1, float x = 1) { l[n++] = {t, r * am * wide * x, 1, 1, slv * shd, sm}; };
    sec(0, .030f);
    sec(.07f, .052f);
    sec(.18f, .0605f);
    if (Q) sec(.32f, .0585f);
    sec(.55f, .052f);
    if (tt == 5 && Q) {
      for (float t : {.66f, .80f, .94f, 1.08f, 1.24f, 1.40f, 1.56f, 1.72f, 1.86f}) {
        sec(t - .05f, .044f, .76f, .93f);
        sec(t + .02f, .046f, 1.03f, 1.05f);
      }
      sec(1.95f, .034f, .8f);
    } else {
      if (Q) sec(.80f, .047f);
      sec(1.0f, .044f, 1, 1.03f);
      if (Q) sec(1.2f, .044f, .97f);
      sec(1.45f, .041f);
      sec(1.75f, .035f, 1, cuff ? 1.12f : 1);
      if (cuff && Q) {
        sec(1.88f, .032f, 1, 1.18f);
        sec(1.90f, .030f, .8f, 1.0f);
      }
      sec(1.985f, .0290f, cuff ? .8f : 1, cuff ? 1.02f : .95f);
    }
    limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 16 : Q ? 11 : 7, 1, cuff ? 2 : 1);
    if (L.stripes && Q && tt != 0)
      for (float o : {-.03f, .03f}) sk.ribbon(1, n - 2, .25f + o, .25f + o, .006f, .006f, L.trim);
    if (tt == 0) {
      n = 0;
      float z = L.baggy > 1.3f ? 1.f : .6f;
      for (vec2 v : {vec2{0, .034f}, vec2{.07f, .060f}, vec2{.18f, .069f}, vec2{.38f, .071f + .005f * z}, vec2{.60f, .072f + .010f * z},
                     vec2{.72f + .1f * z, .073f + .013f * z}})
        l[n++] = {v.x, v.y * am, 1, 1, T * (v.x > .7f ? .88f : 1), M_CLOTH};
      limb(sk, a0, el, ha, nu, nu, l, n, Q == 2 ? 18 : Q ? 12 : 8, 1, 2);
    }
    vec3 pm = j[q ? J_PMR : J_PML] - ha;
    float pl = len(pm), grip = sat((pl - .075f) / .04f);
    if (pl < .05f || pl > .135f) {
      pm = restPalm(fd, sf, nu, q);
      grip = 0;
    } else
      pm = pm / pl;
    if (L.bag > 1 && L.bag < 4 && q) grip = 1;
    if (L.hold && !q) grip = 1;
    vec3 hx = projPlane(fd, pm);
    if (len(hx) < .15f) hx = projPlane(-nu, pm);
    hx = norm(hx);
    stamp(m, handMesh(grip > .5f, Q), frame(hx, -pm, q ? cross(-pm, hx) : cross(hx, -pm), ha, L.fem ? .84f : .93f), pal);
    if (L.hold == 1 && !q) {
      m.X = frame(hx, -pm, cross(hx, -pm), ha);
      m.st = S(0x2a2c34, M_PLAIN, .4f);
      m.roundBox({.075f, -.034f, .01f}, {.055f, .011f, .022f}, .006f);
      m.st = S(0x9fb8a0, M_PLAIN, .3f, .1f);
      m.box({.095f, -.046f, .01f}, {.018f, .002f, .015f});
      m.X = mat4();
    }
    if (L.hold == 2 && !q) {
      vec3 c = ha + hx * .06f + pm * .045f;
      m.st = S(0x2f5fa8, M_PLAIN, .6f);
      m.cyl(c - vec3{0, .05f, 0}, c + vec3{0, .055f, 0}, .028f, .037f, 12);
      m.st = S(0xf2efe6, M_PLAIN, .5f);
      m.cyl(c + vec3{0, .055f, 0}, c + vec3{0, .064f, 0}, .040f, .038f, 12);
    }
    if (q && (L.bag == 2 || L.bag == 3)) {
      vec3 h = ha + hx * .085f + pm * .02f, f = norm(flat(hf)), e = L.fem ? vec3{0, .05f, 0} : vec3{};
      m.X = mTrans(h) * mQuat(qbasis(f, {0, 1, 0}));
      if (L.bag == 2) {
        m.st = S(L.bagC, M_PLAIN, .7f);
        Ring b[] = {{{0, -.40f, 0}, {.125f, 0, 0}, {0, 0, .055f}, L.bagC * .85f, M_PLAIN},
                    {{0, -.30f, 0}, {.135f, 0, 0}, {0, 0, .062f}, L.bagC, M_PLAIN},
                    {{0, -.10f, 0}, {.150f, 0, 0}, {0, 0, .050f}, L.bagC, M_PLAIN}};
        for (auto &r : b) r.c += e;
        m.loft(b, 3, 16, true, .35f);
        m.st = S(0xe8e2d2, M_PLAIN);
        for (float o : {-1.f, 1.f}) {
          m.cyl({-.055f, -.10f, o * .03f}, {-.015f, 0, 0}, .003f, .003f, 4, false);
          m.cyl({.055f, -.10f, o * .03f}, {.015f, 0, 0}, .003f, .003f, 4, false);
          m.box(vec3{0, -.24f, o * .062f} + e, {.055f, .035f, .002f});
        }
      } else {
        m.st = S(L.bagC, M_PLAIN, .45f);
        m.roundBox({0, -.185f, 0}, {.205f, .140f, .042f}, .014f);
        m.st = S(0xc9a24a, M_METAL, .3f, 0, .9f);
        for (float o : {-.11f, .11f}) m.box({o, -.085f, .0f}, {.012f, .012f, .044f});
        m.st = S(0x1a1a1c, M_PLAIN, .5f);
        m.box({0, -.012f, 0}, {.055f, .010f, .012f});
        for (float o : {-.048f, .048f}) m.box({o, -.03f, 0}, {.007f, .022f, .010f});
      }
      m.X = mat4();
    }
  }

  // ---- neck and head
  vec3 fw = norm(j[J_LOOK] - hd), hu = norm(projPlane(norm(hd - j[J_NECK]), fw)), rt = cross(fw, hu), nx = norm(projPlane(sr, hu)), nz = cross(hu, nx);
  float nr = (L.fem ? .043f : .053f) * lerp(1.f, bk, .35f);
  {
    Sec c[] = {{ch + nu * .115f, sr * (nr * 1.25f), sf * (nr * 1.2f), 1, 1, L.skin * .8f, M_SKIN},
               {ch + nu * .155f - sf * .004f, sr * nr, sf * nr, 1, 1.05f, L.skin * .88f, M_SKIN},
               {lerp(j[J_NECK], hd, .30f) - fw * .012f, nx * nr, nz * nr, 1, 1.0f, L.skin * .92f, M_SKIN},
               {hd - hu * .060f - fw * .014f, nx * (nr * 1.04f), nz * (nr * 1.02f), 1, 1.02f, L.skin * .95f, M_SKIN},
               {hd - hu * .025f - fw * .010f, nx * (nr * .9f), nz * (nr * .9f), 1, 1.1f, L.skin * .95f, M_SKIN}};
    sk.tube(c, 5, Q ? 14 : 7, 0, 0);
  }
  mat4 X = frame(fw, hu, rt, hd, L.fem ? .95f : 1);
  vec3 stub = lerp(L.skin, L.hair, .30f);
  pal[C_LIP] = S(lerp(L.skin * .88f, L.fem ? vec3{.62f, .18f, .18f} : vec3{.55f, .28f, .24f}, L.fem ? .42f : .20f), M_SKIN, .5f);
  pal[C_GOAT] = L.beard == 1 || L.beard == 2 ? S(L.hair, M_CLOTH, .9f) : S(L.beard == 3 ? stub : L.skin, M_SKIN, .55f);
  pal[C_BEARD] = L.beard == 2 ? S(L.hair, M_CLOTH, .9f) : S(L.beard == 3 ? stub : L.skin, M_SKIN, .55f);
  pal[C_WHITE] = S(0xe6e0d8, M_PLAIN, .4f);
  pal[C_IRIS] = S(0x1c120c, M_PLAIN, .3f);
  pal[C_HAIR] = S(L.hair, M_CLOTH, .8f);
  pal[C_HAT] = S(L.hat, M_CLOTH, .92f);
  pal[C_HAT2] = L.hatT == 6 ? S({.022f, .022f, .026f}, M_PLAIN, .28f) : S(L.hat * (L.hatT == 4 ? .4f : .75f), M_CLOTH, .9f);
  pal[C_TRIM] = L.hatT == 6 ? S(0xc9a24a, M_METAL, .3f, 0, .9f) : S(L.hat, M_CLOTH, .9f);
  if (L.hatT == 7) pal[C_HAT] = S(L.hat, M_PLAIN, .35f);
  pal[C_TIP] = S(lerp(L.hair, vec3{.88f, .74f, .42f}, .75f), M_CLOTH, .8f);
  stamp(m, headMesh(Q, L.fem), X, pal);
  if (L.hatT != 5 && !(L.hairT == 3 && L.hatT == 1)) stamp(m, hairMesh(L.hairT, L.hatT > 0, !Q), X, pal);
  if (L.hatT == 2 && L.capBack)
    stamp(m, hatMesh(2, Q), X * frame({-1, 0, 0}, {0, 1, 0}, {0, 0, -1}, {.004f, .008f, 0}), pal);
  else if (L.hatT)
    stamp(m, hatMesh(L.hatT, Q), X, pal);
  if (Q) {
    m.X = X;
    if (L.glasses) {
      m.st = S(0x15151a, M_PLAIN, .25f);
      for (float o : {-1.f, 1.f}) {
        m.roundBox({.088f, .014f, o * .032f}, {.004f, .015f, .023f}, .003f);
        m.box({.040f, .018f, o * .0765f}, {.050f, .003f, .002f});
      }
      m.box({.094f, .018f, 0}, {.003f, .003f, .012f});
    }
    if (L.phones) {
      m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
      vec3 a{-.01f, .0f, .088f};
      for (int i = 0; i < 10; i++) {
        float t = PI * (i + 1) / 10;
        float r = L.hatT == 1 || L.hairT == 2 ? 1.12f : 1;
        vec3 b{-.01f, .152f * sinf(t) * r, .088f * cosf(t) + 0.f};
        m.cyl(a, b, .005f, .005f, 5, false);
        a = b;
      }
      for (float o : {-1.f, 1.f}) {
        m.st = S(0x17171a, M_PLAIN, .6f);
        m.cyl({-.008f, .002f, o * .076f}, {-.008f, .002f, o * .098f}, .034f, .030f, 12);
        m.st = S(L.trim, M_PLAIN, .4f);
        m.cyl({-.008f, .002f, o * .098f}, {-.008f, .002f, o * .101f}, .018f, .016f, 10);
      }
    }
    m.X = mat4();
  }

  // ---- extras
  if (L.wear) {
    const int w = L.wear;
    auto band = [&](float v0, float v1, float lo_, float ex_, vec3 col) {
      Sec c[] = {ring(v0, lo_, ex_ - .003f, col * .8f), ring(v0 + .004f, lo_, ex_, col), ring(v1 - .004f, lo_, ex_, col),
                 ring(v1, lo_, ex_ - .003f, col * .8f)};
      sk.tube(c, 4, sg + 2, 0, 0);
    };
    auto front = [&](float v) {
      vec3 t = torso(v, L.fem);
      return t.y * lo * bk + ex + L.belly * .092f * lo * bk * expf(-(v - .13f) * (v - .13f) * 60);
    };
    auto on = [&](float x, float v, float z) { return pv + up * std::min(v, .36f) + nu * std::max(0.f, v - .36f) + sr * x + sf * (z * front(v)); };
    if (w & WR_VEST) {
      Sec c[9];
      int k = 0;
      for (float v : {-.075f, -.02f, .06f, .14f, .22f, .30f, .37f, .42f, .455f}) c[k++] = ring(v, lo * 1.03f, ex + .012f, {.80f, .27f, .03f});
      sk.tube(c, 9, sg + 2, 2, 2);
      if (Q) {
        for (float o : {-1.f, 1.f}) sk.ribbon(0, 8, .25f + o * .095f, .25f + o * .085f, .017f, .017f, {.62f, .64f, .62f});
        sk.ribbon(0, 8, .25f, .25f, .004f, .004f, {.12f, .12f, .10f});
      }
      band(.03f, .065f, lo * 1.03f, ex + .017f, {.62f, .64f, .62f});
    }
    if ((w & (WR_BELT | WR_POUCH)) && Q) {
      band(w & WR_BELT ? -.008f : .012f, w & WR_BELT ? .040f : .036f, tt == 0 ? 1.06f : 1.10f, ex + .012f, {.030f, .029f, .032f});
      mat4 B = frame(hf, up, hr, pv);
      vec3 t = torso(.02f, L.fem) * bk;
      m.X = B;
      if (w & WR_BELT) {
        m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
        m.box({t.y * 1.1f + .022f, .016f, 0}, {.004f, .017f, .024f});
        m.st = S(0x17171a, M_PLAIN, .45f);
        m.roundBox({.010f, -.055f, t.x * 1.1f + .036f}, {.038f, .078f, .017f}, .008f);
        m.st = S(0x0f0f11, M_PLAIN, .5f);
        m.roundBox({-.018f, .034f, t.x * 1.1f + .038f}, {.018f, .034f, .013f}, .004f);
        m.st = S(0x1c1c20, M_PLAIN, .5f);
        m.roundBox({-.035f, .018f, -t.x * 1.1f - .030f}, {.022f, .056f, .015f}, .004f);
        m.cyl({-.045f, .07f, -t.x * 1.1f - .030f}, {-.045f, .14f, -t.x * 1.1f - .030f}, .005f, .004f, 6);
        for (float o : {-1.f, 1.f}) m.roundBox({t.y * .9f + .016f, .008f, o * t.x * .62f}, {.012f, .026f, .024f}, .005f);
        m.roundBox({-t.z * 1.1f - .020f, .010f, .05f}, {.014f, .028f, .030f}, .005f);
      } else {
        m.st = S(L.bagC, M_CLOTH, .85f);
        m.roundBox({t.y * 1.1f + .052f + L.belly * .05f, .005f, .02f}, {.036f, .052f, .092f}, .022f);
        m.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
        m.box({t.y * 1.1f + .088f + L.belly * .05f, .030f, .02f}, {.002f, .002f, .070f});
      }
      m.X = mat4();
    }
    if ((w & WR_BADGE) && Q) {
      vec3 c = on(-.072f, .365f, .97f);
      m.X = frame(sf, nu, sr, c);
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      m.ball({0, 0, 0}, {.007f, .024f, .019f}, 8, 6);
      m.box({-.002f, -.002f, .144f}, {.004f, .006f, .026f});
      m.X = mat4();
    }
    if ((w & WR_PATCH) && Q)
      for (int q = 0; q < 2; q++) {
        vec3 a = j[q ? J_SHR : J_SHL], b = j[q ? J_ELR : J_ELL], d = norm(b - a), o = norm(projPlane(sr * (q ? 1.f : -1.f) + sf * .15f, d));
        m.X = frame(o, -d, cross(o, -d), lerp(a, b, .36f) + o * (.0535f * am * wide));
        m.st = S(0x24427e, M_CLOTH, .8f);
        m.ball({0, 0, 0}, {.006f, .036f, .029f}, 8, 6);
        m.st = S(0xd2aa48, M_CLOTH, .7f);
        m.ball({.003f, .004f, 0}, {.005f, .018f, .014f}, 7, 5);
        m.X = mat4();
      }
    if ((w & WR_TIE) && Q) {
      vec3 a = on(0, .455f, 1.0f) + sf * .006f, e = on(0, .385f, 1.0f) + sf * .012f, b = on(0, .28f, 1.0f) + sf * .012f, c = on(0, .08f, 1.0f) + sf * .016f,
           d = on(0, .185f, 1.0f) + sf * .016f;
      Sec t[] = {{a, sr * .015f, sf * .010f, 1, 1, L.trim},
                 {lerp(a, e, .4f), sr * .009f, sf * .007f, 1, 1, L.trim * .85f},
                 {e, sr * .015f, sf * .005f, 1, 1, L.trim},
                 {b, sr * .021f, sf * .005f, 1, 1, L.trim},
                 {d, sr * .025f, sf * .005f, 1, 1, L.trim},
                 {c, sr * .029f, sf * .005f, 1, 1, L.trim},
                 {c - up * .035f, sr * .003f, sf * .004f, 1, 1, L.trim}};
      sk.tube(t, 7, 6);
      m.st = S(T * 1.08f, M_CLOTH, .9f);
      for (float o : {-1.f, 1.f}) {
        m.X =
            frame(norm(sf + sr * o * .5f), norm(nu + sr * o * .5f), norm(cross(norm(sf + sr * o * .5f), norm(nu + sr * o * .5f))), on(o * .036f, .470f, 1.0f));
        m.box({0, 0, 0}, {.004f, .016f, .028f});
      }
      m.X = mat4();
    }
    if ((w & WR_BRASS) && Q) {
      m.st = S(0xd2aa48, M_METAL, .25f, 0, .95f);
      for (float v : {.02f, .11f, .20f, .29f})
        for (float o : {-1.f, 1.f}) m.ball(on(o * (.040f + .06f * v), v, 1.02f), {.0085f, .0085f, .0085f}, 7, 5);
      for (float o : {-1.f, 1.f}) {
        vec3 a = j[o > 0 ? J_SHR : J_SHL];
        m.X = frame(sf, nu, sr, a + nu * (.040f * bk) - sr * (o * .035f));
        m.roundBox({0, 0, 0}, {.035f, .006f, .052f}, .005f);
        m.X = mat4();
      }
    }
    if ((w & WR_SCARF) && Q) {
      vec3 sc = L.top2;
      Sec c[] = {ring(.492f, 1.25f, .012f, sc * .8f), ring(.510f, 1.55f, .020f, sc), ring(.535f, 1.55f, .022f, sc), ring(.560f, 1.30f, .014f, sc * .9f),
                 ring(.566f, 1.10f, .004f, sc * .6f)};
      sk.tube(c, 5, sg, 0, 0);
      vec3 a = on(.030f, .47f, 1.10f), b = on(.045f, .28f, 1.10f), e = on(.050f, .10f, 1.10f);
      Sec t[] = {{a, sr * .030f, sf * .016f, 1, 1, sc}, {b, sr * .038f, sf * .010f, 1, 1, sc}, {e, sr * .040f, sf * .008f, 1, 1, sc * .9f}};
      sk.tube(t, 3, 8);
    }
    if ((w & WR_CAMERA) && Q) {
      vec3 c = on(0, .20f, 1) + sf * .040f, a = on(-.075f, .47f, .55f), b = on(.075f, .47f, .55f);
      for (float o : {-1.f, 1.f}) {
        vec3 p0 = c + sr * (o * .062f) + nu * .03f, p1 = o < 0 ? a : b;
        Sec t[] = {{p0, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {lerp(p0, p1, .5f) + sf * .015f, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {p1, sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}},
                   {ch + nu * .15f - sf * .06f + sr * (o * .02f), sr * .007f, sf * .003f, 1, 1, {.03f, .03f, .035f}}};
        sk.tube(t, 4, 5);
      }
      m.X = frame(sf, nu, sr, c);
      m.st = S(0x1a1a1e, M_PLAIN, .45f);
      m.roundBox({0, 0, 0}, {.024f, .036f, .064f}, .007f);
      m.st = S(0xa8acb2, M_METAL, .35f, 0, .8f);
      m.box({0, .038f, 0}, {.020f, .006f, .050f});
      m.st = S(0x101014, M_PLAIN, .3f);
      m.cyl({.02f, -.004f, .008f}, {.062f, -.004f, .008f}, .028f, .026f, 14);
      m.st = S(0x3a4a68, M_PLAIN, .1f);
      m.cyl({.0615f, -.004f, .008f}, {.063f, -.004f, .008f}, .020f, .020f, 12);
      m.X = mat4();
    }
  }

  // ---- bags worn on the body
  auto P3 = [&](float x, float y, float z) { return ch + sr * x + nu * y + sf * z; };
  float dp = bk * (tt == 5 ? 1.25f : tt == 0 ? 1.08f : 1.18f);
  auto strap = [&](std::initializer_list<vec3> p, vec3 col, float w) {
    n = 0;
    for (auto &q : p) g[n++].c = q;
    for (int i = 0; i < n; i++) {
      vec3 d = norm(p.begin()[std::min(n - 1, i + 1)] - p.begin()[std::max(0, i - 1)]), o = norm(projPlane(p.begin()[i] - (ch - nu * .02f), d));
      g[i].a = cross(d, o) * w;
      g[i].b = o * .007f;
      g[i].f = g[i].k = 1;
      g[i].col = col;
      g[i].mat = M_CLOTH;
    }
    sk.tube(g, n, 6);
  };
  if (L.bag == 1) {
    m.X = frame(sf, nu, sr, ch);
    float b = -.110f * dp;
    Ring r[] = {{{b - .06f, -.275f, 0}, {.050f, 0, 0}, {0, 0, .115f}, L.bagC * .8f}, {{b - .068f, -.24f, 0}, {.078f, 0, 0}, {0, 0, .140f}, L.bagC},
                {{b - .070f, -.08f, 0}, {.082f, 0, 0}, {0, 0, .146f}, L.bagC},       {{b - .060f, .06f, 0}, {.072f, 0, 0}, {0, 0, .138f}, L.bagC},
                {{b - .045f, .115f, 0}, {.045f, 0, 0}, {0, 0, .110f}, L.bagC},       {{b - .035f, .13f, 0}, {.012f, 0, 0}, {0, 0, .06f}, L.bagC * .9f}};
    m.loft(r, 6, Q ? 18 : 10, true, .62f);
    if (Q) {
      Ring k[] = {{{b - .120f, -.235f, 0}, {.030f, 0, 0}, {0, 0, .100f}, L.bagC * .85f},
                  {{b - .128f, -.20f, 0}, {.044f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .128f, -.10f, 0}, {.042f, 0, 0}, {0, 0, .112f}, L.bagC * .92f},
                  {{b - .120f, -.065f, 0}, {.020f, 0, 0}, {0, 0, .100f}, L.bagC * .7f}};
      m.loft(k, 4, 14, true, .6f);
      m.st = S(0xc8ccd0, M_METAL, .3f, 0, .8f);
      m.box({b - .170f, -.10f, .05f}, {.004f, .016f, .004f});
    }
    m.X = mat4();
    for (float o : {-1.f, 1.f})
      strap({P3(o * .080f, .02f, -.115f * dp), P3(o * .092f, .106f, -.07f * dp), P3(o * .098f, .120f * lerp(1, bk, .3f), .015f),
             P3(o * .104f, .065f, .098f * dp), P3(o * .118f, -.02f, .128f * dp), P3(o * .150f, -.11f, .085f * dp), P3(o * .172f * bk, -.17f, .0f)},
            L.bagC * .8f, .021f);
  }
  if (L.bag == 4) {
    vec3 b = pv - hr * (.215f * bk) - up * .02f - hf * .02f;
    strap({P3(.070f, .11f, .0f) - sr * .15f, P3(-.10f, .10f, .07f * dp), P3(-.135f, -.05f, .115f * dp), b + hf * .09f + up * .10f}, L.bagC * .7f, .011f);
    strap({P3(.070f, .11f, .0f) - sr * .15f, P3(-.10f, .10f, -.07f * dp), P3(-.14f, -.08f, -.115f * dp), b - hf * .09f + up * .10f}, L.bagC * .7f, .011f);
    m.X = frame(hf, up, hr, b);
    m.st = S(L.bagC, M_PLAIN, .5f);
    m.roundBox({0, 0, 0}, {.130f, .095f, .042f}, .022f);
    m.st = S(L.bagC * .75f, M_PLAIN, .5f);
    m.roundBox({0, .035f, -.036f}, {.120f, .050f, .012f}, .008f);
    m.X = mat4();
  }
}

// ---- the board: deck with kicks and concave, grip, graphic, trucks, wheels ----
static const float DECK_Y = .105f, BOARD_HALF = .405f;
static void buildBoard(MB &m, vec4 graphic) {
  const int N = 26, K = 8;
  auto prof = [](float x) {
    float a = fabsf(x);
    return a > .245f ? powf((a - .245f) / .16f, 1.5f) * .062f : 0.f;
  };
  auto wid = [](float x) {
    float a = fabsf(x), e = .30f;
    return a > e ? .103f * sqrtf(std::max(0.f, 1 - powf((a - e) / (BOARD_HALF - e), 2.3f))) : .103f;
  };
  for (int side = 0; side < 2; side++)
    for (int i = 0; i < N; i++)
      for (int k = 0; k < K; k++) {
        float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
        float v0 = -1 + 2.f * k / K, v1 = v0 + 2.f / K;
        auto P = [&](float x, float v) { return vec3{x, DECK_Y + prof(x) + .007f * v * v - (side ? .012f : 0), v * wid(x)}; };
        vec3 a = P(x0, v0), b = P(x1, v0), c = P(x1, v1), d = P(x0, v1);
        if (side) {
          m.st = S({1, 1, 1}, M_SIGN, .3f, 0, 1);
          auto U = [&](vec3 p) { return vec2{lerp(graphic.x, graphic.z, p.x / (2 * BOARD_HALF) + .5f), lerp(graphic.y, graphic.w, p.z / .206f + .5f)}; };
          vec3 n{0, -1, 0};
          uint32_t q = m.vert(a, n, U(a));
          m.vert(b, n, U(b));
          m.vert(c, n, U(c));
          m.vert(d, n, U(d));
          m.tri(q, q + 1, q + 2);
          m.tri(q, q + 2, q + 3);
        } else {
          m.st = S(0x1a1a1c, M_GRIP, .95f);
          m.quad(d, c, b, a);
        }
      }
  m.st = S(0xd8a860, M_PLAIN, .6f);
  for (int s = -1; s <= 1; s += 2)
    for (int i = 0; i < N; i++) {
      float x0 = lerp(-BOARD_HALF, BOARD_HALF, (float)i / N), x1 = lerp(-BOARD_HALF, BOARD_HALF, (float)(i + 1) / N);
      vec3 a{x0, DECK_Y + prof(x0) + .007f, s * wid(x0)}, b{x1, DECK_Y + prof(x1) + .007f, s * wid(x1)}, dn{0, -.012f, 0};
      m.quad(a + dn, b + dn, b, a);
    }
  for (float s : {-.215f, .215f}) {
    m.st = S(0xb8bcc2, M_METAL, .3f, 0, .95f);
    m.box({s, DECK_Y - .018f, 0}, {.042f, .006f, .028f});
    m.box({s - sgn(s) * .008f, DECK_Y - .038f, 0}, {.018f, .02f, .016f});
    m.cyl({s, .030f, -.07f}, {s, .030f, .07f}, .012f, .012f, 8);
    m.st = S(0xf2efe6, M_PLAIN, .35f);
    for (float w : {-.086f, .086f}) {
      m.cyl({s, .0275f, w - .017f}, {s, .0275f, w + .017f}, .0275f, .0275f, 16);
      m.st = S(0xb8bcc2, M_METAL, .3f, 0, .9f);
      m.cyl({s, .0275f, w - .019f}, {s, .0275f, w + .019f}, .011f, .011f, 8);
      m.st = S(0xf2efe6, M_PLAIN, .35f);
    }
    m.st = S(0xc8ccd0, M_METAL, .3f, 0, .9f);
    for (float a : {-.03f, .03f})
      for (float b : {-.018f, .018f}) m.box({s + a, DECK_Y + .002f, b}, {.004f, .0015f, .004f});
  }
}

// ---- skater pose: a vector of parameters, every one eased toward a target ----
// Feet are given on the deck: along the board, height over the grip, across toward the toes, then yaw toward the nose, pitch (toe up) and roll.
enum PoseP {
  P_CROUCH,
  P_BEND,
  P_TILT,
  P_TWIST,
  P_HIPTW,
  P_SHX,
  P_SHZ,
  P_LX,
  P_LY,
  P_LZ,
  P_LYAW,
  P_LPIT,
  P_LROL,
  P_RX,
  P_RY,
  P_RZ,
  P_RYAW,
  P_RPIT,
  P_RROL,
  P_ALX,
  P_ALY,
  P_ALZ,
  P_ARX,
  P_ARY,
  P_ARZ,
  P_GRAB,
  P_N
};
struct Pose {
  float v[P_N] = {};
  float &operator[](int i) { return v[i]; }
  float operator[](int i) const { return v[i]; }
};
static Pose restPose() {
  Pose p;
  p[P_CROUCH] = .15f;
  p[P_BEND] = .20f;
  p[P_TWIST] = .55f;
  p[P_HIPTW] = .12f;
  p[P_LX] = .20f;
  p[P_RX] = -.25f;
  p[P_LYAW] = .50f;
  p[P_RYAW] = .06f;
  p[P_ALX] = .14f;
  p[P_ALY] = -.46f;
  p[P_ALZ] = .12f;
  p[P_ARX] = -.12f;
  p[P_ARY] = -.47f;
  p[P_ARZ] = .10f;
  return p;
}
static float deckRise(float x) {
  float a = fabsf(x);
  return a > .245f ? powf((std::min(a, BOARD_HALF) - .245f) / .16f, 1.5f) * .062f : 0.f;
}
// Board frame: F toward the front (left) foot, U out of the deck, T = toe side. `body` is the up axis the rider balances around.
static Skel skaterSkel(const Pose &p, vec3 board, quat bq, vec3 body, vec3 look, vec3 grabPt) {
  vec3 F = qrot(bq, {1, 0, 0}), U = qrot(bq, {0, 1, 0}), T = qrot(bq, {0, 0, 1});
  BodyIn b;
  vec3 top = board + U * DECK_Y;
  vec3 Bt = norm(projPlane(T, body)), Bf = norm(cross(body, Bt));
  if (dot(Bf, F) < 0) Bf = -Bf;
  auto foot = [&](const float *q, vec3 &an, vec3 &toe, vec3 &up) {  // pitching pivots on the ball or the heel; a standing foot follows the kick of the deck
    float on = smooth(.09f, .01f, fabsf(q[1])), r0 = deckRise(q[0] - .035f), r1 = deckRise(q[0] + .035f), rl = q[5] - on * atanf((r1 - r0) / .07f),
          sp = sinf(q[4]), cp = cosf(q[4]);
    vec3 d0 = norm(T * cosf(q[3]) + F * sinf(q[3])), n = norm(U * cosf(rl) + F * sinf(rl));
    d0 = norm(projPlane(d0, n));
    vec3 c = top + F * q[0] + U * (q[1] + on * (.006f + std::max(r0, r1) * .8f)) + T * q[2], d = d0 * cp + n * sp;
    up = n * cp - d0 * sp;
    float pv = q[4] < 0 ? .065f : -.105f;
    vec3 at = c + d0 * pv;
    an = at - d * (pv + .055f) + up * ANKLE;
    toe = an + d * .15f;
  };
  foot(&p.v[P_LX], b.anL, b.toeL, b.upL);
  foot(&p.v[P_RX], b.anR, b.toeR, b.upR);
  float cr = p[P_CROUCH], h = lerp(.845f, .36f, cr);
  vec3 mid = top + U * ANKLE;
  float ht = p[P_HIPTW], tw = p[P_TWIST], bd = p[P_BEND];
  b.up = norm(body - Bf * p[P_TILT] * .6f);
  b.hipR = norm(-Bf * cosf(ht) + Bt * sinf(ht));
  b.pelvis = mid + body * h - (Bt * cosf(ht) + Bf * sinf(ht)) * (.04f + .19f * cr) + Bf * p[P_SHX] + Bt * p[P_SHZ];
  for (int it = 0; it < 4; it++)
    for (int q = 0; q < 2; q++) {
      vec3 hp = b.pelvis + b.hipR * (q ? .095f : -.095f) - b.up * .03f, d = (q ? b.anR : b.anL) - hp;
      float l = len(d);
      if (l > .842f) b.pelvis += d * (1 - .842f / l);
    }  // never leave a foot out of reach
  vec3 fd = norm(Bt * cosf(tw * .8f) + Bf * sinf(tw * .8f));
  b.spine = norm(body * cosf(bd) + fd * sinf(bd) - Bf * p[P_TILT]);
  b.shR = norm(projPlane(-Bf * cosf(tw) + Bt * sinf(tw), b.spine));
  float g = sat(fabsf(p[P_GRAB])), go = sgn(dot(grabPt - board, T));
  bool rt = p[P_GRAB] > 0;
  vec3 gw = grabPt + T * (go * .024f) + U * .060f;  // wrist just outside the edge, fingers under the deck
  for (int it = 0; it < 6 && g > .01f; it++) {
    vec3 sh = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (rt ? .185f : -.185f), d = gw - sh;
    float e = std::max(0.f, len(d) - .535f) * g;
    d = norm(d);
    b.pelvis += d * (e * .55f);
    b.spine = norm(b.spine + projPlane(d, b.spine) * (e * 1.5f));
    b.shR = norm(projPlane(b.shR + d * (rt ? e : -e), b.spine));
  }  // the body folds until the arm is long enough
  {
    vec3 f = norm(cross(body, b.shR)), v = norm(projPlane(look, body));
    float a = atan2f(dot(cross(v, f), body), dot(f, v)), m = clampf(a, -1.25f, 1.25f);
    b.look = norm((f * cosf(m) + cross(f, body) * sinf(m)) * len(projPlane(look, body)) + body * dot(look, body));
  }  // the neck only turns so far
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f, sl = ch - b.shR * .185f, sr = ch + b.shR * .185f;
  b.haL = sl + Bf * p[P_ALX] + body * p[P_ALY] + Bt * p[P_ALZ];
  b.haR = sr + Bf * p[P_ARX] + body * p[P_ARY] + Bt * p[P_ARZ];
  if (g > .01f) {
    vec3 &ha = rt ? b.haR : b.haL;
    ha = lerp(ha, gw, g);
    if (g > .5f) (rt ? b.pmR : b.pmL) = T * (-go * .118f);
  }
  vec3 tl = norm(b.toeL - b.anL), trr = norm(b.toeR - b.anR);
  b.kneeL = projPlane(tl, U) - Bf * .12f + body * .1f;
  b.kneeR = projPlane(trr, U) + Bf * .02f + body * .1f;
  b.elbL = -Bt * .7f - body * .7f + Bf * .35f;
  b.elbR = -Bt * .7f - body * .7f - Bf * .35f;
  return solveBody(b);
}

// ---- walking, jogging, sprinting ----
struct Move {
  float phase = 0, speed = 0, dir = 0, lean = 0, acc = 0, crouch = 0;
};  // dir: way of travel relative to the facing (strafing, backing up); lean: sideways into a turn; acc: -1 braking .. 1 setting off
// Metres covered by one cycle of two steps. Advance phase by speed * dt * TAU / strideOf(speed) and planted feet stay where they are.
static float strideOf(float v) {
  static const float T[][2] = {{0, 1.32f}, {1.6f, 1.32f}, {2.4f, 1.72f}, {3.9f, 2.45f}, {5.5f, 3.2f}, {7.2f, 3.9f}, {9, 4.5f}};
  return v < 1.6f ? 1.32f : curve(T, 7, v);
}
static vec3 shoulderAt(const BodyIn &b, int q) { return b.pelvis + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + b.shR * (q ? b.shW : -b.shW); }
static BodyIn moveBody(vec3 p, float yaw, const Move &m, const Look &L, float tm) {
  BodyIn b;
  const bool back = fabsf(m.dir) > 1.95f;
  const float dir = back ? wrapPi(m.dir + PI) : m.dir;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U), D = yawDir(yaw + dir), H = yawDir(yaw + dir * .55f), HR = cross(H, U);
  b.shW = L.fem ? .158f : .185f;
  const float v = m.speed, st = smooth(.05f, .8f, v), rn = smooth(2.1f, 3.6f, v), sp = smooth(4.4f, 7.f, v), per = strideOf(v),
              cl = std::min(.62f * per, lerp(.84f, .92f, sp)), duty = cl / per, lat = lerp(L.fem ? .062f : .082f, .055f, rn), cr = m.crouch;
  float c0 = m.phase / TAU, cyc = c0 - floorf(c0);
  if (back) cyc = 1 - cyc;
  const float sw = cosf(TAU * cyc), roll = cosf(TAU * (cyc - .30f)), br = sinf(tm * 1.6f);
  float hh = lerp(lerp(.950f, .914f, st), .900f - .008f * sp, rn) -
             st * lerp(.027f * cosf(2 * TAU * (cyc - .06f)), (.034f + .008f * sp) * cosf(2 * TAU * (cyc - duty * .5f)), rn) - .26f * cr -
             .05f * std::max(0.f, -m.acc);
  b.up = norm(U + F * (.05f * rn + .05f * sp + .12f * m.acc + .10f * cr) + R_ * (m.lean * .7f));
  b.pelvis = p + U * hh + HR * (.020f * st * (1 - .5f * rn) * roll) + F * (.02f * rn + .05f * m.acc - .06f * cr) + R_ * (m.lean * .22f);
  b.hipR = norm(HR + H * (lerp(.13f, .24f, rn) * st * sw) + U * (.035f * st * roll));
  b.spine = norm(U + F * (.045f + .045f * st + .11f * rn + .10f * sp + .22f * m.acc + .42f * cr - .03f * L.belly) + R_ * (m.lean * .9f) +
                 F * (.004f * br * (1 - st)));
  b.shR = norm(R_ - F * (lerp(.16f, .34f, rn) * st * sw));
  b.look = norm(F + U * (-.06f - .05f * sp + .05f * cr) + R_ * (m.lean * .3f));
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, x1 = lerp(cl * .5f - .055f, cl * .42f, rn), x0 = x1 - cl;
    float c = cyc + (q ? 0 : .5f), x, pt, y = 0;
    c -= floorf(c);
    if (c < duty) {
      float k = c / duty;
      x = x1 - c * per;
      pt = lerp(.30f, .12f, rn) * smooth(.16f, 0, k) - .95f * powf(sat((k - .55f) / .45f), 1.4f);
    } else {
      float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = lerp(-.28f, -.85f, rn);
      x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
      pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
      pt = lerp(pt, lerp(-1.35f, .12f, smooth(.25f, .85f, u)), rn);
      y = lerp(.045f * sinf(PI * u), lerp(.21f, .34f, sp) * sinf(PI * powf(u, .72f)), rn);
    }
    float side = lerp(.105f, lat, st);
    x = lerp(q ? -.05f : .06f, x, st);
    pt *= st;
    y *= st;
    vec3 d0 = norm(H + HR * (o * lerp(.26f, .08f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt), at;
    float pv = pt < 0 ? .13f : -.06f;
    at = p + D * x + d0 * pv + HR * (o * side) + U * y;
    vec3 an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = H + HR * (o * .10f);
  }
  for (int q = 0; q < 2; q++) {  // arms swing against the legs; elbows fold as the pace rises
    const float o = q ? 1.f : -1.f, a = q ? -sw : sw, fs = a * st, t = .5f + .5f * a;
    vec3 sh = shoulderAt(b, q), out = R_ * o;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    vec3 w = F * (.055f + (fs > 0 ? .21f : .18f) * fs + .06f * cr) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs) - .004f * br * (1 - st)) +
             out * (.045f + fat - .03f * std::max(0.f, fs)),
         bk = lerp(F * -.17f - U * .31f + out * .07f, F * -.27f - U * .25f + out * .06f, sp),
         fw = lerp(F * .31f - U * .13f - out * .07f, F * .36f + U * .02f - out * .09f, sp), r = lerp(bk, fw, t) - U * (.07f * sinf(PI * t));
    vec3 fd = lerp(w, r, rn);
    (q ? b.haR : b.haL) = sh + fd;
    (q ? b.elbR : b.elbL) = F * lerp(-1.f, -.7f, rn) - U * lerp(.35f, .55f, rn) + out * .35f;
    if (rn > .5f) (q ? b.pmR : b.pmL) = restPalm(norm(fd + F * .3f), F, b.spine, q) * .105f;
  }
  return b;
}
static Skel sized(Skel k, vec3 p, float s) {
  if (s != 1)
    for (auto &q : k.j) q = p + (q - p) * s;
  return k;
}  // a taller or shorter person, feet on the same spot

// ---- pedestrians ----
// Pose from a walk phase. react throws the hands up (0..1), cheer celebrates, sit folds the legs.
static Skel walkSkel(vec3 p, float yaw, float phase, float speed, float react, float cheer, bool sit, const Look &L, int seed) {
  if (speed > 2.1f && !sit) {
    Move m;
    m.phase = phase;
    m.speed = speed;
    return sized(solveBody(moveBody(p, yaw, m, L, gTime + seed)), p, L.scale);
  }  // running people: see strideOf for the phase
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  const float st = sit ? 0 : smooth(.05f, .7f, speed), idle = 1 - st, sc = L.scale, tm = gTime + seed * 1.7f;
  const int kind = seed % 5;
  b.shW = L.fem ? .158f : .185f;
  // the phase runs 4.75 rad per metre, so a planted foot travels back exactly as fast as the body moves on
  const float per = TAU / 4.75f / sc, duty = .62f, c0 = phase / TAU;
  float cyc = c0 - floorf(c0), sw = cosf(TAU * cyc);
  float lat = L.fem ? .062f : .082f;
  float hh = lerp(.950f, .913f - .027f * cosf(2 * TAU * (cyc - .06f)), st) - .085f * react, wt = idle * (kind & 1 ? 1.f : -1.f),
        sway = .006f * sinf(tm * .9f) * idle;
  cheer = sat(cheer * 1.8f);
  float beat = sinf(tm * 8.5f);
  hh -= cheer * (.045f + .035f * beat);
  b.up = U;
  b.pelvis = p + U * hh + R_ * (.020f * st * cosf(TAU * (cyc - .30f)) + .045f * wt * (1 - cheer) + sway) - F * (react * .10f - .01f * st);
  b.hipR = norm(R_ + F * (.13f * st * sw + .10f * wt) + U * (.035f * st * cosf(TAU * (cyc - .30f)) + .05f * wt));
  b.spine = norm(U + F * (.045f + .045f * st - .03f * L.belly - react * .22f + cheer * .02f) - R_ * (.045f * wt * (1 - cheer)));
  b.shR = norm(R_ - F * (.16f * st * sw + .06f * wt));
  float lk = .32f * sinf(tm * .37f) + .12f * sinf(tm * 1.1f);
  b.look = norm(F + U * (-.06f + react * .05f) + R_ * (lk * (1 - st * .75f) * (1 - react)));
  if (sit) {
    Ground g = W.ground(p.x + F.x * .5f, p.z + F.z * .5f, p.y - .05f);
    float gy = std::max(g.y, p.y - .52f) - p.y;
    b.pelvis = p + U * .115f - F * .02f;
    b.spine = norm(U + F * .22f);
    b.hipR = b.shR = R_;
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 a = p + F * (.44f - .06f * q) + R_ * (o * .13f) + U * (gy + ANKLE);
      (q ? b.anR : b.anL) = a;
      (q ? b.toeR : b.toeL) = a + norm(F + R_ * (o * .25f)) * .15f;
      (q ? b.kneeR : b.kneeL) = U + F * .4f + R_ * (o * .15f);
    }
  } else
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f, c = cyc + (q ? 0 : .5f);
      c -= floorf(c);
      const float x1 = duty * per * .5f - .055f, x0 = x1 - duty * per;
      float x, pt, y = 0;
      if (c < duty) {
        x = x1 - c * per;
        pt = .30f * smooth(.10f, 0, c) - .95f * powf(sat((c - .36f) / (duty - .36f)), 1.4f);
      } else {
        float u = (c - duty) / (1 - duty), u2 = u * u, u3 = u2 * u, ms = -.28f;
        x = x0 * (2 * u3 - 3 * u2 + 1) + ms * (u3 - 2 * u2 + u) + x1 * (3 * u2 - 2 * u3) + ms * (u3 - u2);
        pt = lerp(-.95f, .30f, smooth(.05f, .80f, u));
        y = .045f * sinf(PI * u);
      }
      float side = lerp(L.fem ? .085f : .105f, lat, st), rx = -.10f * react * q + .03f * react * !q;
      x = lerp((q == (kind & 1) ? -.005f : .035f) + rx * 2, x, st);
      pt *= st;
      y *= st;
      vec3 d0 = norm(F + R_ * (o * lerp(.26f, .10f, st))), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt);
      float pv = pt < 0 ? .13f : -.06f;
      vec3 at = p + F * x + d0 * pv + R_ * (o * side) + U * y, an = at - d * pv + up * ANKLE;
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + d * .15f;
      (q ? b.upR : b.upL) = up;
      (q ? b.kneeR : b.kneeL) = F + R_ * (o * .10f);
    }
  vec3 ch = b.pelvis + b.spine * .36f + norm(b.spine + U * .5f) * .085f, hd = b.pelvis + b.spine * .36f + U * .305f + F * .03f;
  bool pock = !L.bag && !L.hold && (L.topT == 1 || L.topT == 5) && kind < 3;
  for (int q = 0; q < 2; q++) {
    float o = q ? 1.f : -1.f, a = q ? -sw : sw;
    const bool load = q && (L.bag == 2 || L.bag == 3);
    vec3 sh = ch + b.shR * (o * b.shW), out = R_ * o, h, pm{}, el = -F - U * .35f + out * .35f;
    float fat = .02f + .06f * (L.bulk - 1) + (L.topT == 5 ? .05f : L.topT == 3 ? .025f : 0) + (L.fem ? .015f : 0);
    float fs = a * st;
    h = sh + F * (.055f + (fs > 0 ? .21f : .18f) * fs) - U * (.525f - .075f * std::max(0.f, fs) - .03f * fabsf(fs)) +
        out * (.045f + fat - .03f * std::max(0.f, fs));
    if (sit) {
      h = b.pelvis + F * .33f + out * .11f + U * .10f;
      el = -F * .3f - U + out * .5f;
      pm = -U * .07f;
    }
    if (pock) {
      h = b.pelvis + out * .165f + F * .10f - U * .015f;
      el = -F + out * .8f;
      pm = -out * .07f;
    } else if (idle > .5f && !sit && !L.hold && L.bag < 2) {
      if (kind == 2) {
        h = q ? ch - R_ * .115f + F * .185f - U * .145f : ch + R_ * .085f + F * .165f - U * .205f;
        el = -U + out * .7f + F * .1f;
        pm = -F * .07f;
      }  // arms folded
      else if (kind == 4) {
        h = b.pelvis + out * .19f + U * .07f + F * .04f;
        el = out - F * .5f;
        pm = -out * .07f;
      }  // hands on hips
    }
    if (L.hold == 1 && !q) {
      h = hd - R_ * .150f + F * .015f - U * .060f;
      pm = R_ * .075f - U * .01f;
      el = -U - R_ * .55f + F * .2f;
    }
    if (L.hold == 2 && !q) {
      h = ch - R_ * .13f + F * (.20f + .01f * sw * st) - U * .16f;
      pm = R_ * .07f;
      el = -U - R_ * .3f - F * .3f;
    }
    if (load) {
      h = sh + out * (.075f + fat) - U * .535f + F * (.03f + .06f * fs);
    }
    if (react > .02f) {
      float k = smooth(0, .8f, react) * (load ? .25f : 1);
      h = lerp(h, sh + F * .33f + U * (.06f + .05f * o) + out * .06f, k);
      if (k > .5f) pm = norm(F + U * .25f) * .07f;
      el = lerp(el, -U + out * .8f, k);
    }
    if (cheer > .02f) {
      vec3 t;
      int v = seed % 3;
      if (v == 0) {
        t = sh + U * (.44f + .05f * beat) + out * (.16f + .04f * beat) + F * .10f;
        if (cheer > .5f) pm = F * .07f;
      } else if (v == 1) {
        t = ch + F * .33f - U * .03f + out * (.035f + .10f * sat(sinf(tm * 21) * .8f + .4f));
        if (cheer > .5f) pm = -out * .07f;
      } else if (q) {
        t = sh + U * (.42f + .08f * beat) + F * .14f + out * .05f;
        if (cheer > .5f) pm = -out * .12f;
      } else
        t = lerp(h, sh + F * .20f - U * .30f, .6f);
      if (load) {
        t = h;
        pm = {};
      }
      h = lerp(h, t, cheer);
      el = lerp(el, F * .25f + out - U * .4f, cheer);
    }
    (q ? b.haR : b.haL) = h;
    (q ? b.elbR : b.elbL) = el;
    (q ? b.pmR : b.pmL) = pm;
  }
  Skel k = solveBody(b);
  if (sc != 1)
    for (auto &q : k.j) q = p + (q - p) * sc;
  return k;
}
// Wardrobe: a character type first, then colours and extras that suit it.
enum Role { RL_ANY, RL_COP, RL_WORKER, RL_TOURIST, RL_COOK, RL_NURSE, RL_DOORMAN, RL_COURIER, RL_CLERK, RL_N };
static Look citizenLook(Rng &r);
// Someone dressed for a job. Police wear a uniform of our own: dark blue, peaked cap, brass shield, blue and gold shoulder patch.
static Look roleLook(int role, Rng &r) {
  Look l = citizenLook(r);
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  const bool man = !l.fem;
  if (role == RL_ANY) return l;
  l.bag = l.hold = l.hatT = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = false;
  l.longS = true;
  l.sole = rgb(0x141210);
  if (man && l.hairT == 2) l.hairT = 0;
  const int hair = man ? (l.hairT == 6 ? 0 : l.hairT) : 9;
  switch (role) {
    case RL_COP:
      l.topT = 2;
      l.top = rgb(0x18213a);
      l.pants = rgb(0x141a2c);
      l.baggy = 1.14f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = rgb(0x18213a);
      l.wear = WR_BELT | WR_BADGE | WR_PATCH;
      l.beard = l.beard == 2 ? 0 : l.beard;
      l.hairT = hair;
      l.glasses = r.chance(.25f);
      l.belly = man && r.chance(.3f) ? r.r(.3f, .8f) : 0;
      break;
    case RL_WORKER:
      l.topT = r.chance(.5f) ? 0 : 1;
      l.top = pk({0x6a6f78, 0x4a5d80, 0x7a6a4a, 0x35533a});
      l.top2 = l.top * .8f;
      l.pants = pk({0x3b4d6e, 0x7a5f3a, 0x4a4434});
      l.baggy = 1.35f;
      l.shoeT = 2;
      l.shoe = rgb(0xa8743a);
      l.hatT = 7;
      l.hat = pk({0xd8a818, 0xd8d8d2, 0xc8641c, 0x2f62a8});
      l.wear = WR_VEST;
      l.hairT = hair;
      break;
    case RL_TOURIST:
      l.topT = r.chance(.3f) ? 6 : 0;
      l.longS = false;
      l.top = pk({0xc2703a, 0x3f8aa8, 0xb84a52, 0x5a9a5e, 0xc2a83a, 0x8a5aa0, 0xb8b4a8});
      l.pants = pk({0xa8946a, 0x8a8468, 0x5a6d8e});
      l.baggy = 1.25f;
      l.wear = WR_CAMERA | (r.chance(.6f) ? WR_POUCH : 0) | (r.chance(.6f) && l.topT == 0 ? WR_SHORTS : 0);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.sole = rgb(0xd0ccc0);
      l.hatT = r.chance(.4f) ? 3 : r.chance(.5f) ? 2 : 0;
      l.hat = pk({0xb8ac8a, 0xb84a52, 0x3f6a9a});
      l.bag = r.chance(.4f) ? 1 : 0;
      l.glasses = r.chance(.4f);
      if (man) {
        l.belly = r.r(.2f, .9f);
        l.bulk = r.r(1, 1.15f);
      }
      break;
    case RL_COOK:
      l.topT = 2;
      l.top = rgb(0xb8b4aa);
      l.pants = pk({0x3a3d46, 0x26282e});
      l.trim = pk({0xd2cec4, 0x2a2d35, 0x5a1c20});
      l.baggy = 1.25f;
      l.shoeT = 1;
      l.shoe = rgb(0x17171a);
      l.hatT = r.chance(.6f) ? 8 : 0;
      l.hat = rgb(0xc0bcb2);
      l.wear = WR_APRON;
      l.hairT = hair;
      break;
    case RL_NURSE:
      l.topT = 0;
      l.longS = r.chance(.4f);
      l.top = pk({0x3a7f86, 0x4a78a8, 0x8a5a86, 0x4a8a6a});
      l.top2 = rgb(0xb0aca2);
      l.pants = l.top;
      l.baggy = 1.22f;
      l.shoe = rgb(0xc8c4ba);
      l.sole = rgb(0xc0bcb2);
      l.wear = WR_BADGE;
      l.hairT = hair;
      break;
    case RL_DOORMAN:
      l.topT = 3;
      l.top = pk({0x5a1a20, 0x1c2a4a, 0x23402f});
      l.pants = rgb(0x17181c);
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x111114);
      l.hatT = 6;
      l.hat = l.top;
      l.wear = WR_BRASS;
      l.hairT = hair;
      break;
    case RL_COURIER:
      l.topT = r.chance(.5f) ? 2 : 0;
      l.top = pk({0x2f6a4a, 0x8a3a1c, 0x3a4a7a});
      l.top2 = l.top;
      l.pants = l.topT ? l.top * .7f : rgb(0x26282e);
      l.baggy = 1.2f;
      l.shoe = rgb(0x26262a);
      l.hatT = 2;
      l.hat = l.top;
      l.bag = 4;
      l.bagC = pk({0xc07a1c, 0x24262c, 0x8a2a26});
      l.wear = l.topT ? 0 : WR_SHORTS;
      break;
    default:
      l.topT = 0;
      l.longS = true;
      l.top = pk({0xb0aca2, 0x8aa0b8, 0xb09a9a, 0x9a9ab0});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x343841, 0x4a4434});
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0x2f5a44, 0x6a4a1c});
      l.baggy = 1.1f;
      l.shoeT = 1;
      l.shoe = rgb(0x1a1614);
      l.wear = WR_TIE;
      l.hold = r.chance(.3f) ? 1 + r.i(2) : 0;
      l.bag = r.chance(.3f) ? 3 : 0;
      l.bagC = rgb(0x2a1a12);
      l.hairT = hair;
      break;
  }
  return l;
}
// Anybody in the street: mostly private people, now and then somebody at work.
static vec3 worn(vec3 c) {
  const float L = dot(c, vec3{.21f, .72f, .07f});
  return lerp(vec3{1.02f, 1, .95f} * L, c, .62f) * (L > .30f ? .30f / L + (1 - .30f / L) * .6f : 1.f);
}  // dye that has seen the wash: a street full of people stays quieter than the player and the signs
static Look randomLook(Rng &r) {
  float k = r.f();
  Look l = k > .30f ? citizenLook(r)
                    : roleLook(k < .11f    ? RL_TOURIST
                               : k < .17f  ? RL_CLERK
                               : k < .21f  ? RL_WORKER
                               : k < .24f  ? RL_COURIER
                               : k < .27f  ? RL_NURSE
                               : k < .285f ? RL_COOK
                                           : RL_DOORMAN,
                               r);
  for (vec3 *c : {&l.top, &l.top2, &l.pants, &l.hat, &l.bagC}) *c = worn(*c);
  return l;
}
static Look citizenLook(Rng &r) {
  auto pk = [&](std::initializer_list<unsigned> c) { return rgb(c.begin()[r.i((int)c.size())]); };
  Look l;
  int sk = r.i(9);
  static const unsigned skin[] = {0xb58666, 0xa2714f, 0x8a5c3d, 0x6a4128, 0x503020, 0xaa7a56, 0x432a1c, 0xbd8f70, 0xb08062};
  l.skin = rgb(skin[sk]);
  bool dark = sk == 3 || sk == 4 || sk == 6;
  l.hair = dark ? pk({0x14100e, 0x1c1411}) : pk({0x1a1210, 0x2c1c12, 0x4a2f1a, 0x8a5f2c, 0x5c2a18});
  l.hat = pk({0x1f3f7d, 0xa82626, 0x202024, 0xc09a34, 0x35533a, 0x5a5e66});
  l.trim = rgb(0xd8d4c8);
  l.shoe = pk({0xd8d4ca, 0x26262a, 0x8a8c90});
  l.bagC = pk({0x24262c, 0x1f3a5c, 0x7a2420, 0x4a4a34});
  l.scale = r.r(.95f, 1.05f);
  l.bulk = r.r(.94f, 1.10f);
  l.hairT = dark ? (r.chance(.25f) ? 2 : r.chance(.3f) ? 7 : r.chance(.4f) ? 3 : 0) : (r.chance(.25f) ? 6 : 0);
  l.beard = r.chance(.2f) ? 1 : r.chance(.15f) ? 2 : r.chance(.35f) ? 3 : 0;
  const vec3 denim = pk({0x3b4d6e, 0x2a3650, 0x47597a, 0x5a6d8e});
  switch (r.i(10)) {
    case 0:
      l.topT = 5;
      l.top = pk({0xb0281f, 0x1b1c22, 0xc07a1c, 0x24407a, 0x8d9096, 0x2f5a44});
      l.pants = denim;
      l.baggy = r.r(1.45f, 1.6f);
      l.shoeT = 2;
      l.shoe = rgb(0xb07a3c);
      l.sole = rgb(0x6a4a2c);
      l.hatT = r.chance(.6f) ? 1 : r.chance(.5f) ? 2 : 0;
      l.bulk += .04f;
      break;  // puffer, denim, boots
    case 1:
      l.topT = 6;
      l.top = pk({0x16376e, 0x7c1a24, 0x1a1a1e, 0x1f5c3c, 0x6a6f78});
      l.pants = r.chance(.7f) ? l.top : rgb(0x1a1a1e);
      l.stripes = true;
      l.baggy = 1.3f;
      l.shoe = rgb(0xe2ded4);
      l.phones = r.chance(.4f);
      l.hatT = l.phones ? 0 : r.chance(.5f) ? 2 : 3;
      break;  // tracksuit
    case 2:
    case 3:
      l.topT = r.chance(.65f) ? 4 : 3;
      l.top = l.topT == 4 ? pk({0x23262f, 0x343841, 0x3b332c, 0x1f2a40}) : pk({0x8a6f4c, 0x26282e, 0x4a4f5a});
      l.pants = l.topT == 4 ? l.top : rgb(0x24262c);
      l.trim = pk({0x8c1f26, 0x1f3f7d, 0xb08a2c, 0x2f5a44});
      l.baggy = 1.12f;
      l.shoeT = 1;
      l.shoe = pk({0x1a1614, 0x3a2416});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 3 : 0;
      l.bagC = pk({0x2a1a12, 0x15151a, 0x5a3a20});
      l.hatT = r.chance(.25f) ? 4 : 0;
      l.hat = l.top * .9f;
      l.hairT = r.chance(.4f) ? 8 : dark ? 3 : 0;
      if (r.chance(.5f)) {
        l.hair = pk({0x77736c, 0x9a968e, 0x4a4643});
        l.belly = r.r(.3f, .9f);
      }
      l.glasses = r.chance(.35f);
      l.hold = l.bag == 3 || r.chance(.4f) ? 0 : 1;
      if (l.bag == 3 && r.chance(.35f)) l.hold = 1;
      break;  // business
    case 4:
      l.topT = 1;
      l.top = pk({0x6a6f78, 0x22242a, 0x7a2424, 0x27405e, 0x3d5a3f, 0xa8752c});
      l.pants = r.chance(.5f) ? denim : pk({0x7a6a4a, 0x3a3d33, 0x26282e});
      l.baggy = 1.5f;
      l.bag = r.chance(.6f) ? 1 : 0;
      l.phones = r.chance(.35f);
      l.hatT = l.phones ? 0 : r.chance(.35f) ? 5 : r.chance(.4f) ? 2 : 0;
      if (l.hatT == 5) l.hat = l.top;
      l.capBack = r.chance(.4f);
      break;  // hoodie
    case 5:
      l.topT = 2;
      l.open = true;
      l.top = pk({0x4a5d80, 0x6a4526, 0x1c1c20, 0x6b2a22, 0x4d5636});
      l.top2 = pk({0xb8b2a4, 0x9c9a94, 0x8a2a26, 0x30333c});
      l.pants = r.chance(.6f) ? pk({0x2a3650, 0x26282e}) : pk({0x7a6a4a, 0x3a3d33});
      l.baggy = r.r(1.15f, 1.45f);
      l.hatT = r.chance(.3f) ? 2 : 0;
      l.hold = r.chance(.35f) ? 2 : 0;
      break;  // open jacket
    case 6:
      l.longS = r.chance(.4f);
      l.top = pk({0x8c2a2a, 0x2c4a78, 0x3a6a4c, 0xb07a24, 0x6a6f78, 0x5a3a6a});
      l.top2 = pk({0xa8a496, 0x26282e});
      l.pants = r.chance(.6f) ? denim : rgb(0x7a6a4a);
      l.baggy = r.r(1.35f, 1.6f);
      l.hatT = r.chance(.5f) ? 2 + r.i(2) : 0;
      l.capBack = r.chance(.5f);
      l.phones = !l.hatT && r.chance(.3f);
      break;  // tee and baggy jeans
    case 7:
      l.topT = 3;
      l.fem = true;
      l.top = pk({0x7c2028, 0x2a2c34, 0x9a7c54, 0x51604a, 0x5b3a55});
      l.pants = pk({0x26282e, 0x2a3650});
      l.baggy = 1.1f;
      l.shoeT = 2;
      l.shoe = pk({0x2a1a12, 0x17171a});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.5f) ? 2 : 4;
      l.bagC = l.bag == 2 ? pk({0xb08a5a, 0xc8c2b2, 0xa83a4c}) : pk({0x5a2a1a, 0x17171a, 0x8a5a2c});
      break;  // woman in a long coat
    case 8:
      l.fem = true;
      l.skirt = true;
      l.topT = r.chance(.5f) ? 2 : 0;
      l.longS = true;
      l.top = pk({0x9c3040, 0x2f5a78, 0xa8926a, 0x3a3d46, 0x6b4a72});
      l.top2 = l.top;
      l.pants = pk({0x26282e, 0x5a2a30, 0x34507a, 0x6b5a3a});
      l.trim = r.chance(.5f) ? l.skin : pk({0x1c1a1e, 0x3a2c2c});
      l.shoeT = 1;
      l.shoe = pk({0x17171a, 0x5a2420});
      l.sole = rgb(0x120f0d);
      l.bag = r.chance(.6f) ? 4 : 2;
      l.bagC = pk({0x6a2a20, 0x17171a, 0xa07a4a});
      break;  // skirt
    default:
      l.fem = true;
      l.topT = r.chance(.4f) ? 1 : r.chance(.5f) ? 5 : 0;
      l.top = pk({0xc25a78, 0x4a8a96, 0x8c2a2a, 0x8d9096, 0x5a4a8a, 0x26282e});
      l.pants = pk({0x4c638e, 0x2a3650, 0x26282e});
      l.baggy = r.r(1.05f, 1.3f);
      l.shoe = pk({0xd8d4ca, 0x26262a});
      l.bag = r.chance(.35f) ? 1 : r.chance(.4f) ? 4 : 0;
      l.hold = l.bag != 1 && r.chance(.4f) ? 1 + r.i(2) : 0;
      l.hatT = r.chance(.2f) ? 1 : 0;
      break;
  }  // woman in jeans
  if (l.fem) {
    l.beard = 0;
    l.bulk = r.r(.90f, 1.04f);
    l.scale = r.r(.90f, .98f);
    l.belly = 0;
    static const int HF[] = {1, 1, 4, 5, 9, 2, 1, 5};
    l.hairT = HF[r.i(8)];
    if (l.hairT == 2 && !dark) l.hairT = 1;
    if (l.hatT == 5) l.hatT = 0;
    if (l.hatT) l.hairT = 1;
  } else if (l.topT != 4 && l.topT != 3 && r.chance(.18f)) {
    l.belly = r.r(.6f, 1.1f);
    l.bulk = r.r(1.12f, 1.22f);
  }
  if ((l.topT == 3 || (l.topT == 2 && !l.open)) && r.chance(.45f)) {
    l.wear |= WR_SCARF;
    l.top2 = pk({0x9c3040, 0xb0a890, 0x34507a, 0x6a6f3a, 0x8a5a86, 0xb07a24});
  }
  return l;
}
static Look skaterLook() {
  Look l;
  l.hero = true;
  l.skin = rgb(0xb67f5a);
  l.top = rgb(0x155663);
  l.top2 = rgb(0x7c786e);
  l.longS = true;
  l.pants = rgb(0x33456a);
  l.shoe = rgb(0x26262b);
  l.sole = rgb(0xcfcabd);
  l.trim = rgb(0xc9c4b6);
  l.hair = rgb(0x2c1c12);
  l.hat = rgb(0xb02a1c);
  l.hatT = 1;
  l.topT = 0;
  l.baggy = 1.55f;
  l.beard = 3;
  return l;
}
// ---- keyframed poses -----------------------------------------------------------
// A clip is a table of keys. The body is described in its own frame: x forward, y up, z outwards on either side; metres and radians.
enum KeyP {
  KP_T,
  KP_X,
  KP_Y,
  KP_TILT,
  KP_BEND,
  KP_SIDE,
  KP_HTW,
  KP_STW,
  KP_LX,
  KP_LY,
  KP_LZ,
  KP_LP,
  KP_RX,
  KP_RY,
  KP_RZ,
  KP_RP,
  KP_AX,
  KP_AY,
  KP_AZ,
  KP_BX,
  KP_BY,
  KP_BZ,
  KP_LOOK,
  KP_N
};
struct PoseKey {
  float v[KP_N];
};  // time; pelvis forward and height, lean of the whole body, extra bend of the back, lean to the right, twist of hips and shoulders (right side forward);
    // left foot x, sole y, z, toe-up pitch; right foot; left hand from its shoulder along the torso; right hand; gaze
struct Clip {
  const PoseKey *k;
  int n;
  float len() const { return k[n - 1].v[0]; }
};
static const PoseKey CK_JAB[] = {
    {{0, 0, .87f, .05f, .10f, 0, .15f, .25f, .16f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.09f, .06f, .86f, .08f, .10f, 0, -.05f, -.55f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .53f, .03f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.15f, .06f, .86f, .08f, .10f, 0, -.05f, -.50f, .22f, 0, .10f, 0, -.18f, 0, .13f, -.35f, .51f, .02f, -.10f, .16f, -.06f, -.08f, 0}},
    {{.32f, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_CROSS[] = {
    {{0, .02f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.05f, .02f, .86f, .04f, .08f, 0, -.15f, -.15f, .20f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .22f, -.05f, -.05f, .05f, -.12f, .02f, -.02f}},
    {{.13f, .12f, .85f, .12f, .14f, 0, .55f, .80f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .54f, .04f, -.16f, 0}},
    {{.19f, .12f, .85f, .12f, .14f, 0, .55f, .74f, .24f, 0, .10f, 0, -.14f, 0, .12f, -.75f, .18f, -.08f, -.06f, .52f, .03f, -.16f, 0}},
    {{.38f, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}}};
static const PoseKey CK_HOOK[] = {
    {{0, .04f, .87f, .05f, .10f, 0, .10f, .20f, .18f, 0, .10f, 0, -.18f, 0, .13f, -.2f, .24f, -.06f, -.05f, .17f, -.09f, -.07f, -.02f}},
    {{.10f, .04f, .80f, .10f, .20f, .10f, -.30f, -.45f, .20f, 0, .11f, 0, -.18f, 0, .13f, -.3f, .20f, -.05f, -.03f, .02f, -.22f, .16f, -.05f}},
    {{.20f, .16f, .90f, .02f, .02f, -.05f, .60f, .85f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .40f, .14f, -.20f, .10f}},
    {{.28f, .16f, .90f, .02f, .02f, -.05f, .60f, .90f, .26f, 0, .10f, 0, -.10f, 0, .11f, -.85f, .12f, -.15f, .02f, .34f, .24f, -.24f, .10f}},
    {{.55f, .06f, .88f, .03f, .08f, 0, .10f, .15f, .14f, 0, .10f, 0, -.12f, 0, .12f, -.1f, .18f, -.16f, -.02f, .14f, -.18f, -.03f, -.02f}}};
static const PoseKey CK_KICK[] = {
    {{0, 0, .88f, .03f, .08f, 0, 0, 0, .10f, 0, .09f, 0, -.16f, 0, .12f, -.3f, .20f, -.12f, 0, .16f, -.14f, 0, -.02f}},
    {{.13f, .05f, .88f, -.08f, .18f, -.05f, .30f, -.10f, .06f, 0, .06f, 0, .26f, .42f, .08f, -.35f, .24f, -.05f, .06f, .06f, -.18f, .14f, 0}},
    {{.21f, .14f, .91f, -.46f, .14f, -.12f, .70f, -.35f, .04f, 0, .05f, 0, .93f, 1.00f, .02f, .75f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.27f, .14f, .91f, -.42f, .14f, -.12f, .65f, -.30f, .04f, 0, .05f, 0, .90f, .95f, .02f, .70f, .28f, -.02f, .14f, -.05f, -.25f, .22f, .02f}},
    {{.40f, .04f, .88f, -.02f, .12f, 0, .15f, 0, .04f, 0, .08f, 0, .26f, .22f, .10f, 0, .18f, -.20f, .06f, .10f, -.28f, .08f, -.02f}},
    {{.56f, 0, .90f, .01f, .06f, 0, 0, 0, .05f, 0, .10f, 0, .05f, 0, .11f, 0, .10f, -.40f, .06f, .10f, -.40f, .06f, -.03f}}};
static const PoseKey CK_BAT[] = {
    {{0, 0, .87f, .04f, .08f, 0, .05f, -.35f, .16f, 0, .12f, 0, -.16f, 0, .14f, -.1f, .30f, -.05f, -.24f, .10f, .04f, .02f, -.02f}},
    {{.14f, -.04f, .85f, 0, .06f, .05f, -.35f, -1.0f, .20f, 0, .13f, 0, -.18f, 0, .15f, -.1f, .26f, .06f, -.34f, .0f, .12f, .12f, -.02f}},
    {{.25f, .12f, .86f, .10f, .16f, 0, .45f, .55f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.75f, .42f, -.10f, .02f, .50f, -.08f, -.22f, -.05f}},
    {{.33f, .12f, .86f, .10f, .18f, -.05f, .60f, 1.05f, .30f, 0, .13f, 0, -.16f, 0, .14f, -.85f, .20f, -.06f, .24f, .34f, .0f, -.40f, -.05f}},
    {{.62f, .02f, .89f, .03f, .07f, 0, .05f, .0f, .12f, 0, .11f, 0, -.10f, 0, .12f, 0, .14f, -.34f, .03f, .12f, -.40f, .06f, -.03f}}};
static const PoseKey CK_LAND[] = {
    {{0, 0, .80f, .10f, .28f, 0, 0, 0, .10f, 0, .13f, 0, -.06f, 0, .13f, -.1f, .22f, -.12f, .24f, .22f, -.12f, .24f, -.20f}},
    {{.09f, -.02f, .58f, .22f, .55f, 0, 0, .05f, .10f, 0, .14f, 0, -.08f, 0, .14f, -.35f, .24f, -.34f, .22f, .26f, -.36f, .20f, -.30f}},
    {{.40f, 0, .90f, .02f, .08f, 0, 0, 0, .05f, 0, .11f, 0, -.04f, 0, .11f, 0, .10f, -.47f, .08f, .10f, -.47f, .08f, -.05f}}};
static const PoseKey CK_ROLL[] = {
    {{0, 0, .70f, .35f, .55f, 0, 0, 0, .10f, 0, .12f, 0, -.10f, 0, .12f, -.3f, .38f, -.10f, .02f, .38f, -.10f, .02f, -.5f}},
    {{.14f, .10f, .42f, 1.35f, .95f, .10f, 0, .2f, -.22f, .02f, .11f, -.9f, -.30f, .06f, .12f, -1.1f, .34f, .16f, .04f, .30f, .10f, .0f, -1.0f}},
    {{.29f, .18f, .31f, 2.95f, .95f, .10f, 0, .2f, -.02f, .68f, .10f, -2.3f, .06f, .72f, .12f, -2.5f, .28f, -.15f, -.02f, .26f, -.16f, -.02f, -2.4f}},
    {{.43f, .10f, .17f, 4.45f, .80f, 0, 0, 0, .42f, .46f, .10f, -4.6f, .36f, .40f, .12f, -4.8f, .30f, -.22f, 0, .28f, -.22f, 0, -4.4f}},
    {{.56f, -.02f, .36f, 5.60f, .70f, 0, 0, 0, .20f, .02f, .11f, -6.1f, .08f, 0, .12f, -6.28f, .30f, -.18f, .06f, .28f, -.2f, .05f, -5.9f}},
    {{.80f, 0, .90f, 6.283f, .10f, 0, 0, 0, .05f, 0, .11f, -6.283f, -.04f, 0, .11f, -6.283f, .10f, -.45f, .08f, .10f, -.45f, .08f, -6.33f}}};
static const PoseKey CK_UPBACK[] = {
    {{0, -.42f, .13f, -1.50f, .02f, 0, 0, 0, .40f, .05f, .12f, 1.30f, .38f, .06f, .14f, 1.25f, .05f, -.42f, .20f, .05f, -.42f, .20f, 1.3f}},
    {{.32f, -.40f, .13f, -1.05f, .30f, 0, 0, .15f, .26f, .0f, .13f, .45f, .36f, .02f, .15f, .8f, -.12f, -.36f, .24f, .10f, -.36f, .20f, .7f}},
    {{.60f, -.34f, .17f, -.38f, .45f, -.12f, 0, -.25f, .04f, 0, .14f, .05f, .20f, 0, .16f, .15f, -.16f, -.42f, .22f, .30f, -.26f, .10f, .2f}},
    {{.88f, -.15f, .42f, .25f, .50f, -.08f, 0, -.15f, .04f, 0, .13f, 0, -.06f, 0, .14f, -.45f, -.02f, -.48f, .18f, .30f, -.34f, .06f, 0}},
    {{1.12f, -.02f, .74f, .18f, .28f, 0, 0, 0, .05f, 0, .11f, 0, -.05f, 0, .12f, -.1f, .16f, -.44f, .10f, .20f, -.42f, .08f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_UPFRONT[] = {
    {{0, .02f, .12f, 1.50f, -.02f, 0, 0, 0, -.82f, .09f, .10f, -2.5f, -.80f, .09f, .13f, -2.5f, .16f, .14f, .14f, .16f, .14f, .14f, -.2f}},
    {{.30f, -.02f, .20f, 1.28f, -.22f, 0, 0, 0, -.72f, .03f, .10f, -1.7f, -.62f, .02f, .15f, -1.6f, .34f, .02f, .10f, .34f, .02f, .10f, .1f}},
    {{.58f, -.12f, .42f, .95f, -.02f, 0, 0, .10f, -.48f, 0, .11f, -1.2f, .02f, .06f, .15f, -.2f, .42f, -.22f, .06f, .40f, -.26f, .08f, .1f}},
    {{.84f, -.04f, .56f, .45f, .28f, 0, 0, .10f, -.34f, 0, .11f, -.95f, .16f, 0, .13f, 0, .30f, -.38f, .08f, .26f, -.36f, .04f, 0}},
    {{1.10f, .02f, .80f, .15f, .18f, 0, 0, 0, -.14f, 0, .11f, -.4f, .08f, 0, .12f, 0, .14f, -.46f, .08f, .16f, -.44f, .06f, -.05f}},
    {{1.36f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
// Climbing: the root is carried up the wall by the caller; 0..1 is progress, hands are pinned to the edge until about .8.
static const PoseKey CK_CLIMB[] = {
    {{0, -.02f, .90f, .02f, .02f, 0, 0, 0, .10f, 0, .10f, 0, -.05f, 0, .11f, -.4f, .22f, .44f, .02f, .22f, .44f, .02f, .5f}},
    {{.22f, -.10f, .96f, -.05f, -.02f, 0, 0, .1f, .20f, .20f, .10f, .55f, -.02f, .02f, .11f, -.8f, .20f, .50f, .04f, .20f, .50f, .04f, .6f}},
    {{.48f, -.06f, .94f, .10f, .05f, .03f, .1f, -.1f, .06f, .12f, .10f, -.5f, .24f, .46f, .10f, .35f, .30f, .10f, .08f, .30f, .10f, .08f, .3f}},
    {{.70f, .04f, .86f, .50f, .28f, 0, 0, 0, .02f, .24f, .10f, -.9f, .28f, .42f, .14f, .1f, .28f, -.30f, .10f, .28f, -.30f, .10f, -.2f}},
    {{.86f, .02f, .60f, .42f, .40f, 0, 0, .1f, -.22f, .10f, .11f, -.9f, .14f, .02f, .13f, 0, .26f, -.40f, .10f, .26f, -.40f, .10f, -.1f}},
    {{1, 0, .90f, .03f, .08f, 0, 0, 0, -.05f, 0, .10f, -.1f, .06f, 0, .11f, 0, .10f, -.47f, .07f, .10f, -.47f, .07f, -.05f}}};
// Over a low wall or a fence: the left hand takes the weight while the legs swing across.
static const PoseKey CK_VAULT[] = {
    {{0, 0, .86f, .14f, .14f, 0, .1f, -.2f, .20f, .05f, .09f, -.1f, -.30f, .05f, .10f, -.9f, .36f, -.20f, .06f, .05f, -.36f, .16f, -.15f}},
    {{.30f, .02f, .98f, .28f, .22f, -.20f, .3f, -.3f, .0f, .38f, .02f, -.9f, .12f, .60f, .26f, -.5f, .16f, -.44f, .06f, .10f, -.12f, .34f, -.15f}},
    {{.62f, .04f, 1.02f, .10f, .28f, -.22f, .35f, -.4f, .34f, .60f, .02f, -.1f, .42f, .66f, .26f, .1f, -.16f, -.44f, .10f, .24f, .0f, .34f, -.15f}},
    {{1, 0, .82f, .10f, .22f, 0, 0, 0, .20f, 0, .11f, .1f, -.08f, .06f, .12f, -.3f, .12f, -.26f, .24f, .22f, -.16f, .24f, -.2f}}};
static const PoseKey CK_COWER[] = {
    {{0, -.02f, .60f, .16f, .62f, 0, 0, .05f, .10f, 0, .12f, 0, -.14f, 0, .12f, -.45f, .16f, .24f, -.06f, .14f, .28f, -.06f, -.7f}},
    {{1, -.06f, .36f, .22f, .86f, 0, 0, 0, .08f, 0, .12f, 0, -.16f, 0, .13f, -.8f, .06f, .20f, -.11f, .04f, .22f, -.11f, -1.0f}}};
static const PoseKey CK_HANDSUP[] = {{{0, 0, .947f, 0, .03f, 0, 0, 0, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .10f, .40f, .14f, .10f, .40f, .14f, 0}},
                                     {{1, 0, .932f, .02f, .02f, 0, 0, .04f, .03f, 0, .12f, 0, -.02f, 0, .12f, 0, .07f, .43f, .10f, .07f, .43f, .10f, -.05f}}};
static const PoseKey CK_FALLEN[] = {
    {{0, 0, .12f, -1.48f, .03f, 0, 0, .1f, .62f, .16f, .14f, .4f, .82f, .05f, .16f, 1.2f, .10f, -.38f, .24f, .20f, -.20f, .30f, 1.2f}},
    {{1, 0, .12f, -1.30f, .12f, .05f, 0, -.1f, .60f, .18f, .12f, .4f, .78f, .06f, .18f, 1.2f, .12f, -.30f, .20f, .24f, -.12f, .18f, 1.0f}}};
// What he does while nobody touches the controls.
static const PoseKey CK_STRETCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.8f, 0, .954f, -.04f, -.02f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .12f, .30f, .10f, .12f, .30f, .10f, .15f}},
    {{1.5f, 0, .967f, -.07f, -.08f, .06f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .02f, .52f, -.06f, .02f, .52f, -.06f, .45f}},
    {{2.2f, 0, .962f, -.06f, -.08f, -.07f, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .0f, .52f, -.06f, .02f, .52f, -.06f, .40f}},
    {{3.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_WATCH[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.16f, -.14f, .06f, -.50f, .06f, -.40f}},
    {{1.6f, 0, .947f, 0, .10f, .02f, 0, .05f, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .28f, -.15f, -.14f, .06f, -.50f, .06f, -.42f}},
    {{2.2f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
static const PoseKey CK_SHAKE[] = {
    {{0, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}},
    {{.5f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{.8f, 0, .932f, 0, .08f, -.08f, -.1f, .1f, .04f, 0, .08f, 0, .02f, .12f, .16f, -.5f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.35f}},
    {{1.1f, 0, .932f, 0, .08f, -.08f, .1f, -.1f, .04f, 0, .08f, 0, .16f, .14f, .12f, .3f, .08f, -.46f, .12f, .10f, -.44f, .10f, -.30f}},
    {{1.7f, 0, .950f, 0, .05f, 0, 0, 0, .04f, 0, .10f, 0, -.03f, 0, .11f, 0, .06f, -.50f, .06f, .06f, -.50f, .06f, -.05f}}};
#define CLIP(a) \
  Clip { a, (int)(sizeof(a) / sizeof(a[0])) }
static const Clip CL_JAB = CLIP(CK_JAB), CL_CROSS = CLIP(CK_CROSS), CL_HOOK = CLIP(CK_HOOK), CL_KICK = CLIP(CK_KICK), CL_BAT = CLIP(CK_BAT),
                  CL_LAND = CLIP(CK_LAND), CL_ROLL = CLIP(CK_ROLL), CL_UPBACK = CLIP(CK_UPBACK), CL_UPFRONT = CLIP(CK_UPFRONT), CL_CLIMB = CLIP(CK_CLIMB),
                  CL_VAULT = CLIP(CK_VAULT), CL_COWER = CLIP(CK_COWER), CL_HANDSUP = CLIP(CK_HANDSUP), CL_FALLEN = CLIP(CK_FALLEN),
                  CL_STRETCH = CLIP(CK_STRETCH), CL_WATCH = CLIP(CK_WATCH), CL_SHAKE = CLIP(CK_SHAKE);
#undef CLIP

static PoseKey keyAt(const Clip &c, float t) {  // smooth through the keys, flat at both ends
  if (t <= c.k[0].v[0]) return c.k[0];
  if (t >= c.len()) return c.k[c.n - 1];
  int i = 1;
  while (c.k[i].v[0] < t) i++;
  const float *a = c.k[i - 1].v, *b = c.k[i].v;
  float h = b[0] - a[0], u = (t - a[0]) / h, u2 = u * u, u3 = u2 * u;
  PoseKey o;
  o.v[0] = t;
  for (int k = 1; k < KP_N; k++) {
    float ma = i > 1 ? (b[k] - c.k[i - 2].v[k]) / (b[0] - c.k[i - 2].v[0]) : 0, mb = i + 1 < c.n ? (c.k[i + 1].v[k] - a[k]) / (c.k[i + 1].v[0] - a[0]) : 0;
    if (i > 1 && (a[k] - c.k[i - 2].v[k]) * (b[k] - a[k]) <= 0) ma = 0;
    if (i + 1 < c.n && (b[k] - a[k]) * (c.k[i + 1].v[k] - b[k]) <= 0) mb = 0;
    o.v[k] = a[k] * (2 * u3 - 3 * u2 + 1) + ma * h * (u3 - 2 * u2 + u) + b[k] * (3 * u2 - 2 * u3) + mb * h * (u3 - u2);
  }
  return o;
}
static PoseKey mixKey(const PoseKey &a, const PoseKey &b, float t) {
  PoseKey o;
  for (int i = 0; i < KP_N; i++) o.v[i] = lerp(a.v[i], b.v[i], t);
  return o;
}
static BodyIn poseBody(vec3 p, float yaw, const PoseKey &key, const Look &L, float grip = 0) {
  const float *k = key.v;
  BodyIn b;
  const vec3 F = yawDir(yaw), U{0, 1, 0}, R_ = cross(F, U);
  b.shW = L.fem ? .158f : .185f;
  auto turn = [&](float a) { return U * cosf(a) + F * sinf(a); };
  auto front = [&](float a) { return F * cosf(a) - U * sinf(a); };
  float tl = k[KP_TILT], tb = tl + k[KP_BEND];
  vec3 ff = front(tl), sf = front(tb);
  b.up = norm(turn(tl) + R_ * k[KP_SIDE]);
  b.spine = norm(turn(tb) + R_ * (k[KP_SIDE] * 1.4f));
  b.hipR = norm(projPlane(R_ * cosf(k[KP_HTW]) + ff * sinf(k[KP_HTW]), b.up));
  b.shR = norm(projPlane(R_ * cosf(k[KP_STW]) + sf * sinf(k[KP_STW]), b.spine));
  sf = norm(projPlane(sf, b.spine));
  b.pelvis = p + F * k[KP_X] + U * k[KP_Y];
  b.look = F * cosf(k[KP_LOOK]) + U * sinf(k[KP_LOOK]);
  for (int q = 0; q < 2; q++) {
    const float o = q ? 1.f : -1.f, *f = k + (q ? KP_RX : KP_LX), *h = k + (q ? KP_BX : KP_AX), pt = f[3], pv = sinf(pt) < 0 ? .13f : -.06f;
    vec3 d0 = norm(F + R_ * (o * .14f)), d = d0 * cosf(pt) + U * sinf(pt), up = U * cosf(pt) - d0 * sinf(pt),
         at = p + F * f[0] + d0 * pv + U * f[1] + R_ * (o * f[2]), an = at - d * pv + up * ANKLE;
    (q ? b.anR : b.anL) = an;
    (q ? b.toeR : b.toeL) = an + d * .15f;
    (q ? b.upR : b.upL) = up;
    (q ? b.kneeR : b.kneeL) = ff + R_ * (o * .14f);
    vec3 sh = shoulderAt(b, q);
    (q ? b.haR : b.haL) = sh + sf * h[0] + b.spine * h[1] + b.shR * (o * h[2]);
    (q ? b.elbR : b.elbL) = -sf * .75f - b.spine * .55f + b.shR * (o * .55f);
    if (grip > 0) (q ? b.pmR : b.pmL) = restPalm(norm((q ? b.haR : b.haL) - sh + sf * .1f), sf, b.spine, q) * lerp(.07f, .112f, grip);
  }
  return b;
}
static Skel clipSkel(vec3 p, float yaw, const Clip &c, float t, const Look &L, float grip = 0) {
  return sized(solveBody(poseBody(p, yaw, keyAt(c, t), L, grip)), p, L.scale);
}
// Puts a hand somewhere definite. w 0..1 how much; pole: where the elbow points; palm: the way the palm faces (its length sets the grip, .11 is a fist).
static void reachTo(BodyIn &b, int q, vec3 target, vec3 pole, float w, vec3 palm = {0, 0, 0}) {
  vec3 &h = q ? b.haR : b.haL, &e = q ? b.elbR : b.elbL;
  h = lerp(h, target, w);
  e = lerp(norm(e), norm(pole), w);
  if (len(palm) > .01f && w > .5f) (q ? b.pmR : b.pmL) = palm;
}
// Turns a closed hand so that what it holds sticks out of the thumb side along t.
static void gripAlong(BodyIn &b, int q, vec3 t) {
  vec3 fd = norm((q ? b.haR : b.haL) - shoulderAt(b, q));
  vec3 pm = norm(cross(t, fd));
  (q ? b.pmR : b.pmL) = pm * (q ? .112f : -.112f);
}
// Both hands on a gun pointed along d. kick 0..1 is the recoil; small guns are held at arm's length, long ones close.
static void aimPose(BodyIn &b, vec3 d, bool smg, float w, float kick) {
  vec3 up = norm(projPlane({0, 1, 0}, d)), r = cross(d, up), ch = b.pelvis + b.spine * .36f;
  b.look = norm(lerp(b.look, d, w));
  vec3 f0 = norm(flat(d)), sr = cross(f0, vec3{0, 1, 0});
  b.shR = norm(lerp(b.shR, projPlane(sr + f0 * (smg ? -.30f : .10f), b.spine), w));
  b.hipR = norm(lerp(b.hipR, projPlane(sr - f0 * .12f, b.up), w * .6f));
  vec3 g = ch + vec3{0, smg ? .06f : .15f, 0} + d * (smg ? .30f : .48f) + r * (smg ? .12f : .05f) - d * (.07f * kick) + up * (.05f * kick);
  reachTo(b, 1, g, -up * .9f + r * .5f, w, -r * .112f);
  reachTo(b, 0, smg ? g + d * .13f - r * .03f + up * .012f : g - r * .055f - up * .035f - d * .01f, -up * .8f - r * .6f, w,
          smg ? up * .1f + r * .05f : r * .112f);
}

// ---- working with finished skeletons ---------------------------------------------
static const int8_t PARENT[J_N] = {-1,     J_PELVIS, J_CHEST,  J_NECK, J_HEAD, J_CHEST, J_SHL, J_ELL, J_CHEST, J_SHR, J_ELR, J_PELVIS,
                                   J_HIPL, J_KNL,    J_PELVIS, J_HIPR, J_KNR,  J_ANL,   J_ANR, J_ANL, J_ANR,   J_HAL, J_HAR};
// Between two poses, bone by bone, so that limbs keep their length on the way.
static Skel blendSkel(const Skel &a, const Skel &b, float t) {
  if (t <= 0) return a;
  if (t >= 1) return b;
  Skel o;
  o.j[0] = lerp(a.j[0], b.j[0], t);
  for (int i = 1; i < J_N; i++) {
    int p = PARENT[i];
    vec3 u = a.j[i] - a.j[p], v = b.j[i] - b.j[p];
    float lu = len(u), lv = len(v);
    vec3 d = u * ((1 - t) / std::max(lu, 1e-5f)) + v * (t / std::max(lv, 1e-5f));
    if (dot(d, d) < 1e-4f) d = cross(u, vec3{.3f, .9f, .2f});
    o.j[i] = o.j[p] + norm(d) * lerp(lu, lv, t);
  }
  return o;
}
static Skel moved(Skel k, vec3 from, float y0, vec3 to, float y1) {
  quat q = qaxis({0, 1, 0}, y0 - y1);
  for (auto &p : k.j) p = to + qrot(q, p - from);
  return k;
}  // carries a pose along with a body that has moved and turned
