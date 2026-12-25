// ============================================================================
//  21. CITY PLAN
//      One drawing of the whole city as soft-edged polygons, built once from
//      gMap, turned and scaled on the GPU. The radar is a round window onto it,
//      the big map the same drawing with names, a legend and a pin.
// ============================================================================
#include <future>

static const char *VS_PLAN = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aN; layout(location=2) in vec3 aW; layout(location=3) in vec4 aC; uniform vec2 uX,uY,uO,uScr; uniform float uPpm; out vec4 vC;
void main(){ vec2 q=aP+aN*(max(aW.x,aW.y/uPpm)+(aW.z-.5)/uPpm),s=vec2(dot(uX,q),dot(uY,q))+uO; vC=vec4(aC.rgb,aC.a*(1.-aW.z)); gl_Position=vec4(s.x/uScr.x*2.-1.,1.-s.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_PLAN = R"GLSL(
in vec4 vC; out vec4 o; uniform vec3 uRound; void main(){ o=vC; if(uRound.z>0.) o.a*=clamp(uRound.z-distance(gl_FragCoord.xy,uRound.xy)+.5,0.,1.); }
)GLSL";

struct Chart {
  struct V {
    float x, z, nx, nz, w, least, out;
    uint8_t c[4];
  };  // the corner moves along n by w metres, by `least` pixels at the least, and half a pixel in or out for the soft edge
  static constexpr unsigned WATER = 0x16384a, ROAD = 0x9b958d, WALK = 0x4b4850, LAND = 0x46444b, GREEN = 0x3c6334, SAND = 0x7d6c4a, WAY = 0xfbb51c,
                            HOT = 0xd9b98a;
  std::vector<V> vb;
  GLuint vao = 0, vbo = 0, rao = 0, rbo = 0;
  GLsizei n = 0, rn = 0;
  Prog prog;
  struct Part {
    vec2 c;
    float r;
    GLint first;
    GLsizei n;
  };
  std::vector<Part> part;
  std::vector<GLint> from;
  std::vector<GLsizei> many;
  struct Mark {
    const char *name;
    vec2 p;
    int tier;
  };
  std::vector<Mark> marks;
  std::vector<Blip> fixed;  // names on the big map; places that are always on it

  // ---- drawing it ----
  void put(vec2 p, vec2 q, float w, float least, float out, vec4 c) {
    V v{p.x, p.y, q.x, q.y, w, least, out, {Ink::b8(c.x), Ink::b8(c.y), Ink::b8(c.z), Ink::b8(c.w)}};
    vb.push_back(v);
  }
  void fill(const Poly &q, vec4 c) {
    const size_t N = q.size();
    if (N < 3) return;
    float s = polyArea(q) > 0 ? 1.f : -1.f;
    std::vector<vec2> u(N);
    vec2 m{0, 0};
    for (size_t i = 0; i < N; i++) {
      m = m + q[i] * (1.f / N);
      vec2 a = norm(q[i] - q[(i + N - 1) % N]), b = norm(q[(i + 1) % N] - q[i]), k = norm(vec2{a.y + b.y, -a.x - b.x} * s);
      u[i] = k * (1 / std::max(.4f, dot(k, vec2{b.y, -b.x} * s)));
    }
    for (size_t i = 0; i < N; i++) {
      size_t j = (i + 1) % N;
      put(m, {0, 0}, 0, 0, 0, c);
      put(q[i], u[i], 0, 0, 0, c);
      put(q[j], u[j], 0, 0, 0, c);
      for (int k : {0, 1, 2, 0, 2, 3}) {
        bool a = k == 0 || k == 3;
        put(q[a ? i : j], u[a ? i : j], 0, 0, k > 1 ? 1.f : 0.f, c);
      }
    }
  }
  void rect(float x0, float z0, float x1, float z1, vec4 c) { fill({{x0, z0}, {x1, z0}, {x1, z1}, {x0, z1}}, c); }
  void disc(float x, float z, float r, vec4 c, float ry = -1) {
    Poly q;
    for (int i = 0; i < 28; i++) q.push_back({x + r * cosf(TAU * i / 28), z + (ry > 0 ? ry : r) * sinf(TAU * i / 28)});
    fill(q, c);
  }
  void band(const std::vector<vec2> &p, float hw, float least, vec4 c) {
    const size_t N = p.size();
    if (N < 2) return;
    std::vector<vec2> u(N);
    for (size_t i = 0; i < N; i++) {
      vec2 a = norm(p[std::max<size_t>(i, 1)] - p[std::max<size_t>(i, 1) - 1]), b = norm(p[std::min(i + 1, N - 1)] - p[std::min(i + 1, N - 1) - 1]),
           k = norm(vec2{-a.y - b.y, a.x + b.x});
      u[i] = k * (1 / std::max(.5f, dot(k, vec2{-b.y, b.x})));
    }
    for (size_t i = 0; i + 1 < N; i++) {
      vec2 a = p[i], b = p[i + 1], ua = u[i], ub = u[i + 1];
      put(a, ua, hw, least, 0, c);
      put(b, ub, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua, hw, least, 0, c);
      put(b, ub * -1.f, hw, least, 0, c);
      put(a, ua * -1.f, hw, least, 0, c);
      for (float s : {1.f, -1.f})
        for (int k : {0, 1, 2, 0, 2, 3}) {
          bool e = k == 0 || k == 3;
          put(e ? a : b, (e ? ua : ub) * s, hw, least, k > 1 ? 1.f : 0.f, c);
        }
    }
  }
  static std::vector<vec2> flatten(const std::vector<vec3> &p, float ext = 0) {
    std::vector<vec2> o;
    for (vec3 v : p)
      if (o.empty() || len(vec2{v.x, v.z} - o.back()) > .5f) o.push_back({v.x, v.z});
    if (ext > 0 && o.size() > 1) {
      o.front() = o.front() - norm(o[1] - o[0]) * ext;
      size_t k = o.size() - 1;
      o[k] = o[k] + norm(o[k] - o[k - 1]) * ext;
    }
    return o;
  }

  void build() {
    auto C = [](unsigned h, float a = 1) { return Ink::C(h, a); };
    const float FAR = 4200;
    const vec4 road = C(ROAD), walk = C(WALK), dim = C(0x403e46);
    // the land, with streets in it and blocks laid on top; beyond the edge of play the grid goes on, fainter
    rect(SHORE_W, -FAR, SHORE_E, FAR, C(0x5b5860));
    rect(SHORE_W, stZ(ST_HI) - 6, SHORE_E, stZ(ST_LO) + 6, road);
    rect(SHORE_E + 235, -FAR, FAR, FAR, C(0x3f3d44));
    for (int i = -1; i < AV_N; i++)
      for (int k = 21; k < 86; k++) {
        if (k >= ST_LO && k < ST_HI) continue;
        float x0 = i < 0 ? SHORE_W + 6 : avX(i) + 9, x1 = i + 1 < AV_N ? avX(i + 1) - 9 : SHORE_E - 24;
        if (x0 > x1 || (i >= A8 && i < A5 && k >= 59)) continue;
        rect(x0, stZ(k + 1) + 6, x1, stZ(k) - 6, dim);
      }
    rect(SHORE_W, stZ(ST_HI) - 6, avX(A12) - 13, stZ(ST_LO) + 6, walk);
    rect(avX(A1) + 8, stZ(ST_HI) - 6, EDR_X - EDR_HW, stZ(ST_LO) + 6, C(0x44424a));
    for (int k : {59, 42, 34}) rect(avX(A1), stZ(k) - 9, EDR_X, stZ(k) + 9, road);
    rect(PARK_X0, -FAR, PARK_X1, PARK_Z1, C(GREEN));
    disc(POND.x, POND.y, POND_R, C(WATER));
    {
      static const vec2 lawn[] = {{360, -1000}, {470, -1120}, {600, -1230}, {390, -1260}, {700, -1150}};
      for (vec2 q : lawn) disc(q.x, q.y, 34, C(0x4c7a40), 24);
      std::vector<vec2> w;
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(300, 760, t), -950 - 90 * sinf(t * PI * 1.6f) - 60 * t});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({420 + 60 * sinf(t * 5), lerp(-935, -1420, t)});
      }
      band(w, 2.2f, .8f, C(0x8a8a68));
      w.clear();
      for (int i = 0; i <= 40; i++) {
        float t = i / 40.f;
        w.push_back({lerp(770, 300, t), -1180 - 60 * sinf(t * 6)});
      }
      band(w, 5, .9f, C(0x9a9484));
    }
    cut({0, 0}, 1e9f);
    // blocks and what stands on them
    std::vector<std::vector<Kit::Lot>> lots(gMap.block.size());
    World::parallel((int)gMap.block.size(), [&](int i) { lots[i] = Kit::plan(gMap.block[i]); });
    for (size_t i = 0; i < gMap.block.size(); i++) {
      const Block &b = gMap.block[i];
      if (b.special == BK_PARK) continue;
      if (b.special != BK_BRYANT)
        for (auto &p : b.pad) fill(p, walk);
      for (auto &l : lots[i]) {
        float k = sat(l.H / 150);
        fill(insetPoly(l.p, [](vec2) { return .5f; }), Ink::lit(C(0x2a2930), 1 + .75f * k));
      }
      if (b.special != BK_CITY && b.special != BK_SKATE) special(b);
      cut({(b.x0 + b.x1) * .5f, (b.z0 + b.z1) * .5f}, 120);
    }
    rect(-80, stZ(47) - 6, 80, stZ(47) + 6, C(0x6d6455));  // the skate block has no traffic
    for (int i = 1; i < 4; i++) {
      vec4 c = C(0x2b5a70, .75f - i * .17f);
      float o = 9.f * i;
      band({{SHORE_W - o, -FAR}, {SHORE_W - o, FAR}}, .7f, .5f, c);
      band({{SHORE_E + o, -FAR}, {SHORE_E + o, FAR}}, .7f, .5f, c);
      band({{SHORE_E + 235 - o, -FAR}, {SHORE_E + 235 - o, FAR}}, .7f, .5f, c);
      band({{NJ_SHORE + o, -FAR},
            {NJ_SHORE + o, YARD_Z0 - o},
            {YARD_X + o, YARD_Z0 - o},
            {YARD_X + o, YARD_Z1 + o},
            {NJ_SHORE + o, YARD_Z1 + o},
            {NJ_SHORE + o, FAR}},
           .7f, .5f, c);
    }  // lines in the water along the banks
    // the shore: piers, the ship, the ferry docks
    struct P {
      float x, z0, z1;
      int k;
    };
    static const P pier[] = {{-606, -902, -866, 1}, {-700, -676, -618, 1}, {-700, -314, -232, 1}, {-556, -140, -124, 0}, {-700, 2, 23, 0},
                             {-650, 168, 214, 2},   {-590, 262, 274, 0},   {-560, 320, 331, 0},   {-520, 414, 424, 0},   {-540, 466, 524, 1},
                             {-630, 618, 676, 0},   {-690, 772, 830, 2},   {-566, 926, 966, 0},   {-600, 1000, 1050, 1}};
    for (auto &p : pier) {
      rect(p.x, p.z0, SHORE_W + 1, p.z1, C(0x5a5650));
      if (p.k == 1) rect(p.x + 6, p.z0 + 5, SHORE_W - 14, p.z1 - 5, C(0x35333a));
      if (p.k == 2) rect(p.x + 8, p.z0 + 6, SHORE_W - 40, p.z1 - 6, C(GREEN));
    }
    fill({{-488, 30}, {-618, 27}, {-690, 37}, {-702, 40}, {-702, 52}, {-690, 56}, {-638, 67}, {-512, 67}, {-488, 61}}, C(0x5c666e));
    for (vec2 h : {vec2{-502, 948}, vec2{-525, 948}, vec2{-548, 948}}) disc(h.x, h.y, 7, C(0x2c2b31));
    // New Jersey: the bank, the cliff, the town, the quarry
    Poly low = {{NJ_TOP - 10, -FAR}, {NJ_SHORE, -FAR}, {NJ_SHORE, FAR}, {NJ_TOP - 10, FAR}};
    fill(low, C(0x4f5146));
    rect(NJ_SHORE - 1, YARD_Z0, YARD_X, YARD_Z1, C(0x5a5650));
    rect(NJ_SHORE, 482, YARD_X - 30, 545, C(0x474349));
    rect(NJ_SHORE, 636, YARD_X - 60, 694, C(0x474349));
    fill({{-1147, 594}, {-1121, 594}, {-1121, 822}, {-1134, 846}, {-1147, 822}}, C(0x6b3a34));
    for (vec4 j : {vec4{-1186, -452, -446, 0}, vec4{-1186, -402, -396, 0}, vec4{-1186, -352, -346, 0}}) rect(NJ_SHORE, j.y, j.x, j.z, C(0x5a5650));
    rect(-1290, -232, -1273, -98, C(0x35333a));
    rect(-1289, -694, -1273, -590, C(0x35333a));
    rect(-1290, 270, -1274, 400, C(0x35333a));
    for (int i = 0; i < 6; i++) disc(-1291, 745 + i * 34.f, 13, C(0x6a6a64));
    std::vector<vec2> edge;
    for (float z = -1700; z <= 1500; z += 12) edge.push_back({brink(z), z});
    for (size_t i = 0; i + 1 < edge.size(); i++) fill({{-FAR, edge[i].y}, edge[i], edge[i + 1], {-FAR, edge[i + 1].y}}, C(LAND));
    rect(-FAR, -FAR, NJ_TOP, -1690, C(LAND));
    rect(-FAR, 1490, NJ_TOP, FAR, C(LAND));
    band(edge, 1.6f, 1.1f, C(0x8c7f6c));
    for (size_t i = 0; i < edge.size(); i++)
      band({edge[i], edge[i] + vec2{11.f + 4 * (i & 1), 0}}, .8f, .5f, C(0x8c7f6c, .8f));  // hachures down the cliff face
    for (int k = -1; k < 10; k++)
      for (int i = 0; i < 4; i++) {
        float x0 = i == 0 ? NJ_TOP - 6 : NJ_AV[i - 1] - 8, x1 = i < 3 ? NJ_AV[i] + 8 : -2100, z0 = k < 0 ? -1240 : NJ_ST[k] + 8,
              z1 = k < 9 ? NJ_ST[k + 1] - 8 : 700;
        if (i == 0 && k == 9) continue;
        if (x0 - x1 < 10) continue;
        rect(x1, z0, x0, z1, C(0x38363d));
        if (i == 1 || i == 2) {
          float x = x1 + 7;
          Rng r(k * 5 + i);
          while (x < x0 - 18) {
            float w = r.r(12, 20);
            for (int s = 0; s < 2; s++) {
              float d = r.r(13, 22), z = s ? z1 - 5 - d : z0 + 5;
              rect(x, z, x + w, z + d, Ink::lit(C(0x2b2a30), r.r(1, 1.3f)));
            }
            x += w + r.r(3, 8);
          }
        }
      }
    rect(PIT_X0, PIT_Z0, PIT_X1, PIT_Z1, C(0x6a5c42));
    rect(PIT_X0 + 18, PIT_Z0 + 18, PIT_X1 - 18, PIT_Z1 - 18, C(SAND));
    {
      std::vector<vec2> t;
      for (size_t i = 0; i < njCourse().p.size(); i += 6) t.push_back({njCourse().p[i].x, njCourse().p[i].z});
      t.push_back(t[0]);
      band(t, 3.4f, 1, C(0x4e4130));
    }
    rect(-1310, -1240, RIVER_RD + 8, -1000, C(0x4f5146));
    // roads over it all, so that none is thinner than a line can be
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE;
        if (high != (pass == 1)) continue;
        auto p = flatten(r.p, high ? 1.f : 4.f);
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        if (high) band(p, hw + 3, 2.4f, C(0x201e25));
        if (r.kind == RK_JERSEY) band(p, hw + 1.8f, 1.1f, C(0x33313a));
      }
    for (int pass = 0; pass < 2; pass++)
      for (auto &r : gMap.road) {
        bool high = r.kind == RK_BRIDGE;
        if (high != (pass == 1)) continue;
        float hw = r.kind == RK_JERSEY && r.hw > 12 ? 12.f : r.hw;
        band(flatten(r.p, high ? 1.f : 4.f), hw,
             r.kind == RK_AVENUE || r.kind == RK_BROADWAY ? 1.1f
             : high                                       ? 1.2f
                                                          : .7f,
             r.kind == RK_BROADWAY ? C(HOT)
             : high                ? C(0xc8bba2)
                                   : road);
      }
    for (float x : {BR_TOWER_E, BR_TOWER_W})
      for (float s : {-1.f, 1.f}) rect(x - 5, BR_Z + s * 15 - 4, x + 5, BR_Z + s * 15 + 4, C(0xb0563a));
  }
  // Outlines of the great buildings, each in a warmer tone than the rows around it.
  void special(const Block &b) {
    const vec4 c = Ink::C(0x5c4b37), hi = Ink::C(0x8f7043), g = Ink::C(GREEN);
    const float x0 = b.x0 + 6, x1 = b.x1 - 6, z0 = b.z0 + 6, z1 = b.z1 - 6, cx = (x0 + x1) * .5f, cz = (z0 + z1) * .5f;
    auto whole = [&](vec4 k) {
      for (auto &p : b.pad) fill(insetPoly(p, [](vec2) { return 6.f; }), k);
    };
    switch (b.special) {
      case BK_GARDEN:
        rect(cx + 34, z0, x1, z1, c);
        disc(cx - 14, cz, 34, hi, 25);
        break;
      case BK_BRYANT:
        if (b.n == 41) break;
        {
          float a = avX(b.i) + avHW(b.i), e = avX(b.i + 1) - avHW(b.i + 1), t = b.z0, u = b.z1;
          rect(a, t, e, u, Ink::C(WALK));
          rect(a + 7, t + 8, a + 84, u - 8, g);
          rect(a + 18, t + 22, a + 74, u - 22, Ink::C(0x4c7a40));
          rect(a + 96, t + 10, e - 8, u - 10, hi);
        }
        break;
      case BK_EMPIRE:
        whole(c);
        rect(cx - 8, cz - 16, cx + 46, cz + 16, hi);
        break;
      case BK_ROCK:
        whole(c);
        if (b.n == 49)
          rect(x0 + 8, cz - 11, cx + 8, cz + 11, hi);
        else
          rect(x0 + 6, z0 + 4, x0 + 40, z1 - 4, hi);
        rect(cx + 18, cz - 9, x1 - 8, cz + 9, Ink::C(WALK));
        break;
      case BK_PATRICK:
        rect(x0, cz - 13, x1 - 40, cz + 13, hi);
        rect(cx - 2, cz - 22, cx + 14, cz + 22, hi);
        break;
      case BK_CIRCLE:
        whole(c);
        break;
      case BK_JAVITS:
        rect(x0 + 4, z0 - 4, x1 - 4, z1 + 4, Ink::C(0x465a5c));
        rect(x0 + 30, z0 - 4, x1 - 30, z1 + 4, Ink::C(0x5a7376));
        break;
      case BK_CHRYSLER:
        whole(c);
        rect(x0 + 12, cz - 15, x0 + 42, cz + 15, hi);
        break;
      case BK_CENTRAL:
        whole(c);
        rect(x0 + 10, z0 + 4, x1 - 60, z1 - 4, hi);
        break;
      case BK_LEVER:
        rect(x0, z0 + 8, x0 + 60, z1 - 8, c);
        rect(cx + 20, z0, x1, z1, c);
        break;
      default:
        whole(c);
    }
  }
  void cut(vec2 at, float r) {
    GLint a = part.empty() ? 0 : part.back().first + part.back().n;
    if ((GLint)vb.size() > a) part.push_back({at, r, a, (GLsizei)((GLint)vb.size() - a)});
  }  // closes a piece of the drawing that can be left out when it is far away
  void init() {
    prog = makeProg("plan", VS_PLAN, FS_PLAN, "", false, false);
    build();
    cut({0, 0}, 1e9f);
    n = (GLsizei)vb.size();
    auto arrays = [](GLuint &a, GLuint &b) {
      glGenVertexArrays(1, &a);
      glGenBuffers(1, &b);
      glBindVertexArray(a);
      glBindBuffer(GL_ARRAY_BUFFER, b);
      static const int k[] = {2, 2, 3};
      size_t o = 0;
      for (int i = 0; i < 3; i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, k[i], GL_FLOAT, 0, sizeof(V), (void *)o);
        o += k[i] * 4;
      }
      glEnableVertexAttribArray(3);
      glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
    };
    arrays(vao, vbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STATIC_DRAW);
    arrays(rao, rbo);
    std::vector<V>().swap(vb);
    auto mid = [](int i, int k) { return vec2{avX(i) + AV_P * .5f, stZ(k) - ST_P * .5f}; };
    marks = {{"TIMES SQUARE", {bwayX(150), 150}, 0}, {"CENTRAL PARK", {520, -1105}, 0},       {"GRAND TERMINAL", mid(APARK, 42), 0},
             {"EMPIRE TOWER", mid(A6, 33), 0},       {"THE GARDEN", mid(A8, 33), 0},          {"HUDSON BRIDGE", {-880, BR_Z - 34}, 0},
             {"MERIDIAN CENTER", mid(A6, 49), 0},    {"CONVENTION CENTER", {-352, 798}, 0},   {"BUS TERMINAL", {176, 456}, 0},
             {"USS VIGILANCE", {-600, 46}, 0},       {"THE SKATE BLOCK", {0, 0}, 0},          {"COLUMBUS CIRCLE", {264, -912}, 1},
             {"PUBLIC LIBRARY", {735, 456}, 1},      {"HERALD SQUARE", {bwayX(960), 960}, 1}, {"POST OFFICE", mid(A9, 33), 1},
             {"CROWN TOWER", mid(ALEX, 42), 1},      {"ST. PATRICK'S", mid(A5, 50), 1},       {"THE CONCERT HALL", mid(A7, 56), 1},
             {"MODERN ART", mid(A6, 53), 1},         {"GRAND PLAZA", mid(A6, 58), 1},         {"SHIP TERMINAL", {-596, -273}, 1},
             {"HELIPORT", {-522, 946}, 1},           {"GREEN PIER", {-566, 191}, 1},          {"FERRIES", {-510, 495}, 1},
             {"QUARRY MOTOCROSS", {-1696, 606}, 0},  {"EXPORT TERMINAL", {-1208, 585}, 0},    {"CLIFF ROAD", {-1352, 110}, 1},
             {"MARINA", {-1222, -399}, 1},           {"COFFEE WORKS", {-1240, -165}, 1},      {"TANK FARM", {-1291, 830}, 1},
             {"SLANT TOWER", mid(ALEX, 53), 1}};
    for (int law = 0; law < 2; law++) {
      std::vector<const void *> seen;
      for (auto &j : gMap.node) {
        auto &r = player.refuge(j.p, law);
        if (std::find(seen.begin(), seen.end(), &r) != seen.end()) continue;
        seen.push_back(&r);
        fixed.push_back({r.p, law ? 0x3d7bffu : 0xf4f1e8u, law ? BI_PRECINCT : BI_HOSPITAL, false, r.name});
      }
    }
    fixed.push_back({{-33, 0, -1}, 0x62d884, BI_SKATE, false, "THE SKATE BLOCK"});
  }

  // ---- views ----
  struct Eye {
    vec2 at{0, 0};
    float k = 1, a = 0;
    vec2 mid{0, 0};
    vec2 to(vec2 w) const {
      vec2 d = (w - at) * k;
      float c = cosf(a), s = sinf(a);
      return {mid.x + d.x * c - d.y * s, mid.y + d.x * s + d.y * c};
    }
    vec2 back(vec2 q) const {
      vec2 d = (q - mid) * (1 / k);
      float c = cosf(a), s = sinf(a);
      return {at.x + d.x * c + d.y * s, at.y - d.x * s + d.y * c};
    }
  };                                        // world point `at` lands on `mid`, k canvas units to the metre, turned by a
  void render(const Eye &e, float round) {  // round > 0 cuts a circle of that radius out of it
    ink.flush();
    glBindFramebuffer(GL_FRAMEBUFFER, ink.fb);
    glViewport(0, 0, ink.pw, ink.ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    float c = cosf(e.a) * e.k, s = sinf(e.a) * e.k, u = 1 / ink.px;
    prog.use();
    prog.v2("uX", c, -s);
    prog.v2("uY", s, c);
    prog.v2("uO", e.mid.x - c * e.at.x + s * e.at.y, e.mid.y - s * e.at.x - c * e.at.y);
    prog.v2("uScr", ink.W, ink.H);
    prog.f("uPpm", e.k * u);
    prog.v3("uRound", {e.mid.x * u, ink.ph - e.mid.y * u, round * u});
    if (round > 0) {
      glEnable(GL_SCISSOR_TEST);
      glScissor((int)((e.mid.x - round) * u) - 1, (int)(ink.ph - (e.mid.y + round) * u) - 1, (int)(2 * round * u) + 3, (int)(2 * round * u) + 3);
    }
    from.clear();
    many.clear();
    const float R_ = (round > 0 ? round : len(vec2{ink.W, ink.H}) * .5f) / e.k;
    const vec2 mid = e.back(round > 0 ? e.mid : vec2{ink.W * .5f, ink.H * .5f});
    for (auto &q : part)
      if (len(q.c - mid) < R_ + q.r) {
        if (!from.empty() && from.back() + many.back() == q.first)
          many.back() += q.n;
        else {
          from.push_back(q.first);
          many.push_back(q.n);
        }
      }
    glBindVertexArray(vao);
    glMultiDrawArrays(GL_TRIANGLES, from.data(), many.data(), (GLsizei)from.size());
    if (rn) {
      glBindVertexArray(rao);
      glDrawArrays(GL_TRIANGLES, 0, rn);
    }
    if (round > 0) glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
  }

  // ---- the way to go: worked out beside the frame, since it can take milliseconds ----
  std::vector<vec3> way;
  std::future<std::vector<vec3>> job;
  float wayT = 9;
  vec3 wayTo{1e9f, 0, 0}, wayAsk{1e9f, 0, 0};
  size_t wayAt = 0;
  void routing(float dt, vec3 from, vec3 head) {
    bool on = gDash.goalOn || gDash.pinOn;
    vec3 to = gDash.goalOn ? gDash.goal : gDash.pin;
    wayT += dt;
    if (job.valid() && job.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
      way = job.get();
      wayTo = wayAsk;
      wayAt = 0;
    }
    if (!on) {
      way.clear();
      rn = 0;
      wayTo.x = 1e9f;
      wayT = 9;
      return;
    }
    float off = 0;
    if (way.size() > 1) {
      float best = 1e18f;
      size_t at = wayAt;
      for (size_t i = wayAt; i + 1 < way.size() && i < wayAt + 24; i++) {
        vec3 e = flat(way[i + 1] - way[i]), d = flat(from - way[i]);
        float t = sat(dot(d, e) / std::max(1e-3f, dot(e, e))), q = len(d - e * t);
        if (q < best) {
          best = q;
          at = i;
        }
      }
      wayAt = at;
      off = best;
    }
    if (!job.valid() && (len(to - wayTo) > 4 || wayT > 1.6f || (off > 30 && wayT > .5f))) {
      wayT = 0;
      wayAsk = to;
      job = std::async(std::launch::async, [from, to, head] {
        auto w = gMap.route(from, to, head);
        if (!w.empty()) return w;
        vec3 q = to;
        float d = 1e9f;
        for (auto &n : gMap.node)
          if (len(flat(n.p - to)) < d) {
            d = len(flat(n.p - to));
            q = n.p;
          }
        return gMap.route(from, q, head);
      });
    }
    std::vector<vec2> p;
    if (len(flat(to - from)) > 14 && way.size() > 1) {
      for (size_t i = wayAt + 1; i < way.size(); i++) p.push_back({way[i].x, way[i].z});
      vec2 me{from.x, from.z};
      if (!p.empty() && len(p[0] - me) > 1) p.insert(p.begin(), me);
      std::vector<vec2> q;
      for (vec2 v : p)
        if (q.empty() || len(v - q.back()) > 2.5f) q.push_back(v);
      p.swap(q);
      float L = 0, straight = len(flat(to - from));
      for (size_t i = 0; i + 1 < p.size(); i++) L += len(p[i + 1] - p[i]);
      if (!hero.riding() && straight < 130 && L > 2 * straight) p = {me, {to.x, to.z}};
    }  // on foot nobody walks round the block for the traffic's sake
    vb.clear();
    if (p.size() > 1) {
      band(p, 3.4f, 3.1f, Ink::C(0x1b1403));
      band(p, 2.2f, 1.9f, Ink::C(gDash.goalOn ? WAY : 0xff5fa8));
    }
    rn = (GLsizei)vb.size();
    if (rn) {
      glBindBuffer(GL_ARRAY_BUFFER, rbo);
      glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    }
  }

  // ---- blips ----
  static int iconOf(int b) {
    static const int k[] = {IC_DOT,    IC_FLAG, IC_PHONE, IC_COP,  IC_CAR,   IC_SPRAY, IC_PISTOL, IC_CROSS,
                            IC_SHIELD, IC_JOB,  IC_RAMP,  IC_CASH, IC_SKULL, IC_SMILE, IC_BOARD};
    return b >= 0 && b < 15 ? k[b] : (int)IC_DOT;
  }
  static bool pale(unsigned c) {
    vec3 k = rgb(c);
    return k.x * .3f + k.y * .6f + k.z * .1f > .42f;
  }
  void blip(float x, float y, const Blip &b, float t, float sz, float dy = 0, float a = 1) {
    if (b.icon == BI_COP) {
      bool r = fmodf(t, .5f) < .25f;
      ink.disc(x, y, sz * .42f, Ink::C(r ? 0xff3b2a : 0x3d7bff, a), sz * .12f, Ink::C(Ink::NIGHT));
      ink.disc(x, y, sz * .8f, Ink::C(r ? 0xff3b2a : 0x3d7bff, .18f * a));
      return;
    }
    if (b.icon == BI_DOT) {
      ink.disc(x, y, sz * .40f, Ink::C(b.col, a), sz * .12f, Ink::C(Ink::NIGHT));
      return;
    }
    if (b.icon == BI_GOAL) {
      float q = fmodf(t, 1.1f) / 1.1f;
      ink.ring(x, y, sz * (.5f + .8f * q), 1.8f, Ink::C(b.col, (1 - q) * a));
    }
    vec4 dark = Ink::C(Ink::NIGHT, a), c = Ink::C(b.col, a);
    ink.box(x - sz * .56f, y - sz * .56f, sz * 1.12f, sz * 1.12f, sz * .30f, c, {0, 0, 0, -1}, sz * .09f, dark);
    ink.icon(iconOf(b.icon), x, y, sz * .74f, pale(b.col) ? dark : Ink::C(Ink::PAPER, a));
    if (fabsf(dy) > 5.5f) {
      Ink::Fx f;
      f.ol = 1.2f;
      ink.icon(IC_CHEV, x + sz * .82f, y + (dy > 0 ? -1.f : 1.f) * sz * .14f, sz * .52f, Ink::C(Ink::PAPER, a), f, dy > 0 ? 0 : PI);
    }
  }
  float zoom = 150, lead = 0;
  double clock = 0;
  // The round window at the lower left: up is where the camera looks.
  void radar(const Snap &s, const View &v, float dt, float cx, float cy, float r, float a) {
    clock += dt;
    const float t = (float)clock;
    float sp = len(flat(s.vel));
    bool ride = s.mode == PM_CAR || s.mode == PM_BIKE;
    zoom = damp(zoom, ride ? 135 + 4.2f * sp : s.mode == PM_BOARD ? 105 + 3 * sp : 90 + 3 * sp, 1.6f, dt);
    lead = damp(lead, ride ? .34f : .12f, 2, dt);
    vec3 f = v.at - v.eye;
    float yaw = atan2f(f.z, f.x);
    vec3 to = flat(f);
    routing(dt, s.pos, sp > 3 ? norm(flat(s.vel)) : norm(to));
    Eye e;
    e.k = r / zoom;
    e.a = -PI / 2 - yaw;
    e.mid = {cx, cy};
    vec2 fw{cosf(yaw), sinf(yaw)};
    e.at = vec2{s.pos.x, s.pos.z} + fw * (lead * zoom);
    if (a < .02f) return;
    ink.shade(cx - r - 5, cy - r - 2, 2 * r + 10, 2 * r + 12, r + 6, 9, Ink::C(0, .45f));
    ink.disc(cx, cy, r + 5, Ink::C(Ink::NIGHT));
    ink.disc(cx, cy, r, Ink::C(WATER));
    render(e, r - .5f);
    if (gDash.search) {
      vec2 q = e.to({gDash.searchAt.x, gDash.searchAt.z});
      float R_ = gDash.searchR * e.k, d = len(q - e.mid);
      if (d < R_ + r) {
        int m = 40;
        for (int i = 0; i < m; i++) {
          float u = TAU * i / m, w = TAU * (i + .55f) / m;
          vec2 A{q.x + cosf(u) * R_, q.y + sinf(u) * R_}, B{q.x + cosf(w) * R_, q.y + sinf(w) * R_};
          if (len(A - e.mid) < r - 2 && len(B - e.mid) < r - 2) ink.line(A, B, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
        }
      }
    }
    ink.ring(cx, cy, r - 1, 5, Ink::C(0, .20f));
    ink.ring(cx, cy, r + 2.2f, 4.6f, Ink::C(Ink::NIGHT));
    ink.ring(cx, cy, r + 3.4f, 1.3f, Ink::C(Ink::CAB, .95f));
    auto show = [&](const Blip &b, bool rim, float sz) {
      vec2 q = e.to({b.p.x, b.p.z}), d = q - e.mid;
      float L = len(d), R_ = r - sz * .34f;
      if (L > R_) {
        if (!rim) return;
        q = e.mid + d * (R_ / L);
      }
      blip(q.x, q.y, b, t, sz * (L > R_ ? .88f : 1), L > R_ ? 0 : b.p.y - s.pos.y);
    };
    for (auto &b : fixed)
      if (len(flat(b.p - s.pos)) < zoom * 1.5f) show(b, b.edge, 15);
    for (auto &b : gDash.blips)
      if (b.icon != BI_COP) show(b, b.edge, b.icon == BI_DOT ? 13 : 16);
    for (auto &b : gDash.blips)
      if (b.icon == BI_COP) show(b, b.edge, 14);
    if (gDash.pinOn) {
      vec2 q = e.to({gDash.pin.x, gDash.pin.z}), d = q - e.mid;
      if (len(d) > r - 5) q = e.mid + d * ((r - 5) / len(d));
      Ink::Fx k;
      k.ol = 1.8f;
      ink.icon(IC_PIN, q.x, q.y - 7, 20, Ink::C(0xff5fa8), k);
    }
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, true, 18);
    vec2 n_ = norm(vec2{-cosf(-PI / 2 - e.a), sinf(-PI / 2 - e.a)});
    float na = -PI / 2 + e.a;
    n_ = {cosf(na), sinf(na)};
    ink.disc(cx + n_.x * (r + 2), cy + n_.y * (r + 2), 8.5f, Ink::C(Ink::CAB), 1.4f, Ink::C(Ink::NIGHT));
    ink.text(FN_CAPS, 11.5f, cx + n_.x * (r + 2), cy + n_.y * (r + 2), Ink::C(Ink::NIGHT), "N", 0);
    vec2 me = e.to({s.pos.x, s.pos.z});
    Ink::Fx fx;
    fx.ol = 1.8f;
    fx.drop = 1.2f;
    ink.icon(IC_ARROW, me.x, me.y, 17, Ink::C(0xffffff), fx, s.heading + e.a + PI / 2);
  }

  // ---- the big map ----
  vec2 look{0, 0}, cur{640, 360};
  float mag = .3f, magTo = .3f, openT = 0;
  bool drag = false, moved = false;
  vec2 grabAt{0, 0}, grabLook{0, 0};
  Eye eye;
  std::string flash;
  float flashT = 9;
  struct Box {
    float x, y, w, h;
  };
  std::vector<Box> used;
  bool room(float x, float y, float w, float h, bool keep = true) {
    for (auto &b : used)
      if (x < b.x + b.w && b.x < x + w && y < b.y + b.h && b.y < y + h) return false;
    if (keep) used.push_back({x, y, w, h});
    return true;
  }
  float least() const { return std::max(ink.H / (MAP_Z1 - MAP_Z0 + 60), ink.W / (MAP_X1 - MAP_X0 + 260)); }
  void open(vec3 p) {
    openT = 0;
    look = {p.x, p.z};
    magTo = .62f;
    mag = .9f;
    drag = false;
    cur = {ink.W * .5f, ink.H * .5f};
  }
  // One frame of handling it. mv: held direction keys; zm: +1 in, -1 out; mouse in canvas units; press is held, click a finished press that did not drag.
  // Returns true when a sound should tick.
  int steer(float dt, vec2 mv, float zm, float wheel, vec2 mouse, bool mouseMoved, bool press, bool click, bool ok) {
    openT += dt;
    flashT += dt;
    int snd_ = 0;
    magTo = clampf(magTo * expf(zm * 1.7f * dt + wheel * .12f), least(), 2.4f);
    if (mouseMoved) cur = mouse;
    vec2 before = view().back(cur);
    mag = damp(mag, magTo, 12, dt);
    vec2 after = view().back(cur);
    if (openT > .4f) look = look + (before - after);  // zooms about the cursor
    if (len(mv) > 0) {
      look = look + mv * (dt * 620 / mag);
    }
    if (press && !drag) {
      drag = true;
      moved = false;
      grabAt = cur;
      grabLook = look;
    }
    if (!press) drag = false;
    if (drag) {
      if (len(cur - grabAt) > 5) moved = true;
      if (moved) look = grabLook - (cur - grabAt) * (1 / mag);
    }
    float hx = ink.W * .5f / mag, hz = ink.H * .5f / mag, x0 = MAP_X0 - 130, x1 = MAP_X1 + 130, z0 = MAP_Z0 - 30, z1 = MAP_Z1 + 30;
    look.x = x1 - x0 < 2 * hx ? (x0 + x1) * .5f : clampf(look.x, x0 + hx, x1 - hx);
    look.y = z1 - z0 < 2 * hz ? (z0 + z1) * .5f : clampf(look.y, z0 + hz, z1 - hz);
    if ((click && !moved) || ok) {
      vec2 w = view().back(cur);
      if (gDash.pinOn && len(view().to({gDash.pin.x, gDash.pin.z}) - cur) < 16) {
        gDash.pinOn = false;
        flash = "PIN REMOVED";
        snd_ = 2;
      } else {
        vec3 p{w.x, 0, w.y};
        float bd = 15;
        auto near = [&](const Blip &b) {
          float d = len(view().to({b.p.x, b.p.z}) - cur);
          if (d < bd) {
            bd = d;
            p = b.p;
          }
        };
        for (auto &b : fixed) near(b);
        for (auto &b : gDash.blips)
          if (b.icon != BI_COP) near(b);
        p.y = std::max(0.f, W.ground(p.x, p.z, 200).y);
        gDash.pin = p;
        gDash.pinOn = true;
        flash = "PIN SET";
        snd_ = 1;
      }
      flashT = 0;
      wayT = 9;
    }
    return snd_;
  }
  Eye view() const {
    Eye e;
    e.at = look;
    e.k = mag;
    e.a = 0;
    e.mid = {ink.W * .5f, ink.H * .5f};
    return e;
  }
  void name(Face f, float sz, vec2 at, vec4 c, const std::string &s, float rot, float track, float pad = 3, bool must = false, float ol = 2) {
    vec2 q = eye.to(at);
    float w = ink.width(f, sz, s, track) + pad * 2, h = sz * .9f + pad * 2;
    if (rot != 0) std::swap(w, h);
    if (q.x + w < 0 || q.y + h < 0 || q.x - w > ink.W || q.y - h > ink.H) return;
    if (!room(q.x - w * .5f, q.y - h * .5f, w, h) && !must) return;
    Ink::Fx fx;
    fx.ol = ol;
    fx.oc = Ink::C(0x17161c, .85f);
    fx.track = track;
    Ink::Turn t(ink, q.x, q.y, rot);
    ink.text(f, sz, q.x, q.y, c, s, 0, fx);
  }
  void big(const Snap &s, float dt) {
    clock += dt;
    const float t = (float)clock, W_ = ink.W, H = ink.H, a = smooth(0, .22f, openT);
    eye = view();
    routing(dt, s.pos, {0, 0, 0});
    ink.box(0, 0, W_, H, 0, Ink::C(WATER));
    render(eye, 0);
    used.clear();
    const float k = mag;
    // panels first, so that names keep clear of them
    const float lw = 196, lx = W_ - lw - 24;
    std::vector<std::pair<int, std::string>> leg;
    std::vector<unsigned> lc;
    static const char *what[] = {"",         "Destination", "Phone job", "Police", "Vehicle", "Spray shop", "Weapons", "Hospital", "Police station",
                                 "Side job", "Stunt",       "Money",     "Enemy",  "Friend",  "Skate spot"};
    auto note = [&](const Blip &b) {
      if (b.icon <= 0 || b.icon >= 15) return;
      for (auto &q : leg)
        if (q.first == b.icon) return;
      leg.push_back({b.icon, what[b.icon]});
      lc.push_back(b.col);
    };
    if (gDash.goalOn) note({gDash.goal, 0xffc531, BI_GOAL, true, nullptr});
    for (auto &b : gDash.blips) note(b);
    for (auto &b : fixed) note(b);
    const float lh = 62 + (leg.size() + 1) * 23.f, ly = 24;
    used.push_back({lx - 4, ly - 4, lw + 8, lh + 8});
    used.push_back({0, 0, 330, 104});
    used.push_back({0, H - 62, W_, 62});
    for (auto &b : fixed) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    for (auto &b : gDash.blips) {
      vec2 q = eye.to({b.p.x, b.p.z});
      used.push_back({q.x - 11, q.y - 11, 22, 22});
    }
    // names: places, then districts, then streets where there is room
    for (int tier = 0; tier < (k > .7f ? 2 : 1); tier++)
      for (auto &m : marks)
        if (m.tier == tier) name(FN_CAPS, tier ? 11.5f : 13, m.p, Ink::C(tier ? 0xf0dcb4 : 0xffe2a0), m.name, 0, .02f, 4);
    struct D {
      const char *n;
      vec2 p;
    };
    static const D ds[] = {
        {"HELL'S KITCHEN", {-60, -330}}, {"THEATER DISTRICT", {440, -228}}, {"GARMENT DISTRICT", {330, 720}},    {"MIDTOWN", {790, 114}},
        {"MIDTOWN EAST", {1300, -420}},  {"TURTLE BAY", {1580, 114}},       {"PALISADE HEIGHTS", {-1600, -520}}, {"HUDSON PIERS", {-420, 560}},
        {"MURRAY HILL", {1320, 800}}};
    for (auto &d : ds) name(FN_MARK, clampf(24 * sqrtf(k / .5f), 17, 38), d.p, Ink::C(0xffffff, .80f), d.n, 0, .06f, 5);
    for (float z : {k < .55f ? 40.f : -330.f, 560.f})
      if (k >= .55f || z < 100) name(FN_DIN, 27, {-900, z}, Ink::C(0x7fb4c9, .9f), "HUDSON RIVER", -PI / 2, .30f, 4);
    name(FN_DIN, 24, {1960, 40}, Ink::C(0x7fb4c9, .9f), "EAST RIVER", -PI / 2, .30f, 2);
    const float fs = clampf(10.5f * sqrtf(k / .45f), 9.6f, 15);
    auto road = [&](vec2 at, const std::string &s_, float hw, float rot, float tr) {
      bool in = 2 * hw * k > fs * .72f;
      name(FN_DIN, fs, at, in ? Ink::C(0x1d1a20) : Ink::C(Ink::PAPER, .86f), s_, rot, tr, 1.5f, false, in ? 0 : 2);
    };  // on the road itself where it is wide enough, outlined where it is not
    int step = k > 1.1f ? 3 : k > .55f ? 6 : 9;
    for (int i = 0; i < AV_N; i++)
      for (int n_ = 59 - (i * 2) % step; n_ > ST_LO; n_ -= step)
        if (!(i > A8 && i < A5 && n_ > 58)) road({avX(i), stZ(n_) + ST_P * .5f}, AV_NAME[i], avHW(i), -PI / 2, .04f);
    for (int n_ = 56; n_ > 35; n_ -= step) {
      vec2 at{bwayX(stZ(n_) + 38), stZ(n_) + 38}, q = eye.to(at);
      if (room(q.x - 12, q.y - 34, 24, 68, false)) road(at, "BROADWAY", BWAY_HW, atan2f(BWAY_D.y, BWAY_D.x), .05f);
    }
    int each = k > .8f ? 2 : k > .42f ? 4 : 6;
    bool all = k > .30f;
    for (int n_ = ST_HI - 1; n_ > ST_LO; n_--) {
      bool wide = stHW(n_) > 7;
      if (!all && !wide && n_ % 5) continue;
      for (int i = n_ % 2; i < AV_N - 1; i += each)
        if (!(n_ >= 59 && i >= A8 && i < A5) && !(n_ == 47 && i == A10))
          road({avX(i) + AV_P * .5f, stZ(n_)}, fmt(k > .5f ? "%s %d ST" : "%s%d", i < A5 ? "W" : "E", n_), stHW(n_), 0, .02f);
    }
    for (int i = 0; i < 3; i++)
      for (float z : {-1010.f, -350.f, 300.f}) road({NJ_AV[i], z}, NJ_AV_NAME[i], NJ_HW, -PI / 2, .04f);
    for (auto &r : gMap.road)
      if (r.kind == RK_JERSEY && k > .55f && fabsf(r.p[0].z - r.p.back().z) < 1) road({(r.p[0].x + r.p.back().x) * .5f, r.p[0].z}, r.name, NJ_HW, 0, .02f);
    for (float z : {-600.f, 430.f}) road({RIVER_RD, z}, "RIVER RD", NJ_HW, -PI / 2, .04f);
    for (float z : {-300.f, 600.f}) road({EDR_X, z}, "EAST RIVER DR", EDR_HW, -PI / 2, .04f);
    // what is where
    if (gDash.search) {
      vec2 q = eye.to({gDash.searchAt.x, gDash.searchAt.z});
      ink.disc(q.x, q.y, gDash.searchR * k, Ink::C(0xff4b3a, .13f));
      ink.ring(q.x, q.y, gDash.searchR * k, 2, Ink::C(fmodf(t, 1) < .5f ? 0xff4b3a : 0x4b86ff, .9f));
    }
    const Blip *hover = nullptr;
    float hd = 13;
    auto show = [&](const Blip &b, float z) {
      vec2 q = eye.to({b.p.x, b.p.z});
      if (q.x < -20 || q.y < -20 || q.x > W_ + 20 || q.y > H + 20) return;
      blip(q.x, q.y, b, t, z);
      float d = len(q - cur);
      if (b.name && d < hd) {
        hd = d;
        hover = &b;
      }
    };
    for (auto &b : fixed) show(b, 18);
    for (auto &b : gDash.blips) show(b, 18);
    if (gDash.goalOn) show({gDash.goal, 0xffc531, BI_GOAL, true, nullptr}, 21);
    if (gDash.pinOn) {
      vec2 q = eye.to({gDash.pin.x, gDash.pin.z});
      Ink::Fx f;
      f.ol = 2;
      f.drop = 2;
      ink.icon(IC_PIN, q.x, q.y - 13, 30, Ink::C(0xff5fa8), f);
    }
    {
      vec2 q = eye.to({s.pos.x, s.pos.z});
      float u = fmodf(t, 1.4f) / 1.4f;
      ink.ring(q.x, q.y, 8 + 22 * u, 2, Ink::C(0xffffff, 1 - u));
      Ink::Fx f;
      f.ol = 2.4f;
      f.drop = 2;
      ink.icon(IC_ARROW, q.x, q.y, 24, Ink::C(Ink::CAB), f, s.heading + PI / 2);
    }
    // cursor, and what lies under it
    vec2 w = eye.back(cur);
    vec3 w3{w.x, w.x < NJ_SHORE ? NJ_Y : 0, w.y};
    for (int i = 0; i < 4; i++) {
      vec2 d{i == 0 ? 1.f : i == 1 ? -1.f : 0.f, i == 2 ? 1.f : i == 3 ? -1.f : 0.f};
      ink.line(cur + d * 7.f, cur + d * 20.f, 4.4f, Ink::C(Ink::NIGHT, .9f));
      ink.line(cur + d * 8.f, cur + d * 19.f, 2, Ink::C(0xffffff));
    }
    if (hover) {
      float hw = ink.width(FN_CAPS, 14, hover->name) + 22, hx = clampf(cur.x + 18, 8, W_ - hw - 8);
      ink.box(hx, cur.y - 38, hw, 25, 5, Ink::C(Ink::CAB));
      ink.text(FN_CAPS, 14, hx + 11, cur.y - 25.5f, Ink::C(Ink::NIGHT), hover->name);
    }
    ink.side(0, 0, 210, H, Ink::C(Ink::NIGHT, .42f), Ink::C(Ink::NIGHT, 0));
    ink.side(W_ - 210, 0, 210, H, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .42f));
    ink.grad(0, 0, W_, 120, Ink::C(Ink::NIGHT, .75f), Ink::C(Ink::NIGHT, 0));
    ink.grad(0, H - 110, W_, 110, Ink::C(Ink::NIGHT, 0), Ink::C(Ink::NIGHT, .85f));
    {
      Ink::Turn tr(ink, 40, 50, -.03f);
      ink.brush(-60, 16, 312, 64, Ink::C(Ink::CAB), .37f, .98f);
      ink.text(FN_STEN, 46, 36, 48, Ink::C(Ink::NIGHT), "THE MAP", -1);
    }
    const char *st = gMap.nameAt(w3);
    std::string here = DS_NAME[districtAt(w3)];
    if (*st) here += std::string("   ") + st;
    Ink::Fx sh;
    sh.ol = 1.6f;
    ink.text(FN_BODY, 17, 36, 92, Ink::C(Ink::PAPER), here, -1, sh);
    ink.plate(lx, ly, lw, lh, .84f);
    ink.text(FN_STEN, 19, lx + 16, ly + 22, Ink::C(Ink::CAB), "LEGEND", -1);
    ink.checkRow(lx + 16, ly + 37, lw - 32, 3.4f, .8f);
    float yy = ly + 62;
    ink.icon(IC_ARROW, lx + 27, yy, 18, Ink::C(Ink::CAB));
    ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), "You");
    for (size_t i = 0; i < leg.size(); i++) {
      yy += 23;
      blip(lx + 27, yy, {{0, 0, 0}, lc[i], leg[i].first, false, nullptr}, t, 15);
      ink.text(FN_BODY, 15.5f, lx + 48, yy, Ink::C(Ink::PAPER), leg[i].second);
    }
    float x = 28, y = H - 27;
    struct K {
      const char *k, *d;
    };
    for (auto &e :
         {K{"W A S D", "Move"}, K{"Q E", "Zoom"}, K{"ENTER", gDash.pinOn && len(eye.to({gDash.pin.x, gDash.pin.z}) - cur) < 16 ? "Remove pin" : "Set a pin"},
          K{"R", "Find me"}, K{"M", "Back"}}) {
      x += ink.keys(x, y, e.k, 13) + 8;
      ink.text(FN_BODY, 16, x, y, Ink::C(Ink::PAPER), e.d);
      x += ink.width(FN_BODY, 16, e.d) + 24;
    }
    {
      float m = 200 * k > 170 ? 91.44f : 182.88f, L = m * k;
      x = W_ - 30 - L;
      ink.line({x, y + 5}, {x + L, y + 5}, 2.2f, Ink::C(Ink::PAPER));
      for (float q : {x, x + L}) ink.line({q, y}, {q, y + 6}, 2.2f, Ink::C(Ink::PAPER));
      ink.text(FN_DIN, 15, x + L * .5f, y - 6, Ink::C(Ink::PAPER), fmt("%.0f FT", m / .3048f), 0);
    }
    if (flashT < 1.5f) {
      float q = sat(flashT * 9) * sat((1.5f - flashT) * 4);
      ink.text(FN_STEN, 30, W_ * .5f, H - 92, Ink::C(flash == "PIN SET" ? 0xff8cc2 : Ink::PAPER, q), flash, 0, [] {
        Ink::Fx f;
        f.ol = 2.5f;
        f.drop = 2;
        return f;
      }());
    }
    if (a < 1) ink.box(0, 0, W_, H, 0, Ink::C(Ink::NIGHT, 1 - a));
  }
};
static Chart chart;
