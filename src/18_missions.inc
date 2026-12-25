// ============================================================================
//  18. MISSIONS
//      Twelve jobs that lead into one another, and the machinery they share:
//      the cast, talking scenes, mission cars, computer rivals and races.
// ============================================================================

enum CastId { C_DEX, C_MINA, C_MURRAY, C_LORRAINE, C_MO, C_VIC, C_CHIP, C_LOTT, C_BEA, C_DOT, C_FAY, C_FARE, C_ROLES };
static const char *CAST_NAME[C_ROLES] = {"DEX", "MINA", "MURRAY", "LORRAINE", "MO", "VIC LAZLO", "CHIP", "PRESTON LOTT", "BEA", "DOT", "FAY", "FARE"};
static Look castLook(int who, uint32_t seed = 0) {
  Rng r(100 + who);
  if (who == C_FARE) {
    Rng q(seed);
    return randomLook(q);
  }
  Look l = citizenLook(r);
  l.bag = l.hold = l.hatT = l.beard = l.wear = 0;
  l.phones = l.open = l.stripes = l.skirt = l.capBack = l.glasses = l.fem = false;
  l.longS = true;
  l.belly = 0;
  l.scale = 1;
  l.shoeT = 1;
  l.sole = rgb(0x1c1a18);
  switch (who) {
    case C_MINA:
      l.fem = true;
      l.skin = rgb(0xb07a54);
      l.topT = 1;
      l.top = rgb(0xe8467c);
      l.pants = rgb(0x2a2c38);
      l.baggy = 1.3f;
      l.hatT = 1;
      l.hat = rgb(0xf5b52a);
      l.hairT = 1;
      l.hair = rgb(0x1a1210);
      l.shoeT = 0;
      l.shoe = rgb(0xf0ece0);
      l.sole = rgb(0xe8e0d0);
      l.scale = .95f;
      l.phones = true;
      break;
    case C_MURRAY:
      l.skin = rgb(0xd8a888);
      l.topT = 2;
      l.top = rgb(0x7a5a34);
      l.top2 = rgb(0xd8d0b8);
      l.open = true;
      l.pants = rgb(0x4a4238);
      l.hatT = 2;
      l.hat = rgb(0xf2b21a);
      l.hairT = 8;
      l.hair = rgb(0xb8b4ac);
      l.beard = 3;
      l.belly = .85f;
      l.shoe = rgb(0x2a1c14);
      l.glasses = true;
      break;
    case C_LORRAINE:
      l.fem = true;
      l.skin = rgb(0xe0b494);
      l.topT = 3;
      l.top = rgb(0x8a2a5a);
      l.pants = rgb(0x1c1a20);
      l.hairT = 5;
      l.hair = rgb(0xc8482a);
      l.shoe = rgb(0x18141a);
      l.wear = WR_SCARF;
      l.trim = rgb(0xe8c84a);
      l.glasses = true;
      l.scale = 1.02f;
      break;
    case C_MO:
      l.skin = rgb(0x6a4430);
      l.topT = 6;
      l.top = rgb(0x1a9a8a);
      l.trim = rgb(0xf0f0e8);
      l.pants = rgb(0x2a3a4a);
      l.hairT = 7;
      l.hair = rgb(0x120e0c);
      l.shoeT = 0;
      l.shoe = rgb(0xd8d8d0);
      l.bag = 4;
      l.bagC = rgb(0xe86a1a);
      l.wear = WR_SHORTS | WR_POUCH;
      break;
    case C_VIC:
      l.skin = rgb(0xdcb090);
      l.topT = 3;
      l.top = rgb(0xc8b080);
      l.pants = rgb(0x2c2826);
      l.hatT = 4;
      l.hat = rgb(0x3a2c24);
      l.hairT = 4;
      l.hair = rgb(0xd0ccc4);
      l.beard = 2;
      l.wear = WR_SCARF | WR_CAMERA;
      l.trim = rgb(0xa82a2a);
      l.shoe = rgb(0x3a2418);
      l.glasses = true;
      break;
    case C_CHIP:
      l.skin = rgb(0xe8bc9c);
      l.topT = 2;
      l.top = rgb(0xf5c518);
      l.pants = rgb(0x26282c);
      l.hatT = 7;
      l.hat = rgb(0xf5c518);
      l.wear = WR_VEST | WR_BELT;
      l.shoeT = 2;
      l.shoe = rgb(0xe8b81a);
      l.beard = 1;
      l.bulk = 1.15f;
      break;
    case C_LOTT:
      l.skin = rgb(0xecc4a8);
      l.topT = 4;
      l.top = rgb(0xe8e2d0);
      l.pants = rgb(0xe8e2d0);
      l.hairT = 8;
      l.hair = rgb(0xe8dcc0);
      l.wear = WR_TIE;
      l.trim = rgb(0xf5c518);
      l.shoe = rgb(0xf4f0e4);
      l.belly = .5f;
      break;
    case C_BEA:
    case C_DOT:
    case C_FAY:
      l.fem = true;
      l.skin = rgb(who == C_DOT ? 0x8a5a3c : 0xe8c4a8);
      l.topT = who == C_FAY ? 2 : 3;
      l.top = rgb(who == C_BEA ? 0x5a7ab8 : who == C_DOT ? 0xb84a6a : 0x6a9a5a);
      l.pants = rgb(0x54504a);
      l.hairT = who == C_DOT ? 9 : 5;
      l.hair = rgb(who == C_FAY ? 0xc8b8e0 : 0xe4e0dc);
      l.glasses = true;
      l.scale = .92f;
      l.wear = WR_SCARF;
      l.trim = rgb(0xf0e0c0);
      l.bag = 2;
      l.bagC = rgb(0xd8b0c0);
      l.shoe = rgb(0x6a4a3a);
      break;
    default:
      break;
  }
  return l;
}

// Somebody with a part to play. He keeps a short diary of where he was, so that replays show him there.
struct CastMember {
  struct Past {
    float t;
    vec3 p;
    float yaw, sp, ph;
  };
  bool on = false, vanish = false;
  int who = 0;
  Look look;
  vec3 p, to, home;
  float yaw = 0, face = 0, sp = 0, ph = 0, pace = 1.7f, stuck = 0;
  std::vector<Past> past;
  int tick = 0;
  void put(int w, vec3 at, float y, uint32_t seed = 0) {
    *this = CastMember();
    on = true;
    who = w;
    look = castLook(w, seed);
    p = to = home = onLand(at);
    yaw = face = y;
  }
  void walk(vec3 q, float v = 1.7f, bool gone = false) {
    to = q;
    pace = v;
    vanish = gone;
    stuck = 0;
  }
  bool there() const { return len(flat(to - p)) < .5f; }
  void step(float dt) {
    if (!on) return;
    vec3 w = flat(to - p);
    float d = len(w), want = d > .35f ? pace : 0;
    for (auto &c : cars.v)
      if (c.on && c.mode == VM_SIM && len2(c.p - p) < 64) {
        vec3 l = c.local(p + vec3{0, .8f, 0});
        float s = c.speed();
        if (fabsf(l.z) < c.s().half.z + .7f && l.x * sgn(s) > 0 && fabsf(l.x) < c.s().half.x + .8f + fabsf(s) * .8f && fabsf(s) > 2) {
          w = c.right() * (l.z >= 0 ? 1.f : -1.f);
          want = 4.5f;
          d = 9;
          if (tick % 90 == 0) snd.play(SX_SHOUT, .5f, 0, look.fem ? 1.6f : 1);
        }
      }  // out of the way of cars
    sp = damp(sp, want, 8, dt);
    if (d > .35f) {
      vec3 dir = norm(w), was = p, n;
      face = atan2f(dir.z, dir.x);
      p += dir * (std::min(sp, d * 4) * dt);
      W.collide(p, .27f, .42f, 1.6f, n);
      p.y = W.ground(p.x, p.z, p.y + .45f).y;
      if (len(p - was) < sp * dt * .3f) {
        if ((stuck += dt) > 1.2f) {
          p += vec3{-dir.z, 0, dir.x} * (dt * 2);
        }
        if (stuck > 5) p = onLand(to + vec3{0, .5f, 0});
      }
    } else if (vanish)
      on = false;
    yaw = lerpAng(yaw, face, 1 - expf(-9 * dt));
    ph += sp * dt * TAU / strideOf(std::max(.5f, sp));
    if (tick++ % 6 == 0) {
      if (past.size() > 600) past.erase(past.begin(), past.begin() + 200);
      past.push_back({gTime, p, yaw, sp, ph});
    }
  }
  void draw(MB &b, const Snap &s, const View &v, bool talking) const {
    NpcS n;
    n.id = (int16_t)(900 + who);
    n.p = p;
    n.yaw = yaw;
    n.phase = ph;
    n.speed = sp;
    if (replay.on) {
      if (past.empty() || s.t < past[0].t) return;
      for (size_t i = past.size(); i-- > 0;)
        if (past[i].t <= s.t) {
          const Past &a = past[i], &c = past[std::min(i + 1, past.size() - 1)];
          float k = c.t > a.t ? sat((s.t - a.t) / (c.t - a.t)) : 0;
          n.p = lerp(a.p, c.p, k);
          n.yaw = lerpAng(a.yaw, c.yaw, k);
          n.phase = lerp(a.ph, c.ph, k);
          n.speed = a.sp;
          break;
        }
    } else if (!on)
      return;
    float d = len(n.p - v.eye);
    if (d > 150) return;
    n.talk = talking ? 1.f : 0;
    const Skel sk = npcSkel(n, look, s);
    drawPerson(b, sk, look, lodFor(d));
    fx.feet(sk, d);
  }
};

// Somebody at the wheel of a mission car. Far from the player, where the streets are not loaded, the car glides along its route instead of being simulated, and
// one that is stuck out of sight gets free the same way.
struct Driver {
  Pilot ai;
  std::vector<vec3> way;
  size_t k = 0;
  bool ghost = false;
  float v = 0, ghostT = 0, still = 0;
  int tick = 0;
  bool land = true;
  static bool loaded(vec3 p) {
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(p) <= 0) return true;
    return false;
  }
  void drive(Vehicle &c, vec3 goal, vec3 goalV, float top, bool rude, float dt) {
    if (c.wrecked) {
      c.in = VehCtl();
      return;
    }
    float d = len(c.p - hero.p);
    if (tick++ % 20 == 0) land = loaded(c.p) && loaded(c.p + c.fwd() * 12);
    if (c.health < .15f) c.health = .15f;
    if (!ghost) {
      if (c.mode != VM_SIM) c.mode = VM_SIM;
      c.engine = true;
      c.in = ai.drive(c, goal, goalV, top, rude, dt);
      still = fabsf(c.speed()) < 1.2f && top > 3 ? still + dt : 0;
      bool flipped = c.up().y < .3f;
      if (d > 175 || !land || (still > 5 && d > 40) || (flipped && d > 30 && still > 2)) {
        ghost = true;
        ghostT = still > 2 ? 2.5f : 0;
        way = gMap.route(c.p, goal, c.fwd());
        k = 0;
        v = std::max(6.f, std::min(top, len(c.v)));
        still = 0;
      }
      return;
    }
    ghostT -= dt;
    c.mode = VM_PARKED;
    c.in = VehCtl();
    if (way.size() < 2 || k + 1 >= way.size()) {
      if (len(flat(goal - c.p)) > 25 && tick % 60 == 0) {
        way = gMap.route(c.p, goal, c.fwd());
        k = 0;
      }
      if (way.size() < 2) {
        ghost = false;
        return;
      }
    }
    v = damp(v, std::min(top, 17.f) * .85f, 1, dt);
    float go_ = v * dt;
    while (k + 1 < way.size()) {
      vec3 e = way[k + 1] - c.p;
      float L = len(e);
      if (L > go_) {
        c.p += e * (go_ / L);
        c.q = qlerp(c.q, qbasis(norm(e), {0, 1, 0}), 1 - expf(-8 * dt));
        c.v = norm(e) * v;
        break;
      }
      c.p = way[k + 1];
      go_ -= L;
      k++;
    }
    c.w = {0, 0, 0};
    if (tick % 20 == 0 && d < 160 && ghostT <= 0 && land) {
      bool room = true;
      for (auto &o : cars.v)
        if (o.on && o.id != c.id && len(o.p - c.p) < 5.5f) room = false;
      if (room) {
        ghost = false;
        c.p.y = W.ground(c.p.x, c.p.z, c.p.y + 1).y + .05f;
        c.mode = VM_SIM;
        ai.reset();
      }
    }
    if (tick % 400 == 0) {
      way = gMap.route(c.p, goal, c.fwd());
      k = 0;
    }
  }
};

struct Race {
  struct Foe {
    int slot, at = 1, place = 0;
    float top;
    Driver d;
    bool in = false;
  };
  std::vector<vec3> gate;
  std::vector<Foe> foe;
  int at = 1, laps = 1, home = 0, place = 1;
  float t = 0, count = 3.6f, R = 10, liftT = 8;
  bool over = false;
  struct Mark {
    vec3 p, d;
    int at;
  };
  std::vector<Mark> trail;  // where the player drove, every eight meters, and the gate he was heading for
  vec3 g(int i) const { return gate[i % gate.size()]; }
  int last() const { return laps > 1 ? (int)gate.size() * laps : (int)gate.size() - 1; }
  float along(int i, vec3 p) const { return i * 1000.f - std::min(999.f, len(flat(g(i) - p))); }  // how far somebody is who makes for gate i
};

struct Def {
  const char *name;
  int who;
  vec3 at;
  float yaw;
  int need[3];
  long pay;
  bool phone;
  const char *call;
};
// ---- the jobs: who gives them, where he stands, what must be done before ----
static const Def DEF[] = {
    {"BLOCK PARTY", C_MINA, {-38, 1, 8.4f}, -PI / 2, {-1, -1, -1}, 100, true, nullptr},
    {"MURRAY'S BIG YELLOW HEART",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {0, -1, -1},
     400,
     false,
     "Dex, a cabbie named Murray is crying on Tenth Avenue. It is scaring the pigeons. Go see what he wants."},
    {"TENDER LOVING CHROME",
     C_LORRAINE,
     {-78.1f, 1, -27.7f},
     0,
     {1, -1, -1},
     2500,
     true,
     "This is a friend of Murray's. Do not talk. There is a pay phone on Tenth by 48th Street. Be next to it, hon."},
    {"ZOOM ZOOM",
     C_MO,
     {253.5f, 1, 200},
     0,
     {1, -1, -1},
     700,
     false,
     "Yo, Dex? Mo, Zoom Zoom Couriers. Six guys called in sick, and I have four guys. Eighth Avenue and 44th. Bring legs."},
    {"NO PARKING ANY TIME",
     C_MO,
     {429.5f, 1, 126},
     0,
     {3, -1, -1},
     2000,
     false,
     "It's Mo. The Boot Boys clamped my bikes. My BICYCLES, Dex. Meet me in Times Square. We settle this on the road."},
    {"THUNDER AVENUE 3",
     C_VIC,
     {-280.5f, 1, 953.4f},
     0,
     {2, -1, -1},
     3000,
     false,
     "Dex? Vic Lazlo. Director. I saw you drive and I wept. 34th and Eleventh. Bring insurance, or do not mention insurance."},
    {"BUMPER CROP",
     C_LORRAINE,
     {-1646, 41, 161},
     PI,
     {2, -1, -1},
     4000,
     false,
     "Lorraine again, hon. That parking man, Lott, moved in next to my mother in Palisade Heights. Come see. I borrowed a bus."},
    {"THE WEDNESDAY BRIDGE CLUB",
     C_BEA,
     {98.6f, 1, -560},
     PI,
     {6, -1, -1},
     5000,
     false,
     "Hello dear, is this the driver? Three ladies need a lift to the bank and, a little later, very quickly, from it. Ninth and 54th."},
    {"NINE TONS OF QUARTERS",
     C_MURRAY,
     {-77.2f, 1, 20},
     PI,
     {4, 7, -1},
     8000,
     false,
     "Kid, it's Murray. Every quarter from every meter in Manhattan is driving around in ONE van. I need you to sit down before I say the rest."},
    {"CROSSTOWN",
     C_CHIP,
     {1800, 1, -771.6f},
     PI / 2,
     {4, -1, -1},
     5000,
     false,
     "This is Chip. Of the Boot Boys. Rematch. Real cars, First Avenue to the river. Loser writes the other guy's tickets."},
    {"WATER LANDING",
     C_VIC,
     {-480, 1, 21.6f},
     -PI / 2,
     {5, -1, -1},
     6000,
     false,
     "Vic here. The studio wants a bigger ending. I have a sports car, an aircraft carrier, and a permit for a picnic. Pier 86."},
    {"THE LOT",
     C_MINA,
     {-38, 1, 8.4f},
     -PI / 2,
     {8, 9, 10},
     25000,
     false,
     "Dex, it's Mina. Lott has papers. Bulldozers on Monday: our block is a nine-floor garage. Everyone is here. Come home."},
};
static const int DEF_N = sizeof DEF / sizeof *DEF;
// Places the jobs use.
static const vec3 AT_POUND{-184, 1, 121}, AT_MURRAY{-82.6f, 1, 26}, AT_GT{301, 1, -299.3f}, AT_COINS{-174.5f, 1, 124}, AT_OFFICE{1131, 1, -90},
    AT_BINGO{-101.5f, 1, -300}, AT_LIMO{136, 1, 117}, AT_BUS{-1651, 41, 172}, DECK_END{-698, 19, 46}, AT_TURN{-1560, 41, -440}, AT_CLIFF{-1384, 44, -440},
    AT_RIVER{-1250, 3, -440};
