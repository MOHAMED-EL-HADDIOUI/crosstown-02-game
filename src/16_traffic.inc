// ============================================================================
//  16. TRAFFIC
//     Who is on the road, where they appear and which of them are real cars.
//     How they drive is in 73a_drivers.inc, what is drawn in 73b_trafficdraw.inc.
// ============================================================================

// ---- the road, prepared ------------------------------------------------------
inline void Traffic::eval(int id, float s, vec3 &p, vec3 &d) const {
  const Lane &l = gMap.lane[id];
  const Geo &g = geo[id];
  if (g.line) {
    d = g.d;
    p = l.p[0] + d * s;
    return;
  }
  const int n = (int)l.p.size();
  int k = std::max(1, std::min(n - 1, 1 + (int)(s / l.len * (n - 1))));
  while (k > 1 && l.d[k - 1] > s) k--;
  while (k + 1 < n && l.d[k] < s) k++;
  const float h = l.d[k] - l.d[k - 1], u = (s - l.d[k - 1]) / h, u2 = u * u, u3 = u2 * u;
  const vec3 a = l.p[k - 1], b = l.p[k], ta = g.t[k - 1] * h, tb = g.t[k] * h;  // a smooth curve through the points, so that nobody turns in steps
  p = a * (2 * u3 - 3 * u2 + 1) + ta * (u3 - 2 * u2 + u) + b * (3 * u2 - 2 * u3) + tb * (u3 - u2);
  d = norm(a * (6 * u2 - 6 * u) + ta * (3 * u2 - 4 * u + 1) + b * (6 * u - 6 * u2) + tb * (3 * u2 - 2 * u));
}
// The point ds ahead of (or behind) the front axle, along the way this driver is going.
inline void Traffic::along(const Agent &a, float ds, vec3 &p, vec3 &d) const {
  float s = a.s + ds;
  int k = 0;
  if (s < 0) {
    int id = a.plan[0];
    for (int b : a.back) {
      if (b < 0) break;
      s += gMap.lane[b].len;
      id = b;
      if (s >= 0) break;
    }
    eval(id, std::max(s, 0.f), p, d);
    if (s < 0) p += d * s;
    return;
  }
  while (k < 3 && a.plan[k + 1] >= 0 && s > gMap.lane[a.plan[k]].len) s -= gMap.lane[a.plan[k++]].len;
  float L = gMap.lane[a.plan[k]].len;
  eval(a.plan[k], std::min(s, L), p, d);
  if (s > L) p += d * (s - L);
}
inline void Traffic::survey() {
  const int n = (int)gMap.lane.size();
  geo.assign(n, Geo());
  clash.assign(n, {});
  lo.assign(n, 0);
  hi.assign(n, 0);
  stops.assign(n, {});
  for (int i = 0; i < n; i++)
    if (!gMap.lane[i].link)
      for (int k : gMap.lane[i].next) geo[k].from = i;
  for (int i = 0; i < n; i++) {
    const Lane &l = gMap.lane[i];
    Geo &g = geo[i];
    const auto &p = l.p;
    const int m = (int)p.size();
    g.d = norm(p[m - 1] - p[0]);
    for (auto &q : p) {
      g.line &= len(cross(q - p[0], g.d)) < .012f;
      g.level &= fabsf(q.y - p[0].y) < .004f;
    }
    g.pr = l.spd;
    if (l.link) g.pr = gMap.lane[g.from].spd + (l.turn == 0 ? 1.f : l.turn == 1 ? .4f : l.turn == 2 ? -3.f : 0.f);
    g.t.resize(m);
    g.lim.assign(m, 99);
    auto e = [&](int k) { return norm(p[k + 1] - p[k]); };
    for (int k = 0; k < m; k++) g.t[k] = k == 0 ? e(0) : k == m - 1 ? e(m - 2) : norm(e(k - 1) + e(k));
    if (l.link) {
      const auto &a = gMap.lane[g.from].p, &b = gMap.lane[l.next[0]].p;
      g.t[0] = norm(a[a.size() - 1] - a[a.size() - 2]);
      g.t[m - 1] = norm(b[1] - b[0]);
    }
    if (g.line) continue;
    for (int k = 0; k < m; k++) {
      int a = std::max(0, k - 1), b = std::min(m - 1, k + 1);
      float bend = acosf(clampf(dot(norm(flat(g.t[a])), norm(flat(g.t[b]))), -1, 1)) / std::max(.1f, l.d[b] - l.d[a]);
      g.lim[k] = sqrtf(2.7f / std::max(bend, .001f));
      g.vmin = std::min(g.vmin, g.lim[k]);
    }
  }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && gMap.road[l.road].kind == RK_BROADWAY)
      for (int j = 0; j < n; j++) {  // Broadway runs across the avenues at a flat angle, in places without a junction
        const Lane &m = gMap.lane[j];
        if (m.link || gMap.road[m.road].kind != RK_AVENUE || len(l.p[0] - m.p[0]) > l.len + m.len) continue;
        bool near_ = false;
        for (float s = 0; s <= l.len && !near_; s += 2) {
          vec3 p, d, q, e;
          eval(i, s, p, d);
          const float t = dot(p - m.p[0], geo[j].d);
          eval(j, clampf(t, 0, m.len), q, e);
          near_ = t > 0 && t < m.len && len(p - q) < 2;
        }
        if (!near_) continue;
        geo[i].shut = true;
      }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link) {  // turns that would hold others up: into a stretch too short to wait in, or into a lane nobody uses. And roads
                                                  // that lead into fewer lanes than they have, or nowhere, get fewer cars
      auto poor = [&](int k) {
        const Lane &q = gMap.lane[k], &o = gMap.lane[q.next[0]];
        return geo[q.next[0]].shut || (q.turn != 0 && o.len < 16);
      };
      bool any = false;
      for (int k : l.next) any |= !poor(k);
      if (any)
        for (int k : l.next) geo[k].shut = poor(k);
    }
  for (int i = 0; i < n; i++)
    if (const Lane &l = gMap.lane[i]; !l.link && !l.next.empty()) {
      const Road &rd = gMap.road[l.road];
      const int same = (int)((gMap.node[l.n0].p.x - gMap.node[rd.n0].p.x == 0 && gMap.node[l.n0].p.z == gMap.node[rd.n0].p.z ? rd.fwd : rd.back).size());
      std::vector<int> out;
      bool back = true;
      for (int e : gMap.node[l.n1].in)
        if (gMap.lane[e].road == l.road)
          for (int k : gMap.lane[e].next)
            if (!geo[k].shut) {
              back &= gMap.lane[k].turn == 2;
              if (std::find(out.begin(), out.end(), gMap.lane[k].next[0]) == out.end()) out.push_back(gMap.lane[k].next[0]);
            }
      geo[i].ease = back ? .25f : std::min(1.f, (float)out.size() / std::max(1, same));
    }
  for (int nd = 0; nd < (int)gMap.node.size(); nd++) {  // which paths across a junction come too close to each other, and where
    std::vector<int> ln;
    for (int a : gMap.node[nd].in)
      for (int k : gMap.lane[a].next)
        if (!geo[k].shut) ln.push_back(k);
    std::vector<std::vector<vec3>> pt(ln.size());
    const float st = .7f;
    for (size_t i = 0; i < ln.size(); i++)
      for (float s = 0; s <= gMap.lane[ln[i]].len; s += st) {
        vec3 p, d;
        eval(ln[i], s, p, d);
        pt[i].push_back(p);
      }
    for (size_t i = 0; i < ln.size(); i++)
      for (size_t j = 0; j < ln.size(); j++) {
        if (i == j || geo[ln[i]].from == geo[ln[j]].from) continue;
        Clash c{ln[j], INF, -INF, INF, -INF, false};
        for (size_t a = 0; a < pt[i].size(); a++)
          for (size_t b = 0; b < pt[j].size(); b++) {
            vec3 q = pt[i][a] - pt[j][b];
            if (q.x * q.x + q.z * q.z > 2.3f * 2.3f || fabsf(q.y) > 3) continue;
            c.a0 = std::min(c.a0, a * st);
            c.a1 = std::max(c.a1, a * st);
            c.b0 = std::min(c.b0, b * st);
            c.b1 = std::max(c.b1, b * st);
          }
        if (c.a0 < INF) {
          vec3 p, u, w;
          eval(ln[i], (c.a0 + c.a1) * .5f, p, u);
          eval(ln[j], (c.b0 + c.b1) * .5f, p, w);
          c.merge = dot(u, w) > .7f && c.a1 - c.a0 > 7 && c.b1 - c.b0 > 7;
          clash[ln[i]].push_back(c);
        }
      }
  }
  for (int i = 0; i < n; i++)
    if (gMap.lane[i].link && gMap.lane[i].turn != 0 &&
        !geo[i].shut) {  // where Broadway and an avenue have the green together nobody turns across the other one
      const int f = geo[i].from, rf = gMap.lane[f].road;
      bool cuts = false, other = false;
      for (const Clash &c : clash[i]) {
        const Lane &o = gMap.lane[c.o];
        const int ro = gMap.lane[geo[c.o].from].road;
        cuts |=
            !c.merge && o.turn == 0 && o.phase == gMap.lane[i].phase && ro != rf && (gMap.road[ro].kind == RK_BROADWAY) != (gMap.road[rf].kind == RK_BROADWAY);
      }
      for (int k : gMap.lane[f].next) other |= k != i && !geo[k].shut;
      geo[i].shut = (cuts || (gMap.lane[i].turn == 1 && gMap.lane[i].phase == 0 && len(gMap.node[gMap.lane[i].n0].p - vec3{264, 0, -912}) < 1)) &&
                    other;  // nor right out of the avenue at the rotary: those who cross there would hold up the lane for good
    }
  for (auto &c : clash) c.erase(std::remove_if(c.begin(), c.end(), [&](const Clash &q) { return geo[q.o].shut; }), c.end());
  for (auto &nd : gMap.node)
    for (int i : nd.in) {
      const Lane &l = gMap.lane[i];
      for (int j : nd.in)
        if (j != i)
          for (int k : gMap.lane[j].next)
            if (!geo[k].shut)
              for (float s = 0; s < gMap.lane[k].len; s += 1) {
                vec3 p, d, q, e;
                eval(k, s, p, d);
                eval(i, l.len, q, e);
                const float x = dot(p - q, e), z = fabsf(dot(p - q, vec3{-e.z, 0, e.x}));
                if (x < -1 && x > -9 && z < 1.9f) geo[i].early = std::max(geo[i].early, 1.2f - x);
              }
    }
}
inline void Traffic::init() {
  survey();
  const int nb = (int)gMap.block.size();
  std::vector<std::vector<Kit::Spot>> raw(nb);
  std::vector<std::vector<vec3>> shelter(nb);
  std::vector<std::vector<Kit::Item>> rack(nb);
  World::parallel(nb, [&](int i) {
    const Block &b = gMap.block[i];
    Kit::kerbSpots(b, raw[i]);
    for (auto &q : Kit::furnish(b, Kit::plan(b)).item)
      if (q.kind == PR_SHELTER)
        shelter[i].push_back(q.p);
      else if (q.kind == PR_BIKERACK)
        rack[i].push_back(q);
  });
  for (auto &v : shelter)
    for (vec3 p : v) {
      float s = 0;
      int l = gMap.nearest(p, &s, {0, 0, 0}, false, 12);
      if (l >= 0 && gMap.lane[l].right < 0 && s > 14 && s < gMap.lane[l].len - 8) stops[l].push_back(s);
    }
  // the cars that stand at the kerbs: always the same ones, chosen by the place
  for (int i = 0; i < nb; i++) {
    const Block &b = gMap.block[i];
    Rng q(b.id * 977 + 131);
    const int ds = districtAt({(b.x0 + b.x1) * .5f, 0, (b.z0 + b.z1) * .5f});
    const bool posh = ds == DS_MIDTOWN || (ds == DS_UPPER && b.i >= A6), west = ds == DS_HELLS || ds == DS_PIERS, show = ds == DS_THEATER;
    int wide = 0;
    for (auto &k : raw[i]) {
      Spot o;
      o.p = k.p;
      o.yaw = k.yaw;
      if (wide > 0) {
        wide--;
        continue;
      }
      const float full = k.want == 1 ? .8f : k.want == 2 ? .72f : k.want == 3 ? .78f : ds == DS_PIERS ? .6f : .86f;
      if (!q.chance(full)) {
        if (k.want == 0 && q.chance(.45f)) {
          o.kind = (int8_t)(q.chance(west ? .5f : .25f) ? VK_CHOPPER : q.chance(.5f) ? VK_SPORTBIKE : VK_SCOOTER);
          vec3 rt{-sinf(k.yaw), 0, cosf(k.yaw)};
          o.p += rt * .15f;
          o.yaw += .95f;
        }
      } else if (k.want == 1)
        o.kind = VK_CAB;
      else if (k.want == 2)
        o.kind = (int8_t)(q.chance(.6f) ? VK_TRUCK : VK_VAN);
      else {
        const float f = q.f();
        struct {
          int k;
          float w;
        } t[] = {{VK_SEDAN, .40f},
                 {VK_COMPACT, west ? .24f : .17f},
                 {VK_SUV, posh ? .18f : .13f},
                 {VK_VAN, k.want == 3 ? .04f : .11f},
                 {VK_CAB, .055f},
                 {VK_MUSCLE, west ? .055f : .03f},
                 {VK_SPORT, posh          ? .045f
                            : k.want == 3 ? .035f
                            : show        ? .016f
                                          : .006f},
                 {VK_LIMO, k.want == 3 ? 0
                           : show      ? .035f
                           : posh      ? .03f
                                       : .002f},
                 {VK_POLICE, .008f}};
        float sum = 0, at = 0;
        for (auto &e : t) sum += e.w;
        o.kind = VK_SEDAN;
        for (auto &e : t) {
          at += e.w / sum;
          if (f < at) {
            o.kind = (int8_t)e.k;
            break;
          }
        }
      }
      if (o.kind == VK_LIMO && !spot.empty()) {
        Spot &z = spot.back();
        if (len(z.p - o.p) < 8 && z.kind >= 0)
          o.kind = VK_SEDAN;
        else
          wide = 1;
      }
      if (o.kind == VK_SEDAN && k.want == 0) o.p += vec3{-sinf(k.yaw), 0, cosf(k.yaw)} * q.r(-.12f, .10f);
      o.p += yawDir(k.yaw) * q.r(-.25f, .25f);
      if (k.want != 3) o.yaw += q.r(-.012f, .012f);
      o.locked = q.chance(posh ? .5f : .34f);
      spot.push_back(o);
    }
    for (auto &k : rack[i])
      for (int e = 0; e < 2; e++)
        if (q.chance(.6f)) {
          Spot o;
          vec3 f = yawDir(k.yaw);
          o.p = k.p + f * (e ? .75f : -.75f);
          o.yaw = k.yaw + PI / 2 + q.r(-.15f, .15f);
          o.kind = (int8_t)(q.chance(.8f) ? VK_BMX : VK_SCOOTER);
          spot.push_back(o);
        }
  }
  Rng keep = cars.r;
  cars.r = Rng(5150);
  for (auto &o : spot)
    if (o.kind >= 0) o.col = cars.paintFor(o.kind);
  cars.r = keep;
  spotBin.assign(64 * 64, {});
  for (int i = 0; i < (int)spot.size(); i++)
    if (spot[i].kind >= 0) spotBin[((int)floorf(spot[i].p.x / 40) & 63) * 64 + ((int)floorf(spot[i].p.z / 40) & 63)].push_back(i);
  ag.assign(AG, Agent());
  cell.assign(1024, -1);
  rec.assign(FAR_N, {});
  recT.assign(FAR_N, -1e9f);
  ready = true;
}

