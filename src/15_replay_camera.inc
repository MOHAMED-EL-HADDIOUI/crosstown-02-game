// ============================================================================
//  15. REPLAY + CAMERA
//     Every simulation tick is recorded. Z turns the last trick into a short
//     edit: the run is split into beats, each beat gets the clearest of many
//     planned camera moves, and time ramps in and out of slow motion.
// ============================================================================

// The last half minute of the world, tick by tick. Little of a Snap changes from one tick to the next, so every person, bird, vehicle, loose piece and limp
// body is stored on its own, when it has changed, in one ring of bytes; a tick is a table saying where the newest version of each lies. Whatever is far from
// the player is stored every fourth tick only. Everything in Snap before npc[] and after far[] is kept as it is, so new fields there need nothing here.
struct Recorder {
  static const int CAP = 120 * 30, CLUMP = 32, SLOTS = NPC_ALL + BIRD_N + VEH_MAX + DEB_N + RAG_ALL + FAR_N / CLUMP, FAR = 4;
  static const size_t BYTES = 30u << 20, HEAD = offsetof(Snap, npc), TAIL = offsetof(Snap, far) + sizeof(FarS) * FAR_N;
  static_assert(offsetof(Snap, bird) == HEAD + sizeof(NpcS) * NPC_ALL && offsetof(Snap, veh_) == offsetof(Snap, bird) + sizeof(BirdS) * BIRD_N &&
                    offsetof(Snap, deb) == offsetof(Snap, veh_) + sizeof(VehS) * VEH_MAX && offsetof(Snap, rag) == offsetof(Snap, deb) + sizeof(DebS) * DEB_N &&
                    offsetof(Snap, far) == offsetof(Snap, rag) + sizeof(RagS) * RAG_ALL,
                "the lists of a Snap must follow each other: npc, bird, veh_, deb, rag, far");
  struct Tick {
    uint64_t from;
    uint32_t head;
    long dents;
    float rain, wet, fog;
  };  // from: where in the ring this tick began. The rest is what a replay needs besides the Snap
  std::vector<uint8_t> ring;
  std::vector<uint32_t> tab;
  std::vector<Tick> tick_;
  Snap now, held;
  uint64_t pos = 0, born[SLOTS] = {};
  uint32_t last[SLOTS] = {};
  long count = 0,
       low = 0;  // now: the newest tick in full; held: the newest stored version of everything; tab: byte offset of each version, + 1 when it was far away
  template <class F>
  static void slots(F &&f) {
    int k = 0;
    auto run = [&](size_t at, size_t size, int n) {
      for (int i = 0; i < n; i++) f(k++, at + size * i, size, i);
    };
    run(HEAD, sizeof(NpcS), NPC_ALL);
    run(offsetof(Snap, bird), sizeof(BirdS), BIRD_N);
    run(offsetof(Snap, veh_), sizeof(VehS), VEH_MAX);
    run(offsetof(Snap, deb), sizeof(DebS), DEB_N);
    run(offsetof(Snap, rag), sizeof(RagS), RAG_ALL);
    run(offsetof(Snap, far), sizeof(FarS) * CLUMP, FAR_N / CLUMP);
  }
  static bool away(const Snap &s, int k, int i) {
    vec3 d;
    float r;
    if (k < NPC_ALL)
      d = s.npc[i].p - s.pos, r = 26;
    else if (k < NPC_ALL + BIRD_N)
      d = s.bird[i].p - s.pos, r = 12;
    else if (k < NPC_ALL + BIRD_N + VEH_MAX)
      d = s.veh_[i].p - s.pos, r = 48;
    else
      return k >= SLOTS - FAR_N / CLUMP;
    return dot(d, d) > r * r;
  }
  static bool other(const Snap &a, const Snap &b, int k, int i) {
    return k < NPC_ALL ? a.npc[i].id != b.npc[i].id || a.npc[i].pose != b.npc[i].pose
                       : k >= NPC_ALL + BIRD_N && k < NPC_ALL + BIRD_N + VEH_MAX && (a.veh_[i].kind != b.veh_[i].kind || a.veh_[i].gen != b.veh_[i].gen);
  }  // somebody else has taken the slot
  uint32_t store(const uint8_t *p, size_t n, const uint8_t *more = nullptr, size_t m = 0) {
    size_t at = pos % BYTES;
    if (at + n + m > BYTES) pos += BYTES - at, at = 0;
    memcpy(&ring[at], p, n);
    if (m) memcpy(&ring[at + n], more, m);
    pos += n + m;
    return (uint32_t)at;
  }
  void push(const Snap &s) {
    if (ring.empty()) {
      ring.resize(BYTES);
      tab.resize((size_t)CAP * SLOTS);
      tick_.resize(CAP);
    }
    Tick &t = tick_[count % CAP];
    t = {pos, 0, gDents.puts, gEnv.rain, gEnv.wet, gEnv.fog};
    const uint8_t *src = (const uint8_t *)&s;
    uint8_t *old = (uint8_t *)&held;
    t.head = store(src, HEAD, src + TAIL, sizeof(Snap) - TAIL);
    uint32_t *row = &tab[count % CAP * SLOTS];
    slots([&](int k, size_t at, size_t size, int i) {
      bool far = away(s, k, i),
           keep = count && pos - born[k] < BYTES / 4 && (!memcmp(src + at, old + at, size) || (far && count % FAR && !other(s, held, k, i)));
      if (!keep) {
        size_t p0 = pos;
        last[k] = store(src + at, size);
        born[k] = p0;
        memcpy(old + at, src + at, size);
      }
      row[k] = last[k] | far;
    });
    now = s;
    count++;
    while (low < count - CAP + 1 || pos - tick_[low % CAP].from > BYTES * 3 / 4 - sizeof(Snap) || gDents.puts - tick_[low % CAP].dents > DentPool::N * 3 / 5)
      low++;  // dented shapes live in a ring of their own
  }
  long oldest() const { return low; }
  long in(long i) const { return std::max(low, std::min(i, count - 1)); }
  const Tick &extra(long i) const { return tick_[in(i) % CAP]; }
  const Snap &head(long i) const { return *(const Snap *)&ring[tick_[in(i) % CAP].head]; }  // the player only: everything before npc[]
  template <class T>
  const T &item(long i, int k) const {
    return *(const T *)&ring[tab[in(i) % CAP * SLOTS + k] & ~1u];
  }
  const NpcS &npc(long i, int k) const { return item<NpcS>(i, k); }
  const VehS &veh(long i, int k) const { return item<VehS>(i, NPC_ALL + BIRD_N + k); }
  void load(Snap &o, long i, long far, const uint32_t *flag) const {
    i = in(i);
    far = in(far);
    uint8_t *dst = (uint8_t *)&o;
    const uint32_t *a = &tab[i % CAP * SLOTS], *b = &tab[far % CAP * SLOTS];
    const uint8_t *h = &ring[tick_[i % CAP].head];
    memcpy(dst, h, HEAD);
    if (sizeof(Snap) > TAIL) memcpy(dst + TAIL, h + HEAD, sizeof(Snap) - TAIL);
    slots([&](int k, size_t at, size_t size, int) { memcpy(dst + at, &ring[(flag[k] & 1 ? b[k] : a[k]) & ~1u], size); });
  }
  const Snap &at(long i) const {
    if (i >= count - 1) return now;
    static Snap s[2];
    static int n = 0;
    n ^= 1;
    load(s[n], i, i, &tab[in(i) % CAP * SLOTS]);
    return s[n];
  }
  // The world at a moment between two ticks.
  void sample(double t, Snap &o) const {
    static Snap a, b, c;
    long i = in((long)floor(t)), j = std::max(low, i - i % FAR), e = std::min(j + FAR, count - 1);
    const uint32_t *flag = &tab[i % CAP * SLOTS];
    float f = sat((float)(t - i)), g = sat((float)(t - j) / std::max(1L, e - j));
    load(a, i, j, flag);
    load(b, i + 1, e, flag);
    if (e == count - 1 && e % FAR)
      slots([&](int k, size_t at, size_t size, int) {
        if (flag[k] & 1) memcpy((uint8_t *)&b + at, (const uint8_t *)&now + at, size);
      });
    mixSnap(o, a, b, f);
    mixSnap(c, a, b, g);
    slots([&](int k, size_t at, size_t size, int) {
      if (flag[k] & 1) memcpy((uint8_t *)&o + at, (uint8_t *)&c + at, size);
    });
    if ((int)gDents.d.size() < DentPool::N + VEH_MAX)
      gDents.d.resize(DentPool::N + VEH_MAX);  // bodies bend smoothly in slow motion: shapes between two ticks go into spare rows behind the ring
    for (int k = 0; k < VEH_MAX; k++) {
      const VehS &x = a.veh_[k], &y = b.veh_[k];
      if (x.kind < 0 || y.kind < 0 || x.gen != y.gen || x.dent == y.dent) continue;
      float u = flag[NPC_ALL + BIRD_N + k] & 1 ? g : f;
      Dent &d = gDents.d[DentPool::N + k];
      for (int n = 0; n < LN; n++) d.d[n] = lerp(x.dent >= 0 ? gDents.d[x.dent].d[n] : vec3{0, 0, 0}, y.dent >= 0 ? gDents.d[y.dent].d[n] : vec3{0, 0, 0}, u);
      o.veh_[k].dent = (int16_t)(DentPool::N + k);
    }
  }
};
static Recorder recd;

static vec3 rightOf(vec3 d) { return {-d.z, 0, d.x}; }

// ---- something worth seeing again ----
enum BeatKind { BT_LEAP, BT_HIT, BT_MISS, BT_SLIDE, BT_BOOM, BT_THROWN, BT_FALL, BT_SPLASH, BT_RIDE };
struct Beat {
  int kind;
  long a, t, b;
  float mag = 0;
  vec3 p;
  int veh = -1, with = -1;
};  // a..b: recorded ticks it lasts, t: the instant that matters; p: where; veh: the vehicle it is about, -1 the player with whatever he rides; with: the other
    // vehicle
struct Moment {
  int id = 0;
  float worth = 0;
  std::string title, tag;
  bool bad = false, trick = false;
  TrickRec rec;
  std::vector<Beat> beat;
  long t1 = 0;
};  // trick: scored by the skateboard's combo, rec says when; tag: what it was worth, in words

// Values planned every few ticks and read back through a cubic B-spline, so camera moves never show a corner.
struct Curve {
  static const int STEP = 6;
  double t0 = 0;
  std::vector<vec3> v;
  vec3 k(int i) const { return v[std::max(0, std::min(i, (int)v.size() - 1))]; }
  vec3 at(double t) const {
    double x = (t - t0) / STEP;
    int i = (int)floor(x);
    float f = (float)(x - i), g = 1 - f;
    return (k(i - 1) * (g * g * g) + k(i) * (3 * f * f * f - 6 * f * f + 4) + k(i + 1) * (3 * g * g * g - 6 * g * g + 4) + k(i + 2) * (f * f * f)) / 6.f;
  }
  void soften(int r, int passes) {
    while (passes--) {
      std::vector<vec3> o = v;
      for (int i = 0; i < (int)v.size(); i++) {
        vec3 s;
        for (int j = -r; j <= r; j++) s += o[std::max(0, std::min(i + j, (int)o.size() - 1))];
        v[i] = s / (2.f * r + 1);
      }
    }
  }
};

// Whom the cameras follow: the player and whatever he rides, one vehicle, or a place.
struct Star {
  int veh = -1;
  vec3 at, dir{1, 0, 0};
  float k = 1;
  int sub = -3;
};  // veh: -1 the player, -2 a place; sub: whoever draws the eye away from that place
struct Body {
  vec3 c, v;
  float k, rest;
  int veh;
};  // middle, speed, size (1: a man on a board), height of the middle above the ground at rest, vehicle slot or -1
static Body bodyAt(const Star &w, long i) {
  if (w.veh == -2) {
    vec3 c = w.at;
    if (w.sub > -2) {
      vec3 d = bodyAt({w.sub, w.at}, i).c - w.at;
      float L = len(d);
      if (L < 25) c += d * (std::min(L, 4.5f) / (L + .01f) * .6f);
    }
    return {c, w.dir, w.k, 1, -1};
  }
  const Snap &s = recd.head(i);
  int id = w.veh >= 0 ? w.veh : s.mode == PM_CAR || s.mode == PM_BIKE ? s.veh : -1;
  if (id >= 0 && recd.veh(i, id).kind >= 0) {
    const VehS &o = recd.veh(i, id), &p = recd.veh(i - 4, id), &n = recd.veh(i + 4, id);
    const VehSpec &q = VEH[o.kind];
    bool car = q.cls == VC_CAR;
    float h = car ? q.cy : .80f;
    vec3 v;
    if (p.gen == o.gen && n.gen == o.gen && p.kind >= 0 && n.kind >= 0) v = (n.p - p.p) * 15.f;
    vec3 m = o.p + qrot(o.q, {0, h, 0});
    m.y = std::max(m.y, waterY(m.x, m.z) + .35f);
    return {m, v, car ? .75f + q.half.x * .62f : q.cls == VC_MOTO ? 1.4f : 1.2f, h, id};
  }
  if (w.veh >= 0) return {w.at, {0, 0, 0}, 2.2f, .8f, -1};
  bool rides = s.mode == PM_BOARD && !(s.flags & SNF_BAIL);
  return {rides ? (s.sk.j[J_HEAD] + vec3{0, .1f, 0} + s.boardP) * .5f : s.sk.j[J_PELVIS] + vec3{0, .1f, 0}, s.flags & SNF_BAIL ? s.vel * .05f : s.vel, 1, .9f,
          -1};
}
// Somebody's recorded path, smoothed: middle of the body, direction of travel, ground below and size.
struct Motion {
  Star who;
  Curve body, dir, floor, size, calm;
  double a = 0, b = 0;  // calm: the path as a helicopter would fly it
  void build(double a_, double b_, const Star &w) {
    who = w;
    a = a_;
    b = b_;
    body.t0 = dir.t0 = floor.t0 = size.t0 = a;
    body.v.clear();
    dir.v.clear();
    floor.v.clear();
    size.v.clear();
    vec3 l = w.veh == -2 ? norm(flat(w.dir)) : yawDir(recd.head((long)a).heading), d = l;
    float big = 1;
    bool found = false;
    for (double t = a; t <= b + Curve::STEP; t += Curve::STEP) {
      Body p = bodyAt(w, (long)std::min(t, b));
      vec3 f = flat(p.v);
      body.v.push_back(p.c);
      if (len(f) > .8f)
        d = f;
      else
        d = norm(d) * .05f;
      if (!found && len(f) > .8f) {
        found = true;
        l = norm(f);
      }
      dir.v.push_back(d);
      floor.v.push_back({0, W.ground(p.c.x, p.c.z, p.c.y).y, 0});
      size.v.push_back({p.k, p.rest, 0});
      big = std::max(big, p.k);
    }
    body.soften(big > 1.1f ? 1 : 2, big > 1.1f ? 1 : 2);
    dir.soften(6, 2);
    floor.soften(3, 2);
    size.soften(3, 1);
    calm = body;
    calm.soften(9, 3);
    for (auto &q : dir.v) {
      if (len(q) > .02f) l = norm(q);
      q = l;
    }
  }
  vec3 dirAt(double t) const { return norm(dir.at(t)); }
  float k(double t) const { return size.at(t).x; }
};

enum ShotT {
  SH_LEAD,
  SH_ORBIT,
  SH_KERB,
  SH_DOLLY,
  SH_FOLLOW,
  SH_CRANE,
  SH_LONG,
  SH_HELI,
  SH_TOP,
  SH_NOSE,
  SH_WHEEL,
  SH_CABIN
};  // the last three are bolted to a vehicle
struct Ramp {
  double a, b;
  float s, in = 18, out = 20;
};  // time runs at speed s between two ticks, easing in before and out after
struct Shot {
  ShotT type;
  int who = 0;
  double a, b;
  float speed = 1, side = 1, pace = 1, a0 = 0, a1 = 0, w = 0, fov = 1, tall = 3, dof = 0, shake = 0;
  vec3 fix, dir;
  Curve eye, aim;
  std::vector<Ramp> ramp;
  bool flash = false, whip = false;
  int v = 0;
};
struct Replay {
  bool on = false;
  TrickRec rec;
  std::string tag;
  std::vector<Shot> shots;
  size_t cur = 0;
  double t = 0;
  float shotT = 0, total = 0, jolt = 9, joltK = 1, back = 9;
  int variant = 0, shown = -1;
  Snap snap;
  vec3 eye, at;
  float seed = 0;
  long started = -1;
  bool film = false;  // film: action rather than skate video, so less tape and more lens
  std::vector<Ramp> slow;
  std::deque<Motion> cast;
  std::vector<std::pair<long, float>> bump;
  bool wide = false;
  float worn[12][9] = {};  // worn: how often each move was used on this moment already, so that asking again shows it anew

