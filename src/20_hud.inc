// ============================================================================
//  20. HUD
//      Everything over the picture while the game runs. Crate stencil for
//      figures and titles, marker pen for tricks, road-sign letters for
//      places, taxi yellow for what matters. Each corner lays itself out from
//      top to bottom or bottom to top, so nothing lands on anything else.
// ============================================================================

// ---- what every key does, by what the player is doing ----
enum Guide { GU_FOOT, GU_BOARD, GU_BMX, GU_MOTO, GU_CAR, GU_SWIM, GU_TAPE, GU_N };
struct KeyRow {
  const char *k, *d;
};
struct KeyGroup {
  const char *name;
  std::vector<KeyRow> row;
};
struct KeySheet {
  const char *name;
  int icon;
  std::vector<KeyRow> brief;
  std::vector<KeyGroup> all;
};  // brief: the strip at the foot of the screen, most important first
static const KeySheet &keySheet(int g) {
#ifdef _WIN32
  static const char *FULLKEY = "F11";
#else
  static const char *FULLKEY = "CMD F";
#endif
  static const KeyGroup GAME = {"GAME",
                                {{"M", "City map"},
                                 {"TAB", "This list"},
                                 {"P", "Pause, options"},
                                 {"Z", "Replay"},
                                 {"C", "Camera"},
                                 {"B", "Music on / off"},
                                 {FULLKEY, "Full screen"}}},
                        DIAL = {"GAME",
                                {{"M", "City map"},
                                 {"TAB", "This list"},
                                 {"P", "Pause, options"},
                                 {"Z", "Replay"},
                                 {"C", "Camera"},
                                 {"B", "Next radio station"},
                                 {FULLKEY, "Full screen"}}};
  static const KeySheet S[GU_N] = {
      {"ON FOOT",
       IC_WALK,
       {{"W A S D", "Move"}, {"SHIFT", "Sprint"}, {"SPACE", "Jump"}, {"F", "Take a ride"}, {"G", "Skateboard"}, {"J", "Punch"}, {"M", "Map"}},
       {{"MOVE",
         {{"W A S D", "Walk"}, {"SHIFT", "Sprint"}, {"SPACE", "Jump, climb, vault"}, {"X", "Crouch, sneak"}, {"MOUSE", "Look around"}, {"V", "Look back"}}},
        {"RIDES, SHOPS", {{"F", "Get in, steal it"}, {"G", "Drop the skateboard"}, {"E", "Buy, answer, go in"}}},
        {"FIGHT",
         {{"J", "Punch, swing, fire"},
          {"K", "Kick"},
          {"Q", "Aim, tap: next target"},
          {"1 2 3 4", "Fists, bat, pistol, SMG"},
          {"CLICK", "Left fires, right aims"}}},
        GAME}},
      {"SKATEBOARD",
       IC_BOARD,
       {{"W", "Push"}, {"A D", "Steer"}, {"SPACE", "Ollie"}, {"J K L", "Flips"}, {"N M", "Grabs"}, {"SHIFT", "Manual"}, {"G", "Step off"}},
       {{"RIDE",
         {{"W", "Push"},
          {"S", "Brake"},
          {"A D", "Steer, spin in the air"},
          {"SPACE", "Hold, let go to ollie"},
          {"SHIFT", "Hold: manual, W S balance"},
          {"A D", "Balance on a rail"},
          {"E", "Grab a car's bumper"}}},
        {"FLIPS IN THE AIR",
         {{"J", "Kickflip"},
          {"K", "Heelflip"},
          {"L", "Shove-it"},
          {"U", "360 flip"},
          {"I", "Hardflip"},
          {"O", "Impossible"},
          {"N", "Hold: indy grab"},
          {"M", "Hold: method grab"}}},
        {"BOARD", {{"G", "Step off"}, {"F", "Take a ride"}, {"R", "Back to the block"}}},
        GAME}},
      {"BMX",
       IC_BMX,
       {{"W", "Pedal"}, {"A D", "Steer"}, {"SPACE", "Hop"}, {"J K L", "Tricks"}, {"SHIFT", "Manual"}, {"F", "Get off"}, {"M", "Map"}},
       {{"RIDE",
         {{"W", "Pedal"},
          {"S", "Brake"},
          {"A D", "Steer, spin in the air"},
          {"SPACE", "Hold, let go: bunny hop"},
          {"SHIFT", "Manual, W S balance"},
          {"SPACE", "Hold at a wall: wall ride"},
          {"A D", "Balance on a rail"}}},
        {"IN THE AIR",
         {{"S", "Backflip"},
          {"W", "Frontflip"},
          {"J", "Barspin"},
          {"K", "Tailwhip"},
          {"L", "Hold: tabletop"},
          {"U", "Hold: superman"},
          {"I", "Hold: can-can"},
          {"O", "Hold: no-hander"},
          {"N", "Hold: x-up"},
          {"M", "Hold: no-footer"}}},
        {"BIKE", {{"F", "Get off"}, {"H", "Bell"}, {"V", "Look back"}}},
        GAME}},
      {"MOTORCYCLE",
       IC_MOTO,
       {{"W", "Gas"}, {"S", "Brake"}, {"A D", "Lean"}, {"SPACE", "Slide"}, {"SHIFT", "Wheelie"}, {"F", "Get off"}, {"B", "Radio"}, {"M", "Map"}},
       {{"RIDE",
         {{"W", "Gas"},
          {"S", "Brake, reverse"},
          {"A D", "Lean into the bend"},
          {"SPACE", "Rear brake: slide"},
          {"W SPACE", "Standing: burnout"},
          {"SHIFT", "Wheelie, W S balance"},
          {"S SHIFT", "Stoppie"}}},
        {"IN THE AIR",
         {{"S", "Backflip"},
          {"W", "Frontflip"},
          {"J", "Hold: heel clicker"},
          {"K", "Hold: nac-nac"},
          {"L", "Hold: whip"},
          {"U", "Hold: superman"},
          {"I", "Hold: can-can"},
          {"O", "Hold: no-hander"},
          {"N", "Hold: cliffhanger"},
          {"M", "Hold: lazyboy"}}},
        {"BIKE", {{"F", "Get off"}, {"H", "Horn"}, {"V", "Look back"}}},
        DIAL}},
      {"CAR",
       IC_CAR,
       {{"W", "Gas"}, {"S", "Brake"}, {"A D", "Steer"}, {"SPACE", "Handbrake"}, {"F", "Get out"}, {"B", "Radio"}, {"M", "Map"}, {"H", "Horn"}},
       {{"DRIVE", {{"W", "Gas"}, {"S", "Brake, reverse"}, {"A D", "Steer"}, {"SPACE", "Handbrake"}, {"V", "Look back"}, {"MOUSE", "Look around"}}},
        {"CAR", {{"F", "Get out, bail at speed"}, {"H", "Horn, siren in a patrol car"}, {"R", "Back on the wheels"}, {"C", "Chase, far, hood view"}}},
        DIAL}},
      {"IN THE WATER",
       IC_SWIM,
       {{"W A S D", "Swim"}, {"SHIFT", "Faster"}, {"SPACE", "Climb out"}, {"M", "Map"}},
       {{"SWIM", {{"W A S D", "Swim"}, {"SHIFT", "Faster"}, {"SPACE", "Climb out at the bank"}}}, GAME}},
      {"REPLAY",
       IC_TAPE,
       {{"Z", "New angles"}, {"SPACE", "Back"}},
       {{"TAPE", {{"Z C", "New camera angles"}, {"SPACE P", "Back to the game"}, {"B", "Music on / off"}, {"TAB", "This list"}}}}}};
  return S[g];
}

