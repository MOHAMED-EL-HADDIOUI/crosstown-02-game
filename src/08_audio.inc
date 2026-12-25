// ============================================================================
//  8. AUDIO
//     Every sound is synthesised by this file. One-shots, voices and the 48-bar
//     boom-bap tape are rendered into memory by worker threads at start-up;
//     engines, tyres, sirens, wheels, grinds, water, weather and the city are
//     generated live in the Core Audio callback, which never locks, allocates
//     or does unbounded work. The radio stations are played by a small studio
//     on a thread of its own, a bar ahead of what is heard.
// ============================================================================

enum Sfx {
  SX_POP,
  SX_LAND,
  SX_CATCH,
  SX_PUSH,
  SX_CLANK,
  SX_SCRAPE,
  SX_BAIL,
  SX_SPLASH,
  SX_CHEER,
  SX_HORN,
  SX_WHOOSH,
  SX_TAPE,
  SX_FLUTTER,
  SX_BANK,
  SX_CURB,
  SX_SHOUT,
  SX_OOH,
  SX_JOINT,
  SX_DROP,
  SX_CRASH,
  SX_THUD,
  SX_SCRAPE_CAR,
  SX_GLASS,
  SX_BOOM,
  SX_SHOT,
  SX_SMG,
  SX_PUNCH,
  SX_SWING,
  SX_DOOR,
  SX_START,
  SX_SHIFT,
  SX_SKID,
  SX_CASH,
  SX_STAR,
  SX_RICO,
  SX_RELOAD,
  SX_BELL,
  SX_CLICK,
  SX_SCREAM,
  SX_STEP,
  SX_STEP_SOFT,
  SX_STEP_METAL,
  SX_STEP_WOOD,
  SX_STEP_WET,
  SX_STROKE,
  SX_DEBRIS,
  SX_AIRBRAKE,
  SX_BACKFIRE,
  SX_WHISTLE,
  SX_TAXI,
  SX_GULL,
  SX_PIGEON,
  SX_BIRD,
  SX_FERRY,
  SX_JACKHAMMER,
  SX_HAMMER,
  SX_SAW,
  SX_THUNDER,
  SX_BARK,
  SX_PAGER,
  SX_PASSED,
  SX_FAILED,
  SX_CHECKPOINT,
  SX_SPRAY,
  SX_BLOWER,
  SX_BLOWOUT,
  SX_CHATTER,
  SX_SHUTTER,
  SX_PHONE,
  SX_N
};

struct Svf {  // state-variable filter, stable while its cutoff moves
  float s1 = 0, s2 = 0, a1 = 0, a2 = 0, a3 = 0, k = 1;
  Svf &set(float f, float q, float sr = 44100) {
    float g = tanf(PI * std::min(f, sr * .45f) / sr);
    k = 1 / q;
    a1 = 1 / (1 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
    return *this;
  }
  float bp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return v1 * k;
  }
  float lp(float x) {
    bp(x);
    return s2;
  }
  float hp(float x) {
    float v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2 * v1 - s1;
    s2 = 2 * v2 - s2;
    return x - k * v1 - v2;
  }
};
struct Hiss {
  uint32_t s;
  explicit Hiss(uint32_t q = 12345) : s(q) {}
  float operator()() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (int32_t)s * 4.6566e-10f;
  }
};
static float osc(float cycles) {
  float x = cycles - floorf(cycles + .5f);
  float y = x * (8 - 16 * fabsf(x));
  return y * (.775f + .225f * fabsf(y));
}  // sine of a phase in turns
typedef std::vector<float> Wave;

// ---- one-shots, rendered once ----
struct Foley {
  static constexpr float SR = 44100;
  Hiss nz{777};
  Rng r{31};
  static Wave len(float s) { return Wave((size_t)(s * SR), 0.f); }
  static void level(Wave &w, float peak) {
    float m = 1e-6f;
    for (float v : w) m = std::max(m, fabsf(v));
    for (float &v : w) v *= peak / m;
    size_t n = w.size(), f = std::min<size_t>(n / 4, 900);
    for (size_t i = 0; i < f; i++) w[n - 1 - i] *= (float)i / f;
  }
  void mode(Wave &w, float at, float f, float decay, float amp) {
    size_t i0 = (size_t)(at * SR);
    float ph = 0;
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * decay);
      if (e < .001f) break;
      w[i] += osc(ph) * e * amp * std::min(1.f, t * 4000);
      ph += f / SR;
    }
  }
  void burst(Wave &w, float at, float f, float q, float decay, float amp, float attack = .0004f) {
    Svf s;
    s.set(f, q);
    size_t i0 = (size_t)(at * SR);
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * decay) * std::min(1.f, t / attack);
      if (t > attack && e < .001f) break;
      w[i] += s.bp(nz()) * e * amp * sqrtf(q + .5f) * 1.6f;
    }
  }
  void deck(Wave &w, float at, float amp, float p) {
    static const float f[] = {212, 431, 742, 1185, 1710, 2480}, a[] = {.55f, .60f, .5f, .34f, .22f, .12f}, d[] = {42, 52, 70, 95, 130, 180};
    for (int i = 0; i < 6; i++) mode(w, at, f[i] * p, d[i], a[i] * amp);
  }  // seven plies of maple, struck
  void ring(Wave &w, float at, float amp, float p, float sus) {
    static const float f[] = {612, 1130, 1874, 2790, 4120, 5630}, a[] = {.35f, .42f, .34f, .26f, .16f, .09f}, d[] = {13, 15, 19, 26, 34, 46};
    for (int i = 0; i < 6; i++) mode(w, at, f[i] * p, d[i] / sus, a[i] * amp);
  }

  // A person: glottal pulses with breath, pushed through four formants that glide between two or three vowels.
  struct Vowel {
    float f1, f2, f3;
  };
  enum { V_A, V_E, V_I, V_O, V_U, V_AE };
  void voice(Wave &w, float at, float dur, float f0, float f1, std::initializer_list<int> vow, float size, float amp, float breath, float hStart = 0) {
    static const Vowel V[] = {{790, 1230, 2550}, {540, 1850, 2500}, {310, 2250, 3000}, {500, 900, 2450}, {340, 830, 2300}, {700, 1650, 2450}};
    const int *v = vow.begin();
    int nv = (int)vow.size();
    Svf F[4];
    float ph = r.f(), prev = 0, vib = r.r(4.5f, 6.2f), vp = r.f(), jit = 0;
    size_t i0 = (size_t)(at * SR), n = (size_t)(dur * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n, t = i / SR;
      if (i % 32 == 0) {
        float x = std::min(u * 1.7f, 1.f) * (nv - 1);
        int a = std::min((int)x, std::max(0, nv - 2)), b = std::min(a + 1, nv - 1);
        float k = smooth(0, 1, x - a);
        F[0].set(lerp(V[v[a]].f1, V[v[b]].f1, k) * size, 6);
        F[1].set(lerp(V[v[a]].f2, V[v[b]].f2, k) * size, 9);
        F[2].set(lerp(V[v[a]].f3, V[v[b]].f3, k) * size, 10);
        F[3].set(3500 * size, 8);
        jit = .97f * jit + .012f * nz();
      }
      float f = lerp(f0, f1, u) * (1 + .10f * sinf(PI * std::min(u * 1.4f, 1.f))) * (1 + .013f * osc(vp + t * vib) + jit);
      ph += f / SR;
      ph -= floorf(ph);
      float g = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0;
      float src = (g - prev) * SR / f * .16f;
      prev = g;
      float voiced = smooth(hStart * .5f, hStart + .02f, t);
      src = src * voiced + nz() * (breath + .5f * (1 - voiced) * (hStart > 0)) * (.4f + .6f * g);
      float e = smooth(0, .045f, t) * smooth(1, .62f, u);
      w[i0 + i] += (F[0].bp(src) + .62f * F[1].bp(src) + .34f * F[2].bp(src) + .20f * F[3].bp(src)) * e * amp;
    }
  }
  static void room(Wave &w, float amt) {
    static const int D[] = {1013, 1637, 2309, 3221};
    for (int k = 0; k < 4; k++)
      for (size_t i = w.size() - 1; i >= (size_t)D[k]; i--) w[i] += w[i - D[k]] * amt * (1 - k * .18f);
  }

  std::vector<Wave> make(int kind) {
    std::vector<Wave> out;
    auto add = [&](Wave w, float pk) {
      level(w, pk);
      out.push_back(std::move(w));
    };
    switch (kind) {
      case SX_POP:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.26f);
          burst(w, 0, 4300 + v * 400, .6f, 420, 1.9f, .0002f);
          burst(w, .0005f, 1900, .8f, 210, .9f);
          deck(w, 0, 1.0f, 1.55f + v * .05f);
          mode(w, 0, 131, 42, .55f);
          burst(w, .028f + v * .004f, 900, .8f, 60, .07f, .01f);
          add(w, .95f);
        }
        break;
      case SX_LAND:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.36f);
          float g = .014f + v * .006f;
          for (int k = 0; k < 2; k++) {
            float a = k * g, m = k ? .8f : 1;
            mode(w, a, 88 + k * 9, 26, .85f * m);
            mode(w, a, 146, 34, .5f * m);
            burst(w, a, 2300 + k * 500, .6f, 190, 1.5f * m, .0002f);
            burst(w, a, 620, .8f, 80, .35f * m);
            deck(w, a, .42f * m, .86f + k * .07f);
          }
          for (int k = 0; k < 4; k++) mode(w, .05f + k * .021f + v * .003f, 3100 + k * 270, 120, .035f / (1 + k));
          add(w, .95f);
        }
        break;
      case SX_CATCH:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.12f);
          burst(w, 0, 1100, .7f, 210, .6f);
          burst(w, .017f + v * .006f, 1300, .7f, 230, .45f);
          deck(w, 0, .28f, 1.1f);
          deck(w, .017f + v * .006f, .2f, 1.25f);
          add(w, .8f);
        }
        break;
      case SX_PUSH:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.24f);
          Svf a, b;
          float d = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, u = t / .22f, e = smooth(0, .10f, u) * smooth(1, .35f, u);
            if (i % 32 == 0) {
              a.set(900 + 1300 * u + v * 90, .8f);
              b.set(3600, .7f);
            }
            if (nz() > .93f) d = nz();
            d *= .90f;
            float x = nz() * .55f + d * 1.6f;
            w[i] = (a.bp(x) + .35f * b.bp(x)) * e;
          }
          mode(w, .004f, 95, 60, .16f);
          add(w, .7f);
        }
        break;
      case SX_CLANK:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.62f);
          burst(w, 0, 4200, .6f, 420, .8f, .0002f);
          ring(w, 0, 1, 1 + v * .06f, 1.1f);
          ring(w, .023f + v * .006f, .55f, 1.09f - v * .04f, .8f);
          mode(w, 0, 118, 30, .5f);
          deck(w, 0, .3f, .95f);
          add(w, .9f);
        }
        break;
      case SX_SCRAPE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.40f);
          Svf a, b;
          float d = 0;
          a.set(820 + v * 120, .9f);
          b.set(2300, .8f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR;
            if (nz() > .90f) d = nz();
            d *= .86f;
            float x = nz() * .5f + d * 1.7f;
            w[i] = (a.bp(x) + .5f * b.bp(x)) * expf(-t * 11) * std::min(1.f, t * 900);
          }
          mode(w, 0, 150, 40, .5f);
          deck(w, 0, .35f, .8f);
          add(w, .9f);
        }
        break;
      case SX_BAIL:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.25f);
          auto thud = [&](float a, float m) {
            mode(w, a, 62, 17, m);
            mode(w, a, 101, 26, .6f * m);
            burst(w, a, 420, .6f, 48, .55f * m, .002f);
          };
          thud(0, 1);
          thud(.17f + v * .03f, .55f);
          burst(w, .05f, 1100, .6f, 6, .16f, .03f);
          float a = .11f, g = .13f;
          for (int k = 0; k < 7; k++) {
            deck(w, a, .55f * powf(.76f, (float)k), r.r(.85f, 1.25f));
            burst(w, a, 2600, .8f, 260, .35f * powf(.74f, (float)k));
            if (k == 1 || k == 3) ring(w, a, .16f, 1.2f, .6f);
            a += g;
            g *= r.r(.72f, .9f);
          }
          add(w, .95f);
        }
        break;
      case SX_SPLASH: {
        Wave w = len(1.3f);
        Svf a, b;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR;
          if (i % 32 == 0) {
            a.set(420 + 2900 * expf(-t * 4.2f), .55f);
            b.set(5200, .6f);
          }
          float x = nz();
          w[i] = a.bp(x) * expf(-t * 4.6f) * std::min(1.f, t * 120) + b.bp(x) * .30f * expf(-t * 3.2f) * smooth(.03f, .16f, t);
        }
        mode(w, .01f, 74, 14, .55f);
        for (int k = 0; k < 34; k++) drop(w, r.r(.08f, 1.05f), r.r(420, 1900), r.r(.03f, .12f));
        add(w, .9f);
      } break;
      case SX_CHEER:
        for (int v = 0; v < 2; v++) crowd(out, v, true);
        break;
      case SX_OOH:
        for (int v = 0; v < 2; v++) crowd(out, v, false);
        break;
      case SX_SHOUT:
        for (float h : {1.f, 1.62f}) {
          float z = h > 1 ? 1.17f : 1;
          Wave w = len(.42f);
          voice(w, 0, .34f, 205 * h, 168 * h, {V_E, V_E, V_I}, z, 1, .10f, .035f);
          add(w, .8f);
          w = len(.40f);
          voice(w, 0, .33f, 190 * h, 150 * h, {V_I, V_O, V_O}, .97f * z, 1, .06f);
          add(w, .8f);
          w = len(.55f);
          voice(w, 0, .46f, 185 * h, 225 * h, {V_U, V_O, V_A}, 1.02f * z, 1, .08f);
          add(w, .8f);
          w = len(.45f);
          voice(w, 0, .36f, 240 * h, 160 * h, {V_A, V_A, V_U}, z, 1, .12f);
          add(w, .8f);
        }
        for (auto &q : out) room(q, .12f);
        break;         // "hey!", "yo!", "whoa!", "ow!" by low voices, then by high ones
      case SX_HORN: {  // seven drivers: who taps, who taps twice, who leans on it
        struct Toot {
          float f[3], cut, on[6];
        };
        static const Toot h[] = {{{408, 512}, 1900, {0, .16f, .25f, .70f}},
                                 {{349, 440}, 1900, {0, .60f}},
                                 {{466, 554}, 2100, {0, .17f}},
                                 {{311, 392}, 1700, {0, 1.25f}},
                                 {{370, 466}, 1900, {0, .10f, .19f, .30f, .40f, .62f}},
                                 {{147, 185, 220}, 1300, {0, .85f}},
                                 {{494, 0}, 2300, {0, .12f, .24f, .38f}}};
        for (auto &q : h) {
          Wave w = len(1.6f);
          Svf s;
          s.set(q.cut, .8f);
          float ph[3] = {};
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = 0, x = 0;
            for (int k = 0; k < 6; k += 2)
              if (q.on[k + 1] > 0) e += smooth(q.on[k], q.on[k] + .015f, t) * smooth(q.on[k + 1], q.on[k + 1] - .03f, t);
            for (int k = 0; k < 3; k++)
              if (q.f[k] > 0) {
                ph[k] += q.f[k] * (.96f + .04f * e) / SR;
                x += tanhf(2.6f * osc(ph[k]) + .8f * osc(ph[k] * 2 + .1f));
              }
            w[i] = s.lp(x) * e;
          }
          room(w, .30f);
          add(w, .8f);
        }
      } break;
      case SX_WHOOSH:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.34f);
          Svf s;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR / .32f;
            if (i % 32 == 0) s.set(380 + 1500 * sinf(PI * std::min(1.f, t)) + v * 80, 1.1f);
            float h = .5f + .5f * osc(t * 2 + .1f);
            w[i] = s.bp(nz()) * powf(std::max(0.f, sinf(PI * std::min(1.f, t))), 1.6f) * (.45f + .55f * h);
          }
          add(w, .6f);
        }
        break;
      case SX_TAPE: {
        Wave w = len(.62f);
        burst(w, 0, 1500, .6f, 170, .8f);
        mode(w, 0, 146, 34, .8f);
        mode(w, 0, 820, 90, .3f);
        burst(w, .115f, 2300, .6f, 220, .6f);
        mode(w, .115f, 236, 50, .5f);
        mode(w, .115f, 1240, 120, .25f);
        Svf s;
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(.10f, .2f, t) * smooth(.6f, .34f, t);
          ph += (240 + 900 * smooth(.1f, .5f, t)) / SR;
          if (i % 64 == 0) s.set(1700 + 1500 * t, 2);
          w[i] += (osc(ph) * .05f + osc(ph * 2.01f) * .03f + s.bp(nz()) * .12f) * e;
        }
        add(w, .85f);
      } break;
      case SX_FLUTTER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.7f);
          for (int b = 0; b < 7; b++) {
            float at = r.r(0, .22f), rate = r.r(8.5f, 11.5f), f = r.r(520, 980), lv = r.r(.5f, 1);
            Svf s, h;
            s.set(f, .9f);
            h.set(f * 3.4f, 1.2f);
            size_t i0 = (size_t)(at * SR);
            for (size_t i = i0; i < w.size(); i++) {
              float t = (i - i0) / SR, q = t * rate * (1 - .10f * t), u = q - floorf(q), e = u < .35f ? sinf(PI * u / .35f) : 0;
              if (e <= 0) {
                s.bp(0);
                h.bp(0);
                continue;
              }
              float x = nz();
              w[i] += (s.bp(x) + .45f * h.bp(x)) * e * e * lv * expf(-t * 2.4f);
            }
          }
          add(w, .8f);
        }
        break;
      case SX_BANK: {
        static const float nt[] = {659.26f, 830.61f, 987.77f, 1318.5f};
        Wave w = len(1.1f);
        for (int k = 0; k < 4; k++) {
          float a = k * .062f, m = k == 3 ? 1 : .62f, d = k == 3 ? 4.2f : 11;
          mode(w, a, nt[k], d, .5f * m);
          mode(w, a, nt[k] * 2.0f, d * 1.8f, .20f * m);
          mode(w, a, nt[k] * 4.07f, d * 5, .16f * m);
          burst(w, a, 6200, 1, 420, .07f * m);
        }
        for (size_t i = w.size() - 1; i > 6615; i--) w[i] += w[i - 6615] * .24f;
        add(w, .7f);
      } break;
      case SX_CURB:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.20f);
          mode(w, 0, 108 + v * 9, 30, .9f);
          burst(w, 0, 1700, .7f, 260, .7f);
          deck(w, 0, .38f, .92f + v * .05f);
          burst(w, .022f + v * .004f, 1500, .7f, 240, .4f);
          mode(w, .022f + v * .004f, 122, 38, .45f);
          add(w, .85f);
        }
        break;
      case SX_JOINT:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.10f);
          mode(w, 0, 122 + v * 11, 52, .9f);
          mode(w, 0, 268 + v * 17, 85, .38f);
          burst(w, 0, 1900 + v * 320, .7f, 330, 1.5f, .0002f);
          add(w, .8f);
        }
        break;
      case SX_DROP:
        for (int v = 0; v < 6; v++) {
          Wave w = len(.09f);
          drop(w, 0, 620 + v * 260, 1);
          add(w, .6f);
        }
        break;
    }
    return out;
  }
  void drop(Wave &w, float at, float f, float amp) {
    size_t i0 = (size_t)(at * SR);
    float ph = 0;
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * 62) * std::min(1.f, t * 700);
      if (t > .01f && e < .002f) break;
      ph += f * (1 + t * 14) / SR;
      w[i] += osc(ph) * e * amp;
    }
  }  // a bubble: short sine that glides up
  void crowd(std::vector<Wave> &out, int v, bool happy) {
    Wave w = len(happy ? 2.5f : 1.5f);
    int n = happy ? 13 : 9;
    for (int i = 0; i < n; i++) {
      bool high = i % 3 == 1;
      float sz = high ? r.r(1.10f, 1.22f) : r.r(.92f, 1.05f), f = high ? r.r(270, 390) : r.r(135, 215), at = r.r(0, .30f), lv = r.r(.55f, 1);
      if (!happy)
        voice(w, at * .5f, r.r(.75f, 1.15f), f * 1.12f, f * .74f, {V_O, V_O, V_U}, sz, lv, .10f);
      else if (i % 4 == 0)
        voice(w, at, r.r(1.0f, 1.7f), f * 1.7f, f * 2.15f, {V_U, V_U}, sz, lv * .9f, .05f);
      else if (i % 4 == 1)
        voice(w, at, r.r(.8f, 1.4f), f * 1.45f, f * 1.15f, {V_I, V_E, V_AE}, sz, lv, .12f);
      else if (i % 4 == 2)
        voice(w, at, r.r(.9f, 1.5f), f * 1.5f, f * 1.3f, {V_O, V_O, V_O}, sz, lv, .12f);
      else {
        voice(w, at, .38f, f * 1.5f, f * 1.3f, {V_E, V_AE}, sz, lv, .14f, .03f);
        voice(w, at + .52f, .55f, f * 1.6f, f * 1.25f, {V_E, V_AE}, sz, lv, .14f, .03f);
      }
    }
    if (happy) {
      for (int c = 0; c < 9; c++) {
        float t = r.r(.08f, .5f), gap = r.r(.19f, .27f), f = r.r(950, 2100), lv = r.r(.5f, 1.1f);
        while (t < 2.25f) {
          burst(w, t, f, 1.3f, 150, lv * .55f * smooth(2.4f, 1.3f, t), .0008f);
          t += gap * r.r(.93f, 1.07f);
        }
      }
      for (int k = 0; k < 1 + v; k++) {
        float a = .35f + k * .55f, ph = 0;
        for (size_t i = 0; i < SR * .62f; i++) {
          float t = i / SR, u = t / .62f, f = 1750 + 950 * smooth(0, .35f, u) - 520 * smooth(.5f, 1, u);
          ph += f / SR;
          w[(size_t)(a * SR) + i] += (osc(ph) + .12f * nz()) * smooth(0, .05f, u) * smooth(1, .8f, u) * .20f;
        }
      }
    }
    room(w, .20f);
    level(w, .8f);
    out.push_back(std::move(w));
  }
};

// ---- the tape: an original 48-bar beat, sequenced the way a sampler would play it ----
struct Tape {
  static constexpr float SR = 29400, BPM = 90, STEP = 60 / BPM / 4;
  static const int BARS = 48;
  Hiss nz{99};
  Rng r{7};
  Wave out;
  static float hz(float midi) { return 440 * powf(2, (midi - 69) / 12); }
  static void put(Wave &o, const Wave &s, float t, float g, float pitch = 1, float from = 0, float len = 9) {
    long i0 = (long)(t * SR), N = (long)o.size();
    float p = from * SR;
    long n = (long)(len * SR);
    for (long i = 0; i < n; i++, p += pitch) {
      size_t k = (size_t)p;
      if (k + 1 >= s.size()) break;
      float f = p - k, e = std::min(1.f, i / 60.f) * std::min(1.f, (n - i) / 180.f);
      o[(i0 + i) % N] += (s[k] + (s[k + 1] - s[k]) * f) * g * e;
    }
  }
  Wave drum(int k) {  // 0 kick 1 snare 2 closed hat 3 open hat 4 shaker 5 ghost snare
    Wave w((size_t)(SR * (k == 0 ? .42f : k == 1 ? .40f : k == 3 ? .34f : .16f)));
    Svf a, b, c;
    float ph = 0;
    if (k == 0) a.set(2600, .7f, SR);
    if (k == 1 || k == 5) {
      a.set(1900, .6f, SR);
      b.set(4300, .8f, SR);
      c.set(900, .7f, SR);
    }
    if (k == 2 || k == 3) {
      a.set(8200, .8f, SR);
      b.set(6300, .8f, SR);
    }
    if (k == 4) a.set(6400, 1.1f, SR);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, x = nz(), o = 0;
      if (k == 0) {
        ph += (47 + 88 * expf(-t * 30) + 190 * expf(-t * 230)) / SR;
        o = tanhf(1.9f * osc(ph) * expf(-t * 7.2f)) * .95f + a.lp(x) * expf(-t * 420) * .55f;
      }
      if (k == 1 || k == 5) {
        float g = k == 5 ? .5f : 1, clap = 0;
        for (float d : {0.f, .009f, .019f})
          if (t >= d) clap += expf(-(t - d) * 170);
        o = osc(184 * t + .9f * (1 - expf(-t * 60)) * .3f) * expf(-t * 26) * .62f + osc(329 * t) * expf(-t * 40) * .30f +
            (a.bp(x) * .9f + b.hp(x) * .42f) * (expf(-t * 19) * .75f + clap * .28f) * g + c.bp(x) * expf(-t * 9) * .12f;
        o = tanhf(o * 1.5f);
      }
      if (k == 2 || k == 3) {
        float m = 0;
        static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
        for (float f : q) m += osc(t * 545 * f) > 0 ? 1.f : -1.f;
        o = b.hp(a.hp(m * .16f + x * .5f)) * expf(-t * (k == 2 ? 62 : 11));
      }
      if (k == 4) o = a.bp(x) * smooth(0, .022f, t) * expf(-t * 38);
      w[i] = o;
    }
    return w;
  }
  // One bar of "record": electric piano, strings and a little top line, played by a band that never existed.
  Wave record(const float *ch, const float *top) {
    Wave w((size_t)(SR * STEP * 16.5f));
    Svf lo, hi;
    lo.set(4400, .7f, SR);
    hi.set(170, .7f, SR);
    auto key = [&](float at, float m, float g, float d) {
      float f = hz(m), a = r.f(), c = 0;
      size_t i0 = (size_t)(at * STEP * SR);
      for (size_t i = i0; i < w.size(); i++) {
        float t = (i - i0) / SR, e = expf(-t * d);
        a += f / SR;
        c += f * 14 / SR;
        w[i] += osc(a + .20f * e * osc(a) + .035f * expf(-t * 18) * osc(c)) * e * std::min(1.f, t * 260) * g * (1 + .16f * osc(t * 4.7f));
      }
    };
    for (int i = 0; i < 4; i++) {
      key(.12f * i, ch[i], .20f, 1.5f);
      key(6 + .1f * i, ch[i], .13f, 2.6f);
      key(11 + .1f * i, ch[i], .16f, 2.2f);
    }
    static const float at[] = {2, 4, 7, 9, 13};
    for (int i = 0; i < 5; i++)
      if (top[i] > 0) {
        key(at[i], top[i], .15f, 3.2f);
        key(at[i], top[i] + 12, .05f, 6);
      }
    float ph[8];
    for (auto &p : ph) p = r.f();
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, s = 0;
      for (int k = 0; k < 4; k++)
        for (int d = 0; d < 2; d++) {
          float &p = ph[k * 2 + d];
          p += hz(ch[k] + 12) * (d ? 1.0045f : .9965f) / SR;
          p -= floorf(p);
          s += p * 2 - 1;
        }
      w[i] += s * .017f * smooth(0, .5f, t);
      w[i] = hi.hp(lo.lp(tanhf(w[i] * 1.5f)));
    }
    return w;
  }
  void build() {
    size_t N = (size_t)(SR * STEP * 16 * BARS);
    Wave keys(N), bass(N), drums(N), duck(N, 1.f);
    Wave D[6];
    for (int k = 0; k < 6; k++) D[k] = drum(k);
    enum { EM, AM, CM, FS, B7, BM, DS };
    static const float ch[][4] = {{55, 59, 62, 66}, {55, 59, 60, 64}, {55, 59, 62, 64}, {57, 60, 64, 66}, {57, 63, 67, 72}, {57, 59, 62, 66}, {55, 60, 64, 69}},
                       top[][5] = {{71, 74, 76, 74, 71}, {0, 76, 74, 71, 72}, {79, 0, 76, 74, 0}, {72, 0, 76, 0, 72},
                                   {75, 0, 72, 71, 0},   {0, 74, 78, 76, 74}, {76, 0, 74, 0, 69}};
    Wave rec[7];
    for (int k = 0; k < 7; k++) rec[k] = record(ch[k], top[k]);
    static const int root[] = {28, 33, 36, 30, 35, 35, 26},
                     prog[BARS] = {EM, EM, AM, CM, EM, EM, AM, FS, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, BM, FS, B7,
                                   AM, DS, CM, BM, AM, DS, FS, B7, EM, EM, AM, CM, EM, EM, FS, B7, CM, BM, AM, DS, CM, AM, FS, B7};
    auto T = [&](int bar, float step) {
      int s = (int)step;
      return (bar * 16 + step + ((s & 1) ? .17f : 0.f)) * STEP;
    };  // off-beat sixteenths lean late
    for (int b = 0; b < BARS; b++) {
      const int part = b / 8;
      bool B = part == 2 || part == 5, thin = part == 3, half = b == 3 || b == 11;
      int c = prog[b], v = b % 4;  // two verses, a chorus, a breather, a verse with a new tune, a chorus
      // chops: the same bar of record, re-triggered from different places; a new hit always chokes the last one
      struct Chop {
        float at, from;
        int rec;
      };
      std::vector<Chop> cp;
      if (thin)
        cp = {{0, 0, c}, {8, 7, c}};
      else if (part == 4 && v == 2)
        cp = {{0, 0, c}, {3, 0, c}, {6, 4, c}, {10, 7, c}, {12, 11, c}};
      else if (B)
        cp = {{0, 0, c}, {4, 4, c}, {7, 6, c}, {10, 7, c}, {13, 13, c}};
      else if (v == 1)
        cp = {{0, 6, c}, {3, 0, c}, {6, 9, c}, {10, 11, c}, {14, 2, c}};
      else if (half)
        cp = {{0, 0, c}, {6, 6, c}, {8, 0, B7}, {11, 11, B7}};
      else
        cp = {{0, 0, c}, {6, 0, c}, {8, 7, c}, {11, 11, c}};
      if (b == 7) cp = {{0, 0, FS}, {6, 6, FS}, {8, 0, B7}};
      if (b == 15 || b == 39) cp = {{0, 0, B7}, {3, 0, B7}, {6, 0, B7}};
      for (size_t i = 0; i < cp.size(); i++) {
        float t0 = T(b, cp[i].at), t1 = i + 1 < cp.size() ? T(b, cp[i + 1].at) : T(b + 1, 0);
        put(keys, rec[cp[i].rec], t0, .95f, 1, cp[i].from * STEP, t1 - t0);
      }
      // bass: sits with the kick, walks into the next chord
      int nx = root[prog[(b + 1) % BARS]], rt = root[c];
      struct Nt {
        float at, len;
        int m;
      };
      std::vector<Nt> bs = thin     ? std::vector<Nt>{{0, 7, rt}, {10, 5, rt + (v & 1 ? 7 : 12)}}
                           : B      ? std::vector<Nt>{{0, 3, rt}, {3, 2, rt + 12}, {6, 3, rt + 7}, {10, 3, rt}, {14, 2, nx + (nx > rt ? -1 : 1)}}
                           : v == 1 ? std::vector<Nt>{{0, 5, rt}, {7, 2, rt}, {10, 3, rt + 10}, {13, 3, rt + 7}}
                           : half   ? std::vector<Nt>{{0, 5, rt}, {6, 2, rt}, {8, 4, 35}, {13, 3, 30}}
                                    : std::vector<Nt>{{0, 5, rt}, {6, 3, rt}, {10, 3, rt + (v == 2 ? 7 : 12)}, {14, 2, nx + (nx > rt ? -2 : 2)}};
      if (b == 7 || b == 15 || b == 39) bs = {{0, 5, root[prog[b]]}, {6, 2, root[prog[b]]}, {8, 5, 35}};
      for (auto &q : bs) {
        float t0 = T(b, q.at), L = q.len * STEP * .94f, f = hz((float)q.m), ph = 0;
        Svf s;
        s.set(420, .8f, SR);
        long i0 = (long)(t0 * SR), n = (long)(L * SR);
        for (long i = 0; i < n; i++) {
          float t = i / SR, ff = f * (1 - .06f * expf(-t * 55));
          ph += ff / SR;
          float x = osc(ph) + .34f * osc(ph * 2) + .16f * osc(ph * 3);
          bass[(i0 + i) % N] += s.lp(tanhf(x * 1.3f)) * .50f * std::min(1.f, i / 90.f) * std::min(1.f, (n - i) / 260.f) * (.72f + .28f * expf(-t * 5));
        }
      }
      // drums
      const char *K = B        ? (v & 1 ? "x..x...x..x...x." : "x..x...x..x.....")
                      : v == 1 ? "x......x.xx....."
                      : v == 3 ? "x.x....x..x..x.."
                               : "x......x..x.....",
                 *S = "....x..g.g..x..g",
                 *H = B       ? "s.s.s.s.s.s.s.s."
                      : v & 1 ? "x.x.xxx.x.x.x.o."
                              : "x.x.x.xxx.x.x.x.";
      if (b == 7) {
        K = "x......x........";
        S = "....x..g.gx.xxgx";
        H = "x.x.x.x.........";
      }
      if (thin) {
        K = b < 28 ? "" : "x.......x.......";
        S = b < 28 ? "" : b == 31 ? "....x..x....xxxx" : "....x.......x...";
        H = "s.s.s.s.s.s.s.s.";
      }
      if (b == 15 || b == 39) {
        K = "x..x..x.........";
        S = "....x......gx.xx";
        H = "x.x.x.x...o.....";
      }
      if (b == 23 || b == 47) {
        K = "x......x..x.....";
        S = "....x..g........";
        H = "x.x.x.x.x.......";
      }
      for (int s = 0; s < 16; s++) {
        float hu = r.r(-.0025f, .0025f), t = T(b, (float)s) + .003f + hu;
        const bool on = !thin || b > 27;
        if (on && K[s] == 'x') {
          put(drums, D[0], t, s ? .86f : 1);
          long i0 = (long)(t * SR);
          for (long i = 0; i < (long)(SR * .30f); i++) {
            float &d = duck[(i0 + i) % N], q = i / SR;
            d = std::min(d, 1 - .46f * expf(-q * 11) * std::min(1.f, i / 40.f));
          }
        }
        if (on && S[s] == 'x') put(drums, D[1], t + .006f, b % 8 == 7 && s > 8 ? .45f + .07f * (s - 9) : .84f, r.r(.985f, 1.015f));
        if (on && S[s] == 'g') put(drums, D[5], t + .004f, r.r(.12f, .20f), 1.12f);
        if (H[s] == 'x') put(drums, D[2], t, (s % 4 == 0 ? .62f : s & 1 ? .30f : .46f) * r.r(.85f, 1.1f));
        if (H[s] == 'o') put(drums, D[3], t, .42f, 1, 0, STEP * 1.9f);
        if (H[s] == 's') {
          put(drums, D[4], t, .50f * r.r(.8f, 1));
          if (s % 4 == 2) put(drums, D[2], t, .36f);
        }
      }
      // vibraphone answers the second time round and tops the last chorus; the verse in between belongs to somebody who whistles
      static const int8_t mel[16][16] = {{0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 79, 0, 76, 0, 0, 0},  {0},
                                         {0, 0, 76, 0, 0, 74, 0, 72, 0, 0, 71, 0, 0, 0, 69, 0},  {71, 0, 0, 0, 67, 0, 0, 0, 66, 0, 0, 0, 63, 0, 0, 0},
                                         {0, 0, 71, 0, 74, 0, 76, 0, 0, 0, 83, 0, 81, 0, 79, 0}, {0, 0, 0, 0, 0, 0, 76, 0, 74, 0, 71, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 76, 0, 0, 78, 0, 0, 0, 76, 0, 72, 0, 0, 0},  {71, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {79, 0, 0, 76, 0, 0, 74, 0, 0, 0, 71, 0, 0, 0, 0, 0},   {74, 0, 0, 78, 0, 0, 74, 0, 0, 0, 69, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 76, 0, 0, 79, 0, 0, 0, 76, 0, 0, 0, 0, 0},   {74, 0, 0, 0, 0, 0, 72, 0, 69, 0, 0, 0, 67, 0, 0, 0},
                                         {71, 0, 0, 74, 0, 0, 79, 0, 83, 0, 0, 0, 0, 0, 0, 0},   {81, 0, 0, 0, 79, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},
                                         {76, 0, 0, 0, 72, 0, 0, 0, 69, 0, 0, 0, 0, 0, 0, 0},    {71, 0, 0, 0, 0, 0, 75, 0, 0, 0, 0, 0, 0, 0, 0, 0}};
      static const int8_t whis[8][16] = {{71, 0, 0, 74, 0, 0, 76, 0, 0, 0, 0, 0, 74, 0, 71, 0}, {67, 0, 0, 0, 69, 0, 71, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {72, 0, 0, 71, 0, 0, 69, 0, 64, 0, 0, 0, 67, 0, 0, 0}, {71, 0, 0, 74, 0, 0, 79, 0, 0, 0, 0, 0, 0, 0, 0, 0},
                                         {78, 0, 0, 76, 0, 0, 74, 0, 71, 0, 0, 0, 74, 0, 0, 0}, {0, 0, 76, 0, 0, 0, 0, 0, 0, 0, 71, 0, 0, 74, 0, 0},
                                         {72, 0, 0, 0, 69, 0, 76, 0, 0, 0, 72, 0, 0, 0, 0, 0},  {71, 0, 0, 0, 75, 0, 0, 0, 79, 0, 0, 0, 75, 0, 0, 0}};
      if (part == 4)
        for (int s = 0; s < 16; s++)
          if (int m = whis[b - 32][s]) {
            int e = s + 1;
            while (e < 16 && !whis[b - 32][e]) e++;
            const float d = std::min(6.f, (float)(e - s)) * STEP * .96f, f = hz(m + 12.f);
            float ph = 0, br = 0;
            long i0 = (long)(T(b, (float)s) * SR);
            for (long i = 0; i < (long)((d + .06f) * SR); i++) {
              float t = i / SR;
              ph += f * (1 - .05f * expf(-t * 38) + .008f * osc(t * 5.4f) * smooth(.14f, .35f, t)) / SR;
              if (ph > 64) ph -= 64;
              br += (nz() - br) * .4f;
              keys[(i0 + i) % N] += (osc(ph) + .07f * osc(ph * 2) + .10f * br) * .15f * smooth(0, .035f, t) * smooth(d + .06f, d - .03f, t);
            }
          }
      if (part == 1 || part == 5)
        for (int s = 0; s < 16; s++)
          if (int m = mel[b % 8 + (part == 5) * 8][s]) {
            float f = hz((float)m), t0 = T(b, (float)s);
            long i0 = (long)(t0 * SR);
            for (long i = 0; i < (long)(SR * 1.1f); i++) {
              float t = i / SR;
              keys[(i0 + i) % N] +=
                  (osc(f * t) * expf(-t * 3.4f) + .30f * osc(f * 4 * t) * expf(-t * 13)) * .17f * std::min(1.f, t * 500) * (1 + .25f * osc(t * 5.6f));
            }
          }
      if (b % 8 == 7)
        for (int k = 0; k < 4; k++) {
          float t0 = T(b, 12 + k), ph = 0;
          Svf s;
          long i0 = (long)(t0 * SR), n = (long)(STEP * .8f * SR);
          for (long i = 0; i < n; i++) {
            float u = (float)i / n, w = k & 1 ? 1 - u : u, f = 220 + 900 * w * w;
            ph += f / SR;
            if (i % 32 == 0) s.set(700 + 2300 * w, 2.5f, SR);
            keys[(i0 + i) % N] += s.bp(nz() * .8f + (ph - floorf(ph)) - .5f) * .34f * sinf(PI * u);
          }
        }  // scratch into the next section
    }
    // glue: duck the melody under the kick, saturate, twelve bits, dust
    out.resize(N);
    float crk = 0, dust = 0, hp = 0, px = 0;
    for (size_t i = 0; i < N; i++) {
      float d = duck[i];
      float x = keys[i] * .84f * d + bass[i] * .74f * (.35f + .65f * d) + drums[i] * .80f;
      if (nz() > .99990f) crk = nz() * .30f;
      if (nz() > .9991f) dust = nz() * .05f;
      crk *= .80f;
      dust *= .6f;
      x = tanhf((x + crk + dust + nz() * .0035f) * .92f);
      x = roundf(x * 2048) / 2048;
      hp += (x - hp) * .006f;
      px = x - hp;
      out[i] = px * .92f;
    }
  }
};
// ---- a talking machine -------------------------------------------------------
// Phonemes in, cartoon speech out: one buzzing larynx, four gliding formants and a hiss for the consonants. The street shouts with it, and so do the radio
// announcers.
//   a fAther  A cAt  e bEd  i bEEt  I bIt  o bOAt  O bOUght  u bOOt  U bUt  E thE  r bIRd   w y l R m n N   b d g p t k   s z S(h) C(h) j f v T(h) D(th in the)
//   h   ' stresses the next vowel   : lengthens the last sound   space and comma pause
struct Mouth {
  static constexpr float SR = 44100;
  struct Ph {
    char c;
    float f1, f2, f3, v, n, nf, d;
  };  // three formants, voicing, amount and pitch of noise, seconds
  struct Voice {
    float f0 = 120, size = 1, rate = 1, breath = .04f, swing = 1;
  };
  Hiss nz;
  Rng r;
  explicit Mouth(uint32_t seed = 5) : nz(seed * 7919 + 1), r(seed) {}
  static const Ph *find(char c) {
    static const Ph t[] = {{'a', 730, 1090, 2440, 1, 0, 0, .11f},
                           {'A', 690, 1690, 2410, 1, 0, 0, .11f},
                           {'e', 540, 1840, 2480, 1, 0, 0, .09f},
                           {'i', 280, 2280, 3000, 1, 0, 0, .10f},
                           {'I', 390, 1990, 2550, 1, 0, 0, .07f},
                           {'o', 520, 880, 2410, 1, 0, 0, .11f},
                           {'O', 590, 850, 2420, 1, 0, 0, .12f},
                           {'u', 310, 870, 2240, 1, 0, 0, .10f},
                           {'U', 640, 1190, 2390, 1, 0, 0, .08f},
                           {'E', 500, 1450, 2400, 1, 0, 0, .06f},
                           {'r', 480, 1330, 1680, 1, 0, 0, .10f},
                           {'w', 300, 650, 2150, .8f, 0, 0, .06f},
                           {'y', 280, 2250, 2950, .8f, 0, 0, .05f},
                           {'l', 360, 1080, 2650, .6f, 0, 0, .055f},
                           {'R', 330, 1060, 1450, .7f, 0, 0, .06f},
                           {'m', 250, 1000, 2200, .34f, 0, 0, .065f},
                           {'n', 260, 1700, 2500, .34f, 0, 0, .06f},
                           {'N', 270, 2100, 2700, .34f, 0, 0, .07f},
                           {'b', 250, 800, 2200, .16f, 0, 0, .05f},
                           {'d', 260, 1750, 2600, .16f, 0, 0, .045f},
                           {'g', 260, 1900, 2300, .16f, 0, 0, .05f},
                           {'p', 300, 800, 2200, 0, 0, 0, .055f},
                           {'t', 300, 1750, 2600, 0, 0, 0, .05f},
                           {'k', 300, 1900, 2300, 0, 0, 0, .055f},
                           {'s', 320, 1700, 2600, 0, .55f, 6100, .085f},
                           {'z', 300, 1700, 2600, .30f, .35f, 5800, .07f},
                           {'S', 320, 1900, 2500, 0, .60f, 2900, .09f},
                           {'f', 320, 1100, 2300, 0, .22f, 4200, .075f},
                           {'D', 320, 1400, 2500, .35f, .10f, 4800, .045f},
                           {'v', 280, 1100, 2300, .35f, .12f, 4000, .055f},
                           {'T', 320, 1400, 2500, 0, .18f, 5200, .07f},
                           {'h', 0, 0, 0, 0, .0f, 0, .05f}};
    for (auto &q : t)
      if (q.c == c) return &q;
    return nullptr;
  }
  struct Seg {
    float t0, t1;
    const Ph *p;
    float stress;
    bool burst, pause, breathy;
  };
  // Says s into w from `at` seconds on and returns when it ends. tune: a midi note for every vowel in turn, to sing instead (a negative one holds the note
  // before).
  float say(Wave &w, float at, const char *s, const Voice &q, float amp, const float *tune = nullptr) {
    std::vector<Seg> g;
    float t = 0, stress = 0;
    auto add = [&](char c, float d, bool burst = false) {
      const Ph *p = find(c);
      if (!p) return;
      float D = (d > 0 ? d : p->d) / q.rate * (stress > 0 ? 1.35f : 1) * r.r(.93f, 1.08f);
      g.push_back({t, t + D, p, stress, burst, false, c == 'h'});
      t += D;
      if (p->v == 1) stress = 0;
    };
    for (; *s; s++) {
      char c = *s;
      if (c == '\'') {
        stress = 1;
        continue;
      }
      if (c == ':') {
        if (!g.empty()) {
          g.back().t1 += .09f / q.rate;
          t += .09f / q.rate;
        }
        continue;
      }
      if (c == ' ' || c == ',') {
        float D = (c == ' ' ? .028f : .20f) / q.rate;
        if (!g.empty()) g.push_back({t, t + D, g.back().p, 0, false, c == ',', false}), g.back().pause = true;
        t += D;
        continue;
      }
      if (c == 'C') {
        add('t', .04f, true);
        add('S', .06f);
      } else if (c == 'j') {
        add('d', .035f);
        add('S', .04f);
        g.back().breathy = false;
      } else
        add(c, 0, strchr("ptkbdg", c) != nullptr);
    }
    if (g.empty()) return at;
    const float dur = t, tc = 1 - expf(-64 / SR / .017f);
    Svf F[4], N, B;
    float f1 = g[0].p->f1, f2 = g[0].p->f2, f3 = g[0].p->f3, v = 0, n = 0, h = 0, ph = r.f(), prev = 0, acc = 0, jit = 0, note = 0, vib = 0, pulse = 0,
          lim = q.breath;
    size_t i0 = (size_t)(at * SR), k = 0, vow = 0;
    bool was = false;
    if (f1 <= 0) f1 = 500, f2 = 1500, f3 = 2500;
    float tv = 0, tn = 0, th = 0, f = q.f0;
    for (size_t i = 0; i < (size_t)((dur + .05f) * SR) && i0 + i < w.size(); i++) {
      float T = i / SR;
      if (i % 64 == 0) {
        while (k + 1 < g.size() && T >= g[k].t1) {
          if (g[k].burst && !g[k].pause) pulse = g[k].p->v > 0 ? .5f : 1;
          k++;
        }
        const Seg &a = g[k];
        bool over = T >= dur;
        const Ph *p = a.p, *aim = p;
        for (size_t j = k; aim->f1 <= 0 && j < g.size(); j++) aim = g[j].p;
        if (aim->f1 > 0) {
          f1 += (aim->f1 - f1) * tc;
          f2 += (aim->f2 - f2) * tc;
          f3 += (aim->f3 - f3) * tc;
        }
        tv = over || a.pause ? 0 : p->v;
        tn = over || a.pause ? 0 : p->n;
        th = !over && a.breathy ? .5f : 0;
        bool vw = p->v == 1 && !a.pause;
        if (vw && !was) {
          acc = std::max(acc, a.stress);
          if (tune) {
            float m = tune[vow];
            if (m >= 0) note = 440 * powf(2, (m - 69) / 12);
          }
          vow++;
          vib = 0;
        }
        was = vw;
        vib += 64 / SR;
        acc *= .9965f;
        jit = .96f * jit + .010f * nz();
        float u = T / dur;
        f = tune ? note * (1 + .013f * smooth(.12f, .4f, vib) * osc(T * 5.4f) + jit * .25f - .05f * expf(-vib * 28))
                 : q.f0 * (1.10f - .26f * u + .24f * acc * q.swing + .05f * q.swing * osc(T * 1.7f + q.f0) + jit);
        N.set(p->nf > 0 ? p->nf : p->f2 * 1.3f, 1.6f);
        F[0].set(f1 * q.size, 6);
        F[1].set(f2 * q.size, 9);
        F[2].set(f3 * q.size, 10);
        F[3].set(3500 * q.size, 8);
        B.set(p->f2 < 1000 ? 900 : p->c == 'k' || p->c == 'g' ? 2000 : 4200, 1.1f);
      }
      v += (tv - v) * .0035f;
      n += (tn - n) * .0035f;
      h += (th - h) * .004f;
      pulse *= .9985f;
      ph += f / SR;
      ph -= floorf(ph);
      float gl = ph < .42f ? .5f - .5f * cosf(PI * ph / .42f) : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f) : 0, x = nz();
      float src = (gl - prev) * SR / std::max(60.f, f) * .16f * v + x * (h + lim * v) * (.4f + .6f * gl);
      prev = gl;
      w[i0 + i] +=
          (F[0].bp(src) + .62f * F[1].bp(src) + .36f * F[2].bp(src) + .20f * F[3].bp(src) + N.bp(x) * n * .55f + B.bp(x) * (pulse > .2f ? pulse : 0) * .5f) *
          amp;
    }
    return at + dur;
  }
};

// ---- the noises of the city, rendered once -----------------------------------
struct Noises : Foley {
  enum { VOX = 10 };  // shouts per kind of voice: low ones first, then high ones
  static void drive(Wave &w, float g) {
    for (float &v : w) v = tanhf(v * g);
  }
  // Sheet metal giving way: n blows within T seconds, each one ringing a few modes of a plate.
  void crumple(Wave &w, float at, float T, int n, float amp, float p) {
    for (int i = 0; i < n; i++) {
      float u = r.f(), t = at + T * u * u, a = amp * r.r(.4f, 1) * (1 - .6f * u);
      for (int k = 0; k < 4; k++) mode(w, t, r.r(170, 1900) * p, r.r(24, 70), a * .30f);
      burst(w, t, r.r(700, 3600) * p, .7f, r.r(60, 180), a * .75f, .0003f);
    }
  }
  // Glass on asphalt: a shower of small bright pieces, some of which bounce.
  void tinkle(Wave &w, float at, float T, int n, float amp) {
    for (int i = 0; i < n; i++) {
      float t = at + T * powf(r.f(), 1.5f), f = r.r(2600, 8200), a = amp * r.r(.15f, 1) * expf(-(t - at) / T * 1.4f), gap = r.r(.03f, .09f);
      for (int b = 0; b < 3; b++, t += gap, gap *= .6f, a *= .45f) {
        mode(w, t, f, r.r(35, 90), a);
        mode(w, t, f * 1.63f, 120, a * .5f);
      }
    }
  }
  void clatter(Wave &w, float at, float amp, float p, int n = 6) {
    float gap = r.r(.10f, .17f), a = amp;
    for (int k = 0; k < n; k++) {
      ring(w, at, a * .55f, p * r.r(.94f, 1.07f), .35f);
      burst(w, at, 2300 * p, .8f, 220, a * .6f);
      mode(w, at, 160 * p, 60, a * .4f);
      at += gap;
      gap *= r.r(.66f, .85f);
      a *= .68f;
    }
  }
  // Noise through a low-pass that closes: smoke, rubble and air after a bang.
  void roar(Wave &w, float at, float f0, float f1, float close, float decay, float amp, float rough = 0) {
    Svf s;
    float b = 0, m = 1;
    size_t i0 = (size_t)(at * SR);
    for (size_t i = i0; i < w.size(); i++) {
      float t = (i - i0) / SR, e = expf(-t * decay);
      if (e < .001f) break;
      if ((i - i0) % 32 == 0) {
        s.set(f1 + (f0 - f1) * expf(-t * close), .7f);
        if (rough > 0) m += (r.r(1 - rough, 1 + rough) - m) * .06f;
      }
      b = b * .6f + nz() * .4f;
      w[i] += s.lp(b) * e * m * amp * std::min(1.f, t * 900);
    }
  }
  void sweep(Wave &w, float at, float d, float f0, float f1, float bend, float amp, float hiss = 0) {
    float ph = 0;
    size_t i0 = (size_t)(at * SR), n = (size_t)(d * SR);
    Svf s;
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n, f = f0 * powf(f1 / f0, powf(u, bend));
      ph += f / SR;
      if (i % 32 == 0) s.set(f, 6);
      w[i0 + i] += (osc(ph) + hiss * s.bp(nz())) * amp * smooth(0, .06f, u) * smooth(1, .7f, u);
    }
  }
  void whoosh(Wave &w, float at, float d, float f0, float f1, float amp) {
    Svf s;
    size_t i0 = (size_t)(at * SR), n = (size_t)(d * SR);
    for (size_t i = 0; i < n && i0 + i < w.size(); i++) {
      float u = (float)i / n;
      if (i % 32 == 0) s.set(lerp(f0, f1, sinf(PI * u)), 1);
      w[i0 + i] += s.bp(nz()) * powf(sinf(PI * u), 1.7f) * amp;
    }
  }
  void bell(Wave &w, float at, float f, float d, float a) {
    static const float q[] = {1, 2.01f, 2.98f, 4.2f, 5.43f}, g[] = {1, .5f, .36f, .22f, .12f};
    for (int i = 0; i < 5; i++) mode(w, at, f * q[i], d * (1 + i * .7f), a * g[i]);
  }
  void sing(Wave &w, float at, const char *s, float hz, float size, float amp, float rate = 1, float swing = 1) {
    Mouth m(r.next() & 0xffff);
    m.say(w, at, s, {hz, size, rate, .05f, swing}, amp);
  }

  std::vector<Wave> city(int kind) {
    std::vector<Wave> out;
    auto add = [&](Wave w, float pk) {
      level(w, pk);
      out.push_back(std::move(w));
    };
    switch (kind) {
      case SX_CRASH:
        for (int v = 0; v < 6; v++) {  // 0-1 fender benders, 2-3 proper crashes, 4-5 wrecks
          int z = v / 2;
          float a = z * .5f;
          Wave w = len(.8f + z * .55f);
          mode(w, 0, 58 - z * 5, 13 - z * 2, 1);
          mode(w, 0, 91, 19, .7f);
          burst(w, 0, 210, .6f, 24 - z * 4, .9f, .001f);
          burst(w, 0, 1500, .5f, 60 - z * 14, .8f, .0004f);
          crumple(w, .004f, .10f + .20f * z, 9 + z * 12, .8f, 1.05f - z * .08f + v % 2 * .07f);
          roar(w, .01f, 4200, 500, 9, 11 - z * 2.6f, .35f + a * .3f, .6f);
          drive(w, 1.5f + a);
          if (z) {
            tinkle(w, .06f, .35f + z * .2f, 14 + z * 14, .10f);
            clatter(w, .22f + .05f * (v % 2), .16f, 1.2f + v % 2 * .3f, 5 + z);
          }
          room(w, .13f + .05f * z);
          add(w, .95f);
        }
        break;
      case SX_THUD:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.42f);
          mode(w, 0, 72 + v * 7, 21, 1);
          mode(w, 0, 118 + v * 11, 30, .7f);
          mode(w, .002f, 236 + v * 23, 52, .35f);
          burst(w, 0, 420 + v * 60, .6f, 46, .8f, .001f);
          burst(w, 0, 1900, .7f, 150, .35f);
          drive(w, 1.4f);
          add(w, .9f);
        }
        break;
      case SX_GLASS:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.35f);
          burst(w, 0, 3600 + v * 500, .5f, 48, 1.3f, .0002f);
          burst(w, .006f, 7200, .8f, 30, .8f);
          mode(w, 0, 190, 40, .35f);
          tinkle(w, .002f, .20f, 40, .30f);
          tinkle(w, .12f, .95f, 60, .20f);
          room(w, .08f);
          add(w, .85f);
        }
        break;
      case SX_DEBRIS:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.5f);
          clatter(w, .02f, .5f, .8f + v * .22f, 7);
          clatter(w, .16f + v * .05f, .3f, 1.7f - v * .15f, 8);
          if (v & 1)
            tinkle(w, .05f, .9f, 26, .22f);
          else {
            float t = .3f, g = .12f;
            for (int k = 0; k < 9; k++) {
              burst(w, t, 900, .8f, 120, .3f * powf(.8f, (float)k));
              t += g;
              g *= .84f;
            }
          }
          add(w, .7f);
        }
        break;
      case SX_BOOM:
        for (int v = 0; v < 2; v++) {
          Wave w = len(4.2f);
          float ph = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR;
            ph += (30 + 74 * expf(-t * 7) + 160 * expf(-t * 60)) / SR;
            w[i] = osc(ph) * expf(-t * 1.9f) * 1.5f * std::min(1.f, t * 900);
          }
          burst(w, 0, 2600, .4f, 34, 2.6f, .0002f);
          roar(w, 0, 5200, 110, 3.4f - v * .5f, 1.35f, 2.6f, .5f);
          roar(w, .16f, 1500, 90, 1.8f, 1.1f, 1.2f, .8f);
          crumple(w, .01f, .5f, 26, .7f, .8f);
          drive(w, 1.9f);
          for (int k = 0; k < 4; k++) clatter(w, .7f + k * .38f + v * .1f, .13f, .8f + .3f * k, 6);
          tinkle(w, .5f, 2.2f, 70, .07f);
          room(w, .22f);
          add(w, 1);
        }
        break;
      case SX_SHOT:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.85f);
          burst(w, 0, 3300 + v * 260, .4f, 95, 2.4f, .0001f);
          burst(w, .0008f, 1100, .5f, 42, 1.7f, .0002f);
          sweep(w, 0, .09f, 230, 84, .5f, .75f);
          roar(w, .002f, 5200, 420, 16, 9, 1.0f);
          drive(w, 2.2f);
          mode(w, .055f, 2350, 120, .06f);
          burst(w, .056f, 4200, .9f, 260, .12f);
          mode(w, .46f + v * .06f, 5100, 40, .022f);
          mode(w, .55f + v * .05f, 5100, 48, .013f);
          add(w, .95f);
        }
        break;  // last: the empty case on the pavement
      case SX_SMG:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.42f);
          burst(w, 0, 3900 + v * 310, .4f, 130, 2.2f, .0001f);
          burst(w, .0006f, 1500, .6f, 66, 1.5f, .0002f);
          sweep(w, 0, .06f, 230, 88, .5f, 1.0f);
          roar(w, .002f, 4400, 600, 24, 17, .7f);
          drive(w, 2);
          mode(w, .034f, 1900, 150, .08f);
          add(w, .9f);
        }
        break;
      case SX_PUNCH:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.26f);
          burst(w, 0, 820 + v * 130, .6f, 92, 1.3f, .0006f);
          burst(w, .003f, 2400, .7f, 190, .6f, .0004f);
          mode(w, 0, 96 + v * 9, 36, 1);
          mode(w, .002f, 168, 48, .5f);
          drive(w, 1.7f);
          add(w, .9f);
        }
        break;
      case SX_SWING:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.24f);
          whoosh(w, 0, .22f, 330, 1500 + v * 260, 1);
          whoosh(w, .03f, .15f, 1500, 3800, .22f);
          add(w, .55f);
        }
        break;
      case SX_DOOR:
        for (int v = 0; v < 3; v++) {
          Wave w = len(.5f);
          burst(w, 0, 2700, .9f, 300, .7f, .0002f);
          mode(w, 0, 1480 + v * 90, 120, .18f);
          float a = .036f + v * .006f;
          mode(w, a, 83 + v * 6, 24, 1.1f);
          mode(w, a, 137, 32, .7f);
          mode(w, a, 262 + v * 14, 60, .3f);
          burst(w, a, 380, .6f, 42, .8f, .001f);
          burst(w, a + .008f, 1700, .8f, 170, .35f);
          mode(w, a + .03f, 410, 48, .12f);
          drive(w, 1.2f);
          add(w, .85f);
        }
        break;  // latch, then a heavy door on its rubber
      case SX_START:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.15f);
          Svf a, b;
          a.set(900, 1.2f);
          b.set(2300, 1.6f);
          float ph = 0, p2 = 0;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = smooth(0, .02f, t) * smooth(.60f, .52f, t), c = .5f + .5f * osc(t * (8.5f + v) + .2f), f = (168 - 26 * c) * (1 + .1f * t);
            ph += f / SR;
            p2 += f * 7.03f / SR;
            float s = tanhf(3 * osc(ph) + osc(ph * 2)) * .5f + .3f * osc(p2);
            w[i] = (a.bp(s + nz() * .5f) + .4f * b.bp(s + nz() * .3f)) * e * (.55f + .45f * c);
          }
          mode(w, 0, 1900, 160, .25f);
          mode(w, .005f, 120, 40, .5f);
          for (int k = 0; k < 7; k++) {
            float t = .53f + k * .052f - k * k * .0016f;
            mode(w, t, 74, 30, .7f);
            burst(w, t, 300, .7f, 60, .6f, .002f);
          }
          drive(w, 1.4f);
          add(w, .8f);
        }
        break;
      case SX_SHIFT:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.22f);
          mode(w, 0, 104 + v * 14, 44, 1);
          burst(w, 0, 1300, .8f, 160, .8f);
          burst(w, .034f, 2500, .9f, 240, .5f);
          mode(w, .034f, 420, 90, .4f);
          add(w, .7f);
        }
        break;
      case SX_BACKFIRE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.34f);
          for (int k = 0; k < 1 + v % 3; k++) {
            float a = k * (.052f + .012f * v), m = k ? .7f : 1;
            burst(w, a, 700 + v * 130, .5f, 70, 1.4f * m, .0003f);
            burst(w, a, 2600, .6f, 150, .7f * m, .0002f);
            mode(w, a, 105 + v * 9, 34, .9f * m);
          }
          drive(w, 2.1f);
          add(w, .8f);
        }
        break;
      case SX_CASH: {
        Wave w = len(1.2f);
        burst(w, 0, 1500, .7f, 120, .6f);
        mode(w, 0, 150, 40, .5f);
        clatter(w, .05f, .10f, 1.5f, 4);
        for (float a : {.13f, .21f}) {
          bell(w, a, 2093, 7, .5f);
          bell(w, a, 2637, 7, .35f);
        }
        room(w, .10f);
        add(w, .7f);
      } break;
      case SX_STAR: {
        Wave w = len(1.3f);
        burst(w, 0, 2100, .5f, 28, .5f, .002f);
        static const float n[] = {58.27f, 116.54f, 138.59f, 174.61f, 277.18f};
        Svf s;
        s.set(1500, .8f);
        std::vector<float> p(5, 0.f);
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, x = 0;
          for (int k = 0; k < 5; k++) {
            p[k] += n[k] / SR;
            p[k] -= floorf(p[k]);
            x += (p[k] - .5f) * (k ? .5f : 1);
          }
          w[i] += s.lp(tanhf(x)) * expf(-t * 3.1f) * std::min(1.f, t * 500);
        }
        sweep(w, .02f, .22f, 620, 1240, 1, .20f);
        sweep(w, .24f, .24f, 1240, 620, 1, .18f);
        room(w, .2f);
        add(w, .7f);
      } break;  // a low stab under one turn of a siren
      case SX_RICO:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.62f);
          burst(w, 0, 5200, .8f, 300, .8f, .0002f);
          mode(w, 0, 1700 + v * 330, 90, .4f);
          if (v < 3) {
            burst(w, .001f, 1300 + v * 350, .6f, 75, 1.2f, .0003f);
            mode(w, 0, 210 + v * 40, 60, .5f);
            for (int k = 0; k < 8; k++) burst(w, .03f + r.r(0, .3f), r.r(1800, 4500), .9f, 220, r.r(.04f, .16f));
            add(w, .6f);
            continue;
          }
          float f = 2300 + v * 420, ph = 0, d = .36f + v * .04f;
          Svf s;
          for (size_t i = 0; i < (size_t)(d * SR); i++) {
            float u = i / (d * SR), q = f * (1.25f - .72f * smooth(0, 1, u)) * (1 + .012f * osc(u * 9));
            ph += q / SR;
            if (i % 32 == 0) s.set(q, 9);
            w[i] += (osc(ph) * .35f + osc(ph * 1.51f) * .10f + s.bp(nz()) * .9f) * smooth(0, .05f, u) * powf(1 - u, 1.4f) * .7f;
          }
          add(w, .6f);
        }
        break;
      case SX_RELOAD: {
        Wave w = len(.8f);
        burst(w, 0, 2600, .8f, 200, .7f);
        mode(w, 0, 900, 110, .3f);
        burst(w, .24f, 1200, .7f, 120, .9f);
        mode(w, .24f, 210, 50, .6f);
        mode(w, .24f, 1450, 130, .3f);
        whoosh(w, .42f, .10f, 1800, 3200, .35f);
        burst(w, .53f, 3000, .8f, 190, 1);
        mode(w, .53f, 640, 90, .4f);
        mode(w, .53f, 2150, 120, .25f);
        add(w, .75f);
      } break;
      case SX_BELL: {
        Wave w = len(1.2f);
        for (float a : {0.f, .11f}) {
          bell(w, a, 2480, 5, .5f);
          burst(w, a, 5200, 1, 300, .15f);
        }
        add(w, .6f);
      } break;
      case SX_CLICK: {
        Wave w = len(.10f);
        burst(w, 0, 3100, .9f, 260, 1);
        mode(w, .001f, 1250, 170, .4f);
        burst(w, .022f, 2100, .9f, 300, .4f);
        add(w, .6f);
      } break;
      case SX_SCREAM:
        for (int v = 0; v < 8; v++) {
          bool hi = v >= 4;
          float h = hi ? 1.75f : 1, z = hi ? 1.18f : .97f, f = (270 + v % 4 * 24) * h;
          Wave w = len(1.35f);
          switch (v % 4) {
            case 0:
              voice(w, 0, .95f, f * 1.25f, f * .8f, {V_AE, V_A, V_A}, z, 1, .10f);
              break;
            case 1:
              voice(w, 0, .32f, f * .9f, f * 1.5f, {V_A, V_AE}, z, 1, .08f);
              voice(w, .26f, .72f, f * 1.55f, f * .7f, {V_AE, V_E, V_U}, z, 1, .08f);
              break;
            case 2:
              for (int k = 0; k < 3; k++) voice(w, k * .27f, .30f, f * (1.35f - .1f * k), f * (1.05f - .1f * k), {V_A, V_AE}, z, 1 - .15f * k, .10f);
              break;
            default:
              voice(w, 0, 1.1f, f * 1.1f, f * 1.35f, {V_I, V_I, V_E}, z, 1, .07f);
          }
          room(w, .16f);
          add(w, .8f);
        }
        break;  // "aaah!", "wa-hoo-ow!", "ah! ah! ah!", "eeee!"
      case SX_SHOUT: {
        out = make(SX_SHOUT);
        static const char *S[] = {"h'ei w'aC It", "y'ou, kUm'an", "lUk 'aut", "w'Uts rO:N wIT y'u", "m'uv It", "'ou mai g'aS"};
        std::vector<Wave> lo(out.begin(), out.begin() + 4), hi(out.begin() + 4, out.end());
        for (int g = 0; g < 2; g++)
          for (int k = 0; k < VOX - 4; k++) {
            Wave w = len(1.25f);
            sing(w, 0, S[k], (g ? 285 : 172) + r.r(-14, 14), g ? 1.17f : .99f, 1, 1.22f, 1.5f);
            room(w, .12f);
            level(w, .8f);
            (g ? hi : lo).push_back(std::move(w));
          }
        out = std::move(lo);
        for (auto &w : hi) out.push_back(std::move(w));
      } break;
      case SX_TAXI:
        for (int g = 0; g < 2; g++) {
          Wave w = len(.95f);
          sing(w, 0, "t'A:ksi:", g ? 330 : 205, g ? 1.17f : 1, 1, 1, 1.7f);
          room(w, .16f);
          add(w, .8f);
        }
        break;
      case SX_WHISTLE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.05f);
          auto fweet = [&](float at, float d, float a, float b, float c) {
            float ph = 0;
            Svf s;
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), f = lerp(lerp(a, b, smooth(0, .4f, u)), c, smooth(.55f, 1, u));
              ph += f / SR;
              if (i % 32 == 0) s.set(f, 5);
              w[(size_t)(at * SR) + i] += (osc(ph) + .16f * osc(ph * 2) + .5f * s.bp(nz())) * smooth(0, .06f, u) * smooth(1, .85f, u);
            }
          };
          fweet(0, .22f, 1900, 2750, 2650);
          fweet(.27f, .50f, 2100, 3050 + v * 200, 1950);
          room(w, .22f);
          add(w, .6f);
        }
        break;
      case SX_STEP:
        for (int v = 0; v < 6; v++) {
          Wave w = len(.13f);
          burst(w, 0, 1050 + v * 110, .7f, 150, .9f, .0007f);
          burst(w, .004f, 2700, .8f, 260, .35f);
          mode(w, 0, 112 + v * 8, 62, .5f);
          burst(w, .035f + v * .004f, 1700, .8f, 170, .38f, .004f);
          add(w, .7f);
        }
        break;  // heel, then the ball of the foot
      case SX_STEP_SOFT:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.20f);
          burst(w, 0, 420 + v * 50, .6f, 60, .8f, .006f);
          for (int k = 0; k < 9; k++) burst(w, r.r(0, .10f), r.r(1800, 4600), 1.2f, 260, r.r(.1f, .4f));
          mode(w, 0, 80, 50, .4f);
          add(w, .6f);
        }
        break;
      case SX_STEP_METAL:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.34f);
          burst(w, 0, 1600, .7f, 200, .6f);
          static const float f[] = {212, 347, 590, 1013, 1630};
          for (int k = 0; k < 5; k++) mode(w, 0, f[k] * (1 + v * .03f), 16 + k * 9, .34f / (1 + k * .3f));
          add(w, .65f);
        }
        break;
      case SX_STEP_WOOD:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.18f);
          burst(w, 0, 900, .7f, 170, .5f);
          mode(w, 0, 148 + v * 11, 42, .8f);
          mode(w, 0, 286 + v * 15, 66, .45f);
          mode(w, .001f, 540, 100, .2f);
          add(w, .7f);
        }
        break;
      case SX_STEP_WET:
        for (int v = 0; v < 5; v++) {
          Wave w = len(.30f);
          burst(w, 0, 1500, .5f, 60, .6f, .004f);
          burst(w, .02f, 4200, .7f, 34, .5f, .01f);
          for (int k = 0; k < 6; k++) drop(w, r.r(.03f, .2f), r.r(700, 2200), r.r(.08f, .2f));
          add(w, .65f);
        }
        break;
      case SX_STROKE:
        for (int v = 0; v < 4; v++) {
          Wave w = len(.95f);
          whoosh(w, 0, .75f, 380, 1100 + v * 160, .8f);
          whoosh(w, .12f, .5f, 1900, 3600, .24f);
          for (int k = 0; k < 16; k++) drop(w, r.r(.1f, .8f), r.r(330, 1300), r.r(.04f, .14f));
          add(w, .7f);
        }
        break;
      case SX_AIRBRAKE:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.1f);
          Svf a, b;
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = smooth(0, .012f, t) * expf(-t * 2.2f) * smooth(.80f + .15f * v, .74f + .15f * v, t);
            if (i % 32 == 0) {
              a.set(3900 - 1500 * sat(t * 1.4f), .7f);
              b.set(7600, .8f);
            }
            float x = nz();
            w[i] = (a.bp(x) + .6f * b.bp(x)) * e;
          }
          burst(w, 0, 900, .7f, 60, .5f);
          burst(w, .78f + .15f * v, 1400, .8f, 90, .35f);
          add(w, .7f);
        }
        break;
      case SX_GULL:
        for (int v = 0; v < 4; v++) {
          Wave w = len(1.9f);
          int n = 2 + v;
          float at = 0, f = 1020 + v * 60;
          for (int k = 0; k < n; k++) {
            float d = k == 0 ? .42f : .24f, ph = 0;
            Svf s;
            s.set(2600, 1.2f);
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), q = f * (.72f + .55f * smooth(0, .25f, u) - .42f * smooth(.35f, 1, u));
              ph += q / SR;
              float x = tanhf(2.4f * osc(ph) + 1.1f * osc(ph * 2 + .2f) + .5f * nz());
              w[(size_t)(at * SR) + i] += (s.bp(x) + .25f * x) * smooth(0, .08f, u) * smooth(1, .6f, u) * (1 - k * .10f);
            }
            at += d + .055f;
          }
          room(w, .14f);
          add(w, .5f);
        }
        break;
      case SX_PIGEON:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.6f);
          auto coo = [&](float at, float d, float f0, float f1, float roll) {
            float ph = 0;
            for (size_t i = 0; i < (size_t)(d * SR); i++) {
              float u = i / (d * SR), t = i / SR, m = 1 - roll * (.5f + .5f * osc(t * 21));
              ph += lerp(f0, f1, u) * (1 + .02f * osc(t * 21)) / SR;
              w[(size_t)(at * SR) + i] += (osc(ph) + .18f * osc(ph * 2) + .05f * nz()) * m * smooth(0, .15f, u) * smooth(1, .7f, u);
            }
          };
          float f = 330 + v * 26;
          coo(0, .20f, f, f * 1.1f, .2f);
          coo(.24f, .62f, f * 1.18f, f * 1.02f, .75f);
          coo(.94f, .34f, f * 1.06f, f * .86f, .4f);
          add(w, .5f);
        }
        break;
      case SX_BIRD:
        for (int v = 0; v < 6; v++) {
          Wave w = len(1.5f);
          float t = 0;
          int n = v < 3 ? 2 + r.i(4) : 5 + r.i(5);
          for (int k = 0; k < n; k++) {
            float d = v < 3 ? r.r(.05f, .09f) : r.r(.07f, .13f), a = r.r(3300, 5200), b = a * (v < 3 ? r.r(.68f, .85f) : r.r(.8f, 1.35f));
            if (t + d > 1.4f) break;
            sweep(w, t, d, a, b, .8f, r.r(.5f, 1));
            sweep(w, t, d, a * 2, b * 2, .8f, .08f);
            t += d + (v < 3 ? r.r(.06f, .16f) : r.r(.02f, .07f));
          }
          room(w, .12f);
          add(w, .5f);
        }
        break;  // sparrows, then a robin
      case SX_FERRY: {
        Wave w = len(4.6f);
        static const float f[] = {103.8f, 155.6f, 207.6f, 261.6f};
        Svf s;
        s.set(760, .8f);
        float p[4] = {};
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(0, .25f, t) * smooth(3.4f, 2.9f, t), x = 0;
          for (int k = 0; k < 4; k++) {
            p[k] += f[k] * (1 - .03f * expf(-t * 6)) / SR;
            x += tanhf(3 * osc(p[k])) * (k == 0 ? .8f : .4f);
          }
          w[i] = s.lp(x + .1f * nz()) * e;
        }
        for (int k = 0; k < 3; k++) room(w, .26f);
        add(w, .8f);
      } break;
      case SX_JACKHAMMER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(2.6f);
          float t = .02f;
          while (t < 2.35f) {
            mode(w, t, 126 + v * 12, 60, .8f);
            burst(w, t, 1250, .8f, 110, 1);
            ring(w, t, .16f, .9f + .1f * v, .25f);
            burst(w, t + .012f, 3300, .8f, 180, .3f);
            t += (1 / 17.f) * r.r(.95f, 1.05f);
          }
          drive(w, 1.4f);
          room(w, .14f);
          add(w, .8f);
        }
        break;
      case SX_HAMMER:
        for (int v = 0; v < 3; v++) {
          Wave w = len(1.8f);
          int n = 3 + v;
          for (int k = 0; k < n; k++) {
            float a = k * (.34f + .02f * v), g = r.r(.7f, 1);
            burst(w, a, 2400, .8f, 220, .8f * g);
            mode(w, a, 640 + v * 170 + k * 14, 26, .6f * g);
            mode(w, a, 1710 + v * 210, 34, .4f * g);
            mode(w, a, 170, 50, .4f * g);
          }
          room(w, .2f);
          add(w, .7f);
        }
        break;
      case SX_SAW: {
        Wave w = len(2.9f);
        Svf s;
        float a = 0, b = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, up = smooth(0, .5f, t) * smooth(2.8f, 2.1f, t), cut = smooth(.8f, .95f, t) * smooth(1.9f, 1.8f, t), f = 60 + 620 * up - 130 * cut;
          a += f / SR;
          b += f * 6.03f / SR;
          if (i % 32 == 0) s.set(1200 + 3000 * up, .8f);
          w[i] = ((a - floorf(a) - .5f) * .3f + .3f * osc(b) + s.bp(nz()) * (.15f + 1.1f * cut)) * up;
        }
        room(w, .15f);
        add(w, .6f);
      } break;
      case SX_THUNDER:
        for (int v = 0; v < 2; v++) {
          Wave w = len(6);
          for (int k = 0; k < 7; k++) roar(w, .05f + r.r(0, 1.9f), r.r(300, 900), 60, 1.6f, r.r(.9f, 1.8f), r.r(.5f, 1.2f), .7f);
          if (v) burst(w, 0, 1200, .5f, 9, .8f, .01f);
          drive(w, 1.3f);
          add(w, .8f);
        }
        break;
      case SX_BARK:
        for (int v = 0; v < 2; v++) {
          Wave w = len(.95f);
          for (int k = 0; k < 2 + v; k++) {
            float a = k * .29f;
            voice(w, a, .19f, 330 - v * 90, 190 - v * 40, {V_E, V_A, V_U}, 1.25f - v * .3f, 1, .30f);
            burst(w, a, 900, .6f, 50, .3f, .004f);
          }
          room(w, .15f);
          add(w, .7f);
        }
        break;
      case SX_PAGER: {
        Wave w = len(.95f);
        for (int k = 0; k < 6; k++)
          for (size_t i = 0; i < (size_t)(.075f * SR); i++)
            w[(size_t)((k * .105f + (k > 2 ? .16f : 0)) * SR) + i] +=
                tanhf(4 * osc(i * 2730 / SR)) * smooth(0, 60, (float)i) * smooth(.075f * SR, .07f * SR, (float)i);
        add(w, .4f);
      } break;
      case SX_SPRAY: {
        Wave w = len(1.9f);
        for (int k = 0; k < 3; k++) {
          Svf a;
          a.set(4200 + k * 500, .6f);
          size_t i0 = (size_t)(k * .56f * SR);
          for (size_t i = 0; i < (size_t)(.48f * SR); i++) {
            float t = i / SR;
            w[i0 + i] += a.bp(nz()) * smooth(0, .03f, t) * smooth(.48f, .40f, t) * (1 - .3f * osc(t * 1.1f));
          }
        }
        for (int k = 0; k < 5; k++) mode(w, 1.55f + k * .05f, 1300 + k * 90, 80, .2f);
        add(w, .6f);
      } break;
      case SX_BLOWER: {
        Wave w = len(2.2f);
        Svf s;
        float ph = 0;
        for (size_t i = 0; i < w.size(); i++) {
          float t = i / SR, e = smooth(0, .5f, t) * smooth(2.1f, 1.5f, t);
          ph += (90 + 120 * e) / SR;
          if (i % 32 == 0) s.set(500 + 900 * e, .7f);
          w[i] = (s.bp(nz()) + .2f * (ph - floorf(ph) - .5f)) * e;
        }
        add(w, .5f);
      } break;
      case SX_CHECKPOINT: {
        Wave w = len(.7f);
        bell(w, 0, 1174.7f, 9, .6f);
        bell(w, .09f, 1760, 7, .6f);
        add(w, .5f);
      } break;
      case SX_PASSED:
      case SX_FAILED:
        jingle(out, kind == SX_PASSED);
        break;
      case SX_BLOWOUT:
        for (int v = 0; v < 2; v++) {
          Wave w = len(1.1f);
          burst(w, 0, 900 + v * 150, .5f, 60, 1.6f, .0002f);
          burst(w, .001f, 3800, .5f, 34, .8f, .0003f);
          mode(w, 0, 96, 28, 1.1f);
          roar(w, .01f, 6800, 1500, 5, 7, .55f);
          float at = .16f, gap = .062f;
          for (int k = 0; k < 9; k++) {
            mode(w, at, 128 + r.r(-9, 9), 52, .42f * powf(.84f, (float)k));
            burst(w, at, 520, .7f, 80, .40f * powf(.84f, (float)k), .001f);
            at += gap;
            gap *= 1.07f;
          }
          drive(w, 1.5f);
          room(w, .14f);
          add(w, .9f);
        }
        break;  // the bang, the air, then rubber slapping round
      case SX_PHONE: {
        Wave w = len(1.9f);
        for (int k = 0; k < 26; k++) {
          const float t = .01f + k * .047f;
          for (int j = 0; j < 4; j++) {
            static const float f[] = {1, 2.41f, 3.93f, 5.2f}, a[] = {.5f, .34f, .2f, .1f};
            mode(w, t, (k & 1 ? 1420 : 1130) * f[j], 9 + j * 5, a[j] * r.r(.85f, 1));
          }
          burst(w, t, 3400, .9f, 260, .12f);
        }
        room(w, .12f);
        add(w, .6f);
      } break;  // a payphone: one clapper between two gongs
      case SX_CHATTER:
        for (int v = 0; v < 6; v++) {  // the radio in a patrol car: key click, somebody reading numbers through a tin can, squelch
          static const char *said[] = {"s'EnTRi f'OR, t'EnfO",  "'EIt'Ad'Am, k'opi", "n'AIntin, n'O, Et f'if",
                                       "D'EsEs k'Ar t'U s'iks", "r'OdZER, E'n r'ut", "O'l j'unIts, st'Anb'AI"};
          Wave w = len(2.6f);
          float e = Mouth(300 + v * 7).say(w, .12f, said[v], {v % 2 ? 205.f : 118.f, v % 2 ? 1.14f : .97f, 1.25f, .05f, .7f}, 1), m = 1e-6f;
          e = std::min(e, 2.3f);
          for (float q : w) m = std::max(m, fabsf(q));
          Svf a, b, c;
          a.set(620, .8f);
          b.set(1500, .9f);
          c.set(2500, .7f);
          float hold = 0;
          const size_t n0 = (size_t)(.05f * SR), n1 = (size_t)((e + .06f) * SR), n2 = (size_t)((e + .17f) * SR);
          for (size_t i = 0; i < w.size(); i++) {
            float x = tanhf(w[i] / m * 5) * .5f, h = nz();
            if (i % 5 == 0) hold = x;
            x = i > n0 && i < n1 ? hold + h * .06f : i >= n1 && i < n2 ? h * .5f : 0;
            a.bp(x);
            w[i] = c.lp(b.bp(x) * 1.2f + (x - a.s2) * .5f);
          }
          burst(w, .045f, 2000, .8f, 300, .5f);
          burst(w, e + .17f, 1700, .8f, 300, .4f);
          w.resize((size_t)((e + .25f) * SR));
          add(w, .6f);
        }
        break;
      case SX_SHUTTER: {
        Wave w = len(1.15f);
        float at = .02f;
        for (int k = 0; k < 22; k++) {
          float a = .5f + .3f * r.f();
          burst(w, at, 1500 + 60 * k + r.r(-200, 200), .8f, 120, a * .7f);
          mode(w, at, 310 + r.r(-30, 60), 60, a * .4f);
          mode(w, at, 870 + r.r(-90, 90), 75, a * .22f);
          at += .031f + .004f * r.f();
        }
        mode(w, at, 78, 20, 1.2f);
        burst(w, at, 700, .6f, 42, 1.1f, .001f);
        clatter(w, at + .02f, .22f, .8f, 3);
        Svf s;
        s.set(240, 1.2f);
        float ph = 0;
        for (size_t i = 0; i < (size_t)(at * SR); i++) {
          ph += 96 / SR;
          w[i] += s.bp(ph - floorf(ph) - .5f) * .35f;
        }
        room(w, .2f);
        add(w, .8f);
      } break;  // slats running down on a chain drive, then the bottom bar
    }
    return out;
  }
  // The end of a job, played by a small brass section: up and proud, or down and out. Original tunes.
  void jingle(std::vector<Wave> &out, bool won) {
    struct N {
      float t, d;
      int m[3];
    };
    static const N good[] = {{0, .16f, {57, 64, 69}},    {.24f, .10f, {57, 64, 69}},  {.36f, .24f, {60, 67, 72}},
                             {.72f, .24f, {62, 69, 74}}, {1.08f, .16f, {60, 67, 76}}, {1.32f, 1.7f, {62, 69, 78}}},
                   bad[] = {{0, .34f, {58, 61, 66}}, {.42f, .34f, {57, 60, 65}}, {.84f, .34f, {56, 59, 64}}, {1.26f, 1.7f, {55, 58, 61}}};
    Wave w = len(3.9f);
    const N *s = won ? good : bad;
    int n = won ? 6 : 4;
    for (int i = 0; i < n; i++)
      for (int k = 0; k < 3; k++)
        for (float d : {-.004f, .005f}) {
          Svf f;
          float p = r.f(), hz = noteHz(s[i].m[k]) * (1 + d);
          size_t i0 = (size_t)((s[i].t + r.r(0, .008f)) * SR), N_ = (size_t)((s[i].d + .12f) * SR);
          for (size_t j = 0; j < N_ && i0 + j < w.size(); j++) {
            float t = j / SR, e = smooth(0, .03f, t) * smooth(s[i].d + .12f, s[i].d, t);
            if (j % 32 == 0) f.set(500 + 2600 * e * (.5f + .5f * expf(-t * 3)), .9f);
            p += hz *
                 (1 - (won ? .02f : .015f) * expf(-t * 30) +
                  (s[i].d > 1 ? .006f * osc(t * 5.2f) * smooth(.3f, .8f, t) - (won ? 0 : .05f * smooth(.9f, 1.7f, t)) : 0)) /
                 SR;
            p -= floorf(p);
            w[i0 + j] += f.lp(p * 2 - 1) * e * .16f;
          }
        }
    for (int i = 0; i < n; i++) {
      mode(w, s[i].t, 62, 11, won ? .5f : .7f);
      burst(w, s[i].t, 1900, .6f, i == n - 1 ? 7 : 30, .28f, .001f);
    }
    drive(w, 1.2f);
    room(w, .18f);
    level(w, .75f);
    out.push_back(std::move(w));
  }
  static float noteHz(int m) { return 440 * powf(2, (m - 69) / 12.f); }
  std::vector<Wave> get(int kind) {
    std::vector<Wave> o = city(kind);
    return o.empty() ? make(kind) : o;
  }
};
// ---- engines -----------------------------------------------------------------
// An engine is a train of explosions blown down a pipe. Each cylinder fires at its own place in the two turns of the crank, a little stronger or weaker than
// its neighbours; the pulse is rounded by the valve (sharper with the throttle open), rings in the exhaust, and leaves through the silencer. Uneven firing
// gives a V8 its burble and a V-twin its limp.
struct MotorSpec {
  int cyl;
  float at[8];
  int bank;
  float uneven, idle, red;  // at: when each cylinder fires, 0..1 over two turns. bank: bit set = second exhaust pipe. uneven: how much the cylinders differ
  float pipe, back, shut, open, silOff, silOn;  // pipe: length in milliseconds there and back, and how much returns. shut, open: corner of the pulse in Hz off
                                                // and on the throttle. sil: corner of the silencer
  float body, bodyG, intake, intakeG, knock, knockF, whine, teeth, lope, rasp,
      gain;  // resonance of the box, roar of the air filter, rattle and its pitch, gear whine and its order, wandering idle, distortion
};
static const MotorSpec MOTOR[VK_N] = {
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .13f,
     720,   5400,
     7.4f,  .46f,
     170,   640,
     620,   1700,
     118,   .8f,
     260,   .34f,
     .05f,  1900,
     .010f, 9.2f,
     .010f, 1.1f,
     1.00f},  // cab: a tired six
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .06f,
     700,   5600,
     6.6f,  .40f,
     170,   700,
     640,   1900,
     132,   .6f,
     290,   .30f,
     .02f,  2100,
     .008f, 9.2f,
     .005f, 1.0f,
     .85f},
    {4, {0, .25f, .5f, .75f}, 0, .15f, 820, 6400, 5.2f, .50f, 230, 1100, 900, 2700, 176, .7f, 380, .50f, .05f, 2600, .014f, 11.3f, .008f, 1.5f, .92f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0x2A,  .12f,
     900,   8000,
     4.1f,  .56f,
     300,   2300,
     1300,  5600,
     205,   .6f,
     520,   .95f,
     .02f,  3000,
     .022f, 13.7f,
     .006f, 2.4f,
     .95f},  // sport: a flat six with a howl
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .24f,
     760,   6200,
     9.6f,  .62f,
     210,   1050,
     760,   2900,
     82,    1.2f,
     210,   .55f,
     .03f,  1700,
     .008f, 8.1f,
     .030f, 2.0f,
     1.18f},  // muscle: left and right pipes fire out of step
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .13f,
     650,   5400,
     8.2f,  .46f,
     160,   720,
     560,   1700,
     88,    1.0f,
     190,   .42f,
     .03f,  1700,
     .010f, 8.6f,
     .008f, 1.3f,
     .95f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .06f,
     620,   5600,
     8.0f,  .36f,
     140,   560,
     480,   1300,
     96,    .8f,
     210,   .25f,
     .01f,  1700,
     .006f, 8.6f,
     .004f, 1.0f,
     .72f},
    {8,     {0, .125f, .25f, .375f, .5f, .625f, .75f, .875f},
     0x96,  .15f,
     700,   6000,
     7.4f,  .52f,
     180,   960,
     680,   2300,
     104,   1.0f,
     240,   .50f,
     .03f,  1900,
     .012f, 9.2f,
     .010f, 1.6f,
     1.02f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .18f,
     720,   4800,
     7.8f,  .44f,
     180,   640,
     640,   1700,
     108,   .9f,
     240,   .36f,
     .22f,  1700,
     .016f, 9.9f,
     .012f, 1.2f,
     1.00f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .20f,
     620,   3400,
     11.5f, .50f,
     130,   520,
     420,   1300,
     66,    1.3f,
     150,   .38f,
     .85f,  1350,
     .024f, 14.1f,
     .010f, 1.5f,
     1.15f},
    {6,     {0, .1667f, .3333f, .5f, .6667f, .8333f},
     0,     .14f,
     580,   2700,
     13.5f, .48f,
     115,   430,
     360,   1050,
     58,    1.5f,
     130,   .34f,
     .60f,  1150,
     .030f, 17.3f,
     .008f, 1.4f,
     1.40f},
    {4,   {0, .25f, .5f, .75f}, 0, .17f, 1250, 11500, 3.1f, .60f, 420, 3400, 1500, 7800, 250, .4f, 640, 1.0f, .03f, 3600, .030f, 7.9f, .010f, 2.8f,
     .92f},  // sport bike
    {2,  {0, .4375f}, 0,   .20f, 820,  5600, 8.8f,  .66f,  240,   1250, 900,  3100,
     74, 1.2f,        180, .40f, .16f, 2300, .006f, 11.2f, .045f, 2.6f, 1.45f},  // chopper: potato, potato
    {2, {0, .5f}, 0, .05f, 1300, 8200, 2.7f, .70f, 520, 2300, 1700, 4600, 310, .5f, 540, .50f, .30f, 3100, .040f, 5.3f, .020f, 2.6f, 1.00f},
    {0, {}, 0, 0, 0, 1, 1, 0, 100, 100, 100, 100, 100, 0, 100, 0, 0, 100, 0, 1, 0, 1, 0}};
struct Motor {
  enum { CAP = 1024 };
  float ph = 0, carry[2] = {}, p1[2] = {}, p2[2] = {}, ret[2] = {}, line[2][CAP] = {}, tilt[8] = {}, env = 0, kn = 0, s1 = 0, s2 = 0, dc = 0, walk = 0, wob = 0;
  int w = 0, k = 0;
  Svf box, air, tap, shell;
  Hiss nz{4711};
  void reset(uint32_t seed) {
    *this = Motor();
    nz = Hiss(seed * 2654435761u | 1);
    Rng r(seed);
    for (float &t : tilt) t = r.r(-1, 1);
    ph = r.f();
  }
  // Adds n samples to o. r0..r1: revs per minute across the block, load: 0..1, g0..g1: loudness.
  void run(const MotorSpec &m, float *o, int n, float r0, float r1, float load, float g0, float g1, float dop) {
    if (!m.cyl) return;
    const float SR = 44100, inv = 1.f / n;
    const float rev = clampf((r1 - m.idle) / (m.red - m.idle), 0, 1.15f), calm = sat(1 - rev * 4);
    walk = walk * .996f + nz() * .05f;
    wob += n / SR * (r1 / 120) * .5f;
    float shake = 1 + (walk * .5f + .35f * osc(wob)) * m.lope * (.25f + .75f * calm);
    const float a = 1 - expf(-TAU * lerp(m.shut, m.open, load) * (.75f + .5f * rev) / SR),
                sil = 1 - expf(-TAU * lerp(m.silOff, m.silOn, load * (.55f + .45f * rev)) / SR), kd = 1 - .0009f * (m.knockF / 1000),
                push = (.30f + .70f * load) * 34;
    const int len_ = std::min(CAP - 2, std::max(8, (int)(m.pipe * .001f * SR))), len2 = std::min(CAP - 2, (int)(len_ * 1.13f));
    box.set(m.body, 1.6f);
    air.set(m.intake * (1 + .5f * rev), 1.5f);
    tap.set(m.knockF, 1.1f);
    shell.set(m.knockF * 2.3f, 1.4f);
    const float inG = m.intakeG * load * load * (.3f + .7f * rev) * 1.4f, bg = m.bodyG * .55f, wh = m.whine * (.25f + .75f * load) * sat(rev * 2.5f),
                rs = m.rasp, irs = 1 / (.4f + .6f * rs), two = m.bank ? 1.f : 0.f, breath = (.05f + .13f * load) * (.4f + rev),
                kg = m.knock * (.65f + .35f * calm + .3f * load);
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, d = (r0 + (r1 - r0) * u) * shake * dop / 120 / SR;
      float x[2] = {carry[0], carry[1]};
      carry[0] = carry[1] = 0;
      ph += d;
      while (k < m.cyl ? ph >= m.at[k] : ph >= 1) {
        if (k >= m.cyl) {
          ph -= 1;
          k = 0;
          continue;
        }
        float late = d > 0 ? sat((ph - m.at[k]) / d) : 0, amp = push * (1 + m.uneven * tilt[k] + (.05f + .10f * calm) * nz());
        int b = m.bank >> k & 1;
        x[b] += amp * late;
        carry[b] += amp * (1 - late);
        env += amp * .03f;
        kn = std::min(4.f, kn + (.55f + .6f * fabsf(nz())));
        k++;
      }
      float y = 0, raw = 0;
      for (int b = 0; b <= (int)two; b++) {
        p1[b] += (x[b] - p1[b]) * a;
        p2[b] += (p1[b] - p2[b]) * a;
        float back = line[b][(w - (b ? len2 : len_)) & (CAP - 1)];
        ret[b] += (back - ret[b]) * .30f;
        float q = p2[b] - m.back * ret[b];
        line[b][w] = q;
        y += q;
        raw += p2[b];
      }
      w = (w + 1) & (CAP - 1);
      float noise = nz();
      env *= .9955f;
      y += noise * env * breath;
      dc += (y - dc) * .0045f;
      y -= dc;
      y = tanhf(y * rs) * irs;
      s1 += (y - s1) * sil;
      s2 += (s1 - s2) * sil;
      float z = s2 + box.bp(y) * bg + air.bp(raw - dc) * inG;
      if (kg > 0) {
        kn *= kd;
        float q = noise * kn;
        z += (tap.bp(q) + .5f * shell.bp(q)) * kg * .16f;
      }
      if (wh > 0) z += (osc(ph * m.teeth * 2) + .4f * osc(ph * m.teeth * 3.02f)) * wh;
      o[i] += z * (g0 + (g1 - g0) * u) * m.gain;
    }
  }
};

// ---- horns, one chord per kind of vehicle: up to four reeds, brightness, and how quickly it speaks ----
struct HornSpec {
  float f[4];
  float cut, attack, level;
};
static const HornSpec HORN[VK_N] = {{{404, 511, 0, 0}, 2300, 90, .9f},       {{349, 440, 0, 0}, 2100, 90, .85f},  {{494, 0, 0, 0}, 2600, 110, .7f},
                                    {{440, 554, 659, 0}, 2600, 110, .85f},   {{311, 392, 0, 0}, 2300, 90, 1},     {{330, 415, 0, 0}, 2000, 90, .95f},
                                    {{294, 370, 440, 0}, 1900, 60, .9f},     {{392, 494, 0, 0}, 2400, 100, .95f}, {{370, 466, 0, 0}, 2000, 90, .85f},
                                    {{147, 185, 220, 294}, 1500, 16, 1.25f}, {{233, 294, 0, 0}, 1500, 30, 1.1f},  {{523, 0, 0, 0}, 3000, 130, .6f},
                                    {{415, 0, 0, 0}, 2200, 100, .8f},        {{622, 0, 0, 0}, 3400, 140, .5f},    {{2480, 0, 0, 0}, 9000, 400, 0}};

// What the audio thread is told about one vehicle, every frame.
struct RideIn {
  uint32_t key = 0;
  int kind = 0;
  bool own = false, engine = false;
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, pedal = 0, spray = 0, soft = 0, deck = 0;
  bool horn = false, beep = false;
  float gain = 0, pan = 0, dop = 1, dull = 0;
};  // key: which vehicle, 0 = none. soft: wheels on grass or earth, deck: on the steel of the bridge. dull: 0 clear .. 1 behind walls
// One vehicle as heard. Everything is smoothed here, since news arrives once a picture and the ear hears every step.
struct Ride {
  RideIn in;
  uint32_t key = 0;
  Motor motor;
  Svf t1, t2, wd, sk, sn, hf, sc[3], tw;
  Hiss nz{9};
  float rpm = 0, load = 0, speed = 0, slip = 0, scrape = 0, gain = 0, pan = 0, dop = 1, dull = 0, run = 0, hornE = 0, hornT = 0, boost = 0, whis = 0,
        sq[3] = {}, wob = 0, hp[4] = {}, beepT = 0, beepP = 0, tick = 0, tock = 0, seam = 0, chain = 0, lp1 = 0, lp2 = 0, popT = 0, wasLoad = 0, grain = 0,
        soft = 0, deck = 0, spray = 0, last = 0, held = 0;
  int pops = 0;
  bool stopped = true;
  struct Cue {
    int sfx;
    float vol, pitch;
  };  // one-shots it wants played: shifts, backfires, air brakes
  // Renders n samples into o (mono, before distance) and returns whether anything sounded.
  template <class F>
  bool run_(float *o, int n, F &&cue) {
    const float SR = 44100, dt = n / SR;
    if (in.key != key) {
      gain *= expf(-90 * dt);
      if (gain < .002f) {
        key = in.key;
        float p = in.pan;
        RideIn q = in;
        Hiss z = nz;
        *this = Ride();
        in = q;
        key = q.key;
        nz = z;
        pan = p;
        dop = q.dop;
        dull = q.dull;
        rpm = q.rpm;
        load = q.load;
        speed = q.speed;
        soft = q.soft;
        deck = q.deck;
        spray = q.spray;
        run = q.engine;
        stopped = q.speed < 1;
        motor.reset(q.key);
      }
    }
    if (!key) return false;
    auto e = [&](float &v, float t, float r) {
      float a = v;
      v += (t - v) * (1 - expf(-r * dt));
      return a;
    };
    const RideIn t = in.key == key ? in : RideIn{key, in.kind};
    const int kind = std::max(0, std::min((int)VK_N - 1, t.kind));
    const MotorSpec &m = MOTOR[kind];
    const bool two = VEH[kind].cls != VC_CAR, heavy = kind == VK_TRUCK || kind == VK_BUS;
    e(gain, in.key == key ? t.gain : 0, 14);
    e(dop, t.dop, 12);
    float r0 = e(rpm, t.engine ? std::max(t.rpm, m.idle * .92f) : 0, t.own ? 26 : 12), run0 = e(run, t.engine ? 1.f : 0.f, 9),
          h0 = e(hornE, t.horn ? 1.f : 0.f, t.horn ? HORN[kind].attack : 60);
    e(load, t.engine ? t.load : 0, t.own ? 22 : 7);
    e(speed, t.speed, 12);
    e(slip, t.slip, t.slip > slip ? 26 : 13);
    e(scrape, t.scrape, t.scrape > scrape ? 40 : 12);
    e(pan, t.pan, 14);
    e(dull, t.dull, 9);
    e(soft, t.soft, 9);
    e(deck, t.deck, 6);
    e(spray, t.spray, 3);
    if (gain < .0008f && t.gain < .0008f) return false;
    memset(o, 0, sizeof(float) * n);
    if (m.cyl && run > .002f)
      motor.run(m, o, n, std::max(200.f, r0), std::max(200.f, rpm), load, run0 * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))),
                run * .34f * (1 + 1.3f * (1 - sat(load * 1.3f))), dop);
    const float rev = m.cyl ? sat((rpm - m.idle) / (m.red - m.idle)) : 0;
    // lifting off at high revs: unburnt fuel goes bang in the pipe. Lorries sigh instead.
    if (t.engine && wasLoad > .72f && load < .5f && rev > .5f) {
      wasLoad = 0;
      if (kind == VK_MUSCLE || kind == VK_SPORT || kind == VK_SPORTBIKE || kind == VK_CHOPPER) {
        pops = 1 + (int)(3 * fabsf(nz()));
        popT = .07f;
      } else if (heavy)
        cue(Cue{SX_AIRBRAKE, .10f, 1.7f});
    } else if (load > .8f)
      wasLoad = load;
    if (pops > 0 && (popT -= dt) < 0) {
      pops--;
      popT = .06f + .16f * fabsf(nz());
      cue(Cue{SX_BACKFIRE, (.18f + .22f * fabsf(nz())) * (t.own ? 1.f : .8f), .9f + .3f * fabsf(nz())});
    }
    if (speed > 5)
      stopped = false;
    else if (!stopped && speed < .5f) {
      stopped = true;
      if (heavy) cue(Cue{SX_AIRBRAKE, .34f, kind == VK_BUS ? .92f : 1.08f});
    }
    // turbo
    if (heavy) {
      e(boost, load * smooth(.1f, .7f, rev), load > boost ? 1.6f : 4);
      const float f = (1400 + 5200 * boost) * dop;
      tw.set(f, 7);
      if (boost > .02f)
        for (int i = 0; i < n; i++) {
          whis += f / SR;
          whis -= floorf(whis);
          o[i] += (osc(whis) * .020f + tw.bp(nz()) * .05f) * boost;
        }
    }
    // tyres on the road, water thrown up by them, air around the body
    const float sp = speed * dop, tr = powf(sat(speed / 38), 1.25f) * (heavy ? 1.5f : two ? .6f : 1), wn = powf(sat(speed / 50), 2) * (two ? 1.7f : 1);
    if (tr > .0005f) {
      t1.set((heavy ? 260 : 420) + sp * 9 - soft * 160, .9f);
      t2.set(1300 + sp * 34 - soft * 700, .7f);
      wd.set(500 + sp * 22, .5f);
      const float a = tr * (.46f + soft * .5f), b = tr * (.20f + .55f * spray + soft * .12f), c = wn * .20f, dk = deck * tr * .20f, dp = 38.f + speed * 7.1f;
      for (int i = 0; i < n; i++) {
        float x = nz(), y = nz();
        chain += dp / SR;
        chain -= floorf(chain);
        o[i] += t1.bp(x) * a + t2.bp(y) * b + wd.bp(x) * c + (osc(chain) + .6f * osc(chain * 2) + .3f * osc(chain * 5)) * dk * (.8f + .2f * y);
      }
    }
    // tyres sliding: three notes that fight each other. In the wet they only hiss.
    if (slip > .004f) {
      const float dry = (1 - .8f * spray) * (1 - soft),
                  base = (heavy                ? 470
                          : two                ? 930
                          : kind == VK_COMPACT ? 860
                                               : 730) *
                         (.92f + .16f * slip) * dop,
                  lv = slip * (.4f + .6f * sat(speed / 9 + .3f));
      wob = wob * .97f + nz() * .12f;
      sk.set(base * 1.75f, .8f);
      sn.set(2100 + 900 * slip - 900 * soft, .6f);
      for (int i = 0; i < n; i++) {
        float x = nz(), f = base * (1 + .035f * wob + .004f * x) / SR;
        sq[0] += f;
        sq[1] += f * 1.062f;
        sq[2] += f * 1.51f;
        for (float &q : sq) q -= floorf(q);
        float s = tanhf(2.2f * (osc(sq[0]) + .8f * osc(sq[1]) + .45f * osc(sq[2])));
        o[i] += (sk.bp(s + .4f * x) * .30f * dry + s * .05f * dry + sn.bp(x) * (.16f + .22f * spray + .3f * soft)) * lv;
      }
    }
    if (scrape > .004f) {
      sc[0].set(560, 3);
      sc[1].set(1480 + 500 * scrape, 4);
      sc[2].set(3350, 3);
      for (int i = 0; i < n; i++) {
        float x = nz();
        if (nz() > .985f) grain = nz() * 2.4f;
        grain *= .90f;
        float y = x * .45f + grain;
        o[i] += (sc[0].bp(y) * .8f + sc[1].bp(y) * .75f + sc[2].bp(x * .5f + grain) * .4f) * scrape * .62f;
      }
    }
    // seams between the plates of the bridge go by under both axles
    if (deck > .5f && speed > 3) {
      seam += speed * dt;
      float wb = VEH[kind].axF - VEH[kind].axR;
      if (last < 15 && seam >= 15) cue(Cue{SX_JOINT, .10f + .012f * speed, .55f});
      if (seam >= 15 + wb) {
        cue(Cue{SX_JOINT, .09f + .011f * speed, .52f});
        seam -= 15;
      }
      last = seam;
    }
    if (hornE > .001f || h0 > .001f) {  // a cab always taps twice before it leans on it
      const HornSpec &q = HORN[kind];
      if (hornT == 0)
        for (float &p : hp) p = 0;
      hornT += dt;
      float tap = kind == VK_CAB ? smooth(.13f, .11f, hornT) + smooth(.20f, .22f, hornT) : 1;
      hf.set(q.cut * dop, .8f);
      int c = 0;
      for (float f : q.f) c += f > 0;
      for (int i = 0; i < n; i++) {
        float x = 0, u = (float)i / n, ev = (h0 + (hornE - h0) * u) * tap;
        for (int k = 0; k < c; k++) {
          hp[k] += q.f[k] * dop * (1 - .04f * (1 - ev)) / SR;
          hp[k] -= floorf(hp[k]);
          x += tanhf(2.7f * osc(hp[k]) + 1.1f * osc(hp[k] * 2 + .13f));
        }
        o[i] += (hf.lp(x) + .10f * x) * ev * q.level * .16f / sqrtf((float)c);
      }
    } else
      hornT = 0;
    if (t.beep && kind >= VK_VAN && kind <= VK_BUS) {
      beepT += dt;
      if (beepT > 1) beepT -= 1;
      float on = beepT < .5f ? .10f : 0;
      for (int i = 0; i < n; i++) {
        held += (on - held) * .004f;
        beepP += 1080 * dop / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    } else if (held > 1e-5f)
      for (int i = 0; i < n; i++) {
        held *= .995f;
        beepP += 1080 / SR;
        beepP -= floorf(beepP);
        o[i] += tanhf(2.5f * osc(beepP)) * held;
      }
    if (kind == VK_BMX && speed > .4f) {
      float hz = t.pedal > .1f ? 5 + speed * 3.3f : speed * 17;
      tick += hz * dt;
      if (tick > 1) {
        tick -= floorf(tick);
        tock = 1;
      }
      float a = t.pedal > .1f ? .45f : .90f;
      hf.set(t.pedal > .1f ? 2400 : 4300, 3);
      sk.set(1500, 4);
      for (int i = 0; i < n; i++) {
        tock *= t.pedal > .1f ? .985f : .93f;
        float x = nz() * tock;
        o[i] += (hf.bp(x) + .5f * sk.bp(x)) * a;
      }
    }  // freewheel ticking, or the chain taking the strain
    return true;
  }
};

// ---- sirens ------------------------------------------------------------------
struct SirenIn {
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0;
  bool near = false;
};  // near: the driver is close to somebody and switches from the slow wail to the yelp
struct Siren {
  SirenIn in;
  uint32_t key = 0;
  float gain = 0, pan = 0, dop = 1, dull = 0, t = 0, ph = 0, mixN = 0, hold = 0, blip = 0, lp1 = 0;
  Svf a, b;
  bool yelp = false;
  Hiss nz{77};
  bool run(float *o, int n) {
    const float SR = 44100, dt = n / SR;
    auto e = [&](float &v, float g, float r) { v += (g - v) * (1 - expf(-r * dt)); };
    float g0 = gain;
    if (in.key != key) {
      e(gain, 0, 40);
      if (gain < .002f) {
        key = in.key;
        gain = 0;
        pan = in.pan;
        dop = in.dop;
        dull = in.dull;
        t = (key % 17) * .31f;
      }
    } else
      e(gain, in.key ? in.gain : 0, 6);
    if (!key || (gain < .0004f && in.gain < .0004f)) return false;
    e(pan, in.pan, 10);
    e(dop, in.dop, 12);
    e(dull, in.dull, 8);
    hold -= dt;
    if (in.near != yelp && hold < 0) {
      yelp = in.near;
      hold = 2.6f;
      t = 0;
    }
    blip -= dt;
    if (blip < -14 - (int)(key % 9)) blip = .34f;
    a.set(1250 * dop, .7f);
    b.set(2700 * dop, 1.1f);
    for (int i = 0; i < n; i++) {
      float u = (float)i / n;
      t += 1 / SR;
      float per = yelp ? .34f : 4.8f, x = t / per;
      x -= floorf(x);
      float s = yelp ? (x < .55f ? smooth(0, .55f, x) : 1 - smooth(.55f, 1, x)) : (x < .38f ? smooth(-.1f, .38f, x) : 1 - smooth(.38f, 1.05f, x)),
            f = (blip > 0 ? 390 : 620 + 860 * s) * dop;
      ph += f / SR;
      ph -= floorf(ph);
      float w = tanhf(3.2f * osc(ph) + (blip > 0 ? 2.f : .8f) * osc(ph * 2 + .1f));
      o[i] = (a.bp(w) * .9f + b.bp(w) * .35f + w * .12f) * (g0 + (gain - g0) * u);
    }
    return true;
  }
};
// ---- the studio --------------------------------------------------------------
// Instruments, effects and a mixing desk for the radio stations. It runs on the radio's own thread and is asked for one bar at a time: players put notes on six
// tracks, the desk treats and mixes them, and whatever still rings carries over into the next bar.
static float saw(float &p, float inc) {  // saw wave whose corner is rounded off, so high notes stay clean
  p += inc;
  if (p >= 1) p -= 1;
  float y = 2 * p - 1;
  if (p < inc) {
    float t = p / inc;
    y -= t + t - t * t - 1;
  } else if (p > 1 - inc) {
    float t = (p - 1) / inc;
    y -= t * t + t + t + 1;
  }
  return y;
}
static float hzOf(float midi) { return 440 * powf(2, (midi - 69) / 12); }
struct Verb {  // eight crossing delay lines
  float line[8][4096] = {}, lp[8] = {};
  int at = 0;
  float len = 1, keep = .8f, damp = .4f;
  void set(float size, float k, float d) {
    len = size;
    keep = k;
    damp = d;
  }
  void run(float in, float &l, float &r) {
    static const int D[8] = {1123, 1327, 1559, 1801, 2053, 2311, 2617, 2903};
    float y[8], s = 0;
    for (int i = 0; i < 8; i++) {
      y[i] = line[i][(at - (int)(D[i] * len)) & 4095];
      lp[i] += (y[i] - lp[i]) * (1 - damp);
      s += lp[i];
    }
    s *= .25f;
    for (int i = 0; i < 8; i++) line[i][at] = (lp[i] - s) * keep + in * (i & 1 ? .35f : -.35f) + 1e-18f;
    at = (at + 1) & 4095;
    l += (y[0] + y[2] - y[5] + y[7]) * .5f;
    r += (y[1] - y[3] + y[4] + y[6]) * .5f;
  }
};
struct Tap {
  std::vector<float> b;
  int at = 0;
  Tap() : b(65536, 0.f) {}
  float get(float d) const {
    float p = at - d;
    int i = (int)floorf(p);
    float f = p - i;
    return b[i & 65535] + (b[(i + 1) & 65535] - b[i & 65535]) * f;
  }
  void put(float x) {
    b[at & 65535] = x;
    at++;
    if (at >= 65536 * 16) at -= 65536 * 16;
  }
};
struct Amp {  // a hot valve amplifier and its loudspeaker
  Svf hp, c1, c2, pk, dip;
  float last = 0, dc = 0;
  bool on = false;
  float run(float x, float g) {
    if (!on) {
      on = true;
      hp.set(110, .7f);
      c1.set(3500, .7f);
      c2.set(4400, .8f);
      pk.set(2100, 1.1f);
      dip.set(430, .9f);
    }
    x = hp.hp(x) * g;
    float y = 0;
    for (int k = 0; k < 2; k++) {
      float q = k ? x : (x + last) * .5f;
      q = tanhf(q + .18f) - .178f;
      y += tanhf(q * 3.2f);
    }
    last = x;
    y *= .5f;
    dc += (y - dc) * .002f;
    y -= dc;
    y = c2.lp(c1.lp(y));
    return y + pk.bp(y) * .25f - dip.bp(y) * .35f;
  }
};
enum Drum {
  D_KICK,
  D_SNARE,
  D_GHOST,
  D_HAT,
  D_OPEN,
  D_RIDE,
  D_CRASH,
  D_TOM1,
  D_TOM2,
  D_TOM3,
  D_CLAP,
  D_RIM,
  D_SHAKER,
  D_TAMB,
  D_CONGA,
  D_TUMBA,
  D_SLAP,
  D_MUTE,
  D_BELL,
  D_BELL2,
  D_CLAVE,
  D_GUIRO,
  D_TIMB1,
  D_TIMB2,
  D_SHELL,
  D_TAP,
  D_SWISH,
  DRUMS
};
enum Track { TR_DRUM, TR_BASS, TR_KEYS, TR_GTR, TR_LEAD, TR_VOX, TRACKS };
enum Kitty { KIT_FUNK, KIT_CLUB, KIT_ROCK, KIT_LATIN, KIT_JAZZ, KIT_DEM };

struct Studio {
  static constexpr float SR = 44100;
  enum { CAP = 44100 * 9 };
  std::vector<float> L[TRACKS], R[TRACKS];
  Hiss nz{5};
  Rng r{1};
  Wave kit[DRUMS];
  Mouth mouth{3};
  float S = .1f, sw = 0;
  int kitNow = -1, hot = CAP;  // S: length of a sixteenth, sw: how late the off-beats come. hot: how much of the tracks may hold sound
  Verb verb;
  Tap echoL, echoR, cho;
  Amp ampL, ampR;
  Svf f1, f2, f3, f4, f5, f6;
  float duck = 1, lfo = 0, agc = 1, rms = .1f, lim = 1, ap[2][4] = {};
  Svf tilt[4];
  Studio() {
    for (auto &v : L) v.assign(CAP, 0.f);
    for (auto &v : R) v.assign(CAP, 0.f);
  }
  void wipe() {
    for (int k = 0; k < TRACKS; k++) {
      std::fill(L[k].begin(), L[k].end(), 0.f);
      std::fill(R[k].begin(), R[k].end(), 0.f);
    }
    verb = Verb();
    echoL = Tap();
    echoR = Tap();
    cho = Tap();
    ampL = Amp();
    ampR = Amp();
    duck = 1;
    agc = 1;
    rms = .1f;
    lim = 1;
  }
  void shift(int n) {
    for (int k = 0; k < TRACKS; k++)
      for (auto *v : {&L[k], &R[k]}) {
        memmove(v->data(), v->data() + n, (CAP - n) * sizeof(float));
        std::fill(v->end() - n, v->end(), 0.f);
      }
  }
  float T(float step) const {
    int s = (int)floorf(step);
    return (step + ((s & 1) ? sw : 0)) * S;
  }  // when a sixteenth falls, in seconds from the start of the bar
  struct Out {
    float *l, *r;
    int n;
    float a, b;
  };
  Out out(int tr, float t, float dur, float v, float pan) {
    int i = std::max(0, std::min(CAP - 1, (int)(t * SR))), n = std::max(0, std::min(CAP - i, (int)(dur * SR)));
    float p = (pan + 1) * PI / 4;
    return {&L[tr][i], &R[tr][i], n, v * cosf(p) * 1.4142f, v * sinf(p) * 1.4142f};
  }

  // ---- drums ----
  void metal(Wave &w, float f, float d, float hp, float mixN) {
    static const float q[] = {2.0f, 3.0f, 4.16f, 5.43f, 6.79f, 8.21f};
    Svf a, b;
    a.set(hp, .7f);
    b.set(hp * 1.1f, .7f);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, m = 0;
      for (float k : q) m += osc(t * f * k) > 0 ? 1.f : -1.f;
      w[i] += b.hp(a.hp(m * .17f * (1 - mixN) + nz() * mixN)) * expf(-t * d) * std::min(1.f, t * 2500);
    }
  }
  void skin(Wave &w, float f, float bend, float d, float a, float bd = 40) {
    float ph = 0;
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR;
      ph += f * (1 + bend * expf(-t * bd)) / SR;
      w[i] += osc(ph) * expf(-t * d) * a * std::min(1.f, t * 1500);
    }
  }
  void fizz(Wave &w, float f, float q, float d, float a, float att = 3000, bool hp = false) {
    Svf s;
    s.set(f, q);
    for (size_t i = 0; i < w.size(); i++) {
      float t = i / SR, x = nz();
      w[i] += (hp ? s.hp(x) : s.bp(x)) * expf(-t * d) * a * std::min(1.f, t * att);
    }
  }
  void drums(int style) {
    if (kitNow == style) return;
    kitNow = style;
    nz = Hiss(900 + style);
    static const float LEN[DRUMS] = {.45f, .42f, .2f,  .10f, .45f, 1.3f, 2.4f, .5f,  .55f, .65f, .35f, .14f, .13f, .22f,
                                     .38f, .45f, .22f, .16f, .30f, .24f, .12f, .42f, .4f,  .4f,  .11f, .22f, .5f};
    const bool club = style == KIT_CLUB || style == KIT_DEM, rock = style == KIT_ROCK, jazz = style == KIT_JAZZ;
    for (int k = 0; k < DRUMS; k++) {
      Wave w((size_t)(LEN[k] * SR), 0.f);
      switch (k) {
        case D_KICK:
          skin(w, club ? 48 : jazz ? 66 : rock ? 58 : 55, club ? 3.4f : 1.8f, club ? 7.5f : jazz ? 13 : rock ? 11 : 13, 1, club ? 48 : 42);
          fizz(w, rock ? 3300 : club ? 2600 : 1900, .7f, 210, rock ? 1.1f : jazz ? .15f : .6f);
          if (!club) skin(w, 118, .4f, 26, .35f);
          for (float &x : w) x = tanhf(x * (jazz ? 1.2f : 2));
          break;
        case D_SNARE:
        case D_GHOST: {
          bool g = k == D_GHOST;
          skin(w, rock ? 188 : club ? 210 : 197, .6f, g ? 40 : 24, .7f, 90);
          skin(w, 331, .3f, 36, .35f);
          fizz(w, rock ? 2300 : 2700, .5f, g ? 38 : rock ? 15 : 19, 1.0f);
          fizz(w, 5200, .6f, g ? 50 : 24, .7f, 3000, true);
          fizz(w, 950, .7f, 30, .35f);
          for (float &x : w) x = tanhf(x * (g ? 1 : 1.7f));
        } break;
        case D_HAT:
          metal(w, 540, rock ? 48 : 70, 7600, .55f);
          break;
        case D_OPEN:
          metal(w, 540, rock ? 7 : 11, 7000, .55f);
          break;
        case D_RIDE:
          metal(w, 410, 3.4f, 5200, .22f);
          skin(w, 3150, 0, 9, .16f);
          skin(w, 4720, 0, 12, .10f);
          fizz(w, 6900, 1, 90, .5f);
          break;
        case D_CRASH:
          metal(w, 460, 2.0f, 4300, .72f);
          break;
        case D_TOM1:
          skin(w, 176, .5f, 9, 1, 26);
          fizz(w, 1600, .7f, 90, .4f);
          break;
        case D_TOM2:
          skin(w, 128, .5f, 8, 1, 24);
          fizz(w, 1400, .7f, 90, .4f);
          break;
        case D_TOM3:
          skin(w, 88, .5f, 7, 1, 22);
          fizz(w, 1100, .7f, 80, .4f);
          break;
        case D_CLAP: {
          Svf s, h;
          s.set(1350, 1.1f);
          h.set(2700, .8f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = expf(-t * 17) * .35f;
            for (float d : {0.f, .011f, .023f})
              if (t >= d) e += expf(-(t - d) * 190) * .8f;
            float x = nz();
            w[i] = (s.bp(x) * 1.6f + h.bp(x) * .7f) * e;
          }
        } break;
        case D_RIM:
          skin(w, 1690, 0, 90, .7f);
          skin(w, 540, .1f, 60, .5f);
          fizz(w, 3300, .8f, 300, .6f);
          break;
        case D_SHAKER:
          fizz(w, 6500, 1.1f, 34, 1, 55);
          break;
        case D_TAMB:
          metal(w, 890, 24, 7800, .4f);
          fizz(w, 9000, 1, 30, .4f, 200);
          break;
        case D_CONGA:
          skin(w, 221, .10f, 12, 1);
          skin(w, 548, 0, 30, .22f);
          fizz(w, 1300, .8f, 130, .3f);
          break;
        case D_TUMBA:
          skin(w, 158, .10f, 10, 1);
          skin(w, 402, 0, 26, .22f);
          fizz(w, 1000, .8f, 120, .25f);
          break;
        case D_SLAP:
          skin(w, 262, .15f, 34, .6f);
          fizz(w, 2300, .8f, 80, 1.2f);
          skin(w, 910, 0, 60, .4f);
          break;
        case D_MUTE:
          skin(w, 205, .12f, 60, .8f);
          fizz(w, 900, .8f, 140, .5f);
          break;
        case D_BELL:
        case D_BELL2: {
          float f = k == D_BELL ? 545 : 738;
          Svf s;
          s.set(f * 3, .7f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, e = expf(-t * 15) * .6f + expf(-t * 70);
            w[i] = (tanhf(3 * osc(t * f)) + tanhf(3 * osc(t * f * 1.483f))) * .3f * e;
            w[i] += s.bp(w[i]);
          }
        } break;
        case D_CLAVE:
          skin(w, 2480, 0, 44, 1);
          skin(w, 5010, 0, 80, .15f);
          break;
        case D_GUIRO: {
          Svf s;
          s.set(3700, 1.4f);
          for (size_t i = 0; i < w.size(); i++) {
            float t = i / SR, u = t / .36f, rate = 46 + 60 * u, g = t * rate;
            g -= floorf(g);
            w[i] = s.bp(nz()) * expf(-g * 5) * sinf(PI * std::min(1.f, u)) * (.5f + u);
          }
        } break;
        case D_TIMB1:
          skin(w, 392, .08f, 13, .8f);
          skin(w, 951, 0, 18, .5f);
          fizz(w, 3200, .8f, 60, .5f);
          break;
        case D_TIMB2:
          skin(w, 294, .08f, 12, .8f);
          skin(w, 716, 0, 17, .5f);
          fizz(w, 2600, .8f, 60, .5f);
          break;
        case D_SHELL:
          skin(w, 1230, 0, 75, .5f);
          skin(w, 2270, 0, 95, .4f);
          fizz(w, 4200, 1, 200, .5f);
          break;
        case D_TAP:
          fizz(w, 2600, .5f, 40, .8f, 700);
          skin(w, 205, .1f, 45, .25f);
          break;
        case D_SWISH: {
          Svf s;
          for (size_t i = 0; i < w.size(); i++) {
            float u = i / (float)w.size();
            if (i % 32 == 0) s.set(2300 + 1900 * sinf(PI * u), .6f);
            w[i] = s.bp(nz()) * powf(sinf(PI * u), 1.4f);
          }
        } break;
      }
      float m = 1e-6f;
      for (float x : w) m = std::max(m, fabsf(x));
      for (float &x : w) x /= m;
      size_t f = std::min<size_t>(w.size() / 4, 700);
      for (size_t i = 0; i < f; i++) w[w.size() - 1 - i] *= (float)i / f;
      kit[k] = std::move(w);
    }
  }
  void hit(int d, float t, float v, float pan = 0, float pitch = 1, float cut = 9) {
    const Wave &w = kit[d];
    Out o = out(TR_DRUM, t, std::min(cut, w.size() / SR / pitch), v, pan);
    float p = 0;
    for (int i = 0; i < o.n; i++, p += pitch) {
      int k = (int)p;
      if (k + 1 >= (int)w.size()) break;
      float x = w[k] + (w[k + 1] - w[k]) * (p - k), e = std::min(1.f, (o.n - i) / 120.f);
      o.l[i] += x * o.a * e;
      o.r[i] += x * o.b * e;
    }
  }
  // A line of sixteenths: x hit, X accent, g ghost, o the open version, any other character rests.
  void line(const char *s, int d, float v, float pan = 0, int open = -1, int from = 0, float human = .004f) {
    for (int i = 0; s[i]; i++)
      if (strchr("xXgo", s[i]))
        hit(s[i] == 'o' && open >= 0 ? open : d, T((float)(i + from)) + .004f + r.r(-human, human),
            v *
                (s[i] == 'X'   ? 1.25f
                 : s[i] == 'g' ? .28f
                               : 1) *
                r.r(.88f, 1.06f),
            pan, r.r(.985f, 1.015f));
  }

  // ---- strings ----
  // A plucked string: a burst of noise runs round a delay line and loses its edge on every lap. T60: seconds to fade, bright 0..1, pos: where it is picked.
  template <class F>
  void string_(float t, float dur, float m, float v, float T60, float bright, float pos, F &&sink) {
    float f = hzOf(m), damp_ = .5f * (1 - .85f * bright), P = SR / f - damp_, g = powf(10, -3 * P / SR / T60);
    int N = (int)P;
    float fr = P - N;
    float buf[2048] = {};
    if (N < 4 || N > 2000) return;
    float lp = 0, k = .15f + .8f * bright * (.5f + .5f * v), pr = 0;
    std::vector<float> e(N + 1);
    for (float &x : e) {
      lp += (nz() - lp) * k;
      x = lp;
    }
    int d = std::max(1, (int)(N * pos));
    for (int i = 0; i <= N; i++) buf[i] = (e[i] - (i >= d ? e[i - d] : 0) * .8f) * v / sqrtf(k);
    int w = N + 1, n = (int)(dur * SR), rel = 900;
    int i0 = std::max(0, (int)(t * SR));
    for (int i = 0; i < n + rel && i0 + i < CAP; i++) {
      float a = buf[(w - N) & 2047], b = buf[(w - N - 1) & 2047], x = a + (b - a) * fr, y = (x * (1 - damp_) + pr * damp_) * (i < n ? g : g * .985f);
      pr = x;
      buf[w & 2047] = y;
      w++;
      sink(i0 + i, y * (i < n ? 1 : (float)(n + rel - i) / rel) * std::min(1.f, i / 24.f));
    }
  }
  void guitar(float t, float dur, float m, float v, float pan, float bright = .75f, float T60 = 1.6f) {
    float p = (pan + 1) * PI / 4, a = cosf(p) * 1.41f, b = sinf(p) * 1.41f;
    string_(t, dur, m, v, T60, bright, .17f, [&](int i, float x) {
      L[TR_GTR][i] += x * a;
      R[TR_GTR][i] += x * b;
    });
  }
  void strum(float t, float dur, std::initializer_list<float> ms, float v, float pan, float bright, float T60, bool up = false, float gap = .006f) {
    int n = (int)ms.size(), k = 0;
    for (float m : ms) {
      guitar(t + (up ? n - 1 - k : k) * gap, dur, m, v * r.r(.85f, 1.05f), pan, bright, T60);
      k++;
    }
  }
  // Fifths into both amplifiers, played twice for width. mute: the heel of the hand on the strings.
  void power(float t, float dur, float root, float v, bool mute = false, bool third = false) {
    for (int side = 0; side < 2; side++) {
      float tt = t + (side ? r.r(.002f, .010f) : 0), det = side ? .05f : -.04f;
      std::vector<float> &b = side ? R[TR_GTR] : L[TR_GTR];
      for (float iv : {0.f, 7.f, 12.f, 16.f}) {
        if (iv == 16 && !third) continue;
        string_(tt + iv * .0003f, dur, root + iv + det, v * (iv == 0 ? 1 : .8f), mute ? .22f : 4.5f, mute ? .35f : .85f, .13f,
                [&](int i, float x) { b[i] += x; });
      }
    }
  }

  // ---- basses ----
  enum BassKind { B_FINGER, B_PICK, B_DISCO, B_UPRIGHT, B_SYNTH };
  void bass(int kind, float t, float dur, float m, float v) {
    if (kind == B_UPRIGHT || kind == B_FINGER || kind == B_PICK) {
      const float T60 = kind == B_UPRIGHT ? 1.5f : 3.2f, br = kind == B_PICK ? .8f : kind == B_FINGER ? .42f : .22f;
      Svf s;
      s.set(kind == B_PICK ? 2600 : kind == B_FINGER ? 1100 : 760, .8f);
      string_(t, dur, m, v * 1.5f, T60, br, kind == B_UPRIGHT ? .32f : .2f, [&](int i, float x) {
        x = s.lp(x);
        L[TR_BASS][i] += x;
        R[TR_BASS][i] += x;
      });
    }
    Out o = out(TR_BASS, t, dur + .03f, v, 0);
    float ph = 0, p2 = r.f(), f = hzOf(m) / SR;
    Svf s;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, rel = smooth(dur + .03f, dur, q) * std::min(1.f, q * 350), x = 0;
      ph += f * (kind == B_UPRIGHT ? 1 - .02f * expf(-q * 30) : 1);
      if (ph > 1e4f) ph -= 1e4f;
      if (kind == B_DISCO || kind == B_SYNTH) {
        if (i % 16 == 0) s.set(kind == B_DISCO ? 260 + 1900 * v * expf(-q * 13) : 150 + 1100 * expf(-q * 6), kind == B_DISCO ? 1.1f : 1.4f);
        float w = saw(p2, f);
        x = tanhf(s.lp(w + .4f * osc(ph)) * 1.4f) * .62f + osc(ph) * .34f;
        if (kind == B_DISCO && q < .012f) x += nz() * .10f * (1 - q / .012f);
      } else
        x = (osc(ph) * .60f + .22f * osc(ph * 2) * expf(-q * 4)) * expf(-q * (kind == B_UPRIGHT ? 2.2f : 1.0f)) * (kind == B_UPRIGHT ? 1.05f : .8f);
      o.l[i] += x * rel * o.a;
      o.r[i] += x * rel * o.b;
    }
  }

  // ---- keys ----
  void partial(const Out &o, float f, float decay, float a, float rel, float dur) {
    if (f > 17000) return;
    const float w = TAU * f / SR, q = expf(-decay / SR), c = 2 * q * cosf(w), q2 = q * q;
    float y1 = 0, y2 = -sinf(w) * a / q, end = dur * SR;
    for (int i = 0; i < o.n; i++) {
      float y = c * y1 - q2 * y2;
      y2 = y1;
      y1 = y;
      float e = i < end ? 1 : std::max(0.f, 1 - (i - end) / (rel * SR));
      o.l[i] += y * e * o.a;
      o.r[i] += y * e * o.b;
    }
  }
  void piano(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_KEYS, t, dur + .09f, v, pan);
    float f = hzOf(m), B = .00035f * powf(2, (m - 60) / 14), d0 = .7f + powf(2, (m - 60) / 16) * .55f;
    for (int k = 1; k <= 9; k++) {
      float a = powf(k, -1.15f) * expf(-(k - 1) * .20f * (1.35f - v)) * (k == 7 ? .4f : 1);
      partial(o, f * k * sqrtf(1 + B * k * k), d0 * (1 + .35f * k), a * .36f, .09f, dur);
    }
    Svf s;
    s.set(1900, .8f);
    for (int i = 0; i < std::min(o.n, 1400); i++) {
      float x = s.bp(nz()) * expf(-i * .0045f) * .16f * v;
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void rhodes(float t, float dur, float m, float v, float pan = 0, int tr = TR_KEYS) {
    Out o = out(tr, t, dur + .12f, v, pan);
    float f = hzOf(m) / SR, a = r.f(), c = 0, e = 1, et = 1;
    const float de = expf(-(1.1f + (m - 48) * .02f) / SR), dt = expf(-14 / SR);
    for (int i = 0; i < o.n; i++) {
      a += f;
      c += f * 14;
      if (a > 1e4f) a -= 1e4f;
      if (c > 1e4f) c -= 1e4f;
      e *= de;
      et *= dt;
      float q = i / SR, x = osc(a + (.10f + .22f * v) * e * osc(a) + .06f * v * et * osc(c)) * e * std::min(1.f, q * 300) * smooth(dur + .12f, dur, q) * .5f;
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void vibes(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_LEAD, t, dur + .4f, v, pan);
    float f = hzOf(m);
    partial(o, f, 1.7f, .55f, .4f, dur);
    partial(o, f * 4, 5, .16f * v, .4f, dur);
    partial(o, f * 10.1f, 24, .07f * v, .2f, dur);
  }
  void organ(float t, float dur, float m, float v, float pan = 0) {
    Out o = out(TR_KEYS, t, dur + .012f, v, pan);
    float f = hzOf(m) / SR, p = r.f();
    for (int i = 0; i < o.n; i++) {
      float q = i / SR;
      p += f * (1 + .0035f * osc(q * 6.6f));
      if (p > 1e4f) p -= 1e4f;
      float x = (osc(p) + .8f * osc(p * 1.5f) + .6f * osc(p * 2) + .35f * osc(p * 3) + .3f * osc(p * 4) + .14f * osc(p * 8)) * .20f * std::min(1.f, q * 500) *
                smooth(dur + .012f, dur, q);
      if (q < .006f) x += nz() * .12f * (1 - q / .006f);
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }

  // ---- bowed, blown and sung ----
  struct Syn {
    float a = .01f, rel = .1f, cut0 = 400, cut1 = 3000, fall = 4, q = .8f, det = .006f, vib = 0, scoop = 0, drop = 0;
    int n = 3;
  };  // attack, release, filter at the start and at its height, how fast it closes again, detune, vibrato, slide in from below and off at the end
  void synth(int tr, float t, float dur, float m, float v, float pan, const Syn &s) {
    Out o = out(tr, t, dur + s.rel, v, pan);
    float f = hzOf(m) / SR, p[5];
    for (float &x : p) x = r.f();
    Svf F, G;
    const float g = .5f / sqrtf((float)s.n), wide = s.n > 1 ? .5f : 0;
    float bend = 1;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR;
      if (i % 32 == 0) {
        float e = smooth(0, s.a, q), k = expf(-std::max(0.f, q - s.a) * s.fall);
        F.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
        G.set(s.cut0 + (s.cut1 - s.cut0) * e * (.35f + .65f * k), s.q);
        bend = 1 - s.scoop * expf(-q * 26) - s.drop * smooth(dur * .7f, dur + s.rel, q) + (s.vib > 0 ? s.vib * smooth(.15f, .5f, q) * osc(q * 5.5f) : 0);
      }
      float x = 0, y = 0;
      for (int k = 0; k < s.n; k++) {
        float w = saw(p[k], f * bend * (1 + s.det * (k - (s.n - 1) * .5f)));
        (k & 1 ? y : x) += w;
      }
      float e = smooth(0, s.a, q) * smooth(dur + s.rel, dur, q) * g, l = F.lp(x + y * (1 - wide)), h = G.lp(y + x * (1 - wide));
      o.l[i] += l * e * o.a;
      o.r[i] += h * e * o.b;
    }
  }
  void brass(float t, float dur, std::initializer_list<float> ms, float v, float drop = 0) {
    int k = 0;
    for (float m : ms) {
      synth(TR_LEAD, t + r.r(0, .010f), dur, m, v, -.35f + .35f * k,
            {.028f, .07f, 420, 1700 + 2600 * v, 3.2f, .9f, .005f, dur > .5f ? .005f : 0, .035f, drop, 2});
      k++;
    }
  }
  void strings(float t, float dur, std::initializer_list<float> ms, float v, float a = .18f) {
    int k = 0;
    for (float m : ms) {
      synth(TR_KEYS, t, dur, m, v, -.5f + k * .33f, {a, .28f, 700, 3400, .2f, .7f, .009f, .003f, 0, 0, 3});
      k++;
    }
  }
  // A single horn: buzz through a narrow bell with breath in it. kind 0: muted trumpet, 1: tenor saxophone, 2: open trumpet, 3: flute.
  void wind(int kind, float t, float dur, float m, float v, float pan = 0, float slide = 0) {
    static const float F1[] = {1650, 560, 1350, 900}, F2[] = {2700, 1450, 2600, 2700}, Q1[] = {3.2f, 1.6f, 1.2f, .8f}, BR[] = {.10f, .22f, .06f, .30f};
    Out o = out(TR_LEAD, t, dur + .07f, v, pan);
    float f = hzOf(m) / SR, p = r.f(), p2 = 0, vr = r.r(4.8f, 5.6f), nl = 0;
    Svf a, b, c, n;
    a.set(F1[kind] * powf(2, (m - 66) / 40), Q1[kind]);
    b.set(F2[kind], 2);
    n.set(kind == 3 ? 3200 : 2300, .8f);
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, e = smooth(0, kind == 1 ? .045f : .03f, q) * smooth(dur + .07f, dur - .01f, q) * (.82f + .18f * smooth(.08f, .4f, q));
      if (i % 32 == 0) c.set(1100 + (kind == 0 ? 3400 : 2700) * e * v, .8f);
      float g = f * (1 + (.0065f * smooth(.22f, .55f, q)) * osc(q * vr) - .045f * expf(-q * 34) + slide * expf(-q * 14));
      nl = nl * .9f + nz() * .1f;
      float x;
      if (kind == 3) {
        p += g;
        if (p > 1e4f) p -= 1e4f;
        x = osc(p) * .8f + .16f * osc(p * 2) + .06f * osc(p * 3);
      } else {
        float w = saw(p, g);
        p2 += g;
        if (p2 > 1e4f) p2 -= 1e4f;
        w = tanhf(1.6f * w + (kind == 1 ? .5f * osc(p2 * .5f) * v * .3f : 0));
        x = c.lp(a.bp(w) * 1.5f + b.bp(w) * .5f + w * (kind == 0 ? .10f : .42f));
      }
      x += n.bp(nz()) * BR[kind] * (.35f + .9f * expf(-q * 16));
      o.l[i] += x * e * o.a * .55f;
      o.r[i] += x * e * o.b * .55f;
    }
  }
  // A sung vowel gliding into another, or a consonant opening into it. size: 1 a man, 1.17 a woman.
  void vox(float t, float dur, float m, float v, const char *vow, float size, float pan = 0, float breath = .05f, int tr = TR_VOX) {
    const Mouth::Ph *a = Mouth::find(vow[0]), *b = Mouth::find(vow[1] ? vow[1] : vow[0]);
    if (!a || !b) return;
    Out o = out(tr, t, dur + .06f, v, pan);
    if (a->f1 <= 0) a = b;
    const bool glide = a->v < 1;
    const float puff = a->v == 0 || vow[0] == 'h' ? 1.f : 0;
    Svf F[4];
    float f = hzOf(m) * (1 + r.r(-.004f, .004f)), ph = r.f(), prev = 0, vr = r.r(4.9f, 6), vp = r.f(), jit = 0;
    for (int i = 0; i < o.n; i++) {
      float q = i / SR, u = glide ? smooth(.015f, .10f, q) : smooth(.15f, .75f, q / dur);
      if (i % 64 == 0) {
        F[0].set(lerp(a->f1, b->f1, u) * size, 6);
        F[1].set(lerp(a->f2, b->f2, u) * size, 9);
        F[2].set(lerp(a->f3, b->f3, u) * size, 10);
        F[3].set(3500 * size, 8);
        jit = .95f * jit + .004f * nz();
      }
      ph += f * (1 + .010f * smooth(.12f, .45f, q) * osc(vp + q * vr) - .06f * expf(-q * 24) + jit * .4f) / SR;
      ph -= floorf(ph);
      float g = ph < .42f   ? .5f - .5f * cosf(PI * ph / .42f)
                : ph < .60f ? cosf(PI * .5f * (ph - .42f) / .18f)
                            : 0,
            s = (g - prev) * SR / f * .16f + nz() * (breath * (.4f + .6f * g) + puff * .8f * expf(-q * 70));
      prev = g;
      float x = (glide ? lerp(std::max(.25f, a->v), 1, u) : 1) * (F[0].bp(s) + .62f * F[1].bp(s) + .34f * F[2].bp(s) + .2f * F[3].bp(s)) * smooth(0, .03f, q) *
                smooth(dur + .06f, dur - .02f, q);
      o.l[i] += x * o.a;
      o.r[i] += x * o.b;
    }
  }
  void gang(float t, float dur, float m, float v, const char *vow, int n = 5) {
    for (int i = 0; i < n; i++)
      vox(t + r.r(0, .022f), dur * r.r(.9f, 1.05f),
          m +
              (i == 3   ? 12
               : i == 4 ? -12
                        : 0) +
              r.r(-.18f, .18f),
          v * r.r(.7f, 1) / sqrtf((float)n), vow, r.r(.92f, 1.08f) * (i == 3 ? 1.15f : 1), -.7f + 1.4f * i / std::max(1, n - 1), .10f);
  }
  void say(float t, const char *s, const Mouth::Voice &q, float v, const float *tune = nullptr) {
    Wave w((size_t)(8.6f * SR), 0.f);
    float e = mouth.say(w, 0, s, q, v, tune);
    size_t i0 = (size_t)(std::max(0.f, t) * SR), n = std::min((size_t)((e + .1f) * SR), w.size());
    for (size_t i = 0; i < n && i0 + i < CAP; i++) {
      L[TR_VOX][i0 + i] += w[i];
      R[TR_VOX][i0 + i] += w[i];
    }
  }
  // Noise and a buzz swept back and forth under the hand of a DJ.
  void scratch(float t, float dur, float v, int strokes, float base = 240) {
    Out o = out(TR_LEAD, t, dur, v, .15f);
    float ph = 0;
    Svf s, h;
    for (int i = 0; i < o.n; i++) {
      float u = (float)i / o.n * strokes, k = u - floorf(u), w = sinf(PI * k), dir = (int)u & 1 ? .8f : 1.15f, f = base + 1500 * w * dir;
      ph += f / SR;
      ph -= floorf(ph);
      if (i % 32 == 0) {
        s.set(600 + 3000 * w * dir, 2.2f);
        h.set(3800 * dir, 1);
      }
      float x = nz(), e = smooth(0, .08f, k) * smooth(1, .86f, k);
      x = s.bp(x * .8f + (ph - .5f) * 1.3f) + .3f * h.bp(x) * w;
      o.l[i] += x * e * o.a;
      o.r[i] += x * e * o.b;
    }
  }
  void riser(float t, float dur, float v, bool down = false) {
    Out o = out(TR_LEAD, t, dur, v, 0);
    Svf s, q;
    for (int i = 0; i < o.n; i++) {
      float u = (float)i / o.n;
      if (down) u = 1 - u;
      if (i % 32 == 0) {
        s.set(500 + 7500 * u * u, 1.5f);
        q.set(560 + 7900 * u * u, 1.5f);
      }
      float e = u * u * smooth(1, .985f, down ? 0 : u) * std::min(1.f, i / 200.f);
      o.l[i] += s.bp(nz()) * e * o.a;
      o.r[i] += q.bp(nz()) * e * o.b;
    }
  }
};
// ---- the stations ------------------------------------------------------------
// Every station plays its own band live: a full arrangement of about two minutes, then the announcer, then the next version in another key with other riffs.
// All tunes are original.
enum Station { ST_OFF, ST_CRATE, ST_MIRROR, ST_GUTTER, ST_CANDELA, ST_BLUE, ST_CHATTER, ST_TAPE, ST_N };
static const char *ST_NAME[ST_N] = {"RADIO OFF",       "CRATE 93.7",     "MIRRORBALL 99.1", "GUTTER RADIO 101",
                                    "LA CANDELA 97.3", "BLUE HOUR 88.5", "CHATTER 770 AM",  "SKATE TAPE"};
static const char *ST_STYLE[ST_N] = {"",        "OLD-SCHOOL HIP-HOP", "FUNK AND DISCO HOUSE", "PUNK AND SKA", "SALSA AND REGGAETON", "LATE-NIGHT JAZZ", "TALK",
                                     "BOOM BAP"};

struct Band : Studio {
  struct Form {
    float bpm;
    int bars, brk;
  };  // tempo, length of the tune and of the break after it
  static Form form(int st, int v) {
    switch (st) {
      case ST_CRATE:
        return {v & 1 ? 91.f : 96.f, 48, 4};
      case ST_MIRROR:
        return {v & 1 ? 121.f : 124.f, 64, 4};
      case ST_GUTTER:
        return {v & 1 ? 176.f : 184.f, 96, 6};
      case ST_CANDELA:
        return v & 1 ? Form{94, 44, 4} : Form{190, 88, 6};
      case ST_BLUE:
        return {v & 1 ? 84.f : 76.f, 32, 3};
      default:
        return {75, 30, 2};
    }
  }
  static float barLen(int st, int v) { return 240 / form(st, v).bpm; }
  struct Nt {
    float s, len;
    float n;
  };  // step, length in steps, pitch
  typedef std::vector<Nt> Riff;
  int K = 0;
  float kickT[8] = {};
  int kicks = 0;
  void kick(float t, float v) {
    hit(D_KICK, t, v);
    if (kicks < 8) kickT[kicks++] = t;
  }
  // A tune written over one harmony may meet another: a note a semitone above something in the chord moves to the nearest chord note that is not. strict: nor a
  // semitone below.
  static float safe(float n, const float *h, int c, bool strict = false) {
    auto rub = [&](float x) {
      for (int i = 0; i < c; i++) {
        int k = ((int)(x - h[i]) % 12 + 12) % 12;
        if (k == 1 || (strict && k == 11)) return true;
      }
      return false;
    };
    if (!rub(n)) return n;
    for (int d : {-1, 1, -2, 2, -3, 3, -4, 4})
      for (int i = 0; i < c; i++)
        if (((int)(n + d - h[i]) % 12 + 12) % 12 == 0 && !rub(n + d)) return n + d;
    return n;
  }
  static bool in(int b, int a, int e) { return b >= a && b < e; }
  void fill(int d1, int d2, int d3, int from, float v) {
    static const int o[] = {0, 0, 1, 1, 2, 2};
    int n = 16 - from;
    const int d[] = {d1, d2, d3};
    for (int i = 0; i < n; i++)
      if (i % 3 != 2 || n < 6) hit(d[o[std::min(5, i * 6 / n)]], T((float)(from + i)), v * (.75f + .25f * i / n), -.4f + .8f * i / n);
  }

  // ---- CRATE: breaks, a lazy bass, horns, a DJ and somebody who rhymes ----
  void crate(int v, int b) {
    const bool alt = v & 1;
    K = (int[]){38, 36, 40, 33}[v % 4];
    sw = .20f;
    const int c = b % 2, q = b % 4;
    const bool verse = in(b, 4, 16) || in(b, 24, 36), hook = in(b, 16, 24) || in(b, 40, 48), brk = in(b, 36, 40), last = b == 47;
    lift = hook ? 1.06f : brk || b < 4 ? .85f : .96f;
    // drums
    static const char *KP[2][2] = {{"x..x...x..x...x.", "x..x..x...x..x.."}, {"x..x...x..x.....", "x..x..x.x.....x."}},
                      *SP[2] = {"....x..g.g..x..g", "....x.gg.g..x.gx"}, *HP[2] = {"x.x.x.x.x.x.x.o.", "xxx.x.xxx.x.xxo."};
    const char *k = KP[alt][c];
    const bool stop = b == 15 || b == 35;
    if (stop) k = "x..x..x.........";
    {
      for (int i = 0; i < 16; i++)
        if (k[i] == 'x') kick(T((float)i) + .002f, i ? .84f : 1);
      line(stop ? "....x...x.x.xxxx" : SP[q == 3], D_SNARE, .80f, 0, -1);
      line(HP[b / 8 & 1], D_HAT, .40f, .18f, D_OPEN);
    }
    if (b == 0 || b == 4 || b == 16 || b == 24 || b == 40) hit(D_CRASH, 0, .45f, -.2f);
    if (hook) line("....x.......x...", D_CLAP, .42f, .1f);
    if (hook || brk) line("..x...x...x...x.", D_TAMB, .22f, -.4f);
    if (brk) {
      line("x..x..x...x.x...", D_CONGA, .5f, -.4f);
      line("..x..x..xx...x.x", D_SLAP, .34f, -.35f);
      line("......xx......x.", D_TUMBA, .5f, -.45f);
    }
    // bass
    static const Riff BA[2][2] = {{{{0, 2, 0}, {3, 1, 0}, {6, 1, 3}, {7, 2, 5}, {10, 1, 7}, {11, 2, 10}, {14, 1, 12}},
                                   {{0, 2, -7}, {3, 1, -7}, {6, 2, -3}, {8, 1, 0}, {10, 2, 3}, {13, 1, 2}, {14, 2, -1}}},
                                  {{{0, 3, 0}, {3, 1, 0}, {7, 2, 3}, {10, 3, 0}, {14, 2, -2}}, {{0, 3, -4}, {6, 2, -4}, {8, 3, -5}, {12, 1, -5}, {14, 2, -1}}}};
    if (b >= 2 && !stop)
      for (auto &n : BA[alt][c]) bass(B_FINGER, T(n.s), n.len * S * .9f, K + n.n, .8f);
    if (stop) bass(B_FINGER, 0, S * 5, K - 5, .9f);
    // electric piano: the ninth chord and its answer
    static const float CH[2][2][4] = {{{15, 19, 22, 26}, {15, 19, 21, 26}}, {{15, 19, 22, 26}, {15, 19, 22, 24}}};
    const float *h = CH[alt][c];
    auto comp = [&](float s, float len_, float g) {
      for (int i = 0; i < 4; i++) rhodes(T(s) + i * .005f, len_ * S, K + h[i], g, -.25f + i * .15f);
    };
    if (b >= 2 && !stop) {
      comp(0, 5, .36f);
      comp(6, 2, .26f);
      if (c && alt)
        for (int i = 0; i < 4; i++) rhodes(T(8), 5 * S, K + (int[]){11, 17, 19, 22}[i], .30f, -.25f + i * .15f);
      else
        comp(c ? 10 : 11, 3, .30f);
    }
    if (stop)
      for (int i = 0; i < 4; i++) rhodes(0, S * 6, K + 14 + (int[]){0, 5, 9, 12}[i], .34f, 0);
    // guitar: the pick hardly leaves the strings
    if (hook || (verse && b % 8 > 3)) {
      const char *g = "..x..xx...x.xx.x";
      for (int i = 0; i < 16; i++)
        if (g[i] == 'x')
          strum(T((float)i), .055f, {K + h[1] + 12, K + h[2] + 12, K + h[3] + 12}, i == 6 || i == 12 ? .55f : .30f, .55f, .95f, i == 6 || i == 12 ? .5f : .09f,
                i & 1, .003f);
    }
    // horns answer in the hook
    static const Riff HA[2][4] = {{{{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 10}, {11, 3, 7}},
                                   {{0, 1, 5}, {2, 1, 7}, {3, 2, 9}, {6, 5, 5}},
                                   {{0, 1, 7}, {2, 1, 7}, {3, 3, 10}, {8, 1, 12}, {10, 1, 14}, {11, 3, 15}},
                                   {{0, 1, 14}, {2, 1, 12}, {3, 2, 9}, {6, 6, 12}}},
                                  {{{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 3}, {11, 3, 5}},
                                   {{0, 6, 3}, {8, 2, 7}, {11, 3, 5}},
                                   {{0, 3, 12}, {4, 1, 10}, {6, 2, 7}, {10, 1, 10}, {11, 3, 12}},
                                   {{0, 4, 15}, {6, 2, 12}, {8, 6, 14}}}};
    if (hook)
      for (auto &n : HA[alt][q]) {
        float m = n.len > 1 ? safe(n.n, h, 4) : n.n;
        brass(T(n.s), n.len * S * .85f, {K + 24 + m, K + 12 + m}, .50f, n.len > 4 ? .05f : 0);
      }
    if (hook)
      for (int i : {4, 12}) gang(T((float)i), .22f, K + 24 + safe(i == 4 ? 0.f : -2.f, h, 4), .85f, i == 4 ? "ei" : "ou");
    if ((verse && b % 4 == 3) || brk) {
      static const Riff FL = {{0, 2, 19}, {3, 1, 17}, {4, 3, 15}, {8, 1, 12}, {10, 2, 15}, {13, 3, 14}};
      for (auto &n : FL) wind(3, T(n.s), n.len * S * .9f, K + 24 + safe(n.n, h, 4), .34f, .3f);
    }
    // the DJ
    if (b == 1 || b == 3 || b == 38) {
      scratch(T(8), S * 3, .5f, 3);
      scratch(T(12), S * 3.6f, .55f, 4, 330);
    }
    if (b == 39 || b == 15 || b == 35) scratch(T(10), S * 5.5f, .5f, 6, 280);
    if (brk) {
      scratch(T(2), S * 2, .4f, 2);
      scratch(T(6), S * 2, .42f, 3, 300);
    }
    // the rhymes: a line a bar, squeezed to fit
    static const char *RAP[] = {
        "w'Ok DU bl'ak wIT DU m'Ap In mai p'akIt",   "b'its In mai h'edfonz, n'obUdi st'apIt",     "st'im frUm DU str'it, En DU k'Abz Ar y'elo",
        "kr'eit In DU tr'UNk, En DU b'eis so m'elo", "'eit ou kl'ak En DU s'Un gouz d'aun",        "l'audIst r'eidio 'Ol UkR'os t'aun",
        "k'ikflIp, k'Rbsaid, w'aC mi r'oul",         "l'ait hUz C'einjd, let DU g'ud taimz r'oul", "fr'eS p'eint dr'aiIN, 'on DU r'oul daun g'eit",
        "b'Akspin, h'edspin, DU fl'or kant w'eit",   "tu d'alUr sl'ais, En U s'oudU tu g'ou",      "s'aund sIstUm h'evi, En DU b'eis lain l'ou",
        "r'uftap s'UmUr, w'OtUr t'auUr vy'u",        "D'Is b'it Iz m'ain, En It bil'ONz tu y'u",   "n'ou h'Uri, n'ou w'Uri, let DU r'ekUrd sp'In",
        "n'ak 'on DU w'Indou, let DU m'yuzIk 'In"};
    if (verse && !stop) {
      const char *s = RAP[(b - 4 + v * 3) % 16];
      fit(T(.5f), 14.5f * S, s, {v % 3 == 1 ? 205.f : 122.f, v % 3 == 1 ? 1.15f : .98f, 1, .06f, 1.5f}, .62f);
    }
    if (last) {
      gang(T(12), .5f, K + 24, .9f, "ou", 6);
    }
  }
  void fit(float t, float dur, const char *s, Mouth::Voice q, float v) {
    float d = 0;
    bool st = false;
    for (const char *p = s; *p; p++) {
      if (*p == '\'')
        st = true;
      else if (*p == ' ')
        d += .028f;
      else if (*p == ',')
        d += .20f;
      else if (*p == ':')
        d += .09f;
      else if (*p == 'C' || *p == 'j')
        d += .1f;
      else if (const Mouth::Ph *h = Mouth::find(*p)) {
        d += h->d * (st ? 1.35f : 1);
        if (h->v == 1) st = false;
      }
    }
    q.rate = clampf(d / dur, .6f, 1.9f);
    say(t, s, q, v);
  }

  // ---- MIRRORBALL: four on the floor ----
  float sweepTo = 9000, lift = 1;  // lift: how loud the broadcast compressor lets this bar be; without it every break is pulled up and no chorus ever lands
  void mirror(int v, int b) {
    static const float P[3][4][5] = {{{-4, 12, 15, 19, 22}, {-5, 10, 14, 17, 19}, {-7, 8, 12, 15, 19}, {0, 10, 14, 15, 19}},
                                     {{0, 10, 14, 15, 19}, {-4, 12, 15, 19, 22}, {5, 8, 12, 15, 19}, {7, 11, 15, 17, 20}},
                                     {{0, 10, 15, 17, 19}, {5, 8, 12, 15, 19}, {-4, 12, 15, 19, 22}, {-2, 12, 14, 17, 20}}};
    K = (int[]){45, 38, 43, 40}[v % 4];
    sw = .10f;
    const float *h = P[v % 3][b % 4], *nx = P[v % 3][(b + 1) % 4];
    const int q = b % 8;
    const bool intro = b < 8, brk = in(b, 24, 32), full = in(b, 32, 48) || b >= 56, thin = in(b, 48, 56), groove = in(b, 8, 24) || full || thin;
    const bool noKick = in(b, 24, 28) || b == 31;
    if (!noKick)
      for (int i = 0; i < 16; i += 4) kick(T((float)i), 1);
    if (b >= 4 && !in(b, 24, 28)) line("..x...x...x...x.", D_OPEN, .34f, .1f);
    if (groove) {
      line("....x.......x...", D_CLAP, .62f);
      line("xxxxxxxxxxxxxxxx", D_SHAKER, .16f, -.35f);
    }
    if (full) {
      line("x.xxx.xxx.xxx.xx", D_HAT, .20f, .3f);
      line("x..x..x...x..x..", D_CONGA, .22f, -.5f);
      line(".....x.x.....x.x", D_SLAP, .16f, -.5f);
    }
    if (b % 8 == 0 && b) hit(D_CRASH, 0, .4f);
    if (b == 30 || b == 31) {
      for (int i = 0; i < 16; i += b == 30 ? 2 : 1) hit(D_SNARE, T((float)i), .25f + .022f * i + (b == 31) * .15f);
    }
    if (q == 7 && groove) line("..............xx", D_SNARE, .5f);
    if (groove || in(b, 28, 31)) {
      const float rt = low(K + h[0]), to = low(K + nx[0]);
      const char *g = full && b & 2 ? "x..xx.o.x..xxoo." : thin ? "..o...o...o...o." : "x.o.x.o.x.oxx.o.";
      for (int i = 0; i < 14; i++)
        if (g[i] != '.') bass(B_DISCO, T((float)i), S * (g[i + 1] == '.' ? 1.5f : .85f), rt + (g[i] == 'o' ? 12 : 0), i % 4 == 0 ? .8f : .7f);
      bass(B_DISCO, T(14), S * .9f, rt + (b & 1 ? 7 : 10), .7f);
      bass(B_DISCO, T(15), S * .9f, to + (to > rt ? -1 : 1), .7f);
    }
    // guitar: sixteen strokes a bar, most of them muffled
    if (!in(b, 0, 2)) {
      const char *g = b & 1 ? "X.gx.gXg.xgX.gxg" : "X.gx.gX.gx.gXgxg";
      for (int i = 0; i < 16; i++)
        if (g[i] != '.')
          strum(T((float)i), g[i] == 'g' ? .035f : .07f, {K + h[2] + 12, K + h[3] + 12, K + h[4] + 12},
                g[i] == 'X'   ? .62f
                : g[i] == 'x' ? .46f
                              : .20f,
                -.5f, .98f, g[i] == 'g' ? .05f : .4f, i & 1, .0025f);
    }
    // electric piano and strings
    if (b >= 2) {
      for (int i = 1; i < 5; i++) {
        rhodes(T(0), S * 3, K + h[i], .28f, .3f - i * .1f);
        rhodes(T(3), S * 2, K + h[i], .20f, .3f - i * .1f);
        rhodes(T(10), S * 4, K + h[i], .25f, .3f - i * .1f);
      }
    }
    static const float TOP[3][4][2] = {
        {{31, 27}, {29, 26}, {27, 29}, {31, 26}}, {{26, 31}, {27, 24}, {29, 34}, {32, 35}}, {{31, 34}, {36, 34}, {31, 27}, {29, 26}}};
    if (brk) {
      const float *t = TOP[v % 3][b % 4];
      strings(T(0), S * 8, {K + t[0], K + t[0] + 12}, .42f, .25f);
      strings(T(8), S * 8, {K + t[1], K + t[1] + 12}, .42f, .05f);
    }
    if (brk || full)
      for (int i = 1; i < 5; i++) {
        bool rub = false;
        for (int j = 1; j < 5; j++) rub |= h[i] + 12 - h[j] == 1 || h[j] - h[i] == 1;
        if (!rub) strings(T(0), S * (b & 1 ? 13.5f : 16), {K + h[i] + 12}, .16f);
      }
    // the robot sings the hook
    static const Riff RO[2][4] = {{{{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 6, 19}},
                                   {{0, 3, 17}, {3, 3, 15}, {6, 6, 12}},
                                   {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 4, 20}, {13, 3, 19}},
                                   {{0, 3, 17}, {3, 3, 15}, {6, 3, 10}, {9, 6, 12}}},
                                  {{{2, 2, 19}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                   {{0, 4, 15}, {6, 2, 12}, {8, 5, 15}},
                                   {{2, 2, 20}, {4, 4, 19}, {10, 2, 17}, {12, 3, 15}},
                                   {{0, 3, 14}, {4, 3, 15}, {8, 7, 14}}}};
    static const char *VW[] = {"wo", "la", "ye", "du", "wa", "li"};
    if (full) {
      int k = b;
      for (auto &n : RO[v & 1][b % 4]) {
        float m = K + 12 + (n.len > 2 ? safe(n.n, h, 5, true) : n.n);
        robot(T(n.s), n.len * S * .92f, m, .75f, VW[k++ % 6]);
      }
    }
    if (in(b, 40, 48) || b >= 56) {
      static const Riff HB[2] = {{{3, 1, 0}, {6, 1, 0}, {11, 2, 0}}, {{3, 1, 0}, {6, 1, 0}, {10, 1, 0}, {12, 1, 0}, {14, 2, 1}}};
      for (auto &n : HB[b & 1]) {
        const float *c = n.n > 0 ? nx : h;
        brass(T(n.s), n.len * S * .8f, {K + c[2] + 12, K + c[4] + 12}, .42f, n.len > 1 ? .04f : 0);
      }
    }
    if (b == 30) riser(0, S * 32, .55f);
    if (b == 24 || b == 48) riser(0, S * 24, .35f, true);
    if (b == 63) {
      hit(D_CRASH, T(12), .4f);
    }
    lift = in(b, 24, 28) ? .55f : brk ? .62f : intro || thin ? .82f : full ? 1.06f : 1;
    sweepTo = intro ? 350 * powf(24, b / 8.f) : brk ? lerp(1200, 9000, (b - 24) / 7.f) : thin ? 9000 * powf(.12f, (b - 47) / 9.f) : 9000;
  }
  void robot(float t, float dur, float m, float v, const char *vow) {
    for (float d : {0.f, 12.f, -12.f}) {
      vox(t, dur, m + d, v * (d == 0 ? .7f : .26f), vow, 1.05f, d == 0 ? 0 : d > 0 ? .4f : -.4f, .02f);
      synth(TR_VOX, t, dur, m + d, v * .10f, 0, {.008f, .03f, 500, 2600, 1, 2, .004f, 0, 0, 0, 2});
    }
  }

  // ---- GUTTER: up-strokes in the verse, everything in the chorus ----
  void gutter(int v, int b) {
    const bool alt = v & 1;
    K = alt ? 40 : 45;
    sw = 0;
    static const float VS[2][4] = {{0, 0, 5, 7}, {0, -3, 5, 7}}, CS[2][4] = {{0, -5, -3, 5}, {0, 5, -3, 7}}, BR[4] = {-3, 5, 0, -5};
    const int q = b % 4;
    const bool intro = b < 8, verse = in(b, 8, 24) || in(b, 52, 60), pre = in(b, 24, 28) || in(b, 60, 64), chorus = in(b, 28, 44) || in(b, 64, 80) || b >= 88,
               brass_ = in(b, 44, 52), solo = in(b, 80, 88), last = b == 95;
    float rt = verse ? VS[alt][q] : pre ? (float)(int[]){-3, -3, 5, 7}[q] : solo ? BR[q] : CS[alt][q];
    const bool minor = rt == -3;
    const float root = K + rt, th = minor ? 3 : 4;
    auto wide_ = [](float r0) { return r0 > 51 ? r0 - 12 : r0 < 40 ? r0 + 12 : r0; };
    if (verse) {
      for (int i = 0; i < 4; i++) {
        float t = T(i * 4 + 2.f);
        strum(t, .052f, {root + 12 + (rt > 3 ? -12.f : 0) + 7, root + 12 + th, root + 24 + (rt > 3 ? -5.f : 0)}, .85f, .45f, .97f, .30f, true, .002f);
        for (float n : {0.f, th, 7.f}) organ(t, .075f, root + 12 + n + (rt > 3 ? -12 : 0), .30f, -.45f);
      }
      static const float W[2][4] = {{0, 4, 7, 9}, {0, 7, 4, 2}};
      for (int i = 0; i < 4; i++) {
        float n = W[b & 1][i];
        if (minor && (n == 4 || n == 9)) n -= 1;
        float m = wide_(root) - 12 + n;
        if (i == 3 && VS[alt][(b + 1) % 4] != rt) {
          float to = wide_(K + VS[alt][(b + 1) % 4]) - 12;
          m = to + (to > wide_(root) - 12 ? -1 : 1);
        }
        bass(B_PICK, T(i * 4.f), S * 3.6f, m, .75f);
      }
      line("x.......x.......", D_KICK, .9f);
      line("....x.......x...", b % 16 >= 8 || b > 50 ? D_SNARE : D_RIM, .75f);
      line("x.o.x.o.x.o.x.o.", D_HAT, .30f, .2f, D_OPEN);
      if (q == 3) line("............xxxx", D_SNARE, .5f);
      // a snotty voice with two lines to sing, answered by the horns
      static const Riff VO[2][4] = {
          {{{0, 3, 4}, {4, 3, 4}, {8, 2, 2}, {10, 5, 4}},
           {{0, 3, 7}, {4, 3, 4}, {8, 6, 2}},
           {{0, 3, 5}, {4, 3, 5}, {8, 2, 4}, {10, 5, 2}},
           {{0, 3, 2}, {4, 3, -1}, {8, 6, 2}}},
          {{{2, 3, 7}, {6, 3, 7}, {10, 5, 4}}, {{2, 3, 4}, {6, 3, 2}, {10, 5, 0}}, {{2, 3, 5}, {6, 3, 5}, {10, 5, 9}}, {{0, 4, 7}, {6, 8, 2}}}};
      static const char *VW[] = {"ya", "na", "we", "lo", "ni", "da", "wU", "ye"};
      if (b % 16 < 8 || b > 50) {
        int k = b * 3;
        for (auto &n : VO[alt][q]) vox(T(n.s), n.len * S * .95f, K + 12 + n.n, .95f, VW[k++ % 8], 1.05f, 0, .09f);
      } else if (q < 3) {
        static const Riff HO[3] = {
            {{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {12, 2, 16}}, {{2, 1, 12}, {4, 1, 16}, {6, 6, 19}}, {{0, 2, 17}, {4, 2, 21}, {8, 6, 17}}};
        for (auto &n : HO[q])
          brass(T(n.s), n.len * S * .8f, {K + 12 + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0), K + n.n - (alt && q == 1 ? n.n == 16 ? 4 : 3 : 0)}, .55f);
      }
    } else if (pre) {
      for (int i = 0; i < 8; i++) {
        power(T(i * 2.f), S * 1.7f, wide_(root), i == 0 || i == 3 || i == 6 ? 1 : .8f, !(i == 0 || i == 6));
        bass(B_PICK, T(i * 2.f), S * 1.8f, wide_(root) - 12, .8f);
      }
      line("x...x...x...x...", D_KICK, .9f);
      line(q == 3 ? "xxxxxxxxxxxxxxxx" : "....x.......x...", D_SNARE, .7f);
      if (q == 3)
        riser(0, S * 16, .3f);
      else
        line("x.x.x.x.x.x.x.x.", D_HAT, .4f, .2f);
      if (q >= 2) gang(T(0), S * 14, K + 12 + (q == 2 ? 9 : 11), .7f, "ae");
    } else {
      const bool half = solo;
      if (half) {
        power(0, S * 15.5f, wide_(root), 1, false, !minor);
        bass(B_PICK, 0, S * 15, wide_(root) - 12, .85f);
        line("x.........x.....", D_KICK, 1);
        line("........x.......", D_SNARE, 1);
        line("x...x...x...x...", D_RIDE, .5f, .3f);
        if (q == 3) fill(D_TOM1, D_TOM2, D_TOM3, 8, .8f);
      } else {
        static const char *PG[2] = {"x.x.x.xxx.x.x.x.", "x.xxx.x.x.xxx.x."};
        const char *g = PG[b & 1];
        const int e = last ? 8 : 16;
        for (int i = 0; i < e; i++)
          if (g[i] == 'x') power(T((float)i), S * (g[i + 1] == '.' ? 1.95f : .95f), wide_(root), i % 4 == 0 ? 1 : .85f);
        for (int i = 0; i < e; i += 2) bass(B_PICK, T((float)i), S * 1.9f, wide_(root) - 12 + (i == 14 && b & 1 ? 7 : 0), .85f);
        line(q == 3 ? "x.....x.x.x....." : "x.......x.x.....", D_KICK, 1);
        line("....x.......x...", D_SNARE, 1);
        line("x.x.x.x.x.x.x.x.", chorus ? D_RIDE : D_HAT, chorus ? .55f : .45f, .25f);
        if (chorus) line("x...x...x...x...", D_OPEN, .34f, .25f);
        if (b % 8 == 7) fill(D_SNARE, D_TOM1, D_TOM3, 10, .8f);
      }
      if (b % 8 == 0) hit(D_CRASH, 0, .7f, -.3f);
      if (chorus && q == 2) hit(D_CRASH, 0, .4f, .4f);
      // everybody sings
      static const Riff WH[2][4] = {
          {{{0, 7, 16}, {8, 3, 14}, {12, 3, 12}}, {{0, 11, 14}, {12, 3, 11}}, {{0, 7, 12}, {8, 7, 16}}, {{0, 7, 17}, {8, 3, 16}, {12, 3, 14}}},
          {{{0, 3, 12}, {4, 3, 14}, {8, 7, 16}}, {{0, 7, 17}, {8, 7, 14}}, {{0, 3, 16}, {4, 3, 14}, {8, 7, 12}}, {{0, 7, 14}, {8, 7, 11}}}};
      if (chorus)
        for (auto &n : WH[alt][q])
          if (!last || n.s < 8) gang(T(n.s), n.len * S, K + n.n, 1.15f, "wo");
      static const Riff HR[4] = {{{0, 1.6f, 12}, {2, 1.6f, 16}, {4, 3, 19}, {8, 1.6f, 19}, {10, 1.6f, 17}, {12, 3, 16}},
                                 {{0, 3, 14}, {4, 1.6f, 11}, {6, 6, 14}},
                                 {{0, 1.6f, 12}, {2, 1.6f, 15.f}, {4, 3, 21}, {8, 1.6f, 19}, {10, 1.6f, 16}, {12, 3, 12}},
                                 {{0, 3, 17}, {4, 1.6f, 14}, {6, 6, 17}, {14, 1.6f, 14}}};
      if (intro || brass_)
        for (auto &n : HR[q]) {
          float m = K + 12 + n.n + (n.n == 15 ? 1 : 0);
          if (alt && q == 1) m += n.n == 11 ? 1 : 3;
          if (alt && q == 3) m += n.n == 17 ? 2 : 0;
          brass(T(n.s), n.len * S * .85f, {m, m - 12}, .8f);
        }
      if (solo) {
        static const Riff SO[4] = {{{0, 3, 21}, {3, 1, 19}, {4, 4, 16}, {8, 2, 14}, {10, 2, 16}, {12, 4, 9}},
                                   {{0, 2, 9}, {2, 2, 12}, {4, 4, 14}, {8, 2, 17}, {10, 2, 16}, {12, 4, 14}},
                                   {{0, 1, 16}, {1, 1, 19}, {2, 2, 21}, {4, 4, 24}, {8, 2, 21}, {10, 2, 19}, {12, 4, 16}},
                                   {{0, 2, 11}, {2, 2, 14}, {4, 2, 16}, {6, 2, 19}, {8, 7, 23}}};
        for (auto &n : SO[q])
          for (int s = 0; s < 2; s++) {
            std::vector<float> &t = s ? R[TR_GTR] : L[TR_GTR];
            string_(T(n.s), n.len * S * .98f, K + 12 + n.n, 1.5f, 5, .9f, .12f, [&](int i, float x) { t[i] += x; });
          }
      }
    }
    if (last) {
      power(T(8), S * 26, K, 1.2f, false, true);
      bass(B_PICK, T(8), S * 24, K - 12, .9f);
      hit(D_CRASH, T(8), .9f);
      hit(D_KICK, T(8), 1);
      gang(T(8), S * 8, K + 12, 1, "ei");
    }
  }

  // ---- LA CANDELA: a salsa band, and on the other side of the record a dembow ----
  void salsa(int v, int b) {
    const bool alt = v % 4 == 2;
    K = alt ? 48 : 45;
    sw = 0;
    static const float A[2][4][4] = {{{0, 3, 7, 12}, {-2, 2, 5, 10}, {-4, 0, 3, 8}, {-5, -1, 2, 7}},
                                     {{0, 4, 7, 12}, {-3, 0, 4, 9}, {2, 5, 9, 14}, {-5, -1, 5, 7}}},
                       B[2][4][4] = {{{0, 3, 7, 12}, {5, 8, 12, 17}, {-5, -1, 2, 7}, {-5, -1, 5, 7}},
                                     {{0, 4, 7, 12}, {5, 9, 12, 17}, {7, 11, 14, 17}, {5, 9, 12, 17}}};
    const int q = b % 4;
    const bool three = b & 1, theme = in(b, 8, 16), song = in(b, 16, 32), coro = in(b, 32, 48) || in(b, 64, 72) || in(b, 76, 84),
               mambo = in(b, 48, 56) || in(b, 72, 84), solo = in(b, 56, 64), out_ = b >= 84, hot_ = coro || mambo || solo;
    const auto &P = theme || song ? A[alt] : B[alt];
    const float *h = P[q], *nx = P[(q + 1) % 4];
    auto e = [&](int i) { return T(i * 2.f); };
    // hand drums, bells and sticks; the clave decides everything
    if (b >= 4 && !out_) {
      static const float cg[8] = {.28f, .16f, .75f, .16f, .28f, .16f, .85f, .75f};
      static const int cd[8] = {D_MUTE, D_MUTE, D_SLAP, D_MUTE, D_MUTE, D_MUTE, D_CONGA, D_CONGA};
      for (int i = 0; i < 8; i++) hit(cd[i], e(i) + r.r(-.003f, .003f), cg[i] * .75f * r.r(.9f, 1.05f), -.35f);
      if (three && b % 4 == 3) {
        hit(D_TUMBA, e(3), .6f, -.45f);
        hit(D_TUMBA, e(4), .45f, -.45f);
      }
      line("x.x.x.x.x.x.x.x.", D_SHAKER, .20f, .5f);
      if (q == 0 || q == 2) hit(D_GUIRO, e(0), .24f, .6f);
      hit(D_GUIRO, e(4), .20f, .6f);
      hit(D_GUIRO, e(2), .14f, .6f, 1.7f);
      hit(D_GUIRO, e(3), .14f, .6f, 1.7f);
    }
    line(three ? "x.....x.....x..." : "....x...x.......", D_CLAVE, .22f, .25f);
    if (b >= 4) {
      if (!hot_ && !out_)
        line(three ? "x...x.x...x...x." : "x...x...x.x...x.", D_SHELL, .34f, .3f);
      else if (!out_) {
        line("x.......x.......", D_BELL, .42f, .3f);
        line("....x.x.....x.x.", D_BELL2, .24f, .3f);
        if (mambo) line(three ? "..x...x...x.x..." : "x...x.x...x...x.", D_BELL2, .20f, -.2f);
      }
    }
    if (b % 8 == 7 || b == 47) {
      for (int i = 0; i < 8; i++) hit(i < 4 ? D_TIMB1 : D_TIMB2, T(8 + i + 0.f), .35f + .05f * i, .35f);
    }
    if (b == 8 || b == 48 || b == 72 || b == 32) {
      hit(D_CRASH, 0, .5f, .3f);
      hit(D_TIMB2, 0, .7f, .35f);
    }
    // bass: waits for the 'and' of two and is always early for the next chord
    if (b >= 4 && !out_) {
      bass(B_UPRIGHT, e(3), S * 5.6f, fold(K + h[2]), .95f);
      bass(B_UPRIGHT, e(6), S * 9.4f, fold(K + nx[0]), 1);
      if (b == 4 || b % 8 == 0) bass(B_UPRIGHT, 0, S * 5, fold(K + h[0]), .9f);
    }
    // piano: the same broken chords all night, both hands in octaves
    if (!out_) {
      static const int8_t G2[] = {0, 2, 3, 5, 7}, G3[] = {1, 3, 5, 7}, TN[2][5] = {{2, 1, 2, 3, 1}, {2, 3, 2, 1, 0}};
      const int8_t *g = three ? G3 : G2;
      for (int i = 0; i < (three ? 4 : 5); i++) {
        const float *c = g[i] == 7 ? nx : h;
        float m = K + 12 + c[TN[three][i]], vel = (solo ? .55f : theme || mambo ? .50f : .62f) * r.r(.9f, 1.05f);
        piano(e(g[i]), S * 1.7f, m, vel, .15f);
        piano(e(g[i]), S * 1.7f, m + 12, vel, .25f);
        if (g[i] == 0 || g[i] == 7) piano(e(g[i]), S * 1.7f, K + 12 + c[1], vel * .7f, .2f);
      }
    }
    if (solo) {
      Rng z(v * 77 + b);
      float m = K + 24 + h[z.i(4)];
      static const float SC[2][7] = {{0, 2, 3, 5, 7, 8, 11}, {0, 2, 4, 5, 7, 9, 11}};
      int deg = z.i(7) + 7;
      for (int i = (int)z.i(2); i < 8; i += z.chance(.72f) ? 1 : 2) {
        deg = std::max(3, std::min(17, deg + (z.chance(.5f) ? 1 : -1) * (1 + z.i(2))));
        m = K + 12 + SC[alt][deg % 7] + 12 * (deg / 7);
        piano(e(i), S * 1.6f, m, .75f, .2f);
        if (q == 3) piano(e(i), S * 1.6f, m + 12, .7f, .3f);
      }
    }
    // the horns
    static const Riff TH[2][4] = {{{{0, 5, 12}, {6, 2, 15}, {8, 5, 19}, {14, 5, 17}},
                                   {{4, 2, 14}, {6, 2, 15}, {8, 6, 17}, {14, 6, 15}},
                                   {{6, 2, 12}, {8, 3, 15}, {12, 2, 14}, {14, 4, 11}},
                                   {{4, 2, 11}, {6, 2, 14}, {8, 7, 19}}},
                                  {{{0, 4, 16}, {6, 2, 19}, {8, 5, 24}, {14, 5, 21}},
                                   {{4, 2, 19}, {6, 2, 16}, {8, 6, 21}, {14, 5, 21}},
                                   {{4, 2, 17}, {6, 2, 14}, {8, 5, 17}, {14, 4, 19}},
                                   {{4, 2, 17}, {6, 2, 14}, {8, 7, 11}}}},
                      MB_[2][4] = {{{{2, 1, 12}, {4, 1, 15}, {6, 3, 19}, {10, 1, 19}, {12, 1, 17}, {14, 4, 20}},
                                    {{6, 1, 17}, {8, 1, 20}, {10, 3, 24}, {14, 4, 23}},
                                    {{4, 1, 19}, {6, 1, 17}, {8, 1, 14}, {10, 4, 11}},
                                    {{0, 1.5f, 14}, {2, 1.5f, 17}, {6, 3, 14}, {12, 1, 11}, {14, 2, 12}}},
                                   {{{2, 1, 12}, {4, 1, 16}, {6, 3, 19}, {10, 1, 21}, {12, 1, 19}, {14, 4, 21}},
                                    {{6, 1, 21}, {8, 1, 24}, {10, 3, 21}, {14, 4, 23}},
                                    {{4, 1, 23}, {6, 1, 19}, {8, 1, 17}, {10, 4, 14}},
                                    {{0, 1.5f, 12}, {2, 1.5f, 17}, {6, 3, 21}, {12, 1, 19}, {14, 2, 16}}}};
    auto under = [&](float n, float at = 0) {
      const float *c = at >= 14 ? nx : h;
      float best = n - 12;
      for (int k = 0; k < 4; k++)
        for (int o = -1; o < 3; o++) {
          float x = c[k] + 12 * o;
          if (x <= n - 3 && x > best) best = x;
        }
      return best;
    };
    if (theme || mambo)
      for (auto &n : (theme ? TH : MB_)[alt][q]) brass(T(n.s), n.len * S * .82f, {K + 12 + n.n, K + 12 + under(n.n, n.s), K + n.n}, theme ? .55f : .72f, 0);
    // the singer and the choir: "can-de-la!"
    static const Riff LD[2][4] = {{{{4, 2, 12}, {6, 2, 12}, {8, 2, 15}, {10, 5, 14}},
                                   {{2, 2, 10}, {4, 2, 14}, {6, 6, 10}},
                                   {{4, 2, 8}, {6, 2, 12}, {8, 2, 15}, {10, 5, 12}},
                                   {{2, 2, 11}, {4, 2, 14}, {6, 8, 11}}},
                                  {{{4, 2, 7}, {6, 2, 12}, {8, 2, 16}, {10, 5, 14}},
                                   {{2, 2, 12}, {4, 2, 9}, {6, 6, 12}},
                                   {{4, 2, 9}, {6, 2, 14}, {8, 2, 17}, {10, 5, 14}},
                                   {{2, 2, 11}, {4, 2, 14}, {6, 8, 7}}}};
    static const char *LV[] = {"da", "le", "ro", "mi", "ya", "ko", "ne", "la"};
    if (song) {
      int k = b * 3 + v;
      for (auto &n : LD[alt][q]) vox(T(n.s), n.len * S * 1.02f, K + 12 + n.n, 1.05f, LV[k++ % 8], 1.02f, 0, .05f);
    }
    if (coro && q < 2) {
      static const Riff CO[2][2] = {{{{4, 2, 12}, {6, 2, 12}, {8, 6, 15}}, {{2, 2, 12}, {4, 2, 17}, {6, 8, 15}}},
                                    {{{4, 2, 12}, {6, 2, 12}, {8, 6, 16}}, {{2, 2, 17}, {4, 2, 21}, {6, 8, 17}}}};
      int k = 0;
      static const char *CV[] = {"ka", "de", "la"};
      for (auto &n : CO[alt][q]) {
        gang(T(n.s), n.len * S * .95f, K + n.n, 1.0f, CV[k], 4);
        gang(T(n.s), n.len * S * .95f, K + under(n.n), .7f, CV[k++], 3);
      }
    } else if (coro && !mambo && in(b, 32, 48)) {
      static const Riff AD[2] = {{{0, 2, 19}, {2, 2, 23}, {4, 4, 26}, {10, 2, 23}, {12, 3, 20}}, {{2, 2, 19}, {4, 2, 17}, {6, 2, 14}, {8, 6, 11}}};
      for (auto &n : AD[q - 2]) wind(2, T(n.s), n.len * S * .9f, K + 12 + n.n + (alt && (n.n == 20 || n.n == 11)), .75f, -.2f);
    }
    if (out_) {
      static const Riff EN[4] = {{{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                                 {{0, 1, 11}, {4, 1, 14}, {6, 1, 17}, {8, 1, 19}},
                                 {{0, 1, 12}, {2, 1, 12}, {6, 1, 15}, {8, 1, 14}, {12, 1, 12}},
                                 {{0, 1.5f, 19}, {4, 3, 24}}};
      for (auto &n : EN[q]) {
        float m = n.n + (alt && n.n == 15 ? 1 : 0);
        brass(T(n.s), n.len * S, {K + 12 + m, K + m}, .8f);
        piano(T(n.s), S * 1.5f, K + 12 + m, .8f);
        piano(T(n.s), S * 1.5f, K + m, .8f);
        bass(B_UPRIGHT, T(n.s), S * 1.6f, fold(K + m), 1);
        hit(D_TIMB2, T(n.s), .5f, .3f);
      }
      if (q == 3) {
        hit(D_CRASH, T(4), .8f);
        gang(T(4), .3f, K + 12, 1, "ei");
      }
    }
  }
  static float fold(float m) {
    while (m > 40) m -= 12;
    while (m < 29) m += 12;
    return m;
  }
  void dembow(int v, int b) {
    K = v % 4 == 1 ? 45 : 42;
    sw = 0;
    static const float P[2][4][4] = {{{0, 3, 7, 12}, {-4, 0, 3, 8}, {3, 7, 10, 15}, {-2, 2, 5, 10}},
                                     {{0, 3, 7, 12}, {5, 8, 12, 17}, {-4, 0, 3, 8}, {-5, -1, 2, 7}}};
    const auto &pr = P[v / 2 & 1];
    const float *h = pr[b % 4];
    const bool intro = b < 4, verse = in(b, 4, 12) || in(b, 20, 28), hook = in(b, 12, 20) || in(b, 32, 44), brk = in(b, 28, 32);
    const int q = b % 4;
    if (!intro && !(brk && b < 30)) {
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .95f);
      line("...x..x....x..x.", D_SNARE, .55f);
      line("...x..x....x..x.", D_TIMB1, .30f, .2f);
    }
    if (b >= 2) line("x.x.x.x.x.x.x.x.", D_HAT, .26f, .2f);
    if (hook) line("..x...x...x...x.", D_SHAKER, .3f, -.3f);
    if (b % 8 == 7) line("..........xxxxxx", D_TIMB2, .5f, .3f);
    if (b >= 36 && hook)
      for (int s : {2, 5, 13}) brass(T((float)s), S * .8f, {K + 12 + h[1], K + 12 + h[2]}, .40f);
    if (b == 4 || b == 12 || b == 20 || b == 32) hit(D_CRASH, 0, .45f);
    if (!intro && !brk)
      for (auto &n : Riff{{0, 2.6f, 0}, {3, 2.6f, 0}, {6, 1.6f, 0}, {8, 2.6f, 0}, {11, 2.6f, 7}, {14, 1.6f, 12}}) {
        float m = h[0] + (n.n == 7 ? h[2] - h[0] : n.n);
        bass(B_SYNTH, T(n.s), n.len * S, K - 12 + m + (K - 12 + m < 28 ? 12 : 0), .95f);
      }
    for (int i = 0; i < 16; i += 2) {
      static const int8_t o[8] = {0, 2, 1, 2, 3, 2, 1, 2};
      float m = K + 24 + h[o[i / 2]];
      if (!(i & 1))
        synth(TR_KEYS, T((float)i), S * .8f, m, (hook ? .26f : .36f) * (i % 8 == 0 ? 1.2f : 1), i & 4 ? .4f : -.4f,
              {.003f, .16f, 500, 3600, 9, 1.4f, .008f, 0, 0, 0, 2});
    }
    if (hook || brk) strings(0, S * 16, {K + 12 + h[0], K + 12 + h[1], K + 12 + h[2]}, .26f, .10f);
    static const Riff ME[4] = {{{0, 3, 12}, {3, 3, 15}, {6, 2, 14}, {8, 3, 12}, {11, 4, 10}},
                               {{0, 3, 12}, {3, 3, 15}, {6, 2, 17}, {8, 7, 15}},
                               {{0, 3, 19}, {3, 3, 17}, {6, 2, 15}, {8, 3, 17}, {11, 4, 15}},
                               {{0, 3, 14}, {3, 3, 12}, {6, 2, 10}, {8, 7, 14}}};
    if (hook) {
      int k = b;
      static const char *VW[] = {"da", "le", "ma", "ya", "mu"};
      for (auto &n : ME[q]) {
        float m = n.n;
        if (q == 3 && (v / 2 & 1)) m = m == 12 ? 11 : m == 10 ? 7 : m;
        vox(T(n.s), n.len * S * .95f, K + 12 + m, .85f, VW[k++ % 5], 1.02f);
        synth(TR_LEAD, T(n.s), n.len * S * .9f, K + 24 + m, .30f, .2f, {.01f, .08f, 700, 3900, 2, 1.2f, .010f, .004f, 0, 0, 3});
      }
    }
    static const char *RP[] = {"d'ale k'on la k'aye mami, s'ube el v'olumen", "la n'oCe es l'arga, i la l'una nos m'ira",
                               "n'ueva y'ork no d'uerme, el b'ajo ret'umba",  "kand'ela en la r'adio, k'andela en la r'umba",
                               "m'ueve los p'ies, k'e la s'ala se pr'ende",   "d'esde el pu'ente se 've la siud'ad enSend'ida",
                               "s'uave, s'uave, ke n'adie se v'aya",          "b'aila komig'o, asta k'e salga el s'ol"};
    if (verse) fit(T(.5f), 14.5f * S, RP[(b + v) % 8], {v % 4 == 1 ? 138.f : 215.f, v % 4 == 1 ? 1 : 1.15f, 1, .05f, 1.4f}, .66f);
    if (hook && q == 3)
      for (int i : {8, 11, 14}) gang(T((float)i), .16f, K + 7, .7f, "ei", 4);
    if (brk && b == 31) riser(0, S * 16, .4f);
    if (b == 43) gang(T(8), .5f, K + 12 + h[0], .9f, "ei");
  }

  // ---- BLUE HOUR: brushes, a walking bass and a horn with a sock in it ----
  void blue(int v, int b) {
    struct C {
      float root;
      int8_t t[4];
    };
    static const C DM = {0, {15, 19, 22, 26}}, BM = {-3, {15, 19, 21, 24}}, BB = {-4, {12, 15, 19, 26}}, A7 = {-5, {17, 23, 27, 32}},
                   FM = {3, {18, 22, 25, 29}}, B13 = {-4, {18, 22, 24, 29}}, EB = {1, {17, 20, 24, 27}}, A9 = {-5, {17, 20, 23, 26}},
                   GM = {5, {20, 24, 27, 31}}, C13 = {-2, {20, 24, 26, 31}}, FJ = {3, {19, 22, 26, 29}}, EM = {2, {17, 20, 24, 26}};
    static const C *CH[2][8][2] = {{{&DM, &DM}, {&BM, &BM}, {&BB, &BB}, {&A7, &A7}, {&DM, &DM}, {&FM, &B13}, {&EB, &EB}, {&A9, &A9}},
                                   {{&GM, &GM}, {&C13, &C13}, {&FJ, &FJ}, {&DM, &DM}, {&EM, &EM}, {&A9, &A9}, {&DM, &DM}, {&A7, &A7}}};
    K = (int[]){38, 36, 41, 39}[v % 4];
    const int part = b / 8, q = b % 8, B_ = part == 2;
    const bool end = b == 31;
    const C *c0 = end ? &DM : CH[B_][q][0], *c1 = end ? &DM : CH[B_][q][1], *n0 = CH[(b + 1) / 8 % 4 == 2][(b + 1) % 8][0];
    const float beat = S * 4;
    auto W = [&](float x) {
      float i = floorf(x), f = x - i;
      return (i + (f < .5f ? f * 1.333f : .667f + (f - .5f) * .667f)) * beat + r.r(-.006f, .006f);
    };
    for (int i = 0; i < 4; i++) {
      hit(D_SWISH, W((float)i) - .03f, i & 1 ? .34f : .22f, i & 1 ? .35f : -.35f, 1, beat);
      hit(D_RIDE, W((float)i), i & 1 ? .20f : .15f, .4f);
      if (i & 1) {
        hit(D_RIDE, W(i + .5f), .12f, .4f);
        hit(D_HAT, W((float)i), .16f, -.2f);
        hit(D_TAP, W((float)i), .28f);
      } else if (r.chance(.25f))
        hit(D_TAP, W(i + .5f), .14f);
      hit(D_KICK, W((float)i), i ? .10f : .20f);
    }
    if (q == 7) {
      hit(D_TAP, W(3.5f), .35f);
      hit(D_TAP, W(3), .3f);
    }
    if (b % 16 == 0) hit(D_CRASH, 0, .16f, .5f);
    // bass: two to the bar at first, then it goes for a walk
    const bool walk = part >= 1;
    if (!walk) {
      bass(B_UPRIGHT, W(0), beat * 1.9f, low(K + c0->root), .9f);
      bass(B_UPRIGHT, W(2), beat * 1.5f, low(K + (c1 != c0 ? c1->root : c0->root + 7)), .8f);
      if (q & 1) bass(B_UPRIGHT, W(3.5f), beat * .4f, low(K + n0->root) - 1, .55f);
    } else {
      float a = low(K + c0->root), z = low(K + n0->root), t3 = (float)c0->t[0] - c0->root - 12, f5 = 7;
      if (c0 == &BM || c0 == &EM) f5 = 6, t3 = 3;
      float w[4] = {a, a + t3, a + f5, z + (z > a ? -1 : 1)};
      if (c1 != c0) {
        w[2] = low(K + c1->root);
        w[1] = a + f5;
      }
      if (b & 1 && c1 == c0) std::swap(w[1], w[2]);
      for (int i = 0; i < 4; i++) bass(B_UPRIGHT, W((float)i), beat * .93f, w[i], i ? .82f : .95f);
      if (r.chance(.3f)) bass(B_UPRIGHT, W(1.5f), beat * .3f, w[1], .4f);
    }
    // the tune, relative to D
    static const Riff AT[8] = {{{0, 1.5f, 31}, {1.5f, .5f, 34}, {2, 1.9f, 38}},
                               {{0, 1, 36}, {1, .5f, 34}, {1.5f, .5f, 31}, {2, 1.9f, 33}},
                               {{0, 1.5f, 31}, {1.5f, .5f, 27}, {2, 1.8f, 26}},
                               {{1, .5f, 27}, {1.5f, .5f, 29}, {2, 1, 32}, {3, .9f, 31}},
                               {{0, 1.5f, 27}, {1.5f, .5f, 31}, {2, 1.9f, 36}},
                               {{0, 1, 34}, {1, .5f, 37}, {1.5f, .5f, 34}, {2, 1, 32}, {3, .9f, 29}},
                               {{0, .5f, 32}, {.5f, 2.9f, 36}},
                               {{0, 2, 31}, {3, .5f, 29}, {3.5f, .5f, 26}}},
                      BT[8] = {{{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 39}},
                               {{0, 1, 38}, {1, .5f, 36}, {1.5f, .5f, 34}, {2, 1.9f, 31}},
                               {{0, 1.5f, 34}, {1.5f, .5f, 38}, {2, 1.9f, 41}},
                               {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 36}, {2, 1.8f, 31}},
                               {{0, 1.5f, 32}, {1.5f, .5f, 36}, {2, 1.9f, 41}},
                               {{0, 1, 39}, {1, .5f, 38}, {1.5f, .5f, 35}, {2, 1, 32}, {3, .9f, 31}},
                               {{0, 3.2f, 36}},
                               {{2, .9f, 31}, {3, .9f, 35}}};
    // electric piano, never on the beat for long
    const int who = v & 1 ? (B_ ? 0 : 1) : (B_ ? 1 : 0);
    const bool solo = v % 3 == 2 && part < 2;
    const Riff &tune = B_ ? BT[q] : AT[q];
    auto rub = [&](float m) {
      if (!solo)
        for (auto &n : tune) {
          float d = fabsf(m - n.n + (who == 1 ? 12 : 0));
          if (d == 1 || d == 13) return true;
        }
      return false;
    };
    auto comp = [&](float x, float len_, const C *c, float g) {
      if (c == c0 && c1 != c0 && x < 2) len_ = std::min(len_, 1.95f - x);
      for (int i = 0; i < 4; i++)
        if (!rub(c->t[i])) rhodes(W(x) + i * .009f, len_ * beat, K + c->t[i], g, -.4f + i * .2f);
    };
    switch ((b * 5 + v) % 4) {
      case 0:
        comp(0, 1.4f, c0, .34f);
        comp(1.5f, c1 != c0 ? .4f : 2.2f, c0, .26f);
        break;
      case 1:
        comp(.5f, 1.4f, c0, .30f);
        comp(2.5f, 1.3f, c1, .28f);
        break;
      case 2:
        comp(0, 3.6f, c0, .30f);
        break;
      default:
        comp(1, .4f, c0, .24f);
        comp(1.5f, 1, c0, .28f);
        comp(3.5f, .9f, n0, .25f);
    }
    if (c1 != c0) comp(2, 1.6f, c1, .28f);
    if (!solo) {
      if (!(q == 7 && b == 31))
        for (auto &n : tune) {
          const float m = K + n.n - (who == 1 ? 12 : 0), late = part && n.len >= 1 && r.chance(.4f) ? .16f * beat : 0;
          if (late > 0 || (n.s > 0 && n.len > 1.6f && r.chance(.5f))) wind(who, W(n.s) + late - .085f, .08f, m - 1, .5f, who ? .15f : -.12f);
          wind(who, W(n.s) + .015f + late, n.len * beat * .96f - late, m, .80f * (n.s == floorf(n.s) ? 1 : .88f), who ? .15f : -.12f);
        }
      else
        wind(who, W(0), beat * 3.6f, K + 24 + (who ? -12 : 0) + 12, .7f);
    }
    // the vibraphone fills the gaps, or takes a chorus
    if (solo) {
      Rng z(v * 131 + b);
      int k = z.i(4);
      for (float x = z.chance(.3f) ? .5f : 0; x < 4; x += z.chance(.75f) ? .5f : 1) {
        const C *c = x < 2 ? c0 : c1;
        k = std::max(0, std::min(7, k + (z.chance(.55f) ? 1 : -1) * (1 + (z.chance(.2f) ? 1 : 0))));
        float m = K + 12 + c->t[k % 4] + 12 * (k / 4);
        vibes(W(x), beat * .8f, m, .5f * z.r(.7f, 1), .2f);
      }
    } else if (q == 3 || q == 7) {
      for (int i = 0; i < 4; i++) vibes(W(2 + i * .5f), beat, K + 24 + c1->t[i], .26f, .35f);
    }
  }
  static float low(float m) {
    while (m > 46) m -= 12;
    while (m < 31) m += 12;
    return m;
  }

  // ---- CHATTER: a host who knows everything, callers who know better ----
  void chatter(int v, int b) {
    static const char *HOST[] = {"y'ou ar 'on DU 'Er, 'ei Em s'evUn s'evUnti",
                                 "l'et mi t'el yu s'UmTIN UbaUt p'IjUnz",
                                 "n'obUdi p'arks In DIs t'aun, DeI jUst g'iv Up",
                                 "aI h'Ad U b'eigUl t'udei, 'End aI w'ept",
                                 "DU br'IJ Iz k'lozd, DU t'UnUl Iz k'lozd, st'ei h'oum",
                                 "w'Uts yOr p'oint, k'OlUr, w'i hAv ten s'ekUndz",
                                 "DU r'ent Iz t'u h'ai, 'End so Iz mai s'IstUr",
                                 "aI sei: m'or hidrUnts, l'es bUroukrUsi",
                                 "k'Olz! aI w'ont k'Olz! nU wUn Iz l'IsUnIN"},
                      *CALL[] = {"h'ai, l'oN taim l'IsUnUr, f'Rst taim k'OlUr",
                                 "D'e tuk mai k'ar, 'End D'en Dei tuk mai sp'at",
                                 "d'id yu s'i DU g'ai 'on DU skeitbOrd, UnbEl'ivUbUl",
                                 "D'er Iz st'im k'UmIN 'aut Ov mai str'it",
                                 "aI w'Ont mai m'UNi b'Ak frUm DU h'at d'Og m'An",
                                 "'Its DU sk'eitUrz, 'Its Olweiz DU sk'eitUrz",
                                 "'ei, aI d'raiv U k'Ab, d'ont t'Ok t'u mi UbaUt tr'AfIk",
                                 "h'Elou? 'Am aI 'on? h'Elou?"};
    const float L_ = 3.2f;
    const int n = b + v * 30;
    const bool caller = b % 3 == 1;
    if (b == 0) {
      jingle(ST_CHATTER, .1f);
      say(2.1f, "C'AtUr s'evUn s'evUnti", {118, .96f, 1, .03f, 1.4f}, .9f);
      return;
    }
    if (caller) {
      Rng z(n * 7 + 1);
      float f = z.chance(.5f) ? z.r(190, 260) : z.r(105, 160);
      hit(D_RIM, .05f, .25f);
      say(.25f, CALL[(n / 3) % 8], {f, f > 180 ? 1.16f : .97f + z.r(-.05f, .08f), 1.08f, .08f, 1.7f}, .72f);
    } else
      say(.1f, HOST[(n * 5 + b / 3) % 9], {112, .94f, 1.12f, .03f, 1.6f}, .95f);
    if (b % 6 == 5)
      for (int i = 0; i < 5; i++) vox(L_ - 1.3f + i * .17f, .10f, 48 - i, .5f, "ha", .95f);  // he laughs at his own jokes
  }

  // ---- between the tunes ----
  // The station's four notes, sung in three parts.
  void jingle(int st, float t) {
    static const float N[ST_N][5] = {{}, {0, 3, 5, 7, 12}, {0, 7, 5, 9, 12}, {0, 4, 7, 4, 12}, {0, 3, 8, 7, 12}, {0, 2, 7, 11, 14}, {0, 5, 4, 7, 5}, {}};
    static const char *V[5] = {"da", "la", "wi", "du", "ya"};
    const float *n = N[st], g = st == ST_BLUE ? .34f : .20f;
    for (int i = 0; i < 5; i++) {
      float d = i == 4 ? g * 4 : g * .95f, b = (st == ST_BLUE ? 53 : 57) + n[i];
      for (float iv : {0.f, i & 1 ? 3.f : 4.f, 7.f}) vox(t + i * g, d, b + iv, .55f, V[i], iv > 0 ? 1.12f : 1, -.4f + iv * .11f, .06f);
      bell_(t + i * g, b + 24, .16f);
    }
  }
  void bell_(float t, float m, float v) {
    Out o = out(TR_LEAD, t, 1.1f, v, .1f);
    partial(o, hzOf(m), 4, .6f, .2f, .9f);
    partial(o, hzOf(m) * 2.76f, 9, .3f, .2f, .9f);
    partial(o, hzOf(m) * 5.4f, 16, .16f, .2f, .9f);
  }
  void talk(int st, int v, int b) {
    static const char *W1[ST_N][3] = {
        {},
        {"y'ou, D'Is Iz kr'eit n'ainti TR'i", "kr'eit d'IgIN, Ol n'ait l'ON, 'ou y'e:", "n'ainti TR'i s'evUn, k'ip It sp'InIN"},
        {"m'IrUrb'Ol! n'ainti n'ain w'Un!", "DU l'aits Ar 'on, 'End yu Ar d'AnsIN", "st'ei 'on DU fl'or, wIT m'IrUrb'Ol"},
        {"g'UtUr r'eidio! t'Rn It 'Up!", "l'aud, f'Ast, 'End 'aut Ov t'un, g'UtUr r'eidio", "w'an 'ou w'Un, kOl y'or m'Um"},
        {"l'a k'ande:la! n'ob'enta i s'iete tr'es!", "k'e k'alor, k'e s'abor, l'a k'ande:la", "p'ara t'oda la s'iud'ad, l'a k'ande:la"},
        {"D'Is Iz DU bl'u 'aur", "It Iz l'eit, 'End yu Ar st'Il Uw'eik", "'eiti 'eit f'aiv, bl'u 'aur"},
        {"w'i Ar b'Ak In U m'omUnt", "DU w'eDUr, r'ein, m'eibi", "s'evUn s'evUnti, C'AtUr"},
        {}};
    static const Mouth::Voice VO[ST_N] = {{},
                                          {112, .95f, 1.05f, .05f, 1.7f},
                                          {248, 1.17f, 1.12f, .05f, 1.9f},
                                          {168, 1.02f, 1.3f, .14f, 2.0f},
                                          {128, .96f, 1.18f, .04f, 2.0f},
                                          {164, 1.12f, .76f, .16f, .8f},
                                          {112, .94f, 1.12f, .03f, 1.6f},
                                          {}};
    const int n = form(st, v).brk;
    const float bl = barLen(st, v);
    static const float LEAD[ST_N] = {0, .3f, .3f, .2f, .2f, .9f, .1f, 0};
    // a bed of drums and bass under the voice
    if (st == ST_CRATE) {
      K = 38;
      sw = .2f;
      line("x..x...x..x.....", D_KICK, .8f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (auto &q : Riff{{0, 3, 0}, {3, 2, 0}, {7, 2, -2}, {10, 3, 3}}) bass(B_FINGER, T(q.s), q.len * S * .9f, K + q.n, .6f);
    }
    if (st == ST_MIRROR) {
      K = 45;
      for (int i = 0; i < 16; i += 4) kick(T((float)i), .8f);
      line("..x...x...x...x.", D_OPEN, .3f);
      for (int i = 0; i < 16; i += 2) bass(B_DISCO, T((float)i), S * 1.4f, K - 12 + (i & 2 ? 12 : 0) + (b & 1 ? 3 : 0), .6f);
    }
    if (st == ST_GUTTER) {
      K = 45;
      line("x.....x.x.x.....", D_KICK, .7f);
      line("....x.......x...", D_SNARE, .6f);
      line("x.x.x.x.x.x.x.x.", D_HAT, .3f);
      for (int i = 0; i < 16; i += 2) power(T((float)i), S * 1.6f, K - (b & 1 ? 5 : 0), .5f, true);
    }
    if (st == ST_CANDELA) {
      K = 45;
      sw = 0;
      if (v & 1) {
        for (int i = 0; i < 16; i += 4) kick(T((float)i), .7f);
        line("...x..x....x..x.", D_SNARE, .45f);
      } else {
        line("....x.......x.x.", D_CONGA, .6f, -.3f);
        line("..x.x...x.x.x...", D_SHELL, .3f, .3f);
        bass(B_UPRIGHT, T(6), S * 5, 40, .8f);
        bass(B_UPRIGHT, T(12), S * 8, 33, .8f);
      }
    }
    if (st == ST_BLUE) {
      K = 38;
      const float beat = S * 4;
      for (int i = 0; i < 4; i++) hit(D_SWISH, i * beat, .25f, i & 1 ? .3f : -.3f, 1, beat);
      for (int i = 0; i < 4; i++) {
        static const int chordA[4] = {17, 20, 23, 26}, chordB[4] = {15, 19, 22, 26};
        rhodes(i * .02f, beat * 3.6f, K + (float)(b & 1 ? chordA[i] : chordB[i]), .28f, -.33f + i * .2f);
      }
      bass(B_UPRIGHT, 0, beat * 3, b & 1 ? 33 : 38, .7f);
    }
    const float d = n * bl;
    if (b == 0) {
      say(LEAD[st], W1[st][v % 3], VO[st], .95f);
      if (st != ST_BLUE) riser(0, std::min(1.4f, bl), .35f, true);
    }
    float jt = d - (st == ST_BLUE ? 3.4f : 2.3f), mid = st == ST_BLUE ? 99 : d * .42f;
    int jb = std::min(n - 1, (int)(jt / bl)), mb_ = (int)(mid / bl);
    if (b == jb) jingle(st, jt - jb * bl);
    if (b == mb_ && st != ST_CHATTER) say(mid - mb_ * bl, W1[st][(v + 1) % 3], VO[st], .8f);
  }

  // Writes bar b of version v and mixes it. Returns the number of stereo frames put into o.
  int bar(int st, int v, int b, std::vector<float> &o) {
    const Form f = form(st, v);
    const bool brk = b >= f.bars;
    const float bl = barLen(st, v);
    S = bl / 16;
    r = Rng((uint32_t)(st * 100003 + v * 1009 + b));
    nz = Hiss(r.next() | 1);
    kicks = 0;
    sweepTo = 9000;
    lift = 1;
    sw = 0;
    drums(st == ST_CRATE ? KIT_FUNK : st == ST_MIRROR ? KIT_CLUB : st == ST_GUTTER ? KIT_ROCK : st == ST_CANDELA ? (v & 1 ? KIT_DEM : KIT_LATIN) : KIT_JAZZ);
    if (brk)
      talk(st, v, b - f.bars);
    else
      switch (st) {
        case ST_CRATE:
          crate(v, b);
          break;
        case ST_MIRROR:
          mirror(v, b);
          break;
        case ST_GUTTER:
          gutter(v, b);
          break;
        case ST_CANDELA:
          if (v & 1)
            dembow(v, b);
          else
            salsa(v, b);
          break;
        case ST_BLUE:
          blue(v, b);
          break;
        default:
          chatter(v, b);
      }
    int n = (int)((b + 1) * (double)bl * SR) - (int)(b * (double)bl * SR);
    o.resize(n * 2);
    desk(st, v, brk, o.data(), n);
    shift(n);
    return n;
  }
  // The mixing desk: levels, effects and the broadcast compressor of each station.
  void desk(int st, int v, bool brk, float *o, int n) {
    struct Lv {
      float t[TRACKS], room, size, keep, damp, trim, wide;
    };  // trim: so that every station seems equally loud (measured, -15.5 LUFS). wide: how much is added to the difference between left and right
    static const Lv LV[ST_N] = {{},
                                {{.62f, .62f, .60f, .50f, .55f, .62f}, .16f, .5f, .55f, .5f, 1.0f, 1.6f},
                                {{.60f, .52f, .52f, .42f, .60f, .62f}, .24f, .8f, .72f, .4f, 1.09f, 1.3f},
                                {{.66f, .60f, .55f, .52f, .55f, .62f}, .14f, .6f, .62f, .45f, .78f, 0},
                                {{.62f, .72f, .60f, .5f, .55f, .62f}, .20f, .8f, .72f, .35f, 1.04f, 1.1f},
                                {{.60f, .66f, .62f, .5f, .74f, .55f}, .30f, 1, .80f, .45f, .96f, 1.3f},
                                {{.5f, .5f, .5f, .5f, .4f, 1.0f}, .05f, .4f, .4f, .6f, .93f, 0},
                                {}};
    const Lv &q = LV[st];
    verb.set(q.size, q.keep, q.damp);
    const float dl = 3 * S * SR;
    f3.set(11000, .7f);
    f4.set(11000, .7f);
    tilt[0].set(3400, .6f);
    tilt[1].set(3400, .6f);
    tilt[2].set(75, .7f);
    tilt[3].set(75, .7f);
    const bool swept = st == ST_MIRROR;
    float cut = swept ? sweepTo : 9000;
    int kk = 0;
    float kt = 99;
    for (int i = 0; i < n; i++) {
      float dr = L[TR_DRUM][i], dR = R[TR_DRUM][i], bs = (L[TR_BASS][i] + R[TR_BASS][i]) * .5f, kl = L[TR_KEYS][i], kr = R[TR_KEYS][i], gl = L[TR_GTR][i],
            gr = R[TR_GTR][i], ll = L[TR_LEAD][i], lr = R[TR_LEAD][i], vl = L[TR_VOX][i], vr = R[TR_VOX][i];
      float t = i / SR;
      kt += 1 / SR;
      while (kk < kicks && t >= kickT[kk]) {
        kt = 0;
        kk++;
      }
      float pump = 1 - (swept                       ? .62f
                        : st == ST_CRATE            ? .22f
                        : st == ST_CANDELA && v & 1 ? .35f
                                                    : 0) *
                           expf(-kt * (swept ? 7.5f : 12)) * std::min(1.f, kt * 300);
      lfo += 1 / SR;
      if (lfo > 1000) lfo -= 1000;
      if (st == ST_CRATE) {
        if (i % 32 == 0) {
          float w = .5f + .5f * osc(t / (S * 8));
          f1.set(520 + 1700 * w, 2.6f);
          f2.set(520 + 1700 * w, 2.6f);
        }
        gl = f1.bp(gl) * 2.2f + gl * .25f;
        gr = f2.bp(gr) * 2.2f + gr * .25f;
        dr = tanhf(dr * 1.7f) * .8f;
        dR = tanhf(dR * 1.7f) * .8f;
      }
      if (st == ST_GUTTER) {
        gl = ampL.run(gl, 15) * .52f;
        gr = ampR.run(gr, 15) * .52f;
      }
      if (swept || st == ST_BLUE) {
        float g = .35f + .45f * (.5f + .5f * osc(lfo * (st == ST_BLUE ? .11f : .31f)));
        for (int c = 0; c < 2; c++) {
          float &x = c ? kr : kl, y = x;
          for (float &a : ap[c]) {
            float z = y - g * a;
            float w = a + g * z;
            a = z;
            y = w;
          }
          x = x * .7f + y * .6f;
        }
      }  // a slow phaser on the electric piano
      dr *= q.t[TR_DRUM];
      dR *= q.t[TR_DRUM];
      bs *= q.t[TR_BASS];
      kl *= q.t[TR_KEYS];
      kr *= q.t[TR_KEYS];
      gl *= q.t[TR_GTR];
      gr *= q.t[TR_GTR];
      ll *= q.t[TR_LEAD];
      lr *= q.t[TR_LEAD];
      vl *= q.t[TR_VOX];
      vr *= q.t[TR_VOX];
      if (st == ST_CHATTER) {
        float x = tanhf((vl + vr) * .8f);
        if (i == 0) {
          f1.set(320, .8f);
          f2.set(3100, .8f);
        }
        x = f2.lp(f1.hp(x)) + .004f * nz() + .0012f * osc(lfo * 120);
        vl = vr = x;
      }
      float under = brk && st != ST_CHATTER ? .42f : 1, mu = pump * under, bl_ = bs * mu + kl * mu + gl * mu + ll * mu,
            br_ = bs * mu + kr * mu + gr * mu + lr * mu;
      if (swept) {
        if (i % 32 == 0) {
          f5.set(cut, 1.3f);
          f6.set(cut, 1.3f);
        }
        if (cut < 8800) {
          bl_ = f5.lp(bl_);
          br_ = f6.lp(br_);
        }
      }
      float send = (kl + kr + ll + lr) * .5f * mu + (vl + vr) * .6f + (dr + dR) * .16f + (gl + gr) * .12f * (st != ST_GUTTER), eL = echoL.get(dl),
            eR = echoR.get(dl);
      echoL.put((ll + vl) * .30f + eR * .34f);
      echoR.put((lr + vr) * .30f + eL * .34f);
      float ek = st == ST_GUTTER || st == ST_CHATTER ? .12f : .38f, wl = 0, wr = 0;
      verb.run(send * q.room, wl, wr);
      float x = dr + bl_ + vl + eL * ek + wl, y = dR + br_ + vr + eR * ek + wr;
      const float side = (x - y) * .5f * q.wide;
      x += side;
      y -= side;
      // broadcast sound: everything ridden to the same loudness, then a soft ceiling
      float e2 = (x * x + y * y) * .5f;
      rms += (e2 - rms) * (e2 > rms ? .00012f : .00003f);
      if (i % 32 == 0) {
        float want = clampf(.20f * lift / sqrtf(rms + 1e-5f), .30f, 3.2f);
        agc += (want - agc) * .004f;
      }
      x *= agc;
      y *= agc;
      x += .55f * tilt[0].hp(x) - .28f * tilt[2].lp(x);
      y += .55f * tilt[1].hp(y) - .28f * tilt[3].lp(y);
      float pk = std::max(fabsf(x), fabsf(y)) * lim;
      if (pk > .82f)
        lim *= 1 - .05f * std::min(1.f, pk - .82f);
      else
        lim += (1 - lim) * .0001f;
      o[i * 2] = tanhf(f3.lp(x * lim) * 1.05f) * .90f * q.trim;
      o[i * 2 + 1] = tanhf(f4.lp(y * lim) * 1.05f) * .90f * q.trim;
    }
  }
  // Where station st is at time t (seconds since the world began): which version of the tune, which bar and how far into it.
  static void tune(int st, double t, int &v, int &b, double &into) {
    double all = 0;
    for (int i = 0; i < 4; i++) {
      Form f = form(st, i);
      all += (f.bars + f.brk) * (double)barLen(st, i);
    }
    t = fmod(t, all * 3);
    if (t < 0) t += all * 3;
    v = 0;
    for (;;) {
      Form f = form(st, v);
      double d = (f.bars + f.brk) * (double)barLen(st, v);
      if (t < d) {
        b = (int)(t / barLen(st, v));
        into = t - b * (double)barLen(st, v);
        return;
      }
      t -= d;
      v++;
    }
  }
};
// ---- on the air --------------------------------------------------------------
// The studio works on its own thread and hands finished blocks over through a ring that needs no lock. Stations keep to the clock whether anybody listens or
// not, so coming back finds the tune further on.
struct Radio {
  enum { BLK = 1024, QN = 160 };
  struct Blk {
    int serial, n;
    float s[BLK * 2];
  };
  std::unique_ptr<Blk[]> q{new Blk[QN]};
  std::atomic<uint32_t> head{0}, tail{0};
  std::atomic<int> want{0};
  std::atomic<bool> quit{false};
  std::atomic<double> clock{0};
  std::thread th;
  bool live = false;
  bool first = true;
  double boot = 0;  // want: station in the low byte, a serial number above it
  std::unique_ptr<Band> band;
  int have = 0, v = 0, b = 0;
  std::vector<float> bar;
  size_t at = 0;
  double spent = 0;
  // Studio side: makes and queues one block. Returns false when there is nothing to do.
  bool pump() {
    const int w = want.load(std::memory_order_acquire), st = w & 255;
    if (st == ST_OFF || st == ST_TAPE) return false;
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return false;
    if (w != have) {
      have = w;
      if (!band) band.reset(new Band);
      band->wipe();
      static const int8_t LEAD[ST_N] = {0, 14, 28, 26, 30, 0, 0, 0};
      double into, now = clock.load() + st * 61.7;
      Band::tune(st, now + boot, v, b, into);
      if (first && LEAD[st]) {
        boot += (LEAD[st] - b) * (double)Band::barLen(st, v) - into;
        Band::tune(st, now + boot, v, b, into);
      }
      first = false;  // the very first tune comes on just before its chorus
      band->bar(st, v, b, bar);
      at = std::min(bar.size() / 2, (size_t)(into * 44100));
    }
    if (at >= bar.size() / 2) {
      Band::Form f = Band::form(st, v);
      if (++b >= f.bars + f.brk) {
        b = 0;
        v = (v + 1) % 12;
      }
      band->bar(st, v, b, bar);
      at = 0;
    }
    Blk &o = q[h % QN];
    o.serial = w;
    o.n = (int)std::min<size_t>(BLK, bar.size() / 2 - at);
    memcpy(o.s, &bar[at * 2], o.n * 2 * sizeof(float));
    at += o.n;
    head.store(h + 1, std::memory_order_release);
    return true;
  }
  void start(double t0) {
    boot = t0;
    live = true;
    th = std::thread([this] {
      while (!quit)
        if (!pump()) std::this_thread::sleep_for(std::chrono::milliseconds((want & 255) == ST_OFF ? 30 : 8));
    });
  }
  void stop() {
    quit = true;
    if (th.joinable()) th.join();
  }
  // Listener side, audio thread only.
  int pos = 0;
  float c[2] = {}, p[2] = {}, fr = 0, on = 0;
  bool dry = true;
  bool fetch() {
    const int w = want.load(std::memory_order_relaxed);
    for (;;) {
      uint32_t t = tail.load(std::memory_order_relaxed);
      if (t == head.load(std::memory_order_acquire)) return false;
      Blk &k = q[t % QN];
      if (k.serial != w || pos >= k.n) {
        pos = 0;
        tail.store(t + 1, std::memory_order_release);
        continue;
      }
      c[0] = k.s[pos * 2];
      c[1] = k.s[pos * 2 + 1];
      pos++;
      return true;
    }
  }
  void read(float *l, float *r, int n, float step) {
    if (!live)
      while (pump()) {
      }
    for (int i = 0; i < n; i++) {
      fr += step;
      while (fr >= 1) {
        fr -= 1;
        p[0] = c[0];
        p[1] = c[1];
        if (!fetch()) {
          dry = true;
          c[0] *= .98f;
          c[1] *= .98f;
        } else if (dry) {
          dry = false;
          on = 0;
        }
      }
      on += (1 - on) * .002f;
      l[i] = (p[0] + (c[0] - p[0]) * fr) * on;
      r[i] = (p[1] + (c[1] - p[1]) * fr) * on;
    }
  }
};
// ---- everything the ear needs to know ----------------------------------------
// Filled once a picture from the Snap on screen (45g_ears) and handed to the audio thread whole.
struct Scene {
  // on the board: speed over the ground, which ground, grinding, flying
  float roll = 0, grind = 0, grindMetal = 1, air = 0;
  int under = 0;
  // things that stand somewhere: loudness and side
  float hydrant = 0, hydrantPan = 0, fountain = 0, fountainPan = 0, steam = 0, steamPan = 0, boom = 0, boomPan = 0, works = 0, worksPan = 0, subway = 0,
        crowdPan = 0;
  struct Chat {
    uint32_t key = 0;
    bool high = false;
    float gain = 0, pan = 0;
  } chat[2];
  // the air: traffic hum, murmur, park, river, weather
  float hum = 1, crowd = 0, birds = 0, pigeons = 0, gulls = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, wet = 0, day = 1,
        core = 1;
  RideIn ride[7];
  SirenIn siren[3];
  float rotor = 0, rotorPan = 0, rotorDop = 1, rotorNear = 0, fire = 0,
        firePan = 0;  // the police helicopter: loudness, side, doppler, 1 when it hangs right overhead; the nearest burning car
  float wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f;  // metres to the facades around the listener; how much of the sky line is closed
  float inside = 0, radio = 0, radioPan = 0, radioDull = 0,
        theme = 0;  // inside: 1 in a shut car. radio: how loud the car's set is from here. theme: the tape as music of the title, from no place at all
  float slow = 1, tape = 1, master = .85f;  // pitch of the world in slow motion, speed of the music
};
struct Post {
  Scene s[3];
  std::atomic<int> mid{1};
  int back = 0, front = 2;
  Scene &put() { return s[back]; }
  void send() { back = mid.exchange(back | 4, std::memory_order_acq_rel) & 3; }
  const Scene &get() {
    if (mid.load(std::memory_order_relaxed) & 4) front = mid.exchange(front, std::memory_order_acq_rel) & 3;
    return s[front];
  }
};  // three copies: the writer and the reader each own one, the freshest waits in the middle

struct Mixer {
  static constexpr float SR = 44100;
  enum { CH = 32, VN = 56, QN = 256, RIDES = 7, ECHO = 65536, LINES = 8, HALL = 8192 };
  struct Ev {
    int sfx, var;
    float vol, pan, pitch, dull;
    int wait;
    bool near;
  };
  struct Voice {
    const float *d = nullptr;
    int n = 0, wait = 0;
    float pos = 0, step = 1, gl = 0, gr = 0, last = 0, a = 1, lp = 0, echo = 0;
    bool near = false;
  };  // near: at the listener's own place, never muffled by the car around him
  Ev ring[QN];
  std::atomic<uint32_t> head{0}, tail{0};
  Post post;
  Radio radio;
  std::atomic<bool> music{true};
  std::atomic<int> station{0};
#ifdef __APPLE__
  AudioUnit unit = nullptr;
#elif defined(_WIN32)
  WinWave wave;
#endif
  std::vector<Wave> bank[SX_N];
  std::atomic<bool> up[SX_N] = {}, songUp{false}, talkUp{false};
  Wave song, babble[4];
  // state owned by the audio thread
  Scene in;
  Voice vs[VN];
  Hiss nz{12345};
  int turn[SX_N] = {};
  float g[12] = {}, surf[6] = {1}, sSpeed = 0, sPan = 0, sTape = 1, sCut = .3f, dist[2] = {}, next[2] = {.4f, .4f}, wheel = 0, grit[2] = {}, slip = 0, popL = 0,
        popR = 0, punch = 0, duck = 1, duck0 = 1, lfo[6] = {}, hornT = 6, lim = 1, brown = 0, pink = 0;
  double pos = 0;
  Svf fr[6], fg[9], fw[6], fc[6], fm[3], fair;
  float drift[6] = {}, chat[6] = {}, hall[LINES][HALL] = {}, hallLp[LINES] = {}, hallAt[LINES] = {}, hallT = 0;
  int hallW = 0;
  Svf rumble[2];
  Ride ride[RIDES];
  Siren siren[3];
  struct Amb {
    float hum = 0, crowd = 0, crowdPan = 0, leaves = 0, water = 0, crickets = 0, wind = 0, fall = 0, rain = 0, roof = 0, steam = 0, steamPan = 0, inside = 0,
          street = .5f, sub = 0, heli = 0, hydPan = 0, founPan = 0, radio = 0, radioPan = 0, radioDull = 0;
  } am;
  float talk[2] = {}, talkPan[2] = {};
  uint32_t talkKey[2] = {};
  double talkPos[2] = {}, babPos = 0;
  Svf fa[16], fb[8], fh[3], ff[3];
  float gust = 0, gustT = 0, bug[3] = {}, bugT[3] = {}, bugG[3] = {}, roll2 = 0, subT = 20, subE = 0, rail = 0, heliT = 70, heliE = 0, heliP = 0, blade = 0,
        tailR = 0, turb = 0, rotG = 0, rotP = 0, rotD = 1, rotN = 0, fireG = 0, fireP = 0, spark = 0, themeG = 0, birdT[3] = {2, 3, 4}, workT = 3, barkT = 25,
        ferryT = 30, thunT = 20, farT = 12, farE = 0, farP = 0, inL[2] = {}, inR[2] = {}, tuneE = 0, tuneP = 0, rl1[2] = {}, rr1[2] = {}, mGain = 0,
        was[2] = {}, gone[2] = {};
  int heard = 0, workKind = 0;
  std::vector<float> echo = std::vector<float>(ECHO, 0.f);
  uint32_t ew = 0;
  float eTap[6] = {9000, 9000, 9000, 9000, 9000, 9000}, eGain[6] = {}, eLp = 0;

  float uni() { return .5f + .5f * nz(); }
  // Start a one-shot. If every voice is busy the one nearest its end is replaced and its last sample fades out instead of clicking.
  void spawn(int t, float vol, float pan, float pitch, int wait = 0, int var = -1, float dull = 0, bool near = false) {
    if (t < 0 || t >= SX_N || vol < .004f || !up[t].load(std::memory_order_acquire) || bank[t].empty()) return;
    const Wave &w = bank[t][var >= 0 ? var % bank[t].size() : (turn[t] = (turn[t] + 1 + (nz() > .3f)) % (int)bank[t].size())];
    Voice *b = &vs[0];
    float best = 1e9f;
    for (auto &v : vs) {
      float left = v.d ? (v.n - v.pos) / v.step : -1;
      if (left < best) {
        best = left;
        b = &v;
      }
    }
    if (b->d) {
      popL += b->last * b->gl;
      popR += b->last * b->gr;
    }
    static const float loudEcho[] = {1.f, .8f, .55f, .30f, .25f};
    if (vol > .3f)
      punch = std::max(punch, sat(vol * (t == SX_BOOM                      ? 1.3f
                                         : t == SX_CRASH                   ? .9f
                                         : t == SX_SHOT || t == SX_SMG     ? .55f
                                         : t == SX_THUNDER || t == SX_BAIL ? .5f
                                                                           : 0)));  // the rest of the world steps back for a moment
    *b = Voice();
    b->d = w.data();
    b->n = (int)w.size() - 1;
    b->step = clampf(pitch, .2f, 3);
    b->wait = wait;
    b->gl = vol * (pan > 0 ? 1 - .75f * pan : 1);
    b->gr = vol * (pan < 0 ? 1 + .75f * pan : 1);
    b->a = 1 - .95f * sqrtf(sat(dull));
    b->near = near;
    b->echo = t == SX_BOOM                                                         ? loudEcho[0]
              : t == SX_SHOT || t == SX_SMG                                        ? loudEcho[1]
              : t == SX_CRASH || t == SX_BACKFIRE                                  ? loudEcho[2]
              : t == SX_SCREAM || t == SX_WHISTLE || t == SX_GLASS || t == SX_RICO ? loudEcho[3]
                                                                                   : 0;
  }
  // Sound of urethane on each surface: three noise bands (Hz, gain), loose grit, and the seams that go by underneath.
  struct Ground6 {
    float f0, a0, f1, a1, f2, a2, grit, seam, hit, tone;
  };
  static const Ground6 &under(int i) {
    static const Ground6 t[6] = {{165, .62f, 700, .80f, 2300, .40f, .55f, 0, 0, 1},
                                 {120, .66f, 480, .46f, 1800, .13f, .12f, 1.52f, 1.35f, 1},
                                 {140, .66f, 640, .60f, 2200, .26f, .30f, .285f, .62f, 1.35f},
                                 {96, 1.35f, 290, .80f, 1300, .10f, .06f, 1.22f, .45f, .72f},
                                 {240, .50f, 1250, .60f, 4100, .34f, .15f, 0, 0, 1},
                                 {150, .60f, 820, .80f, 2500, .42f, .60f, .215f, .36f, 1.2f}};
    return t[i];
  }

  void render(float *L, float *Rr, int n) {
    in = post.get();
    uint32_t tl = tail.load(std::memory_order_relaxed), hd = head.load(std::memory_order_acquire);
    for (; tl != hd; tl++) {
      const Ev &e = ring[tl % QN];
      spawn(e.sfx, e.vol, e.pan, e.pitch, e.wait, e.var, e.dull, e.near);
    }
    tail.store(tl, std::memory_order_release);
    for (int i = 0; i < n; i += CH) chunk(L + i, Rr + i, std::min<int>(CH, n - i));
    radio.clock.store(radio.clock.load(std::memory_order_relaxed) + n / (double)SR, std::memory_order_relaxed);
  }
  // Controls move once per chunk; every gain is ramped across it so nothing steps.
  float wl[CH], wr[CH], nl[CH], nr[CH], send[CH],
      ech[CH];  // the world outside, the listener's own place, what goes to the reverb and to the echo between the houses
  void add(const float *x, int n, float g0, float g1, float pan, float rev, float *l, float *r) {
    const float a = pan > 0 ? 1 - .75f * pan : 1, b = pan < 0 ? 1 + .75f * pan : 1, d = (g1 - g0) / n;
    for (int i = 0; i < n; i++) {
      float s = x[i] * (g0 + d * (i + 1));
      l[i] += s * a;
      r[i] += s * b;
      send[i] += s * rev;
    }
  }
  void chunk(float *L, float *Rr, int n) {
    const float dt = n / SR, inv = 1.f / n;
    auto ease = [&](float &v, float t, float rate) {
      float o = v;
      v += (t - v) * (1 - expf(-rate * dt));
      if (fabsf(v) < 1e-5f && t == 0) v = 0;
      return o;
    };
    memset(wl, 0, sizeof wl);
    memset(wr, 0, sizeof wr);
    memset(nl, 0, sizeof nl);
    memset(nr, 0, sizeof nr);
    memset(send, 0, sizeof send);
    memset(ech, 0, sizeof ech);
    for (int i = 0; i < 6; i++) {
      static const float q[] = {.031f, .083f, .21f, .57f, .047f, .13f};
      lfo[i] += q[i] * dt;
      lfo[i] -= floorf(lfo[i]);
    }
    punch = std::max(0.f, punch - dt * .75f);
    duck0 = duck;
    duck += (1 - .55f * punch - duck) * (1 - expf(-(1 - .55f * punch < duck ? 60 : 6) * dt));
    air(n, ease);
    for (int i = 0; i < n; i++) {
      const float u = duck0 + (duck - duck0) * (i + 1) * inv;
      wl[i] *= u;
      wr[i] *= u;
    }
    board(n, ease);
    places(n, ease);
    chance(dt);
    vehicles(n);
    tunes(n, ease);
    shots(n);

    // the car around the listener keeps the world out
    ease(am.inside, in.inside, 7);
    if (am.inside > .002f) {
      const float a = 1 - expf(-TAU * lerp(15000, 1500, sqrtf(am.inside)) / SR), k = 1 - .38f * am.inside;
      for (int i = 0; i < n; i++) {
        inL[0] += (wl[i] - inL[0]) * a;
        inL[1] += (inL[0] - inL[1]) * a;
        inR[0] += (wr[i] - inR[0]) * a;
        inR[1] += (inR[0] - inR[1]) * a;
        wl[i] = lerp(wl[i], inL[1], std::min(1.f, am.inside * 8)) * k;
        wr[i] = lerp(wr[i], inR[1], std::min(1.f, am.inside * 8)) * k;
      }
    }
    // echo off real facades: one tap each for the walls around, at the time sound takes there and back
    ease(am.street, in.street, 3);
    float te[6], ge[6];
    for (int k = 0; k < 6; k++) {
      float d = in.wall[k];
      te[k] = clampf(d * 2 / 340 * SR * (1.0f + .07f * k), 900, ECHO - 600);
      ge[k] = d < 85 ? .55f * smooth(85, 60, d) / (1 + d * .035f) : 0;
      if (fabsf(te[k] - eTap[k]) > 500) {
        eGain[k] = std::max(0.f, eGain[k] - 6 * dt);
        if (eGain[k] <= 0) eTap[k] = te[k];
      } else {
        eGain[k] += (ge[k] - eGain[k]) * (1 - expf(-3 * dt));
        eTap[k] += (te[k] - eTap[k]) * .02f;
      }
    }  // a wall that jumps away fades out first
    float eSum = 0;
    for (float q : eGain) eSum += q;
    const float fb_ = .32f / std::max(1.f, eSum * 1.45f), mv0 = g[7], mv1 = (ease(g[7], in.master, 12), g[7]);
    float wetL[CH], wetR[CH];
    for (int i = 0; i < n; i++) {
      float el = 0, er = 0;
      for (int k = 0; k < 6; k++) {
        float p = (float)(ew & (ECHO - 1)) - eTap[k] + ECHO;
        int a = (int)p;
        float f = p - a, y = echo[a & (ECHO - 1)] + (echo[(a + 1) & (ECHO - 1)] - echo[a & (ECHO - 1)]) * f;
        y *= eGain[k];
        (k & 1 ? er : el) += y;
        (k & 1 ? el : er) += y * .45f;
      }
      eLp += (ech[i] + (el + er) * fb_ - eLp) * .55f;
      echo[ew++ & (ECHO - 1)] = eLp + 1e-18f;
      wetL[i] = el;
      wetR[i] = er;
    }
    // street reverb: eight damped lines bouncing between the facades. Their lengths breathe a little, so that no note of a horn or a siren finds a line that
    // sings along with it
    static const float D[LINES] = {1187, 1559, 1949, 2381, 2833, 3319, 3907, 4447};
    const float t60 = .45f + .65f * am.street, wetG = .30f + .30f * am.street;
    float keep[LINES], step[LINES];
    hallT += dt * .21f;
    hallT -= floorf(hallT);
    for (int k = 0; k < LINES; k++) {
      keep[k] = powf(10, -3 * D[k] / SR / t60);
      step[k] = (D[k] + 14 * osc(hallT * (1 + (k & 3)) + k * .27f) - hallAt[k]) * inv;
      if (hallAt[k] == 0) {
        hallAt[k] = D[k];
        step[k] = 0;
      }
    }
    for (int i = 0; i < n; i++) {
      float y[LINES], sum = 0;
      const float x = (send[i] + (wetL[i] + wetR[i]) * .25f) * .354f;
      for (int k = 0; k < LINES; k++) {
        hallAt[k] += step[k];
        const float p = hallW + HALL - hallAt[k];
        const int a = (int)p;
        const float f = p - a, *h = hall[k];
        y[k] = h[a & (HALL - 1)] + (h[(a + 1) & (HALL - 1)] - h[a & (HALL - 1)]) * f;
        hallLp[k] += (y[k] - hallLp[k]) * .55f;
        sum += hallLp[k];
      }
      sum *= .25f;
      static const int8_t sg[LINES] = {1, -1, 1, 1, -1, 1, -1, -1};
      for (int k = 0; k < LINES; k++) hall[k][hallW] = (hallLp[k] - sum) * keep[k] + x * sg[k] + 1e-18f;
      hallW = (hallW + 1) & (HALL - 1);
      wetL[i] += (y[0] - y[2] + y[4] + y[6]) * wetG;
      wetR[i] += (y[1] + y[3] - y[5] + y[7]) * wetG;
    }
    for (int i = 0; i < n; i++) {
      wl[i] += wetL[i];
      wr[i] += wetR[i];
    }
    for (Svf &q : rumble) q.set(34, .75f);
    for (int i = 0; i < n; i++) {
      const float u = (i + 1) * inv;
      float l = rumble[0].hp(wl[i] + nl[i]), r = rumble[1].hp(wr[i] + nr[i]);  // nothing below 34 Hz: no speaker plays it, it only makes the limiter work
      // master: ride the peaks down, then a soft ceiling just under -1 dB
      float m = (mv0 + (mv1 - mv0) * u) * 1.25f;
      l *= m;
      r *= m;
      float pk = std::max(fabsf(l), fabsf(r)) * lim;
      if (pk > .72f)
        lim *= 1 - .06f * std::min(1.f, pk - .72f);
      else
        lim += (1 - lim) * .00006f;
      auto ceil = [](float x) {
        float a = fabsf(x);
        return a < .70f ? x : (x < 0 ? -1.f : 1.f) * (.70f + .19f * tanhf((a - .70f) / .19f));
      };
      L[i] = ceil(l * lim);
      Rr[i] = ceil(r * lim);
    }
  }

  // ---- the skateboard ----
  template <class E>
  void board(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n, gate = in.roll > .05f ? 1.f : 0.f;
    if (gate > 0) ease(sSpeed, in.roll, 26);
    float v = sSpeed;
    const int id = in.under;
    Ground6 G{};
    for (int i = 0; i < 6; i++) {
      ease(surf[i], i == id ? 1 : 0, 34);
      const Ground6 &q = under(i);
      float w = surf[i];
      G.f0 += q.f0 * w;
      G.a0 += q.a0 * w;
      G.f1 += q.f1 * w;
      G.a1 += q.a1 * w;
      G.f2 += q.f2 * w;
      G.a2 += q.a2 * w;
      G.grit += q.grit * w;
    }
    const Ground6 &now = under(id);
    float o[4], tg[4] = {gate * powf(sat(v / 9), .85f), in.grind * in.grindMetal, in.grind * (1 - in.grindMetal), in.air};
    static const float rt[4] = {30, 45, 45, 14};
    for (int i = 0; i < 4; i++) o[i] = ease(g[i], tg[i], rt[i]);
    if (g[0] + g[1] + g[2] + g[3] <= 0) return;
    if (g[0] > 0) {
      float k = .78f + .035f * v;
      fr[0].set(G.f0 * (.9f + .02f * v), 1.5f);
      fr[1].set(G.f1 * k, .85f);
      fr[2].set(G.f2 * k, .75f);
      fr[3].set(1850 * k, 2.6f);
      fr[4].set(3300 * k, 2.2f);
      fr[5].set(5600, 3);
    }
    if (g[1] > 0) {
      static const float f[] = {587, 1162, 1931, 2874, 4210, 6350}, q[] = {9, 17, 21, 19, 13, 9};
      for (int i = 0; i < 6; i++) {
        drift[i] = clampf(drift[i] * .992f + nz() * .10f, -1, 1);
        chat[i] = damp(chat[i], .35f + .65f * uni(), 40, dt);
        fg[i].set(f[i] * (1 + .035f * drift[i]) * (.93f + .09f * in.grind), q[i]);
      }
    }
    if (g[2] > 0) {
      fg[6].set(480 + 260 * in.grind, .9f);
      fg[7].set(1350 + 300 * in.grind, 1.1f);
      fg[8].set(3100, .8f);
    }
    fair.set(300 + 620 * g[3], .8f);
    // seams under the front and back trucks: ka-clack, at the spacing drawn on the ground
    if (g[0] > .01f)
      for (int k = 0; k < 2; k++) {
        dist[k] = now.seam > 0 ? dist[k] + v * dt : 0;
        if (now.seam > 0 && dist[k] > next[k]) {
          dist[k] = std::min(dist[k] - next[k], .1f);
          float jt = id == 2 || id == 5 ? .5f : .04f;
          next[k] = now.seam * (1 + jt * nz());
          if (k == 0 && id != 2 && id != 5) dist[1] = next[1] - .43f;
          float am_ = now.hit * (.16f + .84f * sat(v / 8)) * (k ? .8f : 1) * (.8f + .2f * nz());
          spawn(SX_JOINT, am_ * .46f, 0, now.tone * (.94f + .10f * uni()) * in.slow, (int)(uni() * n), -1, 0, true);
        }
      }
    const float rot = v / .173f / SR;
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), mono = 0;
      auto G2 = [&](int k) { return o[k] + (g[k] - o[k]) * u; };
      pink += (w - pink) * .22f;
      if (g[0] > 0) {
        float a = G2(0);
        wheel += rot;
        if (wheel > 1) wheel -= 1;
        if (uni() < .0045f + .0030f * v) grit[0] = nz();
        if (nz() > .985f) grit[1] = nz() * .6f;
        float gx = grit[0] + grit[1];
        grit[0] *= .55f;
        grit[1] *= .5f;
        float am_ = 1 + .16f * osc(wheel) + .07f * osc(wheel * 3 + .3f);
        float x = (fr[0].bp(w) * G.a0 * 1.9f + fr[1].bp(w2) * G.a1 + fr[2].bp(w) * G.a2 * .8f + (fr[3].bp(gx) * 1.5f + fr[4].bp(gx)) * G.grit * 1.7f) * am_;
        float hs = fr[5].bp(w2) * .035f * a;
        mono += (x * .46f + hs) * a;
      }
      if (g[1] > 0) {
        slip = .985f * slip + .015f * w2;
        float x = (w * .55f + (nz() > .97f ? nz() * 2.2f : 0)) * (1 + 5 * slip), y = 0;
        static const float a[] = {.62f, .85f, .95f, .80f, .60f, .45f};
        for (int k = 0; k < 6; k++) y += fg[k].bp(x) * a[k] * chat[k];
        mono += (y * 1.15f + (w - pink) * .05f) * G2(1) * 1.0f;
      }
      if (g[2] > 0) {
        slip = .985f * slip + .015f * w2;
        if (nz() > .93f) grit[1] = nz() * 1.4f;
        grit[1] *= .72f;
        float x = (w * .6f + grit[1] * 1.3f) * (1 + 6 * slip);
        mono += (fg[6].bp(x) * 1.25f + fg[7].bp(x) * .75f + fg[8].bp(x) * .22f) * G2(2) * .30f;
      }
      if (g[3] > 0) mono += fair.bp(w2) * G2(3) * .05f;
      send[i] += mono * .22f;
      nl[i] += mono;
      nr[i] += mono;
    }
  }

  // ---- water, steam and people that stand somewhere ----
  template <class E>
  void places(int n, E &ease) {
    const float dt = n / SR, inv = 1.f / n;
    float h0 = ease(g[4], in.hydrant, 8), f0 = ease(g[5], in.fountain, 8), s0 = ease(am.steam, in.steam, 6);
    ease(am.hydPan, in.hydrantPan, 8);
    ease(am.founPan, in.fountainPan, 8);
    ease(am.steamPan, in.steamPan, 8);
    if (uni() < (g[4] * 85 + g[5] * 120) * dt) {
      bool h = uni() * (g[4] + g[5]) < g[4];
      spawn(SX_DROP, (h ? .10f * g[4] : .17f * g[5]) * uni(), clampf(nz() * .5f + (h ? am.hydPan : am.founPan), -1, 1), .6f + 1.1f * uni());
    }
    if (g[4] + g[5] > .004f) {
      fw[0].set(1250, .5f);
      fw[1].set(1500, .5f);
      fw[2].set(3900, .6f);
      fw[3].set(4300, .6f);
      fw[4].set(230, .8f);
      fw[5].set(720, .7f);
      const float k5 = .8f + .2f * osc(lfo[0]), hl = 1 - .6f * std::max(0.f, am.hydPan), hr = 1 + .6f * std::min(0.f, am.hydPan),
                  fl = 1 - .6f * std::max(0.f, am.founPan), fr_ = 1 + .6f * std::min(0.f, am.founPan);
      for (int i = 0; i < n; i++) {
        float u = (i + 1) * inv, w = nz(), w2 = nz(), h = h0 + (g[4] - h0) * u, f = (f0 + (g[5] - f0) * u) * k5, a = fw[0].bp(w), b = fw[1].bp(w2),
              c = fw[2].bp(w2), d = fw[3].bp(w), lo = fw[4].bp(w), md = fw[5].bp(w2);
        wl[i] += (a * .34f + c * .26f + lo * .32f) * h * .55f * hl + (md * .20f + a * .16f + c * .05f) * f * .5f * fl;
        wr[i] += (b * .34f + d * .26f + lo * .32f) * h * .55f * hr + (md * .20f + b * .16f + d * .05f) * f * .5f * fr_;
      }
    }
    if (am.steam > .002f) {
      fa[0].set(3300, .6f);
      fa[1].set(6900, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        float w = nz();
        x[i] = fa[0].bp(w) + .6f * fa[1].bp(w);
      }
      add(x, n, s0 * .10f, am.steam * .10f, am.steamPan, .1f, wl, wr);
    }
    // a burning car: flames fluttering, and seams and tyres that pop
    const float fg0 = ease(fireG, in.fire, 5);
    ease(fireP, in.firePan, 8);
    if (fireG > .002f) {
      ff[0].set(210, .8f);
      ff[1].set(2300 + 1400 * uni(), 1.2f);
      ff[2].set(780, .7f);
      float x[CH];
      for (int i = 0; i < n; i++) {
        const float w = nz();
        if (uni() < .0011f) spark = .5f + 1.5f * uni() * uni();
        spark *= .984f;
        pink += (w - pink) * .22f;
        x[i] = ff[0].bp(pink) * (1.0f + .7f * osc(lfo[3] * 7 + osc(lfo[2] * 5) * .4f)) + ff[2].bp(w) * .10f + ff[1].bp(w * spark) * 1.1f;
      }
      add(x, n, fg0 * .42f, fireG * .42f, fireP, .15f, wl, wr);
    }
    // two people talking nearby: the same babble, each from another place in it
    for (int k = 0; k < 2; k++) {
      const auto &c = in.chat[k];
      bool same = c.key == talkKey[k];
      float a = ease(talk[k], same ? c.gain : 0, same ? 8 : 25);
      if (!same && talk[k] < .002f) {
        talkKey[k] = c.key;
        talkPan[k] = c.pan;
        talkPos[k] = (c.key * 7919 % 44100) * 4.0;
      }
      ease(talkPan[k], c.pan, 8);
      const Wave &b = babble[2 + (c.high ? 1 : 0)];
      if (talk[k] > .001f && talkUp.load(std::memory_order_acquire) && b.size() > 9) {
        float x[CH];
        for (int i = 0; i < n; i++) {
          int p = (int)talkPos[k];
          float f = (float)(talkPos[k] - p);
          x[i] = b[p % b.size()] + (b[(p + 1) % b.size()] - b[p % b.size()]) * f;
          talkPos[k] += in.slow;
          if (talkPos[k] >= b.size()) talkPos[k] -= b.size();
        }
        add(x, n, a, talk[k], talkPan[k], .15f, wl, wr);
      }
    }
  }

  // ---- the city, the weather, the park, the river ----
  template <class E>
  void air(int n, E &ease) {
    const float inv = 1.f / n, dt = n / SR;
    Amb &a = am;
    const float hum0 = ease(a.hum, in.hum, .8f), cr0 = ease(a.crowd, in.crowd, 2.5f), lv0 = ease(a.leaves, in.leaves, 1.2f),
                wa0 = ease(a.water, in.water, 1.2f), ck0 = ease(a.crickets, in.crickets, .8f), wi0 = ease(a.wind, in.wind, 2), fa0 = ease(a.fall, in.fall, 7),
                ra0 = ease(a.rain, in.rain, 1), ro0 = ease(a.roof, in.roof, 5);
    ease(a.crowdPan, in.crowdPan, 3);
    gustT -= dt;
    if (gustT < 0) {
      gustT = 1.5f + 5 * uni();
      gust = uni();
    }
    roll2 += (gust - roll2) * (1 - expf(-.9f * dt));
    const float wash = (.45f + .55f * in.day) * (.7f + .3f * osc(lfo[1]) * osc(lfo[2] * .5f)), swl = .5f + .5f * osc(lfo[4]),
                swr = .5f + .5f * osc(lfo[5] + .3f), gs = .35f + .9f * roll2;
    fc[0].set(105, .7f);
    fc[1].set(430, .6f);
    fc[2].set(900, .8f);
    fc[3].set(170, .7f);
    fc[4].set(720, .6f);
    fc[5].set(300 + 240 * swl, .9f);
    const float bed = (.085f + .020f * in.rain) * (.55f + .45f * in.core);
    const float whole = am.sub;
    ease(am.sub, subE * in.subway, 3);
    fa[2].set(72, 1.4f);
    fa[3].set(190, .8f);
    const bool sub = whole + am.sub > .002f, rn = a.rain > .002f, rf = a.roof > .002f, lf = a.leaves > .002f, wt = a.water > .002f,
               wd = a.wind + a.fall > .002f, ck = a.crickets > .002f;
    if (rn) {
      fa[4].set(1300, .5f);
      fa[5].set(6200, .5f);
      fa[6].set(6900, .5f);
    }
    if (rf) {
      fa[7].set(310, .9f);
      fa[8].set(980, 1.2f);
    }
    if (lf) {
      fa[9].set(3900 + 900 * roll2, .7f);
      fa[10].set(5200, .7f);
    }
    if (wt) {
      fa[11].set(240 + 160 * roll2, .8f);
      fa[12].set(900, .6f);
    }
    if (wd) {
      fa[13].set(230 + 260 * roll2 + 700 * a.fall, .9f);
      fa[14].set(420 + 200 * roll2 + 1500 * a.fall, .8f);
    }
    if (ck) {
      for (int k = 0; k < 3; k++) {
        static const float rate[] = {1.7f, 2.35f, 1.12f};
        bugT[k] += dt * rate[k] * (1 + .10f * osc(lfo[k]));
        bugT[k] -= floorf(bugT[k]);
        bugG[k] += ((osc(lfo[4 - k] * (1.3f + k) + k * .4f) > -.35f ? 1.f : 0.f) - bugG[k]) * (1 - expf(-3 * dt));
      }
    }
    const float lap = powf(.5f + .5f * osc(lfo[2]), 2) * .7f + powf(.5f + .5f * osc(lfo[3] * .6f + .2f), 3) * .6f;
    if (wt && uni() < a.water * 5 * lap * dt) spawn(SX_DROP, .12f * a.water * uni(), nz() * .8f, .28f + .3f * uni());
    for (int i = 0; i < n; i++) {
      float u = (i + 1) * inv, w = nz(), w2 = nz(), l = 0, r = 0;
      auto R2 = [&](float p, float q) { return p + (q - p) * u; };
      pink += (w - pink) * .22f;
      brown = brown * .991f + w * .05f;
      // the hum: a low rumble, a wash of far traffic, cars going by on the avenues
      float h = R2(hum0, a.hum), lo = fc[0].lp(brown) * bed * h, f1 = fc[1].bp(pink) * .020f * wash * h, f2 = fc[2].bp(w2) * .0035f * wash * h,
            cx = fc[5].bp(pink) * (.012f + .020f * in.day) * h;
      l += lo + f1 + f2 + cx * swl;
      r += lo + f1 - f2 + cx * swr;
      if (sub) {
        float s = (fa[2].bp(brown) * .40f + fa[3].bp(brown) * .16f) * R2(whole, am.sub);
        l += s;
        r += s;
      }
      if (rn) {
        float q = R2(ra0, a.rain), m = fa[4].bp(pink) * .16f;
        l += (m + fa[5].bp(w) * .085f) * q;
        r += (m + fa[6].bp(w2) * .085f) * q;
      }
      if (rf) {
        if (uni() < .010f * a.roof) roofHit = nz() * 2;
        roofHit *= .86f;
        float x = (fa[7].bp(roofHit + w * .12f) * .62f + fa[8].bp(roofHit + w * .06f) * .25f) * R2(ro0, a.roof);
        nl[i] += x;
        nr[i] += x * .92f;
      }
      if (lf) {
        float q = R2(lv0, a.leaves) * gs * .036f;
        l += fa[9].bp(w) * q;
        r += fa[10].bp(w2) * q;
      }
      if (wt) {
        float q = R2(wa0, a.water) * (.4f + lap);
        float x = fa[11].bp(brown * 2 + w * .2f) * .075f * q, y = fa[12].bp(w2) * .034f * q;
        l += x + y;
        r += x - y;
      }
      if (wd) {
        float q = (R2(wi0, a.wind) * gs * .16f + R2(fa0, a.fall) * .36f);
        l += fa[13].bp(w) * q;
        r += fa[14].bp(w2) * q * .9f;
      }
      if (ck) {
        static const float hz[] = {4350, 3870, 4790}, side[] = {-.5f, .6f, .1f};
        const float q = R2(ck0, a.crickets) * .030f;
        for (int k = 0; k < 3; k++) {
          bug[k] += hz[k] / SR;
          bug[k] -= floorf(bug[k]);
          const float c = bugT[k] * 9, e = bugT[k] < .34f ? sinf(PI * (c - floorf(c))) : 0, s = osc(bug[k]) * e * e * bugG[k] * q * (k == 2 ? .6f : 1);
          l += s * (1 - side[k]);
          r += s * (1 + side[k]);
        }
      }  // three of them, each with a pulse and rests of his own
      wl[i] += l;
      wr[i] += r;
    }
    // the crowd's murmur, wide
    if (a.crowd > .002f && talkUp.load(std::memory_order_acquire) && babble[0].size() > 9) {
      const Wave &p = babble[0], &q = babble[1];
      const size_t N = std::min(p.size(), q.size());
      const float pl = 1 - .5f * std::max(0.f, a.crowdPan), pr = 1 + .5f * std::min(0.f, a.crowdPan);
      for (int i = 0; i < n; i++) {
        size_t k = (size_t)babPos;
        float f = (float)(babPos - k), v = (cr0 + (a.crowd - cr0) * (i + 1) * inv), x = p[k] + (p[(k + 1) % N] - p[k]) * f,
              y = q[k] + (q[(k + 1) % N] - q[k]) * f;
        wl[i] += x * v * pl;
        wr[i] += y * v * pr;
        send[i] += (x + y) * v * .10f;
        babPos += in.slow;
        if (babPos >= N) babPos -= N;
      }
    }
    // a helicopter crosses now and then; the one of the police stays
    if (heliE > 0) heliE -= dt;
    const float hu = heliE / 22, by = heliE > 0 ? powf(sinf(PI * sat(hu)), 2) * .055f * in.core : 0, rg0 = rotG;
    const bool law = in.rotor > by;
    rotG += ((law ? in.rotor : by) - rotG) * (1 - expf(-5 * dt));
    if (rotG > .0008f) {
      ease(rotP, law ? in.rotorPan : clampf((hu - .5f) * 1.6f * heliP, -.9f, .9f), 5);
      ease(rotD, law ? in.rotorDop : in.slow, 5);
      ease(rotN, law ? in.rotorNear : .1f, 3);
      float x[CH];
      copter(x, n);
      add(x, n, rg0, rotG, rotP, .16f, wl, wr);
    }
    // and a siren somewhere across town
    if (farE > 0) {
      farE -= dt;
      float u = farE / 17, s = powf(sinf(PI * sat(u)), 2) * .012f * in.core;
      float x[CH];
      for (int i = 0; i < n; i++) {
        farP += (780 + 330 * osc(farE * .17f)) * in.slow / SR;
        farP -= floorf(farP);
        x[i] = osc(farP) + .25f * osc(farP * 2);
      }
      add(x, n, s, s, -.35f, 2.2f, wl, wr);
    }
  }
  float roofHit = 0;
  // Two blades slapping the air a dozen times a second, a tail rotor that buzzes and a turbine that whines. Far away only the slap is left.
  void copter(float *x, int n) {
    const float d = rotD, near = rotN;
    fh[0].set(290 * d, .9f);
    fh[1].set(850 * d, .7f);
    fh[2].set(700 * d, .8f);
    for (int i = 0; i < n; i++) {
      blade += 12.4f * d / SR;
      blade -= floorf(blade);
      tailR += 87 * d / SR;
      tailR -= floorf(tailR);
      turb += 2140 * d / SR;
      turb -= floorf(turb);
      const float w = nz(), e = expf(-blade * 8.5f) * sat(blade * 40), a = expf(-(blade < .5f ? blade + .5f : blade - .5f) * 7);
      x[i] = (osc(blade * 6.2f) * .85f + fh[0].bp(w) * 1.5f) * e + fh[1].bp(w) * (.06f + .55f * e + .20f * a) * (.35f + .65f * near) +
             fh[2].bp(tailR < .5f ? tailR : tailR - 1) * .20f * (.3f + .7f * near) + (osc(turb) + .5f * osc(turb * 2.01f)) * .012f * near;
    }
  }

  // ---- things that happen by chance: distant horns, birds, trains, trouble ----
  void chance(float dt) {
    const float c = in.core * in.master;
    auto far = [&](int s, float v, float p, float dull, float spread = .9f) { spawn(s, v, nz() * spread, p * in.slow, 0, -1, dull); };
    if ((hornT -= dt * (.4f + in.hum) * (.4f + .7f * in.day)) < 0) {
      hornT = 11 + 21 * uni();
      if (c > .1f) {
        float v = (.020f + .035f * uni()) * c * 1.3f;
        far(SX_HORN, v, .78f + .3f * uni(), .25f);
        if (uni() < .25f) spawn(SX_HORN, v * .8f, nz() * .9f, .8f + .3f * uni(), (int)(SR * (.5f + uni())), -1, .3f);
      }
    }
    if ((farT -= dt * (1.8f - in.day)) < 0) {
      farT = 50 + 70 * uni();
      farE = 17;
    }
    if ((heliT -= dt) < 0) {
      heliT = 130 + 160 * uni();
      if (in.day > .3f && in.rain < .3f) {
        heliE = 22;
        heliP = nz() > 0 ? 1 : -1;
      }
    }
    if (in.birds > .01f && (birdT[0] -= dt * in.birds) < 0) {
      birdT[0] = .5f + 3.2f * uni();
      far(SX_BIRD, (.05f + .09f * uni()) * sqrtf(in.birds), .85f + .3f * uni(), .1f);
    }
    if (in.pigeons > .01f && (birdT[1] -= dt * in.pigeons) < 0) {
      birdT[1] = 1.5f + 5 * uni();
      far(SX_PIGEON, .10f * sqrtf(in.pigeons), .9f + .2f * uni(), 0, .6f);
    }
    if (in.gulls > .01f && (birdT[2] -= dt * in.gulls) < 0) {
      birdT[2] = 2 + 7 * uni();
      far(SX_GULL, (.05f + .10f * uni()) * sqrtf(in.gulls), .9f + .22f * uni(), .15f);
    }
    if (in.gulls > .15f && (ferryT -= dt) < 0) {
      ferryT = 70 + 90 * uni();
      spawn(SX_FERRY, .16f * sqrtf(in.gulls), -.3f, (.94f + .1f * uni()) * in.slow, 0, -1, .3f);
    }
    if (in.day < .5f && in.core < .7f && (barkT -= dt) < 0) {
      barkT = 14 + 30 * uni();
      far(SX_BARK, .07f, .8f + .4f * uni(), .5f);
    }
    if (in.rain > .55f && (thunT -= dt) < 0) {
      thunT = 25 + 45 * uni();
      far(SX_THUNDER, (.25f + .35f * uni()) * in.rain, .8f + .3f * uni(), .2f, .4f);
    }
    if (in.works > .01f && (workT -= dt) < 0) {
      if (uni() < .35f) workKind = (int)(uni() * 2.99f);
      workT = workKind == 0 ? 2.7f + 2 * uni() * (uni() < .4f ? 4 : 0) : 2.2f + 3 * uni();
      spawn(workKind == 0   ? SX_JACKHAMMER
            : workKind == 1 ? SX_HAMMER
                            : SX_SAW,
            .30f * in.works, clampf(in.worksPan + nz() * .1f, -1, 1), (.94f + .1f * uni()) * in.slow, 0, -1, .55f - .4f * in.works);
    }
    // a train under the pavement: it swells, clatters over the joints and is gone
    if ((subT -= dt) < 0) {
      subT = 38 + 50 * uni();
    }
    float k = 13 - (subT > 13 ? 13 : subT);
    subE = subT < 13 ? sinf(PI * k / 13) * sinf(PI * k / 13) : 0;
    if (subE * in.subway > .05f && (rail -= dt) < 0) {
      float v = .22f * subE * in.subway;
      rail = .92f;
      for (float t : {0.f, .10f, .34f, .44f}) spawn(SX_JOINT, v * (t > .3f ? .7f : 1), 0, .55f * in.slow, (int)(t * SR), -1, .6f);
    }
  }

  // ---- traffic, sirens ----
  void vehicles(int n) {
    for (int k = 0; k < RIDES; k++) {
      Ride &q = ride[k];
      q.in = in.ride[k];
      float g0 = q.gain, x[CH];
      const bool own = q.in.own;
      const float slow = in.slow, pan = own ? 0 : q.pan, gain = q.gain;
      if (!q.run_(x, n, [&](const Ride::Cue &c) {
            if (c.sfx == SX_JOINT && !own && gain < .30f) return;
            spawn(c.sfx, c.vol * std::min(1.f, gain * 1.2f), pan, c.pitch * slow, 0, -1, q.dull, own);
          }))
        continue;
      const float a = 1 - .955f * sqrtf(sat(q.dull));
      if (q.dull > .004f)
        for (int i = 0; i < n; i++) {
          q.lp1 += (x[i] - q.lp1) * a;
          q.lp2 += (q.lp1 - q.lp2) * a;
          x[i] = q.lp2;
        }
      else {
        q.lp1 = q.lp2 = x[n - 1];
      }
      add(x, n, g0, q.gain, pan, own ? .08f : .20f, own ? nl : wl, own ? nr : wr);
      if (q.hornE > .01f)
        for (int i = 0; i < n; i++) ech[i] += x[i] * q.gain * .25f * q.hornE;
    }
    for (int k = 0; k < 3; k++) {
      Siren &s = siren[k];
      s.in = in.siren[k];
      float x[CH];
      if (!s.run(x, n)) continue;
      const float a = 1 - .955f * sqrtf(sat(s.dull));
      for (int i = 0; i < n; i++) {
        s.lp1 += (x[i] - s.lp1) * a;
        x[i] = s.lp1;
        ech[i] += x[i] * .30f;
      }
      add(x, n, 1, 1, s.pan, .30f, wl, wr);
    }
  }

  // ---- boom box and car radio ----
  template <class E>
  void tunes(int n, E &ease) {
    const float inv = 1.f / n;
    ease(sPan, in.boomPan, 9);
    ease(sTape, in.tape, 7);
    ease(sCut, lerp(.16f, .72f, sat(in.boom)), 6);
    const int SN = songUp.load(std::memory_order_acquire) ? (int)song.size() : 0, st = station.load(std::memory_order_relaxed);
    const float dk = 1.9f * (1 - .7f * (1 - duck));
    const float b0 = ease(g[6], music ? in.boom : 0.f, 5);
    const float th0 = ease(themeG, in.theme, 1.6f);
    const bool box = (g[6] > 0 || themeG > .001f) && SN > 4;
    // turning the dial: a burst of static and a whistle that slides away
    if (st != heard) {
      heard = st;
      if (in.radio > .02f) tuneE = 1;
      mGain = 0;
      gone[0] += was[0];
      gone[1] += was[1];
    }
    const float r0 = ease(am.radio, st == ST_OFF ? 0 : in.radio, 7), t0 = tuneE;
    tuneE = std::max(0.f, tuneE - n / SR / .6f);
    ease(am.radioPan, in.radioPan, 8);
    ease(am.radioDull, in.radioDull, 6);
    const bool set = am.radio > .001f || r0 > .001f;
    float bl[CH], br[CH];
    if (box || (set && st == ST_TAPE)) {
      fm[0].set((themeG > .01f || (st == ST_TAPE && set) ? .72f : sCut) * 14000 + 700, .6f);
      fm[1].set(95, .7f);
      fm[2].set(2600, .8f);
      for (int i = 0; i < n; i++) {
        int p = (int)pos;
        float f = (float)(pos - p), a = song[p], b = song[(p + 1) % SN];
        pos += Tape::SR / SR * sTape;
        if (pos >= SN) pos -= SN;
        float m = fm[1].hp(fm[0].lp(a + (b - a) * f));
        bl[i] = m + fm[2].bp(m) * .30f;
      }
    }
    if (box)
      for (int i = 0; i < n; i++) {
        float m = bl[i] * (b0 + (g[6] - b0) * (i + 1) * inv) * .225f * dk;
        wl[i] += m * (1 - .6f * std::max(0.f, sPan));
        wr[i] += m * (1 + .6f * std::min(0.f, sPan));
        send[i] += m * .16f;
      }
    if (box && themeG > .001f)
      for (int i = 0; i < n; i++) {
        const float m = bl[i] * (th0 + (themeG - th0) * (i + 1) * inv) * .36f * dk;
        nl[i] += m;
        nr[i] += m;
        send[i] += m * .10f;
      }
    if (!set) {
      if (st == ST_OFF) am.radio = 0;
      was[0] = was[1] = 0;
      return;
    }
    if (st == ST_TAPE) {
      if (!SN) return;
      memcpy(br, bl, sizeof(float) * n);
    } else
      radio.read(bl, br, n, sTape);
    const float a = 1 - expf(-TAU * 16000 * powf(.018f, am.radioDull) / SR), pl = 1 - .7f * std::max(0.f, am.radioPan),
                pr = 1 + .7f * std::min(0.f, am.radioPan), wide = 1 - sat(am.radioDull * 3);
    fb[1].set(75, .7f);
    fb[2].set(75, .7f);
    fb[3].set(3400, .7f);
    const bool out = in.radioDull > .01f;
    for (int i = 0; i < n; i++) {
      mGain += (1 - mGain) * .0004f;
      float v = (r0 + (am.radio - r0) * (i + 1) * inv) * (st == ST_TAPE ? .42f : .50f) * dk, l = was[0] = bl[i] * mGain, r = was[1] = br[i] * mGain;
      l += gone[0];
      r += gone[1];
      gone[0] *= .985f;
      gone[1] *= .985f;
      if (t0 > 0) {
        float e = t0 + (tuneE - t0) * (i + 1) * inv;
        e = sinf(PI * sat(e));
        tuneP += (400 + 2600 * e * e) / SR;
        tuneP -= floorf(tuneP);
        float s = (fb[3].bp(nz()) * .5f + .10f * osc(tuneP)) * e;
        l = l * (1 - e) + s;
        r = r * (1 - e) + s;
      }
      l = fb[1].hp(l);
      r = fb[2].hp(r);
      if (wide < 1) {
        float m = (l + r) * .5f;
        l = m + (l - m) * wide;
        r = m + (r - m) * wide;
      }
      rl1[0] += (l - rl1[0]) * a;
      rl1[1] += (rl1[0] - rl1[1]) * a;
      rr1[0] += (r - rr1[0]) * a;
      rr1[1] += (rr1[0] - rr1[1]) * a;
      l = rl1[1] * v * pl;
      r = rr1[1] * v * pr;
      if (out) {
        wl[i] += l;
        wr[i] += r;
        send[i] += (l + r) * .1f;
      } else {
        nl[i] += l;
        nr[i] += r;
      }
    }
  }

  // ---- one-shots ----
  void shots(int n) {
    for (int i = 0; i < n; i++) {
      float dl = popL, dr = popR;
      popL *= .985f;
      popR *= .985f;
      float ol = 0, orr = 0, ec = 0;
      for (auto &q : vs)
        if (q.d) {
          if (q.wait > 0) {
            q.wait--;
            continue;
          }
          int p = (int)q.pos;
          if (p >= q.n) {
            q.d = nullptr;
            continue;
          }
          float f = q.pos - p, s = q.d[p] + (q.d[p + 1] - q.d[p]) * f;
          q.lp += (s - q.lp) * q.a;
          s = q.lp;
          q.last = s;
          q.pos += q.step;
          ec += s * (q.gl + q.gr) * q.echo;
          if (q.near) {
            dl += s * q.gl;
            dr += s * q.gr;
          } else {
            ol += s * q.gl;
            orr += s * q.gr;
          }
        }
      dl *= .62f;
      dr *= .62f;
      ol *= .62f;
      orr *= .62f;
      nl[i] += dl;
      nr[i] += dr;
      wl[i] += ol;
      wr[i] += orr;
      ech[i] += ec * .62f;
      float m = dl + dr + ol + orr;
      send[i] += m * .20f;
    }
  }
};
// ---- the game's side of the sound --------------------------------------------
// Runs on the main thread. Every sound the simulation asks for is written into a diary with its time and place; once a picture the new entries are placed
// around the camera and handed to the mixer (45h_ears). A replay reads the same entries again at its own pace.
struct Audio : Mixer {
  enum Where { AT_HERO, AT_PLACE, AT_SCREEN };
  struct Note {
    float t = 0;
    vec3 p;
    float vol = 0, pan = 0, pitch = 1;
    int16_t sfx = 0;
    int8_t where = 0;
  };
  enum { NOTES = 2048 };  // AT_SCREEN: menus and money, no place in the world and not part of a replay
  std::vector<Note> note = std::vector<Note>(NOTES);
  long notes = 0, told = 0;
  std::vector<std::thread> crew;
  std::atomic<int> job{0}, left{1};
  bool begun = false;
#ifdef _WIN32
  bool audioDone = false;
#endif
  int serial = 0;
  float tuned = -99, genMs = 0;  // tuned: when the dial was last touched

  // Sounds the player makes himself, or that belong to the screen. Volume 1 is loud.
  void play(int sfx, float vol = 1, float pan = 0, float pitch = 1) {
    bool ui = sfx == SX_BANK || sfx == SX_CASH || sfx == SX_STAR || sfx == SX_TAPE || (sfx >= SX_PAGER && sfx <= SX_CHECKPOINT);
    jot({gTime, hero.p, vol, pan, pitch, (int16_t)sfx, (int8_t)(ui ? AT_SCREEN : AT_HERO)});
  }
  // Sounds that happen somewhere. vol is how loud it is from a few steps away; distance, direction, walls and the time sound takes to arrive are worked out
  // here.
  void at(int sfx, vec3 p, float vol = 1, float pitch = 1) {
    if (vol > .01f && dot(p - hero.p, p - hero.p) < 700 * 700) jot({gTime, p, vol, 0, pitch, (int16_t)sfx, AT_PLACE});
  }
  // A footfall at speed v on a kind of ground.
  void step(int surf, bool wet, float v) { play(stepSfx(surf, wet), .21f + .045f * v, 0, .94f + .012f * v); }
  static int stepSfx(int surf, bool wet) {
    return wet ? SX_STEP_WET : surf == SF_METAL ? SX_STEP_METAL : surf == SF_WOOD ? SX_STEP_WOOD : surf == SF_GRASS || surf == SF_DIRT ? SX_STEP_SOFT : SX_STEP;
  }
  void jot(const Note &q) { note[notes++ % NOTES] = q; }
  void push(const Ev &e) {
    uint32_t h = head.load(std::memory_order_relaxed);
    if (h - tail.load(std::memory_order_acquire) >= QN) return;
    ring[h % QN] = e;
    head.store(h + 1, std::memory_order_release);
  }

  // The dial. Station 0 is off, the last one is the skate tape.
  const char *stationName() const { return ST_NAME[station]; }
  const char *stationStyle() const { return ST_STYLE[station]; }
  void tune(int st) {
    station = st;
    tuned = gTime;
    radio.want.store(++serial << 8 | st, std::memory_order_release);
  }
  // The B key: the next station at the wheel, the tape on or off anywhere else.
  void button() {
    if (hero.riding() && hero.veh >= 0 && cars.v[hero.veh].s().cls != VC_BICYCLE) {
      tune((station + 1) % ST_N);
      play(SX_CLICK, .25f, 0, 1.3f);
    } else
      music = !music;
  }

  // Hands the work of making every sound to a few threads and returns at once; each kind can be heard as soon as it is done.
  void prepare() {
    if (begun) return;
    begun = true;
    born = std::chrono::steady_clock::now();
    left = SX_N + 3;
    int n = std::max(3, std::min(8, (int)std::thread::hardware_concurrency() - 2));
    for (int i = 0; i < n; i++)
      crew.emplace_back([this] {
        for (int k; (k = job++) < SX_N + 3;) {
          make(k);
          if (--left == 0) genMs = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - born).count();
        }
      });
  }
  void make(int k) {
    if (k == 0) {
      Tape t;
      t.build();
      song = std::move(t.out);
      songUp.store(true, std::memory_order_release);
    } else if (k < 3) {
      murmur(k - 1);
      if (++halves == 2) talkUp.store(true, std::memory_order_release);
    } else {
      k -= 3;
      auto t0 = std::chrono::steady_clock::now();
      Noises f;
      f.nz = Hiss(777 + k * 131);
      f.r = Rng(31 + k);
      bank[k] = f.get(k);
      up[k].store(true, std::memory_order_release);
      cost[k] = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
    }
  }
  std::atomic<int> halves{0};
  float cost[SX_N] = {};
  std::chrono::steady_clock::time_point born;
  // Many people talking at once (two loops, one for each ear) and one person talking to another (a low and a high voice). The words are nonsense.
  void murmur(int half) {
    static const char *B[] = {"b'a", "d'e", "g'o", "m'I", "n'U", "s'o", "t'e", "k'a", "l'u", "r'i",
                              "w'e", "y'a", "f'o", "T'I", "v'e", "h'A", "S'u", "z'O", "p'E", "C'i"};
    static const char *E[] = {"", "n", "s", "m", "t", "l", "N", "r", "", ""};
    Rng r(71 + half);
    auto line = [&](int n) {
      std::string s;
      for (int i = 0; i < n; i++) {
        const char *b = B[r.i(20)];
        s += r.chance(.35f) ? b : std::string(1, b[0]) + b[2];
        s += E[r.i(10)];
        if (r.chance(.4f)) s += ' ';
      }
      return s;
    };
    auto lay = [&](Wave &w, float at, const Wave &x) {
      size_t i0 = (size_t)(at * SR);
      for (size_t i = 0; i < x.size(); i++) w[(i0 + i) % w.size()] += x[i];
    };  // loops: what runs over the end begins again at the start
    for (int k = 0; k < 2; k++) {
      Mouth m(900 + half * 10 + k);
      Wave w((size_t)((k ? 13.f : 7.3f - half * .6f) * SR), 0.f);
      const float D = w.size() / SR;
      const int crowd = k ? 1 : 11;
      for (int c = 0; c < crowd; c++) {
        bool hi = k ? half == 1 : r.chance(.5f);
        Mouth::Voice q{hi ? r.r(185, 255) : r.r(95, 145), hi ? r.r(1.12f, 1.2f) : r.r(.92f, 1.04f), r.r(.95f, 1.35f), .05f, 1.5f};
        float t = k ? .1f : r.r(0, 1.5f);
        while (t < D - (k ? 1.7f : 0)) {
          Wave x((size_t)(4 * SR), 0.f);
          float e = m.say(x, 0, line(3 + r.i(9)).c_str(), q, r.r(.5f, 1));
          lay(w, t, x);
          t += e + r.r(.25f, k ? 1.6f : .9f);
        }
      }
      float s = 0;
      for (float x : w) s += x * x;
      s = .11f / sqrtf(s / w.size() + 1e-9f);
      for (float &x : w) x = tanhf(x * s * .9f);
      babble[k * 2 + half] = std::move(w);
    }
  }
  bool settled() const { return left <= 0; }
  void join() {
    for (auto &t : crew) t.join();
    crew.clear();
  }
#ifdef __APPLE__
  void render(float *L, float *Rr, int n) {
    while (!unit && !settled()) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    Mixer::render(L, Rr, n);
  }  // offline: waits for the sounds to be made
  static OSStatus cb(void *self, AudioUnitRenderActionFlags *, const AudioTimeStamp *, UInt32, UInt32 n, AudioBufferList *io) {
    if (io->mNumberBuffers < 2) {
      for (UInt32 i = 0; i < io->mNumberBuffers; i++) memset(io->mBuffers[i].mData, 0, io->mBuffers[i].mDataByteSize);
      return noErr;
    }
    ((Audio *)self)->Mixer::render((float *)io->mBuffers[0].mData, (float *)io->mBuffers[1].mData, (int)n);
    return noErr;
  }
  // Tells an output unit where the samples come from and what they look like. The unit converts them to whatever the device runs at, also when the player plugs
  // in something else.
  bool wire(AudioUnit u) {
    AURenderCallbackStruct rc = {cb, this};
    AudioStreamBasicDescription f = {
        SR, kAudioFormatLinearPCM, (UInt32)kAudioFormatFlagsNativeFloatPacked | (UInt32)kAudioFormatFlagIsNonInterleaved, 4, 1, 4, 2, 32, 0};
    return !AudioUnitSetProperty(u, kAudioUnitProperty_SetRenderCallback, kAudioUnitScope_Input, 0, &rc, sizeof rc) &&
           !AudioUnitSetProperty(u, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Input, 0, &f, sizeof f);
  }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    AudioComponentDescription d = {kAudioUnitType_Output, kAudioUnitSubType_DefaultOutput, kAudioUnitManufacturer_Apple, 0, 0};
    AudioComponent c = AudioComponentFindNext(nullptr, &d);
    if (!c || AudioComponentInstanceNew(c, &unit)) {
      unit = nullptr;
      return;
    }
    if (!wire(unit) || AudioUnitInitialize(unit) || AudioOutputUnitStart(unit)) {
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
  }
  void stop() {
    if (unit) {
      AudioOutputUnitStop(unit);
      AudioUnitUninitialize(unit);
      AudioComponentInstanceDispose(unit);
      unit = nullptr;
    }
    job = SX_N + 3;
    join();
    radio.stop();
  }
#elif defined(_WIN32)
  void render(float *L, float *Rr, int n) { Mixer::render(L, Rr, n); }
  void start() {
    prepare();
    radio.start((double)(time(nullptr) % 90000));
    wave.start(WAVE_MAPPER, (DWORD)SR, [this](int16_t *dst, int frames) {
      float L[WinWave::FRAMES], R[WinWave::FRAMES];
      int n = std::min(frames, (int)WinWave::FRAMES);
      Mixer::render(L, R, n);
      for (int i = 0; i < n; i++) {
        float l = std::isfinite(L[i]) ? L[i] : 0.f, r = std::isfinite(R[i]) ? R[i] : 0.f;
        l = l < -1.f ? -1.f : l > 1.f ? 1.f : l;
        r = r < -1.f ? -1.f : r > 1.f ? 1.f : r;
        dst[2 * i] = (int16_t)std::lrint(l * 32767.f);
        dst[2 * i + 1] = (int16_t)std::lrint(r * 32767.f);
      }
    });
  }
  void stop() {
    wave.stop();
    if (!audioDone) {
      audioDone = true;
      job = SX_N + 3;
      join();
      radio.stop();
    }
  }
#endif
  ~Audio() { stop(); }
};
static Audio snd;
// ---- the ears ----------------------------------------------------------------
// Once a picture this looks at the Snap on screen and writes down what can be heard from the camera: which engines, how far, behind which walls, what the place
// sounds like. It reads the live world only for things that do not move, so a replay sounds as it looks.
struct Ears {
  struct Track {
    uint32_t gen = 0;
    vec3 p, v;
    float acc = 0, load = 0, rpm = 0, crank = 0, pedal = 0, skid = 0, scrape = 0, wall = 0, score = 0, d = 0, sp = 0, still = 0, lean = 0;
    int gear = 0, horn = 0;
    bool seen = false, shift = false;
  };  // skid, scrape: fed by the diary, they die away by themselves. wall: 1 when something solid stands between. horn: 1 heard, -1 left out, 0 silent. still:
      // seconds at rest, lean: seconds of this honk, a long one is a stuck horn and always heard
  struct Person {
    int id = -1, pose = 0;
    float ph = 0, quiet = 0, cry = -1;
  };  // cry: seconds until a frightened person finds his voice, so a crowd does not scream as one
  Track tr[VEH_MAX];
  Person who[NPC_N];
  float lastT = -1, wall[6] = {60, 60, 60, 60, 60, 60}, street = .8f, strokeT = 0, screamT = 0, dive = 0;
  int tick = 0, look_ = 0, ground = 0, radioCar = -1, wasIn = -1;
  uint32_t radioGen = 0;
  int dial[VEH_MAX] = {};
  uint32_t dialGen[VEH_MAX] = {};
  bool mute = false, rode = false, wasReplay = false;
  vec3 eye, right{0, 0, 1}, lastPos;
  Rng r{606};
  // Some sounds are rationed. A few horns, voices and wings are a city; forty a minute from the same six samples are a machine. rate: per second; urgent ones
  // may run into debt.
  struct Ration {
    float n, most, rate;
    void fill(float dt) { n = std::min(most, n + rate * dt); }
    bool take(float urgent = 0) {
      if (n < 1 - urgent) return false;
      n -= 1;
      return true;
    }
  } horns{2, 2, .28f}, voices{3, 3, .55f}, wings{1, 1, .35f}, sparks{2, 2, 5}, bangs{4, 4, 9};
  Audio::Note lately[8];
  int late = 0;
  float busy = 0, airWall = 0, copT = 4;
  bool title = false, away = false;
  vec3 airP, airV;  // busy: how much has just gone off; the more, the less each new bang adds
  struct Spot {
    float g = 0, pan = 0;
  } near_[3], works;
  float grate = 0, water = 0, height = 0;
  int site = -1;

  static float fall(float d, float ref) { return 1 / (1 + (d / ref) * (d / ref)); }
  float pan(vec3 p, float soft = 3) const {
    vec3 d = p - eye;
    return clampf(dot(d, right) / (len(d) + soft), -.85f, .85f);
  }
  float hidden(vec3 p) const {
    vec3 d = p - eye;
    float L = len(d);
    return L < 3 ? 0.f : W.ray(eye, d / L, L - 1.6f) < L - 1.7f ? 1.f : 0.f;
  }
  // How far a one-shot carries, in metres to half its loudness.
  static float reach(int s) {
    switch (s) {
      case SX_BOOM:
        return 65;
      case SX_SHOT:
        return 38;
      case SX_SMG:
        return 32;
      case SX_CRASH:
        return 22;
      case SX_GLASS:
      case SX_SCREAM:
      case SX_WHISTLE:
        return 15;
      case SX_BACKFIRE:
        return 18;
      case SX_HORN:
        return 30;
      case SX_STEP:
      case SX_STEP_SOFT:
      case SX_STEP_METAL:
      case SX_STEP_WOOD:
      case SX_STEP_WET:
        return 3.2f;
      case SX_CLICK:
      case SX_RELOAD:
      case SX_SWING:
        return 5;
      case SX_BLOWOUT:
        return 20;
      case SX_CHATTER:
        return 7;
      case SX_PHONE:
        return 14;
      default:
        return 11;
    }
  }

  // Turns one entry of the diary into something to play.
  void tell(const Audio::Note &q, const Snap &s, float slow, bool rp) {
    if (q.sfx != SX_SHOT && q.sfx != SX_SMG && q.where != Audio::AT_SCREEN) {
      for (Audio::Note &o : lately)
        if (o.sfx == q.sfx && fabsf(q.t - o.t) < .07f && dot(o.p - q.p, o.p - q.p) < 4) {
          if (q.vol < o.vol * 1.4f) {
            o.t = q.t;
            return;
          }
          o.t = -9;
        }
      lately[late++ & 7] = q;
    }  // the same thing knocking again at once is one knock
    float vol = q.vol, pn = q.pan, dull = 0, wait = 0, pitch = q.pitch;
    int sfx = q.sfx, var = -1;
    const bool world = q.where == Audio::AT_PLACE || (rp && q.where == Audio::AT_HERO);
    if (world && (sfx == SX_SHOT || sfx == SX_SMG)) vol *= .8f;
    if (world) {
      float d = std::max(0.f, len(q.p - eye) - (rp ? 2.f : 4.f)), rf = reach(sfx);
      vol *= fall(d, rf);
      if (vol < .004f) return;
      pn = pan(q.p) * smooth(1, 8, d + 2);
      dull = sat((d - 12) / 260) * .8f;
      if (d > 5 && hidden(q.p + vec3{0, .6f, 0}) > 0) {
        dull += .30f;
        vol *= .72f;
      }
      if (d > 12) wait = d / 340;
    }
    if (sfx == SX_SKID || sfx == SX_SCRAPE_CAR || sfx == SX_SCRAPE) {
      int b = -1;
      float bd = 6;
      for (int i = 0; i < VEH_MAX; i++)
        if (tr[i].seen) {
          float d = len(s.veh_[i].p - q.p);
          if (d < bd) {
            bd = d;
            b = i;
          }
        }
      if (sfx != SX_SCRAPE || (b >= 0 && q.where == Audio::AT_PLACE)) {
        if (b >= 0) {
          float &e = sfx == SX_SKID ? tr[b].skid : tr[b].scrape;
          e = std::max(e, sat(q.vol * (sfx == SX_SKID ? 1.7f : 1.5f)));
        }
        return;
      }
    }  // sliding and scraping are kept up by the vehicle itself
    if (world && (sfx == SX_HORN || sfx == SX_SHOUT || sfx == SX_SCREAM || sfx == SX_FLUTTER)) {
      if (sfx == SX_HORN)
        for (const Track &t : tr)
          if (t.seen && t.d < 60 && dot(t.p - q.p, t.p - q.p) < 30) return;  // this near the car blows its own
      if (sfx == SX_SCREAM)
        for (int i = 0; i < NPC_N; i++)
          if (who[i].id >= 0 && dot(s.npc[i].p - q.p, s.npc[i].p - q.p) < 2) {
            who[i].cry = -1;
            who[i].quiet = 5;
            screamT = .6f;
          }  // and does not cry out a second time by himself
      if (!(sfx == SX_HORN ? horns : sfx == SX_FLUTTER ? wings : voices).take(vol > .28f ? 1.5f : 0)) return;
    } else if (world && (sfx == SX_CRASH || sfx == SX_THUD || sfx == SX_GLASS) && !bangs.take(vol > .4f ? 3.f : 0))
      return;
    else if (sfx == SX_RICO && !sparks.take())
      return;
    const float lp = slow * pitch;
    auto go = [&](int f, float v, float pa, float pi, float w, int k) {
      if (world) {
        v /= sqrtf(1 + busy);
        busy += v * v * 1.6f;
      }
      snd.push({f, k, v, pa, pi, dull, (int)((wait + w) / slow * Audio::SR), !world});
    };
    switch (sfx) {
      case SX_CHEER:
      case SX_OOH:
        go(sfx, vol, clampf(pn - .7f, -1, 1), lp, 0, 0);
        go(sfx, vol, clampf(pn + .7f, -1, 1), lp * .97f, .011f, 1);
        return;
      case SX_SHOUT:
      case SX_SCREAM: {
        const bool hi = pitch > 1.2f;
        const int n = sfx == SX_SHOUT ? Noises::VOX : 4;
        var = (hi ? n : 0) + r.i(n);
        go(sfx, vol, pn, (hi ? pitch / 1.6f : pitch) * slow * r.r(.95f, 1.06f), 0, var);
        return;
      }
      case SX_CRASH: {
        const int c = q.vol < .5f ? 0 : q.vol < .85f ? 2 : 4;
        go(sfx, vol * (c == 0 ? .75f : c == 2 ? 1.f : 1.25f), pn, lp, 0, c + r.i(2));
        if (c >= 2) {
          go(SX_DEBRIS, vol * .45f, pn, r.r(.9f, 1.1f) * slow, .12f, -1);
          if (r.chance(c == 4 ? .9f : .45f)) go(SX_GLASS, vol * .5f, pn, r.r(.9f, 1.1f) * slow, .015f, -1);
        }
        return;
      }
      case SX_RICO:
        go(sfx, vol, pn, lp, 0, r.chance(.22f) ? 3 + r.i(2) : r.i(3));
        return;  // most bullets only chip the wall, one in five sings
      case SX_BOOM:
        go(sfx, vol, pn, lp, 0, -1);
        go(SX_DEBRIS, vol * .5f, pn - .2f, .8f * slow, .55f, -1);
        go(SX_DEBRIS, vol * .35f, pn + .25f, 1.05f * slow, 1.1f, -1);
        go(SX_GLASS, vol * .4f, pn, .9f * slow, .05f, -1);
        return;
      default:
        go(sfx, vol, pn, lp, 0, var);
    }
  }

  // A vehicle's state from two pictures of it. Cars on rails have no engine of their own, so they get a gearbox here.
  void drive(Track &t, const VehS &v, float dt) {
    const VehSpec &q = VEH[v.kind];
    const MotorSpec &m = MOTOR[v.kind];
    if (t.gen != v.gen || !t.seen) {
      t = Track();
      t.gen = v.gen;
      t.p = v.p;
      t.rpm = m.idle;
    }
    t.seen = true;
    if (dt > 1e-4f) {
      vec3 nv = (v.p - t.p) / dt;
      if (len(nv) > 120) nv = t.v;
      const float k = 1 - expf(-14 * dt), o = t.sp;
      t.v = lerp(t.v, nv, k);
      t.sp = len(flat(t.v));
      t.still = t.sp < 1.5f ? t.still + dt : 0;
      t.lean = v.lights & VL_HORN ? t.lean + dt : 0;
      t.acc = damp(t.acc, (t.sp - o) / dt, 5, dt);
      t.p = v.p;
      t.pedal = damp(t.pedal, fabsf(v.ex[BX_CRANK] - t.crank) / dt, 6, dt);
      t.crank = v.ex[BX_CRANK];
      t.skid = std::max(0.f, t.skid - dt * 3);
      t.scrape = std::max(0.f, t.scrape - dt * 3.5f);
    }
    if (v.gear >= 0) {
      t.shift = t.gear != v.gear && t.gear > 0 && v.gear > 1;
      t.gear = v.gear;
      t.rpm = v.rpm;
      t.load = v.engine ? sat(fabsf(v.thr)) : 0;
      return;
    }
    const float want = t.acc > .25f ? .34f + t.acc * .20f : t.acc < -.6f ? 0 : .13f + .22f * sat(t.sp / q.vmax);
    t.load = damp(t.load, sat(want), 5, dt);
    static const float G[6] = {.15f, .28f, .44f, .63f, .82f, 1.05f};
    auto at = [&](int g) { return m.red * t.sp / (q.vmax * G[g]); };
    if (t.gear < 5 && at(t.gear) > m.red * lerp(.44f, .74f, t.load))
      t.gear++;
    else if (t.gear > 0 && at(t.gear - 1) < m.red * lerp(.34f, .52f, t.load))
      t.gear--;
    t.rpm = damp(t.rpm, std::max(m.idle * (1 + .5f * t.load * (t.sp < 2)), at(t.gear)), 9, dt);
  }

  void hear(const Snap &s, vec3 from, vec3 look, bool rp, bool paused, float rate, const std::function<bool(int)> &woman) {
    Scene &o = snd.post.put();
    o = Scene();
    eye = from;
    vec3 f = norm(flat(look));
    right = {-f.z, 0, f.x};
    float dt = s.t - lastT;
    const float t0 = lastT;
    if (dt < 0 || dt > .25f) dt = 0;
    lastT = s.t;
    tick++;
    for (Ration *q : {&horns, &voices, &wings, &bangs, &sparks}) q->fill(dt);
    busy *= expf(-2.2f * dt);
    const float slow = rp ? clampf(powf(rate, .62f), .34f, 1) : 1, cold = paused ? 0.f : 1.f;
    o.slow = slow;
    o.tape = rp ? .72f : paused ? .5f : 1;
    o.master = away ? 0 : paused ? .36f : .85f;
    const bool own = (s.mode == PM_CAR || s.mode == PM_BIKE) && s.veh >= 0 && s.veh_[s.veh].kind >= 0, brd = s.mode == PM_BOARD;
    const float sp = len(s.vel);

    // vehicles
    for (int i = 0; i < VEH_MAX; i++) {
      const VehS &c = s.veh_[i];
      if (c.kind < 0 || len(c.p - eye) > 480) {
        tr[i].seen = false;
        continue;
      }
      drive(tr[i], c, dt);
    }
    if (rp != wasReplay) {
      wasReplay = rp;
      snd.told = rp ? snd.told : snd.notes;
    }
    if (!rp) {
      for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++) tell(snd.note[i % Audio::NOTES], s, slow, false);
      snd.told = snd.notes;
    } else {
      for (long i = std::max(snd.told, snd.notes - Audio::NOTES); i < snd.notes; i++)
        if (snd.note[i % Audio::NOTES].where == Audio::AT_SCREEN) tell(snd.note[i % Audio::NOTES], s, 1, false);
      snd.told = snd.notes;
      if (dt > 0)
        for (long i = std::max(0L, snd.notes - Audio::NOTES); i < snd.notes; i++) {
          const Audio::Note &q = snd.note[i % Audio::NOTES];
          if (q.t > t0 && q.t <= s.t && q.where != Audio::AT_SCREEN) tell(q, s, slow, true);
        }
    }
    rides(o, s, own, rp, slow, cold);
    people(o, s, dt, slow, own, woman);
    place(o, s, brd, cold);
    wireless(o, s, own, rp);
    overhead(o, s, dt, slow, own && !rp, cold);
    if (own) {
      o.hum *= .55f;
      o.crowd *= .40f;
      o.subway = 0;
      for (float *q : {&o.birds, &o.leaves, &o.pigeons, &o.gulls, &o.crickets}) *q *= .6f;
    }
    if (title) {
      o.theme = 1;
      o.boom = 0;
      o.hum *= .6f;
      o.crowd *= .5f;
    }  // at the wheel the engine and the radio come first

    // the board, as it always sounded: speed, ground and grinding
    if (brd && !paused) {
      const bool gr = s.flags & SNF_GROUND;
      o.roll = gr ? sp * slow : 0;
      const Ground g = W.ground(s.pos.x, s.pos.z, s.pos.y + .1f);
      const bool plaza = fabsf(s.pos.x) < 44 && s.pos.z > 11 && s.pos.z < 45.5f;
      if (gr)
        ground = g.surf == SF_WOOD                                                      ? 3
                 : g.surf == SF_METAL                                                   ? 4
                 : g.surf == SF_BRICK                                                   ? 5
                 : g.surf != SF_CONCRETE && g.surf != SF_ASPHALT                        ? 0
                 : plaza                                                                ? s.pos.x < 0 ? 2 : 0
                 : s.pos.y > terrainY(s.pos.x, s.pos.z) + .05f || g.surf == SF_CONCRETE ? 1
                                                                                        : 0;
      o.under = ground;
      o.grind = s.flags & SNF_GRIND ? sat(sp / 6) * slow + .2f : 0;
      o.grindMetal = s.flags & SNF_METAL ? 1.f : 0.f;
      o.air = !(s.flags & (SNF_GROUND | SNF_GRIND | SNF_BAIL)) ? sat(sp / 8) : 0;
    }
    // wind in the ears: falling, flying off a ramp, or a motorcycle at speed
    dive = damp(dive, s.mode == PM_FOOT || s.mode == PM_RAGDOLL || (own && s.mode == PM_BIKE) ? sat((-s.vel.y - 5) / 22) : 0, 6, dt);
    o.fall = (dive + (own && s.mode == PM_BIKE ? .35f * sat((sp - 9) / 40) * sat((sp - 9) / 40) : 0)) * cold;
    if (s.mode == PM_SWIM && !paused) {
      strokeT -= dt * (.55f + sp * .5f);
      if (strokeT < 0) {
        strokeT = .80f;
        snd.push({SX_STROKE, -1, .20f + .10f * sat(sp / 2), r.r(-.3f, .3f), r.r(.9f, 1.12f) * slow, 0, 0, true});
      }
    }
    snd.post.send();
  }

  void rides(Scene &o, const Snap &s, bool own, bool rp, float slow, float cold) {
    for (int i = 0; i < VEH_MAX; i++) {
      Track &t = tr[i];
      if (!t.seen) {
        t.score = 0;
        continue;
      }
      const VehS &c = s.veh_[i];
      const bool big = c.kind == VK_TRUCK || c.kind == VK_BUS;
      t.d = len(c.p + vec3{0, .8f, 0} - eye);
      const float d = std::max(0.f, t.d - VEH[c.kind].half.x), a = fall(d, big                                           ? 11.f
                                                                           : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                                         : 7.5f) *
                                                                   smooth(170, 110, d);
      if ((i + tick) % 7 == 0) t.wall = t.d < 180 ? hidden(c.p + vec3{0, 1, 0}) : 1;
      const bool lit = c.lights & VL_HORN;
      if (!lit)
        t.horn = 0;
      else if (t.lean > 1.2f && t.d < 60)
        t.horn = 1;
      else if (!t.horn)
        t.horn = (own && i == s.veh) || (t.d < 60 && (!c.engine || (c.lights & VL_LEFT && c.lights & VL_RIGHT) || horns.take(t.d < 16 ? 1.5f : 0))) ? 1 : -1;
      t.score = a * (1 - .45f * t.wall) *
                ((c.engine ? .35f + .65f * std::max(t.load, sat(t.sp / 14)) : .15f * sat(t.sp / 3)) + (t.horn > 0 ? 2.f : 0) + t.skid + t.scrape);
      t.p = c.p;
    }
    static uint32_t slot[Audio::RIDES] = {};
    const int me = own ? s.veh : -1;
    slot[0] = me >= 0 ? s.veh_[me].gen : 0;
    auto idx = [&](uint32_t g) {
      if (g)
        for (int i = 0; i < VEH_MAX; i++)
          if (tr[i].seen && tr[i].gen == g) return i;
      return -1;
    };
    int best[Audio::RIDES - 1];
    int nb = 0;
    for (int k = 1; k < Audio::RIDES; k++)
      if (int i = idx(slot[k]); i >= 0) tr[i].score *= 1.4f;
    for (int n = 0; n < Audio::RIDES - 1; n++) {
      int b = -1;
      for (int i = 0; i < VEH_MAX; i++) {
        if (!tr[i].seen || i == me || tr[i].score < .0012f || (b >= 0 && tr[i].score <= tr[b].score)) continue;
        bool had = false;
        for (int j = 0; j < nb; j++) had |= best[j] == i;
        if (!had) b = i;
      }
      if (b < 0) break;
      best[nb++] = b;
    }
    for (int k = 1; k < Audio::RIDES; k++) {
      bool keep = false;
      for (int j = 0; j < nb; j++) keep |= slot[k] == tr[best[j]].gen;
      if (!keep) slot[k] = 0;
    }
    for (int j = 0; j < nb; j++) {
      bool in = false;
      for (int k = 1; k < Audio::RIDES; k++) in |= slot[k] == tr[best[j]].gen;
      for (int k = 1; !in && k < Audio::RIDES; k++)
        if (!slot[k]) {
          slot[k] = tr[best[j]].gen;
          in = true;
        }
    }
    const float wet = gEnv.wet;
    for (int k = 0; k < Audio::RIDES; k++) {
      const int i = idx(slot[k]);
      if (i < 0) continue;
      const Track &t = tr[i];
      const VehS &c = s.veh_[i];
      const bool mine = k == 0;
      RideIn &q = o.ride[k];
      q.key = t.gen;
      q.kind = c.kind;
      q.own = mine && !rp;
      q.engine = c.engine && waterY(c.p.x, c.p.z) < c.p.y + .5f;
      q.rpm = t.rpm;
      q.load = t.load;
      q.speed = t.sp;
      q.slip = std::max(t.skid, smooth(.30f, 1.0f, c.slide) * sat(t.sp / 4 + sat((t.rpm - 2500) / 3000)) * (VEH[c.kind].cls == VC_CAR));
      q.scrape = t.scrape;
      q.pedal = t.pedal;
      q.spray = wet;
      q.horn = t.horn > 0;
      q.beep = c.lights & VL_REVERSE;
      if (mine && !rp) {
        q.gain = c.kind == VK_SPORTBIKE ? .44f : c.kind == VK_SPORT ? .50f : c.kind == VK_MUSCLE ? .60f : .85f;
        q.dull = 0;
        if (tr[i].shift && VEH[c.kind].cls == VC_CAR && cold > 0) snd.push({SX_SHIFT, -1, .10f + .10f * t.load, r.r(-.15f, .15f), r.r(.8f, .95f), 0, 0, true});
      } else {
        float d = std::max(0.f, t.d - VEH[c.kind].half.x), big = c.kind == VK_TRUCK || c.kind == VK_BUS        ? 11.f
                                                                 : c.kind == VK_MUSCLE || c.kind == VK_CHOPPER ? 10.f
                                                                                                               : 7.5f;
        q.gain = .85f * fall(d, q.horn ? 16.f : big) * smooth(170, 110, d);
        q.pan = pan(c.p);
        q.dull = sat(sat((d - 10) / 200) * .7f + .28f * t.wall);
      }
      q.gain *= cold * (mine && !rp ? .72f + .28f * powf(cold, 2) : 1);
      vec3 u = norm(c.p - eye);
      const float away = q.own ? 0 : dot(t.v - (own && !rp ? s.vel : vec3{}), u);
      q.dop = clampf(340 / (340 + away), .75f, 1.35f) * slow;
      if (mine || t.d < 25) {
        Ground g = W.ground(c.p.x, c.p.z, c.p.y + .4f);
        q.soft = g.surf == SF_GRASS || g.surf == SF_DIRT ? 1.f : 0.f;
      }
      q.deck = onBridge(c.p) ? 1.f : 0.f;
    }
    {
      float sum = 0;
      for (int k = 1; k < Audio::RIDES; k++) sum += o.ride[k].gain * o.ride[k].gain;
      if (const float most = me >= 0 && !rp ? .78f : 1.2f; (sum = sqrtf(sum)) > most)
        for (int k = 1; k < Audio::RIDES; k++) o.ride[k].gain *= most / sum;
    }  // a pack of cars at his bumper never covers his own engine
    int sb[3] = {-1, -1, -1};
    for (int n = 0; n < 3; n++)
      for (int i = 0; i < VEH_MAX; i++)
        if (tr[i].seen && s.veh_[i].lights & VL_SIREN && i != sb[0] && i != sb[1] && (sb[n] < 0 || tr[i].d < tr[sb[n]].d)) sb[n] = i;
    static uint32_t wail[3] = {};
    for (uint32_t &w : wail) {
      bool in = false;
      for (int n = 0; n < 3; n++)
        if (sb[n] >= 0 && tr[sb[n]].gen == w) {
          in = true;
          sb[n] = -1;
        }
      if (!in) w = 0;
    }
    for (int n = 0; n < 3; n++)
      if (sb[n] >= 0)
        for (uint32_t &w : wail)
          if (!w) {
            w = tr[sb[n]].gen;
            break;
          }
    float all = 0;
    for (int k = 0; k < 3; k++)
      if (int i = idx(wail[k]); i >= 0) {
        const Track &t = tr[i];
        SirenIn &q = o.siren[k];
        const bool mine = i == me && !rp;
        q.key = t.gen;
        q.gain = (mine ? .075f : .085f * powf(fall(t.d, 30), .6f)) * (1 - .8f * smooth(2, 5, t.still)) * cold;
        all += q.gain * q.gain;
        q.pan = mine ? 0 : pan(t.p);
        q.near = mine ? s.veh_[i].lights & VL_HORN : t.d < 42 && t.still < 1;
        q.dull = mine ? .12f : sat(sat(t.d / 420) * .7f + .30f * t.wall);
        q.dop = clampf(340 / (340 + (mine ? 0 : dot(t.v - (own ? s.vel : vec3{}), norm(t.p - eye)))), .75f, 1.35f) * slow;
      }
    if (all = sqrtf(all) / .075f; all > 1)
      for (SirenIn &q : o.siren) q.gain /= all;  // three of them wail together, not three times as loud
  }
  static bool onBridge(vec3 p) { return p.x < BR_X0 - 60 && p.x > BR_X2 && fabsf(p.z - BR_Z) < BR_OUT && p.y > 6; }

  // Feet, voices and the murmur of everybody around.
  void people(Scene &o, const Snap &s, float dt, float slow, bool own, const std::function<bool(int)> &woman) {
    float sum = 0, side = 0;
    int steps = 0, a = -1, b = -1;
    screamT -= dt;
    const bool deaf = own || len(s.vel) > 4.5f;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &n = s.npc[i];
      Person &w = who[i];
      if (n.id < 0) {
        w.id = -1;
        continue;
      }
      const vec3 h = n.p + vec3{0, 1.5f, 0};
      const float d = len(h - eye);
      w.quiet -= dt;
      if (w.id != n.id) {
        w = {n.id, n.pose == PK_RAGDOLL ? 2 : 0, n.phase, r.r(0, 4), -1};
        continue;
      }
      const float k = 1 / (1 + (d / 13) * (d / 13));
      sum += k * (1 + .8f * n.talk + n.cheer);
      side += k * pan(h);
      if (n.talk > .3f && d < 16 && n.pose == PK_NONE) {
        if (a < 0 || d < len(s.npc[a].p - eye)) {
          b = a;
          a = i;
        } else if (b < 0 || d < len(s.npc[b].p - eye))
          b = i;
      }
      const bool fear = (n.pose == PK_RUN && n.b > .05f) || n.pose == PK_COWER;
      const int state = n.pose == PK_RAGDOLL ? 2 : fear ? 1 : 0;
      if (state != w.pose) {
        if (n.pose == PK_RAGDOLL && d < 60) snd.push({SX_THUD, -1, .5f * fall(d, 9), pan(h), r.r(1, 1.2f) * slow, 0, (int)(.28f * Audio::SR), false});
        if (fear || n.pose == PK_RAGDOLL) w.cry = n.pose == PK_RAGDOLL ? .05f : r.r(.1f, 1.6f);
        w.pose = state;
      }
      if (fear && w.cry < 0 && w.quiet < 0 && r.chance(dt * .3f)) w.cry = 0;
      if (w.cry >= 0 && (w.cry -= dt) < 0) {
        if (w.quiet < 0 && screamT < 0 && d < 60 && state && voices.take(d < 10 ? 1.f : 0)) {
          const bool hi = woman(i), loud = fear && r.chance(hi ? .75f : .35f);
          const int n4 = loud ? 4 : Noises::VOX;
          snd.push({loud ? SX_SCREAM : SX_SHOUT, (hi ? n4 : 0) + r.i(n4), (loud ? .85f : .6f) * fall(d, 24), pan(h), r.r(.94f, 1.08f) * slow, sat(d / 200),
                    (int)(d / 340 * Audio::SR), false});
          w.quiet = r.r(3, 8);
          screamT = r.r(.15f, .7f);
        }
      }
      const float step = PI;
      if (!deaf && d < 9 && n.speed > .4f && steps < 3 && n.pose != PK_RAGDOLL && floorf(n.phase / step) != floorf(w.ph / step) && fabsf(n.phase - w.ph) < 2) {
        steps++;
        const bool heel = woman(i) && n.id % 3 == 0 && n.speed < 2.5f;
        const Ground g = W.ground(n.p.x, n.p.z, n.p.y + .3f);
        snd.push({Audio::stepSfx(g.surf, gEnv.wet > .6f), -1, (.15f + .05f * n.speed) * fall(d, 3) * (heel ? 1.2f : 1), pan(n.p, 1),
                  (heel ? 1.45f : r.r(.92f, 1.1f)) * slow, 0, 0, false});
      }
      w.ph = n.phase;
    }
    o.crowd = .30f * sum / (sum + 11);
    o.crowdPan = sum > .01f ? clampf(side / sum, -.6f, .6f) * smooth(6, 1, sum) : 0;
    const int c[2] = {a, b};
    for (int k = 0; k < 2; k++)
      if (c[k] >= 0 && !own) {
        const NpcS &n = s.npc[c[k]];
        float d = len(n.p + vec3{0, 1.5f, 0} - eye);
        o.chat[k] = {(uint32_t)n.id + 1, woman(c[k]), .75f * fall(d, 2.6f) * sat(n.talk * 1.5f), pan(n.p, 1)};
      }
  }

  // The helicopter of the police, a car on fire, and the voices in a patrol car's radio.
  void overhead(Scene &o, const Snap &s, float dt, float slow, bool own, float cold) {
    if (s.law.heli) {
      if (dt > 1e-4f) {
        const vec3 v = (s.law.p - airP) / dt;
        airV = len(v) < 90 ? damp(airV, v, 6, dt) : vec3{};
        airP = s.law.p;
      }
      if (tick % 7 == 0) airWall = hidden(s.law.p);
      const vec3 d = s.law.p - eye;
      const float L = len(d);
      o.rotor = .30f * fall(L, 62) * (1 - .45f * airWall) * cold;
      o.rotorPan = pan(s.law.p) * .8f;
      o.rotorNear = sat(fall(L, 70) * (1 - .6f * airWall) * 1.4f);
      o.rotorDop = clampf(340 / (340 + dot(airV - (own ? s.vel : vec3{}), norm(d))), .8f, 1.25f) * slow;
    } else
      airP = eye;
    int cop = -1;
    for (int i = 0; i < VEH_MAX; i++)
      if (const Track &t = tr[i]; t.seen) {
        const VehS &c = s.veh_[i];
        if (c.lights & VL_FIRE) {
          const float a = fall(t.d, 9) * cold;
          if (a > o.fire) {
            o.fire = a;
            o.firePan = pan(c.p);
          }
        }
        if (c.kind == VK_POLICE && c.burn < .3f && t.d < 26 && (cop < 0 || t.d < tr[cop].d)) cop = i;
      }
    if (cop >= 0 && cold > 0 && (copT -= dt) < 0) {
      const bool mine = own && cop == s.veh;
      const float d = tr[cop].d;
      copT = r.r(5, 13);
      snd.push({SX_CHATTER, r.i(6), mine ? .30f : .34f * fall(std::max(0.f, d - 4), 7), mine ? .1f : pan(s.veh_[cop].p), r.r(.95f, 1.05f) * slow,
                mine ? 0 : .12f, 0, mine});
    }
  }

  // What the place itself sounds like.
  void place(Scene &o, const Snap &s, bool brd, float cold) {
    const vec3 p = eye;
    if (tick % 3 == 0 || tick < 8) {
      const int k = look_++ % 6;
      const float a = k * TAU / 6 + .35f;
      const float d = W.ray(p + vec3{0, 1.4f, 0}, yawDir(a), 120);
      wall[k] = d > 119 ? 200 : d;
      int in = 0;
      for (float w : wall) in += w < 45;
      street += (in / 6.f - street) * .2f;
    }
    for (int k = 0; k < 6; k++) o.wall[k] = wall[k];
    o.street = street;
    if (tick % 5 == 1) survey(p);
    const int ds = districtAt(s.pos);
    static const float CORE[] = {.80f, 1.0f, .90f, .95f, .82f, .75f, .72f, .55f, .30f, .32f, .45f, .35f},
                       FOLK[] = {.04f, .22f, .10f, .11f, .07f, .04f, .04f, .02f, .02f, 0, 0, 0};
    const float h = gEnv.hour, night = gEnv.night(), day = 1 - night, late = h > 12 ? 0 : smooth(.2f, 2.2f, h) * smooth(6.5f, 5, h);
    int moving = 0;
    for (const Track &t : tr) moving += t.seen && t.sp > 1.5f && t.d < 130;
    o.day = day;
    o.core = CORE[ds];
    o.hum = CORE[ds] * (1.12f - .22f * night - .32f * late) * (.80f + .030f * std::min(moving, 18)) * (1 + .35f * gEnv.wet) * lerp(1, .8f, smooth(8, 60, p.y)) *
            cold;
    o.crowd = (o.crowd + FOLK[ds] * (1 - .30f * night) * (1 - .8f * late) * (1 - .8f * gEnv.rain)) * cold;
    const float north = smooth(PARK_Z1 + 30, PARK_Z1 - 60, p.z) * smooth(PARK_X0 - 30, PARK_X0 + 40, p.x) * smooth(PARK_X1 + 30, PARK_X1 - 40, p.x),
                jersey = ds == DS_JERSEY ? smooth(NJ_SHORE, NJ_TOP - 80, p.x) : 0,
                dw = std::min(std::min(fabsf(p.x - SHORE_W), fabsf(p.x - SHORE_E)), fabsf(p.x - NJ_SHORE)), over = inRiver(p.x) ? 1.f : 0.f,
                shore = std::max(over, smooth(170, 15, dw));
    const bool bridge = onBridge(p);
    const float dry = 1 - gEnv.rain, dawn = 1 + .8f * smooth(4.5f, 5.8f, h) * smooth(9.5f, 7, h);
    o.birds = std::min(2.2f, 1.6f * (north * 1.0f + jersey * .7f + .07f) * std::max(day, smooth(4.3f, 5.2f, h) * smooth(12, 11, h)) * dawn * dry);
    o.leaves = (.10f + north * 1.05f + jersey * .75f) * (.6f + .4f * day) * (1 + .8f * gEnv.rain);
    o.gulls = shore * day * dry;
    o.water =
        std::max(1.4f * shore * smooth(75, 8, over > 0 ? 0 : dw) * smooth(26, 4, p.y), north * smooth(POND_R + 25, POND_R, len(vec2{p.x, p.z} - POND)) * .5f);
    o.crickets = (north + jersey * .9f) * smooth(.6f, 1, night) * dry;
    o.wind = .05f + .30f * over + (bridge ? .35f * smooth(5, 40, p.y) : 0) + .35f * smooth(12, 60, p.y) + .22f * gEnv.rain;
    o.rain = gEnv.rain;
    o.wet = gEnv.wet;
    int pg = 0;
    for (const BirdS &b : s.bird) pg += dot(b.p - p, b.p - p) < 30 * 30 && b.p.y > -50 && len(b.p) > .1f;
    o.pigeons = sat(pg / 7.f) * day * cold;
    o.hydrant = near_[0].g;
    o.hydrantPan = near_[0].pan;
    o.fountain = near_[1].g;
    o.fountainPan = near_[1].pan;
    o.steam = near_[2].g;
    o.steamPan = near_[2].pan;
    o.subway = grate;
    const bool shift = h > 7.2f && h < 17.8f;
    o.works = shift ? works.g * cold : 0;
    o.worksPan = works.pan;
    const vec3 bb{-10, 1, 22.8f};
    const float d = len(bb - eye), box = fall(d, 9);
    o.boom = brd ? std::max(.02f + .98f * box, .55f * smooth(6, 26, d)) : .85f * box * smooth(75, 30, d);
    vec3 q = bb - eye;
    o.boomPan =
        clampf(dot(q, right) / (len(q) + 4), -.7f, .7f) * (brd ? smooth(60, 26, d) : 1);  // the tape: the boom box in the plaza, and a walkman further away
  }
  // The slower questions: grates, hydrants, building sites. A few times a second is enough.
  void survey(vec3 p) {
    float g[3] = {};
    vec3 at[3];
    for (const Emitter &e : W.emit) {
      int k = e.kind == 0 ? 0 : e.kind == 1 || e.kind == 4 ? 1 : e.kind == 2 ? 2 : -1;
      if (k < 0) continue;
      vec3 d = e.p - p;
      if (fabsf(d.x) + fabsf(d.z) > 90) continue;
      float a = fall(len(d), k == 2 ? 3.2f : e.kind == 4 ? 4.f : 6.f);
      if (a > g[k]) {
        g[k] = a;
        at[k] = e.p;
      }
    }
    for (int k = 0; k < 3; k++) near_[k] = {g[k] < .004f ? 0 : g[k], g[k] > 0 ? pan(at[k]) : 0};
    float b = 0;
    vec3 w;
    for (const Prop &q : W.props)
      if (q.kind == PR_SHED || q.kind == PR_SAWHORSE) {
        vec3 d = q.p - p;
        if (fabsf(d.x) + fabsf(d.z) > 170) continue;
        const uint32_t h = (uint32_t)(int)(q.p.x * .02f) * 73856093u ^ (uint32_t)(int)(q.p.z * .02f) * 19349663u;
        if (h % 5 > 1) continue;
        float a = fall(len(d), 20);
        if (a > b) {
          b = a;
          w = q.p;
        }
      }
    works = {b < .03f ? 0 : b, b > 0 ? pan(w) : 0};  // two sheds in five have somebody at work behind them
    float dx = 99;
    if (p.x > SHORE_W && p.x < SHORE_E && p.z > PARK_Z1 && p.y < 12)
      dx = std::min(std::min(fabsf(p.x - avX(A8)), fabsf(p.x - avX(A6))), std::min(fabsf(p.x - avX(ALEX)), fabsf(p.x - bwayX(p.z))));
    grate = smooth(24, 7, dx);
  }

  // The set in the player's car: loud at the wheel, muffled through the doors when he has got out.
  void wireless(Scene &o, const Snap &s, bool own, bool rp) {
    if (!rp) {
      const int in = own && VEH[s.veh_[s.veh].kind].cls != VC_BICYCLE ? s.veh : -1;
      if (in >= 0 && in == wasIn && dialGen[in] == s.veh_[in].gen) {
        if (dial[in] != snd.station) {
          dial[in] = snd.station;
          mute = snd.station == ST_OFF;
        }
      }
      if (in >= 0 && (in != wasIn || s.veh_[in].gen != radioGen)) {
        const VehS &c = s.veh_[in];
        radioCar = in;
        radioGen = c.gen;
        if (dialGen[in] != c.gen) {
          static const int8_t TASTE[VK_N][3] = {{ST_CANDELA, ST_CHATTER, ST_CRATE},  {ST_CHATTER, ST_BLUE, ST_MIRROR},    {ST_MIRROR, ST_GUTTER, ST_CANDELA},
                                                {ST_MIRROR, ST_CRATE, ST_MIRROR},    {ST_GUTTER, ST_CRATE, ST_GUTTER},    {ST_CRATE, ST_CANDELA, ST_CHATTER},
                                                {ST_BLUE, ST_MIRROR, ST_BLUE},       {ST_CHATTER, ST_BLUE, ST_CRATE},     {ST_CANDELA, ST_GUTTER, ST_CHATTER},
                                                {ST_CHATTER, ST_CANDELA, ST_GUTTER}, {ST_BLUE, ST_CHATTER, ST_CANDELA},   {ST_MIRROR, ST_GUTTER, ST_CRATE},
                                                {ST_GUTTER, ST_GUTTER, ST_BLUE},     {ST_CANDELA, ST_MIRROR, ST_CANDELA}, {}};
          dialGen[in] = c.gen;
          dial[in] = mute ? (int)ST_OFF : rode ? TASTE[c.kind][c.gen % 3] : (int)ST_MIRROR;
          rode = true;
        }
        snd.tune(dial[in]);
      }
      wasIn = in;
    }
    if (radioCar < 0 || !tr[radioCar].seen || tr[radioCar].gen != radioGen) return;
    const VehS &c = s.veh_[radioCar];
    if (c.burn > .5f || waterY(c.p.x, c.p.z) > c.p.y + .9f) return;
    const bool closed = VEH[c.kind].cls == VC_CAR;
    int holes = 0;
    for (int g : {VP_GLASS_F, VP_GLASS_R, VP_GLASS_L, VP_GLASS_RT, VP_DOOR_FL, VP_DOOR_FR}) holes += c.broken >> g & 1;
    const float open = std::min(1.f, holes * .25f + sat(fabsf(c.door)) * .7f);
    if (own && s.veh == radioCar) {
      const bool hood = !rp && tr[radioCar].d < VEH[c.kind].half.x + .4f;  // the camera on the bonnet hears what the driver hears
      o.radio = closed ? hood ? 1.f : .85f : .62f;
      o.radioDull = closed ? rp ? .16f : 0 : .10f;
      if (closed) {
        o.inside = (hood ? .72f : .24f) * (1 - .8f * open);
        o.roof = gEnv.rain * (hood ? 1.f : .5f);
      }
      if (rp) o.radio *= .45f;
    } else {
      const float d = std::max(0.f, len(c.p + vec3{0, 1, 0} - eye) - 2);
      o.radio = d > 60 ? 0 : (.50f + .3f * open) * fall(d, 7) * smooth(60, 40, d);
      o.radioPan = pan(c.p) * smooth(1, 6, d);
      o.radioDull = sat((closed ? .62f : .25f) - .38f * open + d * .004f + .15f * tr[radioCar].wall);
    }
  }
};
static Ears ears;
