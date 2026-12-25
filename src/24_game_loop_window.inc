// ============================================================================
//  24. GAME LOOP + WINDOW
// ============================================================================

struct Game {
  enum Mode { TITLE, PLAY, REPLAY, PAUSE } mode = TITLE;
  Input in;
  double acc = 0;
  Snap prev, cur, shown;
  float liveTime = 0;
  int variant = 0;
  Moment clip;
  float hour0 = 0, rain0 = 0, wet0 = 0, fog0 = 0;
  bool again = false;  // the weather to come back to; again: the same moment is shown once more
  // show is called between the stages with the share of the work that is done, so that the window can say something meanwhile.
  void init(const std::function<void(float)> &show = [](float) {}) {
    platformInit();
#ifdef _WIN32
    if (!winLoadGL()) {
      fatalError("OpenGL 4.1 functions could not be loaded:\n%s", winGL.missing.c_str());
      exit(1);
    }
#endif
    ink.init();
    R.makeNoise();
    show(.1f);
    R.init(show);
    ui.init();
    show(.55f);
    W.init(show);
    chart.init();
    Kit().puddles();
    {
      Mesh m;
      MB b(&m);
      buildBoard(b, Kit::tBoard);
      life.boardMesh.upload(m);
    }
    W.stream({-33, 0, -1}, {0, 0, 0}, true);
    show(.75f);
    cars.init();
    show(.85f);
    bikeArt.init();
    helmetArt.init();
    show(.9f);
    life.init();
    traffic.init();
    police.init();
    missions.init();
    show(.95f);
    snd.prepare();
    sk8.respawn({-33, 0, -1}, 0);
    sk8.fade = 1;
    sk8.animate();
    for (int i = 0; i < 4; i++) tick(false);
    prev = cur;
    cam.snapTo(cur);
  }
  // One small thing of every kind in daylight, at night and in the rain, drawn behind the loading picture: the graphics driver finishes a shader when something
  // is first drawn with it, and nobody should meet that pause in the street.
  void warm(GLuint fb, int pw, int ph, float scale, const std::function<void(float)> &show = [](float) {}) {
    const Env sky = gEnv;
    const Puddle at = R.pud.empty() ? Puddle{-33, 0, 1, 1} : R.pud[0];
    View v;
    v.eye = {at.x - 5, 1.6f, at.z};
    v.at = {at.x, 1.4f, at.z};
    static const Mat mat[FM_N] = {M_METAL, M_ASPHALT, M_BRICK, M_SHOPWIN, M_SIGN, M_PANE};
    GpuMesh one[FM_N];
    for (int k = 0; k < 2 * FM_N; k++) {
      const int f = k % FM_N;
      Mesh m;
      MB b(&m);
      b.st = S(0x808080, mat[f]);
      b.quad({at.x, .3f, at.z - 1}, {at.x, .3f, at.z + 1}, {at.x, 2, at.z + 1}, {at.x, 2, at.z - 1});
      if (!one[f].vb) one[f].upload(m);
      show((k + 1.f) / (2 * FM_N));
      R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
      gEnv.hour = k < FM_N ? 16 : 21.5f;
      gEnv.rain = gEnv.wet = k < FM_N ? 0 : 1;
      R.insts.clear();
      R.lights.clear();
      R.statics.assign(1, &one[f]);
      R.glassy = R.statics;
      R.fades.assign(1, {&one[f], .25f + k % 4 * .25f, false});
      R.fades.push_back({&one[f], k % 4 * .25f, true});
      R.inst(&one[f], mat4());
      for (R.thin = 1; R.thin < 4; R.thin++) R.inst(&one[f], mat4());
      R.thin = 0;
      R.light(v.at, {1, 1, 1}, 30);
      R.parts.assign(3, PartV());
      R.dyn.upload(m, true);
      R.render(v, v.at, fb, pw, ph);
    }
    ui.begin(pw, ph);
    ui.rect(0, 0, 1, 1, {0, 0, 0, 1});
    ui.flush(fb, pw, ph);
    ink.begin(fb, pw, ph);
    ink.box(0, 0, 1, 1, 0, {0, 0, 0, 1});
    chart.render(Chart::Eye(), 9);
    for (auto &q : one) q.free();
    R.statics.clear();
    R.glassy.clear();
    R.fades.clear();
    R.insts.clear();
    R.parts.clear();
    gEnv = sky;
    for (auto &c : R.cs) c = Renderer::Casc();
    R.roofAt = {1e9f, 0, 0};
    R.lastEye = {1e9f, 0, 0};
    for (bool &q : R.tqOn) q = false;
    R.gpuMs = 0;
    R.calm = 0;
    R.scale = 1;
    R.lite = false;  // as if nothing had happened
  }
  // A number that is none spreads to everything it touches. A car or a passer-by who has caught one is gone; the player is put back where he was well a moment
  // ago.
  static bool fine(vec3 p) { return fabsf(p.x) + fabsf(p.y) + fabsf(p.z) < 2e4f; }  // false for NaN as well
  void sane() {
    static vec3 well{-33, 0, -1};
    static int n = 0;
    bool lost = false;
    for (auto &c : cars.v)
      if (c.on && !(fine(c.p) && fine(c.v) && fine(c.w) && fabsf(c.q.x) + fabsf(c.q.y) + fabsf(c.q.z) + fabsf(c.q.w) < 9)) {
        lost |= hero.veh == c.id;
        cars.remove(c.id);
      }
    for (auto &q : life.npc)
      if (q.on && !(fine(q.p) && fine(q.v))) q.on = false;
    if (lost || !(fine(hero.p) && fine(hero.v) && fabsf(hero.yaw) < 1e4f) ||
        (hero.mode == PM_BOARD && !(fine(sk8.pos) && fine(sk8.vel) && fabsf(sk8.yaw) < 1e4f))) {
      player.toFoot(Player::freeNear(well, well.y + 1), 0);
      player.board = true;
    } else if (++n % 60 == 0 && hero.mode != PM_RAGDOLL)
      well = hero.p;
  }
  // Cars that were the traffic's, a job's, a lot's or a police unit's and are nobody's now. The traffic takes them away once they are out of sight; else every
  // one would stand about for ever in the place of another, and after hours of play the streets are empty.
  void nobodys() {
    static uint32_t had[VEH_MAX];
    static int n = 0;
    if (++n % 120) return;
    for (auto &c : cars.v) {
      if (!c.on) continue;
      if (traffic.slot[c.id]) had[c.id] = c.gen;
      if (traffic.slot[c.id] || c.id == hero.veh || c.id == player.target) continue;
      bool own = missions.gift.i == c.id && missions.gift.gen == c.gen;
      auto is = [&](int car, uint32_t gen) { own |= car == c.id && gen == c.gen; };
      for (auto &q : police.u)
        if (q.on) is(q.car, q.gen);
      for (auto &q : missions.car) is(q.i, q.gen);
      for (auto &q : lots.held) is(q.car, q.gen);
      if (own) {
        had[c.id] = c.gen;
        continue;
      }
      if (had[c.id] != c.gen) continue;
      c.mission = false;
      if (c.driver == DR_PLAYER) c.driver = DR_NONE;
      if (c.driver > DR_PLAYER) {
        c.driver = DR_CIVIL;
        if (traffic.adopt(c.id, true)) continue;
        c.in = VehCtl();
        c.in.brk = 1;
      }
      for (auto &q : traffic.stray) is(q.car, q.gen);
      if (!own) traffic.stray.push_back({c.id, c.gen, gTime});
    }
  }
  // One 120 Hz step of the whole world.
  void tick(bool control) {
    Input none;
    const Input &k = control && !missions.keys(in) ? in : none;
    static double clock = 0;
    if ((float)clock != gTime) clock = gTime;
    clock += DT;
    gTime = (float)clock;
    gEnv.hour = fmodf(gEnv.hour + gEnv.rate * DT / 60, 24.f);
    gEvents.flip();
    gDash.blips.clear();
    hero.look = norm(hero.mode == PM_BOARD ? yawDir(cam.yaw) : yawDir(mcam.yaw) + vec3{0, -sinf(mcam.pitch), 0});
    stuntStep(DT);
    player.step(k, DT);
    if (hero.mode == PM_BOARD) {
      sk8.step(k);
      hero.p = sk8.pos;
      hero.v = sk8.vel;
      hero.yaw = sk8.yaw;
      if (sk8.towCan >= 0)
        gDash.hint("[E] Grab the bumper", .25f);
      else if (sk8.tow >= 0 && sk8.towT < 4)
        gDash.hint("[A] [D] Swing, [SPACE] jump, [E] let go", .25f);
    }
    vec3 home = hero.p;
    if (mode == TITLE) hero.p = front.focus;  // on the title the city lives where the camera flies
    traffic.step(DT, hero.p);
    lots.step(hero.p);
    police.step(DT);
    cars.step(DT);
    int h = life.step(DT, hero.p, hero.v, hero.mode == PM_BOARD && sk8.st == SK_BAIL);
    if (h >= 0 && hero.mode == PM_BOARD) {
      sk8.bump(flat(life.npc[h].p - sk8.pos));
    }
    if (mode == TITLE)
      hero.p = home;
    else
      front.tally.step(DT);
    missions.step(DT);
    nobodys();
    sane();
    prev = cur;
    cur = Snap();
    cur.t = gTime;
    cur.hour = gEnv.hour;
    if (hero.mode == PM_BOARD) sk8.write(cur);
    player.write(cur);
    cars.write(cur);
    life.write(cur);
    police.write(cur);
    recd.push(cur);
    fx.step(cur, DT);
  }
  // Hands the audio thread everything that can be heard from the camera at this moment (45h_ears).
  void mix() {
    const bool rp = mode == REPLAY && replay.on, brd = shown.mode == PM_BOARD;
    const vec3 eye = rp ? replay.eye : brd ? cam.eye : mcam.oldEye;
    ears.title = mode == TITLE;
    ears.hear(shown, eye,
              rp    ? replay.at - eye
              : brd ? yawDir(cam.yaw)
                    : mcam.oldAt - eye,
              rp, mode == PAUSE, rp && replay.cur < replay.shots.size() ? replay.shots[replay.cur].speed : 1, [](int i) { return life.npc[i].look.fem; });
  }
  float wantRep = 0;
  void startReplay() {
    if (mode != REPLAY && hero.mode == PM_BOARD && sk8.st != SK_GROUND && sk8.st != SK_BAIL) return;
    if (mode != REPLAY) {
      const Moment *b = moments.best();
      again = b && b->id == clip.id;
      clip = b ? *b : moments.ride();
    } else
      again = true;
    if (clip.beat.empty() && !clip.trick) return;
    variant = again ? variant + 1 : (int)replay.started + 1;
    W.hold = true;
    W.stream(recd.head(clip.trick ? clip.rec.t0 : clip.beat[0].t).pos, {0, 0, 0}, true);  // the place may have been left behind
    if (!replay.start(clip, variant)) {
      if (mode == REPLAY) endReplay();
      W.hold = false;
      return;
    }
    if (mode != REPLAY) {
      liveTime = gTime;
      hour0 = gEnv.hour;
      rain0 = gEnv.rain;
      wet0 = gEnv.wet;
      fog0 = gEnv.fog;
    }
    mode = REPLAY;
    snd.play(SX_TAPE, .8f);
  }
  void endReplay() {
    replay.on = false;
    mode = PLAY;
    W.hold = false;
    gTime = liveTime;
    gEnv.hour = hour0;
    gEnv.rain = rain0;
    gEnv.wet = wet0;
    gEnv.fog = fog0;
    for (auto &q : R.rip) q.w = 0;
    fx.step(cur, 1e-4f);
    snd.play(SX_TAPE, .5f, 0, 1.2f);
    acc = 0;
    hud.t = 0;
  }
  // Keys that act on the game itself. Returns false when nothing below should see this frame's presses.
  void menu(float dt) {
    auto pressed = [&](Key k) {
      bool h = in.hit[k];
      in.hit[k] = false;
      return h;
    };  // consumed here, so a frame without a sim tick cannot toggle twice
    front.apply(dt);
    if (mode == TITLE || mode == PAUSE) {
      if (front.steer(in, dt) == Front::RESUME) {
        if (mode == TITLE) {
          front.leave();
          acc = DT;
        }
        mode = PLAY;
      }
      memset(in.hit, 0, sizeof in.hit);
      return;
    }  // the title, the pause menu and the big map
    const bool stunt = in.down[K_OLLIE] || (hero.mode == PM_BOARD ? sk8.st != SK_GROUND || sk8.charging
                                                                  : hero.mode == PM_BIKE && hero.veh >= 0 && gBikes[hero.veh].mode != BM_ROLL);
    if (mode == PLAY && in.hit[K_METHOD] && !stunt && !hero.dead && !hero.busted) {
      in.hit[K_METHOD] = false;
      mode = PAUSE;
      front.openMap(true);
      return;
    }  // M is a grab in the air and the map everywhere else
    if (pressed(K_MUSIC)) snd.button();
    if (pressed(K_HELP)) hud.help = !hud.help;
    pressed(K_FULL);
    bool cam_ = pressed(K_CAM), pause = pressed(K_PAUSE), rep = pressed(K_REPLAY);
    if (mode == REPLAY) {
      if (pause || in.hit[K_OLLIE] || in.hit[K_OK] || in.hit[K_ENTER]) {
        endReplay();
        in.down[K_OLLIE] = false;
        memset(in.hit, 0, sizeof in.hit);
      } else if (cam_ || rep)
        startReplay();
    } else if (pause && mode == PLAY) {
      mode = PAUSE;
      front.openPause();
    } else if (mode == PLAY && rep) {
      startReplay();
      if (mode != REPLAY) wantRep = 1.8f;
    } else if (cam_ && mode == PLAY) {
      cam.mode = (cam.mode + 1) % 3;
      mcam.mode = (mcam.mode + 1) % 3;
    }
    if (mode == PLAY && wantRep > 0) {
      wantRep -= dt;
      if (hero.mode != PM_BOARD || (sk8.st == SK_GROUND && sk8.landT > .35f)) {
        wantRep = 0;
        startReplay();
      }
    }  // Z in the air is kept until the landing
  }
  // Advances the replay or the world by dt and returns the camera for this frame. The test harness calls this too.
  View advance(float dt, bool fixed = false) {
    View v;
    bool was = mode == REPLAY;
    menu(dt);
    if (mode == REPLAY) {
      float sdt = 0;
      if (!replay.step(dt, sdt))
        endReplay();
      else {
        shown = replay.snap;
        gTime = shown.t;
        gEnv.hour = shown.hour;
        const auto &x = recd.extra((long)replay.t);
        gEnv.rain = x.rain;
        gEnv.wet = x.wet;
        gEnv.fog = x.fog;
        W.stream(shown.pos, {0, 0, 0});
        fx.step(shown, sdt);
        v = replay.view();
      }
    }
    if (mode != REPLAY) {
      if (mode == PLAY) {
        float g = Front::gainOf(front.gain);
        mcam.look(in.mx * g, in.my * (front.invert ? -g : g));
      }
      if (mode != PAUSE && !was) acc += dt;
      int n = 0;
      while (acc >= DT * .999 && n < 8) {
        tick(mode == PLAY);
        acc -= DT;
        n++;
        memset(in.hit, 0, sizeof in.hit);
      }
      if (n == 8 || fixed) acc = 0;
      mixSnap(shown, prev, cur, fixed ? 1.f : (float)(acc / DT));
      if (!front.shake) shown.shake = sk8.shake = 0;
      float cd = mode == PAUSE ? 0 : dt;
      if (shown.mode == PM_BOARD) {
        v = cam.update(shown, sk8, cd, mode == TITLE);
        mcam.yaw = cam.yaw;
        mcam.init = true;
      } else {
        v = mcam.update(shown, cd);
        cam.yaw = mcam.yaw;
      }
      if (mode == TITLE) v = front.fly(dt);
      if (mode == PLAY) {
        missions.film(v);
        saves.step(dt);
      }
    }
    if (!(fine(v.eye) && fine(v.at) && fabsf(v.fov) < 4)) {
      cam = ChaseCam();
      mcam = ModeCam();
      cam.snapTo(cur);
      mcam.yaw = cam.yaw;
      v = View();
      v.at = hero.p + vec3{0, 1.2f, 0};
      v.eye = v.at + vec3{-3, 1, 0};
    }
    if (mode == REPLAY || mode == PAUSE) memset(in.hit, 0, sizeof in.hit);
    in.any = false;
    in.mx = in.my = 0;
    if (mode != REPLAY) W.stream(mode == TITLE ? front.focus : hero.p, hero.v);
    return v;
  }
  void frame(float dt, GLuint fb, int pw, int ph, float scale) {
    dt = std::min(dt, .05f);
    View v = advance(dt);
    mix();
    draw(v, dt, fb, pw, ph, scale);
  }
  void draw(const View &v, float dt, GLuint fb, int pw, int ph, float scale) {
    R.resize(std::max(64, (int)(pw * scale)), std::max(64, (int)(ph * scale)));
    R.insts.clear();
    R.lights.clear();
    W.draw(v.eye, norm(v.at - v.eye));
    lanternLights(v.eye);
    static Mesh m;
    m.clear();
    MB b(&m);
    const Snap &s = shown;
    Kit::westLive(b, v.eye);
    player.draw(b, s, v);
    if ((s.flags & SNF_BOARD) && (s.mode == PM_BOARD || (len(s.boardP - v.eye) > .62f && len(v.eye - s.sk.j[J_HEAD]) > .42f)))
      R.inst(&life.boardMesh, mTrans(s.boardP) * mQuat(s.boardQ));
    life.draw(b, s, v);
    police.draw(b, s, v);
    drawRiders(b, s, v);
    cars.draw(s, v);
    traffic.drawSignals(b, v.eye);
    harbor.draw(b, v);
    missions.draw(b, s, v);
    R.dyn.upload(m, true);
    fx.emitQuads(v);
    R.render(v, s.pos + vec3{0, .8f, 0}, fb, pw, ph);
    front.paint(mode == PLAY, mode == REPLAY, s, v, dt, fb, pw, ph);
  }
};
static Game game;

