// ============================================================================
//  14. THE PLAYER
//     On foot, in the water, climbing, fighting, getting into and out of
//     things, being knocked over. Owns every mode except skating itself, and
//     every change from one mode to another.
// ============================================================================

static Look crewOf(const Vehicle &c) {
  if (c.s().cls == VC_CAR) return CarArt::crewLook(c.gen, c.driver);
  VehS o;
  o.gen = c.gen;
  o.kind = (int16_t)c.kind;
  o.driver = (int8_t)c.driver;
  o.col = c.col;
  return driverLook(o);
}  // the person seen at the controls, for when he is pulled out
struct Player {
  // ---- state ----
  enum Act { A_MOVE, A_AIR, A_LAND, A_ROLL, A_CLIMB, A_VAULT, A_FENCE, A_HIT };
  enum Stage { S_WALK, S_SMASH, S_OPEN, S_PULL, S_IN, S_OUT };
  struct Ledge {
    vec3 edge, n, land;
    float h = 0;
    int car = -1;
    bool over = false;
  };
  Look look = skaterLook();
  Skel sk, loc, from;
  float mixT = 1, mixD = 0;
  Rng r{5150};  // sk: this tick's body; loc: the same in the frame of the player; from: what we are blending away from
  Act act = A_MOVE;
  const Clip *clip = nullptr;
  float clock = 0, actT = 0, actD = 0, sinceMode = 0, deckBuf = 0, shake = 0, phase = 0, vy = 0, visY = 0, lean = 0, acc = 0, idleT = 0, footL = 0, footR = 0,
        airT = 0, airTop = 0, windedT = 0, aimW = 0, kick = 0, fireT = 0, holdT = 0, flashT = 0, fadeT = 0, dip = 0, heldT = 0, poleT = 0, poleS = 0;
  vec3 hv, heldP;
  bool ground = true, queued = false, struck = false, board = true, sneaking = false;
  int combo = 0, idleClip = -1, plat = -1;
  uint32_t platGen = 0;
  vec3 platP, slope{0, 1, 0};
  Ledge lg;
  vec3 climb0;
  Ragdoll rag;
  int ignoreCar = -1;
  float ignoreT = 0;
  Stage stage = S_WALK;
  int target = -1;
  float stT = 0, side = 1, wire = 0, sitD = .48f;
  vec3 st0;
  bool jacked = false;
  VehMode oldMode = VM_PARKED;
  struct Alarm {
    int id = -1;
    uint32_t gen = 0;
    float t = 0;
  } alarm;
  int nearVeh = -1;  // nearVeh: something he could get into from here, for the HUD. sitD: how long climbing in takes
  int lockNpc = -1, lockCar = -1;
  vec3 aimDir{1, 0, 0}, aimAt, camEye;
  bool aiming = false, lookBack = false;
  GpuMesh gun[WP_N];
  float turn = 0,
        mouseT = 0;  // aimAt: the point being aimed at; camEye: written by the camera; turn: aiming with the keys alone, left and right turn the camera

  static float axis(const Input &in, Key a, Key b) { return (in.down[a] ? 1.f : 0) - (in.down[b] ? 1.f : 0); }
  vec3 base() const { return hero.p + vec3{0, visY, 0}; }
  Skel world(const Skel &l) const { return moved(l, {0, 0, 0}, 0, base() + slide, hero.yaw); }
  void blend(float d) {
    from = loc;
    mixT = 0;
    mixD = d;
  }
  vec3 slide;  // where the body is still seen, relative to where he is
  void shift(vec3 p) {
    slide += hero.p - p;
    hero.p = p;
  }  // elsewhere at once, but the body is seen to slide there
  void go(Act a, float d = 0, float b = .12f) {
    act = a;
    actT = 0;
    actD = d;
    blend(b);
  }
  void mode(PMode m) {
    hero.mode = m;
    sinceMode = 0;
    deckBuf = 0;
  }