  // ---- time ----
  static float rate(double q, const std::vector<Ramp> &r, float pace = 1) {
    float v = 1;
    for (auto &w : r) v = std::min(v, lerp(1, w.s, smooth(-w.in, w.in * .45f, (float)(q - w.a)) * (1 - smooth(-w.out * .4f, w.out, (float)(q - w.b)))));
    return powf(v, pace);
  }
  static float playLen(double a, double b, const std::vector<Ramp> &r, float pace = 1) {
    float s = 0;
    for (double q = a; q < b; q += 3) s += (float)std::min(3.0, b - q) / (120 * rate(q, r, pace));
    return s;
  }
  float playLen(double a, double b) const { return playLen(a, b, slow); }

  // ---- planning a camera move ----
  static bool bolted(ShotT t) { return t >= SH_NOSE; }
  // Cameras fixed to the outside or the inside of a vehicle. o: the vehicle, e: lens, a: a point it looks at, both in the world.
  static void mount(const Shot &s, const VehS &o, vec3 &e, vec3 &a) {
    const VehSpec &q = VEH[o.kind];
    vec3 h = q.half;
    float z = s.side;
    bool car = q.cls == VC_CAR;
    const auto &f = carArt.info[o.kind];
    if (s.type == SH_CABIN) {
      vec3 st = q.seat;
      if (s.v == 0)
        e = {st.x + .98f, st.y + .46f, .16f}, a = {st.x - .3f, st.y + .56f, st.z * .9f};
      else if (s.v == 1)
        e = {st.x + .30f, st.y + .60f, -st.z + .12f}, a = {st.x + .06f, st.y + .55f, st.z};
      else
        e = {st.x - .30f, st.y + .64f, .03f}, a = {st.x + 2, st.y + .36f, -.04f};
      e.y = std::min(e.y, f.roofY - .16f);
    } else if (!car) {
      if (s.type == SH_NOSE)
        e = {h.x + .55f, .42f, z * .55f}, a = {-.2f, .95f, 0};
      else
        e = {-h.x - .35f, .36f, z * .62f}, a = {.7f, .75f, 0};
    } else if (s.type == SH_NOSE) {
      if (s.v == 0)
        e = {h.x + .10f, .40f, z * h.z * .5f}, a = {h.x + 9, .55f, 0};
      else
        e = {h.x + 1.0f, .46f, z * (h.z + .75f)}, a = {-h.x * .4f, q.cy * .95f, z * h.z * .2f};
    } else {
      if (s.v == 0)
        e = {q.axF - 1.45f, .40f, z * (h.z + .50f)}, a = {q.axF + .6f, .48f, z * (h.z * .9f)};
      else if (s.v == 1)
        e = {q.axR + 1.55f, .42f, z * (h.z + .55f)}, a = {q.axR - .8f, .55f, z * (h.z * .85f)};
      else
        e = {-h.x - .9f, .55f, z * (h.z + .55f)}, a = {h.x * .8f, q.cy * .9f, z * h.z * .45f};
    }
    e = o.p + qrot(o.q, e);
    a = o.p + qrot(o.q, a);
  }
  vec3 eyeAt(const Shot &s, double q) const {
    if (!bolted(s.type)) return s.eye.at(q);
    vec3 e, a;
    Body b = bodyAt(cast[s.who].who, (long)q);
    if (b.veh < 0) return b.c;
    mount(s, recd.veh((long)q, b.veh), e, a);
    return e;
  }
  vec3 aimAt(const Shot &s, double q) const {
    if (!bolted(s.type)) return s.aim.at(q);
    vec3 e, a;
    Body b = bodyAt(cast[s.who].who, (long)q);
    if (b.veh < 0) return b.c;
    mount(s, recd.veh((long)q, b.veh), e, a);
    return a;
  }
  vec3 ideal(const Shot &s, double q) const {
    const Motion &mo = cast[s.who];
    float u = clampf((float)((q - s.a) / (s.b - s.a)), -.15f, 1.15f), k = mo.k(q);
    bool car = k > 1.6f;
    vec3 p = mo.body.at(q), d = s.type == SH_ORBIT ? s.dir : mo.dirAt(q), r = rightOf(d) * s.side, g{p.x, 0, p.z};
    float fl = mo.floor.at(q).y, air = std::max(0.f, p.y - fl - mo.size.at(q).y);
    switch (s.type) {
      case SH_FOLLOW:
        return g - d * ((lerp(2.3f, 1.85f, u) + s.w * .5f) * k) + r * (lerp(.45f, .8f, s.w) * k) +
               vec3{0, fl + (car ? .62f : .38f) + air * .6f + (s.w > 1.5f ? 1.3f * k : 0), 0};
      case SH_LEAD:
        return g + d * (lerp(2.6f, 2.f, u) * k) + r * (lerp(.75f, 1.3f, s.w) * k) + vec3{0, fl + (car ? .50f : .34f) + air * .55f, 0};
      case SH_DOLLY:
        return g + r * (lerp(2.5f, 3.3f, s.w) * k * (car ? .82f : 1)) + d * (lerp(s.a0, s.a1, u) * k) + vec3{0, fl + (car ? .62f : .48f) + air * .6f, 0};
      case SH_ORBIT: {
        float a = lerp(s.a0, s.a1, u), R = lerp(2.95f, 2.5f, u) * k * (car ? .80f : 1);
        return g + (d * cosf(a) + r * sinf(a)) * R + vec3{0, std::max(fl + .32f, p.y - lerp(.75f, .05f, u) + (car ? s.w * 1.1f : 0)), 0};
      }
      case SH_CRANE:
        return s.fix + s.dir * (u * 1.1f * k) + vec3{0, lerp(0, 2.5f, smooth(-.1f, 1.1f, u)) * std::min(k, 1.9f), 0};
      case SH_HELI: {
        float a = lerp(s.a0, s.a1, u);
        vec3 c = mo.calm.at(q), rr = rightOf(s.dir) * s.side;
        return c + (s.dir * cosf(a) + rr * sinf(a)) * s.w + vec3{0, s.fix.y, 0};
      }
      case SH_TOP: {
        vec3 c = mo.calm.at(q);
        return c - s.dir * (s.w * .12f) + vec3{0, s.w * lerp(1.f, .8f, u), 0};
      }
      default:
        return s.fix;
    }
  }
  void bake(Shot &s) const {
    if (bolted(s.type)) return;
    const Motion &mo = cast[s.who];
    const int S = Curve::STEP;
    s.eye.t0 = s.aim.t0 = s.a - 3 * S;
    s.eye.v.clear();
    s.aim.v.clear();
    float lead = s.type == SH_DOLLY ? .30f : s.type == SH_LONG ? .12f : 0;
    for (double q = s.a - 3 * S; q <= s.b + 4 * S; q += S) {
      s.eye.v.push_back(ideal(s, q));
      s.aim.v.push_back(mo.body.at(q) + mo.dirAt(q) * (lead * mo.k(q)));
    }
    if (s.type == SH_KERB || s.type == SH_LONG) return;
    s.eye.soften(1, 2);
    int n = (int)s.eye.v.size();
    Curve up;
    up.v.resize(n);  // keep the lens above whatever it glides over
    for (int i = 0; i < n; i++) {
      vec3 e = s.eye.v[i];
      up.v[i].y = std::max(0.f, std::max(W.ground(e.x, e.z, std::max(e.y, mo.body.at(s.eye.t0 + i * S).y) + .45f).y + .26f, waterY(e.x, e.z) + .45f) - e.y);
    }
    Curve hi = up;
    for (int i = 0; i < n; i++)
      for (int j = -2; j <= 2; j++) hi.v[i].y = std::max(hi.v[i].y, up.k(i + j).y);
    hi.soften(2, 1);
    for (int i = 0; i < n; i++) s.eye.v[i].y += hi.v[i].y;
  }
  // Does the line from e to p touch a vehicle? A car counts as a low body with a cabin on top. pad widens it.
  static bool boxed(const VehS &o, vec3 e, vec3 p, float pad) {
    vec3 m = o.p - (e + p) * .5f;
    const VehSpec &q = VEH[o.kind];
    float R = q.half.x + pad + len(p - e) * .5f;
    if (dot(m, m) > R * R + 4) return false;
    quat c = qconj(o.q);
    const vec3 A = qrot(c, e - o.p) - vec3{0, q.cy, 0}, d = qrot(c, p - e);
    bool tall = q.cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK || o.kind == VK_VAN;
    float deck = tall ? 0 : clampf(std::max(bodyTop(o.kind, q.half.x * .78f), bodyTop(o.kind, -q.half.x * .85f)) - q.cy, -q.half.y * .5f, q.half.y);
    for (int k = 0; k < (tall ? 1 : 2); k++) {
      vec3 a = A, h = q.half;
      if (!tall && !k) {
        float t = (h.y + deck) * .5f;
        a.y += h.y - t;
        h.y = t;
      }
      if (k) h.x *= .52f, a.x += .25f;
      float t0 = 0, t1 = 1;
      for (int i = 0; i < 3 && t0 < t1; i++) {
        float x = (&a.x)[i], v = (&d.x)[i], w = (&h.x)[i] + pad;
        if (fabsf(v) < 1e-5f) {
          if (fabsf(x) > w) t1 = -1;
          continue;
        }
        float l = (-w - x) / v, r = (w - x) / v;
        if (l > r) std::swap(l, r);
        t0 = std::max(t0, l);
        t1 = std::min(t1, r);
      }
      if (t0 < t1) return true;
    }
    return false;
  }
  static bool screened(vec3 e, vec3 p, long i, int self) {  // people, cars, tree tops, cones and steam have no solid the ray test would find
    vec3 d = p - e;
    float L2 = dot(flat(d), flat(d)) + 1e-4f;
    auto near = [&](vec3 c, float r, float lo, float hi) {
      float k = sat(dot(flat(c - e), flat(d)) / L2);
      vec3 q = e + d * k;
      return len(flat(q - c)) < r && q.y > lo && q.y < hi;
    };
    const bool brolly = recd.extra(i).rain > .15f;
    for (int k = 0; k < NPC_ALL; k++)
      if (const NpcS &n = recd.npc(i, k); n.id >= 0)
        if (near(n.p, brolly ? .55f : .36f, n.p.y, n.p.y + (brolly ? 2.2f : 1.85f)) || len(flat(n.p - e)) < .75f) return true;
    for (int k = 0; k < VEH_MAX; k++)
      if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && boxed(o, e, p, -.10f)) return true;
    for (int ti : W.list(e, 14))
      if (const Solid &t = W.sol[ti]; t.t == SOL_CYL && t.surf == SF_WOOD && t.yb > 2.5f && near({t.cx, 0, t.cz}, 2.1f, t.yb + .1f, t.yb + 4)) return true;
    static const vec2 CONES[] = {{-5.6f, .9f}, {-5.2f, -.3f}, {-4.9f, .3f}};
    for (auto &c : CONES)
      if (near({c.x, 0, c.y}, .2f, -.1f, .75f)) return true;
    for (auto &m : W.emit)
      if ((m.kind == 0 || m.kind == 2) && (near(m.p, .5f, 0, 3) || len(flat(m.p - e)) < 2.2f)) return true;
    return false;
  }
  static bool stuck(vec3 e, long i, int self) {  // inside something, under the ground or the water, among the ropes of the bridge
    vec3 c = e - vec3{0, .15f, 0}, no;
    if (W.collide(c, .2f, 0, .3f, no) || W.ground(e.x, e.z, e.y + .1f).y > e.y - .12f || waterY(e.x, e.z) > e.y - .2f) return true;
    if (e.x < BR_X1 && e.x > BR_X2 && fabsf(fabsf(e.z - BR_Z) - 14.4f) < 2.4f && e.y > 20) return true;
    for (int k = 0; k < VEH_MAX; k++)
      if (const VehS &o = recd.veh(i, k); o.kind >= 0 && k != self && dot(o.p - e, o.p - e) < 60 && boxed(o, e, e + vec3{0, .01f, 0}, .35f)) return true;
    return false;
  }
  float judge(const Shot &s) const {  // how well the subject reads through the whole take, 0 to 1
    const Motion &mo = cast[s.who];
    const Star &who = mo.who;
    int n = std::min(20, 4 + (int)((s.b - s.a) / 8));
    float sum = 0, all = 0, bad = 0;
    vec3 pd, pe, pb;
    bool rig = bolted(s.type);
    if (rig) {  // fixed to the vehicle, so only its surroundings can spoil it
      for (int i = 0; i < n; i++) {
        double q = s.a + (s.b - s.a) * i / (n - 1);
        Body b = bodyAt(who, (long)q);
        if (b.veh < 0) return 0;
        const VehS &o = recd.veh((long)q, b.veh);
        vec3 e = eyeAt(s, q), f = norm(aimAt(s, q) - e);
        float k = .90f;
        if (s.type == SH_CABIN && (VEH[o.kind].cls != VC_CAR || o.kind == VK_BUS || o.kind == VK_TRUCK)) return 0;
        if (s.type != SH_CABIN && stuck(e, (long)q, b.veh)) k = -1.5f;
        if (qrot(o.q, {0, 1, 0}).y < .75f) k *= .5f;
        if (len(b.v) < 7 && s.type != SH_CABIN) k *= .6f;
        if (i) {
          float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace));
          if (acosf(clampf(dot(f, pd), -1, 1)) / T > 2.2f) k *= .5f;
        }
        pd = f;
        sum += k;
      }
      return std::max(0.f, sum / n);
    }
    for (double q = s.a; q <= s.b; q += Curve::STEP) {
      vec3 e = s.eye.at(q);
      float k = mo.k(q);
      if (stuck(e, (long)q, bodyAt(who, (long)q).veh) || len(e - mo.body.at(q)) < 1.25f * k) bad += 2.5f;
    }
    for (int i = 0; i < n; i++) {
      double q = s.a + (s.b - s.a) * i / (n - 1);
      long ti = (long)q;
      vec3 e = s.eye.at(q), a = s.aim.at(q), f = norm(a - e), bd = mo.body.at(q);
      Body b = bodyAt(who, ti);
      int own = b.veh;
      if (own < 0 && who.veh == -1)
        for (int j = 0; j < VEH_MAX; j++)
          if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && dot(o.p - b.c, o.p - b.c) < 40 && boxed(o, b.c, b.c + vec3{0, .01f, 0}, -.05f)) own = j;
      float k = stuck(e, ti, b.veh) ? 0 : 1, fov = lens(s, q, e), off = .22f;
      struct {
        vec3 p;
        float w;
      } mark[3];
      if (b.veh >= 0) {
        const VehS &o = recd.veh(ti, b.veh);
        vec3 h = VEH[o.kind].half;
        mark[0] = {b.c + qrot(o.q, {0, h.y * .8f, 0}), .4f};
        mark[1] = {b.c + qrot(o.q, {h.x * .8f, 0, 0}), .3f};
        mark[2] = {b.c - qrot(o.q, {h.x * .8f, 0, 0}), .3f};
        off = std::max(.3f, h.z);
      } else if (who.veh == -2) {
        vec3 c = bd + norm(flat(e - bd)) * 1.3f;
        c.y = std::max(c.y - .3f, mo.floor.at(q).y + .5f);
        mark[0] = {c, .5f}, mark[1] = {c + vec3{0, .30f * who.k, 0}, .25f}, mark[2] = {c + rightOf(f) * (.5f * who.k), .25f};
      } else {
        const Snap &p = recd.head(ti);
        mark[0] = {p.sk.j[J_CHEST], .45f};
        mark[1] = {p.sk.j[J_HEAD], .25f};
        mark[2] = {p.mode == PM_BOARD ? p.boardP + vec3{0, .1f, 0} : p.sk.j[J_KNL], .30f};
      }
      for (auto &m : mark) {
        vec3 d = m.p - e;
        float L = len(d);
        d = d / L;
        if (L < .8f || dot(d, f) < cosf(fov * .40f) || W.ray(e, d, L - off, true) < L - off - .01f) k -= m.w;
      }
      auto hides = [&](vec3 p) {
        return screened(e, p, ti, own) || (own >= 0 && b.veh < 0 && boxed(recd.veh(ti, own), e, p + norm(e - p) * .6f, -.10f));
      };  // the car he lies on may hide him too, seen from its far side
      if (k > 0 && hides(mark[0].p))
        k *= .15f;
      else if (k > 0 && who.veh == -1 && b.veh < 0)
        for (int j : {1, 2})
          if (hides(mark[j].p)) k -= mark[j].w * .7f;
      if (k > 0)
        for (int j = 0; j < VEH_MAX; j++)
          if (const VehS &o = recd.veh(ti, j); o.kind >= 0 && j != own) {
            vec3 d = o.p + vec3{0, VEH[o.kind].cy, 0} - e;
            float L = len(d);
            if (L < 3 + VEH[o.kind].half.x * .5f && dot(d, f) > L * .55f && len(d) < len(bd - e) * .8f) {
              k *= .5f;
              break;
            }
          }
      if (i) {
        float T = std::max(.01f, playLen(q - (s.b - s.a) / (n - 1), q, s.ramp, s.pace)), w = acosf(clampf(dot(f, pd), -1, 1)) / T,
              m = std::min(len(e - pe), len((e - bd) - (pe - pb))) / T;
        if (s.type == SH_KERB && b.k > 1.6f) {
          if (w > 5) k *= .6f;
        } else if (w > 1.7f)
          k *= .7f;
        if (m > 11) k *= m > 15 ? 0 : .5f;
      }
      pd = f;
      pe = e;
      pb = bd;
      const double hs = (s.b - s.a) / (n - 1) * .5;
      float w = std::max(.01f, playLen(std::max(s.a, q - hs), std::min(s.b, q + hs), s.ramp, s.pace));
      sum += std::max(0.f, k) * w;
      all += w;
    }                                           // whip pans and racing cameras cost points too
    return std::max(0.f, sum / all - bad / n);  // weighed by the time each part is on the screen: a slow stretch behind a car is a long one
  }
  // Zoom. Long lenses and fixed cameras keep the subject at a steady size.
  float lens(const Shot &s, double q, vec3 e) const {
    const Motion &mo = cast[s.who];
    float u = sat((float)((q - s.a) / (s.b - s.a))), L = len(mo.body.at(q) - e);
    if (s.type == SH_LONG) return clampf(2 * atanf(s.tall * lerp(1.08f, .9f, u) * .5f / lerp(L, len(mo.body.at(s.b) - e), .35f)), .12f, .9f);
    if (s.type == SH_HELI || s.type == SH_TOP) return clampf(2 * atanf(s.tall * lerp(1.1f, .88f, u) * .5f / L), .14f, 1.1f);
    if (s.type == SH_KERB) return clampf(2 * atanf(s.tall * .5f / L), mo.k(q) > 1.6f ? .42f : mo.k(q) > 1.1f ? .36f : .6f, 1.3f);
    if (s.type == SH_CRANE) return std::min(s.fov * lerp(1, .93f, u), std::max(.2f, 2 * atanf(2.6f * mo.k(q) / L)));
    return s.fov * lerp(1, .93f, u);  // whoever races away from a fixed camera is followed with the zoom
  }
  // Shoot [a, b] with the best move from `types`, listed by preference. `key` is the moment that matters most; time runs by `ramp`.
  void add(int who, std::vector<ShotT> types, double a, double b, double key, const std::vector<Ramp> &ramp, float pace = 1, bool flash = false) {
    if (b - a < 14) return;
    const Motion &mo = cast[who];
    Shot best{};
    float top = -9;
    Rng rn((uint32_t)(rec.t0 * 7 + (long)shots.size() * 131 + variant * 977));
    const bool place = mo.who.veh == -2;
    const float K = mo.k(key);
    const bool car = K > 1.6f;
    vec3 kd = mo.dirAt(std::min(b, key + (car ? -6 : 40))), kp = mo.body.at(key);
    float kf = mo.floor.at(key).y;
    const Snap &ks = recd.head((long)((a + b) * .5));
    vec3 face = cross({0, 1, 0}, ks.sk.j[J_SHR] - ks.sk.j[J_SHL]);
    bool vert = !car && !place && len(flat(mo.body.at(a) - mo.body.at(b))) < 1.6f;
    vec3 pe;
    float pk = 1;
    if (!shots.empty()) {
      const Shot &q = shots.back();
      pe = eyeAt(q, q.b) - cast[q.who].body.at(q.b);
      pk = cast[q.who].k(q.b);
    }
    float type[12] = {};
    for (int i = 0; i < 12; i++)
      for (float w : worn[i]) type[i] += w;
    auto test = [&](Shot &s, float bias) {
      bake(s);
      float q = judge(s);
      vec3 o = eyeAt(s, a) - mo.body.at(a), d = mo.dirAt(a);
      q += bias + rn.f() * (film ? .09f : .03f) + (car || place ? 0 : .05f * s.side * sgn(dot(face, rightOf(mo.dirAt((a + b) * .5)))));
      for (size_t i = 0; i < shots.size(); i++)
        if (shots[i].type == s.type) q -= i + 1 == shots.size() ? .16f : .06f;
      if (!shots.empty() && !(bolted(s.type) && s.type == SH_CABIN)) {
        float x0 = dot(norm(flat(pe)), rightOf(d)), x1 = dot(norm(flat(o)), rightOf(d));
        if (x0 * x1 < 0 && fabsf(x0) > .3f && fabsf(x1) > .3f) q -= .30f;
        if (dot(norm(pe), norm(o)) > .87f && fabsf(len(pe) - len(o)) < 1.6f * pk) q -= flash ? .38f : .22f;
      }
      q -= .20f * std::max(0.f, dot(norm(flat(eyeAt(s, (a + b) * .5) - mo.body.at((a + b) * .5))),
                                    norm(flat(R.sun))));  // hold the line of action, never cut to nearly the same angle, avoid flat frontal sun
      q -= std::min(.45f, worn[s.type][s.v] * .20f + type[s.type] * .13f);
      if (q > top) {
        top = q;
        best = std::move(s);
      }
    };
    for (int round = 0; round < 2 && (round == 0 || top < .62f); round++) {
      if (round)
        types = car || place ? std::vector<ShotT>{SH_HELI, SH_CRANE, SH_DOLLY, SH_FOLLOW, SH_KERB, SH_LONG}
                             : std::vector<ShotT>{SH_FOLLOW, SH_DOLLY, SH_CRANE, SH_HELI, SH_TOP, SH_LEAD, SH_KERB};
      for (size_t k = 0; k < types.size(); k++)
        for (float side : {1.f, -1.f})
          for (int v = 0; v < (types[k] == SH_LONG ? 9 : types[k] == SH_KERB && car ? 5 : 3); v++) {
            Shot s{};
            s.type = types[k];
            s.who = who;
            s.a = a;
            s.b = b;
            s.side = side;
            s.pace = pace;
            s.ramp = ramp;
            s.flash = flash;
            s.v = v;
            s.w = v * .5f;
            s.dir = kd;
            vec3 r = rightOf(kd) * side;
            float bias = (film ? -.045f : -.06f) * k - .01f * v;
            auto on = [&](vec3 q, float h) { return vec3{q.x, W.ground(q.x, q.z, kf + 1.5f).y + h, q.z}; };
            switch (s.type) {
              case SH_FOLLOW:
                s.fov = car ? 1.15f : 1.42f;
                s.dof = .10f;
                s.shake = 1;
                if (round && v == 2) s.w = 2;
                break;
              case SH_LEAD:
                s.fov = car ? 1.05f : 1.36f;
                s.dof = car ? .3f : .14f;
                s.shake = .9f;
                break;
              case SH_DOLLY:
                s.fov = car ? .92f : 1.02f;
                s.dof = .6f;
                s.shake = .5f;
                s.a0 = v == 1 ? .8f : -.7f;
                s.a1 = -s.a0;
                break;
              case SH_ORBIT: {
                static const float A[3][3][2] = {
                    {{2.3f, 1.0f}, {.7f, 1.9f}, {1.9f, .55f}}, {{1.45f, 2.6f}, {2.75f, 1.6f}, {2.2f, 3.0f}}, {{.45f, 1.75f}, {2.5f, 1.1f}, {1.6f, 2.9f}}};
                const auto &q = A[car || place ? 2 : vert];
                s.a0 = q[v][0];
                s.a1 = q[v][1];
                if (vert) s.dir = mo.dirAt(a);
                s.fov = car || place ? 1.05f : .98f;
                s.dof = .85f;
                s.shake = .4f;
              } break;
              case SH_KERB: {
                static const float X[3][2] = {{1.5f, 1.5f}, {.7f, 1.9f}, {2.4f, 1.3f}},
                                   Y[5][2] = {{1.5f, .95f}, {.4f, 1.15f}, {2.6f, .80f}, {-.5f, 1.3f}, {3.4f, 1.6f}};
                const float *q = car || place ? Y[v] : X[v];
                s.fix = on(kp + kd * (q[0] * K) + r * (q[1] * K), car ? .34f : .30f);
                s.fov = 1.22f;
                s.tall = car ? 3.1f * K : 4.4f;
                s.dof = .25f;
                s.shake = car ? .6f : .3f;
              } break;
              case SH_CRANE:
                s.fix = on(kp - kd * ((v == 1 ? -1.6f : .9f) * K) + r * ((v == 2 ? 3.8f : 3.f) * K * (car ? .85f : 1)), car ? 1.3f : .9f);
                s.fov = .92f;
                s.dof = .3f;
                s.shake = .25f;
                break;
              case SH_LONG: {
                float ph = v % 3 == 0 ? .42f : v % 3 == 1 ? .75f : .2f, L = (v < 3 ? 8.5f : v < 6 ? 6.2f : 11.f) * (car || place ? K * 1.35f : K);
                s.fix = on(kp + kd * (cosf(ph) * L + 1.2f * K) + r * sinf(ph) * L, v < 3 ? .8f : .5f);
                if (car) s.fix.y += v < 3 ? .5f : .3f;
                s.fov = .5f;
                s.tall = (wide ? 4.3f : 3.1f) * (car || place ? K * .82f : K);
                s.dof = 1;
                s.shake = .22f;
              } break;
              case SH_HELI: {
                static const float A[3][4] = {{2.5f, 3.4f, 17, 19}, {.6f, 1.5f, 24, 14}, {2.0f, 2.9f, 12, 27}};
                s.a0 = A[v][0];
                s.a1 = A[v][1];
                s.w = A[v][2] * (K < 1.6f ? .8f : 1);
                s.fix.y = A[v][3] * (K < 1.6f ? .8f : 1);
                s.fov = .4f;
                s.tall = (car || place ? 4.2f : 5.2f) * K;
                s.dof = 0;
                s.shake = .35f;
              } break;
              case SH_TOP:
                s.w = (v == 0 ? 11.f : v == 1 ? 16.f : 8.f) * std::max(1.f, K * .55f);
                s.fov = .6f;
                s.tall = 3.4f * K;
                s.shake = .2f;
                break;
              case SH_NOSE:
                if (v == 2) continue;
                s.fov = v ? 1.05f : 1.30f;
                s.shake = 1.1f;
                s.dof = v ? .2f : 0;
                break;
              case SH_WHEEL:
                s.fov = v == 2 ? 1.1f : 1.18f;
                s.dof = .25f;
                s.shake = 1.1f;
                break;
              case SH_CABIN:
                s.side = 1;
                if (side < 0) continue;
                s.fov = v == 2 ? 1.15f : 1.05f;
                s.dof = v == 2 ? .1f : .35f;
                s.shake = .9f;
                break;
            }
            test(s, bias);
          }
    }
    if (!bolted(best.type) && !place) {
      auto seen = [&](double q) {
        vec3 e = best.eye.at(q), d = mo.body.at(q) - e;
        float L = len(d);
        return W.ray(e, d / L, L - .3f, true) >= L - .31f;
      };
      while (best.b - best.a > 60 && best.a < key - 12 && !seen(best.a)) best.a += 6;
      while (best.b - best.a > 60 && best.b > key + 12 && !seen(best.b)) best.b -= 6;
    }  // no take opens or ends on a wall
    if (!shots.empty() && !flash && film && fabs(shots.back().b - a) < 2 && rn.f() < .45f) best.whip = true;
    shots.push_back(std::move(best));
  }

  // ---- the edit ----
  int actor(double a, double b, const Star &w) {
    for (size_t i = 0; i < cast.size(); i++)
      if (cast[i].who.veh == w.veh && (w.veh != -2 || len(cast[i].who.at - w.at) < .1f)) return (int)i;
    cast.push_back(Motion());
    cast.back().build(a, b, w);
    return (int)cast.size() - 1;
  }
  bool start(const Moment &m, int var = 0) {
    if (recd.count < 90) return false;
    if (m.id != shown)
      memset(worn, 0, sizeof worn);
    else
      for (auto &r : worn)
        for (float &w : r) w *= .72f;
    variant = var;
    shots.clear();
    slow.clear();
    cast.clear();
    bump.clear();
    rec = TrickRec();
    film = !m.trick;
    if (!(m.trick ? editTrick(m.rec) : editBeats(m)) || shots.empty()) return false;
    if (!m.trick) {
      rec.valid = true;
      rec.bail = m.bad;
    }
    for (auto &s : shots) worn[s.type][s.v] += 1;
    rec.title = m.title;
    tag = m.tag;
    shown = m.id;
    on = true;
    started++;
    cur = 0;
    t = shots[0].a;
    shotT = total = 0;
    jolt = 9;
    back = 0;
    seed = (float)(m.t1 % 97);
    return true;
  }
  static bool jump(long i) { return len(flat(recd.head(i).pos - recd.head(i - 1).pos)) > .7f + len(recd.head(i).vel) / 60; }  // a respawn
  // A line on the skateboard or a bike: the run is cut at every pop, grind, manual and landing.
  bool editTrick(const TrickRec &tr) {
    double lo = (double)recd.oldest() + 30, hi = (double)recd.count - 2, p1 = (double)tr.t1;
    if (tr.bail)
      for (auto &e : tr.ev)
        if (e.type == 4) p1 = std::min(p1, (double)e.t);  // a fall is told around the blow, not around the moment he lies still
    p1 = std::min(hi, p1);
    double p0 = std::max(lo, std::min((double)tr.t0, p1 - (tr.bail ? 60 : 0)));
    if (p1 - p0 < 4) return false;
    double a = std::max(lo, p0 - 130), b = std::min(hi, p1 + (tr.bail ? 230 : 112));
    double ma = std::max(lo, a - 40), mb = std::min(hi, b + 40);
    for (long i = (long)p0; i > (long)ma; i--)
      if (jump(i)) {
        ma = i + 2;
        a = std::max(a, ma);
        break;
      }
    for (long i = (long)p1 + 1; i <= (long)mb; i++)
      if (jump(i)) {
        mb = i - 2;
        b = std::min(b, mb);
        break;
      }  // never show a respawn
    rec = tr;
    const Motion &mo = cast[actor(ma, mb, Star())];
    for (auto &e : tr.ev)
      if (e.type == 3 || e.type == 4) bump.push_back({e.t, 1.f});
    struct Seg {
      int k;
      double a, b;
    };
    std::vector<Seg> sg;  // 0 roll 1 air 2 grind 3 manual 4 bail
    for (long i = (long)p0; i <= (long)p1; i++) {
      int f = recd.head(i).flags, k = f & SNF_BAIL ? 4 : f & SNF_GRIND ? 2 : f & SNF_MANUAL ? 3 : f & SNF_GROUND ? 0 : 1;
      if (sg.empty() || sg.back().k != k) sg.push_back({k, (double)i, (double)i});
      sg.back().b = (double)i;
    }
    for (size_t i = 1; i < sg.size();)
      if (sg[i].b - sg[i].a < 9) {
        sg[i - 1].b = sg[i].b;
        sg.erase(sg.begin() + i);
        if (i < sg.size() && sg[i].k == sg[i - 1].k) {
          sg[i - 1].b = sg[i].b;
          sg.erase(sg.begin() + i);
        }
      } else
        i++;
    int airs = 0, held = 0;
    double air0 = p0, air1 = p1;
    for (auto &s : sg) {
      if (s.k == 1 && s.b - s.a > 30) {
        airs++;
        air0 = s.a;
        air1 = s.b;
      }
      held += s.k == 2 || s.k == 3;
    }
    bool solo = airs == 1 && !held && !tr.bail, lip = len(flat(mo.body.at(air0) - mo.body.at(air1))) < 1.6f;  // lip: straight up and down a quarter pipe
    for (auto &s : sg) {
      float T = (float)(s.b - s.a) / 120;
      if (s.k == 1 && T > .28f) slow.push_back({s.a + 4, s.b - 3, solo ? T / clampf(T * 3.8f, 2.f, 4.4f) : T > .6f ? .38f : .55f});
      if (s.k == 2) slow.push_back({s.a - 4, s.a + 12, .42f});
      if (s.k == 2 || s.k == 3) slow.push_back({s.a, s.b, held == 1 && T < 4 ? .62f : .85f});
    }
    if (tr.bail)
      slow.push_back({p1 - 10, p1 + 62, .30f});
    else if (b - p1 < 150)
      slow.push_back({p1 + 14, b + 60, clampf((float)(b - p1) / 170, .3f, 1)});  // little footage after the landing: let it breathe
    static const ShotT LIST[7][4] = {{SH_FOLLOW, SH_LEAD, SH_DOLLY, SH_LONG}, {SH_ORBIT, SH_KERB, SH_LEAD, SH_DOLLY},  {SH_DOLLY, SH_LEAD, SH_LONG, SH_ORBIT},
                                     {SH_DOLLY, SH_FOLLOW, SH_LEAD, SH_LONG}, {SH_KERB, SH_ORBIT, SH_DOLLY, SH_CRANE}, {SH_LONG, SH_KERB, SH_CRANE, SH_DOLLY},
                                     {SH_FOLLOW, SH_LONG, SH_LEAD, SH_DOLLY}};
    auto list = [&](int k, size_t i) {
      std::vector<ShotT> v(LIST[k], LIST[k] + 4);
      std::rotate(v.begin(), v.begin() + (variant + i) % 3, v.begin() + 3);
      return v;
    };
    bool drop = mo.floor.at(air0 - 6).y - mo.floor.at(p1 + 10).y > .45f;
    if (solo && !lip && variant % 4 == 1) {
      add(0, {SH_DOLLY, SH_LEAD, SH_FOLLOW}, std::max(a, p0 - 80), std::min(b, air1 + 30), (air0 + air1) * .5, slow);
      add(0, {SH_LONG, SH_KERB, SH_CRANE}, std::max(a, p0 - 26), b, air1, slow, .55f);
    } else if (solo && !lip && variant % 4 == 3) {
      add(0, {SH_LEAD, SH_FOLLOW}, a, std::min(b, air1 + 24), air1, slow);
      add(0, {SH_KERB, SH_CRANE, SH_LONG}, lerp((float)air0, (float)air1, .3f), b, air1, slow, .7f);
    } else {
      struct Cut {
        double t;
        int k;
      };
      std::vector<Cut> c{{a, 6}};
      float gap = clampf((float)(p1 - p0) / 120 / 7, 1.15f, 2.4f);
      for (auto &s : sg) {
        double q = s.k == 1 ? s.a + 3 : s.a - 2;
        if (s.k && !(s.k == 1 && s.b - s.a < 34) && playLen(c.back().t, q) > (c.size() == 1 ? .55f : gap) && playLen(q, p1) > .7f) c.push_back({q, s.k});
        double L = s.b - s.a;
        if (L > 400) c.push_back({s.a + L * .5, s.k});
      }
      double q = tr.bail ? p1 - 24 : p1 - 5;
      if (playLen(c.back().t, q) > .7f) c.push_back({q, tr.bail ? 4 : 5});
      if (tr.bail && b - p1 > 130) c.push_back({p1 + 84, 5});
      c.push_back({b, 0});
      double over;
      std::vector<double> end;
      for (size_t i = 0; i + 1 < c.size(); i++) end.push_back(c[i + 1].t);
      for (int it = 0; it < 12 && playLen(a, b) < 5.4f; it++)
        for (auto &s : slow) s.s = std::max(.2f, s.s * .93f);  // short tricks: savour them
      for (int it = 0; it < 40; it++) {
        over = -14.5;
        size_t w = 0;
        float wl = 0;
        for (size_t i = 0; i < end.size(); i++) {
          float L = playLen(c[i].t, end[i]);
          over += L;
          if (L > wl && i + 1 < end.size()) {
            wl = L;
            w = i;
          }
        }
        if (over <= 0 || wl < 1.5f) break;
        for (auto &s : slow) s.s = std::min(1.f, s.s * 1.03f);
        if (it > 5) end[w] -= std::min(24.0, end[w] - c[w].t - 60);
      }  // long combos: less slow motion, then jump cuts
      for (size_t i = 0; i < end.size(); i++) {
        int k = c[i].k;
        auto v = list(k, end.size() > 5 ? i / 2 : 0);
        double key = k == 5 ? (tr.bail ? p1 + 90 : p1 + 6) : k == 4 ? p1 + 20 : k == 6 ? end[i] : (c[i].t + end[i]) * .5;
        wide = k == 1;
        if (solo && drop && k == 1 && variant % 3 == 0) {
          v = {SH_KERB, SH_LONG, SH_ORBIT};
          key = air1 - 6;
        }
        if (solo && drop && k == 5 && variant % 3 == 0) v = {SH_CRANE, SH_LONG, SH_DOLLY};
        add(0, v, c[i].t, end[i], std::min(key, end[i]), slow);
      }
    }
    wide = false;
    if (shots.size() > 1 && judge(shots[0]) < .4f) shots.erase(shots.begin());
    return true;  // a run-up nobody can see is no loss
  }
  // Everything else: each beat has its own way of being told, and big ones are shown twice.
  bool editBeats(const Moment &m) {
    if (m.beat.empty()) return false;
    const double lo = (double)recd.oldest() + 12, hi = (double)recd.count - 2;
    double a = hi, b = lo;
    for (auto &q : m.beat) a = std::min(a, (double)q.a - 170), b = std::max(b, (double)q.b + 260);
    a = std::max(a, lo);
    b = std::min(b, hi);
    if (b - a < 60) return false;
    for (long i = (long)m.beat[0].t; i > (long)a; i--)
      if (jump(i)) {
        a = i + 2;
        break;
      }
    for (long i = (long)m.beat.back().b + 1; i <= (long)b; i++)
      if (jump(i)) {
        b = i - 2;
        break;
      }
    rec.t0 = m.beat[0].t;
    double from = a;
    auto pick = [&](std::vector<ShotT> v) {
      std::rotate(v.begin(), v.begin() + variant % v.size(), v.end());
      return v;
    };
    for (size_t i = 0; i < m.beat.size(); i++) {
      const Beat &q = m.beat[i];
      const double T = (double)q.t, next = i + 1 < m.beat.size() ? std::max(T + 30, (double)m.beat[i + 1].t - 70) : b;
      int me = actor(a, b, q.veh < 0 ? Star() : Star{q.veh, q.p, {1, 0, 0}, 1});
      auto shoot = [&](int who, std::vector<ShotT> v, double x, double y, double key, std::vector<Ramp> r, bool flash = false) {
        x = std::max(a, x);
        y = std::min(b, y);
        if (y - x < 16) return;
        add(who, pick(v), x, y, clampf((float)key, (float)x, (float)y), r, 1, flash);
        from = y;
      };
      bool close = T - from < 50 && !shots.empty();
      const bool flung = i + 1 < m.beat.size() && m.beat[i + 1].kind == BT_THROWN && m.beat[i + 1].t - q.t < 30,
                 was = i && m.beat[i - 1].kind == BT_HIT && q.t - m.beat[i - 1].t < 30;
      switch (q.kind) {
        case BT_LEAP: {
          double A = (double)q.a, B = (double)q.b, L = B - A;
          float s = clampf((float)(L / 120 / clampf((float)L / 120 * 2.3f, 1.9f, 4.2f)), .25f, 1);
          if (!close) shoot(me, {SH_KERB, SH_WHEEL, SH_FOLLOW, SH_NOSE}, std::max(from, A - 130), A + std::min(26.0, L * .2), A + 4, {{A - 8, A + 60, .5f}});
          shoot(me, {SH_ORBIT, SH_LONG, SH_HELI, SH_DOLLY}, std::max(from, A + 4), B - 12, T, {{A, B, s}, {T - 12, T + 12, s * .3f, 22, 22}});
          bump.push_back({q.b, 1.3f});
          shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, B - 30, std::min(next, B + 150), B + 10, {{B - 14, B + 22, .32f}});
        } break;
        case BT_HIT: {
          vec3 d = flat(bodyAt(cast[me].who, q.t - 5).v);
          int spot = actor(a, b, {-2, q.p + vec3{0, .1f, 0}, len(d) > 1 ? norm(d) : vec3{1, 0, 0}, 1.7f, flung ? -1 : q.veh});
          bump.push_back({q.t, 1 + q.mag / 14});
          bool big = q.mag > 11;
          if (!close) shoot(me, {SH_DOLLY, SH_CABIN, SH_LEAD, SH_NOSE, SH_WHEEL}, std::max(from, T - 150), T, T - 10, {{T - 16, T + 9, .6f}});
          if (big) {
            shoot(spot, {SH_ORBIT, SH_KERB, SH_ORBIT, SH_CRANE}, T - 6, T + (flung ? 24 : 46), T, {{T - 5, T + 15, .075f, 5, 16}, {T + 12, T + 60, .30f}},
                  true);
            if (!flung) shoot(me, {SH_HELI, SH_CRANE, SH_LONG, SH_TOP}, T - 44, std::min(next, std::max((double)q.b, T + 190)), T + 14, {{T - 4, T + 46, .5f}});
          } else if (!flung)
            shoot(me, {SH_KERB, SH_CRANE, SH_LONG, SH_DOLLY}, T - 8, std::min(next, T + 150), T + 6, {{T - 5, T + 34, .28f, 8}}, true);
        } break;
        case BT_MISS:
          if (!close) shoot(me, {SH_LEAD, SH_CABIN, SH_DOLLY, SH_WHEEL, SH_NOSE}, std::max(from, T - 190), T - 20, T - 20, {});
          shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_HELI, SH_CRANE}, T - 26, std::min(next, T + 110), T,
                {{T - 10, T + 12, .16f, 14, 16}, {T - 26, T + 40, .6f}});
          break;
        case BT_SLIDE: {
          double A = (double)q.a, B = (double)q.b;
          if (!close) shoot(me, {SH_KERB, SH_LONG, SH_FOLLOW}, std::max(from, A - 70), lerp((float)A, (float)B, .32f), A + 10, {{A, B, .75f}});
          shoot(me, {SH_WHEEL, SH_DOLLY, SH_ORBIT}, from, lerp((float)A, (float)B, .7f), T, {{A, B, .5f}});
          shoot(me, {SH_HELI, SH_LEAD, SH_LONG}, from, std::min(next, B + 80), B, {{A, B, .7f}});
        } break;
        case BT_BOOM: {
          int spot = actor(a, b, {-2, q.p + vec3{0, .5f, 0}, norm(flat(q.p - recd.head(q.t).pos) + vec3{.01f, 0, 0}), 4.3f});
          bump.push_back({q.t, 2.4f});
          if (!close) shoot(spot, {SH_LONG, SH_CRANE, SH_KERB}, std::max(from, T - 130), T - 3, T - 20, {});
          shoot(spot, {SH_KERB, SH_ORBIT, SH_LONG}, T - 4, T + 80, T + 6, {{T - 2, T + 16, .10f, 4, 18}, {T + 10, T + 90, .34f}}, true);
          shoot(spot, {SH_HELI, SH_CRANE, SH_LONG}, T - 24, std::min(next, T + 220), T + 40, {{T, T + 60, .7f}});
        } break;
        case BT_THROWN:
          bump.push_back({q.t, 1.5f});
          if (!close) shoot(me, {SH_FOLLOW, SH_DOLLY, SH_LEAD, SH_WHEEL}, std::max(from, T - 140), T, T, {{T - 14, T + 9, .6f}});
          shoot(me, {SH_ORBIT, SH_KERB, SH_LONG, SH_CRANE}, was ? T + 6 : T - 6, T + 66, T + 24,
                {{T - 4, T + 20, was ? .2f : .10f, 6, 18}, {T + 14, T + 80, .32f}}, true);
          shoot(me, {SH_LONG, SH_KERB, SH_CRANE, SH_HELI}, from, std::min(next, T + 270), T + 90, {{T + 40, T + 120, .55f}});
          break;
        case BT_FALL: {
          double A = (double)q.a, B = (double)q.b, L = B - A;
          if (!close) shoot(me, {SH_HELI, SH_TOP, SH_FOLLOW}, std::max(from, A - 90), A + L * .4, A, {{A - 6, A + 40, .5f}});
          shoot(me, {SH_LONG, SH_ORBIT, SH_KERB}, from, B - 10, lerp((float)A, (float)B, .7f), {{A, B, .4f}});
          bump.push_back({q.b, 1.6f});
          shoot(me, {SH_KERB, SH_CRANE, SH_LONG}, B - 26, std::min(next, B + 170), B + 8, {{B - 8, B + 24, .22f}});
        } break;
        case BT_SPLASH:
          if (!close) shoot(me, {SH_HELI, SH_LONG, SH_FOLLOW}, std::max(from, T - 110), T + 4, T, {});
          bump.push_back({q.t, 1.2f});
          shoot(me, {SH_LONG, SH_CRANE, SH_HELI}, T - 16, std::min(next, T + 230), T + 20, {{T - 6, T + 50, .32f}});
          break;
        default: {
          double A = std::max(from, (double)q.a), n = std::max(2.0, floor((q.b - A) / 230));
          for (int k = 0; k < (int)n; k++)
            shoot(me, {SH_DOLLY, SH_HELI, SH_LONG, SH_LEAD, SH_FOLLOW}, A + (q.b - A) * k / n, A + (q.b - A) * (k + 1) / n, A + (q.b - A) * (k + .5) / n, {});
        }
      }
    }
    if (shots.empty()) return false;
    if (Shot &z = shots.back(); z.b - z.a < 150)
      z.ramp.push_back({z.a + 20, z.b + 99, clampf((float)(z.b - z.a) / 170, .3f, 1)});  // little was recorded after it: make it last
    for (int it = 0; it < 30; it++) {
      float L = 0;
      for (auto &s : shots) L += playLen(s.a, s.b, s.ramp);
      if (L < 15.5f) break;
      for (auto &s : shots)
        for (auto &r : s.ramp) r.s = std::min(1.f, r.s * 1.05f);
    }
    return true;
  }

  // Advances playback; returns false when the edit is over. sdt receives the slowed-down time step for particles.
  bool step(float dt, float &sdt) {
    Shot &s = shots[cur];
    total += dt;
    shotT += dt;
    jolt += dt;
    s.speed = rate(t, s.ramp, s.pace);
    double t0 = t;
    t += dt * 120 * s.speed;
    sdt = dt * s.speed;
    for (auto &e : bump)
      if (t0 < e.first && t >= e.first) jolt = 0, joltK = e.second;
    bool cut = t >= s.b;
    if (cut) {
      if (cur + 1 >= shots.size()) {
        t = s.b;
        back = 0;
        return false;
      }
      double c = shots[cur + 1].a;
      t = fabs(c - s.b) < 1 ? t : c;
      cur++;
      shotT = 0;
      shots[cur].speed = rate(t, shots[cur].ramp, shots[cur].pace);
      if (shots[cur].whip) snd.play(SX_WHOOSH, .5f, 0, .8f);
    }
    recd.sample(t, snap);
    return true;
  }
  View view() {
    const Shot &s = shots[cur];
    const Motion &mo = cast[s.who];
    float n = total * 1.5f + seed;
    vec3 e, a, c = mo.body.at(t);
    View v;
    int id = bodyAt(mo.who, (long)t).veh;
    bool rig = bolted(s.type) && id >= 0 && snap.veh_[id].kind >= 0;
    if (rig) {
      mount(s, snap.veh_[id], e, a);
      v.up = norm(lerp(vec3{0, 1, 0}, qrot(snap.veh_[id].q, {0, 1, 0}), .92f));
      c = a;
    } else
      e = s.eye.at(t), a = s.aim.at(t);
    if (s.type == SH_TOP) v.up = s.dir;
    float left = (float)(s.b - t) / (120 * s.speed), w = 0;
    if (s.whip && shotT < .20f)
      w = -(1 - shotT / .20f);
    else if (cur + 1 < shots.size() && shots[cur + 1].whip && left < .13f)
      w = 1 - left / .13f;
    if (w != 0) a = e + qrot(qaxis(v.up, w * fabsf(w) * .95f * (cur & 1 ? 1 : -1)), a - e);
    vec3 f = norm(a - e), r = norm(cross(f, v.up)), up = cross(r, f);
    float L = len(a - e), z = std::min(1.f, lens(s, t, e) * 1.2f);
    float hx = sinf(n * 1.1f) + .6f * sinf(n * 2.7f + 1) + .25f * sinf(n * 6.1f),
          hy = sinf(n * 1.3f + 2) + .6f * sinf(n * 3.1f + 4) + .25f * sinf(n * 7.3f + 2), hit = jolt < .7f ? expf(-9 * jolt) * sinf(jolt * 44) * joltK : 0;
    if (rig) {
      float q = total * 38, k = sat(len(snap.vel) / 30) * .30f;
      hx += (sinf(q) + sinf(q * 1.7f + 1)) * k;
      hy += (sinf(q * 1.3f + 2) + sinf(q * 2.1f)) * k;
    }
    a += (r * hx + up * (hy + hit * 2.4f)) * (L * .0085f * s.shake * (s.type == SH_LONG || s.type == SH_HELI ? z : 1));
    e += (r * hy + up * hx) * (.012f * s.shake * (rig ? .3f : 1));
    eye = e;
    at = a;
    v.eye = e;
    v.at = a;
    v.fov = lens(s, t, e);
    v.roll = (sinf(n * .7f) * .012f + (s.fov > 1.2f && !rig && s.type != SH_KERB ? -.03f * s.side : 0)) * std::min(1.f, s.shake + .3f);
    v.vhs = film ? .16f : .45f;
    v.dof = s.dof;
    v.focus = dot(c - e, f);
    if (w != 0) v.dof = std::max(v.dof, fabsf(w) * 1.4f), v.focus = lerp(v.focus, .35f, sat(fabsf(w) * 3));
    v.sat = film ? 1.08f : 1.04f;
    v.fade = smooth(0, .16f, total) * (cur + 1 == shots.size() ? smooth(0, .24f, (float)(s.b - t) / (120 * s.speed)) : 1);
    if (s.flash) v.fade *= 1 + 1.6f * expf(-shotT * 26);
    return v;
  }
};
static Replay replay;