// ---- what the window needs besides Cocoa, kept apart so that it can be tried without one ----
// Everything that can be held down: key codes 0-127, then shift, control and the two mouse buttons, then gamepad sources.
enum {
  SRC_SHIFT = 128,
  SRC_CTRL,
  SRC_LEFT,
  SRC_RIGHT,
  SRC_PAD_A,
  SRC_PAD_B,
  SRC_PAD_X,
  SRC_PAD_Y,
  SRC_PAD_LB,
  SRC_PAD_RB,
  SRC_PAD_LT,
  SRC_PAD_RT,
  SRC_PAD_BACK,
  SRC_PAD_START,
  SRC_PAD_LS,
  SRC_PAD_RS,
  SRC_PAD_LU,
  SRC_PAD_LD,
  SRC_PAD_LL,
  SRC_PAD_LR,
  SRC_PAD_DU,
  SRC_PAD_DD,
  SRC_PAD_DL,
  SRC_PAD_DR,
  SRC_N
};
static int padKey(int src) {
  switch (src) {
    case SRC_PAD_A: return K_OLLIE;
    case SRC_PAD_B: return K_ACT;
    case SRC_PAD_X: return K_KICK;
    case SRC_PAD_Y: return K_ENTER;
    case SRC_PAD_LB: return K_BOARD;
    case SRC_PAD_RB: return K_REPLAY;
    case SRC_PAD_LT: return K_MANUAL;
    case SRC_PAD_RT: return K_UP;
    case SRC_PAD_BACK: return K_METHOD;
    case SRC_PAD_START: return K_PAUSE;
    case SRC_PAD_LS: return K_RESET;
    case SRC_PAD_RS: return K_CAM;
    case SRC_PAD_LU:
    case SRC_PAD_DU: return K_UP;
    case SRC_PAD_LD:
    case SRC_PAD_DD: return K_DOWN;
    case SRC_PAD_LL:
    case SRC_PAD_DL: return K_LEFT;
    case SRC_PAD_LR:
    case SRC_PAD_DR: return K_RIGHT;
    default: return -1;
  }
}
#ifdef _WIN32
enum WinSrc {
  WS_UP, WS_DOWN, WS_LEFT, WS_RIGHT, WS_OLLIE, WS_KICK, WS_HEEL, WS_SHOVE, WS_TRE, WS_HARD, WS_IMP, WS_INDY, WS_METHOD,
  WS_REPLAY, WS_CAM, WS_RESET, WS_MUSIC, WS_PAUSE, WS_HELP, WS_ENTER, WS_BOARD, WS_HORN, WS_ACT, WS_Q, WS_X, WS_V, WS_T,
  WS_1, WS_2, WS_3, WS_4, WS_5, WS_OK, WS_OK2, WS_END
};
static int mapKey(int src) {
  static const int k[] = {K_UP, K_DOWN, K_LEFT, K_RIGHT, K_OLLIE, K_KICK, K_HEEL, K_SHOVE, K_TRE, K_HARD, K_IMP, K_INDY,
                          K_METHOD, K_REPLAY, K_CAM, K_RESET, K_MUSIC, K_PAUSE, K_HELP, K_ENTER, K_BOARD, K_HORN, K_ACT, K_Q,
                          K_X, K_V, K_T, K_1, K_2, K_3, K_4, K_5, K_OK, K_OK};
  if (src >= 0 && src < (int)(sizeof k / sizeof k[0])) return k[src];
  if (src == SRC_SHIFT) return K_MANUAL;
  if (src == SRC_CTRL || src == SRC_LEFT) return K_FIRE;
  if (src == SRC_RIGHT) return K_AIM;
  return padKey(src);
}
#else
static int mapKey(int code) {
  static const std::pair<int, int> k[] = {
      {13, K_UP},         {126, K_UP},        {1, K_DOWN},       {125, K_DOWN}, {0, K_LEFT},   {123, K_LEFT}, {2, K_RIGHT},  {124, K_RIGHT},
      {49, K_OLLIE},      {38, K_KICK},       {40, K_HEEL},      {37, K_SHOVE}, {32, K_TRE},   {34, K_HARD},  {31, K_IMP},   {45, K_INDY},
      {46, K_METHOD},     {6, K_REPLAY},      {8, K_CAM},        {15, K_RESET}, {11, K_MUSIC}, {35, K_PAUSE}, {53, K_PAUSE}, {48, K_HELP},
      {3, K_ENTER},       {5, K_BOARD},       {4, K_HORN},       {14, K_ACT},   {12, K_Q},     {7, K_X},      {9, K_V},      {17, K_T},
      {18, K_1},          {19, K_2},          {20, K_3},         {21, K_4},     {23, K_5},     {36, K_OK},    {76, K_OK},    {SRC_SHIFT, K_MANUAL},
      {SRC_CTRL, K_FIRE}, {SRC_LEFT, K_FIRE}, {SRC_RIGHT, K_AIM}};
  for (auto &q : k)
    if (q.first == code) return q.second;
  return padKey(code);
}
#endif
struct Held {
  bool on[SRC_N] = {};
  // An action stays down as long as one of its sources is: letting go of the mouse does not stop the fire that CTRL holds.
  void set(int src, bool d, Input &in) {
    if (src < 0 || src >= SRC_N || on[src] == d) return;
    on[src] = d;
    const int k = mapKey(src);
    if (d) in.any = true;
    if (k < 0) return;
    bool any = false;
    for (int i = 0; i < SRC_N && !any; i++) any = on[i] && mapKey(i) == k;
    if (any && !in.down[k]) in.hit[k] = true;
    in.down[k] = any;
  }
  void none(Input &in) {
    memset(on, 0, sizeof on);
    memset(in.down, 0, sizeof in.down);
    memset(in.hit, 0, sizeof in.hit);
    in.mx = in.my = 0;
  }
};
// Normalised gamepad snapshot, filled by XInput on Windows or GameController on macOS.
struct PadState {
  bool a = false, b = false, x = false, y = false, lb = false, rb = false, back = false, start = false, ls = false, rs = false;
  bool du = false, dd = false, dl = false, dr = false;
  float lx = 0, ly = 0, rx = 0, ry = 0, lt = 0, rt = 0;
};
static float padDead(float v, float d = .20f) {
  const float a = fabsf(v);
  if (a <= d) return 0;
  return (v < 0 ? -1.f : 1.f) * (a - d) / (1 - d);
}
// Feeds a gamepad through the same Held/Input path as the keyboard; the right stick adds look deltas while playing.
static void applyPad(const PadState &p, Held &held, Input &in, float dt, bool play) {
  const float dz = .35f;
  auto set = [&](int src, bool on) { held.set(src, on, in); };
  set(SRC_PAD_A, p.a);
  set(SRC_PAD_B, p.b);
  set(SRC_PAD_X, p.x);
  set(SRC_PAD_Y, p.y);
  set(SRC_PAD_LB, p.lb);
  set(SRC_PAD_RB, p.rb);
  set(SRC_PAD_LT, p.lt > .3f);
  set(SRC_PAD_RT, p.rt > .3f);
  set(SRC_PAD_BACK, p.back);
  set(SRC_PAD_START, p.start);
  set(SRC_PAD_LS, p.ls);
  set(SRC_PAD_RS, p.rs);
  set(SRC_PAD_DU, p.du);
  set(SRC_PAD_DD, p.dd);
  set(SRC_PAD_DL, p.dl);
  set(SRC_PAD_DR, p.dr);
  set(SRC_PAD_LU, p.ly > dz);
  set(SRC_PAD_LD, p.ly < -dz);
  set(SRC_PAD_LL, p.lx < -dz);
  set(SRC_PAD_LR, p.lx > dz);
  if (play) {
    in.mx += padDead(p.rx) * 700.f * dt;
    in.my += padDead(p.ry) * 430.f * dt;
  }
}
// The time between two pictures as the game should see it, and how often to show one. The clock is read at odd moments, but pictures appear on the beat of the
// screen, so a step close to a whole number of beats becomes one; what was cut off is paid back little by little, so the game never runs fast or slow. A screen
// with more than 90 beats a second gets a picture on every beat only while the work fits with room to spare: an even 60 looks better than a 120 that stumbles.
struct Pacer {
  double hz = 60, last = 0, owe = 0, flip = 0, off = 0, due = 0;
  int each = 1, good = 0, bad = 0, rest = 0, slip = 0;
  bool loose = false;
  void screen(double h) {
    if (!(h >= 24 && h <= 500)) h = 60;
    if (fabs(h - hz) < .5) return;
    hz = h;
    each = h > 90 ? 2 : 1;
    good = bad = rest = 0;
    owe = 0;
  }
  float step(double t) {
    double dt = last > 0 ? std::max(0., t - last) : 1 / hz;
    last = t;
    if (dt > .05) {
      owe = 0;
      return .05f;
    }
    const double P = 1 / hz, n = std::max(1., floor(dt / P + .5));
    off += (fabs(dt - n * P) / P - off) * .03;
    if (off > .22) return (float)dt;  // off: how far from the beat it usually is; a machine that keeps no beat gets the plain time
    owe += dt - n * P;
    if (fabs(owe) > 2 * P) {
      owe -= dt - n * P;
      return (float)dt;
    }
    const double fix = clampf((float)(owe * .05), (float)(-.05 * P), (float)(.05 * P));
    owe -= fix;
    return (float)(n * P + fix);
  }
  // ms: what the slower of processor and graphics needed for the picture.
  void cost(float ms) {
    if (hz <= 90) return;
    if (rest > 0) rest--;
    const double P = 1000 / hz;
    if (each == 1) {
      bad = ms > .95 * P ? bad + 3 : std::max(0, bad - 1);
      if (bad > 60) {
        each = 2;
        bad = good = 0;
        rest = 1800;
      }
    } else {
      good = ms < .7 * P ? good + 1 : 0;
      if (good > 120 && rest <= 0) {
        each = 1;
        good = bad = 0;
      }
    }
  }
  // Seconds to hold a finished picture back so that it goes out on the right beat. Whether handing it over waits for the screen differs from system to system:
  // if it does, flip tells where the beat is, and if not, an even distance to the last one has to do; the hair less lets a delay that crept in wear off.
  double wait(double t) {
    double e = (each > 1 || loose) && flip > 0 ? std::max(flip + (each - .45) / hz, due + (each - .002) / hz) : t;
    if (e < t || e - t > .1) e = t;
    due = e;
    return e - t;
  }
  // The picture was handed over from a to b. For a window that nobody sees, and on some systems always, the program is not held up then: it would draw hundreds
  // a second and empty the battery. Half a second of that and the clock keeps the beat, until the screen does again.
  void shown(double a, double b) {
    if (loose) {
      slip = b - a > .0015 ? slip + 1 : 0;
      if (slip > 10) {
        loose = false;
        slip = 0;
      }
    } else {
      slip = b - flip < .7 / hz ? slip + 1 : std::max(0, slip - 1);
      if (slip > 30) {
        loose = true;
        slip = 0;
      }
    }
    flip = b;
  }
};