  // ---- changing over from one way of getting about to another ----
  void place(vec3 p, float yaw) {
    hero.p = p;
    hero.p.y = floorAt(p, p.y + .5f);
    hero.v = hv = {0, 0, 0};
    hero.yaw = yaw;
    vy = visY = 0;
    ground = true;
    plat = -1;
    phase = 0;
    footL = footR = 0;
    lean = acc = 0;
  }
  void toFoot(vec3 p, float yaw) {
    mode(PM_FOOT);
    slide = {0, 0, 0};
    hero.veh = -1;
    place(p, yaw);
    act = A_MOVE;
    actT = 0;
    clip = nullptr;
    aiming = false;
    aimW = 0;
    mixD = 0;
    loc = solveBody(moveBody({0, 0, 0}, 0, Move(), look, clock));
    sk = world(loc);
  }
  void toBoard() {
    float v = std::min(len(flat(hero.v)), 7.f);
    mode(PM_BOARD);
    board = true;
    aiming = false;
    aimW = 0;
    sk8.respawn(hero.p, hero.yaw);
    sk8.vel = yawDir(hero.yaw) * std::max(v, 1.2f);
    sk8.fade = 1;
    sk8.pushT = .10f;
    sk8.manDead = true;
    snd.play(SX_LAND, .4f);
  }  // SHIFT still held from the sprint is no manual
  void leaveBoard() {
    vec3 v = flat(sk8.vel);
    float y = sk8.yaw;
    Skel k = sk8.sk;
    hero.v = v;
    toFoot(sk8.pos, y);
    hv = v;
    board = true;
    loc = moved(k, hero.p, y, {0, 0, 0}, 0);
    blend(.28f);
    snd.play(SX_CATCH, .6f);
  }
  // Straight into the seat; the harness and missions use it.
  void enter(int i) {
    Vehicle &c = cars.v[i];
    if (c.driver > 0) gEvents.push(EV_JACK, c.p, 0, i, 0);
    target = i;
    takeWheel();
    wire = 0;
  }
  void takeWheel() {
    Vehicle &c = cars.v[target];
    c.stolen = true;
    c.driver = DR_PLAYER;
    c.mode = VM_SIM;
    c.lane = -1;
    c.locked = false;
    c.in = VehCtl();
    hero.veh = target;
    mode(c.s().cls == VC_CAR ? PM_CAR : PM_BIKE);
    wire = c.engine || c.s().cls == VC_BICYCLE ? 0 : .5f;
    c.engine = c.s().cls != VC_BICYCLE;
    if (wire > 0) snd.play(SX_START, .7f);
    act = A_MOVE;
    aiming = false;
    aimW = 0;
    gEvents.push(EV_ENTER, c.p, jacked, target, 0);
    jacked = false;
    target = -1;
  }
  void exit() {
    if (hero.veh >= 0) beginExit();
  }
  // Knocked off his feet, or off whatever he was riding. v: speed of the body in the world.
  void thrown(vec3 v, vec3 spin = {0, 0, 0}, int skip = -1) {
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) {
      rag.hit(rag.p[J_CHEST], v - rag.vel());
      return;
    }
    if (hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      skip = hero.veh;
      hero.veh = -1;
    }
    if (hero.mode == PM_ENTER) stopEnter();
    if (hero.mode == PM_BOARD) {
      sk = sk8.sk;
      sk8.cb = Combo();
      board = true;
    }
    rag.start(sk, v, spin, skip);
    mode(PM_RAGDOLL);
    aiming = false;
    aimW = 0;
    plat = -1;
    snd.play(SX_THUD, .6f);
    if (len(v) > 5) snd.play(SX_SHOUT, .5f);
  }

  // ---- the world around a standing man ----
  static float floorAt(vec3 p, float yMax) { return std::max(W.ground(p.x, p.z, yMax).y, carsGround(p, yMax, nullptr)); }
  // Room for a man here? Checks walls, vehicles and that the floor is where we think it is.
  static bool roomAt(vec3 p, int skip = -1) {
    vec3 q = p, n;
    if (W.collide(q, .27f, .42f, 1.6f, n) && len(q - p) > .04f) return false;
    for (auto &c : cars.v)
      if (c.id != skip && carNear(c, p, .5f))
        for (float h : {.55f, 1.1f})
          if (carBall(c, p + vec3{0, h, 0}, .24f, n) > 0) return false;
    return waterY(p.x, p.z) < p.y + .3f && terrainY(p.x, p.z) < p.y + .6f;
  }
  // Somewhere to stand near p, trying wider and wider rings.
  static vec3 freeNear(vec3 p, float yMax) {
    for (float R = 0; R < 9; R += .7f)
      for (int k = 0; k < (R > 0 ? 12 : 1); k++) {
        float a = TAU * k / 12;
        vec3 q = p + vec3{cosf(a) * R, 0, sinf(a) * R};
        q.y = floorAt(q, yMax);
        if (roomAt(q) && q.y > p.y - 2.5f) return q;
      }
    p.y = floorAt(p, yMax);
    return p;
  }
  float cast(vec3 o, vec3 d, float best, int *sol, int *car) const {
    *sol = *car = -1;
    best = W.ray(o, d, best, true, sol);
    int c = -1;
    float t = carsRay(o, d, best, &c);
    if (c >= 0) {
      *car = c;
      *sol = -1;
    }
    return t;
  }
  // Looks for the top edge of whatever stands in the way: reach metres ahead, no higher than hi above the feet. Fences have holes for the toes and may be
  // higher.
  static bool fence(int sol) {
    return sol >= 0 && W.sol[sol].thin && std::min(W.sol[sol].hx, W.sol[sol].hz) < .1f && std::max(W.sol[sol].hx, W.sol[sol].hz) > 1;
  }
  bool findLedge(vec3 d, float reach, float hi, Ledge &o) const {
    float t = 1e9f, top = -1e9f;
    int sol = -1, car = -1;
    const float hf = std::max(hi, 3.9f);
    for (float h = .30f; h <= hf + .15f; h += .15f) {
      int s, c;
      float q = cast(hero.p + vec3{0, h, 0}, d, reach, &s, &c);
      if (s < 0 && c < 0) {
        if (t < 1e8f) break;
        continue;
      }
      if (t < 1e8f && q > t + .42f) break;
      if (h > (fence(s) ? hf : hi) + .001f) return false;
      t = q;
      sol = s;
      car = c;
    }
    if (t > 1e8f) return false;
    vec3 e = hero.p + d * (t + .03f);
    if (car >= 0)
      top = carsGround(e, hero.p.y + hi + .05f, nullptr);
    else {
      const Solid &s = W.sol[sol];
      float u, v;
      s.local(e.x, e.z, u, v, .1f);
      top = s.top(clampf(u, -s.hx, s.hx));
    }
    o.h = top - hero.p.y;
    if (o.h < .42f || o.h > (fence(sol) ? hf : hi) + .05f) return false;
    o.car = car;
    o.edge = {e.x, top, e.z};
    o.n = -d;
    vec3 rt{-d.z, 0, d.x};
    float y = std::min(o.h - .06f, 1.f);
    int s0, c0;
    float a = cast(hero.p + vec3{0, y, 0} + rt * .12f, d, reach + .6f, &s0, &c0), b = cast(hero.p + vec3{0, y, 0} - rt * .12f, d, reach + .6f, &s0, &c0);
    if (fabsf(a - b) < .24f) o.n = norm(-d * 1.f - rt * ((a - b) / .24f) * -1.f);  // square on to the wall
    vec3 q = o.edge - o.n * .18f, z;
    q.y = top;
    vec3 q0 = q;
    if (W.collide(q, .2f, .12f, .9f, z) && len(q - q0) > .03f) return false;
    float thick = 1.6f, gy = top;
    for (float s = .08f; s < 1.6f; s += .08f) {
      vec3 p = o.edge - o.n * s;
      float g = floorAt(p, top + .15f);
      if (g < top - .35f) {
        thick = s;
        gy = g;
        break;
      }
    }
    o.over = thick < 1.1f && (thick < .55f || o.h < 1.35f);
    if (o.over) {
      o.land = o.edge - o.n * (thick + .40f);
      gy = floorAt(o.land, top + .1f);
      if (gy < hero.p.y - 5 && waterY(o.land.x, o.land.z) < gy) return false;
      o.land.y = gy;
      if (!roomAt({o.land.x, std::max(gy, top - .9f), o.land.z}) || (car >= 0 && !roomAt(o.land))) {
        if (thick < .5f) return false;
        o.over = false;
      }
    }
    if (!o.over) {
      o.land = o.edge - o.n * .42f;
      o.land.y = floorAt(o.land, top + .15f);
      if (!roomAt(o.land, car) || o.land.y < top - .3f) return false;
    }
    return true;
  }
  // Up to TALL he gets his hands on the edge straight away; higher things are scrambled up first. Returns how far the pull over the edge is, and in k the
  // scramble, 1 when that is done.
  static constexpr float TALL = 2.6f, SCR = .40f;
  float climbT(float &k) const {
    float u = std::min(1.f, actT / actD);
    k = 1;
    if (lg.h <= TALL || act == A_VAULT) return u;
    k = std::min(1.f, u / SCR);
    return k < 1 ? 0 : lerp(act == A_CLIMB ? .22f : .18f, 1.f, (u - SCR) / (1 - SCR));
  }
  void startClimb(const Ledge &l) {
    lg = l;
    climb0 = hero.p;
    hero.yaw = atan2f(-l.n.z, -l.n.x);
    if (l.car >= 0) {
      const Vehicle &c = cars.v[l.car];
      lg.edge = c.local(l.edge);
      lg.land = c.local(l.land);
      climb0 = c.local(climb0);
    }
    float v = len(flat(hero.v));
    vy = 0;
    ground = false;
    plat = -1;
    if (l.over && l.h < 1.35f)
      go(A_VAULT, .46f + .10f * l.h - .02f * std::min(v, 4.f), .10f);
    else if (l.over)
      go(A_FENCE, .75f + .28f * l.h + (l.h > TALL ? .35f : 0), .12f);
    else
      go(A_CLIMB, .46f + .29f * l.h + (l.h > TALL ? .3f : 0), .12f);
    hv = yawDir(hero.yaw) * std::max(2.2f, std::min(v, 5.f));
    snd.play(SX_CURB, .3f);
  }
  void climbing(float dt) {
    float sc;
    const float u = climbT(sc);
    vec3 e = lg.edge, l = lg.land, o = climb0;
    if (lg.car >= 0) {
      const Vehicle &c = cars.v[lg.car];
      if (!c.on || c.up().y < .6f) {
        fall();
        return;
      }
      e = c.at(e);
      l = c.at(l);
      o = c.at(o);
    }
    const float top = e.y;
    vec3 h = e + lg.n * .31f, p;
    h.y = std::max(o.y, top - 1.98f);
    if (sc < 1) {
      p = lerp(o, h, smooth(0, .3f, sc));
      p.y = lerp(o.y, h.y, sc);
    } else if (act == A_VAULT) {
      p = lerp(o, l, u);
      float peak = top - .42f, end = std::max(l.y, top - .95f);
      p.y = u < .5f ? lerp(o.y, peak, smooth(0, .5f, u)) : lerp(peak, end, smooth(.5f, 1, u));
    } else if (act == A_CLIMB) {
      p = u < .22f ? lerp(o, h, smooth(0, .22f, u)) : h;
      if (u > .22f) {
        float a = smooth(.22f, .70f, u), b = smooth(.66f, 1, u);
        p.y = lerp(h.y, top - .80f, a);
        p = lerp(p, l, b);
        p.y = lerp(lerp(h.y, top - .80f, a), l.y, smooth(.66f, .92f, u));
      }
    } else {
      p = u < .18f ? lerp(o, h, smooth(0, .18f, u)) : h;
      if (u > .18f) {
        float b = smooth(.55f, .92f, u);
        p = lerp(h, l, b);
        p.y = lerp(lerp(h.y, top - .72f, smooth(.18f, .56f, u)), std::max(l.y, top - 1.05f), smooth(.72f, 1, u));
      }
    }
    hero.v = (p - hero.p) / dt;
    hero.p = p;
    actT += dt;
    if (u >= 1) {
      Act was = act;
      ground = false;
      vy = 0;
      airTop = hero.p.y;
      float g = floorAt(hero.p, hero.p.y + .3f);
      if (g > hero.p.y - .12f) {
        hero.p.y = g;
        ground = true;
        go(A_MOVE, 0, .14f);
        if (was != A_VAULT) hv *= .3f;
      } else {
        go(A_AIR, 0, .16f);
        airT = 0;
        if (was == A_FENCE) hv *= .5f;
      }
    }
  }

  // ---- moving about on foot ----
  void fall() {
    ground = false;
    airT = 0;
    airTop = hero.p.y;
    plat = -1;
    go(A_AIR, 0, .18f);
  }
  void landed(float imp) {
    ground = true;
    vy = 0;
    shake = std::max(shake, sat((imp - 5) / 10) * .4f);
    float sp = len(hv);
    if (imp > 3) snd.play(SX_LAND, .25f + .05f * imp, 0, .8f);
    if (imp > 10.2f) {
      hero.hurt((imp - 9.2f) * .085f);
      snd.play(SX_BAIL, .8f);
      thrown(hv * .6f + vec3{0, -1.5f, 0});
      return;
    }
    if (imp > 6.4f && sp > 2.2f) {
      go(A_ROLL, CL_ROLL.len(), .10f);
      return;
    }
    if (imp > 7.6f) hero.hurt(.04f);
    if (imp > 6) {
      go(A_LAND, CL_LAND.len() + .1f, .06f);
      return;
    }
    dip = std::max(dip, sat((imp - 1.5f) / 5));
    go(A_MOVE, 0, .09f);  // dip: his knees give after a small hop, and he keeps his speed
  }
  // Vehicles push him about, and knock him down when they come fast enough. Returns true when he went flying.
  bool meetCars() {
    for (auto &c : cars.v) {
      if (!carNear(c, hero.p, .6f) || (c.id == ignoreCar && ignoreT > 0) || c.id == plat || c.id == target) continue;
      for (float h : {.32f, .85f, 1.4f}) {
        vec3 at = hero.p + vec3{0, h, 0}, n;
        float d = carBall(c, at, .28f, n);
        if (d <= 0) continue;
        vec3 l = c.local(at);
        if (c.up().y > .8f && c.at({l.x, bodyTop(c.kind, clampf(l.x, -c.s().half.x, c.s().half.x)), l.z}).y < hero.p.y + .42f) continue;
        vec3 f = flat(n);
        if (len(f) < .2f) f = flat(hero.p - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        float close = dot(cv - hero.v, f), own = dot(cv, f);
        if (close > 3.4f && own > 2.4f) {
          bool two = c.s().cls != VC_CAR;
          hero.hurt(std::max(0.f, close - 4) * (two ? .018f : .030f));
          gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
          shake = std::max(shake, sat(close / 12));
          vec3 v = f * (own * 1.05f) + flat(cv) * .25f + vec3{0, 1.2f + own * .16f, 0};
          vec3 sp = cross(f, vec3{0, 1, 0}) * -(.8f + own * .22f);
          thrown(v, sp);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          return true;
        }
        {
          vec3 q = hero.p + f * std::min(d, .07f), z;
          W.collide(q, .29f, .43f, 1.62f, z);
          hero.p = q;
        }
        float in = dot(hv, f);
        if (in < 0) hv -= f * in;
      }
    }
    return false;
  }
  void walkOn(float dt) {  // one step of the body through the world: walls, floors, kerbs, drops
    kickCones(hero.p, hv, DR_PLAYER);
    vec3 p0 = hero.p, p = p0 + hv * dt, n;
    if (plat >= 0) {
      Vehicle &c = cars.v[plat];
      if (!c.on || c.gen != platGen || c.up().y < .75f)
        plat = -1;
      else {
        vec3 q = c.at(platP), d = q - hero.p;
        p += flat(d);
        p0.y = hero.p.y = q.y;
      }
    }
    const float step = ground ? .43f : .22f;
    const vec3 want = hv;
    for (int i = 0; i < 2; i++)
      if (W.collide(p, .29f, step, 1.62f, n)) {
        float vn = dot(hv, n);
        if (vn < 0) hv -= n * vn;
      }
    if (!ground || len(want) < .4f || len(flat(p0 - heldP)) > .06f) {
      heldP = p0;
      heldT = 0;
    } else
      heldT += dt;
    if ((poleT -= dt) <= 0) {
      poleS = 0;
      if (heldT > .2f) poleT = .9f;
    }  // a parked car may push him back against the pole: then he keeps to the side he picked
    if (ground && len(want) > .08f && (poleT > 0 || len(flat(p - p0)) < .3f * len(want) * dt))
      for (int i : W.list(p, .6f)) {  // held up by a pole: round it on the side with room
        const Solid &o = W.sol[i];
        if (std::max(o.hx, o.hz) > .3f || o.top(0) < p.y + step) continue;
        vec3 c{o.cx, p.y, o.cz}, w = norm(want), t{-w.z, 0, w.x}, z;
        if (poleT > 0 && dot(c - p, w) < 0) continue;
        if (poleS)
          t = t * poleS;
        else {
          if (dot(p - c, t) < 0) t = -t;
          if (!roomAt(c + t * (.34f + std::max(o.hx, o.hz)))) t = -t;
          if (poleT > 0) poleS = t.x * -w.z + t.z * w.x;
        }
        vec3 a = norm(p - c), b{-a.z, 0, a.x};
        if (dot(b, t) < 0) b = -b;
        p = p0 + b * (1.9f * dt);
        W.collide(p, .29f, step, 1.62f, z);
        hv = want;
        break;
      }
    if (!ground) {
      vec3 q = p, z;
      if (W.collide(q, .2f, step, 1.62f, z) && len(q - p) > .06f)
        for (int k = 0; k < 9; k++) {  // squeezed between a ledge and a wall on the way down: onto the ledge
          q = k < 8 ? hero.p + vec3{cosf(k * PI / 4), 0, sinf(k * PI / 4)} * .34f : hero.p;
          q.y = floorAt(q, hero.p.y + .45f);
          if (k < 8 && (q.y < hero.p.y - .05f || !roomAt(q))) continue;
          p.x = q.x;
          p.z = q.z;
          hv = {0, 0, 0};
          if (k < 8) {
            hero.p.y = q.y;
            vy = 0;
          }
          break;
        }
    }
    if (terrainY(p.x, p.z) > hero.p.y + .7f && terrainFlat(p.x, p.z)) {
      p.x = p0.x;
      p.z = p0.z;
      hv = {0, 0, 0};
    }
    p.x = clampf(p.x, MAP_X0 - 5.4f, MAP_X1 - 3);
    p.z = clampf(p.z, MAP_Z0 - 3.4f, MAP_Z1 + 3.4f);
    for (auto &q : life.npc)
      if (q.on) {
        vec3 d = flat(p - q.p);
        float l = len(d);
        if (l < .46f && l > .01f && fabsf(p.y - q.p.y) < 1.2f) p += d * ((.46f - l) * .5f / l);
      }
    int who = -1;
    float cg = carsGround(p, hero.p.y + step + .02f, &who);
    Ground g = W.ground(p.x, p.z, hero.p.y + step + .02f);
    slope = g.n;
    bool onCar = cg > g.y;
    float gy = onCar ? cg : g.y;
    if (onCar) slope = {0, 1, 0};
    if (!onCar) who = -1;
    if (ground) {
      if (gy < hero.p.y - (slope.y < .95f ? .5f : .30f)) {
        p.y = hero.p.y;
        hero.v = (p - p0) / dt;
        hero.p = p;
        vy = 0;
        fall();
        return;
      }
      visY = clampf(visY + hero.p.y - gy, -.5f, .5f);
      p.y = gy;
      if (slope.y < .72f) {
        vec3 dn = norm(flat(slope));
        hv += dn * (11 * (1 - slope.y) * 2.2f * dt);
      }
    } else {
      if (vy > 0 && W.ray(hero.p + vec3{0, 1.4f, 0}, {0, 1, 0}, .25f) < .25f) vy = 0;
      vy -= 11.6f * dt;
      p.y = hero.p.y + vy * dt;
      airTop = std::max(airTop, p.y);
      if (p.y <= gy) {
        p.y = gy;
        float imp = -vy;
        hero.v = (p - p0) / dt;
        hero.p = p;
        if (who >= 0) {
          platP = cars.v[who].local(p);
          plat = who;
          platGen = cars.v[who].gen;
          hv -= flat(cars.v[who].v);
          imp = std::max(0.f, imp + cars.v[who].v.y);
        }
        landed(imp);
        return;
      }
    }
    hero.v = (p - p0) / dt;
    hero.p = p;
    if (who >= 0) {
      platP = cars.v[who].local(p);
      if (plat != who) {
        plat = who;
        platGen = cars.v[who].gen;
        hv -= flat(cars.v[who].v);
      }
    } else {
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
    }
  }
  // Speed and heading from what is asked for. want: direction on the ground, length 0..1; top: speed to reach.
  void steerBody(vec3 want, float top, float dt, bool strafe) {
    float w = len(want), y0 = hero.yaw, s0 = len(hv);
    vec3 to;
    if (strafe) {
      to = want * top;
      float ay = atan2f(aimDir.z, aimDir.x);
      hero.yaw = lerpAng(hero.yaw, ay, 1 - expf(-14 * dt));
    } else if (w > .1f) {
      float d = wrapPi(atan2f(want.z, want.x) - hero.yaw), rate = lerp(13.f, 8.f, sat(s0 / 7));
      hero.yaw += clampf(d * (1 - expf(-rate * dt)), -11 * dt, 11 * dt);
      to = yawDir(hero.yaw) * (top * lerp(.25f, 1, smooth(-.3f, .6f, cosf(d))));
    }
    float k = !ground ? 3.5f : w > .1f ? 22 : 17;
    if (slope.y < .72f) k = 5;
    vec3 dv = to - hv;
    float l = len(dv);
    hv += l > k * dt ? dv * (k * dt / l) : dv;
    hero.yaw = wrapPi(hero.yaw);
    float s1 = len(hv);
    lean = damp(lean, strafe ? 0 : clampf(wrapPi(hero.yaw - y0) / dt * s1 * .018f, -.28f, .28f), 9, dt);
    acc = damp(acc, clampf((s1 - s0) / dt / 22, -1, 1) * (strafe ? 0 : 1), 9, dt);
  }
  vec3 wish(const Input &in) const {
    vec3 c = norm(flat(hero.look)), w = c * axis(in, K_UP, K_DOWN) + vec3{-c.z, 0, c.x} * axis(in, K_RIGHT, K_LEFT);
    float l = len(w);
    return l > 1 ? w / l : w;
  }
  void onFoot(const Input &in, float dt) {
    if (in.hit[K_RESET] && ground && act == A_MOVE && len(hv) < .6f && sinceMode > 1) {
      vec3 p = hero.p;
      float y = hero.yaw;
      if (Skater::sidewalk(p, y)) {
        toFoot(p, y);
        return;
      }
    }  // R: out of a corner he cannot climb out of
    nearVeh = canEnter();
    if (in.hit[K_ENTER] && sinceMode > .2f && act != A_CLIMB && act != A_FENCE && nearVeh >= 0) {
      beginEnter(nearVeh);
      return;
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - dt;
    if (deckBuf > 0 && sinceMode > .2f && ground && act == A_MOVE && plat < 0) {
      toBoard();
      return;
    }  // asked for in the air: under his feet when he comes down
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      climbing(dt);
      return;
    }
    vec3 w = wish(in);
    arms(in, dt);
    if (hero.mode != PM_FOOT) return;
    mouseT = in.mx != 0 || in.my != 0 ? 3 : mouseT - dt;
    turn = aiming && in.down[K_Q] && lockNpc < 0 && lockCar < 0 && mouseT < 0 ? axis(in, K_RIGHT, K_LEFT) : 0;
    if (turn != 0) {
      vec3 c = norm(flat(hero.look));
      w = c * dot(w, c);
    }
    float wl = len(w);
    sneaking = in.down[K_X] && ground;
    bool sprint = in.down[K_MANUAL] && wl > .1f && !aiming && windedT <= 0;
    if (sprint) {
      hero.stamina -= dt / 14;
      if (hero.stamina <= 0) {
        hero.stamina = 0;
        windedT = 2.5f;
      }
    } else
      hero.stamina = std::min(1.f, hero.stamina + dt / 9);
    windedT -= dt;
    float top = sneaking ? 1.6f : aiming ? 2.3f : sprint ? 7.1f : 4.0f;
    if (slope.y < .9f) top *= lerp(.55f, 1.f, sat((slope.y - .6f) / .3f));
    actT += dt;
    if (act == A_ROLL) {
      hv = yawDir(hero.yaw) * lerp(4.6f, 3.4f, sat(actT / actD));
      if (actT > actD) go(A_MOVE, 0, .15f);
    } else if (act == A_LAND) {
      steerBody(w, top * lerp(.25f, .9f, sat(actT / actD)), dt, false);
      if (actT > actD || (wl > .1f && actT > actD * .45f)) go(A_MOVE, 0, .16f);
    } else if (act == A_HIT) {
      hv = damp(hv, yawDir(hero.yaw) * (actT < actD * .45f ? lungeV : 0), 12, dt);
    } else
      steerBody(w, top, dt, aiming);
    if (in.hit[K_OLLIE] && ground && act != A_ROLL && act != A_HIT) {
      Ledge l;
      vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
      float sp = len(hv);
      if (findLedge(d, .75f + sp * .16f, 2.35f, l)) {
        startClimb(l);
        return;
      }
      vy = sprint ? 4.9f : 4.55f;
      ground = false;
      airT = 0;
      airTop = hero.p.y;
      if (plat >= 0) hv += flat(cars.v[plat].v);
      plat = -1;
      go(A_AIR, 0, .10f);
      snd.play(SX_PUSH, .3f, 0, 1.3f);
    }
    if (act == A_AIR) {
      airT += dt;
      if (!in.down[K_OLLIE] && vy > 2.4f) vy = damp(vy, 2.4f, 10, dt);
      if (airT > .14f && vy < 3 && (in.down[K_OLLIE] || wl > .1f)) {
        Ledge l;
        vec3 d = wl > .1f ? norm(w) : yawDir(hero.yaw);
        if (dot(d, yawDir(hero.yaw)) > .5f && findLedge(d, .62f, 1.95f, l) && l.h > .55f) {
          startClimb(l);
          return;
        }
      }
    }
    float gait = len(hv);
    walkOn(dt);
    if (hero.mode != PM_FOOT || meetCars()) return;
    phase += gait * dt * TAU / strideOf(gait);
    step_(gait);
    float wy = waterY(hero.p.x, hero.p.z);
    if (wy > hero.p.y + 1.15f) {
      swim0();
      return;
    }
    idleT = gait > .1f || aiming || act != A_MOVE || holdT > 0 || sneaking ? 0 : idleT + dt;
    if (idleT > 9 && idleClip < 0) {
      idleClip = r.i(3);
      actT = 0;
      blend(.25f);
    }
    if (idleClip >= 0 && (idleT == 0 || actT > idler().len())) {
      idleClip = -1;
      idleT = 0;
      blend(.25f);
    }
  }
  const Clip &idler() const {
    static const Clip *c[] = {&CL_STRETCH, &CL_WATCH, &CL_SHAKE};
    return *c[idleClip];
  }
  void step_(float v) {
    float a = phase / PI;
    if (act == A_MOVE && v > .8f && floorf(a) != floorf(a - v * DT * 2 / strideOf(v))) {
      Ground g = W.ground(hero.p.x, hero.p.z, hero.p.y + .1f);
      float wet = waterY(hero.p.x, hero.p.z) > hero.p.y ? 1.f : 0;
      snd.step(g.surf, wet > 0 || gEnv.wet > .6f, v);
      if (wet > 0) fx.splash({hero.p.x, waterY(hero.p.x, hero.p.z), hero.p.z}, .4f);
    }
  }  // a footfall every half cycle

  // ---- in the water ----
  void swim0() {
    float v = -vy;
    mode(PM_SWIM);
    act = A_MOVE;
    actT = 0;
    float wy = waterY(hero.p.x, hero.p.z);
    if (v > 3) {
      fx.splash({hero.p.x, wy, hero.p.z}, std::min(3.5f, 1 + v * .12f));
      snd.play(SX_SPLASH, std::min(1.f, .3f + v * .05f));
      gEvents.push(EV_SPLASH, hero.p, v, -1, 0);
    }
    vy = -std::min(v, 9.f) * .5f;
    ground = false;
    plat = -1;
    aiming = false;
    aimW = 0;
    blend(.3f);
  }
  void swimming(const Input &in, float dt) {
    if (act == A_CLIMB || act == A_FENCE) {
      climbing(dt);
      if (act != A_CLIMB && act != A_FENCE) mode(PM_FOOT);
      return;
    }
    vec3 w = wish(in);
    float wl = len(w);
    bool fast = in.down[K_MANUAL] && windedT <= 0 && wl > .1f;
    if (fast) {
      hero.stamina -= dt / 10;
      if (hero.stamina <= 0) windedT = 3;
    } else
      hero.stamina = std::min(1.f, hero.stamina + dt / 14);
    windedT -= dt;
    const float top = fast ? 3.3f : 2.1f;
    if (wl > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(w.z, w.x), 1 - expf(-4 * dt));
    vec3 to = yawDir(hero.yaw) * (wl > .1f ? top : 0);
    hv = damp(hv, to, 2.4f, dt);
    float wy = waterY(hero.p.x, hero.p.z), rest = wy - (wl > .1f ? 1.27f : 1.36f) + .03f * sinf(clock * 1.7f);
    vec3 p = hero.p + hv * dt, n;
    W.collide(p, .30f, .35f, 1.5f, n);
    if (dot(hv, n) < 0) hv -= n * dot(hv, n);
    float ny = waterY(p.x, p.z);
    if (ny < -100 || terrainY(p.x, p.z) > wy + .1f) {
      p = hero.p;
      hv *= .5f;
    }
    vy = damp(vy + clampf(rest - hero.p.y, -1, .8f) * 14 * dt, 0, 2.6f, dt);
    p.y = std::max(hero.p.y + vy * dt, W.ground(p.x, p.z, hero.p.y + .4f).y);
    hero.v = (p - hero.p) / dt;
    hero.p = p;
    phase += dt * (wl > .1f ? (fast ? 7.2f : 5.0f) : 3);
    actT += dt;
    if (meetCars()) return;
    float g = W.ground(p.x, p.z, p.y + .5f).y;
    if (g > wy - 1.05f && p.y < g + .1f) {
      mode(PM_FOOT);
      act = A_MOVE;
      ground = true;
      vy = 0;
      hero.p.y = g;
      blend(.35f);
      return;
    }
    if (fmodf(clock, .5f) < dt && wl > .1f)
      fx.burst({p.x + cosf(hero.yaw) * .6f, wy, p.z + sinf(hero.yaw) * .6f}, hv * .4f + vec3{0, .8f, 0}, 7, .9f, {.86f, .93f, 1}, .5f, .02f, Fx::DROP, 9.8f,
               .5f);
    if ((in.hit[K_OLLIE] || (wl > .1f && fmodf(clock, .2f) < dt)) && climbOut(wl > .1f ? norm(w) : yawDir(hero.yaw))) return;
    if (in.hit[K_ENTER]) {
      nearVeh = canEnter();
    }
  }
  // Up a bank, a pier or the river wall. The land's own edge has no solid, so it is found by its height.
  bool climbOut(vec3 d) {
    Ledge l;
    if (findLedge(d, .8f, 2.7f, l) && !l.over) {
      startClimb(l);
      hero.mode = PM_SWIM;
      return true;
    }
    for (float a : {0.f, .6f, -.6f, 1.2f, -1.2f}) {
      vec3 e{d.x * cosf(a) - d.z * sinf(a), 0, d.x * sinf(a) + d.z * cosf(a)};
      for (float s = .2f; s < .95f; s += .15f) {
        vec3 q = hero.p + e * s;
        float y = W.ground(q.x, q.z, hero.p.y + 6.6f).y;
        if (y < hero.p.y + 1.3f) continue;
        vec3 z = q + e * .45f;
        z.y = floorAt(z, y + .3f);
        l = Ledge();
        l.edge = {q.x, y, q.z};
        if (fabsf(z.y - y) > .4f || !roomAt(z)) {  // a railing on top of the wall: over that as well
          int s1, c1;
          const vec3 f = q - e * .2f;
          float t = cast({f.x, y + .5f, f.z}, e, 1.5f, &s1, &c1);
          if (s1 < 0) break;
          const Solid &g = W.sol[s1];
          float u, v;
          vec3 h = f + e * (t + .03f);
          g.local(h.x, h.z, u, v, .1f);
          float top = g.top(clampf(u, -g.hx, g.hx));
          if (top > y + 1.4f) break;
          for (float b = .45f; b < 1.3f && !l.over; b += .2f) {
            z = f + e * (t + b);
            z.y = floorAt(z, y + .3f);
            l.over = fabsf(z.y - y) < .4f && roomAt(z);
          }
          if (!l.over) break;
          l.edge = {h.x, top, h.z};
        }
        l.n = -e;
        l.land = z;
        l.h = l.edge.y - hero.p.y;
        startClimb(l);
        hero.mode = PM_SWIM;
        return true;
      }
    }
    return false;
  }

  // ---- fists, bat and guns ----
  float lungeV = 0, stow = 0, stowT = 0;  // stow: the board is under his arm at 0 and on his back at 1
  vec3 chestOf(int i) const {
    const auto &n = life.npc[i];
    if (i < NPC_N && n.rag >= 0) return life.rag[n.rag].p[J_CHEST];
    if (i >= NPC_N && police.a[i - NPC_N].rag >= 0) return police.rag[police.a[i - NPC_N].rag].p[J_CHEST];
    return n.p + vec3{0, n.rag >= 0 ? .25f : 1.15f, 0};
  }
  bool gunOut() const { return hero.weapon >= WP_PISTOL; }
  // The person or vehicle nearest to a direction, preferring people. Returns false when there is nobody.
  bool pick(vec3 o, vec3 d, float range, float cone, int &npc, int &car) const {
    float best = 1e9f;
    npc = car = -1;
    for (int i = 0; i < NPC_ALL; i++) {
      if (!life.npc[i].on || life.npc[i].rag >= 0) continue;
      vec3 e = chestOf(i) - o;
      float l = len(e);
      if (l > range || l < .1f) continue;
      float c = dot(e / l, d);
      if (c < cone || !W.clear(o, chestOf(i))) continue;
      float s = l * .04f + (1 - c) * 4;
      if (s < best) {
        best = s;
        npc = i;
      }
    }
    if (npc < 0)
      for (auto &c : cars.v) {
        if (!c.on || c.id == hero.veh) continue;
        vec3 e = c.at({0, c.s().cy, 0}) - o;
        float l = len(e);
        if (l > range) continue;
        float q = dot(e / l, d);
        if (q < cone) continue;
        float s = l * .04f + (1 - q) * 4;
        if (s < best) {
          best = s;
          car = c.id;
        }
      }
    return npc >= 0 || car >= 0;
  }
  vec3 muzzle() const {
    vec3 h = sk.j[J_HAR];
    return h + aimDir * (hero.weapon == WP_SMG ? .46f : .24f) + vec3{0, .08f, 0};
  }
  void arms(const Input &in, float dt) {
    for (int k = 0; k < WP_N; k++)
      if (in.hit[K_1 + k] && hero.has[k] && hero.weapon != k) {
        hero.weapon = k;
        snd.play(k >= WP_PISTOL ? SX_RELOAD : SX_CATCH, .5f);
      }
    fireT -= dt;
    holdT = std::max(0.f, holdT - dt);
    flashT = std::max(0.f, flashT - dt);
    kick = damp(kick, 0, 14, dt);
    const bool free = act == A_MOVE || act == A_AIR;
    vec3 eye = hero.p + vec3{0, 1.45f, 0};
    if (in.hit[K_Q]) {
      int n0 = lockNpc;
      if (!pick(eye, norm(flat(hero.look)), 42, .55f, lockNpc, lockCar)) pick(eye, yawDir(hero.yaw), 42, .2f, lockNpc, lockCar);
      if (lockNpc >= 0 && lockNpc == n0) pick(eye, yawDir(hero.yaw), 42, .55f, lockNpc, lockCar);
    }
    bool q = in.down[K_Q], mouse = in.down[K_AIM] || (in.down[K_FIRE] && gunOut());
    if (!q || (lockNpc >= 0 && (!life.npc[lockNpc].on || len(chestOf(lockNpc) - eye) > 55)) || (lockCar >= 0 && !cars.v[lockCar].on)) lockNpc = lockCar = -1;
    if (int a, b; lockNpc >= NPC_N && life.npc[lockNpc].rag >= 0 && pick(eye, aimDir, 42, .55f, a, b) && a >= NPC_N)
      lockNpc = a;  // one policeman down: on to the next
    bool fire = gunOut() && ((hero.weapon == WP_SMG ? in.down[K_KICK] || in.down[K_FIRE] : in.hit[K_KICK] || in.hit[K_FIRE]));
    aiming = free && (q || mouse || (gunOut() && (holdT > 0 || fire)));
    if (aiming) {
      vec3 at;
      if (lockNpc >= 0)
        at = chestOf(lockNpc);
      else if (lockCar >= 0)
        at = cars.v[lockCar].at({0, cars.v[lockCar].s().cy, 0});
      else if (mouse) {
        float t = W.ray(camEye + hero.look * 2.2f, hero.look, 120);
        int c = -1;
        t = carsRay(camEye + hero.look * 2.2f, hero.look, t, &c);
        at = camEye + hero.look * (t + 2.2f);
        if (dot(at - eye, hero.look) < 2) at = eye + hero.look * 20;
      } else {
        int n, c;
        vec3 f = q ? norm(flat(hero.look)) : yawDir(hero.yaw);
        at = eye + f * 30 - vec3{0, .1f, 0};
        if (fire && pick(eye, f, 30, .91f, n, c))
          at = n >= 0 ? chestOf(n) : cars.v[c].at({0, cars.v[c].s().cy, 0});
        else if (holdT > 0 && !q)
          at = aimAt;
      }
      aimAt = at;
      aimDir = norm(damp(aimDir, norm(at - eye), aimW < .1f ? 60 : 22, dt));
    }
    aimW = damp(aimW, aiming ? 1 : 0, aiming ? 16 : 9, dt);
    hero.aim = aimW;
    if (!gunOut() && aiming && lockNpc < 0 && !mouse && !q) aiming = false;
    if (fire && free && fireT <= 0) {
      if (hero.ammo[hero.weapon] <= 0) {
        snd.play(SX_CLICK, .5f);
        fireT = .35f;
      } else
        shoot();
    }
    bool hitK = !gunOut() && (in.hit[K_KICK] || in.hit[K_FIRE]), hitL = in.hit[K_HEEL];
    if (act == A_HIT) {
      if (hitK) queued = true;
      if (!struck && actT > clipHit) {
        struck = true;
        blow();
      }
      if (actT > actD * .72f && queued && clip != &CL_KICK) {
        queued = false;
        swing(false);
      } else if (actT > actD) {
        go(A_MOVE, 0, .18f);
        combo = 0;
      }
    } else if ((hitK || hitL) && (act == A_MOVE || (act == A_LAND && actT > .1f)) && ground) {
      queued = false;
      swing(hitL);
    }
  }
  float clipHit = 0;
  void swing(bool leg) {
    static const Clip *seq[] = {&CL_JAB, &CL_CROSS, &CL_HOOK};
    static const float at[] = {.08f, .125f, .19f};
    if (act != A_HIT) combo = 0;
    int n, c;
    if (lockNpc >= 0)
      n = lockNpc;
    else
      pick(hero.p + vec3{0, 1.3f, 0}, yawDir(hero.yaw), 2.6f, .1f, n, c);
    lungeV = 1.0f;
    if (n >= 0) {
      vec3 d = flat(life.npc[n].p - hero.p);
      float l = len(d);
      if (l < 3 && l > .05f) {
        hero.yaw = atan2f(d.z, d.x);
        lungeV = clampf((l - (leg ? 1.0f : .75f)) * 7, 0, 5);
      }
    }
    if (leg) {
      clip = &CL_KICK;
      clipHit = .20f;
    } else if (hero.weapon == WP_BAT) {
      clip = &CL_BAT;
      clipHit = .24f;
    } else {
      clip = seq[combo % 3];
      clipHit = at[combo % 3];
      combo++;
    }
    go(A_HIT, clip->len(), .07f);
    struck = false;
    snd.play(SX_SWING, .4f, 0, leg ? .8f : hero.weapon == WP_BAT ? .7f : 1.1f);
  }
  void blow() {  // the moment a fist, boot or bat arrives
    bool bat = clip == &CL_BAT, leg = clip == &CL_KICK;
    vec3 f = yawDir(hero.yaw), o = hero.p + vec3{0, leg ? .95f : 1.3f, 0};
    float reach = bat ? 1.55f : leg ? 1.25f : 1.05f;
    int bi = -1;
    float bd = reach + .2f;
    for (int i = 0; i < NPC_ALL; i++) {
      auto &n = life.npc[i];
      if (!n.on) continue;
      vec3 d = n.p - hero.p;
      float l = len(flat(d));
      if (l < bd && fabsf(d.y) < 1.2f && dot(norm(flat(d)), f) > .3f) {
        bd = l;
        bi = i;
      }
    }
    if (bi >= 0) {
      bool down = life.npc[bi].rag >= 0;
      vec3 at = down ? chestOf(bi) : life.npc[bi].p + vec3{0, leg ? 1.0f : 1.4f, 0};
      float k = bat ? 5.5f : leg ? 4.4f : clip == &CL_HOOK ? 4.2f : 1.6f;
      life.hit(bi, at, f * k + vec3{0, k * .22f, 0}, bat ? .5f : leg ? .3f : .15f);
      gEvents.push(EV_PUNCH, at, k, bi, 0);
      gEvents.push(EV_PED_HIT, at, k, bi, 0);
      snd.play(SX_PUNCH, .8f, 0, bat ? .8f : 1);
      shake = std::max(shake, .10f);
      return;
    }
    int c = -1;
    float t = carsRay(o, f, reach, &c);
    if (c >= 0) {
      cars.hurt(c, o + f * t, f, bat ? .03f : .008f, 0);
      snd.play(SX_THUD, .7f, 0, bat ? 1.2f : 1);
      gEvents.push(EV_PUNCH, o + f * t, 1, -1, 0);
      shake = std::max(shake, .08f);
      return;
    }
    if (W.ray(o, f, reach, true) < reach) {
      snd.play(SX_THUD, .4f, 0, 1.4f);
      gEvents.push(EV_PUNCH, o, .5f, -1, 0);
    }
  }
  void shoot() {
    bool smg = hero.weapon == WP_SMG;
    hero.ammo[hero.weapon]--;
    fireT = smg ? .085f : .20f;
    holdT = 1.1f;
    kick = 1;
    flashT = .045f;
    vec3 m = muzzle(), d = norm(aimAt - m);
    if (dot(d, aimDir) < .5f) d = aimDir;
    float sp = (smg ? .022f : .007f) * (len(hv) > 1 ? 1.8f : 1);
    d = norm(d + r.dir() * sp);
    snd.play(smg ? SX_SMG : SX_SHOT, .8f, 0, r.r(.96f, 1.04f));
    fx.flash(m, d);
    gEvents.push(EV_SHOT, m, 1, -1, 0);
    shake = std::max(shake, smg ? .05f : .09f);
    bullet(m, d, 90, smg ? .22f : .35f, 0, -1);
  }

  // What a bullet of his finds on a car besides sheet metal: a tyre, or the tank behind the back wheels, which does not take many.
  void softSpot(int i, vec3 at, vec3 d) {
    Vehicle &c = cars.v[i];
    const VehSpec &s = c.s();
    if (s.cls != VC_CAR || c.wrecked) return;
    for (int w = 0; w < 4; w++) {
      const vec3 h = c.at(wheelHub(c.kind, w, .4f, nullptr)) - at;
      if (len(h - d * clampf(dot(h, d), 0, .5f)) < s.wheelR * .95f) {
        police.puncture(i, w);
        return;
      }
    }
    const vec3 l = c.local(at);
    if (l.x > s.axR - s.wheelR * .8f || l.y > s.cy + .12f) return;
    c.health = std::max(0.f, c.health - .28f);
    fx.sparks(at, d * -5.f, 14);
    fx.fire(at, d * -1.f + vec3{0, 1.2f, 0}, .5f, .5f);
    if (c.health <= 0) c.fireT = std::max(c.fireT, 4.6f);
  }

  // One bullet from anybody's gun. by is a DriverKind (0 the player), self the pedestrian who fired it, or -1. Returns how far it went.
  // Goes past people on the shooter's own side, who know to keep out of the line of fire.
  float bullet(vec3 o, vec3 d, float range, float dmg, int by, int self) {
    int sol = -1, car = -1, npc = -1;
    float t = W.sight(o, d, range, true);
    t = std::min(t, W.ray(o, d, t, true, &sol));
    int c = -1;
    float u = carsRay(o, d, t, &c);
    if (c >= 0) {
      t = u;
      car = c;
    }
    auto person = [&](vec3 p, float h) {
      float a = d.x * d.x + d.z * d.z, x = o.x - p.x, z = o.z - p.z, b = x * d.x + z * d.z, q = b * b - a * (x * x + z * z - .27f * .27f);
      if (a < 1e-6f || q < 0) return 1e9f;
      float s = (-b - sqrtf(q)) / a, y = o.y + d.y * s;
      return s > 0 && y > p.y && y < p.y + h ? s : 1e9f;
    };
    for (int i = 0; i < NPC_ALL; i++)
      if (life.npc[i].on && i != self && !(i >= NPC_N && (by == DR_COP || by == DR_GANG) && (police.a[i - NPC_N].role == AR_THUG) == (by == DR_GANG))) {
        float s = person(life.npc[i].p, life.npc[i].rag >= 0 ? .45f : 1.8f);
        if (s < t) {
          t = s;
          npc = i;
          car = -1;
        }
      }
    bool me = by != 0 && hero.mode != PM_CAR && person(hero.p, hero.mode == PM_RAGDOLL ? .5f : 1.8f) < t;
    if (me) {
      t = person(hero.p, 1.8f);
      if (t > 1e8f) t = 1;
      hero.hurt(dmg * .3f);
      shake = std::max(shake, .25f);
    }
    vec3 at = o + d * t;
    float L = std::max(1.f, t);
    fx.add(o + d * .6f, d * 260, std::min(L / 260, .3f), .0045f, .003f, {8, 6, 3}, .9f, Fx::SPARK, 0);
    if (me) return t;
    if (npc >= 0) {
      life.hit(npc, at, d * (2.5f + dmg * 8) + vec3{0, .6f, 0}, dmg);
      gEvents.push(EV_PED_HIT, at, 6, npc, by);
      noiseAt(SX_PUNCH, at, .5f, .8f);
    } else if (car >= 0) {
      cars.hurt(car, at, d, dmg * .09f, by);
      if (by == 0) softSpot(car, at, d);
      fx.sparks(at, d * -3, 7);
      noiseAt(SX_RICO, at, .35f, r.r(.9f, 1.2f));
    } else if (t < range - .1f) {
      bool hard = sol >= 0 && W.sol[sol].surf == SF_METAL;
      if (hard)
        fx.sparks(at, d * -4, 9);
      else
        fx.burst(at - d * .05f, d * -.8f, 6, .8f, {.62f, .58f, .52f}, .35f, .06f, Fx::VAPOUR, .2f, .6f);
      noiseAt(SX_RICO, at, .26f, r.r(.9f, 1.3f));
    }
    return t;
  }

  // ---- getting in and out ----
  vec3 stallP;
  float stallT = 0;
  bool swapped = false;  // where he last made headway on his way to a door
  static bool twoWheels(const Vehicle &c) { return c.s().cls != VC_CAR; }
  float homeSide(const Vehicle &c) const { return c.s().door.z < 0 ? -1.f : 1.f; }
  vec3 doorLocal(const Vehicle &c, float sd) const {
    const VehSpec &s = c.s();
    return twoWheels(c) ? vec3{s.seat.x + .05f, 0, sd * (s.half.z * .5f + .42f)} : vec3{s.door.x - .42f, 0, sd * (s.half.z + .34f)};
  }
  vec3 doorSpot(const Vehicle &c, float sd) const {
    vec3 p = c.at(doorLocal(c, sd));
    p.y = floorAt(p, c.p.y + .75f);
    return p;
  }
  int canEnter() const {  // the vehicle F would take: close, right way up, not racing past
    int best = -1;
    float bd = 1e9f;
    for (auto &c : cars.v) {
      if (!carNear(c, hero.p, 4)) continue;
      if ((c.up().y < .35f && !twoWheels(c)) || c.wrecked || len(c.v) > 7.5f || (c.driver > 0 && c.kind == VK_BUS && len(c.v) > 5.5f)) continue;
      vec3 l = c.local(hero.p + vec3{0, .5f, 0}), h = c.s().half;
      float d = len(vec3{std::max(0.f, fabsf(l.x) - h.x), std::max(0.f, fabsf(l.y - c.s().cy) - h.y), std::max(0.f, fabsf(l.z) - h.z)});
      if (d > (c.driver > 0 ? 3.2f : 3.6f)) continue;
      vec3 to = c.at({clampf(l.x, -h.x, h.x), 0, clampf(l.z, -h.z, h.z)}) - hero.p;
      d -= 1.6f * dot(norm(flat(to) + norm(flat(c.p - hero.p)) * .3f),
                      norm(yawDir(hero.yaw) + flat(hero.look) * .5f));  // what he faces wins over what he brushes against
      if (d < bd) {
        bd = d;
        best = c.id;
      }
    }
    return best;
  }
  void beginEnter(int i) {
    Vehicle &c = cars.v[i];
    float h = homeSide(c);
    vec3 a = doorSpot(c, h), b = doorSpot(c, -h);
    bool fa = roomAt(a, i), fb = roomAt(b, i);
    side = h;
    swapped = false;
    if (!fa && fb)
      side = -h;
    else if (fb && len(b - hero.p) + (twoWheels(c) ? 0 : 1) < len(a - hero.p))
      side = -h;
    target = i;
    stage = S_WALK;
    stT = 0;
    sitD = twoWheels(c) ? .40f : side == h ? .48f : .74f;  // from the other side he has to slide across
    mode(PM_ENTER);
    act = A_MOVE;
    aiming = false;
    aimW = 0;
    blend(.12f);
    if (!fa && !fb) {
      stage = S_IN;
      st0 = hero.p;
      sitD += .16f * len(flat(doorSpot(c, side) - hero.p));
      snd.play(SX_DOOR, .6f);
    }  // boxed in on both sides: climb in from where he is
    oldMode = c.mode;
    if (c.driver > 0) {
      c.mode = VM_SIM;
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = true;
    } else if (c.mode == VM_SIM) {
      c.in = VehCtl();
      c.in.hand = true;
    }
  }
  void stopEnter() {
    if (target >= 0) {
      Vehicle &c = cars.v[target];
      c.door = 0;
      if (c.driver > 0 && oldMode == VM_RAIL && c.lane >= 0)
        c.mode = VM_RAIL;
      else if (c.driver < 0 && stage != S_OUT)
        c.mode = oldMode;
    }
    target = -1;
  }
  void giveUp() {
    ignoreCar = target;
    ignoreT = .3f;
    stopEnter();
    mode(PM_FOOT);
    act = A_MOVE;
    ground = true;
    vy = 0;
    blend(.18f);
    float g = floorAt(hero.p, hero.p.y + .5f);
    if (g < hero.p.y - .3f)
      fall();
    else
      hero.p.y = g;
  }
  // Out of the seat over the wheel, the legs trailing. Launched sitting, his feet would swing down to the road and stand him up.
  static Skel headFirst(Skel k, vec3 right) {
    const quat up = qaxis(right, -1.05f), back = qaxis(right, -2.5f);
    const Skel o = k;
    for (int i = 0; i < J_N; i++) {
      const int hip = i == J_KNL || i == J_ANL || i == J_TOEL || i == J_SOL ? J_HIPL : i == J_KNR || i == J_ANR || i == J_TOER || i == J_SOR ? J_HIPR : -1;
      k.j[i] = hip < 0 ? o.j[0] + qrot(up, o.j[i] - o.j[0]) : o.j[0] + qrot(up, o.j[hip] - o.j[0]) + qrot(back, o.j[i] - o.j[hip]);
    }
    return k;
  }
  Skel seated(const Vehicle &c, const Look &look) const {
    VehS o;
    o.p = c.p;
    o.q = c.q;
    o.kind = (int16_t)c.kind;
    o.steer = c.steer;
    o.lean = c.lean;
    o.driver = 0;
    o.spinF = c.spin[0];
    o.spinR = c.spin[2];
    return riderSkel(o, look, 0);
  }
  static PoseKey mirrored(PoseKey k) {
    for (int i = 0; i < 4; i++) std::swap(k.v[KP_LX + i], k.v[KP_RX + i]);
    for (int i = 0; i < 3; i++) std::swap(k.v[KP_AX + i], k.v[KP_BX + i]);
    for (int i : {(int)KP_SIDE, (int)KP_HTW, (int)KP_STW}) k.v[i] = -k.v[i];
    return k;
  }
  vec3 handle(const Vehicle &c, float open) const {
    const VehSpec &s = c.s();
    float a = open * 1.12f * side;
    vec3 hinge{s.door.x + .52f, s.cy + .10f, side * s.half.z}, h{-.92f, 0, .02f * side};
    return c.at(hinge + vec3{h.x * cosf(a) - h.z * sinf(a) * side, 0, h.z * cosf(a) - h.x * sinf(a)});
  }
  // Halfway in: bent under the roof with the inner leg already inside, or a leg over the saddle.
  Skel ducking(const Vehicle &c, float yaw) const {
    const VehSpec &s = c.s();
    bool two = twoWheels(c);
    float seat = s.seat.y;
    PoseKey k =
        two ? PoseKey{{0, 0, seat + .16f, .15f, .25f, .25f, 0, 0, 0, 0, .08f, 0, -.35f, seat * .55f, .30f, -.8f, .30f, -.18f, .05f, .30f, -.18f, .05f, -.3f}}
            : PoseKey{{0,   0,    std::max(.60f, seat + .10f), .25f, .62f, .30f, 0,    .2f,  -.02f, 0,     .10f,
                       0,   .42f, std::max(.05f, seat - .42f), .18f, .2f,  .20f, .05f, .10f, .34f,  -.10f, .16f,
                       -.2f}};
    if (side > 0) k = mirrored(k);
    vec3 l = doorLocal(c, side);
    l.z -= side * (two ? .16f : .26f);
    l.x += two ? 0 : .22f;
    vec3 p = c.at(l);
    p.y = floorAt(doorSpot(c, side), c.p.y + .75f);
    if (p.y < c.p.y - .5f) p.y = c.p.y;
    return sized(solveBody(poseBody(p, yaw, k, look)), p, look.scale);
  }
  void entering(const Input &in, float dt) {
    if (target < 0 || !cars.v[target].on || len(cars.v[target].p - hero.p) > 14) {
      target = -1;
      giveUp();
      return;
    }
    Vehicle &c = cars.v[target];
    stT += dt;
    const bool two = twoWheels(c), occ = c.driver > 0;
    vec3 dl = doorLocal(c, side), sp = c.at(dl);
    sp.y = floorAt(sp, c.p.y + .75f);
    float face = atan2f(c.p.z - sp.z, c.p.x - sp.x);
    {
      vec3 in_ = c.right() * -side;
      face = atan2f(in_.z, in_.x);
    }
    bool cancel = in.hit[K_ENTER] || in.hit[K_UP] || in.hit[K_DOWN] || in.hit[K_LEFT] || in.hit[K_RIGHT] || in.hit[K_OLLIE];
    hero.v = c.v;
    if (stage != S_OUT && stage != S_IN && stage != S_WALK && len(c.v) > 4.5f) {
      giveUp();
      return;
    }
    if (stage == S_WALK) {
      if ((cancel && stT > .12f) || stT > 4.5f || len(flat(c.p - hero.p)) > 9) {
        giveUp();
        return;
      }
      if (occ) {
        c.in.brk = 1;
        c.in.hand = true;
      }
      // he does not fit through on that side: the other door, and if that is no better he climbs in from where he stands
      vec3 here = c.local(hero.p);
      if (stT <= dt * 1.5f || len(here - stallP) > .22f) {
        stallP = here;
        stallT = stT;
      } else if (stT - stallT > .45f) {
        if (!swapped && roomAt(doorSpot(c, -side), target)) {
          swapped = true;
          side = -side;
          stT = 0;
          return;
        }
        stage = S_IN;
        stT = 0;
        st0 = hero.p;
        hv = {0, 0, 0};
        sitD += .16f * len(flat(sp - hero.p));
        snd.play(SX_DOOR, .6f);
        return;
      }
      const vec3 h = c.s().half;
      vec3 l = c.local(hero.p + vec3{0, .2f, 0}), to = dl;
      float end = l.x + dl.x > (two ? 0 : -.2f) ? 1.f : -1.f;
      if (l.z * side < h.z * .7f && !two)
        to = fabsf(l.x) < h.x + .32f ? vec3{end * (h.x + .62f), 0, sgn(l.z) * std::max(fabsf(l.z), h.z + .3f)}
                                     : vec3{end * (h.x + .62f), 0, side * (h.z + .45f)};
      vec3 w = flat(c.at(to) - hero.p);
      float left = len(w), all = len(flat(sp - hero.p));
      if (left > .01f) w = w / left;
      hv = hv - flat(c.v);
      steerBody(w, std::min(4.6f, 1.2f + all * 5) + std::min(2.f, len(c.v)), dt, false);
      float gait = len(hv);
      hv += flat(c.v);
      ground = true;
      int t0 = target;
      target = -1;
      int keep = ignoreCar;
      ignoreCar = t0;
      ignoreT = all < 1.3f ? .1f : 0;
      walkOn(dt);
      if (hero.mode != PM_ENTER) {
        target = -1;
        return;
      }
      bool hit = meetCars();
      ignoreCar = keep;
      ignoreT = 0;
      if (hit) {
        stopEnterOf(t0);
        return;
      }
      target = t0;
      if (act == A_AIR) {
        act = A_MOVE;
        ground = true;
      }
      phase += gait * dt * TAU / strideOf(gait);
      if (all < .34f || (all < .8f && stT > 2.8f)) {
        st0 = hero.p;
        hv = {0, 0, 0};
        stT = 0;
        stage = two ? (occ ? S_PULL : S_IN) : c.locked && !occ ? S_SMASH : S_OPEN;
        if (stage == S_OPEN) snd.play(SX_DOOR, .8f);
        blend(.14f);
      }
      return;
    }
    if (stage == S_OUT) {
      leaving();
      return;
    }
    // from here on he is tied to the vehicle, whatever it does
    st0 += c.v * dt;
    vec3 at = st0;
    at.y = hero.p.y;
    float k = sat(stT / .16f + (stage == S_SMASH || stage == S_OPEN || (two && stage == S_PULL) ? 0 : 1));
    if (stage != S_IN) {
      hero.p = lerp(at, sp, k);
      hero.p.y = at.y + clampf(hero.p.y - at.y, -6 * dt, 6 * dt);
      hero.yaw = lerpAng(hero.yaw, face, 1 - expf(-16 * dt));
    }
    if (stage == S_SMASH) {
      if (stT > .2f && stT - dt <= .2f) {
        snd.play(SX_GLASS, .9f);
        int g = side < 0 ? VP_GLASS_L : VP_GLASS_RT;
        c.broken |= 1u << g;
        vec3 w = c.at({c.s().door.x, c.s().cy + c.s().half.y * .6f, side * c.s().half.z * .9f});
        fx.shards(w, {0, 1, 0}, 26);
        alarm = {target, c.gen, 14};
        gEvents.push(EV_CRASH, w, 2, target, 0);
      }
      if (stT > .42f) {
        stage = S_OPEN;
        stT = 0;
        st0 = hero.p;
        c.locked = false;
        snd.play(SX_DOOR, .8f);
        blend(.12f);
      }
    } else if (stage == S_OPEN) {
      if (cancel && stT < .2f) {
        giveUp();
        return;
      }
      c.door = -side * homeSide(c) * -smooth(.10f, .34f, stT);
      if (stT > .36f) {
        stT = 0;
        st0 = hero.p;
        stage = occ ? S_PULL : S_IN;
        blend(.10f);
      }
    } else if (stage == S_PULL) {
      float tj = two ? .16f : .30f;
      if (stT > tj && stT - dt <= tj) {
        jacked = true;
        Look who = crewOf(c);
        c.driver = DR_NONE;
        float sd = side;
        auto by = [&](float x) {
          vec3 q = c.at({dl.x - .75f, 0, x * (fabsf(dl.z) + .55f)});
          q.y = floorAt(q, c.p.y + .7f);
          return q;
        };
        if (!two && side != homeSide(c) && roomAt(by(-side), target)) sd = -side;
        vec3 q = by(sd);
        if (!roomAt(q, target)) q = sp;
        vec3 o = c.right() * sd - c.fwd() * .45f;  // pushed out of his own door when somebody climbs in at the other
        gEvents.push(EV_JACK, q, 0, target, 0);
        Skel seat = seated(c, who);
        life.eject(q, atan2f(o.z, o.x), who, &seat, c.v + o * (two ? 2.6f : 4.f) + vec3{0, .5f, 0}, target);
        emptyOut(c, -side);
        snd.play(SX_SHOUT, .7f, 0, who.fem ? 1.6f : 1);
      }
      if (stT > (two ? .36f : .62f)) {
        stage = S_IN;
        stT = 0;
        st0 = hero.p;
        blend(.10f);
      }
    } else if (stage == S_IN) {
      const float D = sitD;
      if (stT <= dt * 1.5f && c.mode == VM_PARKED) c.mode = VM_SIM;
      if (two && c.up().y < .9f) {
        vec3 f = norm(flat(c.fwd()));
        c.q = qlerp(c.q, qbasis(f, {0, 1, 0}), 1 - expf(-14 * dt));
        c.w = {0, 0, 0};
      }
      c.in = VehCtl();
      c.in.hand = true;
      hero.p = lerp(st0, c.p, smooth(0, D, stT));
      hero.yaw = lerpAng(hero.yaw, c.yaw(), 1 - expf(-12 * dt));
      if (stT > D) {
        takeWheel();
        if (!two) snd.play(SX_DOOR, .6f, 0, .9f);
      }
    }
  }
  // Whoever else was on board does not stay for the ride: the fare of a cab, some of the people on a bus.
  void emptyOut(const Vehicle &c, float sd) {
    static const float X[] = {3.6f, 2.7f, -1.6f, -2.6f};
    const bool bus = c.kind == VK_BUS;
    for (int n = bus ? 4 : c.kind == VK_CAB && !(c.lights & VL_TAXI) ? 1 : 0; n-- > 0;) {
      vec3 q = c.at({bus ? X[n] : -.9f, 0, sd * (c.s().half.z + .55f + .3f * (n & 1))});
      q.y = floorAt(q, c.p.y + .7f);
      if (roomAt(q, c.id)) life.stepOut(q, c.yaw() + sd * PI / 2, randomLook(r), 1);
    }
  }
  void stopEnterOf(int i) {
    target = i;
    stopEnter();
  }
  // Which side is clear to step out on: 0 when neither.
  float exitSide(const Vehicle &c) const {
    float h = homeSide(c);
    for (float s : {h, -h}) {
      vec3 p = doorSpot(c, s);
      if (roomAt(p, c.id) && fabsf(p.y - c.p.y) < 1.4f && W.clear(c.at({c.s().seat.x, c.s().cy, 0}), p + vec3{0, .8f, 0})) return s;
    }
    return 0;
  }
  void beginExit() {
    Vehicle &c = cars.v[hero.veh];
    const float v = len(c.v);
    if (v > (twoWheels(c) ? 4.5f : 6.5f)) {
      bailOut();
      return;
    }
    bool up = c.up().y > .5f;
    float s = up ? exitSide(c) : 0;
    int i = hero.veh;
    c.in = VehCtl();
    c.in.hand = true;
    c.in.brk = v > .5f ? 1 : 0;
    if (s == 0) {  // walls on both sides, or the car is on its roof: out through a window to the nearest free spot
      vec3 best;
      bool ok = false;
      const vec3 h = c.s().half;
      for (vec3 l : {vec3{-h.x - .55f, 0, 0}, vec3{h.x + .55f, 0, 0}, vec3{h.x * .5f, 0, h.z + .5f}, vec3{h.x * .5f, 0, -h.z - .5f},
                     vec3{-h.x * .7f, 0, h.z + .5f}, vec3{-h.x * .7f, 0, -h.z - .5f}}) {
        vec3 p = c.at(l);
        p.y = floorAt(p, c.p.y + 1);
        if (roomAt(p) && fabsf(p.y - c.p.y) < 2) {
          best = p;
          ok = true;
          break;
        }
      }
      if (!ok) {
        best = c.p;
        float t = carsGround(c.p, c.p.y + 5, nullptr);
        if (t > -1e8f && up) {
          best.y = t;
          ok = roomAt(best, i);
        }
        if (!ok) best = freeNear(c.p, c.p.y + 1.2f);
      }
      Skel k = sk;
      float y = c.yaw();
      c.driver = DR_NONE;
      toFoot(best, y);
      slide = flat(k.j[J_PELVIS] - hero.p);
      loc = moved(k, hero.p + slide, y, {0, 0, 0}, 0);
      blend(.45f);
      ignoreCar = i;
      ignoreT = .6f;
      gEvents.push(EV_EXIT, best, 0, i, 0);
      return;
    }
    side = s;
    target = i;
    stage = S_OUT;
    stT = 0;
    mode(PM_ENTER);
    hero.veh = -1;
    c.driver = DR_NONE;
    hero.yaw = c.yaw();
    if (!twoWheels(c)) snd.play(SX_DOOR, .7f);
    gEvents.push(EV_EXIT, c.p, 0, i, 0);
  }
  void leaving() {
    Vehicle &c = cars.v[target];
    const bool two = twoWheels(c);
    const float D = two ? .36f : .60f;
    vec3 sp = doorSpot(c, side);
    if (!two) c.door = side * homeSide(c) * smooth(0, .16f, stT);
    hero.p = lerp(c.p, sp, smooth(.12f, D, stT));
    hero.p.y = lerp(c.p.y, sp.y, smooth(.1f, D, stT));
    vec3 o = c.right() * side;
    hero.yaw = lerpAng(c.yaw(), atan2f(o.z, o.x), .35f * smooth(.2f, D, stT));
    hero.v = c.v;
    c.in.brk = len(c.v) > .5f ? 1 : 0;
    if (stT < D) return;
    int i = target;
    target = -1;
    closeT = two ? 0 : .3f;
    closing = i;
    float y = hero.yaw;
    Skel k = loc;
    toFoot(sp, y);
    loc = k;
    blend(.22f);
    ignoreCar = i;
    ignoreT = .35f;
    hv = flat(c.v);
    if (!roomAt(hero.p, i)) {
      vec3 q = hero.p, n;
      if (!W.collide(q, .29f, .42f, 1.6f, n) || len(q - hero.p) > .3f || !roomAt(q, i)) q = freeNear(hero.p, hero.p.y + .8f);
      shift(q);
    }
  }
  float closeT = 0;
  int closing = -1;
  void bailOut() {  // out of a moving car: hits the road at the speed it was doing
    int i = hero.veh;
    Vehicle &c = cars.v[i];
    float s = exitSide(c), v = len(c.v);
    sk = seated(c, look);
    vec3 out = s != 0 ? c.right() * s : c.up();
    const bool two = twoWheels(c);
    if (s == 0) {
      vec3 d = c.at({c.s().seat.x, c.s().cy + c.s().half.y + .45f, 0}) - sk.j[J_PELVIS];
      for (auto &q : sk.j) q += d;
    }
    if (!two) {
      c.door = s * homeSide(c);
      snd.play(SX_DOOR, .8f);
      closing = i;
      closeT = .4f;
    }
    hero.hurt(std::max(0.f, v - 9) * .007f);
    gEvents.push(EV_EXIT, c.p, v, i, 0);
    thrown(c.v * .94f + out * (two ? 1.8f : 3.1f) + vec3{0, .8f, 0}, cross(vec3{0, 1, 0}, norm(flat(c.v))) * std::min(7.f, v * .45f) + vec3{0, r.r(-2, 2), 0},
           i);
  }

  // ---- at the wheel ----
  void driving(const Input &in, float dt) {
    Vehicle &c = cars.v[hero.veh];
    if (!c.on) {
      toFoot(freeNear(hero.p, hero.p.y + 1), hero.yaw);
      return;
    }
    if (in.hit[K_ENTER] && sinceMode > .3f) {
      exit();
      return;
    }
    wire = std::max(0.f, wire - dt);
    if (c.door != 0) c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 3.6f);
    const bool two = c.s().cls != VC_CAR, air = !(c.contact[0] || c.contact[1] || c.contact[2] || c.contact[3]);
    VehCtl k;
    float v = c.speed(), go_ = axis(in, K_UP, K_DOWN);
    if (wire <= 0 && !hero.dead) {
      if (go_ > 0) {
        if (v < -1.5f)
          k.brk = 1;
        else
          k.thr = 1;
      } else if (go_ < 0) {
        if (v > 1.2f)
          k.brk = 1;
        else
          k.thr = -1;
      }
    } else
      k.hand = true;
    k.steer = axis(in, K_RIGHT, K_LEFT);
    k.hand |= in.down[K_OLLIE];
    k.jump = in.down[K_OLLIE];
    k.horn = in.down[K_HORN] && c.kind != VK_POLICE;
    if (in.hit[K_HORN] && c.kind == VK_POLICE) c.siren = !c.siren;
    if (k.horn && in.hit[K_HORN]) gEvents.push(EV_HORN, c.p, 1, c.id, 0);
    k.lean = two ? (in.down[K_MANUAL] || in.down[K_X] ? 1.f : air ? -go_ : 0) : 0;
    if (in.hit[K_RESET] && len(c.v) < 3 && c.up().y < .7f) {
      vec3 f = flat(c.fwd());
      if (len(f) < .1f) f = {1, 0, 0};
      c.q = qbasis(norm(f), {0, 1, 0});
      c.p.y = floorAt(c.p, c.p.y + 1.5f) + .35f;
      c.v = c.w = {0, 0, 0};
    }
    c.in = two ? bikeCtl(in, c) : k;
    hero.p = two ? bikePos(c) : c.p;
    hero.v = c.v;
    hero.yaw = two ? bikeHeading(c) : c.yaw();
    if (two && waterY(c.p.x, c.p.z) > c.p.y + .4f)
      thrown(c.v * .6f);
    else if (waterY(c.p.x, c.p.z) > c.p.y + c.s().cy + c.s().half.y * .9f) {
      vec3 p = c.p;
      p.y = waterY(p.x, p.z) - 1.3f;
      c.driver = DR_NONE;
      c.in = VehCtl();
      int i = hero.veh;
      hero.veh = -1;
      hero.p = p;
      vy = 0;
      swim0();
      ignoreCar = i;
      ignoreT = 3;
    }
  }

  // ---- knocked about ----
  void limp(const Input &in, float dt) {
    rag.slam = 0;
    rag.step(dt);
    rag.slam = std::min(rag.slam, 2 + 1.25f * fabsf(hero.v.y) + .4f * len(flat(hero.v)));
    if (rag.upT < 0) {
      hero.p = rag.p[J_PELVIS] - vec3{0, .13f, 0};
      hero.v = rag.vel();
      if (rag.slam > 9 && shake < .3f && !hero.dead) {
        hero.hurt((rag.slam - 9) * .035f);
        rag.slam = 0;
        shake = std::max(shake, .5f);
        snd.play(SX_BAIL, .7f);
      }
      vec3 up = rag.p[J_CHEST] - rag.p[J_PELVIS];
      if (len(flat(up)) > .1f) hero.yaw = lerpAng(hero.yaw, atan2f(up.z, up.x), 1 - expf(-3 * dt));
      if (hero.dead) return;
      bool hurry = false;
      for (int k = K_UP; k <= K_MANUAL; k++) hurry |= in.hit[k];
      float wy = waterY(hero.p.x, hero.p.z);
      if (rag.wet && rag.t > 1 && wy - W.ground(hero.p.x, hero.p.z, hero.p.y + .5f).y > 1.1f) {
        hero.p.y = wy - 1.3f;
        loc = moved(rag.raw(), hero.p, hero.yaw, {0, 0, 0}, 0);
        vy = 0;
        swim0();
        return;
      }
      if (rag.settled() || (hurry && rag.t > .9f && len(hero.v) < 1.2f)) {
        rag.rise();
        hero.yaw = rag.yaw;
        if (!roomAt(rag.foot)) rag.foot = freeNear(rag.foot, rag.foot.y + .8f);
      }
      return;
    }
    hero.v = {0, 0, 0};
    hero.p = damp(hero.p, rag.foot, 6, dt);
    hero.yaw = rag.yaw;
    bool go_ = len(wish(in)) > .1f;
    if (rag.standing() || (go_ && rag.upT > 1.02f)) {
      vec3 f = rag.foot;
      float y = rag.yaw;
      Skel k = moved(rag.skel(look), f, y, {0, 0, 0}, 0);
      toFoot(f, y);
      loc = k;
      blend(.2f);
      if (!roomAt(hero.p)) shift(freeNear(hero.p, hero.p.y + 1));
    }
  }
  // The end of the road: hospital or police station.
  struct Refuge {
    vec3 p;
    float yaw;
    const char *name;
  };
  static const Refuge &refuge(vec3 p, bool law) {
    static const Refuge H[] = {{{-77.6f, .14f, -888}, -PI * .5f, "ST. CLEMENT'S HOSPITAL"},
                               {{1836.5f, .14f, 961}, -PI * .5f, "EAST RIVER HOSPITAL"},
                               {{977.6f, .14f, 345}, -PI * .5f, "MIDTOWN GENERAL"},
                               {{-1549, 40, -180}, 0, "PALISADE HOSPITAL"}},
                        P[] = {{{176, .14f, -541.4f}, 0, "18TH PRECINCT"},
                               {{176, .14f, 902.6f}, 0, "14TH PRECINCT"},
                               {{1408, .14f, -313.4f}, 0, "17TH PRECINCT"},
                               {{-1729, 40, -180}, 0, "PALISADE HEIGHTS POLICE"}};
    const Refuge *t = law ? P : H;
    int b = 0;
    for (int i = 1; i < 4; i++)
      if (len(t[i].p - p) < len(t[b].p - p)) b = i;
    return t[b];
  }
  float black() const { return fadeT; }  // 0 clear .. 1 black, for the camera
  void ending(float dt) {
    hero.deadT += dt;
    if (hero.dead && hero.mode != PM_RAGDOLL && hero.mode != PM_CAR) thrown(hero.v * .6f);
    if (hero.mode == PM_CAR) {
      cars.v[hero.veh].in = VehCtl();
      cars.v[hero.veh].in.brk = .6f;
    }
    fadeT = smooth(2.9f, 3.7f, hero.deadT);
    if (hero.deadT < 3.9f) return;
    bool law = hero.busted;
    const Refuge &q = refuge(hero.p, law);
    if (hero.veh >= 0) {
      Vehicle &c = cars.v[hero.veh];
      c.driver = DR_NONE;
      c.in = VehCtl();
      c.in.hand = true;
    }
    if (hero.mode == PM_ENTER) stopEnter();
    hero.dead = hero.busted = false;
    hero.deadT = 0;
    hero.hp = 1;
    hero.armor = 0;
    hero.heat = 0;
    hero.stamina = 1;
    hero.cash -= std::min(hero.cash / 2, std::max(100L, std::min(500L, hero.cash / 10)));
    for (int i = 1; i < WP_N; i++) {
      hero.has[i] = false;
      hero.ammo[i] = 0;
    }
    hero.weapon = WP_FISTS;
    W.stream(q.p, {0, 0, 0}, true);
    vec3 p = freeNear(q.p, q.p.y + 1.2f);
    toFoot(p, q.yaw);
    board = true;
  }
  void events() {
    for (auto &e : gEvents.last) {
      if (e.type == EV_BAIL && hero.veh >= 0 && e.who == hero.veh) {
        vec3 u = gBikes[hero.veh].fling * .95f;
        const int car = gBikes[hero.veh].over;
        thrown(u + vec3{0, (car < 0 ? 1.5f : 3.4f) + std::min(3.f, e.mag * .08f), 0},
               cross(vec3{0, 1, 0}, norm(flat(u) + yawDir(hero.yaw) * .01f)) * std::min(6.f, e.mag * .35f));
        rag.over = car;
      } else if (e.type == EV_CRASH && hero.veh >= 0 && e.who == hero.veh) {
        Vehicle &c = cars.v[hero.veh];
        const float jolt = e.mag * (c.s().mass > 4000 ? .55f : 1);
        shake = std::max(shake, sat(jolt / 16));
        if (jolt > 8) hero.hurt((jolt - 8) * .008f);
        if (hero.mode == PM_CAR && jolt > 27 && dot(c.local(e.p), vec3{1, 0, 0}) > 0) {
          c.broken |= 1u << VP_GLASS_F;
          sk = headFirst(seated(c, look), c.right());
          fx.shards(c.at({c.s().half.x * .3f, c.s().cy + c.s().half.y * .6f, 0}), c.fwd() * 6, 40);
          thrown(c.fwd() * (e.mag * .62f) + vec3{0, 3.6f, 0}, c.right() * -2.5f);
        }
      } else if (e.type == EV_PUNCH && e.who == PED_HERO && !hero.dead) {
        hero.hurt(e.mag * .02f);
        shake = std::max(shake, sat(e.mag * .12f));
        if (e.mag > 4 && hero.veh < 0) thrown(norm(flat(hero.p - e.p)) * (e.mag * .9f) + vec3{0, .8f, 0});
      } else if (e.type == EV_JACK && e.by > 0 && e.who == hero.veh && hero.mode == PM_CAR) {
        Vehicle &c = cars.v[hero.veh];
        float s = sgn(dot(e.p - c.p, c.right()));
        thrown(c.v + c.right() * (3.2f * s) + vec3{0, .9f, 0});
      } else if (e.type == EV_EXPLODE) {
        vec3 d = hero.p + vec3{0, .8f, 0} - e.p;
        float l = len(d);
        bool in_ = hero.veh >= 0 && e.who == hero.veh;
        if (in_) {
          hero.hurt(3);
          thrown(vec3{r.r(-2, 2), 6, r.r(-2, 2)}, r.dir() * 4);
        } else if (l < 9 && hero.mode != PM_CAR) {
          float k = 1 - l / 9;
          hero.hurt(k * 1.1f);
          shake = std::max(shake, k);
          if (k > .2f) thrown(norm(d) * (4 + 9 * k) + vec3{0, 3 * k, 0}, r.dir() * 5);
        }
      }
    }
  }
  void aboard(const Input &in) {  // while skating: watch for the keys that end it, and for traffic
    if (in.hit[K_ENTER] && sinceMode > .25f && (sk8.st == SK_GROUND || sk8.st == SK_BAIL)) {
      hero.p = sk8.pos;
      int i = canEnter();
      if (i >= 0) {
        if (sk8.st == SK_BAIL) {
          offBail();
          return;
        }
        leaveBoard();
        beginEnter(i);
        return;
      }
    }
    deckBuf = in.hit[K_BOARD] && sinceMode > .05f ? .9f : deckBuf - DT;
    if (deckBuf > 0 && sinceMode > .25f) {
      if (sk8.st == SK_GROUND) {
        leaveBoard();
        return;
      }
      if (sk8.st == SK_BAIL) {
        offBail();
        return;
      }
    }
    if (sk8.st == SK_BAIL || sk8.fade < .5f) return;
    for (auto &c : cars.v) {
      if (c.id == sk8.tow || !carNear(c, sk8.pos, .5f)) continue;
      for (float h : {.35f, 1.f}) {
        vec3 at = sk8.pos + vec3{0, h, 0}, n;
        float d = carBall(c, at, .26f, n);
        if (d <= 0) continue;
        vec3 f = flat(n);
        if (len(f) < .3f) f = flat(sk8.pos - c.p);
        f = norm(f);
        vec3 cv = carVel(c, at);
        if (sk8.st == SK_AIR) {
          vec3 l = c.local(sk8.pos);
          const float top = c.at({clampf(l.x, -c.s().half.x, c.s().half.x), bodyTop(c.kind, clampf(l.x + .3f, -c.s().half.x, c.s().half.x)), l.z}).y;
          if (c.up().y > .7f && ((n.y > .55f && sk8.vel.y < cv.y + .5f) || top - sk8.pos.y < .34f)) {
            sk8.pos.y = std::max(sk8.pos.y, std::min(top, sk8.pos.y + .34f));
            sk8.hop(c, cv);
            break;
          }
        }
        float close = dot(cv - sk8.vel, f), own = dot(cv, f);
        if (close > 4 && own > 2.6f) {
          hero.hurt(std::max(0.f, close - 5) * .03f);
          gEvents.push(EV_PED_HIT, at, close, -2, c.driver);
          snd.play(SX_CRASH, .4f, 0, 1.2f);
          thrown(f * (own * 1.05f) + vec3{0, 1.4f + own * .15f, 0}, cross(f, vec3{0, 1, 0}) * -(1 + own * .2f));
          return;
        }
        sk8.pos += f * std::min(d, .15f);
        float vn = dot(sk8.vel - cv, f);
        if (vn < -SLAM) {
          sk8.bail(c.s().cls == VC_CAR ? "Hit a car!" : "Hit a bike!");
          return;
        }
        if (vn < 0) sk8.vel -= f * (vn * 1.15f);
        if (sk8.st != SK_GROUND) continue;
        const float d1 = wrapPi(atan2f(sk8.vel.z, sk8.vel.x) - sk8.yaw), v1 = len(flat(sk8.vel));
        if (vn < -.3f && v1 > .5f && fabsf(d1) < 1.4f)
          sk8.yaw += d1 * .25f;
        else if (in.down[K_UP] && v1 < .8f) {
          float a = wrapPi(atan2f(f.z, f.x) - sk8.yaw);
          a -= sgn(a) * std::min(fabsf(a), .95f);
          sk8.yaw += clampf(a * 3, -3.2f, 3.2f) * DT;
        }
      }  // the body turns the board along its side, as a wall does
      if (sk8.st == SK_AIR) {
        vec3 l = c.local(sk8.pos);
        if (fabsf(l.x) < c.s().half.x && fabsf(l.z) < c.s().half.z && l.y > bodyTop(c.kind, l.x)) sk8.over = c.kind;
      }
    }
  }
  void offBail() {
    Skel k = sk8.sk;
    vec3 v = (sk8.rp[0] - sk8.rq[0]) / DT;
    sk = k;
    for (int i = J_SOL; i < J_N; i++) sk.j[i] = sk.j[PARENT[i]];
    sk8.cb = Combo();
    rag.start(sk, v);
    rag.t = 1;
    mode(PM_RAGDOLL);
    board = true;
  }

  void step(const Input &in, float dt) {
    clock += dt;
    sinceMode += dt;
    shake = damp(shake, 0, 5, dt);
    ignoreT = std::max(0.f, ignoreT - dt);
    visY = damp(visY, 0, 15, dt);
    dip = damp(dip, 0, 7, dt);
    slide = damp(slide, {0, 0, 0}, 9, dt);
    fadeT = std::max(0.f, fadeT - dt * 1.4f);
    lookBack = in.down[K_V];
    if (closing >= 0 && (closeT -= dt) < 0) {
      Vehicle &c = cars.v[closing];
      if (hero.veh == closing || target == closing || !c.on || fabsf(c.door) < .01f)
        closing = -1;
      else {
        c.door = sgn(c.door) * std::max(0.f, fabsf(c.door) - dt * 4);
        if (fabsf(c.door) < .02f) {
          c.door = 0;
          snd.play(SX_DOOR, .35f);
        }
      }
    }
    if (alarm.t > 0 && alarm.id >= 0) {
      Vehicle &c = cars.v[alarm.id];
      alarm.t -= dt;
      bool on = fmodf(alarm.t, .8f) < .4f && alarm.t > 0 && c.driver < 0;
      if (c.gen == alarm.gen && c.driver < 0)
        c.lights = on ? VL_LEFT | VL_RIGHT | VL_HORN : 0;
      else
        alarm.id = -1;
    }
    events();
    static const Input none;
    const bool over = hero.dead || hero.busted;
    const Input &k = over ? none : in;
    if (over) {
      ending(dt);
    }
    if (hero.mode == PM_BOARD) {
      nearVeh = -1;
      aboard(k);
      if (hero.mode == PM_BOARD) return;
    }
    if (hero.mode == PM_FOOT)
      onFoot(k, dt);
    else if (hero.mode == PM_SWIM)
      swimming(k, dt);
    else if (hero.mode == PM_ENTER)
      entering(k, dt);
    else if (hero.riding())
      driving(k, dt);
    else if (hero.mode == PM_RAGDOLL)
      limp(k, dt);
    if (hero.mode != PM_BOARD) pose(dt);
  }

  // ---- the picture of him ----
  BodyIn standing(float dt) {  // everything he does on his own two feet, in the world
    const vec3 b = base(), F = yawDir(hero.yaw), U{0, 1, 0};
    Move m;
    m.phase = phase;
    m.speed = len(hv);
    m.lean = lean;
    m.acc = acc;
    m.crouch = std::max(sneaking ? .8f : 0, dip);
    if (aiming && m.speed > .1f) m.dir = wrapPi(atan2f(hv.z, hv.x) - hero.yaw);
    const float grip = hero.weapon ? 1.f : 0;
    if (act == A_CLIMB || act == A_VAULT || act == A_FENCE) {
      float sc;
      const float u = climbT(sc);
      PoseKey k = act == A_VAULT ? mirrored(keyAt(CL_VAULT, u)) : keyAt(CL_CLIMB, u);
      if (act == A_FENCE) {
        PoseKey a = keyAt(CL_CLIMB, u * 1.25f), v = keyAt(CL_VAULT, lerp(.25f, 1, smooth(.5f, 1, u)));
        k = mixKey(a, v, smooth(.50f, .62f, u));
      }
      const float beat = hero.p.y * 5.5f;
      if (sc < 1) {
        k = keyAt(CL_CLIMB, .2f);
        k.v[KP_LY] = .16f + .20f * sinf(beat);
        k.v[KP_RY] = .16f - .20f * sinf(beat);
        k.v[KP_LX] = k.v[KP_RX] = .22f;
      }
      BodyIn o = poseBody(b, hero.yaw, k, look);
      vec3 e = lg.car >= 0 ? cars.v[lg.car].at(lg.edge) : lg.edge, rt = cross(F, U);
      float w = act == A_VAULT ? smooth(.05f, .2f, u) * smooth(.75f, .55f, u)
                               : smooth(.02f, .14f, u) * smooth(act == A_FENCE ? .72f : .84f, act == A_FENCE ? .6f : .7f, u);
      if (sc < 1) {
        w = 1;
        for (int q = 0; q < 2; q++)
          reachTo(o, q, vec3{e.x, b.y + 1.66f + (q ? .20f : -.20f) * sinf(beat), e.z} + rt * (q ? .20f : -.20f) - F * .02f,
                  -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, 1);
      } else
        for (int q = 0; q < 2; q++)
          if (act != A_VAULT || q == 1)
            reachTo(o, q, e + rt * (q ? .20f : -.20f) + F * .05f + U * .035f, -F * .4f + rt * (q ? .6f : -.6f) - U * .4f, w, F * .02f - U * .07f);
      return o;
    }
    if (act == A_ROLL) return poseBody(b, hero.yaw, keyAt(CL_ROLL, actT), look);
    if (act == A_LAND) {
      PoseKey k = keyAt(CL_LAND, actT / actD * CL_LAND.len());
      return poseBody(b, hero.yaw, k, look, grip);
    }
    if (act == A_HIT && clip) {
      BodyIn o = poseBody(b, hero.yaw, keyAt(*clip, actT), look, 1);
      if (clip == &CL_BAT) {
        vec3 rt = cross(F, U);
        float a = lerp(-2.6f, 2.2f, smooth(.10f, .34f, actT));
        a = lerp(a, 1.2f, smooth(.36f, .6f, actT));
        vec3 t = norm(F * (sinf(a + 1.2f) * .9f) - rt * cosf(a + 1.2f) + U * lerp(.75f, .15f, smooth(.1f, .22f, actT)));
        reachTo(o, 0, o.haR + (o.haL - o.haR) * .12f, -U - rt, 1);
        gripAlong(o, 1, t);
        gripAlong(o, 0, t);
      }
      return o;
    }
    if (act == A_AIR) {
      static const PoseKey rise = {{0,     0,    .93f, .08f, .10f, 0,     .1f,  -.1f, .20f,  .20f, .09f, -.5f,
                                    -.12f, .05f, .10f, -.9f, .24f, -.16f, .14f, .10f, -.26f, .18f, .05f}},
                           drop = {
                               {0, 0, .94f, -.02f, .14f, 0, 0, 0, .16f, .10f, .13f, .1f, -.06f, .16f, .14f, -.3f, .16f, .08f, .34f, .14f, .06f, .36f, -.35f}};
      PoseKey k = mixKey(rise, drop, smooth(2.5f, -2.5f, vy));
      float fl = smooth(-6, -11, vy);
      for (int q = 0; q < 2; q++) {
        float a = clock * 9 + q * PI;
        k.v[(q ? KP_BX : KP_AX)] += .22f * fl * cosf(a);
        k.v[(q ? KP_BY : KP_AY)] += .22f * fl * sinf(a);
        k.v[q ? KP_RX : KP_LX] += .14f * fl * sinf(a);
      }
      BodyIn o = poseBody(b, hero.yaw, k, look, grip);
      if (aimW > .02f) aimPose(o, aimDir, hero.weapon == WP_SMG, aimW, kick);
      return o;
    }
    if (idleClip >= 0 && act == A_MOVE) return poseBody(b, hero.yaw, keyAt(idler(), actT), look, grip);
    BodyIn o = moveBody(b, hero.yaw, m, look, clock);
    float gl = 0, gr = 0;
    if (ground && plat < 0) {
      auto at = [&](vec3 q) { return clampf(W.ground(q.x, q.z, hero.p.y + .36f).y - hero.p.y, -.30f, .36f); };
      gl = at(o.anL);
      gr = at(o.anR);
    }
    footL = damp(footL, gl, 20, dt);
    footR = damp(footR, gr, 20, dt);
    o.anL.y += footL;
    o.toeL.y += footL;
    o.anR.y += footR;
    o.toeR.y += footR;
    o.pelvis.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haL.y += std::min(0.f, std::min(footL, footR)) * .85f;
    o.haR.y += std::min(0.f, std::min(footL, footR)) * .85f;  // each foot finds its own stair or slope
    if (slope.y < .72f && ground) {
      o.pelvis += U * -.16f;
      o.spine = norm(o.spine - flat(slope) * .35f);
      for (int q = 0; q < 2; q++) (q ? o.haR : o.haL) += U * .28f + cross(F, U) * (q ? .24f : -.24f);
    }
    if (grip > 0 && aimW < .5f)
      for (int q = 0; q < 2; q++)
        if (q || hero.weapon == WP_SMG) {
          if (hero.weapon == WP_SMG) {
            vec3 rt = cross(F, U), g = o.pelvis + F * .24f + U * .16f + rt * .08f;
            reachTo(o, q, q ? g : g + F * .16f - rt * .16f + U * .05f, -U + (q ? rt : -rt), 1, q ? rt * -.112f : U * .11f);
          } else if (len(o.pmR) < .1f)
            gripAlong(o, 1, norm(F + U * (hero.weapon == WP_BAT ? -.35f : -.9f)));
        }
    if (aimW > .02f) {
      if (gunOut())
        aimPose(o, aimDir, hero.weapon == WP_SMG, aimW, kick);
      else {
        PoseKey g = keyAt(CL_JAB, 0);
        BodyIn e = poseBody(b, hero.yaw, g, look, 1);
        o.haL = lerp(o.haL, e.haL, aimW);
        o.haR = lerp(o.haR, e.haR, aimW);
        o.pmL = e.pmL;
        o.pmR = e.pmR;
        o.look = norm(aimDir);
      }
    }
    if (hero.busted) {
      BodyIn e = poseBody(b, hero.yaw, keyAt(CL_HANDSUP, .5f), look);
      float w = smooth(0, .4f, hero.deadT);
      o.haL = lerp(o.haL, e.haL, w);
      o.haR = lerp(o.haR, e.haR, w);
      o.elbL = e.elbL;
      o.elbR = e.elbR;
    }
    return o;
  }
  BodyIn swimmer() const {  // crawl when he is going somewhere, treading water when he is not
    const vec3 b = base();
    float v = sat(len(flat(hv)) / 1.2f), a = phase;
    if (act == A_CLIMB || act == A_FENCE) return BodyIn();
    PoseKey k = {};
    float s = sinf(a), c = cosf(a), tread = clock * 4;
    float *q = k.v;
    q[KP_X] = -.10f * v;
    q[KP_Y] = lerp(.88f, 1.26f, v);
    q[KP_TILT] = lerp(.12f, 1.38f, v);
    q[KP_BEND] = lerp(.05f, -.14f, v);
    q[KP_HTW] = .16f * s * v;
    q[KP_STW] = -.42f * c * v;
    q[KP_SIDE] = 0;
    float kl = sinf(a * 3) * .13f, wl = .5f + .5f * sinf(tread);
    q[KP_LX] = lerp(.08f - .16f * wl, -.86f, v);
    q[KP_LY] = lerp(.10f + .16f * wl, 1.10f + kl, v);
    q[KP_LZ] = lerp(.16f + .12f * wl, .09f, v);
    q[KP_LP] = lerp(-.4f, -2.7f, v);
    q[KP_RX] = lerp(.08f - .16f * (1 - wl), -.86f, v);
    q[KP_RY] = lerp(.26f - .16f * wl, 1.10f - kl, v);
    q[KP_RZ] = lerp(.28f - .12f * wl, .10f, v);
    q[KP_RP] = q[KP_LP];
    q[KP_LOOK] = lerp(.05f, -.25f, v);
    auto arm = [&](int o, float t) {
      float up = sinf(t), fw = cosf(t);
      q[o] = lerp(.26f + .06f * sinf(tread * 1.3f + o), up > 0 ? -.10f - .22f * up : .16f - .30f * up, v);
      q[o + 1] = lerp(-.16f, .12f + .42f * fw, v);
      q[o + 2] = lerp(.30f + .10f * cosf(tread * 1.3f), .10f + .12f * std::max(0.f, up), v);
    };
    arm(KP_AX, a);
    arm(KP_BX, a + PI);
    return poseBody(b, hero.yaw, k, look);
  }
  void pose(float dt) {
    const bool busy =
        hero.mode != PM_FOOT || act == A_CLIMB || act == A_FENCE || act == A_ROLL || act == A_HIT || hero.weapon == WP_SMG || hero.busted || aimW > .2f;
    stowT = busy && !(hero.mode == PM_ENTER && stage == S_WALK) ? .8f : stowT - dt;
    stow = damp(stow, stowT > 0 ? 1 : 0, 11, dt);
    if (hero.mode == PM_RAGDOLL) {
      sk = rag.skel(look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
      return;
    }
    if (hero.riding()) {
      sk = seated(cars.v[hero.veh], look);
      slide = {0, 0, 0};
      loc = moved(sk, base(), hero.yaw, {0, 0, 0}, 0);
      stow = 1;
      return;
    }
    Skel t;
    if (hero.mode == PM_ENTER && target >= 0 && stage != S_WALK)
      t = doorway(cars.v[target]);
    else if (hero.mode == PM_SWIM && act != A_CLIMB && act != A_FENCE)
      t = sized(solveBody(swimmer()), base(), look.scale);
    else {
      BodyIn b = standing(dt);
      if (board && stow < .99f) hold(b);
      t = sized(solveBody(b), base(), look.scale);
    }
    Skel l = moved(t, base(), hero.yaw, {0, 0, 0}, 0);
    if (mixT < mixD) {
      mixT += dt;
      l = blendSkel(from, l, smooth(0, 1, mixT / mixD));
    }
    loc = l;
    sk = world(l);
  }
  Skel doorway(const Vehicle &c) const {  // reaching for the handle, pulling the driver out, sliding in, climbing out
    const bool two = twoWheels(c);
    Move m;
    BodyIn b = moveBody(hero.p, hero.yaw, m, look, clock);
    vec3 U{0, 1, 0}, F = yawDir(hero.yaw), rt = cross(F, U);
    const int h = side < 0 ? 0 : 1;
    if (stage == S_SMASH) {
      PoseKey k = keyAt(CL_HOOK, stT * .75f);
      if (side > 0) k = mirrored(k);
      return sized(solveBody(poseBody(hero.p, hero.yaw, k, look, 1)), hero.p, look.scale);
    }
    if (stage == S_OPEN) {
      b.spine = norm(b.spine + F * .12f);
      reachTo(b, h, handle(c, fabsf(c.door)), -U + rt * (h ? .6f : -.6f), smooth(0, .10f, stT));
      return sized(solveBody(b), hero.p, look.scale);
    }
    if (stage == S_PULL) {
      float w = smooth(0, .22f, stT), out = smooth(.26f, .5f, stT);
      b.spine = norm(b.spine + F * (.55f * w * (1 - out)) - F * (.25f * out));
      b.pelvis -= U * (.10f * w) + F * (.10f * out);
      b.shR = norm(b.shR + F * (.5f * out));
      vec3 s = c.at(c.s().seat + vec3{.05f, .35f, side * .12f}), e = c.at(doorLocal(c, side) + vec3{-.7f, 1.0f, side * .4f});
      for (int q = 0; q < 2; q++) reachTo(b, q, lerp(s, e, out) + rt * (q ? .1f : -.1f), -U + rt * (q ? .5f : -.5f), w * smooth(.62f, .5f, stT));
      return sized(solveBody(b), hero.p, look.scale);
    }
    Skel a = sized(solveBody(b), hero.p, look.scale), d = ducking(c, c.yaw()), s = seated(c, look);
    if (stage == S_OUT) {
      float D = two ? .36f : .60f, u = sat((stT - (two ? 0 : .10f)) / (D - (two ? 0 : .10f)));
      return u < .5f ? blendSkel(s, d, smooth(0, .5f, u)) : blendSkel(d, a, smooth(.5f, 1, u));
    }
    vec3 q = st0;
    a = moved(a, hero.p, hero.yaw, q, hero.yaw);
    float u = sat(stT / sitD);
    return u < .42f ? blendSkel(a, d, smooth(0, .42f, u)) : blendSkel(d, s, smooth(.42f, 1, u));
  }
  void hold(BodyIn &b) const {
    float w = 1 - stow;
    vec3 F = yawDir(hero.yaw), rt = cross(F, vec3{0, 1, 0}), sh = shoulderAt(b, 0);
    reachTo(b, 0, sh - vec3{0, .50f, 0} - rt * .055f + F * .03f, -F - rt * .3f, w, rt * .085f);
  }  // the board rides under the left arm
  // Where the carried skateboard is: under the arm, or across the back when both hands are busy.
  mutable bool put = false;  // the board is with the car or strapped to the bike, and stays there when he is thrown off
  bool carried(vec3 &p, quat &q) const {
    if (hero.riding())
      put = true;
    else if (hero.mode != PM_RAGDOLL)
      put = false;
    if (!board || put || hero.mode == PM_BOARD || (hero.mode == PM_ENTER && (stage == S_IN || (stage == S_OUT && stT < .35f)))) return false;
    const vec3 *j = sk.j;
    vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), rt = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, rt));
    vec3 a = norm(f + up * .12f), lie = cross(norm(j[J_ELL] - j[J_HAL]), a), n = norm(projPlane((dot(lie, rt) < 0 ? lie : -lie) - rt * .30f - up * .03f, a)),
         p0 = j[J_HAL] + vec3{0, .105f, 0} + n * .058f + f * .02f - n * DECK_Y;  // flat against the outside of the forearm
    quat q0 = qbasis(a, n);
    a = norm(up + rt * .35f);
    n = norm(projPlane(-f, a));
    vec3 p1 = j[J_CHEST] - f * .155f - up * (hero.mode == PM_SWIM ? .20f : .05f);
    float w = smooth(0, 1, stow);
    p = lerp(p0, p1, w) - (rt + f * .5f) * (.20f * sinf(PI * w));
    q = qlerp(q0, qbasis(a, n), w);
    return true;
  }

  // ---- drawing, from the snapshot only ----
  void makeGuns() {
    Mesh m;
    MB b(&m);
    b.st = S(0xb98a4e, M_WOOD, .45f);
    Ring w[] = {{{0, 0, -.13f}, {.017f, 0, 0}, {0, .017f, 0}, rgb(0x3a2a1c)}, {{0, 0, -.115f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},
                {{0, 0, .12f}, {.014f, 0, 0}, {0, .014f, 0}, rgb(0x2a2422)},  {{0, 0, .13f}, {.0145f, 0, 0}, {0, .0145f, 0}, rgb(0xc09a5e)},
                {{0, 0, .40f}, {.024f, 0, 0}, {0, .024f, 0}, rgb(0xc8a468)},  {{0, 0, .62f}, {.032f, 0, 0}, {0, .032f, 0}, rgb(0xcfae72)},
                {{0, 0, .70f}, {.030f, 0, 0}, {0, .030f, 0}, rgb(0xcfae72)},  {{0, 0, .715f}, {.012f, 0, 0}, {0, .012f, 0}, rgb(0xcfae72)}};
    for (auto &r_ : w) {
      r_.mat = M_PLAIN;
      r_.rough = .45f;
    }
    b.loft(w, 8, 12);
    gun[WP_BAT].upload(m);
    m.clear();  // built along z, the thumb side of the fist
    b.st = S(0x23252a, M_METAL, .38f, 0, .5f);
    b.roundBox({.055f, 0, .062f}, {.095f, .012f, .017f}, .004f);
    b.st = S(0x3a3d44, M_METAL, .30f, 0, .7f);
    b.roundBox({.052f, 0, .078f}, {.100f, .0115f, .011f}, .003f);
    b.cyl({.14f, 0, .070f}, {.158f, 0, .070f}, .006f, .006f, 8);
    b.st = S(0x17181b, M_PLAIN, .7f);
    b.X = mTrans({-.012f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, .22f));
    b.roundBox({0, 0, -.008f}, {.021f, .0135f, .058f}, .005f);
    b.X = mat4();
    b.st = S(0x23252a, M_METAL, .4f, 0, .5f);
    b.box({.045f, 0, .025f}, {.022f, .003f, .003f});
    b.box({.066f, 0, .036f}, {.003f, .003f, .013f});
    b.box({.142f, 0, .092f}, {.004f, .002f, .004f});
    gun[WP_PISTOL].upload(m);
    m.clear();
    b.st = S(0x1f2125, M_METAL, .45f, 0, .5f);
    b.roundBox({.09f, 0, .075f}, {.155f, .018f, .030f}, .006f);
    b.st = S(0x2c2f35, M_METAL, .35f, 0, .6f);
    b.cyl({.24f, 0, .080f}, {.36f, 0, .080f}, .010f, .010f, 10);
    b.cyl({.31f, 0, .080f}, {.365f, 0, .080f}, .014f, .014f, 10);
    b.st = S(0x141518, M_PLAIN, .7f);
    b.roundBox({0, 0, -.005f}, {.021f, .014f, .058f}, .005f);
    b.roundBox({.165f, 0, .030f}, {.034f, .017f, .022f}, .006f);
    b.st = S(0x2a2c31, M_METAL, .4f, 0, .5f);
    b.X = mTrans({.085f, 0, .0f}) * mQuat(qaxis({0, 1, 0}, -.14f));
    b.roundBox({0, 0, -.045f}, {.017f, .011f, .095f}, .003f);
    b.X = mat4();
    b.st = S(0x1b1d21, M_METAL, .5f, 0, .4f);
    b.box({-.13f, 0, .088f}, {.070f, .006f, .006f});
    b.box({-.13f, 0, .050f}, {.070f, .005f, .005f});
    b.roundBox({-.205f, 0, .055f}, {.008f, .014f, .050f}, .004f);
    b.box({.20f, 0, .112f}, {.004f, .003f, .008f});
    b.box({-.02f, 0, .112f}, {.008f, .008f, .007f});
    gun[WP_SMG].upload(m);
  }
  void drawItem(const Skel &k, int item, vec3 aim = {0, 0, 0}) {  // whatever anyone holds in the right fist: Weapon in the low bits, 16 for the muzzle flash.
                                                                  // aim: where a gun points, else along the forearm. Police use it too
    int w = item & 15;
    if (w <= 0 || w >= WP_N) return;
    if (!gun[w].n) makeGuns();
    vec3 h = k.j[J_HAR], fd = norm(h - k.j[J_ELR]), pm = k.j[J_PMR] - h;
    if (len(pm) < .05f) pm = restPalm(fd, cross(norm(k.j[J_CHEST] - k.j[J_PELVIS]), norm(k.j[J_SHR] - k.j[J_SHL])), {0, 1, 0}, 1);
    pm = norm(pm);
    vec3 x = projPlane(fd, pm);
    if (len(x) < .1f) return;
    x = norm(x);
    vec3 z = cross(-pm, x), o = h + x * .075f + pm * .028f;
    if (w >= WP_PISTOL && len(aim) > .1f) {
      x = norm(lerp(x, norm(aim), sat(len(aim))));
      z = norm(projPlane({0, 1, 0}, x));
      o = h + fd * .06f + pm * .028f;
    }
    mat4 X = frame(x, cross(z, x), z, o);
    R.inst(&gun[w], X);
    if (item & 16) {
      vec3 m = xform(X, {w == WP_SMG ? .40f : .20f, 0, .075f});
      R.light(m, vec3{1, .72f, .35f} * 4.f, 3.6f);
    }
  }
  void draw(MB &b, const Snap &s, const View &v) {
    if (s.flags & SNF_HIDE) return;
    bool hide = false;
    if (hide || len(v.eye - s.sk.j[J_HEAD]) < .42f) return;
    drawPerson(b, s.sk, look, 0);
    drawItem(s.sk, s.item, s.aim);
    if (s.mode != PM_CAR && s.mode != PM_BIKE && s.mode != PM_SWIM) fx.feet(s.sk, len(s.pos - v.eye));
  }
  // Cross hairs, or brackets round whoever is locked on. Drawn over the finished picture.
  void sight(const View &v, float a = 1) const {
    if (aimW < .3f || hero.mode != PM_FOOT) return;
    vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f), d = aimAt - v.eye;
    float z = dot(d, f), k = ui.H * .5f / tanf(v.fov * .5f);
    if (z < .3f) return;
    float x = ui.W * .5f + dot(d, rt) / z * k, y = ui.H * .5f - dot(d, up) / z * k;
    a *= smooth(.3f, .9f, aimW);
    bool lock = lockNpc >= 0 || lockCar >= 0;
    vec4 c = lock ? vec4{1, .30f, .22f, .95f * a} : vec4{1, 1, 1, .9f * a}, sh{0, 0, 0, .45f * a};
    float g = lock ? clampf(k * (lockCar >= 0 ? 1.1f : .42f) / z, 11, 70) : 6 + 9 * kick, L = lock ? 9 : 8;
    for (int i = 0; i < 4; i++) {
      float sx = i & 1 ? 1.f : -1.f, sy = i & 2 ? 1.f : -1.f;
      for (int p = 0; p < 2; p++) {
        vec4 q = p ? c : sh;
        float o = p ? 0 : 1;
        if (lock) {
          ui.rect(x + sx * g - (sx > 0 ? L : 0) - o, y + sy * g - 1 - o, L + 2 * o, 2 + 2 * o, q);
          ui.rect(x + sx * g - 1 - o, y + sy * g - (sy > 0 ? L : 0) - o, 2 + 2 * o, L + 2 * o, q);
        } else if (i & 1)
          ui.rect(x + (sy * (g + L * .5f)) - L * .5f - o, y - 1 - o, L + 2 * o, 2 + 2 * o, q);
        else
          ui.rect(x - 1 - o, y + (sy * (g + L * .5f)) - L * .5f - o, 2 + 2 * o, L + 2 * o, q);
      }
    }
  }
  void write(Snap &s) const {
    s.mode = hero.mode;
    s.veh = hero.veh;
    s.shake = shake;
    if (hero.mode == PM_BOARD) {
      s.flags |= SNF_BOARD;
      return;
    }
    s.sk = sk;
    s.pos = hero.mode == PM_FOOT ? base() : hero.p;
    s.vel = hero.v;
    s.up = {0, 1, 0};
    s.heading = hero.yaw;
    s.flags = hero.mode == PM_FOOT && ground ? SNF_GROUND : 0;
    if (hero.mode == PM_RAGDOLL && rag.upT < 0) s.flags |= SNF_BAIL;
    s.item = hero.mode == PM_FOOT && act != A_CLIMB && act != A_VAULT && act != A_FENCE ? hero.weapon | (flashT > 0 ? 16 : 0) : 0;
    s.aim = hero.mode == PM_FOOT && gunOut() ? aimDir * aimW : vec3{0, 0, 0};
    s.boardP = hero.p;
    if (carried(s.boardP, s.boardQ)) s.flags |= SNF_BOARD;
    if (hero.mode == PM_CAR && hero.veh >= 0) s.sk = seated(cars.v[hero.veh], look);
    if (hero.mode == PM_BIKE) {
      const Vehicle &c = cars.v[hero.veh];
      s.sk = riderSkel(bikeSnap(c), look, 0);
      s.flags |= bikeFlags(c);
    }
  }
};
static Player player;
// ---- police and gangsters: how they act (what they are is in 53_police.inc) ----
static float pilotRisk(int slot, vec3 &p, vec3 &v) {
  if (slot > NPC_ALL) return -1;
  if (slot == NPC_ALL) {
    if (hero.mode != PM_FOOT && hero.mode != PM_BOARD && hero.mode != PM_RAGDOLL) return 0;
    p = hero.p;
    v = hero.v;
    return .45f;
  }
  const auto &n = life.npc[slot];
  if (!n.on) return 0;
  p = n.p;
  v = n.rag >= 0 ? vec3{0, 0, 0} : n.v;
  return n.rag >= 0 ? .7f : .32f;
}
static vec3 slower(vec3 v, float most) {
  float l = len(v);
  return l > most ? v * (most / l) : v;
}
static vec3 turned(vec3 d, float a) {
  float c = cosf(a), s = sinf(a);
  return {d.x * c - d.z * s, d.y, d.x * s + d.z * c};
}  // about the vertical, positive to the right