// ---- the live camera ----
struct ChaseCam {
  float yaw = 0, yawV = 0, dist = 4.4f, height = 1.7f, fov = 1.05f;
  vec3 tgt, eye;
  int mode = 0;
  bool init = false;
  float titleT = 0, blend = 0, boom = 9, lift = 0, dodge = 0, dodgeTo = 0, hid = 0, clear = 0;
  void snapTo(const Snap &s) {
    yaw = s.heading;
    init = false;
  }
  // Is something slim (lamp post, trunk, phone booth) standing between two points?
  static bool post(vec3 a, vec3 b) {
    vec3 e = flat(b - a);
    float L2 = dot(e, e) + 1e-4f;
    for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
      const Solid &s = W.sol[si];
      if (!s.thin || std::max(s.hx, s.hz) > .5f || s.yb < 1.5f) continue;
      vec3 c = flat(vec3{s.cx, 0, s.cz} - a);
      float k = sat(dot(c, e) / L2);
      if (k > .04f && len(c - e * k) < std::max(s.hx, s.hz) + .10f && lerp(a.y, b.y, k) < s.yb) return true;
    }
    return false;
  }
  // Slides the lens around trunks and posts instead of through them. b: the way it looks, rt: its right.
  static void aside(vec3 &e, vec3 b, vec3 rt) {
    for (int ti : W.list(e, 1.2f)) {
      const Solid &t = W.sol[ti];
      float r = std::max(t.hx, t.hz) + .30f;
      if (!t.thin || r > .8f || t.yb < e.y || t.y0 > e.y) continue;
      vec3 c = flat(vec3{t.cx - e.x, 0, t.cz - e.z});
      float al = dot(c, b), la = dot(c, rt), half = sqrtf(std::max(0.f, r * r - al * al));
      if (fabsf(la) < half) e += rt * ((la > 0 ? -1.f : 1.f) * (half - fabsf(la)));
    }
  }
  // How far one can see from o towards d before a vehicle is in the way.
  static float traffic(vec3 o, vec3 d, float L, float pad, int skip = -1) {
    float t = L;
    for (auto &c : cars.v)
      if (c.on && c.id != skip && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + pad) - pad);
    return t;
  }
  // How far along a..b (0..1) the first fence panel stands.
  static float fence(vec3 a, vec3 b) {
    float best = 1;
    vec3 e = b - a;
    for (int si : W.list((a + b) * .5f, len(e) * .5f + 1)) {
      const Solid &s = W.sol[si];
      if (!s.thin || std::max(s.hx, s.hz) <= .5f || s.yb < 1.5f) continue;
      float ox = a.x - s.cx, oz = a.z - s.cz, u[2] = {ox * s.cs + oz * s.sn, -ox * s.sn + oz * s.cs},
            d[2] = {e.x * s.cs + e.z * s.sn, -e.x * s.sn + e.z * s.cs}, h[2] = {s.hx, s.hz}, t0 = 0, t1 = best;
      for (int i = 0; i < 2; i++) {
        float q = fabsf(d[i]) < 1e-5f ? 1e-5f : d[i], p0 = (-h[i] - u[i]) / q, p1 = (h[i] - u[i]) / q;
        t0 = std::max(t0, std::min(p0, p1));
        t1 = std::min(t1, std::max(p0, p1));
      }
      if (float y = a.y + e.y * t0; t0 > 0 && t0 < t1 && y < s.yb + .1f && y > s.y0 - .1f) best = t0;
    }
    return best;
  }
  View update(const Snap &s, const Skater &k, float dt, bool title) {
    float sp = len(flat(s.vel));
    bool bail = s.flags & SNF_BAIL;
    vec3 o = bail ? s.sk.j[J_PELVIS] + vec3{0, .3f, 0} : s.pos + vec3{0, .95f, 0};
    if (init && len(o - tgt) > 3) init = false;
    if (!init) {
      yaw = s.heading;
      yawV = lift = dodge = dodgeTo = 0;
      boom = 9;
    }
    // heading: a damped spring towards the direction of travel, held still over the lip of a quarter pipe
    float want = sp > 1.2f && !bail ? atan2f(s.vel.z, s.vel.x) : s.heading,
          w = bail || k.vert   ? 0
              : k.st == SK_AIR ? 3.f
                               : lerp(4.4f, 6.4f, sat(sp / 6)),
          dd = wrapPi(want - yaw);
    if (fabsf(dd) > 2.6f && fabsf(yawV) > .1f) dd = fabsf(dd) * sgn(yawV);
    if (w > 0)
      yawV += (w * w * clampf(dd, mode == 1 ? -.7f : -.9f, mode == 1 ? .7f : .9f) - 2 * w * yawV) * dt;
    else
      yawV = damp(yawV, 0, 6, dt);
    yaw = wrapPi(yaw + yawV * dt);
    vec3 ld = flat(s.vel) * .10f;
    float ll = len(ld);
    if (ll > .01f) ld = ld * (std::max(0.f, std::min(ll, W.ray(o, ld / ll, ll + .3f) - .3f)) / ll);
    vec3 q = o + ld;
    tgt =
        init ? vec3{damp(tgt.x, q.x, 14, dt), damp(tgt.y, q.y, k.st == SK_AIR ? 6.f + std::max(0.f, -s.vel.y) * 1.5f : 9.f, dt), damp(tgt.z, q.z, 14, dt)} : q;
    float D = mode == 0   ? 4.1f + sp * .11f
              : mode == 1 ? 6.4f + sp * .12f
                          : 2.9f,
          H = (mode == 0   ? 1.12f
               : mode == 1 ? 2.2f
                           : -.35f) +
              (k.st == SK_AIR ? .22f : 0);
    if (bail) H = std::max(H, .7f);
    {
      vec3 q2 = o - yawDir(yaw + dodge) * D;
      H = std::min(H, std::min(W.ray(o, {0, 1, 0}, 5), W.ray({q2.x, o.y, q2.z}, {0, 1, 0}, 5)) - .45f);
    }  // duck under scaffolds
    dist = init ? damp(dist, D, 4, dt) : D;
    height = init ? damp(height, H, 4, dt) : H;
    // step sideways when something slim hides the skater for more than a moment
    vec3 hip = s.sk.j[J_PELVIS] + vec3{0, .12f, 0};
    auto room = [&](vec3 e) {
      float L = len(e - o), m = L, f = fence(o, e);
      vec3 rt = rightOf(norm(flat(e - o)));
      for (float x : {0.f, .3f, -.3f}) {
        vec3 g = e + rt * x - o;
        float l = len(g);
        m = std::min(m, (std::min(W.ray(o, g / l, l + .35f), traffic(o, g / l, l + .35f, 0)) - .35f) / l * L);
      }
      return f < 1 ? std::min(m, f * L - .3f) : m;
    };
    auto cut = [&](vec3 e) {
      if (post(o, e) || room(e) < 1.8f) return true;
      vec3 d = e - hip;
      float L = len(d);
      return bail && W.ray(hip, d / L, L) < L - .1f;
    };
    auto place = [&](float off) { return tgt - yawDir(yaw + off) * dist + vec3{0, height + lift, 0}; };
    if (room(place(dodge)) < 2.3f || fabsf(dodge) > .9f) dodge = wrapPi(dodge - yawV * dt);  // boxed in: stay put while he turns
    hid = cut(place(dodge)) ? hid + dt : 0;
    if (hid > (room(place(dodge)) < 1.4f ? .02f : .10f)) {
      bool ok = false;
      for (float a : {.14f, -.14f, .26f, -.26f, .40f, -.40f, .58f, -.58f, .8f, -.8f}) {
        vec3 e = place(a), d = e - o;
        float L = len(d);
        if (!cut(e) && W.ray(o, d / L, L) >= L - .1f) {
          dodgeTo = a;
          ok = true;
          break;
        }
      }
      float best = 9;
      if (!ok)
        for (float a = -2.5f; a < 2.6f; a += .25f)
          if (vec3 e = place(a); fabsf(a - dodge) + .5f * fabsf(a) < best && !post(o, e) && room(e) > 2.3f) {
            best = fabsf(a - dodge) + .5f * fabsf(a);
            dodgeTo = a;
          }  // back against a wall: look along it
      clear = 0;
    } else if (!cut(place(0)) && (fabsf(dodge) > .9f || !cut(place(dodge * .5f)))) {
      clear += dt;
      if (clear > .35f) dodgeTo = 0;
    }
    dodge = damp(dodge, dodgeTo, std::max(fabsf(dodge), fabsf(dodgeTo)) > .9f ? 7.f : dodgeTo != 0 ? 5.f : 2.2f, dt);
    // rise over cars, barriers and ramp decks, then shorten the boom in front of real walls
    vec3 b = yawDir(yaw + dodge), rt = rightOf(b), e0 = tgt - b * dist + vec3{0, height, 0};
    float need = 0;
    for (float u : {.3f, .45f, .6f, .75f, .9f, 1.f, 1.08f}) {
      vec3 p = lerp(o, e0, u);
      need = std::max(need, o.y + (std::max(W.ground(p.x, p.z, o.y + 1.1f).y, carsGround(p, o.y + 1.1f, nullptr)) + .24f - o.y) / std::min(u, 1.f) - e0.y);
    }
    need = std::min(need, 2.3f);
    lift = init ? damp(lift, need, need > lift ? 9.f : 2.5f, dt) : need;
    vec3 e = e0 + vec3{0, lift, 0}, d = e - o;
    float L = len(d), lim = std::max(room(e), .30f);
    boom = !init ? lim : lim < boom ? damp(boom, lim, 26, dt) : damp(boom, lim, boom < 2 ? 7.f : 3.2f, dt);
    boom = std::min(boom, lim + .12f);
    if (boom < L) e = o + d * (boom / L) + vec3{0, 1.05f * (1 - boom / L) * (1 - boom / L), 0};
    e.y = std::max(e.y, W.ground(e.x, e.z, std::min(e.y + .4f, o.y + 1.1f)).y + .28f);
    init = true;
    aside(e, b, rt);
    {
      vec3 q = e - vec3{0, .35f, 0}, no;
      if (W.collide(q, .42f, 0, .7f, no)) e.x = q.x, e.z = q.z;
    }  // not with the lens along a wall
    fov = damp(fov, (mode == 2 ? 1.36f : 1.0f) + sp * .021f, 4, dt);
    vec3 a = tgt + b * 1.2f + vec3{0, -.05f, 0};
    float n = gTime * 41, sh = k.shake > .01f ? k.shake * .09f : 0;
    if (k.st == SK_GROUND) sh += .004f * sat((sp - 5) / 4);
    e += vec3{sinf(n), sinf(n * 1.3f + 1), sinf(n * 1.1f + 2)} * sh;
    View v;
    v.roll = -clampf(yawV, -2, 2) * .012f * sat(sp / 5);
    titleT += dt;
    blend = damp(blend, title ? 1 : 0, title ? 60 : 3.2f, dt);
    if (blend > .002f) {  // title: low three-quarter view, skater on the right third, lettering room on the left
      float q = .52f + sinf(titleT * .13f) * .10f, asp = ui.W / ui.H;
      vec3 c = s.pos + vec3{0, .98f, 0}, te = c + vec3{cosf(q), 0, -sinf(q)} * 3.7f + vec3{0, -.42f + .10f * sinf(titleT * .17f), 0}, tf = norm(c - te);
      vec3 ta = c - rightOf(norm(flat(tf))) * (3.7f * tanf(.5f) * asp * .40f) + vec3{0, .10f, 0};
      float m = smooth(0, 1, blend);
      e = lerp(e, te, m);
      a = lerp(a, ta, m);
      fov = lerp(fov, 1.f, m);
    }
    replay.back += dt;
    eye = e;
    v.eye = e;
    v.at = a;
    v.fov = fov;
    v.fade = k.fade * smooth(0, .2f, replay.back + .02f);
    v.focus = 5;
    v.keep = o;
    v.live = blend < .5f;
    return v;
  }
};
static ChaseCam cam;
// ---- cameras on foot, in the water, at the wheel and at the end ------------------
// Everything hangs on a pivot near the body or the roof of the car. The mouse turns the camera around it; left alone, it swings in behind by itself.
struct ModeCam {
  float climb = 0, tightT = 0, dodge = 0, dodgeTo = 0, hid = 0, yaw = 0, pitch = .14f, dist = 4, fov = 1.05f, freeT = 0, roll = 0, side = .34f, revT = 0,
        back = 0, over = 0, lift = 0, blend = 1, clock = 0;
  vec3 eye, piv, oldEye, oldAt, relEye, relAt;
  float oldFov = 1, seat = 0, seen = 0, spin = 0, hd0 = 0, clear = 0;
  bool init = false;
  bool through = false;
  int mode = 0, was = -1;  // mode: C key, 0 normal 1 far 2 close. lift: looking down on him when his back is to a wall. climb: looking over the car behind his.
                           // dodge: a step sideways when something slim hides him. over: seconds since it all ended
  void look(float mx, float my) {
    if (mx == 0 && my == 0) return;
    float k = player.aimW > .5f ? .6f : 1;
    yaw = wrapPi(yaw + mx * .0032f * k);
    pitch = clampf(pitch + my * .0028f * k, player.aimW > .5f ? -1.15f : std::min(-.75f, pitch), 1.25f);
    freeT = 1.6f;
  }
  // How far the camera may stand from o towards d: feelers to the four sides keep the near plane out of walls, and samples along the way out of quays.
  static float room(vec3 o, vec3 d, float L) {
    vec3 r = norm(cross(d, vec3{0, 1, 0})), u = cross(r, d), e = o + d * L;
    float m = L;
    for (int i = 1; i <= 8; i++) {
      vec3 a = o + d * (L * i / 8);
      if (terrainY(a.x, a.z) > a.y + 1.1f) {
        m = L * (i - 1) / 8;
        break;
      }
    }
    for (vec3 q : {vec3{0, 0, 0}, r * .20f, r * -.20f, u * .16f, u * -.16f}) {
      vec3 a = e + q - o;
      float l = len(a);
      m = std::min(m, (W.ray(o, a / l, l + .22f) - .22f) / l * L);
    }
    float f = ChaseCam::fence(o, e);
    if (f < 1) m = std::min(m, f * L - .25f);
    return std::max(m, .10f);
  }
  float parked(vec3 o, vec3 d, float L, int skip) const {
    float t = L;
    for (auto &c : cars.v)
      if (c.on && c.id != skip && dot(c.v, c.v) < 4 && carNear(c, o + d * (L * .5f), L * .5f + 1)) t = std::min(t, carRay(c, o, d, t + .3f) - .3f);
    return std::max(t, .2f);
  }
  View update(const Snap &s, float dt) {
    const VehS *vs = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0 ? &s.veh_[s.veh] : nullptr;
    const bool ended = hero.dead || hero.busted;
    clock += dt;
    freeT -= dt;
    over = ended ? over + dt : 0;
    const float sp = len(flat(s.vel)), big = vs ? VEH[vs->kind].half.x : 0, tall = vs ? VEH[vs->kind].half.y : 0;
    const bool bike = vs && VEH[vs->kind].cls != VC_CAR;
    vec3 o = vs                     ? vs->p + vec3{0, VEH[vs->kind].cy + tall * .55f + (bike ? .55f : .25f), 0}
             : s.mode == PM_RAGDOLL ? lerp(s.sk.j[J_PELVIS] + vec3{0, .55f, 0}, s.sk.j[J_HEAD] + vec3{0, .1f, 0}, .5f)
             : s.mode == PM_SWIM    ? s.pos + vec3{0, 1.75f, 0}
                                    : s.pos + vec3{0, 1.52f, 0};
    const int kind = (vs ? 1 + mode : s.mode == PM_ENTER ? 0 : 10 + mode) + (ended ? 100 : 0);
    const float gap = gTime - seen;
    seen = gTime;
    if (!init || len(o - piv) > 8 + sp * dt * 2) {
      piv = o;
      init = true;
      if (gap < .2f || len(cam.eye - o) > 14) {
        blend = 1;
        yaw = s.heading;
        pitch = .15f;
        lift = 0;
        dist = 3.5f;
      } else
        blend = 0, relEye = cam.eye - o, relAt = {0, 0, 0}, oldFov = cam.fov;
      was = kind;
    }
    if (gap > .2f && blend >= 1 && len(cam.eye - o) < 14) {
      piv = o;
      blend = 0;
      relEye = cam.eye - o;
      relAt = {0, 0, 0};
      oldFov = cam.fov;
      was = kind;
    }
    if (kind != was) {
      blend = 0;
      relEye = oldEye - piv;
      relAt = oldAt - piv;
      oldFov = fov;
      was = kind;
    }  // coming from the skate camera, or from another of these
    const float fall = 2 * std::max(0.f, -s.vel.y - 6);
    piv = vs ? vec3{damp(piv.x, o.x, 34, dt), damp(piv.y, o.y, 13 + fall, dt), damp(piv.z, o.z, 34, dt)}
             : vec3{damp(piv.x, o.x, 20, dt), damp(piv.y, o.y, 11 + fall, dt), damp(piv.z, o.z, 20, dt)};
    replay.back += dt;
    View v;
    v.fade = (1 - player.black()) * smooth(0, .2f, replay.back + .02f);
    vec3 F = yawDir(s.heading);
    float D, wantFov = 1.05f, wantSide = 0, wantRoll = 0, vy = yaw;
    bool hood = false;
    if (vs) {
      seat += dt;
      if (seat < 4 && freeT < 0 && sp <= 1.2f && !ended)
        yaw = wrapPi(yaw + clampf(wrapPi(s.heading - yaw) * (1 - expf(-2.6f * dt)), -2.4f * dt, 2.4f * dt) *
                               smooth(0, .5f, seat));  // just got in: round to the back of it
      const float up = qrot(vs->q, {0, 1, 0}).y, fw = dot(s.vel, F);
      spin = damp(spin, fabsf(wrapPi(s.heading - hd0)) / std::max(dt, 1e-3f), 6, dt);
      hd0 = s.heading;
      const bool tumble = up < .55f || spin > 3.2f;
      revT = fw < -2.2f && !tumble ? revT + dt : fw > .5f || sp < .3f ? 0 : revT;
      back = damp(back, revT > .8f ? 1 : 0, 5, dt);
      if (freeT < 0 && sp > (tumble ? 4.f : 1.2f) && !ended) {
        float a = revT > .8f ? s.heading + PI
                             : lerpAng(s.heading, atan2f(s.vel.z, s.vel.x),
                                       tumble   ? 1.f
                                       : sp > 4 ? .5f
                                                : 0.f),
              d = wrapPi(a - yaw), q = 3.0f * dt;
        yaw = wrapPi(yaw + clampf(d * (1 - expf(-(tumble ? 1.8f : 2.2f + sp * .10f) * dt)), -q, q));
        pitch = damp(pitch, bike ? .15f : .13f + big * .012f, 2, dt);
      }
      D = (bike ? 3.3f : 3.0f + big * 1.25f) * (mode == 1 ? 1.65f : 1);
      if (big > 3.5f) D += (big - 3.5f) * .6f;
      wantFov = 1.02f + .30f * smooth(8, 48, sp);
      D *= 1 - .10f * smooth(8, 48, sp);
      if (bike) wantRoll = vs->lean * .38f;
      vy = yaw;
      if (player.lookBack) vy = s.heading + (revT > .8f ? 0 : PI);
      hood = mode == 2 && !ended;
    } else {
      seat = back = revT = 0;
      const bool aim = player.aiming && s.mode == PM_FOOT;
      D = mode == 1 ? 5.4f : mode == 2 ? 2.3f : 3.5f;
      wantSide = mode == 1 ? .1f : .32f;
      if (sp > 5 && s.mode == PM_FOOT) {
        D += .35f;
        wantFov = 1.12f;
      }
      if (s.mode == PM_SWIM) {
        D += .6f;
        if (freeT < 0 && !ended) pitch = damp(pitch, .30f, 1.5f, dt);
      }
      if (s.mode == PM_RAGDOLL) {
        D = std::max(D, 4.2f);
        wantSide = 0;
      }
      if (s.mode == PM_ENTER) {
        D = 4.6f;
        wantSide = 0;
      }
      if (aim) {
        D = player.gunOut() ? 1.9f : 2.9f;
        wantSide = .52f;
        wantFov = player.gunOut() ? .88f : 1.0f;
        yaw = wrapPi(yaw + player.turn * 2.0f * dt);
        if (player.lockNpc >= 0 || player.lockCar >= 0) {
          vec3 d = player.aimAt - piv;
          yaw = lerpAng(yaw, atan2f(d.z, d.x) - .10f, 1 - expf(-7 * dt));
          pitch = damp(pitch, clampf(.10f - d.y / std::max(1.f, len(flat(d))), -.5f, .7f), 6, dt);
          freeT = -1;
        }
      } else if (freeT < 0 && !ended && sp > .5f && s.mode != PM_RAGDOLL) {
        float d = wrapPi(atan2f(s.vel.z, s.vel.x) - yaw);
        yaw = wrapPi(yaw + sinf(d) * smooth(-.97f, -.3f, cosf(d)) * 1.45f * sat(sp / 3.5f) * dt);
        pitch = damp(pitch, .15f, .8f, dt);
      }
      vy = yaw;
      if (player.lookBack) vy = s.heading + PI;
      vec3 rt{-sinf(vy), 0, cosf(vy)};
      vec3 hip = piv - vec3{0, .75f, 0};
      if (!aim && wantSide > .2f && parked(hip, rt, 1.6f, -1) < 1.5f && parked(hip, rt * -1.f, 1.6f, -1) > 1.5f)
        wantSide = -.75f;  // beside a car it looks over the other shoulder. Walking towards the camera leaves it alone, walking across it brings it round
    }
    if (ended) {
      yaw = wrapPi(yaw + .22f * dt);
      pitch = damp(pitch, hero.busted ? .22f : .62f, .9f, dt);
      D = (vs ? 5 + big * 1.6f : hero.busted ? 3.4f : 3.6f) + over * .45f;
      wantSide = 0;
      wantFov = .95f;
      vy = yaw;
      v.sat = lerp(1.04f, .12f, smooth(.1f, 1.6f, over));
      hood = false;
    }
    fov = damp(fov, wantFov, 4, dt);
    side = damp(side, wantSide, 6, dt);
    roll = damp(roll, wantRoll, 5, dt);
    vec3 at;
    if (hood) {  // on the bonnet, or over the bars; looks out of the back with V
      const VehSpec &q = VEH[vs->kind];
      float x = bike ? .30f : q.half.x * .30f, y = bike ? q.seat.y + .78f : bodyTop(vs->kind, x) + .24f;
      if (!bike && bodyTop(vs->kind, q.half.x * .9f) > q.cy + q.half.y * .6f) {
        x = q.half.x + .08f;
        y = q.cy + q.half.y * .45f;
      }
      float sg = player.lookBack ? -1.f : 1.f;
      if (sg < 0 && !bike) x = -q.half.x * .82f, y = std::max(y, bodyTop(vs->kind, x) + .3f);
      eye = vs->p + qrot(vs->q, {x, y, 0});
      vec3 f = qrot(vs->q, {sg, 0, 0});
      float a = freeT > 0 ? wrapPi(yaw - s.heading) : 0;
      f = qrot(qaxis({0, 1, 0}, -a), f);
      at = eye + f * 6 - vec3{0, freeT > 0 ? pitch * 3 : .35f, 0};
      v.up = norm(lerp(vec3{0, 1, 0}, qrot(vs->q, {0, 1, 0}), .85f));
      if (freeT < 0) yaw = s.heading;
      dist = 2;
    } else {
      {
        vec3 q = piv - yawDir(vy + dodgeTo) * dist + vec3{0, dist * sinf(pitch), 0};
        hid = ChaseCam::post(piv, q) && freeT < 0 ? hid + dt : 0;
        if (hid > (sp > 6 ? .45f : .2f)) {
          hid = 0;
          for (float a : {.15f, -.15f, .28f, -.28f, .42f, -.42f, .6f, -.6f})
            if (vec3 e = piv - yawDir(vy + a) * dist + vec3{0, dist * sinf(pitch), 0}; !ChaseCam::post(piv, e) && room(piv, norm(e - piv), dist) > dist * .8f) {
              dodgeTo = a;
              clear = 0;
              break;
            }
        } else if (dodgeTo != 0 && ((clear += dt) > .7f || freeT > 0) && !ChaseCam::post(piv, piv - yawDir(vy) * dist + vec3{0, dist * sinf(pitch), 0}))
          dodgeTo = 0;
        dodge = damp(dodge, dodgeTo, 3.5f, dt);
        vy += dodge;
      }
      auto away = [&](float p) { return vec3{-cosf(vy) * cosf(p), sinf(p), -sinf(vy) * cosf(p)}; };
      vec3 d = away(pitch), rt{-sinf(vy), 0, cosf(vy)}, p0 = piv;
      if (fabsf(side) > .02f) {
        vec3 q = rt * sgn(side);
        float l = fabsf(side);
        p0 += q * std::max(0.f, std::min(l, W.ray(piv, q, l + .3f) - .3f));
      }
      float R = room(p0, d, D);
      if (!vs) {
        lift = damp(lift, smooth(1.7f, .5f, R) * std::max(0.f, 1.05f - pitch), 6, dt);
        if (lift > .02f) {
          d = away(pitch + lift);
          R = room(p0, d, D);
        }
      }
      if (s.mode == PM_SWIM && R < 1.8f && freeT < 0)
        for (int i = 1; i < 14; i++) {
          float a = (i + 1) / 2 * (i & 1 ? .45f : -.45f);
          if (room(piv, qrot(qaxis({0, 1, 0}, -a), d), D) < D * .6f) continue;
          yaw = wrapPi(yaw + sgn(a) * (R < .8f ? 5.f : 2.f) * dt);
          break;
        }  // under a quay wall it turns to where there is room
      if (!vs)
        R = std::min(R, parked(p0, d, D, s.mode == PM_ENTER ? player.target : -1));
      else {  // looks over a parapet or whatever drives behind him, or keeps in front of it when it is as tall as a bus. The second, lower line keeps the whole
              // car in sight above a bonnet
        auto open = [&](float p) {
          vec3 q = away(p);
          float t = ChaseCam::traffic(p0, q, D, .5f, s.veh);
          if (t > .8f) t = std::min(t, ChaseCam::traffic(p0 - vec3{0, .5f, 0}, q, D, .5f, s.veh));
          return std::min(room(p0, q, D), t);
        };
        float want = 0, r0 = open(pitch);
        const bool sunk = ChaseCam::traffic(p0, d, D, .1f, s.veh) < .25f;
        tightT = r0 < D * .75f ? tightT + dt : 0;
        if (sunk)
          want = 1.05f;
        else if (r0 < D * .75f && (tightT > .12f || climb > .05f)) {
          float most = r0;
          for (float a = .08f; a < .9f && pitch + a < 1.25f; a += .08f) {
            float r = open(pitch + a);
            if (r > most + .25f) most = r, want = a;
            if (r > D * .9f) break;
          }
        }
        climb = damp(climb, want, want > climb ? 6.f : 1.5f, dt);
        if (climb > .01f) d = away(pitch + climb);
        const float free_ = room(p0, d, D), seen_ = open(pitch + climb);
        if (seen_ < free_ * .55f)
          through = true;
        else if (seen_ > free_ * .8f)
          through = false;
        R = sunk || through ? free_ : seen_;  // sunk: a bus stands on top of him, only from high up is there anything to see. through: no way around the car
                                              // behind, so it stays where it is and that car is drawn thin
      }
      dist = R < dist ? damp(dist, R, 26, dt) : damp(dist, R, 3.5f, dt);
      float L = std::min(dist, R);
      eye = p0 + d * L;
      float land = terrainY(eye.x, eye.z), g = std::max(W.ground(eye.x, eye.z, eye.y + .5f).y, land > piv.y + .9f && !vs ? -1e9f : land) + .24f,
            w = waterY(eye.x, eye.z) + .22f;
      ChaseCam::aside(eye, flat(d) * -1.f, rt);
      eye.y = std::max(eye.y, std::max(g, w));
      at = p0 + vec3{0, vs ? .12f + tall * .1f : .06f, 0} - d * .5f;
      v.roll = roll;
    }
    oldEye = eye;
    oldAt = at;
    v.eye = eye;
    v.at = at;
    v.fov = fov;
    if (blend < 1) {
      blend = std::min(1.f, blend + dt / .55f);
      float w = smooth(0, 1, blend);
      v.eye = lerp(piv + relEye, eye, w);
      v.at = lerp(piv + relAt, at, w);
      v.fov = lerp(oldFov, fov, w);
      vec3 e = v.eye - piv;
      float l = len(e);
      if (l > .3f && !hood) v.eye = piv + e * (std::min(l, std::max(.3f, W.ray(piv, e / l, l + .2f) - .2f)) / l);
      oldEye = v.eye;
      oldAt = v.at;
    }
    float k = s.shake * s.shake * .5f + s.shake * .12f + (vs ? .004f * smooth(26, 55, sp) : 0);
    if (k > .0005f) {
      vec3 j{sinf(clock * 61) + sinf(clock * 37.f), sinf(clock * 53 + 1) + sinf(clock * 31.f), sinf(clock * 47 + 2)};
      v.eye += j * (k * .13f);
      v.at += vec3{j.z, j.x, j.y} * (k * .10f);
      v.roll += sinf(clock * 43) * k * .06f;
    }
    if (ended) v.dof = .4f, v.focus = len(piv - v.eye);
    player.camEye = v.eye;
    v.keep = piv;
    v.low = vs && !bike ? .3f + tall * .7f : .5f;
    v.live = !hood;
    return v;
  }
};
static ModeCam mcam;
// ---- cars against people -----------------------------------------------------
// Reads where everybody stood in the last recorded instant and reports who was struck. Whoever owns the person decides what happens to them; the car only feels
// the weight.
inline void Garage::people(float dt) {
  static float quiet[NPC_ALL + 1] = {};
  for (float &q : quiet) q = std::max(0.f, q - dt);
  if (!recd.count) return;
  const Snap &s = recd.at(recd.count - 1);
  bool walking = (hero.mode == PM_FOOT || hero.mode == PM_BOARD) && !hero.dead;
  for (int i : crash.act) {
    Shell &c = crash.sh[i];
    if (len(c.c->v) < .8f || !c.c->on) continue;
    c.pose(*c.c);
    auto test = [&](int slot, int who, vec3 p) {
      if (quiet[slot] > 0 || p.x < c.lo.x - .4f || p.x > c.hi.x + .4f || p.z < c.lo.z - .4f || p.z > c.hi.z + .4f || p.y > c.hi.y || p.y + 1.7f < c.lo.y)
        return;
      vec3 n;
      float d;
      bool in = false;
      for (float h : {.55f, .95f, .25f})
        if ((in = c.inside(c.local(p + vec3{0, h, 0}), c.turnIn(c.vel(p) * -1.f), .24f, n, d, true))) {
          p.y += h;
          break;
        }
      if (!in) return;
      n = c.X * n.x + c.Y * n.y + c.Z * n.z;
      float v = dot(c.vel(p), n);
      if (v < .9f) return;
      quiet[slot] = .7f;
      gEvents.push(EV_PED_HIT, p, v, who, c.c->driver);
      c.push(p, n * (-70 * v * .8f));
      noiseAt(SX_THUD, p, .25f + .6f * sat(v / 14), .85f);
      if (v > 7 && c.c->s().cls == VC_CAR) {
        float full = 0;
        dent(*c.c, -1, c.local(p), c.turnIn(-n), clampf(v * .004f, .02f, .09f), full);
      }
    };
    for (int k = 0; k < NPC_ALL; k++) {
      const NpcS &n = s.npc[k];
      if (n.id < 0 || n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      test(k, k, n.p);
    }
    if (walking && hero.veh != i) test(NPC_ALL, PED_HERO, hero.p);
  }
}
// ---- tricks on two wheels ----------------------------------------------------
// The bikes score through the skateboard's combo, so the same popups, banners, multipliers and Z replays work for both. The replay finds its way by TrickRec,
// counted in recorded ticks.
static void stuntTick() { sk8.tick = recd.count + 1; }
static void bikeNote(const char *s) { sk8.popup(s, {1, .7f, .3f, 1}, 20, 1); }
static void bikeCue(int ev) {
  stuntTick();
  if (!sk8.cb.on && (ev == 0 || ev == 2) && !(sk8.rec.valid && sk8.rec.ev.size() && sk8.rec.ev.back().type == 0 && sk8.tick - sk8.rec.t0 < 400)) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(recd.oldest(), sk8.tick - (ev == 2 ? 30 : 12));
  }
  sk8.event(ev);
}
static void bikeTrick(const std::string &name, float pts, bool fresh) {
  stuntTick();
  if (!sk8.rec.valid) bikeCue(2);
  sk8.trick(name, pts, fresh || !sk8.cb.mult);
}
static bool bikeAgain(int rail) {
  bool a = sk8.cb.on && sk8.cb.rail == rail;
  sk8.cb.rail = rail;
  return a;
}  // the same edge twice in one combo
static void bikeDown() {
  if (!sk8.cb.on) return;
  stuntTick();
  sk8.event(3);
  sk8.saveRec(false);
}  // back on the ground after a small drop: nothing gained, but the tape knows
static void bikeHold(float ptsPerSec, float dt) {
  if (sk8.cb.on) {
    sk8.tired += dt;
    sk8.cb.base += ptsPerSec * sk8.stale() * dt;
    sk8.cb.timer = COMBO_T;
  }
}
static void bikeLand(bool clean) {
  stuntTick();
  sk8.event(3);
  if (!sk8.cb.on) {
    sk8.rec.valid = false;
    return;
  }
  sk8.cb.timer = COMBO_T;
  if (clean) {
    sk8.cb.base *= 1.1f;
    sk8.popup("Clean!", {.55f, 1, .62f, 1}, 20, 1);
  } else {
    sk8.cb.base *= .75f;
    bikeNote("Sketchy");
  }
  sk8.saveRec(false);
}
static void bikeBail(const char *why) {
  stuntTick();
  if (!sk8.rec.valid || !sk8.cb.on) {
    sk8.rec = TrickRec();
    sk8.rec.valid = true;
    sk8.rec.t0 = std::max(recd.oldest(), sk8.tick - 70);
  }
  sk8.event(4);
  sk8.saveRec(true, why);
  if (sk8.cb.on && sk8.cb.base >= 50) sk8.popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
  sk8.cb = Combo();
  sk8.rec.valid = false;
  sk8.banner = why;
  sk8.bannerT = 0;
  sk8.bannerKind = 3;
  sk8.shake = .5f;
}
// Once per tick, before anything moves. Keeps the combo clock and the messages running while the player is off the board, and the replay's clock true in every
// mode.
static void stuntWatch(float dt);
static void stuntStep(float dt) {
  static bool held = false;
  stuntWatch(dt);
  sk8.tick = recd.count;
  if (hero.mode == PM_BOARD) return;
  sk8.bannerT += dt;
  sk8.lastBankT += dt;
  sk8.shake = damp(sk8.shake, 0, 5, dt);
  for (auto &p : sk8.pops) p.t += dt;
  while (!sk8.pops.empty() && sk8.pops[0].t > sk8.pops[0].life) sk8.pops.erase(sk8.pops.begin());
  sk8.manual = false;
  sk8.st = SK_GROUND;
  sk8.pos = hero.p;
  const Bike *b = hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].gen == cars.v[hero.veh].gen ? &gBikes[hero.veh] : nullptr;
  bool busy = false;
  if (b) {
    if (b->mode == BM_GRIND) {
      sk8.st = SK_GRIND;
      sk8.bal = b->bal;
      busy = true;
    }
    if (b->man) {
      sk8.manual = true;
      sk8.mBal = b->man > 0 && cars.v[hero.veh].s().cls == VC_MOTO ? b->mBal : -b->mBal;
      busy = true;
    }
    if (b->mode == BM_AIR || b->mode == BM_WALL || b->burn > .5f || b->slideD > 6) busy = true;
  }
  if (held && !busy && sk8.cb.on) {
    stuntTick();
    sk8.event(3);
    sk8.cb.timer = COMBO_T;
    sk8.saveRec(false);
  }
  held = b && (b->man || b->burn > .5f || b->slideD > 6);
  if (sk8.cb.on && !busy && (sk8.cb.timer -= dt) <= 0) {
    long v = (long)sk8.cb.base * std::max(1, sk8.cb.mult);
    int m = sk8.cb.mult;
    sk8.bank();
    sk8.rec.valid = false;
    if (hero.mode == PM_CAR && v >= 200) {
      hero.cash += v / 10;
      if (m > 1) gDash.say(fmt("STYLE x%d", m), "+$" + commas(v / 10), 0x7ae0ff, 2.6f);
      snd.play(SX_CASH, .4f);
    }
    gEvents.push(EV_TRICK, hero.p, (float)v, hero.veh, 0);
  }
}