#if defined(__APPLE__) && !defined(GAME_TEST)
// ---- Cocoa, spoken through the Objective-C runtime --------------------------
template <class Ret, class... A>
static Ret msg(id o, const char *s, A... a) {
  return ((Ret(*)(id, SEL, A...))objc_msgSend)(o, sel_registerName(s), a...);
}
static id cls(const char *n) { return (id)objc_getClass(n); }
static id nsstr(const char *s) { return msg<id>(cls("NSString"), "stringWithUTF8String:", s); }
static bool can(id o, const char *s) { return o && msg<signed char>(o, "respondsToSelector:", sel_registerName(s)); }
static CGRect msgRect(id o, const char *s) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL))objc_msgSend_stret)(&r, o, sel_registerName(s));
  return r;
#else
  return msg<CGRect>(o, s);
#endif
}
static CGRect toBacking(id v, CGRect a) {
#if defined(__x86_64__)
  CGRect r;
  ((void (*)(CGRect *, id, SEL, CGRect))objc_msgSend_stret)(&r, v, sel_registerName("convertRectToBacking:"), a);
  return r;
#else
  return msg<CGRect>(v, "convertRectToBacking:", a);
#endif
}
// What a program in a folder of its own keeps in a file: its name for the menu bar and the Dock, and that it is a game.
__attribute__((used, section("__TEXT,__info_plist"))) static const char INFO[] =
    R"(<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleName</key><string>Crosstown '02</string><key>CFBundleDisplayName</key><string>Crosstown '02</string><key>LSApplicationCategoryType</key><string>public.app-category.games</string><key>NSHighResolutionCapable</key><true/></dict></plist>)";
static double now() {
  static mach_timebase_info_data_t tb;
  if (!tb.denom) mach_timebase_info(&tb);
  return (double)mach_absolute_time() * tb.numer / tb.denom * 1e-9;
}
// GameController is loaded on first use so keyboard-only players keep the same framework set.
static bool macReadPad(PadState &out) {
  static bool tried = false;
  static id controllerClass = nullptr;
  if (!tried) {
    tried = true;
    if (dlopen("/System/Library/Frameworks/GameController.framework/GameController", RTLD_LAZY | RTLD_LOCAL))
      controllerClass = cls("GCController");
  }
  if (!controllerClass || !can(controllerClass, "controllers")) return false;
  id list = msg<id>(controllerClass, "controllers");
  if (!list || msg<unsigned long>(list, "count") == 0) return false;
  id controller = msg<id>(list, "objectAtIndex:", (unsigned long)0);
  if (!controller || !can(controller, "extendedGamepad")) return false;
  id gp = msg<id>(controller, "extendedGamepad");
  if (!gp) return false;
  auto axis = [&](id pad, const char *name) {
    if (!pad || !can(pad, name)) return 0.f;
    id a = msg<id>(pad, name);
    return a ? clampf(msg<float>(a, "value"), -1.f, 1.f) : 0.f;
  };
  id ls = can(gp, "leftThumbstick") ? msg<id>(gp, "leftThumbstick") : nullptr;
  out.lx = axis(ls, "xAxis");
  out.ly = axis(ls, "yAxis");
  id rs = can(gp, "rightThumbstick") ? msg<id>(gp, "rightThumbstick") : nullptr;
  out.rx = axis(rs, "xAxis");
  out.ry = axis(rs, "yAxis");
  id dp = can(gp, "dpad") ? msg<id>(gp, "dpad") : nullptr;
  const float dx = axis(dp, "xAxis"), dy = axis(dp, "yAxis");
  out.dl = dx < -.5f;
  out.dr = dx > .5f;
  out.dd = dy < -.5f;
  out.du = dy > .5f;
  auto value = [&](const char *name) {
    if (!can(gp, name)) return 0.f;
    id b = msg<id>(gp, name);
    return b ? clampf(msg<float>(b, "value"), 0.f, 1.f) : 0.f;
  };
  auto down = [&](const char *name) { return value(name) > .5f; };
  out.a = down("buttonA");
  out.b = down("buttonB");
  out.x = down("buttonX");
  out.y = down("buttonY");
  out.lb = down("leftShoulder");
  out.rb = down("rightShoulder");
  out.lt = value("leftTrigger");
  out.rt = value("rightTrigger");
  out.start = down("buttonMenu");
  out.back = down("buttonOptions");
  out.ls = down("leftThumbstickButton");
  out.rs = down("rightThumbstickButton");
  return true;
}