static const vec3 DROPS[] = {{626.5f, 1, 40}, {781.5f, 1, -114}, {978.4f, 1, -118}, {1157, 1, -566}, {870, 1, -771}};
static const float DROP_T[] = {145, 110, 85, 150, 135};
// What Murray sells, one thing at a time. It waits at the barricade outside home, and there is another one whenever he comes back without it.
static const struct {
  int kind;
  long price;
  unsigned col;
  const char *line;
} STOCK[] = {
    {VK_SPORTBIKE, 3000, 0x1c5ad8, "Never raced. It says so on the trophy. It's outside your place."},
    {VK_MUSCLE, 7000, 0xe8641a, "It gets nine miles to the gallon. Downhill. It's outside your place."},
    {VK_SPORT, 14000, 0x17181c, "Black, quiet, and the radio only plays the police. It's outside your place."},
    {VK_BUS, 40000, 0xf5b52a, "A bus. You bought a BUS. Kid, I have never been so proud. It's outside your place."},
};
static const int STOCK_N = sizeof STOCK / sizeof *STOCK;
static const vec3 FLEET[] = {{-1676, 41, 128}, {-1692, 41, 128}, {-1708, 41, 128}, {-1676, 41, 157}, {-1692, 41, 157}, {-1716, 41, 143}};
static const std::vector<vec3> RUN_BIKES = {{440, 1, 166},    {440, 1, 330},     {352, 1, 375},     {0, 1, 375},       {-350, 1, 375},
                                            {-434, 1, 260},   {-434, 1, -38},    {-434, 1, -330},   {-499, 22, -600},  {-640, 36, -766},
                                            {-960, 44, -766}, {-1290, 43, -766}, {-1385, 41, -766}, {-1425, 41, -690}, {-1425, 41, -590}};
static const std::vector<vec3> RUN_CARS = {{1804, 1, -763}, {1584, 1, -765}, {1232, 1, -765}, {880, 1, -765}, {792, 1, -646}, {792, 1, -266}, {792, 1, 38},
                                           {792, 1, 330},   {704, 1, 375},   {352, 1, 375},   {0, 1, 375},    {-350, 1, 375}, {-434, 1, 260}, {-434, 1, 86}};

// ---- job tuning and mission values ----
static const vec3 JOB_YELLOW = rgb(0xf5c518), JOB_BOOT = rgb(0xe0b010), JOB_DORIS = rgb(0xf2b21a), JOB_VESPER = rgb(0xd8201a);

enum MissionCapRule { CAP_NORMAL, CAP_STAGE_2, CAP_INTRO_15S, CAP_STAGE_5_NO_NUM2, CAP_STAGE_3_NUM4, CAP_FINAL };
struct MissionTune {
  float cap, grip, ease, nurse, easeDropBelowX;
  MissionCapRule capRule;
};
// How many stars a job may cost, how firmly they hold on to him, how much traffic stays, how much damage is repaired, and where traffic thins out.
static const MissionTune MISSION_TUNE[DEF_N] = {
    {0, 1, 1, .45f, -1e30f, CAP_NORMAL},         {1, 6, .45f, .45f, -1e30f, CAP_STAGE_2},      {1, 5, .5f, .45f, -1e30f, CAP_INTRO_15S},
    {0, 1, .45f, .45f, -1e30f, CAP_NORMAL},      {0, 1, .4f, .3f, -300.f, CAP_NORMAL},         {0, 1, 1, .45f, -1e30f, CAP_NORMAL},
    {1, 3, 1, .45f, -1e30f, CAP_NORMAL},         {2, 6, .45f, .45f, -1e30f, CAP_STAGE_5_NO_NUM2}, {2, 6, .4f, .45f, -1e30f, CAP_STAGE_3_NUM4},
    {0, 1, .35f, .3f, -60.f, CAP_NORMAL},        {0, 1, 1, .45f, -1e30f, CAP_NORMAL},          {4, 5, .45f, .18f, -1e30f, CAP_FINAL},
};
static float missionCap(const MissionTune &t, int m, int st, float time, const float *num) {
  switch (t.capRule) {
    case CAP_STAGE_2: return m == 1 && st != 2 ? 0.f : t.cap;
    case CAP_INTRO_15S: return m == 2 && (st < 2 || (st == 2 && time < 15.f)) ? 0.f : t.cap;
    case CAP_STAGE_5_NO_NUM2: return m == 7 && (st < 5 || num[2] > 0) ? 0.f : t.cap;
    case CAP_STAGE_3_NUM4: return m == 8 && (st < 3 || num[4] > 1) ? 0.f : t.cap;
    case CAP_FINAL: return m == 11 && (st < 2 || (st == 2 && num[5] == 0) || (st == 4 && num[2] > 0)) ? 0.f : t.cap;
    case CAP_NORMAL:
    default: return t.cap;
  }
}
// 0. BLOCK PARTY
static const struct {
  float roam;
  vec3 rail;
  float railR;
  int score;
} JOB0 = {170.f, {-23.5f, 1, 1.2f}, 1.2f, 800};
static const char *JOB0_FLIPS[] = {"flip", "Flip", "hove", "mpossible"};
// 1. MURRAY'S BIG YELLOW HEART
static const vec3 JOB1_GUARD_OFFSET{3.4f, 0, 5.5f};
// 2. TENDER LOVING CHROME
static const long JOB2_SCRATCH_RATE = 1500, JOB2_MIN_CUT = 40;
// 3. ZOOM ZOOM
static const int DROP_N = sizeof DROPS / sizeof *DROPS;
static const char *DROP_WHO[DROP_N] = {"To Sixth Avenue: a man who sues pigeons", "To Fifth Avenue: a firm of eleven brothers",
                                        "To Madison Avenue: people who sell weather", "To Park Avenue: somebody's fourth divorce",
                                        "To 57th Street: this envelope is ticking. It is a watch. Probably"};
static const float DROP_R = 4.2f, DROP_TIME_CAP = 40.f, DROP_WARNING = 10.f, DROP_TIP = 10.f;
// 4. NO PARKING ANY TIME
static const unsigned JOB4_GRID_COL[4] = {0x1a4fd8, 0xf5c518, 0xf5c518, 0xf5c518};
static const float JOB4_GRID_X[4] = {4.6f, 1.6f, -1.4f, -4.4f}, JOB4_FOE_TOP = 23.f, JOB4_REGATE_T = 14.f, JOB4_BRIDGE_X = -440.f;
// 5. THUNDER AVENUE 3
static const vec3 JOB5_BIKE_POS{-279, 1, 961}, JOB5_RAMP_GOAL{-300, 2, 961}, JOB5_RETRY_POS{-277, 1, 963};
static const float JOB5_BIKE_YAW = PI, JOB5_LANDING_X = -383.f, JOB5_TAKE_Y = 6.f;
static const int JOB5_MAX_TAKES = 5;
static const char *JOB5_CUTS[] = {"CUT! Beautiful fall. Wrong movie. Again!", "CUT! The sky was in focus and you were not in it!",
                                  "CUT! My mother jumps further, and she's in Boca!", "CUT! Last reel, Dex. LAST reel!"};
// 6. BUMPER CROP
static const int JOB6_FLEET_KIND[] = {VK_VAN, VK_TRUCK, VK_VAN, VK_SEDAN, VK_VAN, VK_SEDAN};
static const int JOB6_N = sizeof FLEET / sizeof *FLEET;
static const float JOB6_WAIT = 60.f, JOB6_TIME = 150.f, JOB6_BONUS = 10.f;
static const char *JOB6_QUIPS[] = {"\"MY VAN!\" You heard that? That was a man who never paid a meter.", "That's two! Oh, I wish I had popcorn.",
                                   "Three! They're moving! Don't let them get to a parking space!",
                                   "Four! My mother is waving from the window. Wave back, hon.", "One left. Make it count. Make it ACCORDION."};
// 7. THE WEDNESDAY BRIDGE CLUB
static const vec3 JOB7_CAR_POS{87, 1, -548}, JOB7_DOOR_OFFSET{4.4f, .2f, 0};
static const vec3 JOB7_CAR_COL = rgb(0xc8b89a);
static const float JOB7_CAR_YAW = PI / 2;
static const int JOB7_SEATS = 4;
// 8. NINE TONS OF QUARTERS
static const std::vector<vec3> JOB8_LOOP = {{264, 1, 380}, {264, 1, 0}, {264, 1, -380}, {440, 1, -456}, {440, 1, 0}, {440, 1, 456}, {264, 1, 456}};
static const vec3 JOB8_VAN_POS{268, CURB, 330};
static const vec3 JOB8_VAN_COL = rgb(0x8a9298);
// 9. CROSSTOWN
static const int JOB9_GRID_KIND[4] = {VK_SPORT, VK_MUSCLE, VK_SPORT, VK_MUSCLE};
static const unsigned JOB9_GRID_COL[4] = {0x1a4fd8, 0xf5c518, 0xe8b81a, 0xf5a818};
static const vec3 JOB9_GRID_OFF[4] = {{0, 0, 1.2f}, {0, 0, -3.f}, {7, 0, 1.2f}, {7, 0, -3.f}};
static const float JOB9_FOE_TOP = 21.f;
// 10. WATER LANDING
static const vec3 JOB10_CAR_POS{-484, 1, 17}, JOB10_RAMP_GOAL{-606, 14, 17}, JOB10_DECK_GOAL{-604, 16, 34}, JOB10_RETRY_POS{-625, 15.3f, 44};
static const vec3 JOB10_CAR_COL = rgb(0xf0641a);
static const float JOB10_CAR_YAW = PI;
// 11. THE LOT
static const struct {
  int who;
  vec3 offset;
  float yaw;
} JOB11_CAST[] = {{C_MINA, {0, 0, 0}, -PI / 2},      {C_MURRAY, {1.4f, 0, .5f}, -PI / 2}, {C_MO, {-1.4f, 0, .4f}, -PI / 2},
                  {C_BEA, {2.7f, 0, 1}, -PI / 2},     {C_LORRAINE, {-2.8f, 0, 1}, -PI / 2}, {C_VIC, {4, 0, .6f}, -PI / 2},
                  {C_CHIP, {-4.1f, 0, .8f}, -PI / 2}};
static const int JOB11_CAST_N = sizeof JOB11_CAST / sizeof *JOB11_CAST;
static const vec3 JOB11_TANK{-900, 46, -764}, JOB11_WALL[] = {{-640, 46, -769}, {-643, 46, -763}, {-1180, 46, -769}, {-1184, 46, -758}};
static const int JOB11_WALL_N = sizeof JOB11_WALL / sizeof *JOB11_WALL;

struct Missions {
  enum { TAXI = 20, VIGIL, STREET, CROSS, TRICKS };
  int cur = -1, st = 0;
  float t = 0, total = 0;
  bool fresh = false, enter = false;
  uint32_t done = 0;
  int failed = -1;
  float failT = 0, restT = 0;
  bool story = false;
  int calls = 0;
  struct Slot {
    int i = -1;
    uint32_t gen = 0;
  };
  Slot car[12];
  CastMember act[8];
  Race race;
  Driver drv[8];
  float num[8] = {}, nurseHp = 0, tipT = 0, stuckT = 0;
  int nurseV = -1, pull = -1;
  std::vector<int> goons;
  vec3 mark[4];
  int cnt = 0;
  Rng r{2002};
  // a talking scene: the player stands still, the camera cuts between the speakers
  struct Beat {
    int who;
    const char *text;
  };
  std::vector<Beat> scene;
  size_t beat = 0;
  float beatT = 0, beatD = 0;
  int with = 0;
  std::function<void()> after;
  bool own = false, rerun = false, face = false;  // rerun: a second try, which skips the opening scene. face: the camera is about to turn to the next goal
  struct Call {
    float t;
    int who;
    const char *text;
  };
  std::vector<Call> call;
  float ring = 0;
  Look dex;