// ---- people ----
int Police::person(int role, vec3 p, float yaw, int weapon, int un) {
  for (int k = 0; k < LAW_N; k++)
    if (!a[k].on) {
      Actor n;
      n.on = true;
      n.role = role;
      n.id = 20000 + (++ids % 9000);
      n.p = p;
      n.p.y = W.ground(p.x, p.z, p.y + .8f).y;
      n.yaw = yaw;
      n.dir = yawDir(yaw);
      n.weapon = weapon;
      n.unit = un;
      n.hp = role == AR_SWAT ? 1.1f : .6f;
      n.fire = r.r(.4f, 1.3f);
      n.phase = r.r(0, 6);
      n.job = Actor::HUNT;
      n.hostile = true;
      n.look = roleLook(RL_COP, r);
      if (role == AR_SWAT) {
        n.look.hatT = 7;
        n.look.hat = n.look.top = rgb(0x14161a);
        n.look.pants = rgb(0x181a1f);
        n.look.topT = 5;
        n.look.top = rgb(0x1d2025);
        n.look.top2 = rgb(0x0c0d10);
        n.look.wear = WR_BELT;
        n.look.baggy = 1.3f;
        n.look.shoeT = 2;
        n.look.shoe = rgb(0x0e0e10);
        n.look.glasses = true;
        n.look.belly = 0;
      }
      a[k] = n;
      auto &o = life.npc[NPC_N + k];
      o = {};
      o.on = true;
      o.id = n.id;
      o.p = n.p;
      o.yaw = yaw;
      dress(k, n.look);
      return k;
    }
  return -1;
}
void Police::dress(int k, const Look &l) { a[k].look = life.npc[NPC_N + k].look = faces[a[k].id & 63] = l; }
int Police::thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile, float hp) {
  int i = person(AR_THUG, p, yaw, weapon);
  if (i < 0) return -1;
  dress(i, k);
  a[i].hostile = hostile;
  a[i].job = hostile ? Actor::HUNT : Actor::BEAT;
  a[i].hp = hp;
  return NPC_N + i;
}
void Police::drop(int k) {
  Actor &n = a[k];
  if (n.rag >= 0) ragOf[n.rag] = -1;
  n.on = false;
  n.rag = -1;
  life.npc[NPC_N + k].on = false;
}
void Police::say(Actor &n, const char *s, float t) {
  if (n.sayT > 0) return;
  n.say = s;
  n.sayT = t;
  if (len(n.p - hero.p) < 30) noiseAt(SX_SHOUT, n.p + vec3{0, 1.6f, 0}, .5f, n.look.fem ? 1.5f : r.r(.86f, 1.05f));
}