struct Hud {
  typedef Ink::Fx Fx;
  bool help = false;
  float helpA = 0, t = 0;
  mat4 VP;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> busy, was;  // busy: what the HUD has covered this frame, so that speech keeps clear of it
  static vec4 C(unsigned h, float a = 1) { return Ink::C(h, a); }
  static Fx ol(float w, unsigned c = Ink::NIGHT, float drop = 0) {
    Fx f;
    f.ol = w;
    f.oc = C(c);
    f.drop = drop;
    return f;
  }
  void take(float x, float y, float w, float h) { busy.push_back({x, y, w, h}); }
  bool project(vec3 p, float &x, float &y) const {
    const float *m = VP.m;
    float w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w < .1f) return false;
    vec3 c = xform(VP, p);
    x = (c.x / w * .5f + .5f) * ink.W;
    y = (.5f - c.y / w * .5f) * ink.H;
    return true;
  }
  static bool gun() { return hero.weapon >= WP_PISTOL; }
  static int guide(int mode, int veh) {
    return mode == PM_BOARD  ? GU_BOARD
           : mode == PM_CAR  ? GU_CAR
           : mode == PM_SWIM ? GU_SWIM
           : mode == PM_BIKE ? (veh >= 0 && cars.v[veh].s().cls == VC_BICYCLE ? GU_BMX : GU_MOTO)
                             : GU_FOOT;
  }

  // ---- figures that roll like a meter's ----
  static float digitW(Face f, float z) {
    float w = 0;
    for (char c = '0'; c <= '9'; c++) w = std::max(w, ink.gl[f][c - 32].adv * z);
    return w;
  }
  static float roll(Face f, float z, float xr, float y, double v, vec4 c, const Fx &fx, const char *sign = "") {  // right-aligned; returns the width
    float dw = digitW(f, z), x = xr, h = z * .98f;
    v = std::max(0.0, v);
    int n = 1;
    for (double p = 10; p <= v && n < 9; p *= 10) n++;
    ink.y0 = y - z * .52f;
    ink.y1 = y + z * .52f;
    double p = 1;
    for (int i = 0; i < n; i++, p *= 10) {
      if (i && i % 3 == 0) {
        float w = ink.width(f, z, ",");
        x -= w;
        ink.y1 = y + z;
        ink.text(f, z, x, y, c, ",", -1, fx);
        ink.y1 = y + z * .52f;
      }
      double q = v / p;
      int d = (int)fmod(q, 10);
      float u = (float)(q - floor(q));
      u = i ? std::max(0.f, (u - 1 + (float)(1 / p)) * (float)p) : u;
      x -= dw;
      char a[2] = {(char)('0' + d), 0}, b[2] = {(char)('0' + (d + 1) % 10), 0};
      bool blank = i == n - 1 && d == 0 && n > 1;
      if (!blank) ink.text(f, z, x + dw * .5f, y - h * u, c, a, 0, fx);
      if (u > .004f) ink.text(f, z, x + dw * .5f, y + h * (1 - u), c, b, 0, fx);
    }
    ink.y0 = -1e9f;
    ink.y1 = 1e9f;
    if (*sign) {
      x -= ink.width(f, z, sign) + z * .06f;
      ink.text(f, z, x, y, c, sign, -1, fx);
    }
    return xr - x;
  }
  static double chase(double v, double to, float dt, double least = 24) {
    double d = to - v, k = std::max(least, fabs(d) * 5) * dt;
    return fabs(d) <= k ? to : v + (d > 0 ? k : -k);
  }
  static void segments(float x, float y, float w, float h, float v, int n, vec4 on, vec4 off) {
    float s = w / n, g = 2.6f, k = h * .42f;
    for (int i = 0; i < n; i++) {
      float a = x + i * s, u = sat(v * n - i);
      auto part = [&](float p, float q, vec4 c) {
        float l = lerp(a, a + s - g, p), r = lerp(a, a + s - g, q);
        ink.poly({{l + k, y}, {r + k, y}, {r, y + h}, {l, y + h}}, c);
      };
      if (u < 1) part(u, 1, off);
      if (u > .02f) part(0, u, on);
    }
  }  // a bar of slanted pieces

  // ---- text with keycaps in it: "Press F to get in", or [SPACE] anywhere ----
  struct Tok {
    std::string s;
    bool key;
    float w;
  };
  static bool isKey(const std::string &w, const std::string &before) {
    static const char *big[] = {"SPACE", "SHIFT", "TAB", "ENTER", "ESC", "WASD", "CTRL"};
    for (auto k : big)
      if (w == k) return true;
    if (w.size() != 1 || !(isupper((unsigned char)w[0]) || isdigit((unsigned char)w[0]))) return false;
    static const char *cue[] = {"press", "hold", "tap", "hit", "or", "and", "use", "with", "then"};
    std::string b;
    for (char c : before)
      if (isalpha((unsigned char)c)) b += (char)tolower(c);
    for (auto k : cue)
      if (b == k) return true;
    return before.size() == 1 && isKey(before, "press") && !isdigit((unsigned char)w[0]);
  }
  static std::vector<std::vector<Tok>> set(float z, const std::string &s, float room) {
    std::vector<std::vector<Tok>> o(1);
    std::string w, before;
    float x = 0;
    auto put = [&] {
      if (w.empty()) return;
      bool br = w.size() > 2 && w[0] == '[' && w.find(']') != std::string::npos;
      std::string tail, k = w;
      if (before.empty() && w.size() == 2 && w[1] == ':' && isupper((unsigned char)w[0])) {
        k = w.substr(0, 1);
        br = true;
      } else if (br) {
        size_t e = w.find(']');
        tail = w.substr(e + 1);
        k = w.substr(1, e - 1);
      } else
        while (!k.empty() && strchr(".,:;!?)", k.back())) {
          tail = k.back() + tail;
          k.pop_back();
        }
      bool key = br || isKey(k, before);
      Tok q{key ? k : w, key, key ? ink.keyW(k, z * .74f) + z * .1f : ink.width(FN_BODY, z, w)};
      if (x > 0 && x + q.w > room) {
        o.push_back({});
        x = 0;
      }
      o.back().push_back(q);
      x += q.w + z * .26f;
      if (key && !tail.empty()) {
        o.back().push_back({tail, false, ink.width(FN_BODY, z, tail)});
        x += o.back().back().w;
      }
      before = k;
      w.clear();
    };
    for (size_t i = 0; i < s.size(); i++) {
      const char c = i == 3 && s[1] == ':' ? (char)toupper(s[3]) : s[i];
      if (c == ' ')
        put();
      else
        w += c;
    }
    put();
    return o;
  }
  static float lineW(const std::vector<Tok> &l, float z) {
    float w = 0;
    for (auto &q : l) w += q.w + z * .26f;
    return std::max(0.f, w - z * .26f);
  }
  static void lay(const std::vector<Tok> &l, float x, float y, float z, vec4 c, const Fx &fx = Fx()) {
    for (auto &q : l) {
      if (q.key)
        ink.key(x, y, q.s, z * .74f);
      else
        ink.text(FN_BODY, z, x, y, c, q.s, -1, fx);
      x += q.w + z * .26f;
    }
  }

  // ---- the strip of keys, and the whole list ----
  float strip(float cx, float y, float room, const std::vector<KeyRow> &row, float z = 12.5f) {
    const float gap = 15;
    auto wide = [&](const KeyRow &r) { return ink.keysW(r.k, z) + 6 + ink.width(FN_BODY, z * 1.2f, r.d) + gap; };
    const KeyRow last{"TAB", "All keys"};
    float w = wide(last) - gap;
    std::vector<KeyRow> show;
    for (auto &r : row) {
      float q = wide(r);
      if (w + q > room - 28) break;
      w += q;
      show.push_back(r);
    }
    show.push_back(last);
    ink.plate(cx - w * .5f - 14, y - 15, w + 28, 30, .72f, 8);
    take(cx - w * .5f - 14, y - 15, w + 28, 30);
    float x = cx - w * .5f;
    for (auto &r : show) {
      x += ink.keys(x, y, r.k, z) + 6;
      ink.text(FN_BODY, z * 1.2f, x, y, C(Ink::PAPER), r.d);
      x += ink.width(FN_BODY, z * 1.2f, r.d) + gap;
    }
    return w;
  }
  // Fills a box with a mode's keys in columns; returns the height used.
  static float list(int g, float x, float y, float w, float h, float z = 16, bool draw = true) {
    const KeySheet &k = keySheet(g);
    const float rh = z * 1.5f, hh = z * 1.75f;
    size_t rows = 0;
    for (auto &q : k.all) rows += q.row.size();
    int cols = rows > 11 ? 3 : 2;
    float cw = w / cols, X = x, Y = y, low = y;
    int col = 0;
    float total = 0;
    for (auto &q : k.all) total += hh + q.row.size() * rh + 8;
    float want = total / cols + rh;
    for (auto &q : k.all) {
      float need = hh + q.row.size() * rh;
      if (Y > y && col < cols - 1 && (Y + need * .62f > y + want || Y + need > y + h)) {
        col++;
        X = x + col * cw;
        Y = y;
      }
      if (draw) {
        ink.text(FN_STEN, z * .98f, X, Y + hh * .42f, C(Ink::CAB), q.name);
      }
      Y += hh;
      float kw = 0;
      for (auto &r : q.row) kw = std::max(kw, ink.keysW(r.k, z * .74f));
      kw = std::max(kw, z * 2.6f);
      for (auto &r : q.row) {
        if (draw) {
          ink.keys(X, Y + rh * .42f, r.k, z * .74f);
          ink.fit(FN_BODY, z, X + kw + 10, Y + rh * .42f, C(Ink::PAPER), r.d, cw - kw - 26);
        }
        Y += rh;
      }
      Y += 8;
      low = std::max(low, Y);
    }
    return low - y;
  }
  void sheet(int g, float a) {  // the panel behind TAB
    if (a < .01f) return;
    Ink::Dim d(ink, a);
    const float w = std::min(ink.W - 64, 900.f), x = (ink.W - w) * .5f, top = 122 + 10 * (1 - a), h = list(g, 0, 0, w - 56, 400, 16, false) + 74;
    const KeySheet &k = keySheet(g);
    ink.plate(x, top, w, h, .92f, 12);
    ink.checkRow(x + 12, top + 54, w - 24, 3.6f, .85f);
    ink.icon(k.icon, x + 40, top + 29, 32, C(Ink::CAB));
    ink.text(FN_STEN, 30, x + 66, top + 29, C(Ink::PAPER), k.name);
    float q = x + w - 26 - ink.width(FN_BODY, 15, "Hide");
    ink.text(FN_BODY, 15, q, top + 29, C(Ink::PAPER, .8f), "Hide");
    ink.key(q - 8 - ink.keyW("TAB", 12), top + 29, "TAB", 12);
    list(g, x + 28, top + 72, w - 56, 400, 16);
    take(x, top, w, h);
  }

  // ---- the corner that says how you are doing ----
  double cash = 40, cashFrom = 40;
  float cashT = 9, hpA = 1, heatA = 0, starK = 0, coolT = 0, hurtT = 9, heatWas = 0, wantT = 9, clearT = 9, weapT = 9;
  int starsWas = 0, weapWas = 0;
  void corner(float dt) {
    const float xr = ink.W - 28;
    float y = 24;
    if ((double)hero.cash != cashFrom && fabs((double)hero.cash - cashFrom) > .5) {
      gain = (long)((double)hero.cash - cashFrom);
      cashFrom = (double)hero.cash;
      cashT = 0;
    }
    cashT += dt;
    cash = chase(cash, (double)hero.cash, dt, 30);
    if (hero.hp < hpA - .004f) hurtT = 0;
    hurtT += dt;
    hpA = damp(hpA, hero.hp, 7, dt);
    // weapon sticker
    if (hero.weapon != weapWas) {
      weapWas = hero.weapon;
      weapT = 0;
    }
    weapT += dt;
    {
      float pop = 1 + .22f * sat(1 - weapT * 4);
      Ink::Turn r(ink, xr - 32, y + 32, .075f, pop);
      ink.shade(xr - 65, y, 66, 68, 13, 6, C(0, .45f));
      ink.box(xr - 64, y, 64, 64, 13, C(0xffffff));
      ink.box(xr - 60.5f, y + 3.5f, 57, 57, 10, C(Ink::CAB), C(0xf09a12), 2.2f, C(Ink::NIGHT));
      static const int ic[] = {IC_FIST, IC_BAT, IC_PISTOL, IC_SMG};
      ink.icon(ic[hero.weapon], xr - 32, y + 32, 43, C(Ink::NIGHT));
    }
    if (hero.weapon >= WP_PISTOL) {
      int n = hero.ammo[hero.weapon];
      ink.text(FN_STEN, 23, xr - 3, y + 62, C(n > 0 ? 0xffffff : Ink::STOP), fmt("%d", n), 1, ol(2.6f, Ink::NIGHT, 1));
    }
    // time and money, on a soft shade that keeps them readable over bright signs
    ink.shade(xr - 196, y - 2, 132, 62, 30, 44, C(Ink::NIGHT, .15f));
    ink.shade(xr - 166, y + 68, 168, hero.heat > .05f ? 56 : 26, 14, 30, C(Ink::NIGHT, .15f));
    float x = xr - 78;
    int m = (int)(fmodf(gEnv.hour + 24, 24.f) * 60), hh = m / 60 % 12;
    std::string clk = fmt("%d:%02d %s", hh ? hh : 12, m % 60, m >= 720 ? "PM" : "AM");
    const float ga = cashT < 2.6f && gain ? sat(cashT * 8) * sat((2.6f - cashT) * 5) : 0;
    {
      Ink::Dim d(ink, 1 - ga);
      ink.text(FN_DIN, 25, x, y + 11, C(Ink::PAPER), clk, 1, ol(2, Ink::NIGHT, 1));
      ink.icon(gEnv.rain > .1f ? IC_RAIN : gEnv.night() > .5f ? IC_MOON : IC_SUN, x - ink.width(FN_DIN, 25, clk) - 15, y + 10.5f, 18, C(Ink::PAPER), ol(1.8f));
    }  // what came in or went out takes the place of the clock for a moment
    bool up = gain > 0;
    float fl = sat(1 - cashT / 1.2f);
    vec3 cc = lerp(rgb(Ink::PAPER), rgb(up ? Ink::GO : Ink::STOP), fl);
    roll(FN_STEN, 37, x, y + 43, cash, {cc.x, cc.y, cc.z, 1}, ol(2.6f, Ink::NIGHT, 2), "$");
    if (ga > 0)
      ink.text(FN_STEN, 23, x, y + 9 + 6 * (1 - sat(cashT * 6)), C(up ? Ink::GO : Ink::STOP, ga), std::string(up ? "+$" : "-$") + commas(labs(gain)), 1,
               ol(2.4f, Ink::NIGHT, 1));
    // health and armour
    y += 80;
    const float bw = 156;
    auto bar = [&](int icon, float v, unsigned on, float h, bool warn) {
      float q = xr - bw;
      ink.shade(q - 27, y - 5, bw + 31, h + 10, 6, 5, C(0, .34f));
      bool hot = warn && fmodf(t, .5f) < .25f;
      ink.icon(icon, q - 16, y + h * .5f, h + 6, C(hot ? 0xffffff : on), ol(1.8f));
      segments(q, y, bw - h * .42f, h, v, 12, C(hot ? 0xffffff : on), C(Ink::NIGHT, .74f));
      y += h + 8;
    };
    bar(IC_HEART, hpA, 0xff5546, 11.5f, hero.hp < .28f || hurtT < .3f);
    if (hero.armor > .005f) bar(IC_SHIELD, hero.armor, 0x86c8ff, 11.5f, false);
    if (hero.stamina < .97f && !hero.riding()) {
      ink.box(xr - bw, y - 2, bw, 4, 2, C(Ink::NIGHT, .7f));
      ink.box(xr - bw, y - 2, bw * hero.stamina, 4, 2, C(Ink::CAB));
      y += 9;
    }
    // wanted
    int st = hero.stars();
    if (st > starsWas) {
      starK = 1;
      wantT = 0;
    }
    if (!st && starsWas && player.black() < .5f) clearT = 0;
    starsWas = st;
    wantT += dt;
    clearT += dt;
    starK = damp(starK, 0, 4, dt);
    coolT = hero.heat < heatWas - 1e-6f ? 0 : coolT + dt;
    heatWas = hero.heat;
    heatA = damp(heatA, st ? 1.f : 0.f, 6, dt);
    if (heatA > .02f) {
      bool lost = coolT < .3f, off = lost && fmodf(t, .62f) > .34f;
      for (int i = 0; i < 5; i++) {
        bool on = i >= 5 - st;
        float z = 25 + (on ? 12 * starK : 0), sx = xr - 13 - (4 - i) * 28.f;
        ink.icon(IC_STAR, sx, y + 15, z, on ? C(off ? 0x8a6a22 : 0xffc531, heatA) : C(0x35323c, .62f * heatA), ol(on ? 2.6f : 1.8f, Ink::NIGHT, on ? 1.5f : 0),
                 on ? .06f * sinf(t * 3 + i) : 0);
      }
      y += 34 * heatA;
    }
    take(xr - 205, 16, 220, y - 12);
    cornerY = y;
  }
  long gain = 0;
  float cornerY = 0;

  // ---- the instrument on the right when riding ----
  float dialA = 0, needle = 0, nameT = 9;
  int dialVeh = -1;
  uint32_t dialGen = 0;
  std::string dialName;
  void dial(const Snap &s, float dt) {
    const Vehicle *c = s.veh >= 0 && s.veh < VEH_MAX ? &cars.v[s.veh] : nullptr;
    bool on = c && c->on && (s.mode == PM_CAR || s.mode == PM_BIKE);
    dialA = damp(dialA, on ? 1.f : 0.f, 9, dt);
    if (on && (s.veh != dialVeh || c->gen != dialGen)) {
      dialVeh = s.veh;
      dialGen = c->gen;
      dialName = c->s().name;
      nameT = 0;
    }
    if (!on) {
      if (s.mode != PM_ENTER) dialVeh = -1;
    }
    nameT += dt;
    if (dialA < .02f || !c || !c->on) return;
    const VehSpec &q = c->s();
    const float r = 84, cx = ink.W - 28 - r, cy = ink.H - 28 - r + 50 * (1 - dialA), mph = len(c->v) * 2.237f;
    bool pedal = q.cls == VC_BICYCLE;
    Ink::Dim dim(ink, dialA);
    int top = pedal ? 40 : (int)ceilf(q.vmax * 2.237f * 1.08f / 20) * 20, step = top > 160 ? 40 : top > 60 ? 20 : 10;
    const float a0 = PI * .76f, sp = PI * 1.48f;
    needle = damp(needle, mph, 14, dt);
    ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, C(0, .45f));
    ink.disc(cx, cy, r + 5, C(Ink::NIGHT, .92f));
    ink.disc(cx, cy, r, C(0x1b1920, .90f));
    ink.ring(cx, cy, r + 3.4f, 1.3f, C(Ink::CAB, .95f));
    if (!pedal) {
      float red = c->kind < VK_SPORTBIKE    ? FEEL[c->kind].red
                  : c->kind == VK_SPORTBIKE ? 11500.f
                  : c->kind == VK_CHOPPER   ? 5600.f
                                            : 8200.f,
            u = sat(c->rpm / red);
      ink.arc(cx, cy, r - 5, 6, a0, a0 + sp * .86f, C(0x3a3741));
      ink.arc(cx, cy, r - 5, 6, a0 + sp * .86f, a0 + sp, C(0x7a2318));
      ink.arc(cx, cy, r - 5, 6, a0, a0 + sp * std::min(u, .86f), C(Ink::PAPER));
      if (u > .86f) ink.arc(cx, cy, r - 5, 6, a0 + sp * .86f, a0 + sp * u, C(Ink::STOP));
    }
    for (int v = 0; v <= top; v += step / 2) {
      float a = a0 + sp * v / top;
      bool big = v % step == 0;
      vec2 d{cosf(a), sinf(a)}, o{cx, cy};
      ink.line(o + d * (r - 11.f), o + d * (big ? r - 20.f : r - 16.f), big ? 2.2f : 1.4f, C(Ink::PAPER, big ? .95f : .55f));
      if (big) ink.text(FN_DIN, 14.5f, cx + d.x * (r - 31), cy + d.y * (r - 31), C(Ink::PAPER, .92f), fmt("%d", v), 0);
    }
    {
      float a = a0 + sp * sat(needle / top);
      vec2 d{cosf(a), sinf(a)}, n{-d.y, d.x}, o{cx, cy};
      ink.poly({o - d * 12.f + n * 3.2f, o + d * (r - 14.f) + n * .9f, o + d * (r - 14.f) - n * .9f, o - d * 12.f - n * 3.2f}, C(Ink::STOP));
      ink.disc(cx, cy, 9, C(0x2b2932), 1.4f, C(0x5b5762));
    }
    ink.text(FN_STEN, 35, cx, cy + 35, C(0xffffff), fmt("%.0f", mph), 0, ol(2.4f, 0x1b1920));
    ink.text(FN_CAPS, 10.5f, cx, cy + 57, C(Ink::CAB), "MPH", 0);
    if (!pedal) {
      float back = dot(c->v, c->fwd());
      std::string g = back < -.6f ? "R" : len(c->v) < .4f && c->thr == 0 ? "N" : fmt("%d", c->gear);
      ink.box(cx - 10, cy + 65, 20, 18, 4, C(back < -.6f ? Ink::STOP : Ink::CAB));
      ink.text(FN_CAPS, 14, cx, cy + 74.5f, C(Ink::NIGHT), g, 0);
    }
    if (q.cls == VC_CAR)
      shape(*c, cx - r - 37, cy + 42);
    else if (c->health < .75f && !pedal)
      ink.icon(c->health < .3f ? IC_FLAME : IC_WRENCH, cx - r - 20, cy + 62, 24,
               C(c->health < .3f && fmodf(t, .4f) < .2f ? 0xffffff
                 : c->health < .3f                      ? Ink::STOP
                                                        : Ink::CAB),
               ol(2));
    take(cx - r - 8, cy - r - 8, 2 * r + 40, 2 * r + 40);
    if (q.cls == VC_CAR) take(cx - r - 60, cy, 60, 100);
  }
  // The car from above: each part takes the colour of its state.
  void shape(const Vehicle &c, float cx, float cy) {
    const float L = clampf(c.s().half.x * 11.5f, 27, 42), B = clampf(c.s().half.z * 14.5f, 12, 17);
    bool wag = c.kind == VK_VAN || c.kind == VK_TRUCK || c.kind == VK_BUS;
    ink.shade(cx - B - 9, cy - L - 9, 2 * B + 18, 2 * L + 18, 12, 6, C(0, .34f));
    ink.box(cx - B - 7, cy - L - 7, 2 * B + 14, 2 * L + 14, 10, C(Ink::NIGHT, .80f));
    auto worn = [&](float x0, float x1, float z0, float z1) {
      float m = 0;
      for (int i = 0; i < LX; i++)
        for (int j = 0; j < LY; j++)
          for (int k = 0; k < LZ; k++) {
            float x = (float)i / (LX - 1), z = (float)k / (LZ - 1);
            if (x >= x0 && x <= x1 && z >= z0 && z <= z1) m = std::max(m, len(c.d[(i * LY + j) * LZ + k]));
          }
      return sat(m / .5f);
    };
    auto col = [&](float w, int part) {
      bool gone = part >= 0 && (c.broken >> part & 1);
      if (gone) return C(Ink::STOP, .30f);
      vec3 q = w < .5f ? lerp(rgb(0xc9c3b4), rgb(Ink::CAB), w * 2) : lerp(rgb(Ink::CAB), rgb(Ink::STOP), w * 2 - 1);
      return vec4{q.x, q.y, q.z, 1};
    };
    float f0 = cy - L, h = L * (wag ? .30f : .58f), k = L * (wag ? .06f : .34f);
    ink.poly({{cx - B * .8f, f0 + 2}, {cx + B * .8f, f0 + 2}, {cx + B * .94f, f0 + h - 1}, {cx - B * .94f, f0 + h - 1}}, col(worn(.72f, 1, 0, 1), VP_HOOD));
    ink.poly({{cx - B * .94f, cy + L - k + 1}, {cx + B * .94f, cy + L - k + 1}, {cx + B * .86f, cy + L - 1}, {cx - B * .86f, cy + L - 1}},
             col(worn(0, .25f, 0, 1), VP_TRUNK));
    float y0 = f0 + h + 1, y1 = cy + L - k - 1;
    ink.poly({{cx - B, y0}, {cx - B * .62f, y0 + 3}, {cx - B * .62f, y1 - 3}, {cx - B, y1}}, col(worn(.25f, .75f, 0, .2f), VP_DOOR_FL));
    ink.poly({{cx + B * .62f, y0 + 3}, {cx + B, y0}, {cx + B, y1}, {cx + B * .62f, y1 - 3}}, col(worn(.25f, .75f, .8f, 1), VP_DOOR_FR));
    ink.box(cx - B * .52f, y0 + 4, B * 1.04f, y1 - y0 - 8, 3, Ink::lit(col(worn(.35f, .65f, .3f, .7f) * .8f, -1), .8f));
    for (int i = 0; i < 4; i++) {
      bool gone = c.broken >> (VP_WHEEL_FL + i) & 1;
      float x = cx + (i & 1 ? B + 1 : -B - 4), y = i < 2 ? cy - L * .60f : cy + L * .62f;
      ink.box(x, y - 5, 3, 10, 1.4f, C(gone ? Ink::STOP : 0xc9c3b4, gone && fmodf(t, .5f) < .25f ? .3f : 1));
    }
    if (c.lights & VL_FIRE || c.health < .3f) ink.icon(IC_FLAME, cx, cy - L * .55f, 25, C(fmodf(t, .36f) < .18f ? 0xffffff : 0xff7a1f), ol(2.2f));
  }

  // ---- where you are, and what you got into ----
  int dist = -1, distNew = -1;
  std::string street, streetNew;
  float distT = 9, streetT = 9, newT = 0, askT = 0, lift = 0;
  static std::string address(const char *n, vec3 p) {
    std::string s = n;
    if (!s.empty() && isdigit((unsigned char)s[0]) && s.find("ST") != std::string::npos) s = (p.x < avX(A5) ? "W " : "E ") + s;
    return s;
  }
  void place(const Snap &s, float dt) {
    askT -= dt;
    if (askT <= 0) {
      askT = .25f;
      distNew = districtAt(s.pos);
      streetNew = address(gMap.nameAt(s.pos), s.pos);
      if (distNew == DS_PARK || streetNew == DS_NAME[distNew]) streetNew.clear();
      if (distNew != dist || streetNew != street)
        newT += .25f;
      else
        newT = 0;
      if (newT > .6f || dist < 0) {
        if (distNew != dist) distT = 0;
        if (streetNew != street && !streetNew.empty()) streetT = 0;
        dist = distNew;
        street = streetNew;
        newT = 0;
      }
    }
    distT += dt;
    streetT += dt;
    float y = ink.H - 28 - 168 - 26;
    float a = sat(distT * 3) * sat((5.2f - distT) * 1.5f), b = sat(streetT * 4) * sat((4 - streetT) * 1.8f);
    if (b > .01f && !street.empty()) {
      Ink::Dim d(ink, b);
      float w = ink.width(FN_DIN, 19, street, .04f) + 24, x = 30 - 16 * (1 - sat(streetT * 4));
      ink.shade(x - 1, y - 12, w + 2, 27, 4, 4, C(0, .4f));
      ink.box(x, y - 13, w, 26, 4, C(Ink::SIGN), {0, 0, 0, -1}, 1.6f, C(0xeaf4ec));
      Fx f;
      f.track = .04f;
      ink.text(FN_DIN, 19, x + 12, y + .5f, C(0xffffff), street, -1, f);
      take(x, y - 13, w, 26);
    }
    if (a > .01f && dist >= 0) {
      const float up = b > .01f ? 1.f : 0.f;
      lift = a < .3f ? up : damp(lift, up, 16, dt);
      y -= 32 * lift;
      std::string n = DS_NAME[dist];
      Fx f = ol(2.8f, Ink::NIGHT, 2);
      f.track = .02f;
      Ink::Turn r(ink, 30, y, -.03f);
      ink.text(FN_MARK, 30, 30 - 20 * (1 - sat(distT * 3)), y, C(0xffffff, a), n, -1, f);
      take(28, y - 24, ink.width(FN_MARK, 30, n, .02f), 42);
    }
    if (nameT < 3.6f && dialA > .1f) {
      float q = sat(nameT * 4) * sat((3.6f - nameT) * 2.4f), z = 29;
      const std::string &n = dialName;
      float w = ink.width(FN_MARK, z, n), x = ink.W - 30, yy = ink.H - 28 - 168 - 30;
      Ink::Dim d(ink, q);
      Ink::Turn r(ink, x, yy, -.045f);
      {
        Ink::Turn back(ink, x - 6 - w * .5f, yy, PI);
        ink.brush(x - w - 108, yy - 25, w + 162, 50, C(Ink::CAB), .61f, .98f * smooth(0, .22f, nameT));
      }
      ink.text(FN_MARK, z, x - 6, yy, C(Ink::NIGHT), n, 1);
      take(x - w - 26, yy - 26, w + 40, 54);
    }
  }

  // ---- meters around the rider ----
  void balance(float cx, float cy, float r, float b, bool side, const char *lo, const char *hi) {  // arc over the head for grinds, beside the body for manuals
    const float mid = side ? 0 : -PI / 2, span = side ? -.80f : .92f;
    auto ang = [&](float q) { return mid + q * span; };
    auto seg = [&](float rad, float th, float p, float q, vec4 c) {
      float u = ang(p), v = ang(q);
      ink.arc(cx, cy, rad, th, std::min(u, v), std::max(u, v), c);
    };
    seg(r, 17, -1.05f, 1.05f, C(Ink::NIGHT, .72f));
    seg(r, 8, -1, -.72f, C(Ink::STOP));
    seg(r, 8, .72f, 1, C(Ink::STOP));
    seg(r, 8, -.71f, -.42f, C(Ink::CAB));
    seg(r, 8, .42f, .71f, C(Ink::CAB));
    seg(r, 8, -.41f, .41f, C(Ink::GO));
    float n = clampf(b, -1, 1);
    seg(r, 27, n - 4.4f / r, n + 4.4f / r, C(Ink::NIGHT));
    seg(r, 23, n - 2.2f / r, n + 2.2f / r, C(0xffffff));
    for (int k = 0; k < 2; k++) {
      float g = ang(k ? 1.25f : -1.25f), w = ink.keyW(k ? hi : lo, 14);
      bool hot = k ? b < -.28f : b > .28f;
      Ink::Dim d(ink, hot ? 1.f : .62f);
      ink.key(cx + cosf(g) * r - w * .5f, cy + sinf(g) * r, k ? hi : lo, 14, hot && fmodf(t, .24f) < .15f ? Ink::CAB : Ink::PAPER);
    }  // the key that saves you lights up
  }
  void around(const Skater &k, const Snap &s) {
    float px, py, hx, hy;
    if (project(s.pos + vec3{0, .95f, 0}, px, py) && project(s.pos + vec3{0, 2.25f, 0}, hx, hy)) {
      float r = clampf(py - hy, 78, 140);
      px = clampf(px, ink.W * .28f, ink.W * .72f);
      if (k.st == SK_GRIND || k.tow >= 0) balance(px, std::max(py, r + 40), r, k.bal, false, "A", "D");
      if (k.manual) balance(px, py, r * .95f, k.mBal, true, "S", "W");
    }
    if (s.mode == PM_BOARD && k.charging && k.st != SK_AIR && project(s.boardP, px, py)) {
      float q = k.crouch, w = 84;
      bool full = q > .98f;
      py = std::min(py + 26, ink.H - 200);
      ink.box(px - w / 2 - 3, py - 7, w + 6, 14, 7, C(Ink::NIGHT, .74f));
      if (q > .05f) ink.box(px - w / 2, py - 4, w * q, 8, 4, C(full ? (fmodf(t, .2f) < .1f ? 0xffffff : Ink::CAB) : Ink::PAPER));
    }
  }

  // ---- tricks: score at the upper left, the running combo at the foot, shouts in between ----
  double shown = 0;
  float scoreA = 0, scoreT = 99, multKick = 0;
  int mult = 0;
  float score(const Skater &k, const Snap &s, float dt, float y) {
    double was_ = shown;
    shown = chase(shown, (double)k.score, dt, 60);
    scoreT = shown != was_ || k.cb.on ? 0 : scoreT + dt;
    bool on = s.mode == PM_BOARD || (s.mode == PM_BIKE && scoreT < 8);
    scoreA = damp(scoreA, on ? 1.f : 0.f, 9, dt);
    if (scoreA < .02f) return y;
    Ink::Dim d(ink, scoreA);
    float x = 30 - 30 * (1 - scoreA);
    Fx f = ol(2, Ink::NIGHT, 1);
    f.track = .08f;
    ink.text(FN_CAPS, 14, x, y + 8, C(Ink::CAB), "SCORE", -1, f);
    float q = x + ink.width(FN_CAPS, 14, "SCORE", .08f) + 12;
    if (k.stance < 0 && s.mode == PM_BOARD) {
      float w = ink.width(FN_CAPS, 11.5f, "SWITCH", .06f) + 14;
      ink.box(q, y - 1, w, 18, 5, C(0x7ae0ff));
      Fx g;
      g.track = .06f;
      ink.text(FN_CAPS, 11.5f, q + 7, y + 8.5f, C(Ink::NIGHT), "SWITCH", -1, g);
    }
    std::string n = commas((long)(shown + .5));
    float kick = scoreT == 0 && shown != was_ ? 1.05f : 1;
    ink.text(FN_STEN, 45 * kick, x - 1, y + 42, C(0xffffff), n, -1, ol(3, Ink::NIGHT, 2.5f));
    float h = 72;
    if (k.best > 0) {
      ink.text(FN_BODY, 15, x, y + 77, C(Ink::PAPER), "Best combo", -1, ol(1.8f));
      ink.text(FN_CAPS, 15, x + ink.width(FN_BODY, 15, "Best combo") + 8, y + 77, C(Ink::CAB), commas(k.best), -1, ol(1.8f));
      h = 92;
    }
    take(x, y, std::max(190.f, ink.width(FN_STEN, 45, n)), h);
    return y + h + 10;
  }
  // The combo from yb upwards; returns the height it took.
  float combo(const Skater &k, float yb, float dt) {
    const float X = ink.W * .5f, room = std::min(ink.W - 2 * 236, 780.f);
    int big = -1, prev = -1;
    float held = 0;
    for (int i = 0; i < (int)k.pops.size(); i++)
      if (k.pops[i].size >= 26) {
        prev = big;
        big = i;
      }
    float top = yb;
    if (k.cb.on) {
      int n = (int)k.cb.names.size(), i0 = n - 1;
      std::string line = n ? k.cb.names[n - 1] : "";
      while (i0 > 0 && ink.width(FN_BODY, 18, "...  +  " + k.cb.names[i0 - 1] + "  +  " + line) < room) line = k.cb.names[--i0] + "  +  " + line;
      if (i0 > 0) line = "...  +  " + line;
      if (k.cb.mult != mult) {
        mult = k.cb.mult;
        multKick = 1;
      }
      multKick = damp(multKick, 0, 7, dt);
      std::string base = commas((long)k.cb.base), m = fmt("x%d", k.cb.mult);
      float wb = ink.width(FN_STEN, 37, base), wm = n > 1 ? 16 + ink.width(FN_STEN, 37, m) : 0, x = X - (wb + wm) / 2,
            w = std::max(wb + wm, n > 1 ? ink.width(FN_BODY, 18, line) : 0.f);
      ink.shade(X - w * .5f - 34, yb - 82, w + 68, 86, 30, 26, C(Ink::NIGHT, .52f));
      ink.text(FN_STEN, 37, x, yb - 30, C(Ink::CAB), base, -1, ol(2.8f, Ink::NIGHT, 2));
      if (n > 1) {
        ink.text(FN_STEN, 37 + 13 * multKick, x + wb + 16, yb - 30, C(0xffffff), m, -1, ol(2.8f, Ink::NIGHT, 2));
        ink.text(FN_BODY, 18, X, yb - 65, C(Ink::PAPER), line, 0, ol(1.6f));
      }
      if (k.st == SK_GROUND && !k.manual) {
        float q = sat(k.cb.timer / COMBO_T);
        ink.box(X - 92, yb - 8, 184, 7, 3.5f, C(Ink::NIGHT, .8f));
        if (q > .03f) ink.box(X - 90 * q, yb - 6.5f, 180 * q, 4, 2, C(q < .35f ? Ink::STOP : Ink::GO));
      }
      top = yb - (n > 1 ? 84 : 58);
      take(X - w * .5f - 20, top, w + 40, yb - top);
    } else
      mult = 0;
    auto shout = [&](const Popup &p, float yy, float a, float z) {
      size_t q = p.s.rfind("  +");
      std::string n = p.s.substr(0, q), pt = q == std::string::npos ? "" : p.s.substr(q + 2);
      float w = ink.width(FN_MARK, z, n) + (pt.empty() ? 0 : 12 + ink.width(FN_STEN, z * .74f, pt));
      if (w > room) {
        z *= room / w;
        w = room;
      }
      Ink::Turn r(ink, X, yy, -.03f);
      ink.text(FN_MARK, z, X - w / 2, yy, C(0xfff4d6, a), n, -1, ol(3.4f, Ink::NIGHT, 2.5f));
      if (!pt.empty()) ink.text(FN_STEN, z * .74f, X - w / 2 + ink.width(FN_MARK, z, n) + 12, yy + 1, C(Ink::CAB, a), pt, -1, ol(2.8f, Ink::NIGHT, 2));
    };
    if (big >= 0 && k.bannerKind + 10 * (k.bannerT < .4f) != 13 && k.st != SK_BAIL) {
      auto &p = k.pops[big];
      float in = sat(p.t / .13f), out = sat((p.life - p.t) / .25f), y = top - 24;
      if (prev >= 0 && p.t < .12f) {
        float m = p.t / .12f;
        shout(k.pops[prev], y - 20 - 24 * m, .8f * (1 - m), 30);
      }
      held = in * out;
      shout(p, y, held, 37 * lerp(1.55f, 1, 1 - (1 - in) * (1 - in)));
      if (held > .05f) take(X - 150, y - 24, 300, 48);
    }
    return yb - top;
  }
  float notes(const Skater &k, float y) {  // small remarks under the score
    for (auto &p : k.pops) {
      if (p.size >= 26 || p.s.empty() || k.bannerKind == 3) continue;
      float in = sat(p.t / .14f), a = in * sat((p.life - p.t) / .3f);
      in = 1 - (1 - in) * (1 - in);
      vec4 c = p.col;
      c.w *= a;
      ink.box(30, y - 1, 4, 22, 2, c);
      ink.text(FN_MARK, p.size * .95f, 44 - 26 * (1 - in), y + 10, c, p.s, -1, ol(2.4f, Ink::NIGHT, 1));
      take(30, y - 2, 40 + ink.width(FN_MARK, p.size, p.s), 26);
      y += 30;
    }
    return y;
  }
  void banner(const Skater &k, float y) {  // bank and bail: a word, then the sum
    if (k.bannerT >= 2.1f || k.banner.empty()) return;
    const float X = ink.W * .5f;
    float in = sat(k.bannerT / .13f), out = sat((2.1f - k.bannerT) / .35f), a = in * out;
    bool bail = k.bannerKind == 3, huge = k.bannerKind == 2;
    float z = bail ? 58 : huge ? 74 : 46;
    size_t cut = k.banner.find("  ");
    std::string word = bail || cut == std::string::npos ? k.banner : k.banner.substr(0, cut),
                sum = bail || cut == std::string::npos ? "" : k.banner.substr(cut + 2);
    if (bail)
      for (auto &p : k.pops)
        if (p.s == "COMBO LOST") sum = "Combo lost";
    if (word.empty()) {
      word = sum;
      sum.clear();
      z = 40;
    }
    z *= std::min(1.f, (ink.W - 2 * 236) / ink.width(FN_MARK, z, word)) * (lerp(1.7f, 1, 1 - (1 - in) * (1 - in)) + .06f * sinf(sat(k.bannerT / .3f) * PI));
    y += z * .55f;
    {
      Ink::Turn r(ink, X, y, -.045f);
      float w = ink.width(FN_MARK, z, word);
      if (huge) {
        ink.spray(X, y, w * .62f, C(Ink::STOP, .8f * a), .2f);
        ink.spray(X + w * .28f, y - z * .3f, w * .26f, C(Ink::CAB, .55f * a), .7f);
      }
      ink.text(FN_MARK, z, X, y, C(bail ? 0xff6a4c : huge ? 0xffdf4a : 0xfff4d6, a), word, 0, ol(huge ? 5.5f : 4.2f, Ink::NIGHT, 4));
    }
    take(X - 220, y - z * .6f, 440, z * 1.2f + 40);
    if (!sum.empty()) {
      float a2 = sat((k.bannerT - .10f) / .15f) * out;
      size_t e = sum.find(" = ");
      std::string l = e == std::string::npos ? "" : sum.substr(0, e + 3), r = e == std::string::npos ? sum : sum.substr(e + 3);
      Face rf = bail ? FN_BODY : FN_STEN;
      float wl = ink.width(FN_BODY, 21, l), wr = ink.width(rf, bail ? 23 : 30, r), x = X - (wl + wr) / 2, ys = y + z * .5f + 24;
      ink.text(FN_BODY, 21, x, ys, C(Ink::PAPER, a2), l, -1, ol(2));
      ink.text(rf, bail ? 23 : 30, x + wl, ys, C(bail ? Ink::PAPER : Ink::CAB, a2), r, -1, ol(2.6f, Ink::NIGHT, 1.5f));
    }
  }

  // ---- the job: task and hints at the left, figures at the top, titles and talk in the middle ----
  std::string taskSeen, tipSeen;
  float taskT = 9, taskA = 0, tipA = 0, tipIn = 0;
  std::vector<std::vector<Tok>> tipSet;
  float task(float y, float dt) {
    if (gDash.task != taskSeen) {
      if (!gDash.task.empty()) taskT = 0;
      taskSeen = gDash.task;
    }
    taskT += dt;
    taskA = damp(taskA, gDash.task.empty() ? 0.f : 1.f, 9, dt);
    if (gDash.task.empty() || taskA < .02f) return y;
    const auto l = set(18, gDash.task, 262);
    float w = 0;
    for (auto &q : l) w = std::max(w, lineW(q, 18));
    const float h = 16 + l.size() * 22.f, x = 28 - 30 * (1 - taskA), W_ = w + 58;
    Ink::Dim d(ink, taskA);
    ink.plate(x, y, W_, h, .80f, 7);
    ink.stripes(x, y, 9, h, 0, 11, C(Ink::CAB), C(Ink::NIGHT), 0);
    if (taskT < 1.4f && fmodf(taskT, .28f) < .14f) ink.box(x, y, W_, h, 7, C(Ink::CAB, .28f));
    ink.icon(IC_FLAG, x + 28, y + h * .5f, 20, C(Ink::CAB));
    for (size_t i = 0; i < l.size(); i++) lay(l[i], x + 46, y + 19 + i * 22, 18, C(Ink::PAPER));
    take(x, y, W_, h);
    return y + h + 9;
  }
  // A line of advice with the keys drawn in it. done: ticks it off.
  float tip(float y, float dt, const std::string &s, float left, bool done) {
    if (s != tipSeen && !s.empty()) {
      tipSeen = s;
      tipIn = 0;
      tipSet = set(18, s, 268);
    }
    tipIn += dt;
    bool on = !s.empty() && left > 0;
    tipA = damp(tipA, on ? 1.f : 0.f, 10, dt);
    if (tipA < .02f || tipSet.empty()) return y;
    float w = 0;
    for (auto &l : tipSet) w = std::max(w, lineW(l, 18));
    const float h = 14 + tipSet.size() * 26.f, x = 28 - 30 * (1 - tipA), W_ = w + 30 + (done ? 26 : 0);
    Ink::Dim d(ink, tipA);
    ink.plate(x, y, W_, h, .84f, 7);
    ink.box(x, y + 5, 3.5f, h - 10, 1.7f, C(done ? Ink::GO : Ink::CAB));
    for (size_t i = 0; i < tipSet.size(); i++) lay(tipSet[i], x + 16, y + 20 + i * 26, 18, C(done ? Ink::GO : Ink::PAPER));
    if (done) {
      vec2 c{x + W_ - 22, y + h * .5f};
      ink.line(c + vec2{-6, 0}, c + vec2{-1, 5}, 3.2f, C(Ink::GO));
      ink.line(c + vec2{-2, 5}, c + vec2{8, -6}, 3.2f, C(Ink::GO));
    }
    take(x, y, W_, h);
    return y + h + 9;
  }
  std::string toast;
  float toastT = 9;
  int toastIcon = IC_TAPE;
  int camSeen[2] = {0, 0};
  bool musicSeen = true, seeded = false;
  std::string station, song;
  float tuneT = 9;
  void say(const std::string &s, int icon) {
    toast = s;
    toastIcon = icon;
    toastT = 0;
  }
  float topCentre(const Snap &s, float dt) {
    const float X = ink.W * .5f;
    float y = 20;
    static const char *BM[] = {"CHASE CAMERA", "WIDE CAMERA", "LOW CAMERA"}, *CM[] = {"NORMAL CAMERA", "FAR CAMERA", "HOOD CAMERA"},
                      *FM[] = {"NORMAL CAMERA", "FAR CAMERA", "SHOULDER CAMERA"};
    if (!seeded) {
      camSeen[0] = cam.mode;
      camSeen[1] = mcam.mode;
      musicSeen = snd.music;
      station = gDash.station;
      seeded = true;
    }
    if (cam.mode != camSeen[0] || mcam.mode != camSeen[1]) {
      camSeen[0] = cam.mode;
      camSeen[1] = mcam.mode;
      say(s.mode == PM_BOARD ? BM[cam.mode % 3] : s.mode == PM_CAR ? CM[mcam.mode % 3] : FM[mcam.mode % 3], IC_TAPE);
    }
    if (snd.music != musicSeen) {
      musicSeen = snd.music;
      say(musicSeen ? "MUSIC ON" : "MUSIC OFF", IC_RADIO);
    }
    {
      const bool dial = (hero.mode == PM_CAR || hero.mode == PM_BIKE) && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE;
      gDash.station = dial ? snd.stationName() : "";
      gDash.song = dial ? snd.stationStyle() : "";
    }
    if (gDash.station != station || gDash.song != song) {
      bool st = gDash.station != station;
      station = gDash.station;
      song = gDash.song;
      if (!station.empty() && (st || !song.empty())) tuneT = 0;
    }
    tuneT += dt;
    toastT += dt;
    // timer, counter, meter
    {
      struct Chip {
        int k;
        float w;
      };
      std::vector<Chip> c;
      std::string tm = gDash.timer >= 0 ? fmt("%d:%02d", (int)ceilf(gDash.timer) / 60, (int)ceilf(gDash.timer) % 60) : "",
                  ct = gDash.countMax > 0 ? fmt("%d/%d", gDash.count, gDash.countMax) : fmt("%d", gDash.count);
      if (!tm.empty()) c.push_back({0, digitW(FN_STEN, 31) * 3 + ink.width(FN_STEN, 31, ":") + (gDash.timer > 599 ? digitW(FN_STEN, 31) : 0) + 26});
      if (!gDash.countName.empty()) c.push_back({1, ink.width(FN_CAPS, 14, gDash.countName) + 10 + ink.width(FN_STEN, 25, ct) + 28});
      if (gDash.meter >= 0) c.push_back({2, std::max(130.f, ink.width(FN_CAPS, 12.5f, gDash.meterName)) + 28});
      const float room = ink.W - 2 * 362;
      size_t i = 0;
      while (i < c.size()) {
        size_t e = i;
        float w = -8;
        while (e < c.size() && (e == i || w + c[e].w + 8 <= room)) w += c[e++].w + 8;
        float x = X - w * .5f;
        for (; i < e; i++) {
          const Chip &q = c[i];
          ink.plate(x, y, q.w, 38, .82f, 7);
          take(x, y, q.w, 38);
          if (q.k == 0) {
            bool hot = gDash.timer < 10.01f;
            float z = 31 * (hot ? 1 + .12f * (1 - fmodf(gDash.timer, 1.f)) * (gDash.timer > 0) : 1);
            ink.text(FN_STEN, z, x + q.w * .5f, y + 19.5f, C(hot ? Ink::STOP : 0xffffff), tm, 0);
          }
          if (q.k == 1) {
            ink.text(FN_CAPS, 14, x + 14, y + 19.5f, C(Ink::CAB), gDash.countName);
            ink.text(FN_STEN, 25, x + q.w - 14, y + 19.5f, C(0xffffff), ct, 1);
          }
          if (q.k == 2) {
            ink.text(FN_CAPS, 12.5f, x + 14, y + 11.5f, C(Ink::CAB), gDash.meterName);
            segments(x + 14, y + 21.5f, q.w - 28 - 4, 9, gDash.meter, 14, C(gDash.meter < .25f ? Ink::STOP : Ink::GO), C(0x3a3741));
          }
          x += q.w + 8;
        }
        y += 46;
      }
    }
    if (tuneT < 4 && !station.empty()) {
      float a = sat(tuneT * 5) * sat((4 - tuneT) * 2), w = std::max(ink.width(FN_MARK, 23, station), ink.width(FN_BODY, 15, song)) + 66,
            h = song.empty() ? 36.f : 50.f;
      Ink::Dim d(ink, a);
      ink.plate(X - w * .5f, y, w, h, .82f, 8);
      ink.icon(IC_RADIO, X - w * .5f + 25, y + h * .5f, 27, C(Ink::CAB));
      ink.text(FN_MARK, 23, X - w * .5f + 48, y + (song.empty() ? 18.f : 17.f), C(0xffffff), station);
      if (!song.empty()) ink.text(FN_BODY, 15, X - w * .5f + 48, y + 37, C(Ink::PAPER, .85f), song);
      take(X - w * .5f, y, w, h);
      y += h + 8;
    }
    if (toastT < 1.6f) {
      float a = sat(toastT * 9) * sat((1.6f - toastT) * 4), w = ink.width(FN_CAPS, 15, toast, .06f) + 56;
      Ink::Dim d(ink, a);
      Fx f;
      f.track = .06f;
      ink.plate(X - w * .5f, y, w, 30, .80f, 8);
      ink.icon(toastIcon, X - w * .5f + 21, y + 15, 18, C(Ink::CAB));
      ink.text(FN_CAPS, 15, X - w * .5f + 38, y + 15.5f, C(Ink::PAPER), toast, -1, f);
      take(X - w * .5f, y, w, 30);
      y += 38;
    }
    if (wantT < 2.4f && !hero.busted && !hero.dead) {
      float a = sat(wantT * 8) * sat((2.4f - wantT) * 3);
      bool r = fmodf(t, .36f) < .18f;
      Ink::Dim d(ink, a);
      float w = ink.width(FN_STEN, 44, "WANTED"), z = 44 * lerp(1.5f, 1, sat(wantT * 7));
      y += 28;
      ink.spray(X - w * .42f, y, 60, C(r ? 0xff2d1c : 0x2a55e0, .75f), .3f);
      ink.spray(X + w * .42f, y, 60, C(r ? 0x2a55e0 : 0xff2d1c, .75f), .8f);
      ink.text(FN_STEN, z, X, y, C(0xffffff), "WANTED", 0, ol(3.6f, Ink::NIGHT, 3));
      take(X - w * .5f, y - 26, w, 52);
      y += 32;
    } else if (clearT < 2.2f) {
      float a = sat(clearT * 6) * sat((2.2f - clearT) * 3);
      Ink::Dim d(ink, a);
      y += 20;
      ink.text(FN_STEN, 30, X, y, C(Ink::GO), "YOU LOST THEM", 0, ol(3, Ink::NIGHT, 2));
      take(X - 110, y - 18, 220, 36);
      y += 24;
    }
    return y;
  }
  void title(float dt) {  // MISSION PASSED / $500
    if (gDash.big.empty()) {
      gDash.bigT = 0;
      return;
    }
    auto &b = gDash.big.front();
    float q = gDash.bigT, a = sat(q * 7) * sat((b.dur - q) * 3);
    gDash.bigT += dt;
    if (q >= b.dur) {
      gDash.big.pop_front();
      gDash.bigT = 0;
      return;
    }
    const float X = ink.W * .5f, y = ink.H * .37f, room = ink.W * .82f;
    float z = 86, w = ink.width(FN_STEN, z, b.a);
    if (w > room) {
      z *= room / w;
      w = room;
    }
    z *= lerp(1.6f, 1, smooth(0, .16f, q));
    Ink::Dim d(ink, a);
    Ink::Turn r(ink, X, y, -.03f);
    Fx f = ol(6, Ink::NIGHT, 5);
    f.wear = 1.1f;
    ink.shade(X - w * .5f - 60, y - z * .7f, w + 120, z * 1.5f, 60, 50, C(Ink::NIGHT, .42f));
    ink.text(FN_STEN, z, X, y, C(b.col), b.a, 0, f);
    if (!b.b.empty()) {
      float in = smooth(.12f, .42f, q), z2 = 28, w2 = ink.width(FN_CAPS, z2, b.b);
      if (w2 > room) {
        z2 *= room / w2;
        w2 = room;
      }
      float yy = y + 74;
      ink.brush(X - w2 * .5f - 44, yy - 31, w2 + 88, 62, C(Ink::PAPER), .45f, .97f * in);
      ink.text(FN_CAPS, z2, X, yy, C(Ink::NIGHT, smooth(.25f, .4f, q)), b.b, 0);
    }
    take(X - w * .5f, y - 60, w, 170);
  }
  float talk(float yb, float dt) {  // subtitles, from yb upwards; returns the height
    if (gDash.line.empty()) {
      gDash.lineT = 0;
      return 0;
    }
    auto &l = gDash.line.front();
    float q = gDash.lineT, a = sat(q * 9) * sat((l.dur - q) * 7);
    gDash.lineT += dt;
    if (q >= l.dur) {
      gDash.line.pop_front();
      gDash.lineT = 0;
      return 0;
    }
    const float X = ink.W * .5f, z = 22, room = std::min(ink.W - 2 * 240, 760.f), ww = l.who.empty() ? 0 : ink.width(FN_CAPS, z * .92f, l.who + ":") + 9;
    auto v = ink.even(FN_BODY, z, l.text, room - ww);
    if (v.empty()) return 0;
    float h = v.size() * 27.f + 8, wide = 0;
    for (size_t i = 0; i < v.size(); i++) wide = std::max(wide, ink.width(FN_BODY, z, v[i]) + (i ? 0 : ww));
    ink.shade(X - wide * .5f - 26, yb - h - 4, wide + 52, h + 8, 18, 16, C(Ink::NIGHT, .55f * a));
    for (size_t i = 0; i < v.size(); i++) {
      float w = ink.width(FN_BODY, z, v[i]) + (i ? 0 : ww), x = X - w * .5f, y = yb - h + 17 + i * 27;
      if (!i && ww > 0) {
        ink.text(FN_CAPS, z * .92f, x, y, C(Ink::CAB, a), l.who + ":", -1, ol(2));
        x += ww;
      }
      ink.text(FN_BODY, z, x, y, C(0xffffff, a), v[i], -1, ol(2));
    }
    take(X - wide * .5f, yb - h, wide, h);
    return h + 6;
  }

  // ---- first steps on the board, one at a time; each line goes away as soon as it has been done ----
  float hintT = 0, hintDone = 0;
  int hint = 0;
  unsigned did = 0;
  std::string coach(const Skater &k, const Snap &s, float dt, bool &done) {
    static const char *H1[] = {"Press W to push", "Hold SPACE to crouch, let go to ollie", "Press J in the air for a kickflip",
                               "Land an ollie on a rail or ledge to grind it"};
    const int N = 4;
    if (len(s.vel) > 3) did |= 1;
    if (k.st == SK_AIR && k.popped) did |= 2;
    if (k.flip) did |= 4;
    if (k.st == SK_GRIND) did |= 8;
    done = false;
    if (hint >= N || s.mode != PM_BOARD) return "";
    if (hintT > 22 && hintDone <= 0) {
      hintT = 0;
      if (++hint >= N) return "";
    }  // he has read it by now
    if (hintDone > 0 || (did >> hint & 1)) {
      hintDone += dt;
      if (hintDone > .9f || hintT < .3f) {
        hintDone = 0;
        hintT = 0;
        hint++;
        while (hint < N && (did >> hint & 1)) hint++;
        if (hint >= N) return "";
      }
    }
    bool away = k.cb.on || k.st == SK_BAIL || k.bannerT < 2;
    if (!away) hintT += dt;
    done = hintDone > 0;
    return away || hintT < .6f ? "" : H1[hint];
  }

  // ---- and a few things worth knowing, each told twice at most and never again once it has been done ----
  enum { L_SWIM, L_HURT, L_SPRAY, L_GUN, L_WALL, L_CAR, L_RADIO, L_BIKE, L_MANUAL, L_MAP, L_N };
  struct Lesson {
    const char *s;
    bool done;
    int told;
    float at;
  };
  Lesson book[L_N] = {{"Swim to a bank or a wall, press SPACE to climb out", false, 0, -999},
                      {"Hurt? Eat a hot dog from a cart", false, 0, -999},
                      {"A spray shop takes the stars off. Look for the blue can on the map", false, 0, -999},
                      {"Hold Q to aim, press J to fire. [1] to [4] change weapons", false, 0, -999},
                      {"Press SPACE at a wall or a fence to climb it", false, 0, -999},
                      {"Press F next to any car to take it", false, 0, -999},
                      {"Press B for the next radio station", false, 0, -999},
                      {"In the air: [S] [W] flip the bike, [J] [K] [L] are tricks", false, 0, -999},
                      {"Hold SHIFT when you land: a manual keeps the combo going", false, 0, -999},
                      {"Press M for the city map: jobs, shops, your own pin", false, 0, -999}};
  int lesson = -1;
  float lessonT = 0, quiet = 0, wallT = 0;
  std::string heard;
  std::string teach(const Skater &k, const Snap &s, float dt, bool &done) {
    const bool foot = s.mode == PM_FOOT, wall = foot && !book[L_WALL].done && len(player.hv) < .5f && [] {
      Player::Ledge l;
      return player.findLedge(yawDir(hero.yaw), .7f, 2.35f, l);
    }();
    wallT = wall ? wallT + dt : 0;
    if (!hero.riding())
      heard.clear();
    else if (modeT > 1.5f) {
      if (!heard.empty() && station != heard) book[L_RADIO].done = true;
      heard = station;
    }
    if (hero.riding()) book[L_CAR].done = true;
    if (hero.aim > .6f && gun()) book[L_GUN].done = true;
    if (foot && (player.act == Player::A_CLIMB || player.act == Player::A_FENCE || player.act == Player::A_VAULT)) book[L_WALL].done = true;
    if (k.manual) book[L_MANUAL].done = true;
    if (foot && book[L_SWIM].told) book[L_SWIM].done = true;
    const bool on[L_N] = {s.mode == PM_SWIM && modeT > 2.5f,
                          hero.hp < .45f && !hero.riding(),
                          hero.stars() > 0 && s.mode == PM_CAR && wantT > 14,
                          foot && gun(),
                          wallT > .5f,
                          foot && modeT > 7 && player.nearVeh < 0,
                          !heard.empty() && modeT > 7,
                          s.mode == PM_BIKE && modeT > 16,
                          s.mode == PM_BOARD && hint > 3 && modeT > 9,
                          playT > 75 && gDash.task.empty() && !hero.heat};
    quiet -= dt;
    done = false;
    if (lesson < 0) {
      if (quiet < 0)
        for (int i = 0; i < L_N && lesson < 0; i++)
          if (on[i] && !book[i].done && book[i].told < 2 && playT - book[i].at > 150) {
            lesson = i;
            lessonT = 0;
            book[i].told++;
            book[i].at = playT;
          }
      if (lesson < 0) return "";
    }
    Lesson &q = book[lesson];
    lessonT = q.done ? std::max(7.f, lessonT) + dt : lessonT + dt;
    done = q.done;
    if (lessonT > (done ? 7.9f : 7.f) || (!done && !on[lesson] && lessonT > 1.5f)) {
      lesson = -1;
      quiet = 20;
    }
    return q.s;
  }

  // ---- people talking ----
  void bubbles(const Snap &s, const View &v) {
    struct B {
      float x, y, z, w, a, d;
      const char *s;
    };
    std::vector<B> b;
    for (int i = 0; i < NPC_ALL; i++) {
      const auto &n = life.npc[i];
      if (!n.say || n.sayT <= 0) continue;
      float d = len(n.p - v.eye);
      if (d > 17) continue;
      float x, y;
      if (!project(s.npc[i].p + vec3{0, 2.08f, 0}, x, y)) continue;
      float z = clampf(132 / d, 15, 20), w = ink.width(FN_BODY, z, n.say) + z * 1.4f;
      if (x < 20 || x > ink.W - 20 || y < 70 || y > ink.H - 60) continue;
      b.push_back({clampf(x, w * .5f + 10, ink.W - w * .5f - 10), y, z, w, sat(n.sayT * 4) * sat((17 - d) * .4f), d, n.say});
    }
    std::sort(b.begin(), b.end(), [](const B &p, const B &q) { return p.d < q.d; });
    std::vector<Box> held = was;
    int shown_ = 0;
    for (auto &q : b) {
      if (shown_ >= 3) break;
      float h = q.z * 1.7f, x = q.x - q.w * .5f, y = q.y - h;
      bool hit = false;
      for (auto &o : held) hit |= x < o.x + o.w + 4 && o.x < x + q.w + 4 && y < o.y + o.h + 4 && o.y < y + h + 12;
      if (hit) continue;
      vec3 to = v.eye;
      float L;
      {
        vec3 td{0, 0, 0};
        int k = 0;
        for (int i = 0; i < NPC_N; i++)
          if (life.npc[i].say == q.s && fabsf(len(life.npc[i].p - v.eye) - q.d) < .01f) k = i;
        td = s.npc[k].p + vec3{0, 1.6f, 0} - to;
        L = len(td);
        if (::W.ray(to, td / L, L) < L - .5f) continue;
      }
      held.push_back({x, y, q.w, h + 8});
      shown_++;
      Ink::Dim d(ink, q.a);
      ink.shade(x, y + 2, q.w, h, h * .4f, 5, C(0, .35f));
      ink.poly({{q.x - 7, q.y - 2}, {q.x + 7, q.y - 2}, {q.x - 1, q.y + 9}}, C(0xfffdf4));
      ink.box(x, y, q.w, h, h * .4f, C(0xfffdf4));
      ink.text(FN_BODY, q.z, q.x, y + h * .52f, C(0x17141f), q.s, 0);
    }
  }

  // ---- one frame ----
  float playT = 0, modeT = 0, sceneA = 0, stripA = 1, promptT = 0, prompts = 0, rideA = 0, stillT = 0;
  int guideWas = -1;
  long promptOf = -1, hushed = -1;
  std::string rideName;
  bool stealing = false;
  void live(const Skater &k, const Snap &s, const View &v, float dt) {
    t += dt;
    playT += dt;
    vec3 f = norm(v.at - v.eye);
    VP = mPersp(v.fov, ink.W / ink.H, R.nearZ, R.farZ) * mLook(v.eye, v.at, qrot(qaxis(f, v.roll), v.up));
    const float H = ink.H, X = ink.W * .5f;
    helpA = damp(helpA, help ? 1.f : 0.f, 14, dt);
    was.swap(busy);
    busy.clear();
    int g = guide(s.mode, s.veh);
    if (g != guideWas) {
      modeT = 0;
      guideWas = g;
    }
    modeT += dt;
    stillT = len(s.vel) > .4f ? 0 : stillT + dt;
    // while people talk to him there is only the picture, the bars of a film and the words
    sceneA = damp(sceneA, missions.talking() ? 1.f : 0.f, missions.talking() ? 12 : 7, dt);
    if (sceneA > .01f) {
      const float b = H * .085f * sceneA;
      ink.box(0, 0, ink.W, b, 0, C(0));
      ink.box(0, H - b, ink.W, b, 0, C(0));
      if (missions.talking()) {
        talk(H - b - 10, dt);
        const char *m = "Next";
        float x = ink.W - 40 - ink.width(FN_BODY, 17, m);
        Ink::Dim d(ink, sat(sceneA * 2 - 1));
        ink.text(FN_BODY, 17, x, H - b * .5f, C(Ink::PAPER), m);
        ink.key(x - 7 - ink.keyW("SPACE", 13), H - b * .5f, "SPACE", 13);
        return;
      }
    }
    bubbles(s, v);
    bool over = hero.dead || hero.busted;
    Ink::Dim all(ink, over ? sat(1 - hero.deadT * 2.5f) : 1);
    corner(dt);
    dial(s, dt);
    float yc;
    {
      Ink::Dim calm(ink, 1 - helpA);
      place(s, dt);
      yc = topCentre(s, dt);
    }
    // left column. Advice waits while a big title needs the room
    {
      float y = score(k, s, dt, 24);
      Ink::Dim calm(ink, 1 - helpA);
      y = task(y, dt);
      const bool wait = !gDash.big.empty() && y > 122;
      bool done = false;
      std::string line;
      float left = 1;
      if (wait)
        line.clear();
      else if (gDash.tipT > 0) {
        gDash.tipT -= dt;
        line = gDash.tip;
        left = gDash.tipT;
      } else {
        line = coach(k, s, dt, done);
        if (line.empty() && !over) line = teach(k, s, dt, done);
      }
      y = tip(y, dt, line, left, done);
      float age = (float)(k.tick - k.last.t1) / 120;
      if (age > .15f && k.last.valid && k.last.t1 != promptOf) {
        promptOf = k.last.t1;
        prompts++;
      }
      if (gDash.tipT > 0 && !gDash.tip.compare(0, 3, "Z: ")) hushed = k.last.t1;
      bool show = k.last.valid && hushed != k.last.t1 && age > .15f && age < (prompts > 6 && k.last.pts < 500 ? 0.f : 9.f) &&
                  (k.st == SK_GROUND || k.st == SK_BAIL) && !over && !wait;
      promptT = damp(promptT, show ? 1.f : 0.f, 10, dt);
      if (promptT > .02f) {
        const char *m = k.last.bail ? "Watch the slam" : "Watch it again";
        float x = 28 - 40 * (1 - promptT), w = 58 + ink.width(FN_BODY, 18, m);
        Ink::Dim d(ink, promptT);
        ink.plate(x, y, w, 34, .80f, 8);
        ink.key(x + 12, y + 17, "Z", 15, fmodf(t, 1.f) < .5f ? Ink::PAPER : Ink::CAB);
        ink.text(FN_BODY, 18, x + 46, y + 17.5f, C(0xffffff), m);
        take(x, y, w, 34);
        y += 43;
      }
      notes(k, y + 2);
    }
    // from the foot of the screen upwards
    float yb = H - 14;
    bool strips = (playT < 240 || modeT < 20 || stillT > 6) && !over;
    stripA = damp(stripA, strips ? 1.f : 0.f, 6, dt);
    const float side = 28 + 168 + 14, dialSide = dialA > .5f ? side + (s.mode == PM_CAR ? 58 : 0) : 28;
    float x0 = side, x1 = ink.W - dialSide;
    if (stripA > .02f) {
      Ink::Dim d(ink, stripA);
      std::vector<KeyRow> row = keySheet(g).brief;
      if (g == GU_FOOT && hero.weapon)
        for (size_t i = 0; i < row.size(); i++)
          if (!strcmp(row[i].d, "Punch")) {
            row[i].d = gun() ? "Fire" : "Swing";
            if (gun()) row.insert(row.begin() + (long)i + 1, {"Q", "Aim"});
            break;
          }
      if (g == GU_CAR && s.veh >= 0 && cars.v[s.veh].kind == VK_POLICE)
        for (auto &r : row)
          if (!strcmp(r.d, "Horn")) r.d = "Siren";
      strip((x0 + x1) * .5f, yb - 15 + 20 * (1 - stripA), x1 - x0, row);
      yb -= 38 * stripA;
    }
    {
      Ink::Dim calm(ink, 1 - helpA);
      yb -= talk(yb, dt);
      int nv = missions.pull >= 0 && missions.reach(missions.pull) ? missions.pull : player.nearVeh;
      bool ride = nv >= 0 && nv < VEH_MAX && cars.v[nv].on && (s.mode == PM_FOOT || s.mode == PM_BOARD || s.mode == PM_SWIM) && !over;
      if (ride) {
        rideName = cars.v[nv].s().name;
        stealing = cars.v[nv].driver > 0;
      }
      rideA = damp(rideA, ride ? 1.f : 0.f, 12, dt);
      if (rideA > .02f) {
        Ink::Dim d(ink, rideA);
        std::string m = std::string(stealing ? "Steal the " : "Take the ") + rideName;
        float w = ink.width(FN_BODY, 19, m) + 58;
        ink.plate(X - w * .5f, yb - 36, w, 34, .82f, 8);
        ink.key(X - w * .5f + 12, yb - 19, "F", 15.5f, Ink::CAB);
        ink.text(FN_BODY, 19, X - w * .5f + 46, yb - 18.5f, C(0xffffff), m);
        take(X - w * .5f, yb - 36, w, 34);
        yb -= 42 * rideA;
      }
      around(k, s);
      combo(k, yb - 4, dt);
      if (gDash.big.empty()) banner(k, yc + 14);
      title(dt);
    }
    sheet(g, helpA);
    if (replay.back < .32f) {
      float b = H * .085f * (1 - smooth(0, .3f, replay.back));
      ink.box(0, 0, ink.W, b, 0, C(0));
      ink.box(0, H - b, ink.W, b, 0, C(0));
    }  // the replay's bars slide away
  }
  // Knocked out or arrested: over everything, the black included.
  void ending() {
    if (!(hero.dead || hero.busted)) return;
    const float q = hero.deadT, X = ink.W * .5f, y = ink.H * .245f, a = sat((q - .35f) * 6) * sat((3.85f - q) * 5);
    if (a < .01f) return;
    Ink::Dim d(ink, a);
    float z = 138 * lerp(1.5f, 1, smooth(.35f, .55f, q)) * (1 + .02f * q);
    if (hero.busted) {
      bool r = fmodf(q, .5f) < .25f;
      float w = ink.width(FN_STEN, 138, "BUSTED");
      ink.box(0, y - 74, ink.W, 148, 0, C(Ink::NIGHT, .72f));
      ink.stripes(0, y - 86, ink.W, 14, 0, 28, C(Ink::PAPER), C(0x2247c4), q * .6f);
      ink.stripes(0, y + 72, ink.W, 14, 0, 28, C(Ink::PAPER), C(0x2247c4), -q * .6f);
      ink.spray(X - w * .5f - 30, y, 150, C(r ? 0xff2d1c : 0x2a55e0, .85f), .3f);
      ink.spray(X + w * .5f + 30, y, 150, C(r ? 0x2a55e0 : 0xff2d1c, .85f), .8f);
      Fx f = ol(7, Ink::NIGHT, 6);
      f.wear = 1.6f;
      ink.text(FN_STEN, z, X, y, C(0xffffff), "BUSTED", 0, f);
    } else {
      Ink::Turn r(ink, X, y, -.05f);
      float w = ink.width(FN_STEN, 138, "WIPED OUT");
      ink.brush(X - w * .5f - 70, y - 92, w + 140, 184, C(Ink::STOP), .52f, .98f * smooth(.3f, .7f, q));
      ink.spray(X + w * .44f, y - 60, 110, C(Ink::CAB, .7f), .6f);
      Fx f = ol(7, Ink::NIGHT, 6);
      f.wear = 2.2f;
      ink.text(FN_STEN, z, X, y, C(Ink::PAPER), "WIPED OUT", 0, f);
    }
    const auto &r = player.refuge(hero.p, hero.busted);
    std::string n = std::string("NEXT STOP:  ") + r.name;
    float b = sat((q - 1.1f) * 4);
    ink.text(FN_CAPS, 22, X, y + 128, C(Ink::PAPER, b), n, 0, ol(2.4f));
  }
  void tape(const Replay &r, float dt) {  // camcorder overlay
    t += dt;
    helpA = damp(helpA, help ? 1.f : 0.f, 14, dt);
    const float W_ = ink.W, H = ink.H, b = H * .085f * smooth(0, .28f, r.total), a = smooth(.12f, .4f, r.total), x = 40, my = H - b * .5f;
    ink.box(0, 0, W_, b, 0, C(0));
    ink.box(0, H - b, W_, b, 0, C(0));
    Ink::Dim dm(ink, a);
    const vec4 w = C(0xf4f4ee, .92f);
    const Fx o = ol(2, 0x101010, 1);
    const Shot &s = r.shots[r.cur];
    float sp = std::max(.05f, s.speed);
    bool slow = sp < .67f;
    float yt = b + 28, xs = x + ink.width(FN_TAPE, 22, slow ? "SLOW" : "PLAY") + 12;
    ink.text(FN_TAPE, 22, x, yt, w, slow ? "SLOW" : "PLAY", -1, o);
    if (slow) {
      ink.box(xs, yt - 8, 4.5f, 16, 0, w);
      xs += 9;
    }
    ink.poly({{xs, yt - 8}, {xs + 14, yt}, {xs, yt + 8}}, w);
    ink.text(FN_TAPE, 22, W_ - x, yt, w, slow ? fmt("1/%d", (int)roundf(1 / sp)) : "SP", 1, o);
    int sec = 1187 + (int)(r.t / 120), m = (int)(fmodf(gEnv.hour + 24, 24.f) * 60), hh = m / 60 % 12;
    ink.text(FN_TAPE, 22, x, H - b - 47, w, fmt("%s %d:%02d", m >= 720 ? "PM" : "AM", hh ? hh : 12, m % 60), -1, o);
    ink.text(FN_TAPE, 22, x, H - b - 20, w, "OCT 12 2002", -1, o);
    ink.text(FN_TAPE, 22, W_ - x, H - b - 20, w, fmt("0:%02d:%02d:%02d", sec / 60 % 60, sec % 60, (int)(fmod(r.t, 120) / 4)), 1, o);
    // caption bar: what it was, how to leave
    static const char *back[] = {"Walk on", "Skate on", "Drive on", "Ride on", "Back", "Swim on", "Back"};
    const char *go_ = back[std::max(0, std::min(6, r.snap.mode))];
    std::string pts = !r.tag.empty() ? r.tag : r.rec.bail ? "SLAM" : r.rec.pts > 0 ? commas(r.rec.pts) + " PTS" : "REPLAY";
    ink.text(FN_STEN, 24, x, my, C(r.rec.bail ? 0xff6a4c : Ink::CAB), pts);
    float q = W_ - x;
    for (auto &e : {KeyRow{"Z", "New angles"}, KeyRow{"SPACE", go_}}) {
      q -= ink.width(FN_BODY, 17, e.d);
      ink.text(FN_BODY, 17, q, my, C(Ink::PAPER), e.d);
      q -= 7 + ink.keyW(e.k, 13);
      ink.key(q, my, e.k, 13);
      q -= 20;
    }
    float x0 = x + ink.width(FN_STEN, 24, pts) + 24, x1 = q - 4, z = 29, fw = ink.width(FN_MARK, z, r.rec.title), side = std::max(x0, W_ - x1);
    bool mid = fw < W_ - 2 * side;
    float room = mid ? W_ - 2 * side : x1 - x0;
    if (!r.rec.title.empty()) ink.fit(FN_MARK, z, mid ? W_ * .5f : (x0 + x1) * .5f, my, C(0xfff4d6), r.rec.title, room, 0);
    sheet(GU_TAPE, helpA);
  }
};
static Hud hud;