  void init() { places.init(); }
  // ---- what the scripts are written with ----
  void next(int s = -1) {
    st = s < 0 ? st + 1 : s;
    t = 0;
    enter = true;
  }
  void say(int who, const char *s) { gDash.talk(CAST_NAME[who], s); }
  void phone(int who, const char *s, float in = 0) { call.push_back({in, who, s}); }
  void task(const std::string &s) { gDash.task = s; }
  void goal(vec3 p, const std::string &s, float R = 3, bool light = true) {
    gDash.task = s;
    gDash.goalOn = true;
    gDash.goal = p;
    gDash.blip(p, 0xffd040, BI_GOAL, true);
    if (light) beacons.add(onLand(p), R, 0xffc030);
  }
  static void hint_(const std::string &s, float d = 5) { gDash.hint(s, d); }
  vec3 mine_right() const { return hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].right() : vec3{0, 0, 1}; }
  void noGoal(const std::string &s) {
    gDash.task = s;
    gDash.goalOn = false;
  }
  bool at(vec3 p, float R) const { return near2(p, hero.p, R, 5); }
  bool driving(int kind) const { return hero.riding() && hero.veh >= 0 && cars.v[hero.veh].kind == kind; }
  Vehicle *mine() const { return hero.riding() && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr; }
  Vehicle *veh(int k) const {
    const Slot &s = car[k];
    return s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen ? &cars.v[s.i] : nullptr;
  }
  bool lost(int k) const { return car[k].i >= 0 && !veh(k); }
  bool aboard(int k) const { return hero.riding() && hero.veh >= 0 && veh(k) && hero.veh == car[k].i; }
  // Puts a mission car in its place as soon as the streets there are loaded. Null until then.
  Vehicle *need(int k, int kind, vec3 p, float yaw, vec3 col = {-1, 0, 0}) {
    if (Vehicle *c = veh(k)) return c;
    if (car[k].i >= 0 || len2(flat(p - hero.p)) > 140 * 140 || !Driver::loaded(p)) return nullptr;
    p = onLand(p);
    for (auto &c : cars.v)
      if (c.on && c.id != hero.veh && !c.mission && len(c.p - p) < VEH[kind].half.x + c.s().half.x + .6f) cars.remove(c.id);
    int i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    if (i < 0) {
      int far = -1;
      float fd = 60;
      for (auto &c : cars.v)
        if (c.on && !c.mission && c.id != hero.veh && c.driver != DR_COP) {
          float d = len(c.p - hero.p);
          if (d > fd) {
            fd = d;
            far = c.id;
          }
        }
      cars.remove(far);
      i = cars.spawn(kind, p, yaw, VM_PARKED, col);
    }
    if (i < 0) return nullptr;
    cars.v[i].mission = true;
    car[k] = {i, cars.v[i].gen};
    return &cars.v[i];
  }
  // A car that has to last: it keeps its wheels, and only share f of any damage counts. `last` remembers its health.
  static void tough(Vehicle *c, float f, float &last) {
    if (!c || c->wrecked) return;
    if (last <= 0 || c->health > last) last = c->health;
    c->health = last = last - (last - c->health) * f;
    c->broken &= ~(15u << VP_WHEEL_FL);
    c->loose &= ~(15u << VP_WHEEL_FL);
    for (float &q : c->toe) q = clampf(q, -.05f, .05f);
  }
  // The same for whatever the player drives on a job, so that one bad corner does not cost him the evening.
  void nurse(float f) {
    if (hero.veh != nurseV) {
      nurseV = hero.veh;
      nurseHp = 0;
    }
    tough(mine(), f, nurseHp);
  }
  bool dead(int k) const { return car[k].i >= 0 && (!veh(k) || veh(k)->wrecked || veh(k)->health < .1f); }
  static vec3 nearSpray() {
    vec3 b = SPRAY[0].p;
    for (auto &q : SPRAY)
      if (len2(q.p - hero.p) < len2(b - hero.p)) b = q.p;
    return b;
  }
  // How hard the player ran into mission car k in this tick, m/s. Ramming hurts these more than it hurts the rest of the city.
  float rammed(int k) const {
    float m = 0;
    if (veh(k))
      for (auto &e : gEvents.last)
        if (e.type == EV_CRASH && ((e.who == car[k].i && e.by == DR_PLAYER) || (e.who == hero.veh && len2(flat(e.p - cars.v[car[k].i].p)) < 16)))
          m = std::max(m, e.mag);
    return m;
  }
  void show(int k, unsigned col, int icon, const char *name = nullptr) {
    if (Vehicle *c = veh(k)) gDash.blip(c->p, col, icon, true, name);
  }
  // Mission car k is where he should be: points him back to it when he is not aboard.
  bool atWheel(int k, const char *what) {
    if (Vehicle *c = veh(k)) {
      tipT = c->up().y < .35f && len(c->v) < 1.5f && c->s().cls == VC_CAR ? tipT + DT : 0;
      if (tipT > 3) {
        tipT = 0;
        float w = c->yaw();
        c->p.y = W.ground(c->p.x, c->p.z, c->p.y + 1).y + .2f;
        c->q = qaxis({0, 1, 0}, -w);
        c->v = c->w = {0, 0, 0};
        snd.play(SX_THUD, .6f);
      }
    }  // on its roof nobody could get in: friendly New Yorkers turn it over
    if (aboard(k)) {
      stuckT = 0;
      return true;
    }
    if (Vehicle *c = veh(k)) {
      pull = c->id;
      if (hero.mode == PM_ENTER && (stuckT += DT) > 9) {
        float s;
        int l = gMap.nearest(c->p, &s, {0, 0, 0}, false, 40);
        stuckT = 0;
        if (l >= 0) {
          vec3 d, q = gMap.at(l, s, &d);
          for (auto &o : cars.v)
            if (o.on && !o.mission && o.driver != DR_PLAYER && len2(o.p - q) < 40) cars.remove(o.id);
          c->p = q + vec3{0, .2f, 0};
          c->q = qaxis({0, 1, 0}, -atan2f(d.z, d.x));
          c->v = c->w = {0, 0, 0};
          snd.play(SX_THUD, .5f);
          gDash.hint("Two pigeons and a tourist pull it out onto the road", 3);
        }
      }  // wedged where he cannot climb in
      gDash.task = what;
      gDash.goalOn = true;
      gDash.goal = c->p;
      gDash.blip(c->p, 0x4aa8ff, BI_CAR, true);
      beacons.add(c->p, 1.4f, 0x4aa8ff);
    }
    return false;
  }
  void talk(int slot, std::vector<Beat> b, std::function<void()> then = nullptr) {
    if (rerun && st == 0) {
      then();
      face = true;
      return;
    }
    with = slot;
    scene = std::move(b);
    beat = 0;
    beatT = 0;
    beatD = 0;
    after = std::move(then);
    gDash.line.clear();
    gDash.lineT = 0;
  }
  bool talking() const { return !scene.empty(); }
  // Sees the keys before the player does. True while his hands are tied.
  bool keys(const Input &in) {
    if (awake < 0) awake = 0;
    if (in.hit[K_ACT]) gKeys.act = true;
    if (in.hit[K_T]) gKeys.retry = true;
    if (in.hit[K_OK] || in.hit[K_OLLIE] || in.hit[K_ENTER]) gKeys.ok = true;
    if (talking() || places.busy() || own) return true;
    // F takes the car the job needs, also when something else is parked closer
    if (in.hit[K_ENTER] && player.sinceMode > .2f && reach(pull)) {
      player.beginEnter(pull);
      return true;
    }
    return false;
  }
  bool reach(int i) const {
    if (i < 0 || hero.mode != PM_FOOT) return false;
    const Vehicle &c = cars.v[i];
    vec3 l = c.local(hero.p + vec3{0, .5f, 0}), h = c.s().half;
    return c.on && !c.wrecked && (c.up().y > .35f || c.s().cls != VC_CAR) && len(c.v) < 7 && fabsf(l.x) < h.x + 2 && fabsf(l.z) < h.z + 2 && fabsf(l.y) < 2;
  }  // beside car i, and it can be got into

  // The last good moment of a long job: T goes back to it, in the same car.
  struct Save {
    int m = -1, st = 0, kind = 0, cnt = 0;
    vec3 p, col;
    float yaw = 0, heat = 0, health = 1, num[8] = {};
    int slot = 0;
  } save;
  void keep(int slot = 0) {
    const Vehicle *c = mine();
    if (!c) c = veh(slot);
    if (!c) return;
    save.slot = slot;
    save.health = std::max(.8f, c->health);
    save.m = cur;
    save.st = st;
    save.cnt = cnt;
    save.kind = c->kind;
    save.p = c->p;
    save.col = c->col;
    save.yaw = c->yaw();
    save.heat = hero.heat;
    std::copy(num, num + 8, save.num);
  }
  void resume() {
    st = save.st;
    cnt = save.cnt;
    std::copy(save.num, save.num + 8, num);
    act[0].on = false;
    W.stream(save.p, {0, 0, 0}, true);
    player.toFoot(save.p, save.yaw);
    for (auto &c : cars.v)
      if (c.on && len2(c.p - save.p) < 100) cars.remove(c.id);
    if (Vehicle *c = need(save.slot, save.kind, save.p + vec3{0, .3f, 0}, save.yaw, save.col)) {
      c->health = save.health;
      player.enter(c->id);
    }
    mcam.yaw = cam.yaw = save.yaw;
    hero.heat = save.heat;
  }
  void begin(int m, bool place, bool again = false) {
    if (!place || save.m != m) save.m = -1;
    rerun = again;
    auto go_ = [this, m] {
      cur = m;
      story = true;
      st = 0;
      t = total = 0;
      enter = true;
      cnt = 0;
      failed = -1;
      for (auto &n : num) n = 0;
      for (int i = 1; i < 8; i++) act[i].on = false;
      for (auto &c : car) c = Slot();
      race = Race();
      for (auto &d : drv) d = Driver();
      gDash.clearJob();
      if (DEF[m].phone)
        act[0].on = false;
      else
        act[0].put(DEF[m].who, DEF[m].at, DEF[m].yaw);
    };
    clean();
    if (!place) {
      go_();
      return;
    }
    places.dip([this, m, go_] {
      const Def &d = DEF[m];
      vec3 p = d.at + yawDir(d.yaw) * (d.phone ? .9f : 2.f);
      if (hero.veh >= 0) {
        cars.v[hero.veh].driver = DR_NONE;
        cars.v[hero.veh].in = VehCtl();
      }
      W.stream(p, {0, 0, 0}, true);
      if (m == 0) {
        hero.p = {-33, 0, -1};
        hero.yaw = 0;
        player.toFoot(hero.p, 0);
        player.toBoard();
        sk8.respawn(hero.p, 0);
      } else
        player.toFoot(Player::freeNear(onLand(p), p.y + .5f), wrapPi(d.yaw + PI));
      mcam.yaw = cam.yaw = hero.yaw;
      hero.hp = 1;
      hero.heat = 0;
      go_();
      if (save.m == m) resume();
    });
  }
  int goon(vec3 p, float yaw, float hp = .35f) {
    static Rng q(77);
    int i = police.thug(onLand(p), yaw, WP_FISTS, bootLook(q), false, hp);
    if (i >= 0) goons.push_back(i);
    return i;
  }  // one of Lott's Boot Boys, on guard until roused
  void clean() {
    police.callOff();
    goons.clear();
    for (auto &s : car) {
      if (s.i >= 0 && cars.v[s.i].on && cars.v[s.i].gen == s.gen) {
        Vehicle &c = cars.v[s.i];
        c.mission = false;
        if (c.driver > 0) {
          c.driver = DR_NONE;
          c.in = VehCtl();
          c.in.brk = 1;
        }
        if (len(c.p - hero.p) > 130) cars.remove(s.i);
      }
      s = Slot();
    }
    scene.clear();
    own = false;
    gDash.clearJob();
  }
  // It is done: the credits roll beside whatever he does next (Front::credits), the limousine comes home, and from now on the block pays rent.
  void finale() {
    roll = 0;
    park(VK_LIMO, 0x0c0d10);
    phone(C_LORRAINE, "Checked the river, hon. Your limousine FLOATS. I left it outside your place. It smells like mints and bass.", 24);
    phone(C_MINA, "We own a parking lot now, Dex. A small one. Four spaces. You get the rent every morning. Don't be weird about it.", 34);
  }
  void park(int kind, unsigned col) {
    owns.push_back({kind, col});
    fetch(owns.size() - 1);
  }  // his from now on, and outside home
  void fetch(size_t i) {
    pick = i;
    garage = owns[i].first;
    garageCol = owns[i].second;
    giftGone = false;
    if (gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen) {
      cars.v[gift.i].mission = false;
      if (gift.i != hero.veh) cars.remove(gift.i);
    }
    gift = Slot();
  }
  void pass(const char *last = nullptr) {
    save.m = -1;
    const Def &d = DEF[cur];
    int m = cur;
    bool again = done >> m & 1;
    done |= 1u << m;
    places.pay(again ? d.pay / 4 : d.pay);
    gDash.say("JOB DONE", std::string(d.name) + (again ? "  (again)  $" : "  $") + commas(again ? d.pay / 4 : d.pay), 0xffc020, 5);
    snd.play(SX_PASSED, .75f);
    if (last) say(d.who, last);
    if (m == 11 && !again) finale();
    clean();
    cur = -1;
    story = false;
    restT = 6;
  }
  void fail(const std::string &why) {
    int m = cur;
    bool s = story;
    clean();
    cur = -1;
    story = false;
    restT = 5;
    gDash.say(s ? "JOB BUNGLED" : "OVER", why, 0xff5a4a, 4);
    snd.play(SX_FAILED, .65f);
    if (s) {
      failed = m;
      failT = 25;
    }
  }
  bool open(int m) const {
    if (m && !(done & 1)) return false;
    for (int n : DEF[m].need)
      if (n >= 0 && !(done >> n & 1)) return false;
    return true;
  }

  // ---- races ----
  // Gates of a street race are pulled onto the lane that leads the right way.
  void raceStart(std::vector<vec3> gates, int laps, float R, bool lanes = true) {
    race = Race();
    race.gate = std::move(gates);
    race.laps = laps;
    race.R = R;
    auto &g = race.gate;
    if (lanes)
      for (size_t i = 0; i < g.size(); i++) {
        float s;
        int l = gMap.nearest(g[i], &s, norm(flat(i ? g[i] - g[i - 1] : g[1] - g[0])), false, 9);
        if (l >= 0) g[i] = gMap.at(l, s) + vec3{0, .5f, 0};
      }
  }
  void raceFoe(int slot, float top) {
    Race::Foe f;
    f.slot = slot;
    f.top = top;
    race.foe.push_back(f);
  }
  // Off his wheels for too long, or they lie in the river: back to the last gate with another set of the same.
  void regate() {
    const Vehicle *o = veh(0);
    num[1] = 0;
    if (!o || places.busy()) return;
    places.dip([this, kind = o->kind, col = o->col, hp = std::max(.5f, o->health)] {
      if (!race.at || race.over || hero.veh >= 0) return;
      race.trail.clear();
      const vec3 p = race.g(race.at - 1), d = flat(race.g(race.at) - p);
      const float yaw = atan2f(d.z, d.x);
      W.stream(p, {0, 0, 0}, true);
      if (veh(0)) cars.remove(car[0].i);
      car[0] = Slot();
      player.toFoot(onLand(p), yaw);
      for (auto &c : cars.v)
        if (c.on && !c.mission && len2(c.p - p) < 100) cars.remove(c.id);
      if (Vehicle *c = need(0, kind, p, yaw, col)) {
        c->health = hp;
        player.enter(c->id);
      }
      mcam.yaw = cam.yaw = yaw;
      gDash.say("LAST GATE", "Somebody fished it out", 0xffc020, 1.6f);
    });
  }
  // 0 on the way, 1 finished; race.place tells how. Rivals wait for a player who falls behind and hurry after one who leads.
  int raceStep(float dt, const char *what) {
    Race &q = race;
    if (q.count > 0) {
      float c = q.count;
      q.count -= dt;
      own = true;
      if (Vehicle *m = mine()) {
        m->v = vec3{0, std::min(0.f, m->v.y), 0};
        m->in = VehCtl();
        m->in.hand = true;
      }
      for (int i = 3; i >= 1; i--)
        if (c > i && q.count <= i) {
          gDash.say(std::to_string(i), "", 0xffc020, .8f);
          snd.play(SX_BELL, .5f, 0, .8f);
        }
      if (q.count <= 0) {
        own = false;
        gDash.say("GO!", "", 0x7af08a, .9f);
        snd.play(SX_BELL, .8f, 0, 1.4f);
      }
      for (auto &f : q.foe)
        if (Vehicle *c = veh(f.slot)) {
          c->mode = VM_SIM;
          c->driver = DR_RACER;
          c->engine = true;
          c->in = VehCtl();
          c->in.hand = true;
        }
      gDash.task = what;
      return 0;
    }
    q.t += dt;
    vec3 G = q.g(q.at);
    goal(G, what, q.R * .55f);
    if (q.at < q.last()) beacons.add(onLand(q.g(q.at + 1)), q.R * .35f, 0x8a7a40, false);
    float me = q.along(q.at, hero.p);
    q.liftT -= dt;
    if (const Vehicle *m = mine())
      if (m->up().y > .9f && (q.trail.empty() || len(flat(m->p - q.trail.back().p)) > 8)) {
        q.trail.push_back({m->p, norm(flat(q.trail.empty() ? m->fwd() : m->p - q.trail.back().p)), q.at});
        if (q.trail.size() > 24) q.trail.erase(q.trail.begin());
      }
    if (near2(G, hero.p, q.R, 6)) {
      q.at++;
      snd.play(SX_CHECKPOINT, .6f);
      if (q.at > q.last()) q.over = true;
    }
    q.place = 1 + q.home;
    for (auto &f : q.foe) {
      Vehicle *c = veh(f.slot);
      if (!c || c->wrecked || f.in) continue;
      if (c->driver < 0) c->driver = DR_RACER;
      vec3 g = q.g(f.at), nx = q.g(std::min(f.at + 1, q.last()));
      float s = q.along(f.at, c->p);
      if (s > me && !q.over) q.place++;
      // one who got stuck far behind and out of sight turns up again in the mirror: on the player's own trail, 140 meters back
      if (s < me && q.liftT <= 0 && q.trail.size() > 18 && len2(flat(c->p - hero.p)) > 260 * 260) {
        const Race::Mark &w = q.trail[q.trail.size() - 18];
        if (dot(flat(w.p - hero.p), yawDir(cam.yaw)) < -40 && cars.nearest(w.p, 7) < 0) {
          c->p = w.p + vec3{0, .1f, 0};
          c->q = qaxis({0, 1, 0}, -atan2f(w.d.z, w.d.x));
          c->v = w.d * 18;
          c->w = {0, 0, 0};
          f.at = w.at;
          f.d = Driver();
          g = q.g(f.at);
          nx = q.g(std::min(f.at + 1, q.last()));
          q.liftT = 9;
        }
      }
      float lead = (f.at - q.at) * 250.f + len(flat(G - hero.p)) - len(flat(g - c->p)), top = f.top * clampf(1 - lead / 400, .5f, 1.1f);
      f.d.drive(*c, g, norm(flat(nx - g)) * 6, top, true, dt);
      if (near2(g, c->p, std::max(9.f, q.R), 7)) {
        if (++f.at > q.last()) {
          f.in = true;
          f.place = ++q.home;
        }
      }
      gDash.blip(c->p, 0xff6a3a, BI_ENEMY, true);
    }
    if (!q.foe.empty()) {
      gDash.countName = "PLACE";
      gDash.count = q.place;
      gDash.countMax = (int)q.foe.size() + 1;
    }
    return q.over ? 1 : 0;
  }

  // ---- what is on offer while nothing is running ----
  CastMember host[DEF_N];
  uint32_t told = 0;
  float callT = 0, awake = -1, bell = 0, rangT = -9, giftT = 0;
  Slot gift;
  bool giftGone = false;
  int bought = 0, garage = VK_SPORT;
  unsigned garageCol = 0xd8201a;
  std::vector<std::pair<int, unsigned>> owns;
  size_t pick = 0;
  bool pitched = false;
  float roll = -1;
  int dawn = 24;
  std::vector<int> wanted;
  long shift = 0;
  int streak = 0, level = 0;
  float best = 0;
  uint32_t beaten = 0, raced = 0;
  std::string where;
  void jobBlockParty(float dt);
  void jobTowedCab(float dt);
  void jobVesper(float dt);
  void jobCourier(float dt);
  void jobBikes(float dt);
  void jobThunder(float dt);
  void jobBus(float dt);
  void jobLadies(float dt);
  void jobCoinVan(float dt);
  void jobCrosstown(float dt);
  void jobWaterLanding(float dt);
  void jobLot(float dt);
  void script(float dt);
  void side(float dt);
  void offers(float dt);
  void idle(float dt);
  void sideBegin(int kind, int n = 0);
  void quit(const std::string &why) {
    clean();
    cur = -1;
    restT = 2;
    if (!why.empty()) gDash.say(why, shift ? "Earned $" + commas(shift) : "", 0xffc020, 3);
    shift = 0;
    streak = 0;
  }
  vec3 kerb(vec3 c, float r0, float r1);
  void taxi(float dt);
  void vigil(float dt);
  void street(float dt);
  void cross(float dt);
  void tricks(float dt);
  void yard();
  void step(float dt);
  void sceneStep(float dt) {
    if (scene.empty()) return;
    if (hero.veh >= 0) cars.v[hero.veh].v *= .96f;
    if (gKeys.ok && beatT > .3f) beatD = 0;
    beatT += dt;
    gKeys.ok = false;
    if (beatD > 0 && beatT < beatD) return;
    if (beatD > 0 || beatT > .02f + beatD) {
      if (beatD > 0 || beat > 0) {
        gDash.line.clear();
        gDash.lineT = 0;
      }
    }
    if (beat >= scene.size()) {
      scene.clear();
      face = true;
      gDash.line.clear();
      if (after) {
        auto f = std::move(after);
        after = nullptr;
        f();
      }
      return;
    }
    const Beat &b = scene[beat++];
    beatT = 0;
    beatD = 1.2f + strlen(b.text) * .048f;
    gDash.talk(CAST_NAME[b.who], b.text, beatD + .1f);
  }
  // After a scene and at the start of a second try he looks down the road he has to take.
  void look(vec3 to) {
    vec3 w = flat(to - hero.p);
    if (len(w) > 60) {
      auto r = gMap.route(hero.p, to);
      float go_ = 24;
      for (size_t i = 1; i < r.size(); i++)
        if ((go_ -= len(r[i] - r[i - 1])) < 0) {
          w = flat(r[i] - hero.p);
          break;
        }
    }
    if (len(w) < 1) return;
    const float y = atan2f(w.z, w.x);
    mcam.yaw = y;
    if (hero.mode == PM_FOOT) hero.yaw = y;
  }
  vec3 headOf(int who, vec3 *f = nullptr) const {
    if (who != C_DEX)
      for (auto &a : act)
        if (a.on && a.who == who) {
          if (f) *f = yawDir(a.yaw);
          return a.p + vec3{0, 1.58f * a.look.scale, 0};
        }
    if (f) *f = yawDir(hero.yaw);
    return game_head();
  }
  static vec3 game_head() {
    return hero.riding() && hero.mode == PM_CAR ? cars.v[hero.veh].at(cars.v[hero.veh].s().seat + vec3{0, .72f, 0})
           : hero.mode == PM_BOARD              ? sk8.sk.j[J_HEAD]
                                                : player.sk.j[J_HEAD];
  }
  // Last word on the camera: talking scenes, the jump camera and the dip to black.
  void film(View &v) const {
    if (!scene.empty() && beat > 0) {
      int who = scene[beat - 1].who;
      vec3 S_ = headOf(who), O = headOf(who == C_DEX ? act[with].who : C_DEX);
      vec3 d = flat(O - S_);
      float D = len(d);
      d = D > .3f ? d / D : yawDir(act[with].yaw);
      vec3 sd{-d.z, 0, d.x};
      int k = (int)beat;
      const Vehicle *in = hero.mode == PM_CAR && hero.veh >= 0 ? &cars.v[hero.veh] : nullptr;
      bool wide = k == 1, over = !wide && !in && k % 3 == 0 && D > 1 && D < 5;
      float push = beatT * .05f;
      vec3 mid = (S_ + O) * .5f, eye, at;
      float fov, best = -1;
      for (float q : {1.f, -1.f}) {
        if (q < 0 && best > .93f) break;
        vec3 e, a;
        float f;
        if (wide) {
          a = mid - vec3{0, .35f, 0};
          e = mid + sd * (q * (3.4f + D * .5f)) + d * .8f + vec3{0, .5f, 0};
          f = .75f;
        } else if (in && who == C_DEX) {
          a = S_;
          e = in->at({in->s().half.x + 1.1f - push, in->s().seat.y + .95f, in->s().seat.z + q * .7f});
          f = .42f;
        } else if (over) {
          a = S_ + sd * (q * -.12f);
          e = O + d * .75f + sd * (q * .55f) + vec3{0, .12f, 0};
          f = .62f;
        } else {
          a = S_ + vec3{0, -.07f, 0} + sd * (q * .13f);
          e = S_ + (d * .86f + sd * (q * .5f)) * (1.55f - push) + vec3{0, .02f, 0};
          f = .60f;
        }
        vec3 w = e - a;
        float L = len(w), T = W.ray(a, w / L, L + .2f, true) / (L + .2f);
        if (T > best) {
          best = T;
          eye = a + w * std::min(1.f, std::max(.3f, T - .03f));
          at = a;
          fov = f;
        }
      }
      float g = W.ground(eye.x, eye.z, eye.y + .5f).y;
      eye.y = std::max(eye.y, g + .3f);
      v = View();
      v.eye = eye;
      v.at = at;
      v.fov = fov;
      v.dof = wide ? 0 : .5f;
      v.focus = len(S_ - eye);
      v.fade *= 1 - places.dark();
      return;
    }
    places.film(v);
  }
  void draw(MB &b, const Snap &s, const View &v) {
    const std::string *w = gDash.line.empty() ? nullptr : &gDash.line.front().who;
    auto cast = [&](const CastMember &a) {
      if (a.on || replay.on) a.draw(b, s, v, w && *w == CAST_NAME[a.who]);
    };
    for (auto &a : act) cast(a);
    for (auto &a : host) cast(a);
    places.draw(b, s, v);
  }
};
static Missions missions;
static bool gStory = true;  // gStory: the first call comes by itself
// ---- the twelve jobs, stage by stage ----
// Each handler runs every tick while its stage lasts; `fresh` is true on the first one.
void Missions::script(float dt) {
  const MissionTune &tune = MISSION_TUNE[cur];
  police.cap = missionCap(tune, cur, st, t, num);
  police.grip = tune.grip;
  traffic.ease = hero.p.x < tune.easeDropBelowX ? .1f : tune.ease;
  nurse(tune.nurse);
  switch (cur) {
    case 0: jobBlockParty(dt); break;
    case 1: jobTowedCab(dt); break;
    case 2: jobVesper(dt); break;
    case 3: jobCourier(dt); break;
    case 4: jobBikes(dt); break;
    case 5: jobThunder(dt); break;
    case 6: jobBus(dt); break;
    case 7: jobLadies(dt); break;
    case 8: jobCoinVan(dt); break;
    case 9: jobCrosstown(dt); break;
    case 10: jobWaterLanding(dt); break;
    case 11: jobLot(dt); break;
    default:
      break;
  }
}
// ---- work for anybody, any time: cab fares, police work, races, laps, tricks and the export list ----
struct RaceDef {
  const char *name;
  int kind;
  float top;
  int laps;
  long purse;
  float yaw;
  std::vector<vec3> gate;
};  // kind: the vehicle everybody rides
static const RaceDef RACES[] = {
    {"HIGHWAY ROBBERY", VK_MUSCLE, 24, 1, 1500, -PI / 2, {{-434, 1, 720}, {-434, 1, 420}, {-434, 1, 120}, {-434, 1, -110}, {-434, 1, -340}}},
    {"THE THEATER LOOP",
     VK_SPORT,
     22,
     1,
     2500,
     -PI / 2,
     {{264, 1, 116}, {264, 1, -340}, {264, 1, -640}, {352, 1, -756}, {440, 1, -640}, {440, 1, -340}, {440, 1, 38}, {352, 1, 152}}},
    {"PALISADES PLUNGE",
     VK_SPORTBIKE,
     22.5f,
     1,
     2500,
     PI / 2,
     {{-1423, 41, -560}, {-1423, 41, -200}, {-1423, 41, 90}, {-1423, 41, 180}, {-1300, 3, -60}, {-1300, 3, -500}, {-1300, 3, -960}}},
    {"MESSENGERS' BALL",
     VK_BMX,
     9.6f,
     1,
     900,
     PI / 2,
     {{792, 1, -490}, {792, 1, -266}, {792, 1, 38}, {704, 1, 152}, {616, 1, 114}, {616, 1, -190}, {704, 1, -228}, {792, 1, -190}, {792, 1, 38}}},
};
static const int RACE_N = sizeof RACES / sizeof *RACES;
struct TrickDef {
  const char *name;
  vec3 p;
  float r, time;
  long score, pay;
};
static const TrickDef SPOTS[] = {{"THE BLOCK", {-24, 1, 6.6f}, 75, 60, 8000, 400},     {"BRYANT PARK", {600, 1, 392}, 90, 60, 9000, 500},
                                 {"THE BOWL", {527, 1.6f, -1001}, 45, 60, 12000, 700}, {"FIREHOUSE", {-1574, 41, -362}, 40, 60, 15000, 900},
                                 {"RINK SIDE", {776, 1, -196}, 60, 60, 8000, 600},     {"PIER PRESSURE", {-470, 1, 640}, 70, 60, 6000, 500},
                                 {"HOME PLATE", {-1500, 41, 300}, 60, 60, 15000, 800}, {"UPTOWN MARBLE", {1350, 1, -482}, 60, 60, 12000, 800}};