// Somebody strikes or shoots one of them. dmg 0..1 of an ordinary man's health.
void Police::hit(int k, vec3 at, vec3 dv, float dmg) {
  Actor &n = a[k];
  if (!n.on) return;
  n.struck = gTime;
  n.hp -= dmg;
  n.react = 1;
  n.hold = 0;
  n.duck = 0;
  if (n.role == AR_THUG && !n.hostile) {
    n.hostile = true;
    n.job = Actor::HUNT;
  }
  if (n.hp <= 0 && !n.out) {
    n.out = true;
    if (n.unit >= 0) u[n.unit].t = 0;
    n.unit = -1;
  }
  if (n.rag < 0 && (n.out || len(dv) > (n.role == AR_SWAT ? 6.f : 3.4f))) {
    for (int i = 0; i < RAG_ALL - RAG_N; i++)
      if (ragOf[i] < 0) {
        n.rag = i;
        ragOf[i] = k;
        rag[i].start(walkSkel(n.p, n.yaw, n.phase, n.sp, 0, 0, false, n.look, n.id), n.v);
        break;
      }
    if (n.rag < 0) {
      n.stun = 1.2f;
      if (n.out) n.downT = .01f;
    }
  }
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    if (g.upT >= 0) g.start(g.skel(n.look), {0, 0, 0});
    g.hit(at, dv);
  } else {
    n.v += flat(dv) * .5f;
    n.stun = std::max(n.stun, .28f + .1f * len(dv));
    n.swing = -1;
  }
}

vec3 Police::outOfCars(vec3 p, float r) {
  for (auto &c : cars.v) {
    if (!c.on || fabsf(c.p.x - p.x) > 7 || fabsf(c.p.z - p.z) > 7 || !carNear(c, p, r)) continue;
    vec3 l = c.local(p), h = c.s().half;
    if (l.y > c.s().cy + h.y || l.y < -1.6f || fabsf(l.x) > h.x + r || fabsf(l.z) > h.z + r) continue;
    float x = h.x + r - fabsf(l.x), z = h.z + r - fabsf(l.z);
    if (x < z)
      l.x += sgn(l.x) * x;
    else
      l.z += sgn(l.z) * z;
    vec3 q = c.at(l);
    p.x = q.x;
    p.z = q.z;
  }
  return p;
}
// Which way to walk to get on in direction d: straight on, or along whatever stands in the way.
vec3 Police::course(Actor &n, vec3 d, float L) {
  vec3 o = n.p + vec3{0, .75f, 0};
  auto open = [&](vec3 w, float l) { return W.ray(o, w, l, true) >= l && carsRay(o, w, l) >= l; };
  if (open(d, L)) {
    n.turn = 0;
    return d;
  }
  const int s0 = n.turn ? n.turn : open(turned(d, .9f), 2.6f) ? 1 : -1;
  for (float g : {.5f, .95f, 1.4f, 1.9f, 2.5f})
    for (int s : {s0, -s0}) {
      if (s != s0 && n.turn) continue;
      vec3 w = turned(d, g * s);
      if (open(w, 1.5f)) {
        n.turn = s;
        return w;
      }
    }
  n.turn = -s0;
  return -d;
}
void Police::go(Actor &n, vec3 to, float sp, float dt, bool face) {
  vec3 e = flat(to - n.p), w{0, 0, 0};
  float l = len(e);
  if (l > .12f && sp > 0 && n.stun <= 0) {
    if ((n.probe -= dt) <= 0) {
      n.probe = .12f;
      n.dir = course(n, e / l, std::min(l, 3.2f));
    }
    w = n.dir * std::min(sp, l * 4);
  }
  n.v = lerp(flat(n.v), w, 1 - expf(-7 * dt));
  vec3 q = n.p + n.v * dt, nn;
  for (int i = 0; i < LAW_N; i++)
    if (a[i].on && !a[i].out && &a[i] != &n) {
      vec3 s = flat(q - a[i].p);
      float m = len(s);
      if (m < .62f && m > .01f) q += s * ((.62f - m) * .12f / m);
    }
  W.collide(q, .3f, .45f, 1.6f, nn);
  q = outOfCars(q, .3f);
  n.v = slower(flat(q - n.p) / dt, 9);
  q.y = n.p.y;
  float g = W.ground(q.x, q.z, n.p.y + .5f).y;
  q.y = g > n.p.y ? g : std::max(g, n.p.y - 7 * dt);
  n.p = q;
  n.sp = len(n.v);
  n.phase += n.sp * dt * TAU / strideOf(n.sp);
  if (face && n.sp > .3f) n.yaw = lerpAng(n.yaw, atan2f(n.v.z, n.v.x), 1 - expf(-9 * dt));
}