// ---- moments worth a replay --------------------------------------------------
// Watches the player, his car and the news of every tick for jumps, crashes, drifts, near misses, falls, explosions and arrests that went wrong. Things that
// follow each other closely become one moment with several beats; Z shows the best recent one. Style at the wheel scores through the skateboard's combo and
// pays cash.
struct Moments {
  std::deque<Moment> kept;
  Moment now;
  bool open = false;
  int ids = 0, seen = -1;
  long last = 0;
  float cueT = 0;  // now: the one still going on; last: the tick of its newest beat; seen: the last one a hint was given for
  struct Air {
    bool on = false;
    long t0 = 0, topT = 0, land = -1;
    vec3 p0;
    float y0 = 0, top = 0, roll = 0, flip = 0, turn = 0, off = 0, down = 0;
    int veh = -1;
    bool hurt = false;
  } air;
  struct Slide {
    bool on = false;
    long t0 = 0, best = 0;
    float dist = 0, ang = 0, turn = 0, rest = 0;
  } slide;
  struct Pass {
    uint32_t gen = 0;
    float gap = 9;
    long t = 0;
    float rel = 0;
    bool on = false, face = false;
  } pass[VEH_MAX];
  struct Drop {
    bool on = false;
    long t0 = 0;
    float top = 0, y = 0;
  } fall;
  float hitT = 9, health[VEH_MAX] = {}, roll = 0;
  uint32_t hits[8] = {};
  int nhit = 0, misses = 0;
  float missT = 9;
  PMode mode = PM_BOARD;
  long trickT = -1;
  bool trickBail = false;
  TrickRec seenRec;