static const int SPOT_N = sizeof SPOTS / sizeof *SPOTS;
static const struct {
  int kind;
  const char *what;
} LIST[] = {{VK_SPORT, "a sporty one (Vesper GT)"},
            {VK_LIMO, "a long one (limousine)"},
            {VK_MUSCLE, "a loud one (Bandit 427)"},
            {VK_POLICE, "something with a siren"},
            {VK_CHOPPER, "two wheels, big heart (Night Shift)"},
            {VK_VAN, "a van. any van"},
            {VK_BUS, "a bus (long story)"},
            {VK_TRUCK, "a truck. with a hat"}};
static const int LIST_N = 8;
static const vec3 LAP_AT{-1771, 27, 694};

// A free place to stand on a pavement between r0 and r1 metres away.
vec3 Missions::kerb(vec3 c, float r0, float r1) {
  static std::vector<int> ln;
  gMap.around(c, r1, ln);
  for (int tr = 0; tr < 60 && !ln.empty(); tr++) {
    const Lane &l = gMap.lane[ln[r.i((int)ln.size())]];
    if (l.link || l.len < 40) continue;
    vec3 d, p = gMap.at((int)(&l - &gMap.lane[0]), r.r(14, l.len - 14), &d);
    float D = len(flat(p - c));
    if (D < r0 || D > r1 || p.y > c.y + 25 || !Driver::loaded(p)) continue;
    vec3 sd{-d.z, 0, d.x};
    for (float o = 1.5f; o < 10; o += .5f) {
      vec3 q = p + sd * o;
      float g = W.ground(q.x, q.z, p.y + .5f).y;
      if (g > p.y + .08f && g < p.y + .4f) {
        q += sd * .7f;
        q.y = g;
        if (Player::roomAt(q)) return q;
        break;
      }
    }
  }
  return {0, -1e6f, 0};
}
void Missions::sideBegin(int kind, int n) {
  clean();
  cur = kind;
  story = false;
  st = 0;
  t = total = 0;
  enter = true;
  cnt = n;
  shift = 0;
  streak = 0;
  for (auto &q : num) q = 0;
  for (auto &a : act) a.on = false;
  race = Race();
  for (auto &d : drv) d = Driver();
}

void Missions::taxi(float dt) {
  static const char *chat[] = {"Take the scenic route. No, the OTHER scenic route.",
                               "Is it always this fast, or am I having a stroke?",
                               "I'm late for my own surprise party.",
                               "You're not Murray. Murray sings.",
                               "My ex lives there. Wait in front. Honk a lot.",
                               "I once met a man who found a parking space on 43rd. He was radiant.",
                               "Do you take buttons?",
                               "Don't talk to me. OK, talk to me.",
                               "I have a parrot in this bag. Don't brake.",
                               "If you hit the pothole on Sixth, I can see my old apartment.",
                               "Follow that... never mind. It turned.",
                               "I'm a critic. Of taxis."};
  Vehicle *c = mine();
  if (!c || c->kind != VK_CAB || c->wrecked) {
    if ((num[7] += dt) > 6) {
      quit("END OF SHIFT");
      return;
    }
    noGoal("Get back in a cab, or the shift is over");
    return;
  }
  num[7] = 0;
  nurse(.6f);
  if (gKeys.act && t > .5f) {
    gKeys.act = false;
    quit("END OF SHIFT");
    return;
  }
  gDash.countName = "FARES";
  gDash.count = streak;
  gDash.countMax = 0;
  CastMember &a = act[0];
  c->lights = st == 0 ? c->lights | VL_TAXI : c->lights & ~VL_TAXI;
  if (st == 0) {  // of eight people at the kerb the one he gets to with the shortest drive: streets are one way
    if (total < dt * 1.5f) gDash.say("ON DUTY", "Nobody in this town ever tickets a cab", 0xffc020, 3);
    if (fresh || (!a.on && fmodf(t, 1) < dt)) {
      vec3 p{0, -1e6f, 0};
      float way = 1e9f;
      for (int k = 0; k < 8; k++) {
        const vec3 q = kerb(hero.p, 45, 125);
        if (q.y < -1e5f) continue;
        float l = 0;
        const auto w = gMap.route(hero.p, q, c->fwd());
        for (size_t i = 1; i < w.size(); i++) l += len(w[i] - w[i - 1]);
        if (l < way) {
          way = l;
          p = q;
        }
      }
      if (p.y > -1e5f) {
        a.put(C_FARE, p, 0, r.next());
        a.face = atan2f(hero.p.z - p.z, hero.p.x - p.x);
      }
    }
    if (!a.on) {
      noGoal("Looking for a fare... keep driving");
      return;
    }
    float d = len(flat(a.p - hero.p));
    if (d > 260) {
      a.on = false;
      return;
    }
    goal(a.home, "Pick up the fare. E: end the shift", 2);
    if (d < 9 && len(hero.v) < 1.2f) {
      a.walk(c->at({-.4f, 0, c->local(a.p).z > 0 ? 1.5f : -1.5f}), 2.4f);
      if (d < 2.6f) {
        a.on = false;
        snd.play(SX_DOOR);
        next();
      }
    }
  } else {
    if (fresh) {
      const Lane *l = nullptr;
      for (int k = 0; k < 200; k++) {
        const Lane &q = gMap.lane[r.i((int)gMap.lane.size())];
        vec3 p = q.p[q.p.size() / 2];
        float d = len(flat(p - hero.p));
        bool nj = p.x < -900, here = hero.p.x < -900;
        if (q.link || q.len < 40 || d < 260 || d > 800 || nj != here || (p.x > -900 && p.x < -450)) continue;
        l = &q;
        mark[0] = p;
        break;
      }
      if (!l) mark[0] = gMap.node[r.i((int)gMap.node.size())].p;
      mark[0].y += .5f;
      where = std::string(gMap.nameAt(mark[0])) + ", " + DS_NAME[districtAt(mark[0])];
      const float d = len(flat(mark[0] - hero.p));
      float way = 0;
      const auto w = gMap.route(hero.p, mark[0], c->fwd());
      for (size_t i = 1; i < w.size(); i++) way += len(w[i] - w[i - 1]);
      num[0] = std::max(d * 1.25f, way) / 7 + 40;
      num[1] = 8 + d * .045f;
      num[2] = c->health;
      gDash.talk("FARE", where + ". " + chat[r.i(12)]);
    }
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    goal(mark[0], "Drive to " + where, 3);
    if (num[2] - c->health > .06f) {
      num[2] = c->health;
      num[1] *= .85f;
      static const char *ow[] = {"HEY! My spine!", "That was a mailbox! With MAIL in it!", "I'm deducting that!"};
      gDash.talk("FARE", ow[r.i(3)]);
    }
    if (num[0] <= 0) {
      gDash.talk("FARE", "I could have WALKED. I'm getting out. Here's nothing.");
      a.put(C_FARE, hero.p + c->right() * 2 + vec3{0, .4f, 0}, c->yaw(), 1);
      a.walk(a.p + c->right() * 14, 1.6f, true);
      streak = 0;
      next(2);
      return;
    }
    if (st == 1 && at(mark[0], 7) && len(hero.v) < 1.2f) {
      streak++;
      long d = (long)(num[1] * (1 + .15f * std::min(streak, 10)) + num[0] * .6f);
      shift += d;
      places.pay(d, streak > 1 ? fmt("%d fares in a row", streak).c_str() : "Keep the change");
      a.put(C_FARE, hero.p + c->right() * 2.1f + vec3{0, .4f, 0}, c->yaw(), r.next());
      a.walk(a.p + c->right() * 16, 1.6f, true);
      snd.play(SX_DOOR);
      next(2);
    }
    if (st == 2 && t > 3) {
      a.on = false;
      next(0);
    }
  }
}