// ---- who, where and how many -------------------------------------------------
// Cars per metre of lane at this hour. Midtown is slow all day and only thins out in the small hours; the theatres keep their streets busy until midnight.
inline float Traffic::density(int id) const {
  if (geo[id].shut) return 0;
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  vec3 m = l.p[l.p.size() / 2];
  const int ds = districtAt(m + vec3{0, 5, 0});
  const float h = gEnv.hour;
  auto peak = [&](float at, float wide) {
    float d = fabsf(wrapPi((h - at) * PI / 12)) * 12 / PI;
    return std::max(0.f, 1 - d * d / (wide * wide));
  };
  float day = .30f + .42f * smooth(5.5f, 7.5f, h) * smooth(24.5f, 20, h) + .28f * peak(8.6f, 2.4f) + .34f * peak(17.6f, 3.2f);
  if (ds == DS_THEATER) day = std::max(day, .85f * smooth(17, 19, h) + .9f * smooth(1.8f, .3f, h));
  static const float per[] = {4.0f, 5.4f, 5.2f, 5.2f, 5.0f, 4.2f, 4.0f, 3.7f, 0, 2.0f, 3.0f, 0};
  float k = per[ds];
  if (q.kind == RK_STREET) k *= stHW(33) < q.hw ? .85f : ds == DS_HELLS || ds == DS_TURTLE ? .55f : .72f;
  if (q.kind == RK_BROADWAY) k *= 1.05f;
  if (l.spd > 16) k = std::min(k, 3.4f);
  return k * day * .01f * geo[id].ease;
}
inline int Traffic::kindFor(int id) {
  const Lane &l = gMap.lane[id];
  const Road &q = gMap.road[l.road];
  const int ds = districtAt(l.p[l.p.size() / 2] + vec3{0, 5, 0});
  const float h = gEnv.hour;
  const bool night = h > 22 || h < 5.5f, work = h > 7 && h < 18, fast = l.spd > 16;
  //                          cab  sedan comp sport musc suv  limo police van truck bus sbike chop scoot bmx
  static const float city[] = {45, 17, 5, .7f, 1.8f, 7, 1.6f, 1.7f, 6.5f, 3.4f, 0, 1.4f, 1.0f, 1.4f, 2.6f},
                     hell[] = {33, 22, 9, .5f, 4, 9, .8f, 1.7f, 9, 5, 0, 1.4f, 2.0f, 1.0f, 1.6f},
                     nj[] = {3, 36, 17, 1.2f, 6, 18, .8f, 1.6f, 9, 6, 0, 1.4f, 2.2f, .6f, 0};
  const float *t = q.kind == RK_JERSEY ? nj : ds == DS_HELLS || ds == DS_PIERS || ds == DS_BRIDGE || ds == DS_TURTLE ? hell : city;
  float w[VK_N], sum = 0;
  for (int k = 0; k < VK_N; k++) w[k] = t[k];
  if (l.right < 0 && (q.kind == RK_AVENUE || q.hw > 8) && !fast && ds != DS_JERSEY) w[VK_BUS] = night ? 3 : 11;
  if (night) {
    w[VK_CAB] *= 1.4f;
    w[VK_BMX] = 0;
    w[VK_TRUCK] *= 1.3f;
  }
  if (!work) w[VK_VAN] *= .5f;
  if (ds == DS_THEATER) {
    w[VK_LIMO] *= h > 17 || h < 2 ? 5.f : 2.f;
    if (h > 17) w[VK_CAB] *= 1.25f;
  }
  if (ds == DS_MIDTOWN) w[VK_LIMO] *= 2.2f;
  if (ds == DS_GARMENT && work) w[VK_VAN] *= 2, w[VK_TRUCK] *= 2;
  if (fast || q.kind == RK_BRIDGE) w[VK_BMX] = 0, w[VK_SCOOTER] = 0, w[VK_CAB] *= .7f, w[VK_SEDAN] *= 1.5f;
  if (std::string(q.name) == "EAST RIVER DR") w[VK_TRUCK] = w[VK_BUS] = 0;
  if (hero.heat > 0) w[VK_POLICE] = 0;
  for (float x : w) sum += x;
  float f = r.f() * sum;
  for (int k = 0; k < VK_N; k++)
    if ((f -= w[k]) < 0) return k;
  return VK_CAB;
}
// Could the player notice something appearing at p? Behind him, round a corner or beyond reach he could not.
inline bool Traffic::seen(vec3 p, float reach) {
  const vec3 eye = hero.mode == PM_BOARD ? cam.eye : mcam.eye, q = p + vec3{0, 1.2f, 0}, d = q - eye;
  const float L = len(d);
  if (L > reach) return false;
  if (L < 16) return true;
  float c = dot(d, flat(hero.look)) / (L * std::max(.05f, len(flat(hero.look))));
  if (player.lookBack) c = -c;
  if (c < .52f) return false;
  return W.clear(eye, q);
}
// Puts a new driver on a lane. open: even where the player can see it, for filling the streets at the start.
inline bool Traffic::put(int id, float s, bool open) {
  const int kind = kindFor(id);
  const VehSpec &sp = VEH[kind];
  const Lane &l = gMap.lane[id];
  const float back = sp.axF + sp.half.x;
  if (s < back + 2 || s > l.len - sp.half.x - 3) return false;
  vec3 p, d;
  eval(id, s - sp.axF, p, d);
  const vec3 rt{-d.z, 0, d.x};
  const float D = len(flat(p - hero.p));
  if (D < (open ? 13.f : 30.f)) return false;
  auto hits = [&](vec3 q, float hx, float hz) {
    vec3 e = q - p;
    return fabsf(e.y) < 4 && fabsf(dot(e, d)) < sp.half.x + hx + 2.2f && fabsf(dot(e, rt)) < sp.half.z + hz + .35f;
  };
  int slot_ = -1;
  for (int i = 0; i < AG; i++) {
    const Agent &o = ag[i];
    if (!o.on) {
      if (slot_ < 0) slot_ = i;
      continue;
    }
    if (hits(o.p, VEH[o.kind].half.x, VEH[o.kind].half.z)) return false;
  }
  if (slot_ < 0) return false;
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL && hits(c.p, c.s().half.x, c.s().half.z)) return false;
  if (!open && D < SIGHT && seen(p, SIGHT)) return false;
  float go = l.spd * .75f;
  go = std::min(go, sqrtf(3.2f * std::max(0.f, l.len - s - 5)));
  for (int e = lo[id]; e < hi[id]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - (sp.half.x - sp.axF), b = s - back - o.s - noseOf(o);
    if (o.s > s) {
      go = std::min(go, sqrtf(o.v * o.v + 3.2f * std::max(0.f, f - 2.5f)));
      break;
    }
    if (b < 3 + o.v * 1.1f + std::max(0.f, o.v * o.v - go * go) / 5) return false;
  }
  Agent &a = ag[slot_];
  a = Agent();
  a.on = true;
  a.kind = (uint8_t)kind;
  a.gen = ++cars.gens;
  a.col = cars.paintFor(kind);
  a.drv = kind == VK_POLICE ? DR_COP : DR_CIVIL;
  a.at = tick;
  a.plan[0] = id;
  a.s = s;
  extend(a, 0);
  a.rude = kind == VK_CAB ? r.r(.35f, 1) : kind == VK_LIMO || kind == VK_BUS ? r.r(0, .4f) : r.r(0, .8f);
  a.pace = r.r(.84f, 1.08f) + a.rude * .10f;
  a.head = lerp(1.45f, .75f, a.rude) * r.r(.9f, 1.1f);
  a.s0 = lerp(2.7f, 1.4f, a.rude);
  a.A = lerp(1.9f, 2.9f, a.rude);
  a.off = r.r(.75f, 1.9f);
  a.vacant = kind == VK_CAB && r.chance(gEnv.hour > 16 && gEnv.hour < 19 ? .15f : .45f);
  if (kind == VK_BUS || kind == VK_TRUCK) a.A = 1.15f, a.pace *= .84f, a.s0 += .5f;
  if (kind == VK_BMX) a.pace = r.r(6.5f, 8.2f) / l.spd, a.A = 1.4f, a.head = .5f, a.s0 = 1;
  if (kind == VK_SCOOTER) a.pace = std::min(a.pace, 11 / l.spd);
  if (kind == VK_SPORTBIKE || kind == VK_CHOPPER) a.A = 3.6f, a.head = .7f, a.pace += .15f;
  if (sp.cls != VC_CAR) a.s0 = 1.2f;
  a.v = std::min(go, l.spd * a.pace);
  a.odo = r.r(0, 50);
  a.mindT = r.f();
  stand(a);
  return true;
}
// Axles on the path, the body between them. Used when a car first appears or comes back to its lane from nowhere.
inline void Traffic::stand(Agent &a) {
  const VehSpec &sp = VEH[a.kind];
  vec3 d, e;
  along(a, 0, a.F, d);
  a.F += vec3{-d.z, 0, d.x} * a.lat;
  along(a, sp.axR - sp.axF, a.T, e);
  a.T += vec3{-e.z, 0, e.x} * a.lat;
  a.dir = norm(a.F - a.T);
  a.T = a.F - a.dir * (sp.axF - sp.axR);
  a.p = a.T - a.dir * sp.axR;
}
inline void Traffic::drop(Agent &a) {
  if (a.car >= 0 && slot[a.car] == a.gen && cars.v[a.car].on && cars.v[a.car].gen == a.gen) cars.remove(a.car);
  if (a.car >= 0) slot[a.car] = 0;
  a.on = false;
  a.car = -1;
}
inline void Traffic::release(int car) {
  for (auto &a : ag)
    if (a.on && a.car == car) {
      slot[car] = 0;
      a.on = false;
      a.car = -1;
      Vehicle &c = cars.v[car];
      if (c.mode == VM_RAIL) c.mode = VM_SIM;
      c.lane = -1;
      c.in = VehCtl();
    }
}
inline void Traffic::sweep(vec3 p, float R) {
  for (auto &a : ag)
    if (a.on && len(a.p - p) < R) drop(a);
}