struct Window {
  id app = nullptr, win = nullptr, view = nullptr, ctx = nullptr;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, turning = false;
  int pw = 1, ph = 1;
  float scale = 1;
  double hidden = 0, touched = 0;  // fresh: the picture's place on the screen has changed; busy: a picture is being made; turning: on the way to or from full
                                   // screen, when the system may take the keys away for a moment
  // Looking around with the mouse holds the pointer still and hides it. Both calls count, so each is made once.
  void grab(bool on) {
    if (on == grabbed) return;
    grabbed = on;
    CGAssociateMouseAndMouseCursorPosition(!on);
    if (on)
      CGDisplayHideCursor(kCGDirectMainDisplay);
    else
      CGDisplayShowCursor(kCGDirectMainDisplay);
  }
  bool full() const { return msg<unsigned long>(win, "styleMask") & (1UL << 14); }
  bool seen() const { return msg<unsigned long>(win, "occlusionState") & 2; }
  bool inside(CGPoint q, float edge) const {
    const CGSize b = msgRect(view, "bounds").size;
    return q.x >= edge && q.y >= edge && q.x < b.width - edge && q.y < b.height;
  }
  // The player has gone elsewhere: nothing stays pressed, the pointer is free and the street waits.
  void away() {
    held.none(game.in);
    front.press = false;
    if (turning) return;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }
  // The gas is W and CMD lies next to the handbrake: a shortcut that would end the game in the middle of it is asked for twice. The mouse, the Dock and a
  // logout are taken at their word.
  bool sure() {
    const id ev = msg<id>(app, "currentEvent");
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY) || !ev || msg<unsigned long>(ev, "type") != 10 ||
        now() - msg<double>(ev, "timestamp") > 1)
      return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }
  bool active() const { return msg<signed char>(app, "isActive"); }
  void come() {
    if (can(app, "activateIgnoringOtherApps:")) msg<void>(app, "activateIgnoringOtherApps:", (signed char)1);
  }
  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    grab(false);
    msg<void>(win, "orderOut:", (id) nullptr);
    snd.stop();
    W.shut();
  }  // may come from the end of main or from the menu, a logout, the Dock

  void open() {
    app = msg<id>(cls("NSApplication"), "sharedApplication");
    msg<signed char>(app, "setActivationPolicy:", (long)0);
    msg<void>(cls("NSWindow"), "setAllowsAutomaticWindowTabbing:", (signed char)0);
    menuBar();
    Class dc = objc_allocateClassPair(objc_getClass("NSObject"), "CrosstownDelegate", 0);
    auto add = [&](const char *s, IMP f, const char *t) { class_addMethod(dc, sel_registerName(s), f, t); };
    add("windowShouldClose:", (IMP)onClose, "c@:@");
    add("windowDidResignKey:", (IMP)onAway, "v@:@");
    add("applicationDidResignActive:", (IMP)onAway, "v@:@");
    for (const char *s : {"windowDidResize:", "windowDidMove:", "windowDidChangeScreen:", "windowDidChangeBackingProperties:", "windowDidEnterFullScreen:",
                          "windowDidExitFullScreen:", "windowDidFailToEnterFullScreen:", "windowDidFailToExitFullScreen:", "windowDidDeminiaturize:",
                          "applicationDidChangeScreenParameters:"})
      add(s, (IMP)onPlace, "v@:@");
    add("windowWillEnterFullScreen:", (IMP)onTurn, "v@:@");
    add("windowWillExitFullScreen:", (IMP)onTurn, "v@:@");
    add("applicationShouldTerminate:", (IMP)onTerminate, "Q@:@");
    add("applicationSupportsSecureRestorableState:", (IMP)onYes, "c@:@");
    objc_registerClassPair(dc);
    id del = msg<id>((id)dc, "new");
    msg<void>(app, "setDelegate:", del);
    id main = msg<id>(cls("NSScreen"), "mainScreen");
    CGRect scr = main ? msgRect(main, "visibleFrame") : CGRectMake(0, 0, 1280, 800);
    double w = std::min(1440.0, scr.size.width * .92), h = std::min(w * .5625, scr.size.height * .9);
    w = h / .5625;
    win = msg<id>(msg<id>(cls("NSWindow"), "alloc"), "initWithContentRect:styleMask:backing:defer:", CGRectMake(0, 0, w, h), (unsigned long)(1 | 2 | 4 | 8),
                  (unsigned long)2, (signed char)0);
    msg<void>(win, "setTitle:", nsstr("Crosstown '02"));
    msg<void>(win, "center");
    msg<void>(win, "setReleasedWhenClosed:", (signed char)0);
    msg<void>(win, "setCollectionBehavior:", (unsigned long)(1 << 7));
    msg<void>(win, "setAcceptsMouseMovedEvents:", (signed char)1);
    msg<void>(win, "setContentMinSize:", CGSizeMake(640, 360));
    msg<void>(win, "setColorSpace:", msg<id>(cls("NSColorSpace"), "sRGBColorSpace"));
    msg<void>(win, "setBackgroundColor:", msg<id>(cls("NSColor"), "blackColor"));
    msg<void>(win, "setDelegate:", del);
    const uint32_t attr[] = {99 /*profile*/, 0x4100 /*4.1 core*/, 73 /*accelerated*/, 5 /*double buffer*/, 8 /*colour*/, 24, 0};
    id pf = msg<id>(msg<id>(cls("NSOpenGLPixelFormat"), "alloc"), "initWithAttributes:", attr);
    if (!pf) {
      fprintf(stderr, "OpenGL 4.1 is not available on this Mac.\n");
      exit(1);
    }
    ctx = msg<id>(msg<id>(cls("NSOpenGLContext"), "alloc"), "initWithFormat:shareContext:", pf, (id) nullptr);
    view = msg<id>(win, "contentView");
    msg<void>(view, "setWantsBestResolutionOpenGLSurface:", (signed char)1);
    msg<void>(ctx, "setView:", view);
    msg<void>(ctx, "makeCurrentContext");
    int one = 1;
    msg<void>(ctx, "setValues:forParameter:", &one, (long)222 /*swap interval*/);
    msg<void>(app, "finishLaunching");
    msg<void>(win, "makeKeyAndOrderFront:", (id) nullptr);
    come();
    icon();
    labels();
  }
  // Keys are taken by their place, so W A S D lie under the same fingers on every keyboard. What is printed on them differs: the system is asked, and the
  // keycaps on the screen say Z Q S D in Paris. Letters the game has no type for stay as they are.
  static void labels(const void *layout = nullptr) {
    typedef CFTypeRef (*Current)();
    typedef CFTypeRef (*Property)(CFTypeRef, CFTypeRef);
    typedef OSStatus (*Translate)(const void *, uint16_t, uint16_t, uint32_t, uint32_t, uint32_t, uint32_t *, unsigned long, unsigned long *, UniChar *);
    static const Current current = (Current)dlsym(RTLD_DEFAULT, "TISCopyCurrentKeyboardLayoutInputSource");
    static const Property property = (Property)dlsym(RTLD_DEFAULT, "TISGetInputSourceProperty");
    static const Translate translate = (Translate)dlsym(RTLD_DEFAULT, "UCKeyTranslate");
    static const uint8_t CODE[] = {0, 11, 8, 2, 14, 3, 5, 4, 34, 38, 40, 37, 46, 45, 31, 35, 12, 15, 1, 17, 32, 9, 13, 7, 16, 6};
    if (!current || !property || !translate) return;
    const CFTypeRef src = layout ? nullptr : current();
    if (src)
      if (const CFTypeRef d = property(src, CFSTR("TISPropertyUnicodeKeyLayoutData"))) layout = CFDataGetBytePtr((CFDataRef)d);
    for (int i = 0; i < 26; i++) {
      uint32_t dead = 0;
      unsigned long n = 0;
      UniChar c[4] = {};
      ink.label[i] = (char)('A' + i);
      if (layout && !translate(layout, CODE[i], 3, 0, 40, 1, &dead, 4, &n, c) && n == 1 && c[0] > 32 && c[0] < 127) ink.label[i] = (char)toupper(c[0]);
    }
    if (src) CFRelease(src);
  }
  // The picture in the Dock: a night tile with the checker roundel, STOP spray, the '02 marker and a checker strip.
  void icon() {
    const int N = 512;
    const float H = (float)N;
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    CGContextRef g = CGBitmapContextCreate(nullptr, N, N, 8, N * 4, cs, kCGImageAlphaPremultipliedLast);
    CGColorSpaceRelease(cs);
    if (!g) return;
    Paint p{g, (float)N, (float)N};
    auto rr = [&](float x, float y, float w, float h, float rad, unsigned c, float a = 1) {
      CGPathRef path = CGPathCreateWithRoundedRect(CGRectMake(x, y, w, h), rad, rad, nullptr);
      if (path) {
        p.col(rgb(c), a);
        CGContextAddPath(g, path);
        CGContextFillPath(g);
        CGPathRelease(path);
      }
    };
    CGContextSaveGState(g);
    CGContextSetShadow(g, CGSizeMake(0, -5), 10);
    rr(16, 16, 480, 480, 108, 0x0f0d13);
    CGContextRestoreGState(g);
    rr(16, 16, 480, 480, 108, 0x0f0d13);
    {
      CGPathRef edge = CGPathCreateWithRoundedRect(CGRectMake(18, 18, 476, 476), 106, 106, nullptr);
      if (edge) {
        p.col(rgb(0x3c362c));
        CGContextSetLineWidth(g, 4);
        CGContextAddPath(g, edge);
        CGContextStrokePath(g);
        CGPathRelease(edge);
      }
    }
    CGContextSaveGState(g);
    CGPathRef tile = CGPathCreateWithRoundedRect(CGRectMake(16, 16, 480, 480), 108, 108, nullptr);
    if (tile) {
      CGContextAddPath(g, tile);
      CGContextClip(g);
      CGPathRelease(tile);
    }
    {  // red STOP spray behind the marker, same sequence as the Windows icon
      uint32_t seed = 5;
      auto next = [&] { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float)(seed & 0xffffff) / 16777216.f; };
      const float cx = 350, cy = H - 392, R = 150;
      for (int i = 0; i < 900; i++) {
        const float ang = next() * 6.2831853f, rad = powf(next(), .55f) * R;
        const float x = cx + cosf(ang) * rad, y = cy + sinf(ang) * rad * .9f;
        const float edge = 1.f - std::min(1.f, rad / R);
        const float al = (.18f + .72f * edge) * next() * 85.f * 1.1f / 255.f;
        const float dr = .8f * next() + .4f;
        p.disc(0xe5361f, x, y, dr, dr, al);
      }
    }
    const float cx = 256, cy = H - 212, R = 154;
    p.disc(0x0f0d13, cx, cy, R);
    p.disc(0xf7f0de, cx, cy, R * .94f);
    {
      const float rad = R * .885f, cell = R * .25f, x0 = cx - rad, y0 = cy - rad;
      const int n = (int)ceilf(2 * rad / cell);
      CGContextSaveGState(g);
      CGPathRef disc = CGPathCreateWithRoundedRect(CGRectMake(cx - rad, cy - rad, 2 * rad, 2 * rad), rad, rad, nullptr);
      if (disc) {
        CGContextAddPath(g, disc);
        CGContextClip(g);
        CGPathRelease(disc);
      }
      for (int iy = 0; iy < n; iy++)
        for (int ix = 0; ix < n; ix++)
          p.fill((ix + iy) % 2 == 0 ? 0xfbb51c : 0x0f0d13, x0 + ix * cell, y0 + iy * cell, cell + .05f, cell + .05f);
      CGContextRestoreGState(g);
    }
    p.disc(0xfbb51c, cx, cy, R * .53f);
    p.disc(0x0f0d13, cx, cy, R * .47f);
    static const float bars[4][2] = {{.235f, .60f}, {.075f, .52f}, {-.085f, .44f}, {-.245f, .36f}};
    for (auto &bar : bars) {
      const float w = R * bar[1], h = R * .095f;
      rr(cx - w * .5f, cy - R * bar[0] - h * .5f, w, h, R * .024f, 0xfbb51c);
    }
    p.text("'02", F_MARK, 172, 302, H - 386, 0xffffff, 1e9f, 0, 0x0f0d13, 9.46f, .096f);
    {  // checker strip along the bottom
      const float x0 = 70, y0 = 29, w = 372, cell = 20;
      CGContextSaveGState(g);
      CGPathRef strip = CGPathCreateWithRoundedRect(CGRectMake(x0, y0, w, cell * 2), 6, 6, nullptr);
      if (strip) {
        CGContextAddPath(g, strip);
        CGContextClip(g);
        CGPathRelease(strip);
      }
      const int n = (int)ceilf(w / cell);
      for (int r = 0; r < 2; r++)
        for (int i = 0; i < n; i++) {
          const float x = x0 + i * cell, cw = std::min(cell, x0 + w - x);
          p.fill((i + r) % 2 == 0 ? 0xfbb51c : 0x0f0d13, x, y0 + r * cell, cw + .05f, cell + .05f);
        }
      CGContextRestoreGState(g);
    }
    CGContextRestoreGState(g);
    CGImageRef im = CGBitmapContextCreateImage(g);
    id ns = msg<id>(msg<id>(cls("NSImage"), "alloc"), "initWithCGImage:size:", im, CGSizeMake(N, N));
    msg<void>(app, "setApplicationIconImage:", ns);
    msg<void>(ns, "release");
    CGImageRelease(im);
    CGContextRelease(g);
  }
  void menuBar() {
    id bar = msg<id>(cls("NSMenu"), "new");
    auto entry = [&](id m, const char *t, const char *act, const char *key, unsigned long mods) {
      id i = msg<id>(msg<id>(cls("NSMenuItem"), "alloc"), "initWithTitle:action:keyEquivalent:", nsstr(t), act ? sel_registerName(act) : (SEL) nullptr,
                     nsstr(key));
      msg<void>(i, "setKeyEquivalentModifierMask:", mods);
      msg<void>(m, "addItem:", i);
      return i;
    };
    auto column = [&](const char *t) {
      id m = msg<id>(msg<id>(cls("NSMenu"), "alloc"), "initWithTitle:", nsstr(t));
      msg<void>(entry(bar, t, nullptr, "", 0), "setSubmenu:", m);
      return m;
    };
    const unsigned long CMD = 1UL << 20, OPT = 1UL << 19;
    auto line = [](id m) { msg<void>(m, "addItem:", msg<id>(cls("NSMenuItem"), "separatorItem")); };
    id m = column("Crosstown '02");
    entry(m, "Hide Crosstown '02", "hide:", "h", CMD);
    entry(m, "Hide Others", "hideOtherApplications:", "h", CMD | OPT);
    entry(m, "Show All", "unhideAllApplications:", "", 0);
    line(m);
    entry(m, "Quit Crosstown '02", "terminate:", "q", CMD);
    m = column("Window");
    entry(m, "Minimize", "performMiniaturize:", "m", CMD);
    entry(m, "Zoom", "performZoom:", "", 0);
    entry(m, "Enter Full Screen", "toggleFullScreen:", "f", CMD);
    line(m);
    entry(m, "Close", "performClose:", "w", CMD);
    msg<void>(app, "setMainMenu:", bar);
  }
  // Hands everything that has happened since the last picture to the game or to the system.
  void pump() {
    const id mode = nsstr("kCFRunLoopDefaultMode");
    while (id ev = msg<id>(app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0UL, (id) nullptr, mode, (signed char)1))
      if (!event(ev)) msg<void>(app, "sendEvent:", ev);
  }
  // One event; true when nobody else needs to see it. Types: 1-4 buttons down and up, left and right, 5 6 7 pointer moves, 10 11 key down and up, 12 shift and
  // its friends, 22 wheel.
  bool event(id ev) {
    const unsigned long ty = msg<unsigned long>(ev, "type"), mods = msg<unsigned long>(ev, "modifierFlags");
    const bool cmd = mods & (1UL << 20);
    touched = now();
    if (!ready) return ty == 10 && !cmd;
    Input &in = game.in;
    if (ty == 10) {
      const int c = msg<unsigned short>(ev, "keyCode");
      const bool again = msg<signed char>(ev, "isARepeat") || (c < SRC_SHIFT && held.on[c]);
      if (cmd && !again) return false;
      if (!again && c < SRC_SHIFT) held.set(c, true, in);
      return true;
    }  // kept from the system, which would beep. A key that is held when CMD goes down is no shortcut
    if (ty == 11) {
      if (const int c = msg<unsigned short>(ev, "keyCode"); c < SRC_SHIFT) held.set(c, false, in);
      return !cmd;
    }
    if (ty == 12) {
      held.set(SRC_SHIFT, mods & (1UL << 17), in);
      held.set(SRC_CTRL, mods & (1UL << 18), in);
      return false;
    }
    const bool move = ty == 5 || ty == 6 || ty == 7 || ty == 27;
    if (!move && ty != 22 && !(ty >= 1 && ty <= 4)) return false;
    if (ty == 2) held.set(SRC_LEFT, false, in);
    if (ty == 4) held.set(SRC_RIGHT, false, in);
    if (move && grabbed) {
      in.mx += (float)msg<double>(ev, "deltaX");
      in.my += (float)msg<double>(ev, "deltaY");
      return false;
    }
    if (msg<id>(ev, "window") != win || !msg<signed char>(app, "isActive")) return false;
    const CGPoint q = msg<CGPoint>(ev, "locationInWindow");
    const CGSize b = msgRect(view, "bounds").size;  // a click that only brings the window back does nothing else
    if (game.mode == Game::TITLE || game.mode == Game::PAUSE) {
      if (ty == 22)
        front.wheel += (float)msg<double>(ev, "deltaY");
      else
        front.point((float)(q.x / b.width), (float)(1 - q.y / b.height));
      if (ty == 1) front.press = inside(q, 0);
      if (ty == 2) {
        front.click = front.press;
        front.press = false;
      }
      return false;
    }  // the menus and the map follow the pointer
    if (ty == 1 && !grabbed) {
      if (game.mode == Game::PLAY && inside(q, full() ? 0 : 6)) grab(true);
    } else if (ty == 1)
      held.set(SRC_LEFT, true, in);
    if (ty == 3 && grabbed) held.set(SRC_RIGHT, true, in);
    return ty <= 4 && grabbed;  // the first click only takes hold of the mouse; the rim is for changing the window's size
  }
  // Follows the size of the window, the sharpness of its screen and the screen's beat.
  void place() {
    const CGRect b = toBacking(view, msgRect(view, "bounds"));
    const int w = std::max(1, (int)b.size.width), h = std::max(1, (int)b.size.height);
    if (!fresh && w == pw && h == ph) return;
    fresh = false;
    pw = w;
    ph = h;
    msg<void>(ctx, "update");
    scale = std::min(1.f, 1700.f / pw);
    id s = msg<id>(win, "screen");
    double hz = 0;
    if (can(s, "maximumFramesPerSecond")) hz = (double)msg<long>(s, "maximumFramesPerSecond");
    if (s && hz < 24) {
      id n = msg<id>(msg<id>(s, "deviceDescription"), "objectForKey:", nsstr("NSScreenNumber"));
      if (CGDisplayModeRef m = n ? CGDisplayCopyDisplayMode(msg<unsigned int>(n, "unsignedIntValue")) : nullptr) {
        hz = CGDisplayModeGetRefreshRate(m);
        CGDisplayModeRelease(m);
      }
    }
    pace.screen(hz);
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
  }
  void show() {
    double t = now();
    const double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = now(); t < due) usleep((useconds_t)((due - t) * 1e6));
      t = now();
    }
    msg<void>(ctx, "flushBuffer");
    pace.shown(t, now());
  }  // the graphics chip gets its work before the wait, so that the picture is finished when its turn comes
  void picture() {
    if (busy) return;
    busy = true;
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    const double t0 = now();
    const float dt = pace.step(t0);
    place();
    PadState pad;
    const bool here_ = active();
    if (here_) macReadPad(pad);
    applyPad(pad, held, game.in, dt, here_ && game.mode == Game::PLAY);
    game.frame(dt, 0, pw, ph, scale * R.scale);
    pace.cost(std::max((float)(now() - t0) * 1000, R.gpuMs));
    show();
    msg<void>(fp, "drain");
    busy = false;
  }
  void loading(float k) {
    id fp = msg<id>(cls("NSAutoreleasePool"), "new");
    pump();
    static bool on = false;
    if (!on && !(on = active())) come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    msg<void>(ctx, "flushBuffer");
    msg<void>(fp, "drain");
    if (quit) {
      leave();
      exit(0);
    }
  }
  void run() {
    open();
    saves.open(Saves::folder());
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    CFRunLoopTimerRef tick = CFRunLoopTimerCreate(nullptr, 0, 1 / 60., 0, 0, [](CFRunLoopTimerRef, void *w) { ((Window *)w)->picture(); }, &timer);
    CFRunLoopAddTimer(
        CFRunLoopGetMain(), tick,
        CFSTR("NSEventTrackingRunLoopMode"));  // while the window is being resized or a menu is open the system does not come back to the loop below
    while (!quit && !front.quit) {
      id fp = msg<id>(cls("NSAutoreleasePool"), "new");
      pump();
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        if (active() && inside(msg<CGPoint>(win, "mouseLocationOutsideOfEventStream"), 0)) grab(true);
      }
      if (menus != m0) labels();  // back in the street the mouse looks around again
      const bool here = active(), see = seen();
      ears.away = !here || (hidden > 0 && now() - hidden > 1);
      if (!here) away();
      R.dozing = !see || !here ||
                 (game.mode == Game::PAUSE &&
                  now() - touched >
                      15);  // in the background and behind a locked screen there is no sound, and a menu that nobody touches needs no sixty pictures a second
      if (see) {
        hidden = 0;
        if (R.dozing) usleep(40000);
        picture();
      } else {
        const double t = now();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        usleep(50000);
        static int n = 0;
        if (++n % 10 == 0) picture();
      }  // nobody can see the window: two pictures a second keep the title in step
      msg<void>(fp, "drain");
    }
    CFRunLoopTimerInvalidate(tick);
    CFRelease(tick);
    leave();
  }
  CFRunLoopTimerContext timer = {0, this, nullptr, nullptr, nullptr};
  static signed char onClose(id, SEL, id);
  static void onAway(id, SEL, id);
  static void onPlace(id, SEL, id);
  static void onTurn(id, SEL, id);
  static unsigned long onTerminate(id, SEL, id);
  static signed char onYes(id, SEL, id) { return 1; }
};
static Window window;
signed char Window::onClose(id, SEL, id) {
  window.quit |= window.sure();
  return 0;
}
void Window::onAway(id, SEL what, id) {
  if (strstr(sel_getName(what), "application")) window.turning = false;
  window.away();
}
void Window::onPlace(id, SEL what, id) {
  window.fresh = true;
  if (strstr(sel_getName(what), "FullScreen")) window.turning = false;
}
void Window::onTurn(id, SEL, id) { window.turning = true; }
unsigned long Window::onTerminate(id, SEL, id) {
  if (!window.sure()) return 0;
  window.leave();
  return 1;
}