void Missions::vigil(float dt) {
  static const char *who[] = {"A man who microwaves fish at the office",
                              "The guy who sold the bridge. Twice",
                              "A dentist in Rotterdam's worst enemy",
                              "A pickpocket with very cold hands",
                              "Somebody who talks during movies",
                              "A squeegee man who used soup",
                              "An usher gone bad",
                              "The Upper East Side Umbrella Thief"};
  Vehicle *c = mine();
  if (!c || c->kind != VK_POLICE || c->wrecked) {
    if ((num[7] += dt) > 12) {
      quit("BADGE RETURNED");
      return;
    }
    noGoal("Get back in a police car, or hand in the badge");
    return;
  }
  num[7] = 0;
  if (gKeys.act && t > .5f) {
    gKeys.act = false;
    quit("BADGE RETURNED");
    return;
  }
  if (st == 0) {
    if (fresh) {
      car[0] = Slot();
      level++;
    }
    if (fmodf(t, .5f) < dt) {
      static std::vector<int> ln;
      gMap.around(hero.p, 170, ln);
      for (int k = 0; k < 30 && !ln.empty(); k++) {
        int l = ln[r.i((int)ln.size())];
        if (gMap.lane[l].link || gMap.lane[l].len < 30) continue;
        vec3 d, p = gMap.at(l, gMap.lane[l].len * .5f, &d);
        float D = len(p - hero.p);
        if (D < 60 || D > 135 || cars.nearest(p, 6) >= 0) continue;
        static const int kd[] = {VK_SEDAN, VK_COMPACT, VK_MUSCLE, VK_VAN, VK_SUV, VK_SPORT};
        if (Vehicle *q = need(0, kd[r.i(6)], p + vec3{0, .5f, 0}, atan2f(d.z, d.x))) {
          q->driver = DR_GANG;
          q->mode = VM_SIM;
          q->engine = true;
          num[0] = 100;
          drv[0] = Driver();
          gDash.talk("DISPATCH", std::string(who[r.i(8)]) + ", " + gMap.nameAt(p) + ". Stop the car.");
          next();
          break;
        }
      }
    }
    noGoal("Dispatch is typing with two fingers...");
  } else if (st == 1) {
    Vehicle *q = veh(0);
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    gDash.countName = "ARRESTS";
    gDash.count = streak;
    gDash.countMax = 0;
    if (!q) {
      next(0);
      return;
    }
    nurse(.5f);
    if (float m = rammed(0)) q->health = std::max(.05f, q->health - m * .025f);
    if (len(q->p - c->p) < q->s().half.x + c->s().half.x + 1.2f) q->health = std::max(.05f, q->health - (len(q->v) < 3 ? .12f : .05f) * dt);
    if (q->wrecked || q->health < .5f) {
      streak++;
      long d = 150L * std::min(level, 12) + 100;
      shift += d;
      places.pay(d, fmt("Suspect %d stopped", streak).c_str());
      q->in = VehCtl();
      q->in.brk = 1;
      q->driver = DR_NONE;
      q->mission = false;
      hero.heat = 0;
      next(2);
      return;
    }
    vec3 fw = flat(q->p - hero.p);
    if (fmodf(t, 5) < dt || near2(mark[0], q->p, 30)) {
      float bs = -1e9f;
      for (auto &n : gMap.node) {
        float D = len(n.p - q->p);
        if (D < 90 || D > 420) continue;
        float s = dot(norm(flat(n.p - q->p)), norm(fw)) * 200 - D * .2f + r.r(0, 80);
        if (s > bs) {
          bs = s;
          mark[0] = n.p;
        }
      }
    }
    drv[0].drive(*q, mark[0], {0, 0, 0}, (14.f + std::min(level, 8) * .8f) * (len(fw) > 110 ? .55f : 1.f), true, dt);
    goal(q->p, "Ram the suspect's car, or box it in. E: hand in the badge", 1.5f);
    gDash.meter = sat((q->health - .5f) * 2);
    gDash.meterName = "SUSPECT";
    if (num[0] <= 0) {
      gDash.talk("DISPATCH", "Lost him. He just called in to say thanks.");
      streak = 0;
      level = 0;
      q->mission = false;
      next(2);
    }
  } else if (t > 3)
    next(0);
}

// In the dark while the grid lines up the traffic is laid out anew (last), as thin as a race wants it.
void Missions::street(float dt) {
  const RaceDef &d = RACES[cnt];
  vec3 f = yawDir(d.yaw), s{-f.z, 0, f.x};
  if (st == 0) {
    if (num[1] > 0 || places.busy()) return;
    num[1] = 1;
    places.dip([this, &d, f, s] {
      if (cur != STREET) return;
      for (int i = 1; i < 4; i++) {
        static const unsigned c[] = {0xf5c518, 0x1a9a4a, 0xd8201a};
        vec3 p = d.gate[0] + s * ((i & 1) ? 3.f : 0.f) - f * (VEH[d.kind].half.x * 2 + 1.2f) * (float)(i / 2);
        need(i, d.kind, p, d.yaw, rgb(c[i - 1]));
      }
      if (Vehicle *c = mine()) {
        vec3 p = onLand(d.gate[0]);
        c->p = p;
        c->q = qaxis({0, 1, 0}, -d.yaw);
        c->v = c->w = {0, 0, 0};
        mcam.yaw = d.yaw;
      }
      traffic.last.x += 1e6f;
      raceStart(d.gate, d.laps, 12);
      for (int i = 1; i < 4; i++) raceFoe(i, d.top + i * .5f);
      next();
    });
    return;
  }
  if (!mine() && race.count <= 0) {
    if ((num[0] += dt) > 25) {
      fail("You need something to drive to win a race. It's in the rules.");
      return;
    }
    noGoal("Get back in the race!");
    return;
  }
  num[0] = 0;
  nurse(.4f);
  if (raceStep(dt, d.name)) {
    bool first = !(raced >> cnt & 1);
    if (race.place == 1) {
      raced |= 1u << cnt;
      long p = first ? d.purse : d.purse / 3;
      places.pay(p);
      gDash.say("FIRST PLACE", std::string(d.name) + "  $" + commas(p) + fmt("  in %d:%02d", (int)race.t / 60, (int)race.t % 60), 0xffc020, 4);
      snd.play(SX_CHEER, .8f);
      quit("");
    } else
      fail(race.place == 2 ? "Number 2. Second place is just the first loser with nicer hair."
                           : fmt("Number %d. They gave your trophy to a traffic cone.", race.place));
  }
}

void Missions::cross(float dt) {
  if (fresh) {
    raceStart(NJ_TRACK, 1, 11, false);
    race.gate.push_back(NJ_TRACK[0]);
    race.count = 0;
  }
  Vehicle *c = mine();
  if (!c || c->s().cls == VC_CAR) {
    if ((num[0] += dt) > 12) {
      fail("The track is for things with two wheels.");
      return;
    }
    noGoal("Back on the bike!");
    race.t += dt;
    return;
  }
  num[0] = 0;
  int e = raceStep(dt, "One lap of the pit. Follow the gates");
  gDash.timer = race.t;
  gDash.countName = "GATE";
  gDash.count = race.at - 1;
  gDash.countMax = race.last();
  if (e) {
    bool rec = best == 0 || race.t < best;
    const char *m = race.t < 62 ? "GOLD" : race.t < 75 ? "SILVER" : race.t < 95 ? "BRONZE" : "FINISHED";
    long p = race.t < 62 ? 1200 : race.t < 75 ? 600 : race.t < 95 ? 300 : 50;
    if (!rec) p /= 4;
    if (rec) best = race.t;
    places.pay(p);
    gDash.say(fmt("%s  %.2f", m, race.t), rec ? "Best lap so far. $" + commas(p) : fmt("Your best is %.2f", best), 0xffc020, 4.5f);
    snd.play(SX_CHEER, .7f);
    quit("");
  }
}

void Missions::tricks(float dt) {
  const TrickDef &d = SPOTS[cnt];
  if (fresh) {
    num[0] = d.time;
    num[1] = (float)sk8.score;
    gDash.say(d.name, fmt("%s points in %.0f seconds", commas(d.score).c_str(), d.time), 0xff8ad0, 2.5f);
    sk8.recent.clear();
  }
  num[0] -= dt;
  long got = sk8.score - (long)num[1];
  bool open_ = sk8.cb.on;
  gDash.timer = std::max(0.f, num[0]);
  gDash.countName = "POINTS";
  gDash.count = (int)got;
  gDash.countMax = (int)d.score;
  noGoal("Skate or ride: bank the points before the time is up");
  beacons.add(onLand(d.p), .6f, 0xff8ad0, false);
  if (got >= d.score) {
    bool first = !(beaten >> cnt & 1);
    beaten |= 1u << cnt;
    long p = first ? d.pay : d.pay / 4;
    places.pay(p);
    gDash.say("SPOT CLEARED", fmt("%s  %d/%d  $%s", d.name, __builtin_popcount(beaten), SPOT_N, commas(p).c_str()), 0xff8ad0, 4);
    if (first && __builtin_popcount(beaten) == SPOT_N) places.pay(5000, "Every spot in two states");
    snd.play(SX_CHEER, .8f);
    quit("");
  } else if (len(flat(hero.p - d.p)) > d.r)
    fail("You rolled off the spot.");
  else if (num[0] <= 0 && !open_)
    fail(fmt("%s points short. The pigeons gave you a four.", commas(d.score - got).c_str()));
  else if (num[0] <= -12)
    fail("Time!");
}

// Lorraine takes any car that is on her list, whenever it rolls into the yellow bay.
void Missions::yard() {
  if (len2(flat(hero.p - NJ_YARD)) > 100 * 100) return;
  if (!(done >> 2 & 1)) return;
  if (wanted.empty())
    for (int i = 0; i < LIST_N; i++) wanted.push_back(LIST[i].kind);
  std::string l;
  for (auto &q : LIST)
    if (std::find(wanted.begin(), wanted.end(), q.kind) != wanted.end()) l += (l.empty() ? "" : ", ") + std::string(q.what);
  if (hero.veh < 0 && near2(onLand(WANTED.p), hero.p, 3)) gDash.hint("Still wanted: " + l, .3f);
  Vehicle *c = mine();
  if (!c) return;
  auto it = std::find(wanted.begin(), wanted.end(), c->kind);
  if (it == wanted.end()) return;
  beacons.add(onLand(NJ_YARD), 3, 0x4aa8ff);
  gDash.hint("Lorraine wants this one. Park it in the yellow bay", .3f);
  if (!at(NJ_YARD, 4.5f) || len(c->v) > 1) return;
  if (hero.heat > 0) {
    gDash.hint("\"Not with THEM behind you, hon!\"", .3f);
    return;
  }
  long p = (long)(c->s().value * .045f * (.4f + .6f * c->health));
  int left = (int)wanted.size() - 1;
  wanted.erase(it);
  int i = c->id;
  player.exit();
  places.dip([i] {
    if (hero.veh != i) cars.remove(i);
  });
  places.pay(p);
  gDash.say("ADOPTED", fmt("$%s. %d left on the list", commas(p).c_str(), left), 0x4aa8ff, 4);
  static const char *w[] = {"He'll go to a good home, hon. A dentist.", "Look at those headlights. Like a puppy.",
                            "Did it cry when you started it? They do that.", "I'll tell it you said goodbye."};
  say(C_LORRAINE, w[r.i(4)]);
  if (left == 0) {
    places.pay(12000, "The whole list. Lorraine is crying on a forklift");
    wanted.clear();
  }
}

void Missions::side(float dt) {
  switch (cur) {
    case TAXI:
      taxi(dt);
      break;
    case VIGIL:
      vigil(dt);
      break;
    case STREET:
      street(dt);
      break;
    case CROSS:
      cross(dt);
      break;
    case TRICKS:
      tricks(dt);
      break;
    default:
      break;
  }
}

// Nothing is running: people who have work stand about, phones ring, and whatever he sits in may be worth a living.
void Missions::offers(float dt) {
  for (int m = 0; m < DEF_N; m++) {
    if (!open(m) || (done >> m & 1)) {
      if (host[m].on && !(cur == m)) host[m].on = false;
      continue;
    }
    const Def &d = DEF[m];
    if (m && !(told >> m & 1)) {
      if (callT <= 0 && restT <= 0 && gDash.line.empty()) {
        told |= 1u << m;
        phone(m == 1 ? C_MINA : d.who, d.call);
        callT = 14;
      }
      continue;
    }
    gDash.blip(d.at, 0xffd040, BI_MISSION, true, d.name);
    float D = len(flat(d.at - hero.p));
    if (D > 150) {
      host[m].on = false;
      continue;
    }
    if (!Driver::loaded(d.at)) continue;
    vec3 p = onLand(d.at);
    if (d.phone) {
      beacons.add(p, .9f, 0xffc030);
      if (m && D < 60 && (bell += dt) > 3.2f) {
        bell = 0;
        noiseAt(SX_PHONE, p + vec3{0, 1.4f, 0}, .7f);
      }
    } else {
      if (!host[m].on) host[m].put(d.who, d.at, d.yaw);
      host[m].step(dt);
      vec3 w = hero.p - host[m].p;
      if (D < 9) host[m].face = atan2f(w.z, w.x);
      beacons.add(host[m].p + yawDir(d.yaw) * 1.5f, .9f, 0xffc030);
    }
    bool free_ = hero.mode == PM_FOOT || (hero.mode == PM_BOARD && sk8.st == SK_GROUND) || hero.riding();
    vec3 spot = d.phone ? p : p + yawDir(d.yaw) * 1.5f;
    if (!free_ || restT > 0) continue;
    if (near2(spot, hero.p, hero.riding() ? 5.f : 1.7f) && len(hero.v) < (hero.riding() ? 1.5f : 6.f)) {
      if (d.phone && m) {
        gDash.hint("E: answer the phone", .2f);
        if (!gKeys.act || hero.veh >= 0) continue;
        gKeys.act = false;
      }
      if (hero.heat > 1) {
        gDash.hint("\"Lose the police first. I'm a respectable criminal.\"", .3f);
        continue;
      }
      begin(m, false);
      return;
    }
  }
}
void Missions::idle(float dt) {
  offers(dt);
  if (cur >= 0) return;
  if (gStory && awake > 2.2f && !(done & 1) && !(told & 1)) {
    told |= 1;
    begin(0, false);
    return;
  }
  yard();
  auto spot = [&](vec3 p, unsigned col, int icon, const char *name, const std::string &what, bool ok, const char *need_, float R = 3.2f) {
    gDash.blip(p, col, icon, false, name);
    if (len2(flat(p - hero.p)) > 110 * 110) return false;
    vec3 q = onLand(p);
    beacons.add(q, 1, col, false);
    if (!near2(q, hero.p, R, 3) || restT > 0) return false;
    if (!ok) {
      gDash.hint(std::string(name) + ": " + need_, .2f);
      return false;
    }
    gDash.hint("E: " + what, .2f);
    if (!gKeys.act) return false;
    gKeys.act = false;
    return true;
  };
  Vehicle *c = mine();
  if (done & 2)
    for (int i = 0; i < RACE_N; i++) {
      const RaceDef &d = RACES[i];
      bool ok = c && (c->kind == d.kind || (d.kind == VK_SPORT && c->kind == VK_MUSCLE) || (d.kind == VK_MUSCLE && c->kind == VK_SPORT) ||
                      (d.kind == VK_SPORTBIKE && c->kind == VK_CHOPPER));
      if (spot(d.gate[0], 0xff6a3a, BI_JOB, d.name, std::string(d.name) + ", purse $" + commas(d.purse), ok,
               (std::string("bring a ") + VEH[d.kind].name).c_str(), 6)) {
        sideBegin(STREET, i);
        return;
      }
    }
  if ((done & 2) && bought < STOCK_N) {
    const auto &q = STOCK[bought];
    if (!pitched && !bought && hero.cash >= q.price && callT <= 0 && restT <= 0 && gDash.line.empty()) {
      pitched = true;
      callT = 14;
      phone(C_MURRAY, "Kid! You have money! I can hear it! I sell cars now, one at a time. Tenth and 47th, look for the yellow sign.");
    }
    if (spot(MOTORS.p, 0xf5c22a, BI_CAR, MOTORS.name, fmt("buy the %s, $%s", VEH[q.kind].name, commas(q.price).c_str()), hero.veh < 0,
             "leave that outside. It lowers the tone", 1.6f) &&
        places.spend(q.price)) {
      park(q.kind, q.col);
      bought++;
      gDash.say("SOLD", fmt("One %s. No refunds", VEH[q.kind].name), 0xf5c22a, 3);
      say(C_MURRAY, q.line);
      return;
    }
  }
  if (spot(LAP_AT, 0xff8a4a, BI_JOB, "THE PIT", best > 0 ? fmt("one lap (best %.2f)", best) : "one lap against the clock", c && c->s().cls != VC_CAR,
           "bring anything with two wheels", 5)) {
    sideBegin(CROSS);
    return;
  }
  for (int i = 0; i < SPOT_N; i++)
    if (spot(SPOTS[i].p, 0xff8ad0, BI_SKATE, SPOTS[i].name, fmt("%s, %s points", SPOTS[i].name, commas(SPOTS[i].score).c_str()),
             hero.mode == PM_BOARD || (c && c->kind == VK_BMX), "bring the board (G) or a BMX", 2.2f)) {
      sideBegin(TRICKS, i);
      return;
    }
  if (c && (c->kind == VK_CAB || c->kind == VK_POLICE) && !c->wrecked && restT <= 0) {
    giftT = giftT < 0 ? 0 : giftT + dt;
    if (giftT < 7) gDash.hint(c->kind == VK_CAB ? "E: start a taxi shift" : "E: answer police calls", .2f);
    if (gKeys.act) {
      gKeys.act = false;
      sideBegin(c->kind == VK_CAB ? TAXI : VIGIL);
      if (cur == VIGIL) level = 0;
      return;
    }
  } else
    giftT = -1;
}