// The player has been moved: start again around the new place, with queues at the lights as if it had always been there.
inline void Traffic::reset(vec3 c) {
  for (auto &a : ag)
    if (a.on) {
      if (a.car >= 0 && a.car == hero.veh)
        slot[a.car] = 0, a.on = false;
      else
        drop(a);
    }
  for (auto &o : spot)
    if (o.car >= 0) {
      Vehicle &v = cars.v[o.car];
      if (v.on && slot[o.car] && o.car != hero.veh) cars.remove(o.car);
      slot[o.car] = 0;
      o.car = -1;
    }
  mid = spotMid = {1e6f, 0, 0};
  act.clear();
  jam = 0;
  coverage(c);
  for (int pass = 0; pass < 3; pass++)
    for (auto &q : act) {
      const float L = gMap.lane[q.lane].len, n = q.want * ease * L / 3;
      int k = (int)n + (r.f() < n - (int)n);
      while (k-- > 0) put(q.lane, r.r(4, L - 4), true);
    }
  const float dt = .1f;
  for (int k = 170; k-- > 0;) {
    clock_ = gTime - k * dt;
    sort();
    obstacles();
    for (int i = 0; i < AG; i++)
      if (ag[i].on) {
        think(i);
        move(i, dt);
        if ((k + i) % 3 == 0) ponder(i, .3f);
      }
  }
  clock_ = gTime;
  for (auto &a : ag) {
    a.at = tick;
    a.wait = std::min(a.wait, 3.f);
  }
}
// The lanes in reach and how many cars each should carry. The road the player is on, and what he can look along, gets its full share.
inline void Traffic::coverage(vec3 c) {
  if (len(flat(c - mid)) < 18 && actT > 0) return;
  mid = c;
  actT = 6;
  std::vector<int> ln;
  gMap.around(c, SIGHT + 20, ln);
  act.clear();
  float sum = 0;
  for (int id : ln) {
    const Lane &l = gMap.lane[id];
    vec3 a = l.p[0], b = l.p.back();
    float d = INF;
    for (auto &q : l.p) d = std::min(d, len(flat(q - c)));
    if (d > SIGHT + 20 || l.len < 16) continue;
    const bool sight = fabsf(cross(norm(flat(b - a)), flat(c - a)).y) < 24 || d < 100;
    float w = density(id) * (sight ? 1.f : .5f);
    act.push_back({id, w});
    sum += w * l.len;
  }
  const float most = AG * .9f;
  if (sum > most)
    for (auto &q : act) q.want *= most / sum;
}
inline void Traffic::refill(vec3 c) {
  // jam: share of drivers who have been standing for long without a red light. The more it is, the fewer come and the sooner those out of sight leave, so that
  // a full junction clears again. Every lane has its own share, but lanes that a green light has just emptied would draw in more and more cars, so there is a
  // limit for all of them together too. A chase empties the streets: people hear it coming
  coverage(c);
  if (act.empty()) return;
  const float few = ease * (1 - .6f * sat(jam * 8 - .1f)) * (hero.heat > 2 ? .38f : hero.heat > 1 ? .55f : 1.f), soon = 1 + 2.5f * sat(jam * 8 - .1f);
  float all = 0;
  for (auto &q : act) all += q.want * gMap.lane[q.lane].len;
  all = (all * 1.2f + 60) * few;
  for (int k = 0; k < 4 && ord.size() < all; k++) {
    const Act &q = act[r.i((int)act.size())];
    const float L = gMap.lane[q.lane].len, n = (float)(hi[q.lane] - lo[q.lane]);
    if (n + r.f() > q.want * L * few) continue;
    float held = 0;
    for (int e = lo[q.lane]; e < hi[q.lane]; e++) held += ag[ord[e]].wait;
    if (held > 5 * n && n > 1) continue;
    if (put(q.lane, r.r(4, L - 4), false)) {
      sort();
      break;
    }
  }
  Agent &a = ag[tick % AG];
  if (!a.on || a.st != T_DRIVE) return;
  const float d = len(flat(a.p - c));
  const bool clean = a.car < 0 || (!cars.v[a.car].mission && !cars.v[a.car].stolen);
  if (!clean) return;
  const float w = a.wait * soon;
  jam += ((a.wait > 12) - jam) * .0015f;
  if (d > GONE || (d > (hero.heat > 1 ? 60 : 110) && ord.size() > all * 1.06f && !seen(a.p)) || (d > 120 && w > 10 && !seen(a.p)) ||
      (d > 60 && a.slow > 48 && !seen(a.p)) || (d > 90 && w > 22 && !seen(a.p)) || (d > 45 && w > 45 && !seen(a.p)) ||
      (d > 170 && gMap.lane[a.plan[0]].link == false && hi[a.plan[0]] - lo[a.plan[0]] > 3 + 26 * gMap.lane[a.plan[0]].len * .01f && !seen(a.p)))
    drop(a);
}

// ---- the tick ----------------------------------------------------------------
// Agents in the order they stand on their lanes. The order hardly changes from tick to tick, so sorting by insertion is next to free.
inline void Traffic::sort() {
  for (int l : touched) lo[l] = hi[l] = 0;
  touched.clear();
  static std::vector<uint8_t> has;
  has.assign(AG, 0);
  size_t n = 0;
  for (int i : ord)
    if (ag[i].on && ag[i].st == T_DRIVE) ord[n++] = i, has[i] = 1;
  ord.resize(n);
  for (int i = 0; i < AG; i++)
    if (ag[i].on && ag[i].st == T_DRIVE && !has[i]) ord.push_back(i);
  auto less = [&](int a, int b) {
    const Agent &x = ag[a], &y = ag[b];
    return x.plan[0] != y.plan[0] ? x.plan[0] < y.plan[0] : x.s < y.s;
  };
  for (size_t i = 1; i < ord.size(); i++) {
    int v = ord[i];
    size_t j = i;
    while (j > 0 && less(v, ord[j - 1])) {
      ord[j] = ord[j - 1];
      j--;
    }
    ord[j] = v;
  }
  for (size_t i = 0; i < ord.size();) {
    int l = ag[ord[i]].plan[0];
    size_t j = i;
    while (j < ord.size() && ag[ord[j]].plan[0] == l) j++;
    lo[l] = (int)i;
    hi[l] = (int)j;
    touched.push_back(l);
    i = j;
  }
}
// Everything a driver must not run into, hashed by place.
inline void Traffic::obstacles() {
  asks.clear();
  for (int i : ord)
    if (Agent &a = ag[i]; a.askLane >= 0) {
      if (a.wait < 1) {
        a.askLane = -1;
        a.asked = 0;
        continue;
      }
      const Lane &l = gMap.lane[a.askLane];
      asks.push_back({a.askLane, i, a.s * l.len / gMap.lane[a.plan[0]].len - rearOf(a)});
    }
  ob.clear();
  for (int i = 0; i < AG; i++)
    if (const Agent &a = ag[i]; a.on && a.st == T_DRIVE) {
      const VehSpec &s = VEH[a.kind];
      ob.push_back({a.p, a.dir, a.dir * a.v, s.half.x, s.half.z, i, -1});
    }
  for (auto &c : cars.v)
    if (c.on && c.mode != VM_RAIL) ob.push_back({c.p, norm(flat(c.fwd())), c.v, c.s().half.x, c.s().half.z, 1000 + c.id, -1});
  if (recd.count) {
    const Snap &s = recd.at(recd.count - 1);
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      if (n.id < 0 || n.pose == PK_DRIVE || n.pose == PK_ENTER) continue;
      vec3 f = yawDir(n.yaw);
      ob.push_back({n.p, f, f * n.speed, .3f, .3f, 2000 + i, -1});
    }
  }
  if (!hero.riding() && hero.mode != PM_SWIM) ob.push_back({hero.p, yawDir(hero.yaw), hero.v, .32f, .32f, 3000, -1});
  std::fill(cell.begin(), cell.end(), -1);
  for (int i = 0; i < (int)ob.size(); i++) {
    int k = ((int)floorf(ob[i].p.x / 20) & 31) * 32 + ((int)floorf(ob[i].p.z / 20) & 31);
    ob[i].next = cell[k];
    cell[k] = i;
  }
}
inline void Traffic::step(float dt, vec3 c) {
  if (!ready) init();
  tick++;
  clock_ = gTime;
  actT -= dt;
  if (len(flat(c - last)) > 60) reset(c);
  last = c;
  hear(c);
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on || a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (!v.on || v.gen != a.gen) {
      slot[a.car] = 0;
      a.on = false;
      continue;
    }
    if (v.driver == DR_PLAYER || v.stolen || v.mission) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      continue;
    }
    if (a.st == T_DRIVE && v.mode != VM_RAIL) {
      a.st = T_HIT;
      a.tm = 0;
      a.wait = 0;
    }
  }
  sort();
  obstacles();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    if (a.st != T_DRIVE) {
      crashed(i, dt);
      continue;
    }
    const int ph = (int)((tick + i) & 3);
    if (a.car >= 0) {
      if (ph & 1) think(i);
      move(i, dt);
      sync(i, dt);
    } else if (!ph) {
      think(i);
      move(i, (tick - a.at) * dt);
    }
    a.at = a.car >= 0 || !ph ? tick : a.at;
    if (((tick + i) & 31) == 0 && ag[i].on) ponder(i, 32 * dt);
  }
  refill(c);
  if ((tick & 3) == 0) {
    promote(c);
    record();
  }
  if (tick % 5 == 0) parked(c);
}

