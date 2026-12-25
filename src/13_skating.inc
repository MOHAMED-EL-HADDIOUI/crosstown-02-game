// ============================================================================
//  13. SKATING
//     120 Hz simulation. The skater is a point on the ground with a heading;
//     speed lives along the wheels, so ramps, carving and grinds all follow
//     from projecting gravity and velocity onto whatever is underneath.
// ============================================================================

static const float DT = 1.f / 120, GRAV = 11.2f, PUSH_MAX = 8.6f, SPIN_RATE = 7.6f, COMBO_T = 1.0f;
static const float STEP_UP = .16f, BUMP_UP = .26f, AIR_STEP = .24f,
                   SLAM = 6.0f;  // rolls over curbs, bumps up low pads, clips onto edges in the air, bails above this wall speed

struct Popup {
  std::string s;
  float t = 0, life = 1.6f;
  vec4 col;
  float size = 26;
};
struct FlipDef {
  Key k;
  const char *name;
  float roll, shove, pitch, dur;
  int pts;
};
static const FlipDef FLIPS[] = {{K_KICK, "Kickflip", 1, 0, 0, .44f, 100},       {K_HEEL, "Heelflip", -1, 0, 0, .44f, 100},
                                {K_SHOVE, "Pop Shove-It", 0, .5f, 0, .40f, 80}, {K_TRE, "360 Flip", 1, 1, 0, .56f, 300},
                                {K_HARD, "Hardflip", 1, -.5f, 0, .50f, 250},    {K_IMP, "Impossible", 0, 0, 1, .52f, 250}};