void Missions::step(float dt) {
  beacons.list.clear();
  if (awake >= 0) awake += dt;
  restT = std::max(0.f, restT - dt);
  callT = std::max(0.f, callT - dt);
  places.step(dt);
  sceneStep(dt);
  if (!call.empty()) {
    call.front().t -= dt;
    if (call.front().t <= 0 && gDash.line.size() < 3) {
      if (fabsf(gTime - rangT) > 5) snd.play(SX_PAGER, .5f);
      rangT = gTime;
      gDash.talk(CAST_NAME[call.front().who], call.front().text);
      call.erase(call.begin());
    }
  }
  // something fast at the barricade, with the keys in it: somebody's at first, later whatever he owns
  if (!giftGone) {
    static const vec3 at_{74.5f, 1, -3.4f};
    const float D = len(flat(at_ - hero.p));
    Vehicle *g = gift.i >= 0 && cars.v[gift.i].on && cars.v[gift.i].gen == gift.gen ? &cars.v[gift.i] : nullptr;
    if (gift.i >= 0 && (!g || g->driver >= 0 || len(g->p - at_) > 6)) {
      if (g) g->mission = false;
      giftGone = owns.empty();
      if (!owns.empty() && D > 130 && (!mine() || mine()->kind != garage)) gift = Slot();
      g = nullptr;
    } else if (gift.i < 0 && D < 130 && Driver::loaded(at_)) {
      const bool big = garage == VK_BUS || garage == VK_LIMO;
      for (auto &c : cars.v)
        if (c.on && c.driver < 0 && c.id != hero.veh && !c.mission && len(c.p - at_) < VEH[garage].half.x + 2.5f) cars.remove(c.id);
      int i = cars.spawn(garage, onLand(at_), big ? PI / 2 : -.35f, VM_PARKED, rgb(garageCol));
      if (i >= 0) {
        cars.v[i].mission = true;
        gift = {i, cars.v[i].gen};
      }
    }
    if (owns.size() > 1 && cur < 0 && hero.mode == PM_FOOT && D < 7 && gift.i >= 0) {
      const size_t next = (pick + 1) % owns.size();
      gDash.hint(fmt("E: swap it for your %s", VEH[owns[next].first].name), .2f);
      if (gKeys.act) {
        gKeys.act = false;
        snd.play(SX_DOOR);
        fetch(next);
        g = nullptr;
      }
    }
    if (g && (!owns.empty() || !(done & 2)))
      gDash.blip(g->p, garageCol == 0x0c0d10 || garageCol == 0x17181c ? 0xc8ccd4 : garageCol, BI_CAR, false,
                 !owns.empty() ? "Your ride" : "Somebody's Vesper GT");
  }
  if (roll >= 0 && (roll += dt) > 90) roll = -1;
  if (cur < 0 && (done >> 11 & 1)) {
    const int h = (int)gEnv.hour;
    if (h >= 8 && dawn < 8) places.pay(500, "Rent. Four parking spaces, honest work");
    dawn = h;
  }
  if (cur >= 0 && (hero.dead || hero.busted)) {
    fail(hero.dead ? "You got flattened. Clean the sidewalk later." : "You got arrested. The trial took four minutes.");
  }
  if (failT > 0 && cur < 0 && !hero.dead && !hero.busted) {
    failT -= dt;
    gDash.hint(save.m == failed ? "T: try again from the last stop" : "T: try again", .2f);
    if (gKeys.retry) {
      failT = 0;
      begin(failed, true, true);
    }
  }
  police.cap = cur < 0 ? 5.f : 0.f;
  police.grip = 1;
  traffic.ease = cur == STREET ? .2f : cur == TAXI || cur == VIGIL ? .45f : 1.f;
  fresh = enter;
  enter = false;
  pull = -1;
  if (cur >= 0) gDash.clearJob();
  if (cur >= 0 && cur < DEF_N)
    script(dt);
  else if (cur >= TAXI)
    side(dt);
  else
    idle(dt);
  if (police.cap <= 0 && hero.heat > 0) police.clear();
  if (face && gDash.goalOn && !talking()) {
    face = false;
    look(gDash.goal);
  }
  if (!enter) t += dt;
  total += dt;
  for (auto &a : act) a.step(dt);
  gKeys = Keys();
}