// ---- which of them are real --------------------------------------------------
// The nearest drivers hold slots in `cars`. Either side of the border looks the same, so this may happen in plain sight.
inline void Traffic::promote(vec3 c) {
  int other = 0;
  for (auto &v : cars.v) other += v.on && !slot[v.id];
  const int room = std::max(0, VEH_MAX - KEEP - other), most = std::max(0, room - std::min(kerb, room / 3));
  const vec3 q = c + flat(hero.v) * .7f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i = 0; i < AG; i++) {
    Agent &a = ag[i];
    if (!a.on) continue;
    float d = len(a.p - q);
    if (a.car >= 0) d = a.st != T_DRIVE || cars.v[a.car].health < .97f || cars.v[a.car].dent >= 0 ? d * .4f : d * .85f;
    if (d < 150)
      o.push_back({d, i});
    else if (a.car >= 0)
      o.push_back({1e4f + d, i});
  }
  std::sort(o.begin(), o.end());
  int left = most;
  for (auto &e : o) {
    Agent &a = ag[e.second];
    if (e.first < 1e4f && left > 0) {
      left--;
      continue;
    }
    if (a.car < 0) continue;
    Vehicle &v = cars.v[a.car];
    if (a.st != T_DRIVE || v.health < .97f || v.dent >= 0 || v.broken || v.driver < 0) {
      if (e.first > 90 && !seen(a.p))
        drop(a);
      else
        left--;
      continue;
    }
    slot[a.car] = 0;
    cars.remove(a.car);
    a.car = -1;
  }
  left = most;
  for (auto &e : o) {
    if (left-- <= 0 || e.first >= 1e4f) break;
    Agent &a = ag[e.second];
    if (a.car >= 0) continue;
    int free_ = 0;
    for (auto &v : cars.v) free_ += !v.on;
    if (free_ <= KEEP) break;
    if (a.at != tick) {
      move(e.second, (tick - a.at) * DT);
      a.at = tick;
    }
    int i = cars.spawn(a.kind, a.p, atan2f(a.dir.z, a.dir.x), VM_RAIL, a.col);
    if (i < 0) break;
    Vehicle &v = cars.v[i];
    v.gen = a.gen;
    v.driver = a.drv;
    v.engine = VEH[a.kind].cls != VC_BICYCLE;
    a.car = i;
    slot[i] = a.gen;
    for (int k = 0; k < 4; k++) v.spin[k] = a.odo / v.s().wheelR, v.contact[k] = true;
    sync(e.second, DT);
  }
}
// The kerb. A space keeps its car; when somebody drives it away the space stays empty for a while.
inline void Traffic::parked(vec3 c) {
  if (len(flat(c - spotMid)) > 9) {
    spotMid = c;
    near_.clear();
    for (int a = -7; a <= 7; a++)
      for (int b = -7; b <= 7; b++)
        for (int i : spotBin[(((int)floorf(c.x / 40) + a) & 63) * 64 + (((int)floorf(c.z / 40) + b) & 63)])
          if (len(flat(spot[i].p - c)) < 262) near_.push_back(i);
  }
  int other = 0, moving = 0;
  for (auto &v : cars.v)
    if (v.on) {
      if (!slot[v.id])
        other++;
      else if (slot[v.id] < PARKED)
        moving++;
    }
  const int room = std::max(0, VEH_MAX - KEEP - other), most = std::max(0, std::min(room - moving, std::max(room / 3, 6)));
  const vec3 q = c + flat(hero.v) * .5f;
  static std::vector<std::pair<float, int>> o;
  o.clear();
  for (int i : near_) {
    Spot &k = spot[i];
    if (k.car >= 0) {
      Vehicle &v = cars.v[k.car];
      if (!v.on || v.gen != PARKED + i) {
        slot[k.car] = 0;
        k.car = -1;
        k.gone = gTime;
        continue;
      }
      if (v.mode != VM_PARKED || v.driver >= 0 || v.stolen || v.mission || v.health < .97f || v.dent >= 0 || len(flat(v.p - k.p)) > .4f) {
        if (player.target == k.car && v.driver < 0) continue;
        slot[k.car] = 0;
        stray.push_back({k.car, v.gen, gTime});
        k.car = -1;
        k.gone = gTime;
        continue;
      }
    } else if (gTime - k.gone < 900)
      continue;
    float d = len(flat(k.p - q));
    for (auto &v : cars.v)
      if (v.on && v.mode == VM_SIM && v.id != hero.veh && dot(v.v, v.v) > 9) d = std::min(d, len(flat(k.p - v.p - v.v * .4f)) + 8);
    if (k.car >= 0) d *= .85f;
    if (d < 70 || k.car >= 0) o.push_back({d, i});
  }
  std::sort(o.begin(), o.end());
  kerb = 0;
  for (auto &e : o) kerb += e.first < 55;
  for (size_t e = 0; e < o.size(); e++) {
    Spot &k = spot[o[e].second];
    if ((int)e < most && o[e].first < 70) continue;
    if (k.car >= 0) {
      slot[k.car] = 0;
      cars.remove(k.car);
      k.car = -1;
    }
  }
  for (size_t e = 0; e < o.size() && (int)e < most; e++) {
    Spot &k = spot[o[e].second];
    if (k.car >= 0 || o[e].first >= 70) continue;
    int free_ = 0;
    for (auto &v : cars.v) free_ += !v.on;
    if (free_ <= KEEP) break;
    const vec3 p = k.p;
    const float R = VEH[k.kind].half.x;
    bool taken = len(flat(hero.p - p)) < 1.2f && !hero.riding();
    for (auto &v : cars.v)
      if (v.on && fabsf(v.p.y - p.y) < 3 && len(flat(v.p - p)) < 9) {
        vec3 l = v.local(p), h = v.s().half;
        taken |= fabsf(l.x) < h.x + R * .9f && fabsf(l.z) < h.z + VEH[k.kind].half.z * .8f;
      }
    if (taken) continue;
    const int i = cars.spawn(k.kind, p, k.yaw, VM_PARKED, k.col);
    if (i < 0) break;
    cars.v[i].gen = PARKED + o[e].second;
    cars.v[i].locked = k.locked;
    k.car = i;
    slot[i] = PARKED + o[e].second;
  }
  // what was ours once and stands about: taken away when nobody can see it any more
  for (size_t i = 0; i < stray.size();) {
    Vehicle &v = cars.v[stray[i].car];
    if (!v.on || v.gen != stray[i].gen) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    if (v.driver == DR_PLAYER || v.mission || stray[i].car == hero.veh || player.target == stray[i].car) {
      stray[i].t = gTime;
      i++;
      continue;
    }
    const float d = len(flat(v.p - c)), t = gTime - stray[i].t;
    if (v.driver == DR_NONE && !v.stolen && !v.wrecked && t > 14 && d < 120 && hero.heat <= 0 && dot(v.v, v.v) < .1f && v.health > .35f &&
        (v.s().cls != VC_CAR || v.up().y > .6f) && len(v.p - hero.p) > 4 && fetch(v.id)) {
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    const bool own = v.stolen && !v.wrecked, many = stray.size() > (own ? 14u : v.wrecked ? 4u : 8u);
    if (v.driver <= DR_CIVIL &&
        ((own ? d > 260 && t > 90 : d > 110 && t > 6) || (many && (own ? d > 110 : d > 22) &&
                                                          t > (own         ? 90
                                                               : v.wrecked ? 15
                                                                           : 40))) &&
        !seen(v.p)) {
      cars.remove(stray[i].car);
      stray[i] = stray.back();
      stray.pop_back();
      continue;
    }
    i++;
  }
}
// ---- how they drive ----------------------------------------------------------
// think() looks at the road ahead and asks for an acceleration, move() carries it out, ponder() takes the slower decisions: lanes, stops, horns.

static const float HANDS[VK_N] = {1, 1, 1.12f, 1, 1, 1, .8f, 1, .95f, .82f, .72f, 1.25f, 1.15f, 1.15f, 1.15f};  // how briskly each kind takes a bend

inline int Traffic::pick(const Agent &a, int id) {  // the way across the next junction
  const auto &nx = gMap.lane[id].next;
  if (nx.empty()) return -1;
  if (nx.size() == 1) return nx[0];
  const bool long_ = a.kind == VK_BUS || a.kind == VK_LIMO;
  float w[24], sum = 0;
  const int n = std::min(24, (int)nx.size());
  for (int i = 0; i < n; i++) {
    const Lane &k = gMap.lane[nx[i]];
    const int out = k.next[0];
    const Lane &l = gMap.lane[out];
    float q = k.turn == 0 ? 1.f : k.turn == 2 ? .004f : .42f;
    if (long_ && k.turn != 0) q *= .02f;
    if (a.kind == VK_TRUCK && k.turn != 0) q *= .4f;
    if (gMap.road[l.road].kind == RK_STREET && k.turn != 0 && a.kind == VK_BUS) q *= .1f;
    q *= .25f + std::min(1.f, density(out) * 22);
    const float full = (hi[out] - lo[out]) * 8.f / l.len;
    q *= full > .8f ? .06f : full > .55f ? .45f : 1;
    if (a.panic > 0) q *= dot(norm(flat(l.p.back() - l.p[0])), norm(flat(l.p[0] - a.fear))) > .3f ? 1.f : .1f;
    if (l.next.empty()) q *= .01f;
    q *= geo[out].ease;
    if (k.turn == 0 && gMap.road[l.road].kind != gMap.road[gMap.lane[id].road].kind) q *= .2f;
    if (geo[nx[i]].shut || geo[out].shut) q = 1e-9f;
    w[i] = q;
    sum += q;
  }
  float f = r.f() * sum;
  for (int i = 0; i < n; i++)
    if ((f -= w[i]) < 0) return nx[i];
  return nx[0];
}
inline void Traffic::extend(Agent &a, int from) {
  for (int k = from + 1; k < 4; k++)
    a.plan[k] = a.plan[k - 1] < 0 ? -1 : gMap.lane[a.plan[k - 1]].link ? gMap.lane[a.plan[k - 1]].next[0] : pick(a, a.plan[k - 1]);
}

// Whatever lies near the next `reach` metres of the way.
inline void Traffic::gather_(const Agent &a, float reach) {
  cand.clear();
  const vec3 m = pp[pn / 2];
  const float R = reach * .5f + 9;
  const int x0 = (int)floorf((m.x - R) / 20), x1 = (int)floorf((m.x + R) / 20), z0 = (int)floorf((m.z - R) / 20), z1 = (int)floorf((m.z + R) / 20);
  for (int x = x0; x <= x1; x++)
    for (int z = z0; z <= z1; z++)
      for (int i = cell[(x & 31) * 32 + (z & 31)]; i >= 0; i = ob[i].next) {
        const Ob &o = ob[i];
        if (o.who < 1000 && ag[o.who].gen == a.gen) continue;
        vec3 d = o.p - m;
        if (d.x * d.x + d.z * d.z < (R + o.hx) * (R + o.hx) && fabsf(d.y) < 9) cand.push_back(i);
      }
}
static inline float slope(const Traffic::Agent &a) {
  return lerp(.85f, .36f, smooth(2.5f, 7, a.v));
}  // metres to the side per metre ahead a driver is prepared to steer
static inline float swing(const Traffic::Agent &a) {
  return 3 + 1.5f * (VEH[a.kind].axF - VEH[a.kind].axR);
}  // clear road needed in front to get round something
// How far the way is clear if the driver moves over to `lat`, measured from the front bumper.
inline Traffic::Hit Traffic::probe(const Agent &a, float lat, float margin) {
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, hw = sp.half.z, lag = (sp.axF - sp.axR) * .8f, turn = fabsf(lat - a.lat) < .05f ? 99.f : slope(a) / fabsf(lat - a.lat),
              rate = (sp.cls == VC_CAR ? 2.f : 3.f) / std::max(a.v, .5f);
  Hit h;
  auto side = [&](float x) {
    return a.lat + (lat - a.lat) * std::max(0.f, std::min(1 - expf(-rate * (x - a.v * .18f)), (x - .3f) * turn));
  };  // side: where move() will have brought the car after x metres
  for (int i : cand) {
    const Ob &o = ob[i];
    const bool walks = o.who >= 2000;
    const int n = walks ? 2 : std::max(1, std::min(5, (int)(o.hx / o.hz + .6f)));
    const float big = o.hx + hw + fabsf(lat) + 3.5f;
    bool close = false;
    for (int j = 0; j < pn && !close; j++) {
      const float x = o.p.x - pp[j].x, z = o.p.z - pp[j].z;
      close = x * x + z * z < big * big;
    }
    if (!close) continue;
    const vec3 rt{-o.f.z, 0, o.f.x};
    for (int k = 0; k < n + (n > 1 ? 4 : 0); k++) {  // a box as a row of circles and its four corners
      const bool tip = k >= n;
      const float r = tip ? .06f : o.hz, R = r + hw + (walks ? margin + .22f : margin);
      vec3 c = walks    ? o.p + o.v * (k * .8f)
               : tip    ? o.p + o.f * ((k & 1 ? 1.f : -1.f) * (o.hx - r)) + rt * ((k - n < 2 ? 1.f : -1.f) * (o.hz - r))
               : n == 1 ? o.p
                        : o.p + o.f * ((o.hx - o.hz) * (2.f * k / (n - 1) - 1));
      int b = 0;
      float bd = INF;
      for (int j = 0; j < pn; j++) {
        float x = c.x - pp[j].x, z = c.z - pp[j].z, d = x * x + z * z;
        if (d < bd) bd = d, b = j;
      }
      vec3 e = c - pp[b];
      if (fabsf(e.y) > 2.6f) continue;
      const float x = b * px_[1] + dot(e, pd[b]);
      if (x < nose - .4f || (b == pn - 1 && x > b * px_[1] + 1.5f)) continue;
      const float z = -e.x * pd[b].z + e.z * pd[b].x, dev = std::min(fabsf(z - side(x)), fabsf(z - side(x - lag)));
      if (dev > R) continue;
      const float q = sat((dev - hw) / r), d = x - r * sqrtf(1 - q * q) - nose;
      if (d < h.d) h = {d, dot(o.v, pd[b]), o.who};
    }
  }
  return h;
}
// Is somebody right next to this car on the side it wants to move to?
inline bool Traffic::beside(const Agent &a, float lat) {
  const VehSpec &sp = VEH[a.kind];
  const float way = lat > a.lat ? 1.f : -1.f, nose = sp.half.x + .5f, reach = sp.half.z + std::min(.9f, fabsf(lat - a.lat)) + .12f;
  const vec3 rt = vec3{-a.dir.z, 0, a.dir.x} * way;
  for (int i : cand) {
    const Ob &o = ob[i];
    const vec3 d = o.p - a.p;
    if (fabsf(d.y) > 2.5f) continue;
    const float cx = fabsf(dot(o.f, a.dir)), cz = fabsf(dot(o.f, rt)), x = dot(d, a.dir), z = dot(d, rt);
    if (z > 0 && z - (o.hz * cx + o.hx * cz) < reach && fabsf(x) < nose + o.hx * cx + o.hz * cz) return true;
  }
  return false;
}
// Room in front of the bumper (way 1) or behind the car (way -1), straight along the body.
inline float Traffic::space(const Agent &a, int me, float way, int *who) const {
  const VehSpec &sp = VEH[a.kind];
  const vec3 f = a.dir * way, rt{-f.z, 0, f.x};
  float room = 20;
  for (auto &o : ob) {
    if (o.who == me || o.who == 1000 + a.car) continue;
    const vec3 d = o.p - a.p;
    const float x = dot(d, f), cx = fabsf(dot(o.f, f)), cz = fabsf(dot(o.f, rt));
    if (x < 0 || fabsf(d.y) > 3 || fabsf(dot(d, rt)) > sp.half.z + .25f + o.hx * cz + o.hz * cx) continue;
    const float free_ = x - sp.half.x - (o.hx * cx + o.hz * cz) + std::min(0.f, dot(o.v, f)) * 1.5f;
    if (free_ < room) {
      room = free_;
      if (who) *who = o.who;
    }
  }
  return room;
}
static inline float follow(float gap, float vl, float v, float A, float T, float s0) {  // the braking half of the intelligent driver model
  if (gap < .05f) return -8;
  const float s = s0 + std::max(0.f, v * T + v * (v - vl) / (2 * sqrtf(A * 2.6f)));
  return std::max(-8.f, A * (1 - (s / gap) * (s / gap)));
}
static inline float eta(float d, float v, float A) { return (sqrtf(v * v + 2 * A * std::max(0.f, d)) - v) / A; }  // seconds for d metres, speeding up
static inline float halt(float d, float v) {
  return d < .12f ? (v > .05f ? -5.f : 0) : v * v / (2 * d) < 1.1f && d > v * 1.1f + 1 ? 99.f : std::max(-8.f, follow(d + 1, 0, v, 2, .55f, 1));
}  // to come to rest d ahead

// The junction in front: lights, room beyond it and whose turn it is. Returns the acceleration it allows; hold is set when something other than a light is the
// reason to wait.
inline float Traffic::junction(Agent &a, float &hold) {
  const int now_ = a.plan[0];
  const Lane &l = gMap.lane[now_];
  const VehSpec &sp = VEH[a.kind];
  const float nose = sp.half.x - sp.axF, body = sp.half.x * 2, v = a.v, end = l.len - a.s;
  const int lk = l.link ? now_ : a.plan[1];
  if (lk < 0) return halt(end - nose - 1, v);
  const float base = l.link ? -a.s : end, line = end - nose - a.off - (l.link ? 0 : geo[now_].early);
  const bool before = !l.link && end - nose > .15f;
  if (!l.link && line > v * v * .25f + v * 1.5f + 9) return 99;
  const Lane &q = gMap.lane[lk];
  float best = 99;
  const bool out = a.panic > 0 || a.lights & VL_SIREN || a.clear > 0;
  const Junction &j = gMap.node[q.n0];
  const Signal sg = gMap.light(q.n0, q.phase, clock_);
  const float hard = v * v / (2 * std::max(line, .1f));
  a.why = 0;
  auto stop = [&](bool light, char why = 'l') {
    a.why = why;
    best = std::min(best, halt(std::max(line, -.2f), v));
    if (!light) hold = std::min(hold, std::max(line, 0.f));
    a.run = false;
  };  // hard: braking it takes to stop at the line
  if (before) {
    if (a.give > 0 && !out && hard < 6) {
      stop(false, 's');
      return best;
    }
    if (j.signal && !out) {
      if (sg == SG_RED && (!a.run || hard < 5)) {
        stop(true);
        return best;
      }
      if (sg == SG_YELLOW && (!a.run || v < 3)) {
        if (hard < 3.8f - a.rude * .8f || (hard < 6 && line > v * 2.7f)) {
          stop(true);
          return best;
        }
        a.run = true;
      }
      if (sg == SG_GREEN) a.run = false;
    }
    // room on the far side? Most drivers keep the crossing clear
    const int ex = q.next[0];
    float room = INF, vl = 0;
    if (lo[ex] < hi[ex]) {
      const Agent &o = ag[ord[lo[ex]]];
      room = o.s - rearOf(o);
      vl = o.v;
    }
    if (room < 34) {
      float need = body + 1.2f;
      for (int e : gMap.node[q.n0].in)
        for (int k : gMap.lane[e].next)
          if (gMap.lane[k].next[0] == ex)
            for (int i = lo[k]; i < hi[k]; i++) need += VEH[ag[ord[i]].kind].half.x * 2 + 1.8f;
      if (room + vl * 2.2f < need && !(a.rude > .93f && room + body * .7f > need && a.wait < 9) && hard < 6) {
        stop(false, 'x');
        return best;
      }
    }
  }
  const bool minor = !j.signal && !l.link;
  bool cross_ = false;
  for (const Clash &c : clash[lk]) {  // everybody whose path crosses this one
    const Lane &o = gMap.lane[c.o];
    const float zone = base + c.a0 - nose;
    if (zone < -.4f) continue;
    const float past = zone + (c.a1 - c.a0) + body;
    bool yield_ = false, wait_ = false;
    cross_ |= geo[c.o].pr > geo[lk].pr - .5f;
    for (int i = lo[c.o]; i < hi[c.o]; i++) {
      const Agent &x = ag[ord[i]];
      if (x.s - rearOf(x) > c.b1 || x.gen == a.gen || (x.v < .1f && x.wait > 1.5f && x.foe >= 0 && x.foe < 1000 && &ag[x.foe] == &a)) continue;
      const bool in = x.s + noseOf(x) > c.b0 - .3f;
      if (!in && gMap.lane[c.o].link && x.v < .1f && x.wait > 1.5f && x.foe >= 2000 && j.signal && sg == SG_GREEN && gMap.lane[c.o].phase != q.phase)
        continue;  // caught by people at the edge of the junction: let him stand, he is in nobody's way yet
      if (c.merge && in) {
        const float gap = base + c.a0 + (x.s - c.b0) * (c.a1 - c.a0) / (c.b1 - c.b0) - rearOf(x) - nose;
        if (gap > -.5f) {
          best = std::min(best, follow(gap, x.v, v, a.A, a.head, a.s0));
          hold = std::min(hold, gap);
          continue;
        }
      }
      if (x.v > 2 && !c.merge && (x.foe < 0 || x.cd[0] > 6) && eta(c.b1 + rearOf(x) - x.s, x.v, .5f) + .7f < eta(std::max(0.f, zone), v, 3))
        continue;  // the paths run together for a while: fall in behind him. Or he will be gone before this one gets there
      if (in || before || (x.ticket < a.ticket && !(a.wait > 3 && x.v < .1f && x.wait > 3))) wait_ = true;
    }
    // those still on their way to it: the better road goes first, but who has waited longer gains right of way over those who can still stop
    const int from = geo[c.o].from;
    if (before && !wait_ && a.wait < 2.5f && hard < 2.4f && lo[from] < hi[from]) {
      const Agent &x = ag[ord[hi[from] - 1]];
      wait_ = x.wait > 5 && x.v < .5f && x.plan[1] == c.o && gMap.lane[from].len - x.s < 5;
    }  // lets somebody in who has waited long enough
    if (!wait_ && !(j.signal && gMap.light(q.n0, o.phase, clock_) == SG_RED)) {
      const float mine = geo[lk].pr + std::min(a.wait, 7.f) * .5f, me = std::max(eta(past, v, 2), past / geo[lk].vmin), len_ = gMap.lane[from].len;
      for (int i = hi[from] - 1; i >= lo[from]; i--) {
        const Agent &x = ag[ord[i]];
        const float d = len_ - x.s - noseOf(x) + c.b0;
        if (d > 60) break;
        if (x.v < .5f && x.wait > 1.5f) break;
        if (x.plan[1] != c.o) continue;
        const float his = geo[c.o].pr + std::min(x.wait, 7.f) * .5f, brake = x.v * x.v / (2 * std::max(.5f, d - c.b0 - 1));
        if (brake < 3 && (his < mine - .2f || (his < mine + .2f && d > base - nose + c.a0))) continue;
        const float t = eta(d, x.v, 1.5f);
        if (t < me + std::max(-1.f, .9f - a.wait * .12f)) {
          yield_ = true;
          break;
        }
      }
    }
    if (!wait_ && !yield_) continue;
    if (before && hard < 6 && (wait_ || !j.signal || q.turn != -1)) {
      stop(false, wait_ ? 'c' : 'y');
      return best;
    }
    a.why = wait_ ? 'c' : 'y';
    const float d = std::max(0.f, zone - .5f);
    best = std::min(best, halt(d, v));
    hold = std::min(hold, d);
  }
  if (minor && cross_ && before) {
    const float t = 3.4f;
    if (v > t && line < (v * v - t * t) / 4.4f) best = std::min(best, -2.2f);
  }  // nobody rushes into a crossing without lights
  return best;
}
inline void Traffic::think(int i) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[a.plan[0]];
  const Geo &g = geo[a.plan[0]];
  const float nose = sp.half.x - sp.axF, v = a.v, end = l.len - a.s;
  const bool two = sp.cls != VC_CAR;
  const float reach = clampf(v * v * .2f + v * 1.1f + 8, 10, 50), st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float d = 0; d < reach + nose && pn < 25; d += st) along(a, d, pp[pn], pd[pn]), pn++;
  gather_(a, reach);
  // the speed this stretch allows
  float top = l.spd * a.pace;
  const float hands = HANDS[a.kind], bend = 1.9f + a.rude;
  if (a.panic > 0) top = std::max(top * 1.5f, 14.f);
  if (a.way > 0 && a.clear <= 0) top *= .30f;
  if (a.limp) top = std::min(top, 5.f);
  if (gEnv.wet > .4f) top *= .88f;
  if (!g.line)
    for (size_t k = 0; k < l.d.size(); k++)
      if (float d = l.d[k] - a.s; d > -2.5f && d < 40) top = std::min(top, sqrtf(g.lim[k] * g.lim[k] * hands * hands + 2 * bend * std::max(0.f, d)));
  float at = end;
  for (int k = 1; k < 4 && a.plan[k] >= 0 && at < 46; k++) {
    if (const Geo &q = geo[a.plan[k]]; !q.line)
      top = std::min(top, sqrtf(q.vmin * q.vmin * hands * hands + 2 * bend * std::max(0.f, at)));
    else if (gMap.lane[a.plan[k]].spd < l.spd)
      top = std::min(top, sqrtf(powf(gMap.lane[a.plan[k]].spd * a.pace, 2) + 2 * bend * std::max(0.f, at)));
    at += gMap.lane[a.plan[k]].len;
  }
  float want = v <= top ? a.A * (1 - powf(v / std::max(.5f, top), 4)) : -std::min(3.f, (v - top) * 1.4f), head = a.panic > 0 ? .5f : a.head;
  int foe = -1;
  float hold = INF, gap = INF, vl = 0;
  // the car ahead on this lane and the next ones
  {
    float off = 0;
    const float hw = sp.half.z;
    int k = 0, e = (int)(std::find(ord.begin() + lo[a.plan[0]], ord.begin() + hi[a.plan[0]], i) - ord.begin()) + 1;
    for (; k < 4 && a.plan[k] >= 0 && off - a.s < 90; k++) {
      const int id = a.plan[k];
      if (k) e = lo[id];
      bool found = false;
      for (; e < hi[id]; e++) {
        const Agent &o = ag[ord[e]];
        if (&o == &a) continue;
        const float side = hw + VEH[o.kind].half.z + .12f;
        if (fabsf(o.lat - a.lat) > side && fabsf(o.latT - a.latT) > side) continue;
        const float d = off + o.s - rearOf(o) - a.s - nose;
        if (d < -1) continue;
        gap = d;
        vl = o.v;
        foe = ord[e];
        found = true;
        break;
      }
      if (found) break;
      off += gMap.lane[id].len;
    }
  }
  if (gap < INF) want = std::min(want, follow(gap, vl, v, a.A, head, a.s0 + (vl < .1f && ag[foe].halt != H_NONE && !two ? 5.6f - a.s0 : 0)));
  a.cd[0] = gap;
  for (const Ask &q : asks)
    if (q.lane == a.plan[0] && q.who != i && v < 6) {
      const float d = q.s - a.s - nose;
      if (d > -.6f && d < 16) want = std::min(want, follow(d + 1.2f, 0, v, a.A, .8f, 1.4f));
    }  // somebody is stuck and wants in: let him
  for (int id : g.over)
    for (int e = lo[id]; e < hi[id]; e++) {  // another road runs across this one at a flat angle: who is ahead goes first
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - a.F, rt{-a.dir.z, 0, a.dir.x};
      const float x = dot(q, a.dir), z = dot(q, rt);
      if (x < 0 || x > 40 || fabsf(z) > sp.half.z + VEH[o.kind].half.z + 1 + std::max(0.f, x - 6) * .12f || z * dot(o.dir, rt) > 0) continue;
      const float d = x - rearOf(o) - nose;
      want = std::min(want, d < .8f ? v > .6f * o.v ? -2.5f : 0 : follow(d, o.v, v, a.A, head, a.s0));
    }
  // anything else in the way: people, wrecks, the player, somebody's tail across the lane
  const float slim = clampf(.36f - a.wait * .04f, 0, .2f);
  Hit h = probe(a, a.latT, slim);
  const float need = v * v / 7 + 5;
  if (h.d < std::min(need + 9, 26.f) && h.who != foe && (h.who >= 1000 || ag[h.who].halt || two || a.wait > 4)) {  // go round it?
    const Road &rd = gMap.road[l.road];
    const auto &of = rd.fwd.size() > (size_t)l.idx ? rd.fwd : rd.back;
    const float mid_ = l.link || (size_t)l.idx >= of.size() ? 0 : of[l.idx], curb = rd.hw - (rd.kind == RK_BRIDGE || l.spd > 16 ? .5f : 2.35f),
                right = l.right >= 0 ? 2.1f : std::max(0.f, curb - mid_ - sp.half.z),
                left = l.left >= 0       ? 2.1f
                       : rd.back.empty() ? std::max(0.f, curb + mid_ - sp.half.z)
                                         : std::max(0.f, mid_ - sp.half.z - .2f);
    float bestD = h.d + 5, bl = a.latT;
    const float wide = std::max(1.75f, sp.half.z + .9f);
    for (float q : {.55f, -.55f, 1.05f, -1.05f, wide, -wide}) {
      if (q > right || -q > left || (!two && a.wait < 1.2f && v > 1 && fabsf(q) > 1.3f)) continue;
      Hit e = probe(a, q, a.wait > 8 ? .08f : .16f);
      if (e.d > bestD + fabsf(q) * 2) bestD = e.d, bl = q, h = e;
    }
    if (!rd.back.empty() && l.left < 0 && a.wait > 6 && !l.link && end > 24 && l.phase >= 0) {
      const float q = -2 * mid_;
      Hit e = probe(a, q, .2f);
      if (e.d > bestD + 14) bestD = e.d, bl = q, h = e;
    }
    if (!beside(a, bl)) a.latT = bl;
    a.mindT = std::min(a.mindT, 0.f);
  } else if (a.latT != 0 && a.halt == H_NONE && a.way <= 0 && a.mindT <= 0 && h.d > 9 && probe(a, 0, .2f).d > std::min(need + 9, 26.f))
    a.latT = 0;
  a.shut = fabsf(a.latT - a.lat) > .12f && beside(a, a.latT);
  // (in front of something that will not move, room enough to steer round it is kept)
  if (h.d < INF) {
    const bool person = h.who >= 2000;
    const float s0 = h.who >= 1000 ? fabsf(h.v) < .3f && !two ? a.age - a.lastBack < 15 ? swing(a) : 5.2f : person ? 1.5f : 1.f : a.s0 * .6f;
    float f = follow(h.d, std::max(0.f, h.v), v, a.A, person ? .5f : head * .8f, s0);
    if (f < want) want = f;
    if (h.d < gap - .5f) {
      gap = h.d;
      vl = h.v;
      foe = h.who;
    }
  }
  a.cd[2] = h.d;
  {
    const int k = l.link ? 1 : 2, lk = a.plan[k + 1];
    float d = end - nose - a.off - (a.plan[k] >= 0 ? geo[a.plan[k]].early : 0);
    for (int e = 1; e <= k; e++) d += a.plan[e] >= 0 ? gMap.lane[a.plan[e]].len : 0;
    if (lk >= 0 && a.panic <= 0 && gMap.lane[lk].link && d < v * v * .25f + v * 1.5f + 9 &&
        gMap.light(gMap.lane[lk].n0, gMap.lane[lk].phase, clock_) != SG_GREEN)
      want = std::min(want, halt(d, v));
  }  // the light after the next one, when it is close behind it
  const float jn = junction(a, hold);
  a.cd[1] = hold;
  bool light = false;
  if (jn < 90) {
    light = hold >= INF;
    want = std::min(want, jn);
  }
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    const float d = a.haltS - a.s;
    if (d > -2) want = std::min(want, halt(std::max(d, 0.f), v));
  }
  if (a.way > 0 && v < 2.2f && gap > 7) want = std::max(want, .3f);
  // standing still: do not creep, and know why
  if (v < .02f && want < .25f) want = std::min(want, 0.f);
  if (v < .05f && gap < a.s0 + .8f && vl < .4f && fabsf(a.latT - a.lat) < .3f) want = std::min(want, 0.f);
  const bool queue = foe >= 0 && foe < 1000 && gap < 12 && ag[foe].quiet > 0;
  a.quiet = light || queue ? .6f : a.halt != H_NONE && a.haltLane == a.plan[0] && a.haltS - a.s < 1 ? .6f : a.quiet;
  a.foe = gap < 14 ? foe : -1;
  a.want = want;
}