int main() {
  id pool = msg<id>(cls("NSAutoreleasePool"), "new");
  window.run();
  msg<void>(pool, "drain");
  return 0;
}
#endif

#if defined(_WIN32) && !defined(GAME_TEST)
// ---- Win32, WGL, scan-code input and the frame clock -------------------------
struct WinKeyDef {
  WORD scan;
  bool ext;
  int src;
};
static const WinKeyDef kWIN_KEYS[] = {
    {0x01, false, WS_PAUSE}, {0x02, false, WS_1},     {0x03, false, WS_2},     {0x04, false, WS_3},     {0x05, false, WS_4},
    {0x06, false, WS_5},     {0x0F, false, WS_HELP},  {0x10, false, WS_Q},     {0x11, false, WS_UP},    {0x12, false, WS_ACT},
    {0x13, false, WS_RESET}, {0x14, false, WS_T},     {0x16, false, WS_TRE},   {0x17, false, WS_HARD},  {0x18, false, WS_IMP},
    {0x19, false, WS_PAUSE}, {0x1C, false, WS_OK},    {0x1C, true, WS_OK2},    {0x1D, false, SRC_CTRL}, {0x1E, false, WS_LEFT},
    {0x1F, false, WS_DOWN},  {0x20, false, WS_RIGHT}, {0x21, false, WS_ENTER}, {0x22, false, WS_BOARD}, {0x23, false, WS_HORN},
    {0x24, false, WS_KICK},  {0x25, false, WS_HEEL},  {0x26, false, WS_SHOVE}, {0x2A, false, SRC_SHIFT},{0x2C, false, WS_REPLAY},
    {0x2D, false, WS_X},     {0x2E, false, WS_CAM},   {0x2F, false, WS_V},     {0x30, false, WS_MUSIC}, {0x31, false, WS_INDY},
    {0x32, false, WS_METHOD},{0x36, false, SRC_SHIFT},{0x39, false, WS_OLLIE}, {0x48, true, WS_UP},     {0x4B, true, WS_LEFT},
    {0x4D, true, WS_RIGHT},  {0x50, true, WS_DOWN},
};
static int winSourceFor(WORD scan, bool ext, UINT vk) {
  for (const auto &k : kWIN_KEYS)
    if (k.scan == scan && k.ext == ext) return k.src;
  if (vk == VK_LSHIFT || vk == VK_RSHIFT || vk == VK_SHIFT) return SRC_SHIFT;
  if (vk == VK_LCONTROL || vk == VK_RCONTROL || vk == VK_CONTROL) return SRC_CTRL;
  return -1;
}

static double winRefreshHz(HWND hwnd, HDC hdc) {
  double hz = 0;
  HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  MONITORINFOEXW mi = {};
  mi.cbSize = sizeof mi;
  if (GetMonitorInfoW(mon, &mi)) {
    DEVMODEW dm = {};
    dm.dmSize = sizeof dm;
    if (EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) hz = dm.dmDisplayFrequency;
  }
  if (hz < 24 || hz > 500) {
    DEVMODEW dm = {};
    dm.dmSize = sizeof dm;
    if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &dm) && dm.dmDisplayFrequency > 1) hz = dm.dmDisplayFrequency;
  }
  if ((hz < 24 || hz > 500) && hdc) {
    int r = GetDeviceCaps(hdc, VREFRESH);
    if (r >= 24 && r <= 500) hz = r;
  }
  if (hz < 24 || hz > 500) hz = 60;
  return hz;
}