struct Gap {
  const char *name;
  vec3 a0, a1, b0, b1;
  int pts;
};  // take off inside a, land inside b
static const Gap GAPS[] = {{"Seven-Stair Gap", {-41, 1, 30.4f}, {-31, 3, 36}, {-41, 0, 18}, {-31, .4f, 28.7f}, 500},
                           {"Kicker Gap", {-10.2f, .06f, -1}, {-7, 2, 1.7f}, {-3.6f, -.1f, -1.2f}, {4, 1, 1.9f}, 400},
                           {"Kicker Gap", {-3.5f, .06f, -1}, {-.3f, 2, 1.7f}, {-15, -.1f, -1.2f}, {-6.9f, 1, 1.9f}, 400},
                           {"Bank Drop", {-28, 1, 30.4f}, {-9, 3, 36}, {-28, 0, 16}, {-9, .4f, 27.5f}, 350},
                           {"Terrace to Park", {-9, 1, 31}, {-5.5f, 3, 38.5f}, {-5.9f, 0, 29}, {4, .4f, 39}, 300},
                           {"Funbox Transfer", {15.3f, .3f, 22}, {19, 2.5f, 28}, {24.7f, 0, 22}, {34, 1.2f, 28}, 350},
                           {"Funbox Transfer", {24.6f, .3f, 22}, {28.5f, 2.5f, 28}, {9, 0, 22}, {18.9f, 1.2f, 28}, 350},
                           {"Loading Dock Drop", {39.5f, .9f, -11.5f}, {54, 2.5f, -9.4f}, {38, -.1f, -9.7f}, {56, .3f, 5}, 200},
                           {"Library Steps Gap", {773.5f, 1.2f, 438}, {777, 3.4f, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 600},
                           {"Library Double Set", {755, 2.4f, 438}, {771.8f, 5, 477}, {778.7f, -.1f, 434}, {796, .5f, 481}, 1500},
                           {"Post Office Gap", {242, 1.6f, 1002}, {246, 3.2f, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 700},
                           {"Post Office Double Set", {220, 3.3f, 1002}, {240.6f, 6, 1053}, {248.6f, -.1f, 998}, {268, .5f, 1057}, 2000},
                           {"Twelve Stair Gap", {718, 2, -174}, {752, 4.5f, -166.6f}, {715, -.1f, -163.7f}, {755, .5f, -146}, 900},
                           {"Twelve Stair Gap", {718, 2, -214}, {752, 4.5f, -206}, {715, -.1f, -234}, {755, .5f, -216.3f}, 900},
                           {"Rink Side Gap", {745.2f, 2, -187}, {756, 4.5f, -175}, {726, -.1f, -190}, {742.6f, .5f, -172}, 900},
                           {"Church Steps Gap", {807.6f, 1.3f, -288}, {818, 3.5f, -244}, {788, -.1f, -292}, {805.2f, .5f, -240}, 600},
                           {"Zoo Gate Gap", {768, 1.3f, -1120}, {777.8f, 3.5f, -1110}, {780.2f, -.1f, -1124}, {796, .5f, -1106}, 600},
                           {"Marble Steps Gap", {1341, 1, -500}, {1351, 3, -489}, {1338, -.1f, -487.5f}, {1354, .5f, -472}, 500},
                           {"Marble Steps Gap", {1356.9f, 1, -486}, {1368, 3, -474}, {1338, -.1f, -489}, {1355.4f, .5f, -471}, 500},
                           {"Arena Steps Gap", {379, 1, 1015.6f}, {391, 3, 1026}, {376, -.1f, 1000}, {394, .5f, 1014.1f}, 500},
                           {"Arena Steps Gap", {379, 1, 1029}, {391, 3, 1039.4f}, {376, -.1f, 1040.9f}, {394, .5f, 1055}, 500},
                           {"Angel Steps Gap", {529, 4.5f, -1172.6f}, {559, 7, -1160}, {526, 2.3f, -1191}, {562, 2.8f, -1176.6f}, 1000},
                           {"Angel Steps Gap", {531, 2.3f, -1192.6f}, {557, 4.5f, -1180}, {526, 1.2f, -1212}, {562, 1.8f, -1194.3f}, 500}};

struct Combo {
  bool on = false;
  std::vector<std::string> names;
  float base = 0;
  int mult = 0;
  float timer = 0;
  int rail = -1;
};
struct TrickRec {
  bool valid = false, bail = false;
  long t0 = 0, t1 = 0;
  std::string title;
  long pts = 0;
  struct Ev {
    long t;
    int type;
  };
  std::vector<Ev> ev;
};  // ev: 0 pop 1 flip 2 grind 3 land 4 bail 5 grind end

enum SkState { SK_GROUND, SK_AIR, SK_GRIND, SK_BAIL };
struct Skater {
  vec3 pos{-33, 0, -1}, vel, up{0, 1, 0}, n{0, 1, 0};
  float yaw = 0;
  int stance = 1;
  SkState st = SK_GROUND;
  Rng r{99};
  float steer = 0, crouch = 0, pushT = -1, airT = 0, spin = 0, spinV = 0, visY = 0, landT = 9, landAmt = 0, tl = 1, bailT = 0, fade = 1, pitchV = 0, wet = 0,
        brakeT = 0, airTop = 0;
  bool charging = false, vert = false, boardRev = false, popped = false, align = false;
  vec3 takeoff;
  const FlipDef *flip = nullptr, *flipBuf = nullptr;
  float flipT = 0, flipDur = 0, flipBufT = 0, popBufT = 0;
  int flipN = 0, airTricks = 0, bare = 0;
  float grabT = 0;
  int grab = 0;
  bool grabScored = false;
  float grabW = 0;
  float catchT = 9;
  int rail = -1, lastRail = -1, gType = 0, wantMod = 0, vertQ = -1;
  float gs = 0, gv = 0, gdir = 1, bal = 0, balV = 0, gT = 0, gYaw = 0, noGrind = 0, vertU = 0, aimYaw = 0;
  vec3 snapO, press;
  bool manual = false, manDead = false, manNew = true, manW = false, manS = false;
  float mBal = 0, mBalV = 0, mT = 0, tired = 0;  // tired: balance seconds already spent in this combo
  int tow = -1, towCan = -1, towN = 0;
  uint32_t towGen = 0;
  float towT = 0, towU = 0, towV = 0, towA = 0, towD = 0, towYaw = 0, towBuf = 0, towOff = 9;
  vec3 towP;  // tow: the car held on to by its rear bumper, towCan: the one within reach. U, V: how far to the side and how fast, A: arm stretched out, D:
              // metres pulled, N: milestones passed, P: the hand
  int over = -1, hops = 0;  // the kind of vehicle this jump has passed above; how often it has bounced off bodywork
  struct Safe {
    vec3 p;
    float yaw;
  };
  std::vector<Safe> trail;
  float safeT = 0, resetT = 9;  // recent spots on open ground, newest last
  Combo cb;
  long score = 0, best = 0, shown = 0;
  std::vector<Popup> pops;
  std::string banner;
  float bannerT = 9;
  int bannerKind = 0;
  std::vector<std::string> recent, spots;
  TrickRec rec, last;
  long tick = 0;
  float lastBankT = 99, idle = 0;
  float shake = 0;
  Pose pose = restPose();
  quat qv, bq;
  vec3 bpos;
  Skel sk;
  vec3 body{0, 1, 0}, look{1, 0, 0};
  vec3 rp[J_N], rq[J_N];
  struct {
    vec3 p, v, w;
    quat q;
  } loose;

  // ---- scoring ----
  void popup(const std::string &s, vec4 c, float size = 26, float life = 1.5f) {
    pops.push_back({s, 0, life, c, size});
    if (pops.size() > 5) pops.erase(pops.begin());
  }
  void event(int type) {
    if (rec.valid) rec.ev.push_back({tick, type});
  }
  void beginRec() {
    if (!cb.on && !(rec.valid && st == SK_AIR)) {
      rec = TrickRec();
      rec.valid = true;
      rec.t0 = tick;
    }
  }
  std::string comboTitle() const {
    std::string t;
    for (size_t i = 0; i < cb.names.size() && i < 6; i++) t += (i ? " + " : "") + cb.names[i];
    if (cb.names.size() > 6) t += " ...";
    return t;
  }
  // The same trick again within the last few is worth less each time, and its third showing in a combo adds no multiplier.
  void trick(const std::string &name, float pts, bool fresh = true) {
    if (!cb.on) {
      cb = Combo();
      cb.on = true;
      tired = 0;
      bare = 0;
    }
    float k = std::max(.4f, powf(.82f, (float)std::count(recent.begin(), recent.end(), name)));
    recent.push_back(name);
    if (recent.size() > 14) recent.erase(recent.begin());
    int p = std::max(5, (int)lroundf(pts * k / 5) * 5);
    cb.base += p;
    if (fresh && std::count(cb.names.begin(), cb.names.end(), name) < 2) cb.mult++;
    cb.names.push_back(name);
    cb.timer = COMBO_T;
    popup(name + "  +" + std::to_string(p), {1, .95f, .82f, 1}, 26);
  }
  void bank() {
    if (!cb.on) return;
    long v = (long)cb.base * std::max(1, cb.mult);
    score += v;
    best = std::max(best, v);
    int m = cb.mult;
    lastBankT = 0;
    last.title = rec.title = comboTitle();
    last.pts = rec.pts = v;
    if (v >= 100) {
      const char *w = v >= 20000 ? "LEGENDARY!  " : v >= 8000 ? "UNREAL!  " : v >= 2500 ? "SICK!  " : v >= 900 ? "SOLID!  " : v >= 300 ? "NICE!  " : "";
      banner = m > 1 ? fmt("%s%s x %d = %s", w, commas((long)cb.base).c_str(), m, commas(v).c_str()) : fmt("%s+%s", w, commas(v).c_str());
      bannerT = 0;
      bannerKind = v >= 2500 ? 2 : 1;
    }
    if (v >= 300) snd.play(SX_BANK, .5f, 0, v >= 2500 ? 1.19f : 1);
    if (v >= 1500)
      life.cheer(pos, sat(v / 6000.f + .3f));
    else if (v >= 100)
      life.admire(pos);
    cb = Combo();
    manNew = true;
  }
  void saveRec(bool bail, const char *why = "Ollie") {
    if (!rec.valid) return;
    rec.t1 = tick;
    rec.bail = bail;
    rec.title = comboTitle();
    if (rec.title.empty()) rec.title = why;
    rec.pts = (long)cb.base * std::max(1, cb.mult);
    last = rec;
  }

  // ---- helpers ----
  float boardYaw() const { return yaw + (stance < 0 ? PI : 0); }
  vec3 fwd() const { return norm(projPlane(yawDir(yaw), n)); }
  static float yawOn(vec3 t, vec3 nn) {
    vec3 h = nn.y > .15f ? t - nn * (t.y / nn.y) : t;
    return atan2f(h.z, h.x);
  }  // the heading whose projection on the plane nn runs along t
  void fakie() {
    yaw = wrapPi(yaw + PI);
    stance = -stance;
  }
  void setY(float y) {
    visY += pos.y - y;
    pos.y = y;
  }  // move the physics point, let the picture catch up
  static int quarterAt(vec3 p) {
    int r = -1;
    W.near(p.x, p.z, .1f, [&](int i, const Solid &o) {
      float u, v;
      if (o.t == SOL_QUARTER && o.local(p.x, p.z, u, v)) {
        r = i;
        return true;
      }
      return false;
    });
    return r;
  }
  // Push p out of walls. Overlap that this tick's motion did not cause (a riser just dropped off) eases out instead of jumping.
  bool walls(vec3 &p, float rad, float step, float h, vec3 &wn, int ignore) const {
    vec3 q = p;
    if (!W.collide(q, rad, step, h, wn, ignore)) return false;
    vec3 d = q - p;
    float l = len(d), mx = .015f + 1.2f * DT * std::max(0.f, -dot(vel, wn));
    if (l > mx) d *= mx / l;
    p += d;
    return true;
  }
  static int deckOf(int q) {
    return q >= 0 && W.sol[q].t == SOL_QUARTER ? q + 1 : -1;
  }  // a quarter pipe's platform is the next solid; it must not act as a wall while riding up
  void toAir(bool pop) {
    st = SK_AIR;
    tow = over = -1;
    hops = 0;
    airT = 0;
    spin = 0;
    spinV = 0;
    popped = pop;
    airTricks = 0;
    grabT = 0;
    grab = 0;
    grabScored = false;
    takeoff = pos;
    airTop = pos.y;
    vert = false;
    align = false;
    manual = false;
    manNew = true;
    pushT = -1;
    catchT = 9;
    flipBuf = nullptr;
    popBufT = 0;
    charging = false;
    crouch = 0;
    tl = 1;
  }
  void pop(float c) {
    beginRec();
    bool slope = n.y > .75f;
    float vy = lerp(3.55f, 5.35f, sat(c));
    vec3 nn = n;
    int si = W.ground(pos.x, pos.z, pos.y + .1f).id;
    if (si >= 0 && W.sol[si].t == SOL_QUARTER &&
        dot(vel, vec3{W.sol[si].cs, 0, W.sol[si].sn}) >
            .8f) {  // popping anywhere on the way up a transition keeps its speed, turned upwards, and adds height at the lip
      const Solid &q = W.sol[si];
      vec3 o{q.cs, 0, q.sn};
      float k = dot(vel, o), rise = 2 * GRAV * std::max(0.f, q.yb - pos.y), e = k * k + vel.y * vel.y - rise, b = vy * .45f;
      vel -= o * k;
      vel.y = e > 0 ? sqrtf((sqrtf(e) + b) * (sqrtf(e) + b) + rise) : sqrtf(std::max(0.f, e + rise)) + b * .5f;
    } else {
      vel += slope ? norm(n * .35f + vec3{0, .65f, 0}) * vy : vec3{0, vy * .5f, 0};
      if (slope) vel.y = std::max(vel.y, 1.5f);
    }
    toAir(true);
    launchVert(nn, si);
    event(0);
    pitchV = 1;
    snd.play(SX_POP, .55f + .35f * c, 0, r.r(.94f, 1.06f));
  }
  // Leaving a quarter pipe upwards: stay over the transition and come back down on it.
  bool launchVert(vec3 nn, int si) {
    if (si < 0 || W.sol[si].t != SOL_QUARTER) return false;
    const Solid &q = W.sol[si];
    float u, v;
    q.local(pos.x, pos.z, u, v, .3f);
    vec3 o{q.cs, 0, q.sn};
    if (vel.y < .8f || dot(vel, o) < -1.5f) return false;
    vec3 al = projPlane(vel, o);
    float ap = pos.y + vel.y * vel.y / (2 * GRAV);
    if (popped && len(flat(al)) > 3.2f && ap > q.yb - .45f && ap < q.yb + .15f)
      vel.y = sqrtf(2 * GRAV * std::max(.05f, q.yb + .16f - pos.y));  // a carve that nearly makes the coping gets there
    vert = true;
    vertQ = si;
    up = nn;
    vertU = pos.y + vel.y * vel.y / (2 * GRAV) > q.yb + .12f ? q.hx - .34f : std::max(-q.hx, u - .25f);
    return true;
  }
  void vertPath(bool toDeck) {  // steer the drift so the way down meets the ramp just under the lip (or the deck, holding S)
    const Solid &q = W.sol[vertQ];
    float u, v;
    q.local(pos.x, pos.z, u, v);
    if (fabsf(v) > q.hz) {
      vert = false;
      return;
    }
    float t1 = vertU;
    if (toDeck && vertU > 0 && airTop > q.yb + .1f) t1 = q.hx + .5f;
    vec3 o{q.cs, 0, q.sn};
    float dy = pos.y - q.top(t1), k = vel.y * vel.y + 2 * GRAV * dy, t = k > 0 ? (vel.y + sqrtf(k)) / GRAV : 0, now = dot(vel, o);
    vel += o * (damp(now, clampf((t1 - u) / std::max(t, .10f), -2.2f, 2.2f), 14, DT) - now);
  }
  void startFlip(const FlipDef &f) {
    flip = &f;
    flipT = 0;
    flipDur = f.dur;
    flipN = 1;
    event(1);
    snd.play(SX_WHOOSH, .5f);
  }
  void flipKey(const FlipDef &f) {  // airborne key press: start, extend to a double or triple, or keep it for the next pop
    if (!flip) {
      if (tl < f.dur * .40f) {
        flipBuf = &f;
        flipBufT = .3f;
      } else
        startFlip(f);
      return;
    }
    float ext = f.dur * .62f;
    if (flip == &f && flipN < 3 && flipT < flipDur * .75f && flipDur + ext - flipT < tl * 1.3f) {
      flipN++;
      flipDur += ext;
      event(1);
      snd.play(SX_WHOOSH, .5f, 0, 1.15f);
    }
  }
  void endFlip() {
    if (!flip) return;
    if (fmodf(fabsf(flip->shove) * flipN * 2, 2) > .5f) boardRev = !boardRev;
    const char *mul[] = {"", "", "Double ", "Triple "};
    trick(std::string(mul[flipN]) + flip->name, flip->pts * (flipN == 1 ? 1.f : flipN == 2 ? 2.4f : 4.2f));
    airTricks++;
    flip = nullptr;
    catchT = 0;
    snd.play(SX_CATCH, .5f);
  }

  // ---- bail ----
  void bail(const char *why) {
    if (st == SK_BAIL) return;
    bool fresh = !cb.on && st != SK_AIR;
    beginRec();
    if (fresh) rec.t0 = std::max(0L, tick - 50);
    event(4);
    saveRec(true, why);
    st = SK_BAIL;
    tow = -1;
    bailT = 0;
    vec3 v = vel;
    if (len(v) > 10) v = norm(v) * 10;
    vec3 h = flat(v) + yawDir(yaw) * .01f, ax = norm(cross(vec3{0, 1, 0}, h));
    float tum = 1.0f + .32f * std::min(len(h), 7.f);
    for (int i = 0; i < J_N; i++) {
      rp[i] = sk.j[i];
      vec3 rel = sk.j[i] - sk.j[J_PELVIS], q = v * .85f + cross(ax, rel) * tum + vec3{0, .7f, 0} + r.dir() * .3f;
      rq[i] = rp[i] - q * DT;
    }
    loose.p = bpos;
    loose.q = bq;
    loose.v = v * .7f + vec3{r.r(-1.2f, 1.2f), 1.8f, r.r(-1.2f, 1.2f)};
    loose.w = r.dir() * 7;
    if (cb.on && cb.base >= 50) popup("COMBO LOST", {1, .35f, .25f, 1}, 24);
    cb = Combo();
    banner = why;
    bannerT = 0;
    bannerKind = 3;
    flip = nullptr;
    grab = 0;
    manual = false;
    charging = false;
    rail = -1;
    snd.play(SX_BAIL, .9f);
    shake = .5f;
    vel = {0, 0, 0};
  }
  // Somebody in the way, `to` from here: a shoulder at an angle costs speed, only a head-on hit at speed puts him on the ground.
  void bump(vec3 to) {
    const float v = len(vel);
    const vec3 f = norm(flat(vel) + yawDir(yaw) * .01f), rt{-f.z, 0, f.x};
    const float side = dot(norm(to + f * .001f), rt), ah = dot(norm(to + f * .001f), f);
    if (st != SK_AIR && (fabsf(side) > .45f || v < 4.2f || ah < .3f)) {
      if (st == SK_GRIND) {
        gv *= .8f;
        bal += .25f * sgn(side);
        return;
      }
      vel *= .72f;
      yaw -= sgn(side) * .22f;
      if (tow < 0) vel = fwd() * len(vel);
      if (v > 2) popup("Excuse me!", {1, .9f, .6f, 1}, 20, 1);
      snd.play(SX_CURB, .4f, 0, .7f);
      shake = std::max(shake, .1f);
      return;
    }
    if (v > 3.2f)
      bail("Watch the people!");
    else
      vel *= .4f;
  }
  bool inWater(vec3 p) const { return (p.y < W.fountainY && len(flat(p - W.fountain)) < W.fountainR - .5f) || p.y < waterY(p.x, p.z); }
  void ragdoll() {
    static const int C[][2] = {{0, 1},   {1, 2},   {2, 3},   {3, 4},  {2, 4},  {1, 5},   {1, 8},   {2, 5},   {2, 8},   {5, 8},   {5, 6},
                               {6, 7},   {8, 9},   {9, 10},  {0, 11}, {0, 14}, {11, 14}, {11, 12}, {12, 13}, {14, 15}, {15, 16}, {13, 17},
                               {16, 18}, {12, 17}, {15, 18}, {5, 11}, {8, 14}, {5, 14},  {8, 11},  {1, 11},  {1, 14},  {1, 3},   {0, 2}};
    static const float RAD[J_N] = {.13f, .14f, .07f, .11f, .06f, .07f, .05f, .04f, .07f, .05f, .04f, .10f, .07f, .06f, .10f, .07f, .06f, .035f, .035f};
    static float L[33];
    if (bailT < DT * 1.5f)
      for (int i = 0; i < 33; i++) L[i] = len(sk.j[C[i][0]] - sk.j[C[i][1]]);
    float g2 = GRAV * DT * DT, keep = bailT > 1.0f ? .982f : .9990f, vmax = 12 * DT;
    for (int i = 0; i < J_N; i++) {
      vec3 v = (rp[i] - rq[i]) * keep;
      float l = len(v);
      if (l > vmax) v *= vmax / l;
      bool wtr = inWater(rp[i]);
      if (wtr) v *= .95f;
      rq[i] = rp[i];
      rp[i] += v + vec3{0, wtr ? g2 * .5f : -g2, 0};
    }
    auto minD = [&](int a, int b, float m) {
      vec3 d = rp[b] - rp[a];
      float l = len(d);
      if (l < m && l > 1e-5f) {
        d *= .5f * (l - m) / l;
        rp[a] += d;
        rp[b] -= d;
      }
    };
    auto hinge = [&](int a, int k, int c, vec3 f, float lim) {
      float e = lim - dot(rp[k] - (rp[a] + rp[c]) * .5f, f);
      if (e > 0) {
        rp[k] += f * (e * .4f);
        rp[a] -= f * (e * .2f);
        rp[c] -= f * (e * .2f);
      }
    };  // knees bend forward, elbows back
    for (int it = 0; it < 10; it++) {
      for (int i = 0; i < 33; i++) {
        vec3 &a = rp[C[i][0]], &b = rp[C[i][1]];
        vec3 d = b - a;
        float l = len(d);
        if (l < 1e-5f) continue;
        d *= .5f * (l - L[i]) / l;
        a += d;
        b -= d;
      }
      vec3 f = norm(cross(rp[J_CHEST] - rp[J_PELVIS], rp[J_HIPR] - rp[J_HIPL]));
      hinge(J_HIPL, J_KNL, J_ANL, f, .01f);
      hinge(J_HIPR, J_KNR, J_ANR, f, .01f);
      vec3 fc = norm(cross(rp[J_NECK] - rp[J_CHEST], rp[J_SHR] - rp[J_SHL]));
      hinge(J_SHL, J_ELL, J_HAL, -fc, -.04f);
      hinge(J_SHR, J_ELR, J_HAR, -fc, -.04f);
      minD(J_HIPL, J_ANL, .36f);
      minD(J_HIPR, J_ANR, .36f);
      minD(J_CHEST, J_KNL, .32f);
      minD(J_CHEST, J_KNR, .32f);
      minD(J_CHEST, J_ANL, .50f);
      minD(J_CHEST, J_ANR, .50f);
      minD(J_ANL, J_ANR, .16f);
      minD(J_KNL, J_KNR, .16f);
      minD(J_SHL, J_HAL, .22f);
      minD(J_SHR, J_HAR, .22f);
      minD(J_HEAD, J_HAL, .17f);
      minD(J_HEAD, J_HAR, .17f);
      minD(J_CHEST, J_HAL, .19f);
      minD(J_CHEST, J_HAR, .19f);
      minD(J_PELVIS, J_HAL, .2f);
      minD(J_PELVIS, J_HAR, .2f);
      minD(J_HEAD, J_KNL, .24f);
      minD(J_HEAD, J_KNR, .24f);
    }
    const Vehicle *body_[4];
    int nb = 0;
    for (auto &c : cars.v)
      if (nb < 4 && carNear(c, pos, 1.4f)) body_[nb++] = &c;
    for (int i = 0; i < J_N; i++) {  // contacts change the velocity only by the impact, never by the push out
      vec3 &p = rp[i], v = p - rq[i], pn;
      float rd = RAD[i];
      Ground g = W.ground(p.x, p.z, p.y + .35f);
      int ramp = g.n.y < .999f ? g.id : -1;
      if (ramp < 0 && g.y > p.y - rd + .13f) g = W.ground(p.x, p.z, p.y - rd + .13f);
      auto touch = [&](vec3 nn, float mu) {
        float vn = dot(v, nn);
        if (vn >= 0) return;
        vec3 vt = v - nn * vn;
        float l = len(vt), cut = mu * (g2 - vn);
        v = vt * (l > cut ? 1 - cut / l : 0) - nn * (vn * .18f);
      };
      if (g.y + rd > p.y) {
        p.y = g.y + rd;
        touch(g.n, .62f);
      }
      vec3 b = p;
      b.y -= rd;
      if (W.collide(b, rd, .12f, rd * 2, pn, ramp)) {
        p.x = b.x;
        p.z = b.z;
        touch(pn, .3f);
      }
      for (int k = 0; k < nb; k++)
        if (float dp = carBall(*body_[k], p, rd, pn); dp > 0) {
          vec3 cv = carVel(*body_[k], p) * DT;
          p += pn * std::min(dp, .06f);
          v -= cv;
          touch(pn, .35f);
          v += cv;
        }
      rq[i] = p - v;
      sk.j[i] = p;
    }
    pos = rp[J_PELVIS];
    tumbleBoard();
  }
  // The dropped board is a small rigid body: wheels, nose, tail and deck corners are its contact points.
  void tumbleBoard() {
    static const vec3 K[] = {{.215f, 0, .09f},  {.215f, 0, -.09f},   {-.215f, 0, .09f},    {-.215f, 0, -.09f},   {.40f, .135f, 0},
                             {-.40f, .135f, 0}, {.24f, .115f, .10f}, {.24f, .115f, -.10f}, {-.24f, .115f, .10f}, {-.24f, .115f, -.10f}};
    const vec3 com{0, .085f, 0};
    vec3 &p = loose.p, &v = loose.v, &w = loose.w;
    quat &q = loose.q;
    v.y -= GRAV * DT;
    p += v * DT;
    float wl = len(w);
    if (wl > 14) {
      w *= 14 / wl;
      wl = 14;
    }
    if (wl > 1e-3f) {
      vec3 c = p + qrot(q, com);
      q = qnorm(qmul(qaxis(w / wl, wl * DT), q));
      p = c - qrot(q, com);
    }
    v *= .9993f;
    w *= .997f;
    int hits = 0;
    float lift = 0;
    auto invI = [&](vec3 t) {
      vec3 l = qrot(qconj(q), t);
      return qrot(q, l * vec3{70, 15, 16});
    };
    for (int i = 0; i < 10; i++) {
      vec3 a = qrot(q, K[i] - com), x = p + qrot(q, K[i]);
      Ground g = W.ground(x.x, x.z, x.y + .15f);
      float pen = g.y - x.y;
      if (pen <= 0) continue;
      hits++;
      lift = std::max(lift, pen);
      vec3 rel = v + cross(w, a);
      float vn = dot(rel, g.n);
      if (vn >= 0) continue;
      float j = -vn * (vn < -.8f ? 1.32f : 1) / (1 + dot(cross(invI(cross(a, g.n)), a), g.n));
      if (vn < -1.6f) snd.play(SX_CURB, .3f, 0, r.r(1.2f, 1.6f));
      v += g.n * j;
      w += invI(cross(a, g.n * j));
      rel = v + cross(w, a);
      vec3 vt = projPlane(rel, g.n), roll = qrot(q, {1, 0, 0});
      if (i < 4 && qrot(q, {0, 1, 0}).y > .7f) vt = vt - roll * (dot(vt, roll) * .985f);
      float l = len(vt);
      if (l < 1e-4f) continue;
      vec3 t = vt / l;
      float jt = std::min(.55f * j, l / (1 + dot(cross(invI(cross(a, t)), a), t)));
      v -= t * jt;
      w -= invI(cross(a, t * jt));
    }
    p.y += lift * .6f;
    vec3 bu = qrot(q, {0, 1, 0}), bx = qrot(q, {1, 0, 0});
    if (hits && fabsf(bu.y) < .6f && fabsf(bx.y) < .5f)
      w += bx * (dot(cross(bu, vec3{0, bu.y > .15f ? 1.f : -1.f, 0}), bx) * 48 * DT);  // balanced on its edge it topples
    if (bailT > .2f)
      for (int j : {J_PELVIS, J_CHEST, J_HEAD, J_KNL, J_KNR, J_ANL, J_ANR}) {
        vec3 c = p + bx * clampf(dot(rp[j] - p, bx), -.35f, .35f), d = flat(c - rp[j]);
        float l = len(d);
        if (l < .19f && l > 1e-3f && fabsf(c.y - rp[j].y) < .25f) {
          p += d * (std::min(.19f - l, .012f) / l);
          v += d * (4 * DT / l);
        }
      }  // and it slides out from under him
    if (hits && bu.y < -.5f) {
      v *= .965f;
      w *= .965f;
    }  // grip tape drags
    if (hits >= 2 && len(v) < .5f && len(w) < 1.6f) {
      v *= .93f;
      w *= .90f;
    }
    vec3 b = p, pn;
    if (inWater(p)) {
      v *= .96f;
      w *= .95f;
      v.y += GRAV * DT * 1.25f;
    }
    if (W.collide(b, .16f, .12f, .2f, pn)) {
      p.x = b.x;
      p.z = b.z;
      float vn = dot(v, pn);
      if (vn < 0) v -= pn * (vn * 1.35f);
    }
    bpos = p;
    bq = q;
  }
  void respawn(vec3 p, float y) {
    pos = p;
    pos.y = W.ground(p.x, p.z, p.y + .5f).y;
    vel = {0, 0, 0};
    yaw = y;
    st = SK_GROUND;
    up = n = body = {0, 1, 0};
    stance = 1;
    flip = flipBuf = nullptr;
    popBufT = 0;
    crouch = 0;
    charging = false;
    steer = 0;
    vert = false;
    manual = manDead = false;
    manNew = true;
    rail = lastRail = -1;
    pose = restPose();
    boardRev = false;
    visY = 0;
    landT = 9;
    pushT = -1;
    qv = qbasis(yawDir(boardYaw()), up);
    fade = 0;
    cb = Combo();
    rec = TrickRec();
    airT = 0;
    spin = spinV = 0;
    grab = 0;
    grabW = 0;
    look = yawDir(yaw);
    trail.assign(1, {pos, yaw});
    safeT = 0;
    tow = towCan = -1;
    towA = 0;
    animate();
  }
  // The sidewalk nearest to p: where R puts someone who is stuck. False if there is no street within 90 m.
  static bool sidewalk(vec3 &p, float &y) {
    float s0;
    int l = gMap.nearest(p, &s0, {0, 0, 0}, false, 90);
    if (l < 0) return false;
    for (float ds : {0.f, 6.f, -6.f, 14.f, -14.f, 26.f, -26.f}) {
      vec3 d, c = gMap.at(l, s0 + ds, &d), r{-d.z, 0, d.x};
      for (float side : {1.f, -1.f})
        for (float o = 2; o < 22; o += .5f) {
          vec3 q = c + r * (side * o), a, n;
          q.y = W.ground(q.x, q.z, c.y + 1.2f).y;
          float up = q.y - c.y;
          if (up > .5f || up < -.5f) break;
          if (up < .08f) continue;
          q += r * (side * 1.6f);
          q.y = W.ground(q.x, q.z, c.y + .8f).y;
          a = q;
          if (q.y - c.y < .08f || W.collide(a, .35f, .1f, 1.7f, n)) break;
          p = q;
          y = atan2f(d.z, d.x);
          return true;
        }
    }
    return false;
  }
  void respawnNear() {  // go back about a second along the way here, facing open ground
    Safe s{pos, yaw};
    for (int i = (int)trail.size() - 1; i >= 0; i--) {
      s = trail[i];
      if ((int)trail.size() - i >= 4 && len(flat(s.p - pos)) > 2.6f) break;
    }
    if (waterY(s.p.x, s.p.z) > s.p.y) sidewalk(s.p, s.yaw);
    float bd = -1, by = s.yaw;
    for (float a : {0.f, .5f, -.5f, 1.f, -1.f, 1.6f, -1.6f, 2.4f, -2.4f, PI}) {
      float d = W.ray(s.p + vec3{0, .3f, 0}, yawDir(s.yaw + a), 9, true);
      if (d > bd + 1) {
        bd = d;
        by = s.yaw + a;
      }
      if (d > 7) break;
    }
    respawn(s.p, wrapPi(by));
  }

  // ---- grinding ----
  // An edge can take the board from further away on the outside than from its own top surface.
  static float reach(const Rail &q, vec3 off, vec3 d, float out) { return q.side && dot(off, cross(d, vec3{0, 1, 0})) * q.side > 0 ? q.in : out; }
  bool edgeOk(int i, float y) const {
    return !(i == lastRail && noGrind > 0) && (popped || align || vert || y < takeoff.y - .12f);
  }  // rolling off a ledge must not catch that ledge
  // If this jump is clearly aimed at an edge, bend the flight gently so the board comes down on it with some of it left to grind. Returns the time to contact.
  float seekRail() {
    float sp = len(flat(vel));
    if (sp < 1.6f) return 9;
    vec3 f = flat(vel) / sp, acc;
    float bc = 1.7f, bt = 9;
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      for (size_t k = 1; k < q.p.size(); k++) {
        vec3 a = q.p[k - 1], e = q.p[k] - a;
        float L = q.d[k] - q.d[k - 1];
        if (L < .01f) continue;
        vec3 d = e / L, m = pos - a;
        if (dot(m, m) > (L + 9) * (L + 9) || fabsf(dot(f, d)) < .80f * len(flat(d)) || !edgeOk((int)i, a.y)) continue;
        float vd = dot(vel, d), lo = std::min(.2f, L * .5f), hi = std::max(L - .35f, L * .5f);
        for (float t = .07f; t < 1; t += .07f) {
          if (vel.y - GRAV * t - vd * d.y > .3f) continue;
          vec3 P = pos + vel * t + vec3{0, -.5f * GRAV * t * t, 0};
          float u = clampf(dot(P - a, d), lo, hi), left = vd > 0 ? q.total - q.d[k - 1] - u : q.d[k - 1] + u;
          vec3 c = a + d * u, er = c - P;
          if (er.y > .8f || er.y < -1.3f || len(flat(er)) > reach(q, P - c, d, .8f)) continue;
          float w = 2 / (t * t), ah = w * len(flat(er)), ay = w * er.y;
          if (ah > 9 || ay > 4.5f || ay < -13) continue;
          float cost = ah / 9 + fabsf(ay) / 13 + t * .3f + (q.closed ? 0 : .7f * (1 - std::min(1.f, left / std::min(3.f, q.total * .75f))));
          if (cost < bc) {
            bc = cost;
            bt = t;
            acc = er * w;
          }
        }
      }
    }
    if (bt < 9) vel += acc * DT;
    return bt;
  }
  bool tryGrind() {
    float bc = 1e9f, bs = 0;
    int bi = -1;
    vec3 bd;
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      for (size_t k = 1; k < q.p.size(); k++) {
        vec3 a = q.p[k - 1], e = q.p[k] - a;
        float L = q.d[k] - q.d[k - 1];
        if (L < .01f) continue;
        vec3 d = e / L;
        float t = dot(pos - a, d);
        if (t < -.25f || t > L + .1f || !edgeOk((int)i, a.y)) continue;
        t = clampf(t, 0, L);
        vec3 c = a + d * t;
        float dy = pos.y - c.y, dx = len(flat(pos - c)), al = fabsf(dot(vel, d));
        if (dy < -AIR_STEP || dy > .10f || dx > reach(q, pos - c, d, q.surf == SF_METAL ? .50f : .42f)) continue;
        if (vel.y - dot(vel, d) * d.y > .5f || al < (vert ? 3.2f : 1.3f) || al < (vert ? .62f * len(vel) : .57f * len(flat(vel)))) continue;
        float cost = dx + fabsf(dy) * .5f;
        if (cost < bc) {
          bc = cost;
          bi = (int)i;
          bs = q.d[k - 1] + t;
          bd = d;
        }
      }
    }
    if (bi < 0) return false;
    if (flip) {
      if (flipT < flipDur * .72f) return false;
      endFlip();
    }
    scoreSpin();
    gdir = dot(vel, bd) >= 0 ? 1.f : -1.f;
    float ry = atan2f(bd.z * gdir, bd.x * gdir), a = wrapPi(yaw - ry);
    if (fabsf(a) > PI / 2) {
      fakie();
      a = wrapPi(yaw - ry);
    }
    startGrind(bi, bs, a);
    return true;
  }
  void startGrind(int bi, float bs, float a) {
    const Rail &q = W.rails[bi];
    vec3 d, c = q.at(bs, &d);
    beginRec();
    rail = bi;
    gs = bs;
    gv = std::max(2.6f, fabsf(dot(vel, d)));
    gT = tired * .6f;
    bare = 0;
    bal = r.r(-.06f, .06f);
    balV = 0;
    st = SK_GRIND;
    vert = false;
    grab = 0;
    flipBuf = nullptr;
    snapO = pos - c;
    charging = false;
    crouch = 0;
    bool slide = fabsf(a) > .72f;
    static const char *nm[] = {"50-50 Grind", "5-0 Grind", "Nosegrind", "Boardslide", "Lipslide", "Noseslide"};
    static const float pt[] = {100, 150, 150, 160, 220, 180};
    gType = slide ? (wantMod < 0 ? 4 : wantMod > 0 ? 5 : 3) : (wantMod < 0 ? 1 : wantMod > 0 ? 2 : 0);
    gYaw = slide ? sgn(a) * PI / 2 : 0;
    visY += seat(gType);
    const bool again = cb.on && cb.rail == bi;
    trick(nm[gType], pt[gType] * (again ? .5f : 1), !again || !cb.mult);
    cb.rail = bi;
    airTricks++;
    event(2);
    bool mt = q.surf == SF_METAL;
    snd.play(mt ? SX_CLANK : SX_SCRAPE, .7f, 0, r.r(.9f, 1.1f));
    landT = 0;
    landAmt = .4f;
    if (q.name && std::find(spots.begin(), spots.end(), q.name) == spots.end()) {
      spots.push_back(q.name);
      cb.base += 250;
      popup(std::string("New spot: ") + q.name + "  +250", {.45f, 1, .75f, 1}, 22, 2.2f);
    }
  }
  bool nextRail(vec3 end, vec3 d) {  // two barriers set end to end are ground as one
    for (int i : W.railList(pos, 9)) {
      const Rail &q = W.rails[i];
      if ((int)i == rail || q.closed) continue;
      for (int e = 0; e < 2; e++) {
        vec3 qd, p = q.at(e ? q.total : 0, &qd);
        if (e) qd = -qd;
        if (dot(qd, d) > .93f && len(p - end) < .5f && fabsf(p.y - end.y) < .12f) {
          snapO += end - p;
          rail = cb.rail = (int)i;
          gdir = e ? -1.f : 1.f;
          gs = e ? q.total : 0;
          snd.play(q.surf == SF_METAL ? SX_CLANK : SX_SCRAPE, .4f);
          return true;
        }
      }
    }
    return false;
  }
  void leaveRail(float hop, float side) {
    visY -= seat(gType);
    vec3 d, p = W.rails[rail].at(gs, &d);
    d = d * gdir;
    vel = d * gv + norm(cross(d, vec3{0, 1, 0})) * side;
    vel.y = std::max(vel.y, vel.y * .3f) + hop;
    pos = p + snapO + vec3{0, .02f, 0} + flat(d) * .03f;
    lastRail = rail;
    noGrind = hop > 2 ? .22f : .45f;
    rail = -1;
    n = up = {0, 1, 0};
    event(5);
    float c = crouch;
    toAir(hop > 2);
    crouch = c * .5f;
    align = true;
  }
  static float seat(int type) {
    return type == 0 ? .045f : type <= 2 ? -.010f : .083f;
  }  // how far animate() sinks the board onto the edge; absorbed so entry and exit do not jump
  void popOut(float hop) {
    leaveRail(hop, steer * 1.9f);
    event(0);
    pitchV = 1;
    snd.play(SX_POP, .7f);
  }
  int scoreSpin() {
    float deg = fabsf(spin) * 180 / PI;
    int k = (int)((deg + 60) / 180) * 180;
    if (k >= 180) {
      static const float pt[] = {0, 100, 350, 800, 1400, 2200, 3200};
      bool fs = (spin < 0) == (stance > 0);
      trick(fmt("%s %d", fs ? "Frontside" : "Backside", k), pt[std::min(6, k / 180)]);
      airTricks++;
    }
    spin = 0;
    return k;
  }
  void land(const Ground &g) {
    vec3 nn = g.n;
    float vn = dot(vel, nn);
    vec3 tv = vel - nn * vn;
    float imp = -vn, before = cb.base;
    const char *why = nullptr;
    if (flip) {
      if (flipT < flipDur * .78f)
        why = "Didn't catch it!";
      else
        endFlip();
    }
    float ts = len(tv), off = 0;
    bool fak = false;
    if (ts > 1.3f) {
      float c = clampf(dot(norm(projPlane(yawDir(yaw), nn)), tv) / ts, -1, 1);
      fak = c < 0;
      off = acosf(fabsf(c));
    }
    if (!why && off > 1.10f) why = "Sideways landing!";
    if (!why && imp > 11.8f) why = "Too much air!";
    setY(g.y);
    if (why) {
      bail(why);
      return;
    }
    grab = 0;
    int sp = scoreSpin();
    if (fak) fakie();
    if (ts > 1.3f) yaw += wrapPi(yawOn(tv, nn) - yaw);
    bool sketchy = off > .60f, named = false;
    auto in = [](vec3 p, vec3 a, vec3 b) { return p.x >= a.x && p.x <= b.x && p.y >= a.y && p.y <= b.y && p.z >= a.z && p.z <= b.z; };
    for (auto &q : GAPS)
      if (in(takeoff, q.a0, q.a1) && in(pos, q.b0, q.b1)) {
        trick(q.name, (float)q.pts);
        airTricks++;
        named = true;
      }
    if (const float drop = takeoff.y - pos.y, far_ = len(flat(pos - takeoff)); !named && !vert && !hops && g.n.y > .9f) {
      if (drop > 1.8f) trick(drop > 3.4f ? "Leap of Faith" : "Big Drop", drop > 3.4f ? 600.f : 250.f), airTricks++;
      if (popped && far_ > 9) trick(far_ > 13 ? "Airmail" : "Long Haul", far_ > 13 ? 500.f : 200.f), airTricks++;
    }  // no name, still worth something
    if (over >= 0 && !hops) {
      trick(std::string("Over a ") + VEH[over].name, over == VK_BUS || over == VK_TRUCK ? 1000.f : over == VK_LIMO || over == VK_VAN ? 500.f : 300.f);
      airTricks++;
    }
    over = -1;
    if (airTricks == 0) {
      float over = vert ? airTop - W.sol[vertQ].yb : 0;
      if (over > .9f)
        trick("Big Air", 120);
      else if (over > .25f)
        trick("Lip Air", 50);
      else if (popped && airT > .3f)
        trick(airT > 1.25f ? "Big Ollie" : "Ollie", airT > 1.25f ? 120.f : 25.f);
    }
    if (cb.on) {
      cb.timer = std::max(.35f, COMBO_T - .18f * bare++);
      if (sketchy) /* hopping from trick to trick gets tighter; a grind or manual resets it */ {
        cb.base *= .8f;
        popup("Sketchy", {1, .7f, .3f, 1}, 20, 1);
      } else if (off < .16f && (sp >= 360 || cb.base - before >= 400)) {
        cb.base += 50;
        popup("Clean landing  +50", {.55f, 1, .7f, 1}, 20, 1);
      }
    }
    n = up = nn;
    st = SK_GROUND;
    vel = norm(projPlane(yawDir(yaw), nn)) * (ts * (sketchy ? .72f : .985f));
    landT = 0;
    landAmt = sat(imp / 7);
    snd.play(SX_LAND, .35f + .5f * landAmt, 0, r.r(.95f, 1.05f));
    shake = std::max(shake, landAmt * .12f);
    event(3);
    if (cb.on) saveRec(false);
    vert = false;
    lastRail = -1;
    noGrind = 0;
    fx.burst(pos + vec3{0, .03f, 0}, vel * .15f, (int)(8 * landAmt) + 2, .7f, {.7f, .66f, .6f}, .12f, .06f, 1, -.1f, .7f);
    if (g.surf == SF_WOOD) snd.play(SX_CURB, .4f, 0, .7f);
  }

  // ---- skitching: a hand on somebody's bumper ----
  // The car whose rear is within reach and not much faster or slower than the board.
  int bumper() const {
    int b = -1;
    float bd = 9;
    for (auto &c : cars.v) {
      if (!c.on || c.wrecked || c.driver == DR_NONE || c.driver == DR_PLAYER || c.s().cls != VC_CAR || fabsf(c.p.x - pos.x) > 9 || fabsf(c.p.z - pos.z) > 9 ||
          c.up().y < .85f || c.speed() < -.5f)
        continue;
      vec3 l = c.local(pos), h = c.s().half;
      float gap = -h.x - l.x, off = std::max(0.f, fabsf(l.z) - h.z);
      if (gap < -.4f || gap > 2.6f || off > .8f || fabsf(l.y) > .7f || len(flat(c.v - vel)) > 6.5f || dot(fwd(), c.fwd()) < .3f) continue;
      float d = gap + off * 2;
      if (d < bd) {
        bd = d;
        b = c.id;
      }
    }
    return b;
  }
  static const char *towName(int kind) {
    switch (kind) {
      case VK_CAB:
        return "Taxi Skitch";
      case VK_BUS:
        return "Bus Skitch";
      case VK_TRUCK:
      case VK_VAN:
        return "Truck Skitch";
      case VK_LIMO:
        return "Limo Skitch";
      case VK_POLICE:
        return "Cop Car Skitch";
      default:
        return "Skitch";
    }
  }
  void grabOn(int i) {
    const Vehicle &c = cars.v[i];
    beginRec();
    tow = i;
    towGen = c.gen;
    towT = towV = towA = towD = towBuf = 0;
    towN = 0;
    towU = clampf(c.local(pos).z, -c.s().half.z, c.s().half.z);
    towYaw = c.yaw();
    if (dot(yawDir(yaw), c.fwd()) < 0) fakie();
    pushT = -1;
    bare = 0;
    trick(towName(c.kind), c.kind == VK_POLICE ? 400.f : c.kind == VK_BUS || c.kind == VK_LIMO ? 200.f : 150.f);
    event(2);
    snd.play(SX_CLANK, .5f, 0, .8f);
  }
  // Coming down on a roof or a bonnet: the board takes off again.
  void hop(Vehicle &c, vec3 cv) {
    vel.y = std::max(vel.y, cv.y + clampf((cv.y - vel.y) * .5f, 2.7f, 3.8f));
    airTop = pos.y;
    if (!vert) vel += projPlane(flat(cv), yawDir(yaw)) * .3f;
    if (++hops <= 3) {
      trick(hops == 1 ? "Car Hop" : hops == 2 ? "Double Hop" : "Triple Hop", 120.f * hops);
      airTricks++;
    }
    event(0);
    snd.play(SX_CLANK, .5f, 0, .55f);
    shake = std::max(shake, .12f);
    if (hops == 1) cars.hurt(c.id, pos, {0, -1, 0}, .02f, DR_PLAYER);
  }
  void letGo(const char *why = nullptr) {
    if (tow < 0) return;
    tow = -1;
    towOff = 0;
    event(5);
    if (cb.on) {
      cb.timer = why ? .5f : COMBO_T;
      saveRec(false);
    }
    snd.play(SX_CATCH, .4f);
    if (why) popup(why, {1, .7f, .3f, 1}, 20, 1.2f);
  }
  // The car does the work. A and D swing across its tail, every bend throws outwards, and past the corner of the bumper the hand slips.
  void towed(const Input &in) {
    const Vehicle &c = cars.v[tow];
    const vec3 h = c.s().half;
    if (!c.on || c.gen != towGen || c.wrecked || c.up().y < .8f || c.speed() < -.8f) {
      letGo("Lost the bumper");
      return;
    }
    if (in.hit[K_ACT] || in.down[K_DOWN]) {
      letGo();
      return;
    }
    const float lim = h.z + .42f, v = len(flat(c.v)), rate = wrapPi(c.yaw() - towYaw) / DT;
    towYaw = c.yaw();
    towT += DT;
    towV += (steer * 4.8f + towU / lim * 1.5f * sat(v / 8) + sinf(towT * 1.9f + (float)(towGen & 7)) * .9f * sat(v / 10) - clampf(rate * v, -9, 9) * .62f -
             towV * 2.4f) *
            DT;
    towU += towV * DT;
    if (v < 1.5f) towU = clampf(towU, -h.z, h.z);
    bal = clampf(towU / lim, -1.05f, 1.05f);
    if (fabsf(bal) > 1) {
      vel += c.right() * towV;
      letGo("Lost the bumper");
      return;
    }
    vec3 goal = c.at({-h.x - .80f, 0, towU}), er = flat(goal - pos);
    float l = len(er);
    if (l > 3.2f || (towT > 1.2f && l > 1.7f)) {
      letGo("Lost the bumper");
      return;
    }
    towA = damp(towA, l < .7f ? 1.f : .25f, 10, DT);
    vec3 vw = flat(c.v) + er * (std::min(l * 7, 5.5f) / std::max(l, .01f));
    vel = damp(vel, vw, 16, DT);
    if (len(flat(vel)) > 1)
      yaw += wrapPi(atan2f(vel.z, vel.x) - yaw) * (1 - expf(-9 * DT));
    else
      yaw += wrapPi(c.yaw() - yaw) * (1 - expf(-3 * DT));
    float y = bodyTop(c.kind, -h.x * .98f);
    towP = c.at({-h.x + .05f, std::min(y - .17f, .95f), clampf(towU, -h.z + .16f, h.z - .16f)});
    towD += v * DT;
    if (v > 2) {
      if (!cb.on) {
        beginRec();
        trick(towName(c.kind), 100);
        event(2);
      }
      cb.base += (30 + 9 * std::min(v, 16.f)) / (1 + towT * .07f) * DT;
      cb.timer = COMBO_T;
      tired = 0;
    }
    if (towT >= 3 && towT - DT < 3 && (c.driver == DR_COP || c.kind == VK_POLICE)) {
      police.crime(1, 1, pos, true);
      gDash.talk("RADIO", "Unit nine, you have a skateboarder. No, ON you.");
    }
    if (const float nag = 9 + (towGen % 5); towT >= nag && towT - DT < nag && c.driver == DR_CIVIL && c.kind != VK_POLICE) {
      static const char *say[] = {"Hey! HEY! This look like a ski lift to you?!",
                                  "There's a kid on my bumper. There's a KID on my BUMPER!",
                                  "I'm chargin' you for the ride, pal!",
                                  "Get off! That's a lease!",
                                  "What am I, a tow truck?!",
                                  "My insurance does not cover you!"};
      gDash.talk(c.kind == VK_CAB ? "CABBIE" : c.kind == VK_BUS ? "BUS DRIVER" : "DRIVER", say[towGen % 6]);
      noiseAt(SX_HORN, c.p + vec3{0, 1, 0}, .6f, 1);
    }
    static const struct {
      float d;
      const char *n;
      float p;
    } MILE[] = {{120, "Free Ride", 200}, {300, "Crosstown Express", 500}, {700, "Rush Hour Royalty", 1200}};
    if (towN < 3 && towD > MILE[towN].d) {
      trick(MILE[towN].n, MILE[towN].p);
      towN++;
    }
  }

  // ---- per-state updates ----
  void ground_(const Input &in) {
    Ground g = W.ground(pos.x, pos.z, pos.y + STEP_UP);
    n = g.n;
    vec3 F = fwd();
    vel += projPlane(vec3{0, -GRAV, 0}, n) * DT;
    float s = dot(vel, F);
    if (s < -.25f) {
      fakie();
      F = -F;
      s = -s;
    }
    if (n.y < .985f && s < 2.2f) {
      vec3 dn = norm(flat(n));
      float d = wrapPi(atan2f(dn.z, dn.x) - yaw);
      if (fabsf(d) > PI / 2) d = wrapPi(d + PI);
      yaw += d * sat((1 - n.y) * 6) * 3.f * DT * (1 - std::max(0.f, s) / 2.2f);
    }
    towOff += DT;
    towBuf = in.hit[K_ACT] && tow < 0 ? .5f : towBuf - DT;
    towCan = tow < 0 && towOff > .5f ? bumper() : -1;
    if (towCan >= 0 && (towBuf > 0 || (in.down[K_ACT] && towOff > 1)))
      grabOn(towCan);
    else if (tow >= 0)
      towed(in);
    const bool held = tow >= 0;
    if (held) {
      F = fwd();
      s = len(vel);
    }
    bool brake = in.down[K_DOWN] && !manual;
    float rate = lerp(3.0f, 1.65f, sat(s / 9)) * (manual ? .6f : brake ? 1.35f : 1.f);
    if (!held) yaw += steer * rate * DT;
    F = fwd();
    bool wantPush = in.down[K_UP] && !charging && !manual && !held;
    if (wantPush && s < PUSH_MAX && n.y > .8f) {
      if (pushT < 0 || pushT > .78f) pushT = pushT < 0 ? .10f : 0;
      float w = pushT > .18f && pushT < .48f ? 1.f : 0;
      if (pushT >= .18f && pushT - DT < .18f) snd.play(SX_PUSH, .35f, 0, r.r(.9f, 1.1f));
      s += (1.6f + 13.f * w) * (1 - s / PUSH_MAX) * DT;
    }
    if (pushT >= 0) {
      pushT += DT;
      if (pushT > .78f && !wantPush) pushT = -1;
    }
    float drag = .16f + .0055f * s * s + (manual ? .25f : 0) + (wet > .5f ? .6f : 0);
    if (brake) {
      drag += 8.5f;
      brakeT = .1f;
      pushT = -1;
    }
    brakeT -= DT;
    if (!held) {
      s = fabsf(s) > drag * DT ? s - sgn(s) * drag * DT : 0;
      vel = F * s;
    }
    // charge and pop
    if (in.down[K_OLLIE]) {
      charging = true;
      crouch = std::min(1.f, crouch + DT / .38f);
      pushT = -1;
    }
    flipBufT -= DT;
    const FlipDef *fl = flipBufT > 0 ? flipBuf : nullptr;
    flipBuf = nullptr;
    for (auto &f : FLIPS)
      if (in.hit[f.k]) fl = &f;
    if (fl) {
      pop(std::max(crouch, .62f));
      startFlip(*fl);
      return;
    }
    if (charging && !in.down[K_OLLIE]) {
      pop(crouch);
      return;
    }
    if (popBufT > 0) {
      pop(.4f);
      return;
    }
    // manual
    if (!in.down[K_MANUAL]) manDead = false;
    if (in.down[K_MANUAL] && !manDead && !held && s > 1.2f) {
      if (!manual) {
        manual = true;
        mBalV = 0;
        mT = tired * .6f;
        bare = 0;
        mBal = r.r(-.06f, .06f);
        manW = in.down[K_UP];
        manS = in.down[K_DOWN];
        if (manNew) {
          beginRec();
          trick("Manual", 80);
          event(2);
          manNew = false;
        }
      }
    } else if (manual) {
      manual = false;
      if (cb.on) {
        cb.timer = COMBO_T;
        saveRec(false);
      }
    }
    if (manual) {
      manW = manW && in.down[K_UP];
      manS = manS && in.down[K_DOWN];
      mT += DT;
      tired += DT;
      float in_ = (in.down[K_UP] && !manW ? 1.f : 0) - (in.down[K_DOWN] && !manS ? 1.f : 0);
      mBalV = damp(mBalV, wobble(mBal, mT, 3.1f), 6, DT);
      mBal += (mBalV + in_ * 2.1f) * DT;
      if (cb.on) {
        cb.base += 110 * stale() * DT;
        cb.timer = COMBO_T;
      }
      if (fabsf(mBal) > 1) {
        manual = false;
        manDead = true;
        vel *= .7f;
        popup("Lost the manual", {1, .7f, .3f, 1}, 20, 1);
        if (cb.on) {
          cb.timer = .4f;
          saveRec(false);
        }
      }
    }
    // move: roll over curbs, bump up single low steps, slide along or bounce off walls (pushing against one turns the board around), slam when too fast
    vec3 p = pos + vel * DT, dir = norm(flat(vel)), a = p + dir * .27f, wn;
    float step = STEP_UP;
    Ground hi = W.ground(a.x, a.z, pos.y + BUMP_UP);
    if (s > 1.4f && n.y > .985f && hi.y > pos.y + STEP_UP) {
      vec3 b = p + dir * .62f;
      if (W.ground(b.x, b.z, pos.y + .6f).y < hi.y + .05f) step = BUMP_UP;
    }
    vec3 away;
    for (int i = 0; i < 2 && walls(p, .22f, step, 1.5f, wn, deckOf(g.id)); i++) {
      away += wn;
      float vn = dot(vel, wn);
      if (vn < -SLAM) {
        pos = p;
        bail("Slammed!");
        return;
      }
      if (vn < 0) {
        vel -= wn * (vn * 1.22f);
        if (vn < -.8f) snd.play(SX_CURB, .4f);
        vec3 t = flat(vel);
        float d = wrapPi(atan2f(t.z, t.x) - yaw);
        if (len(t) > .4f && fabsf(d) < 1.4f)
          yaw += d * .25f;
        else if (wantPush && vn < -.4f)
          yaw += d < 0 ? -.2f : .2f;
      }
    }
    press = damp(press, away, 8, DT);
    if (wantPush && s < 1.8f && len(flat(vel)) < .4f && len(away) > .3f && len(press) > .02f) {  // out of a corner, or off along a single wall
      float d = wrapPi(atan2f(press.z, press.x) - yaw);
      if (dot(norm(press), norm(away)) > .95f) d -= sgn(d) * std::min(fabsf(d), .95f);
      yaw += clampf(d * 3, -3.2f, 3.2f) * DT;
    }
    Ground g2 = W.ground(p.x, p.z, pos.y + step);
    float yb = pos.y + vel.y * DT - .5f * GRAV * DT * DT, drop = pos.y - g2.y;
    bool flatish = n.y > .985f && g2.n.y > .985f, lip = deckOf(g.id) >= 0 && g2.id != g.id && vel.y > 2.0f;
    if (lip || (g2.y < yb - .045f && !(flatish && drop < .19f))) {
      vec3 nn = n;
      pos = lip ? vec3{pos.x, std::max(pos.y, yb), pos.z} : vec3{p.x, std::max(yb, g2.y), p.z};
      beginRec();
      toAir(false);
      if (launchVert(nn, g.id)) {
        event(0);
        snd.play(SX_CLANK, .3f);
      } else if (vel.y > 1)
        snd.play(SX_CURB, .4f, 0, .8f);
      return;
    }
    float pop_ = pos.y + vel.y * DT - g2.y;
    if (fabsf(pop_) > .03f) {
      visY += pop_;
      snd.play(SX_CURB, .25f + .3f * sat(s / 6));
      if (pop_ < 0) vel *= pop_ < -STEP_UP ? .84f : .95f;
    }
    pos = {p.x, g2.y, p.z};
    if (dot(g2.n, n) < .9999f) {
      float sp = dot(vel, fwd());
      vec3 h = flat(vel);
      if (deckOf(g.id) >= 0 && g2.id != g.id && n.y < .8f && g2.n.y > .985f && sp > .3f) {
        float l = len(h);
        yaw = l > .05f ? atan2f(h.z, h.x) : yaw;
        sp = std::max(l, std::min(sp, 1.6f));
      }  // tipping over the lip keeps the real direction of travel
      n = g2.n;
      vel = held ? projPlane(vel, n) : fwd() * sp;
    }
    up = norm(damp(up, n, 22, DT));
    safeT += DT;
    if (safeT > .25f && n.y > .99f && s > .5f && g2.surf != SF_WOOD) {
      safeT = 0;
      trail.push_back({pos, yaw});
      if (trail.size() > 16) trail.erase(trail.begin());
    }
  }
  float stale() const { return std::min(1.f, 5 / std::max(tired, 5.f)); }  // balancing on and on pays less and less
  // Balance drift: nearly calm for the first two seconds, a real fight after four.
  float wobble(float b, float t, float ph) const {
    float k = std::max(0.f, t - 1.2f);
    return b * (.45f + .34f * k) + (sinf(t * 2.7f + ph) * .55f + sinf(t * 5.9f + ph * 2) * .35f) * (.16f + .17f * k);
  }
  void air_(const Input &in) {
    airT += DT;
    vel.y -= GRAV * DT;
    airTop = std::max(airTop, pos.y);
    noGrind = std::max(0.f, noGrind - DT);
    if (vert) vertPath(in.down[K_DOWN]);
    wantMod = in.down[K_UP] ? 1 : in.down[K_DOWN] ? -1 : 0;
    float rt = vert ? 9 : seekRail();
    // spin with A / D; let go and the board lines itself up for the landing
    spinV = damp(spinV, steer * SPIN_RATE, 11, DT);
    yaw += spinV * DT;
    spin += spinV * DT;
    bool idle_ = fabsf(steer) < .3f;
    if (!idle_)
      align = false;
    else if ((align || tl < .45f) && len(vel) > .8f) {
      float d = wrapPi(aimYaw - yaw);
      if (fabsf(d) > PI * (align ? .55f : .5f)) d = wrapPi(d + PI);
      d *= 1 - expf(-6.5f * DT);
      yaw += d;
      if (!align) spin += d;
    }
    // flips and grabs
    flipBufT -= DT;
    popBufT -= DT;
    if (in.down[K_OLLIE])
      charging = true;
    else if (charging) {
      charging = false;
      popBufT = .16f;
    }
    if (!grab)
      for (auto &f : FLIPS)
        if (in.hit[f.k]) flipKey(f);
    if (flip) {
      flipT += DT * clampf((flipDur - flipT) / std::max(tl - .03f, .05f), 1, 1.35f);
      if (flipT >= flipDur) endFlip();
    }
    catchT += DT;
    int gk = in.down[K_INDY] ? 1 : in.down[K_METHOD] ? 2 : 0;
    if (gk && !flip && airT > .06f && (tl > .16f || grab)) {
      if (!grab) {
        grab = gk;
        grabT = 0;
      }
      grabT += DT;
      if (!grabScored && grabT > .12f) {
        grabScored = true;
        trick(grab == 1 ? "Indy Grab" : "Method", grab == 1 ? 120.f : 160.f);
        airTricks++;
      }
      if (grabScored) cb.base += 260 * DT;
      if (tl < .10f) grab = 0;
    } else
      grab = 0;
    // move
    vec3 p = pos + vel * DT, wn;
    int qi = vert ? vertQ : quarterAt(p);
    for (int i = 0; i < 2 && walls(p, .20f, AIR_STEP, 1.4f, wn, deckOf(qi)); i++) {
      float vn = dot(vel, wn);
      if (vn < -SLAM) {
        pos = p;
        bail("Slammed!");
        return;
      }
      if (vn < 0) vel -= wn * (vn * 1.15f);
    }
    pos = p;
    if (airT > .07f && tryGrind()) return;
    // time to touch down and the surface there
    tl = 1.2f;
    vec3 ln{0, 1, 0}, q = pos, v = vel;
    for (int i = 0; i < 24; i++) {
      v.y -= GRAV * .05f;
      q += v * .05f;
      Ground g = W.ground(q.x, q.z, q.y + .35f);
      if (q.y <= g.y) {
        tl = (i + .5f) * .05f;
        ln = g.n;
        break;
      }
    }
    if (rt < tl) {
      tl = rt;
      ln = {0, 1, 0};
    }
    aimYaw = yawOn(projPlane(v, ln), ln);
    up = norm(lerp(up, ln, vert ? 1 - expf(-9 * DT) : sat(DT / std::max(tl, .05f) * 1.6f)));
    Ground g = W.ground(pos.x, pos.z, pos.y + AIR_STEP + .01f);
    if (pos.y <= g.y + .002f) {
      if (vel.y <= 0 || dot(vel, g.n) < 0)
        land(g);
      else
        setY(g.y);
    }
    if (pos.y < -12) bail("Lost");
  }
  void grind_(const Input &in) {
    const Rail &q = W.rails[rail];
    vec3 d;
    if (q.p.size() < 2 || len(q.at(gs) + snapO - pos) > 3) {
      rail = -1;
      event(5);
      toAir(false);
      return;
    }  // a car has knocked it over
    gT += DT;
    tired += DT;
    q.at(gs, &d);
    d = d * gdir;
    gv += -GRAV * d.y * DT - (q.surf == SF_METAL ? .45f : 1.0f) * DT;
    gs += gv * gdir * DT;
    snapO = damp(snapO, {0, 0, 0}, 16, DT);
    pos = q.at(gs, &d) + snapO;
    d = d * gdir;
    vel = d * gv;
    yaw += wrapPi(atan2f(d.z, d.x) + gYaw - yaw) * (1 - expf(-16 * DT));
    n = up = norm(cross(cross(d, vec3{0, 1, 0}), d));
    cb.base += (gType >= 3 ? 190 : 150) * stale() * DT;
    cb.timer = COMBO_T;
    balV = damp(balV, wobble(bal, gT, (float)rail), 6, DT);
    bal += (balV + steer * 2.4f) * DT;
    if (fabsf(bal) > 1) {
      vel += norm(cross(d, vec3{0, 1, 0})) * sgn(bal) * 2.f;
      bail("Lost balance!");
      return;
    }
    if (!q.closed && (gs <= 0 || gs >= q.total) && !nextRail(q.at(gs), d)) {
      if (W.ray(pos + vec3{0, .5f, 0}, norm(flat(d)), 1.6f, true) < 1.5f) gv = std::min(gv, SLAM * .85f);
      leaveRail(1.1f, 0);
      return;
    }
    if (gv < .6f) {
      leaveRail(.8f, 1.2f * sgn(bal));
      return;
    }
    for (auto &f : FLIPS)
      if (in.hit[f.k]) {
        popOut(4.5f);
        startFlip(f);
        return;
      }
    if (in.down[K_OLLIE]) {
      charging = true;
      crouch = std::min(1.f, crouch + DT / .3f);
    } else if (charging)
      popOut(lerp(3.6f, 5.0f, crouch));
  }
  void step(const Input &in) {
    tick++;
    float want = (in.down[K_RIGHT] ? 1.f : 0) - (in.down[K_LEFT] ? 1.f : 0);
    steer = damp(steer, want, 13, DT);
    landT += DT;
    bannerT += DT;
    lastBankT += DT;
    visY = damp(visY, 0, 16, DT);
    shake = damp(shake, 0, 5, DT);
    fade = std::min(1.f, fade + DT * 3.2f);
    pitchV = damp(pitchV, 0, 7.5f, DT);
    for (auto &p : pops) p.t += DT;
    while (!pops.empty() && pops[0].t > pops[0].life) pops.erase(pops.begin());
    resetT += DT;
    if (in.hit[K_RESET]) {
      vec3 p = pos;
      float y = yaw;
      if (resetT < 2.5f && sidewalk(p, y))
        respawn(p, y);
      else
        respawnNear();
      resetT = 0;
      return;
    }                     // R: back a second; twice: to the street
    if (st == SK_BAIL) {  // the recording follows the tumble; any skate key gets up early
      bailT += DT;
      ragdoll();
      if (bailT < 1.3f && last.bail) last.t1 = tick;
      if (bailT > .9f && bailT < 1.9f)
        for (int k = K_UP; k <= K_MANUAL; k++)
          if (in.hit[k]) bailT = 1.9f;
      if (bailT > 1.9f) fade = std::max(0.f, fade - DT * 8);
      if (bailT > 2.2f) respawnNear();
      return;
    }
    if (st == SK_GROUND)
      ground_(in);
    else if (st == SK_AIR)
      air_(in);
    else if (st == SK_GRIND)
      grind_(in);
    if (st == SK_BAIL) return;
    if (st == SK_GROUND && cb.on && !manual) {
      cb.timer -= DT * (charging ? .45f : 1);
      if (cb.timer <= 0) bank();
    }
    // puddles, and the fountain
    wet = 0;
    for (auto &q : R.pud) {
      if (q.r < .1f) continue;
      float dx = pos.x - q.x, dz = (pos.z - q.z) / q.sq;
      if (dx * dx + dz * dz < q.r * q.r * .8f && pos.y < .2f && st == SK_GROUND) wet = 1;
    }
    vec3 fd = flat(pos - W.fountain);
    if (len(fd) < W.fountainR - .55f && pos.y < W.fountainY && len(fd) < 8 && st != SK_GRIND) {
      snd.play(SX_SPLASH, 1);
      fx.burst({pos.x, W.fountainY, pos.z}, {0, 2.6f, 0}, 160, 2.3f, {.86f, .93f, 1}, .6f, .04f, 0, 9.8f, 1.1f);
      bail("Went for a swim!");
      return;
    }
    if (const float wy = waterY(pos.x, pos.z); pos.y < wy - .25f) {
      snd.play(SX_SPLASH, 1);
      fx.splash({pos.x, wy, pos.z}, std::min(3.f, 1 + len(vel) * .12f));
      vel *= .5f;
      bail("Went for a swim!");
      return;
    }
    kickCones(pos, vel, DR_PLAYER);
    animate();
    look = norm(damp(look, norm(flat(vel) + yawDir(yaw) * .5f) + vec3{0, st == SK_AIR ? -.35f : -.10f, 0}, 9, DT));
  }

  void animate();  // poses board and body, defined below
  void write(Snap &s) const {
    s.sk = sk;
    s.boardP = bpos;
    s.boardQ = bq;
    s.pos = pos;
    s.vel = vel;
    s.up = up;
    s.heading = yaw;
    int f = 0;
    if (st == SK_GROUND) f |= SNF_GROUND;
    if (st == SK_GRIND) {
      f |= SNF_GRIND;
      if (W.rails[rail].surf == SF_METAL) f |= SNF_METAL;
    }
    if (wet > .5f) f |= SNF_WET;
    if (st == SK_BAIL) f |= SNF_BAIL;
    if (manual) f |= SNF_MANUAL;
    if (landT < .02f) f |= SNF_LAND;
    if (brakeT > 0) f |= SNF_BRAKE;
    s.flags = f;
  }
};
static Skater sk8;