// ---- fighting ----
// Where to aim: at his chest, or at the car he sits in, or at one of its tyres.
vec3 Police::mark(bool tyre) {
  if (hero.veh < 0 || hero.mode != PM_CAR) return hero.p + vec3{0, hero.mode == PM_RAGDOLL ? .3f : hero.mode == PM_BIKE ? 1.0f : 1.15f, 0};
  const Vehicle &c = cars.v[hero.veh];
  return tyre ? c.at(wheelHub(c.kind, 2 + r.i(2), c.susp[2], nullptr)) : c.at({r.r(-.6f, .5f), c.s().cy + .25f, 0});
}
bool Police::lineFree(vec3 o, vec3 to, int self) {
  vec3 d = to - o;
  float L = len(d);
  d = d / std::max(L, .1f);
  if (!W.clear(o, to)) return false;
  for (int i = 0; i < NPC_ALL; i++) {
    const auto &n = life.npc[i];
    if (!n.on || i == self) continue;
    vec3 e = n.p + vec3{0, 1, 0} - o;
    float t = dot(e, d);
    if (t < .3f || t > L - .4f) continue;
    e -= d * t;
    if (e.x * e.x + e.z * e.z < .2f && fabsf(e.y) < 1.1f) return false;
  }
  int c = -1;
  float t = carsRay(o, d, L, &c);
  return t > L - 1.5f || c == hero.veh;
}
void Police::shoot(int k) {
  Actor &n = a[k];
  const bool smg = n.weapon == WP_SMG, tyre = hero.stars() >= 4 && n.role != AR_THUG && r.chance(.35f);
  vec3 to = mark(tyre), f = yawDir(n.yaw), o = eye(n) + f * .62f + vec3{-f.z, 0, f.x} * .14f - vec3{0, .14f, 0};
  float d = len(to - o), hv = len(hero.riding() ? hero.v * .5f : hero.v),
        ok = lerp(.42f, .10f, sat((d - 4) / 26)) *
             (hv > 5      ? .5f
              : hv > 2.5f ? .75f
                          : 1) *
             (smg ? .62f : 1) * (n.shots == 0 ? .25f : 1) *
             (dot(norm(flat(n.p - hero.p)), norm(flat(hero.look) + vec3{1e-3f, 0, 0})) < .3f ? .5f : 1);  // from behind his back they seldom hit
  n.shots++;
  n.flash = .05f;
  n.kick = 1;
  vec3 e = norm(to - o), sd{-e.z, 0, e.x};
  if (!r.chance(ok)) to += sd * (r.r(.5f, 1.3f) * (r.chance(.5f) ? 1 : -1)) + vec3{0, r.r(-.1f, .7f), 0};
  e = norm(to - o);
  noiseAt(smg ? SX_SMG : SX_SHOT, o, .75f, r.r(.9f, 1.02f));
  fx.flash(o + e * .2f, e);
  gEvents.push(EV_SHOT, o, 1, NPC_N + k, n.role == AR_THUG ? DR_GANG : DR_COP);
  float t = player.bullet(o, e, 70, (smg ? .13f : .22f) * (hero.mode == PM_CAR ? .5f : 1.f), n.role == AR_THUG ? DR_GANG : DR_COP, NPC_N + k);
  if (tyre && hero.veh >= 0)
    for (int w = 0; w < 4; w++)
      if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.3f)) puncture(hero.veh, w);
}
// Fists, a bat or a nightstick: two at a time come close, the others wait around him.
void Police::brawl(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const bool bat = n.weapon != WP_FISTS;
  const float reach = bat ? 1.35f : 1.0f;
  n.aim = damp(n.aim, 0, 10, dt);
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  if (n.swing >= 0) {
    float at = n.blow == 0 ? .09f : n.blow == 1 ? .13f : n.blow == 2 ? .19f : .26f, t0 = n.swing;
    n.swing += dt;
    go(n, n.p + e * std::max(0.f, d - .8f), 2.4f, dt, false);
    if (t0 < at && n.swing >= at && d < reach + .45f && fabsf(hero.p.y - n.p.y) < 1.1f && !hero.dead && hero.mode != PM_CAR) {
      float hurt = bat ? .085f : n.blow == 2 ? .06f : .035f;
      hero.hurt(hurt * (n.role == AR_THUG ? 1.f : .8f));
      hurtT = 0;
      player.shake = std::max(player.shake, .16f);
      snd.play(SX_PUNCH, .8f, 0, bat ? .8f : r.r(.95f, 1.1f));
      gEvents.push(EV_PUNCH, h + vec3{0, 1.3f, 0}, 1, PED_HERO, n.role == AR_THUG ? DR_GANG : DR_COP);
      if (bat && r.chance(.22f) && hero.mode == PM_FOOT) player.thrown(e * 3.4f + vec3{0, .8f, 0});
    }
    if (n.swing > (bat ? .62f : n.blow == 2 ? .48f : .34f)) {
      n.swing = -1;
      n.fire = !bat && n.blow < 2 && r.chance(.6f) ? .05f : r.r(.55f, 1.5f);
      n.blow = bat ? 4 : n.fire < .1f ? n.blow + 1 : 0;
    }
    return;
  }
  const bool mine = melee < 2;
  if (d < 6) melee += mine;
  vec3 ring = h - turned(e, sinf(gTime * .35f + k * 2.4f) * 1.0f) * (mine ? reach * .85f : 2.7f);
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-(d < 4 ? 9 : 0) * dt));
  go(n, d > 4 ? h : ring, d > 4 ? (n.role == AR_THUG ? 5.4f : 5.7f) : mine ? 3 : 1.8f, dt, d > 4);
  if (d < 3) n.fire -= dt;
  if (mine && d < reach + .3f && n.fire <= 0 && n.stun <= 0) {
    n.swing = 0;
    n.blow = bat ? 4 : n.blow > 2 ? 0 : n.blow;
    snd.play(SX_SWING, .4f, 0, bat ? .8f : 1.1f);
  }
}
void Police::shootout(int k, vec3 h, float d, float dt) {
  Actor &n = a[k];
  const int most[] = {1, 1, 2, 3, 3, 4};
  const float R = n.weapon == WP_SMG ? 20.f : 16.f;
  vec3 e = norm(flat(h - n.p) + vec3{1e-3f, 0, 0});
  const bool ready = n.sees && d < R * 1.7f && n.stun <= 0;
  n.aim = damp(n.aim, ready && n.duck <= 0 ? 1.f : 0.f, 9, dt);
  n.duck -= dt;
  if ((n.think -= dt) <= 0) {  // a new place to stand: behind a car, a step aside, or closer
    n.think = r.r(1.1f, 2.3f);
    n.block = -1;
    const vec3 m = mark(), tall{0, 1.38f, 0};
    n.post = n.p + e * (d > R * .8f ? 4.f : d < 5 ? -3.f : 0.f);
    auto clearAt = [&](vec3 q) { return lineFree(q + tall + norm(m - q - tall) * .5f, m, NPC_N + k); };
    if (!clearAt(n.post) || r.chance(.6f))
      for (int i = 0; i < 6; i++) {
        vec3 q = n.p + turned(e, ((i + n.id) & 1 ? 1.4f : -1.4f)) * (1.2f + i * .9f) + e * r.r(-1.5f, 1.5f);
        if (len(q - h) > 4 && clearAt(q)) {
          n.post = q;
          break;
        }
      }
    float best = 9;
    if (n.job != Actor::POST)
      for (auto &c : cars.v)
        if (c.on && c.id != hero.veh && c.s().cls == VC_CAR && len(c.v) < .5f && !c.wrecked && len(c.p - n.p) < 14) {
          vec3 w = norm(flat(c.p - h)), q = c.p + w * (fabsf(dot(w, c.fwd())) * c.s().half.x + fabsf(dot(w, c.right())) * c.s().half.z + .55f) +
                                            turned(w, PI / 2) * ((k % 4 - 1.5f) * .95f);
          float g = len(flat(q - n.p)), x = len(flat(q - h));
          if (g < best && x > 5 && x < R * 1.2f && clearAt(q)) {
            best = g;
            n.post = q;
            n.block = c.id;
          }
        }
  }
  const bool shelter = n.block >= 0 && len(flat(n.post - n.p)) < .7f;
  n.crouch = damp(n.crouch, shelter && n.duck > 0 ? 1.f : ready && n.sp < .5f ? .28f : 0.f, 6, dt);
  if (!n.sees || d > R * 1.4f) {
    if (n.job == Actor::POST)
      go(n, n.p, 0, dt);
    else
      go(n, h, n.role == AR_SWAT ? 5.0f : 5.6f, dt);
    return;
  }
  n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-10 * dt));
  go(n, n.job == Actor::POST ? n.p : n.post, len(flat(n.post - n.p)) > 3 ? 4.6f : 1.7f, dt, false);
  vec3 m = mark();
  n.pitch = damp(n.pitch, atan2f(m.y - eye(n).y + .1f, std::max(1.f, d)), 9, dt);
  n.at = m;
  n.fire -= dt;
  if (n.aim > .85f && n.fire <= 0 && shooters < most[std::min(5, hero.stars())] + (n.role == AR_THUG) && !hero.dead && !hero.busted &&
      hero.mode != PM_RAGDOLL) {
    n.open = lineFree(eye(n) - vec3{0, .24f, 0}, m, NPC_N + k);
    if (!n.open) {
      n.fire = .4f;
      n.think = std::min(n.think, .15f);
      return;
    }
    shoot(k);
    if (n.weapon == WP_SMG && ++n.blow % 4)
      n.fire = .11f;
    else {
      n.fire = r.r(.95f, 1.7f);
      if (n.block >= 0 && r.chance(.5f)) n.duck = r.r(.9f, 1.7f);
    }
  }
  if (n.fire < 1.0f && n.aim > .5f && n.open) shooters++;
}

// His round: along the pavement, now and then a stop to look about. Never over the road, and never standing in it.
void Police::stroll(Actor &n, float d, float dt) {
  const auto &net = life.net;
  auto off = [&](int i) {
    const auto &q = net.link[i];
    return len(flat(n.p - q.p - q.d * clampf(dot(n.p - q.p, q.d), 0, q.len)));
  };
  if (n.block < 0 || n.block >= (int)net.link.size() || off(n.block) > 9) {
    n.block = net.find(n.p, 40);
    if (n.block < 0) {
      go(n, n.p, 0, dt);
      return;
    }
  }
  const auto *q = &net.link[n.block];
  float s = dot(n.p - q->p, q->d);
  if (s > q->len - 1.2f) {
    int b = q->rev, c = 0;
    for (int o : net.node[q->b].out)
      if (o != q->rev && net.link[o].kind != WalkNet::CROSS && r.i(++c) == 0) b = o;
    n.block = b;
    q = &net.link[b];
    s = std::max(0.f, dot(n.p - q->p, q->d));
  }
  n.beat -= dt;
  if (n.beat < -9) n.beat = off(n.block) < 2.5f && q->kind != WalkNet::CROSS ? r.r(4, 14) : -5;
  go(n, n.beat > 0 ? n.p : q->p + q->d * std::min(q->len, s + 2.5f) + WalkNet::side(q->d) * lerp(q->lo, q->hi, .3f + .4f * ((n.id & 7) / 7.f)), 1.25f, dt);
  if (n.beat > 0 && d < 12) {
    vec3 e = flat(hero.p - n.p);
    n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-3 * dt));
  }
}
void Police::act(int k, float dt) {
  Actor &n = a[k];
  auto &o = life.npc[NPC_N + k];
  n.t += dt;
  n.react = std::max(0.f, n.react - dt * 1.5f);
  n.stun = std::max(0.f, n.stun - dt);
  n.kick = damp(n.kick, 0, 14, dt);
  n.flash -= dt;
  if ((n.sayT -= dt) <= 0) n.say = nullptr;
  vec3 h = hero.p;
  float d = len(h - n.p);
  if (n.rag >= 0) {
    Ragdoll &g = rag[n.rag];
    g.step(dt);
    n.p = g.p[0];
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.v = {0, 0, 0};
    n.sp = 0;
    if (n.out) {
      n.downT += dt;
      if (n.downT > 6 && (n.downT > 45 || ::unseen(n.p, 18))) {
        drop(k);
        return;
      }
    } else {
      if (g.upT < 0 && g.settled()) g.rise();
      if (g.standing()) {
        n.p = g.foot;
        n.yaw = g.yaw;
        ragOf[n.rag] = -1;
        n.rag = -1;
        n.stun = .2f;
      }
    }
  } else if (n.out) {
    n.downT += dt;
    n.sp = 0;
    if (n.downT > 45 || (n.downT > 6 && ::unseen(n.p, 18))) {
      drop(k);
      return;
    }
  } else {
    const bool law = n.role != AR_THUG, wantd = law ? hero.heat > 0 : n.hostile;
    const float hv = len(flat(hero.v));
    n.lost += dt;
    if ((k + tick) % 22 == 0) {
      n.sees = d < (law ? 32.f + 4 * hero.stars() : 60.f) && W.clear(eye(n), h + vec3{0, 1.1f, 0});
      if (n.sees) {
        n.lost = 0;
        bool odd = hero.riding() && hero.veh >= 0 && known != cars.v[hero.veh].gen + 1;
        if (law && wantd && (!odd || d < 14 || unseen < 1)) spotted();
      }
    }
    if (d > 115 && ::unseen(n.p, 30)) {
      drop(k);
      return;
    }
    // a car bearing down on him: out of the way
    bool dodge = false;
    if (hero.riding() && hero.veh >= 0 && hv > 6 && d < 22 && (n.id & 3)) {
      vec3 f = norm(flat(hero.v)), e = flat(n.p - h);
      float al = dot(e, f), sd = dot(e, vec3{-f.z, 0, f.x});
      if (al > 0 && al < hv * .85f && fabsf(sd) < 1.9f) {
        dodge = true;
        n.probe = 0;
        go(n, n.p + vec3{-f.z, 0, f.x} * (sd < 0 ? -3.f : 3.f), 6.2f, dt);
        n.aim = damp(n.aim, 0, 8, dt);
      }
    }
    if (dodge) {
    } else if (n.job == Actor::FLEE) {
      const vec3 bad = n.hostile ? h : n.post;
      go(n, n.p + norm(flat(n.p - bad) + vec3{.01f, 0, 0}) * 8.f, 5.9f, dt);
      if (len(n.p - bad) > 50 && ::unseen(n.p, 30)) {
        drop(k);
        return;
      }
    } else if (n.job == Actor::BOARD || (law && !wantd && n.unit >= 0 && (n.beat -= dt) <= 0)) {
      Squad &m = u[std::max(0, n.unit)];
      const Vehicle *c = n.unit >= 0 && m.on && cars.v[m.car].on && cars.v[m.car].gen == m.gen ? &cars.v[m.car] : nullptr;
      n.aim = damp(n.aim, 0, 8, dt);
      n.crouch = damp(n.crouch, 0, 8, dt);
      if (!c || c->wrecked || c->driver == DR_PLAYER) {
        n.unit = -1;
        n.job = law ? Actor::HUNT : Actor::BEAT;
      } else {
        vec3 q = c->s().door;
        if (k & 1) q.z = -q.z;
        q = c->at(q);
        float l = len(flat(q - n.p));
        go(n, q, wantd ? 5.8f : 1.9f, dt);
        if (l < .7f) {
          m.crew++;
          m.still = 0;
          snd.play(SX_DOOR, .3f);
          drop(k);
          return;
        }
        if (n.t > 14 && (l > 60 || ::unseen(n.p, 30))) {
          drop(k);
          return;
        }
      }
    } else if (!wantd || hero.dead || hero.busted) {  // nothing to do: walk the round, or stand and watch
      n.aim = damp(n.aim, 0, 5, dt);
      n.crouch = damp(n.crouch, 0, 5, dt);
      n.hold = 0;
      if (law && n.job == Actor::HUNT) n.job = Actor::BEAT;
      if (law && n.unit >= 0 && len(flat(n.post - n.p)) > 1.2f && !hero.busted)
        go(n, n.post, 1.7f, dt);
      else if (!law || n.unit >= 0 || hero.busted) {
        go(n, n.p, 0, dt);
        if (d < 9) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-2 * dt));
        }
      } else
        stroll(n, d, dt);
    } else {
      const int st = law ? hero.stars() : 0;
      const bool deadly = n.gun() && (law ? st >= 3 || (armed > 0 && st >= 2) : true), moving = hero.riding() && hv > 5.5f;
      vec3 to = n.sees || !law || unseen < 1.5f ? h : last;
      Squad *m = n.unit >= 0 ? &u[n.unit] : nullptr;
      if (m && m->on && n.job == Actor::HUNT && ((moving && d > 14) || d > 60)) {
        n.job = Actor::BOARD;
        n.t = 0;
      }
      if (law && n.job == Actor::POST && d < 9 && !moving) n.job = Actor::HUNT;
      if (!law && n.hp < .22f && n.hp > 0 && n.job != Actor::FLEE && (n.id & 1)) {
        n.job = Actor::FLEE;
        say(n, "I'm outta here!");
      }
      const bool down = hero.mode == PM_RAGDOLL || hero.hp < .22f, grab = law && (!deadly || (down && d < 7)) && !(fought > 0 && !down && hero.mode != PM_CAR);
      if (law && !deadly && !grab) {
        int w = n.weapon;
        n.weapon = WP_BAT;
        brawl(k, h, d, dt);
        n.weapon = w;
      } else if (!grab && (deadly || !law)) {
        if (n.gun()) {
          if (n.sees && n.sayT < -4 && r.chance(.004f)) say(n, law ? (r.chance(.5f) ? "Drop the weapon!" : "Police! Get down!") : "Smoke him!");
          shootout(k, to, d, dt);
        } else
          brawl(k, h, d, dt);
      } else {  // the arrest: catch up with him, take hold, keep hold
        vec3 q = to + flat(hero.v) * std::min(d / 8, .8f);
        const bool car = hero.riding() && hero.veh >= 0;
        if (car) {
          const Vehicle &c = cars.v[hero.veh];
          vec3 dr = c.s().door;
          dr.z = (c.local(n.p).z < 0 ? -1.f : 1.f) * (fabsf(dr.z) - .25f);
          q = c.at(dr);
        }
        float l = len(flat(q - n.p));
        n.aim = damp(n.aim, n.sees && d < 12 && l > .9f ? .9f : 0.f, 6, dt);
        n.crouch = 0;
        n.pitch = 0;
        n.at = mark();
        if (moving && d > 9)
          go(n, n.p, 0, dt);
        else
          go(n, q,
             (l < 2 ? 4.5f : 5.9f) * (car      ? 1.f
                                      : st < 2 ? lerp(.92f, .70f, smooth(5, 14, fmodf(n.t, 22)))
                                      : st < 3 ? lerp(1.f, .76f, smooth(8, 14, fmodf(n.t, 24)))
                                               : 1.f),
             dt, l > 1.4f);  // nobody runs flat out for ever
        if (l < 5) {
          vec3 e = flat(h - n.p);
          n.yaw = lerpAng(n.yaw, atan2f(e.z, e.x), 1 - expf(-9 * dt));
        }
        if (d < 16 && n.sees && n.sayT < -5) say(n, car ? "Out of the car! Now!" : r.chance(.5f) ? "Freeze! Police!" : "Stop right there!");
        const float lim = car ? 1.1f : 1.25f;
        if (l < lim && fabsf(h.y - n.p.y) < 1.3f && n.stun <= 0) {
          const float h0 = n.hold;
          n.hold += dt * (hv < 1.5f ? 1.f : hv < 4.3f ? st < 2 ? .2f : hv > 3.2f ? .3f : .6f : -.8f);
          if (static int told = 0; h0 < .15f && n.hold >= .15f && told < 4) {
            told++;
            gDash.hint("Keep moving or you get cuffed", 1.6f);
          }
          if (n.hold > (car ? st < 2 ? 2.6f : st < 3 ? 2.f : 1.5f : st < 2 ? 1.4f : 1.15f) * grip) bust();
        } else
          n.hold = std::max(0.f, n.hold - dt * 2);
      }
    }
  }
  o.p = n.p;
  o.v = n.v;
  o.yaw = n.yaw;
  o.sp = n.sp;
  o.rag = n.rag >= 0 ? RAG_N + n.rag : n.out ? RAG_N : -1;
  o.say = n.say;
  o.sayT = std::max(0.f, n.sayT);
  o.react = n.react;
}
void Police::bust() {
  if (hero.busted || hero.dead) return;
  hero.busted = true;
  hero.deadT = 0;
  gEvents.push(EV_BUSTED, hero.p);
  snd.play(SX_DOOR, .8f, 0, 1.6f);
}

// ---- what the law knows ----
int Police::witness(vec3 p) {  // 0: nobody saw it, 1: passers-by, 2: the police
  if (heli.on && !heli.down && len(heli.p - p) < 90) return 2;
  for (auto &n : a)
    if (n.on && !n.out && n.role != AR_THUG && len(n.p - p) < 55 && W.clear(eye(n), p + vec3{0, 1.2f, 0})) return 2;
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.driver > 0 && len(c.p - p) < 70 && W.clear(c.p + vec3{0, 1.3f, 0}, p + vec3{0, 1.2f, 0})) return 2;
  return life.witness(p, 34) > 0;
}
void Police::crime(float stars, int least, vec3 p, bool certain) {
  if (cap <= 0) return;
  const int w = certain ? 2 : witness(p);
  if (w == 0 || hero.dead || hero.busted) return;
  if (w == 1) {
    for (auto &q : calls) {
      q.stars = std::min(1.5f, q.stars + stars * .5f);
      q.least = std::max(q.least, std::min(least, 2) - 1);
      return;
    }
    calls.push_back({r.r(2.5f, 5.f), stars * .75f, std::max(1, least - 1), p});
    return;
  }  // somebody runs to a phone
  raise(stars, least);
  last = p;
  spotted();
}
void Police::spotted() {
  unseen = 0;
  evade = std::max(0.f, evade - .35f);
  last = hero.p;
  known = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen + 1 : 0;
}
void Police::clear() {
  hero.heat = shown = 0;
  evade = unseen = 0;
  calls.clear();
  armed = fought = 0;
  gDash.search = false;
  for (int i = 0; i < UNITS; i++)
    if (u[i].on && u[i].law && u[i].task != Squad::PATROL) {
      u[i].task = Squad::LEAVE;
      u[i].t = 0;
      u[i].pilot.reset();
      if (cars.v[u[i].car].on) cars.v[u[i].car].siren = false;
    }
  for (auto &n : a)
    if (n.on && n.role != AR_THUG) {
      n.hold = 0;
      if (n.job == Actor::POST) n.job = Actor::HUNT;
    }
}
void Police::hear() {
  for (auto &e : gEvents.last) {
    const bool me = e.by == 0;
    const Vehicle *c = e.who >= 0 && e.who < VEH_MAX ? &cars.v[e.who] : nullptr;
    auto once = [&](int k, float t) {
      if (crimeT[k] > 0) return false;
      crimeT[k] = t;
      return true;
    };
    if (e.type == EV_PED_HIT && e.who >= NPC_N && e.who < NPC_ALL) {
      Actor &n = a[e.who - NPC_N];
      const bool gun = me && armed > 9.5f, car = gTime - n.struck > .03f;
      if (!n.on) continue;
      if (car) {
        vec3 v = e.by == 0 && hero.riding() ? hero.v : norm(flat(n.p - e.p) + vec3{.01f, 0, 0}) * e.mag;
        hit(e.who - NPC_N, n.p + vec3{0, .7f, 0}, norm(flat(v) + vec3{.001f, 0, 0}) * e.mag + vec3{0, .15f * e.mag, 0},
            std::max(0.f, e.mag - 2.5f) * (e.by == DR_COP && n.role != AR_THUG ? .015f : .07f));
      }
      if (me && n.role != AR_THUG) {
        fought = 7;
        crime(car ? .55f : gun ? .6f : .4f, gun ? 3 : 2, e.p, true);
      }
    } else if (e.type == EV_PED_HIT && me && e.who >= 0 && e.who < NPC_N) {
      const bool car = hero.riding();
      if (car ? e.mag > 2.5f && once(0, .5f) : once(0, .4f)) crime(car ? .5f : armed > 9.5f ? .8f : .35f, armed > 9.5f ? 2 : 1, e.p);
    } else if (e.type == EV_SHOT && me) {
      armed = 10;
      if (once(1, 1.5f)) crime(.3f, 2, e.p);
      if (heli.on && !heli.down) {
        vec3 d = heli.p - e.p;
        float t = dot(d, player.aimDir);
        if (t > 0 && len(d - player.aimDir * t) < 2.6f) {
          heli.hp -= hero.weapon == WP_SMG ? .035f : .07f;
          fx.sparks(heli.p, player.aimDir * -2.f, 4);
          snd.play(SX_RICO, .3f);
          crime(.2f, 4, e.p, true);
        }
      }
    } else if (e.type == EV_JACK && me) {
      crime(.9f, 1, e.p);
      if (c && c->kind == VK_POLICE) crime(.5f, 2, e.p, true);
    } else if (e.type == EV_ENTER && me && c && c->kind == VK_POLICE && !c->stolen)
      crime(.5f, 2, e.p);
    else if (e.type == EV_CRASH && me && c && c->driver == DR_COP && c->id != hero.veh && e.mag > 3) {
      vec3 cv = c->v;
      for (auto &q : u)
        if (q.on && q.car == c->id) cv = q.was;
      vec3 d = norm(flat(c->p - hero.p) + vec3{1e-3f, 0, 0});
      const float mine = dot(heroV, d), his = -dot(cv, d);
      if (mine > 3 && mine > his + 1 && once(2, 1.6f)) crime(e.mag > 9 ? .4f : .22f, 1, e.p, true);
    } else if (e.type == EV_CRASH && me && c && c->id != hero.veh && e.mag > 7 && once(3, 3) && witness(e.p) == 2)
      crime(.3f, 1, e.p);
    else if (e.type == EV_WRECKED && me && c)
      crime(c->driver == DR_COP || c->siren ? 1.f : .8f, c->driver == DR_COP || c->siren ? 3 : 2, e.p, c->driver == DR_COP);
    if (e.type == EV_EXPLODE)
      for (int k = 0; k < LAW_N; k++)
        if (a[k].on) {
          vec3 d = a[k].p + vec3{0, .9f, 0} - e.p;
          float l = len(d);
          if (l < 8) hit(k, a[k].p + vec3{0, .8f, 0}, norm(d) * (12 - l) + vec3{0, 4, 0}, 1.3f - l * .13f);
        }
  }
}
void Police::watch(float dt) {
  for (float &t : crimeT) t = std::max(0.f, t - dt);
  armed = hero.weapon >= WP_PISTOL && player.aiming ? std::max(armed, 4.f) : std::max(0.f, armed - dt);
  fought = std::max(0.f, fought - dt);
  talkT -= dt;
  for (size_t i = 0; i < calls.size();)
    if ((calls[i].t -= dt) <= 0) {
      Report q = calls[i];
      calls.erase(calls.begin() + (long)i);
      float h0 = hero.heat;
      if (!hero.dead && !hero.busted) raise(q.stars, q.least);
      if (h0 <= 0) {
        last = q.p;
        unseen = len(q.p - hero.p) < 40 ? 0 : 1.3f;
        evade = 0;
      }
    } else
      i++;
  if (hero.dead || hero.busted) return;
  const int st = hero.stars(), was = (int)ceilf(shown - .01f);
  if (hero.heat <= 0) {
    if (shown > 0) clear();
    return;
  }
  if (shown <= 0) {
    last = hero.p;
    if (calls.empty() && unseen > 1.3f) unseen = 0;
    evade = 0;
  }
  if (st > was) {
    evade = 0;
    quick = 2 * st - 1;
    spawnT = std::min(spawnT, 1.f);
    snd.play(SX_STAR, .7f);
    static const char *up[] = {"",
                               "All units, disturbance reported. Officers on foot respond.",
                               "Suspect is running. Send patrol cars.",
                               "Officers need assistance! Set up roadblocks.",
                               "Air support is on the way. Armored units, move in.",
                               "Every available unit. Stop him at any cost."};
    if (talkT <= 0) {
      gDash.talk("DISPATCH", up[st]);
      talkT = 4;
    }
    if (static int told = 0; was == 0 && told < 3) {
      told++;
      gDash.hint("Lose the police: get out of sight, then out of the circle on the map");
    }
    if (st >= 3) blockT = std::min(blockT, 5.f);
    if (st == 4)
      heliT = std::max(heliT, 28.f);
    else if (st > 4)
      heliT = std::min(heliT, 5.f);
  }
  shown = hero.heat;
  // out of sight he is looked for in a circle that grows; when he has been gone long enough, or has another car, they give up
  unseen += dt;
  const bool odd = hero.riding() && hero.veh >= 0 && known != cars.v[hero.veh].gen + 1;
  if (unseen < 2.2f) known = hero.riding() && hero.veh >= 0 ? cars.v[hero.veh].gen + 1 : 0;
  const float R = std::min(230.f, 48 + 24.f * st + 1.5f * unseen);
  gDash.search = unseen > 1.2f;
  gDash.searchAt = last;
  gDash.searchR = R;
  gDash.searchT = evade;
  if (gDash.search) {
    evade += dt / (6 + 1.5f * st) * (len(flat(hero.p - last)) > R ? 1.7f : .8f) * (odd ? 1.8f : 1.f);
    if (evade >= 1) {
      if (talkT <= 0) gDash.talk("DISPATCH", "We lost him. All units, resume patrol.");
      talkT = 6;
      clear();
    }
  }
}