static LRESULT CALLBACK winProc(HWND, UINT, WPARAM, LPARAM);

// The application icon: a night tile with the checker roundel, red spray and the '02 marker. Painted once at start-up so the
// window, taskbar and embedded .ico all share one design; the .ico and .rc are the only build-time resources.
struct WinIconRng {
  uint32_t s = 5;
  float next() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (float)(s & 0xffffff) / 16777216.f;
  }
};
static void winIconRR(float x, float y, float w, float h, float r, Gdiplus::GraphicsPath &p) {
  r = std::min(r, std::min(w, h) * .5f);
  if (r <= .01f) {
    p.AddRectangle(Gdiplus::RectF(x, y, w, h));
    return;
  }
  const float d = r * 2;
  p.AddArc(x, y, d, d, 180, 90);
  p.AddArc(x + w - d, y, d, d, 270, 90);
  p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
  p.AddArc(x, y + h - d, d, d, 90, 90);
  p.CloseFigure();
}
static void winIconFillRR(Gdiplus::Graphics &g, float x, float y, float w, float h, float r, const Gdiplus::Color &c) {
  Gdiplus::GraphicsPath p;
  winIconRR(x, y, w, h, r, p);
  Gdiplus::SolidBrush b(c);
  g.FillPath(&b, &p);
}
static void winIconStrokeRR(Gdiplus::Graphics &g, float x, float y, float w, float h, float r, const Gdiplus::Color &c, float lw) {
  Gdiplus::GraphicsPath p;
  winIconRR(x, y, w, h, r, p);
  Gdiplus::Pen pen(c, lw);
  g.DrawPath(&pen, &p);
}
static std::vector<uint8_t> winIconMaster() {
  const int M = 1024;
  const float k = M / 512.f;
  std::vector<uint8_t> out;
  Gdiplus::Bitmap bmp(M, M, PixelFormat32bppPARGB);
  if (bmp.GetLastStatus() != Gdiplus::Ok) return out;
  {
    Gdiplus::Graphics g(&bmp);
    if (g.GetLastStatus() != Gdiplus::Ok) return out;
    g.SetPageUnit(Gdiplus::UnitPixel);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);
    g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAlias);
    g.Clear(Gdiplus::Color(0, 0, 0, 0));
    g.ScaleTransform(k, k);
    const Gdiplus::Color NIGHT(255, 0x0f, 0x0d, 0x13), PAPER(255, 0xf7, 0xf0, 0xde), CAB(255, 0xfb, 0xb5, 0x1c),
        STOP(255, 0xe5, 0x36, 0x1f), RIM(255, 0x3c, 0x36, 0x2c), WHITE(255, 0xff, 0xff, 0xff);
    for (int e = 8; e >= 1; e--) winIconFillRR(g, 16 - e, 20 - e, 480 + 2 * e, 480 + 2 * e, 108 + e, Gdiplus::Color(14, 0, 0, 0));
    winIconFillRR(g, 16, 16, 480, 480, 108, NIGHT);
    winIconStrokeRR(g, 16, 16, 480, 480, 108, RIM, 4);
    {
      Gdiplus::GraphicsState st = g.Save();
      Gdiplus::GraphicsPath tile;
      winIconRR(16, 16, 480, 480, 108, tile);
      g.SetClip(&tile, Gdiplus::CombineModeIntersect);
      {
        WinIconRng rng;
        const float cx = 350, cy = 392, R = 150;
        for (int i = 0; i < 900; i++) {
          const float a = rng.next() * TAU, rr = powf(rng.next(), .55f) * R;
          const float x = cx + cosf(a) * rr, y = cy + sinf(a) * rr * .9f;
          const float edge = 1.f - std::min(1.f, rr / R);
          const int al = (int)((0.18f + 0.72f * edge) * rng.next() * 85.f * 1.1f + .5f);
          const float r = .8f * rng.next() + .4f;
          Gdiplus::SolidBrush b(Gdiplus::Color((BYTE)std::min(255, al), 0xe5, 0x36, 0x1f));
          g.FillEllipse(&b, x - r, y - r, 2 * r, 2 * r);
        }
      }
      const float cx = 256, cy = 212, R = 154;
      {
        Gdiplus::SolidBrush b(NIGHT);
        g.FillEllipse(&b, cx - R, cy - R, 2 * R, 2 * R);
      }
      {
        Gdiplus::SolidBrush b(PAPER);
        const float pr = R * .94f;
        g.FillEllipse(&b, cx - pr, cy - pr, 2 * pr, 2 * pr);
      }
      {
        const float rr = R * .885f, cell = R * .25f;
        const float x0 = cx - rr, y0 = cy - rr;
        const int n = (int)ceilf(2 * rr / cell);
        Gdiplus::GraphicsState cst = g.Save();
        Gdiplus::GraphicsPath disc;
        disc.AddEllipse(cx - rr, cy - rr, 2 * rr, 2 * rr);
        g.SetClip(&disc, Gdiplus::CombineModeIntersect);
        for (int iy = 0; iy < n; iy++)
          for (int ix = 0; ix < n; ix++) {
            Gdiplus::SolidBrush b((ix + iy) % 2 == 0 ? CAB : NIGHT);
            g.FillRectangle(&b, x0 + ix * cell, y0 + iy * cell, cell + .05f, cell + .05f);
          }
        g.Restore(cst);
      }
      {
        Gdiplus::SolidBrush b(CAB);
        const float r1 = R * .53f, r2 = R * .47f;
        g.FillEllipse(&b, cx - r1, cy - r1, 2 * r1, 2 * r1);
        Gdiplus::SolidBrush n(NIGHT);
        g.FillEllipse(&n, cx - r2, cy - r2, 2 * r2, 2 * r2);
      }
      static const float bars[4][2] = {{.235f, .60f}, {.075f, .52f}, {-.085f, .44f}, {-.245f, .36f}};
      for (auto &bar : bars) {
        const float w = R * bar[1], h = R * .095f, bx = cx - w * .5f, by = cy + R * bar[0] - h * .5f, br = R * .024f;
        winIconFillRR(g, bx, by, w, h, br, CAB);
      }
      {
        Gdiplus::FontFamily *fam = nullptr;
        bool bold = false;
        for (const wchar_t *nm : {L"Segoe Print", L"Ink Free", L"Segoe Script", L"Comic Sans MS", L"Arial"}) {
          Gdiplus::FontFamily *f = new Gdiplus::FontFamily(nm);
          if (f->GetLastStatus() != Gdiplus::Ok) {
            delete f;
            continue;
          }
          if (f->IsStyleAvailable(Gdiplus::FontStyleBold) || f->IsStyleAvailable(Gdiplus::FontStyleRegular)) {
            fam = f;
            bold = f->IsStyleAvailable(Gdiplus::FontStyleBold);
            break;
          }
          delete f;
        }
        if (fam) {
          Gdiplus::GraphicsPath tp;
          const wchar_t txt[] = L"'02";
          tp.AddString(txt, 3, fam, bold ? Gdiplus::FontStyleBold : Gdiplus::FontStyleRegular, 172.f, Gdiplus::PointF(0, 0),
                       Gdiplus::StringFormat::GenericTypographic());
          Gdiplus::RectF b;
          tp.GetBounds(&b);
          const float bcx = b.X + b.Width * .5f, bcy = b.Y + b.Height * .5f;
          const float ang = -5.5f * PI / 180.f, co = cosf(ang), si = sinf(ang), tx = 302, ty = 386;
          const float dx = tx - co * bcx + si * bcy, dy = ty - si * bcx - co * bcy;
          Gdiplus::Matrix m(co, si, -si, co, dx, dy);
          tp.Transform(&m);
          Gdiplus::Pen outline(NIGHT, 9.46f);
          outline.SetLineJoin(Gdiplus::LineJoinRound);
          outline.SetStartCap(Gdiplus::LineCapRound);
          outline.SetEndCap(Gdiplus::LineCapRound);
          g.DrawPath(&outline, &tp);
          Gdiplus::SolidBrush wb(WHITE);
          g.FillPath(&wb, &tp);
          delete fam;
        }
      }
      {
        const float x0 = 70, y0 = 443, w = 372, cell = 20;
        Gdiplus::GraphicsState sst = g.Save();
        Gdiplus::GraphicsPath edge;
        winIconRR(x0, y0, w, cell * 2, 6, edge);
        g.SetClip(&edge, Gdiplus::CombineModeIntersect);
        for (int r = 0; r < 2; r++)
          for (int i = 0; i * cell < w; i++) {
            const float x = x0 + i * cell, cw = std::min(cell, x0 + w - x);
            Gdiplus::SolidBrush b((i + r) % 2 == 0 ? CAB : NIGHT);
            g.FillRectangle(&b, x, y0 + r * cell, cw + .05f, cell + .05f);
          }
        g.Restore(sst);
      }
      g.Restore(st);
    }
    g.Flush(Gdiplus::FlushIntentionSync);
  }
  Gdiplus::BitmapData bd = {};
  Gdiplus::Rect rc(0, 0, M, M);
  if (bmp.LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppPARGB, &bd) != Gdiplus::Ok) return out;
  out.resize((size_t)M * M * 4);
  for (int y = 0; y < M; y++) memcpy(&out[(size_t)y * M * 4], (const uint8_t *)bd.Scan0 + (ptrdiff_t)y * bd.Stride, (size_t)M * 4);
  bmp.UnlockBits(&bd);
  return out;
}
static std::vector<uint8_t> winIconResample(const std::vector<uint8_t> &src, int sw, int sh, int dw, int dh) {
  auto weights = [](int si, int sn, int dn) {
    std::vector<std::pair<int, float>> v;
    const float sc = (float)sn / dn, a = si * sc, b = (si + 1) * sc;
    for (int k = (int)floorf(a); k < (int)ceilf(b) && k < sn; k++) {
      if (k < 0) continue;
      const float ov = std::min(b, (float)(k + 1)) - std::max(a, (float)k);
      if (ov > 0) v.push_back({k, ov / sc});
    }
    return v;
  };
  std::vector<std::vector<std::pair<int, float>>> wx(dw), wy(dh);
  for (int x = 0; x < dw; x++) wx[x] = weights(x, sw, dw);
  for (int y = 0; y < dh; y++) wy[y] = weights(y, sh, dh);
  std::vector<float> tmp((size_t)dw * sh * 4, 0.f);
  for (int y = 0; y < sh; y++)
    for (int x = 0; x < dw; x++) {
      float acc[4] = {0, 0, 0, 0};
      for (auto &q : wx[x]) {
        const uint8_t *p = &src[((size_t)y * sw + q.first) * 4];
        for (int c = 0; c < 4; c++) acc[c] += p[c] * q.second;
      }
      float *o = &tmp[((size_t)y * dw + x) * 4];
      for (int c = 0; c < 4; c++) o[c] = acc[c];
    }
  std::vector<uint8_t> dst((size_t)dw * dh * 4, 0);
  for (int y = 0; y < dh; y++)
    for (int x = 0; x < dw; x++) {
      float acc[4] = {0, 0, 0, 0};
      for (auto &q : wy[y]) {
        const float *p = &tmp[((size_t)q.first * dw + x) * 4];
        for (int c = 0; c < 4; c++) acc[c] += p[c] * q.second;
      }
      uint8_t *o = &dst[((size_t)y * dw + x) * 4];
      for (int c = 0; c < 4; c++) o[c] = (uint8_t)std::max(0.f, std::min(255.f, acc[c] + .5f));
    }
  return dst;
}
static HICON winIconHicon(const std::vector<uint8_t> &master, int n) {
  if (master.empty() || n < 1) return nullptr;
  const auto px = winIconResample(master, 1024, 1024, n, n);
  Gdiplus::Bitmap bmp(n, n, n * 4, PixelFormat32bppPARGB, (BYTE *)px.data());
  if (bmp.GetLastStatus() != Gdiplus::Ok) return nullptr;
  HICON ic = nullptr;
  return bmp.GetHICON(&ic) == Gdiplus::Ok ? ic : nullptr;
}

