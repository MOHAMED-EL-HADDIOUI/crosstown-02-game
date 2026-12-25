// ============================================================================
//  19. INK
//      Everything flat is drawn with this: lettering, icons, plates, brush
//      strokes. Glyphs and icons are kept as distance fields and shapes are
//      worked out per pixel, so edges stay sharp at any window size. Units are
//      those of the 720-high canvas of `ui`.
// ============================================================================

enum Face {
  FN_BODY,
  FN_CAPS,
  FN_STEN,
  FN_MARK,
  FN_DIN,
  FN_TAPE,
  FN_N
};  // reading text, loud capitals, crate stencil, marker pen, road-sign figures, camcorder
enum Icon {
  IC_ARROW,
  IC_DOT,
  IC_STAR,
  IC_FLAG,
  IC_PHONE,
  IC_COP,
  IC_CAR,
  IC_SPRAY,
  IC_PISTOL,
  IC_CROSS,
  IC_SHIELD,
  IC_JOB,
  IC_RAMP,
  IC_CASH,
  IC_SKULL,
  IC_SMILE,
  IC_BOARD,
  IC_BMX,
  IC_MOTO,
  IC_WALK,
  IC_TAPE,
  IC_FIST,
  IC_BAT,
  IC_SMG,
  IC_HEART,
  IC_RADIO,
  IC_SUN,
  IC_MOON,
  IC_RAIN,
  IC_PIN,
  IC_FLAME,
  IC_WRENCH,
  IC_CHEV,
  IC_SWIM,
  IC_MAP,
  IC_KEY,
  IC_N
};

static const char *VS_INK = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aU; layout(location=2) in vec4 aK; layout(location=3) in vec2 aM; layout(location=4) in vec4 aC; layout(location=5) in vec4 aD; uniform vec2 uScr;
out vec2 vU; flat out vec4 vK; flat out vec2 vM; out vec4 vC; flat out vec4 vD; void main(){ vU=aU; vK=aK; vM=aM; vC=aC; vD=aD; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
// vK.x says what: 0 plain with alpha from vU.x, 1 glyph, 2 rounded box, 3 arc, 4 stripes, 5 checks, 6 brush stroke, 7 spray. Lengths are in canvas units, uPx
// is the size of a pixel.
static const char *FS_INK = R"GLSL(
in vec2 vU; flat in vec4 vK; flat in vec2 vM; in vec4 vC; flat in vec4 vD; out vec4 o; uniform sampler2D uFont,uNoise; uniform float uPx;
float cov(float d){ return clamp(d/uPx+.5,0.,1.); }
float box(vec2 p,vec2 h,float r){ vec2 q=abs(p)-h+r; return r-length(max(q,0.))-min(max(q.x,q.y),0.); }
void main(){
  int k=int(vK.x+.5); vec4 c=vC; float a=1.;
  if(k==0) a=clamp(vU.x,0.,1.);
  else if(k==1){ float d=(texture(uFont,vU).r-.5)*vK.y; if(vM.x>0.){ vec4 n=texture(uNoise,gl_FragCoord.xy*uPx*.0045+vM.y); d-=vM.x*smoothstep(.50,.78,n.r)*(.4+n.b); } if(vK.w>0.) a=smoothstep(-vK.w,vK.w,d+vK.z); else { float f=cov(d); a=cov(d+vK.z); c=vec4(mix(vD.rgb,vC.rgb,vK.z>0.?f:1.),mix(vD.a*vC.a,vC.a,f)); } }
  else if(k==2){ float d=box(vU,vK.yz,vK.w); if(vM.y>0.) a=smoothstep(-vM.y,vM.y,d); else { a=cov(d); if(vM.x>0.) c=mix(vec4(vD.rgb,vD.a*vC.a),vC,cov(d-vM.x)); } }
  else if(k==3){ float r=length(vU),d=vK.z-abs(r-vK.y),s=vM.y-vM.x; if(s<6.28){ float q=mod(atan(vU.y,vU.x)-vM.x,6.2831853),e=q<s?min(q,s-q):-min(q-s,6.2831853-q); d=min(d,e*r); } a=cov(d); }
  else if(k<6){ a=cov(box(vU,vK.yz,vK.w)); float z=abs(vM.x),m; if(k==4){ m=cov((abs(fract((vU.x+vU.y)/z+vM.y)-.5)-.25)*z*.7); } else { vec2 q=(abs(fract((vU+vK.yz)/z*.5)-.5)-.25)*z*2.; vec2 s=vec2(cov(q.x),cov(q.y)); m=s.x*s.y+(1.-s.x)*(1.-s.y); } c=mix(vec4(vD.rgb,vD.a*vC.a),vC,m); }
  else if(k==6){ vec2 h=vK.yz; float n=texture(uNoise,vec2(vU.x*.0009,vU.y*.016)+vM.y).r,e=texture(uNoise,vec2(vU.x*.004+vM.y,vU.y*.011)).g,g=texture(uNoise,vU*.013+vM.y).b,x=vU.x/h.x*.5+.5; float d=min(h.x-abs(vU.x)-h.y*(.15+1.1*smoothstep(.35,.7,n)),h.y-abs(vU.y)-h.y*.24*smoothstep(.40,.66,e)); a=smoothstep(-.7,.9,d)*(1.-.96*smoothstep(.0,.09,x*1.02-.70-(1.-n)*.52-g*.06))*clamp((vM.x-x)*24.,0.,1.); }
  else { float r=length(vU)/vK.y,g=texture(uNoise,vU*.0065+vM.y).b,f=texture(uNoise,vU*.0026+vM.y).r; a=smoothstep(1.,.05,r+(f-.5)*.5); a=clamp(a*1.25,0.,1.)*mix(smoothstep(1.02-a,1.32-a,g+.32),1.,smoothstep(.55,.95,a)); }
  o=vec4(c.rgb,c.a*a);
}
)GLSL";

