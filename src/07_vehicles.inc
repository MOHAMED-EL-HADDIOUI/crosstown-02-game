// ============================================================================
//  7. VEHICLES
//     Cars, trucks, motorcycles and bicycles share one description, one state
//     and one pool. Bodies are soft: a lattice of nodes bends when they hit.
// ============================================================================

enum VehKind {
  VK_CAB,
  VK_SEDAN,
  VK_COMPACT,
  VK_SPORT,
  VK_MUSCLE,
  VK_SUV,
  VK_LIMO,
  VK_POLICE,
  VK_VAN,
  VK_TRUCK,
  VK_BUS,
  VK_SPORTBIKE,
  VK_CHOPPER,
  VK_SCOOTER,
  VK_BMX,
  VK_N
};
enum VehClass { VC_CAR, VC_MOTO, VC_BICYCLE };
struct VehSpec {
  const char *name;
  VehClass cls;
  vec3 half;
  float cy;                               // half: length, height, width halves of the body box; cy: height of its middle above the road
  float wheelR, wheelW, axF, axR, track;  // axle positions along x, half track
  float mass, power, vmax, grip, brake, steer, cgY,
      drive;  // kg, kW, m/s, tyre friction, brake g, max steer angle, centre of gravity, share of drive on the front axle
  int seats;
  vec3 seat, door;
  int value;  // seat: driver's hips; door: where a person stands to get in (left side is -z). value in dollars
};
static const VehSpec VEH[VK_N] = {
    {"Yellow Cab",      VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1780, 157, 47, 1.00f, .95f, .60f, .52f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 9000},
    {"Senator",         VC_CAR, {2.64f, .62f, .97f}, .80f, .33f, .22f, 1.56f, -1.42f, .80f, 1650, 150, 52, 1.02f, .95f, .60f, .50f, 0, 5, {.10f, .62f, -.38f},
     {.25f, 0, -1.55f}, 14000},
    {"Pico",           VC_CAR, {1.95f, .66f, .84f}, .80f, .29f, .18f, 1.22f, -1.20f, .72f, 980, 72, 44, .98f, .92f, .66f, .50f, 1, 4, {.05f, .58f, -.33f},
     {.15f, 0, -1.4f}, 6500},
    {"Vesper GT",
     VC_CAR,
     {2.22f, .50f, .95f},
     .64f,
     .33f,
     .27f,
     1.36f,
     -1.24f,
     .81f,
     1420,
     360,
     82,
     1.28f,
     1.20f,
     .62f,
     .40f,
     .1f,
     2,
     {-.10f, .44f, -.37f},
     {.05f, 0, -1.55f},
     92000},
    {"Bandit 427",      VC_CAR, {2.46f, .56f, .97f}, .74f, .34f, .26f, 1.44f, -1.36f, .80f, 1610, 300, 71, 1.06f, .98f, .60f, .46f, 0, 4, {-.15f, .54f, -.38f},
     {.05f, 0, -1.55f}, 38000},
    {"Tamarack XL",
     VC_CAR,
     {2.52f, .82f, 1.02f},
     1.06f,
     .40f,
     .26f,
     1.52f,
     -1.50f,
     .86f,
     2550,
     230,
     49,
     .96f,
     .88f,
     .56f,
     .74f,
     .5f,
     7,
     {.25f, .92f, -.42f},
     {.40f, 0, -1.65f},
     41000},
    {"Regent Limousine", VC_CAR, {4.05f, .62f, .97f}, .80f, .34f, .23f, 2.95f, -2.75f, .80f, 2700, 190, 46, .98f, .85f, .56f, .52f, 0, 8, {1.75f, .62f, -.38f},
     {1.9f, 0, -1.55f},  60000},
    {"Police Interceptor",
     VC_CAR,
     {2.64f, .62f, .97f},
     .80f,
     .33f,
     .22f,
     1.56f,
     -1.42f,
     .80f,
     1850,
     235,
     62,
     1.12f,
     1.08f,
     .62f,
     .48f,
     0,
     5,
     {.10f, .62f, -.38f},
     {.25f, 0, -1.55f},
     22000},
    {"Workhorse",       VC_CAR, {2.72f, .98f, 1.0f}, 1.18f, .36f, .22f, 1.74f, -1.62f, .84f, 2350, 130, 40, .92f, .85f, .58f, .78f, 0, 3, {1.05f, .92f, -.42f},
     {1.2f, 0, -1.65f}, 16000},
    {"Hauler",
     VC_CAR,
     {3.75f, 1.45f, 1.14f},
     1.75f,
     .44f,
     .28f,
     2.30f,
     -2.20f,
     .95f,
     5200,
     165,
     33,
     .86f,
     .78f,
     .54f,
     1.05f,
     0,
     3,
     {1.95f, 1.20f, -.48f},
     {2.1f, 0, -1.85f},
     30000},
    {"City Bus", VC_CAR, {5.65f, 1.42f, 1.27f}, 1.68f,           .48f, .30f, 4.15f, -2.90f, 1.10f, 12500, 210, 27, .84f, .72f, .62f, 1.05f,
     0,          40,     {4.75f, 1.30f, -.62f}, {4.9f, 0, 2.0f}, 90000},
    {"Shuriken 900R",  VC_MOTO, {1.02f, .46f, .33f}, .62f, .31f, .16f, .70f, -.72f, 0, 285, 98, 78, 1.18f, 1.15f, .55f, .55f, 0, 2, {-.12f, .82f, 0},
     {-.1f, 0, -.75f}, 11000},
    {"Night Shift",   VC_MOTO, {1.22f, .50f, .42f}, .62f, .33f, .17f, .95f, -.72f, 0, 390, 62, 54, 1.02f, .90f, .50f, .48f, 0, 2, {-.30f, .70f, 0},
     {-.2f, 0, -.8f}, 17000},
    {"Ciao 125", VC_MOTO,          {.88f, .48f, .32f}, .58f, .23f, .12f, .62f, -.60f, 0, 185, 9, 29, 1.0f, .85f, .60f, .48f, 0,
     2,          {-.22f, .76f, 0}, {-.15f, 0, -.7f},   2400},
    {"BMX", VC_BICYCLE,       {.80f, .40f, .30f}, .52f, .25f, .05f, .48f, -.46f, 0, 92, 1.1f, 13.5f, 1.05f, .85f, .75f, .85f, 0,
     1,     {-.18f, .78f, 0}, {-.1f, 0, -.65f},   300}};

// ---- the soft body: LX x LY x LZ nodes spread over the body box; d is how far each has moved, in the body frame ----
struct Dent {
  vec3 d[LN];
};  // stored in a ring so that replays show the exact shape at any moment
struct DentPool {
  static const int N = 6000;
  std::vector<Dent> d;
  int at = 0;
  long puts = 0;
  void init() { d.resize(N); }
  int put(const vec3 *s) {
    int i = at;
    at = (at + 1) % N;
    puts++;
    memcpy(d[i].d, s, sizeof(Dent));
    return i;
  }
};
static DentPool gDents;
static vec3 latticeRest(const VehSpec &s, int i, int j, int k) {
  return {lerp(-s.half.x, s.half.x, (float)i / (LX - 1)), s.cy + lerp(-s.half.y, s.half.y, (float)j / (LY - 1)),
          lerp(-s.half.z, s.half.z, (float)k / (LZ - 1))};
}
static vec3 latticeAt(const VehSpec &s, const vec3 *d, vec3 p) {  // displacement at a point of the undeformed body; the vertex shader does the same
  float x = clampf((p.x / s.half.x * .5f + .5f) * (LX - 1), 0, LX - 1.001f), y = clampf(((p.y - s.cy) / s.half.y * .5f + .5f) * (LY - 1), 0, LY - 1.001f),
        z = clampf((p.z / s.half.z * .5f + .5f) * (LZ - 1), 0, LZ - 1.001f);
  int i = (int)x, j = (int)y, k = (int)z;
  x -= i;
  y -= j;
  z -= k;
  vec3 o{0, 0, 0};
  for (int c = 0; c < 8; c++) {
    int a = c & 1, b = c >> 1 & 1, e = c >> 2;
    o += d[((i + a) * LY + j + b) * LZ + k + e] * ((a ? x : 1 - x) * (b ? y : 1 - y) * (e ? z : 1 - z));
  }
  return o;
}

// Where a wheel sits. susp is 0 with the wheel hanging, SUSP_REST standing still and 1 at the bump stop; d is the lattice (or null). Physics and drawing both
// use this, so a bent axle looks and steers alike.
static const float SUSP_REST = .42f;
static float suspTravel(int kind) {
  static const float t[VK_N] = {.25f, .23f, .20f, .13f, .20f, .29f, .27f, .20f, .27f, .29f, .30f, .13f, .13f, .11f, .06f};
  return t[kind];
}
static vec3 wheelHub(int kind, int w, float susp, const vec3 *d) {
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  if (d) {
    vec3 b = latticeAt(s, d, h);
    h += vec3{b.x * .8f, b.y * .3f, b.z * .8f};
  }
  h.y += (susp - SUSP_REST) * suspTravel(kind);
  return h;
}
static void wheelBend(int kind, int w, const vec3 *d, float &toe,
                      float &camber) {  // toe turns the wheel about its upright (positive to the right), camber leans its top towards +z
  const VehSpec &s = VEH[kind];
  vec3 h{w < 2 ? s.axF : s.axR, s.wheelR, w & 1 ? s.track : -s.track};
  auto z = [&](float x, float y) { return latticeAt(s, d, {h.x + x, h.y + y, h.z}).z; };
  toe = clampf((z(.5f, 0) - z(-.5f, 0)) * .9f, -.32f, .32f);
  camber = clampf((z(0, .5f) - z(0, 0)) * 1.1f, -.42f, .42f);
}

enum VehPart {
  VP_BUMP_F,
  VP_BUMP_R,
  VP_HOOD,
  VP_TRUNK,
  VP_DOOR_FL,
  VP_DOOR_FR,
  VP_DOOR_RL,
  VP_DOOR_RR,
  VP_GLASS_F,
  VP_GLASS_R,
  VP_GLASS_L,
  VP_GLASS_RT,
  VP_WHEEL_FL,
  VP_WHEEL_FR,
  VP_WHEEL_RL,
  VP_WHEEL_RR,
  VP_LAMP_L,
  VP_LAMP_R,
  VP_N
};                                            // *_FL: front, left (-z)
enum VehMode { VM_PARKED, VM_RAIL, VM_SIM };  // asleep at the kerb; placed by the traffic system along a lane; full physics
enum VehLight { VL_HEAD = 1, VL_BRAKE = 2, VL_LEFT = 4, VL_RIGHT = 8, VL_REVERSE = 16, VL_SIREN = 32, VL_HORN = 64, VL_FIRE = 128, VL_TAXI = 256 };
struct VehCtl {
  float thr = 0, brk = 0, steer = 0, lean = 0;
  bool hand = false, horn = false, jump = false;
};  // thr -1..1 (negative reverses), steer -1..1 (positive turns right), lean -1..1 forward/back on two wheels
enum DriverKind { DR_NONE = -1, DR_PLAYER = 0, DR_CIVIL = 1, DR_COP = 2, DR_RACER = 3, DR_GANG = 4 };
struct Vehicle {  // PARKED and RAIL cars turn into SIM ones when something hits them, and a driverless SIM car that has come to rest goes back to PARKED
  bool on = false;
  int kind = 0, id = 0;
  VehMode mode = VM_PARKED;
  uint32_t gen = 0;
  vec3 p, v, w;
  quat q;
  VehCtl in;
  vec3 col{.5f, .1f, .1f};  // p: the point on the road under the middle of the body box; q turns body axes (+x nose, +y up, +z right) into the world; v, w:
                            // velocity and spin of the centre of mass, world frame
  float steer = 0, rpm = 900, thr = 0, spin[4] = {}, susp[4] = {SUSP_REST, SUSP_REST, SUSP_REST, SUSP_REST}, slip[4] = {};
  bool contact[4] = {};
  int gear = 1;
  float lean = 0;  // spin: wheel angle in radians; susp: 0 hanging .. 1 bottomed out
  float health = 1, fuel = 1, burn = 0, hitT = 9;
  uint32_t broken = 0, loose = 0;
  int lights = 0;
  bool engine = false, siren = false, wrecked = false, locked = false, stolen = false, mission = false;  // broken: bit per VehPart gone; loose: hanging on
  vec3 d[LN], dv[LN], set[LN];
  bool soft = false;
  int dent = -1;
  long dentAt = 0;
  int driver = -1;
  int lane = -1;
  float laneS = 0, door = 0;
  float idle = 0;  // driver: -1 nobody, 0 the player, else a DriverKind; set: how far each node has bent for good; dent: newest shape in gDents, -1 when
                   // undamaged; door: driver's door, 0 shut .. 1 wide open, below 0 the same on the passenger side; idle: seconds at rest
  float wv[4] = {}, toe[4] = {}, hitV = 0, crushT = 0, shiftT = 0, flipT = 0, fireT = 0, wetT = 0, sndT[3] = {}, exh = 0;
  vec3 mark[4];
  int marking = 0, blame = DR_NONE;
  uint8_t pin[LN] = {};  // wv: wheel spin, rad/s; toe: bent axles; hitV: closing speed of the last hit and hitT the seconds since; fireT: seconds in flames;
                         // pin: nodes something is pressing on this tick; blame: the kind of driver who last hurt it
  float boil = 0,
        stuck = 0;  // boil: seconds of steam left in a burst radiator, below 0 once it is empty; stuck: seconds a horn goes on by itself after a crash
  const VehSpec &s() const { return VEH[kind]; }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 fwd() const { return qrot(q, {1, 0, 0}); }
  vec3 up() const { return qrot(q, {0, 1, 0}); }
  vec3 right() const { return qrot(q, {0, 0, 1}); }
  vec3 local(vec3 a) const { return qrot(qconj(q), a - p); }
  float yaw() const {
    vec3 f = fwd();
    return atan2f(f.z, f.x);
  }
  float speed() const { return dot(v, fwd()); }
  vec3 cg() const { return at({0, s().cgY, 0}); }
};
static const int VEH_MAX = 72, PED_HERO = 1000;  // PED_HERO: `who` of an EV_PED_HIT that struck the player; anyone else is an index into Snap::npc

// What the replay needs to redraw a vehicle.
struct VehS {
  vec3 p;
  quat q;
  vec3 col;
  float steer = 0, spinF = 0, spinR = 0, susp[4] = {}, lean = 0, rpm = 0, burn = 0, slide = 0, door = 0,
        ex[10] = {};  // burn: 0 clean .. 1 burnt out (flames show while VL_FIRE is lit); slide: tyres sliding, 0..1
  float thr = 0;
  int8_t gear = 0;
  bool engine = false;  // for the ears: thr -1..1, gear -1 when the car runs on rails and has none
  int16_t kind = -1, dent = -1, pose = 0;
  uint32_t gen = 0, broken = 0, loose = 0;
  int lights = 0;
  int8_t driver = -1;
};
struct DebS {
  vec3 p;
  quat q;
  int16_t mesh = -1, dent = -1;
  vec3 col;
};  // a flying piece: mesh >= 0 is a PropKind, 100 + kind * VP_N + part is a car part. p, q place the mesh as it is modelled: a prop by its foot, a car part in
    // the body frame of its car. dent: the shape a car part was torn off in, for inst()
static const int DEB_N = 40;

// ---- vehicle bodies ----------------------------------------------------------
// A car is cut out of a few smooth master surfaces: a tub (plan outline swept by a height profile), the lid over it (hood and deck)
// and a glasshouse (side sheets, screens, roof). Every panel is a patch of one of them, so neighbours always meet, shut lines are real
// gaps, and the metal has a vertex every 10-15 cm for the soft body to bend.

typedef std::vector<float> Cuts;
typedef std::vector<vec2> Tab;

static float spl(const Tab &t, float x) {  // smooth lookup in a table sorted by x; never overshoots its points
  int n = (int)t.size();
  if (x <= t[0].x) return t[0].y;
  if (x >= t[n - 1].x) return t[n - 1].y;
  int i = 1;
  while (t[i].x < x) i++;
  auto sl = [&](int k) { return (t[k + 1].y - t[k].y) / (t[k + 1].x - t[k].x); };
  auto tan = [&](int k) {
    if (k == 0) return sl(0);
    if (k == n - 1) return sl(n - 2);
    float a = sl(k - 1), b = sl(k);
    return a * b <= 0 ? 0.f : 2 * a * b / (a + b);
  };
  float h = t[i].x - t[i - 1].x, u = (x - t[i - 1].x) / h, u2 = u * u, u3 = u2 * u;
  return t[i - 1].y * (2 * u3 - 3 * u2 + 1) + tan(i - 1) * h * (u3 - 2 * u2 + u) + t[i].y * (3 * u2 - 2 * u3) + tan(i) * h * (u3 - u2);
}
static vec2 bez(const vec2 *p, float t) { return p[0] * ((1 - t) * (1 - t)) + p[1] * (2 * t * (1 - t)) + p[2] * (t * t); }
static Cuts lin(float a, float b, int n) {
  Cuts c;
  for (int i = 0; i <= n; i++) c.push_back(lerp(a, b, (float)i / n));
  return c;
}
static Cuts cuts(float a, float b, float step,
                 std::initializer_list<float> ex = {}) {  // evenly spaced from a to b, passing exactly through every extra value inside
  Cuts k{a};
  for (float e : ex)
    if ((e - a) * (e - b) < 0) k.push_back(e);
  k.push_back(b);
  std::sort(k.begin(), k.end());
  if (a > b) std::reverse(k.begin(), k.end());
  Cuts o;
  for (size_t i = 0; i + 1 < k.size(); i++) {
    float d = k[i + 1] - k[i];
    if (fabsf(d) < 1e-4f) continue;
    int n = std::max(1, (int)(fabsf(d) / step + .5f));
    for (int j = 0; j < n; j++) o.push_back(k[i] + d * j / n);
  }
  o.push_back(b);
  return o;
}

struct CarDef {
  Tab plan;                             // half outline (x, z) from the middle of the nose round to the middle of the tail
  Tab sh, ctr;                          // height of the shoulder and of the centre line of hood and deck, along x
  Tab side, nose, tail;                 // how far the skin lies inside the outline at each height
  Tab over;                             // how far the flanks wrap over the top before the lid starts, along x
  float y0, yb, yF, yR, rs, ra, flare;  // underside, top of the rocker, tops of the bumpers, shoulder radius, wheel arch radius, lip of the arch
  float overF, overR;                   // the same at nose and tail
  vec2 A[3], C[3];                      // front and rear edge of the side glass sheet, seen from the side: bottom, control point, top
  float roofUp, crown, roofW, bulge, bowF, bowR, bowT,
      edge;  // arch of the roof along and across, its half width, belly of the side glass, bow of the screens and of the roof edges, rounding of the gutters
  float axF, axR, wy;
};

struct BodySkin {
  CarDef d;
  static const int N = 320;
  vec2 p[N + 1], n[N + 1], rim[N + 1];
  float L = 0;
  explicit BodySkin(const CarDef &c) : d(c) {
    const Tab &q = d.plan;
    int m = (int)q.size();
    auto P = [&](int i) { return i < 0 ? vec2{q[-i].x, -q[-i].y} : i >= m ? vec2{q[2 * m - 2 - i].x, -q[2 * m - 2 - i].y} : q[i]; };
    auto T = [&](int i) {
      vec2 a = P(i) - P(i - 1), b = P(i + 1) - P(i);
      float la = len(a), lb = len(b);
      return (a * (lb / la) + b * (la / lb)) * (1 / (la + lb));
    };
    std::vector<vec2> f;
    for (int i = 0; i + 1 < m; i++) {
      vec2 a = P(i), b = P(i + 1);
      float h = len(b - a);
      vec2 ta = T(i) * h, tb = T(i + 1) * h;
      for (int k = 0; k < 24; k++) {
        float u = k / 24.f, u2 = u * u, u3 = u2 * u;
        f.push_back(a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2));
      }
    }
    f.push_back(P(m - 1));
    std::vector<float> s{0};
    for (size_t i = 1; i < f.size(); i++) s.push_back(s.back() + len(f[i] - f[i - 1]));
    L = s.back();
    size_t j = 1;
    for (int i = 0; i <= N; i++) {
      float u = L * i / N;
      while (j + 1 < f.size() && s[j] < u) j++;
      p[i] = f[j - 1] + (f[j] - f[j - 1]) * sat((u - s[j - 1]) / (s[j] - s[j - 1]));
    }
    for (int i = 0; i <= N; i++) {
      vec2 a = i ? p[i - 1] : vec2{p[1].x, -p[1].y}, b = i < N ? p[i + 1] : vec2{p[N - 1].x, -p[N - 1].y}, t = norm(b - a);
      n[i] = {t.y, -t.x};
    }
    for (int i = 0; i <= N; i++) rim[i] = lip(L * i / N, 0);
  }
  vec2 at(const vec2 *a, float u) const {
    if (u < 0 || u > L) {
      vec2 q = at(a, clampf(u < 0 ? -u : 2 * L - u, 0, L));
      return {q.x, -q.y};
    }
    float f = u / L * N;
    int i = std::min(N - 1, (int)f);
    f -= i;
    return a[i] * (1 - f) + a[i + 1] * f;
  }
  float ins(float u, float y) const {
    vec2 o = at(p, u);
    float nx = at(n, u).x, f = smooth(.20f, .92f, nx), r = smooth(.20f, .92f, -nx),
          i = spl(d.side, y) * (1 - f - r) + (f > 0 ? spl(d.nose, y) * f : 0) + (r > 0 ? spl(d.tail, y) * r : 0);
    for (float ax : {d.axF, d.axR}) {
      float e = len(vec2{o.x - ax, y - d.wy}) - d.ra;
      if (e < .2f && f + r < .5f && y > d.wy - .1f) i -= d.flare * expf(-std::max(e, 0.f) * std::max(e, 0.f) / .0045f) * smooth(d.wy - .1f, d.wy + .05f, y);
    }
    return i;
  }
  float sh(float u) const { return spl(d.sh, at(p, u).x); }
  float over(float u) const {
    float nx = at(n, u).x, f = smooth(.3f, .8f, nx), r = smooth(.3f, .8f, -nx);
    return spl(d.over, at(p, u).x) * (1 - f - r) + d.overF * f + d.overR * r;
  }
  float wTop(float u) const { return sh(u) - d.rs + d.rs * PI / 2 + over(u); }  // the end of the skin, in the running coordinate of tub()
  vec2 lip(float u, float k) const {
    vec2 o = at(p, u), m = at(n, u);
    return o - m * (ins(u, sh(u) - d.rs) + d.rs + k);
  }
  float uOf(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (p[c].x > x ? a : b) = c;
    }
    return L * (a + sat((p[a].x - x) / std::max(1e-5f, p[a].x - p[b].x))) / N;
  }
  float rimZ(float x) const {
    int a = 0, b = N;
    while (b - a > 1) {
      int c = (a + b) / 2;
      (rim[c].x > x ? a : b) = c;
    }
    return lerp(rim[a].y, rim[b].y, sat((rim[a].x - x) / std::max(1e-5f, rim[a].x - rim[b].x)));
  }
  float topY(float x, float z) const {
    float b = std::min(1.f, fabsf(z) / std::max(.02f, rimZ(x)));
    return lerp(spl(d.ctr, x), spl(d.sh, x), powf(b, 2.6f));
  }
  vec3 top(float x, float z) const { return {x, topY(x, z), z}; }
  // The skin. u runs round the outline; w is the height up to the shoulder, then the way over it and inwards along the top. off lifts the point off the metal.
  vec3 tub(float u, float w) const {
    vec2 o = at(p, u), m = at(n, u);
    float ys = sh(u), y1 = ys - d.rs;
    if (w <= y1) {
      vec2 q = o - m * ins(u, w);
      return {q.x, w, q.y};
    }
    float i1 = ins(u, y1), th = (w - y1) / d.rs;
    if (th < PI / 2) {
      vec2 q = o - m * (i1 + d.rs * (1 - cosf(th)));
      return {q.x, y1 + d.rs * sinf(th), q.y};
    }
    vec2 q = o - m * (i1 + d.rs + (w - y1 - d.rs * PI / 2));
    return {q.x, topY(q.x, q.y), q.y};
  }
  vec3 nrm(float u, float w) const {
    const float e = .006f;
    vec3 a = tub(u + e, w) - tub(u - e, w), b = tub(u, w + e) - tub(u, w - e);
    return norm(cross(b, a));
  }
  vec3 skin(float u, float w, float off) const { return tub(u, w) + nrm(u, w) * off; }
  vec3 side(float x, float w, float off = 0) const {
    float u = uOf(x);
    return off ? skin(u, w, off) : tub(u, w);
  }
  // Side sheet of the glasshouse: s from the front to the rear pillar edge, h from belt to gutter.
  float len0(float h) const { return bez(d.A, h).x - bez(d.C, h).x; }
  vec3 G(float s, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    float x = lerp(a.x, c.x, s), x0 = lerp(d.A[0].x, d.C[0].x, s), u0 = uOf(x0);
    vec2 b = lip(u0, over(u0));
    float yb = spl(d.sh, x0), yt = lerp(d.A[2].y, d.C[2].y, s) + d.roofUp * 4 * s * (1 - s),
          k = lerp((a.y - d.A[0].y) / (d.A[2].y - d.A[0].y), (c.y - d.C[0].y) / (d.C[2].y - d.C[0].y), s), y = lerp(yb, yt, k),
          z = lerp(b.y, d.roofW - .03f * (2 * s - 1) * (2 * s - 1), k) + d.bulge * 4 * k * (1 - k);
    float H = d.A[2].y - d.A[0].y, e = std::min(std::min((1 - h) * H, s * len0(h) * .75f), (1 - s) * len0(h) * .75f);
    e = sat(1 - e / d.edge);
    z -= d.edge * .8f * (1 - sqrtf(std::max(0.f, 1 - e * e)));
    return {x, y, z};
  }
  vec3 roof(float s, float b) const {
    vec3 e = G(s, 1);
    float q = 1 - powf(fabsf(b), 2.5f);
    return {e.x + lerp(d.bowT, -d.bowT, s) * q, e.y + d.crown * q, e.z * b};
  }
  vec3 screen(bool rear, float b, float h) const {  // windshield or rear window
    float s = rear ? 1.f : 0.f;
    vec3 e = G(s, h), e0 = G(s, 0);
    float bow = rear ? -d.bowR : d.bowF, q = 1 - powf(fabsf(b), 2.4f), xb = e0.x + bow * q;
    float k = (e.y - e0.y) / (G(s, 1).y - e0.y);
    return {e.x + lerp(bow, rear ? -d.bowT : d.bowT, k) * q, e.y + lerp(topY(xb, b * e0.z) - topY(e0.x, e0.z), d.crown * q, k), e.z * b};
  }
  float sX(float x0, float x1, float h) const {
    vec2 a = bez(d.A, h), c = bez(d.C, h);
    return (a.x - lerp(x0, x1, h)) / (a.x - c.x);
  }  // a pillar line leaning from x0 at the belt to x1 at the gutter
  float sA(float w, float h) const { return w / len0(h); }
  float sC(float w, float h) const { return 1 - w / len0(h); }
};

// Writes patches of a surface into a mesh, with normals taken from the surface itself so that panels shade as one.
struct Pen {
  MB m;
  float hy = .7f;
  bool in = false;
  explicit Pen(Mesh *o) : m(o) {}
  // f(u, v) over a grid of cuts. rim: edges that turn inwards as a dark flange (1 first u, 2 last u, 4 first v, 8 last v). skip(i, j) leaves holes.
  template <class F>
  void grid(const Cuts &U, const Cuts &V, F f, int rim = 0, const std::function<bool(int, int)> &skip = nullptr, float depth = .022f) {
    int nu = (int)U.size() - 1, nv = (int)V.size() - 1;
    if (nu < 1 || nv < 1) return;
    Mesh &o = *m.out;
    uint32_t b = (uint32_t)o.v.size();
    float eu = std::max(1e-4f, fabsf(U[nu] - U[0]) * .004f) * sgn(U[nu] - U[0]), ev = std::max(1e-4f, fabsf(V[nv] - V[0]) * .004f) * sgn(V[nv] - V[0]);
    std::vector<vec3> P, Nn;
    float vote = 0;
    for (int j = 0; j <= nv; j++)
      for (int i = 0; i <= nu; i++) {
        vec3 q = f(U[i], V[j]), a = f(U[i] + eu, V[j]) - f(U[i] - eu, V[j]), c = f(U[i], V[j] + ev) - f(U[i], V[j] - ev), n = cross(a, c);
        if (len(n) < 1e-12f) {
          float mu = lerp(U[i], (U[0] + U[nu]) * .5f, .05f), mv = lerp(V[j], (V[0] + V[nv]) * .5f, .05f);
          n = cross(f(mu + eu, mv) - f(mu - eu, mv), f(mu, mv + ev) - f(mu, mv - ev));
        }
        n = norm(n);
        P.push_back(q);
        Nn.push_back(n);
        vote += dot(n, q - vec3{q.x * .8f, hy, 0});
      }
    bool fl = (vote < 0) != in;
    float su = 0;
    for (int j = 0; j <= nv; j++) {
      su = 0;
      for (int i = 0; i <= nu; i++) {
        int k = j * (nu + 1) + i;
        if (i) su += len(P[k] - P[k - 1]);
        m.vert(P[k], fl ? -Nn[k] : Nn[k], {su, P[k].y});
      }
    }
    for (int j = 0; j < nv; j++)
      for (int i = 0; i < nu; i++)
        if (!skip || !skip(i, j)) {
          uint32_t k = b + j * (nu + 1) + i;
          if (fl) {
            m.tri(k, k + nu + 2, k + 1);
            m.tri(k, k + nu + 1, k + nu + 2);
          } else {
            m.tri(k, k + 1, k + nu + 2);
            m.tri(k, k + nu + 2, k + nu + 1);
          }
        }
    if (rim) {
      Finish keep = m.st;
      m.st = S(keep.col * .16f, keep.mat == M_CARPAINT ? M_CARPAINT : M_PLAIN, .8f);
      for (int e = 0; e < 4; e++) {
        if (!(rim >> e & 1)) continue;
        int c = e < 2 ? nv : nu;
        auto id = [&](int k) { return e == 0 ? k * (nu + 1) : e == 1 ? k * (nu + 1) + nu : e == 2 ? k : nv * (nu + 1) + k; };
        uint32_t r = (uint32_t)o.v.size();
        vec3 ctr = P[(nv / 2) * (nu + 1) + nu / 2];
        for (int k = 0; k <= c; k++) {
          vec3 q = P[id(k)], n = fl ? -Nn[id(k)] : Nn[id(k)], w = norm(q - ctr);
          m.vert(q, w, {0, 0});
          m.vert(q - n * depth, w, {0, 0});
        }
        for (int k = 0; k < c; k++) {
          m.tri(r + k * 2, r + k * 2 + 2, r + k * 2 + 3);
          m.tri(r + k * 2, r + k * 2 + 3, r + k * 2 + 1);
        }
      }
      m.st = keep;
    }
  }
  template <class F>
  void patch(int nu, int nv, F f, int rim = 0) {
    grid(lin(0, 1, nu), lin(0, 1, nv), f, rim);
  }
  // Four walls and a floor sunk into a surface; f(u, v, depth) with depth in metres below the skin.
  template <class F>
  void recess(float u0, float u1, float v0, float v1, float dep, F f, int nu = 3, bool floor = true) {
    bool k = in;
    in = !in;
    for (int e = 0; e < 4; e++) {
      bool h = e < 2;
      grid(lin(0, 1, h ? nu : 1), lin(0, 1, 1),
           [&](float a, float t) { return h ? f(lerp(u0, u1, a), e ? v1 : v0, t * dep) : f(e == 3 ? u1 : u0, lerp(v0, v1, a), t * dep); });
    }
    in = k;
    if (floor) grid(lin(u0, u1, nu), lin(v0, v1, 1), [&](float u, float v) { return f(u, v, dep); });
  }
  // Turned shape: profile of (radius, distance along the axis).
  void turn(vec3 o, vec3 ax, const Tab &pr, int seg, float a0 = 0, float a1 = TAU) {
    vec3 u = fabsf(ax.y) < .9f ? norm(cross(ax, vec3{0, 1, 0})) : vec3{1, 0, 0}, w = cross(ax, u);
    int n = (int)pr.size();
    uint32_t b = (uint32_t)m.out->v.size();
    for (int j = 0; j < n; j++) {
      vec2 t = pr[std::min(j + 1, n - 1)] - pr[std::max(j - 1, 0)];
      if (len(t) < 1e-6f) t = {0, 1};
      vec2 q = norm(vec2{t.y, -t.x});
      for (int i = 0; i <= seg; i++) {
        float a = lerp(a0, a1, (float)i / seg);
        vec3 r = u * cosf(a) + w * sinf(a);
        m.vert(o + r * pr[j].x + ax * pr[j].y, r * q.x + ax * q.y, {a * pr[j].x, pr[j].y});
      }
    }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = b + j * (seg + 1) + i;
        m.tri(k, k + 1, k + seg + 2);
        m.tri(k, k + seg + 2, k + seg + 1);
      }
  }
  void turnFlat(vec3 c, vec3 a, vec3 b, int seg = 16) {
    vec3 n = norm(cross(a, b));
    uint32_t k = m.vert(c, n, {0, 0});
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg, x = cosf(t), y = sinf(t);
      m.vert(c + a * (sgn(x) * powf(fabsf(x), .72f)) + b * (sgn(y) * powf(fabsf(y), .72f)), n, {x, y});
    }
    for (int i = 0; i < seg; i++) m.tri(k, k + 1 + i, k + 2 + i);
  }  // flat disc with squarish corners
  void bar(vec3 a, vec3 b, float w, float h, vec3 up = {0, 1, 0}) {
    vec3 d = b - a;
    mat4 k = m.X;
    m.X = k * mTrans((a + b) * .5f) * mQuat(qbasis(d, up));
    m.box({0, 0, 0}, {len(d) * .5f, h, w});
    m.X = k;
  }
};
static void addMesh(Mesh &o, const Mesh &a, bool mirror = false) {  // append, reflected left to right when asked
  uint32_t b = (uint32_t)o.v.size();
  for (Vtx v : a.v) {
    if (mirror) {
      v.p.z = -v.p.z;
      v.n.z = -v.n.z;
    }
    o.v.push_back(v);
  }
  for (size_t i = 0; i < a.i.size(); i += 3) {
    o.i.push_back(b + a.i[i]);
    o.i.push_back(b + a.i[i + (mirror ? 2 : 1)]);
    o.i.push_back(b + a.i[i + (mirror ? 1 : 2)]);
  }
}

enum CarLit {
  LT_HEAD_L,
  LT_HEAD_R,
  LT_TAIL,
  LT_BRAKE,
  LT_IND_L,
  LT_IND_R,
  LT_REV,
  LT_ROOF,
  LT_RED,
  LT_BLUE,
  LT_N
};                 // meshes that glow, drawn over the lamps while they are on
struct CarModel {  // everything one kind of vehicle is made of, at one level of detail, in body axes
  Mesh body, part[VP_N], pane[VP_N], dpane[4], guts, lit[LT_N], livery[4];
  vec3 pivot[VP_N];
  mat4 plate[2];
  int plateOn[2] = {-1, -1};
  vec3 helm, head{2.4f, .65f, .7f}, tail{-2.5f, .75f, .7f};
  float helmR = .185f, helmTilt = .42f, floorY = .27f, roofY = 1.4f;  // plateOn: the part each plate is screwed to
};
struct Ln {
  int k;
  float a, b;
};  // a pillar edge: 0 = a metres behind the front edge, 1 = a metres before the rear edge, 2 = at x = a on the belt leaning to b at the gutter
struct Win {
  Ln f, r;
  int door;
};  // a side window between two edges; door 0 front, 1 rear, -1 fixed

struct CarBuild {
  int kind, q;
  const VehSpec &s;
  BodySkin sh;
  CarModel &o;
  const bool hi;
  const float step;  // q: level of detail, 0 near, 1 middle
  const Finish paint = S(0xffffff, M_CARPAINT, .32f), trim = S(0x17191b, M_PLAIN, .55f), rubber = S(0x0e0f10, M_PLAIN, .75f),
               chrome = S(0xced2d6, M_METAL, .16f, 0, .95f), alu = S(0xa9aeb2, M_METAL, .32f, 0, .85f), dark = S(0x08090a, M_PLAIN, .95f),
               pan = S(0x141516, M_PLAIN, .95f);
  Finish pane = S(0x4c5a56, M_PANE, .08f, 0, .14f);
  CarBuild(int k, int lod, const CarDef &d, CarModel &m) : kind(k), q(lod), s(VEH[k]), sh(d), o(m), hi(lod == 0), step(lod == 0 ? .125f : .42f) {
    if (!hi) pane = S(0x10161a, M_METAL, .07f, 0, .30f);
  }
  int n(int a) const { return hi ? a : std::max(1, (a + 2) / 4); }

  // Builds the right-hand half and mirrors it.
  template <class F>
  void both(Mesh &d, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(d, t);
    addMesh(d, t, true);
  }
  template <class F>
  void pair(Mesh &l, Mesh &r, F f) {
    Mesh t;
    Pen k(&t);
    f(k);
    addMesh(r, t);
    addMesh(l, t, true);
  }
  vec3 F(float t, float w, float dep = 0) const {
    return dep ? sh.skin(t, w, -dep) : sh.tub(t, w);
  }  // nose: t metres round from the middle, dep metres below the skin
  vec3 B(float t, float w, float dep = 0) const { return dep ? sh.skin(sh.L - t, w, -dep) : sh.tub(sh.L - t, w); }  // tail
  mat4 on(float u, float w, float off = 0) const {
    vec3 p = sh.skin(u, w, off), nn = sh.nrm(u, w), up = norm(projPlane({0, 1, 0}, nn));
    return mTrans(p) * mQuat(qbasis(cross(up, nn), up));
  }  // frame on the skin: x to the right of someone facing it, z out
  // A printed panel that follows the skin; side -1 puts it on the left with the text still readable.
  void decal(Mesh &d, float u, float w, float W, float H, vec4 uv, int lr = 1, float em = 0, vec3 tint = {1, 1, 1}, float off = .006f, int nx = 10) {
    MB m(&d);
    m.st = S(tint, M_SIGN, .4f, em);
    uint32_t b = (uint32_t)d.v.size();
    const int ny = 5;
    for (int j = 0; j <= ny; j++)
      for (int i = 0; i <= nx; i++) {
        float a = (float)i / nx, c = (float)j / ny, uu = u - (a - .5f) * W * lr, ww = w + (c - .5f) * H;
        vec3 p = sh.skin(uu, ww, off), n = sh.nrm(uu, ww);
        p.z *= lr;
        n.z *= lr;
        m.vert(p, n, {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, c)});
      }
    for (int j = 0; j < ny; j++)
      for (int i = 0; i < nx; i++) {
        uint32_t k = b + j * (nx + 1) + i;
        m.tri(k, k + 1, k + nx + 2);
        m.tri(k, k + nx + 2, k + nx + 1);
      }
  }
  static void flag(Mesh &d, const mat4 &X, float W, float H, vec4 uv, float em = 0) {
    MB m(&d);
    flag(m, X, W, H, uv, em);
  }
  static void flag(MB &m, const mat4 &X, float W, float H, vec4 uv, float em = 0, vec3 tint = {1, 1, 1}) {
    mat4 k = m.X;
    m.X = k * X;
    m.st = S(tint, M_SIGN, .45f, em);
    m.quadUV({-W / 2, -H / 2, 0}, {W / 2, -H / 2, 0}, {W / 2, H / 2, 0}, {-W / 2, H / 2, 0}, uv);
    m.X = k;
  }  // flat printed quad facing local +z

  // ---- flanks ----
  float archX(float w, bool rear, bool aft) const {
    float ax = rear ? sh.d.axR : sh.d.axF, dy = std::max(0.f, w - sh.d.wy), r = sh.d.ra;
    float e = dy < r ? sqrtf(r * r - dy * dy) : 0;
    return aft ? ax - e : ax + e;
  }
  float low(float x) const {
    const CarDef &d = sh.d;
    float y = x > d.axF ? d.yF : x < d.axR ? d.yR : d.yb;
    for (float ax : {d.axF, d.axR})
      if (fabsf(x - ax) < d.ra) y = std::max(y, d.wy + sqrtf(d.ra * d.ra - (x - ax) * (x - ax)));
    return y;
  }
  Cuts rows() const { return hi ? Cuts{0, .12f, .25f, .38f, .5f, .6f, .7f, .753f, .807f, .86f, 1} : Cuts{0, .35f, .7f, .86f, 1}; }
  float row(float u, float w0, float v) const {
    float y1 = sh.sh(u) - sh.d.rs, a = sh.d.rs * PI / 2;
    return v < .7f ? lerp(w0, y1, v / .7f) : v < .86f ? lerp(y1, y1 + a, (v - .7f) / .16f) : lerp(y1 + a, sh.wTop(u), (v - .86f) / .14f);
  }
  Cuts cols(float x0, float x1) const {  // columns that hit the arch exactly
    std::vector<float> k{x0, x1};
    const CarDef &d = sh.d;
    for (bool r : {false, true}) {
      float ax = r ? d.axR : d.axF, yb = r ? d.yR : d.yF;
      for (int i = 0, m = hi ? 14 : 6; i <= m; i++) {
        float a = -cosf(PI * i / m) * d.ra;
        k.push_back(ax + a * .9995f);
      }
      k.push_back(archX(yb, r, r));
      k.push_back(archX(d.yb, r, !r));
    }
    Cuts o;
    std::sort(k.begin(), k.end());
    std::vector<float> in;
    for (float a : k)
      if (a >= x0 && a <= x1) in.push_back(a);
    for (size_t i = 0; i + 1 < in.size(); i++) {
      float g = in[i + 1] - in[i];
      if (g < .004f) continue;
      int m = std::max(1, (int)(g / step + .5f));
      for (int j = 0; j < m; j++) o.push_back(in[i] + g * j / m);
    }
    o.push_back(x1);
    return o;
  }
  typedef std::function<float(float)> Edge;  // x of a shut line at a height
  static Edge line(float bottom, float top, float y0 = .3f, float y1 = .95f, float bow = 0) {
    return [=](float w) {
      float t = sat((w - y0) / (y1 - y0));
      return lerp(bottom, top, t) + bow * 4 * t * (1 - t);
    };
  }
  // Where row v of a panel meets a leaning column: x depends on the height and the height on x (the arch cuts in). Returns the skin coordinates.
  vec2 shut(const Edge &x, float v, float gap) const {
    float w = lerp(sh.d.yb, .95f, std::min(1.f, v / .8f)), u = 0;
    for (int i = 0; i < 7; i++) {
      float X = x(std::min(w, .95f));
      u = sh.uOf(X);
      w = lerp(w, row(u, std::max(sh.d.yb + gap, low(X)), v), i < 6 ? .7f : 1.f);
    }
    return {u, w};
  }
  // The pillar or sill edge you see down a shut line, and what is left when the door is gone.
  void jamb(const Edge &e) {
    both(o.body, [&](Pen &k) {
      k.m.st = S(paint.col * .22f, M_CARPAINT, .5f);
      k.grid({-.05f, .05f}, hi ? Cuts{0, .3f, .6f, .75f, .97f} : Cuts{0, .7f, .97f}, [&](float a, float v) {
        vec2 q = shut([&](float w) { return e(w) + a; }, v, 0);
        return sh.skin(q.x, q.y, -.024f);
      });
    });
  }
  // Wing or quarter: fixed end x0 at one side, a shut line at the other.
  void wing(Mesh &d, float x0, float x1, const Edge &e, bool atHi) {
    both(d, [&](Pen &k) {
      k.m.st = paint;
      float xe = e(.9f), far = .35f;
      k.grid(
          cols(x0, x1), rows(),
          [&](float x, float v) {
            float f = sat(1 - (atHi ? x1 - x : x - x0) / far);
            vec2 q = shut([&](float w) { return x + (e(w) - xe) * f; }, v, 0);
            return sh.tub(q.x, q.y);
          },
          (atHi ? 2 : 1) | 8);
    });
  }
  void lipAndWell(Mesh &d, bool rear) {  // rolled edge of the arch and the liner behind it
    const CarDef &c = sh.d;
    float ax = rear ? c.axR : c.axF, zi = s.track - s.wheelW * .5f - .13f;
    both(d, [&](Pen &k) {
      float a0 = asinf(clampf(((rear ? c.yb : c.yb) - c.wy) / c.ra, -.6f, .6f));
      auto P = [&](float a, float t) {
        float x = ax + cosf(a) * c.ra, y = c.wy + sinf(a) * c.ra;
        vec3 p = sh.side(x, y);
        p.z -= t;
        return p;
      };
      if (hi) {
        k.m.st = S(paint.col * .5f, M_CARPAINT, .4f);
        k.grid(lin(a0, PI - a0, 18), {0, .035f}, P);
      }
      k.m.st = dark;
      k.in = true;
      k.grid(lin(a0 - .2f, PI - a0 + .2f, n(10)), {0, 1}, [&](float a, float t) {
        vec3 p = P(a, .034f);
        float r = c.ra + .012f;
        return vec3{ax + cosf(a) * r, c.wy + sinf(a) * r, lerp(p.z, zi, t)};
      });
      k.grid(lin(-1, 1, n(6)), {0, 1}, [&](float a, float t) {
        float r = c.ra + .014f;
        return vec3{ax + a * r, lerp(c.y0, c.wy + sqrtf(std::max(0.f, r * r - a * a * r * r)), t), zi};
      });
    });
  }
  void rocker(Mesh &d, Finish f) {
    const CarDef &c = sh.d;
    both(d, [&](Pen &k) {
      k.m.st = f;
      k.grid(
          cuts(c.axR + c.ra, c.axF - c.ra, step), hi ? Cuts{0, .5f, 1} : Cuts{0, 1}, [&](float x, float v) { return sh.side(x, lerp(c.y0, c.yb - .004f, v)); },
          4 | 8, nullptr, .05f);
    });
  }
  // A door: outer skin, inner trim and pocket. Left and right go to different parts.
  void door(int f, const Edge &e0, const Edge &e1, Finish inner, float handleX, float handleY) {
    const float g = .0035f;
    jamb(e0);
    jamb(e1);
    pair(o.part[f ? VP_DOOR_RL : VP_DOOR_FL], o.part[f ? VP_DOOR_RR : VP_DOOR_FR], [&](Pen &k) {
      auto at = [&](float a, float v, float off) {
        vec2 q = shut([&](float w) { return lerp(e0(w) + g, e1(w) - g, a); }, v, .003f);
        return off ? sh.skin(q.x, q.y, off) : sh.tub(q.x, q.y);
      };
      float L = e1(.6f) - e0(.6f);
      k.m.st = paint;
      k.grid(lin(0, 1, std::max(2, (int)(L / step + .5f))), rows(), [&](float a, float v) { return at(a, v, 0); }, hi ? 15 : 0);
      if (!hi) return;
      k.in = true;
      k.m.st = inner;
      auto card = [&](float a, float v) {
        vec3 p = at(a, v * .84f, 0);
        p.z -= .055f + .02f * smooth(.45f, .50f, v) - .035f * smooth(.52f, .56f, v) * smooth(.66f, .62f, v);
        return p;
      };
      k.grid(lin(.02f, .98f, 7), {0, .2f, .44f, .5f, .53f, .57f, .61f, .65f, .8f, 1}, card);
      k.in = false;
      {
        vec3 a = card(.05f, 0), b = card(.05f, 1);
        (void)a;
        vec3 b2 = card(.95f, 1);
        k.m.st = trim;
        k.m.quad(b, b2, at(.95f, .985f, 0), at(.05f, .985f, 0));
      }
      k.m.st = alu;
      vec3 h = card(.78f, .72f);
      k.m.box(h - vec3{0, 0, .012f}, {.045f, .012f, .010f});
      k.m.st = trim;
      k.m.box(card(.35f, .55f) - vec3{0, 0, .03f}, {L * .22f, .02f, .03f});
      handle(k, handleX, handleY);
    });
  }
  void handle(Pen &k, float x, float y) {
    mat4 K = k.m.X;
    k.m.X = on(sh.uOf(x), y);
    k.m.st = S(0x0a0a0b, M_PLAIN, .8f);
    k.m.box({0, 0, .001f}, {.085f, .026f, .002f});
    k.m.st = handleF;
    k.m.roundBox({-.004f, .008f, .014f}, {.078f, .011f, .009f}, .006f);
    k.m.st = chrome;
    k.m.cyl({.105f, .006f, 0}, {.105f, .006f, .005f}, .010f, .009f, 8);
    k.m.X = K;
  }
  Finish handleF = S(0x17191b, M_PLAIN, .45f);
  void moulding(Mesh &d, float xa, float xb, float y, float h, float off, Finish f) {
    both(d, [&](Pen &k) { strip(k, xa, xb, y, h, off, f); });
  }
  void strip(Pen &k, float xa, float xb, float y, float h, float off, Finish f) {
    k.m.st = f;
    if (!hi) {
      k.grid({xa, xb}, {y - h * .5f, y + h * .5f}, [&](float x, float w) { return sh.side(x, w, off); });
      return;
    }
    k.grid(cuts(xa, xb, .22f), {0, 1, 2, 3}, [&](float x, float t) {
      static const float yy[] = {-.5f, -.36f, .36f, .5f}, oo[] = {.001f, 1, 1, .001f};
      float a = clampf(t, 0, 3);
      int i = std::min(2, (int)a);
      a -= i;
      return sh.side(x, y + h * lerp(yy[i], yy[i + 1], a), off * lerp(oo[i], oo[i + 1], a));
    });
  }

  // ---- lid, cowl and deck ----
  // Both lids: a runs from the outer edge (nose or tail) to the screen, b across.
  float edgeX(bool rear, float z) const {
    int a = 0, b = 0;
    for (int i = 0; i <= BodySkin::N / 2; i++) {
      int k = rear ? BodySkin::N - i : i;
      vec2 r = sh.lip(sh.L * k / BodySkin::N, sh.over(sh.L * k / BodySkin::N));
      if (r.y >= z) {
        b = i;
        break;
      }
      a = i;
    }
    vec2 r0 = lipAt(rear, a), r1 = lipAt(rear, b);
    return lerp(r0.x, r1.x, sat((z - r0.y) / std::max(1e-5f, r1.y - r0.y)));
  }
  vec2 lipAt(bool rear, int i) const {
    float u = sh.L * (rear ? BodySkin::N - i : i) / BodySkin::N;
    return sh.lip(u, sh.over(u));
  }
  float lidZ(float x) const {
    float u = sh.uOf(x);
    for (int i = 0; i < 3; i++) u += (sh.lip(u, sh.over(u)).x - x);
    return sh.lip(u, sh.over(u)).y;
  }  // half width of the opening at x
  std::function<vec3(float, float)> lid(bool rear, float xCorner, float xBase, float bow, float g) const {
    std::vector<vec2> e;
    float zc = lidZ(xCorner) - g;
    for (int i = 0; i <= 24; i++) {
      float z = zc * i / 24;
      e.push_back({z, edgeX(rear, z) + (rear ? g : -g)});
    }
    return [this, e, zc, xBase, bow, g](float a, float b) {
      float t = fabsf(b), xf = spl(e, t * zc), xw = xBase + bow * (1 - powf(t, 2.4f)), xs = lerp(e.back().y, xBase, a), x = lerp(xf, xw, a);
      return sh.top(x, b * (lidZ(xs) - g));
    };
  }

  // ---- glasshouse ----
  float at(Ln l, float h) const { return l.k == 0 ? sh.sA(l.a, h) : l.k == 1 ? sh.sC(l.a, h) : sh.sX(l.a, l.b, h); }
  void glasshouse(const std::vector<Win> &win, float h1, float h2, Finish frame, Finish pillar, bool rearScreen = true, float roofBack = 1) {
    if (!hi) pane = S(lerp(rgb(0x10161a), seatF.col, .26f), M_METAL, .07f, 0, .30f);  // from afar the panes are solid and carry a hint of the seats
    const float seal = .012f;
    auto G = [&](float s, float h, float in_) {
      vec3 p = sh.G(s, h);
      p.z -= in_;
      return p;
    };
    const Cuts top = lin(h2, 1, hi ? 4 : 1);
    Cuts all = lin(0, h2, n(8));
    all.insert(all.end(), top.begin() + 1, top.end());  // neighbours share their rows, or daylight shows between them
    auto strip2 = [&](Pen &k, Ln a, Ln b, const Cuts &H, int nx, float in_ = 0, int rim = 0) {
      k.grid(lin(0, 1, nx), H, [&, in_](float t, float h) { return G(lerp(at(a, h), at(b, h), t), h, in_); }, rim);
    };
    auto sheet = [&](Pen &k, Ln a, Ln b, float ga, float gb, float h0, float h3, int nx, int ny, float in_ = 0, int rim = 0) {
      k.grid(
          lin(0, 1, nx), lin(h0, h3, ny),
          [&, in_](float t, float h) {
            float l = sh.len0(h);
            return G(lerp(at(a, h) + ga / l, at(b, h) - gb / l, t), h, in_);
          },
          rim);
    };
    const Ln s0{0, 0, 0}, s1{1, 0, 0}, wf = win[0].f, wr = win.back().r;
    const int nr = std::max(n(5), (int)((at(s1, 0) - at(wr, 0)) * sh.len0(0) / step)), nm = std::max(n(8), (int)(sh.len0(.5f) / step));
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      strip2(k, s0, wf, all, hi ? 4 : 1);
      strip2(k, wr, s1, all, nr);
      strip2(k, wf, wr, top, nm);
      for (size_t i = 0; i + 1 < win.size(); i++) {
        k.m.st = pillar;
        sheet(k, win[i].r, win[i + 1].f, 0, 0, 0, h2, 1, n(6));
      }
      if (!hi) return;
      k.m.st = trim;
      k.grid(cuts(0, 1, .06f), {0, 1, 2}, [&](float s, float v) {
        vec3 p = sh.G(s, 1);
        return p + vec3{0, .005f - .012f * v + (v == 1 ? .004f : 0), v == 1 ? .004f : v > 1 ? .003f : -.004f};
      });
      k.in = true;
      k.m.st = S(inner.col * 1.05f, M_CLOTH, .9f);
      strip2(k, s0, wf, lin(0, .97f, 6), 2, .024f);
      strip2(k, wr, s1, lin(0, .97f, 6), 3, .024f);
      for (size_t i = 0; i + 1 < win.size(); i++) sheet(k, win[i].r, win[i + 1].f, -.012f, -.012f, 0, .97f, 1, 4, .030f);
      k.in = false;
    });
    for (auto &w : win) {
      Mesh &L = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RL : VP_DOOR_FL], &R = w.door < 0 ? o.body : o.part[w.door ? VP_DOOR_RR : VP_DOOR_FR];
      pair(L, R, [&](Pen &k) {
        k.m.st = frame;
        sheet(k, w.f, w.r, 0, 0, h1, h2, n(6), 1, -.002f, hi ? 4 : 0);
        if (!hi) return;
        k.m.st = rubber;
        Ln f0 = w.f, r0 = w.r;
        auto edge = [&](Ln a, float d0, float d1, float hb) {
          k.grid(
              {0, 1}, lin(0, hb, 5),
              [&](float t, float h) {
                float l = sh.len0(h);
                return G(at(a, h) + lerp(d0, d1, t) / l, h, -.003f);
              },
              d1 > 0 ? 2 : 1, nullptr, .018f);
        };
        edge(f0, 0, seal * 1.6f, h1);
        edge(r0, -seal * 1.6f, 0, h1);
        sheet(k, f0, r0, 0, 0, 0, .035f, 5, 1, -.004f, 8);
        for (int e = 0; e < 2; e++) {
          Ln a = e ? w.r : w.f;
          float sg = e ? -1.f : 1.f, rr = .055f;
          vec3 c = G(at(a, h1) + sg * seal * 1.5f / sh.len0(h1), h1, -.002f);
          std::vector<vec3> ar;
          float H = sh.G(.5f, 1).y - sh.G(.5f, 0).y;
          for (int i = 0; i <= 5; i++) {
            float t = PI / 2 * i / 5, dx = rr * (1 - cosf(t)), dy = rr * (1 - sinf(t)), h = h1 - dy / H;
            ar.push_back(G(at(a, h) + sg * (seal * 1.5f + dx) / sh.len0(h), h, -.002f));
          }
          uint32_t b = k.m.vert(c, {0, 0, 1}, {0, 0});
          for (auto &p : ar) k.m.vert(p, {0, 0, 1}, {0, 0});
          for (int i = 0; i < 5; i++) {
            if (e)
              k.m.tri(b, b + 2 + i, b + 1 + i);
            else
              k.m.tri(b, b + 1 + i, b + 2 + i);
          }
        }
      });
      Mesh &gl = w.door < 0 ? o.pane[VP_GLASS_L] : o.dpane[w.door ? 2 : 0], &gr = w.door < 0 ? o.pane[VP_GLASS_RT] : o.dpane[w.door ? 3 : 1];
      pair(gl, gr, [&](Pen &k) {
        k.m.st = pane;
        sheet(k, w.f, w.r, 0, 0, 0, h1 + .01f, hi ? 5 : 1, hi ? 3 : 1, hi ? .010f : .003f);
      });
    }
    screen(false, o.body, o.pane[VP_GLASS_F]);
    if (rearScreen) screen(true, o.body, o.pane[VP_GLASS_R]);
    Pen r(&o.body);
    r.m.st = paint;
    r.hy = 0;
    r.grid(lin(0, roofBack, std::max(n(8), (int)(sh.len0(1) / step))), lin(-1, 1, n(12)), [&](float s, float b) { return sh.roof(s, b); });
  }
  void screen(bool rear, Mesh &d, Mesh &gl, float h0 = 0, float mx = .045f, float my0 = .05f, float my1 = .05f) {  // glass with a black printed border
    const int rows_ = hi && h0 == 0 ? 9 : n(5);
    auto P = [&](float b, float h) { return sh.screen(rear, b, lerp(h0, 1, h)); };
    Cuts U{-1, -1 + mx}, V{0, my0};
    for (int i = 1, k = n(12); i <= k; i++) U.push_back(lerp(-1 + mx, 1 - mx, (float)i / k));
    U.push_back(1);
    for (int i = 1; i <= rows_; i++) V.push_back(lerp(my0, 1 - my1, (float)i / rows_));
    V.push_back(1);
    int nu = (int)U.size() - 2, nv = (int)V.size() - 2;
    auto mid = [=](int i, int j) { return i > 0 && i < nu && j > 0 && j < nv; };
    Pen k(&d);
    k.m.st = S(0x0b0c0d, M_PLAIN, .22f);
    k.grid(U, V, P, 0, mid);
    Pen g(&gl);
    g.m.st = pane;
    g.grid(U, V, P, 0, [=](int i, int j) { return !mid(i, j); });
  }

  // ---- lamps ----
  struct Bulb {
    float t, w, r;
  };
  // Headlamp: chrome bowls in a dark housing behind a clear, fluted lens. t runs round from the middle of the nose.
  void headlamp(float t0, float t1, float w0, float w1, float dep, std::initializer_list<Bulb> bulbs, float amber0 = 0, float amber1 = 0,
                Finish house = S(0xb9bfc4, M_METAL, .22f, 0, .9f)) {
    vec3 c{};
    int nb = 0;
    for (auto &b : bulbs) {
      c += F(b.t, b.w, .02f);
      nb++;
    }
    o.head = c / (float)nb;
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      auto f = [&](float t, float w, float dp) { return F(t, w, dp); };
      if (!hi) {
        k.m.st = S(0xaab4ba, M_METAL, .10f, 0, .55f);
        k.grid(lin(t0, t1, 3), {w0, w1}, [&](float t, float w) { return F(t, w); });
        if (amber1 > amber0) {
          k.m.st = S(0xd87a1c, M_PLAIN, .2f);
          k.grid(lin(amber0, amber1, 1), {w0, w1}, [&](float t, float w) { return F(t, w, -.004f); });
        }
        return;
      }
      k.m.st = house;
      k.recess(t0, t1, w0, w1, dep, f, 6);
      for (auto &b : bulbs) {
        vec3 p = F(b.t, b.w, .012f);
        float r = b.r;
        k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
        k.turn(p - vec3{dep * .9f, 0, 0}, {1, 0, 0}, {{r * .16f, 0}, {r * .45f, dep * .12f}, {r * .75f, dep * .38f}, {r, dep * .86f}, {r * 1.06f, dep * .88f}},
               16);
        k.m.st = S(0xf2f4f6, M_PLAIN, .08f);
        k.m.ball(p - vec3{dep * .62f, 0, 0}, {.018f, .013f, .013f}, 8, 5);
      }
      if (amber1 > amber0) {
        k.m.st = S(0xd9791a, M_PLAIN, .16f);
        k.grid(lin(amber0, amber1, 5), lin(w0, w1, 1), [&](float t, float w) { return F(t, w, .006f); });
      }
    });
    if (hi)
      pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
        k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
        k.grid(lin(t0, t1, 10), lin(w0, w1, 2), [&](float t, float w) { return F(t, w, .001f + .0016f * sinf(t * 120)); });
      });
    pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
      k.m.st = S(0xfff3dc, M_GLOW, .5f, .55f);
      for (auto &b : bulbs) {
        vec3 p = F(b.t, b.w, .004f);
        k.turn(p, {1, 0, 0}, {{b.r * .92f, 0}, {.0001f, .004f}}, 12);
      }
    });
    if (amber1 > amber0)
      pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
        k.m.st = S(0xff9a1e, M_GLOW, .5f, .35f);
        k.grid(lin(amber0, amber1, 3), {w0 + .01f, w1 - .01f}, [&](float t, float w) { return F(t, w, -.005f); });
      });
  }
  // Tail lamp segment. c: 0 red (tail and brake), 1 amber (indicator), 2 white (reverse).
  void taillamp(float t0, float t1, float w0, float w1, int c, float ribs = 60, bool low = true) {
    static const unsigned base[] = {0x8e0d14, 0xc46a12, 0xc9ced0};
    if (c == 0) o.tail = B((t0 + t1) * .5f, (w0 + w1) * .5f, 0);
    auto rib = [=](float t) { return ribs > 0 ? .0012f * sinf(t * ribs * 4) : 0; };
    both(o.body, [&](Pen &k) {
      k.m.st = S(base[c], M_PLAIN, .10f);
      if (hi) {
        k.grid(cuts(t0, t1, .022f), lin(w0, w1, 2), [&](float t, float w) { return B(t, w, .004f + rib(t)); });
        k.m.st = S(0x2a0608, M_PLAIN, .5f);
        k.recess(t0, t1, w0, w1, .02f, [&](float t, float w, float dp) { return B(t, w, dp); }, 3, false);
      } else
        k.grid({t0, (t0 + t1) / 2, t1}, {w0, w1}, [&](float t, float w) { return B(t, w); });
    });
    auto lit = [&](Mesh &l, Mesh &r, unsigned col, float e, float off, float sh_) {
      pair(l, r, [&](Pen &k) {
        k.m.st = S(col, M_GLOW, .5f, e);
        float mt = (t1 - t0) * sh_, mw = (w1 - w0) * sh_;
        k.grid(lin(t0 + mt, t1 - mt, 4), {w0 + mw, w1 - mw}, [&](float t, float w) { return B(t, w, -off); });
      });
    };
    if (c == 0) {
      if (low) lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, .0f, .004f, .04f);
      lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, .006f, .06f);
    } else if (c == 1)
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .30f, .006f, .05f);
    else
      lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, .006f, .05f);
  }
  // Bumper sweeping from the middle round the corner to the wheel arch. A hole is left for the intake.
  void bumper(bool rear, float yb, float yt, float holeT, float h0, float h1, Finish f, float lipOut = .010f) {
    const CarDef &c = sh.d;
    Mesh &d = o.part[rear ? VP_BUMP_R : VP_BUMP_F];
    float ax = rear ? c.axR : c.axF, L = sh.L, xe = ax + (rear ? -c.ra : c.ra), te = rear ? L - sh.uOf(xe) : sh.uOf(xe), tc = te * .72f;
    auto P = [&, rear](float t, float w, float dep) {
      if (t > tc) {
        float x = archX(w, rear, rear) + (rear ? -.006f : .006f), tt = rear ? L - sh.uOf(x) : sh.uOf(x);
        t = lerp(tc, tt, (t - tc) / (te - tc));
      }
      return rear ? B(t, w, dep - lipOut) : F(t, w, dep - lipOut);
    };
    both(d, [&](Pen &k) {
      k.m.st = f;
      Cuts U = cuts(0, te, step, {holeT, tc}), V = hi ? cuts(yb, yt, .07f, {h0, h1}) : cuts(yb, yt, .2f, {h0, h1});
      k.grid(
          U, V, [&](float t, float w) { return P(t, w, 0); }, 4 | 8 | 2,
          holeT <= 0 ? std::function<bool(int, int)>() : [&](int i, int j) { return U[i] < holeT - .001f && V[j] > h0 - .001f && V[j] < h1 - .001f; }, .05f);
      if (holeT > 0) {
        k.m.st = dark;
        k.recess(0, holeT, h0, h1, .07f, P, hi ? 5 : 2);
        if (hi) {
          k.m.st = trim;
          for (int i = 1; i < 4; i++) {
            float w = lerp(h0, h1, i / 4.f);
            k.grid(cuts(0, holeT, .2f), {w - .004f, w + .004f}, [&](float t, float ww) { return P(t, ww, .02f); });
          }
        }
      }
    });
    o.plateOn[rear] = rear ? VP_BUMP_R : VP_BUMP_F;
  }
  void chin(bool rear, float y0, float y1, Finish f) {  // dark valance under a bumper
    float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .02f;
    both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = f;
      k.grid(cuts(0, te, step), {y0, y1}, [&](float t, float w) {
        float in = .004f + .05f * (y1 - w) / (y1 - y0);
        return rear ? B(t, w, in) : this->F(t, w, in);
      });
    });
  }
  void bumperStrip(bool rear, float w, float h, float off, Finish f, float t0 = 0) {  // rubbing strip round a bumper
    if (!hi) return;
    float xe = rear ? sh.d.axR - sh.d.ra : sh.d.axF + sh.d.ra, te = (rear ? sh.L - sh.uOf(xe) : sh.uOf(xe)) - .05f;
    both(o.part[rear ? VP_BUMP_R : VP_BUMP_F], [&](Pen &k) {
      k.m.st = f;
      k.grid(cuts(t0, te, .16f), {0, 1, 2, 3}, [&](float t, float v) {
        static const float yy[] = {-.5f, -.34f, .34f, .5f}, oo[] = {.006f, 1, 1, .006f};
        int i = std::min(2, (int)clampf(v, 0, 3));
        float a = v - i, z = .010f + off * lerp(oo[i], oo[i + 1], a), y = w + h * lerp(yy[i], yy[i + 1], a);
        return rear ? B(t, y, -z) : this->F(t, y, -z);
      });
    });
  }
  // Panel between bumper and lid at nose or tail with rectangular openings cut in it.
  void fascia(Mesh &d, bool rear, float t0, float t1, float w0, std::vector<vec4> holes, Finish f, bool top = true) {  // hole: t0 t1 w0 w1
    std::vector<float> ue, we;
    for (auto &h : holes) {
      ue.push_back(h.x);
      ue.push_back(h.y);
      we.push_back(h.z);
      we.push_back(h.w);
    }
    auto mk = [&](float a, float b, float st, std::vector<float> &e) {
      std::sort(e.begin(), e.end());
      Cuts r{a};
      float at = a;
      e.push_back(b);
      for (float x : e)
        if (x > at + .002f && x <= b) {
          int m = std::max(1, (int)((x - at) / st + .5f));
          for (int i = 1; i <= m; i++) r.push_back(lerp(at, x, (float)i / m));
          at = x;
        }
      return r;
    };
    both(d, [&](Pen &k) {
      float um = rear ? sh.L - t0 : t0, y1 = sh.sh(um) - sh.d.rs, ex = PI / 2 * sh.d.rs;
      Cuts U = mk(t0, t1, step, ue), V = mk(w0, y1, hi ? .06f : .2f, we);
      float wm = w0;
      for (auto &h : holes) wm = std::max(wm, h.w);
      if (top)
        for (float a : hi ? Cuts{.33f, .66f, 1, 2} : Cuts{1, 2}) V.push_back(y1 + a);
      auto P = [&](float t, float w) {
        float u = rear ? sh.L - t : t, yy = sh.sh(u) - sh.d.rs;
        if (w > y1) {
          float a = w - y1;
          w = a <= 1 ? yy + ex * a : lerp(yy + ex, sh.wTop(u), a - 1);
        } else if (w > wm)
          w = wm + (w - wm) * (yy - wm) / (y1 - wm);
        return sh.tub(u, w);
      };
      std::vector<vec4> H(holes);
      k.m.st = f;
      k.grid(U, V, P, top ? 8 : 0, [&](int i, int j) {
        float a = (U[i] + U[i + 1]) / 2, b = (V[j] + V[j + 1]) / 2;
        for (auto &h : H)
          if (a > h.x && a < h.y && b > h.z && b < h.w) return true;
        return false;
      });
    });
  }
  // Grille in an opening: a dark box with bars. style 0 horizontal bars, 1 egg crate, 2 upright bars, 3 mesh.
  void grille(float t0, float t1, float w0, float w1, int style, int nb, Finish bar, float dep = .06f) {
    both(o.body, [&](Pen &k) {
      k.m.st = dark;
      k.recess(t0, t1, w0, w1, dep, [&](float t, float w, float dp) { return F(t, w, dp); }, hi ? 3 : 1);
      if (!hi) {
        k.m.st = S(bar.col * .5f, bar.mat, bar.rough, 0, bar.param);
        k.grid({t0, t1}, {lerp(w0, w1, .35f), lerp(w0, w1, .65f)}, [&](float t, float w) { return F(t, w, .012f); });
        return;
      }
      k.m.st = bar;
      int nh = style == 2 ? 0 : style == 1 ? nb / 2 : nb, nv = style == 0 ? 0 : style == 2 ? nb : style == 1 ? nb : nb * 2;
      for (int i = 1; i <= nh; i++) {
        float w = lerp(w0, w1, i / (nh + 1.f)), h = .0035f;
        k.grid(lin(t0, t1, 3), {0, 1, 2}, [&](float t, float a) { return F(t, w + (a - 1) * h, a == 1 ? .008f : .016f); });
      }
      for (int i = 0; i < nv; i++) {
        float t = lerp(t0, t1, (i + .5f) / nv), h = .0035f;
        k.grid({0, 1, 2}, {w0, w1}, [&](float a, float w) { return F(t + (a - 1) * h, w, a == 1 ? .007f : .016f); });
      }
    });
  }
  void surround(Mesh &d, bool rear, float t0, float t1, float w0, float w1, float b, Finish f, float off = .006f) {  // bright frame round an opening
    if (hi)
      both(d, [&](Pen &k) {
        k.m.st = f;
        auto P = [&](float t, float w, float o_) { return rear ? B(t, w, -o_) : F(t, w, -o_); };
        for (int e = 0; e < 4; e++) {
          if (e == 2 && t0 <= 0) continue;
          bool h = e < 2;
          float a = e == 0 ? w0 - b : e == 1 ? w1 : e == 2 ? t0 - b : t1;
          k.grid(h ? lin(std::max(0.f, t0 - b), t1 + b, 6) : Cuts{0, .5f, 1}, h ? Cuts{0, .5f, 1} : lin(w0 - b, w1 + b, 2), [&](float u, float v) {
            float c = h ? v : u, z = off * (1 - 4 * (c - .5f) * (c - .5f)) + .001f;
            return h ? P(u, a + b * c, z) : P(a + b * c, v, z);
          });
        }
      });
  }

  // ---- trim, glass, inside ----
  void mirrors(float x, float y, Finish f, vec3 h = {.055f, .062f, .105f}, bool arm = false) {
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) {
      vec3 p = sh.side(x, sh.sh(sh.uOf(x)) - .02f), c{x + .015f, y, p.z + h.z + .055f};
      if (!hi) {
        k.m.st = f;
        k.m.box(c, h * .9f, 0);
        return;
      }
      k.m.st = trim;
      if (arm) {
        for (float d : {-.8f, .8f}) k.m.cyl(p + vec3{0, .02f, 0}, c + vec3{0, h.y * d, -h.z * .5f}, .012f, .012f, 6);
      } else
        k.m.cyl(p + vec3{.01f, .02f, -.03f}, c - vec3{0, h.y * .5f, h.z * .5f}, .034f, .026f, 8);
      k.m.st = f;
      Ring r[] = {{c + vec3{-h.x, 0, 0}, {0, 0, h.z * .94f}, {0, h.y * .94f, 0}, f.col, f.mat, f.rough},
                  {c + vec3{-h.x * .6f, 0, 0}, {0, 0, h.z}, {0, h.y, 0}, f.col, f.mat, f.rough},
                  {c + vec3{h.x * .3f, 0, -.004f}, {0, 0, h.z * .88f}, {0, h.y * .88f, 0}, f.col, f.mat, f.rough},
                  {c + vec3{h.x, 0, -.012f}, {0, 0, h.z * .45f}, {0, h.y * .5f, 0}, f.col, f.mat, f.rough}};
      k.m.loft(r, 4, 16, true, .72f);
      k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
      k.turnFlat(c - vec3{h.x + .002f, 0, 0}, {0, 0, h.z * .82f}, {0, h.y * .82f, 0});
    });
  }
  void wipers(float x, float len_, float y) {
    if (!hi) return;
    Pen k(&o.body);
    k.m.st = rubber;
    for (float z : {-.52f, .06f}) {
      vec3 a = sh.screen(false, z / .80f, .01f), b = sh.screen(false, (z + len_ * .95f) / .80f, .10f);
      a.x += .03f;
      vec3 e = norm(cross(b - a, sh.screen(false, 0, .3f) - sh.screen(false, 0, .1f)));
      if (e.x < 0) e = -e;
      a += e * .016f;
      b += e * .016f;
      k.bar(a, b, .005f, .006f, e);
      vec3 p{x + .05f, y, z + .05f};
      k.bar(p, lerp(a, b, .5f) + e * .012f, .007f, .004f);
      k.m.cyl(p - vec3{0, .02f, 0}, p + vec3{0, .008f, 0}, .014f, .012f, 8);
    }
  }
  void seat(Mesh &d, vec3 hip, float w, Finish f, float rec = .30f, float hb = .33f, bool rest = true) {
    MB m(&d);
    m.st = f;
    m.roundBox({hip.x + .13f, hip.y - .15f, hip.z}, {.27f, .085f, w}, .05f);
    mat4 X = mTrans({hip.x - .16f, hip.y - .12f, hip.z}) * mQuat(qaxis({0, 0, 1}, rec));
    m.X = X;
    m.roundBox({0, hb, 0}, {.07f, hb, w}, .05f);
    m.st = S(f.col * .82f, f.mat, f.rough);
    m.roundBox({.05f, hb * .95f, w * .82f}, {.055f, hb * .8f, w * .17f}, .035f);
    m.roundBox({.05f, hb * .95f, -w * .82f}, {.055f, hb * .8f, w * .17f}, .035f);
    if (rest) {
      m.st = f;
      m.roundBox({.0f, 2 * hb + .115f, 0}, {.045f, .085f, .125f}, .035f);
      m.st = chrome;
      for (float z : {-.05f, .05f}) m.cyl({0, 2 * hb - .02f, z}, {0, 2 * hb + .06f, z}, .006f, .006f, 6, false);
    }
    m.X = mat4();
  }
  void bench(Mesh &d, vec3 hip, float w, Finish f, float rec = .36f, float hb = .31f) {
    MB m(&d);
    m.st = f;
    m.roundBox({hip.x + .14f, hip.y - .16f, hip.z}, {.27f, .10f, w}, .05f);
    m.X = mTrans({hip.x - .15f, hip.y - .12f, hip.z}) * mQuat(qaxis({0, 0, 1}, rec));
    m.roundBox({0, hb, 0}, {.08f, hb, w}, .05f);
    for (float z : {-.36f, .36f})
      if (w > .5f) m.roundBox({0, 2 * hb + .05f, z}, {.045f, .06f, .12f}, .03f);
    m.X = mat4();
  }
  vec3 keepIn(vec3 p) const {  // pulls a point of the interior inside the pillars and side glass
    float s0 = clampf((sh.d.A[0].x - p.x) / sh.len0(0), 0, 1), yb = sh.G(s0, 0).y;
    if (p.y <= yb) return p;
    float h = 0;
    while (h < .95f && sh.G(0, h).y < p.y) h += .05f;
    float xa = bez(sh.d.A, h).x - .07f + sh.d.bowF * .8f * (1 - powf(sat(fabsf(p.z) / sh.d.roofW), 2.4f));
    p.x = std::min(p.x, xa);
    float zm = sh.G(clampf(sh.sX(p.x, p.x, h), 0, 1), h).z - .05f;
    p.z = clampf(p.z, -zm, zm);
    return p;
  }
  // Dashboard, wheel, floor and trims in the space between firewall x1 and rear wall x0. yd: top of the dash.
  void cockpit(float x1, float x0, float yd, float zw, Finish f, float yf = .27f, bool consoleOn = true) {
    if (!hi) return;
    vec3 st = s.seat;
    o.floorY = yf;
    o.roofY = sh.roof(.4f, st.z / sh.d.roofW).y - .04f;
    Pen k(&o.body);
    k.in = true;
    Finish fd = S(f.col * .62f, M_PLAIN, .75f), top = S(f.col * .42f, M_PLAIN, .85f);
    vec3 h = o.helm;
    float xd = h.x + .17f;
    auto dash = [&](float z, float t) {
      static const vec2 pr[] = {{1, .0f}, {.62f, .02f}, {.12f, .028f}, {0, -.005f}, {.03f, -.10f}, {.10f, -.12f}, {.14f, -.26f}, {.34f, -.34f}, {.5f, -.42f}};
      float a = clampf(t, 0, 8);
      int i = std::min(7, (int)a);
      vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a - i);
      float cv = .05f * (z / zw) * (z / zw);
      return keepIn({lerp(xd, x1, p.x) + (p.x < .9f ? cv : 0), yd + p.y, z});
    };
    k.in = false;
    k.m.st = top;
    k.grid(lin(-zw, zw, 8), {0, 1, 2, 3}, dash);
    k.grid(lin(-1, 1, 10), {0, 1}, [&](float q_, float v) {
      return v == 0 ? dash(q_ * zw, 0) : sh.screen(false, q_ * .985f, .015f) - vec3{.014f, 0, 0};
    });  // shelf up to the foot of the windscreen
    k.m.st = fd;
    k.grid(lin(-zw, zw, 8), {3, 4, 5, 6, 7, 8}, dash);
    k.m.st = top;
    k.m.roundBox({h.x + .19f, yd + .005f, st.z}, {.10f, .055f, .20f}, .035f);
    flag(k.m, mTrans({h.x + .098f, yd + .002f, st.z}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.25f, 1, 0}))), .30f, .085f, CarSigns::dials, .05f);
    float zr = st.z < -.1f ? 0.f : -.2f;
    flag(k.m, mTrans(dash(zr, 3.6f) - vec3{.012f, .055f, 0}) * mQuat(qbasis({0, 0, 1}, norm(vec3{-.1f, 1, 0}))), .22f, .15f, CarSigns::radio, .04f);
    k.m.st = S(0x101112, M_PLAIN, .6f);
    for (float z : {-zw * .9f, zr - .19f, zr + .19f, zw * .9f}) k.m.box(dash(z, 3.4f) - vec3{.006f, 0, 0}, {.006f, .03f, .06f});
    k.m.st = S(f.col * .5f, M_PLAIN, .8f);
    k.m.cyl(h, h + norm(vec3{cosf(o.helmTilt), -sinf(o.helmTilt), 0}) * .30f, .035f, .045f, 10);
    for (float q_ : {-1.f, 1.f}) k.bar(h + vec3{.07f, -.02f, q_ * .03f}, h + vec3{.05f, .0f, q_ * .15f}, .007f, .007f);
    k.m.st = S(f.col * .35f, M_CLOTH, .95f);
    k.m.bbox({x0, yf - .02f, -zw}, {x1 - .1f, yf, zw});
    k.m.st = dark;
    k.m.bbox({x1 - .14f, yf, -zw}, {x1 - .1f, yd - .02f, zw});
    if (consoleOn) {
      k.m.st = fd;
      k.m.roundBox({h.x - .18f, yf + .10f, 0}, {.42f, .11f, .10f}, .03f);
      k.m.st = rubber;
      k.m.cyl({h.x - .02f, yf + .2f, 0}, {h.x - .05f, yf + .33f, 0}, .009f, .007f, 6);
      k.m.ball({h.x - .05f, yf + .345f, 0}, {.02f, .024f, .02f}, 8, 6);
    }
    k.m.st = rubber;
    for (float z : {st.z - .10f, st.z + .06f}) k.m.box({h.x + .26f, yf + .10f, z}, {.012f, .045f, .035f});
    k.m.st = S(0x8d8a80, M_CLOTH, .95f);
    k.grid(lin(.02f, .98f, 6), lin(-.94f, .94f, 6), [&](float s_, float b) {
      vec3 p = sh.roof(s_, b);
      p.y -= .028f;
      return p;
    });
    k.m.st = rubber;
    vec3 rv = sh.screen(false, 0, .88f);
    k.m.roundBox({rv.x - .07f, rv.y - .035f, 0}, {.012f, .032f, .11f}, .01f);
    k.m.st = S(0x9fb0bc, M_METAL, .03f, 0, 1);
    k.m.box({rv.x - .083f, rv.y - .035f, 0}, {.002f, .026f, .10f});
    k.m.st = S(0x7d7a72, M_PLAIN, .9f);
    for (float q_ : {-1.f, 1.f}) {
      vec3 v = sh.screen(false, q_ * .48f, .90f);
      k.m.box({v.x - .09f, v.y - .012f, v.z}, {.075f, .006f, .20f});
    }
  }
  void underside(float yp, float xh, float xt, float w) {  // pan, sills, axles, exhaust
    MB m(&o.body);
    m.st = pan;
    const CarDef &c = sh.d;
    float xa = c.axF - c.ra - .02f, xb = c.axR + c.ra + .02f, zi = s.track - s.wheelW * .5f - .13f;
    m.bbox({xb, yp, -w}, {xa, yp + .04f, w});
    m.bbox({xa, yp + .02f, -zi}, {xh, yp + .06f, zi});
    m.bbox({xt, yp + .06f, -zi}, {xb, yp + .10f, zi});
    m.box({(xt + c.axR - c.ra) * .5f, yp + .12f, 0}, {(c.axR - c.ra - xt) * .5f, .10f, w * .85f});
    if (!hi) return;
    m.st = S(0x2a2826, M_METAL, .6f, 0, .3f);
    m.cyl({c.axR, c.wy, -s.track + .1f}, {c.axR, c.wy, s.track - .1f}, .045f, .045f, 8);
    m.ball({c.axR, c.wy, 0}, {.13f, .12f, .15f}, 10, 6);
    m.cyl({c.axF, c.wy, -s.track + .1f}, {c.axF, c.wy, s.track - .1f}, .035f, .035f, 8);
    m.cyl({c.axR + .1f, c.wy + .02f, 0}, {c.axF - .3f, yp + .08f, 0}, .04f, .04f, 8);
    m.st = S(0x4a4238, M_METAL, .55f, 0, .35f);
    m.cyl({c.axF - .4f, yp - .01f, .22f}, {c.axR + .5f, yp - .01f, .22f}, .028f, .028f, 8);
    m.roundBox({c.axR + .75f, yp - .01f, .25f}, {.30f, .055f, .11f}, .04f);
  }
  void exhaust(float x, float y, float z, float r, float L = .22f, bool two = false) {
    if (!hi) return;
    for (float q_ : {1.f, -1.f}) {
      if (q_ < 0 && !two) break;
      Pen k(&o.part[VP_BUMP_R]);
      k.m.st = S(0x9a948a, M_METAL, .30f, 0, .8f);
      k.turn({x, y, z * q_}, {1, 0, 0}, {{r * .8f, L}, {r * .86f, .02f}, {r * .86f, 0}, {r, 0}, {r, L}}, 12);
      k.m.st = dark;
      k.m.cyl({x + .04f, y, z * q_}, {x + .05f, y, z * q_}, r * .85f, r * .85f, 10);
    }
  }
  void antenna(vec3 p, float L, vec3 lean) {
    if (!hi) return;
    MB m(&o.body);
    m.st = rubber;
    m.cyl(p, p + vec3{0, .02f, 0}, .012f, .008f, 8);
    m.st = chrome;
    m.cyl(p, p + norm(lean) * L, .0025f, .0015f, 5);
  }
  // What the hood hides: engine, battery, radiator, braces. Drawn only when the hood is up or gone.
  void engineBay(float x0, float x1, float w, float y0, float yt, int cyl, unsigned cover) {
    if (!hi) return;
    MB m(&o.guts);
    m.st = pan;
    m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
    m.bbox({x0 - .01f, y0, -w}, {x0 + .01f, yt, w});
    m.st = S(paint.col * .35f, M_PLAIN, .7f);
    for (float q_ : {-1.f, 1.f}) {
      m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
      m.cyl({(x0 + x1) * .5f, y0, q_ * (w - .08f)}, {(x0 + x1) * .5f - .03f, yt - .05f, q_ * (w - .11f)}, .09f, .07f, 12);
    }
    float xc = lerp(x0, x1, .45f), L = std::min(.62f, (x1 - x0) * .62f);
    m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
    m.roundBox({xc, y0 + .20f, 0}, {L * .5f, .18f, .26f}, .04f);
    m.st = S(cover, M_METAL, .35f, 0, .2f);
    for (float q_ : {-1.f, 1.f}) {
      m.roundBox({xc, y0 + .42f, q_ * .19f}, {L * .48f, .045f, .075f}, .02f);
      for (int i = 0; i < cyl / 2; i++) {
        float x = lerp(xc - L * .4f, xc + L * .4f, (i + .5f) / (cyl / 2));
        m.st = S(0x9a5a22, M_PLAIN, .6f);
        m.cyl({x, y0 + .44f, q_ * .27f}, {x + .02f, y0 + .52f, q_ * .10f}, .008f, .008f, 6);
        m.st = S(0x5a4a3c, M_METAL, .6f, 0, .4f);
        m.cyl({x, y0 + .30f, q_ * .27f}, {x, y0 + .20f, q_ * .36f}, .022f, .026f, 8);
      }
      m.st = S(cover, M_METAL, .35f, 0, .2f);
    }
    m.st = S(0x141516, M_PLAIN, .5f);
    m.cyl({xc, y0 + .47f, 0}, {xc, std::min(yt - .02f, y0 + .55f), 0}, .17f, .17f, 20);
    m.st = chrome;
    m.cyl({xc, std::min(yt - .02f, y0 + .55f), 0}, {xc, std::min(yt - .015f, y0 + .56f), 0}, .13f, .02f, 16);
    m.st = S(0x1a1a1c, M_PLAIN, .6f);
    m.roundBox({x0 + .28f, y0 + .40f, w - .2f}, {.12f, .10f, .09f}, .015f);
    m.st = S(0xb02018, M_PLAIN, .5f);
    m.box({x0 + .22f, y0 + .515f, w - .2f}, {.02f, .012f, .02f});
    m.st = S(0xd8dcd0, M_PLAIN, .4f);
    m.roundBox({x0 + .22f, y0 + .42f, -w + .18f}, {.10f, .09f, .08f}, .02f);
    m.st = S(0x1c1d1e, M_PLAIN, .7f);
    m.box({x1 - .10f, y0 + .24f, 0}, {.03f, .22f, w * .8f});
    m.st = S(0x0c0c0d, M_PLAIN, .7f);
    m.tube({{x1 - .12f, y0 + .42f, .2f}, {xc + L * .55f, y0 + .46f, .16f}, {xc + L * .4f, y0 + .44f, .08f}}, .025f, 8);
    m.tube({{x1 - .12f, y0 + .12f, -.22f}, {xc + L * .55f, y0 + .15f, -.18f}}, .025f, 8);
    m.cyl({xc + L * .5f + .06f, y0 + .25f, 0}, {xc + L * .5f + .07f, y0 + .25f, 0}, .17f, .17f, 16);
  }
  void boot(float x0, float x1, float w, float y0, float yt) {
    if (!hi) return;
    MB m(&o.guts);
    m.st = S(0x25272a, M_CLOTH, .95f);
    m.bbox({x0, y0, -w}, {x1, y0 + .02f, w});
    for (float q_ : {-1.f, 1.f}) m.bbox({x0, y0, q_ * w - .01f}, {x1, yt - .03f, q_ * w + .01f});
    m.bbox({x1 - .02f, y0, -w}, {x1, yt, w});
    m.bbox({x0, y0, -w}, {x0 + .02f, yt - .2f, w});
    m.st = rubber;
    m.cyl({lerp(x0, x1, .5f), y0 + .02f, .3f}, {lerp(x0, x1, .5f), y0 + .16f, .3f}, .30f, .30f, 20);
    m.st = S(0x8f959a, M_METAL, .3f, 0, .8f);
    m.cyl({lerp(x0, x1, .5f), y0 + .16f, .3f}, {lerp(x0, x1, .5f), y0 + .165f, .3f}, .19f, .19f, 16);
    m.st = S(0xa02018, M_PLAIN, .5f);
    m.roundBox({lerp(x0, x1, .4f), y0 + .1f, -.4f}, {.12f, .08f, .16f}, .02f);
  }

  // A few hundred vertices: the shape beyond 140 m and what collisions sample.
  void silhouette(Mesh &d) {
    const CarDef &c = sh.d;
    both(d, [&](Pen &k) {
      k.m.st = paint;
      k.grid(lin(0, sh.L, 16), {0, 1, 2},
             [&](float u, float v) { return sh.tub(u, v < 1 ? lerp(c.y0 + .06f, sh.sh(u) - c.rs, v) : lerp(sh.sh(u) - c.rs, sh.wTop(u), v - 1)); });
      k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
      k.grid({.03f, .5f, .97f}, {0, .9f}, [&](float a, float h) { return sh.G(a, h); });
      k.m.st = dark;
      for (float x : {c.axF, c.axR}) k.m.box({x, c.wy, s.track + .02f}, {s.wheelR * .82f, s.wheelR * .9f, s.wheelW * .5f}, 1 | 2 | 16);
    });
    Pen k(&d);
    k.hy = 0;
    k.m.st = paint;
    k.grid({0, .5f, 1}, {-1, 0, 1}, [&](float a, float b) { return sh.roof(a, b); });
    for (int r = 0; r < 2; r++) {
      k.m.st = S(0x12171a, M_METAL, .08f, 0, .5f);
      k.grid({-1, 0, 1}, {0, 1}, [&](float b, float h) { return sh.screen(r, b, h); });
      if (!hasLid[r]) continue;
      k.m.st = paint;
      auto f = lid(r, r ? -s.half.x + .3f : s.half.x - .34f, r ? c.C[0].x : c.A[0].x, r ? -c.bowR : c.bowF, 0);
      k.grid({0, 1}, {-1, 0, 1}, f);
    }
    extras(d);
  }

  // ---- the models ---------------------------------------------------------------
  // Part of CarBuild: each function dresses one shell. Dimensions in metres; axles, wheels and overall size come from VEH[].
  Finish inner = S(0x6a655c, M_CLOTH, .9f), seatF = S(0x3a3c40, M_CLOTH, .8f);
  bool hasLid[2] = {true, true};

  static CarDef defOf(int k) {
    CarDef d;
    const VehSpec &s = VEH[k];
    d.axF = s.axF;
    d.axR = s.axR;
    d.wy = s.wheelR;
    d.overF = .012f;
    d.overR = .03f;
    d.rs = .045f;
    d.flare = .012f;
    d.ra = s.wheelR + .055f;
    d.bowT = .06f;
    d.edge = .05f;
    d.bulge = .012f;
    auto shift = [](Tab &t, float mid_, float f, float r) {
      for (auto &p : t) p.x += p.x > mid_ ? f : r;
    };
    switch (k) {
      case VK_SEDAN:  // mid-nineties family four-door: soft corners, low nose, arched roof
        d.plan = {{2.64f, 0},    {2.62f, .28f},  {2.545f, .56f}, {2.39f, .76f},  {2.10f, .885f},  {1.56f, .94f},   {.6f, .965f},
                  {-.5f, .967f}, {-1.42f, .95f}, {-2.1f, .905f}, {-2.43f, .80f}, {-2.575f, .58f}, {-2.625f, .28f}, {-2.64f, 0}};
        d.sh = {{-2.64f, .925f}, {-2.45f, .965f}, {-1.7f, .975f}, {0, .945f}, {1.0f, .91f}, {1.7f, .835f}, {2.1f, .760f}, {2.35f, .728f}, {2.64f, .715f}};
        d.ctr = {{-2.64f, .94f}, {-2.5f, 1.0f}, {-1.8f, 1.045f}, {1.0f, .985f}, {1.6f, .935f}, {2.2f, .825f}, {2.5f, .745f}, {2.64f, .715f}};
        d.side = {{.16f, .12f}, {.22f, .075f}, {.30f, .032f}, {.42f, .006f}, {.55f, 0}, {.68f, .006f}, {.80f, .022f}, {.92f, .046f}, {1.0f, .06f}};
        d.nose = {{.16f, .15f}, {.24f, .045f}, {.32f, .006f}, {.42f, 0}, {.52f, .018f}, {.56f, .045f}, {.60f, .06f}, {.68f, .095f}, {.75f, .13f}};
        d.tail = {{.18f, .13f}, {.28f, .035f}, {.40f, 0}, {.54f, .012f}, {.60f, .045f}, {.65f, .055f}, {.78f, .07f}, {.93f, .11f}};
        d.over = {{-2.05f, .085f}, {-1.80f, .014f}, {1.08f, .014f}, {1.22f, .070f}};
        d.y0 = .19f;
        d.yb = .275f;
        d.yF = .545f;
        d.yR = .585f;
        d.rs = .055f;
        d.A[0] = {1.08f, .91f};
        d.A[1] = {.60f, 1.245f};
        d.A[2] = {.13f, 1.355f};
        d.C[0] = {-1.86f, .975f};
        d.C[1] = {-1.34f, 1.30f};
        d.C[2] = {-.82f, 1.372f};
        d.roofUp = .040f;
        d.crown = .055f;
        d.roofW = .600f;
        d.bulge = .018f;
        d.bowF = .18f;
        d.bowR = .13f;
        d.edge = .06f;
        break;
      case VK_COMPACT:  // three-door hatchback
        d.plan = {{1.95f, 0},   {1.935f, .25f},  {1.87f, .50f},   {1.73f, .675f}, {1.48f, .775f},  {1.1f, .818f}, {.3f, .838f},
                  {-.7f, .84f}, {-1.25f, .828f}, {-1.62f, .775f}, {-1.83f, .66f}, {-1.925f, .42f}, {-1.95f, 0}};
        d.sh = {{-1.95f, .935f}, {-1.6f, .955f}, {0, .93f}, {.85f, .90f}, {1.3f, .825f}, {1.55f, .772f}, {1.75f, .748f}, {1.95f, .740f}};
        d.ctr = {{-1.95f, .945f}, {-1.6f, .97f}, {.85f, .975f}, {1.3f, .905f}, {1.7f, .795f}, {1.95f, .740f}};
        d.side = {{.14f, .10f}, {.20f, .06f}, {.30f, .022f}, {.45f, .003f}, {.56f, 0}, {.70f, .008f}, {.82f, .022f}, {.95f, .045f}};
        d.nose = {{.14f, .13f}, {.22f, .035f}, {.32f, 0}, {.44f, .004f}, {.52f, .03f}, {.56f, .05f}, {.62f, .065f}, {.72f, .10f}};
        d.tail = {{.16f, .11f}, {.26f, .025f}, {.38f, 0}, {.52f, .008f}, {.57f, .04f}, {.7f, .048f}, {.93f, .075f}};
        d.over = {{-2, .016f}, {.90f, .014f}, {1.04f, .060f}};
        d.overR = .016f;
        d.y0 = .17f;
        d.yb = .25f;
        d.yF = .52f;
        d.yR = .555f;
        d.A[0] = {.90f, .90f};
        d.A[1] = {.47f, 1.24f};
        d.A[2] = {.06f, 1.375f};
        d.C[0] = {-1.82f, .945f};
        d.C[1] = {-1.68f, 1.25f};
        d.C[2] = {-1.42f, 1.385f};
        d.roofUp = .022f;
        d.crown = .05f;
        d.roofW = .555f;
        d.bowF = .15f;
        d.bowR = .075f;
        d.bowT = .045f;
        break;
      case VK_SPORT:  // mid-engined wedge
        d.plan = {{2.22f, 0},    {2.195f, .32f}, {2.10f, .59f},  {1.91f, .785f},  {1.66f, .890f}, {1.36f, .938f}, {.6f, .925f},
                  {-.2f, .928f}, {-1.0f, .950f}, {-1.5f, .950f}, {-1.92f, .905f}, {-2.12f, .80f}, {-2.19f, .52f}, {-2.21f, 0}};
        d.sh = {{-2.22f, .80f}, {-1.9f, .835f}, {-1.24f, .845f}, {-.4f, .775f},  {.4f, .735f},
                {1.0f, .738f},  {1.38f, .752f}, {1.72f, .672f},  {2.05f, .535f}, {2.22f, .475f}};
        d.ctr = {{-2.22f, .82f}, {-2.0f, .855f}, {-1.4f, .905f}, {1.1f, .745f}, {1.5f, .668f}, {1.9f, .565f}, {2.12f, .505f}, {2.22f, .475f}};
        d.side = {{.10f, .12f}, {.16f, .07f}, {.24f, .02f}, {.34f, .002f}, {.42f, 0}, {.55f, .012f}, {.68f, .040f}, {.82f, .075f}};
        d.nose = {{.10f, .15f}, {.16f, .04f}, {.22f, 0}, {.32f, .006f}, {.40f, .040f}, {.46f, .085f}};
        d.tail = {{.18f, .14f}, {.28f, .03f}, {.40f, 0}, {.52f, .02f}, {.58f, .04f}, {.80f, .07f}};
        d.over = {{-1.52f, .085f}, {-1.32f, .014f}, {1.06f, .014f}, {1.16f, .125f}, {1.6f, .15f}};
        d.overF = .010f;
        d.y0 = .13f;
        d.yb = .225f;
        d.yF = .355f;
        d.yR = .515f;
        d.rs = .05f;
        d.flare = .014f;
        d.A[0] = {1.06f, .738f};
        d.A[1] = {.44f, .985f};
        d.A[2] = {-.04f, 1.052f};
        d.C[0] = {-1.42f, .85f};
        d.C[1] = {-.86f, 1.03f};
        d.C[2] = {-.46f, 1.062f};
        d.roofUp = .012f;
        d.crown = .045f;
        d.roofW = .50f;
        d.bulge = .010f;
        d.bowF = .20f;
        d.bowR = .06f;
        d.bowT = .06f;
        d.edge = .045f;
        break;
      case VK_MUSCLE:  // long hood, hips, fastback
        d.plan = {{2.46f, 0},    {2.455f, .40f}, {2.43f, .70f},   {2.36f, .85f},   {2.15f, .925f}, {1.5f, .95f},   {.7f, .935f},
                  {-.2f, .940f}, {-1.2f, .970f}, {-1.85f, .950f}, {-2.25f, .895f}, {-2.40f, .78f}, {-2.445f, .5f}, {-2.455f, 0}};
        d.sh = {{-2.46f, .865f}, {-2.2f, .900f}, {-1.35f, .915f}, {-.55f, .872f}, {.3f, .855f}, {1.0f, .855f}, {1.8f, .828f}, {2.3f, .790f}, {2.46f, .765f}};
        d.ctr = {{-2.46f, .875f}, {-2.25f, .93f}, {-1.9f, .945f}, {.5f, .945f}, {1.2f, .920f}, {1.9f, .878f}, {2.35f, .812f}, {2.46f, .765f}};
        d.side = {{.16f, .14f}, {.24f, .08f}, {.34f, .035f}, {.48f, .008f}, {.60f, 0}, {.67f, .001f}, {.72f, .010f}, {.80f, .020f}, {.92f, .038f}};
        d.nose = {{.16f, .20f}, {.26f, .10f}, {.36f, .035f}, {.40f, .01f}, {.52f, .01f}, {.555f, .045f}, {.62f, .050f}, {.74f, .025f}, {.80f, .02f}};
        d.tail = {{.18f, .16f}, {.28f, .06f}, {.38f, .02f}, {.52f, .015f}, {.56f, .05f}, {.70f, .055f}, {.86f, .03f}};
        d.over = {{-2.22f, .11f}, {-2.02f, .014f}, {.60f, .014f}, {.74f, .10f}};
        d.y0 = .19f;
        d.yb = .28f;
        d.yF = .545f;
        d.yR = .555f;
        d.rs = .035f;
        d.flare = .010f;
        d.ra = .40f;
        d.A[0] = {.58f, .857f};
        d.A[1] = {.22f, 1.120f};
        d.A[2] = {-.08f, 1.205f};
        d.C[0] = {-2.06f, .905f};
        d.C[1] = {-1.22f, 1.200f};
        d.C[2] = {-.76f, 1.225f};
        d.roofUp = .012f;
        d.crown = .055f;
        d.roofW = .575f;
        d.bulge = .012f;
        d.bowF = .17f;
        d.bowR = .07f;
        break;
      case VK_SUV:  // truck-based wagon
        d.plan = {{2.52f, 0},     {2.51f, .38f}, {2.47f, .70f},   {2.36f, .875f}, {2.12f, .955f}, {1.5f, .995f},  {.5f, 1.01f},
                  {-1.0f, 1.01f}, {-1.8f, 1.0f}, {-2.22f, .965f}, {-2.43f, .87f}, {-2.50f, .68f}, {-2.52f, .35f}, {-2.52f, 0}};
        d.sh = {{-2.52f, 1.13f}, {-1.5f, 1.145f}, {0, 1.135f}, {.9f, 1.12f}, {1.6f, 1.075f}, {2.2f, 1.02f}, {2.52f, .995f}};
        d.ctr = {{-2.52f, 1.14f}, {.9f, 1.205f}, {1.6f, 1.160f}, {2.2f, 1.085f}, {2.42f, 1.03f}, {2.52f, .995f}};
        d.side = {{.28f, .12f}, {.36f, .06f}, {.46f, .018f}, {.60f, 0}, {.85f, 0}, {.98f, .010f}, {1.12f, .035f}};
        d.nose = {{.30f, .12f}, {.40f, .03f}, {.47f, 0}, {.62f, 0}, {.68f, .02f}, {.72f, .06f}, {.85f, .075f}, {.98f, .10f}};
        d.tail = {{.32f, .12f}, {.42f, .03f}, {.50f, 0}, {.64f, 0}, {.69f, .02f}, {.73f, .06f}, {.9f, .065f}, {1.13f, .085f}};
        d.over = {{-3, .016f}, {1.02f, .014f}, {1.18f, .080f}};
        d.overR = .016f;
        d.y0 = .36f;
        d.yb = .46f;
        d.yF = .705f;
        d.yR = .705f;
        d.ra = .475f;
        d.flare = .022f;
        d.A[0] = {1.02f, 1.117f};
        d.A[1] = {.68f, 1.52f};
        d.A[2] = {.36f, 1.745f};
        d.C[0] = {-2.38f, 1.132f};
        d.C[1] = {-2.31f, 1.55f};
        d.C[2] = {-2.17f, 1.765f};
        d.roofUp = .015f;
        d.crown = .065f;
        d.roofW = .72f;
        d.bulge = .015f;
        d.bowF = .17f;
        d.bowR = .07f;
        d.bowT = .05f;
        d.edge = .06f;
        break;
      case VK_VAN:  // full-size panel van
        d.plan = {{2.72f, 0},     {2.70f, .36f},  {2.63f, .66f},  {2.47f, .84f},  {2.18f, .93f},  {1.74f, .965f}, {.8f, .985f},
                  {-1.5f, .985f}, {-2.3f, .980f}, {-2.6f, .955f}, {-2.69f, .87f}, {-2.715f, .5f}, {-2.72f, 0}};
        d.sh = {{-2.72f, 1.18f}, {1.5f, 1.18f}, {1.95f, 1.145f}, {2.2f, 1.045f}, {2.42f, .965f}, {2.72f, .935f}};
        d.ctr = {{-2.72f, 1.18f}, {1.8f, 1.245f}, {2.2f, 1.140f}, {2.52f, 1.005f}, {2.72f, .935f}};
        d.side = {{.24f, .10f}, {.32f, .045f}, {.44f, .010f}, {.60f, 0}, {.9f, 0}, {1.05f, .008f}, {1.18f, .022f}};
        d.nose = {{.24f, .12f}, {.34f, .02f}, {.42f, 0}, {.56f, 0}, {.61f, .02f}, {.65f, .06f}, {.80f, .08f}, {.92f, .12f}};
        d.tail = {{.28f, .10f}, {.36f, .01f}, {.42f, 0}, {.54f, 0}, {.58f, .02f}, {.62f, .04f}, {1.18f, .045f}};
        d.over = {{-3, .010f}, {1.98f, .014f}, {2.12f, .070f}};
        d.overR = .010f;
        d.y0 = .30f;
        d.yb = .40f;
        d.yF = .625f;
        d.yR = .60f;
        d.ra = .43f;
        d.A[0] = {1.98f, 1.140f};
        d.A[1] = {1.66f, 1.62f};
        d.A[2] = {1.34f, 1.955f};
        d.C[0] = {-2.64f, 1.18f};
        d.C[1] = {-2.62f, 1.6f};
        d.C[2] = {-2.54f, 1.985f};
        d.roofUp = .012f;
        d.crown = .085f;
        d.roofW = .845f;
        d.bulge = .020f;
        d.bowF = .19f;
        d.bowR = .02f;
        d.bowT = .07f;
        d.edge = .09f;
        break;
      case VK_TRUCK:  // the cab only; the box is a separate thing
        d.plan = {{3.72f, 0},    {3.70f, .5f},   {3.62f, .84f}, {3.42f, 1.0f}, {3.0f, 1.045f}, {2.3f, 1.06f},
                  {1.6f, 1.06f}, {1.40f, 1.02f}, {1.33f, .85f}, {1.31f, .5f},  {1.31f, 0}};
        d.sh = {{1.31f, 1.50f}, {3.0f, 1.49f}, {3.45f, 1.44f}, {3.72f, 1.37f}};
        d.ctr = {{1.31f, 1.50f}, {3.0f, 1.56f}, {3.45f, 1.505f}, {3.72f, 1.37f}};
        d.side = {{.5f, .09f}, {.62f, .04f}, {.75f, .008f}, {.95f, 0}, {1.25f, 0}, {1.5f, .02f}};
        d.nose = {{.46f, .10f}, {.52f, .02f}, {.56f, 0}, {.74f, 0}, {.79f, .02f}, {.83f, .05f}, {1.1f, .065f}, {1.4f, .11f}};
        d.tail = {{.5f, .02f}, {1.5f, .02f}};
        d.over = {{0, .012f}, {3.36f, .014f}, {3.5f, .04f}};
        d.y0 = .62f;
        d.yb = .80f;
        d.yF = .80f;
        d.yR = .80f;
        d.ra = .53f;
        d.flare = .014f;
        d.axR = -9;
        d.A[0] = {3.40f, 1.446f};
        d.A[1] = {3.26f, 1.98f};
        d.A[2] = {3.02f, 2.36f};
        d.C[0] = {1.40f, 1.50f};
        d.C[1] = {1.40f, 2.0f};
        d.C[2] = {1.42f, 2.38f};
        d.roofUp = .015f;
        d.crown = .075f;
        d.roofW = .90f;
        d.bulge = .015f;
        d.bowF = .20f;
        d.bowR = .02f;
        d.bowT = .07f;
        d.edge = .08f;
        break;
      case VK_BUS:
        d.plan = {{5.65f, 0},     {5.64f, .6f},    {5.58f, .98f},   {5.42f, 1.17f}, {5.15f, 1.25f}, {4.15f, 1.268f}, {0, 1.27f},
                  {-4.6f, 1.27f}, {-5.35f, 1.25f}, {-5.55f, 1.16f}, {-5.63f, .95f}, {-5.65f, .6f},  {-5.65f, 0}};
        d.sh = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
        d.ctr = {{-5.65f, 1.30f}, {5.0f, 1.30f}, {5.4f, 1.22f}, {5.65f, 1.14f}};
        d.side = {{.28f, .05f}, {.36f, .012f}, {.5f, 0}, {1.0f, 0}, {1.3f, .004f}};
        d.nose = {{.30f, .06f}, {.40f, .01f}, {.46f, 0}, {.72f, 0}, {.77f, .02f}, {1.14f, .035f}};
        d.tail = {{.30f, .04f}, {.42f, 0}, {.70f, 0}, {.74f, .02f}, {1.3f, .02f}};
        d.over = {{-6, .006f}, {6, .006f}};
        d.overF = .006f;
        d.overR = .006f;
        d.rs = .02f;
        d.y0 = .30f;
        d.yb = .40f;
        d.yF = .76f;
        d.yR = .76f;
        d.ra = .60f;
        d.flare = .006f;
        d.A[0] = {5.50f, 1.19f};
        d.A[1] = {5.46f, 2.1f};
        d.A[2] = {5.26f, 2.90f};
        d.C[0] = {-5.56f, 1.30f};
        d.C[1] = {-5.56f, 2.1f};
        d.C[2] = {-5.50f, 2.92f};
        d.roofUp = .005f;
        d.crown = .13f;
        d.roofW = 1.06f;
        d.bulge = .055f;
        d.bowF = .10f;
        d.bowR = .04f;
        d.bowT = .10f;
        d.edge = .22f;
        break;
      default:  // body-on-frame four-door, long, wide and upright: taxi, police car and, stretched, the limousine
        d.plan = {{2.64f, 0},    {2.63f, .30f},  {2.585f, .60f},  {2.47f, .79f},  {2.22f, .895f},  {1.56f, .945f}, {.6f, .965f},
                  {-.5f, .967f}, {-1.42f, .95f}, {-2.10f, .915f}, {-2.45f, .82f}, {-2.585f, .62f}, {-2.63f, .30f}, {-2.64f, 0}};
        d.sh = {{-2.64f, .90f}, {-2.45f, .935f}, {-1.7f, .955f}, {-.3f, .947f}, {1.0f, .925f}, {1.7f, .872f}, {2.15f, .800f}, {2.4f, .772f}, {2.64f, .762f}};
        d.ctr = {{-2.64f, .915f}, {-2.5f, .97f}, {-1.75f, 1.02f}, {1.0f, 1.0f}, {1.6f, .960f}, {2.2f, .870f}, {2.5f, .795f}, {2.64f, .762f}};
        d.side = {{.16f, .115f}, {.22f, .075f}, {.30f, .035f}, {.45f, .010f}, {.60f, 0}, {.70f, .002f}, {.80f, .012f}, {.92f, .036f}, {1.0f, .05f}};
        d.nose = {{.18f, .13f},   {.25f, .05f},  {.31f, .018f}, {.36f, .004f}, {.50f, 0},
                  {.535f, .010f}, {.56f, .040f}, {.60f, .055f}, {.70f, .078f}, {.78f, .110f}};
        d.tail = {{.20f, .14f},   {.27f, .055f},  {.33f, .018f}, {.38f, .004f}, {.51f, 0},
                  {.545f, .010f}, {.572f, .040f}, {.62f, .052f}, {.75f, .068f}, {.90f, .10f}};
        d.over = {{-1.95f, .085f}, {-1.70f, .014f}, {.98f, .014f}, {1.12f, .075f}};
        d.y0 = .19f;
        d.yb = .275f;
        d.yF = .555f;
        d.yR = .565f;
        d.A[0] = {.98f, .925f};
        d.A[1] = {.56f, 1.235f};
        d.A[2] = {.20f, 1.355f};
        d.C[0] = {-1.76f, .955f};
        d.C[1] = {-1.34f, 1.25f};
        d.C[2] = {-1.00f, 1.365f};
        d.roofUp = .030f;
        d.crown = .055f;
        d.roofW = .615f;
        d.bowF = .16f;
        d.bowR = .10f;
        if (k == VK_LIMO) {
          shift(d.plan, 0, 1.41f, -1.41f);
          shift(d.sh, 0, 1.41f, -1.41f);
          shift(d.ctr, 0, 1.41f, -1.41f);
          shift(d.over, 0, 1.52f, -1.36f);
          for (auto &a : d.A) a.x += 1.52f;
          for (auto &a : d.C) a.x -= 1.36f;
          d.roofUp = .012f;
        }
        break;
    }
    return d;
  }

  // ---- shared assemblies ----
  void side4(const Edge &a, const Edge &b, const Edge &c, const Edge &d_, float xNose, float xTail, Finish rockerF) {  // wings, four doors, arches and sills
    wing(o.body, a(.9f), xNose, a, false);
    wing(o.body, xTail, d_(.9f), d_, true);
    arches(rockerF);
    door(0, b, a, inner, b(.8f) + .16f, sh.sh(sh.uOf(b(.8f))) - .155f);
    if (d_ != nullptr && c != nullptr) door(1, d_, c, inner, d_(.8f) + .15f, sh.sh(sh.uOf(d_(.8f))) - .150f);
    o.pivot[VP_DOOR_FL] = {a(.6f), .6f, -sh.side(a(.6f), .6f).z + .03f};
    o.pivot[VP_DOOR_FR] = o.pivot[VP_DOOR_FL] * vec3{1, 1, -1};
    o.pivot[VP_DOOR_RL] = {c ? c(.6f) : 0, .6f, -sh.side(c ? c(.6f) : 0, .6f).z + .03f};
    o.pivot[VP_DOOR_RR] = o.pivot[VP_DOOR_RL] * vec3{1, 1, -1};
  }
  void arches(Finish rockerF) {
    lipAndWell(o.body, false);
    if (sh.d.axR > -8) lipAndWell(o.body, true);
    rocker(o.body, rockerF);
  }
  void hood(float xCorner, float xBase, float bow) {  // front lid and the cowl behind it
    Pen k(&o.part[VP_HOOD]);
    k.m.st = paint;
    k.hy = 0;
    auto f = lid(false, xCorner, xBase, bow, .004f);
    k.grid(lin(0, 1, std::max(n(8), (int)((xCorner - xBase) / step))), lin(-1, 1, n(14)), f, hi ? 15 : 0);
    if (hi) {
      k.in = true;
      k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
      k.grid(lin(.05f, .95f, 8), lin(-.80f, .80f, 12), [&](float a, float b) {
        vec3 p = f(a, b);
        p.y -= .034f;
        return p;
      });
    }
    o.pivot[VP_HOOD] = {xBase, sh.topY(xBase, 0) - .02f, 0};
    Pen c(&o.body);
    c.hy = 0;
    c.m.st = S(0x101112, M_PLAIN, .8f);
    float zc = lidZ(xBase);
    c.grid({0, .5f, 1}, lin(-1, 1, n(10)), [&](float a, float b) {
      float q_ = 1 - powf(fabsf(b), 2.4f), x0 = xBase + bow * q_, x1 = sh.screen(false, b, 0).x + .012f;
      vec3 p = sh.top(lerp(x0, x1, a), b * zc);
      p.y -= .012f * sinf(a * PI);
      return p;
    });
    wipers(sh.d.A[0].x + sh.d.bowF, .52f, sh.topY(xBase - .03f, 0) + .012f);
  }
  void trunk(float xCorner, float xBase, float bow, float faceT, float faceY) {  // boot lid with its rear face
    const CarDef &c = sh.d;
    Pen k(&o.part[VP_TRUNK]);
    k.m.st = paint;
    k.hy = 0;
    auto f = lid(true, xCorner, xBase, -bow, .004f);
    k.grid(lin(0, 1, n(8)), lin(-1, 1, n(12)), f, hi ? 14 : 0);
    if (hi) {
      k.in = true;
      k.m.st = S(paint.col * .3f, M_PLAIN, .8f);
      k.grid(lin(.05f, .97f, 6), lin(-.92f, .92f, 10), [&](float a, float b) {
        vec3 p = f(a, b);
        p.y -= .024f;
        return p;
      });
    }
    o.pivot[VP_TRUNK] = {xBase, sh.topY(xBase, 0) - .02f, 0};
    if (faceT > 0)
      both(o.part[VP_TRUNK], [&](Pen &h) {
        h.m.st = paint;
        h.grid(
            cuts(0, faceT, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
            [&](float t, float v) {
              float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
              float w = v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f);
              return sh.tub(u, w);
            },
            2 | 4);
      });
    Pen b(&o.body);
    b.hy = 0;
    b.m.st = paint;
    float zd = lidZ(xBase);
    b.grid({0, 1}, lin(-1, 1, n(10)), [&](float a, float t) {
      float q_ = 1 - powf(fabsf(t), 2.4f), x0 = xBase - bow * q_, x1 = sh.screen(true, t, 0).x;
      return sh.top(lerp(x0, x1, a), t * lerp(zd, sh.G(1, 0).z, a));
    });
  }
  // Tailgate: the rear screen with its frame, the panel under it, hinged at the roof.
  void tailgate(float faceT, float faceY, float my0 = .06f) {
    const CarDef &c = sh.d;
    screen(true, o.part[VP_TRUNK], o.pane[VP_GLASS_R], 0, .05f, my0, .06f);
    both(o.part[VP_TRUNK], [&](Pen &h) {
      h.m.st = paint;
      h.grid(
          cuts(0, faceT, step), hi ? Cuts{0, .2f, .4f, .6f, .85f, .95f, 1.1f, 1.25f} : Cuts{0, .9f, 1.1f, 1.25f},
          [&](float t, float v) {
            float u = sh.L - t, y1 = sh.sh(u) - c.rs, a = PI / 2 * c.rs;
            if (v <= 1.1f) return sh.tub(u, v < .85f ? lerp(faceY, y1, v / .85f) : y1 + (v - .85f) / .25f * (a + sh.over(u) - .002f));
            vec3 p = sh.tub(u, y1 + a + sh.over(u) - .002f), q_ = sh.screen(true, clampf(p.z / sh.G(1, 0).z, -1, 1), 0);
            return lerp(p, q_, (v - 1.1f) / .15f);
          },
          2 | 4);
    });
    if (hi) {
      Pen k(&o.part[VP_TRUNK]);
      k.in = true;
      k.m.st = S(0x3a3a3c, M_PLAIN, .9f);
      k.grid(lin(-faceT * .95f, faceT * .95f, 5), {0, 1},
             [&](float t, float v) { return sh.skin(sh.L - t, lerp(faceY + .02f, sh.sh(sh.L) - .06f, v), -.05f); });
    }
    vec3 r = sh.roof(1, 0);
    o.pivot[VP_TRUNK] = {r.x, r.y - .02f, 0};
  }
  void seats(std::initializer_list<vec3> rows, float w) {
    if (hi)
      for (auto &r : rows) {
        if (r.x == s.seat.x)
          for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {r.x, r.y, z}, .235f, seatF);
        else
          bench(o.body, {r.x, r.y, 0}, w, seatF);
      }
  }
  void shelf(float x0, float y, float w) {
    if (!hi) return;
    Pen k(&o.body);
    k.m.st = S(seatF.col * .6f, M_CLOTH, .95f);
    k.grid({0, 1}, lin(-1, 1, 4), [&](float a, float b) {
      vec3 r = sh.screen(true, b * .95f, .02f);
      return vec3{lerp(x0, r.x + .02f, a), y, b * w};
    });
    k.m.bbox({x0 - .04f, .27f, -w}, {x0, y, w});
  }
  void setHelm(float fwd = .46f, float up = .30f) { o.helm = {s.seat.x + fwd, s.seat.y + up, s.seat.z}; }
  void plates(float yF, float yR, int partR, float offF = .018f, float offR = .012f) {
    o.plate[0] = on(0, yF, offF);
    o.plate[1] = on(sh.L, yR, offR);
    o.plateOn[1] = partR;
  }
  void badge(Mesh &d, float u, float w, float W, int i) {
    if (hi) {
      decal(d, u, w, W, W * .21f, CarSigns::badge[i]);
    }
  }

  // ---- one after the other ----
  void bigSedan(Finish bump, Finish frame, bool cage) {
    const CarDef &c = sh.d;
    bool lm = kind == VK_LIMO;
    float f = lm ? 1.41f : 0, r = lm ? -1.41f : 0;
    setHelm();
    hood(2.44f + f, 1.13f + (lm ? 1.50f : 0), c.bowF * .8f);
    trunk(-2.42f + r, -1.90f + (lm ? -1.37f : 0), c.bowR * .9f, .44f, c.yR + .012f);
    float yt = c.sh.back().y - .035f, w0 = .585f, w1 = yt, g1 = .40f, l0 = .425f, l1 = sh.uOf(2.30f + f), tE = sh.uOf(2.24f + f);
    fascia(o.body, false, 0, tE, c.yF + .006f, {{0, g1, w0, w1}, {l0, l1, w0, w1}}, paint);
    grille(0, g1, w0, w1, lm ? 0 : 2, lm ? 7 : 11, chrome);
    surround(o.body, false, 0, g1, w0, w1, lm ? .022f : .014f, chrome, lm ? .012f : .006f);
    headlamp(l0, l1, w0, w1, .085f, {{.50f, .655f, .060f}, {.64f, .655f, .060f}}, sh.uOf(2.47f + f), l1);
    float r0 = .46f, r1 = sh.L - sh.uOf(-2.40f + r), v0 = .62f, v1 = sh.sh(sh.L) - .065f, a = lerp(r0, r1, .34f), b = lerp(r0, r1, .62f);
    fascia(o.body, true, .445f, sh.L - sh.uOf(-2.30f + r), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, a, v0, v1, 2, 50);
    float va = lerp(v0, v1, .30f);
    taillamp(a, r1, va, v1, 0, 60);
    taillamp(a, b, v0, va, 0, 60);
    taillamp(b, r1, v0, va, 1, 60);
    bumper(false, .262f, c.yF, .40f, .285f, .355f, bump);
    bumper(true, .275f, c.yR, 0, 0, 0, bump);
    chin(false, .19f, .266f, trim);
    chin(true, .21f, .279f, trim);
    bumperStrip(false, .468f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
    bumperStrip(true, .478f, lm ? .030f : .045f, .010f, lm ? chrome : trim);
    if (lm) return;
    side4(line(.955f, .965f), line(-.17f, -.19f), line(-.18f, -.20f), line(-.985f, -1.17f, .3f, .95f, .02f), 2.24f, -2.30f, paint);
    glasshouse({{{0, .055f, 0}, {2, -.145f, -.215f}, 0}, {{2, -.235f, -.285f}, {1, .30f, 0}, 1}}, .865f, .925f, frame, trim);
    seats({s.seat, {-.82f, .60f, 0}}, .62f);
    shelf(-1.12f, .925f, .80f);
    cockpit(1.02f, -1.14f, .985f, .84f, inner);
    underside(.20f, 2.4f, -2.45f, .80f);
    exhaust(-2.60f, .23f, .42f, .032f);
    engineBay(1.05f, 2.36f, .72f, .34f, .86f, 8, 0x1c4a86);
    boot(-2.40f, -1.70f, .70f, .42f, .93f);
    plates(.425f, .735f, VP_TRUNK, .026f);
    if (cage && hi) {
      MB m(&o.body);
      m.st = S(0x3a3c3e, M_METAL, .5f, 0, .4f);
      for (float z : {-.66f, 0.f, .66f}) m.cyl({-.36f, .5f, z}, {-.38f, 1.34f, z * .9f}, .012f, .012f, 6);
      m.cyl({-.36f, .96f, -.72f}, {-.36f, .96f, .72f}, .012f, .012f, 6);
      MB g(&o.pane[VP_GLASS_L]);
      g.st = pane;
      g.quad({-.37f, .98f, -.68f}, {-.37f, .98f, .68f}, {-.385f, 1.34f, .58f}, {-.385f, 1.34f, -.58f});
    }
  }
  void doorStrips(float y, float h, float x0, float x1, float x2, float x3, Finish f) {
    pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { strip(k, x1 + .03f, x0 - .03f, y, h, .014f, f); });
    pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) {
      if (x3 < x2) strip(k, x3 + .03f, x2 - .03f, y, h, .014f, f);
    });
  }
  void cab() {
    seatF = S(0x1e2226, M_PLAIN, .45f);
    bigSedan(paint, trim, true);
    moulding(o.body, .99f, 1.15f, .50f, .045f, .014f, trim);
    doorStrips(.50f, .045f, .955f, -.17f, -.18f, -.985f, trim);
    mirrors(.80f, 1.02f, trim);
    antenna({1.35f, .945f, .78f}, .75f, {-.25f, 1, .05f});
    for (int q_ : {1, -1}) {
      decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.42f), .665f, .56f, .235f, CarSigns::cabDoor, q_);
      if (hi) decal(o.part[q_ > 0 ? VP_DOOR_RR : VP_DOOR_RL], sh.uOf(-.55f), .69f, .26f, .12f, CarSigns::cabMedal, q_);
    }
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L, .845f, .004f), .20f, .042f, CarSigns::badge[0]);
    }
    roofLamp(sh.roof(.16f, 0));
  }
  void roofLamp(vec3 p) {
    MB m(&o.body);
    m.st = trim;
    m.box(p + vec3{0, .008f, 0}, {.07f, .016f, .22f});
    m.st = S(0xf4f0e0, M_PLAIN, .4f);
    m.roundBox(p + vec3{0, .085f, 0}, {.055f, .068f, .19f}, .02f);
    for (int q_ : {1, -1})
      for (int e = 0; e < 2; e++) {
        mat4 X = mTrans(p + vec3{q_ * (e ? .0585f : .0565f), .085f, 0}) * mQuat(qbasis({0, 0, (float)-q_}, {0, 1, 0}));
        if (e) {
          MB l(&o.lit[LT_ROOF]);
          flag(l, X, .36f, .115f, CarSigns::cabRoof[0], .32f);
        } else
          flag(m, X, .36f, .115f, CarSigns::cabRoof[0], .02f);
      }
  }
  void police() {
    seatF = S(0x22262e, M_CLOTH, .7f);
    bigSedan(paint, trim, true);
    mirrors(.80f, 1.02f, trim);
    antenna({-1.98f, 1.01f, .30f}, .55f, {-.1f, 1, 0});
    antenna({-1.98f, 1.01f, -.35f}, .30f, {0, 1, 0});
    Finish blue = S(0x173a8a, M_METAL, .28f, 0, .0f);
    const float y = .535f;
    auto band = [&](Pen &k, float a, float b, float yy, float h) {
      k.m.st = blue;
      k.grid(cuts(a, b, .2f), {yy - h, yy + h}, [&](float x, float w) { return sh.side(x, w, .003f); });
    };
    for (float e : {0.f, 1.f}) {
      float yy = y - .055f * e, h = e > 0 ? .012f : .032f;
      pair(o.part[VP_DOOR_FL], o.part[VP_DOOR_FR], [&](Pen &k) { band(k, -.16f, .945f, yy, h); });
      pair(o.part[VP_DOOR_RL], o.part[VP_DOOR_RR], [&](Pen &k) { band(k, -1.0f, -.185f, yy, h); });
    }
    for (int q_ : {1, -1}) {
      decal(o.part[q_ > 0 ? VP_DOOR_FR : VP_DOOR_FL], sh.uOf(.40f), .725f, .84f, .30f, CarSigns::copDoor, q_);
      if (hi) decal(o.body, sh.L - (sh.L - sh.uOf(-1.95f)), .74f, .30f, .055f, CarSigns::copRear, q_);
    }
    {
      MB m(&o.part[VP_TRUNK]);
      flag(m, on(sh.L, .855f, .005f), .42f, .075f, CarSigns::copRear);
      MB h(&o.body);
      vec3 p = sh.roof(.82f, 0);
      if (hi) {
        mat4 X = mTrans(p + vec3{0, .005f, 0}) * mQuat(qmul(qbasis({0, 0, 1}, {1, .02f, 0}), qaxis({1, 0, 0}, 0)));
        flag(h, X, .52f, .22f, CarSigns::copRoof);
      }
    }
    {
      MB m(&o.body);
      vec3 p = sh.roof(.34f, 0) + vec3{0, .055f, 0};
      m.st = trim;
      for (float z : {-.42f, .42f}) m.box(p + vec3{0, -.045f, z}, {.05f, .035f, .03f});
      m.st = S(0x1c1e22, M_PLAIN, .4f);
      m.roundBox(p + vec3{0, .0f, 0}, {.115f, .022f, .56f}, .015f);
      for (float q_ : {-1.f, 1.f}) {
        m.st = S(q_ < 0 ? 0xb0141c : 0x1838b0, M_PLAIN, .08f);
        m.roundBox(p + vec3{0, .062f, q_ * .335f}, {.105f, .045f, .225f}, .02f);
        MB l(&o.lit[q_ < 0 ? LT_RED : LT_BLUE]);
        l.st = S(q_ < 0 ? 0xff1c14 : 0x2850ff, M_GLOW, .4f, .55f);
        l.roundBox(p + vec3{0, .062f, q_ * .335f}, {.108f, .048f, .228f}, .02f);
      }
      m.st = S(0xd8dce0, M_PLAIN, .1f);
      m.roundBox(p + vec3{0, .058f, 0}, {.10f, .038f, .10f}, .015f);
    }
    if (!hi) {
      MB m(&o.part[VP_BUMP_F]);
      m.st = S(0x101113, M_PLAIN, .5f);
      for (float z : {-.30f, .30f}) m.box({2.70f, .50f, z}, {.022f, .24f, .035f});
    }
    if (hi) {
      Pen k(&o.part[VP_BUMP_F]);
      k.m.st = S(0x101113, M_PLAIN, .5f);
      for (float z : {-.30f, .30f}) {
        k.m.roundBox({2.70f, .50f, z}, {.022f, .24f, .035f}, .012f);
        k.m.st = rubber;
        k.m.roundBox({2.724f, .52f, z}, {.012f, .19f, .025f}, .008f);
        k.m.st = S(0x101113, M_PLAIN, .5f);
      }
      k.m.tube({{2.70f, .66f, -.30f}, {2.70f, .66f, .30f}}, .022f, 8);
      k.m.tube({{2.70f, .40f, -.30f}, {2.70f, .40f, .30f}}, .022f, 8);
      Pen d(&o.body);
      d.m.st = chrome;
      vec3 p = sh.G(.035f, .30f) * vec3{1, 1, -1} + vec3{.03f, .02f, -.03f};
      d.m.cyl(p, p + vec3{0, .03f, -.09f}, .012f, .012f, 8);
      d.turn(p + vec3{-.03f, .06f, -.12f}, {1, 0, 0}, {{.02f, 0}, {.05f, .03f}, {.062f, .075f}, {.066f, .08f}, {.055f, .082f}, {.001f, .06f}}, 16);
    }
  }
  void limo() {
    seatF = S(0x4a4038, M_PLAIN, .5f);
    inner = S(0x5a4c40, M_CLOTH, .85f);
    bigSedan(paint, trim, false);
    const Edge a = line(2.475f, 2.485f), b = line(1.30f, 1.28f), c = line(-1.46f, -1.48f), d = line(-2.315f, -2.52f, .3f, .95f, .02f);
    side4(a, b, c, d, 3.65f, -3.71f, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.grid(
          cuts(-1.455f, 1.285f, step), rows(),
          [&](float x, float v) {
            float u = sh.uOf(x);
            return sh.tub(u, row(u, sh.d.yb, v));
          },
          3 | 8);
    });
    Finish keep = pane;
    if (hi) pane = S(0x141618, M_PANE, .06f, 0, .62f);
    glasshouse({{{0, .055f, 0}, {2, 1.325f, 1.225f}, 0},
                {{2, 1.20f, 1.13f}, {2, .02f, .01f}, -1},
                {{2, -.05f, -.06f}, {2, -1.42f, -1.40f}, -1},
                {{2, -1.52f, -1.50f}, {1, .30f, 0}, 1}},
               .865f, .925f, chrome, trim);
    pane = keep;
    seats({s.seat, {-2.16f, .60f, 0}}, .62f);
    shelf(-2.46f, .925f, .80f);
    cockpit(2.54f, -2.48f, .985f, .84f, inner);
    underside(.20f, 3.8f, -3.85f, .80f);
    exhaust(-4.01f, .23f, .42f, .032f, .22f, true);
    engineBay(2.60f, 3.76f, .72f, .34f, .86f, 8, 0x8a8c90);
    boot(-3.80f, -3.10f, .70f, .42f, .93f);
    plates(.425f, .735f, VP_TRUNK, .026f);
    mirrors(2.32f, 1.02f, paint);
    moulding(o.body, -1.44f, 1.27f, .47f, .03f, .012f, chrome);
    doorStrips(.47f, .03f, 2.475f, 1.30f, -1.46f, -2.31f, chrome);
    if (!hi) return;
    for (float x : {-.4f, .3f}) bench(o.body, {x, .56f, x < 0 ? .52f : -.52f}, .24f, seatF);
    MB m(&o.body);
    m.st = S(0x3a2416, M_WOOD, .4f);
    m.roundBox({.10f, .52f, .62f}, {.62f, .20f, .13f}, .03f);
    m.st = S(0x9ac0ff, M_GLOW, .4f, .02f);
    m.box({.10f, .735f, .55f}, {.60f, .006f, .006f});
    m.st = trim;
    m.bbox({1.05f, .27f, -.80f}, {1.10f, 1.02f, .80f});
    m.st = S(0x23262c, M_METAL, .1f, 0, .6f);
    for (float z = -.42f; z < .5f; z += .28f) m.cyl({-4.07f, .30f, z}, {-4.06f, .30f, z}, .001f, .001f, 3);
    {
      mat4 X = mTrans({-3.40f, 1.075f, 0});
      m.X = X;
      m.st = rubber;
      m.tube({{.14f, 0, 0}, {-.02f, .13f, 0}, {-.12f, .15f, 0}, {-.10f, .02f, 0}}, .006f, 6);
      m.X = mat4();
    }
  }
  void sedan() {
    const CarDef &c = sh.d;
    seatF = S(0x7a7062, M_CLOTH, .85f);
    inner = S(0x8a8070, M_CLOTH, .9f);
    handleF = S(0xffffff, M_CARPAINT, .32f);
    setHelm();
    hood(2.40f, 1.24f, c.bowF * .8f);
    trunk(-2.40f, -2.02f, c.bowR * .9f, .46f, c.yR + .012f);
    float w0 = .578f, w1 = .652f, l0 = .36f, l1 = sh.uOf(2.30f);
    fascia(o.body, false, 0, sh.uOf(2.22f), c.yF + .006f, {{0, .25f, w0 + .004f, w1 - .004f}, {l0, l1, w0, w1}}, paint);
    grille(0, .25f, w0 + .004f, w1 - .004f, 0, 3, S(0x4a4d50, M_PLAIN, .4f));
    surround(o.body, false, 0, .25f, w0 + .004f, w1 - .004f, .010f, chrome);
    headlamp(l0, l1, w0, w1, .085f, {{.45f, .615f, .040f}, {.57f, .615f, .040f}}, sh.uOf(2.44f), l1);
    float r0 = .42f, r1 = sh.L - sh.uOf(-2.34f), v0 = .655f, v1 = sh.sh(sh.L) - .075f, a = lerp(r0, r1, .42f);
    fascia(o.body, true, .40f, sh.L - sh.uOf(-2.26f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, a, v0, lerp(v0, v1, .42f), 2, 0);
    taillamp(r0, a, lerp(v0, v1, .44f), v1, 0, 40);
    taillamp(a + .004f, r1, v0, v1, 0, 40);
    taillamp(a + .014f, r1 - .012f, v0 + .008f, lerp(v0, v1, .30f), 1, 0);
    bumper(false, .255f, c.yF, .56f, .275f, .36f, paint);
    bumper(true, .27f, c.yR, 0, 0, 0, paint);
    chin(false, .185f, .259f, trim);
    chin(true, .205f, .274f, trim);
    bumperStrip(false, .462f, .034f, .008f, paint);
    bumperStrip(true, .478f, .034f, .008f, paint);
    side4(line(1.03f, 1.045f), line(-.12f, -.15f), line(-.13f, -.16f), line(-.985f, -1.19f, .3f, .95f, .03f), 2.22f, -2.26f, paint);
    glasshouse({{{0, .055f, 0}, {2, -.105f, -.175f}, 0}, {{2, -.195f, -.245f}, {1, .34f, 0}, 1}}, .865f, .925f, trim, trim);
    seats({s.seat, {-.82f, .60f, 0}}, .62f);
    shelf(-1.14f, .955f, .80f);
    cockpit(1.12f, -1.16f, .965f, .84f, inner);
    underside(.20f, 2.4f, -2.45f, .80f);
    exhaust(-2.60f, .23f, .42f, .030f);
    engineBay(1.16f, 2.32f, .72f, .34f, .82f, 6, 0x8a8c90);
    boot(-2.40f, -1.80f, .70f, .42f, .95f);
    plates(.44f, .765f, VP_TRUNK);
    mirrors(.90f, 1.005f, paint);
    doorStrips(.49f, .05f, 1.03f, -.12f, -.13f, -.985f, paint);
    moulding(o.body, 1.06f, 1.15f, .49f, .05f, .014f, paint);
    antenna({-2.0f, 1.02f, .62f}, .6f, {-.3f, 1, 0});
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L - .30f, .87f, .006f), .24f, .050f, CarSigns::badge[1]);
    }
  }
  void compact() {
    const CarDef &c = sh.d;
    hasLid[1] = false;
    seatF = S(0x3a4450, M_CLOTH, .85f);
    inner = S(0x5a5f66, M_CLOTH, .9f);
    setHelm(.44f, .30f);
    hood(1.74f, 1.03f, c.bowF * .8f);
    float w0 = .548f, w1 = .655f, l0 = .33f, l1 = sh.uOf(1.64f);
    fascia(o.body, false, 0, sh.uOf(1.57f), c.yF + .006f, {{0, .24f, w0 + .035f, w1 - .02f}, {l0, l1, w0, w1}}, paint);
    grille(0, .24f, w0 + .035f, w1 - .02f, 0, 2, trim);
    headlamp(l0, l1, w0, w1, .08f, {{.44f, .60f, .050f}}, sh.uOf(1.765f), l1);
    float r1 = sh.L - sh.uOf(-1.66f), r0 = .50f, v0 = .60f, v1 = sh.sh(sh.L) - .05f;
    fascia(o.body, true, .485f, sh.L - sh.uOf(-1.58f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, r1, lerp(v0, v1, .60f), v1, 0, 40);
    taillamp(r0, r1, lerp(v0, v1, .34f), lerp(v0, v1, .58f), 1, 40);
    taillamp(r0, lerp(r0, r1, .5f), v0, lerp(v0, v1, .32f), 2, 0);
    taillamp(lerp(r0, r1, .5f), r1, v0, lerp(v0, v1, .32f), 0, 0);
    Finish b = S(0x2a2c2f, M_PLAIN, .7f);
    bumper(false, .225f, c.yF, .50f, .25f, .33f, b);
    bumper(true, .235f, c.yR, 0, 0, 0, b);
    chin(false, .165f, .229f, trim);
    chin(true, .18f, .239f, trim);
    bumperStrip(false, .445f, .030f, .008f, b);
    bumperStrip(true, .465f, .030f, .008f, b);
    const Edge a = line(.865f, .875f), d = line(-.40f, -.42f);
    wing(o.body, .87f, 1.57f, a, false);
    wing(o.body, -1.58f, -.415f, d, true);
    arches(paint);
    door(0, d, a, inner, -.24f, .775f);
    o.pivot[VP_DOOR_FL] = {.87f, .6f, -.80f};
    o.pivot[VP_DOOR_FR] = {.87f, .6f, .80f};
    glasshouse({{{0, .05f, 0}, {2, -.38f, -.43f}, 0}, {{2, -.455f, -.49f}, {1, .17f, 0}, -1}}, .865f, .925f, trim, trim, false);
    tailgate(.485f, c.yR + .012f);
    seats({s.seat, {-.78f, .58f, 0}}, .54f);
    if (hi) {
      MB m(&o.body);
      m.st = S(0x26282c, M_CLOTH, .95f);
      m.bbox({-1.70f, .82f, -.68f}, {-1.08f, .835f, .68f});
      m.bbox({-1.12f, .25f, -.68f}, {-1.08f, .82f, .68f});
    }
    cockpit(.96f, -1.12f, .955f, .73f, inner, .24f);
    underside(.18f, 1.75f, -1.75f, .68f);
    exhaust(-1.92f, .21f, .40f, .024f);
    engineBay(.98f, 1.66f, .60f, .32f, .80f, 4, 0x2a2c2e);
    plates(.425f, .70f, VP_TRUNK);
    mirrors(.74f, .985f, trim, {.05f, .055f, .085f});
    doorStrips(.47f, .04f, .865f, -.40f, 0, 0, trim);
    moulding(o.body, -.84f, -.43f, .47f, .04f, .014f, trim);
    antenna(sh.roof(.10f, 0), .45f, {-1.2f, 1, 0});
    if (hi) {
      MB g(&o.part[VP_TRUNK]);
      flag(g, on(sh.L - .30f, .86f, .006f), .20f, .042f, CarSigns::badge[2]);
      Pen k(&o.part[VP_TRUNK]);
      vec3 p = sh.screen(true, .05f, .02f), q_ = sh.screen(true, .55f, .14f);
      k.m.st = rubber;
      k.bar(p + vec3{-.02f, .01f, 0}, q_ + vec3{-.018f, .01f, 0}, .005f, .006f);
    }
  }
  void sport() {
    const CarDef &c = sh.d;
    seatF = S(0xa8875c, M_PLAIN, .5f);
    inner = S(0x3a3430, M_PLAIN, .6f);
    handleF = S(0x101113, M_PLAIN, .4f);
    setHelm(.50f, .27f);
    o.helmTilt = .36f;
    o.helmR = .172f;
    hood(1.86f, 1.165f, c.bowF * .9f);
    float w0 = .372f, w1 = .432f, l0 = .50f, l1 = sh.uOf(1.72f);
    fascia(o.body, false, 0, sh.uOf(1.60f), c.yF + .005f, {{l0, l1, w0, w1}}, paint);
    headlamp(l0, l1, w0, w1, .07f, {{.58f, .402f, .026f}, {.67f, .404f, .026f}, {.76f, .406f, .024f}}, sh.uOf(1.80f), l1, S(0x1a1c1f, M_PLAIN, .3f));
    bumper(false, .125f, c.yF, .62f, .165f, .285f, paint, .008f);
    if (hi)
      both(o.part[VP_BUMP_F], [&](Pen &k) {
        k.m.st = S(0x101113, M_PLAIN, .45f);
        k.grid(cuts(0, sh.uOf(1.80f), step), {0, 1, 2}, [&](float t, float v) {
          vec3 p = F(t, .13f, -.012f), n_ = F(t, .13f, -.05f) - p;
          return v < 1 ? p + n_ * v + vec3{0, -.012f, 0} : p + n_ * (2 - v) + vec3{0, -.022f, 0};
        });
      });
    const Edge a = line(.90f, .985f), d = line(-.52f, -.50f);
    wing(o.body, .96f, 1.60f, a, false);
    wing(o.body, -1.75f, -.505f, d, true);
    arches(S(0x141517, M_PLAIN, .5f));
    door(0, d, a, inner, -.36f, .625f);
    o.pivot[VP_DOOR_FL] = {.95f, .5f, -.87f};
    o.pivot[VP_DOOR_FR] = {.95f, .5f, .87f};
    glasshouse({{{0, .05f, 0}, {2, -.44f, -.40f}, 0}}, .84f, .90f, trim, trim);
    trunk(-1.92f, -1.62f, c.bowR * .9f, 0, 0);
    // black tail panel with round lamps, spoiler on posts, diffuser and four pipes
    fascia(o.body, true, 0, sh.L - sh.uOf(-1.75f), c.yR + .005f, {}, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = S(0x0c0d0f, M_PLAIN, .3f);
      k.grid(cuts(0, .80f, step), {.575f, .735f}, [&](float t, float w) { return B(t, w, -.003f); });
    });
    for (float t : {.46f, .66f}) roundTail(t, .655f, .066f, t < .5f);
    o.tail = B(.6f, .655f);
    bumper(true, .19f, c.yR, .56f, .22f, .36f, paint, .008f);
    if (hi)
      both(o.part[VP_BUMP_R], [&](Pen &k) {
        k.m.st = trim;
        for (float t : {.12f, .30f, .48f}) k.m.bbox({-2.20f, .20f, t - .004f}, {-2.02f, .37f, t + .004f});
      });
    if (hi)
      for (float z : {-.13f, -.045f, .045f, .13f}) exhaust(-2.225f, .30f, z, .036f, .16f);
    {
      Pen k(&o.part[VP_TRUNK]);
      k.m.st = paint;
      k.hy = .9f;
      float x = -1.98f, y = 1.045f;
      k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3, 4, 5, 6}, [&](float z, float v) {
        static const vec2 pr[] = {{.17f, -.004f}, {.14f, .022f}, {0, .040f}, {-.17f, .058f}, {-.175f, .040f}, {0, .002f}, {.17f, -.004f}};
        float a_ = clampf(v, 0, 6);
        int i = std::min(5, (int)a_);
        vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (a_ - i);
        return vec3{x + p.x - .06f * (z * z), y + p.y - .02f * z * z, z};
      });
      for (float q_ : {-1.f, 1.f}) {
        k.m.st = paint;
        Ring r[] = {{{x + .05f, y - .20f, q_ * .60f}, {.15f, 0, 0}, {0, 0, .022f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                    {{x + .02f, y - .08f, q_ * .585f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough},
                    {{x - .01f, y + .025f, q_ * .575f}, {.10f, 0, 0}, {0, 0, .015f}, k.m.st.col, k.m.st.mat, k.m.st.rough}};
        k.m.loft(r, 3, 12, true, .8f);
        k.m.roundBox({x - .055f, y + .008f, q_ * .865f}, {.175f, .048f, .010f}, .008f);
      }
    }
    // louvres over the engine and the big side intakes
    {
      Pen k(&o.body);
      k.m.st = S(0x0d0e10, M_PLAIN, .4f);
      if (hi)
        for (int i = 0; i < 7; i++) {
          float h = .12f + i * .115f;
          k.grid(lin(-.86f, .86f, 6), {0, 1}, [&](float b, float v) {
            vec3 p = sh.screen(true, b, h + v * .085f), q_ = sh.screen(true, b, h + .1f);
            vec3 up = norm(vec3{-(q_.y - p.y), 0, 0} + vec3{0, .9f, 0});
            return p + up * (.012f + (1 - v) * .035f);
          });
        }
    }
    both(o.body, [&](Pen &k) {
      auto P = [&](float x, float w, float dp) {
        vec3 p = sh.side(x, w);
        p.z -= dp;
        return p;
      };
      k.m.st = S(0x0a0b0c, M_PLAIN, .7f);
      k.grid(lin(-.80f, -.555f, 3), lin(0, 1, 3), [&](float x, float v) {
        float t = (x + .80f) / .245f;
        return P(x, lerp(.36f + .06f * (1 - t), .60f - .03f * (1 - t), v), -.004f);
      });
      if (!hi) return;
      k.m.st = paint;
      for (float w : {.42f, .48f, .54f})
        k.grid(lin(-.80f, -.555f, 3), {0, 1}, [&](float x, float v) {
          vec3 p = P(x, w + .012f * v, 0);
          p.z += v > .5f ? .016f : .004f;
          return p;
        });
      k.m.st = trim;
      k.grid(cuts(-1.1f, .86f, .25f), {0, 1, 2}, [&](float x, float v) { return P(x, .285f + .014f * v, v == 1 ? -.009f : -.001f); });
    });
    if (hi)
      for (float z : {s.seat.z, -s.seat.z}) seat(o.body, {s.seat.x, s.seat.y - .10f, z}, .235f, seatF, .42f, .29f);
    if (hi) {
      MB m(&o.body);
      m.st = S(0x1a1a1c, M_CLOTH, .9f);
      m.bbox({-.58f, .2f, -.74f}, {-.53f, .76f, .74f});
      m.bbox({-.60f, .76f, -.50f}, {-.55f, .96f, .50f});
      m.st = S(0x3a3c3e, M_METAL, .4f, 0, .5f);
      m.roundBox({-1.05f, .62f, 0}, {.36f, .16f, .30f}, .04f);
      m.st = S(0xb8201c, M_PLAIN, .35f);
      for (float z : {-.2f, .2f}) m.roundBox({-1.05f, .79f, z}, {.32f, .035f, .07f}, .02f);
    }
    cockpit(1.12f, -.55f, .735f, .74f, inner, .20f);
    underside(.135f, 1.95f, -1.95f, .74f);
    engineBay(1.05f, 1.80f, .52f, .22f, .52f, 0, 0x2a2c2e);
    plates(.31f, .45f, VP_BUMP_R, .016f, .016f);
    mirrors(.74f, .835f, paint, {.055f, .05f, .10f});
    if (hi) {
      MB g(&o.body);
      flag(g, on(sh.L, .765f, .006f), .26f, .055f, CarSigns::badge[3]);
    }
  }
  void roundTail(float t, float w, float r, bool rev) {  // round lamp in a dark ring
    both(o.body, [&](Pen &k) {
      vec3 p = B(t, w, -.004f);
      if (!hi) {
        k.m.st = S(0x9a1016, M_PLAIN, .12f);
        k.turn(p, {-1, 0, 0}, {{r, 0}, {.001f, .012f}}, 8);
        return;
      }
      k.m.st = S(0x2a2c30, M_METAL, .3f, 0, .7f);
      k.turn(p, {-1, 0, 0}, {{r * 1.14f, -.004f}, {r * 1.12f, .010f}, {r, .010f}, {r, 0}}, 20);
      k.m.st = S(0x9a1016, M_PLAIN, .10f);
      k.turn(p, {-1, 0, 0}, {{r, .003f}, {r * .7f, .014f}, {r * .42f, .018f}}, 20);
      k.m.st = rev ? S(0xc9ced0, M_PLAIN, .10f) : S(0xc46a12, M_PLAIN, .10f);
      k.turn(p, {-1, 0, 0}, {{r * .42f, .018f}, {.001f, .022f}}, 14);
    });
    auto lit = [&](Mesh &a, Mesh &b, unsigned c, float e, float r0, float r1) {
      pair(a, b, [&](Pen &k) {
        k.m.st = S(c, M_GLOW, .5f, e);
        k.turn(B(t, w, -.024f), {-1, 0, 0}, {{r0, 0}, {r1, .004f}}, 16);
      });
    };
    lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0, r * .95f, r * .44f);
    lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f, r * .95f, r * .44f);
    if (rev)
      lit(o.lit[LT_REV], o.lit[LT_REV], 0xf4f8ff, .25f, r * .42f, .001f);
    else
      lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f, r * .42f, .001f);
  }
  void muscle() {
    const CarDef &c = sh.d;
    seatF = S(0x17181a, M_PLAIN, .5f);
    inner = S(0x1c1d20, M_PLAIN, .6f);
    handleF = chrome;
    setHelm(.50f, .28f);
    hood(2.36f, .74f, c.bowF * .8f);
    trunk(-2.36f, -2.12f, c.bowR * .5f, .0f, 0);
    float w0 = .575f, w1 = .725f;
    fascia(o.body, false, 0, sh.uOf(2.20f), c.yF + .004f, {{0, .80f, w0, w1}}, paint);
    grille(0, .80f, w0, w1, 0, 9, S(0x2c2e31, M_METAL, .4f, 0, .4f), .07f);
    surround(o.body, false, 0, .80f, w0, w1, .012f, chrome);
    pair(o.part[VP_LAMP_L], o.part[VP_LAMP_R], [&](Pen &k) {
      for (float t : {.52f, .69f}) {
        vec3 p = F(t, .65f, .012f);
        k.m.st = chrome;
        k.turn(p, {1, 0, 0}, {{.078f, -.05f}, {.080f, .012f}, {.070f, .014f}, {.066f, .0f}}, 20);
        k.m.st = S(0xf2f4f6, M_METAL, .14f, 0, .55f);
        if (hi) {
          k.turn(p, {1, 0, 0}, {{.012f, -.06f}, {.045f, -.045f}, {.066f, .0f}}, 16);
          k.m.st = S(0xffffff, M_PLAIN, .1f);
          k.m.ball(p - vec3{.04f, 0, 0}, {.014f, .012f, .012f}, 8, 5);
        } else
          k.turn(p, {1, 0, 0}, {{.066f, 0}, {.001f, .004f}}, 10);
      }
    });
    if (hi)
      pair(o.pane[VP_LAMP_L], o.pane[VP_LAMP_R], [&](Pen &k) {
        k.m.st = S(0xc8d2d6, M_PANE, .05f, 0, .02f);
        for (float t : {.52f, .69f}) k.turn(F(t, .65f, .012f), {1, 0, 0}, {{.066f, .004f}, {.045f, .013f}, {.001f, .018f}}, 16);
      });
    pair(o.lit[LT_HEAD_L], o.lit[LT_HEAD_R], [&](Pen &k) {
      k.m.st = S(0xfff0d0, M_GLOW, .5f, .5f);
      for (float t : {.52f, .69f}) k.turn(F(t, .65f, .0f), {1, 0, 0}, {{.062f, .010f}, {.001f, .012f}}, 14);
    });
    o.head = F(.60f, .65f);
    pair(o.lit[LT_IND_L], o.lit[LT_IND_R], [&](Pen &k) {
      k.m.st = S(0xff9a1e, M_GLOW, .5f, .3f);
      k.grid({.50f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.014f); });
    });
    if (hi)
      both(o.body, [&](Pen &k) {
        k.m.st = S(0xb86a18, M_PLAIN, .15f);
        k.grid({.50f, .58f, .66f}, {.315f, .355f}, [&](float t, float w) { return F(t, w, -.008f); });
        k.m.st = S(0xa02a1c, M_PLAIN, .15f);
        k.grid({-2.18f, -2.10f}, {.60f, .635f}, [&](float x, float w) { return sh.side(x, w, .006f); });
      });
    both(o.body, [&](Pen &k) {
      float te = sh.uOf(c.axF + c.ra);
      k.m.st = paint;
      k.grid(cuts(0, te, step), {.20f, .29f, .375f}, [&](float t, float w) { return F(t, w); });
      float tr = sh.L - sh.uOf(c.axR - c.ra);
      k.grid(cuts(0, tr, step), {.22f, .30f, .385f}, [&](float t, float w) { return B(t, w); });
    });
    bumper(false, .37f, c.yF, 0, 0, 0, chrome, .030f);
    bumper(true, .38f, c.yR, 0, 0, 0, chrome, .030f);
    fascia(o.body, true, 0, sh.L - sh.uOf(-2.20f), c.yR + .004f, {{0, .84f, .59f, .77f}}, paint);
    both(o.body, [&](Pen &k) {
      k.m.st = S(0x111214, M_PLAIN, .4f);
      k.grid(cuts(0, .84f, step), {.59f, .77f}, [&](float t, float w) { return B(t, w, .012f); });
    });
    for (int i = 0; i < 3; i++) taillamp(.30f + i * .17f, .455f + i * .17f, .62f, .745f, i == 0 ? 0 : i == 1 ? 0 : 0, 50);
    taillamp(.655f, .78f, .625f, .650f, 1, 0);
    taillamp(.21f, .275f, .64f, .72f, 2, 0);
    surround(o.body, true, 0, .84f, .59f, .77f, .010f, chrome);
    const Edge a = line(.60f, .605f), d = line(-.70f, -.74f);
    wing(o.body, .60f, 2.20f, a, false);
    wing(o.body, -2.20f, -.735f, d, true);
    arches(paint);
    door(0, d, a, inner, -.55f, .735f);
    o.pivot[VP_DOOR_FL] = {.60f, .55f, -.90f};
    o.pivot[VP_DOOR_FR] = {.60f, .55f, .90f};
    glasshouse({{{0, .045f, 0}, {2, -.71f, -.68f}, 0}, {{2, -.75f, -.71f}, {2, -1.40f, -.90f}, -1}}, .87f, .92f, chrome, trim);
    {
      Pen k(&o.part[VP_HOOD]);
      k.m.st = paint;
      k.hy = .8f;
      k.grid(lin(1.05f, 1.72f, n(7)), lin(-1, 1, n(12)), [&](float x, float b) {
        vec3 p = sh.top(x, b * .24f);
        p.y += scoopY(x, p.z) + .001f;
        return p;
      });
      k.m.st = dark;
      k.grid(lin(-1, 1, n(8)), {0, 1}, [&](float b, float v) {
        float z = b * .24f;
        vec3 p = sh.top(1.715f, z);
        p.y += v * .072f * powf(std::max(0.f, 1 - powf(fabsf(b), 4)), .5f);
        return p;
      });
    }
    {
      Pen k(&o.part[VP_TRUNK]);
      k.m.st = paint;
      k.hy = .85f;
      k.grid(lin(-.86f, .86f, n(12)), {0, 1, 2, 3}, [&](float z, float v) {
        static const vec2 pr[] = {{.12f, .001f}, {.02f, .035f}, {-.05f, .060f}, {-.055f, .0f}};
        int i = std::min(2, (int)v);
        vec2 p = pr[i] + (pr[i + 1] - pr[i]) * (v - i);
        vec3 q_ = sh.top(-2.33f + .02f * z * z + std::max(-.02f, p.x), z);
        return vec3{-2.33f + p.x + .10f * powf(fabsf(z), 3), q_.y + p.y, z};
      });
    }
    seats({s.seat, {-.95f, .54f, 0}}, .56f);
    shelf(-1.22f, .86f, .74f);
    cockpit(.66f, -1.24f, .895f, .80f, inner, .25f);
    underside(.195f, 2.2f, -2.25f, .78f);
    exhaust(-2.45f, .245f, .46f, .034f, .3f, true);
    engineBay(.72f, 2.22f, .70f, .32f, .80f, 8, 0xe06a1a);
    boot(-2.30f, -2.05f, .68f, .40f, .86f);
    plates(.455f, .465f, VP_BUMP_R, .036f, .036f);
    mirrors(.42f, .945f, chrome, {.045f, .045f, .07f});
    if (hi) {
      MB g(&o.body);
      flag(g, on(sh.L, .815f, .006f), .24f, .05f, CarSigns::badge[4]);
    }
  }
  void suv() {
    const CarDef &c = sh.d;
    hasLid[1] = false;
    seatF = S(0x8a7a62, M_PLAIN, .55f);
    inner = S(0x7a6e5e, M_PLAIN, .7f);
    setHelm(.46f, .32f);
    hood(2.36f, 1.17f, c.bowF * .8f);
    Finish clad = S(0x4a4d50, M_PLAIN, .6f);
    float w0 = .735f, w1 = .915f, l0 = .54f, l1 = sh.uOf(2.24f);
    fascia(o.body, false, 0, sh.uOf(2.16f), c.yF + .006f, {{0, .50f, w0, w1 + .01f}, {l0, l1, w0 + .02f, w1}}, paint);
    grille(0, .50f, w0, w1 + .01f, 0, 4, chrome, .07f);
    surround(o.body, false, 0, .50f, w0, w1 + .01f, .022f, chrome, .012f);
    headlamp(l0, l1, w0 + .02f, w1, .09f, {{.65f, .835f, .066f}}, sh.uOf(2.40f), l1);
    float r0 = .80f, r1 = sh.L - sh.uOf(-2.27f), v0 = .74f, v1 = 1.07f;
    fascia(o.body, true, .785f, sh.L - sh.uOf(-2.18f), c.yR + .006f, {{r0, r1, v0, v1}}, paint);
    taillamp(r0, r1, .86f, v1, 0, 40);
    taillamp(r0, r1, .80f, .855f, 1, 0);
    taillamp(r0, r1, v0, .795f, 2, 0);
    bumper(false, .38f, c.yF, .55f, .45f, .55f, clad, .014f);
    bumper(true, .40f, c.yR, 0, 0, 0, clad, .014f);
    side4(line(.985f, .995f), line(-.07f, -.08f), line(-.08f, -.09f), line(-.985f, -1.10f, .5f, 1.1f, .01f), 2.16f, -2.18f, clad);
    glasshouse({{{0, .06f, 0}, {2, -.035f, -.095f}, 0}, {{2, -.125f, -.165f}, {2, -1.06f, -1.02f}, 1}, {{2, -1.16f, -1.12f}, {1, .13f, 0}, -1}}, .86f, .92f,
               trim, trim, false);
    tailgate(.785f, c.yR + .012f, .08f);
    seats({s.seat, {-.72f, .90f, 0}, {-1.62f, .92f, 0}}, .64f);
    cockpit(1.08f, -2.30f, 1.17f, .88f, inner, .48f);
    underside(.36f, 2.25f, -2.3f, .84f);
    exhaust(-2.40f, .40f, .55f, .034f);
    engineBay(1.12f, 2.28f, .74f, .48f, 1.08f, 8, 0x3a3c40);
    plates(.585f, .585f, VP_BUMP_R, .022f, .022f);
    mirrors(.80f, 1.24f, trim, {.06f, .085f, .11f});
    doorStrips(.62f, .10f, .985f, -.07f, -.08f, -.985f, clad);
    moulding(o.body, -2.17f, -1.98f, .62f, .10f, .014f, clad);
    antenna({1.30f, 1.13f, .86f}, .70f, {-.3f, 1, 0});
    if (!hi) {
      MB m(&o.body);
      m.st = trim;
      for (float q_ : {-1.f, 1.f}) {
        vec3 a = sh.roof(.12f, q_ * .86f), b = sh.roof(.9f, q_ * .86f);
        m.box((a + b) * .5f + vec3{0, .05f, 0}, {(a.x - b.x) * .5f, .015f, .015f});
      }
      return;
    }
    Pen k(&o.body);
    k.m.st = trim;
    for (float q_ : {-1.f, 1.f}) {
      std::vector<vec3> r;
      for (int i = 0; i <= 6; i++) {
        vec3 p = sh.roof(.10f + i * .135f, q_ * .86f);
        p.y += i == 0 || i == 6 ? .0f : .055f;
        r.push_back(p);
      }
      k.m.tube(r, .014f, 6);
    }
    for (float a : {.35f, .68f}) {
      vec3 p = sh.roof(a, .86f), m_ = sh.roof(a, 0);
      k.bar({p.x, m_.y + .035f, -p.z}, {p.x, m_.y + .035f, p.z}, .025f, .010f, {0, 1, 0});
    }
    MB g(&o.part[VP_TRUNK]);
    flag(g, on(sh.L - .45f, .94f, .006f), .36f, .075f, CarSigns::badge[5]);
    MB st(&o.body);
    st.st = S(0x1a1c1e, M_PLAIN, .7f);
    for (float q_ : {-1.f, 1.f}) st.roundBox({.0f, .38f, q_ * 1.0f}, {.92f, .018f, .06f}, .012f);
  }
  void van() {
    const CarDef &c = sh.d;
    hasLid[1] = false;
    seatF = S(0x4a4e54, M_PLAIN, .6f);
    inner = S(0x5a5c5e, M_PLAIN, .8f);
    setHelm(.44f, .34f);
    o.helmTilt = .75f;
    hood(2.48f, 2.12f, c.bowF * .8f);
    Finish bump = S(0x2a2c2f, M_PLAIN, .65f);
    float w0 = .66f, w1 = .82f, l0 = .56f, l1 = sh.uOf(2.40f);
    fascia(o.body, false, 0, sh.uOf(2.26f), c.yF + .006f, {{0, .53f, w0, w1}, {l0, l1, w0, w1}}, paint);
    grille(0, .53f, w0, w1, 1, 12, S(0x3a3c3f, M_PLAIN, .5f));
    headlamp(l0, l1, w0, w1, .08f, {{.66f, .74f, .062f}}, sh.uOf(2.53f), l1);
    bumper(false, .36f, c.yF, .50f, .42f, .50f, bump, .02f);
    bumper(true, .38f, c.yR, 0, 0, 0, bump, .03f);
    const Edge a = [](float w) { return 1.27f + .45f * smooth(.45f, 1.0f, w); }, b = line(.40f, .38f);
    wing(o.body, a(.9f), 2.26f, [=](float w) { return a(w); }, false);
    arches(paint);
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.grid(
          cols(-2.55f, .38f), rows(),
          [&](float x, float v) {
            float u = sh.uOf(x);
            return sh.tub(u, row(u, low(x), v));
          },
          2 | 8);
    });
    door(0, b, a, inner, .56f, 1.02f);
    o.pivot[VP_DOOR_FL] = {1.60f, .8f, -.95f};
    o.pivot[VP_DOOR_FR] = {1.60f, .8f, .95f};
    glasshouse({{{0, .06f, 0}, {2, 1.76f, 1.33f}, -1}, {{2, 1.70f, 1.27f}, {2, .46f, .44f}, 0}}, .80f, .86f, trim, trim, false);
    // rear doors: two leaves with a window each
    {
      fascia(o.body, true, .92f, sh.L - sh.uOf(-2.55f), c.yR + .006f, {{.925f, 1.02f, .66f, 1.06f}}, paint);
      taillamp(.925f, 1.02f, .82f, 1.06f, 0, 30);
      taillamp(.925f, 1.02f, .74f, .815f, 1, 0);
      taillamp(.925f, 1.02f, .66f, .735f, 2, 0);
      Mesh &d = o.part[VP_TRUNK];
      Cuts U = cuts(-1, 1, hi ? .16f : .5f, {-.86f, -.10f, .10f, .86f}), V = cuts(0, 1, hi ? .2f : .4f, {.18f, .80f});
      auto hole = [&](int i, int j) {
        float b_ = fabsf(U[i] + U[i + 1]) * .5f, h = (V[j] + V[j + 1]) * .5f;
        return b_ > .10f && b_ < .86f && h > .18f && h < .80f;
      };
      Pen k(&d);
      k.m.st = paint;
      auto P = [&](float b_, float h) { return sh.screen(true, b_, h); };
      k.grid(U, V, P, 0, hole);
      Pen g(&o.pane[VP_GLASS_R]);
      g.m.st = pane;
      g.grid(
          U, V,
          [&](float b_, float h) {
            vec3 p = P(b_, h);
            p.x += .012f;
            return p;
          },
          0, [&](int i, int j) { return !hole(i, j); });
      both(d, [&](Pen &h) {
        h.m.st = paint;
        h.grid(
            cuts(0, .92f, step), hi ? Cuts{0, .3f, .6f, .85f, .95f, 1.1f} : Cuts{0, .9f, 1.1f},
            [&](float t, float v) {
              float u = sh.L - t, y1 = sh.sh(u) - c.rs, a_ = PI / 2 * c.rs;
              return sh.tub(u, v < .85f ? lerp(c.yR + .012f, y1, v / .85f) : y1 + (v - .85f) / .25f * (a_ + sh.over(u)));
            },
            2 | 4);
        if (hi) {
          h.m.st = trim;
          h.m.box({-2.692f, .95f, .06f}, {.012f, .05f, .012f});
          h.m.st = S(0x060606, M_PLAIN, .9f);
          h.m.box({-2.686f, 1.35f, 0}, {.004f, .72f, .0035f});
          h.m.st = rubber;
          for (float y : {.80f, 1.10f}) {
            vec3 q_ = B(.925f, y);
            h.m.box(q_ + vec3{-.004f, 0, 0}, {.012f, .035f, .014f});
          }
          vec3 hp = P(.95f, .62f);
          h.m.box(hp - vec3{.004f, 0, 0}, {.012f, .035f, .014f});
        }
      });
      o.pivot[VP_TRUNK] = {-2.66f, 1.2f, -.93f};
    }
    seats({s.seat}, 0);
    cockpit(2.06f, -2.6f, 1.25f, .84f, inner, .48f, false);
    underside(.32f, 2.45f, -2.5f, .82f);
    exhaust(-2.60f, .36f, .5f, .032f);
    engineBay(1.95f, 2.52f, .66f, .45f, 1.0f, 0, 0x2a2c2e);
    plates(.50f, .72f, VP_TRUNK, .028f);
    mirrors(1.42f, 1.36f, trim, {.05f, .13f, .10f}, true);
    if (!hi) return;
    MB m(&o.body);
    m.st = S(0x8a8d90, M_PLAIN, .8f);
    for (float q_ : {-1.f, 1.f}) {
      for (float y : {.9f, 1.3f, 1.65f}) m.bbox({-2.3f, y, q_ * .72f - .16f}, {-.2f, y + .02f, q_ * .72f + .16f});
    }
    for (int i = 0; i < 9; i++) {
      m.st = S(i % 3 == 0 ? 0xa8834e : i % 3 == 1 ? 0x8a6a3c : 0x3a5a7a, M_CLOTH, .9f);
      m.roundBox({-2.1f + i * .21f, 1.0f + (i % 2) * .4f, i % 2 ? .72f : -.72f}, {.09f, .08f, .12f}, .01f);
    }
    m.st = S(0x6a6c6e, M_METAL, .5f, 0, .5f);
    for (float z = -.75f; z < .8f; z += .15f) m.cyl({.33f, .5f, z}, {.33f, 1.95f, z}, .008f, .008f, 5, false);
    both(o.body, [&](Pen &k) {
      k.in = true;
      k.m.st = S(0x8a8d90, M_PLAIN, .8f);
      k.grid(cuts(-2.6f, .30f, .4f), lin(0, 1, 5), [&](float x, float h) {
        vec3 p = sh.G(clampf(sh.sX(x, x, h), 0, .97f), h * .97f);
        p.z -= .05f;
        return p;
      });
      k.m.bbox({-2.55f, .45f, .56f}, {.30f, 1.0f, .58f});
      k.m.bbox({-2.55f, .98f, .56f}, {.30f, 1.0f, .94f});
      k.in = false;
      k.m.st = S(0x08080a, M_PLAIN, .9f);
      auto ln = [&](float x) {
        k.grid({x - .0035f, x + .0035f}, lin(c.yb, 1.14f, 5), [&](float xx, float w) { return sh.side(xx, w, .0015f); });
        k.grid({x - .0035f, x + .0035f}, lin(0, .88f, 5), [&](float xx, float h) {
          float st_ = sh.sX(xx, xx, h);
          vec3 p = sh.G(st_, h);
          p.z += .0015f;
          return p;
        });
      };
      ln(.30f);
      ln(-.92f);
      k.m.st = S(0x2a2c2f, M_PLAIN, .6f);
      strip(k, -2.5f, .28f, 1.115f, .025f, .010f, S(0x2a2c2f, M_PLAIN, .6f));
      k.m.st = trim;
      k.m.roundBox({-.78f, 1.02f, .985f}, {.07f, .016f, .012f}, .008f);
    });
  }
  void truck() {
    const CarDef &c = sh.d;
    hasLid[0] = hasLid[1] = false;
    seatF = S(0x3a3c40, M_PLAIN, .6f);
    inner = S(0x6a6c6e, M_PLAIN, .8f);
    setHelm(.50f, .38f);
    o.helmTilt = 1.05f;
    o.helmR = .225f;
    Finish steel = S(0x1a1b1d, M_PLAIN, .8f), white = S(0xf6f4ee, M_CARPAINT, .5f);
    float w0 = .86f, w1 = 1.04f;
    fascia(o.body, false, 0, sh.uOf(3.05f), c.yF + .006f, {{0, .50f, 1.10f, 1.24f}, {.56f, sh.uOf(3.50f), w0, w1}}, paint);
    grille(0, .50f, 1.10f, 1.24f, 0, 4, trim);
    headlamp(.56f, sh.uOf(3.50f), w0, w1, .09f, {{.70f, .95f, .070f}}, sh.uOf(3.62f), sh.uOf(3.50f));
    bumper(false, .48f, c.yF, .55f, .58f, .68f, S(0xe4e2da, M_PLAIN, .5f), .02f);
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.hy = 0;
      k.grid(lin(0, 1, n(8)), {0, 1}, [&](float b, float v) {
        float t = b * sh.uOf(3.45f);
        vec2 r = sh.lip(t, sh.over(t));
        vec3 p{r.x, sh.sh(t), r.y}, q_ = sh.screen(false, clampf(r.y / sh.G(0, 0).z, 0, 1), 0);
        return lerp(p, q_, v);
      });
    });
    const Edge a = line(3.04f, 3.06f, .8f, 1.5f), b = line(1.52f, 1.52f);
    door(0, b, a, inner, 1.70f, 1.30f);
    o.pivot[VP_DOOR_FL] = {3.04f, 1.4f, -1.0f};
    o.pivot[VP_DOOR_FR] = {3.04f, 1.4f, 1.0f};
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      for (int e = 0; e < 2; e++)
        k.grid(
            e ? cuts(3.054f, 3.10f, .1f) : cuts(1.36f, 1.513f, .1f), rows(),
            [&](float x, float v) {
              float u = sh.uOf(x);
              return sh.tub(u, row(u, c.yb, v));
            },
            e ? 1 : 2);
      k.grid(cuts(0, .84f, .3f), {.62f, 1.0f, 1.48f}, [&](float t, float w) { return B(t, w); });
      k.grid(cuts(1.0f, .80f, .1f), {.80f, 1.1f, 1.48f}, [&](float t, float w) { return B(t, w); });
      k.m.st = steel;
      k.grid(cuts(c.axF + c.ra, 3.30f, .15f), {c.y0, c.yb}, [&](float x, float w) { return sh.side(x, w); });
      k.grid(cuts(1.36f, c.axF - c.ra, .15f), {c.y0, c.yb}, [&](float x, float w) { return sh.side(x, w); });
    });
    lipAndWell(o.body, false);
    glasshouse({{{0, .07f, 0}, {2, 1.56f, 1.56f}, 0}}, .84f, .90f, trim, trim, false);
    wipers(3.6f, .62f, 1.52f);
    {
      Pen k(&o.body);
      k.m.st = paint;
      Cuts U = cuts(-1, 1, hi ? .25f : 1, {-.55f, .55f}), V{0, .30f, .78f, 1};
      auto hole = [&](int i, int j) { return fabsf(U[i] + U[i + 1]) * .5f < .55f && j == 1; };
      k.grid(U, V, [&](float b_, float h) { return sh.screen(true, b_, h); }, 0, hole);
      Pen g(&o.pane[VP_GLASS_R]);
      g.m.st = pane;
      g.grid(U, V, [&](float b_, float h) { return sh.screen(true, b_, h); }, 0, [&](int i, int j) { return !hole(i, j); });
    }
    seats({s.seat}, 0);
    cockpit(3.44f, 1.36f, 1.60f, .92f, inner, .80f, false);
    mirrors(2.92f, 1.86f, trim, {.05f, .20f, .10f}, true);
    // chassis
    MB m(&o.body);
    m.st = steel;
    for (float z : {-.42f, .42f}) m.bbox({-3.68f, .70f, z - .045f}, {3.5f, .90f, z + .045f});
    for (float x : {-3.2f, -2.2f, -1.0f, .2f, 1.2f}) m.bbox({x - .05f, .74f, -.42f}, {x + .05f, .86f, .42f});
    if (hi) {
      m.cyl({s.axR, .44f, -.9f}, {s.axR, .44f, .9f}, .08f, .08f, 8);
      m.ball({s.axR, .44f, 0}, {.22f, .20f, .22f}, 10, 6);
      m.cyl({s.axF, .44f, -.9f}, {s.axF, .44f, .9f}, .06f, .06f, 8);
      m.cyl({s.axR, .5f, 0}, {1.9f, .66f, 0}, .05f, .05f, 8);
      m.st = S(0x2a2c2e, M_PLAIN, .6f);
      m.roundBox({2.6f, .72f, 0}, {.6f, .22f, .34f}, .05f);
      m.st = S(0xa8acb0, M_METAL, .3f, 0, .8f);
      m.cyl({.2f, .66f, -.82f}, {1.05f, .66f, -.82f}, .24f, .24f, 18);
      m.st = steel;
      m.roundBox({.55f, .66f, .82f}, {.35f, .2f, .2f}, .03f);
      for (float z : {-.95f, .95f}) {
        m.box({-3.02f, .55f, z}, {.008f, .32f, .22f});
        m.bbox({s.axR - .62f, .98f, z - .24f}, {s.axR + .62f, 1.0f, z + .24f});
      }
      m.cyl({1.25f, .55f, -.5f}, {1.25f, .55f, -1.0f}, .045f, .045f, 8);
    }
    // the box: panels, corner posts, roll-up door, lights
    const float x0 = -3.72f, x1 = 1.12f, y0 = 1.02f, y1 = 3.16f, z1 = 1.13f;
    m.st = white;
    for (float q_ : {-1.f, 1.f}) {
      Pen k(&o.body);
      k.m.st = white;
      k.hy = 2;
      k.grid(cuts(x0 + .05f, x1 - .05f, hi ? .25f : 1.2f), lin(y0 + .06f, y1 - .06f, hi ? 6 : 1),
             [&](float x, float y) { return vec3{x, y, q_ * (z1 - .012f)}; });
    }
    {
      Pen k(&o.body);
      k.hy = 0;
      k.m.st = white;
      k.grid(cuts(x0, x1, hi ? .3f : 1.2f), lin(-1, 1, n(8)), [&](float x, float b_) { return vec3{x, y1 - .012f + .012f * (1 - b_ * b_), b_ * z1}; });
      k.grid(lin(-1, 1, n(8)), lin(y0, y1, n(6)), [&](float b_, float y) { return vec3{x1, y, b_ * z1}; });
      k.m.st = S(0x5a4a38, M_WOOD, .9f);
      k.grid(cuts(x0, x1, hi ? .3f : 1.2f), lin(-1, 1, n(6)), [&](float x, float b_) { return vec3{x, y0, b_ * z1}; });
    }
    m.st = S(0xa8acb0, M_METAL, .35f, 0, .8f);
    for (float z : {-z1, z1}) {
      for (float x : {x0, x1}) m.roundBox({x, (y0 + y1) * .5f, z}, {.05f, (y1 - y0) * .5f, .04f}, .02f);
      m.roundBox({(x0 + x1) * .5f, y1 - .02f, z}, {(x1 - x0) * .5f, .045f, .035f}, .015f);
      m.roundBox({(x0 + x1) * .5f, y0 + .02f, z}, {(x1 - x0) * .5f, .06f, .035f}, .015f);
    }
    for (float x : {x0, x1}) m.roundBox({x, y1 - .03f, 0}, {.045f, .06f, z1}, .02f);
    {
      Mesh &d = o.part[VP_TRUNK];
      Pen k(&d);
      k.m.st = S(0xb8b6ae, M_CORRUGATE, .5f);
      k.m.quadUV({x0 - .01f, y0 + .06f, -z1 + .06f}, {x0 - .01f, y0 + .06f, z1 - .06f}, {x0 - .01f, y1 - .09f, z1 - .06f}, {x0 - .01f, y1 - .09f, -z1 + .06f},
                 {0, 0, 2.1f, 2.0f});
      if (hi) {
        k.m.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
        k.m.box({x0 - .025f, y0 + .14f, 0}, {.012f, .02f, .10f});
        flag(k.m, mTrans({x0 - .022f, 1.62f, .45f}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0})), .60f, .20f, CarSigns::truckRear);
      }
      o.pivot[VP_TRUNK] = {x0, y1, 0};
    }
    Mesh &rb = o.part[VP_BUMP_R];
    MB b_(&rb);
    b_.st = steel;
    b_.bbox({x0 - .02f, .46f, -1.0f}, {x0 + .05f, .56f, 1.0f});
    for (float z : {-.5f, .5f}) b_.bbox({x0, .5f, z - .03f}, {x0 + .05f, .95f, z + .03f});
    b_.st = S(0xc02a20, M_PLAIN, .4f);
    if (hi)
      for (int i = -4; i < 5; i += 2) b_.box({x0 - .023f, .51f, i * .2f}, {.002f, .03f, .1f});
    o.plateOn[1] = -1;
    o.plate[1] = mTrans({x0 - .02f, .72f, -.55f}) * mQuat(qbasis({0, 0, 1}, {0, 1, 0}));
    o.plate[0] = on(0, .63f, .024f);
    o.tail = {x0, .86f, .85f};
    for (float q_ : {-1.f, 1.f}) {
      m.st = steel;
      m.roundBox({x0 + .03f, .86f, q_ * .85f}, {.05f, .07f, .19f}, .015f);
      auto lens = [&](float z, float w_, unsigned c0, Mesh &lt, unsigned c1, float e) {
        m.st = S(c0, M_PLAIN, .1f);
        m.box({x0 - .024f, .86f, q_ * z}, {.004f, .05f, w_});
        MB l(&lt);
        l.st = S(c1, M_GLOW, .4f, e);
        l.box({x0 - .030f, .86f, q_ * z}, {.002f, .045f, w_ * .92f});
      };
      lens(.95f, .055f, 0x9a1016, o.lit[LT_TAIL], 0xa80f12, 0);
      lens(.95f, .055f, 0x9a1016, o.lit[LT_BRAKE], 0xff2214, .28f);
      lens(.83f, .05f, 0xc46a12, o.lit[q_ < 0 ? LT_IND_L : LT_IND_R], 0xff9a1e, .3f);
      lens(.72f, .045f, 0xc9ced0, o.lit[LT_REV], 0xf4f8ff, .25f);
      for (float x : {x0 - .055f, x1 + .055f}) {
        bool r = x < 0;
        m.st = S(r ? 0x9a1016 : 0xc46a12, M_PLAIN, .15f);
        m.box({x, y1 - .03f, q_ * .95f}, {.008f, .018f, .04f});
        MB l(&o.lit[LT_TAIL]);
        l.st = S(r ? 0xc01014 : 0xd87a14, M_GLOW, .4f, .02f);
        l.box({x + (r ? -.004f : .004f), y1 - .03f, q_ * .95f}, {.008f, .014f, .036f});
      }
    }
    {
      MB l(&o.lit[LT_TAIL]);
      for (float z : {-.35f, 0.f, .35f}) {
        vec3 p = sh.roof(.05f, z / .9f) + vec3{0, .02f, 0};
        m.st = S(0xc46a12, M_PLAIN, .15f);
        m.roundBox(p, {.035f, .02f, .05f}, .01f);
        l.st = S(0xd87a14, M_GLOW, .4f, .02f);
        l.roundBox(p, {.037f, .022f, .052f}, .01f);
      }
    }
  }
  void busSide(float q_, const std::vector<vec2> &gaps) {  // lower panels and windows of one side, leaving out the doors. q_ = 1 right
    const CarDef &c = sh.d;
    const float yW = 1.30f, h0 = .02f, h1 = .70f;
    Mesh t;
    Pen k(&t);
    k.hy = 1;
    auto solid = [&](float a, float b) {
      k.m.st = paint;
      k.grid(cols(a, b), hi ? Cuts{0, .2f, .4f, .6f, .8f, 1} : Cuts{0, .5f, 1}, [&](float x, float v) { return sh.side(x, lerp(low(x), yW, v)); });
    };
    std::vector<float> e{-5.44f};
    for (auto &g : gaps) {
      e.push_back(g.x);
      e.push_back(g.y);
    }
    e.push_back(5.30f);
    auto G = [&](float x, float h, float d) {
      vec3 p = sh.G(sh.sX(x, x, h), h);
      p.z -= d;
      return p;
    };
    for (size_t i = 0; i + 1 < e.size(); i += 2) {
      float a = e[i], b = e[i + 1];
      solid(a, b);
      k.m.st = paint;
      k.grid(cuts(a, b, step * 2), {0, h0}, [&](float x, float h) { return G(x, h, 0); });
      int m = std::max(1, (int)((b - a) / 1.45f + .5f));
      for (int j = 0; j < m; j++) {
        float x0 = lerp(a, b, (float)j / m), x1 = lerp(a, b, (j + 1.f) / m), pw = .045f;
        k.m.st = S(0x101214, M_PLAIN, .35f);
        if (!hi) {
          k.m.st = pane;
          k.grid({x0, x1}, {h0, h1}, [&](float x, float h) { return G(x, h, 0); });
          continue;
        }
        k.grid(
            {x0, x0 + pw, x1 - pw, x1}, {h0, h0 + .02f, h1 - .02f, h1}, [&](float x, float h) { return G(x, h, 0); }, 0,
            [](int i_, int j_) { return i_ == 1 && j_ == 1; });
        k.m.st = S(0x7a7e82, M_METAL, .4f, 0, .6f);
        k.grid({x0 + pw, x1 - pw}, {h1 - .19f, h1 - .175f}, [&](float x, float h) { return G(x, h, -.004f); });
        Mesh pt;
        Pen pk(&pt);
        pk.m.st = pane;
        pk.grid(lin(x0 + pw, x1 - pw, 3), lin(h0 + .02f, h1 - .02f, 3), [&](float x, float h) { return G(x, h, .008f); });
        addMesh(o.pane[q_ > 0 ? VP_GLASS_RT : VP_GLASS_L], pt, q_ < 0);
      }
    }
    k.m.st = paint;
    k.grid(cuts(-5.50f, 5.40f, hi ? .4f : 1.6f), hi ? Cuts{h1, .78f, .86f, .92f, .96f, 1} : Cuts{h1, .9f, 1}, [&](float x, float h) {
      float st = clampf(sh.sX(x, x, h), 0, 1);
      return sh.G(st, h);
    });
    k.m.st = S(0x1a4a9a, M_METAL, .3f, 0, 0);
    for (size_t i = 0; i + 1 < e.size(); i += 2) {
      k.grid(cuts(e[i], e[i + 1], .5f), {1.17f, 1.27f}, [&](float x, float w) { return sh.side(x, w, .003f); });
    }
    k.m.st = S(0x101214, M_PLAIN, .35f);
    k.grid(lin(5.30f, 5.50f, 2), lin(0, h1, 4), [&](float x, float h) {
      float st = clampf(sh.sX(x, x, h), 0, .999f);
      return sh.G(st, h);
    });
    k.m.st = paint;
    k.grid(lin(5.30f, 5.45f, 2), {0, .5f, 1}, [&](float x, float v) { return sh.side(x, lerp(c.yF, yW, v)); });
    k.grid(lin(-5.56f, -5.44f, 2), lin(0, h1, 4), [&](float x, float h) { return sh.G(clampf(sh.sX(x, x, h), 0, 1), h); });
    addMesh(o.body, t, q_ < 0);
  }
  void bus() {
    const CarDef &c = sh.d;
    hasLid[0] = hasLid[1] = false;
    const std::vector<vec2> doors{{-.62f, .62f}, {4.42f, 5.22f}};
    setHelm(.34f, .40f);
    o.helmTilt = 1.05f;
    o.helmR = .25f;
    inner = S(0x7a7e80, M_PLAIN, .8f);
    busSide(-1, {});
    busSide(1, doors);
    lipAndWell(o.body, false);
    lipAndWell(o.body, true);
    rocker(o.body, trim);
    // nose: windscreen, destination box, lamps, bumper with the bicycle rack folded up
    screen(false, o.body, o.pane[VP_GLASS_F], .0f, .03f, .02f, .30f);
    {
      MB m(&o.body);
      vec3 a = sh.screen(false, 0, .86f), b = sh.screen(false, 0, .94f);
      vec3 up = norm(b - a), nn = norm(cross(vec3{0, 0, -1}, up));
      if (nn.x < 0) nn = -nn;
      mat4 X = mTrans(a + nn * .012f) * mQuat(qbasis(cross(up, nn), up));
      m.X = X;
      m.st = S(0x060606, M_PLAIN, .2f);
      m.box({0, 0, 0}, {.86f, .16f, .008f});
      m.X = mat4();
      if (hi)
        for (int i = 0; i < 4; i++) flag(o.livery[i], X * mTrans({0, 0, .010f}), 1.62f, .23f, CarSigns::busDest[i % 3], .10f);
    }
    const float w0 = .82f, w1 = 1.0f;
    fascia(o.body, false, 0, sh.uOf(5.44f), c.yF + .006f, {{.72f, 1.10f, w0, w1}}, paint, false);
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.grid(lin(0, sh.uOf(5.42f), n(10)), {0, 1}, [&](float t, float v) {
        vec3 p = F(t, sh.sh(t) - c.rs), q_ = sh.screen(false, clampf(p.z / sh.G(0, 0).z, 0, 1), 0);
        return lerp(p, q_, v);
      });
    });
    headlamp(.72f, 1.10f, w0, w1, .08f, {{.80f, .91f, .065f}, {.95f, .91f, .065f}}, 1.03f, 1.10f);
    bumper(false, .32f, c.yF, 0, 0, 0, trim, .03f);
    bumper(true, .34f, c.yR, 0, 0, 0, trim, .03f);
    if (hi) {
      MB m(&o.part[VP_BUMP_F]);
      m.st = S(0x2a2c2e, M_METAL, .5f, 0, .3f);
      for (float y : {.62f, .82f, 1.02f}) m.tube({{5.76f, y, -.62f}, {5.76f, y, .62f}}, .014f, 6);
      for (float z : {-.62f, -.2f, .2f, .62f}) m.tube({{5.74f, .56f, z}, {5.76f, 1.04f, z}}, .014f, 6);
    }
    both(o.body, [&](Pen &k) {
      k.m.st = S(0x1a4a9a, M_METAL, .3f, 0, 0);
      k.grid(cuts(0, sh.L - sh.uOf(-5.44f), step * 1.6f), {1.17f, 1.27f}, [&](float t, float w) { return B(t, w, -.004f); });
    });
    // tail: panelled, with the engine grille and round lamps
    both(o.body, [&](Pen &k) {
      k.m.st = paint;
      k.grid(cuts(0, sh.L - sh.uOf(-5.44f), step * 1.6f), hi ? Cuts{c.yR + .004f, .95f, 1.12f, 1.28f} : Cuts{c.yR + .004f, 1.28f},
             [&](float t, float w) { return B(t, w); });
    });
    {
      Pen k(&o.body);
      k.m.st = paint;
      k.hy = 1;
      k.grid(lin(-1, 1, n(12)), lin(0, 1, n(8)), [&](float b, float h) { return sh.screen(true, b, h); });
      k.m.st = S(0x15181b, M_PLAIN, .5f);
      for (int i = 0; i < (hi ? 9 : 1); i++) {
        float h = hi ? .06f + i * .035f : .06f, hh = hi ? .026f : .30f;
        k.grid({-.62f, 0, .62f}, {h, h + hh}, [&](float b, float hq) {
          vec3 p = sh.screen(true, b, hq);
          p.x -= hi ? .004f + (hq > h ? .014f : 0) : .004f;
          return p;
        });
      }
    }
    for (float y : {.86f, 1.06f}) {
      float t = 1.02f;
      int cc = y < 1 ? 1 : 0;
      both(o.body, [&](Pen &k) {
        k.m.st = S(cc ? 0xc46a12 : 0x9a1016, M_PLAIN, .1f);
        k.turn(B(t, y, -.002f), {-1, 0, 0}, {{.075f, 0}, {.05f, .016f}, {.001f, .020f}}, n(16) + 4);
      });
      auto lit = [&](Mesh &a, Mesh &b, unsigned cl, float e) {
        pair(a, b, [&](Pen &k) {
          k.m.st = S(cl, M_GLOW, .5f, e);
          k.turn(B(t, y, -.010f), {-1, 0, 0}, {{.070f, 0}, {.05f, .016f}, {.001f, .020f}}, 12);
        });
      };
      if (cc)
        lit(o.lit[LT_IND_L], o.lit[LT_IND_R], 0xff9a1e, .3f);
      else {
        lit(o.lit[LT_TAIL], o.lit[LT_TAIL], 0xa80f12, 0);
        lit(o.lit[LT_BRAKE], o.lit[LT_BRAKE], 0xff2214, .28f);
      }
    }
    o.tail = B(1.0f, 1.06f);
    both(o.body, [&](Pen &k) {
      k.m.st = S(0xc9ced0, M_PLAIN, .1f);
      k.grid({.80f, .90f}, {.82f, .90f}, [&](float t, float w) { return B(t, w, -.004f); });
    });
    both(o.lit[LT_REV], [&](Pen &k) {
      k.m.st = S(0xf4f8ff, M_GLOW, .4f, .25f);
      k.grid({.80f, .90f}, {.82f, .90f}, [&](float t, float w) { return B(t, w, -.007f); });
    });
    {
      Pen r(&o.body);
      r.m.st = S(0xf2f2ee, M_CARPAINT, .5f);
      r.hy = 0;
      r.grid(cuts(0, 1, hi ? .04f : .2f), lin(-1, 1, n(12)), [&](float s_, float b) { return sh.roof(s_, b); });
      r.m.st = S(0xe4e4e0, M_PLAIN, .6f);
      r.m.roundBox({-3.6f, 3.09f, 0}, {1.3f, .10f, .72f}, .06f);
      if (hi) r.m.roundBox({2.6f, 3.07f, 0}, {.35f, .05f, .35f}, .03f);
    }
    // doors: pairs of glazed leaves
    for (int d = 0; d < 2; d++) {
      vec2 g = doors[1 - d];
      int part = d ? VP_DOOR_RR : VP_DOOR_FR, gi = d ? 3 : 1;
      Pen k(&o.part[part]);
      k.hy = 1;
      auto P = [&](float x, float y, float in_) {
        vec3 p;
        if (y < 1.30f)
          p = sh.side(x, y);
        else {
          float h = (y - 1.30f) / 1.62f;
          p = sh.G(sh.sX(x, x, h), h);
        }
        p.z -= in_;
        return p;
      };
      float xm = (g.x + g.y) * .5f;
      for (int e = 0; e < 2; e++) {
        float a = (e ? xm : g.x) + .008f, b = (e ? g.y : xm) - .008f;
        k.m.st = S(0x16181a, M_PLAIN, .4f);
        Cuts U{a, a + .05f, b - .05f, b}, V{.36f, .50f, 1.10f, 1.18f, 2.22f, 2.38f};
        auto hole = [](int i, int j) { return i == 1 && (j == 1 || j == 3); };
        k.grid(U, V, [&](float x, float y) { return P(x, y, .02f); }, 0, hi ? std::function<bool(int, int)>(hole) : nullptr);
        if (hi) {
          Pen w(&o.dpane[gi]);
          w.hy = 1;
          w.m.st = pane;
          w.grid(U, V, [&](float x, float y) { return P(x, y, .03f); }, 0, [&](int i, int j) { return !hole(i, j); });
          k.m.st = S(0xd8a81a, M_METAL, .3f, 0, .3f);
          vec3 p = P(b - .10f, 1.0f, .08f);
          k.m.cyl(p, p + vec3{0, .5f, 0}, .014f, .014f, 6);
        }
      }
      {
        Pen t(&o.body);
        t.hy = 1;
        t.m.st = paint;
        t.grid(cuts(g.x, g.y, .3f), {2.38f, 2.45f}, [&](float x, float y) { return P(x, y, 0); });
      }
      o.pivot[part] = {g.y, 1.3f, 1.2f};
    }
    mirrors(5.30f, 2.05f, trim, {.05f, .16f, .11f}, true);
    plates(.55f, .95f, -1);
    underside(.30f, 5.4f, -5.4f, 1.0f);
    busCabin();
    o.floorY = .78f;
    o.roofY = 2.9f;
  }
  void busCabin() {
    if (!hi) return;
    MB m(&o.body);
    const float fy = .44f, ry = .82f, xs = -1.55f;
    m.st = S(0x3a3e42, M_PLAIN, .8f);
    m.bbox({xs, fy - .06f, -1.2f}, {4.35f, fy, 1.2f});
    m.bbox({4.35f, fy - .06f, -.2f}, {5.35f, fy, 1.2f});
    m.bbox({-5.45f, .5f, -1.2f}, {xs, ry, 1.2f});
    m.st = S(0xd8b01a, M_PLAIN, .6f);
    m.box({xs + .005f, ry - .02f, 0}, {.006f, .02f, .4f});
    m.st = S(0x23262a, M_PLAIN, .7f);
    m.bbox({4.28f, .5f, -1.18f}, {5.40f, .78f, -.18f});
    for (float x : {4.15f, -2.90f})
      for (float q_ : {-1.f, 1.f}) m.roundBox({x, .80f, q_ * .70f}, {.66f, .36f, .22f}, .05f);
    Pen k(&o.body);
    k.in = true;
    k.m.st = S(0xd8d8d2, M_PLAIN, .8f);
    k.grid(cuts(0, 1, .1f), lin(-.97f, .97f, 8), [&](float s_, float b) {
      vec3 p = sh.roof(s_, b);
      p.y -= .06f;
      return p;
    });
    both(o.body, [&](Pen &h) {
      h.in = true;
      h.m.st = S(0xb8bcbc, M_PLAIN, .8f);
      h.grid(cols(-5.4f, 5.2f), {0, 1}, [&](float x, float v) {
        vec3 p = sh.side(x, lerp(std::max(.45f, low(x) + .03f), 1.28f, v));
        p.z -= .07f;
        if (x > 4.2f || fabsf(x) < .7f) p.z += .055f;
        return p;
      });
      h.m.st = S(0xe4e8e4, M_PLAIN, .4f);
      h.m.box({-.2f, 2.66f, .80f}, {4.9f, .02f, .06f});
    });
    both(o.lit[LT_ROOF], [&](Pen &h) {
      h.m.st = S(0xf0f6ee, M_GLOW, .4f, .25f);
      h.m.box({-.2f, 2.655f, .80f}, {4.9f, .02f, .062f});
    });
    Finish sf = S(0x2a4a8a, M_PLAIN, .55f), rail_ = S(0xc4a020, M_METAL, .3f, 0, .35f);
    auto pew = [&](float x, float y, float z, bool two) {
      m.st = sf;
      float w = two ? .43f : .22f;
      m.roundBox({x, y + .42f, z}, {.21f, .035f, w}, .03f);
      mat4 X = mTrans({x - .22f, y + .74f, z}) * mQuat(qaxis({0, 0, 1}, .16f));
      m.X = X;
      m.roundBox({0, 0, 0}, {.03f, .33f, w}, .025f);
      m.st = rail_;
      m.cyl({0, .34f, -w * .8f}, {0, .34f, w * .8f}, .014f, .014f, 6);
      m.X = mat4();
      m.st = S(0x4a4e52, M_METAL, .5f, 0, .5f);
      m.box({x, y + .2f, z}, {.03f, .2f, .03f});
    };
    for (float x = 3.0f; x > -1.4f; x -= .80f) {
      pew(x, fy, -.74f, true);
      if (x > 1.0f || x < -.9f) pew(x, fy, .74f, true);
    }
    for (float x : {-3.95f, -4.70f})
      for (float q_ : {-1.f, 1.f}) pew(x, ry, q_ * .74f, true);
    m.st = sf;
    m.roundBox({-5.2f, ry + .42f, 0}, {.2f, .05f, 1.1f}, .03f);
    m.roundBox({-5.38f, ry + .78f, 0}, {.05f, .36f, 1.1f}, .03f);
    m.st = rail_;
    for (float x : {3.4f, 1.8f, .7f, -.7f, -1.5f, -3.4f})
      for (float q_ : {-1.f, 1.f}) m.cyl({x, x < xs ? ry : fy, q_ * .32f}, {x, 2.85f, q_ * .36f}, .017f, .017f, 7, false);
    for (float q_ : {-1.f, 1.f}) m.cyl({-5.0f, 2.52f, q_ * .42f}, {3.9f, 2.52f, q_ * .42f}, .016f, .016f, 6, false);
    seat(o.body, {s.seat.x, s.seat.y, s.seat.z}, .24f, S(0x26282c, M_CLOTH, .8f), .18f, .36f);
    m.st = S(0x2e3236, M_PLAIN, .7f);
    m.roundBox({5.28f, 1.22f, s.seat.z + .05f}, {.12f, .18f, .46f}, .06f);
    flag(m, mTrans({5.155f, 1.32f, s.seat.z}) * mQuat(qbasis({0, 0, 1}, norm(vec3{.5f, 1, 0}))), .34f, .11f, CarSigns::dials, .06f);
    vec3 h = o.helm;
    m.cyl(h, {5.26f, 1.05f, h.z}, .035f, .045f, 8);
    m.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
    m.roundBox({4.95f, .92f, .02f}, {.13f, .45f, .12f}, .02f);
    m.st = S(0x4a5054, M_PLAIN, .6f);
    m.bbox({4.28f, .5f, -1.15f}, {4.31f, 1.9f, -.25f});
  }
  void extras(Mesh &d) {  // what else the outline shows from far away
    MB m(&d);
    if (kind == VK_CAB) {
      m.st = S(0xf4f0e0, M_PLAIN, .4f);
      vec3 p = sh.roof(.16f, 0);
      m.box(p + vec3{0, .08f, 0}, {.055f, .07f, .19f}, 4);
    }
    if (kind == VK_POLICE) {
      vec3 p = sh.roof(.34f, 0);
      m.st = S(0xb0141c, M_PLAIN, .1f);
      m.box(p + vec3{0, .1f, -.3f}, {.1f, .06f, .26f}, 4);
      m.st = S(0x1838b0, M_PLAIN, .1f);
      m.box(p + vec3{0, .1f, .3f}, {.1f, .06f, .26f}, 4);
    }
    if (kind == VK_TRUCK) {
      m.st = S(0xf6f4ee, M_CARPAINT, .5f);
      m.bbox({-3.72f, 1.02f, -1.13f}, {1.12f, 3.16f, 1.13f});
      m.st = S(0x1a1b1d, M_PLAIN, .8f);
      m.bbox({-3.6f, .7f, -.45f}, {1.4f, 1.02f, .45f});
      for (float z : {-.95f, .95f}) m.box({s.axR, .44f, z}, {.38f, .4f, .2f});
    }
  }
  // What sets two of a kind apart: signwriting, adverts, stripes. Drawn over the body, one of up to four per vehicle.
  void sheetSign(Mesh &d, float x0, float x1, float h0, float h1, vec4 uv, int lr) {  // a print on the upper side of a van
    MB m(&d);
    m.st = S(0xffffff, M_SIGN, .4f);
    auto P = [&](float a, float b) {
      float x = lerp(x0, x1, lr > 0 ? a : 1 - a), h = lerp(h0, h1, b);
      vec3 p = sh.G(sh.sX(x, x, h), h);
      return vec3{p.x, p.y, (p.z + .005f) * lr};
    };
    for (int j = 0; j < 4; j++)
      for (int i = 0; i < 6; i++) {
        float a = i / 6.f, b = j / 4.f;
        m.quadUV(P(a, b), P(a + 1 / 6.f, b), P(a + 1 / 6.f, b + .25f), P(a, b + .25f),
                 {lerp(uv.x, uv.z, a), lerp(uv.y, uv.w, b), lerp(uv.x, uv.z, a + 1 / 6.f), lerp(uv.y, uv.w, b + .25f)});
      }
  }
  float scoopY(float x, float z) const { return .075f * smooth(1.05f, 1.25f, x) * sqrtf(std::max(0.f, 1 - powf(fabsf(z / .24f), 4))); }
  void livery(int i) {
    Mesh &d = o.livery[i];
    if (kind == VK_VAN)
      for (int q_ : {1, -1}) sheetSign(d, -2.35f, .20f, .10f, .86f, CarSigns::van[i], q_);
    if (kind == VK_TRUCK)
      for (int q_ : {1, -1}) {
        MB m(&d);
        m.st = S(0xffffff, M_SIGN, .45f);
        const Cuts X = cuts(-3.67f, 1.07f, .25f), Y = lin(1.08f, 3.10f, 6);
        vec4 u = CarSigns::truck[i];
        auto T = [&](float x) {
          float a = (x + 3.67f) / 4.74f;
          return lerp(u.x, u.z, q_ > 0 ? a : 1 - a);
        };
        auto V = [&](float y) { return lerp(u.y, u.w, (y - 1.08f) / 2.02f); };
        for (size_t a = 0; a + 1 < X.size(); a++)
          for (int b = 0; b < 6; b++) {
            float x0 = q_ > 0 ? X[a] : X[a + 1], x1 = q_ > 0 ? X[a + 1] : X[a];
            m.quadUV({x0, Y[b], 1.124f * q_}, {x1, Y[b], 1.124f * q_}, {x1, Y[b + 1], 1.124f * q_}, {x0, Y[b + 1], 1.124f * q_},
                     {T(x0), V(Y[b]), T(x1), V(Y[b + 1])});
          }
      }  // same grid as the panel under it, so that both bend alike
    if (kind == VK_BUS) {
      decal(d, sh.uOf(-.35f), .82f, 2.9f, .60f, CarSigns::busAd[i], -1, 0, {1, 1, 1}, .008f, 8);
      decal(d, sh.uOf(2.08f), .82f, 2.6f, .56f, CarSigns::busAd[(i + 1) % 4], 1, 0, {1, 1, 1}, .008f, 8);
      for (int q_ : {1, -1}) decal(d, sh.uOf(-4.35f), 1.06f, .95f, .20f, CarSigns::busNum, q_, 0, {1, 1, 1}, .008f);
    }
    if (kind == VK_CAB && i < 3) {
      MB m(&d);
      vec3 p = sh.roof(.68f, 0);
      m.st = trim;
      for (float x : {-.34f, .34f}) m.box(p + vec3{x, .02f, 0}, {.03f, .03f, .30f});
      m.st = S(0xb8bcc0, M_METAL, .35f, 0, .7f);
      for (int q_ : {1, -1}) {
        auto P = [&](float x, float y) { return p + vec3{x, .035f + y, (.17f - .32f * y) * q_}; };
        if (q_ > 0)
          m.quad(P(-.50f, 0), P(.50f, 0), P(.50f, .31f), P(-.50f, .31f));
        else
          m.quad(P(.50f, 0), P(-.50f, 0), P(-.50f, .31f), P(.50f, .31f));
        for (float x : {-.50f, .50f}) m.quad(p + vec3{x, .035f, 0}, P(x, 0), P(x, .31f), p + vec3{x, .345f, 0});
      }
      m.box(p + vec3{0, .35f, 0}, {.50f, .006f, .075f});
      for (int q_ : {1, -1})
        flag(m, mTrans(p + vec3{0, .19f, .1225f * q_}) * mQuat(qbasis({(float)q_, 0, 0}, norm(vec3{0, 1, -.32f * q_}))), .93f, .27f, CarSigns::cabAd[i], .06f);
    }
    if (kind == VK_MUSCLE && i < 2)
      both(d, [&](Pen &k) {
        k.m.st = S(0xffffff, M_CARPAINT, .32f);
        const Cuts Z{.045f, .13f, .215f};
        k.hy = 0;
        k.grid(
            cuts(.93f, 2.40f, .08f), Z,
            [&](float x, float z) {
              vec3 p = sh.top(x, z);
              p.y += .0035f + (x > 1.045f && x < 1.715f ? scoopY(x, z) + .001f : 0);
              return p;
            },
            0,
            [&](int a, int) {
              float x = .93f + a * (1.47f / 18);
              return x < 1.715f && x + 1.47f / 18 > 1.715f;
            });
        k.grid(cuts(0, 1, .12f), Z, [&](float s_, float z) {
          vec3 p = sh.roof(s_, z / sh.G(s_, 1).z);
          p.y += .004f;
          return p;
        });
      });
  }
  void build() {
    switch (kind) {
      case VK_CAB:
        cab();
        break;
      case VK_SEDAN:
        sedan();
        break;
      case VK_COMPACT:
        compact();
        break;
      case VK_SPORT:
        sport();
        break;
      case VK_MUSCLE:
        muscle();
        break;
      case VK_SUV:
        suv();
        break;
      case VK_LIMO:
        limo();
        break;
      case VK_POLICE:
        police();
        break;
      case VK_VAN:
        van();
        break;
      case VK_TRUCK:
        truck();
        break;
      default:
        bus();
    }
    if (hi)
      for (int i = 0; i < 4; i++) livery(i);
  }
};

// ---- wheels ----
enum WheelStyle { WS_COVER, WS_POLICE, WS_FIVE, WS_MULTI, WS_AERO, WS_MUSCLE, WS_EXOTIC, WS_SIX, WS_TRUCK, WS_LIMO, WS_BUS, WS_N };
// Centred on the hub, outer face towards +z. lod 0 near, 1 middle, 2 near but spinning too fast to see the spokes.
static void buildWheel(Mesh &o, float R_, float W, int st, int lod) {
  static const float ra[WS_N] = {.60f, .60f, .64f, .66f, .60f, .60f, .70f, .62f, .56f, .60f, .60f};
  const float rr = R_ * ra[st], h = W * .5f;
  Pen k(&o);
  k.hy = 0;
  MB &m = k.m;
  const bool mid = lod == 1;
  const Finish alloy = S(0xb6bbc0, M_METAL, .26f, 0, .88f), chr = S(0xd2d6da, M_METAL, .12f, 0, .97f), dk = S(0x0b0c0d, M_PLAIN, .95f);
  m.st = S(0x18181a, M_RUBBER, .9f);
  static const vec2 full[] = {{0, -.86f},     {.35f, -1.02f}, {.86f, -.98f}, {.975f, -.86f}, {1, -.66f},    {1, -.36f}, {.955f, -.33f},
                              {.955f, -.27f}, {1, -.24f},     {1, .24f},     {.955f, .27f},  {.955f, .33f}, {1, .36f},  {1, .66f},
                              {.975f, .86f},  {.86f, .98f},   {.35f, 1.02f}, {.06f, .95f},   {0, .86f}},
                    few[] = {{0, -.86f}, {.9f, -.95f}, {1, -.6f}, {1, .6f}, {.9f, .95f}, {.3f, 1}, {0, .86f}};
  const vec2 *pr = mid ? few : full;
  int np = mid ? 7 : 19, seg = mid ? 14 : 44;
  std::vector<vec2> pv(pr, pr + np);
  auto tyre = [&](float a, float j) {
    int i = std::max(0, std::min(np - 2, (int)j));
    float f = j - i;
    vec2 p = pv[i] + (pv[i + 1] - pv[i]) * f;
    float r = lerp(rr, R_, p.x);
    if (!mid && fabsf(p.y) > .5f && fabsf(p.y) < .9f && p.x > .9f) r -= ((int)(a / TAU * seg + .5f) & 1) ? R_ * .018f : 0;
    return vec3{cosf(a) * r, sinf(a) * r, p.y * h};
  };
  Cuts V;
  for (int i = 0; i < np; i++) V.push_back((float)i);
  k.grid(lin(0, TAU, seg), V, tyre);
  if (st == WS_LIMO) {
    m.st = S(0xe6e4dc, M_PLAIN, .8f);
    k.turn({0, 0, 0}, {0, 0, 1}, {{lerp(rr, R_, .62f), h * 1.012f}, {lerp(rr, R_, .28f), h * 1.03f}}, seg);
  }
  if (st == WS_MUSCLE && !mid) {
    m.st = S(0xd8d6ce, M_PLAIN, .8f);
    for (int e = 0; e < 2; e++)
      for (int i = 0; i < 7; i++) {
        float a = e * PI + .7f + i * .15f, r = lerp(rr, R_, .55f);
        mat4 X = m.X;
        m.X = mTrans({cosf(a) * r, sinf(a) * r, h * 1.025f}) * mQuat(qaxis({0, 0, 1}, a));
        m.box({0, 0, 0}, {.013f, i % 3 == 1 ? .005f : .008f, .001f});
        if (i % 2) m.box({.009f, .003f, 0}, {.004f, .011f, .001f});
        m.X = X;
      }
  }
  auto turn = [&](Tab p, int s_) { k.turn({0, 0, 0}, {0, 0, 1}, p, s_); };
  Finish face = st == WS_POLICE                    ? S(0x1a1b1d, M_METAL, .5f, 0, .2f)
                : st == WS_TRUCK                   ? S(0xd8d8d2, M_PLAIN, .5f)
                : st == WS_LIMO || st == WS_MUSCLE ? chr
                                                   : alloy;
  if (mid) {
    bool sp = st == WS_FIVE || st == WS_EXOTIC || st == WS_SIX || st == WS_MUSCLE || st == WS_MULTI;
    m.st = face;
    turn({{rr, h * .86f}, {rr * .88f, h * .62f}, {rr * .30f, h * .62f}, {.0005f, h * .70f}}, 14);
    if (sp) {
      m.st = dk;
      int c = st == WS_SIX ? 6 : 5;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, w = .42f;
        vec3 a0{cosf(a - w) * rr * .84f, sinf(a - w) * rr * .84f, h * .66f}, a1{cosf(a + w) * rr * .84f, sinf(a + w) * rr * .84f, h * .66f},
            b{cosf(a) * rr * .36f, sinf(a) * rr * .36f, h * .66f};
        vec3 nz{0, 0, 1};
        uint32_t v = m.vert(a0, nz, {0, 0});
        m.vert(a1, nz, {0, 0});
        m.vert(b, nz, {0, 0});
        m.tri(v, v + 1, v + 2);
      }
    }
    return;
  }
  m.st = face;
  turn({{rr, h * .86f}, {rr + .004f, h * .92f}, {rr - .004f, h * .93f}, {rr - .014f, h * .84f}, {rr - .02f, h * .3f}, {rr - .02f, -h * .5f}}, 32);
  m.st = dk;
  turn({{rr - .02f, -h * .15f}, {.001f, -h * .15f}}, 16);
  auto spoke = [&](float a, float r0, float r1, float w0, float w1, float z0, float z1, float th, float bend = 0) {
    k.grid({0, .35f, .7f, 1}, {-1, -.62f, .62f, 1}, [&](float t, float c) {
      float r = lerp(r0, r1, t), w = lerp(w0, w1, t) * c, z = lerp(z0, z1, t * t) - (fabsf(c) > .63f ? th * (fabsf(c) - .62f) / .38f : 0);
      float b = a + bend * t;
      vec3 e{cosf(b), sinf(b), 0}, f{-sinf(b), cosf(b), 0};
      return e * r + f * w + vec3{0, 0, z};
    });
  };
  auto lugs = [&](int c, float r, float z, float s_) {
    m.st = chr;
    for (int i = 0; i < c; i++) {
      float a = TAU * (i + .5f) / c;
      vec3 p{cosf(a) * r, sinf(a) * r, z};
      m.cyl(p, p + vec3{0, 0, .014f}, s_, s_ * .8f, 6);
    }
  };
  auto hub = [&](float r, float z, Finish f) {
    m.st = f;
    turn({{r, z - .05f}, {r, z - .004f}, {r * .92f, z}, {r * .5f, z + .004f}, {.001f, z + .005f}}, 16);
  };
  auto rotor = [&] {
    m.st = S(0x8a8c8e, M_METAL, .35f, 0, .8f);
    turn({{rr * .80f, h * .02f}, {rr * .80f, h * .10f}, {rr * .35f, h * .10f}}, 24);
  };
  if (lod == 2) {
    m.st = S(face.col * .55f, face.mat, .5f, 0, face.param * .7f);
    turn({{rr - .016f, h * .55f}, {rr * .8f, h * .50f}, {rr * .34f, h * .52f}}, 24);
    hub(rr * .34f, h * .60f, face);
    return;
  }
  switch (st) {
    case WS_COVER:
      m.st = alloy;
      turn({{rr - .008f, h * .84f},
            {rr * .90f, h * .90f},
            {rr * .80f, h * .80f},
            {rr * .46f, h * .86f},
            {rr * .40f, h * .98f},
            {rr * .30f, h * 1.02f},
            {.001f, h * 1.04f}},
           32);
      m.st = S(0x2a2c2f, M_PLAIN, .7f);
      for (int i = 0; i < 16; i++) {
        float a = TAU * i / 16;
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, a));
        m.quad({rr * .52f, -.010f, h * .862f}, {rr * .74f, -.015f, h * .828f}, {rr * .74f, .015f, h * .828f}, {rr * .52f, .010f, h * .862f});
        m.X = X;
      }
      break;
    case WS_AERO:
      m.st = S(0x9ea4a9, M_METAL, .34f, 0, .7f);
      turn({{rr - .008f, h * .84f}, {rr * .92f, h * .92f}, {rr * .5f, h * .98f}, {.001f, h * 1.04f}}, 32);
      m.st = S(0x222427, M_PLAIN, .7f);
      for (int i = 0; i < 8; i++) {
        mat4 X = m.X;
        m.X = mQuat(qaxis({0, 0, 1}, TAU * i / 8));
        m.quad({rr * .42f, -.018f, h * .995f}, {rr * .86f, .012f, h * .942f}, {rr * .84f, .046f, h * .945f}, {rr * .44f, .004f, h * .995f});
        m.X = X;
      }
      break;
    case WS_POLICE:
    case WS_TRUCK:
    case WS_BUS: {
      bool big = st != WS_POLICE;
      float zc = big ? h * .20f : h * .62f;
      m.st = st == WS_BUS ? S(0xb8bcc0, M_METAL, .34f, 0, .8f) : face;
      turn({{rr - .018f, h * .55f}, {rr * .84f, big ? h * .10f : h * .42f}, {rr * .66f, zc}, {rr * .30f, zc}, {rr * .28f, zc + .01f}}, 32);
      m.st = dk;
      int c = big ? 8 : 10;
      for (int i = 0; i < c; i++) {
        float a = TAU * i / c, r = rr * .75f;
        vec3 p{cosf(a) * r, sinf(a) * r, (big ? h * .10f : h * .42f) * .5f + zc * .5f + .003f};
        m.cyl(p, p + vec3{0, 0, .003f}, rr * .075f, rr * .075f, 8);
      }
      if (big) {
        lugs(8, rr * .47f, zc, .013f);
        hub(rr * .26f, zc + .09f, S(st == WS_BUS ? 0x9aa0a4 : 0x5a3a2a, M_METAL, .4f, 0, .6f));
      } else {
        m.st = chr;
        turn({{rr * .46f, zc}, {rr * .42f, zc + .022f}, {rr * .25f, zc + .035f}, {.001f, zc + .038f}}, 20);
      }
      break;
    }
    case WS_FIVE:
    case WS_SIX:
      rotor();
      m.st = face;
      for (int i = 0; i < (st == WS_SIX ? 6 : 5); i++)
        spoke(TAU * i / (st == WS_SIX ? 6 : 5), rr * .18f, rr - .012f, rr * (st == WS_SIX ? .15f : .17f), rr * (st == WS_SIX ? .17f : .20f), h * .78f, h * .82f,
              .035f);
      lugs(5, rr * .30f, h * .76f, .011f);
      hub(rr * .20f, h * .84f, S(0x6d7276, M_METAL, .4f, 0, .7f));
      break;
    case WS_MULTI:
    case WS_LIMO:
      rotor();
      m.st = face;
      for (int i = 0; i < 14; i++) spoke(TAU * i / 14, rr * .22f, rr - .012f, rr * .05f, rr * .07f, h * .74f, h * .82f, .03f);
      hub(rr * .27f, h * .84f, face);
      break;
    case WS_MUSCLE:
      rotor();
      m.st = S(0x55595d, M_METAL, .4f, 0, .6f);
      for (int i = 0; i < 5; i++) spoke(TAU * i / 5, rr * .16f, rr * .86f, rr * .12f, rr * .21f, h * .56f, h * .38f, .04f);
      lugs(5, rr * .27f, h * .54f, .012f);
      hub(rr * .17f, h * .70f, chr);
      break;
    case WS_EXOTIC:
      rotor();
      m.st = S(0x9a9ea3, M_METAL, .22f, 0, .92f);
      for (int i = 0; i < 10; i++)
        spoke(TAU * (i / 2) / 5 + (i & 1 ? .17f : -.17f), rr * .20f, rr - .010f, rr * .055f, rr * .065f, h * .52f, h * .84f, .03f, i & 1 ? .06f : -.06f);
      lugs(5, rr * .24f, h * .52f, .010f);
      hub(rr * .15f, h * .60f, S(0x1c1d20, M_METAL, .3f, 0, .5f));
      break;
    default:
      break;
  }
}

struct CarArt {
  static const int CREW = 7;  // seated stand-ins: six civilians and a police officer
  struct Lod {
    GpuMesh whole, glass, body, part[VP_N], pane[VP_N], dpane[4];
  };  // whole and glass: everything in one piece, for cars that are still in one piece
  struct Husk {
    GpuMesh body, guts, wheel, part[VP_N];
  } husk[VK_N];  // burnt out: bare, rusting metal and ash
  Lod lod[VK_N][2];
  GpuMesh far[VK_N], mids[VK_N], guts[VK_N], lit[VK_N][LT_N], wheel[VK_N][3][3], helm, plate[CarSigns::PLATES], livery[VK_N][4], crack[VK_N][8], shard[VK_N][8],
      sitter[2][CREW], crew;
  Mesh shape[VK_N];  // mids: the middle version with glass and wheels baked in, one draw per car. sitter[0] holds a steering wheel, [1] rides along; crack,
                     // shard: windscreen, rear, left, right, then the four door windows
  vec3 pivot[VK_N][VP_N], mid[VK_N][VP_N],
      size[VK_N][VP_N];  // hinge, middle and half size of every part, in body axes. A flying piece (DebS) is drawn around its middle
  struct Info {
    vec3 helm, head, tail;
    float helmR, helmTilt, floorY, roofY;
    mat4 plate[2];
    int plateOn[2];
  } info[VK_N];
  int wheels[VK_N] = {};  // wheels: how many designs a kind comes with
  static void wheelsFor(int k, std::vector<int> &w) {
    static const std::vector<int> t[] = {{WS_COVER, WS_POLICE},
                                         {WS_FIVE, WS_AERO, WS_MULTI},
                                         {WS_AERO, WS_FIVE, WS_MULTI},
                                         {WS_EXOTIC, WS_FIVE},
                                         {WS_MUSCLE, WS_FIVE},
                                         {WS_SIX, WS_FIVE},
                                         {WS_LIMO},
                                         {WS_POLICE},
                                         {WS_POLICE, WS_COVER},
                                         {WS_TRUCK},
                                         {WS_BUS}};
    w = t[k];
  }
  void init() {
    struct Out {
      Mesh far;
      CarModel m[2];
      Mesh w[3][3];
    };
    std::vector<Out> out(VK_SPORTBIKE);
    World::parallel(VK_SPORTBIKE, [&](int k) {
      Out &q = out[k];
      CarDef d = CarBuild::defOf(k);
      for (int l = 0; l < 2; l++) {
        CarBuild b(k, l, d, q.m[l]);
        b.build();
      }
      CarModel f;
      CarBuild(k, 1, d, f).silhouette(q.far);
      std::vector<int> ws;
      wheelsFor(k, ws);
      for (size_t i = 0; i < ws.size(); i++)
        for (int l = 0; l < 3; l++) buildWheel(q.w[i][l], VEH[k].wheelR, VEH[k].wheelW, ws[i], l);
    });
    for (int k = 0; k < VK_SPORTBIKE; k++) {
      Out &q = out[k];
      for (int l = 0; l < 2; l++) {
        CarModel &m = q.m[l];
        m.body = road(m.body, VEH[k].wheelR);
        for (auto &a : m.part) a = road(a, VEH[k].wheelR);
        Lod &g = lod[k][l];
        Mesh w = m.body, p;
        g.body.upload(m.body);
        for (int i = 0; i < VP_N; i++) {
          if (!m.part[i].i.empty()) {
            g.part[i].upload(m.part[i]);
            addMesh(w, m.part[i]);
          }
          if (!m.pane[i].i.empty()) {
            g.pane[i].upload(m.pane[i]);
            addMesh(p, m.pane[i]);
          }
        }
        for (int i = 0; i < 4; i++)
          if (!m.dpane[i].i.empty()) {
            g.dpane[i].upload(m.dpane[i]);
            addMesh(p, m.dpane[i]);
          }
        g.whole.upload(w);
        if (!p.i.empty()) g.glass.upload(p);
        if (l) {
          addMesh(w, p);
          for (int i = 0; i < 4; i++) {
            Mesh t = q.w[0][1];
            vec3 h = hub(k, i, SUSP_REST);
            for (auto &v : t.v) {
              if (!(i & 1)) {
                v.p.x = -v.p.x;
                v.p.z = -v.p.z;
                v.n.x = -v.n.x;
                v.n.z = -v.n.z;
              }
              v.p += h;
            }
            addMesh(w, t);
          }
          mids[k].upload(w);
        }
      }
      CarModel &m = q.m[0];
      husk[k].body.upload(burnt(m.body));
      husk[k].wheel.upload(burnt(q.w[0][1]));
      if (!m.guts.i.empty()) husk[k].guts.upload(burnt(m.guts));
      for (int i = 0; i < VP_N; i++)
        if (!m.part[i].i.empty()) husk[k].part[i].upload(burnt(m.part[i]));
      for (int i = 0; i < LT_N; i++)
        if (!m.lit[i].i.empty()) lit[k][i].upload(m.lit[i]);
      if (!m.guts.i.empty()) guts[k].upload(m.guts);
      far[k].upload(q.far);
      shape[k] = q.far;
      std::vector<int> ws;
      wheelsFor(k, ws);
      wheels[k] = (int)ws.size();
      for (size_t i = 0; i < ws.size(); i++)
        for (int l = 0; l < 3; l++) wheel[k][i][l].upload(q.w[i][l]);
      for (int i = 0; i < VP_N; i++) {
        const Mesh &a = m.part[i].v.empty() ? m.pane[i] : m.part[i];
        vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (auto &v : a.v) {
          lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
          hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
        }
        if (i >= VP_WHEEL_FL && i <= VP_WHEEL_RR) {
          const VehSpec &s = VEH[k];
          int c = i - VP_WHEEL_FL;
          vec3 h{c < 2 ? s.axF : s.axR, s.wheelR, c & 1 ? s.track : -s.track};
          lo = h - vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
          hi = h + vec3{s.wheelR, s.wheelR, s.wheelW * .5f};
        }
        if (lo.x > hi.x) lo = hi = {0, VEH[k].cy, 0};
        mid[k][i] = (lo + hi) * .5f;
        size[k][i] = (hi - lo) * .5f;
        pivot[k][i] = len(m.pivot[i]) > 0 ? m.pivot[i] : mid[k][i];
      }
      for (int i = 0; i < 4; i++)
        if (!m.livery[i].i.empty()) livery[k][i].upload(m.livery[i]);
      for (int i = 0; i < 8; i++) {
        const Mesh &a = i < 4 ? m.pane[VP_GLASS_F + i] : m.dpane[i - 4];
        if (!a.i.empty()) {
          crack[k][i].upload(printed(a, i < 2, CarSigns::crack));
          shard[k][i].upload(printed(a, i < 2, CarSigns::shard));
        }
      }
      info[k] = {m.helm, m.head, m.tail, m.helmR, m.helmTilt, m.floorY, m.roofY, {m.plate[0], m.plate[1]}, {m.plateOn[0], m.plateOn[1]}};
    }
    {
      Mesh m;
      MB b(&m);
      b.st = S(0x131415, M_PLAIN, .55f);
      std::vector<vec3> r;
      const int N = 26;
      uint32_t v0 = 0;
      for (int i = 0; i <= N; i++)
        for (int j = 0; j <= 7; j++) {
          float a = TAU * i / N, c = TAU * j / 7;
          vec3 e{0, cosf(a), sinf(a)}, n = e * cosf(c) + vec3{sinf(c), 0, 0};
          uint32_t k = b.vert(e + n * .075f, n, {0, 0});
          if (!i && !j) v0 = k;
        }
      for (int i = 0; i < N; i++)
        for (int j = 0; j < 7; j++) {
          uint32_t k = v0 + i * 8 + j;
          b.tri(k, k + 1, k + 9);
          b.tri(k, k + 9, k + 8);
        }
      b.roundBox({.10f, 0, 0}, {.10f, .30f, .36f}, .08f);
      for (float a : {.25f, PI - .25f, -PI / 2}) {
        vec3 e{0, sinf(a), cosf(a)};
        b.cyl(vec3{.06f, 0, 0} + e * .25f, e * .98f, .09f, .06f, 7, false);
      }
      helm.upload(m);
    }
    for (int c = 0; c < CREW; c++)
      for (int e = 0; e < 2; e++) {
        Mesh m;
        MB b(&m);
        drawPerson(b, sit(info[VK_CAB], VEH[VK_CAB].seat, 0, e), crewLook(c * 31 + 5, c == CREW - 1 ? DR_COP : DR_CIVIL), 2);
        for (auto &v : m.v) v.p -= VEH[VK_CAB].seat;
        sitter[e][c].upload(m);
      }
    for (int i = 0; i < CarSigns::PLATES; i++) {
      Mesh m;
      MB b(&m);
      b.st = S(0x8a8e92, M_METAL, .4f, 0, .7f);
      b.box({0, 0, -.002f}, {.156f, .079f, .002f});
      CarBuild::flag(b, mTrans({0, 0, .0015f}), .305f, .152f, CarSigns::plate[i], .01f);
      plate[i].upload(m);
    }
  }
  static Mesh printed(Mesh a, bool across, vec4 uv) {  // a pane as a carrier for printed cracks
    vec3 lo = a.v[0].p, hi = lo;
    for (auto &v : a.v) {
      lo = {std::min(lo.x, v.p.x), std::min(lo.y, v.p.y), std::min(lo.z, v.p.z)};
      hi = {std::max(hi.x, v.p.x), std::max(hi.y, v.p.y), std::max(hi.z, v.p.z)};
    }
    for (auto &v : a.v) {
      float u = across ? (v.p.z - lo.z) / (hi.z - lo.z) : (v.p.x - lo.x) / (hi.x - lo.x);
      v.uv = {lerp(uv.x, uv.z, clampf(u, .004f, .996f)), lerp(uv.y, uv.w, clampf((v.p.y - lo.y) / (hi.y - lo.y), .004f, .996f))};
      v.p += v.n * .003f;
      v.m[0] = M_SIGN;
      v.m[1] = MB::b8(.2f);
      v.m[2] = v.m[3] = 0;
      v.c[0] = v.c[1] = v.c[2] = 255;
    }
    return a;
  }
  static Mesh burnt(Mesh a) {
    for (auto &v : a.v) {
      vec3 q = v.p * 2.3f;
      float f = sat(.5f + .5f * sinf(q.x * 1.7f + sinf(q.y * 3.1f + q.z)) * sinf(q.z * 2.3f + q.y * 1.3f));
      vec3 c = lerp(vec3{.045f, .040f, .038f}, v.m[0] == M_CARPAINT ? vec3{.27f, .16f, .10f} : vec3{.10f, .085f, .075f}, f * f);
      v.c[0] = MB::b8(c.x);
      v.c[1] = MB::b8(c.y);
      v.c[2] = MB::b8(c.z);
      v.m[0] = M_PLAIN;
      v.m[1] = MB::b8(.92f);
      v.m[2] = v.m[3] = 0;
    }
    return a;
  }
  static Mesh road(Mesh a, float r) {
    for (auto &v : a.v)
      if (v.m[0] == M_CARPAINT) {
        float k = smooth(r * 1.7f, r * .5f, v.p.y);
        for (int i = 0; i < 3; i++) v.c[i] = MB::b8(v.c[i] / 255.f * lerp(1.f, i == 0 ? .74f : i == 1 ? .69f : .62f, k));
      }
    return a;
  }  // grime thrown up along the sills
  // Joints of someone sitting in a car, in body axes. steer: angle of the steering wheel; ride: a passenger, hands in the lap.
  static Skel sit(const Info &f, vec3 hip, float steer, bool ride) {
    float rec = .30f;
    while (rec < .54f && hip.y + .36f * cosf(rec) + .45f > f.roofY) rec += .04f;
    hip.y = std::min(hip.y, f.roofY - .36f * cosf(rec) - .45f);
    BodyIn b;
    b.up = norm(vec3{-.25f, 1, 0});
    b.hipR = b.shR = {0, 0, 1};
    b.spine = {-sinf(rec), cosf(rec), 0};
    if (!ride)
      for (int i = 0; i < 4; i++) {
        const vec3 rim = f.helm + vec3{sinf(f.helmTilt) * .32f * f.helmR - .03f, cosf(f.helmTilt) * .32f * f.helmR, f.helmR},
                   sh = hip + b.spine * .36f + norm(b.spine + b.up * .5f) * .085f + vec3{0, 0, .185f};
        hip.x += clampf(len(rim - sh) - .49f, 0, .08f);
      }
    b.pelvis = hip;  // near enough to hold the wheel
    b.look = norm(vec3{1, -.06f, ride ? .3f : 0});
    float fx = ride ? hip.x + .52f : f.helm.x + .20f, fy = ride ? hip.y - .30f : f.floorY + ANKLE + .02f;
    vec3 e1{sinf(f.helmTilt), cosf(f.helmTilt), 0}, ax{cosf(f.helmTilt), -sinf(f.helmTilt), 0};
    for (int q = 0; q < 2; q++) {
      float o = q ? 1.f : -1.f;
      vec3 an{fx - (q ? 0 : .04f), fy, hip.z + o * .12f};
      (q ? b.anR : b.anL) = an;
      (q ? b.toeR : b.toeL) = an + norm(vec3{1, .25f, o * .15f}) * .15f;
      (q ? b.upR : b.upL) = norm(vec3{-.25f, 1, 0});
      (q ? b.kneeR : b.kneeL) = {.35f, 1, o * .22f};
      float a = o * 1.25f + clampf(steer, -.7f, .7f);
      vec3 h = ride ? hip + vec3{.26f, .11f, o * .08f} : f.helm + (e1 * cosf(a) + vec3{0, 0, sinf(a)}) * f.helmR - ax * .035f;
      (q ? b.haR : b.haL) = h;
      (q ? b.pmR : b.pmL) = ride ? vec3{0, -.07f, 0} : ax * .108f;
      (q ? b.elbR : b.elbL) = {-.3f, -1, o * .7f};
    }
    return solveBody(b);
  }
  static Look crewLook(uint32_t gen, int driver) {  // who drives this one: nothing that would not fit under a roof
    Rng r(gen * 7 + 3);
    Look l = randomLook(r);
    l.bag = l.hold = 0;
    l.skirt = false;
    if (l.topT == 3) l.topT = 2;
    if (l.hatT > 2) l.hatT = 0;
    if (driver == DR_PLAYER) return skaterLook();
    if (driver == DR_COP) {
      l.fem = false;
      l.topT = 0;
      l.longS = true;
      l.top = l.top2 = rgb(0x16203a);
      l.pants = rgb(0x12182c);
      l.hatT = 2;
      l.hat = rgb(0x10182e);
      l.phones = l.open = l.stripes = l.capBack = false;
      l.hairT = 0;
      l.baggy = 1.1f;
      l.belly *= .5f;
      l.shoe = rgb(0x121214);
      l.shoeT = 1;
    } else if (driver == DR_GANG) {
      l.topT = 1;
      l.top = rgb(0x1a1a1e);
      l.hatT = 1;
      l.hat = rgb(0x121214);
      l.glasses = true;
    }
    return l;
  }
  // Where a wheel hangs: its hub in body axes.
  static vec3 hub(int k, int i, float susp) { return wheelHub(k, i, susp, nullptr); }
};
static CarArt carArt;
// Joints of a car's driver in the world, from the snapshot alone.
static Skel driverSkel(const VehS &o) {
  Skel k = CarArt::sit(carArt.info[o.kind], VEH[o.kind].seat, o.steer * 3, false);
  vec3 push{0, 0, 0};
  if (o.dent >= 0) push = latticeAt(VEH[o.kind], gDents.d[o.dent].d, VEH[o.kind].seat);
  for (auto &j : k.j) j = o.p + qrot(o.q, j + push);
  return k;
}

struct Snap;
struct Garage {
  Vehicle v[VEH_MAX];
  Rng r{808};
  uint32_t gens = 0;
  void init() {
    gDents.init();
    for (int i = 0; i < VEH_MAX; i++) v[i].id = i;
    carArt.init();
  }
  int spawn(int kind, vec3 p, float yaw, VehMode m = VM_PARKED, vec3 col = {-1, 0, 0}) {  // returns the index, or -1 when the pool is full
    for (int i = 0; i < VEH_MAX; i++)
      if (!v[i].on) {
        Vehicle n;
        n.on = true;
        n.id = i;
        n.kind = kind;
        n.gen = ++gens;
        n.p = p;
        n.q = qaxis({0, 1, 0}, -yaw);
        n.mode = m;
        n.col = col.x < 0 ? paintFor(kind) : col;
        n.engine = m != VM_PARKED;
        v[i] = n;
        return i;
      }
    return -1;
  }
  void remove(int i) {
    if (i >= 0) v[i].on = false;
  }
  vec3 paintFor(int kind) {
    static const unsigned c[] = {0x23402f, 0xa9aeb2, 0x1b2436, 0xd8d6cc, 0x15161a, 0x7a1f24, 0x3c5a7a, 0x8a7a5a, 0x4a2a4a, 0x2a5a6a},
                          hot[] = {0xd8201a, 0xf2b01a, 0x1a4fd8, 0x101214, 0xf0f0ec, 0xf0641a, 0x1a9a4a};
    if (kind == VK_CAB) return rgb(0xf2b21a);
    if (kind == VK_POLICE || kind == VK_BUS) return rgb(0xeef0f2);
    if (kind == VK_LIMO) return rgb(0x0c0d10);
    if (kind == VK_SPORT || kind == VK_MUSCLE || kind >= VK_SPORTBIKE) return rgb(hot[r.i(7)]);
    return rgb(c[r.i(10)]);
  }
  int nearest(vec3 p, float maxD, const std::function<bool(const Vehicle &)> &ok = nullptr) const {  // by the distance to the body box
    int b = -1;
    float bd = maxD;
    for (auto &c : v)
      if (c.on && (!ok || ok(c))) {
        vec3 l = c.local(p), h = c.s().half;
        float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
        if (d < bd) {
          bd = d;
          b = c.id;
        }
      }
    return b;
  }
  void step(float dt);
  void write(Snap &s) const;
  void solve(float dt);
  void people(float dt);
  void explode(int i, int by = -1);
  void hurt(int i, vec3 p, vec3 dir, float amount, int by = -1);
  void draw(const Snap &s, const View &v);  // below, once Snap is known
};
static Garage cars;
// ---- one instant of the world ------------------------------------------------
// Everything that moves is written into a Snap each tick. The live view and the replay both draw from interpolated Snaps, so a replay shows exactly what
// happened.

static const int NPC_N = 72, NPC_ALL = NPC_N + 26, BIRD_N = 20,
                 FAR_N = 320;  // people from NPC_N to NPC_ALL belong to the police module: officers and gangsters
enum SnapFlag {
  SNF_GROUND = 1,
  SNF_GRIND = 2,
  SNF_METAL = 4,
  SNF_WET = 8,
  SNF_BAIL = 16,
  SNF_MANUAL = 32,
  SNF_LAND = 64,
  SNF_BRAKE = 128,
  SNF_BOARD = 256,
  SNF_HIDE = 512
};  // BOARD: draw the skateboard. HIDE: the player is inside something closed
enum PMode {
  PM_FOOT,
  PM_BOARD,
  PM_CAR,
  PM_BIKE,
  PM_RAGDOLL,
  PM_SWIM,
  PM_ENTER
};  // PM_BIKE: motorcycles and bicycles. PM_ENTER: climbing in or out, nobody steers
struct NpcS {
  vec3 p;
  float yaw = 0, phase = 0, speed = 0, react = 0, cheer = 0, phone = 0, talk = 0, clap = 0, gaze = 0;
  int16_t id = -1, pose = 0;
  float a = 0, b = 0;
  int16_t look = -1;
  int8_t hold = 0, kit = 0;
  vec3 pet;
  float petYaw = 0, petPh = 0;
  int16_t item = 0;
};  // id: which person (stable while they exist), -1 empty. pose: PoseKind, a and b its parameters. look: index into gWardrobe. hold, kit: what the hands do
    // and carry (HD_ and KT_ in 50c_hands.inc). pet: the dog on the leash
struct FarS {
  int16_t link = -1, look = 0, id = 0;
  int8_t lat = 0;
  uint8_t kit = 0;
  float s = 0;
};  // somebody too far off to matter: s metres along a link of life.net, lat sixteenths of a metre to the right. kit: KT_ and FG_ bits in 50h_far.inc
struct BirdS {
  vec3 p;
  float yaw = 0, flap = 0, fly = 0, peck = 0;
};
struct RagS {
  int16_t npc = -1;
  Skel k;
};                                                 // a limp body: npc is the slot in Snap::npc it belongs to
static const int RAG_N = 10, RAG_ALL = RAG_N + 6;  // the last ones are the police module's too
struct LawS {
  vec3 p, beam;
  quat q;
  float rotor = 0;
  bool heli = false;
  int16_t armour[6] = {-1, -1, -1, -1, -1, -1};
  struct Strip {
    vec3 p;
    float yaw = 0, half = 0;
  } strip[4];
};  // the police helicopter and where its light falls, vehicles with police livery bolted on, and spike strips (half 0: none)
enum PoseKind {
  PK_NONE,
  PK_RAGDOLL,
  PK_COWER,
  PK_RUN,
  PK_AIM,
  PK_PUNCH,
  PK_SIT,
  PK_DRIVE,
  PK_HANDSUP,
  PK_FALLEN,
  PK_ENTER
};  // NpcS::pose. RAGDOLL: a = index into Snap::rag
struct Snap {
  float t = 0, hour = 17;
  Skel sk;
  vec3 boardP;
  quat boardQ;
  vec3 pos, vel, up{0, 1, 0};
  float heading = 0, shake = 0;
  int flags = 0, mode = PM_BOARD, veh = -1, item = 0;
  vec3 aim;  // item: what is in the player's hand (a Weapon), + 16 while the muzzle flashes; aim: where he points a gun, 0 when he does not
  NpcS npc[NPC_ALL];
  BirdS bird[BIRD_N];
  VehS veh_[VEH_MAX];
  DebS deb[DEB_N];
  RagS rag[RAG_ALL];
  FarS far[FAR_N];
  LawS law;
};
static float lerpAng(float a, float b, float t) { return a + wrapPi(b - a) * t; }
static void mixSnap(Snap &o, const Snap &a, const Snap &b, float t) {
  const Snap &n = t < .5f ? a : b;
  float jump = len(a.pos - b.pos) > 6 ? 1.f : t;
  o.t = lerp(a.t, b.t, t);
  o.hour = n.hour;
  for (int i = 0; i < J_N; i++) o.sk.j[i] = lerp(a.sk.j[i], b.sk.j[i], jump);
  o.boardP = lerp(a.boardP, b.boardP, jump);
  o.boardQ = qlerp(a.boardQ, b.boardQ, t);
  o.pos = lerp(a.pos, b.pos, jump);
  o.vel = lerp(a.vel, b.vel, t);
  o.up = norm(lerp(a.up, b.up, t));
  o.heading = lerpAng(a.heading, b.heading, t);
  o.shake = lerp(a.shake, b.shake, t);
  o.flags = n.flags;
  o.mode = n.mode;
  o.veh = n.veh;
  o.item = n.item;
  o.aim = lerp(a.aim, b.aim, t);
  for (int i = 0; i < NPC_ALL; i++) {
    const NpcS &x = a.npc[i], &y = b.npc[i];
    NpcS &z = o.npc[i];
    float k = x.id != y.id || len(x.p - y.p) > 2 ? 1 : t;
    z = y;
    if (k < 1) {
      z.p = lerp(x.p, y.p, k);
      z.yaw = lerpAng(x.yaw, y.yaw, k);
      z.phase = lerp(x.phase, y.phase, k);
      z.speed = lerp(x.speed, y.speed, k);
      z.react = lerp(x.react, y.react, k);
      z.cheer = lerp(x.cheer, y.cheer, k);
      z.phone = lerp(x.phone, y.phone, k);
      z.talk = lerp(x.talk, y.talk, k);
      z.clap = lerp(x.clap, y.clap, k);
      z.gaze = lerp(x.gaze, y.gaze, k);
      z.a = lerp(x.a, y.a, k);
      z.b = lerp(x.b, y.b, k);
      z.pet = lerp(x.pet, y.pet, k);
      z.petYaw = lerpAng(x.petYaw, y.petYaw, k);
      z.petPh = lerp(x.petPh, y.petPh, k);
    }
  }
  for (int i = 0; i < FAR_N; i++) {
    const FarS &x = a.far[i], &y = b.far[i];
    o.far[i] = y;
    if (x.link == y.link && x.id == y.id && fabsf(x.s - y.s) < 2) o.far[i].s = lerp(x.s, y.s, t);
  }
  for (int i = 0; i < BIRD_N; i++) {
    const BirdS &x = a.bird[i], &y = b.bird[i];
    float k = len(x.p - y.p) > 3 ? 1 : t;
    o.bird[i] = {lerp(x.p, y.p, k), lerpAng(x.yaw, y.yaw, k), lerp(x.flap, y.flap, k), lerp(x.fly, y.fly, k), lerp(x.peck, y.peck, k)};
  }
  for (int i = 0; i < VEH_MAX; i++) {
    const VehS &x = a.veh_[i], &y = b.veh_[i];
    VehS &z = o.veh_[i];
    z = t < .5f && x.kind >= 0 ? x : y;
    if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || len(x.p - y.p) > 4) continue;
    z.p = lerp(x.p, y.p, t);
    z.q = qlerp(x.q, y.q, t);
    z.steer = lerp(x.steer, y.steer, t);
    z.spinF = lerp(x.spinF, y.spinF, t);
    z.spinR = lerp(x.spinR, y.spinR, t);
    for (int k = 0; k < 4; k++) z.susp[k] = lerp(x.susp[k], y.susp[k], t);
    z.lean = lerp(x.lean, y.lean, t);
    for (int k = 0; k < 10; k++) z.ex[k] = lerp(x.ex[k], y.ex[k], t);
    z.rpm = lerp(x.rpm, y.rpm, t);
    z.burn = lerp(x.burn, y.burn, t);
  }
  for (int i = 0; i < DEB_N; i++) {
    const DebS &x = a.deb[i], &y = b.deb[i];
    o.deb[i] = y;
    if (x.mesh == y.mesh && len(x.p - y.p) < 3) {
      o.deb[i].p = lerp(x.p, y.p, t);
      o.deb[i].q = qlerp(x.q, y.q, t);
    }
  }
  {
    const LawS &x = a.law, &y = b.law;
    o.law = y;
    if (x.heli && y.heli && len(x.p - y.p) < 4) {
      o.law.p = lerp(x.p, y.p, t);
      o.law.beam = lerp(x.beam, y.beam, t);
      o.law.q = qlerp(x.q, y.q, t);
      o.law.rotor = lerp(x.rotor, y.rotor, t);
    }
  }
  for (int i = 0; i < RAG_ALL; i++) {
    const RagS &x = a.rag[i], &y = b.rag[i];
    o.rag[i] = y;
    if (x.npc == y.npc && y.npc >= 0 && len(x.k.j[0] - y.k.j[0]) < 3)
      for (int j = 0; j < J_N; j++) o.rag[i].k.j[j] = lerp(x.k.j[j], y.k.j[j], t);
  }
}

// The player, as every other system sees them. p, v and yaw are right in every mode.
enum Weapon { WP_FISTS, WP_BAT, WP_PISTOL, WP_SMG, WP_N };
struct Hero {
  PMode mode = PM_BOARD;
  vec3 p{-33, 0, -1}, v;
  float yaw = 0;
  int veh = -1;
  float hp = 1, armor = 0, stamina = 1;
  long cash = 40;
  float heat = 0;
  int weapon = WP_FISTS, ammo[WP_N] = {};
  bool has[WP_N] = {true, false, false, false};
  bool dead = false, busted = false;
  float deadT = 0, aim = 0;
  vec3 look{1, 0, 0};  // heat: 0..5 stars; look: where the camera points
  int stars() const { return (int)ceilf(heat - .01f); }
  bool riding() const { return mode == PM_CAR || mode == PM_BIKE; }
  void hurt(float a) {
    if (dead) return;
    float s = std::min(armor, a * .7f);
    armor -= s;
    hp -= a - s;
    if (hp <= 0) {
      hp = 0;
      dead = true;
      deadT = 0;
      gEvents.push(EV_WASTED, p);
    }
  }
};
static Hero hero;
// ---- particles, tyre marks and everything else that glows, smokes or splashes ----
struct Particle {
  vec3 p, v;
  float life, max, s0, s1;
  vec3 c;
  float a;
  int kind;
  float grav, drag, rot;
};
struct Fx {
  enum { DROP, VAPOUR, SPARK, LEAF, JET, SHEET, FLAME, MARK, SHADE, CRUMBS };  // matches the particle shader
  std::vector<Particle> ps;
  Rng r{321};
  float acc[16] = {};
  int ripI = 0;
  float trail = 0;
  struct Quad {
    float d;
    PartV v[4];
  };
  std::vector<Quad> qs;
  std::vector<std::pair<float, int>> ord;
  void add(vec3 p, vec3 v, float life, float s0, float s1, vec3 c, float a, int kind, float grav, float drag = 0) {
    if (ps.size() < 5200) ps.push_back({p, v, life, life, s0, s1, c, a, kind, grav, drag, r.r(0, 6)});
  }
  void spray(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    for (int i = 0; i < n; i++)
      add(p + r.dir() * .05f, dir + r.dir() * sp * r.r(.3f, 1), life * r.r(.5f, 1), s * r.r(.6f, 1.2f), s * 1.8f, c, a, kind, grav, .8f);
  }
  void ripple(float x, float z) {
    R.rip[ripI & 7] = {x, z, 0, 1};
    ripI++;
  }

  // ---- effects other systems ask for ----
  // Each request goes into a log with its moment and its own random seed, so that the cinematic replay shows the same sparks again.
  enum Ask { A_BURST, A_SMOKE, A_FIRE, A_SPARKS, A_SHARDS, A_SPLASH, A_BOOM, A_FLASH, A_TYRE, A_DUST, A_EXHAUST, A_WAKE };
  struct Call {
    float t;
    int what, n, kind;
    uint32_t seed;
    vec3 a, b, c;
    float x, y, z, w, u;
  };
  static const int LOG = 16384;
  std::vector<Call> log;
  long asked = 0;
  float live = -1, shown = -1, at = 0;
  bool past = false;
  std::vector<Particle> kept;  // live: newest moment simulated; at: the moment being simulated; past: a replay is running and the live particles are kept aside
  struct Glow {
    vec3 p, c;
    float r, t, life;
  };
  std::vector<Glow> glow;  // light thrown by fire
  void ask(Ask what, vec3 a, vec3 b, float x = 0, float y = 0, float z = 0, int n = 0, vec3 c = {0, 0, 0}, float w = 0, float u = 0, int kind = 0) {
    if (past) return;
    if (log.empty()) log.resize(LOG);
    Call q{gTime, what, n, kind, (uint32_t)asked * 7919u + 17u, a, b, c, x, y, z, w, u};
    log[asked++ % LOG] = q;
    run(q);
  }
  void burst(vec3 p, vec3 dir, int n, float sp, vec3 c, float a, float s, int kind, float grav, float life) {
    ask(A_BURST, p, dir, sp, a, s, n, c, life, grav, kind);
  }
  void smoke(vec3 p, vec3 v, float size, float dark, float life) { ask(A_SMOKE, p, v, size, dark, life); }  // one puff. dark: 0 steam .. 1 burning oil
  void fire(vec3 p, vec3 v, float size, float life) { ask(A_FIRE, p, v, size, life); }                      // one tongue of flame
  void sparks(vec3 p, vec3 v, int n) { ask(A_SPARKS, p, v, 0, 0, 0, n); }
  void shards(vec3 p, vec3 v, int n) { ask(A_SHARDS, p, v, 0, 0, 0, n); }  // broken glass
  void splash(vec3 p, float power, vec3 v = {0, 0, 0}) {
    ask(A_SPLASH, p, v, power);
    for (int i = 0; i < (int)(7 * power); i++) foam(p + vec3{r.r(-1, 1), 0, r.r(-1, 1)} * (.4f + .8f * power), r.r(.3f, .7f) * (.5f + .5f * power), .30f);
  }  // v: how fast it came in
  void explode(vec3 p, float power) {
    ask(A_BOOM, p, {0, 0, 0}, power);
    mark(p, {0, 0, 0}, 0, .9f, SF_ASPHALT, 2.4f * power);
  }
  void flash(vec3 p, vec3 d) { ask(A_FLASH, p, d); }  // gun muzzle
  void tyre(vec3 p, vec3 v, float k, int surf) {
    ask(A_TYRE, p, v, k, surf == SF_GRASS || surf == SF_DIRT ? 1 : 0);
  }  // smoke off a sliding tyre, or dirt thrown up
  void dust(vec3 p, vec3 v, float k) { ask(A_DUST, p, v, k); }
  void exhaust(vec3 p, vec3 v, float k) { ask(A_EXHAUST, p, v, k); }
  void wake(vec3 p, vec3 v, float half) {
    ask(A_WAKE, p, v, half);
    vec3 d = norm(v), s{-d.z, 0, d.x};
    for (float q : {-1.f, 1.f}) foam(p + s * (q * half * r.r(.9f, 1.5f)) - d * r.r(0, 1.4f), r.r(.25f, .6f), .17f);
    foam(p - d * r.r(.6f, 2.2f) + s * (half * r.r(-.8f, .8f)), r.r(.4f, .9f), .11f);
  }                                                                                              // something ploughing through water at the surface
  void foam(vec3 p, float rad, float k) { mark(p + vec3{0, .02f, 0}, p, 0, k, SF_WATER, rad); }  // a patch of white water, gone after a few seconds
  void litter(vec3 p, float rad, float k, vec3 col) {
    if (past) return;
    mark(p, col, 0, k, SF_ASPHALT, rad);
    Mark &m = marks[(marked - 1) % MARKS];
    m.kind = 4;
    m.sb = col;
  }  // glass and bits of trim left lying where something was hit; col: its paint
  void geyser(vec3 p) {
    spout.push_back({p, gTime});
    if (spout.size() > 12) spout.erase(spout.begin());
  }  // a broken hydrant
  void run(const Call &q) {
    Rng keep = r;
    r = Rng(q.seed);
    vec3 p = q.a, v = q.b;
    float k = q.x;
    switch (q.what) {
      case A_BURST:
        spray(p, v, q.n, q.x, q.c, q.y, q.z, q.kind, q.u, q.w);
        break;
      case A_SMOKE: {
        float g = 1 - q.y * .93f;
        add(p, v, q.z, q.x * .34f, q.x, vec3{g, g * .985f, g * .96f}, lerp(.26f, .60f, q.y), VAPOUR, -.35f, .75f);
        break;
      }
      case A_FIRE:
        add(p, v, q.y, q.x * .7f, q.x * .28f, {1, .62f, .22f}, .9f, FLAME, -2.2f, .9f);
        shine(p + vec3{0, .3f, 0}, vec3{3.4f, 1.5f, .45f} * std::min(1.6f, q.x + .3f), 5 + 5 * q.x, .22f);
        break;
      case A_SPARKS: {
        float l = len(v);
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * .04f, v * r.r(.15f, .75f) + r.dir() * r.r(.6f, 2.2f + l * .22f) + vec3{0, r.r(.2f, 1.6f + l * .05f), 0}, r.r(.12f, .62f),
              r.r(.003f, .007f), .002f, {9, 5.2f, 2}, 1, SPARK, 9, .7f);
        break;
      }
      case A_SHARDS:
        for (int i = 0; i < q.n; i++)
          add(p + r.dir() * r.r(0, .25f), v * r.r(.3f, .8f) + r.dir() * r.r(.5f, 3.4f) + vec3{0, r.r(0, 1.6f), 0}, r.r(.7f, 1.6f), r.r(.006f, .017f),
              r.r(.006f, .014f), {.74f, .92f, .95f}, .92f, DROP, 9.8f, .25f);
        break;
      case A_SPLASH: {  // a crown of heavy drops, a column behind it, and mist
        const vec3 w{.88f, .94f, 1};
        float u = sqrtf(k);
        for (int i = 0; i < (int)(120 * k); i++) {
          float a = r.r(0, TAU), o = r.r(.2f, 1);
          add(p + vec3{cosf(a), 0, sinf(a)} * (o * (.5f + .6f * k)),
              vec3{cosf(a) * o * (1 + 1.5f * k), r.r(2, 6.5f) * u * (1.25f - .5f * o), sinf(a) * o * (1 + 1.5f * k)} + v * r.r(.1f, .5f), r.r(.7f, 1.6f),
              r.r(.012f, .05f), .03f, w, .75f, DROP, 9.8f, .3f);
        }
        for (int i = 0; i < (int)(26 * k); i++) {
          float a = r.r(0, TAU), o = r.r(0, 1);
          add(p + vec3{cosf(a) * o, .1f, sinf(a) * o} * (.3f + .5f * k),
              vec3{cosf(a) * o * k * 1.5f, r.r(2, 6.2f) * u, sinf(a) * o * k * 1.5f} + v * r.r(.1f, .4f), r.r(.6f, 1.3f), .22f + .10f * k, .7f + .5f * k, w,
              .34f, VAPOUR, 7, .8f);
        }
        break;
      }
      case A_BOOM: {
        for (int i = 0; i < 54; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y) * .8f + .1f;
          add(p + d * .4f, d * (r.r(2, 11) * k), r.r(.35f, 1.05f), r.r(.6f, 1.2f) * k, r.r(1.2f, 2.4f) * k, {1, r.r(.5f, .72f), r.r(.16f, .34f)}, 1, FLAME, -2,
              2.6f);
        }
        for (int i = 0; i < 64; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          float g = r.r(.035f, .12f);
          add(p + d * .7f, d * (r.r(1, 4.6f) * k) + vec3{0, r.r(1.5f, 5.5f), 0}, r.r(2.2f, 6.0f), 1.0f * k, r.r(2.2f, 3.8f) * k, {g * 1.06f, g, g * .92f}, 1,
              VAPOUR, -.7f, 1.3f);
        }
        for (int i = 0; i < 30; i++) {
          float a = r.r(0, TAU);
          add({p.x + cosf(a), p.y - .5f, p.z + sinf(a)}, {cosf(a) * r.r(5, 12) * k, r.r(.2f, 1.2f), sinf(a) * r.r(5, 12) * k}, r.r(.8f, 1.9f), .5f,
              r.r(1.4f, 2.6f), {.60f, .56f, .50f}, .30f, VAPOUR, -.1f, 2.4f);
        }
        for (int i = 0; i < 130; i++) {
          vec3 d = r.dir();
          d.y = fabsf(d.y);
          add(p, d * r.r(4, 19) * k, r.r(.4f, 1.7f), r.r(.006f, .016f), .003f, {9, 4.6f, 1.6f}, 1, SPARK, 9, .5f);
        }
        shine(p + vec3{0, 1.6f, 0}, vec3{13, 6.2f, 2.2f} * k, 32 * k, .7f);
        break;
      }
      case A_FLASH:
        add(p + v * .07f, v * 2.5f, .055f, .10f, .17f, {1, .78f, .4f}, 1, FLAME, 0);
        add(p + v * .2f, v * 5.f, .045f, .05f, .10f, {1, .7f, .3f}, 1, FLAME, 0);
        add(p + v * .1f, v * 1.4f + vec3{0, .3f, 0}, .7f, .04f, .30f, {.75f, .74f, .72f}, .16f, VAPOUR, -.3f, 2);
        shine(p + v * .2f, {2.4f, 1.5f, .6f}, 5, .06f);
        break;
      case A_TYRE:
        if (q.y > .5f) {
          add(p + vec3{0, .1f, 0}, v + vec3{r.r(-.7f, .7f), r.r(.5f, 1.8f), r.r(-.7f, .7f)}, r.r(.7f, 1.6f), .16f, r.r(.7f, 1.5f), {.50f, .42f, .30f},
              .16f + .18f * k, VAPOUR, .2f, 1.6f);
          if (k > .4f) spray(p, v * 1.4f + vec3{0, 2, 0}, 3, 1.6f, {.16f, .12f, .07f}, 1, .018f, DROP, 9.8f, .8f);
        } else
          add(p + vec3{0, .10f, 0}, v + vec3{r.r(-.6f, .6f), r.r(.25f, .9f), r.r(-.6f, .6f)}, r.r(.8f, 1.9f), .20f, r.r(.9f, 1.8f), {.86f, .87f, .89f},
              .10f + .20f * k, VAPOUR, -.22f, 1.5f);
        break;
      case A_DUST:
        for (int i = 0; i < 5 + (int)(16 * k); i++)
          add(p + r.dir() * .3f, v + r.dir() * r.r(.4f, 2.4f) + vec3{0, .5f, 0}, r.r(.6f, 1.6f), .16f, r.r(.5f, 1.3f), {.66f, .62f, .56f}, .14f + .12f * k,
              VAPOUR, 0, 2.2f);
        break;
      case A_EXHAUST:
        add(p, v + r.dir() * (.2f + .35f * k), r.r(.5f, 1.1f), .05f, .25f + .55f * k, {.50f, .50f, .53f}, .040f - .010f * k, VAPOUR, -.35f, 1.4f);
        break;
      case A_WAKE: {
        float l = len(v);
        vec3 d = v / std::max(l, .1f), s{-d.z, 0, d.x};
        for (int i = 0; i < 6; i++) {
          float o = r.chance(.5f) ? 1.f : -1.f;
          add(p + d * r.r(-.2f, .5f) + s * (o * q.x), s * (o * r.r(.4f, 1.6f)) + d * l * .3f + vec3{0, r.r(.6f, 1.7f), 0}, r.r(.3f, .7f), r.r(.01f, .03f), .02f,
              {.9f, .95f, 1}, .7f, DROP, 9.8f);
        }
        break;
      }
    }
    r = keep;
  }
  void shine(vec3 p, vec3 c, float rad, float life) {
    for (Glow &g : glow)
      if (len(g.p - p) < 1.6f && g.r <= rad * 1.6f) {
        g = {lerp(g.p, p, .2f), lerp(g.c, c, .3f), std::max(g.r, rad), 0, life};
        return;
      }
    if (glow.size() < 24) glow.push_back({p, c, rad, 0, life});
  }

  // ---- marks on the ground: tyre rubber, ruts, scorched road and foam. They carry their time, so a replay of the past does not show marks made later ----
  struct Mark {
    vec3 a, b, sa, sb;
    float ka, kb, t;
    int kind;
    bool disc;
  };
  static const int MARKS = 5000;
  std::vector<Mark> marks;
  long marked = 0;
  struct Spout {
    vec3 p;
    float t;
  };
  std::vector<Spout> spout;
  void mark(vec3 a, vec3 b, float w, float k, int surf, float disc) {
    if (past) return;
    if (marks.empty()) marks.resize(MARKS);
    Mark m;
    m.a = a;
    m.b = b;
    m.ka = m.kb = k;
    m.t = gTime;
    m.kind = surf == SF_WATER ? 2 : surf == SF_GRASS || surf == SF_DIRT ? 1 : 0;
    m.disc = disc > 0;
    if (m.disc) {
      float y = m.kind == 2 ? a.y : W.ground(a.x, a.z, a.y + .3f).y + .02f;
      m.a = {a.x - disc, y, a.z};
      m.b = {a.x + disc, y, a.z};
      m.sa = m.sb = {0, 0, disc};
      if (m.kind != 2) m.kind = 3;
    } else {
      vec3 d = norm(b - a), s = norm(cross(d, vec3{0, 1, 0})) * (w * .5f);
      m.sa = m.sb = s;
      for (long i = marked - 1; i >= 0 && i > marked - 14; i--) {
        const Mark &o = marks[i % MARKS];
        if (len(o.b - a) < .004f && dot(o.sb, s) > 0) {
          m.sa = o.sb;
          m.ka = o.kb;
          break;
        }
      }
    }
    marks[marked++ % MARKS] = m;
  }
  void skid(vec3 a, vec3 b, float w, float k, int surf = SF_ASPHALT) {
    mark(a, b, w, k, surf, 0);
  }  // tyre mark from a to b on the ground, k 0..1 darkness; joins onto the one that ended at a

  // ---- contact shadows: the dark right under a thing that stands on the ground, whatever the light. Filled while people and vehicles are drawn, emptied by
  // emitQuads ----
  struct Shade {
    vec3 c, a, b;
    float rim, k;
  };
  std::vector<Shade> shades;
  void shade(vec3 c, vec3 a, vec3 b, float rim, float k) {
    if (k > .02f) shades.push_back({c, a, b, rim, k});
  }                                    // c: middle on the ground; a, b: half sizes along and across; rim: how far it fades out beyond them, metres; k: 0..1
  void feet(const Skel &s, float d) {  // under a person: standing, in the air or lying down. d: distance to the eye
    if (d > 70) return;
    const vec3 l = s.j[J_SOL], r_ = s.j[J_SOR], m = (l + r_) * .5f, ch = s.j[J_CHEST];
    const float far = smooth(70, 45, d);
    float y = std::min(std::min(l.y, r_.y), s.j[J_PELVIS].y - .12f);
    Ground g = W.ground(m.x, m.z, y + .35f);
    const float h = std::max(0.f, y - g.y), k = far * expf(-2.2f * h);
    if (h > 2.5f) return;
    y = g.y + .012f;
    if (ch.y - g.y < .62f) {
      vec3 a = flat(s.j[J_HEAD] - m) * .5f;
      float L = len(a);
      if (L < .2f) a = {.2f, 0, 0}, L = .2f;
      const vec3 u = a / L;
      shade({(s.j[J_HEAD].x + m.x) * .5f, y, (s.j[J_HEAD].z + m.z) * .5f}, a, vec3{-u.z, 0, u.x} * .16f, .28f, .62f * k);
      return;
    }
    vec3 w = flat(r_ - l);
    const float W_ = len(w);
    const vec3 u = W_ > .02f ? w / W_ : vec3{1, 0, 0};
    shade({m.x, y, m.z}, u * (W_ * .5f + .06f), vec3{-u.z, 0, u.x} * .10f, .42f + .3f * h, .50f * k);
    if (d > 16) return;
    for (int q = 0; q < 2; q++) {
      const vec3 f = q ? r_ : l, t = flat(s.j[q ? J_TOER : J_TOEL] - f), n = len(t) > .02f ? norm(t) : vec3{1, 0, 0};
      shade({f.x + n.x * .05f, y + .002f, f.z + n.z * .05f}, n * .13f, vec3{-n.z, 0, n.x} * .035f, .075f, .55f * k * expf(-9 * std::max(0.f, f.y - g.y)));
    }
  }
  void under(const VehS &o, float d) {  // under a vehicle: a dark box as wide as its body, which loosens as it leaves the ground
    if (d > 150) return;
    const VehSpec &s = VEH[o.kind];
    const vec3 f = qrot(o.q, {1, 0, 0}), up = qrot(o.q, {0, 1, 0});
    vec3 c = o.p, n = up;
    float h = 0;
    const bool bike = s.cls != VC_CAR;
    if (d < 60) {
      const Ground g = W.ground(o.p.x, o.p.z, o.p.y + .6f);
      h = std::max(0.f, o.p.y - g.y);
      if (h > .10f || up.y < .85f || fabsf(o.p.y - g.y) < .10f) {
        c.y = g.y;
        n = h > .10f || up.y < .85f ? g.n : up;
        if (up.y < .5f) h = 0;
      }
    }
    if (h > 6 || n.y < .3f) return;
    const vec3 a = norm(projPlane(f, n)), b = cross(a, n);
    const float lie = 1 - fabsf(up.y), hx = s.half.x * (bike ? .80f : .95f), hz = bike ? lerp(.10f, .42f, lie) : lerp(s.half.z * .93f, s.half.y, lie);
    shade(c + n * .014f, a * hx, b * hz, (bike ? .40f : .55f + .25f * s.half.y) + .5f * h, (bike ? .60f : .86f) * expf(-.75f * h) * smooth(150, 100, d));
  }

  int rate(int k, float perSec, float dt) {
    acc[k] += perSec * dt;
    int n = (int)acc[k];
    acc[k] -= n;
    return n;
  }

  // Advances everything to the moment of s. During a replay s comes from the past: the requests logged for the time in between are played back.
  void step(const Snap &s, float dt) {
    if (dt <= 0) return;
    bool old = s.t < live - .004f;
    if (old != past) {
      past = old;
      ps.swap(kept);
      if (past) ps.clear();
      glow.clear();
      shown = 1e9f;
    }
    if (!past) {
      live = s.t;
      sim(s, dt);
      return;
    }
    if (s.t < shown || s.t > shown + .15f) {
      ps.clear();
      glow.clear();
      static Snap z;
      z = s;
      z.flags = 0;
      z.vel = {0, 0, 0};
      for (int i = 0; i < 75; i++) {
        z.t = s.t - (74 - i) / 30.f;
        again(z.t - 1 / 30.f, z.t);
        sim(z, 1 / 30.f);
      }
    } else {
      again(shown, s.t);
      sim(s, dt);
    }
    shown = s.t;  // after a cut, two and a half seconds of smoke are caught up with first
  }
  void again(float a, float b) {
    for (long i = std::max(0L, asked - LOG); i < asked; i++) {
      const Call &q = log[i % LOG];
      if (q.t > a && q.t <= b) run(q);
    }
  }
  void sim(const Snap &s, float dt) {
    for (auto &q : R.rip)
      if (q.w > 0) {
        q.z += dt;
        q.w -= dt * .55f;
      }
    size_t ng = 0;
    for (Glow &g : glow) {
      g.t += dt;
      if (g.t < g.life) glow[ng++] = g;
    }
    glow.resize(ng);
    for (const Spout &q : spout)
      if (s.t > q.t && s.t < q.t + 45 && len(q.p - s.pos) < 110) {  // the main under a broken hydrant blows for a while
        float k = smooth(45, 38, s.t - q.t);
        for (int i = rate(13, 330 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU), o = r.r(0, 1.5f);
          add(q.p + vec3{0, r.r(.2f, 2.5f), 0}, {cosf(a) * o, r.r(6, 11.5f) * sqrtf(k), sinf(a) * o}, r.r(1.2f, 2.1f), r.r(.008f, .026f), .016f,
              {.90f, .95f, 1}, .75f, DROP, 9.8f, .35f);
        }
        for (int i = rate(14, 26 * k, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add(q.p + vec3{r.r(-.3f, .3f), r.r(1.5f, 5), r.r(-.3f, .3f)}, {cosf(a) * .8f, r.r(.5f, 2), sinf(a) * .8f}, r.r(.8f, 1.7f), .4f, 1.6f, {.92f, .96f, 1},
              .10f, VAPOUR, 1.6f, .8f);
        }
      }
    const vec3 water{.90f, .95f, 1.f}, steam{1.f, .985f, .965f};
    for (auto &e : W.emit) {
      if (len(e.p - s.pos) > 95) continue;
      if (e.kind == 0) {  // open hydrant: loose drops around the jet, mist, and the splash on the road
        for (int i = rate(0, 420, dt); i > 0; i--) {
          vec3 v{r.r(-.50f, .50f), r.r(1.2f, 2.6f), r.r(4.4f, 6.1f)};
          add(e.p + v * r.r(0, .3f), v, r.r(.7f, 1.05f), r.r(.003f, .010f), .008f, water, .7f, DROP, 9.8f, .2f);
        }
        for (int i = rate(13, 20, dt); i > 0; i--) {
          vec3 v{r.r(-.4f, .4f), r.r(.2f, .7f), r.r(.4f, 1.3f)};
          add(e.p + vec3{r.r(-.4f, .4f), r.r(-.35f, .0f), r.r(1.8f, 3.6f)}, v, r.r(.6f, 1.3f), .18f, .65f, water, .085f, VAPOUR, .2f, 1.2f);
        }
        for (int i = rate(14, 420, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f());
          add({e.p.x + cosf(a) * q * .50f, .03f, e.p.z + 3.05f + sinf(a) * q * .75f}, {cosf(a) * r.r(.1f, 1.3f), r.r(.6f, 2.2f), sinf(a) * .7f + r.r(0, 1.1f)},
              r.r(.2f, .45f), r.r(.003f, .009f), .006f, water, .75f, DROP, 9.8f);
        }
      }
      if (e.kind == 1) {  // fountain: spray off the plume, drops shaken from the rim jets, splashes in the pool
        for (int i = rate(1, 170, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.5f, 1.3f);
          add(e.p, {cosf(a) * q, r.r(2.5f, 3.4f), sinf(a) * q}, .95f, r.r(.006f, .012f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(3, 190, dt); i > 0; i--) {
          float a = TAU * r.i(10) / 10 + r.r(-.04f, .04f);
          vec3 q{cosf(a), 0, sinf(a)};
          add(vec3{e.p.x, .5f, e.p.z} + q * 3.0f, q * -r.r(1.2f, 1.6f) + vec3{0, r.r(3.9f, 4.4f), 0}, .9f, r.r(.005f, .011f), .010f, water, .8f, DROP, 9.8f);
        }
        for (int i = rate(2, 330, dt); i > 0; i--) {
          bool rim = r.chance(.6f);
          float a = rim ? TAU * r.i(10) / 10 + r.r(-.07f, .07f) : r.r(0, TAU), q = rim ? r.r(1.65f, 1.95f) : r.r(1.36f, 1.5f);
          add({e.p.x + cosf(a) * q, .44f, e.p.z + sinf(a) * q}, {r.r(-.5f, .5f), r.r(.6f, 1.7f), r.r(-.5f, .5f)}, r.r(.15f, .35f), r.r(.005f, .010f), .007f,
              water, .75f, DROP, 9.8f);
        }
        for (int i = rate(15, 5, dt); i > 0; i--) {
          float a = r.r(0, TAU);
          add({e.p.x + cosf(a) * 1.6f, .7f, e.p.z + sinf(a) * 1.6f}, {r.r(-.1f, .3f), .15f, r.r(-.2f, .2f)}, r.r(1, 2), .3f, .8f, water, .05f, VAPOUR, 0, .6f);
        }
      }
      if (e.kind == 2) {
        int k = 4 + (int)(&e - &W.emit[0]) % 4;
        for (int i = rate(k, 15, dt); i > 0; i--) {
          float a = r.r(0, TAU), q = sqrtf(r.f()) * .34f;
          add(e.p + vec3{cosf(a) * q, -.05f, sinf(a) * q}, {cosf(a) * q * .6f + r.r(.0f, .5f), r.r(.6f, 2.3f), sinf(a) * q * .6f + r.r(-.25f, .1f)},
              r.r(1.2f, 4.2f), r.r(.08f, .16f), r.r(.7f, 1.5f), steam, .16f, VAPOUR, -.05f, .45f);
        }
      }
      if (e.kind == 4 && len(e.p - s.pos) < 60)
        for (int i = (int)(70 * dt + r.f()); i > 0; i--) {
          float a = r.r(0, TAU), q = r.r(.2f, .7f);
          add(e.p + vec3{0, r.r(0, .9f), 0}, {cosf(a) * q, r.r(1.5f, 3.4f), sinf(a) * q}, r.r(.4f, .8f), r.r(.005f, .011f), .009f, water, .75f, DROP, 9.8f);
        }  // plain fountain plume
      if (e.kind == 3)
        for (int i = rate(8, 6, dt); i > 0; i--)
          add(e.p, {r.r(-.05f, .25f), r.r(.45f, .85f), r.r(-.1f, .1f)}, 2.0f, .06f, .50f, steam, .20f, VAPOUR, -.1f, .4f);
    }
    for (int i = rate(9, 5, dt); i > 0; i--) {
      vec3 p{r.r(-45, 45), r.r(5, 8), r.r(8, 44)};
      static const unsigned lc[] = {0xc98f24, 0xb0651f, 0xa3942c, 0x94401f};
      add(p, {r.r(-.8f, .1f), -.5f, r.r(-.4f, .3f)}, 11, .050f, .050f, rgb(lc[r.i(4)]) * r.r(.75f, 1), 1, LEAF, .1f, .9f);
    }
    float sp = len(s.vel);
    if (s.flags & SNF_GRIND) {
      bool mt = s.flags & SNF_METAL;
      for (int i = rate(10, mt ? 260 : 60, dt); i > 0; i--) {
        vec3 v = s.vel * r.r(-.15f, .55f) + r.dir() * r.r(.4f, 1.9f) + vec3{0, r.r(.3f, 1.7f), 0};
        if (mt)
          add(s.boardP + vec3{0, .01f, 0} + r.dir() * .05f, v, r.r(.10f, .55f), r.r(.003f, .006f), .002f, {9.f, 5.2f, 2.0f}, 1, SPARK, 7.5f, .6f);
        else
          add(s.boardP, v * .4f, .7f, .03f, .20f, {.78f, .74f, .68f}, .24f, VAPOUR, .5f, 2);
      }
    }
    if ((s.flags & SNF_WET) && sp > 1) {  // rooster tail off the wheels, and rings in the puddle
      vec3 side = norm(cross(norm(s.vel), {0, 1, 0}));
      for (int i = rate(11, 60 * sp, dt); i > 0; i--) {
        float q = r.chance(.5f) ? 1.f : -1.f;
        add(s.boardP + side * q * .08f - norm(s.vel) * r.r(-.2f, .3f) + vec3{0, -.03f, 0},
            s.vel * r.r(.05f, .55f) + side * q * r.r(.1f, 1.5f) + vec3{0, r.r(.5f, 2.0f), 0}, r.r(.25f, .55f), r.r(.005f, .012f), .008f, water, .8f, DROP,
            9.8f);
      }
      trail += sp * dt;
      if (trail > .55f) {
        trail = 0;
        ripple(s.boardP.x, s.boardP.z);
      }
    }
    if ((s.flags & SNF_BRAKE) && sp > 2)
      for (int i = rate(12, 30, dt); i > 0; i--) add(s.boardP, s.vel * .2f + r.dir() * .3f, .6f, .05f, .32f, {.72f, .68f, .62f}, .18f, VAPOUR, -.1f, 2);
    size_t n = 0;
    for (auto &p : ps) {
      p.life -= dt;
      if (p.life <= 0) continue;
      p.v.y -= p.grav * dt;
      p.v *= expf(-p.drag * dt);
      if (p.kind == LEAF) {
        if (p.rot >= 100) {
          ps[n++] = p;
          continue;
        }
        p.v.x += sinf(p.life * 3 + p.rot) * dt * 1.2f;
        p.v.z += cosf(p.life * 2.6f + p.rot) * dt * 1.2f;
        p.v.y = std::max(p.v.y, -.9f);
      }
      p.p += p.v * dt;
      if (p.kind == LEAF && p.p.y < 2) {
        float g = W.ground(p.p.x, p.p.z, p.p.y + .1f).y + .012f;
        if (p.p.y < g) {
          p.p.y = g;
          p.v = {0, 0, 0};
          p.rot += 100;
          p.life = std::min(p.life, 6.f);
        }
      }  // settled leaves lie flat
      if (p.kind != VAPOUR && p.kind != LEAF && p.kind != FLAME) {
        float g = terrainY(p.p.x, p.p.z) + .02f;
        if (p.p.y < g || p.p.y < waterY(p.p.x, p.p.z)) {
          if (p.kind != SPARK) continue;
          p.v.y = fabsf(p.v.y) * .4f;
          p.p.y = std::max(p.p.y, g);
        }
      }
      ps[n++] = p;
    }
    ps.resize(n);
  }

  void quad(float d, const vec3 *k, const float (*q)[2], vec3 c, float a, int kind, float seed, float size) {
    Quad o;
    o.d = d;
    uint8_t col[4] = {MB::b8(c.x), MB::b8(c.y), MB::b8(c.z), MB::b8(a)};
    for (int i = 0; i < 4; i++) o.v[i] = {k[i].x, k[i].y, k[i].z, size, {col[0], col[1], col[2], col[3]}, q[i][0], q[i][1], (float)kind, seed};
    qs.push_back(o);
  }
  // A coherent stream: camera-facing strip along a ballistic arc. The shader scrolls streaks along it and breaks it up.
  void jet(const View &v, vec3 f, vec3 p0, vec3 v0, float T, float w0, float w1, float a, float seed, int seg) {
    vec3 pa, sa;
    float ta = 0;
    for (int i = 0; i <= seg; i++) {
      float t = T * i / seg;
      vec3 p = p0 + v0 * t + vec3{0, -4.9f * t * t, 0}, sd = norm(cross(v0 + vec3{0, -9.8f * t, 0}, p - v.eye)) * lerp(w0, w1, t / T);
      if (i) {
        vec3 k[4] = {pa - sa, pa + sa, p + sd, p - sd};
        float q[4][2] = {{-1, ta}, {1, ta}, {1, t}, {-1, t}};
        float d = dot((pa + p) * .5f - v.eye, f);
        if (d > .2f) quad(d, k, q, {.90f, .95f, 1.f}, a, JET, seed, w0);
      }
      pa = p;
      sa = sd;
      ta = t;
    }
  }
  void streams(const View &v, vec3 f) {
    for (auto &e : W.emit) {
      vec3 d = e.p - v.eye;
      float L = len(d);
      if (L > 110 || dot(d, f) < -5) continue;
      int hi = L < 30 ? 2 : 1;
      float T = gTime;
      if (e.kind == 0)
        for (int i = 0; i < 12; i++) {
          float q = (i - 5.5f) / 5.5f, h = sinf(i * 2.4f);
          vec3 u{q * .34f + sinf(T * 7 + i) * .03f, 1.95f + h * .34f + sinf(T * 9 + i * 1.7f) * .05f, 5.3f + cosf(i * 1.9f) * .40f};
          float t1 = (u.y + sqrtf(u.y * u.y + 19.6f * (e.p.y - .02f))) / 9.8f;
          jet(v, f, e.p, u, t1, .045f, .19f, .55f, i * .173f, 7 * hi);
        }
      if (e.kind == 4)
        for (int i = 0; i < 7; i++) {
          float a = TAU * i / 7, q = .16f + .12f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 4.3f + .5f * sinf(i * 1.9f + T * 2.5f), sinf(a) * q}, .92f, .018f, .06f, .5f, i * .137f, 5 * hi);
        }
      if (e.kind == 1) {
        for (int i = 0; i < 13; i++) {
          float a = TAU * i / 13 + sinf(i * 5.f) * .2f, q = .80f + .32f * sinf(i * 2.7f);
          jet(v, f, e.p, {cosf(a) * q, 2.75f + .3f * sinf(i * 1.9f + T * 3), sinf(a) * q}, .70f, .020f, .050f, .62f, i * .137f, 6 * hi);
        }
        for (int i = 0; i < 10; i++) {
          float a = TAU * i / 10;
          vec3 q{cosf(a), 0, sinf(a)};
          jet(v, f, vec3{e.p.x, .47f, e.p.z} + q * 3.02f, q * -1.42f + vec3{0, 4.15f + .05f * sinf(T * 5 + i * 2.f), 0}, .85f, .016f, .040f, .72f,
              .5f + i * .091f, 7 * hi);
        }
        const int N = 20 * hi, V = 4;
        for (int i = 0; i < N; i++)
          for (int j = 0; j < V; j++) {  // the bowl overflowing
            vec3 k[4];
            float q[4][2];
            for (int c = 0; c < 4; c++) {
              float a = TAU * (i + (c == 1 || c == 2)) / N, t = .44f * (j + (c > 1)) / V, r2 = 1.27f + .34f * t;
              k[c] = {e.p.x + cosf(a) * r2, 1.355f - 4.9f * t * t, e.p.z + sinf(a) * r2};
              q[c][0] = a * 1.27f;
              q[c][1] = t;
            }
            vec3 m = (k[0] + k[2]) * .5f - v.eye;
            float dd = dot(m, f);
            if (dd > .2f) quad(dd, k, q, {.90f, .95f, 1.f}, .50f, SHEET, 0, .1f);
          }
      }
    }
    for (const Spout &q : spout) {
      float t = gTime - q.t;
      if (t < 0 || t > 45 || len(q.p - v.eye) > 100) continue;
      float k = smooth(45, 38, t);
      for (int i = 0; i < 11; i++) {
        float a = i * 2.4f + sinf(gTime * 3 + i), o = .25f + .55f * fabsf(sinf(i * 1.9f));
        jet(v, f, q.p + vec3{0, .05f, 0}, {cosf(a) * o, (10.5f + 1.6f * sinf(i * 1.3f + gTime * 6)) * sqrtf(k), sinf(a) * o}, .82f, .07f, .30f, .6f, i * .173f,
            10);
      }
    }
  }
  void emitQuads(const View &v) {  // everything translucent, sorted back to front
    R.parts.clear();
    qs.clear();
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, {0, 1, 0})), up = cross(rt, f);
    for (const Glow &g : glow) {
      float k = 1 - g.t / g.life;
      R.light(g.p, g.c * (k * (.85f + .15f * sinf(gTime * 31 + g.p.x))), g.r);
    }
    for (const Shade &q : shades) {
      const vec3 e = q.c - v.eye;
      const float L = len(e), A = len(q.a), B = len(q.b), ma = 1 + q.rim / A, mb = 1 + q.rim / B;
      if (dot(e, f) < -(A + B + q.rim)) continue;
      const vec3 a = q.a * ma, b = q.b * mb, m = q.c + vec3{0, L * .0006f, 0}, k[4] = {m - a - b, m + a - b, m + a + b, m - a + b};
      const float x = A * ma, z = B * mb, u[4][2] = {{-x, -z}, {x, -z}, {x, z}, {-x, z}};
      quad(0, k, u, {std::min(1.f, q.rim), 0, 0}, q.k, SHADE, B, A);
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs.back().v[i]);
    }
    shades.clear();
    for (long i = std::max(0L, marked - MARKS); i < marked; i++) {  // marks lie under everything else, so they go first
      const Mark &m = marks[i % MARKS];
      float age = gTime - m.t, last = m.kind == 2 ? 5.f : 150.f;
      vec3 c = (m.a + m.b) * .5f - v.eye;
      if (age < 0 || age > last || dot(c, c) > 95 * 95 || dot(c, f) < -4) continue;
      float k = std::min(1.f, 1.6f * (1 - age / last)), d = m.disc;
      static const vec3 col[4] = {{.030f, .030f, .034f}, {.15f, .11f, .07f}, {.9f, .95f, 1}, {.022f, .020f, .018f}};
      const bool bits = m.kind == 4;
      if (bits && dot(c, c) > 45 * 45) continue;
      float lift = len(c) * .0006f;
      const vec3 sb = bits ? m.sa : m.sb;
      vec3 q[4] = {m.a - m.sa, m.b - sb, m.b + sb, m.a + m.sa};
      for (vec3 &p : q) p.y += lift;
      const float u[4][2] = {{-1, d ? -1.f : 0.f}, {-1, d ? 1.f : 0.f}, {1, d ? 1.f : 0.f}, {1, d ? -1.f : 0.f}};
      quad(0, q, u, bits ? m.sb : col[m.kind], 1, bits ? CRUMBS : MARK, (float)(i % 97), 0);
      float ka = m.ka * k * (bits ? 1 : d ? .82f : .74f), kb = m.kb * k * (bits ? 1 : d ? .82f : .74f);
      Quad &o = qs.back();
      o.v[0].c[3] = o.v[3].c[3] = MB::b8(ka);
      o.v[1].c[3] = o.v[2].c[3] = MB::b8(kb);
      for (int n : {0, 1, 2, 0, 2, 3}) R.parts.push_back(o.v[n]);
    }
    qs.clear();
    streams(v, f);
    for (const Particle &p : ps) {
      float d = dot(p.p - v.eye, f);
      if (d < .15f || d > 120) continue;
      float t = 1 - p.life / p.max, s = lerp(p.s0, p.s1, sqrtf(t));
      vec3 a, b;
      float al = p.a * (p.kind == VAPOUR ? smooth(0, .12f, t) * (1 - t) * sat(d * .45f - .4f) : p.kind == LEAF ? sat(p.life) : 1 - t * t);
      if (p.kind == DROP || p.kind == SPARK) {  // stretched along its motion on screen, never thinner than about a pixel
        float mn = d * (p.kind == SPARK ? .0011f : .0008f);
        if (s < mn) {
          al *= std::max(.35f, s / mn);
          s = mn;
        }
        vec3 q = projPlane(p.v, f);
        float l = len(q);
        if (l > .3f) {
          vec3 u = q / l;
          a = u * (s + l * (p.kind == SPARK ? .020f : .0065f));
          b = cross(f, u) * s;
        } else {
          a = rt * s;
          b = up * s;
        }
      } else if (p.kind == LEAF) {
        bool lie = p.rot >= 100;
        float r1 = lie ? p.rot * 7 : p.rot + p.life * 2.2f;
        if (lie) {
          a = vec3{cosf(r1), 0, sinf(r1)} * s;
          b = vec3{-sinf(r1), .25f, cosf(r1)} * s;
        } else {
          a = (rt * cosf(r1) + vec3{0, sinf(r1), 0}) * s;
          b = norm(cross(a, f) + f * sinf(r1 * 1.3f)) * s;
        }
      } else if (p.kind == FLAME) {
        al = p.a * sat(t * 12) * (1 - t) * (1 + .4f * t);
        a = rt * s;
        b = up * (s * 1.3f);
      } else {
        float r1 = p.rot + t * .5f;
        a = (rt * cosf(r1) + up * sinf(r1)) * s;
        b = (up * cosf(r1) - rt * sinf(r1)) * s;
      }
      vec3 k[4] = {p.p - a - b, p.p + a - b, p.p + a + b, p.p - a + b};
      static const float q[4][2] = {{-1, -1}, {1, -1}, {1, 1}, {-1, 1}};
      quad(d, k, q,
           p.kind == SPARK   ? lerp(p.c, {6, 1.5f, .3f}, t) * .1f
           : p.kind == FLAME ? p.c * lerp(vec3{1, 1, 1}, {.42f, .20f, .12f}, t)
                             : p.c,
           al, p.kind, p.rot, s);
    }
    ord.clear();
    for (int i = 0; i < (int)qs.size(); i++) ord.push_back({-qs[i].d, i});
    std::sort(ord.begin(), ord.end());
    for (auto &o : ord)
      for (int i : {0, 1, 2, 0, 2, 3}) R.parts.push_back(qs[o.second].v[i]);
  }
};
static Fx fx;
// ---- what the game tells the player --------------------------------------------
// Missions, police and other systems fill this in; the HUD draws it on the radar, the big map and the screen.
enum BlipIcon {
  BI_DOT,
  BI_GOAL,
  BI_MISSION,
  BI_COP,
  BI_CAR,
  BI_SPRAY,
  BI_GUN,
  BI_HOSPITAL,
  BI_PRECINCT,
  BI_JOB,
  BI_STUNT,
  BI_MONEY,
  BI_ENEMY,
  BI_FRIEND,
  BI_SKATE
};
struct Blip {
  vec3 p;
  unsigned col;
  int icon;
  bool edge;
  const char *name;
};  // edge: stays on the rim of the radar when it is far away; name: shown on the big map, may be null
struct Dash {
  std::vector<Blip> blips;
  void blip(vec3 p, unsigned col, int icon = BI_DOT, bool edge = false, const char *name = nullptr) {
    if (blips.size() < 200) blips.push_back({p, col, icon, edge, name});
  }  // the list is emptied before every tick: add yours in step()
  bool goalOn = false;
  vec3 goal;
  bool pinOn = false;
  vec3 pin;  // where the job wants the player, and the pin he put on the map himself: the route line leads to the first one that is on
  bool search = false;
  vec3 searchAt;
  float searchR = 0, searchT = 0;  // the police have lost sight of the player and look for him in this circle; T: 0 just lost .. 1 given up
  std::string task;
  float timer = -1;
  std::string countName;
  int count = 0, countMax = 0;
  float meter = -1;
  std::string meterName;  // the job in one line; seconds left; "CARS 2/5"; a bar 0..1 (damage, trust)
  struct Big {
    std::string a, b;
    unsigned col;
    float dur;
  };
  struct Line {
    std::string who, text;
    float dur;
  };
  std::deque<Big> big;
  std::deque<Line> line;
  float bigT = 0, lineT = 0;
  std::string tip;
  float tipT = 0;             // queues: the HUD shows the front one and pops it
  std::string station, song;  // what is on the radio, shown when it changes
  void say(const std::string &a, const std::string &b = "", unsigned col = 0xffc020, float dur = 4) {
    if (big.size() < 6) big.push_back({a, b, col, dur});
  }  // MISSION PASSED / $500
  void talk(const std::string &who, const std::string &text, float dur = 0) {
    if (line.size() < 24) line.push_back({who, text, dur > 0 ? dur : 1.6f + text.size() * .055f});
  }  // subtitles, phone and pager
  void hint(const std::string &t, float dur = 5) {
    tip = t;
    tipT = dur;
  }  // "Press F to get in"
  void clearJob() {
    goalOn = false;
    task.clear();
    timer = -1;
    countName.clear();
    countMax = 0;
    meter = -1;
  }
};
static Dash gDash;
// ---- motorcycles and the BMX: shape, moving parts and drawing ----------------
// A bike is drawn as a handful of rigid parts. BikeRig works out where each one is from the snapshot alone; the rider's hands and feet use the same numbers.

enum BikePart {
  BP_BODY,
  BP_BARS,
  BP_LEGS,
  BP_ARM,
  BP_WHEEL_F,
  BP_WHEEL_R,
  BP_CRANK,
  BP_PEDAL,
  BP_STAND,
  BP_HEADLAMP,
  BP_TAILLAMP,
  BP_N
};  // LEGS: the half of the fork that slides with the front wheel. ARM: the rear swingarm
enum BikeX {
  BX_BARS,
  BX_WHIP,
  BX_CRANK,
  BX_TABLE,
  BX_POSE,
  BX_CROUCH,
  BX_RISE,
  BX_BACK,
  BX_TUCK,
  BX_KICK,
  BX_N
};  // VehS::ex. BARS, WHIP, CRANK: extra bar, frame and crank angles. TABLE: bike laid flat, -1..1. POSE: how far into pose VehS::pose. CROUCH, RISE (off the
    // seat), BACK (hips over the rear wheel), TUCK, KICK (stand down): 0..1
static const float BIKE_SAG = .34f;  // share of the suspension used up by standing still

// Fixed points of each bike in its own frame, metres. head and rake give the steering axis; grip and foot are the right-hand ones, straight ahead.
struct BikeGeo {
  vec3 head;
  float rake;
  vec3 grip, foot, pivot, bb;
  float crankR, susF, susR;
};
static const BikeGeo BIKE[4] = {{{.410f, .880f, 0}, .420f, {.262f, .925f, .275f}, {-.300f, .400f, .185f}, {-.235f, .425f, 0}, {}, 0, .115f, .105f},
                                {{.520f, .860f, 0}, .660f, {.140f, 1.060f, .335f}, {.420f, .330f, .235f}, {-.270f, .300f, 0}, {}, 0, .120f, .080f},
                                {{.310f, .860f, 0}, .450f, {.215f, .985f, .285f}, {.160f, .262f, .135f}, {-.250f, .300f, 0}, {}, 0, .080f, .070f},
                                {{.342f, .640f, 0}, .270f, {.300f, .955f, .315f}, {}, {-.095f, .285f, 0}, {-.095f, .285f, 0}, .172f, .050f, .046f}};
static int bikeIdx(int kind) { return kind >= VK_SPORTBIKE && kind <= VK_BMX ? kind - VK_SPORTBIKE : 0; }

struct BikeFrame {  // a rigid placement; at() takes points of the straight, unladen bike
  vec3 p;
  quat q;
  vec3 at(vec3 a) const { return p + qrot(q, a); }
  vec3 dir(vec3 a) const { return qrot(q, a); }
  BikeFrame turn(vec3 c, quat r) const {
    quat n = qmul(q, r);
    return {p + qrot(q, c) - qrot(n, c), n};
  }
  BikeFrame shift(vec3 d) const { return {p + qrot(q, d), q}; }
  mat4 mat() const { return mTrans(p) * mQuat(q); }
};
struct BikeRig {
  const BikeGeo *g;
  const VehSpec *s;
  vec3 axis;
  BikeFrame base, body, bars, legs, arm, wheelF, wheelR, crank;  // axis: steering axis, pointing up; base: the bike without tail whips
  explicit BikeRig(const VehS &o) {
    g = &BIKE[bikeIdx(o.kind)];
    s = &VEH[o.kind];
    const vec3 Z{0, 0, 1}, X{1, 0, 0};
    axis = {-sinf(g->rake), cosf(g->rake), 0};
    base = {o.p, o.q};
    if (o.ex[BX_KICK] > 0) base = base.turn({0, 0, 0}, qaxis(X, -.19f * o.ex[BX_KICK]));
    if (float t = o.ex[BX_TABLE]; t != 0) base = base.turn({.05f, .80f, 0}, qmul(qaxis({0, 1, 0}, .35f * t), qaxis(X, 1.25f * t)));
    body = base.turn(g->head, qaxis(axis, o.ex[BX_WHIP]));
    bars = base.turn(g->head, qaxis(axis, -(o.steer + o.ex[BX_BARS])));
    legs = bars.shift(axis * ((o.susp[0] - BIKE_SAG) * g->susF));
    vec3 af{s->axF, s->wheelR, 0}, ar{s->axR, s->wheelR, 0};
    wheelF = legs.turn(af, qaxis(Z, -fmodf(o.spinF, TAU)));
    arm = body.turn(g->pivot, qaxis(Z, -(o.susp[2] - BIKE_SAG) * g->susR / std::max(.2f, g->pivot.x - s->axR)));
    wheelR = arm.turn(ar, qaxis(Z, -fmodf(o.spinR, TAU)));
    crank = body.turn(g->bb, qaxis(Z, -o.ex[BX_CRANK]));
  }
  vec3 grip(int right) const {
    vec3 a = g->grip;
    if (!right) a.z = -a.z;
    return bars.at(a);
  }
  vec3 pedal(int right) const {
    return crank.at(g->bb + vec3{right ? g->crankR : -g->crankR, 0, right ? .135f : -.135f});
  }  // where the ball of the foot goes on the BMX
  vec3 foot(int right) const {
    if (g->crankR > 0) return pedal(right);
    vec3 a = g->foot;
    if (!right) a.z = -a.z;
    return body.at(a);
  }
};

struct BikeKit {  // mesh helpers. q: 2 close up, 1 across the street, 0 far off
  MB m;
  int q;
  BikeKit(Mesh *o, int lod) : m(o), q(lod) {}
  int n(int hi) const { return q == 2 ? hi : q ? std::max(5, hi / 2) : std::max(4, hi / 4); }
  void st(unsigned c, Mat t = M_PLAIN, float r = .5f, float p = 0) { m.st = S(c, t, r, 0, p); }
  void chrome() { st(0xdfe3e6, M_METAL, .14f, 1); }
  void steel() { st(0xa9aeb2, M_METAL, .34f, .85f); }
  void dark() { st(0x2b2d31, M_METAL, .42f, .35f); }
  void rubber() { st(0x17171a, M_RUBBER, .85f); }
  void plastic() { st(0x18181b, M_PLAIN, .48f); }
  void paint(float k = 1) { m.st = S(vec3{k, k, k}, M_CARPAINT, .28f); }

  // Surface of revolution about the z axis through c. pr is (radius, z); walking from +z to -z over the outside gives outward normals.
  void rev(vec3 c, const std::vector<vec2> &pr, int seg) {
    int k = (int)pr.size() - 1;
    std::vector<vec2> nm(k);
    for (int i = 0; i < k; i++) {
      vec2 t = norm(pr[i + 1] - pr[i]);
      nm[i] = {-t.y, t.x};
    }
    for (int i = 0; i < k; i++) {
      vec2 a = nm[i], b = nm[i];
      if (i && dot(nm[i - 1], a) > .55f) a = norm(nm[i - 1] + a);
      if (i + 1 < k && dot(nm[i + 1], b) > .55f) b = norm(nm[i + 1] + b);
      uint32_t base = 0;
      for (int j = 0; j <= seg; j++) {
        float t = TAU * j / seg, x = cosf(t), y = sinf(t);
        uint32_t v = m.vert(c + vec3{x * pr[i].x, y * pr[i].x, pr[i].y}, {x * a.x, y * a.x, a.y}, {t * pr[i].x, pr[i].y});
        m.vert(c + vec3{x * pr[i + 1].x, y * pr[i + 1].x, pr[i + 1].y}, {x * b.x, y * b.x, b.y}, {t * pr[i].x, pr[i + 1].y});
        if (!j) base = v;
      }
      for (int j = 0; j < seg; j++) {
        uint32_t v = base + j * 2;
        m.tri(v, v + 1, v + 3);
        m.tri(v, v + 3, v + 2);
      }
    }
  }
  // Bent tube through p, smoothed; the radius runs from r0 to r1.
  void pipe(const std::vector<vec3> &p, float r0, float r1, int seg, int sub = 5, bool caps = true) {
    std::vector<vec3> c;
    int k = (int)p.size();
    if (k == 2 || q == 0) sub = 1;
    auto P = [&](int i) { return p[std::max(0, std::min(k - 1, i))]; };
    for (int i = 0; i + 1 < k; i++)
      for (int s = 0; s < sub; s++) {
        float t = (float)s / sub, t2 = t * t, t3 = t2 * t;
        c.push_back((P(i) * 2.f + (P(i + 1) - P(i - 1)) * t + (P(i - 1) * 2.f - P(i) * 5.f + P(i + 1) * 4.f - P(i + 2)) * t2 +
                     (P(i) * 3.f - P(i - 1) - P(i + 1) * 3.f + P(i + 2)) * t3) *
                    .5f);
      }
    c.push_back(p.back());
    int N = (int)c.size();
    vec3 d = norm(c[1] - c[0]), u = norm(cross(d, fabsf(d.y) < .9f ? vec3{0, 1, 0} : vec3{1, 0, 0}));
    uint32_t base = 0;
    for (int i = 0; i < N; i++) {
      vec3 e = norm(c[std::min(N - 1, i + 1)] - c[std::max(0, i - 1)]);
      u = norm(projPlane(u, e));
      vec3 w = cross(e, u);
      float r = lerp(r0, r1, (float)i / (N - 1));
      for (int j = 0; j <= seg; j++) {
        float t = TAU * j / seg;
        vec3 nn = u * cosf(t) + w * sinf(t);
        uint32_t v = m.vert(c[i] + nn * r, nn, {t * r, 0});
        if (!i && !j) base = v;
      }
    }
    for (int i = 0; i + 1 < N; i++)
      for (int j = 0; j < seg; j++) {
        uint32_t v = base + i * (seg + 1) + j;
        m.tri(v, v + 1, v + seg + 2);
        m.tri(v, v + seg + 2, v + seg + 1);
      }
    if (caps && q)
      for (int e = 0; e < 2; e++) {
        vec3 o = e ? c[N - 1] : c[0], nn = e ? norm(c[N - 1] - c[N - 2]) : norm(c[0] - c[1]);
        uint32_t v0 = m.vert(o, nn, {0, 0});
        for (int j = 0; j <= seg; j++) {
          uint32_t v = base + (e ? (N - 1) * (seg + 1) : 0) + j;
          Vtx x = m.out->v[v];
          x.n = norm(xdir(m.X, nn));
          m.out->v.push_back(x);
        }
        for (int j = 0; j < seg; j++) m.tri(v0, v0 + 1 + j, v0 + 2 + j);
      }
  }
  void bar(vec3 a, vec3 b, float r, int seg = 8) { m.cyl(a, b, r, r, n(seg), q > 0); }
  // Closed body lofted along x, tail first: each ring is (x, y, half width, half height).
  void hull(const std::vector<vec4> &r, int seg, float pw = .8f, float z = 0) {
    if (r[0].x > r.back().x) return hull({r.rbegin(), r.rend()}, seg, pw, z);
    std::vector<Ring> g;
    for (auto &k : r) g.push_back({{k.x, k.y, z}, {0, 0, k.z}, {0, k.w, 0}, m.st.col, m.st.mat, m.st.rough});
    float e = m.st.param, s = m.st.emis;
    m.loft(g.data(), (int)g.size(), n(seg), true, pw);
    m.st.param = e;
    m.st.emis = s;
  }
  // A print wrapped onto both sides of a hull: rear and front are the ends of its centre line, h its half height. Lettering reads left to right from either
  // side; flip mirrors the picture instead.
  void decal(const std::vector<vec4> &r, float pw, vec2 rear, vec2 front, float h, vec4 uv, bool flip = false) {
    if (!q) return;
    m.st = S(0xffffff, M_SIGN, .3f);
    const int N = q == 2 ? 14 : 6, M = 6;
    for (float z : {-1.f, 1.f}) {
      uint32_t base = (uint32_t)m.out->v.size();
      for (int i = 0; i <= N; i++)
        for (int j = 0; j <= M; j++) {
          float a = (float)i / N, b = (float)j / M, x = lerp(rear.x, front.x, a), y = lerp(rear.y, front.y, a) + (b * 2 - 1) * h;
          size_t k = 0;
          while (k + 2 < r.size() && (r[k + 1].x - x) * (r[0].x - x) > 0) k++;
          float w = sat((x - r[k].x) / (r[k + 1].x - r[k].x));
          vec4 g{x, lerp(r[k].y, r[k + 1].y, w), lerp(r[k].z, r[k + 1].z, w), lerp(r[k].w, r[k + 1].w, w)};
          float sn = clampf((y - g.y) / g.w, -.96f, .96f), c = sqrtf(1 - powf(fabsf(sn), 2 / pw));
          m.vert({x, y, z * (g.z * powf(c, pw) + .0022f)}, norm(vec3{0, sn * 1.1f, z * (.25f + c)}),
                 {lerp(uv.x, uv.z, z > 0 || flip ? a : 1 - a), lerp(uv.y, uv.w, b)});
        }
      for (int i = 0; i < N; i++)
        for (int j = 0; j < M; j++) {
          uint32_t v = base + i * (M + 1) + j;
          m.tri(v, v + 1, v + M + 2);
          m.tri(v, v + M + 2, v + M + 1);
        }
    }
  }
  // Curved panel over the unit square, seen from both sides; the inside is dark.
  template <class F>
  void skin(int nu, int nv, F P, bool inside = true) {
    Finish out = m.st;
    nu = n(nu);
    nv = n(nv);
    for (int side = 0; side < (inside && q ? 2 : 1); side++) {
      if (side) m.st = S(0x141416, M_PLAIN, .8f);
      uint32_t base = (uint32_t)m.out->v.size();
      const float e = .01f;
      for (int j = 0; j <= nv; j++)
        for (int i = 0; i <= nu; i++) {
          float u = (float)i / nu, v = (float)j / nv;
          vec3 p = P(u, v), du = P(std::min(1.f, u + e), v) - P(std::max(0.f, u - e), v), dv = P(u, std::min(1.f, v + e)) - P(u, std::max(0.f, v - e)),
               nn = norm(cross(du, dv));
          if (side) {
            nn = -nn;
            p += nn * .004f;
          }
          m.vert(p, nn, {p.x, p.y});
        }
      for (int j = 0; j < nv; j++)
        for (int i = 0; i < nu; i++) {
          uint32_t v = base + j * (nu + 1) + i;
          m.tri(v, v + 1, v + nu + 2);
          m.tri(v, v + nu + 2, v + nu + 1);
        }
    }
    m.st = out;
  }
  void rbox(vec3 c, vec3 h, float r, float pitch = 0) {
    mat4 X = m.X;
    m.X = X * mTrans(c) * mQuat(qaxis({0, 0, 1}, pitch));
    if (q == 2)
      m.roundBox({0, 0, 0}, h, r);
    else
      m.box({0, 0, 0}, h);
    m.X = X;
  }
  void bolt(vec3 c, float s, float r = .006f) {
    if (q < 2) return;
    m.cyl(c, c + vec3{0, 0, s * .005f}, r, r * .8f, 6);
  }
  void sticker(vec3 a, vec3 r, vec3 u, vec4 uv, vec3 tint = {1, 1, 1}) {
    if (!q) return;
    m.st = S(tint, M_SIGN, .4f);
    m.quadUV(a, a + r, a + r + u, a + u, uv);
  }

  // ---- wheels, built round the origin with the axle along z ----
  void tyre(vec3 c, float r, float hw, float rim, bool wall = false) {
    std::vector<vec2> p;
    int k = q == 2 ? 9 : q ? 6 : 4;
    float mid = (r + rim) * .5f + (r - rim) * .06f, a0 = 2.15f;
    for (int i = 0; i <= k; i++) {
      float a = lerp(a0, -a0, (float)i / k);
      p.push_back({mid + (r - mid) * cosf(a), hw * sinf(a) * (fabsf(a) > PI / 2 ? .96f : 1.f)});
    }
    rubber();
    int sg = q == 2 ? 38 : q ? 20 : 12;
    rev(c, p, sg);
    if (wall && q) {
      st(0xb98e58, M_RUBBER, .8f);
      for (float s : {1.f, -1.f})
        rev(c,
            s > 0 ? std::vector<vec2>{{rim + .002f, hw * .80f}, {rim + (r - rim) * .52f, hw * 1.015f}}
                  : std::vector<vec2>{{rim + (r - rim) * .52f, -hw * 1.015f}, {rim + .002f, -hw * .80f}},
            sg);
    }
  }
  void rimRing(vec3 c, float r, float hw) {
    int sg = q == 2 ? 34 : q ? 18 : 10;
    float t = q ? .012f : .010f;
    rev(c, {{r - t * 1.3f, hw * .55f}, {r - t * .5f, hw * .86f}, {r + t * .45f, hw * .90f}, {r + t * .45f, hw * .62f}}, sg);
    rev(c,
        {{r + t * .45f, -hw * .62f},
         {r + t * .45f, -hw * .90f},
         {r - t * .5f, -hw * .86f},
         {r - t * 1.3f, -hw * .55f},
         {r - t * 1.6f, 0},
         {r - t * 1.3f, hw * .55f}},
        sg);
  }
  void disc(vec3 c, float r, float r0, unsigned carrier) {  // drilled brake disc on a spider
    steel();
    rev(c, {{r0, .0025f}, {r, .0025f}, {r, -.0025f}, {r0, -.0025f}, {r0, .0025f}}, n(40));
    if (q < 2) return;
    m.st = S(0x202225, M_PLAIN, .6f);
    for (int k = 0; k < 24; k++) {
      float a = TAU * k / 24, rr = lerp(r0, r, k & 1 ? .32f : .70f);
      vec3 o = c + vec3{cosf(a) * rr, sinf(a) * rr, 0}, u = vec3{cosf(a), sinf(a), 0} * .0052f, w{-u.y, u.x, 0};
      for (float z : {.0029f, -.0029f}) {
        vec3 e = o + vec3{0, 0, z}, w2 = w * sgn(z);
        m.quad(e - u, e - w2, e + u, e + w2);
      }
    }
    st(carrier, M_METAL, .35f, .7f);
    for (int k = 0; k < 6; k++) {
      float a = TAU * k / 6;
      vec3 d{cosf(a), sinf(a), 0};
      m.cyl(c + d * .03f, c + d * (r0 + .006f), .0062f, .005f, 5);
    }
  }
  void cast(vec3 c, float r, float hw, unsigned col, int spokes) {  // cast alloy wheel with paired spokes
    st(col, M_METAL, .30f, .55f);
    rimRing(c, r, hw);
    rev(c, {{.0f, hw * .62f}, {.034f, hw * .62f}, {.040f, hw * .42f}, {.040f, -hw * .42f}, {.034f, -hw * .62f}, {0, -hw * .62f}}, n(18));
    if (!q) {
      rev(c, {{0, .006f}, {r, .006f}, {r, -.006f}, {0, -.006f}}, 10);
      return;
    }
    for (int k = 0; k < spokes; k++) {
      float a = TAU * k / spokes;
      for (float s : {-1.f, 1.f}) {
        float a0 = a + s * .10f, a1 = a + s * .19f;
        vec3 d0{cosf(a0), sinf(a0), 0}, d1{cosf(a1), sinf(a1), 0}, p0 = c + d0 * .030f, p1 = c + d1 * (r - .008f), t = norm(p1 - p0), w = cross({0, 0, 1}, t);
        Ring g[] = {{p0, w * .013f, {0, 0, hw * .42f}, m.st.col, M_METAL, .3f},
                    {lerp(p0, p1, .5f), w * .0085f, {0, 0, hw * .26f}, m.st.col, M_METAL, .3f},
                    {p1, w * .012f, {0, 0, hw * .46f}, m.st.col, M_METAL, .3f}};
        m.loft(g, 3, q == 2 ? 8 : 5, false, .55f);
        m.st.param = .55f;
      }
    }
  }
  void wire(vec3 c, float r, float hw, int spokes, float hub, float hubW) {  // laced spokes between two hub flanges and the rim
    chrome();
    rimRing(c, r, hw);
    steel();
    rev(c,
        {{0, hubW + .012f},
         {.008f, hubW + .012f},
         {.010f, hubW},
         {hub, hubW},
         {hub, hubW - .005f},
         {hub * .55f, hubW - .010f},
         {hub * .55f, -hubW + .010f},
         {hub, -hubW + .005f},
         {hub, -hubW},
         {.010f, -hubW},
         {.008f, -hubW - .012f},
         {0, -hubW - .012f}},
        n(16));
    int k0 = q == 2 ? 1 : q ? 2 : 5;
    m.st = S(0xc9cdd1, M_METAL, .25f, 0, .9f);
    if (!q) spokes = 20;
    for (int k = 0; k < spokes; k += k0) {
      float a = TAU * k / spokes, off = (k / 2 & 1 ? 1.f : -1.f) * .62f, s = k & 1 ? 1.f : -1.f;
      vec3 p0 = c + vec3{cosf(a + off) * hub * .92f, sinf(a + off) * hub * .92f, s * (hubW - .003f)},
           p1 = c + vec3{cosf(a) * (r - .006f), sinf(a) * (r - .006f), s * hw * .12f};
      m.cyl(p0, p1, .0016f * (q == 2 ? 1.f : 1.7f), .0016f * (q == 2 ? 1.f : 1.7f), q == 2 ? 4 : 3, false);
    }
  }
  void chain(vec3 a, float ra, vec3 b, float rb, float z) {  // both runs between two sprockets
    dark();
    vec3 d = norm(b - a);
    vec3 u{-d.y, d.x, 0};
    for (float s : {1.f, -1.f}) {
      vec3 p = a + u * (ra * s), e = b + u * (rb * s);
      p.z = e.z = z;
      mat4 X = m.X;
      vec3 w = e - p;
      float L = len(w);
      m.X = X * mTrans((p + e) * .5f) * mQuat(qbasis(w, {0, 1, 0}));
      m.box({0, 0, 0}, {L * .5f, .0055f, .0045f});
      if (q == 2) {
        steel();
        int k = (int)(L / .030f);
        for (int i = 0; i < k; i++) m.box({-L * .5f + (i + .5f) * L / k, 0, 0}, {.0065f, .0062f, .0052f});
        dark();
      }
      m.X = X;
    }
  }
  void sprocket(vec3 c, float r, int teeth, unsigned col) {
    st(col, M_METAL, .35f, .75f);
    rev(c, {{r * .30f, .0022f}, {r, .0022f}, {r, -.0022f}, {r * .30f, -.0022f}}, q == 2 ? teeth : n(24));
    if (q < 2) return;
    for (int k = 0; k < teeth; k++) {
      float a = TAU * k / teeth;
      vec3 d{cosf(a), sinf(a), 0};
      m.cyl(c + d * (r - .002f), c + d * (r + .006f), .0032f, .0010f, 4, false);
    }
    dark();
    for (int k = 0; k < 5; k++) {
      float a = TAU * k / 5;
      vec3 o = c + vec3{cosf(a) * r * .66f, sinf(a) * r * .66f, 0};
      m.cyl(o - vec3{0, 0, .003f}, o + vec3{0, 0, .003f}, r * .15f, r * .15f, 9);
    }
  }
  void lever(vec3 g, float s, float rx) {  // brake or clutch lever in front of a grip
    if (!q) return;
    steel();
    pipe({g + vec3{.022f, -.004f, -s * .075f}, g + vec3{.058f, -.010f, -s * .035f}, g + vec3{.062f, -.014f, s * .030f}, g + vec3{.056f, -.014f, s * .075f}},
         .0052f, .0040f, 6, 4);
    dark();
    m.cyl(g + vec3{0, 0, -s * .100f}, g + vec3{0, 0, -s * .070f}, rx + .008f, rx + .008f, n(10));
  }
  void mirror(vec3 a, vec3 c, float w, float h, bool round) {
    if (!q) return;
    dark();
    pipe({a, lerp(a, c, .55f) + vec3{0, .012f, 0}, c}, .0055f, .0045f, 6, 4);
    plastic();
    mat4 X = m.X;
    m.X = X * mTrans(c) * mQuat(qaxis({0, 1, 0}, c.z > 0 ? -.16f : .16f));
    if (round)
      m.cyl({.012f, 0, 0}, {-.012f, 0, 0}, w * .8f, w, n(16));
    else {
      Ring g[] = {{{.030f, 0, 0}, {0, 0, w * .55f}, {0, h * .55f, 0}, m.st.col, M_PLAIN, .4f},
                  {{.008f, 0, 0}, {0, 0, w}, {0, h, 0}, m.st.col, M_PLAIN, .4f},
                  {{-.012f, 0, 0}, {0, 0, w}, {0, h, 0}, m.st.col, M_PLAIN, .4f}};
      m.loft(g, 3, n(14), true, .6f);
    }
    m.st = S(0xb9c4cc, M_METAL, .04f, 0, 1);
    if (round)
      m.cyl({-.0125f, 0, 0}, {-.0135f, 0, 0}, w * .88f, w * .88f, n(16));
    else
      m.box({-.0125f, 0, 0}, {.0012f, h * .74f, w * .80f});
    m.X = X;
  }
  void blinker(vec3 a, vec3 c) {
    if (!q) return;
    dark();
    m.cyl(a, c, .005f, .005f, 5);
    m.st = S(0xf08a1c, M_PLAIN, .25f, .12f);
    m.ball(c, {.020f, .015f, .013f}, n(10), n(7));
  }
  void plate(vec3 c, float tilt) {
    if (!q) return;
    mat4 X = m.X;
    m.X = X * mTrans(c) * mQuat(qaxis({0, 0, 1}, tilt));
    dark();
    m.box({.004f, 0, 0}, {.002f, .055f, .094f});
    m.st = S(0xffffff, M_SIGN, .45f);
    m.quadUV({0, -.050f, -.089f}, {0, -.050f, .089f}, {0, .050f, .089f}, {0, .050f, -.089f}, tPlate);
    m.X = X;
  }
  inline static vec4 tPlate, tShuriken, t900, tNight, tCiao, tBmx, tRace, tFlame;
};
// Printed parts: runs once while the sign atlas is being painted.
static void paintBikes() {
  auto &A = gAtlas;
  BikeKit::tPlate = A.add(178, 100, [](Paint &p) {
    p.all(0xf2f2ee);
    p.fill(0x1b3f8f, 0, 78, 178, 22);
    p.fill(0xc8a02a, 0, 75, 178, 3);
    p.text("NEW YORK", F_HELV, 15, 89, 89, 0xffffff, 150);
    p.text("47MC02", F_COND, 58, 89, 40, 0x1b2c5c, 160);
    p.frame(0x9a9a96, 1, 2);
  });
  BikeKit::tShuriken = A.add(420, 72, [](Paint &p) { p.text("SHURIKEN", F_FUTURA, 66, 210, 36, 0xffffff, 404, 0, 0x101014, 5); });
  BikeKit::t900 = A.add(190, 72, [](Paint &p) { p.text("900R", F_FUTURA, 66, 95, 36, 0xf2f2ee, 176, 0, 0x101014, 5); });
  BikeKit::tNight = A.add(330, 96, [](Paint &p) { p.text("Night Shift", F_BRUSH, 82, 165, 46, 0xf0d28a, 310, 0, 0x201408, 4); });
  BikeKit::tCiao = A.add(200, 96, [](Paint &p) { p.text("Ciao", F_BRUSH, 100, 100, 46, 0xdfe3e6, 180, 0, 0x303438, 2); });
  BikeKit::tBmx = A.add(330, 64, [](Paint &p) { p.text("RUCKUS", F_IMPACT, 60, 165, 32, 0xffffff, 318, 0, 0x111114, 5); });
  BikeKit::tRace = A.add(150, 150, [](Paint &p) {
    p.all(0xf5c518);
    p.frame(0x111114, 5, 9);
    p.text("47", F_IMPACT, 104, 75, 68, 0x111114, 126);
    p.text("HELL'S KITCHEN", F_COND, 17, 75, 130, 0x111114, 130);
  });
  BikeKit::tFlame = A.add(360, 150, [](Paint &p) {
    for (int k = 0; k < 2; k++) {
      unsigned c = k ? 0xffc81e : 0xf0561a;
      float s = k ? .72f : 1;
      std::vector<vec2> v;
      v.push_back({360, 75 - 62 * s});
      for (int i = 0; i < 5; i++) {
        float y0 = lerp(75 - 62 * s, 75 + 62 * s, i / 5.f), y1 = lerp(75 - 62 * s, 75 + 62 * s, (i + 1) / 5.f),
              L = (i == 2  ? 20.f
                   : i & 1 ? 70.f
                           : 130.f) +
                  (k ? 90 : 0);
        v.push_back({L + 130, y0 + 3});
        v.push_back({L, (y0 + y1) * .5f + (i - 2) * 4.f});
        v.push_back({L + 120, y1 - 3});
        if (i < 4) v.push_back({L + 175, y1});
      }
      v.push_back({360, 75 + 62 * s});
      p.poly(c, v);
    }
  });
}

struct BikeArt {
  GpuMesh part[4][BP_N][3];
  int verts[4][3] = {};
  void init() {
    for (int b = 0; b < 4; b++)
      for (int q = 0; q < 3; q++) {
        Mesh m[BP_N];
        std::vector<BikeKit> k;
        for (auto &x : m) k.emplace_back(&x, q);
        if (b == 0)
          sport(k.data());
        else if (b == 1)
          chopper(k.data());
        else if (b == 2)
          scooter(k.data());
        else
          bmx(k.data());
        for (int i = 0; i < BP_N; i++)
          if (!m[i].i.empty()) {
            part[b][i][q].upload(m[i]);
            verts[b][q] += (int)m[i].v.size() * (i == BP_PEDAL ? 2 : 1);
          }
      }
  }

  // A 900 cc sports machine: alloy twin-spar frame, full fairing, upside-down fork, underslung four-into-one with a can on the right.
  static void sport(BikeKit *k) {
    const VehSpec &s = VEH[VK_SPORTBIKE];
    const BikeGeo &g = BIKE[0];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .060f, .222f);
      w.cast(af, .218f, .050f, 0xd9a83a, 5);
      for (float z : {-.072f, .072f}) w.disc(af + vec3{0, 0, z}, .155f, .105f, 0xc9a24a);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .092f, .222f);
      w.cast(ar, .218f, .078f, 0xd9a83a, 5);
      w.disc(ar + vec3{0, 0, .098f}, .110f, .072f, 0x9a9ea2);
      w.sprocket(ar + vec3{0, 0, -.108f}, .098f, 42, 0xb8a05a);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z}, t = b + ax * .36f;
        f.chrome();
        f.bar(b, t, .021f, 12);
        f.dark();
        f.rbox(af + vec3{0, .0f, z}, {.030f, .042f, .017f}, .010f, g.rake);
        vec3 c = af + vec3{-.110f, .085f, z * .92f};
        f.st(0xc9a24a, M_METAL, .3f, .8f);
        f.rbox(c, {.024f, .050f, .022f}, .010f, .5f);
        f.bolt(c + vec3{0, .02f, z > 0 ? .022f : -.022f}, sgn(z));
        f.bolt(c + vec3{0, -.02f, z > 0 ? .022f : -.022f}, sgn(z));
      }
      f.dark();
      f.bar(af - vec3{0, 0, .115f}, af + vec3{0, 0, .115f}, .012f);
      f.paint();
      f.skin(16, 10, [&](float u, float v) {
        float a = lerp(.10f, 2.35f, u), t = (v - .5f) * 2, w = .074f * smooth(-.02f, .16f, std::min(u, 1.05f - u));
        float r = .326f - .030f * powf(fabsf(t), 2.6f);
        return af + vec3{cosf(a) * r, sinf(a) * r, t * w};
      });
      f.plastic();
      for (float z : {-.082f, .082f}) f.bar(af + vec3{.02f, .10f, z}, af + vec3{.04f, .31f, z * .85f}, .008f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.098f, .098f}) {
        vec3 b = af + vec3{-.012f, .02f, z};
        f.st(0xd6a53a, M_METAL, .26f, .85f);
        f.bar(b + ax * .30f, b + ax * .635f, .027f, 14);
        f.chrome();
        f.bar(b + ax * .635f, b + ax * .650f, .020f, 10);
      }
      f.dark();
      f.rbox(g.head + ax * -.10f + vec3{.045f, 0, 0}, {.050f, .016f, .128f}, .008f, g.rake);
      f.rbox(g.head + ax * .055f + vec3{.045f, 0, 0}, {.045f, .011f, .126f}, .006f, g.rake);
      f.steel();
      f.bar(g.head - ax * .13f, g.head + ax * .075f, .020f, 10);
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, g.grip.z * z}, in = gp + vec3{.055f, .012f, -z * .165f}, d = norm(gp - in);
        f.dark();
        f.bar(in, gp + d * .05f, .011f, 8);
        f.rubber();
        f.m.cyl(gp - d * .062f, gp + d * .062f, .0165f, .0165f, f.n(12));
        f.steel();
        f.m.cyl(gp + d * .062f, gp + d * .080f, .0165f, .013f, f.n(10));
        f.lever(gp, z, .013f);
        if (q) {
          f.st(0x5a4a20, M_PLAIN, .3f);
          if (z > 0) f.m.cyl(in + vec3{.03f, .03f, 0}, in + vec3{.03f, .07f, 0}, .018f, .018f, f.n(10));
          f.plastic();
          f.rbox(gp - d * .088f + vec3{0, .006f, 0}, {.016f, .020f, .018f}, .005f);
          f.pipe(
              {gp - d * .09f + vec3{.02f, 0, 0}, gp + vec3{.12f, -.02f, -z * .10f}, g.head + vec3{.10f, -.10f, z * .06f}, g.head + vec3{.02f, -.26f, z * .06f}},
              .0036f, .0036f, 5, 5, false);
        }
      }
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0xb2b7bb, M_METAL, .34f, .7f);
      for (float z : {-1.f, 1.f}) {
        Ring gg[4];
        vec3 P[] = {g.pivot + vec3{0, 0, z * .070f}, g.pivot + vec3{-.12f, .0f, z * .105f}, ar + vec3{.13f, .012f, z * .128f}, ar + vec3{-.055f, 0, z * .126f}};
        float h[] = {.030f, .040f, .032f, .024f};
        for (int i = 0; i < 4; i++) gg[i] = {P[i], {0, h[i], 0}, {0, 0, .016f}, a.m.st.col, M_METAL, .34f};
        a.m.loft(gg, 4, a.n(12), true, .45f);
        a.m.st.param = .7f;
        if (q) {
          a.dark();
          a.rbox(ar + vec3{-.02f, 0, z * .144f}, {.030f, .014f, .004f}, .003f);
          a.steel();
          a.m.cyl(ar + vec3{0, 0, z * .142f}, ar + vec3{0, 0, z * .156f}, .015f, .013f, 6);
          a.st(0xb2b7bb, M_METAL, .34f, .7f);
        }
      }
      a.rbox(g.pivot + vec3{-.115f, 0, 0}, {.030f, .032f, .100f}, .010f);
      a.chain({.0f + g.pivot.x + .10f, g.pivot.y - .005f, 0}, .036f, ar, .098f, -.108f);
      a.plastic();
      a.skin(9, 6, [&](float u, float v) {
        float t = lerp(.55f, 2.0f, u), z = (v - .5f) * .196f;
        return ar + vec3{cosf(t) * .328f, sinf(t) * .328f - .012f * fabsf(z) * 8, z};
      });
      a.rbox({(g.pivot.x + ar.x) * .5f + .03f, g.pivot.y + .068f, -.112f}, {.20f, .010f, .014f}, .006f, .17f);
      if (q) {
        a.dark();
        a.rbox(ar + vec3{.10f, .105f, .095f}, {.034f, .026f, .020f}, .008f, .4f);
      }
    }
    BikeKit &b = k[BP_BODY];
    // frame, engine and plumbing
    b.st(0xc3c7ca, M_METAL, .32f, .75f);
    for (float z : {-1.f, 1.f}) {
      Ring r[5];
      vec3 P[] = {{.375f, .845f, z * .055f}, {.250f, .775f, z * .125f}, {.040f, .640f, z * .150f}, {-.150f, .520f, z * .140f}, {-.235f, .385f, z * .118f}};
      float h[] = {.050f, .046f, .044f, .046f, .060f};
      for (int i = 0; i < 5; i++) {
        vec3 d = norm(P[std::min(4, i + 1)] - P[std::max(0, i - 1)]);
        r[i] = {P[i], norm(vec3{-d.y, d.x, 0}) * h[i], {0, 0, .016f}, b.m.st.col, M_METAL, .32f};
      }
      b.m.loft(r, 5, b.n(12), true, .40f);
      b.m.st.param = .75f;
      b.bolt({-.235f, .425f, z * .134f}, z, .017f);
    }
    b.dark();
    b.rbox({-.02f, .400f, 0}, {.215f, .105f, .115f}, .035f);
    b.rbox({.105f, .565f, 0}, {.095f, .125f, .145f}, .020f, -.38f);
    b.rbox({.150f, .680f, 0}, {.080f, .030f, .150f}, .015f, -.38f);
    b.rbox({.04f, .262f, 0}, {.150f, .050f, .078f}, .025f);
    if (q) {
      b.steel();
      for (float z : {-1.f, 1.f}) {
        b.rev({z > 0 ? -.085f : .070f, .405f, z * .118f},
              z > 0 ? std::vector<vec2>{{0, .040f}, {.060f, .038f}, {.085f, .022f}, {.092f, 0}}
                    : std::vector<vec2>{{.074f, 0}, {.068f, -.020f}, {.048f, -.032f}, {0, -.034f}},
              b.n(24));
        for (int i = 0; i < 7; i++) {
          float t = TAU * i / 7;
          b.bolt({(z > 0 ? -.085f : .070f) + cosf(t) * .078f, .405f + sinf(t) * .078f, z * .130f}, z, .006f);
        }
      }
    }
    if (q) {
      b.st(0x1a1b1e, M_METAL, .6f, .2f);
      for (int i = 0; i < 7; i++) b.rbox({.100f + .012f * i - .010f, .500f + .030f * i, 0}, {.092f, .005f, .152f}, .003f, -.38f);
    }
    b.st(0x232428, M_PLAIN, .7f);
    b.rbox({.325f, .570f, 0}, {.022f, .150f, .104f}, .008f, -.12f);
    if (q == 2) {
      b.st(0x3a3c40, M_METAL, .5f, .4f);
      for (int i = 0; i < 14; i++) b.m.box({.350f - .012f * (i - 7) * .1f, .430f + i * .021f, 0}, {.0035f, .003f, .098f});
    }
    b.st(0x9a8c74, M_METAL, .30f, .85f);
    if (q)
      for (float z : {-.108f, -.036f, .036f, .108f})
        b.pipe({{.190f, .610f, z}, {.265f, .565f, z}, {.290f, .420f, z * .9f}, {.250f, .270f, z * .6f}, {.130f, .200f, z * .35f + .02f}, {.0f, .192f, .030f}},
               .019f, .020f, b.n(10), 4, false);
    b.pipe({{.02f, .192f, .030f}, {-.16f, .200f, .060f}, {-.330f, .285f, .118f}, {-.450f, .375f, .150f}}, .026f, .026f, b.n(12), 5);
    {
      vec3 a{-.440f, .368f, .150f}, e{-.880f, .600f, .178f};
      b.st(0x34363a, M_METAL, .28f, .6f);
      Ring r[5];
      vec3 d = norm(e - a), v = norm(vec3{-d.y, d.x, 0});
      float t[] = {0, .06f, .10f, .92f, 1}, w[] = {.028f, .040f, .056f, .056f, .046f};
      for (int i = 0; i < 5; i++)
        r[i] = {lerp(a, e, t[i]), v * w[i] * 1.12f, {0, 0, w[i] * .92f}, i < 2 || i > 3 ? rgb(0xb0b4b8) : rgb(0x26282c), M_METAL, .3f};
      b.m.loft(r, 5, b.n(18));
      b.m.st = S(0x08080a, M_PLAIN, .9f);
      b.m.cyl(e + d * .001f, e + d * .004f, .030f, .030f, b.n(12));
      if (q) {
        b.steel();
        vec3 c = lerp(a, e, .62f);
        b.m.cyl(c - d * .012f, c + d * .012f, .0605f, .0605f, b.n(18), false);
        b.bar(c + v * .05f, {-.42f, .70f, .125f}, .008f, 6);
      }
    }
    // tank, seat and tail
    b.paint();
    b.hull({{-.150f, .800f, .070f, .040f},
            {-.120f, .822f, .098f, .066f},
            {-.040f, .848f, .128f, .092f},
            {.060f, .868f, .150f, .106f},
            {.160f, .872f, .156f, .104f},
            {.250f, .862f, .138f, .090f},
            {.320f, .846f, .100f, .066f},
            {.360f, .832f, .050f, .040f}},
           24, .78f);
    if (q) {
      b.steel();
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.130f, .977f, 0}) * mQuat(qaxis({1, 0, 0}, PI / 2));
      b.rev({0, 0, 0}, {{0, .0f}, {.030f, .0f}, {.036f, .008f}}, b.n(20));
      b.dark();
      b.rev({0, 0, 0}, {{.036f, .008f}, {.040f, .012f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x1b1b1e, M_CLOTH, .7f);
    b.hull({{-.460f, .842f, .110f, .020f},
            {-.420f, .822f, .128f, .030f},
            {-.330f, .804f, .134f, .032f},
            {-.220f, .798f, .120f, .032f},
            {-.130f, .806f, .080f, .030f}},
           18, .7f);
    b.hull({{-.790f, .952f, .060f, .016f},
            {-.740f, .950f, .086f, .026f},
            {-.600f, .922f, .098f, .030f},
            {-.500f, .896f, .096f, .028f},
            {-.465f, .880f, .080f, .018f}},
           16, .7f);
    b.paint();
    {
      const std::vector<vec4> tail = {{-1.000f, .925f, .030f, .020f}, {-.960f, .918f, .066f, .034f}, {-.860f, .895f, .098f, .054f},
                                      {-.700f, .855f, .122f, .066f},  {-.520f, .800f, .132f, .066f}, {-.360f, .748f, .126f, .054f},
                                      {-.220f, .712f, .105f, .040f}};
      b.hull(tail, 20, .72f);
      b.decal(tail, .72f, {-.80f, .880f}, {-.56f, .812f}, .034f, BikeKit::t900);
    }
    b.plastic();
    b.hull({{-.90f, .815f, .040f, .020f}, {-.70f, .770f, .080f, .034f}, {-.45f, .715f, .090f, .040f}, {-.30f, .670f, .090f, .040f}}, 10, .6f);
    b.pipe({{-.86f, .820f, 0}, {-.94f, .770f, 0}, {-1.000f, .690f, 0}}, .018f, .012f, b.n(6), 3);
    b.plate({-1.012f, .665f, 0}, -.30f);
    for (float z : {-1.f, 1.f}) b.blinker({-.93f, .800f, 0}, {-.95f, .790f, z * .115f});
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.hull({{-1.008f, .922f, .034f, .013f}, {-.985f, .921f, .060f, .017f}, {-.955f, .919f, .072f, .012f}}, 12, .6f);
    // fairing: nose, windscreen, side panels with a dark vent, belly pan
    b.paint();
    b.hull({{.300f, .850f, .150f, .060f},
            {.400f, .858f, .182f, .082f},
            {.500f, .852f, .184f, .098f},
            {.600f, .826f, .156f, .096f},
            {.690f, .792f, .104f, .072f},
            {.745f, .768f, .048f, .038f},
            {.758f, .762f, .012f, .012f}},
           26, .80f);
    b.plastic();
    b.hull({{.290f, .850f, .138f, .050f}, {.302f, .850f, .149f, .059f}}, 26, .80f);
    b.hull({{.22f, .790f, .120f, .040f}, {.44f, .800f, .150f, .050f}}, 14, .7f);
    b.m.st = S(0x1d242b, M_PLAIN, .04f);
    b.skin(
        10, 12,
        [&](float u, float v) {
          float a = (u - .5f) * 2.5f, w = lerp(.150f, .098f, v * v), x = lerp(.610f, .350f, v), y = lerp(.918f, 1.082f, sinf(v * 1.45f));
          return vec3{x - .085f * (1 - cosf(a)) * lerp(1.2f, .8f, v), y - .02f * (1 - cosf(a)), w * sinf(a) * 1.02f};
        },
        false);
    for (float z : {-1.f, 1.f}) {
      b.m.st = S(0xdfe8ee, M_PLAIN, .06f, .05f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.700f, .812f, z * .068f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
      b.m.ball({0, 0, 0}, {.022f, .026f, .050f}, b.n(14), b.n(8));
      if (q) {
        b.plastic();
        b.m.ball({-.007f, 0, 0}, {.022f, .034f, .060f}, b.n(14), b.n(8));
      }
      b.m.X = X;
      auto side = [&](float u, float v) {
        static const vec2 zp[] = {{0, .146f}, {.14f, .176f}, {.42f, .200f}, {.60f, .176f}, {.85f, .166f}, {1, .136f}};
        int k = 0;
        while (k < 4 && v > zp[k + 1].x) k++;
        float w = lerp(zp[k].y, zp[k + 1].y, sat((v - zp[k].x) / (zp[k + 1].x - zp[k].x))), xf = .672f - .52f * v + .205f * v * v,
              xr = .075f - .09f * v - .25f * v * v + .030f * sinf(v * PI * 3) * v;
        return vec3{lerp(xf, xr, u), .812f - .555f * v + .018f * sinf(u * PI) * v, z * w * (1 - .34f * (1 - u) * (1 - u)) - z * .012f * u * u};
      };
      b.paint();
      if (z > 0)
        b.skin(16, 14, side);
      else
        b.skin(16, 14, [&](float u, float v) { return side(1 - u, v); });
      if (q) {
        auto on = [&](float u, float v, float h) {
          vec3 p = side(u, v);
          p.z += z * h;
          return p;
        };
        auto patch = [&](float u0, float u1, float v0, float v1, float sk, float h) {
          b.skin(
              8, 4,
              [&](float u, float v) {
                float uu = z > 0 ? u : 1 - u, vv = lerp(v0, v1, v);
                return on(lerp(u0, u1, uu) + sk * (vv - v0), vv, h);
              },
              false);
        };
        b.st(0x101013, M_PLAIN, .6f);
        for (int i = 0; i < 3; i++) patch(.50f + .13f * i, .585f + .13f * i, .44f, .62f - .03f * i, .55f, .004f);
        b.m.st = S(0xf4f4f0, M_PLAIN, .22f);
        patch(.0f, 1.f, .70f, .735f, 0, .0030f);
        b.st(0x141416, M_PLAIN, .22f);
        patch(.0f, 1.f, .735f, 1.f, 0, .0030f);
        b.m.st = S(0xffffff, M_SIGN, .4f);
        uint32_t base = (uint32_t)b.m.out->v.size();
        const int N = 8;
        for (int i = 0; i <= N; i++)
          for (int j = 0; j < 2; j++) {
            float f = (float)i / N, u = z > 0 ? lerp(.88f, .24f, f) : lerp(.24f, .88f, f), v = j ? .165f : .315f;
            vec4 t = BikeKit::tShuriken;
            b.m.vert(on(u + .12f * (v - .2f), v, .005f), {0, 0, z}, {lerp(t.x, t.z, f), j ? t.w : t.y});
          }
        for (int i = 0; i < N; i++) {
          uint32_t v = base + i * 2;
          b.m.tri(v, v + 2, v + 3);
          b.m.tri(v, v + 3, v + 1);
        }
      }
      b.mirror({.500f, .930f, z * .150f}, {.440f, 1.010f, z * .300f}, .066f, .034f, false);
      b.blinker({.56f, .800f, z * .165f}, {.555f, .800f, z * .205f});
      // rear-set peg, heel plate and pedal
      b.steel();
      b.rbox({-.285f, .450f, z * .140f}, {.030f, .055f, .005f}, .004f, .5f);
      b.rubber();
      b.bar({-.300f, .400f, z * .140f}, {-.300f, .400f, z * .225f}, .010f, 8);
      if (q) {
        b.steel();
        b.pipe({{-.29f, .43f, z * .15f}, {-.22f, .405f, z * .155f}, {-.165f, .400f, z * .165f}}, .006f, .005f, 6, 3);
        b.rubber();
        b.bar({-.165f, .400f, z * .150f}, {-.165f, .400f, z * .195f}, .008f, 6);
      }
    }
    b.paint(.12f);
    b.hull(
        {{-.200f, .235f, .115f, .040f}, {-.02f, .190f, .125f, .055f}, {.180f, .195f, .110f, .060f}, {.300f, .245f, .070f, .045f}, {.360f, .280f, .030f, .020f}},
        14, .7f);
    if (q) {
      b.plastic();
      b.rbox({.420f, .945f, 0}, {.022f, .035f, .085f}, .010f, .55f);
      b.m.st = S(0xe9ede6, M_PLAIN, .3f, .12f);
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.408f, .962f, 0}) * mQuat(qaxis({0, 0, 1}, .55f + PI));
      for (float z : {-.038f, .038f}) b.m.cyl({.010f, 0, z}, {.012f, 0, z}, .028f, .028f, b.n(16));
      b.m.X = X;
      b.steel();
      b.bar({-.10f, .52f, 0}, {-.32f, .66f, 0}, .012f, 8);
      b.st(0xd8b01a, M_METAL, .3f, .5f);
      if (q == 2)
        for (int i = 0; i < 9; i++) {
          vec3 a = lerp(vec3{-.13f, .54f, 0}, vec3{-.29f, .642f, 0}, i / 9.f);
          b.m.cyl(a, a + vec3{-.010f, .0065f, 0}, .026f, .026f, 12);
        }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.dark();
      t.pipe({{0, .30f, -.110f}, {.02f, .15f, -.150f}, {.035f, .020f, -.215f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.05f, .010f, -.222f}, {.030f, .007f, .016f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      for (float z : {-1.f, 1.f}) {
        t.m.X = mTrans({.705f, .813f, z * .069f}) * mQuat(qmul(qaxis({0, 1, 0}, -z * .62f), qaxis({0, 0, 1}, .52f)));
        t.m.ball({0, 0, 0}, {.021f, .024f, .046f}, t.n(12), t.n(8));
      }
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.hull({{-1.012f, .922f, .036f, .014f}, {-.985f, .921f, .062f, .018f}, {-.955f, .919f, .073f, .013f}}, 12, .6f);
    }
  }

  // A long, low custom: raked fork, wire wheels, finned V-twin, shotgun pipes and a sissy bar.
  static void chopper(BikeKit *k) {
    const VehSpec &s = VEH[VK_CHOPPER];
    const BikeGeo &g = BIKE[1];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    {
      BikeKit &w = k[BP_WHEEL_F];
      w.tyre(af, s.wheelR, .046f, .262f);
      w.wire(af, .258f, .038f, 40, .040f, .045f);
      w.disc(af + vec3{0, 0, -.062f}, .130f, .085f, 0xc8ccd0);
    }
    {
      BikeKit &w = k[BP_WHEEL_R];
      w.tyre(ar, s.wheelR, .094f, .235f);
      w.wire(ar, .231f, .082f, 40, .055f, .070f);
      w.disc(ar + vec3{0, 0, .090f}, .130f, .085f, 0xc8ccd0);
      w.sprocket(ar + vec3{0, 0, -.104f}, .130f, 60, 0x2a2c30);
    }
    {
      BikeKit &f = k[BP_LEGS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b, b + ax * .34f, .029f, 14);
        f.m.ball(b, {.029f, .029f, .029f}, f.n(12), f.n(8));
        f.bar(b + ax * .34f, b + ax * .355f, .032f, 14);
      }
      f.steel();
      f.bar(af - vec3{0, 0, .110f}, af + vec3{0, 0, .110f}, .011f);
      f.chrome();
      if (q) f.rbox(af + vec3{-.105f, .088f, -.066f}, {.024f, .045f, .024f}, .010f, .7f);
      f.paint();
      f.skin(14, 8, [&](float u, float v) {
        float a = lerp(.55f, 2.45f, u), t = (v - .5f) * 2;
        return af + vec3{cosf(a) * (.350f - .024f * t * t), sinf(a) * (.350f - .024f * t * t), t * .066f * smooth(-.04f, .12f, std::min(u, 1.02f - u))};
      });
      f.chrome();
      if (q)
        for (float z : {-.068f, .068f}) f.bar(af + vec3{-.02f, .10f, z * 1.15f}, af + vec3{-.05f, .335f, z * .9f}, .006f, 6);
    }
    {
      BikeKit &f = k[BP_BARS];
      for (float z : {-.090f, .090f}) {
        vec3 b = af + vec3{-.030f, -.005f, z};
        f.chrome();
        f.bar(b + ax * .30f, b + ax * .735f, .0215f, 14);
      }
      for (float t : {-.075f, .070f}) {
        f.chrome();
        f.rbox(g.head + ax * t + vec3{.032f, 0, 0}, {.050f, .013f, .118f}, .010f, g.rake);
      }
      f.steel();
      f.bar(g.head - ax * .10f, g.head + ax * .09f, .022f, 12);
      vec3 rs = g.head + ax * .085f + vec3{.030f, 0, 0};
      f.chrome();
      for (float z : {-.045f, .045f}) f.pipe({rs + vec3{0, 0, z}, rs + vec3{-.030f, .060f, z}, rs + vec3{-.070f, .105f, z}}, .013f, .013f, f.n(10), 3);
      vec3 c = rs + vec3{-.070f, .108f, 0}, gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        std::vector<vec3> a = {c,
                               c + vec3{.006f, .004f, z * .10f},
                               c + vec3{-.02f, .060f, z * .215f},
                               {gr.x + .115f, gr.y + .012f, z * (gr.z - .075f)},
                               {gr.x + .045f, gr.y + .004f, z * (gr.z - .020f)},
                               {gr.x - .045f, gr.y - .012f, z * (gr.z + .018f)}};
        f.chrome();
        f.pipe(a, .0125f, .0125f, f.n(12), 5);
        vec3 e = a[5], d = norm(a[5] - a[4]);
        f.rubber();
        f.m.cyl(vec3{gr.x, gr.y, z * gr.z} - d * .062f, vec3{gr.x, gr.y, z * gr.z} + d * .066f, .0185f, .0185f, f.n(14));
        f.chrome();
        f.m.cyl(e + d * .010f, e + d * .022f, .020f, .017f, f.n(12));
        if (q) {
          vec3 gp{gr.x, gr.y, z * gr.z}, o = norm(cross(vec3{0, 1, 0}, d)) * -z;
          if (dot(o, vec3{1, 0, 0}) < 0) o = -o;
          f.pipe({gp - d * .085f + o * .02f, gp - d * .05f + o * .058f, gp + d * .03f + o * .060f, gp + d * .07f + o * .052f}, .006f, .0045f, 6, 4);
          f.m.cyl(gp - d * .100f, gp - d * .068f, .024f, .024f, f.n(12));
          f.plastic();
          f.pipe({gp - d * .09f + vec3{.01f, -.015f, 0}, c + vec3{.05f, .02f, z * .12f}, g.head + vec3{.07f, -.06f, z * .05f},
                  g.head + vec3{-.04f, -.20f, z * .05f}},
                 .0045f, .0045f, 5, 5, false);
          f.mirror(gp - d * .08f + vec3{0, .02f, 0}, gp + vec3{.035f, .125f, z * .035f}, .050f, .034f, true);
        }
      }
      f.chrome();
      vec3 L{.690f, .800f, 0};
      f.m.X = mTrans(L) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.080f, .055f}, {.086f, .045f}, {.082f, .010f}, {.060f, -.040f}, {.025f, -.068f}, {0, -.074f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .070f}, {.045f, .066f}, {.080f, .054f}}, f.n(26));
      f.m.X = mat4();
      f.chrome();
      f.bar({.640f, .800f, 0}, g.head + vec3{.07f, -.03f, 0}, .012f, 8);
      if (q)
        for (float z : {-1.f, 1.f}) f.blinker({.615f, .800f, z * .07f}, {.615f, .800f, z * .155f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.st(0x141416, M_PLAIN, .22f);
      for (float z : {-1.f, 1.f}) {
        a.pipe({g.pivot + vec3{.02f, .0f, z * .090f}, g.pivot + vec3{-.14f, .01f, z * .118f}, ar + vec3{.02f, 0, z * .126f}}, .019f, .017f, a.n(10), 4);
        a.pipe({g.pivot + vec3{.0f, .235f, z * .080f}, g.pivot + vec3{-.13f, .190f, z * .116f}, ar + vec3{.02f, .02f, z * .126f}}, .016f, .015f, a.n(10), 4);
        a.chrome();
        a.m.cyl(ar + vec3{0, 0, z * .118f}, ar + vec3{0, 0, z * .150f}, .022f, .018f, a.n(12));
        a.st(0x141416, M_PLAIN, .22f);
      }
      a.st(0x18181a, M_RUBBER, .7f);
      vec3 c0{-.10f, .335f, -.104f};
      a.chain(c0, .072f, ar, .132f, -.104f);
    }
    BikeKit &b = k[BP_BODY];
    b.st(0x141416, M_PLAIN, .22f);
    b.pipe({{.500f, .800f, 0}, {.300f, .800f, 0}, {.020f, .735f, 0}, {-.200f, .600f, 0}, {-.290f, .500f, 0}}, .021f, .021f, b.n(12), 5);
    for (float z : {-1.f, 1.f}) {
      b.pipe({{.512f, .755f, z * .012f},
              {.440f, .560f, z * .070f},
              {.370f, .280f, z * .110f},
              {.300f, .205f, z * .118f},
              {.0f, .200f, z * .118f},
              {-.240f, .205f, z * .112f},
              {-.300f, .270f, z * .100f},
              {-.290f, .500f, z * .060f}},
             .0165f, .0165f, b.n(10), 5);
    }
    // the engine: cases, two finned barrels, covers and a round air cleaner
    const vec3 cc{.080f, .345f, 0};
    b.m.st = S(0x9ea3a7, M_METAL, .30f, 0, .8f);
    b.rev(cc, {{0, .098f}, {.090f, .098f}, {.112f, .082f}, {.118f, .060f}, {.118f, -.060f}, {.112f, -.082f}, {.090f, -.098f}, {0, -.098f}}, b.n(26));
    b.rbox({-.150f, .360f, 0}, {.090f, .085f, .085f}, .030f);
    for (float t : {-.42f, .40f}) {
      vec3 d{sinf(t), cosf(t), 0}, o = cc + d * .095f;
      b.dark();
      b.m.cyl(o, o + d * .185f, .055f, .055f, b.n(16));
      if (q) {
        b.st(0x55595d, M_METAL, .34f, .7f);
        int N = q == 2 ? 11 : 6;
        for (int i = 0; i < N; i++) {
          vec3 p = o + d * (.012f + .185f * i / N);
          mat4 X = b.m.X;
          b.m.X = X * mTrans(p) * mQuat(qaxis({0, 0, 1}, -t));
          b.m.st.col = rgb(i & 1 ? 0x55595d : 0x7c8084);
          float w = .082f + (i > N * 2 / 3 ? .006f : 0);
          Ring r[] = {{{0, 0, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f},
                      {{0, .0068f * 11 / N, 0}, {w, 0, 0}, {0, 0, w * .95f}, b.m.st.col, M_METAL, .34f}};
          b.m.loft(r, 2, b.n(20), true, .72f);
          b.m.X = X;
          b.m.st.param = .7f;
        }
      }
      b.chrome();
      mat4 X = b.m.X;
      b.m.X = X * mTrans(o + d * .215f) * mQuat(qaxis({0, 0, 1}, -t));
      if (q == 2)
        b.m.roundBox({0, 0, 0}, {.074f, .026f, .066f}, .018f);
      else
        b.m.box({0, 0, 0}, {.074f, .026f, .066f});
      b.m.X = X;
      if (q) {
        for (float x : {-.016f, .016f}) b.bar(cc + vec3{sinf(t * .4f) * .06f + x, .07f, .088f}, o + d * .20f + vec3{x * .6f, 0, .070f}, .0075f, 8);
      }
    }
    if (q) {
      b.chrome();
      b.rev({.075f, .560f, .100f}, {{0, .062f}, {.052f, .062f}, {.074f, .050f}, {.078f, .020f}, {.066f, 0}}, b.n(28));
      b.paint();
      b.rev({.075f, .560f, .100f}, {{0, .064f}, {.040f, .064f}, {.046f, .062f}}, b.n(20));
      b.chrome();
      b.rev(cc + vec3{.010f, -.02f, .096f}, {{0, .022f}, {.048f, .020f}, {.064f, .008f}, {.066f, 0}}, b.n(22));
      for (int i = 0; i < 5; i++) {
        float t = TAU * i / 5;
        b.bolt(cc + vec3{.010f + cosf(t) * .054f, -.02f + sinf(t) * .054f, .108f}, 1, .005f);
      }
    }
    b.chrome();
    {
      b.hull({{-.215f, .338f, .020f, .040f},
              {-.190f, .338f, .034f, .068f},
              {-.100f, .338f, .037f, .082f},
              {.060f, .342f, .037f, .072f},
              {.150f, .345f, .034f, .058f},
              {.180f, .345f, .018f, .036f}},
             20, .72f, -.128f);
      b.m.st.param = 1;
      for (float x : {-.10f, .09f}) b.rev({x, .340f, -.162f}, {{.050f, 0}, {.046f, -.007f}, {0, -.009f}}, b.n(20));
    }
    // shotgun pipes on the right
    b.chrome();
    b.pipe({{.200f, .530f, .060f},
            {.270f, .520f, .110f},
            {.300f, .420f, .140f},
            {.210f, .300f, .160f},
            {.020f, .255f, .166f},
            {-.450f, .250f, .172f},
            {-.940f, .262f, .178f}},
           .0225f, .0265f, b.n(14), 6);
    b.pipe({{-.040f, .530f, .060f}, {.010f, .500f, .120f}, {-.030f, .400f, .152f}, {-.170f, .335f, .168f}, {-.480f, .325f, .174f}, {-.860f, .338f, .180f}},
           .0225f, .0265f, b.n(14), 6);
    b.m.st = S(0x0a0a0c, M_PLAIN, .9f);
    b.m.cyl({-.9405f, .262f, .178f}, {-.9415f, .262f, .178f}, .021f, .021f, b.n(12));
    b.m.cyl({-.8605f, .338f, .180f}, {-.8615f, .338f, .180f}, .021f, .021f, b.n(12));
    if (q) {
      b.st(0xc4c8cc, M_METAL, .2f, 1);
      for (int i = 0; i < 6; i++) {
        b.m.box({-.16f - i * .026f, .256f, .196f}, {.008f, .010f, .003f});
        b.m.box({-.27f - i * .026f, .332f, .200f}, {.008f, .010f, .003f});
      }
    }
    // tank, seat, fender, sissy bar
    b.paint();
    {
      const std::vector<vec4> tank = {{-.060f, .790f, .030f, .024f}, {-.030f, .800f, .058f, .044f}, {.050f, .824f, .096f, .070f}, {.160f, .846f, .126f, .084f},
                                      {.270f, .856f, .132f, .084f},  {.370f, .850f, .108f, .072f},  {.440f, .838f, .068f, .050f}, {.480f, .828f, .026f, .024f}};
      b.hull(tank, 26, .92f);
      b.decal(tank, .92f, {.060f, .826f}, {.445f, .840f}, .052f, BikeKit::tFlame, true);
    }
    b.chrome();
    b.hull(
        {{.020f, .884f, .016f, .012f}, {.100f, .918f, .026f, .012f}, {.250f, .936f, .032f, .012f}, {.360f, .922f, .024f, .012f}, {.410f, .905f, .012f, .010f}},
        10, .8f);
    if (q) {
      mat4 X = b.m.X;
      b.m.X = X * mTrans({.250f, .946f, 0}) * mQuat(qaxis({1, 0, 0}, -PI / 2));
      b.chrome();
      b.rev({0, 0, 0}, {{.030f, .012f}, {.040f, .008f}, {.042f, 0}}, b.n(20));
      b.m.st = S(0xece6d2, M_PLAIN, .3f, .06f);
      b.rev({0, 0, 0}, {{0, .010f}, {.032f, .010f}}, b.n(20));
      b.m.X = X;
    }
    b.st(0x241712, M_CLOTH, .6f);
    b.hull({{-.500f, .668f, .090f, .020f},
            {-.470f, .672f, .140f, .034f},
            {-.380f, .654f, .162f, .036f},
            {-.270f, .642f, .150f, .034f},
            {-.170f, .654f, .110f, .032f},
            {-.070f, .690f, .058f, .026f},
            {-.030f, .706f, .024f, .014f}},
           22, .75f);
    b.hull({{-.790f, .728f, .070f, .012f},
            {-.760f, .730f, .100f, .026f},
            {-.650f, .726f, .112f, .030f},
            {-.550f, .712f, .100f, .026f},
            {-.520f, .704f, .070f, .014f}},
           16, .7f);
    if (q == 2) {
      b.chrome();
      for (int i = 0; i < 12; i++)
        for (float z : {-1.f, 1.f}) {
          float x = lerp(-.460f, -.180f, i / 11.f), w = .158f - fabsf(x + .37f) * .22f;
          b.m.ball({x, .660f, z * w}, {.005f, .005f, .005f}, 6, 4);
        }
    }
    b.paint();
    b.skin(22, 10, [&](float u, float v) {
      float a = lerp(.62f, 3.02f, u), t = (v - .5f) * 2, w = .122f * smooth(-.03f, .10f, std::min(u, 1.02f - u)), r = .388f - .036f * powf(fabsf(t), 3.f);
      return ar + vec3{cosf(a) * r, sinf(a) * r, t * w};
    });
    b.chrome();
    for (float z : {-1.f, 1.f}) b.bar({-.42f, .52f, z * .118f}, {-.78f, .60f, z * .128f}, .010f, 8);
    b.pipe({{-.700f, .470f, -.135f},
            {-.780f, .800f, -.115f},
            {-.850f, 1.050f, -.080f},
            {-.868f, 1.110f, 0},
            {-.850f, 1.050f, .080f},
            {-.780f, .800f, .115f},
            {-.700f, .470f, .135f}},
           .0085f, .0085f, b.n(8), 5);
    b.st(0x241712, M_CLOTH, .6f);
    b.rbox({-.812f, .930f, 0}, {.016f, .078f, .072f}, .012f, .26f);
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-1.095f, .455f, 0}, {.018f, .022f, .044f}, b.n(12), b.n(8));
    b.chrome();
    if (q) b.m.ball({-1.082f, .456f, 0}, {.020f, .030f, .052f}, b.n(12), b.n(8));
    b.plate({-1.120f, .375f, 0}, -.18f);
    for (float z : {-1.f, 1.f}) b.blinker({-1.00f, .56f, z * .10f}, {-1.00f, .56f, z * .175f});
    // forward controls, oil tank, coils
    for (float z : {-1.f, 1.f}) {
      b.chrome();
      b.bar({.385f, .300f, z * .105f}, {.420f, .322f, z * .180f}, .009f, 8);
      b.rubber();
      b.bar({.420f, .322f, z * .180f}, {.420f, .322f, z * .285f}, .015f, 10);
      if (q) {
        b.chrome();
        b.pipe({{.40f, .31f, z * .15f}, {.455f, .365f, z * .165f}, {.505f, .425f, z * .185f}}, .007f, .006f, 6, 3);
        b.rubber();
        b.bar({.505f, .425f, z * .170f}, {.505f, .425f, z * .240f}, .009f, 8);
        b.steel();
        b.rbox({.375f, .300f, z * .112f}, {.022f, .028f, .006f}, .004f);
      }
    }
    b.paint();
    {
      const std::vector<vec4> oil = {{-.300f, .500f, .060f, .040f},
                                     {-.270f, .500f, .112f, .072f},
                                     {-.180f, .500f, .118f, .078f},
                                     {-.110f, .500f, .108f, .066f},
                                     {-.090f, .500f, .060f, .036f}};
      b.hull(oil, 18, .6f);
      b.decal(oil, .6f, {-.275f, .500f}, {-.105f, .500f}, .028f, BikeKit::tNight);
    }
    if (q) {
      b.dark();
      b.rbox({.170f, .710f, 0}, {.030f, .050f, .040f}, .010f);
    }
    {
      BikeKit &t = k[BP_STAND];
      t.chrome();
      t.pipe({{.120f, .210f, -.125f}, {.150f, .110f, -.175f}, {.165f, .018f, -.245f}}, .010f, .009f, t.n(8), 3);
      t.rbox({.180f, .010f, -.252f}, {.030f, .007f, .015f}, .003f);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      t.m.X = mTrans({.690f, .800f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .072f}, {.045f, .068f}, {.078f, .056f}}, t.n(24));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-1.098f, .455f, 0}, {.018f, .023f, .045f}, t.n(12), t.n(8));
    }
  }

  // An Italian-style step-through: steel legshield, round headset lamp, bulbous engine cowls, long saddle and a chrome rack.
  static void scooter(BikeKit *k) {
    const VehSpec &s = VEH[VK_SCOOTER];
    const BikeGeo &g = BIKE[2];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0};
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .055f, .140f, false);
      w.st(0xc9cdd0, M_METAL, .32f, .7f);
      w.rimRing(c, .138f, .046f);
      w.rev(c, {{0, .030f}, {.030f, .030f}, {.045f, .016f}, {.085f, .020f}, {.128f, .030f}, {.130f, .022f}, {.085f, .010f}, {0, .008f}}, w.n(28));
      w.rev(c, {{0, -.008f}, {.085f, -.010f}, {.130f, -.022f}, {.128f, -.030f}, {.085f, -.020f}, {.045f, -.016f}, {.030f, -.030f}, {0, -.030f}}, w.n(28));
      if (q) {
        w.dark();
        for (int i = 0; i < 5; i++) {
          float a = TAU * i / 5;
          vec3 o = c + vec3{cosf(a) * .100f, sinf(a) * .100f, 0};
          w.m.cyl(o - vec3{0, 0, .0285f}, o + vec3{0, 0, .0285f}, .013f, .013f, w.n(10));
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, .020f}, 1);
          w.bolt(c + vec3{cosf(a + .6f) * .062f, sinf(a + .6f) * .062f, -.020f}, -1);
        }
      }
    }
    {
      BikeKit &f = k[BP_LEGS];
      f.steel();
      f.pipe({af + vec3{-.02f, .0f, .085f}, af + vec3{-.05f, .09f, .095f}, af + vec3{-.115f, .24f, .060f}, af + vec3{-.150f, .32f, 0}}, .018f, .022f, f.n(12),
             5);
      f.dark();
      f.bar(af - vec3{0, 0, .040f}, af + vec3{0, 0, .100f}, .012f, 8);
      f.paint();
      f.skin(18, 14, [&](float u, float v) {
        float a = lerp(.12f, 2.75f, u), t = (v - .5f) * 2, w = .112f * powf(smooth(-.06f, .30f, u) * smooth(1.14f, .72f, u), .6f),
              r = .268f + .012f * sinf(u * PI) - .075f * powf(fabsf(t), 2.8f);
        return af + vec3{cosf(a) * r - .012f, sinf(a) * r, t * w};
      });
      if (q) {
        f.chrome();
        f.hull({{.735f, .425f, .004f, .006f}, {.700f, .465f, .008f, .010f}, {.640f, .500f, .009f, .010f}, {.570f, .512f, .006f, .008f}}, 8);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      f.steel();
      f.bar(af + vec3{-.150f, .32f, 0}, g.head + ax * .09f, .021f, 12);
      f.paint();
      f.hull({{.205f, .985f, .050f, .024f},
              {.235f, .980f, .092f, .046f},
              {.290f, .975f, .104f, .062f},
              {.340f, .972f, .090f, .068f},
              {.368f, .970f, .074f, .064f}},
             20, .85f);
      f.pipe({{.27f, .965f, -.02f}, {.262f, .978f, -.10f}, {.245f, .985f, -.18f}, {.228f, .985f, -.232f}}, .034f, .020f, f.n(12), 4);
      f.pipe({{.27f, .965f, .02f}, {.262f, .978f, .10f}, {.245f, .985f, .18f}, {.228f, .985f, .232f}}, .034f, .020f, f.n(12), 4);
      f.chrome();
      f.m.X = mTrans({.372f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      f.rev({0, 0, 0}, {{.062f, .016f}, {.070f, .012f}, {.074f, 0}, {.072f, -.012f}}, f.n(26));
      f.m.st = S(0xdfe8ee, M_PLAIN, .05f, .05f);
      f.rev({0, 0, 0}, {{0, .028f}, {.036f, .024f}, {.063f, .014f}}, f.n(24));
      f.m.X = mat4();
      for (float z : {-1.f, 1.f}) {
        vec3 gp{g.grip.x, g.grip.y, z * g.grip.z}, d = norm(vec3{-.10f, 0, z});
        f.rubber();
        f.m.cyl(gp - d * .055f, gp + d * .055f, .0175f, .0175f, f.n(12));
        f.chrome();
        f.m.cyl(gp + d * .055f, gp + d * .066f, .0185f, .015f, f.n(10));
        f.lever(gp, z, .016f);
        f.chrome();
        f.mirror({.265f, 1.010f, z * .120f}, {.262f, 1.165f, z * .270f}, .052f, .034f, true);
      }
      if (q) {
        f.m.st = S(0xefeadb, M_PLAIN, .3f, .08f);
        mat4 X = f.m.X;
        f.m.X = X * mTrans({.238f, 1.022f, 0}) * mQuat(qaxis({0, 0, 1}, .55f));
        f.m.cyl({0, 0, 0}, {0, .010f, 0}, .036f, .036f, f.n(18));
        f.st(0x202024);
        f.m.box({0, .0115f, .010f}, {.002f, .001f, .018f});
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    // legshield: a curved sheet from the headset down to the floor
    b.paint();
    auto shield = [&](float u, float v) {
      float t = (u - .5f) * 2, w = lerp(lerp(.105f, .205f, smooth(0, .55f, v)), .188f, smooth(.6f, 1.f, v));
      float x = lerp(.318f, .352f, sinf(v * PI) * .9f) + .040f * smooth(.75f, 1, v) - .055f * t * t;
      return vec3{x, lerp(.925f, .250f, v), -t * w};
    };
    b.skin(18, 16, shield, false);
    b.paint(.92f);
    b.skin(
        18, 16,
        [&](float u, float v) {
          vec3 p = shield(1 - u, v);
          p.x -= .012f;
          return p;
        },
        false);
    if (q) {
      b.chrome();
      std::vector<vec3> e;
      for (float z : {0.f, 1.f}) {
        e.clear();
        for (int i = 0; i <= 8; i++) {
          vec3 p = shield(z, i / 8.f);
          p.x -= .006f;
          e.push_back(p);
        }
        b.pipe(e, .0055f, .0055f, 6, 3);
      }
      e.clear();
      for (int i = 0; i <= 8; i++) {
        vec3 p = shield(i / 8.f, 0);
        p.x -= .006f;
        e.push_back(p);
      }
      b.pipe(e, .0055f, .0055f, 6, 3);
    }
    {
      b.paint();
      Ring c[6];
      const float t[] = {.075f, .02f, -.08f, -.19f, -.30f, -.345f}, w[] = {.050f, .058f, .066f, .070f, .056f, .030f},
                  d[] = {.034f, .042f, .050f, .054f, .046f, .026f};
      for (int i = 0; i < 6; i++) c[i] = {g.head + ax * t[i], {0, 0, w[i]}, norm(vec3{ax.y, -ax.x, 0}) * d[i], b.m.st.col, M_CARPAINT, .28f};
      b.m.loft(c, 6, b.n(20), true, .8f);
      if (q) {
        b.chrome();
        vec3 o = g.head - ax * .235f + vec3{ax.y, -ax.x, 0} * .054f;
        b.rbox(o, {.006f, .030f, .024f}, .004f, g.rake);
        b.dark();
        for (int i = -2; i < 3; i++) {
          b.m.X = mTrans(o + ax * (i * .010f)) * mQuat(qaxis({0, 0, 1}, g.rake));
          b.m.box({.0055f, 0, 0}, {.002f, .003f, .018f});
        }
        b.m.X = mat4();
        vec3 e = g.head - ax * .115f + vec3{ax.y, -ax.x, 0} * .0535f;
        b.sticker(e + vec3{.002f, 0, .052f} - ax * .024f, {0, 0, -.104f}, ax * .050f, BikeKit::tCiao);
      };
    }
    // floor with rubber runners, tunnel, and the body behind it
    b.paint();
    b.rbox({.140f, .236f, 0}, {.225f, .016f, .178f}, .010f);
    b.rubber();
    if (q)
      for (float z : {-.150f, -.110f, -.070f, .070f, .110f, .150f}) b.rbox({.140f, .256f, z}, {.200f, .005f, .009f}, .003f);
    b.paint();
    b.hull({{-.080f, .275f, .055f, .050f}, {.100f, .262f, .040f, .030f}, {.300f, .270f, .040f, .034f}}, 10, .7f);
    b.hull({{-.030f, .415f, .020f, .050f},
            {-.040f, .420f, .070f, .160f},
            {-.080f, .470f, .120f, .200f},
            {-.160f, .510f, .140f, .190f},
            {-.300f, .545f, .140f, .165f},
            {-.480f, .560f, .132f, .140f},
            {-.640f, .550f, .112f, .120f},
            {-.780f, .510f, .078f, .100f},
            {-.850f, .470f, .036f, .060f}},
           26, .82f);
    for (float z : {-1.f, 1.f}) {
      b.paint();
      b.hull({{-.140f, .430f, .020f, .050f},
              {-.180f, .432f, .054f, .100f},
              {-.280f, .440f, .082f, .128f},
              {-.420f, .446f, .094f, .134f},
              {-.560f, .444f, .090f, .124f},
              {-.700f, .432f, .066f, .096f},
              {-.790f, .418f, .026f, .046f}},
             26, .90f, z * .125f);
      if (q) {
        b.chrome();
        b.pipe({{-.170f, .335f, z * .165f}, {-.300f, .305f, z * .195f}, {-.480f, .305f, z * .202f}, {-.660f, .335f, z * .180f}}, .0055f, .0055f, 6, 5);
        b.dark();
        for (int i = 0; i < 6; i++) b.m.box({-.640f + i * .018f, .470f, z * .2125f - z * .004f * fabsf(i - 5.f)}, {.004f, .034f, .003f});
      }
    }
    b.st(0x5a3420, M_CLOTH, .6f);
    b.hull({{-.700f, .742f, .060f, .016f},
            {-.670f, .742f, .110f, .034f},
            {-.560f, .748f, .136f, .042f},
            {-.420f, .744f, .140f, .042f},
            {-.300f, .732f, .138f, .042f},
            {-.170f, .728f, .122f, .040f},
            {-.070f, .722f, .086f, .032f},
            {-.030f, .712f, .040f, .018f}},
           24, .72f);
    if (q) {
      b.chrome();
      b.pipe({{-.050f, .700f, .085f},
              {-.20f, .698f, .130f},
              {-.42f, .706f, .146f},
              {-.62f, .708f, .126f},
              {-.705f, .712f, .060f},
              {-.715f, .712f, 0},
              {-.705f, .712f, -.060f},
              {-.62f, .708f, -.126f},
              {-.42f, .706f, -.146f},
              {-.20f, .698f, -.130f},
              {-.050f, .700f, -.085f}},
             .006f, .006f, 6, 4);
    }
    // chrome rack, lamp, plate, engine and silencer
    b.chrome();
    if (q) {
      for (float z : {-1.f, 1.f})
        b.pipe({{-.640f, .640f, z * .080f}, {-.760f, .720f, z * .095f}, {-.880f, .735f, z * .090f}, {-.905f, .735f, z * .040f}}, .0065f, .0065f, 7, 4);
      for (float x : {-.780f, -.830f, -.880f}) b.bar({x, .735f, -.090f}, {x, .735f, .090f}, .005f, 6);
      b.bar({-.905f, .735f, -.042f}, {-.905f, .735f, .042f}, .0065f, 7);
    }
    b.m.st = S(0x9c1010, M_PLAIN, .15f, .10f);
    b.m.ball({-.850f, .560f, 0}, {.024f, .034f, .050f}, b.n(14), b.n(9));
    b.chrome();
    if (q) b.m.ball({-.838f, .560f, 0}, {.026f, .042f, .058f}, b.n(14), b.n(9));
    b.plate({-.885f, .440f, 0}, -.20f);
    for (float z : {-1.f, 1.f}) {
      b.blinker({-.700f, .555f, z * .10f}, {-.780f, .540f, z * .150f});
      b.blinker({.33f, .800f, z * .13f}, {.350f, .805f, z * .150f});
    }
    {
      BikeKit &a = k[BP_ARM];
      a.dark();
      a.rbox({-.380f, .270f, -.020f}, {.170f, .060f, .070f}, .030f);
      a.rbox(ar + vec3{.030f, 0, .085f}, {.080f, .050f, .030f}, .020f);
      a.steel();
      if (q) a.rev({-.340f, .275f, .055f}, {{0, .040f}, {.055f, .038f}, {.072f, .020f}, {.074f, 0}}, a.n(22));
      a.pipe({{-.330f, .230f, .060f}, {-.380f, .170f, .090f}, {-.440f, .160f, .105f}}, .014f, .016f, a.n(8), 4);
      a.st(0x3a3c40, M_METAL, .4f, .5f);
      {
        std::vector<vec4> r = {{-.420f, .165f, .030f, .030f}, {-.460f, .165f, .044f, .044f}, {-.660f, .175f, .046f, .046f}, {-.710f, .178f, .032f, .032f}};
        a.hull(r, 14, 1, .125f);
      }
      a.chrome();
      a.bar({-.700f, .172f, .125f}, {-.790f, .160f, .125f}, .011f, 8);
      if (q) {
        a.pipe({{-.300f, .270f, .100f}, {-.330f, .330f, .150f}, {-.400f, .350f, .195f}}, .007f, .006f, 6, 3);
        a.rubber();
        a.bar({-.400f, .350f, .190f}, {-.400f, .350f, .230f}, .009f, 7);
      }
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      for (float z : {-1.f, 1.f}) t.pipe({{-.080f, .215f, z * .080f}, {-.090f, .110f, z * .120f}, {-.080f, .014f, z * .165f}}, .010f, .009f, t.n(8), 3);
      t.bar({-.088f, .130f, -.110f}, {-.088f, .130f, .110f}, .008f, 6);
    }
    {
      BikeKit &t = k[BP_HEADLAMP];
      t.m.st = S(0xfff2d8, M_GLOW, .5f, .55f);
      t.m.X = mTrans({.374f, .970f, 0}) * mQuat(qaxis({0, 1, 0}, PI / 2));
      t.rev({0, 0, 0}, {{0, .029f}, {.036f, .026f}, {.062f, .016f}}, t.n(24));
      t.m.X = mat4();
    }
    {
      BikeKit &t = k[BP_TAILLAMP];
      t.m.st = S(0xff2010, M_GLOW, .5f, .35f);
      t.m.ball({-.853f, .560f, 0}, {.024f, .035f, .051f}, t.n(14), t.n(9));
    }
  }

  // Twenty-inch freestyle bike: chromoly tubes, high-rise bars, rotor and brakes, four pegs, 48-spoke wheels.
  static void bmx(BikeKit *k) {
    const VehSpec &s = VEH[VK_BMX];
    const BikeGeo &g = BIKE[3];
    const vec3 af{s.axF, s.wheelR, 0}, ar{s.axR, s.wheelR, 0}, ax{-sinf(g.rake), cosf(g.rake), 0}, bb = g.bb;
    const int q = k[0].q;
    for (int f = 0; f < 2; f++) {
      BikeKit &w = k[f ? BP_WHEEL_F : BP_WHEEL_R];
      vec3 c = f ? af : ar;
      w.tyre(c, s.wheelR, .0245f, .205f, true);
      w.wire(c, .203f, .019f, 48, .026f, .032f);
      if (q == 2) {
        w.rubber();
        for (int i = 0; i < 40; i++) {
          float a = TAU * i / 40;
          vec3 d{cosf(a), sinf(a), 0};
          mat4 X = w.m.X;
          w.m.X = X * mTrans(c + d * (s.wheelR - .001f)) * mQuat(qaxis({0, 0, 1}, a));
          w.m.box({0, 0, (i & 1 ? .008f : -.008f)}, {.0028f, .011f, .0065f});
          w.m.X = X;
        }
        w.steel();
        vec3 v = c + vec3{.196f, 0, 0};
        w.m.cyl(v, v - vec3{.028f, 0, 0}, .0025f, .002f, 5);
      }
      if (!f) {
        w.sprocket(c + vec3{0, 0, .040f}, .034f, 16, 0x8a8e92);
      }
    }
    {
      BikeKit &f = k[BP_BARS];
      vec3 cr = g.head - ax * .085f + vec3{.004f, 0, 0};
      f.paint();
      f.bar(g.head - ax * .080f, g.head - ax * .110f, .019f, 12);
      for (float z : {-1.f, 1.f}) {
        f.pipe({cr + vec3{0, -.004f, z * .012f}, cr + vec3{.012f, -.022f, z * .052f}, af + vec3{-.006f, .10f, z * .058f}, af + vec3{0, 0, z * .056f}}, .0145f,
               .0100f, f.n(10), 5);
        f.dark();
        f.rbox(af + vec3{0, 0, z * .056f}, {.014f, .018f, .004f}, .003f);
        f.steel();
        f.bar(af + vec3{0, 0, z * .058f}, af + vec3{0, 0, z * .070f}, .010f, 6);
        f.st(0xc4c8cc, M_METAL, .3f, .9f);
        f.m.cyl(af + vec3{0, 0, z * .068f}, af + vec3{0, 0, z * .172f}, .0185f, .0185f, f.n(12));
        if (q == 2) {
          f.dark();
          for (int i = 0; i < 5; i++) f.m.cyl(af + vec3{0, 0, z * (.088f + i * .016f)}, af + vec3{0, 0, z * (.091f + i * .016f)}, .0192f, .0192f, 12, false);
        }
        f.paint();
      }
      vec3 st = g.head + ax * .085f, cl = st + vec3{.050f, .010f, 0};
      f.dark();
      f.bar(g.head + ax * .070f, st + ax * .022f, .021f, 12);
      f.rbox(lerp(st, cl, .55f), {.034f, .019f, .024f}, .007f, .1f);
      f.rbox(cl + vec3{.012f, 0, 0}, {.010f, .024f, .026f}, .005f, .1f);
      if (q == 2)
        for (float y : {-.013f, .013f})
          for (float z : {-.015f, .015f}) {
            f.steel();
            f.m.cyl(cl + vec3{.020f, y, z}, cl + vec3{.027f, y, z}, .004f, .004f, 6);
          }
      f.chrome();
      const vec3 gr = g.grip;
      for (float z : {-1.f, 1.f}) {
        f.pipe({cl,
                cl + vec3{0, .000f, z * .040f},
                cl + vec3{-.004f, .012f, z * .062f},
                cl + vec3{-.018f, .110f, z * .115f},
                {gr.x + .038f, gr.y - .035f, z * .172f},
                {gr.x + .030f, gr.y - .006f, z * .198f},
                {gr.x + .012f, gr.y, z * .245f},
                {gr.x - .010f, gr.y - .004f, z * .375f}},
               .0112f, .0112f, f.n(10), 5);
        vec3 d = norm(vec3{-.09f, -.012f, z}), gp{gr.x, gr.y, z * gr.z};
        f.st(0x1a1a1c, M_RUBBER, .8f);
        f.m.cyl(gp - d * .066f, gp + d * .066f, .0165f, .0165f, f.n(12));
        if (q == 2)
          for (int i = 0; i < 9; i++) f.m.cyl(gp + d * (-.060f + i * .0145f), gp + d * (-.055f + i * .0145f), .0185f, .0185f, 12, false);
        f.m.cyl(gp - d * .070f, gp - d * .066f, .024f, .024f, f.n(12));
        f.chrome();
      }
      f.pipe({cl + vec3{-.014f, .085f, -.103f}, cl + vec3{-.016f, .088f, 0}, cl + vec3{-.014f, .085f, .103f}}, .0085f, .0085f, f.n(8), 3);
      f.lever({gr.x, gr.y - .004f, gr.z - .010f}, 1, .012f);
      if (q) {
        f.plastic();
        f.pipe({{gr.x + .045f, gr.y - .012f, .225f}, {gr.x + .11f, gr.y - .03f, .14f}, {gr.x + .10f, gr.y - .20f, .05f}, st + vec3{.02f, -.02f, .025f}}, .0032f,
               .0032f, 5, 5, false);
        f.steel();
        mat4 X = f.m.X;
        f.m.X = X * mTrans(g.head + ax * .062f) * mQuat(qmul(qaxis({0, 0, 1}, g.rake), qaxis({1, 0, 0}, PI / 2)));
        f.rev({0, 0, 0}, {{.020f, .004f}, {.036f, .004f}, {.036f, -.004f}, {.020f, -.004f}}, f.n(20));
        f.m.X = X;
      }
      if (q) {
        mat4 X = f.m.X;
        f.m.X = X * mTrans(cl + vec3{.030f, .075f, 0}) * mQuat(qaxis({0, 0, 1}, .16f));
        f.plastic();
        f.m.box({-.002f, 0, 0}, {.002f, .088f, .082f});
        f.m.st = S(0xffffff, M_SIGN, .4f);
        f.m.quadUV({.001f, -.084f, .078f}, {.001f, -.084f, -.078f}, {.001f, .084f, -.078f}, {.001f, .084f, .078f}, BikeKit::tRace);
        f.m.X = X;
      }
    }
    BikeKit &b = k[BP_BODY];
    const vec3 sc{-.205f, .555f, 0}, ht = g.head + ax * .055f, hb = g.head - ax * .055f;
    b.paint();
    b.bar(g.head - ax * .075f, g.head + ax * .062f, .0225f, 16);
    b.pipe({ht, sc + vec3{.01f, -.020f, 0}}, .0165f, .0165f, b.n(12));
    b.pipe({hb, bb + vec3{.012f, .012f, 0}}, .0190f, .0190f, b.n(12));
    b.pipe({sc + vec3{-.004f, .015f, 0}, bb}, .0155f, .0155f, b.n(12));
    for (float z : {-1.f, 1.f}) {
      b.pipe({sc + vec3{.0f, -.018f, z * .012f}, sc + vec3{-.075f, -.090f, z * .046f}, ar + vec3{.012f, .010f, z * .058f}}, .0085f, .0080f, b.n(8), 4);
      b.pipe({bb + vec3{-.018f, 0, z * .020f}, bb + vec3{-.090f, -.006f, z * .042f}, ar + vec3{.014f, 0, z * .058f}}, .0100f, .0085f, b.n(8), 4);
      b.rbox(ar + vec3{.004f, .003f, z * .058f}, {.028f, .016f, .0035f}, .003f, .05f);
      b.steel();
      b.bar(ar + vec3{0, 0, z * .060f}, ar + vec3{0, 0, z * .072f}, .010f, 6);
      b.st(0xc4c8cc, M_METAL, .3f, .9f);
      b.m.cyl(ar + vec3{0, 0, z * .070f}, ar + vec3{0, 0, z * .174f}, .0185f, .0185f, b.n(12));
      if (q == 2) {
        b.dark();
        for (int i = 0; i < 5; i++) b.m.cyl(ar + vec3{0, 0, z * (.090f + i * .016f)}, ar + vec3{0, 0, z * (.093f + i * .016f)}, .0192f, .0192f, 12, false);
      }
      b.paint();
      if (q) {
        b.pipe({ht + vec3{-.02f, -.03f, z * .018f}, hb + vec3{-.03f, .005f, z * .018f}, ht + vec3{-.09f, -.055f, z * .016f}}, .003f, .003f, 4, 1);
      }
    }
    b.m.cyl(bb - vec3{0, 0, .036f}, bb + vec3{0, 0, .036f}, .0245f, .0245f, b.n(16));
    b.bar(ar + vec3{.300f, -.004f, -.040f}, ar + vec3{.300f, -.004f, .040f}, .008f, 6);
    b.chrome();
    b.pipe({sc + vec3{0, .010f, 0}, sc + vec3{-.022f, .088f, 0}}, .0135f, .0135f, b.n(10));
    b.dark();
    b.bar(sc + vec3{-.002f, .004f, 0}, sc + vec3{-.006f, .020f, 0}, .0195f, 10);
    b.st(0x1c1c1f, M_CLOTH, .6f);
    {
      vec3 o = sc + vec3{-.030f, .105f, 0};
      b.hull({{o.x - .125f, o.y + .008f, .040f, .010f},
              {o.x - .105f, o.y + .009f, .062f, .017f},
              {o.x - .050f, o.y + .005f, .060f, .018f},
              {o.x + .020f, o.y + .004f, .036f, .016f},
              {o.x + .090f, o.y + .008f, .021f, .013f},
              {o.x + .115f, o.y + .008f, .008f, .006f}},
             18, .8f);
      b.st(0xc42a1c, M_CLOTH, .6f);
      if (q) b.hull({{o.x - .060f, o.y + .021f, .020f, .003f}, {o.x + .030f, o.y + .019f, .012f, .003f}}, 8);
    }
    if (q) {
      b.dark();
      vec3 ub = lerp(sc, ar, .60f) + vec3{.012f, .030f, 0};
      for (float z : {-1.f, 1.f}) {
        b.pipe({ub + vec3{.0f, -.010f, z * .056f}, ub + vec3{-.004f, .030f, z * .050f}, ub + vec3{.012f, .055f, 0}}, .0065f, .006f, 6, 4);
        b.rubber();
        b.rbox(ub + vec3{-.012f, -.016f, z * .030f}, {.020f, .006f, .008f}, .002f, .8f);
        b.dark();
      }
      b.plastic();
      b.pipe({g.head + ax * .062f + vec3{-.03f, 0, .012f}, ht + vec3{-.10f, .010f, .016f}, sc + vec3{.08f, .012f, .016f}, sc + vec3{-.01f, -.010f, .022f},
              ub + vec3{.02f, .075f, 0}},
             .0030f, .0030f, 5, 5, false);
      vec3 d0 = hb, d1 = bb, dd = norm(d1 - d0);
      for (float z : {-1.f, 1.f}) {
        vec3 a = lerp(d0, d1, z > 0 ? .82f : .24f) + vec3{0, 0, z * .0196f}, r = dd * (z > 0 ? -.25f : .25f), u = norm(vec3{-dd.y, dd.x, 0}) * .024f;
        if (u.y < 0) u = -u;
        b.sticker(a - u, r, u * 2.f, BikeKit::tBmx);
      }
    }
    b.chain(bb, .072f, ar, .034f, .040f);
    {
      BikeKit &c = k[BP_CRANK];
      c.sprocket(bb + vec3{0, 0, .040f}, .072f, 40, 0xc42a1c);
      c.st(0xb9bdc1, M_METAL, .25f, .95f);
      for (float z : {-1.f, 1.f}) {
        vec3 a = bb + vec3{0, 0, z * .056f}, e = bb + vec3{z * g.crankR, 0, z * .070f};
        c.pipe({a, lerp(a, e, .5f), e}, .0125f, .0095f, c.n(10), 2);
        c.m.cyl(a - vec3{0, 0, .010f}, a + vec3{0, 0, .010f}, .019f, .019f, c.n(14));
        c.m.cyl(e - vec3{0, 0, .008f}, e + vec3{0, 0, .008f}, .0145f, .0145f, c.n(12));
      }
      c.dark();
      c.bar(bb - vec3{0, 0, .062f}, bb + vec3{0, 0, .062f}, .010f, 8);
    }
    {
      BikeKit &p = k[BP_PEDAL];
      p.st(0x9ea3a7, M_METAL, .35f, .8f);
      for (float x : {-.043f, .043f}) p.rbox({x, 0, 0}, {.0055f, .010f, .046f}, .003f);
      for (float z : {-.040f, .040f}) p.rbox({0, 0, z}, {.043f, .010f, .0055f}, .003f);
      p.dark();
      p.bar({0, 0, -.052f}, {0, 0, .052f}, .010f, 8);
      if (q == 2)
        for (float x : {-.043f, .043f})
          for (float z : {-.034f, 0.f, .034f}) p.m.box({x, .012f, z}, {.002f, .003f, .002f});
    }
    {
      BikeKit &t = k[BP_STAND];
      t.steel();
      t.pipe({bb + vec3{-.045f, -.010f, -.030f}, bb + vec3{-.030f, -.140f, -.095f}, {bb.x - .010f, .012f, -.165f}}, .0065f, .006f, t.n(8), 3);
    }
  }

  void draw(const VehS &o, const View &v, float dist) {
    int b = bikeIdx(o.kind), q = dist < 11 * std::min(1.f, 1.05f / v.fov) ? 2 : dist < 55 ? 1 : 0;
    BikeRig g(o);
    const vec4 tint{o.col.x, o.col.y, o.col.z, 1};
    auto put = [&](int part_, const mat4 &X) {
      const GpuMesh &m = part[b][part_][q];
      if (m.n) R.inst(&m, X, tint);
    };
    put(BP_BODY, g.body.mat());
    put(BP_BARS, g.bars.mat());
    put(BP_LEGS, g.legs.mat());
    put(BP_ARM, g.arm.mat());
    put(BP_WHEEL_F, g.wheelF.mat());
    put(BP_WHEEL_R, g.wheelR.mat());
    if (b == 3) {
      put(BP_CRANK, g.crank.mat());
      for (int s = 0; s < 2 && q; s++)
        put(BP_PEDAL, mTrans(g.crank.at(g.g->bb + vec3{s ? g.g->crankR : -g.g->crankR, 0, s ? .128f : -.128f})) * mQuat(g.body.q));
    }
    if (q) {
      float up = 1 - o.ex[BX_KICK];
      BikeFrame st = g.body.turn(b == 0   ? vec3{0, .30f, -.11f}
                                 : b == 1 ? vec3{.12f, .21f, -.125f}
                                 : b == 2 ? vec3{-.08f, .215f, 0}
                                          : vec3{-.14f, .275f, -.03f},
                                 qaxis({0, 0, 1}, -1.45f * up));
      put(BP_STAND, st.mat());
    }
    if ((o.lights & VL_HEAD) && part[b][BP_HEADLAMP][q].n) {
      put(BP_HEADLAMP, (b ? g.bars : g.body).mat());
      vec3 h = b == 1 ? vec3{.78f, .80f, 0} : b == 2 ? vec3{.42f, .97f, 0} : vec3{.74f, .80f, 0};
      const BikeFrame &f = b ? g.bars : g.body;
      if (dist < 90 && gEnv.night() > .15f && !(o.broken & 1u << VP_LAMP_L))
        R.light(f.at(h), vec3{5.0f, 4.35f, 3.2f} * gEnv.night(), 26, norm(f.dir({1, -.10f, 0})), .86f);
    }
    if ((o.lights & VL_BRAKE) && part[b][BP_TAILLAMP][q].n) put(BP_TAILLAMP, g.body.mat());
    if (o.lights & VL_BRAKE && part[b][BP_TAILLAMP][q].n && dist < 40) R.light(g.body.at({b == 1 ? -1.18f : -1.05f, .6f, 0}), {1.4f, .12f, .06f}, 3.2f);
  }
};
static BikeArt bikeArt;
static void drawBike(const VehS &o, const View &v, float dist) { bikeArt.draw(o, v, dist); }
// ---- vehicles as things to bump into, stand on and shoot at ----------------------
// A body is a box with a lower bonnet and boot. All of this works for cars on their side or roof as well.
static float bodyTop(int kind, float x) {  // height of the outside at x along the body, body frame
  const VehSpec &s = VEH[kind];
  float u = x / s.half.x, hi = s.cy + s.half.y, lo = s.cy + s.half.y * .27f;
  if (s.cls != VC_CAR) return s.cy + s.half.y * .3f;
  if (kind == VK_BUS) return hi;
  if (kind == VK_TRUCK) return u > .92f ? lo : hi;
  if (kind == VK_VAN) return lerp(hi, lo, smooth(.62f, .84f, u));
  if (kind == VK_LIMO) return lerp(lerp(hi, lo, smooth(.48f, .66f, u)), lo, smooth(-.62f, -.78f, u));
  float f = lerp(hi, lo, smooth(.14f, .44f, u));
  return kind == VK_SUV || kind == VK_COMPACT ? f : lerp(f, lo, smooth(-.46f, -.72f, u));
}
static bool carNear(const Vehicle &c, vec3 p, float r) {
  float R = c.s().half.x + r + .6f;
  vec3 d = c.p - p;
  return c.on && fabsf(d.x) < R && fabsf(d.z) < R && fabsf(d.y) < R + 1;
}
static vec3 carVel(const Vehicle &c, vec3 at) { return c.v + cross(c.w, at - c.cg()); }
// Pushes a ball out of a body. Returns the depth, 0 when it does not touch; n is the way out in the world.
static float carBall(const Vehicle &c, vec3 at, float r, vec3 &n) {
  const VehSpec &s = c.s();
  vec3 l = c.local(at), h = s.half;
  float top = bodyTop(c.kind, clampf(l.x, -h.x, h.x)), bot = s.cy - h.y, hz = s.cls == VC_CAR ? h.z : h.z * .6f;
  vec3 q{clampf(l.x, -h.x, h.x), clampf(l.y, bot, top), clampf(l.z, -hz, hz)}, d = l - q;
  float e = len(d);
  if (e >= r) return 0;
  if (e > 1e-4f) {
    n = c.dir(d / e);
    return r - e;
  }
  float px = h.x - fabsf(l.x), pz = hz - fabsf(l.z), py = top - l.y;
  if (py < pz && py < px) {
    n = c.up();
    return py + r;
  }
  if (pz < px) {
    n = c.right() * sgn(l.z);
    return pz + r;
  }
  n = c.fwd() * sgn(l.x);
  return px + r;
}
static float carRay(const Vehicle &c, vec3 o, vec3 d, float best) {  // distance along a ray to a body, or best
  const VehSpec &s = c.s();
  vec3 a = c.local(o), v = qrot(qconj(c.q), d), h = s.half;
  bool car = s.cls == VC_CAR;
  float belt = bodyTop(c.kind, h.x), hi = s.cy + h.y, bot = s.cy - h.y;
  auto box = [&](vec3 lo, vec3 up) {
    float t0 = 0, t1 = best;
    const float A[] = {a.x, a.y, a.z}, V[] = {v.x, v.y, v.z}, L[] = {lo.x, lo.y, lo.z}, U[] = {up.x, up.y, up.z};
    for (int i = 0; i < 3; i++) {
      if (fabsf(V[i]) < 1e-6f) {
        if (A[i] < L[i] || A[i] > U[i]) return;
        continue;
      }
      float x = (L[i] - A[i]) / V[i], y = (U[i] - A[i]) / V[i];
      if (x > y) std::swap(x, y);
      t0 = std::max(t0, x);
      t1 = std::min(t1, y);
    }
    if (t0 <= t1) best = std::min(best, t0);
  };
  box({-h.x, bot, car ? -h.z : -h.z * .6f}, {h.x, car ? belt : hi, car ? h.z : h.z * .6f});
  if (car && hi - belt > .1f) {
    float f = h.x, b = -h.x;
    while (f > 0 && bodyTop(c.kind, f) < hi - .15f) f -= .08f;
    while (b < 0 && bodyTop(c.kind, b) < hi - .15f) b += .08f;
    box({b, belt - .05f, -h.z * .86f}, {f, hi, h.z * .86f});
  }
  return best;
}
static float carsRay(vec3 o, vec3 d, float best, int *who = nullptr, int skip = -1) {
  for (auto &c : cars.v) {
    if (!c.on || c.id == skip) continue;
    vec3 e = c.p - o;
    float t = dot(e, d), R = c.s().half.x + 1.5f;
    if (t < -R || t > best + R || dot(e, e) - t * t > R * R) continue;
    float h = carRay(c, o, d, best);
    if (h < best) {
      best = h;
      if (who) *who = c.id;
    }
  }
  return best;
}
static float carsGround(vec3 p, float yMax, int *who, int skip = -1) {  // top of the highest body under a point and not above yMax, else far below
  float y = -1e9f;
  for (auto &c : cars.v)
    if (c.id != skip && carNear(c, p, .1f) && c.s().cls == VC_CAR) {
      float o = c.p.y + 6, t = carRay(c, {p.x, o, p.z}, {0, -1, 0}, 12), h;
      if (t >= 12) continue;
      if (c.up().y > .85f) {
        vec3 l = c.local({p.x, o - t, p.z});
        h = c.at({l.x, bodyTop(c.kind, l.x), l.z}).y;
      } else
        h = o - t;
      if (h <= yMax && h > y) {
        y = h;
        if (who) *who = c.id;
      }
    }
  return y;
}

// ---- limp bodies -----------------------------------------------------------------
// The joints of a Skel as Verlet particles held together by the length of the bones, with bending limits for knees, elbows and hips.
// start() from whatever pose the body is in; step() until settled(); then rise() and keep stepping until standing().
struct Ragdoll {
  vec3 p[J_N], q[J_N];
  float L[33] = {}, t = 0, still = 0, slam = 0, upT = -1;
  int skip = -1, over = -1;
  bool on = false, front = false, wet = false;
  vec3 foot;
  float yaw = 0;
  Skel lie;  // slam: hardest knock so far, m/s. skip: a vehicle that is ignored for the first moments. foot, yaw: where he stands up
  static const int (*bones())[2] {
    static const int C[33][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                                 {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                                 {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
    return C;
  }
  void start(const Skel &k, vec3 v, vec3 spin = {0, 0, 0}, int skipVeh = -1, float dt = 1 / 120.f) {
    const int(*C)[2] = bones();
    on = true;
    t = still = slam = 0;
    upT = -1;
    skip = skipVeh;
    over = -1;
    for (int i = 0; i < 33; i++) L[i] = len(k.j[C[i][0]] - k.j[C[i][1]]);
    for (int i = 0; i < J_N; i++) {
      p[i] = k.j[i];
      q[i] = p[i] - (v + cross(spin, k.j[i] - k.j[J_PELVIS])) * dt;
    }
  }
  void hit(vec3 at, vec3 dv, float dt = 1 / 120.f) {
    for (int i = 0; i < J_SOL; i++) q[i] -= dv * (dt * (.25f + .75f * expf(-dot(p[i] - at, p[i] - at) * 9)));
    still = 0;
  }  // a knock at a point: dv is the change of speed right there
  vec3 vel(float dt = 1 / 120.f) const { return ((p[0] - q[0]) + (p[1] - q[1])) * (.5f / dt); }
  bool settled() const { return still > .30f || t > 7; }
  bool standing() const { return upT > 1.30f; }
  void step(float dt) {
    t += dt;
    if (upT >= 0) {
      upT += dt;
      return;
    }
    const int(*C)[2] = bones();
    static const float RAD[J_SOL] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
    const float g2 = 11.2f * dt * dt, vmax = 45 * dt;
    wet = false;
    for (int i = 0; i < J_SOL; i++) {
      vec3 v = (p[i] - q[i]) * .9992f;
      float l = len(v), wy = waterY(p[i].x, p[i].z);
      if (l > vmax) v *= vmax / l;
      bool w = p[i].y < wy;
      if (w) {
        v *= .955f;
        wet = true;
      }
      if (l > RAD[i] * .8f && l > .02f) {
        float r = W.ray(p[i], v / l, l + RAD[i], true);
        if (r < l) v *= std::max(0.f, r - RAD[i] * .5f) / l;
      }
      q[i] = p[i];
      p[i] += v + vec3{0, w ? g2 * sat((wy - p[i].y) * 3) * .8f - g2 * .35f : -g2, 0};
    }
    auto apart = [&](int a, int b, float m) {
      vec3 d = p[b] - p[a];
      float l = len(d);
      if (l < m && l > 1e-5f) {
        d *= .5f * (l - m) / l;
        p[a] += d;
        p[b] -= d;
      }
    };
    auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
      float e = lim - dot(p[k] - (p[a] + p[c]) * .5f, f);
      if (e > 0) {
        p[k] += f * (e * .4f);
        p[a] -= f * (e * .2f);
        p[c] -= f * (e * .2f);
      }
    };  // knees bend forward, elbows back
    for (int it = 0; it < 9; it++) {
      for (int i = 0; i < 33; i++) {
        vec3 &a = p[C[i][0]], &b = p[C[i][1]];
        vec3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        d *= .5f * (l - L[i]) / l;
        a += d;
        b -= d;
      }
      vec3 up = p[J_CHEST] - p[J_PELVIS], f = norm(cross(up, p[J_HIPR] - p[J_HIPL])), fc = norm(cross(p[J_NECK] - p[J_CHEST], p[J_SHR] - p[J_SHL]));
      hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
      hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
      hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
      hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
      for (int q_ : {(int)J_HIPL, (int)J_HIPR}) {
        float e = -.17f - dot(p[q_ + 1] - p[q_], f);
        if (e > 0) {
          p[q_ + 1] += f * (e * .5f);
          p[J_PELVIS] -= f * (e * .3f);
        }
      }  // hips do not fold backwards
      apart(J_HIPL, J_ANL, .36f);
      apart(J_HIPR, J_ANR, .36f);
      apart(J_CHEST, J_KNL, .32f);
      apart(J_CHEST, J_KNR, .32f);
      apart(J_CHEST, J_ANL, .50f);
      apart(J_CHEST, J_ANR, .50f);
      apart(J_ANL, J_ANR, .16f);
      apart(J_KNL, J_KNR, .16f);
      apart(J_SHL, J_HAL, .22f);
      apart(J_SHR, J_HAR, .22f);
      apart(J_HEAD, J_HAL, .17f);
      apart(J_HEAD, J_HAR, .17f);
      apart(J_CHEST, J_HAL, .19f);
      apart(J_CHEST, J_HAR, .19f);
      apart(J_PELVIS, J_HAL, .2f);
      apart(J_PELVIS, J_HAR, .2f);
      apart(J_HEAD, J_KNL, .24f);
      apart(J_HEAD, J_KNR, .24f);
    }
    const Vehicle *near[4];
    int nn = 0;
    for (auto &c : cars.v)
      if (nn < 4 && c.on && !((c.id == skip || c.id == over) && t < .5f) && carNear(c, p[0], 1.3f)) near[nn++] = &c;
    float fast = 0;
    for (int i = 0; i < J_SOL; i++) {  // contacts change the speed only by the impact, never by the push out
      vec3 &a = p[i], v = a - q[i], pn;
      float rd = RAD[i];
      Ground g = W.ground(a.x, a.z, a.y + .35f);
      int ramp = g.n.y < .999f ? g.id : -1;
      if (ramp < 0 && g.y > a.y - rd + .13f) g = W.ground(a.x, a.z, a.y - rd + .13f);
      auto touch = [&](vec3 nn_, float mu, vec3 cv) {
        v -= cv;
        float vn = dot(v, nn_);
        if (vn < 0) {
          slam = std::max(slam, -vn / dt);
          vec3 vt = v - nn_ * vn;
          float l = len(vt), cut = mu * (g2 - vn);
          v = vt * (l > cut ? 1 - cut / l : 0) - nn_ * (vn * .18f);
        }
        v += cv;
      };
      if (g.y + rd > a.y) {
        a.y = g.y + rd;
        touch(g.n, .55f, {0, 0, 0});
      }
      vec3 b = a;
      b.y -= rd;
      if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
        a.x = b.x;
        a.z = b.z;
        touch(pn, .3f, {0, 0, 0});
      }
      for (int k = 0; k < nn; k++)
        if (float dp = carBall(*near[k], a, rd, pn); dp > 0) {
          const vec3 cv = carVel(*near[k], a) * dt;
          a += pn * std::min(dp, .02f + std::max(0.f, dot(cv - v, pn)));
          touch(pn, .35f, cv);
        }  // eased out of a body he lies in: the bones would turn a jump into speed
      q[i] = a - v;
      fast = std::max(fast, dot(v, v));
    }
    still = sqrtf(fast) < .55f * dt || (t > 1.3f && dot(vel(), vel()) < .3f * .3f) ? still + dt
            : wet && t > 1.2f                                                      ? still + dt * .5f
                                                                                   : std::max(0.f, still - dt);
    p[J_SOL] = p[J_ANL];
    p[J_SOR] = p[J_ANR];
    p[J_PML] = p[J_HAL];
    p[J_PMR] = p[J_HAR];
  }
  void rise() {  // on his back he sits up towards his feet, on his face he pushes himself up
    lie = raw();
    upT = 0;
    vec3 up = p[J_CHEST] - p[J_PELVIS], f = cross(up, p[J_HIPR] - p[J_HIPL]), h = flat(up);
    front = f.y < 0;
    if (len(h) < .08f) h = flat(front ? f : -f);
    if (len(h) < .01f) h = {1, 0, 0};
    h = norm(h);
    yaw = front ? atan2f(h.z, h.x) : atan2f(-h.z, -h.x);
    foot = p[J_PELVIS] + (front ? h * -.02f : h * -.42f);
    foot.y = p[J_PELVIS].y;
    vec3 n;
    W.collide(foot, .3f, .4f, 1.6f, n);
    for (auto &c : cars.v)
      if (carNear(c, foot, .5f))
        if (float d = carBall(c, foot + vec3{0, .5f, 0}, .32f, n); d > 0 && n.y < .7f) foot += norm(flat(n)) * d;
    foot.y = std::max(W.ground(foot.x, foot.z, p[J_PELVIS].y + .45f).y, carsGround(foot, p[J_PELVIS].y + .25f, nullptr));
  }
  Skel raw() const {
    Skel k;
    memcpy(k.j, p, sizeof k.j);
    return k;
  }
  Skel skel(const Look &l) const {
    if (upT < 0) return raw();
    return blendSkel(lie, clipSkel(foot, yaw, front ? CL_UPFRONT : CL_UPBACK, upT + .06f, l), smooth(0, .42f, upT));
  }
};

// ---- the pose of a passer-by, a policeman or anybody else in Snap::npc -----------
// COWER and HANDSUP: a is how far into it, 0..1. RUN: b > 0 throws the arms up in panic. AIM: a pitch of the gun, b recoil 0..1. PUNCH: a seconds into it, b 0
// jab, 1 cross, 2 hook, 3 kick, 4 bat. FALLEN: lying still, a varies it. The phase of anyone faster than a walk advances by speed * dt * TAU / strideOf(speed).
static Skel npcSkel(const NpcS &n, const Look &l, const Snap &s) {
  static const Clip *hits[] = {&CL_JAB, &CL_CROSS, &CL_HOOK, &CL_KICK, &CL_BAT};
  Move m;
  m.phase = n.phase;
  m.speed = n.speed;
  switch (n.pose) {
    case PK_RAGDOLL: {
      int i = (int)(n.a + .5f);
      if (i >= 0 && i < RAG_ALL) return s.rag[i].k;
      break;
    }
    case PK_COWER: {
      PoseKey k = keyAt(CL_COWER, n.a);
      k.v[KP_Y] += .008f * sinf(s.t * 17 + n.id);
      return sized(solveBody(poseBody(n.p, n.yaw, k, l)), n.p, l.scale);
    }
    case PK_HANDSUP:
      return clipSkel(n.p, n.yaw, CL_HANDSUP, .5f + .5f * sinf(s.t * .9f + n.id), l);
    case PK_FALLEN:
      return clipSkel(n.p, n.yaw, CL_FALLEN, n.a, l);
    case PK_PUNCH:
      return clipSkel(n.p, n.yaw, *hits[std::max(0, std::min(4, (int)(n.b + .5f)))], n.a, l, 1);
    case PK_SIT:
      return walkSkel(n.p, n.yaw, n.phase, 0, n.react, n.cheer, true, l, n.id);
    case PK_RUN: {
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      if (n.b > .05f)
        for (int q = 0; q < 2; q++) {
          vec3 f = yawDir(n.yaw), o = cross(f, vec3{0, 1, 0}) * (q ? 1.f : -1.f), sh = shoulderAt(b, q);
          reachTo(b, q, sh + f * .16f + vec3{0, .34f + .05f * sinf(s.t * 14 + q * 2 + n.id), 0} + o * .10f, o - vec3{0, .5f, 0}, n.b);
        }
      return sized(solveBody(b), n.p, l.scale);
    }
    case PK_AIM: {
      m.crouch = n.cheer;
      BodyIn b = moveBody(n.p, n.yaw, m, l, s.t);
      vec3 f = yawDir(n.yaw);
      aimPose(b, f * cosf(n.a) + vec3{0, sinf(n.a), 0}, false, 1, n.b);
      return sized(solveBody(b), n.p, l.scale);
    }
    default:
      break;
  }
  return walkSkel(n.p, n.yaw, n.phase, n.speed, n.react, n.cheer, false, l, n.id);
}