  static std::string money(long v) { return "$" + commas(v); }
  static std::string a_(int kind) {
    static const char *n[VK_N] = {"A CAB", "A SEDAN", "A COMPACT", "A SPORTS CAR", "A MUSCLE CAR", "AN SUV",    "A LIMO",   "A POLICE CAR",
                                  "A VAN", "A TRUCK", "A BUS",     "A MOTORCYCLE", "A CHOPPER",    "A SCOOTER", "A BICYCLE"};
    return n[kind];
  }
  void close() {
    if (!open) return;
    open = false;
    kept.push_back(now);
    if (kept.size() > 10) kept.pop_front();
  }
  // Adds one beat, to the moment going on or to a new one.
  void beat(const Beat &q, float worth, const std::string &title, const std::string &tag = "", bool bad = false) {
    const long t = recd.count - 1;
    if (open && t - last > 200) close();
    if (!open) {
      now = Moment();
      now.id = ++ids;
      open = true;
    }
    last = std::max(last, t);
    if (!now.beat.empty() && now.worth > worth + .35f && now.beat.size() > 2) return;
    now.beat.push_back(q);
    std::stable_sort(now.beat.begin(), now.beat.end(), [](const Beat &a, const Beat &b) { return a.t < b.t; });
    while (now.beat.size() > 4) {
      size_t k = 0;
      for (size_t i = 1; i < now.beat.size(); i++)
        if (now.beat[i].kind == BT_MISS || now.beat[i].mag < now.beat[k].mag) k = i;
      now.beat.erase(now.beat.begin() + k);
    }
    if (!title.empty() && now.title.find(title) == std::string::npos) {
      std::string &n = now.title;
      for (const char *dull : {"HARD STOP", "SIDE ON", "BACKED INTO IT", "THROWN OFF"})
        if (size_t k = n.find(dull); k != std::string::npos && title != "ROLLOVER")
          n.erase(k ? k - 3 : 0, strlen(dull) + (k ? 3 : n.size() > strlen(dull) ? 3 : 0));
      bool jump = n.find("JUMP") != std::string::npos || n.find("ROLL") != std::string::npos;
      if (n.empty() || (worth > now.worth + .3f && !jump))
        n = title;
      else if (n.size() + title.size() < 46) {
        if (q.kind == BT_LEAP)
          n = title + " + " + n;
        else
          n += " + " + title;
      }
    }
    now.worth = std::max(now.worth, worth) + (now.worth > 0 ? .08f : 0);
    if (!tag.empty()) now.tag = tag;
    now.bad |= bad;
    now.t1 = q.b;
  }
  Beat *lastOf(int kind, long since) {
    if (open)
      for (size_t i = now.beat.size(); i-- > 0;)
        if (now.beat[i].kind == kind && now.beat[i].t >= since) return &now.beat[i];
    return nullptr;
  }
  static void pay(long cash, const std::string &a, const std::string &b, unsigned col = 0xffc020) {
    hero.cash += cash;
    gDash.say(a, b + (cash ? "  +" + money(cash) : ""), col, 3.2f);
    if (cash) snd.play(SX_CASH, .6f);
  }
  static void style(const std::string &name, float pts) {
    stuntTick();
    sk8.trick(name, pts);
    sk8.cb.timer = 3.2f;
  }