// ---- cars ----
int Police::unit(int kind, vec3 p, float yaw, int crew, int task) {
  int i = 0;
  while (i < UNITS && u[i].on) i++;
  if (i == UNITS) return -1;
  if (kind == VK_VAN)
    while (((cars.gens + 1) * 2654435761u) >> 17 & 3) cars.gens++;  // a plain van without a plumber's name on it
  int c = cars.spawn(kind, p, yaw, task == Squad::BLOCK ? VM_PARKED : VM_SIM, kind == VK_POLICE ? vec3{-1, 0, 0} : vec3{.016f, .018f, .024f});
  if (c < 0) return -1;
  Vehicle &v = cars.v[c];
  v.driver = DR_COP;
  v.mission = true;
  v.engine = true;
  v.siren = task != Squad::PATROL;
  if (task != Squad::BLOCK) v.v = v.fwd() * 11;
  for (float &w : v.wv) w = 11 / v.s().wheelR;
  Squad n;
  n.on = true;
  n.car = c;
  n.gen = v.gen;
  n.crew = crew;
  n.task = task;
  n.fire = r.r(1, 3);
  n.weapon = kind == VK_POLICE ? WP_PISTOL : WP_SMG;
  u[i] = n;
  return i;
}
int Police::gang(int kind, vec3 p, float yaw, int crew, int weapon) {
  int i = unit(kind, p, yaw, crew, Squad::CHASE);
  if (i < 0) return -1;
  u[i].law = false;
  u[i].weapon = weapon;
  Vehicle &c = cars.v[u[i].car];
  c.driver = DR_GANG;
  c.siren = false;
  c.col = cars.paintFor(kind);
  return u[i].car;
}
void Police::enlist(int car, int crew) {
  for (auto &q : u)
    if (!q.on) {
      Squad n;
      n.on = true;
      n.law = false;
      n.boots = true;
      n.car = car;
      n.gen = cars.v[car].gen;
      n.crew = crew;
      n.weapon = WP_FISTS;
      n.fire = 9;
      q = n;
      cars.v[car].driver = DR_GANG;
      return;
    }
}
void Police::callOff() {
  for (auto &q : u)
    if (q.on && !q.law) {
      q.on = false;
      Vehicle &c = cars.v[q.car];
      if (c.on && c.gen == q.gen && c.driver == DR_GANG) {
        c.driver = DR_NONE;
        c.in = VehCtl();
        c.in.brk = 1;
      }
    }
  for (auto &n : a)
    if (n.on && n.role == AR_THUG) {
      n.job = Actor::FLEE;
      n.unit = -1;
    }
}
// Makes room in the pool of vehicles: the farthest one nobody would miss goes.
int Police::room() {
  int n = 0, b = -1;
  float bd = 60;
  for (auto &c : cars.v) {
    if (!c.on) {
      n++;
      continue;
    }
    if (c.mission || c.driver == DR_PLAYER || c.id == hero.veh || c.stolen) continue;
    float d = len(c.p - hero.p);
    if (d > bd && ::unseen(c.p, 60)) {
      bd = d;
      b = c.id;
    }
  }
  if (n < 4 && b >= 0) {
    cars.remove(b);
    n++;
  }
  return n;
}
// A place on the road between r0 and r1 metres from the player that he cannot see. side: 1 on the way he is going, -1 behind him and heading the same way, 0
// anywhere.
bool Police::spot(float r0, float r1, int side, vec3 &p, float &yaw) {
  const vec3 o = hero.heat > 0 && unseen > 1.2f ? hero.p + slower(last - hero.p, std::max(20.f, 100 - 14.f * hero.stars()))
                                                : hero.p;  // reinforcements are sent more or less to where he was seen, the fewer stars the more
  static std::vector<int> ln;
  gMap.around(o, r1, ln);
  if (ln.empty()) return false;
  vec3 f = norm(flat(hero.v) + vec3{1e-3f, 0, 0});
  for (int k = 0; k < 24; k++) {
    int l = ln[(size_t)r.i((int)ln.size())];
    const Lane &q = gMap.lane[l];
    if (q.link || q.len < 12) continue;
    vec3 d;
    p = gMap.at(l, r.r(4, q.len - 4), &d);
    vec3 e = p - o;
    float m = len(flat(e));
    if (m < r0 || m > r1 || fabsf(e.y) > 14 || (side > 0 && dot(e, f) < m * .35f) || (side < 0 && (dot(e, f) > m * -.8f || dot(d, f) < .5f)) ||
        cars.nearest(p, 6) >= 0 || !tileReady(p) || !::unseen(p, side < 0 ? 42 : 60))
      continue;
    if (side >= 0 && dot(d, e) > 0 && r.chance(.7f)) {
      const Road &w = gMap.road[q.road];
      if (!w.fwd.empty() && !w.back.empty()) continue;
    }
    yaw = atan2f(d.z, d.x);
    return true;
  }
  return false;
}
bool Police::adopt() {  // a cruiser on its rounds joins in
  for (auto &c : cars.v)
    if (c.on && c.kind == VK_POLICE && c.mode == VM_RAIL && !c.mission && len(c.p - (unseen < 1.2f ? hero.p : last)) < 130) {
      bool mine = false;
      for (auto &q : u) mine |= q.on && q.car == c.id;
      if (mine) continue;
      for (auto &q : u)
        if (!q.on) {
          Squad n;
          n.on = true;
          n.car = c.id;
          n.gen = c.gen;
          n.task = Squad::CHASE;
          n.fire = 2;
          q = n;
          c.mode = VM_SIM;
          c.driver = DR_COP;
          c.mission = true;
          c.siren = true;
          return true;
        }
    }
  return false;
}
void Police::getOut(int i) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  int left = 0;
  for (int k = 0; k < m.crew; k++) {
    vec3 q = c.s().door;
    if (k & 1) q.z = -q.z;
    if (k > 1) q.x = -c.s().half.x - .7f, q.z = k == 2 ? -.4f : .4f;
    q = c.at(q);
    int n = person(m.law ? c.kind == VK_POLICE ? AR_COP : AR_SWAT : AR_THUG, q, c.yaw() + (k & 1 ? PI / 2 : -PI / 2), m.weapon, i);
    if (n < 0) {
      left++;
      continue;
    }
    a[n].probe = 0;
    if (m.task == Squad::BLOCK) a[n].job = Actor::POST;
    if (!m.law) {
      dress(n, m.boots ? bootLook(r) : thugLook(r, i));
    }
    if (m.task == Squad::CROOK) a[n].hostile = false, a[n].job = Actor::FLEE, a[n].post = c.p, a[n].unit = -1;
    if (m.task == Squad::ANSWER) {
      a[n].hostile = false;
      a[n].job = Actor::BEAT;
      a[n].beat = r.r(16, 27);
      a[n].post = m.to + turned({1.6f, 0, 0}, r.r(-PI, PI));
    }
  }
  m.crew = left;
  m.still = 0;
  if (!left) {
    c.driver = DR_NONE;
    c.in = VehCtl();
    c.in.hand = true;
    c.door = .8f;
    noiseAt(SX_DOOR, c.p, .6f);
  }
}
void Police::drive(int i, float dt) {
  Squad &m = u[i];
  Vehicle &c = cars.v[m.car];
  if (!c.on || c.gen != m.gen || c.driver == DR_PLAYER) {
    m.on = false;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.on && c.gen == m.gen) c.siren = false;
    return;
  }
  m.t += dt;
  const float d = len(c.p - hero.p), v = len(c.v), hv = len(hero.v);
  const bool car = hero.riding() && hero.veh >= 0;
  m.over = c.up().y < .35f ? m.over + dt : 0;
  int wheels = 0;
  for (int w = VP_WHEEL_FL; w <= VP_WHEEL_RR; w++) wheels += c.broken >> w & 1;
  const bool dead = c.wrecked || c.health < .10f || m.over > 2 || wheels > 1 || (wheels && c.s().cls != VC_CAR);
  if ((i + tick) % 30 == 0 &&
      (d > (m.task == Squad::BLOCK ? 420
            : hv > 10 && m.law     ? 145
                                   : 215) ||
       !tileReady(c.p) ||
       ((m.task == Squad::BLOCK ? m.t > 60 : m.crew == 0 || dead || m.task == Squad::LEAVE || (m.law && m.foe < 0 && !hero.stars())) && d > 70)) &&
      ::unseen(c.p, 60)) {
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    cars.remove(m.car);
    m.on = false;
    return;
  }
  if (dead) {
    if (m.crew > 0 && !c.wrecked) getOut(i);
    m.crew = c.wrecked ? 0 : m.crew;
    for (auto &n : a)
      if (n.on && n.unit == i) n.unit = -1;
    if (c.driver == DR_COP || c.driver == DR_GANG) c.driver = DR_NONE;
    return;
  }
  if (m.crew <= 0) {
    c.in = VehCtl();
    c.in.hand = true;
    m.still = 0;
    return;
  }
  if (c.driver == DR_NONE) {
    const int out = insiders(i);
    if (out && m.still < 5 && d > 12) {
      m.still += dt;
      return;
    }
    c.driver = m.law ? DR_COP : DR_GANG;
    c.mode = VM_SIM;
    c.engine = true;
    c.door = 0;
    m.still = 0;
    m.pilot.reset();
    if (m.task == Squad::BLOCK) m.task = Squad::CHASE;
  }
  if (m.task == Squad::BLOCK) return;
  if (c.mode == VM_PARKED) c.mode = VM_SIM;
  const int st = m.law ? hero.stars() : 3;
  vec3 goal = hero.p, gv = hero.v;
  float top = 26;
  m.pilot.way = Pilot::GO;
  m.pilot.prey = -1;
  if (m.law && st == 0 && m.task == Squad::CHASE && m.foe < 0) {
    m.task = Squad::LEAVE;
    c.siren = false;
    m.t = 0;
  }
  if (m.task == Squad::PATROL || m.task == Squad::LEAVE) {
    if (st > 0 && m.law && (len(c.p - hero.p) < 60 || unseen < 1)) {
      m.task = Squad::CHASE;
      c.siren = true;
      m.pilot.reset();
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 25) {
      m.toT = 40;
      vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * r.r(m.task == Squad::LEAVE ? 260 : 90, 320);
      static std::vector<int> ln;
      gMap.around(hero.p + e, 60, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 14, false, dt);
    if (c.kind == VK_POLICE && m.t > 2 && c.health > .8f && !insiders(i) && fmodf(m.t, 7) > 4.5f) {  // pulls into a lane and becomes one of many again
      c.in = VehCtl();
      c.in.brk = .6f;
      c.siren = c.mission = false;
      if (v < 1 && traffic.adopt(m.car)) {
        m.on = false;
        return;
      }
      c.mission = true;
    }
    return;
  }
  if (m.task == Squad::ANSWER) {  // somebody has rung up: there with the siren, out for a look round, and off again
    if (st > 0) {
      m.task = Squad::CHASE;
      m.pilot.reset();
      return;
    }
    const float D = len(flat(c.p - m.to));
    m.still = v < 1 ? m.still + dt : 0;
    if (D < 15 || (D < 45 && m.still > 2) || m.still > 9 || m.t > 50) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.siren = false;
      if (v < .7f) {
        if (D < 45) getOut(i);
        m.task = Squad::LEAVE;
        m.t = 0;
        m.pilot.reset();
      }
      return;
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, std::min(21.f, 5 + D * .35f), true, dt);
    return;
  }
  if (m.task == Squad::CROOK) {
    m.still = v < 1.5f ? m.still + dt : 0;
    if (m.still > 4 || (m.t > 40 && m.still > .5f)) {
      getOut(i);
      m.on = false;
      c.mission = false;
      traffic.stray.push_back({m.car, m.gen, gTime});
      return;
    }
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 40) {
      m.toT = 60;
      vec3 e = norm(flat(m.to - c.p) + vec3{.01f, 0, 0}) * 420.f;
      static std::vector<int> ln;
      gMap.around(c.p + e, 90, ln);
      if (!ln.empty()) {
        int l = ln[(size_t)r.i((int)ln.size())];
        m.to = gMap.at(l, gMap.lane[l].len * .5f);
      }
    }
    c.in = m.pilot.drive(c, m.to, {0, 0, 0}, 25, true, dt);
    return;
  }
  if (m.foe >= 0) {
    const Vehicle &f = cars.v[m.foe];
    if (!f.on || (m.law && st > 0)) {
      m.foe = -1;
      return;
    }
    if (f.driver != DR_GANG) {
      m.over = 0;
      if (d > 40 || (m.toT -= dt) < -5) {
        m.foe = -1;
        m.toT = 0;
        return;
      }
      c.in = VehCtl();
      c.in.brk = 1;
      return;
    }
    m.pilot.way = Pilot::BEHIND;
    m.pilot.prey = m.foe;
    c.in = m.pilot.drive(c, f.p, f.v, 27, true, dt);
    return;
  }

  // after the player
  static const float cap[] = {20, 21, 25, 29, 33, 42};
  top = clampf(hv * (st > 4 ? 1.12f : 1.f) + 3 + std::min(d, 110.f) * (st > 4 ? .18f : .07f), 16, cap[st]);
  if (!m.law) top = clampf(hv + 5, 18, 34);
  const bool hot = !m.law || unseen < 1.2f;
  const float vis = m.law ? 40.f + 4 * st : 200;
  if ((i + tick) % 26 == 0 && d < vis) {
    const bool odd = car && known != cars.v[hero.veh].gen + 1;
    if (m.law && (!odd || d < 16) && W.clear(c.p + vec3{0, 1.3f, 0}, hero.p + vec3{0, 1.1f, 0})) spotted();
  }
  if (!hot) {  // searching: from one road inside the circle to the next
    if ((m.toT -= dt) <= 0 || len(flat(c.p - m.to)) < 14) {
      m.toT = 11;
      static std::vector<int> ln;
      gMap.around(last, gDash.searchR * .8f, ln);
      m.to = last;
      if (!ln.empty() && (m.rank > 0 || m.t > 6))
        for (int q = 0; q < 6; q++) {
          int l = ln[(size_t)r.i((int)ln.size())];
          if (gMap.lane[l].link) continue;
          m.to = gMap.at(l, gMap.lane[l].len * r.f());
          break;
        }
    }
    goal = m.to;
    gv = {0, 0, 0};
    top = 17;
  } else
    m.toT = 0;
  const bool slow = !car || hv < 2.6f;
  if (hot && !slow) {  // on wheels: the closest stays on him, the others come alongside or get in front
    m.pilot.prey = hero.veh;
    m.pilot.side = i & 1 ? 1.f : -1.f;
    const float g = fmodf(m.t, 9);
    m.pilot.way = m.law && st <= 2        ? (m.rank == 0 && g > 6.5f ? Pilot::RAM
                                             : m.rank == 1           ? Pilot::BESIDE
                                                                     : Pilot::BEHIND)
                  : m.rank == 0           ? (g > 3 ? Pilot::RAM : Pilot::BEHIND)
                  : m.rank == 1           ? (g < 6 ? Pilot::BESIDE : Pilot::RAM)
                  : m.rank == 2 && st > 4 ? Pilot::AHEAD
                  : g < 4.5f              ? Pilot::RAM
                                          : Pilot::BEHIND;
    m.still = 0;
    // whoever sits beside the driver shoots from the window
    if (m.crew > 1 && m.weapon >= WP_PISTOL && st >= 3 && d < 24 && (m.fire -= dt) <= 0 && shooters < st - 1 && !hero.dead && hero.mode != PM_RAGDOLL) {
      shooters++;
      const bool tyre = st >= 4 && m.law;
      float s = c.local(hero.p).z > 0 ? 1.f : -1.f;
      vec3 o = c.at({.25f, c.s().cy + c.s().half.y * .55f, s * (c.s().half.z + .32f)}), to = mark(tyre);
      m.fire = m.weapon == WP_SMG ? r.r(.12f, .5f) : r.r(1.0f, 2.2f);
      if (r.chance(m.weapon == WP_SMG ? .22f : .12f)) m.fire += 1.8f;
      if (lineFree(o, to, -1)) {
        vec3 e = norm(to - o + r.dir() * .85f);
        fx.flash(o + e * .3f, e);
        noiseAt(m.weapon == WP_SMG ? SX_SMG : SX_SHOT, o, .7f, r.r(.9f, 1));
        gEvents.push(EV_SHOT, o, 1, m.car, m.law ? DR_COP : DR_GANG);
        float t = player.bullet(o, e, 60, m.weapon == WP_SMG ? .055f : .10f, m.law ? DR_COP : DR_GANG, -1);
        if (tyre && car)
          for (int w = 0; w < 4; w++)
            if (len(o + e * t - cars.v[hero.veh].at(wheelHub(cars.v[hero.veh].kind, w, .4f, nullptr))) < .5f && r.chance(.25f)) puncture(hero.veh, w);
      }
    }
  } else if (hot) {
    const float gap = car ? 7.5f : 9;
    top = std::min(top, 5 + sqrtf(2 * 5.f * std::max(0.f, d - gap)));
    m.still = v < 2.2f && (d < 24 || m.pilot.jams > 1) && d < 60 ? m.still + dt : 0;
    if (d < gap + v * .25f && W.clear(c.p + vec3{0, 1, 0}, hero.p + vec3{0, 1, 0})) {
      c.in = VehCtl();
      c.in.brk = 1;
      c.in.hand = v < 4;
      if (v < 1.6f) {
        getOut(i);
        return;
      }
      return;
    }
    if (m.still > 1.3f) {
      getOut(i);
      return;
    }
  } else if (len(flat(c.p - goal)) < 60 && v < 1.5f && m.pilot.jams > 2)
    m.toT = 0;
  c.in = m.pilot.drive(c, goal, gv, top, true, dt);
}

// Cruisers across the road where he is heading, barriers in the gaps, a spike strip on the open lane.
// left: metres of road between him and the roadblock. It is built where he cannot see it: round a corner or far down the avenue. The radio tells him, so he can
// turn off, look for the gap or put his foot down.
void Police::barricade(float left) {
  if (room() < 3) return;
  float s;
  int w = streets.nearest(hero.p, s);
  if (w < 0) return;
  vec3 d, f = norm(flat(hero.v));
  streets.at(2 * w, s, &d);
  if (fabsf(dot(d, f)) < .8f) {
    blockT = .3f;
    return;
  }
  int leg = 2 * w + (dot(d, f) < 0);
  if (leg & 1) s = streets.way[w].len - s;
  for (int k = 0; k < 8; k++) {
    const Streets::Way &q = streets.way[leg >> 1];
    float to = s + left;
    if (to < q.len - q.hw - 9 && to > 16) {
      s = to;
      left = 0;
      break;
    }
    if (to < q.len && q.len > 45) {
      s = std::max(17.f, q.len - q.hw - 14);
      left = 0;
      break;
    }
    left = std::max(6.f, left - (q.len - s));
    vec3 e, u0;
    streets.at(leg, q.len, &e);
    int b = -1;
    float bd = .6f;
    for (int n : streets.out[streets.end(leg)]) {
      streets.at(n, 0, &u0);
      float x = dot(flat(e), flat(u0));
      if (x > bd) {
        bd = x;
        b = n;
      }
    }
    if (b < 0) return;
    leg = b;
    s = 0;
  }
  if (left > 0) return;
  vec3 p = streets.at(leg, s, &d);
  d = norm(flat(d));
  const Streets::Way &q = streets.way[leg >> 1];
  if (!tileReady(p) || !::unseen(p, 75) || len(p - hero.p) < 70 || q.hw < 4) return;
  vec3 rt{-d.z, 0, d.x};
  const bool split = q.split;
  const float lo = split ? 1.5f : -q.hw, W_ = q.hw - lo;
  for (float o = lo + 1; o < q.hw; o += 1.5f)
    if (!::unseen(p + rt * o, 75)) return;  // all of it out of his sight, not only the middle
  for (auto &c : cars.v)
    if (c.on && len(c.p - p) < 11 + W_ * .3f) {
      if (c.mission || c.driver == DR_PLAYER || !::unseen(c.p, 60)) return;
      cars.remove(c.id);
    }
  traffic.sweep(p, 11 + W_ * .3f);
  const float gap = W_ > 13 ? 4.6f : 3.4f, at = lo + (r.chance(.5f) ? .22f : .78f) * W_;
  std::vector<float> x;
  for (float o = at - gap * .5f - 2.5f; o > lo + .9f; o -= 5.5f) x.push_back(o);
  for (float o = at + gap * .5f + 2.5f; o < q.hw - .9f; o += 5.5f) x.push_back(o);
  if (x.empty()) x.push_back(at > lo + W_ * .5f ? lo + 2.2f : q.hw - 2.2f);
  int n = 0;
  for (float o : x) {
    if (n >= 4) break;
    int i = unit(hero.stars() >= 5 && n == 0 ? VK_VAN : VK_POLICE, p + rt * o + d * (n & 1 ? .8f : -.5f),
                 atan2f(rt.z, rt.x) + r.r(.10f, .26f) * (n & 1 ? 1 : -1) + (r.chance(.5f) ? PI : 0), n < 2 ? 2 : 1, Squad::BLOCK);
    if (i >= 0) {
      n++;
      getOut(i);
    }
  }
  if (!n) return;
  {
    const size_t w = (size_t)(leg >> 1);
    const int far = std::max(1, (int)(len(p - hero.p) / ST_P + .5f));
    static const char *N[] = {"", "one block", "two blocks", "three blocks", "four blocks", "five blocks"};
    gDash.talk("DISPATCH", fmt("Roadblock is up%s%s, %s ahead of him.", w < gMap.road.size() ? " on " : "", w < gMap.road.size() ? gMap.road[w].name : "",
                               N[std::min(far, 5)]));
  }
  for (auto &m : a)
    if (m.on && m.job == Actor::POST && m.t < DT && len(m.p - p) < 14) {
      m.p += d * 2.2f;
      m.p = outOfCars(m.p, .35f);
      m.yaw = atan2f(-d.z, -d.x);
    }
  for (float o = lo + .9f; o < q.hw; o += 2.7f) {
    bool car = false;
    for (float y : x) car |= fabsf(o - y) < 3.2f;
    if (car || fabsf(o - at) > gap * .5f + 1.4f) continue;
    vec3 b = p + rt * o - d * 4.4f;
    debris.add(PR_SAWHORSE, b, qaxis({0, 1, 0}, -atan2f(rt.z, rt.x)), {0, .47f, 0}, {1.3f, .47f, .16f}, 24, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  }
  for (float o : {lo + .5f, q.hw - .5f, at - 1.5f, at + 1.5f})
    debris.add(PR_CONE, p + rt * o - d * 9.f, quat(), {0, .33f, 0}, {.17f, .33f, .17f}, 3, {0, 0, 0}, {0, 0, 0}, {1, 1, 1}, -1);
  int k = 0;
  for (int i = 1; i < STRIPS; i++)
    if (stripT[i] < stripT[k]) k = i;
  const bool all = hero.stars() > 3;
  strip[k].p = p + rt * (all ? at : at + gap * (r.chance(.5f) ? .3f : -.3f)) - d * 7.f;
  strip[k].yaw = atan2f(rt.z, rt.x);
  strip[k].half = all ? gap * .5f + .9f : gap * .3f;  // at three stars a steady hand can pass beside it
  stripT[k] = 40;
  blockT = hero.stars() >= 5 ? 19 : hero.stars() == 4 ? 34 : 42;
}
// Somebody else is having a bad day: a getaway car with a cruiser behind it goes past.
void Police::crooks() {
  vec3 p;
  float yaw;
  if (room() < 6 || !spot(80, 135, 0, p, yaw)) return;
  vec3 f = yawDir(yaw), b = p - f * 17.f;
  if (cars.nearest(b, 5) >= 0 || !tileReady(b) || !::unseen(b, 60)) return;
  static const int K[] = {VK_MUSCLE, VK_SEDAN, VK_SPORT, VK_VAN};
  int i = unit(K[r.i(4)], p, yaw, 2, Squad::CROOK);
  if (i < 0) return;
  Squad &m = u[i];
  m.law = false;
  Vehicle &c = cars.v[m.car];
  c.siren = false;
  c.driver = DR_GANG;
  c.col = cars.paintFor(c.kind);
  c.v = f * 17.f;
  m.to = hero.p + norm(flat(hero.p - p)) * 260.f;
  m.toT = 40;
  int k = unit(VK_POLICE, b, yaw, 2, Squad::CHASE);
  if (k >= 0) {
    u[k].foe = m.car;
    cars.v[u[k].car].v = f * 17.f;
  }
}
// Somebody has rung up about something that happened at p: a car comes to have a look, the one on patrol nearby or a new one.
void Police::answer(vec3 p) {
  for (auto &q : u)
    if (q.on && q.task == Squad::ANSWER) return;
  answerT = 40;
  int n = -1;
  for (int i = 0; i < UNITS; i++) n = u[i].on && u[i].law && u[i].task == Squad::PATROL ? i : n;
  vec3 q;
  float yaw;
  if (n < 0 && adopt())
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].task == Squad::CHASE && u[i].foe < 0) n = i;
  if (n < 0 && room() > 3 && spot(80, 150, 0, q, yaw)) n = unit(VK_POLICE, q, yaw, 2, Squad::ANSWER);
  if (n < 0) {
    answerT = 3;
    life.calls.push_back({p, gTime - 5});
    return;
  }
  Squad &m = u[n];
  m.task = Squad::ANSWER;
  m.to = p;
  m.t = m.still = 0;
  m.pilot.reset();
  cars.v[m.car].siren = true;
  float s;
  if (int l = gMap.nearest(p, &s, {0, 0, 0}, false, 40); l >= 0) m.to = gMap.at(l, s);
  gDash.talk("DISPATCH", r.chance(.5f) ? "We have a caller. Nearest car, please respond." : "Caller reports a disturbance. One unit, check it out.");
}
void Police::dispatch(float dt) {
  const int st = hero.stars();
  spawnT -= dt;
  heliT -= dt;
  if ((beatT -= dt) <= 0) {
    beatT = 1.2f;
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.role != AR_THUG && q.unit < 0 && len(q.p - hero.p) < 110;
    if (n < (st < 2 ? 2 : 0) && !hero.busted) {
      vec3 c = hero.p + turned({1, 0, 0}, r.r(-PI, PI)) * r.r(45, 85);
      if (const Block *b = gMap.blockAt(c.x, c.z)) {
        vec3 q{r.chance(.5f) ? b->x0 + 2.4f : b->x1 - 2.4f, CURB, clampf(c.z, b->z0 + 4, b->z1 - 4)};
        if (r.chance(.6f)) q = {clampf(c.x, b->x0 + 4, b->x1 - 4), CURB, r.chance(.5f) ? b->z0 + 2.4f : b->z1 - 2.4f};
        vec3 nn, w = q;
        if (len(q - hero.p) > 28 && tileReady(q) && ::unseen(q, 28) && !W.collide(w, .4f, .4f, 1.6f, nn)) {
          int k = person(AR_COP, q, r.r(-PI, PI), WP_PISTOL);
          if (k >= 0) a[k].job = Actor::BEAT;
        }
      }
    }
  }
  if ((crookT -= dt) <= 0) {
    crookT = r.r(260, 480);
    if (st == 0 && !hero.busted) {
      crooks();
      bool ok = false;
      for (auto &q : u) ok |= q.on && q.task == Squad::CROOK;
      if (!ok) crookT = 12;
    }
  }
  if ((answerT -= dt) <= 0 && !life.calls.empty()) {
    const Life::Call q = life.calls.back();
    life.calls.clear();
    if (st == 0 && !hero.busted && gTime - q.t < 30)
      answer(q.p);
    else if (st > 0 && unseen > 1.2f && len(q.p - hero.p) < 40)
      last = q.p, evade = std::max(0.f, evade - .25f);
  }  // while he is being looked for a call tells them where he was
  if (hero.busted || hero.dead) return;
  if ((rankT -= dt) <= 0) {
    rankT = .3f;
    std::vector<std::pair<float, int>> q;
    for (int i = 0; i < UNITS; i++)
      if (u[i].on && u[i].law && u[i].task == Squad::CHASE && u[i].crew > 0 && u[i].foe < 0) q.push_back({len(cars.v[u[i].car].p - hero.p), i});
    std::sort(q.begin(), q.end());
    for (size_t i = 0; i < q.size(); i++) u[q[i].second].rank = (int)i;
  }
  if (st == 0) return;
  blockT -= dt * (unseen < 1.5f);
  static const int cars_[] = {0, 1, 2, 3, 4, 7}, suvs[] = {0, 0, 0, 0, 1, 2}, vans[] = {0, 0, 0, 0, 0, 2};
  int n = unseen > 5 ? std::max(0, cars_[st] - 3) : 0, big = 0, van = 0;
  for (auto &q : u)
    if (q.on && q.law && q.task == Squad::CHASE) {
      n += q.crew > 0 || insiders((int)(&q - u)) > 0;
      big += cars.v[q.car].kind == VK_SUV;
      van += cars.v[q.car].kind == VK_VAN;
    }
  if (spawnT <= 0) {
    spawnT = .5f;
    if (n < cars_[st]) {
      vec3 p;
      float yaw;
      if (adopt())
        spawnT = 1.5f;
      else if (room() > 1) {
        const float hv = hero.riding() ? len(hero.v) : 0;
        const int side = hv < 8 || unseen > 1.2f ? 0 : quick > 0 && r.chance(.5f) ? -1 : 1;
        if (!spot(side < 0 ? 44 : 75, side < 0 ? 95 : 145, side, p, yaw)) return;
        int k = van < vans[st] ? VK_VAN : big < suvs[st] ? VK_SUV : VK_POLICE;
        int i = unit(k, p, yaw, k == VK_VAN ? 4 : 2, Squad::CHASE);
        if (i >= 0 && side < 0) {
          Vehicle &c = cars.v[u[i].car];
          c.v = c.fwd() * std::min(hv + 3, 32.f);
          for (float &w : c.wv) w = len(c.v) / c.s().wheelR;
        }
        quick--;
        spawnT = (quick > 0 ? 1.f : st > 4 ? 3.f : (float)(12 - st)) * r.r(.7f, 1.5f);
      }
    }
  }
  if (st >= 3 && blockT <= 0 && hero.riding() && len(hero.v) > 9) {
    blockT = .8f;
    for (float left : {std::min(170.f, 95 + len(hero.v) * 2.2f), 268.f, 330.f})
      if (blockT < 1) barricade(left);
  }
  if (st >= 4 && !heli.on && heliT <= 0) {
    heli = Chopper();
    heli.on = true;
    vec3 e = turned({1, 0, 0}, r.r(-PI, PI)) * 190.f;
    heli.p = hero.p + e;
    float s;
    int w = streets.nearest(heli.p, s);
    if (w >= 0) heli.p = streets.at(2 * w, s);
    heli.p.y = hero.p.y + 60;
    heli.beam = heli.via = hero.p;
    gDash.talk("AIR 4", "Air Four on station. We have eyes on him.");
  }
}