inline void Traffic::move(int i, float dt) {
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane *l = &gMap.lane[a.plan[0]];
  a.age += dt;
  a.quiet -= dt;
  a.panic = std::max(0.f, a.panic - dt);
  a.way = std::max(0.f, a.way - dt);
  a.clear = std::max(0.f, a.clear - dt);
  a.give = std::max(0.f, a.give - dt);
  a.honk -= dt;
  a.sigT = std::max(0.f, a.sigT - dt);
  a.mindT -= dt;
  if (a.v < .4f && a.quiet <= 0)
    a.wait += dt;
  else if (a.v > 1.5f)
    a.wait = std::max(0.f, a.wait - dt * 6);
  a.slow = a.v < 1.5f ? a.slow + dt : std::max(0.f, a.slow - dt * (a.v > 5 ? 9 : 2));
  if (a.back_ > 0) {  // a few steps straight back, to get out from behind something
    const float go = std::min(a.back_, 1.3f * dt), k = a.s;
    a.back_ -= go;
    a.v = a.acc = 0;
    a.F = a.F - a.dir * go;
    a.T = a.T - a.dir * go;
    a.p = a.p - a.dir * go;
    vec3 p, d;
    eval(a.plan[0], k, p, d);
    if (k < .15f && a.back[0] >= 0) {
      for (int q = 3; q > 0; q--) a.plan[q] = a.plan[q - 1];
      a.plan[0] = a.back[0];
      a.back[0] = a.back[1];
      a.back[1] = -1;
      a.s = gMap.lane[a.plan[0]].len + k - go;
      return;
    }
    a.s = std::max(.1f, k + dot(a.F - p, d));
    eval(a.plan[0], a.s, p, d);
    a.lat = dot(a.F - p, vec3{-d.z, 0, d.x});
    a.latV = 0;
    a.odo -= go;
    a.lights = (a.lights & ~VL_BRAKE) | VL_REVERSE;
    return;
  }
  const float d = a.want - a.acc;
  a.acc += clampf(d, -(a.want < -4 ? 90.f : 26.f) * dt, (a.v < .1f ? 9.f : 14.f) * dt);
  a.v = std::max(0.f, a.v + a.acc * dt);
  if (a.v < .10f && a.want <= 0) a.v = 0, a.acc = std::max(a.acc, 0.f);
  {
    float k = 0;
    if (!geo[a.plan[0]].line && a.v > 0) {
      vec3 p, d, e;
      eval(a.plan[0], std::max(0.f, a.s - .3f), p, d);
      eval(a.plan[0], std::min(l->len, a.s + .3f), p, e);
      k = -cross(d, e).y / .6f;
    }
    a.s += a.v * dt / clampf(1 - a.lat * k, .45f, 9);
  }
  a.odo += a.v * dt;
  while (a.s > l->len) {  // on to the next piece of road
    if (a.plan[1] < 0) {
      drop(a);
      return;
    }
    a.s -= l->len;
    a.back[1] = a.back[0];
    a.back[0] = a.plan[0];
    for (int k = 0; k < 3; k++) a.plan[k] = a.plan[k + 1];
    a.plan[3] = -1;
    const bool link = gMap.lane[a.plan[0]].link;
    if (link)
      a.ticket = ++tickets;
    else {
      a.run = false;
      extend(a, 0);
    }
    extend(a, link ? 1 : 2);
    l = &gMap.lane[a.plan[0]];
    if (a.haltLane == a.back[0]) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
  }
  if (a.halt != H_NONE && a.haltLane == a.plan[0]) {
    if (a.haltS - a.s < 14) a.latT = a.haltLat;
    if (a.v < .05f && a.haltS - a.s < 1.2f && (a.haltT -= dt) <= 0) a.halt = H_NONE, a.haltLane = -1, a.latT = 0, a.sig = VL_LEFT, a.sigT = 2.5f;
  }
  float to = a.latT;
  if (l->link && !geo[a.plan[0]].line && sp.cls != VC_CAR) to = clampf(to, -.8f, .8f);
  if (l->link && l->turn != 0 && l->turn != 2 && sp.axF - sp.axR > 4) to = -(float)l->turn * std::min(1.6f, (sp.axF - sp.axR - 3) * .5f);
  const float side = std::min(2.2f, slope(a) * a.v), lv = a.shut ? 0 : clampf((to - a.lat) * (sp.cls == VC_CAR ? 2.f : 3.f), -side, side);
  a.latV += (lv - a.latV) * std::min(1.f, 5.5f * dt);
  a.latV = clampf(a.latV, -side, side);
  a.lat += a.latV * dt;
  vec3 t, e, b;
  along(a, 0, a.F, t);
  a.F += vec3{-t.z, 0, t.x} * a.lat;
  const float wb = sp.axF - sp.axR;
  if (!geo[a.plan[0]].level || (a.back[0] >= 0 && !geo[a.back[0]].level)) {
    along(a, -wb, b, e);
    a.T.y = b.y;
  } else
    a.T.y = a.F.y;
  vec3 q = a.F - a.T;
  const float h = std::max(.1f, len(flat(q))), r_ = wb / sqrtf(1 + (q.y / h) * (q.y / h));
  q = vec3{q.x / h * r_, q.y, q.z / h * r_};
  a.T = {a.F.x - q.x, a.T.y, a.F.z - q.z};
  const vec3 was = a.dir;
  a.dir = norm(q);
  a.p = a.T - a.dir * sp.axR;
  const float turn = dt > 0 ? -cross(was, a.dir).y / dt : 0,
              aim = clampf(wrapPi(atan2f(t.z, t.x) + (a.v > .3f ? atan2f(a.latV, a.v) : 0) - atan2f(a.dir.z, a.dir.x)), -sp.steer, sp.steer);
  a.steer = damp(a.steer, a.v > .05f ? aim : a.steer, 14, dt);
  const float dive = clampf(a.acc * .0052f, -.024f, .014f);
  a.diveV += ((dive - a.dive) * 110 - a.diveV * 9) * dt;
  a.dive += a.diveV * dt;
  a.roll = damp(a.roll, clampf(-turn * a.v * .011f, -.035f, .035f), 6, dt);
  if (dt > .05f) a.dive = dive, a.diveV = 0;
  // lamps
  const int nx = l->link ? a.plan[0] : l->len - a.s < 34 ? a.plan[1] : -1;
  int s = a.sigT > 0 ? a.sig : 0;
  if (nx >= 0 && a.rude < .9f) {
    const int tn = gMap.lane[nx].turn;
    s |= tn == 0 ? 0 : tn == 1 ? VL_RIGHT : VL_LEFT;
  }
  if (a.halt == H_BUS)
    s = VL_RIGHT;
  else if (a.halt != H_NONE && a.haltS - a.s < 16 && a.haltLane == a.plan[0])
    s = VL_LEFT | VL_RIGHT;
  if (a.limp) s = VL_LEFT | VL_RIGHT;
  if (sp.cls == VC_BICYCLE) s = 0;
  a.late = a.late ? a.acc < -.25f || a.v < .25f : a.acc < -.9f || a.v < .02f;
  const bool dark = gEnv.lamps() || gEnv.rain > .3f || sp.cls == VC_MOTO;
  a.lights = s | (a.late && sp.cls != VC_BICYCLE ? VL_BRAKE : 0) | (dark && sp.cls != VC_BICYCLE ? VL_HEAD : 0) | (a.vacant ? VL_TAXI : 0) |
             (a.honk > 0 ? VL_HORN : 0);
}
// Hands the agent's state to its vehicle.
inline void Traffic::sync(int i, float dt) {
  Agent &a = ag[i];
  if (!a.on || a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = VEH[a.kind];
  vec3 F = a.F, T = a.T;
  if (!geo[a.plan[0]].level)
    for (vec3 *q : {&F, &T}) {
      Ground g = W.ground(q->x, q->z, q->y + .5f);
      if (fabsf(g.y - q->y) < .4f) q->y = g.y;
    }
  const vec3 f = norm(F - T);
  c.p = T - f * sp.axR;
  quat q = qbasis(f, {0, 1, 0});
  if (sp.cls == VC_CAR) q = qmul(q, qmul(qaxis({0, 0, 1}, a.dive), qaxis({1, 0, 0}, a.roll)));
  c.q = q;
  const float go = a.back_ > 0 ? -1.3f : a.v;
  c.v = f * go;
  c.w = {0, 0, 0};
  c.steer = a.steer;
  c.in = VehCtl();
  c.lane = a.plan[0];
  c.laneS = a.s - sp.axF;
  c.lights = a.lights;
  c.driver = a.halt == H_GOODS && a.v < .1f && a.haltT > 4 ? (int)DR_NONE : (int)a.drv;
  c.thr = a.acc > .3f ? sat(a.acc / a.A) : 0;
  c.idle = 0;
  const float tr = suspTravel(a.kind);
  for (int w = 0; w < 4; w++) {
    const float x = w < 2 ? sp.axF : sp.axR, z = w & 1 ? sp.track : -sp.track;
    c.susp[w] = sp.cls == VC_CAR ? clampf(SUSP_REST + (z * a.roll - x * a.dive) / tr, 0, 1) : SUSP_REST;
    c.spin[w] = fmodf(c.spin[w] + go / sp.wheelR * dt, TAU * 40);
    c.wv[w] = go / sp.wheelR;
    c.slip[w] = 0;
  }
  static const float GEAR[] = {0, 5.5f, 11, 17, 25, 60};
  int k = 1;
  while (k < 5 && a.v > GEAR[k]) k++;
  c.gear = k;
  c.rpm = damp(c.rpm, (a.kind == VK_BUS || a.kind == VK_TRUCK ? .6f : 1.f) * (880 + 2300 * (a.v - GEAR[k - 1]) / (GEAR[k] - GEAR[k - 1]) + c.thr * 500), 7, dt);
}

// ---- decisions ---------------------------------------------------------------
inline void Traffic::blow(Agent &a, float loud) {
  if (a.honk > 0) return;
  a.honk = r.r(.35f, .75f);
  if (clock_ < gTime - .001f || (gTime - hornAt < .16f && gTime >= hornAt)) return;
  hornAt = gTime;
  static const float P[VK_N] = {1, .94f, 1.22f, 1.05f, .86f, .9f, .92f, 1, .97f, .72f, .66f, 1.3f, 1.05f, 1.55f, 1};
  noiseAt(a.kind == VK_BMX ? SX_BELL : SX_HORN, a.p + vec3{0, 1, 0}, loud, P[a.kind] * lerp(.96f, 1.04f, (a.gen & 31) / 31.f));
  if (a.kind != VK_BMX) gEvents.push(EV_HORN, a.p, 1, a.car, a.drv);
}
// Moves over to lane `to` when that is worth `gain` m/s2 and nobody is in the way.
inline bool Traffic::change(int i, int to, float gain) {
  if (geo[to].shut) return false;
  Agent &a = ag[i];
  const VehSpec &sp = VEH[a.kind];
  const Lane &l = gMap.lane[to];
  float s = a.s;
  vec3 p, d;
  for (int k = 0; k < 2; k++) {
    eval(to, clampf(s, 0, l.len), p, d);
    s += dot(a.F - p, d);
  }
  const float nose = noseOf(a), rear = rearOf(a);
  if (s < rear + 1 || s > l.len - 8) return false;
  eval(to, s, p, d);
  const float side = dot(a.F - p, vec3{-d.z, 0, d.x});
  if (fabsf(side) > 5) return false;
  float ahead = INF, va = 0;
  for (int e = lo[to]; e < hi[to]; e++) {
    const Agent &o = ag[ord[e]];
    const float f = o.s - rearOf(o) - s - nose, b = s - rear - o.s - noseOf(o);
    if (f < 1.2f && b < 1.2f) return false;
    if (o.s > s && f < ahead) ahead = f, va = o.v;
    if (o.s <= s && b < 2 + o.v * .5f + std::max(0.f, o.v - a.v) * (a.wait > 5 ? .8f : 1.7f)) return false;
  }
  for (int id : geo[to].over)
    for (int e = lo[id]; e < hi[id]; e++) {
      const Agent &o = ag[ord[e]];
      const vec3 q = o.F - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (&o != &a && fabsf(z) < sp.half.z + VEH[o.kind].half.z + .7f && x < nose + rearOf(o) + 1.5f && x > -rear - noseOf(o) - 1.5f - o.v * .6f) return false;
    }
  const float now_ =
                  a.foe >= 0 ? std::min(follow(std::max(.1f, std::min(a.cd[0], a.cd[2])), a.foe < 1000 ? ag[a.foe].v : 0, a.v, a.A, a.head, a.s0), a.A) : a.A,
              then = ahead < INF ? std::min(a.A, follow(ahead, va, a.v, a.A, a.head, a.s0)) : a.A;
  const bool longer = a.v < 1 && ahead > a.cd[0] + 9;
  if (then - now_ < gain && !longer) return false;
  if (then < -1.5f) return false;
  const float st = 2.3f;
  pn = 0;
  px_[1] = st;
  for (float x = 0; x < 26 && pn < 14; x += st) along(a, x, pp[pn], pd[pn]), pn++;
  gather_(a, 26);
  Hit h = probe(a, -side, .15f);
  if (h.d < 6 + a.v * .8f && h.who >= 1000) return false;
  for (int e : cand)
    if (ob[e].who >= 1000) {
      const Ob &o = ob[e];
      vec3 q = o.p - p;
      const float x = dot(q, d), z = dot(q, vec3{-d.z, 0, d.x});
      if (fabsf(z) < sp.half.z + o.hz + .2f && x > -rear - o.hx - 1.5f - std::max(0.f, dot(o.v, d) - a.v) * 1.5f && x < nose + o.hx + 1) return false;
    }
  const bool right = to == gMap.lane[a.plan[0]].right;
  a.plan[0] = to;
  a.askLane = -1;
  a.asked = 0;
  a.s = s;
  a.lat = side;
  a.latT = 0;
  a.back[0] = a.back[1] = -1;
  extend(a, 0);
  a.sig = right ? VL_RIGHT : VL_LEFT;
  a.sigT = a.rude > .8f ? 0 : 2.2f;
  a.mindT = r.r(3, 7) * (1.3f - a.rude);
  a.run = false;
  sort();
  return true;
}
inline void Traffic::ponder(int i, float dt) {
  Agent &a = ag[i];
  const Lane &l = gMap.lane[a.plan[0]];
  const bool car = VEH[a.kind].cls == VC_CAR, real = clock_ >= gTime - .001f;
  const float end = l.len - a.s, near = len(a.p - hero.p);
  if (!l.link && a.halt == H_NONE && end > 26 && a.panic <= 0 && a.way <= 0) {  // reasons to stop at the kerb
    if (a.kind == VK_BUS) {
      for (float s : stops[a.plan[0]])
        if (s > a.s + 6 && s - a.s < 45 && r.chance(.55f)) {
          a.halt = H_BUS;
          a.haltLane = a.plan[0];
          a.haltS = std::min(s + VEH[a.kind].axF * .6f, l.len - 7);
          a.haltT = r.r(7, 13);
          a.haltLat = std::max(0.f, gMap.road[l.road].hw - gMap.road[l.road].fwd[l.idx] - 1.27f - .45f);
          break;
        }
    } else if (a.kind == VK_CAB && l.right < 0 && a.s > 8 && end > 34 && a.age > 6 &&
               r.chance(.035f * dt / .27f * (gMap.road[l.road].kind == RK_BRIDGE || l.spd > 16 ? 0 : 1))) {
      a.halt = H_FARE;
      a.haltLane = a.plan[0];
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(5, 14);
      if (a.haltS > l.len - 15)
        a.halt = H_NONE, a.haltLane = -1;
      else
        a.haltT = r.r(4, 9), a.haltLat = l.phase == 1 ? .32f : .9f, a.vacant = !a.vacant;
    } else if ((a.kind == VK_VAN || a.kind == VK_TRUCK) && l.right < 0 && l.left >= 0 && l.spd < 16 && a.age > 5 && gEnv.hour > 6 && gEnv.hour < 21 &&
               r.chance(.028f * dt / .27f)) {
      int n = 0;
      for (auto &o : ag)
        if (o.on && o.halt == H_GOODS) n += len(o.p - a.p) < 90 ? 9 : 1;
      a.haltS = a.s + a.v * a.v / 3.5f + r.r(4, 20);
      if (n < 6 && a.haltS < l.len - 20) {
        a.halt = H_GOODS;
        a.haltLane = a.plan[0];
        a.haltT = r.r(25, 80);
        a.haltLat = a.kind == VK_TRUCK ? l.phase == 1 ? .05f : .75f : l.phase == 1 ? .3f : .85f;
      }
    }
  }
  // lanes: past somebody slow, out of a stuck queue, or simply where there is more room
  if (!l.link && a.mindT <= 0 && a.halt == H_NONE && end > 15 && a.s > 6 && a.way <= 0 && (l.left >= 0 || l.right >= 0) && fabsf(a.lat - a.latT) < .5f) {
    const bool stuck = a.foe >= 0 && (a.foe >= 1000 || ag[a.foe].halt != H_NONE);
    float g = stuck || a.wait > 4 ? .12f : a.kind == VK_BUS ? 3.f : lerp(1.5f, .5f, a.rude);
    int x = r.chance(.5f) ? l.left : l.right, y = x == l.left ? l.right : l.left;
    if (a.kind == VK_BUS && l.right >= 0) x = l.right, y = -1, g = -.6f;
    if (!car && a.kind == VK_BMX) g = 9;
    if ((x < 0 || !change(i, x, g)) && (y < 0 || !change(i, y, g)) && a.wait > 3 && stuck && car && a.v < 1) {
      a.asked = a.asked > 14 ? -8 : a.asked + dt;
      const int to = x >= 0 ? x : y;
      if (a.asked > 0)
        a.askLane = to, a.sig = to == l.right ? VL_RIGHT : VL_LEFT, a.sigT = 1;
      else
        a.askLane = -1;
    }
  }
  if (!real) return;
  const bool hot = a.foe >= 0 && a.foe != 3000 ? a.foe >= 1000 || ag[a.foe].halt != H_NONE : true,
             him = a.foe == 3000 || (hero.veh >= 0 && a.foe == 1000 + hero.veh);
  if (a.v < 1 && near < 130 && a.honk < -(him ? 1.6f : 11.f) * (1.5f - a.rude) && (him || gTime - hornAt > 1.2f || gTime < hornAt) &&
      ((a.wait > (him ? 1.f : 7.f - 3 * a.rude) && r.chance(him   ? .5f
                                                            : hot ? .10f
                                                                  : .035f)) ||
       (a.quiet > 0 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].quiet <= 0 && ag[a.foe].v < .3f && a.rude > .5f && r.chance(.06f)))) {
    blow(a, him ? .55f : .42f);
    if (him && near < 16 && car && r.chance(.3f)) noiseAt(SX_SHOUT, a.p + vec3{0, 1, 0}, .5f, a.gen & 1 ? 1.6f : 1);
  }
  if (a.want < -5 && a.v > 4 && a.honk < -1 && r.chance(.1f)) {
    blow(a, .5f);
    if (a.v > 8 && near < 60 && car) noiseAt(SX_SKID, a.p, .25f, 1.1f);
  }
  if (!l.link && a.wait > 9 && end > 8 && l.next.size() > 1 && r.chance(.2f)) extend(a, 0);
  // no way round from here: back up a little, and so does the queue behind if it has to
  a.push -= dt;
  const bool front = a.push > 0, ring = a.wait > 5 && a.foe >= 0 && a.foe < 1000 && ag[a.foe].foe == i && a.gen > ag[a.foe].gen;
  if (a.v < .05f && car && a.back_ <= 0 && (!l.link || fabsf(a.lat) < 2.5f) &&
      ((a.wait > 3 && a.age - a.lastBack > 3 && std::min(a.cd[0], a.cd[2]) < swing(a) - 1 && a.foe >= 0 &&
        ((a.foe >= 1000 && !(a.foe >= 2000 && a.foe - 2000 < NPC_ALL && life.npc[a.foe - 2000].sp > .3f)) || (a.foe < 1000 && ag[a.foe].halt == H_GOODS) ||
         ring)) ||
       front)) {  // people who walk past are waited for
    int who = -1;
    const float room = std::min(l.link || a.back[0] >= 0 ? 12 : a.s - 5, space(a, i, -1, &who)) - .6f,
                need = front ? 3.f : swing(a) - std::min(a.cd[0], a.cd[2]);
    if (room < need && who >= 0 && who < 1000) ag[who].push = .8f;
    if (room > std::min(need, 1.f)) a.back_ = std::min(need, room), a.lastBack = a.age, a.push = 0;
  }
}