struct WinXPadGamepad {
  WORD buttons;
  BYTE leftTrigger, rightTrigger;
  SHORT thumbLX, thumbLY, thumbRX, thumbRY;
};
struct WinXPadState {
  DWORD packet;
  WinXPadGamepad pad;
};
typedef DWORD(WINAPI *WinXInputGetState)(DWORD, WinXPadState *);
// XInput is loaded dynamically so the executable keeps its existing Windows system imports and still runs without a controller.
static bool winReadPad(PadState &out) {
  static bool tried = false;
  static WinXInputGetState fn = nullptr;
  if (!tried) {
    tried = true;
    static const char *dlls[] = {"xinput1_4.dll", "xinput1_3.dll", "xinput9_1_0.dll"};
    for (const char *dll : dlls) {
      HMODULE h = LoadLibraryA(dll);
      if (!h) continue;
      fn = (WinXInputGetState)GetProcAddress(h, "XInputGetState");
      if (fn) break;
    }
  }
  if (!fn) return false;
  WinXPadState s = {};
  bool found = false;
  for (DWORD i = 0; i < 4 && !found; i++) found = fn(i, &s) == 0;
  if (!found) return false;
  const WORD b = s.pad.buttons;
  out.a = (b & 0x1000) != 0;
  out.b = (b & 0x2000) != 0;
  out.x = (b & 0x4000) != 0;
  out.y = (b & 0x8000) != 0;
  out.lb = (b & 0x0100) != 0;
  out.rb = (b & 0x0200) != 0;
  out.back = (b & 0x0020) != 0;
  out.start = (b & 0x0010) != 0;
  out.ls = (b & 0x0040) != 0;
  out.rs = (b & 0x0080) != 0;
  out.du = (b & 0x0001) != 0;
  out.dd = (b & 0x0002) != 0;
  out.dl = (b & 0x0004) != 0;
  out.dr = (b & 0x0008) != 0;
  out.lx = clampf(s.pad.thumbLX / 32768.f, -1.f, 1.f);
  out.ly = clampf(s.pad.thumbLY / 32768.f, -1.f, 1.f);
  out.rx = clampf(s.pad.thumbRX / 32768.f, -1.f, 1.f);
  out.ry = clampf(s.pad.thumbRY / 32768.f, -1.f, 1.f);
  out.lt = s.pad.leftTrigger / 255.f;
  out.rt = s.pad.rightTrigger / 255.f;
  return true;
}

struct Window {
  HINSTANCE inst = nullptr;
  HICON iconBig = nullptr, iconSmall = nullptr;
  bool iconsOwned = false;
  HWND hwnd = nullptr, fswnd = nullptr;
  HDC hdc = nullptr, fsdc = nullptr;
  HGLRC hrc = nullptr;
  Held held;
  Pacer pace;
  bool quit = false, ready = false, fresh = true, grabbed = false, busy = false, menus = true, turning = false;
  bool fullscreen = false, skipMove = false;
  int pw = 1, ph = 1, centerX = 0, centerY = 0;
  float scale = 1;
  double hidden = 0, touched = 0;
  WINDOWPLACEMENT windowedPlace = {sizeof(WINDOWPLACEMENT)};
  LONG_PTR windowedStyle = 0;
  static constexpr UINT_PTR TIMER_RESIZE = 1;

  HWND activeWnd() const { return fullscreen && fswnd ? fswnd : hwnd; }
  HDC activeDC() const { return fullscreen && fsdc ? fsdc : hdc; }
  bool full() const { return fullscreen; }
  bool seen() const {
    HWND h = activeWnd();
    return h && IsWindowVisible(h) && !IsIconic(h);
  }
  bool active() const { return activeWnd() && GetForegroundWindow() == activeWnd(); }
  bool inside(int x, int y, float edge) const {
    RECT r;
    if (!GetClientRect(activeWnd(), &r)) return false;
    return x >= edge && y >= edge && x < r.right - edge && y < r.bottom - edge;
  }
  void come() {
    HWND h = activeWnd();
    if (!h) return;
    ShowWindow(h, SW_SHOW);
    SetForegroundWindow(h);
  }

  void labels() {
    HKL layout = GetKeyboardLayout(0);
    static const WORD scan[26] = {0x1E, 0x30, 0x2E, 0x20, 0x12, 0x21, 0x22, 0x23, 0x17, 0x24, 0x25, 0x26, 0x32,
                                  0x31, 0x18, 0x19, 0x10, 0x13, 0x1F, 0x14, 0x16, 0x2F, 0x11, 0x2D, 0x15, 0x2C};
    for (int i = 0; i < 26; i++) {
      char c = (char)('A' + i);
      UINT vk = MapVirtualKeyExW(scan[i], MAPVK_VSC_TO_VK_EX, layout);
      UINT ch = MapVirtualKeyExW(vk, MAPVK_VK_TO_CHAR, layout) & 0x7FFFu;
      if (ch >= 'a' && ch <= 'z') ch -= 32;
      if (ch >= 'A' && ch <= 'Z') c = (char)ch;
      ink.label[i] = c;
    }
  }

  void applyClip() {
    HWND h = activeWnd();
    if (!h || !grabbed) return;
    RECT cr;
    GetClientRect(h, &cr);
    POINT tl{0, 0}, br{cr.right, cr.bottom};
    ClientToScreen(h, &tl);
    ClientToScreen(h, &br);
    centerX = cr.right / 2;
    centerY = cr.bottom / 2;
    RECT clip{tl.x, tl.y, br.x, br.y};
    ClipCursor(&clip);
  }
  void grab(bool on) {
    HWND h = activeWnd();
    if (!h || on == grabbed) return;
    if (on) {
      grabbed = true;
      applyClip();
      POINT c{centerX, centerY};
      ClientToScreen(h, &c);
      skipMove = true;
      SetCursor(nullptr);
      ShowCursor(FALSE);
      SetCursorPos(c.x, c.y);
    } else {
      grabbed = false;
      skipMove = false;
      ClipCursor(nullptr);
      ShowCursor(TRUE);
      SetCursor(LoadCursorW(nullptr, IDC_ARROW));
    }
  }

  void away() {
    held.none(game.in);
    front.press = false;
    if (turning) return;
    grab(false);
    if (ready && game.mode == Game::PLAY) {
      game.mode = Game::PAUSE;
      front.openPause();
    }
  }

  bool sure() {
    if (!ready || (game.mode != Game::PLAY && game.mode != Game::REPLAY)) return true;
    if (game.mode == Game::REPLAY) game.endReplay();
    away();
    front.sel = (int)front.items().size() - 1;
    front.asked = true;
    return false;
  }