struct InkFx {
  float ol = 0;
  vec4 oc{.045f, .04f, .06f, 1};
  float drop = 0, slant = 0, track = 0, wear = 0, soft = 0;
  vec4 low{0, 0, 0, -1};
};  // outline and its colour, drop shadow, slant, extra spacing (ems), chipped paint, blur, colour at the foot of the letters
struct Ink {
  struct V {
    float x, y, u, v, k[4], m[2];
    uint8_t c[4], d[4];
  };
  struct Glyph {
    float u0 = 0, v0 = 0, u1 = 0, v1 = 0, w = 0, h = 0, ox = 0, oy = 0, adv = 0;
  };  // texture corners, then size, offset of the lower left corner and advance in ems
  typedef InkFx Fx;
  static const int N = 2048, IRIM = 18;
  static const unsigned NIGHT = 0x0f0d13, PAPER = 0xf7f0de, CAB = 0xfbb51c, STOP = 0xe5361f, GO = 0x5bd07a, SIGN = 0x0c6b45, COP = 0x3d7bff, DUST = 0x8d8676;
  std::vector<V> vb;
  Glyph gl[FN_N][96], ic[IC_N];
  float cap[FN_N] = {}, em[FN_N] = {}, rim[FN_N] = {}, px = 1, W = 1280, H = 720, dim = 1, y0 = -1e9f, y1 = 1e9f;
  GLuint tex = 0, vao = 0, vbo = 0, fb = 0;
  int pw = 0, ph = 0;
  Prog prog;  // dim: alpha of everything drawn; y0, y1: letters are cut off outside
  struct Tf {
    float c = 1, s = 0, x = 0, y = 0, k = 1;
  } tf;  // turn, scale and shift applied to what is drawn
  struct Turn {
    Ink &i;
    Tf old;
    Turn(Ink &q, float cx, float cy, float a, float k = 1) : i(q), old(q.tf) {
      Tf n;
      float c = cosf(a) * k, s = sinf(a) * k;
      n.k = old.k * k;
      n.c = old.c * c - old.s * s;
      n.s = old.s * c + old.c * s;
      float ox = cx - (c * cx - s * cy), oy = cy - (s * cx + c * cy);
      n.x = old.c * ox - old.s * oy + old.x;
      n.y = old.s * ox + old.c * oy + old.y;
      i.tf = n;
    }
    ~Turn() { i.tf = old; }
  };
  struct Dim {
    Ink &i;
    float old;
    Dim(Ink &q, float a) : i(q), old(q.dim) { i.dim *= a; }
    ~Dim() { i.dim = old; }
  };
  static vec4 C(unsigned h, float a = 1) {
    vec3 c = rgb(h);
    return {c.x, c.y, c.z, a};
  }
  static vec4 lit(vec4 c, float k) { return {c.x * k, c.y * k, c.z * k, c.w}; }