// ---- what happens to them ----------------------------------------------------
inline void Traffic::hear(vec3) {
  for (const Event &e : gEvents.last) {
    const bool shot = e.type == EV_SHOT, bang = e.type == EV_EXPLODE;
    if (shot || bang) {
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          const float d = len(a.p - e.p);
          if (d > (bang ? 90 : 55)) continue;
          const bool fresh = a.panic <= 0;
          a.panic = std::max(a.panic, r.r(6, 11));
          a.fear = e.p;
          if (a.halt != H_NONE) a.halt = H_NONE, a.haltLane = -1, a.latT = 0;
          if (!fresh) continue;
          extend(a, gMap.lane[a.plan[0]].link ? 1 : 0);
          if (r.chance(.25f)) blow(a, .5f);
          if (a.car >= 0 && a.v < 1.5f && d < 32 && VEH[a.kind].cls == VC_CAR && a.kind != VK_BUS && a.drv == DR_CIVIL && r.chance(d < 14 ? .22f : .06f))
            getOut(a, 1);
        }
    } else if (e.type == EV_HORN && e.by == DR_PLAYER) {
      const vec3 f = yawDir(hero.yaw);
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE) {
          vec3 d = a.p - e.p;
          if (dot(d, f) > 0 && dot(d, f) < 26 && fabsf(cross(f, d).y) < 2.2f && a.halt == H_NONE) {
            a.wait = std::max(a.wait, 5.f);
            a.mindT = 0;
            if (r.chance(.2f)) blow(a, .4f);
          }
        }
    } else if (e.type == EV_CRASH && e.mag > 4)
      for (auto &a : ag)
        if (a.on && a.st == T_DRIVE && a.honk < -3 && len(a.p - e.p) < 30 && r.chance(.12f)) blow(a, .4f);
  }
  if (tick % 15 == 0)
    for (auto &v : cars.v)
      if (v.on &&
          ((v.siren && len(v.v) > 4) ||
           (v.id == hero.veh && hero.heat > 1 &&
            len(v.v) >
                8))) {  // sirens, and whoever they are after: out to the sides, over the crossing if that is close, and nobody drives in from the side streets
        const vec3 f = norm(flat(v.v));
        const float reach = 35 + 2.5f * len(v.v);
        for (auto &a : ag)
          if (a.on && a.st == T_DRIVE && a.car != v.id) {
            const vec3 d = a.p - v.p;
            const float x = dot(d, f), z = cross(f, d).y;
            if (x < -4 || x > reach || fabsf(z) > 45 || fabsf(d.y) > 6 || a.halt == H_GOODS) continue;
            const Lane &l = gMap.lane[a.plan[0]];
            const float end = l.len - a.s;
            if (l.link) continue;
            if (fabsf(dot(a.dir, f)) < .5f) {
              const vec3 q = l.p.back() - v.p;
              if (end < 40 && dot(q, f) > 0 && fabsf(cross(f, q).y) < 22) a.give = .5f;
              continue;
            }
            if (fabsf(z) > 9 || dot(a.dir, f) < .5f) continue;
            if (end < 48) a.clear = 1.2f;
            if (end < 14) continue;
            a.way = 1.2f;
            const bool one = l.left < 0 && l.right < 0;
            a.latT = one || l.left >= 0 ? (l.right >= 0 ? .85f : 1.0f) : -.95f;
            if (l.left >= 0 && l.right >= 0) a.latT = z < 0 ? .85f : -.85f;
          }
      }
}
// The driver leaves the car where it is. mood 0: he has a word with the player first; 1: he runs.
inline void Traffic::getOut(Agent &a, int mood) {
  if (a.car < 0) return;
  Vehicle &c = cars.v[a.car];
  const Look who = crewOf(c);
  const vec3 d = c.s().door;
  vec3 q = c.at({d.x, 0, d.z * (a.kind == VK_BUS ? 1.05f : 1.f)});
  q.y = W.ground(q.x, q.z, c.p.y + .8f).y;
  life.stepOut(q, atan2f(hero.p.z - q.z, hero.p.x - q.x) + (mood ? PI : 0), who, mood);
  noiseAt(SX_DOOR, q, .5f);
  if (!mood) noiseAt(SX_SHOUT, q + vec3{0, 1.6f, 0}, .8f, who.fem ? 1.6f : 1);
  c.driver = DR_NONE;
  c.door = c.s().cls == VC_CAR && a.kind != VK_BUS ? 1.f : 0;
  c.locked = false;
  c.in = VehCtl();
  if (c.mode == VM_RAIL) c.mode = VM_SIM, c.in.hand = true;
  c.lane = -1;
  slot[a.car] = 0;
  stray.push_back({a.car, a.gen, gTime});
  a.on = false;
  a.car = -1;
}
// Physics has this car. When it has come to rest its driver collects himself and drives on, limps on, or gives up.
inline void Traffic::crashed(int i, float dt) {
  Agent &a = ag[i];
  Vehicle &c = cars.v[a.car];
  a.p = c.p;
  a.dir = norm(flat(c.fwd()));
  a.v = len(c.v);
  a.tm += dt;
  if (player.target == a.car) {
    a.tm = 0;
    if (c.mode == VM_RAIL) c.mode = VM_SIM;
    return;
  }
  if (c.driver < 0) {
    if (VEH[a.kind].cls != VC_CAR || c.wrecked) {
      slot[a.car] = 0;
      stray.push_back({a.car, a.gen, gTime});
      a.on = false;
      return;
    }
  }
  const Vehicle *h = hero.mode == PM_CAR && hero.veh >= 0 && hero.veh != a.car ? &cars.v[hero.veh] : nullptr;
  const bool shoved = h && h->in.thr > .3f && dot(h->fwd(), c.p - h->p) > 0 &&
                      len(flat(h->p - c.p)) < c.s().half.x + h->s().half.x + .7f;  // his foot slips off the brake when the player pushes
  c.in = VehCtl();
  c.in.brk = shoved ? .10f : 1;
  c.lights |= a.limp ? VL_LEFT | VL_RIGHT : 0;
  const bool bad = c.health < .22f || c.fireT > 0 || c.wrecked || c.up().y < .5f || c.broken >> VP_WHEEL_FL & 15, still = len(c.v) < .4f;
  if (bad && (still || c.fireT > 1.2f) && a.tm > .8f) {
    getOut(a, c.fireT > 0 || c.health < .1f || (a.gen & 3) ? 1 : 0);
    return;
  }
  if (!still && a.st == T_HIT) return;
  if (a.st == T_HIT) {
    a.wait += dt;
    const float dazed = 1.0f + (a.gen % 13) * .16f + sat(c.hitV / 14) * 1.5f;
    if (a.wait < dazed) return;
    const bool him = c.blame == DR_PLAYER && len(hero.p - c.p) < 24;
    if (him && c.hitV > 3 && (a.gen >> 3) % 100 < 30 && a.kind != VK_BUS && VEH[a.kind].cls == VC_CAR) {
      getOut(a, (a.gen >> 6) % 3 == 0);
      return;
    }
    if (him) noiseAt(SX_SHOUT, c.p + vec3{0, 1, 0}, .7f, a.gen & 1 ? 1.6f : 1), a.honk = 0, blow(a, .5f);
    a.st = T_BACK;
    a.tm = 0;
    a.wait = 0;
    a.limp = c.health < .55f;
  }
  if (rejoin(a)) return;
  if (a.tm > 13) {
    getOut(a, 0);
    return;
  }  // steer back by hand, forwards and backwards in turns
  float s = 0;
  int l = gMap.nearest(c.p, &s, a.dir, true, 9);
  if (l < 0) l = gMap.nearest(c.p, &s, {0, 0, 0}, true, 16);
  if (l < 0) return;
  vec3 p, d;
  eval(l, s, p, d);
  const vec3 q = p + d * 6.5f;
  const float ahead = space(a, i, 1), behind = space(a, i, -1);
  const bool back = (fmodf(a.tm, 4.6f) > 2.6f || ahead < 1.2f) && behind > 1;
  const float err = dot(a.dir, d) > .3f ? atan2f(c.local(q).z, c.local(q).x) : wrapPi(atan2f(d.z, d.x) - c.yaw());
  c.in.brk = 0;
  c.in.thr = back ? (c.speed() > -2.4f ? -.5f : 0) : c.speed() < 2.6f && ahead > 1 ? .45f : 0;
  if (!back && ahead < 1) c.in.brk = 1;
  c.in.steer = clampf(err * 1.6f, -1, 1) * (back ? -1.f : 1.f);
  c.lights |= VL_LEFT | VL_RIGHT;
}
// A car that stands more or less along a lane is put back on its rails exactly where it is.
inline bool Traffic::rejoin(Agent &a) {
  Vehicle &c = cars.v[a.car];
  const VehSpec &sp = c.s();
  if (c.up().y < .985f && fabsf(c.p.y) < .3f) return false;
  if (len(c.v) > 1.2f || len(c.w) > .5f) return false;
  const vec3 F = c.at({sp.axF, 0, 0}), f = norm(flat(c.fwd()));
  float s = 0;
  int l = gMap.nearest(F, &s, f, false, 4.4f);
  if (l < 0) l = gMap.nearest(F, &s, f, true, 4.4f);
  if (l < 0) return false;
  vec3 p, d;
  if (gMap.lane[l].link && geo[l].shut) {
    const int nd = gMap.lane[l].n0;
    float best = 4.4f;
    l = -1;
    for (int e : gMap.node[nd].in)
      for (int k : gMap.lane[e].next)
        if (!geo[k].shut)
          for (float x = .5f; x < gMap.lane[k].len; x += .5f) {
            eval(k, x, p, d);
            const float m = len(F - p);
            if (m < best && dot(d, f) > .62f) best = m, l = k, s = x;
          }
    if (l < 0) return false;
  }  // nobody drives there: the nearest way that is open
  eval(l, s, p, d);
  s = clampf(s + dot(F - p, d), 0, gMap.lane[l].len);
  eval(l, s, p, d);
  const float side = dot(F - p, vec3{-d.z, 0, d.x});
  if (dot(d, f) < .62f || fabsf(side) > 4.2f || fabsf(F.y - p.y) > .35f || s < .5f || s > gMap.lane[l].len - .5f) return false;
  a.plan[0] = l;
  a.back[0] = a.back[1] = -1;
  a.s = s;
  a.lat = side;
  a.latV = 0;
  a.latT = 0;
  a.v = a.acc = a.want = 0;
  a.F = F;
  a.F.y = p.y;
  a.T = c.at({sp.axR, 0, 0});
  a.T.y = p.y;
  a.dir = f;
  a.halt = H_NONE;
  a.haltLane = -1;
  a.run = false;
  a.wait = 0;
  a.dive = a.diveV = a.roll = 0;
  a.honk = 0;
  extend(a, 0);
  a.ticket = ++tickets;
  a.st = T_DRIVE;
  a.at = tick;
  c.mode = VM_RAIL;
  c.lane = l;
  c.v = c.w = {0, 0, 0};
  sort();
  return true;
}
inline bool Traffic::adopt(int car, bool steer) {
  if (car < 0 || !cars.v[car].on || cars.v[car].driver < DR_CIVIL || slot[car]) return false;
  for (auto &a : ag)
    if (!a.on) {
      Vehicle &c = cars.v[car];
      a = Agent();
      a.on = true;
      a.kind = (uint8_t)c.kind;
      a.gen = c.gen;
      a.col = c.col;
      a.drv = (int8_t)c.driver;
      a.car = car;
      a.off = r.r(.8f, 1.8f);
      a.rude = .3f;
      a.at = tick;
      if (!rejoin(a)) {
        if (!steer) {
          a.on = false;
          a.car = -1;
          return false;
        }
        a.st = T_BACK;
        a.p = c.p;
        a.dir = norm(flat(c.fwd()));
        if (c.mode != VM_SIM) c.mode = VM_SIM;
      }
      slot[car] = a.gen;
      return true;
    }
  return false;
}
// An abandoned car or motorcycle stands in the way: whoever walks closest goes there, gets in and drives on.
inline bool Traffic::fetch(int car) {
  Vehicle &v = cars.v[car];
  const vec3 f = yawDir(v.yaw()), to = v.p + vec3{f.z, 0, -f.x} * (v.up().y < .6f ? 1.3f : v.s().half.z + .45f);
  int b = -1;
  float bd = 26;
  for (int i = 0; i < NPC_N; i++) {
    auto &n = life.npc[i];
    if (!n.on || n.rag >= 0 || n.puppet || n.vendor || n.kit || n.car >= 0) continue;
    const float D = len(flat(n.p - to));
    if ((n.mode == Life::M_GO || n.mode == Life::M_ACT) && len(flat(n.goal - to)) < .5f) {
      if (D > .8f && (n.t < 0 || D > 2.6f)) return false;
      v.driver = DR_CIVIL;
      if (v.up().y < .9f) v.q = qaxis({0, 1, 0}, -v.yaw()), v.p.y += .3f, v.w = v.v = {0, 0, 0};
      if (adopt(car, true)) {
        life.drop(i);
        v.in = VehCtl();
        return true;
      }
      v.driver = DR_NONE;
      return false;
    }
    if (n.mode == Life::M_WALK && n.mate < 0 && fabsf(n.p.y - v.p.y) < 1.5f && D < bd) bd = D, b = i;
  }
  if (b >= 0) {
    auto &n = life.npc[b];
    n.mode = Life::M_GO;
    n.act = Life::AC_NONE;
    n.goal = to;
    n.t = -bd / 2;
    n.want = std::max(n.want, 1.9f);
    n.fuss = 3;
  }
  return false;
}
// ---- what is drawn -----------------------------------------------------------
// The drivers without a slot in `cars` are written down thirty times a second for as long as a replay can reach back.
inline void Traffic::record() {
  const int k = (int)(recN++ % FAR_N);
  recT[k] = gTime;
  auto &o = rec[k];
  o.clear();
  for (auto &a : ag)
    if (a.on && a.car < 0) {
      const float late = (tick - a.at) * DT;
      o.push_back({a.p + a.dir * (a.v * late), a.v, atan2f(a.dir.z, a.dir.x), asinf(clampf(a.dir.y, -1, 1)), fmodf(a.odo, 500.f), a.gen, a.lights, a.kind,
                   b8(a.col.x), b8(a.col.y), b8(a.col.z)});
    }
}
// Vehicles for the renderer beyond those in the snapshot: far traffic as it was at that moment, and the cars at the kerbs.
inline void Traffic::gather(const Snap &s, const View &v) {
  extra.clear();
  if (!ready || !recN) return;
  uint32_t here[VEH_MAX];
  int nh = 0;
  for (auto &o : s.veh_)
    if (o.kind >= 0) here[nh++] = o.gen;
  std::sort(here, here + nh);
  auto real = [&](uint32_t g) { return std::binary_search(here, here + nh, g); };
  const vec3 look = norm(v.at - v.eye);
  const float side = 1 / sqrtf(1 + powf(tanf(std::min(v.fov, 2.4f) * .5f) * 2.05f, 2));
  auto inView = [&](vec3 p, float R) {
    const vec3 d = p - v.eye;
    const float x = dot(d, look), L = len(d);
    return L < 14 || x > L * side - R * 1.6f;
  };
  long a = std::max(0L, recN - FAR_N), b = recN - 1;
  while (a < b) {
    const long m = (a + b + 1) / 2;
    if (recT[m % FAR_N] <= s.t + 1e-3f)
      a = m;
    else
      b = m - 1;
  }
  const float dt = clampf(s.t - recT[a % FAR_N], 0, .05f);
  for (auto &f : rec[a % FAR_N]) {
    const vec3 d{cosf(f.yaw) * cosf(f.pitch), sinf(f.pitch), sinf(f.yaw) * cosf(f.pitch)}, p = f.p + d * (f.v * dt);
    if (!inView(p, 6) || real(f.gen)) continue;
    VehS o;
    o.p = p;
    o.q = qbasis(d, {0, 1, 0});
    o.col = {f.r / 255.f, f.g / 255.f, f.b / 255.f};
    o.kind = f.kind;
    o.gen = f.gen;
    o.lights = f.lights;
    o.driver = f.kind == VK_POLICE ? DR_COP : DR_CIVIL;
    o.spinF = o.spinR = fmodf((f.odo + f.v * dt) / VEH[f.kind].wheelR, TAU * 40);
    for (float &q : o.susp) q = VEH[f.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[f.kind].cls != VC_CAR) o.ex[BX_KICK] = -sat(1.2f - f.v);
    extra.push_back(o);
  }
  for (int i : near_) {
    const Spot &k = spot[i];
    if ((s.t - k.gone < 900 && s.t > k.gone) || !inView(k.p, 4) || len(k.p - v.eye) > 250 || real(PARKED + i)) continue;
    VehS o;
    o.p = k.p;
    o.q = qaxis({0, 1, 0}, -k.yaw);
    o.col = k.col;
    o.kind = k.kind;
    o.gen = PARKED + i;
    for (float &q : o.susp) q = VEH[k.kind].cls == VC_CAR ? SUSP_REST : BIKE_SAG;
    if (VEH[k.kind].cls != VC_CAR) o.ex[BX_KICK] = 1, o.steer = .30f;
    extra.push_back(o);
  }
}
static const std::vector<VehS> &farTraffic(const Snap &s, const View &v) {
  traffic.gather(s, v);
  return traffic.extra;
}