  void fitFullscreenWindow(HMONITOR mon) {
    if (!fswnd) return;
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(mon, &mi)) return;
    SetWindowPos(fswnd, nullptr, mi.rcMonitor.left, mi.rcMonitor.top, mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top, SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE);
  }

  void rawMouseTarget(HWND) {
    RAWINPUTDEVICE rid = {};
    rid.usUsagePage = 0x01;
    rid.usUsage = 0x02;
    rid.dwFlags = 0;
    rid.hwndTarget = nullptr;
    RegisterRawInputDevices(&rid, 1, sizeof rid);
  }

  void toggleFullscreen() {
    if (!hwnd || !fswnd) return;
    turning = true;
    if (!fullscreen) {
      windowedPlace.length = sizeof windowedPlace;
      GetWindowPlacement(hwnd, &windowedPlace);
      HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
      fitFullscreenWindow(mon);
      wglMakeCurrent(nullptr, nullptr);
      ShowWindow(hwnd, SW_HIDE);
      fullscreen = true;
      fresh = true;
      wglMakeCurrent(fsdc, hrc);
      ShowWindow(fswnd, SW_SHOW);
      rawMouseTarget(fswnd);
      SetForegroundWindow(fswnd);
    } else {
      wglMakeCurrent(nullptr, nullptr);
      ShowWindow(fswnd, SW_HIDE);
      fullscreen = false;
      fresh = true;
      wglMakeCurrent(hdc, hrc);
      ShowWindow(hwnd, SW_SHOW);
      rawMouseTarget(hwnd);
      SetWindowPlacement(hwnd, &windowedPlace);
      SetForegroundWindow(hwnd);
    }
    if (grabbed) {
      applyClip();
      HWND h = activeWnd();
      POINT c{centerX, centerY};
      ClientToScreen(h, &c);
      skipMove = true;
      SetCursorPos(c.x, c.y);
    }
    turning = false;
    InvalidateRect(activeWnd(), nullptr, FALSE);
  }

  void makeIcons() {
    platformInit();
    const auto master = winIconMaster();
    if (!master.empty()) {
      iconBig = winIconHicon(master, 256);
      iconSmall = winIconHicon(master, 32);
      iconsOwned = iconBig && iconSmall;
    }
    if (!iconsOwned) {
      if (iconBig) DestroyIcon(iconBig);
      if (iconSmall) DestroyIcon(iconSmall);
      iconBig = iconSmall = nullptr;
      iconBig = LoadIconW(inst, MAKEINTRESOURCEW(1));
      iconSmall = iconBig;
      if (!iconBig) iconBig = iconSmall = LoadIconW(nullptr, IDI_APPLICATION);
    }
  }

  void open() {
    if (inst == nullptr) inst = GetModuleHandleW(nullptr);
    if (!SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2)) SetProcessDPIAware();
    makeIcons();
    WNDCLASSW wc = {};
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = winProc;
    wc.hInstance = inst;
    wc.hIcon = iconBig;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"Crosstown02Window";
    if (!RegisterClassW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
      fatalError("Could not register the game window class.");
      exit(1);
    }
    RECT work{};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) {
      work = {0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    }
    double ww = std::min(1440.0, (work.right - work.left) * .92);
    double wh = std::min(ww * .5625, (work.bottom - work.top) * .9);
    ww = wh / .5625;
    RECT wr{0, 0, (LONG)ww, (LONG)wh};
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRectEx(&wr, style, FALSE, 0);
    int wx = work.left + ((work.right - work.left) - (wr.right - wr.left)) / 2;
    int wy = work.top + ((work.bottom - work.top) - (wr.bottom - wr.top)) / 2;
    hwnd = CreateWindowExW(0, L"Crosstown02Window", L"Crosstown '02", style, wx, wy, wr.right - wr.left, wr.bottom - wr.top,
                           nullptr, nullptr, inst, nullptr);
    if (!hwnd) {
      fatalError("Could not create the game window.");
      exit(1);
    }
    SendMessageW(hwnd, WM_SETICON, ICON_BIG, (LPARAM)iconBig);
    SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)iconSmall);
    std::string err;
    if (!winCreateGLContext(hwnd, hdc, hrc, err)) {
      fatalError("OpenGL 4.1 could not be initialized:\n%s", err.c_str());
      exit(1);
    }
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {};
    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoW(mon, &mi)) {
      fatalError("Could not query the monitor for fullscreen mode.");
      exit(1);
    }
    fswnd = CreateWindowExW(0, L"Crosstown02Window", L"Crosstown '02", WS_POPUP, mi.rcMonitor.left, mi.rcMonitor.top,
                            mi.rcMonitor.right - mi.rcMonitor.left, mi.rcMonitor.bottom - mi.rcMonitor.top, nullptr, nullptr, inst, nullptr);
    if (!fswnd) {
      fatalError("Could not create the fullscreen window.");
      exit(1);
    }
    SendMessageW(fswnd, WM_SETICON, ICON_BIG, (LPARAM)iconBig);
    SendMessageW(fswnd, WM_SETICON, ICON_SMALL, (LPARAM)iconSmall);
    fsdc = GetDC(fswnd);
    PIXELFORMATDESCRIPTOR fspfd = {};
    fspfd.nSize = sizeof fspfd;
    fspfd.nVersion = 1;
    fspfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    fspfd.iPixelType = PFD_TYPE_RGBA;
    fspfd.cColorBits = 32;
    fspfd.cDepthBits = 24;
    fspfd.cStencilBits = 8;
    int fspf = fsdc ? ChoosePixelFormat(fsdc, &fspfd) : 0;
    if (!fsdc || !fspf || !SetPixelFormat(fsdc, fspf, &fspfd)) {
      fatalError("Could not prepare the fullscreen OpenGL pixel format.");
      exit(1);
    }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);
    rawMouseTarget(hwnd);
    labels();
    touched = platformNow();
  }

  void place() {
    HWND h = activeWnd();
    if (!h || IsIconic(h)) return;
    RECT cr;
    if (!GetClientRect(h, &cr)) return;
    int w = cr.right - cr.left, ht = cr.bottom - cr.top;
    if (w < 1 || ht < 1) return;
    if (!fresh && w == pw && ht == ph) return;
    fresh = false;
    pw = w;
    ph = ht;
    scale = std::min(1.f, 1700.f / pw);
    double hz = winRefreshHz(h, activeDC());
    pace.screen(hz);
    R.budget = (float)std::min(13.5, 1000 / pace.hz * (pace.hz > 90 ? 1.62 : .82));
    if (grabbed) {
      applyClip();
      POINT c{centerX, centerY};
      ClientToScreen(h, &c);
      skipMove = true;
      SetCursorPos(c.x, c.y);
    }
  }

  void show() {
    double t = platformNow();
    double due = t + pace.wait(t);
    if (due > t) {
      glFlush();
      if (t = platformNow(); t < due) platformSleepUs((long long)((due - t) * 1e6));
      t = platformNow();
    }
    SwapBuffers(activeDC());
    pace.shown(t, platformNow());
  }

  void picture() {
    HWND h = activeWnd();
    if (busy || !h || !hrc || IsIconic(h)) return;
    busy = true;
    const double t0 = platformNow();
    const float dt = pace.step(t0);
    place();
    PadState pad;
    const bool here_ = active();
    if (here_) winReadPad(pad);
    applyPad(pad, held, game.in, dt, here_ && game.mode == Game::PLAY);
    game.frame(dt, 0, pw, ph, scale * R.scale);
    pace.cost(std::max((float)(platformNow() - t0) * 1000, R.gpuMs));
    show();
    busy = false;
  }

  void loading(float k) {
    pump();
    if (quit) {
      leave();
      exit(0);
    }
    static bool on = false;
    if (!on && !(on = active())) come();
    place();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    front.loading(k, 0, pw, ph);
    SwapBuffers(activeDC());
    if (quit) {
      leave();
      exit(0);
    }
  }

  void pump() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
      if (msg.message == WM_QUIT) {
        quit = true;
        break;
      }
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
  }

  void run() {
    open();
    saves.open(Saves::folder());
    game.init([this](float k) { loading(k); });
    game.warm(0, pw, ph, scale, [this](float k) { loading(.95f + .05f * k); });
    game.in = Input();
    held.none(game.in);
    ready = true;
    picture();
    snd.start();
    while (!quit && !front.quit) {
      pump();
      if (quit) break;
      const bool m0 = menus;
      menus = game.mode == Game::TITLE || game.mode == Game::PAUSE;
      if (menus)
        grab(false);
      else if (m0) {
        front.press = false;
        HWND h = activeWnd();
        POINT p;
        if (active() && GetCursorPos(&p) && ScreenToClient(h, &p) && inside(p.x, p.y, 0)) grab(true);
      }
      if (menus != m0) labels();
      const bool here = active(), see = seen();
      ears.away = !here || (hidden > 0 && platformNow() - hidden > 1);
      if (!here) away();
      R.dozing = !see || !here || (game.mode == Game::PAUSE && platformNow() - touched > 15);
      if (see) {
        hidden = 0;
        if (R.dozing) platformSleepUs(40000);
        picture();
      } else {
        const double t = platformNow();
        if (hidden == 0) hidden = t;
        if (t - hidden > 1) away();
        platformSleepUs(50000);
        static int n = 0;
        if (++n % 10 == 0) picture();
      }
    }
    leave();
  }

  void leave() {
    static bool done = false;
    if (done) return;
    done = true;
    saves.quit();
    grab(false);
    snd.stop();
    W.shut();
    if (hrc) {
      winDestroyGLContext(hwnd, hdc, hrc);
      hrc = nullptr;
      hdc = nullptr;
    }
    if (fsdc) {
      ReleaseDC(fswnd && IsWindow(fswnd) ? fswnd : nullptr, fsdc);
      fsdc = nullptr;
    }
    platformShutdown();
    if (hwnd && IsWindow(hwnd)) DestroyWindow(hwnd);
    if (fswnd && IsWindow(fswnd)) DestroyWindow(fswnd);
    hwnd = fswnd = nullptr;
    if (iconsOwned) {
      if (iconBig) DestroyIcon(iconBig);
      if (iconSmall) DestroyIcon(iconSmall);
      iconBig = iconSmall = nullptr;
      iconsOwned = false;
    }
  }

  bool handleKey(bool down, WPARAM wp, LPARAM lp, bool sys) {
    const UINT vk = (UINT)wp;
    if (vk == VK_F11) {
      if (down && !(lp & (1 << 30))) toggleFullscreen();
      return true;
    }
    if (sys && vk == VK_RETURN && (lp & (1 << 29))) {
      if (down && !(lp & (1 << 30))) toggleFullscreen();
      return true;
    }
    if (!ready) return false;
    const WORD scan = (WORD)((lp >> 16) & 0xFF);
    const bool ext = (lp & (1 << 24)) != 0;
    const int src = winSourceFor(scan, ext, vk);
    if (src < 0) return false;
    if (down) {
      if (src == SRC_CTRL && (GetKeyState(VK_RMENU) & 0x8000)) return true;
      held.set(src, true, game.in);
    } else
      held.set(src, false, game.in);
    return true;
  }

  LRESULT proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
      case WM_KEYDOWN:
      case WM_SYSKEYDOWN:
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
      case WM_MOUSEMOVE:
      case WM_MOUSEWHEEL:
      case WM_INPUT:
        touched = platformNow();
        break;
      default:
        break;
    }
    auto isMenu = [&] { return game.mode == Game::TITLE || game.mode == Game::PAUSE; };
    auto setMenuPoint = [&](int x, int y) {
      RECT r;
      if (GetClientRect(h, &r) && r.right > 0 && r.bottom > 0) front.point((float)x / r.right, (float)y / r.bottom);
    };
    switch (msg) {
      case WM_CLOSE:
        if (sure()) DestroyWindow(h);
        return 0;
      case WM_DESTROY:
        quit = true;
        PostQuitMessage(0);
        return 0;
      case WM_SIZE:
        fresh = true;
        if (wp == SIZE_MINIMIZED || turning) return 0;
        if (ready && !busy) picture();
        return 0;
      case WM_ERASEBKGND:
        return 1;
      case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(h, &ps);
        if (ready && !busy && !turning) picture();
        EndPaint(h, &ps);
        return 0;
      }
      case WM_ENTERSIZEMOVE:
        SetTimer(h, TIMER_RESIZE, 16, nullptr);
        return 0;
      case WM_EXITSIZEMOVE:
        KillTimer(h, TIMER_RESIZE);
        InvalidateRect(h, nullptr, FALSE);
        return 0;
      case WM_TIMER:
        if (wp == TIMER_RESIZE && ready && !busy && !turning) picture();
        return 0;
      case WM_GETMINMAXINFO: {
        auto *mm = reinterpret_cast<MINMAXINFO *>(lp);
        RECT r{0, 0, 640, 360};
        AdjustWindowRectEx(&r, (DWORD)GetWindowLongPtrW(h, GWL_STYLE), FALSE, (DWORD)GetWindowLongPtrW(h, GWL_EXSTYLE));
        mm->ptMinTrackSize.x = r.right - r.left;
        mm->ptMinTrackSize.y = r.bottom - r.top;
        return 0;
      }
      case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
          if (grabbed && !turning) grab(false);
        } else
          touched = platformNow();
        return 0;
      case WM_KILLFOCUS:
        if (grabbed && !turning) grab(false);
        return 0;
      case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
          if (grabbed)
            SetCursor(nullptr);
          else
            SetCursor(LoadCursorW(nullptr, IDC_ARROW));
          return TRUE;
        }
        return DefWindowProcW(h, msg, wp, lp);
      case WM_DISPLAYCHANGE:
        fresh = true;
        if (fullscreen && fswnd) fitFullscreenWindow(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST));
        return 0;
      case WM_INPUTLANGCHANGE:
        labels();
        return 0;
      case WM_SYSCHAR:
        if (wp == VK_RETURN && (lp & (1 << 29))) return 0;
        return DefWindowProcW(h, msg, wp, lp);
      case WM_SYSKEYDOWN:
        return handleKey(true, wp, lp, true) ? 0 : DefWindowProcW(h, msg, wp, lp);
      case WM_SYSKEYUP:
        return handleKey(false, wp, lp, true) ? 0 : DefWindowProcW(h, msg, wp, lp);
      case WM_KEYDOWN:
        return handleKey(true, wp, lp, false) ? 0 : DefWindowProcW(h, msg, wp, lp);
      case WM_KEYUP:
        return handleKey(false, wp, lp, false) ? 0 : DefWindowProcW(h, msg, wp, lp);
      case WM_INPUT: {
        if (grabbed) {
          RAWINPUT raw = {};
          UINT size = sizeof raw;
          if (GetRawInputData((HRAWINPUT)lp, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
              raw.header.dwType == RIM_TYPEMOUSE && !(raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE)) {
            const int dx = raw.data.mouse.lLastX, dy = raw.data.mouse.lLastY;
            if (dx || dy) {
              game.in.mx += (float)dx;
              game.in.my -= (float)dy;
            }
          }
        }
        return DefWindowProcW(h, msg, wp, lp);
      }
      case WM_MOUSEMOVE: {
        const int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        if (grabbed) return 0;
        if (isMenu()) setMenuPoint(x, y);
        return 0;
      }
      case WM_LBUTTONDOWN: {
        if (!ready) return 0;
        const int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        if (isMenu()) {
          setMenuPoint(x, y);
          front.press = inside(x, y, 0);
          return 0;
        }
        if (!grabbed) {
          if (game.mode == Game::PLAY && inside(x, y, full() ? 0 : 6)) grab(true);
          return 0;
        }
        held.set(SRC_LEFT, true, game.in);
        SetCapture(h);
        return 0;
      }
      case WM_LBUTTONUP: {
        const int x = (int)(short)LOWORD(lp), y = (int)(short)HIWORD(lp);
        if (held.on[SRC_LEFT]) held.set(SRC_LEFT, false, game.in);
        if (GetCapture() == h) ReleaseCapture();
        if (isMenu()) {
          setMenuPoint(x, y);
          front.click = front.press;
          front.press = false;
          return 0;
        }
        return 0;
      }
      case WM_RBUTTONDOWN:
        if (ready && grabbed) {
          held.set(SRC_RIGHT, true, game.in);
          SetCapture(h);
        }
        return 0;
      case WM_RBUTTONUP:
        if (held.on[SRC_RIGHT]) held.set(SRC_RIGHT, false, game.in);
        if (GetCapture() == h) ReleaseCapture();
        return 0;
      case WM_MOUSEWHEEL: {
        if (!isMenu()) return 0;
        POINT p;
        if (GetCursorPos(&p)) {
          ScreenToClient(h, &p);
          setMenuPoint(p.x, p.y);
        }
        front.wheel += (float)GET_WHEEL_DELTA_WPARAM(wp) / 120.f;
        return 0;
      }
      default:
        return DefWindowProcW(h, msg, wp, lp);
    }
  }
};
static Window window;

static LRESULT CALLBACK winProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) { return window.proc(h, msg, wp, lp); }

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
  window.inst = hInstance;
  window.run();
  return 0;
}
#endif