  // How far apart two vehicles stand on the road, by their boxes; negative when they overlap.
  static float gapOf(const Vehicle &a, const Vehicle &b) {
    vec3 d = flat(b.p - a.p);
    float g = -1e9f;
    const Vehicle *q[2] = {&a, &b};
    for (int i = 0; i < 2; i++)
      for (int k = 0; k < 2; k++) {
        vec3 n = norm(flat(k ? q[i]->right() : q[i]->fwd()));
        auto ext = [&](const Vehicle &c) { return fabsf(dot(n, c.fwd())) * c.s().half.x + fabsf(dot(n, c.right())) * c.s().half.z; };
        g = std::max(g, fabsf(dot(d, n)) - ext(a) - ext(b));
      }
    return g;
  }

  void news(float dt) {
    const long t = recd.count - 1;
    hitT += dt;
    const int me = hero.riding() ? hero.veh : -1;
    for (auto &e : gEvents.last) {
      if (e.type == EV_CRASH && e.who >= 0 && e.mag > 7) {
        Vehicle &c = cars.v[e.who];
        bool mine = e.who == me, cop = !mine && c.kind == VK_POLICE && c.driver == DR_COP && (e.by == DR_PLAYER || c.blame == DR_PLAYER);
        if (!mine && !cop) continue;
        if (mine && hitT > 1.2f) nhit = 0, roll = 0;
        int with = -1;
        float bd = 3.2f;
        for (auto &o : cars.v)
          if (o.on && o.id != e.who) {
            vec3 l = o.local(e.p), h = o.s().half;
            float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - o.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
            if (d < bd) {
              bd = d;
              with = o.id;
            }
          }
        if (mine) {
          hitT = 0;
          air.hurt = true;
          if (e.mag > 9 && sk8.cb.on && hero.mode == PM_CAR) {
            if (sk8.cb.base >= 100) sk8.popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
            sk8.cb = Combo();
            sk8.rec.valid = false;
          }
        }
        if (with >= 0) {
          bool old = false;
          for (int i = 0; i < nhit; i++) old |= hits[i] == cars.v[with].gen;
          if (!old && nhit < 8) hits[nhit++] = cars.v[with].gen;
        }
        std::string n;
        vec3 l = c.local(e.p);
        bool nose = l.x > c.s().half.x * .55f, tail = l.x < -c.s().half.x * .6f;
        if (cop && !mine)
          n = "TAKEDOWN";
        else if (with >= 0) {
          const Vehicle &o = cars.v[with];
          float hd = dot(c.fwd(), o.fwd());
          vec3 m = o.local(e.p);
          bool side = fabsf(m.x) < o.s().half.x * .45f;
          n = nhit > 2                            ? fmt("PILE-UP x%d", nhit + 1)
              : nose && hd < -.6f && !side        ? "HEAD-ON"
              : nose && (side || fabsf(hd) < .6f) ? "T-BONED " + a_(o.kind)
              : nose                              ? "REAR-ENDED " + a_(o.kind)
              : tail                              ? "REAR-ENDED"
                                                  : "HIT BY " + a_(o.kind);
        } else
          n = nose ? "HARD STOP" : tail ? "BACKED INTO IT" : "SIDE ON";
        float w = .30f + .62f * sat((e.mag - 7) / 20) + (cop ? .2f : 0) + (nhit > 2 ? .1f : 0);
        if (Beat *q = lastOf(BT_HIT, t - 90)) {
          if (e.mag > q->mag * 1.25f) {
            q->t = q->a = t;
            q->mag = e.mag;
            q->p = e.p;
            q->with = with;
            q->b = t + 150;
            now.title = n;
          }
          last = t;
          now.worth = std::max(now.worth, w);
          if (nhit > 2) now.title = n;
          continue;
        }
        if (e.mag < 9) continue;
        beat({BT_HIT, t, t, t + 150, e.mag, e.p, mine ? -1 : e.who, with}, w, n, "", mine);
      } else if (e.type == EV_EXPLODE && (e.by == DR_PLAYER || len(e.p - hero.p) < 45))
        beat({BT_BOOM, t, t, t + 170, 30, e.p, e.who, -1}, .85f + (e.by == DR_PLAYER ? .15f : 0),
             e.who == me                                     ? "BLOWN UP"
             : e.who >= 0 && cars.v[e.who].kind == VK_POLICE ? "TAKEDOWN"
                                                             : "KABOOM");
      else if (e.type == EV_WRECKED && e.who >= 0 && e.by == DR_PLAYER && cars.v[e.who].kind == VK_POLICE && !lastOf(BT_BOOM, t - 5))
        beat({BT_HIT, t, t, t + 150, 20, e.p, e.who, -1}, .8f, "TAKEDOWN");
      else if (e.type == EV_BAIL && e.by == DR_PLAYER)
        beat({BT_THROWN, t, t, t + 200, 12 + e.mag, e.p, -1, e.who}, .62f + .3f * sat(e.mag / 22), "THROWN OFF", "SLAM", true);
      else if (e.type == EV_SPLASH && e.who >= 0 && (e.who == me || (hitT < 4 && e.by == DR_PLAYER)) && e.mag > 4 && !lastOf(BT_SPLASH, t - 240)) {
        if (air.on && air.land < 0 && air.veh == e.who && t - air.t0 > 80)
          beat({BT_LEAP, air.t0, std::max(air.t0 + 36, std::min(air.topT, t - 40)), t, 18, air.p0, -1, -1}, .6f,
               fmt("%.0f m JUMP", len(flat(e.p - air.p0))));  // off a pier: the flight belongs to it
        beat({BT_SPLASH, t, t, t + 200, 10 + e.mag, e.p, len(e.p - hero.p) < 7 ? -1 : e.who, -1}, .7f, "INTO THE WATER", "", true);
      } else if (e.type == EV_PED_HIT && (e.who == PED_HERO || e.who == -2) && e.mag > 4 && !lastOf(BT_THROWN, t - 120)) {
        int w = cars.nearest(e.p, 3);
        beat({BT_THROWN, t, t, t + 200, 10 + e.mag, e.p, -1, w}, .6f + .3f * sat(e.mag / 20), w >= 0 ? "HIT BY " + a_(cars.v[w].kind) : "RUN OVER", "SLAM",
             true);
      }
    }
    if (mode == PM_CAR && hero.mode == PM_RAGDOLL && !lastOf(BT_BOOM, t - 5)) {
      const char *n = "THROUGH THE WINDSHIELD";
      for (auto *l : {&gEvents.last, &gEvents.now})
        for (auto &e : *l)
          if (e.type == EV_EXIT && e.by == DR_PLAYER)
            n = "JUMPED OUT";
          else if (e.type == EV_JACK && e.by > 0)
            n = "DRAGGED OUT";
      beat({BT_THROWN, t, t, t + 200, 28, hero.p, -1, -1}, n[0] == 'T' ? .95f : .7f, n, "SLAM", true);
    }
  }
  // Jumps, spins and rolls of a car, and long flights on a motorcycle. A car that lies on its roof or side has landed too.
  void flight(float dt) {
    const long t = recd.count - 1;
    const int id = hero.riding() ? hero.veh : -1;
    if (id < 0 || cars.v[id].s().cls == VC_BICYCLE) {
      air = Air();
      return;
    }
    if (air.veh >= 0 && air.veh != id) air = Air();
    const Vehicle &c = cars.v[id];
    int wheels = 0;
    for (bool w : c.contact) wheels += w;
    const bool car = c.s().cls == VC_CAR;
    bool down = false;
    if (car && !wheels && c.up().y < .35f) {
      vec3 g = c.cg(), h = c.s().half;
      down = g.y - W.ground(g.x, g.z, g.y).y < fabsf(c.up().y) * h.y + fabsf(c.right().y) * h.z + fabsf(c.fwd().y) * h.x + .15f;
    }
    const bool off = car ? wheels == 0 && !down : !(recd.now.flags & SNF_GROUND) && c.contact[0] + c.contact[2] == 0;
    if (!air.on) {
      if (off) {
        if (air.off == 0) {
          air.t0 = t;
          air.p0 = c.p;
          air.top = c.p.y;
          air.y0 = W.ground(c.p.x, c.p.z, c.p.y + .3f).y;
          air.roll = air.flip = air.turn = 0;
          air.topT = t;
          air.veh = id;
        }
        air.off += dt;
      } else
        air.off = 0;
      if (air.off > .14f && len(c.v) > 5) {
        air.on = true;
        air.land = -1;
        air.down = 0;
        air.hurt = hitT < .3f;
      } else if (!off)
        return;
    }
    if (air.land < 0) {
      air.roll += dot(c.w, c.fwd()) * dt;
      air.flip += dot(c.w, c.right()) * dt;
      air.turn += dot(c.w, c.up()) * dt;
      if (c.p.y > air.top) {
        air.top = c.p.y;
        air.topT = t;
      }
      if (off) {
        air.down = 0;
        return;
      }
      air.down += dt;
      if (air.down < .05f) return;
      air.land = t;
      air.down = 0;
      air.hurt = hitT < .1f;
      return;
    }
    air.down += dt;
    if (air.down < .7f && off && air.down > .1f) {
      air.land = -1;
      air.down = 0;
      return;
    }
    if (air.down < .7f) return;
    const float T = (air.land - air.t0) / 120.f, dist = len(flat(recd.head(air.land).pos - air.p0)), high = air.top - air.p0.y,
                drop = air.p0.y - recd.head(air.land).pos.y;
    const int rolls = (int)((fabsf(air.roll) + 1.2f) / TAU), flips = (int)((fabsf(air.flip) + 1.2f) / TAU), turns = (int)(fabsf(air.turn) / PI + .15f);
    const bool good = c.up().y > .6f && !air.hurt && hitT > .5f && !c.wrecked && !hero.dead;
    const float up = c.up().y;
    const long t0 = air.t0, topT = air.topT, land = air.land;
    const vec3 p0 = air.p0;
    air = Air();
    if (T < .55f || dist < 7) return;
    float S = dist * 2 + std::max(high, drop * .5f) * 12 + rolls * 160 + flips * 220 + turns * 60 + T * 35 - 60;
    if (T < .75f && dist < 15 && !rolls && !flips) return;
    std::string d = fmt("%.0f ft", dist * 3.28f);
    if (high > 1.5f)
      d += fmt(", %.0f ft up", high * 3.28f);
    else if (drop > 3)
      d += fmt(", %.0f ft down", drop * 3.28f);
    if (rolls) d += rolls > 1 ? fmt(", %d rolls", rolls) : ", barrel roll";
    if (flips) d += flips > 1 ? fmt(", %d flips", flips) : ", flip";
    if (turns) d += fmt(", %d turn", turns * 180);
    const char *n = S > 620 ? "LEGENDARY STUNT" : S > 330 ? "INSANE STUNT" : S > 170 ? "HUGE AIR" : "BIG AIR";
    std::string name = rolls ? "BARREL ROLL" : flips ? "CAR FLIP" : fmt("%.0f FT JUMP", dist * 3.28f);
    if (!good) name = !rolls && !flips && up < 0 ? "LANDED ON THE ROOF" : name + " GONE WRONG";
    long cash = good && car ? (long)(S / 2) * 5 : 0;
    if (S > 60) {
      if (good && car) {
        pay(cash, n, d);
        style(name, S * 5);
        gEvents.push(EV_AIR, c.p, T, id, 0);
      }
      beat({BT_LEAP, t0,
            (T > .5f ? clampf((float)topT, t0 + T * 30, t0 + T * 84) : (t0 + land) / 2) > 0 ? (long)clampf((float)topT, t0 + T * 30, t0 + T * 84) : t0, land,
            14 + S / 30, p0, -1, -1},
           .34f + .55f * sat(S / 420), name, cash ? "+" + money(cash) : "", !good);
    }
  }
  void drift(float dt) {
    const long t = recd.count - 1;
    bool on = false;
    float ang = 0, sp = 0;
    if (hero.mode == PM_CAR) {
      const Vehicle &c = cars.v[hero.veh];
      vec3 v = flat(c.v);
      sp = len(v);
      ang = sp > 7 ? fabsf(wrapPi(atan2f(v.z, v.x) - c.yaw())) : 0;
      on = ang > .30f && sp > 7.5f && c.up().y > .8f && c.contact[2] + c.contact[3] + c.contact[0] + c.contact[1] >= 2;
      if (slide.on) slide.turn += dot(c.w, c.up()) * dt;
    } else
      slide.on = false;
    if (on) {
      if (!slide.on) slide = Slide(), slide.on = true, slide.t0 = t;
      slide.rest = 0;
      slide.dist += sp * dt;
      if (ang > slide.ang && ang < 1.9f) slide.ang = ang, slide.best = t;
      return;
    }
    if (!slide.on || (slide.rest += dt) < .40f) return;
    Slide q = slide;
    slide = Slide();
    if (q.dist < 20 || hitT < 1) return;
    int spins = (int)(fabsf(q.turn) / TAU + .2f);
    std::string n = spins ? fmt("%d SPIN", spins * 360) : fmt("%.0f FT DRIFT", q.dist * 3.28f);
    style(n, q.dist * 5 * (.7f + q.ang) + spins * 250);
    long b = t - 48, mid = std::max(q.t0 + 30, std::min(q.best, b - 30)), a = std::max(q.t0, mid - 190);
    beat({BT_SLIDE, a, mid, std::min(b, mid + 190), 6 + q.dist * .1f, hero.p, -1, -1}, .30f + .35f * sat(q.dist / 90) + .15f * spins, n);
  }
  void near(float dt) {
    const long t = recd.count - 1;
    missT += dt;
    if (missT > 4) misses = 0;
    if (!hero.riding()) return;
    const Vehicle &c = cars.v[hero.veh];
    const float sp = len(c.v);
    for (Vehicle &o : cars.v) {
      Pass &q = pass[o.id];
      if (!o.on || o.id == c.id || o.gen != q.gen) {
        q = Pass();
        q.gen = o.gen;
        if (!o.on || o.id == c.id) continue;
      }
      vec3 d = o.p - c.p;
      float R = c.s().half.x + o.s().half.x + 2;
      if (dot(d, d) > R * R || fabsf(d.y) > 2) {
        q.on = false;
        q.gap = 9;
        continue;
      }
      float g = gapOf(c, o), rel = len(c.v - o.v);
      if (g < .75f && sp > 13 && rel > 11 && len(o.v) > 2) {
        if (!q.on) q.on = true, q.gap = 9;
        if (g < q.gap) q.gap = g, q.t = t, q.rel = rel, q.face = dot(c.v, o.v) < -30;
      }
      if (!q.on || (g < q.gap + .35f && g < 1)) continue;
      q.on = false;
      if (q.gap < .03f || hitT < .8f || o.hitT < .8f) continue;
      misses++;
      missT = 0;
      const char *n = q.face ? "HEAD-ON MISS" : q.gap < .3f ? "PAINT SCRAPER" : "NEAR MISS";
      style(n, (q.gap < .3f ? 120.f : 70.f) * (q.face ? 2 : 1));
      gEvents.push(EV_NEARMISS, hero.p, q.gap, o.id, 0);
      float w = .22f + .10f * std::min(4, misses) + (q.face ? .16f : 0) + (q.gap < .3f ? .06f : 0);
      beat({BT_MISS, q.t, q.t, q.t + 60, 5 + q.rel * .2f, o.p, -1, o.id}, w, misses > 2 ? fmt("%d NEAR MISSES", misses) : n);
    }
  }
  // Falls on his own two feet, or without them.
  void drop() {
    const long t = recd.count - 1;
    if (hero.mode != PM_FOOT && hero.mode != PM_RAGDOLL && hero.mode != PM_SWIM) {
      fall.on = false;
      return;
    }
    const float y = hero.p.y, vy = (y - fall.y) * 120;
    fall.y = y;
    if (fabsf(vy) > 90 && !(fall.on && vy > 0)) {
      fall.on = false;
      return;
    }
    if (!fall.on) {
      if (vy < -2.5f) fall.on = true, fall.t0 = t - 26, fall.top = y;
      return;
    }
    if (vy < -2.5f && hero.mode != PM_SWIM) return;
    fall.on = false;
    float h = fall.top - y;
    if (h < 4.5f || t - fall.t0 < 50) return;
    bool wet = hero.mode == PM_SWIM;
    std::string n = wet ? fmt("%.0f FT HIGH DIVE", h * 3.28f) : fmt("%.0f FT FALL", h * 3.28f);
    long cash = wet && h > 6 ? (long)h * 5 : 0;
    if (cash) pay(cash, "HIGH DIVE", fmt("%.0f ft", h * 3.28f));
    if (wet || !lastOf(BT_THROWN, t - 40))
      beat({BT_FALL, fall.t0, t - 1, t, 8 + h, hero.p, -1, -1}, .45f + .4f * sat(h / 25), n, cash ? "+" + money(cash) : "", !wet && hero.mode == PM_RAGDOLL);
  }
  void tricks() {  // lines on the board and on bikes are scored elsewhere
    const TrickRec &r = sk8.last;
    if (!r.valid || (r.t1 == seenRec.t1 && r.t0 == seenRec.t0 && r.pts == seenRec.pts)) return;
    bool same = r.t0 == seenRec.t0 && !kept.empty() && kept.back().trick;
    seenRec = r;
    if (r.bail && hero.mode != PM_BOARD) return;
    Moment m;
    m.trick = true;
    m.rec = r;
    m.title = r.title;
    m.bad = r.bail;
    m.t1 = r.t1;
    m.worth = r.bail ? .55f : clampf(.30f + r.pts / 4000.f, .30f, 1);
    m.id = same ? kept.back().id : ++ids;
    if (same)
      kept.back() = m;
    else {
      close();
      kept.push_back(m);
      if (kept.size() > 10) kept.pop_front();
    }
  }
  void step(float dt) {
    if (!recd.count) return;
    news(dt);
    flight(dt);
    drift(dt);
    near(dt);
    drop();
    tricks();
    mode = hero.mode;
    const long t = recd.count - 1;
    if (!open)
      for (int i = 0; i < VEH_MAX; i++) health[i] = cars.v[i].on ? cars.v[i].health : 0;
    if (open && now.beat.size()) {
      Beat &q = now.beat.back();
      int id = q.veh >= 0 ? q.veh : hero.riding() ? hero.veh : -1;
      if (q.kind == BT_HIT && id >= 0 && cars.v[id].on) {
        const Vehicle &c = cars.v[id];
        if ((c.up().y < .5f || len(c.w) > 2.2f) && len(c.v) > 1 && t - q.t < 380) {
          q.b = std::max(q.b, t + 60);
          last = t;
          roll += dot(c.w, c.fwd()) * dt;
        }
        int n = (int)((fabsf(roll) + 1) / TAU);
        if (n && now.title.find("ROLL") == std::string::npos) now.title += n > 1 ? fmt(" + ROLLED x%d", n) : " + ROLLOVER", now.worth += .15f;
      }
      if (t - last > 200) close();
    }
    if (open && lastOf(BT_HIT, 0) && (now.tag.empty() || now.tag[0] == '$')) {
      float cost = 0;
      for (auto &c : cars.v)
        if (c.on && health[c.id] > c.health && (c.id == hero.veh || c.driver == DR_PLAYER || c.blame == DR_PLAYER || c.hitT < 6))
          cost += c.s().value * (health[c.id] - c.health) * .8f;
      if (cost > 100) now.tag = money((long)(cost / 50) * 50) + " DAMAGE";
    }
    const Moment *m = best();
    cueT += dt;
    if (m && !m->trick && m->id != seen && m->worth > .42f && t - m->t1 > -60 && t - m->t1 < 400) {
      if (gDash.tipT <= 0 || gDash.tip.empty()) gDash.hint("Z: Replay: " + m->title, 4);
      seen = m->id;
      cueT = 0;
    }
  }
  // The one Z should show: recent and worth it. None when nothing that is still on tape was.
  const Moment *best() const {
    const Moment *b = nullptr;
    float top = 0;
    auto look = [&](const Moment &m) {
      long a = m.trick ? m.rec.t0 : m.beat.empty() ? -1 : m.beat[0].a;
      if (a < recd.oldest() + 40) return;
      float q = m.worth - .045f * (recd.count - m.t1) / 120.f + 1;
      if (q > top) top = q, b = &m;
    };
    for (auto &m : kept) look(m);
    if (open) look(now);
    return b;
  }
  // With nothing special on tape, the last few seconds will do, if he went anywhere.
  Moment ride() {
    Moment m;
    const long b = recd.count - 2, a = std::max(recd.oldest() + 40, b - 780);
    if (b - a < 200 || len(recd.head(b).pos - recd.head(a).pos) < 9) return m;
    m.id = -(int)(b / 240) - 2;
    m.title = hero.riding() ? VEH[cars.v[hero.veh].kind].name : hero.mode == PM_BOARD ? "ROLLING" : "ON FOOT";
    m.tag = "LAST 6 SECONDS";
    m.t1 = b;
    m.beat.push_back({BT_RIDE, a, (a + b) / 2, b, 0, hero.p, -1, -1});
    return m;
  }
};
static Moments moments;
static void stuntWatch(float dt) { moments.step(dt); }