  // ---- baking ----
  static void edt1(const float *f, float *d, int n, int *v, float *z) {  // squared distances along one row (Felzenszwalb and Huttenlocher)
    int k = 0;
    v[0] = 0;
    z[0] = -1e20f;
    z[1] = 1e20f;
    for (int q = 1; q < n; q++) {
      float s;
      do {
        int r = v[k];
        s = ((f[q] + (float)q * q) - (f[r] + (float)r * r)) / (2.f * (q - r));
      } while (s <= z[k] && --k > -1);
      k++;
      v[k] = q;
      z[k] = s;
      z[k + 1] = 1e20f;
    }
    k = 0;
    for (int q = 0; q < n; q++) {
      while (z[k + 1] < q) k++;
      float e = (float)(q - v[k]);
      d[q] = e * e + f[v[k]];
    }
  }
  static void edt(std::vector<float> &g, int w, int h) {
    int m = std::max(w, h);
    std::vector<float> f(m), d(m), z(m + 1);
    std::vector<int> v(m);
    for (int x = 0; x < w; x++) {
      for (int y = 0; y < h; y++) f[y] = g[y * w + x];
      edt1(f.data(), d.data(), h, v.data(), z.data());
      for (int y = 0; y < h; y++) g[y * w + x] = d[y];
    }
    for (int y = 0; y < h; y++) {
      edt1(&g[y * w], d.data(), w, v.data(), z.data());
      memcpy(&g[y * w], d.data(), w * 4);
    }
  }
  // Bridges that hold the insides of stencil letters: x of the gap as a share of the letter's width, and which heights it covers.
  static void bridges(CGContextRef g, char c, CGRect b, float e) {
    struct Cut {
      const char *of;
      float x, y0, y1;
    };
    static const Cut K[] = {{"CGOQ0368S&", .5f, -1, 2}, {"9", .5f, -1, 2},   {"DBPR", .40f, -1, 2}, {"A4", .5f, -1, 2},
                            {"U", .5f, -1, .5f},        {"EF", .42f, -1, 2}, {"HN", .5f, .2f, .9f}};
    CGContextSetGrayFillColor(g, 0, 1);
    for (auto &k : K)
      if (strchr(k.of, c)) {
        float w = e * .046f, x = (float)(b.origin.x + b.size.width * k.x);
        if (c == '4') x = (float)(b.origin.x + b.size.width * .46f);
        CGContextFillRect(g, CGRectMake(x - w * .5f, b.origin.y + b.size.height * k.y0, w, b.size.height * (k.y1 - k.y0)));
      }
  }
  void bake() {
    struct Job {
      int w, h, x = 0, y = 0;
      float rim;
      std::function<void(CGContextRef)> draw;
      Glyph *out;
    };
    std::vector<Job> job;
    const float SS = 2;  // drawn at twice the size, then measured
    static const char *names[FN_N] = {"HelveticaNeue-CondensedBold", F_COND, F_IMPACT, F_MARK, "DINCondensed-Bold", F_VCR};
    static const float E[FN_N] = {60, 64, 104, 76, 80, 52}, RM[FN_N] = {11, 10, 15, 12, 13, 9};
    std::vector<CTFontRef> fonts;
    for (int f = 0; f < FN_N; f++) {
      CFStringRef s = CFStringCreateWithCString(nullptr, names[f], kCFStringEncodingUTF8);
      CTFontRef ft = CTFontCreateWithName(s, E[f] * SS, nullptr);
      CFRelease(s);
      fonts.push_back(ft);
      em[f] = E[f];
      rim[f] = RM[f];
      cap[f] = (float)CTFontGetCapHeight(ft) / (E[f] * SS);
      for (int c = 32; c < 127; c++) {
        int k = f == FN_STEN && c >= 'a' && c <= 'z' ? c - 32 : c;
        UniChar u = (UniChar)k;
        CGGlyph gg;
        CTFontGetGlyphsForCharacters(ft, &u, &gg, 1);
        CGRect b;
        CGSize ad;
        CTFontGetBoundingRectsForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &b, 1);
        CTFontGetAdvancesForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &ad, 1);
        Glyph &o = gl[f][c - 32];
        float e = E[f] * SS, r = RM[f] * SS;
        o.adv = (float)ad.width / e;
        if (c == 32 || k != c) continue;
        Job j;
        j.w = (int)ceil((b.size.width + 2 * r) / SS) + 1;
        j.h = (int)ceil((b.size.height + 2 * r) / SS) + 1;
        j.rim = RM[f];
        j.out = &o;
        o.w = j.w / E[f];
        o.h = j.h / E[f];
        o.ox = (float)(b.origin.x - r) / e;
        o.oy = (float)(b.origin.y - r) / e;
        CGPoint p{r - b.origin.x, r - b.origin.y};
        j.draw = [=](CGContextRef g) {
          CGContextSetGrayFillColor(g, 1, 1);
          CTFontDrawGlyphs(ft, &gg, &p, 1, g);
          if (f == FN_STEN) bridges(g, (char)c, CGRectMake(r, r, b.size.width, b.size.height), e);
        };
        job.push_back(j);
      }
    }
    for (int i = 0; i < IC_N; i++) {
      Job j;
      j.w = j.h = 96 + 2 * IRIM;
      j.rim = IRIM;
      j.out = &ic[i];
      const float w = (96 + 2 * IRIM) / 96.f;
      ic[i] = {0, 0, 0, 0, w, w, -w * .5f, -w * .5f, 1};
      j.draw = [i](CGContextRef g) {
        CGContextScaleCTM(g, 2, 2);
        CGContextTranslateCTM(g, IRIM, IRIM);
        Paint p{g, 96, 96};
        paintIcon(i, p);
      };
      job.push_back(j);
    }
    std::vector<int> ord(job.size());
    for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i;
    std::sort(ord.begin(), ord.end(), [&](int a, int b) { return job[a].h > job[b].h; });
    int cx = 1, cy = 1, row = 0;
    for (int i : ord) {
      Job &j = job[i];
      if (cx + j.w + 1 > N) {
        cx = 1;
        cy += row + 1;
        row = 0;
      }
      j.x = cx;
      j.y = cy;
      cx += j.w + 1;
      row = std::max(row, j.h);
    }
    const int NH = (cy + row + 4) & ~3;
    std::vector<uint8_t> out((size_t)N * NH, 0);
    World::parallel((int)job.size(), [&](int q) {
      Job &j = job[ord[q]];
      const int w = j.w * 2, h = j.h * 2;
      std::vector<uint8_t> a((size_t)w * h, 0);
      CGColorSpaceRef cs = CGColorSpaceCreateDeviceGray();
      CGContextRef g = CGBitmapContextCreate(a.data(), w, h, 8, w, cs, kCGImageAlphaNone);
      CGColorSpaceRelease(cs);
      j.draw(g);
#ifdef _WIN32
      winCGReadGray(g, a.data());
#endif
      CGContextRelease(g);
      std::vector<float> in(a.size()), ex(a.size());
      for (size_t i = 0; i < a.size(); i++) {
        float v = a[i] / 255.f, e = std::max(0.f, .5f - v), n = std::max(0.f, v - .5f);
        ex[i] = v <= 0 ? 1e12f : e * e;
        in[i] = v >= 1 ? 1e12f : n * n;
      }
      edt(ex, w, h);
      edt(in, w, h);
      for (int y = 0; y < j.h; y++)
        for (int x = 0; x < j.w; x++) {
          float d = 0;
          for (int k = 0; k < 4; k++) {
            size_t i = (size_t)(y * 2 + (k >> 1)) * w + x * 2 + (k & 1);
            d += sqrtf(in[i]) - sqrtf(ex[i]);
          }
          out[(size_t)(j.y + y) * N + j.x + x] = (uint8_t)(sat(d * .125f / (2 * j.rim) + .5f) * 255 + .5f);
        }
      j.out->u0 = (float)j.x / N;
      j.out->u1 = (float)(j.x + j.w) / N;
      j.out->v0 = (float)j.y / NH;
      j.out->v1 = (float)(j.y + j.h) / NH;
    });
    for (int c = 'a'; c <= 'z'; c++) gl[FN_STEN][c - 32] = gl[FN_STEN][c - 64];
    for (auto f : fonts) CFRelease(f);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    tex = makeTex(N, NH, GL_R8, GL_RED, GL_UNSIGNED_BYTE, out.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  }
  // The icons, white on black in a square of 96 with y up.
  static void paintIcon(int i, Paint &p) {
    const unsigned W_ = 0xffffff, K = 0;
    auto star = [&](float x, float y, float R0, float r, int n, unsigned c) {
      std::vector<vec2> q;
      for (int k = 0; k < n * 2; k++) {
        float a = PI / 2 + PI * k / n, d = k & 1 ? r : R0;
        q.push_back({x + cosf(a) * d, y + sinf(a) * d});
      }
      p.poly(c, q);
    };
    auto bar = [&](float x0, float y0, float x1, float y1, float w, unsigned c = 0xffffff) { p.line(c, x0, y0, x1, y1, w); };
    auto shield = [&](unsigned c, float s) {
      std::vector<vec2> q = {{0, 44}, {16, 36}, {36, 34}};
      for (int k = 0; k <= 8; k++) {
        float a = k / 8.f;
        q.push_back({36 * cosf(a * PI / 2), 8 - 50 * sinf(a * PI / 2)});
      }
      std::vector<vec2> o;
      for (vec2 v : q) o.push_back({48 + v.x * s, 46 + v.y * s});
      for (size_t k = q.size(); k-- > 1;) o.push_back({48 - q[k].x * s, 46 + q[k].y * s});
      p.poly(c, o);
    };
    auto wheels = [&](float a, float b, float y, float r, float w) {
      p.ring(W_, a, y, r, w);
      p.ring(W_, b, y, r, w);
    };
    switch (i) {
      case IC_ARROW:
        p.poly(W_, {{48, 94}, {82, 8}, {48, 28}, {14, 8}});
        break;
      case IC_DOT:
        p.disc(W_, 48, 48, 34);
        break;
      case IC_STAR:
        star(48, 45, 48, 20, 5, W_);
        break;
      case IC_FLAG:
        p.fill(W_, 18, 4, 9, 88);
        p.poly(W_, {{27, 90}, {54, 82}, {84, 90}, {84, 46}, {54, 38}, {27, 46}});
        p.fill(K, 27, 68, 19, 13);
        p.fill(K, 46, 53, 19, 14);
        p.fill(K, 65, 69, 19, 13);
        break;
      case IC_PHONE:
        for (int k = 0; k < 12; k++) {
          float a = PI * (.15f + .7f * k / 11), b = PI * (.15f + .7f * (k + 1) / 11);
          if (k < 11) bar(48 + 34 * cosf(a), 34 + 34 * sinf(a), 48 + 34 * cosf(b), 34 + 34 * sinf(b), 17);
        }
        bar(18, 44, 16, 30, 24);
        bar(78, 44, 80, 30, 24);
        break;
      case IC_COP:
        p.fill(W_, 12, 12, 72, 15);
        p.fill(W_, 26, 27, 44, 22);
        p.disc(W_, 48, 48, 22);
        bar(48, 80, 48, 92, 7);
        bar(19, 70, 10, 79, 7);
        bar(77, 70, 86, 79, 7);
        break;
      case IC_CAR:
        p.poly(W_, {{24, 82}, {72, 82}, {82, 54}, {90, 46}, {90, 18}, {6, 18}, {6, 46}, {14, 54}});
        p.fill(W_, 12, 6, 16, 16);
        p.fill(W_, 68, 6, 16, 16);
        p.poly(K, {{31, 74}, {65, 74}, {71, 54}, {25, 54}});
        p.disc(K, 22, 36, 7);
        p.disc(K, 74, 36, 7);
        p.fill(K, 38, 28, 20, 6);
        break;
      case IC_SPRAY:
        p.fill(W_, 26, 4, 40, 54);
        p.poly(W_, {{26, 58}, {66, 58}, {58, 70}, {34, 70}});
        p.fill(W_, 38, 70, 16, 12);
        p.fill(K, 26, 38, 40, 6);
        p.disc(W_, 74, 80, 5);
        p.disc(W_, 86, 88, 5);
        p.disc(W_, 88, 74, 5);
        break;
      case IC_PISTOL:
        p.poly(W_, {{6, 74}, {90, 74}, {90, 54}, {58, 54}, {54, 38}, {40, 38}, {32, 8}, {8, 12}, {17, 50}, {6, 56}});
        p.poly(K, {{40, 53}, {51, 53}, {48, 44}, {38, 44}});
        p.fill(K, 58, 62, 26, 3);
        break;
      case IC_CROSS:
        p.fill(W_, 33, 6, 30, 84);
        p.fill(W_, 6, 33, 84, 30);
        break;
      case IC_SHIELD:
        shield(W_, 1);
        break;
      case IC_JOB:
        p.fill(W_, 6, 12, 84, 56);
        p.fill(W_, 30, 68, 36, 16);
        p.fill(K, 38, 68, 20, 8);
        p.fill(K, 6, 38, 84, 5);
        p.fill(W_, 41, 34, 14, 14);
        break;
      case IC_RAMP:
        p.poly(W_, {{4, 8}, {62, 8}, {62, 40}, {40, 32}, {20, 18}});
        bar(26, 46, 62, 74, 10);
        p.poly(W_, {{84, 90}, {50, 82}, {76, 54}});
        break;
      case IC_CASH:
        p.text("$", F_COND, 122, 48, 48, W_);
        break;
      case IC_SKULL:
        p.disc(W_, 48, 54, 38, 36);
        p.fill(W_, 28, 6, 40, 28);
        p.disc(K, 32, 50, 11, 12);
        p.disc(K, 64, 50, 11, 12);
        p.poly(K, {{48, 40}, {54, 28}, {42, 28}});
        p.fill(K, 39, 6, 4, 14);
        p.fill(K, 53, 6, 4, 14);
        break;
      case IC_SMILE:
        p.disc(W_, 48, 48, 42);
        p.disc(K, 33, 60, 6, 9);
        p.disc(K, 63, 60, 6, 9);
        for (int k = 0; k < 10; k++) {
          float a = PI * (1.15f + .7f * k / 10), b = PI * (1.15f + .7f * (k + 1) / 10);
          bar(48 + 26 * cosf(a), 46 + 26 * sinf(a), 48 + 26 * cosf(b), 46 + 26 * sinf(b), 7, K);
        }
        break;
      case IC_BOARD:
        bar(20, 50, 76, 50, 11);
        bar(20, 50, 7, 60, 11);
        bar(76, 50, 89, 60, 11);
        p.disc(W_, 28, 30, 12);
        p.disc(W_, 68, 30, 12);
        p.fill(W_, 24, 36, 8, 12);
        p.fill(W_, 64, 36, 8, 12);
        break;
      case IC_BMX:
        wheels(22, 74, 26, 17, 7);
        bar(22, 26, 40, 54, 6);
        bar(40, 54, 66, 56, 6);
        bar(40, 54, 46, 26, 6);
        bar(46, 26, 66, 56, 6);
        bar(22, 26, 46, 26, 6);
        bar(74, 26, 64, 70, 6);
        bar(64, 70, 74, 76, 6);
        bar(40, 54, 38, 62, 6);
        bar(30, 64, 46, 62, 7);
        break;
      case IC_MOTO:
        wheels(20, 76, 24, 15, 10);
        p.poly(W_, {{26, 40}, {52, 34}, {68, 52}, {60, 66}, {44, 66}, {38, 54}, {12, 58}, {10, 50}});
        bar(76, 24, 62, 68, 7);
        bar(62, 68, 50, 76, 7);
        p.fill(W_, 34, 22, 24, 16);
        break;
      case IC_WALK:
        p.disc(W_, 56, 84, 10);
        bar(52, 66, 44, 42, 15);
        bar(44, 42, 60, 26, 11);
        bar(60, 26, 58, 6, 11);
        bar(42, 40, 32, 22, 11);
        bar(32, 22, 16, 10, 11);
        bar(54, 66, 70, 52, 9);
        bar(70, 52, 80, 56, 9);
        bar(48, 66, 32, 56, 9);
        bar(32, 56, 28, 42, 9);
        break;
      case IC_TAPE:
        p.fill(W_, 4, 24, 60, 48);
        p.poly(W_, {{68, 44}, {92, 26}, {92, 70}, {68, 54}});
        p.disc(K, 22, 50, 8);
        p.disc(K, 46, 50, 8);
        break;
      case IC_FIST:
        p.fill(W_, 22, 30, 60, 38);
        for (int k = 0; k < 4; k++) bar(29 + k * 15.f, 44, 29 + k * 15.f, 72, 14);
        bar(20, 38, 40, 34, 17);
        p.fill(W_, 32, 4, 40, 30);
        for (int k = 0; k < 3; k++) bar(36.5f + k * 15, 50, 36.5f + k * 15, 74, 2.5f, K);
        bar(20, 47, 46, 43, 3, K);
        break;
      case IC_BAT:
        for (int k = 0; k < 12; k++) bar(12 + k * 6.4f, 12 + k * 6.4f, 18 + k * 6.4f, 18 + k * 6.4f, 7 + std::min(12.f, std::max(0.f, k - 3.f) * 2.1f));
        bar(8, 16, 16, 8, 7);
        break;
      case IC_SMG:
        p.fill(W_, 14, 50, 62, 24);
        p.fill(W_, 76, 58, 18, 8);
        p.poly(W_, {{30, 52}, {46, 52}, {42, 4}, {26, 6}});
        p.poly(W_, {{58, 52}, {72, 52}, {76, 24}, {62, 24}});
        p.fill(W_, 2, 60, 14, 6);
        p.fill(W_, 2, 40, 6, 26);
        p.fill(K, 22, 63, 40, 3);
        break;
      case IC_HEART:
        p.disc(W_, 29, 62, 23);
        p.disc(W_, 67, 62, 23);
        p.poly(W_, {{8.5f, 52}, {48, 6}, {87.5f, 52}, {66, 66}, {30, 66}});
        break;
      case IC_RADIO:
        p.fill(W_, 4, 10, 88, 52);
        bar(20, 62, 70, 90, 6);
        p.disc(K, 28, 36, 16);
        p.disc(W_, 28, 36, 8);
        p.fill(K, 52, 42, 32, 10);
        p.fill(K, 52, 22, 32, 6);
        break;
      case IC_SUN:
        p.disc(W_, 48, 48, 20);
        for (int k = 0; k < 8; k++) {
          float a = TAU * k / 8;
          bar(48 + cosf(a) * 30, 48 + sinf(a) * 30, 48 + cosf(a) * 41, 48 + sinf(a) * 41, 8);
        }
        break;
      case IC_MOON:
        p.disc(W_, 44, 48, 38);
        p.disc(K, 62, 58, 32);
        break;
      case IC_RAIN:
        p.disc(W_, 32, 62, 18);
        p.disc(W_, 54, 68, 22);
        p.disc(W_, 72, 58, 16);
        p.fill(W_, 30, 44, 44, 18);
        for (int k = 0; k < 3; k++) bar(34 + k * 17.f, 32, 27 + k * 17.f, 10, 7);
        break;
      case IC_PIN:
        p.disc(W_, 48, 62, 30);
        p.poly(W_, {{21, 50}, {48, 2}, {75, 50}});
        p.disc(K, 48, 62, 12);
        break;
      case IC_FLAME:
        p.poly(W_, {{52, 94}, {44, 70}, {28, 54}, {20, 34}, {28, 12}, {48, 3}, {70, 12}, {78, 34}, {70, 56}, {64, 48}, {60, 66}});
        p.poly(K, {{48, 42}, {38, 26}, {42, 13}, {54, 13}, {58, 26}});
        break;
      case IC_WRENCH:
        bar(24, 24, 62, 62, 18);
        p.disc(W_, 68, 68, 25);
        p.poly(K, {{66, 66}, {80, 100}, {100, 80}});
        p.disc(W_, 22, 22, 13);
        p.disc(K, 22, 22, 5);
        break;
      case IC_CHEV:
        p.poly(W_, {{10, 22}, {48, 76}, {86, 22}});
        break;
      case IC_SWIM:
        p.disc(W_, 72, 62, 12);
        bar(18, 50, 52, 46, 14);
        bar(52, 46, 40, 76, 10);
        for (int k = 0; k < 3; k++) {
          bar(6 + k * 28.f, 22, 20 + k * 28.f, 30, 7);
          bar(20 + k * 28.f, 30, 34 + k * 28.f, 22, 7);
        }
        break;
      case IC_MAP:
        p.poly(W_, {{4, 16}, {32, 6}, {32, 80}, {4, 90}});
        p.poly(W_, {{36, 6}, {60, 16}, {60, 90}, {36, 80}});
        p.poly(W_, {{64, 16}, {92, 6}, {92, 80}, {64, 90}});
        break;
      default:
        bar(36, 48, 88, 48, 12);
        p.ring(W_, 24, 48, 16, 11);
        bar(74, 48, 74, 30, 10);
        bar(86, 48, 86, 34, 10);
        break;
    }
  }
  void init() {
    bake();
    prog = makeProg("ink", VS_INK, FS_INK, "", false, false);
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    static const int n[] = {2, 2, 4, 2};
    size_t o = 0;
    for (int i = 0; i < 4; i++) {
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, n[i], GL_FLOAT, 0, sizeof(V), (void *)o);
      o += n[i] * 4;
    }
    for (int i = 4; i < 6; i++) {
      glEnableVertexAttribArray(i);
      glVertexAttribPointer(i, 4, GL_UNSIGNED_BYTE, 1, sizeof(V), (void *)o);
      o += 4;
    }
  }

  // ---- the frame ----
  void begin(GLuint f, int w, int h) {
    fb = f;
    pw = w;
    ph = h;
    H = 720;
    W = H * w / std::max(1, h);
    px = H / std::max(1, h);
    vb.clear();
    tf = Tf();
    dim = 1;
  }
  void flush() {  // sends what has been drawn so far; the map draws itself in between
    if (vb.empty()) return;
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, pw, ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    prog.use();
    prog.v2("uScr", W, H);
    prog.f("uPx", px);
    Renderer::tex(TU_A, GL_TEXTURE_2D, tex);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vb.size());
    glDisable(GL_BLEND);
    vb.clear();
  }
  static uint8_t b8(float v) { return (uint8_t)(sat(v) * 255 + .5f); }
  V vert(vec2 p, vec2 u, const float *k, float m0, float m1, vec4 c, vec4 d) const {
    V v;
    v.x = p.x * tf.c - p.y * tf.s + tf.x;
    v.y = p.x * tf.s + p.y * tf.c + tf.y;
    v.u = u.x;
    v.v = u.y;
    memcpy(v.k, k, 16);
    v.m[0] = m0;
    v.m[1] = m1;
    v.c[0] = b8(c.x);
    v.c[1] = b8(c.y);
    v.c[2] = b8(c.z);
    v.c[3] = b8(c.w * dim);
    v.d[0] = b8(d.x);
    v.d[1] = b8(d.y);
    v.d[2] = b8(d.z);
    v.d[3] = b8(d.w);
    return v;
  }
  void quad(const vec2 *p, const vec2 *u, const float *k, float m0, float m1, vec4 ca, vec4 cb, vec4 d) {
    V v[4];
    for (int i = 0; i < 4; i++) v[i] = vert(p[i], u[i], k, m0, m1, i < 2 ? ca : cb, d);
    for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
  }  // corners: top left, top right, bottom right, bottom left

  // ---- lettering. y is the middle of the capitals; align -1 left, 0 centred, 1 right ----
  float width(Face f, float sz, const std::string &s, float track = 0) const {
    float x = 0;
    for (char ch : s) {
      int c = (uint8_t)ch;
      if (c < 32 || c > 126) c = '?';
      x += (gl[f][c - 32].adv + track) * sz;
    }
    return x - (s.empty() ? 0 : track * sz);
  }
  float text(Face f, float sz, float x, float y, vec4 c, const std::string &s, int align = -1, const Fx &fx = Fx()) {
    const float w = width(f, sz, s, fx.track);
    if (c.w * dim < .004f) return w;
    if (align >= 0) x -= align ? w : w * .5f;
    const float base = y + cap[f] * sz * .5f, k0 = 2 * rim[f] / em[f] * sz * tf.k;
    const vec4 low = fx.low.w < 0 ? c : vec4{fx.low.x, fx.low.y, fx.low.z, c.w};
    for (int pass = fx.drop > 0 ? 0 : 1; pass < 2; pass++) {
      float X = x + (pass ? 0 : fx.drop * .55f), B = base + (pass ? 0 : fx.drop);
      for (char ch : s) {
        int q = (uint8_t)ch;
        if (q < 32 || q > 126) q = '?';
        const Glyph &g = gl[f][q - 32];
        if (g.w > 0) {
          float xa = X + g.ox * sz, xb = xa + g.w * sz, yb = B - g.oy * sz, ya = yb - g.h * sz, va = g.v0, vb_ = g.v1;
          if (ya < y0) {
            va = lerp(va, vb_, (y0 - ya) / (yb - ya));
            ya = y0;
          }
          if (yb > y1) {
            vb_ = lerp(va, vb_, (y1 - ya) / (yb - ya));
            yb = y1;
          }
          float sa = fx.slant * (B - ya), sb = fx.slant * (B - yb);
          if (yb > ya) {
            const float k[4] = {1, k0, std::min(fx.ol * tf.k, k0 * .46f), fx.soft * tf.k};
            vec2 p[4] = {{xa + sa, ya}, {xb + sa, ya}, {xb + sb, yb}, {xa + sb, yb}}, u[4] = {{g.u0, va}, {g.u1, va}, {g.u1, vb_}, {g.u0, vb_}};
            if (pass)
              quad(p, u, k, fx.wear * tf.k, x * .01f, c, low, fx.oc);
            else {
              vec4 o = fx.oc;
              o.w *= c.w;
              quad(p, u, k, 0, 0, o, o, fx.oc);
            }
          }
        }
        X += (g.adv + fx.track) * sz;
      }
    }
    return w;
  }
  // Shrinks the lettering until it fits.
  float fit(Face f, float sz, float x, float y, vec4 c, const std::string &s, float room, int align = -1, const Fx &fx = Fx()) {
    float w = width(f, sz, s, fx.track);
    if (w > room) sz *= room / w;
    text(f, sz, x, y, c, s, align, fx);
    return sz;
  }
  std::vector<std::string> even(Face f, float sz, const std::string &s, float room) const {
    auto o = wrap(f, sz, s, room);
    if (o.size() > 1)
      for (float r = room * .95f; r > room * .5f; r -= room * .05f) {
        auto q = wrap(f, sz, s, r);
        if (q.size() > o.size()) break;
        o = q;
      }
    return o;
  }  // lines of about the same length
  std::vector<std::string> wrap(Face f, float sz, const std::string &s, float room) const {
    std::vector<std::string> o;
    std::string line, word;
    auto put = [&] {
      if (word.empty()) return;
      if (!line.empty() && width(f, sz, line + " " + word) > room) {
        o.push_back(line);
        line = word;
      } else
        line += (line.empty() ? "" : " ") + word;
      word.clear();
    };
    for (char c : s) {
      if (c == ' ')
        put();
      else
        word += c;
    }
    put();
    if (!line.empty()) o.push_back(line);
    return o;
  }
  void icon(int i, float x, float y, float sz, vec4 c, const Fx &fx = Fx(), float rot = 0) {
    const Glyph &g = ic[i];
    const float k0 = 2 * IRIM / 96.f * sz * tf.k, cs = cosf(rot), sn = sinf(rot), h = g.w * sz * .5f;
    for (int pass = fx.drop > 0 ? 0 : 1; pass < 2; pass++) {
      vec2 p[4];
      for (int q = 0; q < 4; q++) {
        float a = q == 1 || q == 2 ? h : -h, b = q > 1 ? h : -h;
        p[q] = {x + a * cs - b * sn + (pass ? 0 : fx.drop * .55f), y + a * sn + b * cs + (pass ? 0 : fx.drop)};
      }
      const vec2 u[4] = {{g.u0, g.v0}, {g.u1, g.v0}, {g.u1, g.v1}, {g.u0, g.v1}};
      const float k[4] = {1, k0, std::min(fx.ol * tf.k, k0 * .46f), fx.soft * tf.k};
      vec4 o = fx.oc;
      o.w *= c.w;
      if (pass)
        quad(p, u, k, fx.wear * tf.k, x * .01f, c, fx.low.w < 0 ? c : vec4{fx.low.x, fx.low.y, fx.low.z, c.w}, fx.oc);
      else
        quad(p, u, k, 0, 0, o, o, fx.oc);
    }
  }

  // ---- shapes ----
  void local(int kind, float x, float y, float hx, float hy, float grow, float a, float b, float c3, float m0, float m1, vec4 ca, vec4 cb, vec4 d) {
    if (ca.w * dim < .004f && cb.w * dim < .004f) return;
    const float X = hx + grow, Y = hy + grow, s = tf.k, k[4] = {(float)kind, a, b, c3};
    vec2 p[4] = {{x - X, y - Y}, {x + X, y - Y}, {x + X, y + Y}, {x - X, y + Y}}, u[4] = {{-X * s, -Y * s}, {X * s, -Y * s}, {X * s, Y * s}, {-X * s, Y * s}};
    quad(p, u, k, m0, m1, ca, cb, d);
  }
  void box(float x, float y, float w, float h, float r, vec4 c, vec4 low = {0, 0, 0, -1}, float edge = 0, vec4 ec = {0, 0, 0, 1}) {
    r = std::min(r, std::min(w, h) * .5f);
    local(2, x + w * .5f, y + h * .5f, w * .5f, h * .5f, px, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, edge * tf.k, 0, c, low.w < 0 ? c : low, ec);
  }  // low: colour at the bottom; edge: width of a border inside
  void shade(float x, float y, float w, float h, float r, float soft, vec4 c) {
    local(2, x + w * .5f, y + h * .5f, w * .5f, h * .5f, soft, w * .5f * tf.k, h * .5f * tf.k, std::min(r, std::min(w, h) * .5f) * tf.k, 0, soft * tf.k, c, c,
          c);
  }  // a box with blurred edges
  void disc(float x, float y, float r, vec4 c, float edge = 0, vec4 ec = {0, 0, 0, 1}) { box(x - r, y - r, 2 * r, 2 * r, r, c, {0, 0, 0, -1}, edge, ec); }
  void arc(float x, float y, float r, float th, float a0, float a1, vec4 c) {
    if (a1 - a0 < .001f) return;
    local(3, x, y, r + th * .5f, r + th * .5f, px, r * tf.k, th * .5f * tf.k, 0, a0, a1, c, c, c);
  }  // a0 to a1 clockwise from +x
  void ring(float x, float y, float r, float th, vec4 c) { arc(x, y, r, th, 0, TAU, c); }
  void stripes(float x, float y, float w, float h, float r, float cell, vec4 a, vec4 b, float shift = 0) {
    local(4, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, cell * tf.k, shift, a, a, b);
  }
  void checks(float x, float y, float w, float h, float cell, vec4 a, vec4 b, float r = 0) {
    local(5, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 0, w * .5f * tf.k, h * .5f * tf.k, r * tf.k, cell * tf.k, 0, a, a, b);
  }
  void brush(float x, float y, float w, float h, vec4 c, float seed = .3f, float dry = .92f) {
    local(6, x + w * .5f, y + h * .5f, w * .5f, h * .5f, 1, w * .5f * tf.k, h * .5f * tf.k, 0, dry, seed, c, c, c);
  }  // one stroke of a wide dry brush, left to right
  void spray(float x, float y, float r, vec4 c, float seed = .1f) { local(7, x, y, r, r, 0, r * tf.k, 0, 0, 0, seed, c, c, c); }
  void grad(float x, float y, float w, float h, vec4 top, vec4 low) {
    const float k[4] = {0, 0, 0, 0};
    vec2 p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}, u[4] = {{1, 0}, {1, 0}, {1, 0}, {1, 0}};
    quad(p, u, k, 0, 0, top, low, low);
  }
  void side(float x, float y, float w, float h, vec4 a, vec4 b) {
    const float k[4] = {0, 0, 0, 0};
    V v[4];
    vec2 p[4] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}};
    for (int i = 0; i < 4; i++) v[i] = vert(p[i], {1, 0}, k, 0, 0, i == 1 || i == 2 ? b : a, b);
    for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
  }                                                // a fade from left to right
  void poly(const std::vector<vec2> &q, vec4 c) {  // convex; the edge fades over one pixel
    const float k[4] = {0, 0, 0, 0}, e = px * .5f / tf.k;
    const size_t n = q.size();
    vec2 m{0, 0};
    for (vec2 v : q) m = m + v * (1.f / n);
    std::vector<vec2> in(n), out(n);
    float s = 0;
    for (size_t i = 0; i < n; i++) {
      vec2 a = q[i], b = q[(i + 1) % n];
      s += a.x * b.y - b.x * a.y;
    }
    s = s > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < n; i++) {
      vec2 a = norm(q[i] - q[(i + n - 1) % n]), b = norm(q[(i + 1) % n] - q[i]), u = norm(vec2{a.y + b.y, -a.x - b.x} * s);
      float g = e / std::max(.35f, fabsf(dot(u, vec2{b.y, -b.x} * s)));
      in[i] = q[i] - u * g;
      out[i] = q[i] + u * g;
    }
    for (size_t i = 0; i < n; i++) {
      size_t j = (i + 1) % n;
      vb.push_back(vert(m, {1, 0}, k, 0, 0, c, c));
      vb.push_back(vert(in[i], {1, 0}, k, 0, 0, c, c));
      vb.push_back(vert(in[j], {1, 0}, k, 0, 0, c, c));
      V a = vert(in[i], {1, 0}, k, 0, 0, c, c), b = vert(in[j], {1, 0}, k, 0, 0, c, c), d = vert(out[j], {0, 0}, k, 0, 0, c, c),
        f = vert(out[i], {0, 0}, k, 0, 0, c, c);
      for (const V &v : {a, b, d, a, d, f}) vb.push_back(v);
    }
  }
  void line(vec2 a, vec2 b, float t, vec4 c) {
    vec2 d = norm(b - a), n{-d.y * t * .5f, d.x * t * .5f};
    poly({a + n, b + n, b - n, a - n}, c);
  }

  // ---- small parts used everywhere ----
  char label[27] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  std::string mark(std::string k) const {
    if (k.size() == 1 || k == "WASD")
      for (char &c : k)
        if (c >= 'A' && c <= 'Z') c = label[c - 'A'];
    return k;
  }  // label: what the letter keys of this keyboard have printed on them (90_main asks the system)
  float keyW(const std::string &k, float s) const { return std::max(s * 1.72f, width(FN_CAPS, s, mark(k)) + s * .95f); }
  float key(float x, float y, const std::string &k, float s = 13, unsigned face = PAPER) {
    float w = keyW(k, s), h = s * 1.62f;
    box(x, y - h * .5f + s * .16f, w, h, s * .34f, C(0x6e6757));
    box(x, y - h * .5f, w, h, s * .34f, C(face), {0, 0, 0, -1}, s * .07f, C(0xffffff));
    text(FN_CAPS, s, x + w * .5f, y, C(0x15131a), mark(k), 0);
    return w;
  }  // a keycap; returns its width
  float keysW(const std::string &l, float s) const {
    float w = 0;
    std::string k;
    for (char c : l + " ") {
      if (c == ' ') {
        if (!k.empty()) w += keyW(k, s) + s * .22f;
        k.clear();
      } else
        k += c;
    }
    return w - s * .22f;
  }
  float keys(float x, float y, const std::string &l, float s = 13, unsigned face = PAPER) {
    float x0 = x;
    std::string k;
    for (char c : l + " ") {
      if (c == ' ') {
        if (!k.empty()) x += key(x, y, k, s, face) + s * .22f;
        k.clear();
      } else
        k += c;
    }
    return x - x0 - s * .22f;
  }
  void plate(float x, float y, float w, float h, float a = .78f, float r = 7) {
    shade(x - 2, y, w + 4, h + 4, r + 2, 7, C(0, .30f * a));
    box(x, y, w, h, r, C(NIGHT, a), C(0x1a1720, a));
  }
  void checkRow(float x, float y, float w, float cell, float a = 1) {
    checks(x, y, w, cell * 2, cell, C(CAB, a), C(NIGHT, a));
  }  // the band along the side of a cab
};
static Ink ink;