// 0. skate the block: a flip, the rail, a combo
void Missions::jobBlockParty(float dt) {
  if (len(flat(hero.p)) > JOB0.roam) {
    say(C_MINA, "Dex? DEX? He just rolled off. We'll be here!");
    clean();
    cur = -1;
    story = false;
    restT = 20;
    return;
  }
  if (st == 0) {
    if (fresh) {
      phone(C_MINA, "Dex! Behind you! No, phone. The man from Permits is here with a clipboard.");
      phone(C_MINA, "He says a block party needs a 'cultural component'. You are the cultural component.", 5);
      cnt = (int)sk8.recent.size();
      num[0] = (float)sk8.score;
    }
    task("Show Mina a kickflip: SPACE to jump, then J");
    if (hero.mode != PM_BOARD) task("Press G to get on the board");
    bool f = false;
    for (auto &n : sk8.cb.names)
      for (auto *w : JOB0_FLIPS) f |= n.find(w) != std::string::npos;
    if (f) next();
  } else if (st == 1) {
    if (fresh) {
      phone(C_MINA, "He wrote something down! Now something with metal. The blue rail, right in front of you.");
      snd.play(SX_CHEER, .4f);
    }
    goal(JOB0.rail, "Grind the blue rail: roll alongside, hold and release SPACE", JOB0.railR);
    if (sk8.st == SK_GRIND) next();
  } else {
    if (fresh) {
      phone(C_MINA, "He's tapping his foot, Dex. String a few together. Big finish!");
      num[0] = (float)sk8.score;
    }
    noGoal("Bank 800 points of tricks. Chain them for a multiplier");
    gDash.countName = "POINTS";
    gDash.count = (int)(sk8.score - (long)num[0]);
    gDash.countMax = JOB0.score;
    if (gDash.count >= JOB0.score) {
      phone(C_MINA, "He stamped it! He stamped my HAND, but it counts!", 1);
      if (!giftGone) phone(C_MINA, "Oh, and somebody left a red Vesper at the barricade. Keys in it. I'm not SAYING anything.", 4.5f);
      pass();
    }
  }
}
// 1. steal back a towed cab, lose the police in the spray shop
void Missions::jobTowedCab(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_MURRAY, "They towed my cab. Thirty-one years, 412 tickets, and I paid almost six of them."},
            {C_DEX, "Where is it?"},
            {C_MURRAY, "Lott Parking, 45th Street. Forty dollars an hour, and the hour is forty minutes."},
            {C_MURRAY, "Her name is Doris. She pulls left. So do I."}},
           [this] { next(); });
    need(0, VK_CAB, AT_POUND, 0, JOB_DORIS);
  } else if (st == 1) {
    need(0, VK_CAB, AT_POUND, 0, JOB_DORIS);
    goal(AT_POUND, "Get Murray's cab out of the Lott lot on 45th St", 2);
    const vec3 guard = AT_POUND + JOB1_GUARD_OFFSET;
    if (goons.empty() && near2(guard, hero.p, 90, 20) && Driver::loaded(guard)) goon(guard, PI / 2);
    if (!goons.empty() && near2(guard, hero.p, 9, 3) && num[6] == 0) {
      num[6] = 1;
      police.rouse(goons[0], "Hey! No ticket, no taxi!");
      hint_("[J] punch, or hold [SHIFT] and run for the cab", 6);
    }
    if (Vehicle *c = veh(0)) {
      gDash.goal = c->p;
      if (near2(c->p, hero.p, 7)) gDash.hint("F: get in", .2f);
    }
    if (aboard(0)) next();
  } else if (st == 2) {
    if (fresh) {
      keep();
      hero.heat = std::max(hero.heat, 1.f);
      snd.play(SX_BELL, 1, 0, .7f);
      places.freebie = true;
      say(C_LOTT, "Attention. A customer is leaving WITHOUT VALIDATING. Security!");
      phone(C_MURRAY, "Cops? For a parking lot? OK. My cousin sprays cars on Eleventh Avenue. 'No Questions'. Drive in, it's on me.", 4);
    }
    if (!atWheel(0, "Get back in Doris")) return;
    goal(SPRAY[0].p, "Lose the police: drive into the spray shop on 11th Av", 2.4f);
    if (len(veh(0)->col - JOB_DORIS) > .1f)
      next();
    else if (hero.heat <= 0 && t > 5)
      next();
  } else if (st == 3) {
    if (fresh) {
      places.freebie = false;
      phone(C_MURRAY, "Now bring her home, kid. Tenth and 47th. I'll be the one weeping.");
    }
    if (!atWheel(0, "Get back in Doris")) return;
    goal(AT_MURRAY, "Bring the cab to Murray on 10th Av", 3);
    if (at(AT_MURRAY, 4.5f) && len(hero.v) < 2) {
      bool pink = len(veh(0)->col - JOB_DORIS) > .1f;
      talk(0,
           pink ? std::vector<Beat>{{C_MURRAY, "Doris! Baby! You're..."},
                                    {C_MURRAY, "...is she pink?"},
                                    {C_DEX, "It's salmon."},
                                    {C_MURRAY, "Thirty-one years I drive a yellow cab. You know what? I look good next to salmon."}}
                : std::vector<Beat>{{C_MURRAY, "Doris! Not a scratch! Well, not a NEW scratch."},
                                    {C_DEX, "Watch where you park."},
                                    {C_MURRAY, "I was AT A RED LIGHT."}},
           [this] {
             phone(C_MURRAY, "Kid, I know a lady in Jersey who pays for driving like that. She'll call.", 3);
             pass();
           });
      st = 4;
    }
  }
  if (dead(0)) fail("Doris is gone. Murray needs a minute.");
}
// 2. a sports car over the bridge without a scratch
void Missions::jobVesper(float dt) {
  if (st == 0) {
    if (rerun) {
      next();
      return;
    }
    if (fresh) {
      snd.play(SX_BELL, 1);
      own = true;
      for (auto &b : {Beat{C_LORRAINE, "You're the kid who got Murray's cab back. I run an adoption agency. For automobiles."},
                      Beat{C_LORRAINE, "There's a Vesper GT on 51st off Eighth. Its owner talks on the phone at green lights. It deserves better."},
                      Beat{C_LORRAINE, "Over the bridge, down the cliff, export yard. And hon? I check for scratches with a FLASHLIGHT."}})
        say(b.who, b.text);
    }
    need(0, VK_SPORT, AT_GT, 0, JOB_VESPER);
    if (gKeys.ok && t > .4f) {
      gDash.line.pop_front();
      gDash.lineT = 0;
      gKeys.ok = false;
    }
    if (gDash.line.empty()) {
      own = false;
      next();
    }
  } else if (st == 1) {
    if (fresh) hint_("Any Vesper GT will do. There may be one closer than you think.", 7);
    need(0, VK_SPORT, AT_GT, 0, JOB_VESPER);
    goal(AT_GT, "Find a Vesper GT: one is parked on 51st St, near 8th Av", 2);
    if (Vehicle *c = veh(0)) gDash.goal = c->p;
    if (driving(VK_SPORT)) {
      car[1] = {hero.veh, cars.v[hero.veh].gen};
      cars.v[hero.veh].mission = true;
      num[0] = cars.v[hero.veh].health;
      next();
    }
  } else if (st == 2) {
    if (fresh) {
      keep(1);
      phone(C_LORRAINE, "Is that the engine? Oh, it's PURRING. 57th Street, straight up, over the river. Gently.");
    }
    if (dead(1)) {
      fail("That is not a car any more. That is a sculpture.");
      return;
    }
    if (!atWheel(1, "Get back in the Vesper")) return;
    Vehicle &c = *veh(1);
    num[0] = std::min(num[0], c.health);
    float shine = sat((c.health - .35f) / .65f);
    gDash.meter = shine;
    gDash.meterName = "SHINE";
    if (c.health > num[0] + .3f && !cnt) {
      cnt = 1;
      phone(C_LORRAINE, "A fresh coat of paint? You think of everything. What color? No. Surprise me.");
    }
    if (shine <= 0) {
      fail("\"I asked for a car, hon. You brought me an accordion.\"");
      return;
    }
    if (hero.p.x < -900 && num[1] == 0) {
      num[1] = 1;
      keep(1);
      phone(C_LORRAINE, "You're in Jersey! Boulevard East, then down the cliff road. The hairpins bite.");
    }
    goal(NJ_YARD, "Deliver the Vesper GT to the export yard in New Jersey, undamaged", 3.4f);
    if (at(NJ_YARD, 5) && len(hero.v) < 2 && hero.heat <= 0) {
      act[0].put(C_LORRAINE, NJ_YARD + vec3{4.6f, 1, 3.4f}, PI);
      num[2] = shine;
      talk(0,
           shine > .93f ? std::vector<Beat>{{C_LORRAINE, "Come to mama. Look at you. LOOK at you."},
                                            {C_LORRAINE, "Not a mark! Hon, I have nephews who can't bring me a SANDWICH in one piece."},
                                            {C_DEX, "So who gets it?"},
                                            {C_LORRAINE, "A dentist in Rotterdam. Every car on my board is wanted by somebody nice. Bring them any time."}}
                        : std::vector<Beat>{{C_LORRAINE, "Come to mama. What is THIS? And THIS?"},
                                            {C_DEX, "Potholes."},
                                            {C_LORRAINE, "This pothole left a license plate number, hon. It comes out of the cut."},
                                            {C_LORRAINE, "My board by the crane says what else needs a home. Any time."}},
           [this] {
             long cut = (long)((1 - num[2]) * JOB2_SCRATCH_RATE);
             if (cut > JOB2_MIN_CUT) {
               hero.cash -= std::min(hero.cash, cut);
             }
             if (Vehicle *c = veh(1)) {
               if (hero.veh == c->id) player.exit();
             }
             pass();
           });
      next();
    } else if (at(NJ_YARD, 5) && hero.heat > 0)
      gDash.hint("\"Not with THEM behind you!\" Lose the police first", .3f);
  }
}
// 3. envelopes across Midtown by BMX
void Missions::jobCourier(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_MO, "Five envelopes, five offices, and a clock. Lawyers, Dex. They smell late."},
            {C_MO, "Take the BMX. It has no gears, no lights, and technically no owner."},
            {C_DEX, "What's in the envelopes?"},
            {C_MO, "Bigger envelopes. GO!"}},
           [this] { next(); });
    need(0, VK_BMX, DEF[3].at + vec3{2.2f, 0, -2.4f}, PI / 2, rgb(0x1a9a4a));
  } else if (st == 1) {
    need(0, VK_BMX, DEF[3].at + vec3{2.2f, 0, -2.4f}, PI / 2, rgb(0x1a9a4a));
    if (atWheel(0, "Get on the BMX: press F") || (hero.mode == PM_BIKE && driving(VK_BMX))) {
      num[0] = DROP_T[0];
      next();
    }
  } else if (st == 2) {
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    gDash.countName = "ENVELOPES";
    gDash.count = cnt;
    gDash.countMax = DROP_N;
    goal(DROPS[cnt], DROP_WHO[cnt], 3);
    if (num[0] <= 0) {
      fail("Late. The lawyers are billing you for the wait.");
      return;
    }
    if (num[0] < DROP_WARNING && num[0] + dt >= DROP_WARNING) say(C_MO, "Ten seconds! Pedal like it's downhill!");
    if (at(DROPS[cnt], DROP_R)) {
      cnt++;
      snd.play(SX_TAPE, .8f, 0, 1.5f);
      if (cnt < DROP_N) {
        num[0] = std::min(num[0], DROP_TIME_CAP) + DROP_T[cnt];
        keep();
      }
      if (cnt == DROP_N) {
        long tip = (long)num[0] * DROP_TIP;
        hero.cash += tip;
        phone(C_MO, "All five! With time left! I'm putting your picture on the wall. Do you have a picture?", 1.5f);
        pass();
      } else
        gDash.say(fmt("%d TO GO", DROP_N - cnt), "", 0x7af08a, 1.4f);
    }
  }
}
// 4. motorcycles from Times Square to the lookout
void Missions::jobBikes(float dt) {
  const vec3 &g = RUN_BIKES[0];
  auto grid = [&] {
    for (int i = 0; i < 4; i++) need(i, VK_SPORTBIKE, g + vec3{JOB4_GRID_X[i], 0, 0}, PI / 2, rgb(JOB4_GRID_COL[i]));
  };
  if (st == 0) {
    if (fresh) {
      act[1].put(C_CHIP, DEF[4].at + vec3{1.2f, 0, -1.7f}, PI / 2);
      talk(0,
           {{C_MO, "That's them. The Boot Boys. They'd clamp a baby carriage."},
            {C_CHIP, "We did. It was in a bus stop. Chip. Pleased to boot you."},
            {C_CHIP, "Times Square to the Jersey lookout. You win, the bikes go free. You lose, we clamp your SHOES."},
            {C_DEX, "They're skate shoes. They don't stop anyway."}},
           [this] { next(); });
    }
    grid();
  } else if (st == 1) {
    grid();
    if (atWheel(0, "Get on the blue motorcycle")) {
      raceStart(RUN_BIKES, 1, 12);
      for (int i = 1; i < 4; i++) raceFoe(i, JOB4_FOE_TOP + i);
      act[1].on = false;
      next();
    }
  } else if (st == 2) {
    if (dead(0)) {
      fail("Your bike is in more places than you are.");
      return;
    }
    if (hero.veh < 0 && race.count <= 0) {
      if ((num[1] += dt) > JOB4_REGATE_T) regate();
      atWheel(0, "Back on the bike!");
      if (hero.mode != PM_RAGDOLL) gDash.hint("F: pick the bike up", .2f);
    } else
      num[1] = 0;
    bool on = hero.veh >= 0;
    int e = raceStep(dt, "Race to the lookout in New Jersey");
    if (!on) atWheel(0, "Back on the bike!");
    if (hero.p.x < JOB4_BRIDGE_X && num[2] == 0) {
      num[2] = 1;
      say(C_CHIP, "I had the bridge closed for repairs. I own a vest and nine cones. NOBODY asks questions.");
    }
    if (e == 1) {
      if (race.place == 1) {
        phone(C_CHIP, "That was a warm-up. My visor was foggy. My FEELINGS were foggy.", 1.5f);
        phone(C_MO, "The bikes are free! Keep the motorcycle, I don't want to know whose it is.", 6);
        pass();
      } else
        fail(fmt("You came in number %d. Chip is doing a dance.", race.place));
    }
  }
}
// 5. one take, one jump, and the tape as the punchline
void Missions::jobThunder(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_VIC, "The picture: 'Thunder Avenue 3'. The hero is chased by the MORTGAGE CRISIS. He has one way out."},
            {C_VIC, "Up those boards, over the lot, through the sunset. I have one camera, one ramp and one take."},
            {C_DEX, "What if I miss?"},
            {C_VIC, "Then it's a comedy. ACTION!"}},
           [this] { next(); });
    need(0, VK_SPORTBIKE, JOB5_BIKE_POS, JOB5_BIKE_YAW, JOB_VESPER);
  } else if (st == 1) {
    if (dead(0)) {
      car[0] = Slot();
    }
    if (!veh(0)) need(0, VK_SPORTBIKE, JOB5_BIKE_POS, JOB5_BIKE_YAW, JOB_VESPER);
    if (fresh) cnt++;
    gDash.countName = "TAKE";
    gDash.count = cnt;
    gDash.countMax = 5;
    if (atWheel(0, "Get on the red motorcycle")) {
      goal(JOB5_RAMP_GOAL, "Full throttle up the ramp and over the gap. Do not steer", 2);
      if (hero.p.x < JOB5_RAMP_GOAL.x && hero.p.y > 1.6f) next();
      if (t > 9 && t < 9.02f) hint_("Line up with the boards and hold W all the way to the top");
    }
  } else if (st == 2) {
    if (fresh) {
      say(C_VIC, "Rolling! ROLLING! Look scared! Good!");
      num[0] = num[1] = 0;
      num[2] = (float)recd.count;
    }
    bool air = Places::airborne();
    if (air) num[0] += dt;
    noGoal("Fly!");
    bool down = !hero.riding() || (veh(0) && veh(0)->wrecked), good = hero.riding() && num[0] > 1 && !air && hero.p.x < JOB5_LANDING_X && hero.p.y < JOB5_TAKE_Y;
    num[1] = good ? num[1] + dt : 0;
    if (num[1] > .45f) {
      next();
      return;
    }
    if (down || t > 9 || (!air && t > 2.5f && num[0] < .8f)) {
      if (cnt >= JOB5_MAX_TAKES) {
        fail("Five takes. Vic is out of film, and patience was never in the budget.");
        return;
      }
      say(C_VIC, JOB5_CUTS[(cnt - 1) & 3]);
      num[3] = 1;
      next(4);
    }
  } else if (st == 3) {
    if (fresh) {
      sk8.last = TrickRec();
      sk8.last.valid = true;
      sk8.last.t0 = std::max(recd.oldest(), (long)num[2]);
      sk8.last.t1 = recd.count - 30;
      sk8.last.title = "Thunder Avenue 3, take " + std::to_string(cnt);
      sk8.last.pts = 3000;
      long a = sk8.last.t1 - (long)((num[0] + .4f) * 120);
      sk8.last.ev = {{std::max(sk8.last.t0 + 4, a), 0}, {sk8.last.t1 - 20, 3}};
      say(C_VIC, "CUT! PRINT IT! Did we get it? DID WE GET IT? Dex, roll the tape!");
      num[4] = (float)(replay.started);
    }
    noGoal("Press Z: watch the dailies");
    gDash.hint("Z: play back the stunt", .2f);
    if ((float)replay.started != num[4] && !replay.on)
      next(5);
    else if (t > 25)
      next(5);
  } else if (st == 4) {
    noGoal("Back to one");
    if (t > 2.2f && !hero.dead) {
      places.dip([this] {
        if (cur != 5) return;
        if (hero.veh >= 0) cars.v[hero.veh].driver = DR_NONE;
        cars.remove(car[0].i);
        car[0] = Slot();
        vec3 p = onLand(JOB5_RETRY_POS);
        W.stream(p, {0, 0, 0}, true);
        player.toFoot(p, PI);
        mcam.yaw = PI;
        hero.hp = std::max(hero.hp, .7f);
        next(1);
      });
      st = 6;
    }
  } else if (st == 5) {
    if (fresh) {
      say(C_VIC, "There! On the tape! You can see my THUMB in the corner of the shot.");
      say(C_DEX, "So we do it again?");
      say(C_VIC, "No, no. The thumb is the most honest performance in the picture. We ship it.");
    }
    noGoal("The dailies are in");
    if (gDash.line.empty() || t > 14) {
      pass();
    }
  }
}
// 6. a bus, and six parking vehicles that had it coming
void Missions::jobBus(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_LORRAINE, "Preston Lott's private fleet, hon. Tow trucks, booters. They towed my mother's WALKER."},
            {C_LORRAINE, "I borrowed you a city bus. Twelve and a half tons. The brakes are more of an opinion."},
            {C_DEX, "And what do I do with it?"},
            {C_LORRAINE, "Parallel park, hon. Sixty miles an hour. Hit them on the SIDE, they fold like laundry."}},
           [this] { next(); });
    need(JOB6_N, VK_BUS, AT_BUS, PI, rgb(0xeef0f2));
  }
  for (int i = 0; i < JOB6_N; i++) need(i, JOB6_FLEET_KIND[i], FLEET[i], i < 3 ? PI / 2 : i < 5 ? -PI / 2 : PI, i & 1 ? JOB_BOOT : JOB_YELLOW);
  need(JOB6_N, VK_BUS, AT_BUS, PI, rgb(0xeef0f2));
  if (st == 1) {
    if (atWheel(JOB6_N, "Get in the bus (door on the right)") || t > JOB6_WAIT) {
      num[0] = JOB6_TIME;
      next();
    }
  } else if (st == 2) {
    if (fresh) say(C_LORRAINE, "Go on! Show them what public transport can do!");
    num[0] -= dt;
    gDash.timer = std::max(0.f, num[0]);
    int n = 0, near_ = -1;
    float nd = 1e9f;
    for (int i = 0; i < JOB6_N; i++) {
      Vehicle *c = veh(i);
      bool dead = car[i].i >= 0 && (!c || c->wrecked);
      if (c && !dead) c->health = std::max(.05f, c->health - rammed(i) * .06f);
      if (c && !dead && c->health < .5f && c->hitT > .3f) {
        cars.explode(c->id, DR_PLAYER);
        dead = true;
      }
      if (dead) {
        n++;
        continue;
      }
      if (!c) continue;
      gDash.blip(c->p, 0xff5a4a, BI_ENEMY, true);
      beacons.add(c->p, 1.2f, 0xff5a4a);
      float d = len(c->p - hero.p);
      if (d < nd) {
        nd = d;
        near_ = i;
      }
      if (cnt >= 1 && i >= 3 && !(n >= 5 && i == 5)) {
        c->driver = DR_GANG;
        if (c->mode == VM_PARKED && !drv[i].ghost) c->mode = VM_SIM;
        vec3 away{-1692 + 34 * cosf(t * .2f + i * 2.f), NJ_Y, 145 + 24 * sinf(t * .2f + i * 2.f)};
        drv[i].drive(*c, away, {0, 0, 0}, 8.5f, true, dt);
      }
    }
    if (n > cnt) {
      if (n < JOB6_N) say(C_LORRAINE, JOB6_QUIPS[n - 1]);
      snd.play(SX_CHEER, .5f);
      if (cnt == 0) hero.heat = std::max(hero.heat, 1.f);
      num[0] += JOB6_BONUS;
    }
    cnt = n;
    gDash.countName = "FLATTENED";
    gDash.count = n;
    gDash.countMax = JOB6_N;
    noGoal("Wreck Lott's fleet: ram the yellow vehicles");
    if (near_ >= 0) {
      gDash.goalOn = true;
      gDash.goal = veh(near_)->p;
    }
    if (Vehicle *b = veh(JOB6_N)) {
      tough(veh(JOB6_N), .3f, num[5]);
      if (aboard(JOB6_N) && b->contact[2] && b->contact[3] && fabsf(b->speed()) < 17) b->v += b->fwd() * (b->in.thr * 3.2f * dt);
      if (!aboard(JOB6_N)) gDash.blip(b->p, 0x4aa8ff, BI_CAR, true);
    }
    if (n == JOB6_N) {
      phone(C_LORRAINE, "Six for six! Mother says thank you. She also says you drive like your grandfather, and she means it romantically.", 1.5f);
      phone(C_LOTT, "This is PRESTON LOTT. I put the LOT in LOTT. You have made a very powerful enemy with very many cones.", 8);
      pass();
    } else if (num[0] <= 0)
      fail("The rest got away. They are double-parked in Connecticut by now.");
  }
}
// 7. three ladies, one cash box, two stars
void Missions::jobLadies(float dt) {
  const vec3 door = AT_OFFICE + JOB7_DOOR_OFFSET;
  auto seats = [this] {
    Vehicle *c = mine();
    return c && c->s().seats >= JOB7_SEATS && c->kind != VK_BUS;
  };
  if (st == 0) {
    if (fresh) {
      act[1].put(C_DOT, DEF[7].at + vec3{0, 0, 1.3f}, PI);
      act[2].put(C_FAY, DEF[7].at + vec3{0, 0, -1.3f}, PI);
      talk(0,
           {{C_BEA, "We put a deposit on a card room, dear. Mr. Lott kept it. All eleven years of it."},
            {C_DOT, "So we're making a withdrawal."},
            {C_FAY, "I brought a thermos!"},
            {C_BEA, "Lott's head office, Park Avenue and 48th. Four seats, please. Fay gets the window."}},
           [this] { next(); });
    }
    need(0, VK_SEDAN, JOB7_CAR_POS, JOB7_CAR_YAW, JOB7_CAR_COL);
  } else if (st == 1) {
    need(0, VK_SEDAN, JOB7_CAR_POS, JOB7_CAR_YAW, JOB7_CAR_COL);
    if (!seats()) {
      atWheel(0, "Get a car with four seats. Fay's is right there");
      return;
    }
    goal(DEF[7].at + vec3{-11, 0, 0}, "Pull up next to the ladies", 2.4f);
    if (near2(DEF[7].at, hero.p, 14) && len(hero.v) < 1.5f) {
      for (int i = 0; i < 3; i++) act[i].walk(hero.p + mine()->right() * 1.6f, 1.5f, true);
      next();
    }
  } else if (st == 2) {
    noGoal("Hold still while they get in");
    bool in = true;
    for (int i = 0; i < 3; i++) {
      if (act[i].on && near2(act[i].p, hero.p, 2.6f)) act[i].on = false;
      in &= !act[i].on;
    }
    if (in || t > 9) {
      for (int i = 0; i < 3; i++) act[i].on = false;
      snd.play(SX_DOOR);
      say(C_FAY, "Oh, it smells new! Bea, it smells NEW.");
      say(C_BEA, "Drive normally, dear. Like someone with nothing in particular in mind.");
      next();
    }
  } else if (st == 3) {
    if (fresh) keep();
    if (!seats()) {
      noGoal("Get back in a car with four seats");
      atWheel(0, "Get back to the ladies");
      return;
    }
    goal(AT_OFFICE, "Drive the ladies to Lott's office: Park Av and 48th St", 3);
    if (at(AT_OFFICE, 5) && len(hero.v) < 1.5f) next();
  } else if (st == 4) {
    if (fresh) {
      for (int i = 0; i < 3; i++) {
        act[i].put(C_BEA + i, hero.p + mine_right() * (1.7f + .1f * i) + vec3{0, .5f, (i - 1) * 1.1f}, 0);
        act[i].walk(door + vec3{0, 0, (i - 1) * .9f}, 1.6f, true);
      }
      say(C_BEA, "Two minutes, dear. Keep it running.");
      say(C_DOT, "Fay, leave the thermos.");
      say(C_FAY, "No.");
    }
    noGoal("Wait for the ladies, engine running");
    if (t > 13) {
      snd.play(SX_BELL, 1, 0, .7f);
      snd.play(SX_BELL, 1, 0, .75f);
      for (int i = 0; i < 3; i++) {
        act[i].put(C_BEA + i, door + vec3{0, .3f, (i - 1) * .9f}, PI);
        act[i].walk(hero.p + vec3{0, 0, (i - 1) * .5f}, 3.2f, true);
      }
      say(C_FAY, "GO GO GO! I've always wanted to say that!");
      next();
    }
  } else if (st == 5) {
    noGoal("They're coming out!");
    bool in = true;
    for (int i = 0; i < 3; i++) {
      if (act[i].on && near2(act[i].p, hero.p, 2.8f)) {
        act[i].on = false;
        snd.play(SX_DOOR);
      }
      in &= !act[i].on;
    }
    if (in || t > 9) {
      for (int i = 0; i < 3; i++) act[i].on = false;
      next();
    }
  } else if (st == 6) {
    if (fresh) {
      keep();
      hero.heat = std::max(hero.heat, 2.f);
      say(C_DOT, "Forty-one thousand. And he had MINTS, Bea. The good ones.");
      say(C_BEA, "Lose the policemen, dear. We tee off at bingo at four.");
      num[0] = 0;
    }
    if (!seats()) {
      noGoal("Get the ladies back in a car with four seats");
      if ((num[0] += dt) > 60) fail("The ladies took a cab. The cab driver retired on the tip.");
      return;
    }
    num[0] = 0;
    if (Vehicle *c = mine())
      if (c->wrecked || c->health < .1f) {
        fail("Bea says it was a lovely drive, dear, but cars go on wheels.");
        return;
      }
    if (num[2] == 0) {
      if (hero.heat > 0) {
        if (t > 14 && t - dt <= 14) say(C_FAY, "Is that a siren, or is it my ear?");
        if (t > 30 && t - dt <= 30) say(C_DOT, "Left! LEFT! ...Your other left, dear.");
        noGoal("Lose the police: hide, or use a spray shop");
        gDash.goalOn = true;
        gDash.goal = nearSpray();
        return;
      }
      num[2] = 1;
      say(C_BEA, "There. They always lose interest around tea time, dear.");
    }
    goal(AT_BINGO, "Bring the ladies to bingo on 10th Av and 51st St", 3);
    if (at(AT_BINGO, 5.5f) && len(hero.v) < 1.5f) {
      for (int i = 0; i < 3; i++) act[i].put(C_BEA + i, hero.p + mine_right() * (2.1f + .5f * (i & 1)) + vec3{0, .5f, (i - 1) * 1.3f}, PI);
      talk(0,
           {{C_BEA, "Eleven minutes early. You're a very gentle getaway, dear."},
            {C_DOT, "I only prayed twice."},
            {C_FAY, "Same time next Wednesday?"},
            {C_BEA, "There was a paper in the box. Lott has bought a block on 47th Street. Isn't that yours?"}},
           [this] { pass(); });
      st = 7;
    }
  }
}
// 8. the coin van and its escort
void Missions::jobCoinVan(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_MURRAY, "One van. Every quarter in the borough. It weighs nine tons and it drives like my brother-in-law."},
            {C_MURRAY, "It goes up Eighth and down Seventh, all day, with two Boot Boys in front and behind."},
            {C_DEX, "And we're going to stop it how?"},
            {C_MURRAY, "Rudely."}},
           [this] { next(); });
  } else if (st == 1) {
    vec3 p0 = JOB8_VAN_POS;
    if (!veh(0)) {
      goal(p0, "Find the coin van: 8th Av, near 42nd St", 6, false);
      if (len2(flat(p0 - hero.p)) < 125 * 125) {
        keep(5);
        need(0, VK_VAN, p0, -PI / 2, JOB8_VAN_COL);
        need(1, VK_SEDAN, p0 + vec3{0, 0, -11}, -PI / 2, JOB_YELLOW);
        need(2, VK_SEDAN, p0 + vec3{0, 0, 11}, -PI / 2, JOB_YELLOW);
      }
    }
    if (veh(0)) {
      for (int i = 0; i < 3; i++)
        if (Vehicle *c = veh(i)) c->driver = DR_GANG;
      cnt = 1;
      num[1] = 1;
      next();
    }
  } else if (st == 2) {
    if (fresh) say(C_CHIP, "Coin One to base. Nine tons of laundry money, rolling. Nobody EVER robs a coin van. Over.");
    Vehicle *c = veh(0);
    if (!c || c->wrecked) {
      fail("Nine tons of quarters, all over the avenue. Every kid in Midtown says thank you.");
      return;
    }
    vec3 g = JOB8_LOOP[cnt % JOB8_LOOP.size()];
    if (near2(c->p, g, 16, 9)) cnt++;
    float d = len(c->p - hero.p);
    tough(veh(0), .35f, num[5]);
    if (float m = rammed(0)) {
      c->health = num[5] = std::max(.5f, c->health - std::min(.14f, m * .012f));
      snd.play(SX_CASH, .5f, 0, 1.6f);
    }
    num[1] = std::min(num[1], c->health);
    bool hot = num[1] < .97f;
    if (hot && num[2] == 0) {
      num[2] = 1;
      for (int i = 1; i < 3; i++)
        if (veh(i) && !veh(i)->wrecked) police.enlist(car[i].i, 2);
      say(C_CHIP, "Base! We're being ROBBED! ...No, I don't want to hold!");
    }
    drv[0].drive(*c, g, {0, 0, 0}, (hot ? 12.f : 9.f) * (d > 150 ? .6f : 1.f), hot, dt);
    for (int i = 1; i < 3; i++)
      if (Vehicle *e = veh(i)) {
        gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
        if (!e->wrecked && !hot) drv[i].drive(*e, c->p + c->fwd() * (i == 1 ? 13.f : -13.f), {0, 0, 0}, 15, false, dt);
      }
    gDash.meter = sat((c->health - .55f) / .45f);
    gDash.meterName = "THE VAN";
    noGoal(hot ? "Keep ramming the coin van until the driver gives up" : "Ram the coin van off the road");
    gDash.goalOn = true;
    gDash.goal = c->p;
    gDash.blip(c->p, 0xffd040, BI_GOAL, true);
    beacons.add(c->p, 1.8f, 0xffc030);
    if (d > 420)
      num[3] += dt;
    else
      num[3] = 0;
    if (num[3] > 40) {
      fail("The van went home. It has a home. It has a HAMMOCK.");
      return;
    }
    if (c->health < .56f) {
      c->health = num[5] = .75f;
      for (float &q : c->toe) q *= .3f;
      c->in = VehCtl();
      c->in.brk = 1;
      c->driver = DR_NONE;
      c->mode = VM_SIM;
      act[1].put(C_CHIP, c->at({c->s().door.x, .4f, c->s().door.z - .8f}), c->yaw());
      act[1].walk(c->p + c->right() * -30.f + vec3{0, .5f, 0}, 4.4f, true);
      say(C_CHIP, "TAKE it! They pay me seven-fifty an hour! TAKE IT!");
      next();
    }
  } else if (st == 3) {
    Vehicle *c = veh(0);
    if (!c || c->wrecked) {
      fail("Nine tons of quarters, all over the avenue. Every kid in Midtown says thank you.");
      return;
    }
    if (c->driver < 0 && !aboard(0) && len(c->v) > .3f) {
      c->in = VehCtl();
      c->in.brk = 1;
      c->in.hand = true;
    }
    for (int i = 1; i < 3; i++)
      if (Vehicle *e = veh(i)) {
        if (!e->wrecked && e->driver == DR_GANG) gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
      }
    if (t > 60 && t - dt <= 60) police.callOff();
    if (!atWheel(0, "Get in the coin van")) return;
    if (num[4] == 0) {
      keep();
      num[4] = 1;
      hero.heat = std::max(hero.heat, 1.f);
      say(C_MURRAY, "It JINGLES! I can hear it from here! My lot, 45th Street. Turn SLOWLY, it's nine tons!");
    }
    gDash.meter = sat(c->health / .75f);
    gDash.meterName = "THE VAN";
    if (num[4] == 1) {
      if (hero.heat > 0) {
        noGoal("Lose the police: hide, or use a spray shop");
        gDash.goalOn = true;
        gDash.goal = nearSpray();
        return;
      }
      num[4] = 2;
      say(C_MURRAY, "You lost them? In THAT? I'm telling my brother-in-law.");
    }
    goal(AT_COINS, "Drive the van to Murray's lot on 45th St", 3);
    if (at(AT_COINS, 5.5f) && len(hero.v) < 2) {
      act[0].put(C_MURRAY, AT_COINS + vec3{3.4f, .4f, 3}, PI);
      talk(0,
           {{C_MURRAY, "Three hundred thousand quarters. You know what this is, kid?"},
            {C_DEX, "Seventy-five grand?"},
            {C_MURRAY, "It's a back injury. Here's your share. In bills. I'm not an animal."}},
           [this] { pass(); });
      st = 4;
    }
  }
}
// 9. the crosstown race
void Missions::jobCrosstown(float dt) {
  const vec3 &g = RUN_CARS[0];
  auto grid = [&] {
    for (int i = 0; i < 4; i++) need(i, JOB9_GRID_KIND[i], g + JOB9_GRID_OFF[i], PI, rgb(JOB9_GRID_COL[i]));
  };
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_CHIP, "First Avenue to the Hudson. No boots, no booting, no crying."},
            {C_DEX, "Who cried?"},
            {C_CHIP, "It was RAINING. It was raining in my HELMET. Just get in the car."}},
           [this] { next(); });
    grid();
  } else if (st == 1) {
    grid();
    if (atWheel(0, "Get in the blue Vesper GT")) {
      raceStart(RUN_CARS, 1, 12);
      for (int i = 1; i < 4; i++) raceFoe(i, JOB9_FOE_TOP + i);
      act[0].on = false;
      next();
    }
  } else if (st == 2) {
    if (dead(0)) {
      fail("Your car finished the race early. By itself. In pieces.");
      return;
    }
    if (hero.veh < 0 && race.count <= 0) {
      if ((num[1] += dt) > 14) regate();
    } else
      num[1] = 0;
    bool on = hero.veh >= 0;
    int e = raceStep(dt, "Race across town to the river");
    if (!on) atWheel(0, "Back in the car!");
    if (e == 1) {
      if (race.place == 1) {
        phone(C_CHIP, "OK. OK! You're faster. You want to know something? I hate parking. I wanted to be a FLORIST.", 1.5f);
        phone(C_CHIP, "Lott's moving the deed to your block in his own limousine. You didn't hear it from a florist.", 7.5f);
        pass();
      } else
        fail(fmt("Number %d. Chip has started a victory newsletter.", race.place));
    }
  }
}
// 10. off the flight deck
void Missions::jobWaterLanding(float dt) {
  if (st == 0) {
    if (fresh)
      talk(0,
           {{C_VIC, "Act three! The hero has lost everything. He looks at the river. The river looks back."},
            {C_VIC, "Up the ramp, down the flight deck, off the end, splash. Swim to the ladder. Emotion!"},
            {C_DEX, "Is the car waterproof?"},
            {C_VIC, "Is a TEAR waterproof? ACTION!"}},
           [this] { next(); });
    need(0, VK_SPORT, JOB10_CAR_POS, JOB10_CAR_YAW, JOB10_CAR_COL);
  } else if (st == 1) {
    need(0, VK_SPORT, JOB10_CAR_POS, JOB10_CAR_YAW, JOB10_CAR_COL);
    if (dead(0)) {
      fail("The car died in rehearsal. Vic has dedicated the film to it.");
      return;
    }
    if (atWheel(0, "Get in the orange Vesper GT")) {
      goal(JOB10_RAMP_GOAL, "Up the ramp to the flight deck. Slowly: it turns left at the top", 2.4f);
      if (hero.p.y > 9 && hero.p.x < -600) next();
    }
  } else if (st == 2) {
    if (fresh) say(C_VIC, "Beautiful! Now WEST! Off the end! Think of your mother!");
    if (dead(0)) {
      fail("The car died in rehearsal. Vic has dedicated the film to it.");
      return;
    }
    if (hero.p.z > 38) num[1] = 1;
    const Vehicle *g = need(0, VK_SPORT, JOB10_RETRY_POS, JOB10_CAR_YAW, JOB10_CAR_COL);
    num[2] = !g || !aboard(0) || hero.p.y < 7 || len(g->v) > 1.5f ? 0.f : num[2] + (fabsf(g->in.thr) > .3f ? dt : 0.f);
    if (num[2] > 3.5f && !places.busy()) {
      num[2] = 0;
      places.dip([this] {
        if (cur != 10 || !aboard(0)) return;
        const vec3 p = JOB10_RETRY_POS;
        player.toFoot(p, PI);
        cars.remove(car[0].i);
        car[0] = Slot();
        if (Vehicle *c = need(0, VK_SPORT, p, JOB10_CAR_YAW, JOB10_CAR_COL)) player.enter(c->id);
        mcam.yaw = cam.yaw = PI;
        say(C_VIC, "CUT! Back to one! I have a second car. It is my cousin's. Do not tell him.");
      });
    }  // clipped the ramp and wedged in the deck
    if (aboard(0) && hero.p.y > 7) {
      if (num[1] == 0)
        goal(JOB10_DECK_GOAL, "Left, between the parked jets", 2.4f);
      else
        goal(DECK_END, "Full speed off the end of the flight deck", 4);
    }
    bool wet = hero.mode == PM_SWIM || (hero.veh >= 0 && hero.p.y < 3), off = hero.p.x < DECK_END.x - 6 || hero.p.y < 5;
    if (aboard(0) && hero.p.y > 7) num[0] = std::max(num[0], len(hero.v));
    if (off && !wet && !aboard(0) && hero.p.y > 7) atWheel(0, "Get back in. He's still filming");
    if (wet) {
      if (hero.p.x < DECK_END.x + 45)
        next();
      else {
        fail("Wrong end. That was the parking side of the river.");
        return;
      }
    }
    if (!aboard(0) && hero.mode == PM_FOOT) atWheel(0, "Get back in the car");
  } else if (st == 3) {
    if (fresh) {
      snd.play(SX_CHEER, .8f);
      gDash.say("CUT!", fmt("%.0f mph into the Hudson", num[0] * 2.237f), 0xffc020, 4);
      say(C_VIC, "I'm crying! The whole crew is crying! It's me and a cousin, but STILL!");
      say(C_VIC, "One question. You did take the camera out of the trunk?");
      say(C_DEX, "...What camera?");
    }
    noGoal("The scene is in the can. The can is in the river");
    if (gDash.line.empty() || t > 16) {
      phone(C_VIC, "The fish are professionals. We'll use the fish footage.", 1);
      pass();
    }
  }
}
// 11. everything at once
void Missions::jobLot(float dt) {
  if (st == 0) {
    if (fresh) {
      for (int i = 1; i < 4; i++) act[i].put(JOB11_CAST[i].who, DEF[11].at + JOB11_CAST[i].offset, JOB11_CAST[i].yaw);
      talk(0,
           {{C_MINA, "Monday, Dex. Bulldozers. Nine floors of parking where the half pipe is."},
            {C_BEA, "He carries the deed with him, dear. In the limousine. Next to the mints."},
            {C_MURRAY, "The limo's in his private lot on 45th, off Eighth. Every cop in town eats free at his meters."},
            {C_MO, "Lorraine says: get it to her yard, and there's a ramp. Don't ask what's after the ramp."},
            {C_DEX, "What's after the ramp?"},
            {C_MINA, "New Jersey, mostly. GO!"}},
           [this] { next(); });
    }
  } else if (st == 1) {
    need(0, VK_LIMO, AT_LIMO, PI / 2, rgb(0x0c0d10));
    goal(AT_LIMO, "Steal Lott's limousine from the lot on 45th St", 2.4f);
    if (Vehicle *c = veh(0)) gDash.goal = c->p;
    if (goons.empty() && near2(AT_LIMO, hero.p, 90, 20) && Driver::loaded(AT_LIMO)) {
      goon(AT_LIMO + vec3{-3, 0, 4.6f}, PI / 2);
      goon(AT_LIMO + vec3{4, 0, 10}, PI / 2);
    }
    if (!goons.empty() && near2(AT_LIMO, hero.p, 13, 3) && num[6] == 0) {
      num[6] = 1;
      police.rouse(goons[0], "It's the skateboard guy! GET him!");
      police.rouse(goons[1], "Mr. Lott! He's touching the MINTS!");
    }
    if (aboard(0)) next();
  } else if (st >= 2 && st <= 4) {
    Vehicle *c = veh(0);
    if (!c || c->wrecked) {
      fail("The deed is ash. So is the limousine. So are the mints.");
      return;
    }
    tough(c, .5f, num[4]);
    if (hero.heat < police.cap) hero.heat = std::min(police.cap, hero.heat + dt * (st == 2 ? .05f : .5f));
    for (int i = 1; i < 4; i++)
      if (Vehicle *e = veh(i))
        if (!e->wrecked)
          if (e->driver == DR_GANG) gDash.blip(e->p, 0xff6a3a, BI_ENEMY, true);
    if (st == 2) {
      if (fresh) {
        keep();
        say(C_LOTT, "MY LIMOUSINE! MY DEED! MY MINTS! Boots! Cops! CONES! EVERYBODY!");
        phone(C_MINA, "Up Tenth, left on 57th, over the bridge. We're all listening on Murray's radio. No pressure.", 5);
        num[0] = 0;
      }
      need(1, VK_MUSCLE, {88, 1, 60}, -PI / 2, JOB_YELLOW);
      need(2, VK_VAN, {80, 1, 74}, -PI / 2, JOB_YELLOW);
      if (num[5] == 0 && (!near2(AT_LIMO, hero.p, 38, 9) || t > 30)) {
        num[5] = 1;
        police.cap = MISSION_TUNE[cur].cap;
        hero.heat = std::max(hero.heat, 2.f);
      }  // the hunt is on once he is out of the lot, whose only gate they would block
      for (int i = 1; i < 3; i++)
        if (num[5] > 0 && veh(i) && !(cnt >> i & 1)) {
          cnt |= 1 << i;
          police.enlist(car[i].i, 2);
        }
      if (!atWheel(0, "Get back in the limousine")) return;
      goal({-150, 6, -757}, "Get the limousine to the bridge: 57th St and 10th Av", 6);
      if (hero.p.x < -120 && fabsf(hero.p.z - BR_Z) < 14) next();
    } else if (st == 3) {
            if (fresh) {
        keep();
        say(C_LOTT, "He's on the BRIDGE! Close the bridge! What do you mean, we don't OWN the bridge? BUY the bridge!");
      }
      for (int i = 0; i < JOB11_WALL_N; i++)
        if (Vehicle *w = need(4 + i, VK_POLICE, JOB11_WALL[i], i & 1 ? 1.9f : 1.2f)) {
          w->siren = true;
          w->lights |= VL_SIREN;
        }
      if (Vehicle *k = need(8, VK_TRUCK, JOB11_TANK, PI - .5f, rgb(0xd8d2c0))) {
        if (len(k->p - hero.p) < 70 && !k->wrecked && num[1] == 0) {
          num[1] = 1;
          phone(C_MURRAY, "Kid, there's a truck on the bridge and it's SMOKING. Is it supposed to be SMOKING?");
        }
        if (num[1] == 1 && hero.p.x < k->p.x + 34 && !k->wrecked) {
          num[1] = 2;
          cars.explode(k->id);
        }
      }
      if (!atWheel(0, "Get back in the limousine")) return;
      goal({-1400, 42, -757}, "Across the bridge to New Jersey. Nothing stops for red", 6, false);
      if (hero.p.x < NJ_TOP - 6) next();
    } else {  // a dead end with a plywood ramp, a cliff, a road at its foot and then the river
      if (fresh) {
        keep();
        say(C_LORRAINE, "I see you, hon! Left on Palisade Avenue, left on Duer Place. It's a dead end.");
        say(C_DEX, "And THEN what?");
        say(C_LORRAINE, "Then it's a dead end with a RAMP. I built it for a dentist. Do not brake.");
        num[2] = 0;
      }
      bool river = hero.p.x > NJ_SHORE && hero.p.x < SHORE_W && (hero.mode == PM_SWIM || hero.p.y < 0);
      if (river) {
        next(5);
        return;
      }
      if (num[2] == 2)
        hero.hp = std::max(hero.hp, .3f);
      else if (!atWheel(0, "Get back in the limousine"))
        return;
      if (num[2] == 0 && near2(AT_TURN, hero.p, 34, 8)) {
        num[2] = 1;
        c->health = std::max(c->health, .4f);
        keep();
        say(C_LOTT, "It's a DEAD END! Everybody wait at the corner! He HAS to come back out!");
      }
      if (hero.p.y < 25 && fabsf(hero.p.x - NJ_SHORE) < 130) num[2] = 2;
      if (num[2] == 0)
        goal(AT_TURN, "To Duer Place: go left on Palisade Av", 6);
      else if (num[2] == 1)
        goal(AT_CLIFF, "Floor it! Off the end of Duer Place, into the Hudson", 5);
      else {
        if (num[3] == 0) {
          num[3] = 1;
          say(C_LORRAINE, "Still rolling? Good. The river is the wet thing straight ahead.");
        }
        goal(AT_RIVER, "Across River Road and into the Hudson!", 5);
      }
    }
    if (t > 20 && t - dt <= 20 && st == 2) say(C_LOTT, "One hundred dollars to whoever boots that car! ...FIVE hundred! ...In VOUCHERS!");
  } else if (st == 5) {
    if (fresh) {
      own = false;
      hero.heat = 0;
      snd.play(SX_CHEER, 1);
      gDash.say("SPLASH", "Officially, he drowned. Officially, so did the limousine.", 0xffc020, 4);
      say(C_LOTT, "He's gone. The deed is gone. It's all at the bottom of the... what do you mean, a FREEZER BAG?");
    }
    hero.hp = std::max(hero.hp, .4f);
    hero.heat = 0;
    noGoal("Hold your breath");
    if (t > 7) {
      places.dip([this] {
        if (cur != 11) return;
        vec3 p = onLand(DEF[11].at + vec3{0, .5f, -2.2f});
        W.stream(p, {0, 0, 0}, true);
        player.toFoot(p, PI / 2);
        mcam.yaw = PI / 2;
        hero.hp = 1;
        for (int i = 0; i < JOB11_CAST_N; i++)
          act[i].put(JOB11_CAST[i].who, DEF[11].at + JOB11_CAST[i].offset, JOB11_CAST[i].yaw);
        talk(0,
             {{C_MINA, "You're soaked. You smell like the Hudson. Is that..."},
              {C_DEX, "The deed. In a freezer bag. Lorraine thinks of everything."},
              {C_LORRAINE, "I ship cars in water, hon."},
              {C_VIC, "We filmed the whole thing! It has a beginning! I've NEVER had a beginning!"},
              {C_CHIP, "I brought flowers. It's a new thing I'm trying."},
              {C_MURRAY, "So who owns the block?"},
              {C_MINA, "It says here: 'the bearer'. Dex, hold this. Now... who wants to skate?"}},
             [this] { pass(); });
      });
      st = 6;
    }
  }
}