// ---- signals -----------------------------------------------------------------
// Lamps in the housings of Kit::signalHeads, as instances of a few small meshes. They depend on the time alone, so a replay shows them as they were.
struct SignalArt {
  enum { LAMP = 0, HAND = 3, MAN = 4 };
  GpuMesh m[5];
  std::vector<std::vector<Kit::SignalHead>> head;
  void init() {
    static const unsigned lit[] = {0x2ee68a, 0xffb81c, 0xff2a14};
    for (int i = 0; i < 3; i++) {
      Mesh o;
      MB b(&o);
      b.st = S(lit[i], M_GLOW, .5f, .62f);
      b.cyl({.021f, 0, 0}, {.034f, 0, 0}, .112f, .098f, 14);
      b.st = S(lerp(rgb(lit[i]), vec3{1, 1, 1}, .45f), M_GLOW, .5f, .8f);
      b.cyl({.034f, 0, 0}, {.037f, 0, 0}, .055f, .05f, 10);
      m[i].upload(o);
    }
    auto bar = [](MB &b, float z0, float y0, float z1, float y1, float w) {
      vec3 p{.0395f, y0, z0}, q{.0395f, y1, z1}, d = norm(q - p), n{0, -d.z * w, d.y * w};
      b.quad(p + n, p - n, q - n, q + n);
      b.quad(p - n, p + n, q + n, q - n);
    };
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xff6a1c, M_GLOW, .5f, .62f);
      bar(b, 0, -.10f, 0, .012f, .042f);
      static const float f[4][2] = {{-.032f, .078f}, {-.011f, .10f}, {.011f, .096f}, {.032f, .07f}};
      for (auto &q : f) bar(b, q[0], .0f, q[0], q[1], .0082f);
      bar(b, .034f, -.045f, .073f, .018f, .0095f);
      m[HAND].upload(o);
    }
    {
      Mesh o;
      MB b(&o);
      b.st = S(0xf6f2e6, M_GLOW, .5f, .55f);
      b.cyl({.038f, .088f, .004f}, {.040f, .088f, .004f}, .017f, .017f, 9);
      bar(b, .002f, .066f, -.004f, -.008f, .019f);
      bar(b, -.004f, -.006f, .026f, -.055f, .0095f);
      bar(b, .026f, -.055f, .022f, -.105f, .0085f);
      bar(b, -.006f, -.006f, -.024f, -.06f, .0095f);
      bar(b, -.024f, -.06f, -.052f, -.098f, .0085f);
      bar(b, .006f, .056f, .040f, .018f, .0075f);
      bar(b, .040f, .018f, .060f, .026f, .0065f);
      bar(b, -.004f, .056f, -.034f, .026f, .0075f);
      bar(b, -.034f, .026f, -.040f, -.010f, .0065f);
      m[MAN].upload(o);
    }
    head.resize(gMap.node.size());
    for (size_t i = 0; i < head.size(); i++)
      if (gMap.node[i].signal) Kit::signalHeads((int)i, head[i]);
  }
};
static SignalArt signalArt;
inline void Traffic::drawSignals(MB &b, vec3 eye) {
  for (auto &o : extra)
    if (o.kind >= VK_SPORTBIKE && o.driver >= 0)
      if (float L = len(o.p - eye); L < 150) {
        bool lid = o.kind != VK_BMX;
        Look l = driverLook(o);
        Skel k = riderSkel(o, l, lid ? 0 : .5f);
        if (lid) l.hatT = 0, l.hairT = 3;
        drawPerson(b, k, l, 2);
        if (lid) drawHelmet(k, o.kind == VK_SCOOTER ? rgb(0xeeeae0) : o.kind == VK_CHOPPER ? rgb(0x18181a) : o.col, true);
      }  // riders of the bikes in far traffic
  static const vec3 glow[] = {{.10f, 1, .45f}, {1, .62f, .08f}, {1, .10f, .05f}};
  const float dark = gEnv.night();
  int lights = 0;
  if (signalArt.head.empty()) signalArt.init();
  for (size_t id = 0; id < signalArt.head.size(); id++) {
    const vec3 c = gMap.node[id].p;
    const float D = len(c - eye);
    if (D > 330 || signalArt.head[id].empty()) continue;
    for (auto &h : signalArt.head[id]) {
      const vec3 d = h.p - eye;
      if (dot(d, h.n) > 0) continue;
      const Signal s = gMap.light((int)id, h.phase, gTime);
      const mat4 X = mAt(h.p, atan2f(h.n.z, h.n.x));
      if (h.walk) {
        if (D > 130) continue;
        const bool go = s == SG_GREEN && gMap.light((int)id, h.phase, gTime + 6) == SG_GREEN, wait = s == SG_RED;
        if (go || wait || fmodf(gTime, 1.f) < .55f) R.inst(&signalArt.m[go ? SignalArt::MAN : SignalArt::HAND], X);
        continue;
      }
      R.inst(&signalArt.m[s], X * mTrans({0, (s - 1) * .3f, 0}));
      if (dark > .3f && D < 60 && lights < 14 && h.p.y > 4) {
        lights++;
        R.light(h.p + h.n * .7f + vec3{0, (s - 1) * .3f, 0}, glow[s] * (dark * .8f), 9);
      }
    }
  }
}