// ---- the helicopter ----
// It keeps above the streets, because the houses are taller than it dares to climb, and hangs back about twenty metres with its light on him.
void Police::fly(float dt) {
  Chopper &c = heli;
  c.t += dt;
  c.rotor = fmodf(c.rotor + dt * 31, TAU);
  const float D = len(c.p - hero.p);
  if (c.down) {
    c.v.y -= 7 * dt;
    c.v = damp(c.v, vec3{0, c.v.y, 0}, .5f, dt);
    c.yaw += 5.5f * dt;
    c.p += c.v * dt;
    c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -.35f), qaxis({1, 0, 0}, .3f)));
    if (fmodf(c.t, .05f) < dt) fx.smoke(c.p + vec3{0, 1.6f, 0}, {0, 2, 0}, 1.4f, .9f, 2.2f);
    if (c.p.y < W.ground(c.p.x, c.p.z, c.p.y + 1).y + .8f || W.ray(c.p + vec3{0, 1, 0}, norm(c.v), 2.5f) < 2.5f) {
      fx.explode(c.p, 1.7f);
      noiseAt(SX_BOOM, c.p, 1.1f);
      gEvents.push(EV_EXPLODE, c.p, 1, -1, 0);
      c.on = false;
      heliT = 70;
    }
    return;
  }
  if (c.hp <= 0) {
    c.down = true;
    c.t = 0;
    fx.explode(c.p + vec3{0, 1.5f, 0}, .6f);
    gDash.talk("AIR 4", "We're hit! Going down, going down!");
    gDash.say("HELICOPTER DOWN", "The city would like a word about the bill.", 0xffb52e, 3);
    return;
  }
  const bool dry = hero.stars() == 4 && c.t > 40, away = hero.stars() < 4 || hero.dead || hero.busted || dry;
  if (dry && c.t - dt <= 40) gDash.talk("AIR 4", "Air Four, low on fuel. Heading back to the pad.");
  if (away && c.t > 3 && (c.p.y > hero.p.y + 150 || (D > 160 && !W.clear(hero.p + vec3{0, 2, 0}, c.p)))) {
    c.on = false;
    heliT = dry ? 70 : 8;
    return;
  }
  const vec3 who = unseen < 1.2f ? hero.p : last;
  if ((c.think -= dt) <= 0) {
    c.think = .4f;
    float s = 0;
    int w = streets.nearest(who, s);
    vec3 d{1, 0, 0}, t = w >= 0 ? streets.at(2 * w, s, &d) : who;
    const bool open = w < 0 || len(flat(t - who)) > 45 || inRiver(who.x) || (w < (int)gMap.road.size() && gMap.road[w].kind == RK_BRIDGE);
    vec3 back = norm(flat(c.p - who) + vec3{.01f, 0, 0});
    if (open)
      c.via = who + back * 24.f + vec3{-d.z, 0, d.x} * 20.f;
    else {
      if (dot(d, back) < 0) d = -d;
      float go = std::min(22.f, streets.way[w].len * .4f);
      t = t + d * go;
      static std::vector<int> leg;
      float s0, s1;
      vec3 at{c.p.x, who.y, c.p.z};
      c.via = t;
      if (len(flat(at - t)) > 40 && streets.find(at, len(c.v) > 2 ? norm(flat(c.v)) : t - at, t, leg, s0, s1)) {
        float ahead = 16 + len(c.v) * .8f, q = s0;
        for (int l : leg) {
          float L = l == leg.back() ? s1 : streets.way[l >> 1].len;
          if (q + ahead < L || l == leg.back()) {
            c.via = streets.at(l, std::min(q + ahead, L));
            break;
          }
          ahead -= L - q;
          q = 0;
        }
      }
    }
    if (!away && D < 130 && len(c.beam - hero.p) < 11 && W.clear(c.p, hero.p + vec3{0, 1.3f, 0})) spotted();
  }
  vec3 to = c.via;
  to.y = away ? c.p.y + 30 : std::max(who.y, to.y) + 27 + 2 * sinf(c.t * .5f);
  vec3 v0 = c.v;
  c.v = damp(c.v, slower((to - c.p) * .95f, 47), 1.7f, dt);
  c.v.y = clampf(c.v.y, -9, 9);
  c.p += c.v * dt;
  vec3 e = flat(who - c.p), ac = (c.v - v0) / dt;
  c.yaw = lerpAng(c.yaw, len(c.v) > 16 ? atan2f(c.v.z, c.v.x) : atan2f(e.z, e.x), 1 - expf(-1.8f * dt));
  vec3 f = yawDir(c.yaw), rt{-f.z, 0, f.x};
  static float pt = 0, rl = 0;
  pt = damp(pt, clampf(dot(c.v, f) * .008f + dot(ac, f) * .025f, -.35f, .4f), 4, dt);
  rl = damp(rl, clampf(dot(c.v, rt) * .010f + dot(ac, rt) * .03f, -.35f, .35f), 4, dt);
  c.q = qmul(qaxis({0, 1, 0}, -c.yaw), qmul(qaxis({0, 0, 1}, -pt), qaxis({1, 0, 0}, rl)));
  vec3 aim = unseen < 1.2f ? hero.p + hero.v * .25f : last + vec3{cosf(c.t * .9f), 0, sinf(c.t * 1.3f)} * std::min(30.f, gDash.searchR * .4f);
  aim.y = hero.p.y;
  vec3 m = aim - c.beam;
  c.beam += slower(m * (3.5f * dt), (hero.stars() > 4 ? 26 : 21) * dt);
  if (hero.stars() >= 5 && D < 75 && unseen < 1 && !hero.dead && !hero.busted && hero.mode != PM_RAGDOLL && (c.fire -= dt) <= 0) {
    c.fire = fmodf(c.t, 6) < 1.6f ? .16f : 1.1f;
    vec3 o = c.p + rt * (dot(e, rt) > 0 ? 1.3f : -1.3f) + vec3{0, 1, 0}, to2 = mark(r.chance(.3f)) + r.dir() * r.r(.3f, 1.9f);
    if (W.clear(o, to2)) {
      vec3 k = norm(to2 - o);
      fx.flash(o + k * .4f, k);
      noiseAt(SX_SHOT, c.p, 1, .8f);
      player.bullet(o, k, 100, .2f, DR_COP, -1);
    }
  }
}

// ---- tyres ----
void Police::puncture(int car, int w) {
  Vehicle &c = cars.v[car];
  if (holesGen[car] != c.gen) {
    holesGen[car] = c.gen;
    holes[car] = 0;
  }
  if (holes[car] >> w & 1) return;
  holes[car] |= 1 << w;
  c.health = std::min(c.health, .97f);
  vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
  noiseAt(SX_BLOWOUT, p, .8f, r.r(.92f, 1.08f));
  fx.burst(p, {0, 1, 0}, 8, 2, {.3f, .3f, .3f}, .5f, .09f, Fx::VAPOUR, .2f, .7f);
  if (car == hero.veh) {
    player.shake = std::max(player.shake, .2f);
    gDash.hint("You have a flat tire");
  }
}
void Police::tyres(float dt) {
  for (int i = 0; i < STRIPS; i++)
    if (strip[i].half > 0) {
      LawS::Strip &s = strip[i];
      if ((stripT[i] -= dt) < 0 && ::unseen(s.p, 40)) {
        s.half = 0;
        continue;
      }
      vec3 u = yawDir(s.yaw), n{-u.z, 0, u.x};
      for (auto &c : cars.v)
        if (c.on && c.mode == VM_SIM && c.driver != DR_COP && fabsf(c.p.x - s.p.x) < 9 && fabsf(c.p.z - s.p.z) < 9 && fabsf(c.p.y - s.p.y) < 1.5f)
          for (int w = 0; w < 4; w++) {
            vec3 d = c.at(wheelHub(c.kind, w, .4f, nullptr)) - s.p;
            if (fabsf(dot(d, u)) < s.half && fabsf(dot(d, n)) < .25f + len(c.v) * dt) puncture(c.id, w);
          }
    }
  for (auto &c : cars.v)
    if (c.on && holes[c.id]) {
      if (holesGen[c.id] != c.gen || c.health > .999f) {
        holes[c.id] = 0;
        continue;
      }
      if (c.mode != VM_SIM) continue;
      int n = 0;
      float pull = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) {
          n++;
          pull += w & 1 ? 1.f : -1.f;
        }
      const float v = len(c.v);
      if (v < .5f) continue;
      c.in.steer = clampf(c.in.steer + pull * .07f + .05f * n * sinf(gTime * 11 + c.id), -1, 1);
      if (v > 28 - 3.f * n) {
        c.in.thr = std::min(c.in.thr, 0.f);
        c.v -= c.v * (dt * 1.1f * n / v);
      } else
        c.in.thr *= 1 - .08f * n;
      if (v > 4 && fmodf(gTime + c.id * .01f, .07f) < dt)
        for (int w = 0; w < 4; w++)
          if (holes[c.id] >> w & 1) {
            vec3 p = c.at(wheelHub(c.kind, w, .4f, nullptr));
            p.y = c.p.y + .05f;
            fx.sparks(p, c.v * -.25f + vec3{0, 1, 0}, 2);
          }
      if (fmodf(gTime + c.id * .03f, .33f) < dt) noiseAt(SX_SCRAPE_CAR, c.p, .25f, .7f);
    }
}

// ---- every tick ----
void Police::step(float dt) {
  streets.init();
  tick++;
  shooters = melee = 0;
  hear();
  watch(dt);
  dispatch(dt);
  for (int i = 0; i < UNITS; i++)
    if (u[i].on) drive(i, dt);
  for (int k = 0; k < LAW_N; k++)
    if (a[k].on) act(k, dt);
  tyres(dt);
  if (heli.on) fly(dt);
  heroV = hero.v;
  for (auto &m : u)
    if (m.on) m.was = cars.v[m.car].v;
  if (hero.hp < hp0 - 1e-4f) hurtT = 0;
  hurtT += dt;
  hp0 = hero.hp;
  if (hurtT > 9 && hero.hp > 0 && hero.hp < .5f && !hero.dead) hp0 = hero.hp = std::min(.5f, hero.hp + .035f * dt);  // he gets his breath back, up to half
  const bool red = fmodf(gTime, .7f) < .35f;
  if (hero.heat > 0) {
    for (auto &m : u)
      if (m.on && m.law && (m.crew > 0 || m.task == Squad::BLOCK) && m.task != Squad::PATROL && len(cars.v[m.car].p - hero.p) < 340)
        gDash.blip(cars.v[m.car].p, red ? 0xff4038 : 0x4a8cff, BI_COP);
    if (heli.on) gDash.blip(heli.p, red ? 0xffffff : 0x4a8cff, BI_COP);
  }
  for (auto &n : a)
    if (n.on && !n.out && (n.role == AR_THUG ? n.hostile : hero.heat > 0 && n.job != Actor::BOARD) && len(n.p - hero.p) < 160)
      gDash.blip(n.p, n.role == AR_THUG ? 0xe03028 : 0x4a8cff, n.role == AR_THUG ? BI_ENEMY : BI_DOT);
}

// ---- pictures ----
void Police::write(Snap &s) const {
  for (int k = 0; k < LAW_N; k++) {
    const Actor &n = a[k];
    NpcS o;
    if (n.on) {
      o.id = (int16_t)n.id;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.gaze = 0;
      const bool drawn = n.role == AR_THUG ? n.hostile || !n.gun() : n.aim > .05f || (n.role == AR_SWAT) || (hero.stars() >= 3 && n.job != Actor::BEAT);
      o.item = drawn || n.swing >= 0 ? (int16_t)((n.swing >= 0 && n.blow == 4 ? WP_BAT : n.weapon) | (n.flash > 0 ? 16 : 0)) : (int16_t)0;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)(RAG_N + n.rag);
        s.rag[RAG_N + n.rag].npc = (int16_t)(NPC_N + k);
        s.rag[RAG_N + n.rag].k = rag[n.rag].skel(n.look);
        o.item = 0;
      } else if (n.out) {
        o.pose = PK_FALLEN;
        o.a = n.downT;
        o.item = 0;
      } else if (n.swing >= 0) {
        o.pose = PK_PUNCH;
        o.a = n.swing;
        o.b = (float)n.blow;
      } else if (n.aim > .25f) {
        o.pose = PK_AIM;
        o.a = n.pitch - (1 - smooth(.25f, .85f, n.aim)) * .9f;
        o.b = n.kick;
        o.cheer = n.crouch;
      } else if (n.job == Actor::FLEE) {
        o.pose = PK_RUN;
        o.b = .5f;
      }
    }
    s.npc[NPC_N + k] = o;
  }
  for (auto &c : cars.v)
    if (c.on && holes[c.id] && holesGen[c.id] == c.gen && !c.wrecked && c.up().y > .8f) {
      VehS &o = s.veh_[c.id];
      float roll = 0, nose = 0;
      for (int w = 0; w < 4; w++)
        if (holes[c.id] >> w & 1) o.p.y -= .018f, roll += w & 1 ? 1 : -1, nose += w < 2 ? -1 : 1;
      const VehSpec &q = c.s();
      o.q = qmul(o.q, qmul(qaxis({1, 0, 0}, roll * .018f / q.track), qaxis({0, 0, 1}, nose * .036f / (q.axF - q.axR))));
    }  // a corner that sits on its rim
  LawS &l = s.law;
  l.heli = heli.on;
  l.p = heli.p;
  l.q = heli.q;
  l.rotor = heli.t * 31;
  l.beam = heli.beam;
  for (int i = 0; i < STRIPS; i++) l.strip[i] = strip[i];
  int n = 0;
  for (auto &m : u)
    if (m.on && m.law && n < 6 && cars.v[m.car].on && cars.v[m.car].gen == m.gen && cars.v[m.car].kind != VK_POLICE) l.armour[n++] = (int16_t)m.car;
}
static void chopperMesh(Mesh &o, Mesh &blades, Mesh &strip) {
  MB m(&o);
  const vec3 navy = rgb(0x16233f), white = rgb(0xdadde2);
  auto ring = [&](float x, float y, float h, float w, vec3 c) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, c, M_CARPAINT, .28f}; };
  const Ring body[] = {ring(2.75f, 1.02f, .10f, .12f, navy), ring(2.5f, 1.06f, .36f, .42f, navy),   ring(1.9f, 1.18f, .62f, .74f, navy),
                       ring(1.0f, 1.32f, .84f, .94f, navy),  ring(.1f, 1.42f, .95f, 1.0f, navy),    ring(-.9f, 1.5f, .90f, .96f, navy),
                       ring(-1.7f, 1.68f, .62f, .66f, navy), ring(-2.4f, 1.92f, .34f, .32f, white), ring(-3.1f, 1.98f, .29f, .27f, white),
                       ring(-3.3f, 2.0f, .28f, .26f, navy),  ring(-4.6f, 2.1f, .22f, .20f, navy),   ring(-6.4f, 2.28f, .15f, .13f, navy)};
  m.loft(body, 12, 18, true, .82f);
  m.st = S(0x0a0f16, M_CARPAINT, .06f);
  m.ball({1.45f, 1.52f, 0}, {1.12f, .66f, .82f}, 18, 10);
  for (float z : {-1.f, 1.f}) {
    m.quad({.75f, 1.35f, z * 1.012f}, {-.75f, 1.42f, z * 1.02f}, {-.75f, 1.98f, z * .86f}, {.75f, 1.95f, z * .84f});
    m.quad({.75f, 1.95f, z * .84f}, {-.75f, 1.98f, z * .86f}, {-.75f, 1.42f, z * 1.02f}, {.75f, 1.35f, z * 1.012f});
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-.35f, 2.42f, 0}, {.85f, .24f, .36f});
  m.st = S(0x24272c, M_METAL, .4f, 0, .6f);
  m.cyl({0, 2.5f, 0}, {0, 3.02f, 0}, .10f, .08f, 10);
  m.ball({0, 3.02f, 0}, {.2f, .1f, .2f}, 10, 6);
  m.cyl({-1.0f, 2.45f, .28f}, {-1.6f, 2.5f, .34f}, .12f, .14f, 10);
  m.st = S(0x2a2d33, M_METAL, .45f, 0, .5f);
  for (float z : {-1.08f, 1.08f}) {
    m.tube({{-1.75f, .06f, z}, {1.55f, .06f, z}, {2.0f, .14f, z}, {2.25f, .34f, z}}, .045f, 8);
    for (float x : {-.95f, .85f}) m.cyl({x, .06f, z}, {x, .72f, z * .55f}, .04f, .05f, 8, false);
  }
  m.st = S(navy, M_CARPAINT, .3f);
  m.box({-6.25f, 2.9f, 0}, {.32f, .72f, .035f});
  m.box({-6.05f, 1.86f, 0}, {.22f, .34f, .03f});
  m.box({-5.2f, 2.2f, 0}, {.22f, .025f, 1.05f});
  m.st = S(0x1a1c20, M_METAL, .4f, 0, .5f);
  for (int i = 0; i < 6; i++) {
    float t = i * PI / 3;
    m.box({-6.3f + cosf(t) * .45f, 2.75f + sinf(t) * .45f, .2f}, {.06f + .38f * fabsf(cosf(t)), .06f + .38f * fabsf(sinf(t)), .01f});
  }
  m.st = S(0x15171b, M_METAL, .4f, 0, .5f);
  m.cyl({1.9f, .48f, 0}, {2.15f, .36f, 0}, .17f, .2f, 14);
  m.st = S(0xfff4d8, M_GLOW, .5f, 5);
  m.cyl({2.15f, .36f, 0}, {2.16f, .355f, 0}, .17f, .17f, 14);
  for (float z : {-1.f, 1.f}) {
    m.st = S(0xffffff, M_SIGN, .45f);
    vec3 a{-.35f - .8f * z, 1.02f, z * 1.03f}, b{-.35f + .8f * z, 1.02f, z * 1.03f}, up{0, .36f, -z * .012f};
    m.quadUV(a, b, b + up, a + up, LawSigns::side);
    vec3 c{-4.0f - .5f * z, 2.0f, z * .235f}, d{-4.0f + .5f * z, 2.0f, z * .235f};
    m.quadUV(c, d, d + vec3{0, .24f, 0}, c + vec3{0, .24f, 0}, LawSigns::tail);
  }
  MB r(&blades);
  r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  for (int i = 0; i < 4; i++) {
    r.X = mQuat(qaxis({0, 1, 0}, i * PI / 2));
    r.box({2.7f, 0, 0}, {2.35f, .018f, .13f});
    r.st = S(i & 1 ? 0xd8b020 : 0x17191d, M_METAL, .5f, 0, .4f);
    r.box({4.95f, 0, 0}, {.12f, .019f, .132f});
    r.st = S(0x17191d, M_METAL, .5f, 0, .4f);
  }
  MB s(&strip);
  s.st = S(0x202226, M_RUBBER, .8f);
  s.box({0, .012f, 0}, {.5f, .012f, .16f});
  s.st = S(0xb8bcc2, M_METAL, .35f, 0, .8f);
  for (int i = 0; i < 16; i++)
    for (float z : {-.09f, .09f}) s.cyl({-.47f + i * .0627f, .02f, z}, {-.47f + i * .0627f, .085f, z}, .004f, .0005f, 5, false);
}
void Police::draw(MB &b, const Snap &s, const View &v) {
  static GpuMesh body, blades, spikes, side[2];
  if (!body.n) {
    Mesh o, r, k;
    chopperMesh(o, r, k);
    body.upload(o);
    blades.upload(r);
    spikes.upload(k);
    for (int van = 0; van < 2; van++) {  // lettering for the armoured trucks, in body axes and fine enough to buckle with the door it is on
      Mesh t;
      MB m(&t);
      m.st = S(0xffffff, M_SIGN, .45f);
      const VehSpec &sp = VEH[van ? VK_VAN : VK_SUV];
      const vec3 c{van ? -1.0f : -.15f, sp.cy + (van ? .22f : -.07f), sp.half.z + (van ? .05f : .02f)}, h{van ? 1.42f : .95f, van ? .345f : .23f, 0};
      const vec4 u = LawSigns::side;
      const int NX = 14, NY = 4;
      for (float z : {-1.f, 1.f})
        for (int i = 0; i < NX; i++)
          for (int j = 0; j < NY; j++) {
            const float a = (float)i / NX, b_ = (float)(i + 1) / NX, d = (float)j / NY, e = (float)(j + 1) / NY;
            auto P = [&](float s_, float t_) { return vec3{c.x + (s_ * 2 - 1) * h.x * z, c.y + (t_ * 2 - .87f) * h.y, c.z * z}; };
            m.quadUV(P(a, d), P(b_, d), P(b_, e), P(a, e), {lerp(u.x, u.z, a), lerp(u.y, u.w, d), lerp(u.x, u.z, b_), lerp(u.y, u.w, e)});
          }
      side[van].upload(t);
    }
  }
  const vec3 f = norm(v.at - v.eye);
  const float night = gEnv.night();
  int crowd = 0;
  for (int i = NPC_N; i < NPC_ALL; i++) crowd += s.npc[i].id >= 0 && len(s.npc[i].p - v.eye) < 22;
  const float coarse = 1 + .12f * std::max(0, crowd - 5);  // a dozen men around him need not all be drawn in full detail
  for (int i = NPC_N; i < NPC_ALL; i++) {
    const NpcS &n = s.npc[i];
    if (n.id < 0) continue;
    vec3 d = n.p + vec3{0, 1, 0} - v.eye;
    float L = len(d);
    if (L > 130 || (dot(d, f) < -3 && L > 14)) continue;
    const Look &k = faces[n.id & 63];
    Skel q = npcSkel(n, k, s);
    drawPerson(b, q, k, lodFor(L * coarse));
    fx.feet(q, L);
    if (L < 60) player.drawItem(q, n.item, n.pose == PK_AIM ? yawDir(n.yaw) * cosf(n.a) + vec3{0, sinf(n.a), 0} : vec3{0, 0, 0});
  }
  for (auto &t : s.law.strip)
    if (t.half > 0 && len(t.p - v.eye) < 90)
      for (int i = 0, n = std::max(1, (int)(t.half * 2)); i < n; i++)
        R.inst(&spikes, mTrans(t.p + yawDir(t.yaw) * ((i + .5f) - n * .5f)) * mQuat(qaxis({0, 1, 0}, -t.yaw)));
  for (int i : s.law.armour)
    if (i >= 0 && s.veh_[i].kind >= 0 && s.veh_[i].burn < .5f) {  // the armoured trucks: lettering and a light bar bolted on
      const VehS &o = s.veh_[i];
      const VehSpec &sp = VEH[o.kind];
      float D = len(o.p - v.eye);
      if (D > 220) continue;
      mat4 X = mTrans(o.p) * mQuat(o.q);
      const bool van = o.kind == VK_VAN;
      const vec3 *dn = o.dent >= 0 ? gDents.d[o.dent].d : nullptr;
      R.inst(&side[van], X, {1, 1, 1, 0}, dn && D < 90 ? R.defRow(sp.half, sp.cy, dn) : -1);
      const float x = van ? .35f : .0f, top = sp.cy + sp.half.y - (van ? .07f : .05f);
      const vec3 sunk = dn ? latticeAt(sp, dn, {x, sp.cy + sp.half.y, 0}) : vec3{0, 0, 0};
      const float fl = fmodf(s.t * 2.3f + i * .37f, 1.f);
      const bool on = o.lights & VL_SIREN && fmodf(fl * 6, 1.f) < .55f;
      mat4 k = b.X;
      b.X = X * mTrans(sunk) *
            (dn ? mQuat(qbasis(norm(vec3{1, latticeAt(sp, dn, {x + .4f, sp.cy + sp.half.y, 0}).y - sunk.y, 0}),
                               norm(vec3{0, 1, latticeAt(sp, dn, {x, sp.cy + sp.half.y, -.5f}).y - latticeAt(sp, dn, {x, sp.cy + sp.half.y, .5f}).y})))
                : mat4());
      b.st = S(0x16181c, M_METAL, .5f, 0, .3f);
      b.box({x, top + .05f, 0}, {.13f, .045f, .62f});
      for (float z : {-1.f, 1.f}) {
        const bool lit = on && (fl < .5f) == (z < 0);
        b.st = S(z < 0 ? 0xff2418 : 0x2a60ff, lit ? M_GLOW : M_PLAIN, .3f, lit ? 6 : 0);
        b.box({x, top + .12f, z * .36f}, {.11f, .05f, .22f});
      }
      b.X = k;
      if (on && D < 90)
        R.light(o.p + qrot(o.q, vec3{x, top + .4f, fl < .5f ? -.4f : .4f}), (fl < .5f ? vec3{1, .08f, .06f} : vec3{.10f, .22f, 1}) * lerp(1.2f, 5.f, night),
                17);
    }
  if (s.law.heli) {
    const LawS &l = s.law;
    mat4 X = mTrans(l.p) * mQuat(l.q);
    R.inst(&body, X);
    R.inst(&blades, X * mTrans({0, 3.04f, 0}) * mQuat(qaxis({0, 1, 0}, l.rotor)));
    vec3 o = l.p + qrot(l.q, {2.1f, .4f, 0}), d = norm(l.beam - o);
    float day = 1 - night, bl = fmodf(s.t, 1.1f);
    R.light(o, vec3{1, .96f, .86f} * (night * 21 + day * 4), len(l.beam - o) * 1.5f + 12, d, .9925f);
    if (bl < .09f) R.light(l.p + vec3{0, -.2f, 0}, {5, .3f, .2f}, 14);
  }
}
// ---- pose the board and the body from the simulation state ----
// Extra state that only the picture depends on; the physics never reads it.
static struct Rig {
  float vel[P_N] = {};
  vec3 plant, bodyV;
  bool down = false, cycled = false;
  float lastPush = -1, indy = 0, method = 0, twirl = 0;
} rig;
void Skater::animate() {
  const float s = len(vel), sg = (float)stance;
  const bool reg = stance > 0, air = st == SK_AIR;
  const int fr = reg ? P_LX : P_RX, bk = reg ? P_RX : P_LX, fa = reg ? P_ALX : P_ARX, ba = reg ? P_ARX : P_ALX;  // front and back foot and arm in the pose
  const vec3 u = up, F = norm(projPlane(yawDir(boardYaw()), u));
  if (fade < DT * 3.5f) rig = Rig();  // fresh start after a respawn

  // ---- board
  float pit = 0, roll = 0;
  if (air && popped) pit = (flip ? .92f : 1.30f) * pitchV * smooth(-.012f, .05f, airT) - .13f * smooth(.22f, .42f, airT) * smooth(.10f, .30f, tl);
  if (manual) pit = .27f + mBal * .10f;
  if (st == SK_GRIND) pit = gType == 1 ? .26f : gType == 2 ? -.26f : gType == 5 ? .10f : 0;
  pit *= sg;
  roll = st == SK_GROUND ? steer * .13f * sat(s / 3) * sg : st == SK_GRIND ? bal * .20f : 0;
  qv = qlerp(qv, qmul(qmul(qbasis(F, u), qaxis({0, 0, 1}, pit)), qaxis({1, 0, 0}, roll)), 1 - expf(-30 * DT));
  vec3 base = pos + vec3{0, visY, 0};
  if (manual) base += u * sinf(fabsf(pit)) * .215f;
  if (st == SK_GRIND) {
    base -= u * (gType == 0 ? .045f : gType <= 2 ? .045f - sinf(.26f) * .215f : DECK_Y - .020f);
    if (gType == 5) base -= F * (sg * .27f);
  }
  if (air && popped && airT < .3f) {  // the tail snaps off the ground instead of sinking into it
    float low = 0;
    for (float x : {-1.f, 1.f})
      for (vec3 q : {vec3{x * .39f, DECK_Y + .035f, 0}, vec3{x * .215f, 0, 0}}) low = std::min(low, dot(qrot(qv, q), u));
    base += u * std::max(0.f, -low - std::max(0.f, pos.y - W.ground(pos.x, pos.z, pos.y + .22f).y));
  }
  auto ramp = [&](float &x, bool on) {
    x = clampf(x + (on && tl > .19f ? DT : -DT) / .20f, 0, 1);
    return smooth(0, 1, x);
  };
  const float gi = ramp(rig.indy, air && grab == 1), gm = ramp(rig.method, air && grab == 2);
  quat dq = qv;
  vec3 side = qrot(qv, {0, 0, 1});
  if (gi + gm > .001f) {
    dq = qmul(qmul(qv, qaxis({0, 1, 0}, sg * (.30f * gm - .12f * gi))), qmul(qaxis({0, 0, 1}, sg * .16f * gi), qaxis({1, 0, 0}, 1.10f * gm - .24f * gi)));
    base += side * (-.20f * gm) + u * (.10f * gm);
  }
  bpos = base;
  bq = dq;
  float fp = 0, fe = 0;
  if (flip) {  // the board turns under the feet, then waits for them
    fp = sat(flipT / flipDur);
    float a = sat(fp / .86f);
    fe = lerp(a, smooth(0, 1, a), .5f) * flipN;
    rig.twirl = fe = std::max(fe, rig.twirl);
    quat f =
        qmul(qaxis({0, 1, 0}, -TAU * flip->shove * fe * sg), qmul(qaxis({0, 0, 1}, TAU * flip->pitch * fe * sg), qaxis({1, 0, 0}, -TAU * flip->roll * fe)));
    vec3 ctr{0, DECK_Y, 0}, off{0, -.07f * sinf(PI * a), 0};
    if (flip->pitch != 0) {
      ctr = {-.20f * sg, DECK_Y + .02f, 0};
      off = {0, .03f * sinf(PI * a), .17f * smooth(0, .22f, a) * smooth(1, .78f, a)};
    }
    bq = qmul(qv, f);
    bpos = base + qrot(qv, ctr + off) - qrot(bq, ctr);
  } else
    rig.twirl = 0;
  if (boardRev) bq = qmul(bq, qaxis({0, 1, 0}, PI));

  // ---- body targets
  Pose t = restPose();
  float k = 13;
  auto set = [&](int foot, float x, float y, float z, float yaw, float pitch = 0, float rl = 0) {
    t[foot] = x * sg;
    t[foot + 1] = y;
    t[foot + 2] = z;
    t[foot + 3] = yaw * sg;
    t[foot + 4] = pitch;
    t[foot + 5] = rl * sg;
  };
  auto arm = [&](int a, float fwd, float upw, float out) {
    t[a] = fwd * sg;
    t[a + 1] = upw;
    t[a + 2] = out;
  };
  set(fr, .20f, 0, 0, .50f);
  set(bk, -.25f, 0, 0, .06f);
  t[P_TWIST] = .55f * sg;
  t[P_HIPTW] = .12f * sg;
  if (st == SK_GROUND) {
    float v = sat(s / 8), ln = sat(s / 5), c = fabsf(steer) * ln, toe = steer * sg;
    t[P_CROUCH] = .15f + .08f * v + .15f * c + .16f * (1 - n.y);
    t[P_BEND] = .20f + .12f * v + .08f * c + (toe > 0 ? .10f : -.06f) * c;
    t[P_TWIST] += steer * .30f;
    t[P_SHZ] = toe * ln * .035f;
    arm(fa, .17f + .10f * c, -.43f + .24f * c, .12f);
    arm(ba, -.15f - .10f * c, -.44f + .24f * c, .09f);
    if (s < .3f && !charging) {
      float b = sinf(tick * .016f);
      t[P_CROUCH] = .075f + .008f * b;
      t[P_BEND] = .13f;
      t[P_TWIST] = .42f * sg;
      arm(fa, .07f, -.505f + .004f * b, .09f);
      arm(ba, -.06f, -.505f + .004f * b, .08f);
    }
    if (crouch > .02f) {
      float w = smooth(0, .35f, crouch);
      set(fr, lerp(.20f, .09f, w), 0, -.01f, .40f);
      set(bk, lerp(-.25f, -.315f, w), 0, .0f, .02f, -.10f * w);
      t[P_CROUCH] = std::max(t[P_CROUCH], .24f + .50f * crouch);
      t[P_BEND] = .24f + .56f * crouch;
      t[P_TWIST] = lerp(.55f, .32f, w) * sg;
      arm(fa, .20f, lerp(-.43f, -.40f, w), .16f);
      arm(ba, -.26f, lerp(-.44f, -.34f, w), -.02f);
    }
    if (landT < .45f) {
      float a = landAmt * powf(1 - landT / .45f, 1.4f);
      t[P_CROUCH] = std::max(t[P_CROUCH], .22f + .56f * a);
      t[P_BEND] += .42f * a;
      t[fa] += .16f * a * sg;
      t[ba] -= .16f * a * sg;
      t[fa + 1] += .32f * a;
      t[ba + 1] += .30f * a;
      k = 24;
    }
    if (towA > .01f) {
      float w = towA;
      t[P_CROUCH] = lerp(t[P_CROUCH], .46f, w);
      t[P_BEND] = lerp(t[P_BEND], .34f, w);
      t[P_TWIST] = lerp(t[P_TWIST], .95f * sg, w);
      t[P_SHX] = -.10f * w * sg;
      arm(ba, -.34f, lerp(-.40f, -.16f, w), .16f);
    }
    if (manual) {
      set(fr, .18f, 0, 0, .42f);
      set(bk, -.315f, 0, 0, .05f);
      t[P_CROUCH] = .30f;
      t[P_BEND] = .30f;
      t[P_SHX] = -.12f * sg;
      arm(fa, .43f, -.10f + mBal * .22f, .10f);
      arm(ba, -.40f, -.10f - mBal * .22f, .06f);
    }
  }
  if (air) {
    float tuck = popped || vert ? smooth(.03f, .20f, airT) * smooth(.03f, .22f, tl) : .30f * smooth(0, .15f, airT), big = sat((airT + tl - .75f) / .5f);
    t[P_CROUCH] = lerp(.17f, .66f - .06f * big, tuck);
    t[P_BEND] = .20f + .42f * tuck;
    t[P_TWIST] = .42f * sg + clampf(spinV * .09f, -.6f, .6f);
    float in = .10f * sat(fabsf(spinV) / 6);
    arm(fa, .31f - in, lerp(-.30f, -.19f, tuck), .20f);
    arm(ba, -.36f + in, lerp(-.26f, .02f, tuck), .0f);
    k = 19;
    set(fr, .215f, 0, 0, .46f);
    set(bk, -.265f, 0, 0, .05f);
    if (popped && airT < .26f && !flip) {  // pop, drag the side of the front shoe up the grip, level out
      float d = smooth(.02f, .17f, airT);
      set(fr, lerp(.09f, .255f, d), .012f * sinf(PI * d), 0, .34f, -.10f, .62f * sinf(PI * sat(d * .9f + .1f)));
      set(bk, -.315f, 0, 0, .03f, -.50f * smooth(.13f, .03f, airT));
      if (airT < .06f) {
        t[P_CROUCH] = .06f;
        t[P_BEND] = .22f;
        arm(fa, .30f, -.10f, .20f);
        arm(ba, -.32f, -.02f, .10f);
        k = 30;
      } else
        k = 22;
    }
    if (flip) {
      float l = powf(std::max(0.f, sinf(PI * sat(fp / .93f))), .65f), kick = smooth(.02f, .20f, fp) * smooth(.62f, .34f, fp);
      t[P_CROUCH] = .60f;
      t[P_BEND] = .52f;
      float fy = .20f * l, by = .165f * l, fx = .215f, fz = 0, bx = -.265f, bz = 0, fpt = -.12f * l, bpt = -.16f * l, frl = 0;
      if (flip->roll > 0) {
        fz = -.17f * kick;
        fx += .13f * kick;
        fpt -= .45f * kick;
        frl = .35f * kick;
      }
      if (flip->roll < 0) {
        fz = .20f * kick;
        fx += .12f * kick;
        fpt += .38f * kick;
      }
      if (flip->shove > 0) {
        bz = -.17f * kick;
        by += .03f * kick;
        bpt -= .3f * kick;
      }
      if (flip->shove < 0) {
        bz = .12f * kick;
        fx += .05f * kick;
        fy += .05f * l;
      }
      if (flip->pitch != 0) {
        by = .055f * l;
        fy = .30f * l;
        fx = .30f;
        bpt = -.35f * l;
        t[P_CROUCH] = .52f;
      }
      set(fr, fx, fy, fz, .40f, fpt, frl);
      set(bk, bx, by, bz, .05f, bpt);
      float sway = sinf(PI * fp);
      arm(fa, .30f + .06f * sway, -.20f + .05f * sway, .20f);
      arm(ba, -.33f - .05f * sway, -.02f + .10f * sway, -.03f);
      k = 30;
    } else if (catchT < .16f) {
      t[P_CROUCH] = std::min(t[P_CROUCH], .50f);
      k = 30;
    }
    if (gi > .01f) {
      t[P_CROUCH] = lerp(t[P_CROUCH], .88f, gi);
      t[P_BEND] = lerp(t[P_BEND], .95f, gi);
      t[P_TWIST] = lerp(t[P_TWIST], .12f * sg, gi);
      arm(fa, .44f, .22f, .02f);
      k = 18;
    }
    if (gm > .01f) {
      t[P_CROUCH] = lerp(t[P_CROUCH], .70f, gm);
      t[P_BEND] = lerp(t[P_BEND], -.10f, gm);
      t[P_SHZ] = .30f * gm;
      t[P_TWIST] = lerp(t[P_TWIST], .30f * sg, gm);
      arm(ba, -.36f, .32f, .12f);
      k = 18;
    }
    if (tl < .15f && airT > .15f) {
      t[P_CROUCH] = .20f;
      t[P_BEND] = .26f;
      k = 22;
    }
  }
  if (st == SK_GRIND) {
    float w = bal * .34f;
    t[P_CROUCH] = .40f + .26f * crouch;
    t[P_BEND] = .36f + .20f * crouch;
    arm(fa, .40f, -.18f - w * sg, .14f);
    arm(ba, -.42f, -.10f + w * sg, .02f);
    if (gType == 1) {
      t[P_SHX] = -.13f * sg;
      set(bk, -.30f, 0, 0, .05f);
    }
    if (gType == 2) {
      t[P_SHX] = .13f * sg;
      set(fr, .27f, 0, 0, .45f);
    }
    if (gType >= 3) {
      bool ahead = dot(side, vel) > 0;
      t[P_TWIST] = (ahead ? .10f : .85f) * sg;
      t[P_HIPTW] = (ahead ? 0 : .3f) * sg;
      t[P_CROUCH] = .46f + .2f * crouch;
      t[P_BEND] = ahead ? .22f : .40f;
      if (gType == 5) {
        t[P_SHX] = .20f * sg;
        set(fr, .29f, 0, 0, .35f);
        set(bk, -.16f, 0, 0, .05f);
      }
    }
    if (landT < .3f) t[P_CROUCH] = std::max(t[P_CROUCH], .64f * (1 - landT));
  }

  // ---- the pushing or braking foot leaves the board; while it is planted it is pinned to the ground, not to the skater
  bool braking = st == SK_GROUND && brakeT > 0 && s > .2f, pushing = st == SK_GROUND && pushT >= 0;
  auto local = [&](vec3 w) { return qrot(qconj(qv), w - base) - vec3{0, DECK_Y, 0}; };
  float pin = 0;
  vec3 pinP;
  if (pushing) {
    if (rig.lastPush < 0) {
      rig.cycled = false;
      rig.down = false;
    }
    if (pushT < rig.lastPush) {
      rig.cycled = true;
      rig.down = false;
    }
    const float c0 = rig.cycled ? .18f : .25f, c1 = c0 + std::min(.28f, .76f / std::max(s, .5f)), a = pushT;
    float fwd;  // fwd: how far the pushing leg is in front, -1..1
    if (a < c0) {
      float q = smooth(rig.cycled ? 0 : .10f, c0, a);
      fwd = lerp(rig.cycled ? 0.f : -.6f, 1, q);
      set(bk, lerp(-.12f, .36f, q), lerp(-.01f, -DECK_Y, powf(q, 2.5f)), .20f, 1.36f, .16f * q);
      k = 26;
    } else if (a < c1) {
      float q = (a - c0) / (c1 - c0);
      fwd = 1 - 2 * q;
      if (!rig.down) {
        rig.down = true;
        rig.plant = base + qrot(qv, {pose[bk], 0, pose[bk + 2]});
        rig.plant.y = W.ground(rig.plant.x, rig.plant.z, pos.y + .25f).y;
      }
      pin = 1;
      pinP = local(rig.plant);
      set(bk, .3f, 0, .2f, 1.36f, lerp(.10f, 0, sat(q * 4)) - .75f * powf(sat((q - .35f) / .65f), 1.5f));
      k = 26;
    } else {
      if (rig.down) {
        rig.down = false;
        rig.vel[bk] *= .3f;
      }
      float q = smooth(c1, c1 + .14f, a), b = smooth(.56f, .78f, a);
      fwd = lerp(-1, 0, b);
      set(bk, lerp(lerp(-.42f, -.52f, q), -.12f, b), lerp(lerp(-DECK_Y, .05f, q), .0f, b), .20f, 1.30f, lerp(-1.05f, -.25f, b));
      k = 20;
    }
    float dn = smooth(c0 - .08f, c0, a) * smooth(c1 + .12f, c1, a);
    set(fr, .17f, 0, -.01f, 1.12f);
    t[P_CROUCH] = .20f + .10f * dn;
    t[P_BEND] = .44f + .08f * dn;
    t[P_TWIST] = (1.20f + .18f * fwd) * sg;
    t[P_HIPTW] = (1.15f - .14f * fwd) * sg;
    t[P_SHX] = .20f * sg;
    t[P_SHZ] = .065f;
    arm(fa, .10f + .30f * fwd, -.42f + .05f * fabsf(fwd), -.15f);
    arm(ba, .10f - .30f * fwd, -.42f + .05f * fabsf(fwd), .17f);
    rig.lastPush = a;
  } else {
    rig.lastPush = -1;
    rig.down = false;
  }
  if (braking) {
    set(bk, -.10f, -DECK_Y, .215f, 1.25f, .14f);
    set(fr, .17f, 0, -.01f, .95f);
    t[P_CROUCH] = .34f;
    t[P_SHX] = .06f * sg;
    t[P_SHZ] = .07f;
    t[P_BEND] = .24f;
    t[P_TWIST] = 1.0f * sg;
    t[P_HIPTW] = .95f * sg;
    arm(fa, .24f, -.30f, .02f);
    arm(ba, -.22f, -.24f, .26f);
    k = 15;
  }

  // critically damped springs: every joint eases in as well as out
  for (int i = 0; i < P_GRAB; i++) {
    float w = k * (i >= P_ALX ? (pushing ? .80f : 1.25f) : i >= P_LX && (pushing || flip) ? 2.3f : 1.9f);
    if (pin > 0 && (i == bk || i == bk + 1 || i == bk + 2)) {
      float to = i == bk ? pinP.x : i == bk + 1 ? damp(pose[i], pinP.y, 45, DT) : pinP.z;
      rig.vel[i] = (to - pose[i]) / DT;
      pose[i] = to;
      continue;
    }
    rig.vel[i] = (rig.vel[i] + w * w * (t[i] - pose[i]) * DT) / (1 + 2 * w * DT);
    pose[i] += rig.vel[i] * DT;
  }
  pose[P_GRAB] = (gi > gm ? gi : gm > 0 ? -gm : -smooth(.3f, 1, towA)) * sg;
  if (tow < 0) towA = damp(towA, 0, 12, DT);
  for (int q : {(int)P_LX, (int)P_RX}) {
    float z = fabsf(pose[q + 2]), in = smooth(.18f, .12f, z) * smooth(.52f, .44f, fabsf(pose[q]));
    pose[q + 1] = std::max(pose[q + 1], lerp(-DECK_Y, 0, in));
    if (st != SK_GROUND) pose[q + 1] = std::max(pose[q + 1], 0.f);
  }  // a foot steps over the edge of the deck, never through it

  // ---- balance axis: square to the ground along the roll, upright and leaning into the turn across it
  vec3 rt = norm(cross(yawDir(yaw), vec3{0, 1, 0})), fw = fwd(), want;
  if (st == SK_GROUND) {
    vec3 v{0, 1, 0};
    want = norm(v - fw * (dot(v, fw) * .94f * sat(s / 3)) + rt * (steer * .40f * sat(s / 6)));
  } else
    want = st == SK_GRIND ? norm(up + rt * bal * .50f) : vert ? up : norm(up + vec3{0, .8f, 0});
  rig.bodyV = (rig.bodyV + (want - body) * (22.f * 22 * DT)) / (1 + 44 * DT);
  body = norm(body + rig.bodyV * DT);
  vec3 gp = bpos + qrot(dq, {(gi > gm ? -.03f : .05f) * sg, DECK_Y, gi > gm ? .103f : -.103f});
  if (gi + gm < .01f && towA > .01f) gp = towP;
  sk = skaterSkel(pose, base, dq, body, look, gp);
}
// ---- the harbour in motion ---------------------------------------------------
// River traffic, buoys, gulls and the lights of the crossing. Everything here is a function of gTime and gEnv alone, so a replay shows it as it was.
struct Harbor {
  enum { RING, FERRY, TUG, BARGE, SAIL_A, SAIL_B, BUOY_R, BUOY_G, N };
  GpuMesh mesh[N];
  bool built = false;
  struct Run {
    int mesh;
    float x, z0, v, L, B;
  };  // v: metres a second along +z
  void build() {
    built = true;
    for (int i = 0; i < N; i++) {
      Kit k;
      MB m = k.mb();
      if (i == RING) k.tourBoat({0, 0, 0}, 0, 44, 9.5f, 2, 0xf4f4f0, 0x2a7a4a, 16, true);
      if (i == FERRY) k.tourBoat({0, 0, 0}, 0, 32, 9, 2, 0x1f3f8a, 0xf2c21a, 19, true);
      if (i == SAIL_A) k.sailBoat({0, 0, 0}, 0, 11, 3, true);
      if (i == SAIL_B) k.sailBoat({0, 0, 0}, 0, 9, 8, true);
      if (i == TUG) {
        Kit::hull(m, 22, 7.4f, .2f, 1.6f, S(0x7a1f1c, M_METAL, .6f), 0x15161a, 12, .55f, .7f, .85f);
        m.st = S(0x6a4a3a, M_PLAIN, .8f);
        Kit::deckTop(m, 22, 7.4f, -.2f, .55f, .85f, 0, 10);
        m.st = S(0xe8dcc0, M_PLAIN, .5f);
        m.bbox({6, -.2f, -2.2f}, {14, 2.4f, 2.2f}, 4);
        m.bbox({9, 2.4f, -1.8f}, {13.4f, 5.6f, 1.8f}, 4);
        m.st = S(0x24343a, M_METAL, .1f, 0, .9f);
        m.bbox({8.96f, 4.0f, -1.84f}, {13.44f, 5.0f, 1.84f}, 12);
        m.st = S(0x15161a, M_METAL, .6f);
        m.cyl({6.8f, 2.4f, 0}, {6.6f, 6.0f, 0}, .7f, .6f, 14);
        m.st = S(0xf2b01a, M_PLAIN, .5f);
        m.cyl({6.72f, 4.2f, 0}, {6.68f, 4.9f, 0}, .7f, .69f, 14, false);
        m.st = S(0xb8bcbc, M_METAL, .4f);
        m.cyl({11, 5.6f, 0}, {11, 9.4f, 0}, .08f, .04f, 8);
        m.st = S(0x161718, M_RUBBER, .9f);
        for (float z = -2.8f; z < 3; z += 1.4f) m.cyl({21.4f - fabsf(z) * .9f, -.6f, z}, {21.8f - fabsf(z) * .9f, -.6f, z}, .55f, .55f, 12);
      }
      if (i == BARGE) {
        m.st = S(0x5a4038, M_METAL, .85f);
        m.bbox({0, -3, -6}, {52, -.2f, 6});
        m.st = S(0x7a6a4a, M_ROOF, .95f);
        for (float x : {9.f, 21.f, 33.f, 44.f}) m.cyl({x, -.2f, 0}, {x, 3.6f, 0}, 5.6f, .5f, 20);
        m.st = S(0x6a4a40, M_METAL, .85f);
        for (float z : {-5.8f, 5.8f}) m.bbox({0, -.2f, z - .15f}, {52, .7f, z + .15f});
      }
      if (i == BUOY_R || i == BUOY_G) {
        Finish c = S(i == BUOY_R ? 0xb8241c : 0x1f7a44, M_METAL, .5f);
        m.st = c;
        m.cyl({0, -.5f, 0}, {0, .55f, 0}, 1.1f, 1.1f, 18);
        for (int q = 0; q < 4; q++) {
          vec3 d = yawDir(q * PI / 2 + .4f);
          m.cyl(d * .8f + vec3{0, .5f, 0}, d * .22f + vec3{0, 3.1f, 0}, .05f, .05f, 6, false);
          m.quad(d * .5f + vec3{0, 1.7f, 0}, d * .5f + vec3{0, 1.7f, 0}, d * .28f + vec3{0, 2.7f, 0}, d * .28f + vec3{0, 2.7f, 0});
        }
        if (i == BUOY_R)
          m.cyl({0, 1.7f, 0}, {0, 2.7f, 0}, .42f, .06f, 12);
        else
          m.cyl({0, 1.7f, 0}, {0, 2.6f, 0}, .36f, .36f, 12);
        m.cyl({0, 3.0f, 0}, {0, 3.15f, 0}, .3f, .3f, 12);
        m.st = S(0xe8e4d8, M_PLAIN, .4f);
        m.cyl({0, 3.15f, 0}, {0, 3.45f, 0}, .12f, .12f, 10);
      }
      k.edges();
      mesh[i].upload(k.mesh);
    }
  }
  // A lamp seen from anywhere: a small glowing diamond that never shrinks below about a pixel.
  static void bulb(MB &b, vec3 p, vec3 eye, vec3 c, float r, float e) {
    vec3 d = p - eye;
    float l = len(d);
    if (l > 2600) return;
    r = std::max(r, l * .0011f);
    vec3 s = norm(cross(d, vec3{0, 1, 0})) * r, u = norm(cross(s, d)) * r;
    b.st = S(c, M_GLOW, .5f, e);
    b.quad(p - u, p + s, p + u, p - s);
  }
  void wake(MB &b, vec3 p, float dir, float B, float v) {
    b.st = S(0xa8bcc0, M_PLAIN, .5f);
    float y = WATER_Y + .04f;
    for (float s : {-1.f, 1.f}) {
      vec3 a{p.x + s * B * .42f, y, p.z}, c{p.x + s * (B * .42f + v * 2.2f), y, p.z - dir * v * 6};
      b.quad(a, a + vec3{0, 0, dir * .1f}, c, c + vec3{-s * .5f, 0, 0});
    }
    b.st = S(0x93aab0, M_PLAIN, .5f);
    b.quad({p.x - B * .3f, y, p.z}, {p.x + B * .3f, y, p.z}, {p.x + B * .16f, y, p.z - dir * v * 4}, {p.x - B * .16f, y, p.z - dir * v * 4});
  }
  void gulls(MB &b, vec3 eye) {
    float x = eye.x < -300 ? clampf(eye.x, NJ_SHORE + 30, SHORE_W - 30) : eye.x > 1750 ? SHORE_E + 12.f : 1e9f;
    if (x > 1e8f || eye.y > 90) return;
    int k0 = (int)floorf(eye.z / 80);
    for (int k = k0 - 1; k <= k0 + 2; k++)
      for (int i = 0; i < 4; i++) {
        Rng r(k * 97 + i * 13 + 5);
        r.f();
        float R = r.r(9, 26), w = r.r(.28f, .45f) * (r.chance(.5f) ? 1 : -1), h = r.r(7, 24), a = r.r(0, TAU) + gTime * w;
        vec3 c{x + r.r(-24, 24), h + sinf(gTime * .3f + i) * 1.6f, k * 80 + r.r(0, 80)}, p = c + vec3{cosf(a) * R, 0, sinf(a) * R};
        if (len(p - eye) > 170) continue;
        vec3 f = vec3{-sinf(a), 0, cosf(a)} * sgn(w), s{-f.z, 0, f.x};
        float gl = sinf(gTime * .5f + i * 2 + k), fl = gl > .1f ? sinf(gTime * 9 + i) * .5f : .16f;
        vec3 up{0, 1, 0}, in = s * (.3f * sgn(w)) + up;
        b.st = S(0xf0efe8, M_PLAIN, .7f);
        b.ball(p, {.09f, .08f, .09f}, 7, 5);
        b.quad(p + f * .32f + in * .01f, p - s * .07f, p - f * .34f, p + s * .07f);
        for (float q : {-1.f, 1.f}) {
          vec3 o = norm(s * q + up * fl), t = norm(s * q - up * (.18f + fl * .5f) - f * .35f), e = p + o * .42f;
          b.st = S(0xc4c8ca, M_PLAIN, .7f);
          b.quad(p + f * .13f, p - f * .12f, e - f * .08f, e + f * .15f);
          b.st = S(0xb4b8bc, M_PLAIN, .7f);
          b.quad(e + f * .15f, e - f * .08f, e + t * .5f - f * .02f, e + t * .5f + f * .02f);
        }
      }
  }
  void draw(MB &b, const View &v) {
    if (!built) build();
    static const Run run[] = {{RING, -880, 300, 5.2f, 44, 9.5f},     {FERRY, -960, -500, -7.5f, 32, 9},    {TUG, -1020, 700, 2.6f, 22, 7.4f},
                              {RING, -1000, -1300, -5.0f, 44, 9.5f}, {SAIL_A, -920, -200, 1.8f, 11, 3.3f}, {SAIL_B, -1060, 120, -1.5f, 9, 2.7f},
                              {SAIL_A, -850, 560, -1.7f, 11, 3.3f},  {SAIL_B, -1080, -620, 1.6f, 9, 2.7f}, {FERRY, 1985, 200, 6.4f, 32, 9}};
    float n = gEnv.night();
    for (auto &r : run) {
      float z = fmodf(r.z0 + r.v * gTime + 1900 + 38000, 3800.f) - 1900, dir = sgn(r.v), t = gTime + r.x;
      vec3 p{r.x, .12f * sinf(t * .8f), z};
      if (len(p - v.eye) > 1700) continue;
      float yaw = dir > 0 ? PI / 2 : -PI / 2;
      bool sail = r.mesh == SAIL_A || r.mesh == SAIL_B;
      mat4 X = mAt(p - vec3{0, 0, dir * r.L * .5f}, yaw) * mQuat(qaxis({1, 0, 0}, sinf(t * .6f) * (sail ? .05f : .012f) + (sail ? .09f : 0.f)));
      R.inst(&mesh[r.mesh], X);
      wake(b, p - vec3{0, 0, dir * r.L * .5f}, dir, r.B, fabsf(r.v));
      if (r.mesh == TUG) R.inst(&mesh[BARGE], mAt(p + vec3{0, 0, dir * (r.L * .5f + .5f)}, yaw));
      if (n > .05f) {
        vec3 f{0, 0, dir}, s{-dir, 0, 0}, m = p + vec3{0, sail ? 10.f : 9.4f, 0};
        bulb(b, m, v.eye, rgb(0xfff2d8), .1f, n);
        bulb(b, p + f * (r.L * .3f) + s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0x20ff70), .08f, n);
        bulb(b, p + f * (r.L * .3f) - s * (r.B * .5f) + vec3{0, 2, 0}, v.eye, rgb(0xff3020), .08f, n);
      }
    }
    for (int i = 0; i < 14; i++) {
      bool red = i & 1;
      vec3 p{red ? -1090.f : -835.f, WATER_Y + .1f * sinf(gTime * .9f + i), -1180 + (i / 2) * 370.f};
      if (len(p - v.eye) > 900) continue;
      R.inst(&mesh[red ? BUOY_R : BUOY_G], mTrans(p) * mQuat(qaxis({sinf((float)i), 0, cosf((float)i)}, .09f * sinf(gTime * 1.1f + i * 2))));
      if (fmodf(gTime + i * .7f, 4.f) < .5f) bulb(b, p + vec3{0, 3.35f, 0}, v.eye, rgb(red ? 0xff3020 : 0x20ff70), .13f, .3f + .7f * n);
    }
    gulls(b, v.eye);
    float blink = .35f + .65f * (.5f + .5f * sinf(gTime * 2.2f));
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        for (float q : {-4.f, 4.f}) bulb(b, {x + q, Kit::TOWER_TOP + 3, BR_Z + s * 16.1f}, v.eye, rgb(0xff2818), .28f, blink * (.35f + .65f * n));
    if (n < .02f) return;
    for (float s : {-1.f, 1.f})
      for (float x = Kit::CAB_E - 6; x > Kit::CAB_W + 6; x -= 9.6f)
        bulb(b, {x, Kit::cableY(x) + .75f, BR_Z + s * Kit::cableZ(x)}, v.eye, rgb(0xffe6b8), .17f, n);  // the necklace
    static const struct {
      vec3 p;
      unsigned c;
      float r;
    } lit[] = {{{TOLL_X, NJ_Y + 5.6f, BR_Z - 10}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z}, 0xe8f4ff, 20}, {{TOLL_X, NJ_Y + 5.6f, BR_Z + 10}, 0xe8f4ff, 20},
               {{NJ_YARD.x, 9, NJ_YARD.z}, 0xffd8a0, 34},        {{-1588, NJ_Y + 9, -346}, 0xfff0d8, 30},     {{-1392, NJ_Y + 5, -560}, 0xffe0b0, 18},
               {{-1696, PIT_Y + 14, 600}, 0xfff4e0, 60}};
    for (auto &l : lit)
      if (len(l.p - v.eye) < 190) R.light(l.p, rgb(l.c) * (3 * n), l.r);
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f})
        if (len(vec3{x, 60, BR_Z} - v.eye) < 420)
          R.light({x + 12, bridgeY(x) - 2, BR_Z + s * 20}, rgb(0xd8e8ff) * (5 * n), 90, norm(vec3{-.14f, 1, -s * .05f}), .92f);  // floodlit steel
  }
};
static Harbor harbor;

// Real, stealable vehicles left standing in the lots, yards and stunt spots across the river and along the piers; the traffic system only parks at kerbs.
struct Lots {
  struct Spot {
    int kind;
    float x, z, y, yaw, step;
  };  // y: highest ground to stand on. step: spacing of the stalls tried along x when the first is taken
  struct Held {
    int car = -1;
    uint32_t gen = 0;
    bool gone = false;
  };
  std::vector<Spot> spot;
  std::vector<Held> held;
  int tick = 0;
  void init() {
    const float Y = NJ_Y + 2, L = NJ_LOW + 2, q = PI / 2;
    spot = {{VK_SEDAN, -1531.5f, -863.3f, Y, -q, 3},
            {VK_CHOPPER, -1513.5f, -863.3f, Y, -q, 3},
            {VK_VAN, -1451.5f, -796, Y, 0, 0},
            {VK_MUSCLE, -1531.6f, -688, Y, q, 2.75f},
            {VK_COMPACT, -1482.1f, -702, Y, -q, 2.75f},
            {VK_SEDAN, -1700.6f, -849.5f, Y, q, 2.75f},
            {VK_SUV, -1651.1f, -819.5f, Y, -q, 2.75f},
            {VK_COMPACT, -1615.4f, -807.5f, Y, q, 2.75f},
            {VK_SPORT, -1588, 80, Y, 0, 0},
            {VK_MUSCLE, -1588, 86, Y, 0, 0},
            {VK_SPORTBIKE, -1650, 84, Y, q, 2},
            {VK_TRUCK, -1700, 92, Y, q, 4},
            {VK_TRUCK, -1650, 280, Y, 0, 9},
            {VK_BMX, -1578, -340, Y, PI, 1.2f},
            {VK_BMX, -1602, -339, Y, 0, 1.2f},
            {VK_SCOOTER, -1400, -536, Y, 0, 1.4f},
            {VK_MUSCLE, -1540, -440, Y, 0, 0},
            {VK_SPORT, -1806, -440, Y, -q, 0},
            {VK_LIMO, -1238, 612, L, 0, 0},
            {VK_VAN, -1190, 584, L, q, 3.2f},
            {VK_COMPACT, -1284, -286, L, q, 0},
            {VK_SPORTBIKE, -1284, -1012, L, .4f, 0},
            {VK_BMX, -166, -748.4f, 30, PI, 1.4f},
            {VK_BMX, -600, -748.4f, 60, 0, 1.4f},
            {VK_SPORTBIKE, -486, 8, 2.2f, PI, 0},
            {VK_COMPACT, -600, -262, 11, q, 2.8f},
            {VK_SPORT, -540, -262, 11, q, 2.8f},
            {VK_LIMO, -488, 946, 2.2f, 0, 0},
            {VK_SEDAN, -510, 640, 2.2f, q, 2.9f},
            {VK_POLICE, -492, 628, 2.2f, q, 2.9f},
            {VK_SPORTBIKE, -26.5f, -4.9f, 2.2f, .12f, 1.8f},
            {VK_BMX, -28.6f, 7.7f, 2.2f, -q, 1.2f}};  // the last two: in sight of where the game begins
    vec3 g = NJ_TRACK[0], f = norm(flat(NJ_TRACK[1] - g)), r{-f.z, 0, f.x};
    for (int i = 0; i < 4; i++) {
      vec3 p = g - f * 7 + r * ((i - 1.5f) * 1.7f);
      spot.push_back({i == 3 ? VK_BMX : i == 2 ? VK_SCOOTER : VK_SPORTBIKE, p.x, p.z, PIT_Y + 4, atan2f(f.z, f.x), 0});
    }
    held.resize(spot.size());
  }
  // A clear stall for this vehicle near the spot, once its tile is there to stand on.
  bool place(const Spot &s, vec3 &p) const {
    float tx = fabsf(s.z - BR_Z) < 20 ? s.x : s.x < -900 ? std::min(s.x, -1262.f) : std::max(s.x, -566.f);
    bool live = false;
    for (auto &t : W.tile) live |= t->state == Tile::LIVE && t->dist({tx, 0, s.z}) <= 0;
    if (!live) return false;
    vec3 f = yawDir(s.yaw);
    float h = VEH[s.kind].half.x;
    for (int k = 0; k < (s.step > 0 ? 7 : 1); k++) {
      p = {s.x + k * s.step, 0, s.z};
      p.y = W.ground(p.x, p.z, s.y).y;
      bool ok = cars.nearest(p + vec3{0, .7f, 0}, .5f) < 0;
      for (float o : {-h, 0.f, h})
        W.near(p.x + f.x * o, p.z + f.z * o, 2, [&](int, const Solid &q) {
          float u, v;
          ok &= !(q.yb > p.y + .35f && q.y0 < p.y + 1.3f && q.local(p.x + f.x * o, p.z + f.z * o, u, v, VEH[s.kind].half.z));
          return !ok;
        });
      if (ok) return true;
    }
    return false;
  }
  void step(vec3 c) {
    if (spot.empty()) init();
    if (tick++ % 30) return;
    int n = 0;
    for (auto &v : cars.v) n += v.on;
    for (size_t i = 0; i < spot.size(); i++) {
      const Spot &s = spot[i];
      Held &h = held[i];
      float d = len(flat(vec3{s.x, 0, s.z} - c));
      if (h.car >= 0) {
        Vehicle &v = cars.v[h.car];
        if (!v.on || v.gen != h.gen)
          h = {-1, 0, true};
        else if (v.stolen || v.mode != VM_PARKED || v.driver >= 0)
          h = {-1, 0, true};
        else if (d > 190) {
          cars.remove(h.car);
          h.car = -1;
        }
      } else if (h.gone) {
        if (d > 320) h.gone = false;
      } else if (vec3 p; d < 125 && n < VEH_MAX - 12 && place(s, p)) {
        h.car = cars.spawn(s.kind, p, s.yaw);
        if (h.car >= 0) {
          h.gen = cars.v[h.car].gen;
          n++;
        }
      }
    }
  }
};
static Lots lots;
