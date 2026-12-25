// ============================================================================
//  2. RENDERER
//     One vertex format, one "uber" material shader with procedural surfaces.
//     Frame: sun shadow cascades -> mirrored scene (puddles, water) -> HDR MSAA
//     scene -> ambient occlusion, bloom, sun shafts -> grade (or VHS look).
// ============================================================================

enum Mat : uint8_t {
  M_PLAIN,
  M_BRICK,
  M_ASPHALT,
  M_SIDEWALK,
  M_WINDOW,
  M_SHOPWIN,
  M_SIGN,
  M_METAL,
  M_WOOD,
  M_PLY,
  M_WATER,
  M_CLOTH,
  M_LEAF,
  M_FENCE,
  M_STONE,
  M_PAVER,
  M_GLOW,
  M_CARPAINT,
  M_SKIN,
  M_PAINT,
  M_ROOF,
  M_CORRUGATE,
  M_PANE,
  M_RUBBER,
  M_GRIP,
  M_GRASS,
  M_ROCK,
  M_RIVER,
  M_CURTAIN,
  M_FACADE,
  M_SCREEN  // see the renderer notes: M_FACADE and M_CURTAIN draw a whole wall of windows on one quad, M_SCREEN is a moving video billboard
};

static const int LX = 7, LY = 3, LZ = 4, LN = LX * LY * LZ;  // soft-body lattice: nodes along the length, height and width of a vehicle

struct Vtx {
  vec3 p, n;
  vec2 uv;
  uint8_t c[4];
  uint8_t m[4];
};  // m = material, roughness, emissive, parameter
struct Finish {
  vec3 col{.8f, .8f, .8f};
  Mat mat = M_PLAIN;
  float rough = .7f, emis = 0, param = 0;
};
struct Mesh {
  std::vector<Vtx> v;
  std::vector<uint32_t> i;
  void clear() {
    v.clear();
    i.clear();
  }
};
struct Ring {
  vec3 c, a, b;
  vec3 col;
  Mat mat = M_CLOTH;
  float rough = .85f;
};  // ellipse cross-section used by lofts

static Finish S(vec3 c, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) {
  Finish s;
  s.col = c;
  s.mat = m;
  s.rough = r;
  s.emis = e;
  s.param = p;
  return s;
}
static Finish S(unsigned h, Mat m = M_PLAIN, float r = .7f, float e = 0, float p = 0) { return S(rgb(h), m, r, e, p); }

struct MB {  // mesh builder: writes into a Mesh through a transform
  Mesh *out;
  mat4 X;
  Finish st;
  explicit MB(Mesh *m) : out(m) {}
  static uint8_t b8(float f) { return (uint8_t)(sat(f) * 255.f + .5f); }
  uint32_t vert(vec3 p, vec3 n, vec2 uv) {
    Vtx v;
    v.p = xform(X, p);
    v.n = norm(xdir(X, n));
    v.uv = uv;
    v.c[0] = b8(st.col.x);
    v.c[1] = b8(st.col.y);
    v.c[2] = b8(st.col.z);
    v.c[3] = 255;
    v.m[0] = st.mat;
    v.m[1] = b8(st.rough);
    v.m[2] = b8(st.emis);
    v.m[3] = b8(st.param);
    out->v.push_back(v);
    return (uint32_t)out->v.size() - 1;
  }
  void tri(uint32_t a, uint32_t b, uint32_t c) {
    out->i.push_back(a);
    out->i.push_back(b);
    out->i.push_back(c);
  }
  // Counter-clockwise quad seen from outside. UVs default to metres measured along the edges.
  void quad(vec3 a, vec3 b, vec3 c, vec3 d) {
    vec3 n = norm(cross(b - a, c - a)), t, w;
    if (fabsf(n.y) > .75f) {
      t = norm(vec3{1, 0, 0} - n * n.x);
      w = cross(t, n);
    } else {
      t = norm(cross(vec3{0, 1, 0}, n));
      w = cross(n, t);
    }
    auto uv = [&](vec3 p) { return vec2{dot(p, t), dot(p, w)}; };
    uint32_t i = vert(a, n, uv(a));
    vert(b, n, uv(b));
    vert(c, n, uv(c));
    vert(d, n, uv(d));
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void quadUV(vec3 a, vec3 b, vec3 c, vec3 d, vec4 r) {  // r = u0 v0 u1 v1, a is bottom-left
    vec3 n = norm(cross(b - a, c - a));
    uint32_t i = vert(a, n, {r.x, r.y});
    vert(b, n, {r.z, r.y});
    vert(c, n, {r.z, r.w});
    vert(d, n, {r.x, r.w});
    tri(i, i + 1, i + 2);
    tri(i, i + 2, i + 3);
  }
  void box(vec3 c, vec3 h, int skip = 0) {  // skip bits: 1=-x 2=+x 4=-y 8=+y 16=-z 32=+z
    vec3 a = c - h, b = c + h;
    if (!(skip & 32)) quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
    if (!(skip & 16)) quad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
    if (!(skip & 2)) quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
    if (!(skip & 1)) quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
    if (!(skip & 8)) quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
    if (!(skip & 4)) quad({a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z});
  }
  void bbox(vec3 lo, vec3 hi, int skip = 0) { box((lo + hi) * .5f, (hi - lo) * .5f, skip); }
  void roundBox(vec3 c, vec3 h, float r) {  // box with chamfered edges; catches highlights
    r = std::min(r, std::min(h.x, std::min(h.y, h.z)) * .98f);
    vec3 q = h - vec3{r, r, r};
    for (int ax = 0; ax < 3; ax++)
      for (int s = -1; s <= 1; s += 2) {
        vec3 n{ax == 0 ? (float)s : 0, ax == 1 ? (float)s : 0, ax == 2 ? (float)s : 0};
        vec3 u = ax == 0 ? vec3{0, 1, 0} : ax == 1 ? vec3{0, 0, 1} : vec3{1, 0, 0}, w = cross(n, u);
        vec3 o = c + n * (ax == 0 ? h.x : ax == 1 ? h.y : h.z), U = u * fabsf(dot(u, q)), W = w * fabsf(dot(w, q));
        quad(o - U - W, o + U - W, o + U + W, o - U + W);
      }
    for (int e = 0; e < 12; e++) {
      int ax = e / 4, a1 = (ax + 1) % 3, a2 = (ax + 2) % 3;
      float s1 = e & 1 ? 1 : -1, s2 = e & 2 ? 1 : -1;
      auto v = [&](int k, float f) { return vec3{k == 0 ? f : 0, k == 1 ? f : 0, k == 2 ? f : 0}; };
      auto g = [&](vec3 t, int k) { return k == 0 ? t.x : k == 1 ? t.y : t.z; };
      vec3 L = v(ax, g(q, ax)), A = c + v(a1, s1 * g(h, a1)) + v(a2, s2 * g(q, a2)), B = c + v(a1, s1 * g(q, a1)) + v(a2, s2 * g(h, a2));
      vec3 n = v(a1, s1) + v(a2, s2);
      if (dot(cross(L * 2.f, B - A), n) > 0)
        quad(A - L, A + L, B + L, B - L);
      else
        quad(A + L, A - L, B - L, B + L);
    }
    for (int k = 0; k < 8; k++) {
      float sx = k & 1 ? 1 : -1, sy = k & 2 ? 1 : -1, sz = k & 4 ? 1 : -1;
      vec3 A = c + vec3{sx * h.x, sy * q.y, sz * q.z}, B = c + vec3{sx * q.x, sy * h.y, sz * q.z}, C = c + vec3{sx * q.x, sy * q.y, sz * h.z},
           n = norm(vec3{sx, sy, sz});
      uint32_t i = vert(A, n, {0, 0});
      vert(B, n, {0, 0});
      vert(C, n, {0, 0});
      tri(i, i + 1, i + 2);
    }
  }
  void cyl(vec3 a, vec3 b, float r0, float r1, int seg = 12, bool caps = true) {
    vec3 d = norm(b - a), u = fabsf(d.y) < .9f ? norm(cross(d, vec3{0, 1, 0})) : norm(cross(d, vec3{1, 0, 0})), w = cross(d, u);
    float L = len(b - a), sl = L > 1e-5f ? (r0 - r1) / L : 0;
    uint32_t base = 0;
    for (int i = 0; i <= seg; i++) {
      float t = TAU * i / seg;
      vec3 n = u * cosf(t) + w * sinf(t);
      uint32_t k = vert(a + n * r0, n + d * sl, {t * r0, 0});
      vert(b + n * r1, n + d * sl, {t * r0, L});
      if (!i) base = k;
    }
    for (int i = 0; i < seg; i++) {
      uint32_t k = base + i * 2;
      tri(k, k + 2, k + 3);
      tri(k, k + 3, k + 1);
    }
    if (caps)
      for (int e = 0; e < 2; e++) {
        vec3 c = e ? b : a, n = e ? d : -d;
        float r = e ? r1 : r0;
        if (r < 1e-4f) continue;
        uint32_t m = vert(c, n, {0, 0});
        for (int i = 0; i <= seg; i++) {
          float t = TAU * i / seg;
          vec3 q = u * cosf(t) + w * sinf(t);
          vert(c + q * r, n, {cosf(t) * r, sinf(t) * r});
        }
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i + (e ? 0 : 1), m + 1 + i + (e ? 1 : 0));
      }
  }
  void tube(const std::vector<vec3> &p, float r, int seg = 8) {
    for (size_t i = 0; i + 1 < p.size(); i++) cyl(p[i], p[i + 1], r, r, seg, false);
    for (auto &q : p) ball(q, {r, r, r}, seg, 4);
  }
  void ball(vec3 c, vec3 r, int seg = 14, int ring = 9) {
    uint32_t base = (uint32_t)out->v.size();
    for (int j = 0; j <= ring; j++)
      for (int i = 0; i <= seg; i++) {
        float a = PI * j / ring - PI / 2, t = TAU * i / seg;
        vec3 n{cosf(a) * cosf(t), sinf(a), cosf(a) * sinf(t)};
        vert(c + n * r, {n.x / r.x, n.y / r.y, n.z / r.z}, {t * r.x, a * r.y});
      }
    for (int j = 0; j < ring; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * (seg + 1) + i;
        tri(k, k + seg + 1, k + seg + 2);
        tri(k, k + seg + 2, k + 1);
      }
  }
  // A leafy crown to look at from afar: three upright pictures of one crossing each other and one lying flat, shaded like a ball. e: half sizes.
  void crown(vec3 c, vec3 e, vec3 col, float turn = 0) {
    Finish keep = st;
    st = S(col, M_LEAF, .9f, 0, .5f);
    for (int k = 0; k < 4; k++) {
      float a = turn + k * PI / 3;
      vec3 u = vec3{cosf(a), 0, sinf(a)} * (e.x * 1.22f), w = k < 3 ? vec3{0, e.y * 1.18f, 0} : vec3{-sinf(a), 0, cosf(a)} * (e.z * 1.22f),
           o = k < 3 ? c : c + vec3{0, e.y * .22f, 0};
      uint32_t v = (uint32_t)out->v.size();
      for (int i = 0; i < 4; i++) {
        float x = i == 1 || i == 2 ? 1.f : -1.f, y = i > 1 ? 1.f : -1.f;
        vert(o + u * x + w * y, u * (x / e.x) + w * (y / (k < 3 ? e.y : e.z)) + vec3{0, k < 3 ? .3f : 1.4f, 0}, {k + (x + 1) * .5f, (y + 1) * .5f});
      }
      tri(v, v + 1, v + 2);
      tri(v, v + 2, v + 3);
    }
    st = keep;
  }
  // Smooth surface through a list of elliptical rings; the workhorse behind people, cars and cloth.
  void loft(const Ring *rg, int n, int seg = 12, bool caps = true, float pw = 1.f) {
    uint32_t base = (uint32_t)out->v.size();
    Finish keep = st;
    std::vector<vec3> P(n * (seg + 1));
    for (int j = 0; j < n; j++)
      for (int i = 0; i <= seg; i++) {
        float t = TAU * (i % seg) / seg, c = cosf(t), s = sinf(t);
        if (pw != 1.f) {
          c = sgn(c) * powf(fabsf(c), pw);
          s = sgn(s) * powf(fabsf(s), pw);
        }
        P[j * (seg + 1) + i] = rg[j].c + rg[j].a * c + rg[j].b * s;
      }
    for (int j = 0; j < n; j++) {
      st.col = rg[j].col;
      st.mat = rg[j].mat;
      st.rough = rg[j].rough;
      for (int i = 0; i <= seg; i++) {
        int ip = (i + 1) % seg, im = (i + seg - 1) % seg, jp = std::min(j + 1, n - 1), jm = std::max(j - 1, 0);
        vec3 q = P[j * (seg + 1) + i], du = P[j * (seg + 1) + ip] - P[j * (seg + 1) + im], dv = P[jp * (seg + 1) + i] - P[jm * (seg + 1) + i];
        vec3 nn = cross(du, dv);
        vec3 rad = q - rg[j].c;
        if (len(nn) < 1e-9f) nn = rad;
        if (dot(nn, rad) < 0 && len(rad) > 1e-5f) nn = -nn;
        vert(q, nn, {(float)i / seg, (float)j / std::max(1, n - 1)});
      }
    }
    for (int j = 0; j + 1 < n; j++)
      for (int i = 0; i < seg; i++) {
        uint32_t k = base + j * (seg + 1) + i;
        tri(k, k + seg + 1, k + seg + 2);
        tri(k, k + seg + 2, k + 1);
      }
    if (caps)
      for (int e = 0; e < 2; e++) {
        int j = e ? n - 1 : 0;
        st.col = rg[j].col;
        st.mat = rg[j].mat;
        st.rough = rg[j].rough;
        vec3 nn = norm(rg[j].c - rg[e ? n - 2 : 1].c);
        uint32_t m = vert(rg[j].c, nn, {0, 0});
        for (int i = 0; i <= seg; i++) vert(P[j * (seg + 1) + i], nn, {0, 0});
        for (int i = 0; i < seg; i++) tri(m, m + 1 + i, m + 2 + i);
      }
    st = keep;
  }
};

// ---- scene shaders: sky, haze, reflections, lamps and every procedural material ----

// Shared by every stage that needs light, sky or weather. The Frame block is filled once per frame by Renderer::environment().
static const char *GLSL_COMMON = R"GLSL(
layout(std140) uniform Frame{ mat4 uSh[4]; vec4 uPal[18],uPud[16],uRip[8]; vec4 uSunT,uSunC,uSky,uMoon,uEnvA,uEnvB,uGridP,uFog,uRainP; mat4 uRainM; };
#define uSun uSunT.xyz
#define uTime uSunT.w
#define uSunCol uSunC.rgb
#define uExp uSunC.a
#define uNight uEnvA.x
#define uWet uEnvA.y
#define uRain uEnvA.z
#define uHomes uEnvA.w
#define uOffice uEnvB.x
#define uGain uEnvB.y
#define uCloud uEnvB.z
#define uNPud int(uEnvB.w)
uniform vec3 uCam; uniform vec2 uRes; uniform sampler2D uNoise,uLDat; uniform usampler2D uLIdx;
const float PI=3.14159265;
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h21(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float nsl(vec2 p,float l){return textureLod(uNoise,p,l).r;}
float lum(vec3 c){return dot(c,vec3(.25,.66,.09));}
float toSun(vec3 d){ return dot(normalize(d.xz+1e-5),normalize(uSky.xz+1e-5))*.5+.5; }      // 1 towards the sun's side of the horizon, 0 away from it
vec3 hazeCol(vec3 d){ float az=toSun(d); return mix(uPal[7].rgb,uPal[6].rgb,az*az*az); }
vec3 skyCol(vec3 d){
  float h=clamp(d.y,0.,1.), s=max(dot(d,uSky.xyz),0.), az=toSun(d), a3=az*az*az;
  vec3 c=mix(mix(uPal[1].rgb,uPal[0].rgb,a3),mix(uPal[3].rgb,uPal[2].rgb,a3*az),smoothstep(0.,.26,h)); c=mix(c,uPal[4].rgb,smoothstep(.12,.80,h));
  return c+uPal[5].rgb*(pow(s,7.)*.42+pow(s,80.)*1.1);
}
// What a shiny surface at height y sees: sky, plus a believable street canyon near the horizon with its windows lit at night.
vec3 envAt(vec3 d,float rough,float y){
  vec3 c=skyCol(vec3(d.x,abs(d.y),d.z));
  float az=atan(d.z,d.x)*9.; float id=floor(az); float top=(.16+.34*h11(id+3.))/(1.+max(y-6.,0.)*.016);
  float w=mix(.004,.25,rough), b=1.-smoothstep(top-w,top+w,d.y);
  vec2 g=vec2(fract(az)*5.,d.y*34.); vec2 f=abs(fract(g)-.5);
  float win=smoothstep(.36+rough*.5,.30-rough*.8,max(f.x,f.y))*(1.-smoothstep(.05,.4,rough)), lit=step(1.-uHomes*.45,h21(floor(g)+id));
  vec3 bc=mix(vec3(.15,.11,.09),vec3(.22,.19,.17),h11(id))*uPal[16].w; bc=mix(bc,vec3(.07,.09,.13)*uPal[16].w,win*.7);
  bc*=.65+.75*max(dot(normalize(d.xz+1e-4),-normalize(uSky.xz+1e-5)),0.); bc+=vec3(.55,.36,.20)*uGain*mix(uHomes*.10,win*lit*.5,1.-smoothstep(.05,.4,rough));
  c=mix(c,bc,b);
  if(d.y<0.) c=mix(c,uPal[16].rgb,smoothstep(0.,-.12-rough*.3,d.y));
  return c;
}
// Aerial perspective: a light, height-dependent haze. A kilometre of street stays readable; rain and fog thicken it.
float hazeAmt(vec3 p){ vec3 v=p-uCam; float d=length(v),k=v.y/uFog.y,h=exp(-max(uCam.y,0.)/uFog.y)*(abs(k)>.001?(1.-exp(-k))/k:1.); return 1.-exp(-d*uFog.x*h-uFog.z*(1.-exp(-d/170.))*min(h,1.)); }
vec3 fogged(vec3 c,vec3 p){ return mix(c,hazeCol(p-uCam),min(hazeAmt(p),.97)); }
// ---- lamps, headlights, sirens, neon. Each cell of a map-aligned grid lists the lights that reach it, strongest first ----
void lamps(vec3 p,vec3 n,vec3 v,float rough,float wrap,inout vec3 dif,inout vec3 spe){
  if(uGridP.w<.5) return; ivec2 c=ivec2(floor((p.xz-uGridP.xy)*uGridP.z)); if(min(c.x,c.y)<0||max(c.x,c.y)>=96) return; float a=max(rough*rough,.02),a2=a*a;
  for(int k=0;k<16;k++){ uint q=texelFetch(uLIdx,ivec2(c.x*4+(k>>2),c.y),0)[k&3]; if(q==0u) return; int i=int(q)-1;
    vec4 A=texelFetch(uLDat,ivec2(0,i),0); vec3 L=A.xyz-p; float d2=dot(L,L),w=1.-d2*A.w; if(w<=0.) continue; vec4 B=texelFetch(uLDat,ivec2(1,i),0); L*=inversesqrt(d2+1e-4);
    float at=w*w/(1.+d2*A.w*7.),gz=.22,hi=24.; if(B.w>0.){ vec4 D=texelFetch(uLDat,ivec2(2,i),0); float c=clamp((-dot(L,D.xyz)-B.w)/(1.-B.w),0.,1.); at*=D.w>.5?c*c*(1.8-.8*c)*mix(1.,.16,smoothstep(-.015,.07,-L.y)):smoothstep(0.,.45,c); if(D.w>.5){ gz=.12; hi=7.; at*=min(1.,.2+d2*.02)*mix(.36,1.,abs(n.y)); } } if(at<.002) continue;      // a headlight is brightest in its middle, fades out sideways and is cut off above the lamp, so that it lights the road and not the faces
    float nl=dot(n,L); if(B.w>0.) nl=mix(nl,1.,gz*step(0.,nl)); dif+=B.rgb*(at*max((nl+wrap)/(1.+wrap),0.));
    if(rough<.8){ vec3 H=normalize(L+v); float nh=clamp(dot(n,H),0.,1.),dd=nh*nh*(a2-1.)+1.; spe+=B.rgb*(at*min(a2/(dd*dd),hi)*.25*clamp(nl,0.,1.)*(.04+.96*pow(1.-clamp(dot(v,H),0.,1.),5.))); } }
}
// The city's street lamps beyond the reach of real lights: pools along the kerbs, seen from afar as strings of orange. x: strength at p
float lampGlow(vec3 p){ float d=length(p.xz-uCam.xz),f=smoothstep(120.,175.,d); if(f<=0.||uNight<=.01) return 0.; vec2 q=p.xz; float in_=step(-478.,q.x)*step(q.x,1908.),lo=in_>0.?p.y:q.x<-1370.?p.y-40.:p.y-2.; f*=mix(.14,1.,in_); float r=(.55+.45*cos(q.x*.2417))*(.55+.45*cos(q.y*.2417)); return f*uNight*exp(-max(lo-1.,0.)*.13)*mix(.45,.35+r,exp(-d*.0018)); }
// ---- rain lying on the ground. x: damp, y: standing water, z: depth ----
vec3 pools(vec2 p){ if(uWet<.01) return vec3(0.); float n=nsl(p*.021,1.)*.55+nsl(p*.093+.31,1.)*.45; return vec3(uWet,smoothstep(.565,.625,n+uWet*.055)*smoothstep(.15,.7,uWet),clamp((n-.55)*6.,0.,1.)); }
vec2 dropRings(vec2 p,float cell,float rate){      // slope of small rings from scattered falling drops
  vec2 g=vec2(0.); for(int k=0;k<3;k++){ vec2 q=p/cell+float(k)*7.31; vec2 gi=floor(q); float s=h21(gi+float(k)*13.),t0=uTime*rate+s*7.,t=fract(t0); vec2 dv=(fract(q)-.5-(h22(gi+floor(t0)*3.7)-.5)*.5)*cell; float r=length(dv),x=(r-t*cell*.46)/(cell*.075);
    g+=dv/(r+1e-3)*cos(x*2.4)*exp(-x*x*.55)*(1.-t)*(1.-t)*smoothstep(.02,.22,t); } return g;
}
// River surface: wind waves from three layers of a slope map. xy: mean slope over the pixel, z: how much the slopes inside it vary, w: height
uniform sampler2D uWave;
vec4 river(vec2 p,float amp){ vec2 w=vec2(-.79,.61)*uTime; vec4 a=texture(uWave,(p+w*1.7)/11.),b=texture(uWave,(p.yx*vec2(1.,-1.)+w.yx*2.6)/37.+.3),c=texture(uWave,(p+w*4.1)/131.+.6); vec2 bs=vec2(-b.y,b.x);
  vec2 s=a.xy*.55+bs*.60+c.xy*.45; float v=max(a.z-dot(a.xy,a.xy),0.)*.30+max(b.z-dot(b.xy,b.xy),0.)*.36+max(c.z-dot(c.xy,c.xy),0.)*.20; return vec4(s*amp,v*amp*amp,a.w*.25+b.w*.4+c.w*.35); }
)GLSL";

// Attributes 5..9 place an instance: rows of its matrix, paint colour (w: use it) and 1 + its row in the deformation texture. Static tiles leave them at their
// constant defaults.
static const char *VS_SCENE = R"GLSL(
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in vec4 aTint; layout(location=9) in float aDef;
uniform mat4 uVP; uniform sampler2D uDef; uniform float uGust;
#ifdef MIRROR
uniform float uPlane;
#endif
#ifdef COLOUR
out vec4 vN; out vec4 vC;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
out vec3 vP; out vec2 vUV; flat out int vId;
#endif
// Soft body: trilinear displacement by the vehicle's lattice (same as latticeAt), and the normal carried through its gradient so that creases catch the light.
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
// Sheet metal does not shrink, it folds: sharp crests over round valleys that cross each other at a slant. p: undeformed point, k: how much the skin is squeezed along the car, across it, and sheared. Height in metres.
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
// The folds rise along a direction that depends on the place alone, not on the normal, so that panels that share an edge stay closed.
void bend(inout vec3 p,inout vec3 n,out vec3 sq,out float amt){ int r=int(aDef+.5)-1; vec4 h=texelFetch(uDef,ivec2(84,r),0); vec3 g=clamp((vec3(p.x,p.y-h.w,p.z)/h.xyz*.5+.5)*vec3(6.,2.,3.),vec3(0.),vec3(5.999,1.999,2.999)); ivec3 i=ivec3(g); vec3 f=g-vec3(i),o=vec3(0.),dx=o,dy=o,dz=o;
  for(int c=0;c<8;c++){ ivec3 e=ivec3(c&1,(c>>1)&1,c>>2); vec3 d=texelFetch(uDef,ivec2(((i.x+e.x)*3+i.y+e.y)*4+i.z+e.z,r),0).xyz,w=mix(1.-f,f,vec3(e)),s=vec3(e)*2.-1.; o+=d*(w.x*w.y*w.z); dx+=d*(s.x*w.y*w.z); dy+=d*(s.y*w.x*w.z); dz+=d*(s.z*w.x*w.y); }
  vec3 X=vec3(1,0,0)+dx*3./h.x,Y=vec3(0,1,0)+dy/h.y,Z=vec3(0,0,1)+dz*1.5/h.z; sq=clamp(vec3(1.-X.x,1.-Z.z,.5*(abs(X.y)+abs(X.z)+abs(Z.x)+abs(Z.y))),vec3(0.),vec3(.8,.8,.5)); vec3 q=p; p+=o+normalize(vec3(0.,.35+max(p.y-h.w,-.2*h.y),p.z))*(crease(folds(q),sq)*.55); n=n.x*cross(Y,Z)+n.y*cross(Z,X)+n.z*cross(X,Y); amt=length(o); }
#if defined(P_BASE)&&defined(COLOUR)
out vec3 vB; out vec3 vK;
#endif
void main(){ vec3 p=aP,n=aN.xyz,sq=vec3(0.); float amt=0.; int m=int(aM.x*255.+.5); if(aDef>.5){ bend(p,n,sq,amt); if(m==19||m==6) p+=normalize(n)*min(.16*(sq.x+sq.y+sq.z)+.02*amt,.035); } vec4 q=vec4(p,1.),w=vec4(dot(aI0,q),dot(aI1,q),dot(aI2,q),1.); if(m==12){ float g=uGust,a=.035+.03*sin(g*.43+w.x*.031+w.z*.023); w.x+=a*sin(g*1.9+w.x*.55+w.z*.37+w.y*.6)+.012*sin(g*6.3+dot(w.xyz,vec3(2.1,3.3,1.7))); w.z+=a*cos(g*1.6+w.x*.41-w.z*.52+w.y*.5); w.y+=.5*a*sin(g*2.7+w.x*.9+w.z*.7); }      // foliage stirs in the wind
  gl_Position=uVP*w;
#ifdef COLOUR
  vN=vec4(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n),amt); vec3 c=aC.rgb; if(m==17&&aTint.w>0.) c*=aTint.rgb; c=pow(c,vec3(2.2)); c*=.94-.30*pow(dot(c,vec3(.33)),1.5); vC=vec4(c,aM.y);
  if(m==19||m==6) gl_Position.z-=gl_Position.w*5e-7;                 // paint and posters win over the surface they lie on, however far away
#endif
#if defined(P_BASE)&&defined(COLOUR)
  vB=aP; vK=sq;
#endif
#if defined(COLOUR)||defined(CUTDEPTH)
  vP=w.xyz; vUV=aUV; vId=m|int(aM.w*255.+.5)<<8|int(aM.z*255.+.5)<<16; if(m==17&&aTint.w>0.&&fract(sin(dot(floor(aTint.rgb*63.),vec3(1.,7.,31.)))*43.7)>.42) vId|=1<<24; if(aDef>.5) vId|=1<<25;      // bit 24: this colour of car paint carries flakes; 25: the body is bent
#endif
#ifdef MIRROR
  gl_ClipDistance[0]=w.y-uPlane-.012;
#endif
}
)GLSL";

// Foliage picture (Renderer::makeLeaves), shared by the scene and the shadow maps. Layers: 0 a branch of small leaves, 1 a twig of big ones, 2 a closed hedge
// that tiles, 3 the crown of a whole tree, 4 leaves lying about. The parameter of M_LEAF picks one: 0 a card (one picture per unit of uv, turned over by its
// whole part; small cards get big leaves), .25 litter, .5 crown, 1 hedge.
static const char *LEAF_GLSL = R"GLSL(
uniform sampler2DArray uLeaf;
float leafLayer(float par,float metres){ return par>.75?2.:par>.4?3.:par>.15?4.:metres>1.15?0.:1.; }
vec2 leafUV(vec2 uv,float par){ if(par>.75) return uv; vec2 k=floor(uv),f=uv-k; float h=fract(sin(dot(k,vec2(12.98,78.23)))*437.5); if(h>.5) f.x=1.-f.x; if(fract(h*7.)>.5) f.y=1.-f.y; return f; }
)GLSL";

// The scene shader is compiled once per family of materials (P_BASE, P_GROUND, P_WALL, P_RICH, P_CUT, P_PANE): small programs keep far more pixels in flight on
// the GPU than one that knows everything. LOW: the mirror image in puddles.
static const char *FS_SCENE = R"GLSL(
in vec3 vP; in vec4 vN; in vec2 vUV; in vec4 vC; flat in int vId;
#ifdef P_BASE
in vec3 vB; in vec3 vK;                           // cars: the point on the undamaged body, and how much the skin there is squeezed
float fold(float x){ x=abs(fract(x)-.5)*2.; return x*x*1.7+x*.3-1.; }
vec4 folds(vec3 p){ float s=p.z*.9+p.y*1.15,w=sin(s*1.7+p.x*2.9)*.30+sin(p.x*4.7-s*3.1+1.)*.17,u=.5+.5*sin(p.x*2.3-s*3.7+w*3.),v=1.-.75*u; return vec4(fold(p.x*1.7+s*.95+w)*(.35+.65*u),fold(p.x*2.1-s*1.4-w*.8+.3)*v,fold(p.x*4.3+s*2.7+w*2.+.1)*(1.-abs(u*2.-1.)*.6),fold(s*2.3+p.x*.5+w)*(.4+.6*v)); }      // the same as in the vertex shader
float crease(vec4 f,vec3 k){ return k.x*(.085*f.x+.075*f.y+.022*f.z)+k.y*(.085*f.w+.04*f.y)+k.z*(.03*f.x+.03*f.y); }
#endif
layout(location=0) out vec4 oC;                    // alpha: how strongly wet ground here mirrors the screen, picked up by the reflection pass
uniform sampler2DArray uAtlas; uniform sampler2D uRefl,uWear,uWords; uniform sampler2DArrayShadow uShadow; uniform float uPlane;
#ifdef LOW
const bool hi=false;
#else
const bool hi=true;
#endif
#define ENV(d,r) envAt(d,r,vP.y)
vec4 out_(vec3 c,float a){ c=min(c,vec3(48.)); return vec4(fogged(c.r+c.g+c.b<150.?c:vec3(0.),vP),a); }      // what leaves the shader: neither a glint near infinity nor a sliver of a triangle with no direction may get into the smaller copies of the picture
float ns(vec2 p){return texture(uNoise,p).r;}

float shadowTap(vec3 t,float c,mat2 R){
  const vec2 K[8]=vec2[8](vec2(-.32,-.94),vec2(.52,-.68),vec2(.96,-.1),vec2(.46,.52),vec2(-.15,.95),vec2(-.72,.45),vec2(-.85,-.32),vec2(.08,-.12));
  float r=0.; const float px=1./2048.; for(int i=0;i<8;i++) r+=texture(uShadow,vec4(t.xy+R*K[i]*px,c,t.z)); return r/8.;
}
float shadowAt(vec3 p,vec3 n){                     // four cascades, each fading into the next near its edge
  float an=h21(gl_FragCoord.xy)*6.283,r=1.,k=1.; mat2 R=mat2(cos(an),sin(an),-sin(an),cos(an));
  for(int c=0;c<4;c++){
    vec3 q=p+n*(c==0?.025:c==1?.06:c==2?.20:.80),t=(uSh[c]*vec4(q,1.)).xyz*.5+.5; vec2 e=abs(t.xy-.5); float m=max(e.x,e.y); if(m>.49||t.z>=1.) continue;
    float s=shadowTap(vec3(t.xy,t.z-(c<3?.0005:.0002)),float(c),R*(c==0?1.8:c==1?1.3:1.1)); r=k<1.?mix(s,r,k):s; if(k<1.||m<.44) return r; k=1.-smoothstep(.44,.49,m);
  }
  return r;
}
vec3 bump(vec3 n,float h,float k){                 // perturb a normal from a scalar height, using screen derivatives
  vec3 dx=dFdx(vP),dy=dFdy(vP); vec3 r1=cross(dy,n),r2=cross(n,dx); float det=dot(dx,r1);
  vec3 g=sign(det)*(dFdx(h)*r1+dFdy(h)*r2); return normalize(abs(det)*n-g*k);
}
// Repeating line of half width w (in periods) that fades to its average once a period is smaller than a pixel.
float pline(float x,float w,float f){ f=max(f,1e-4); float d=abs(fract(x-.5)-.5); return mix(clamp((min(d+f*.5,w)-max(d-f*.5,-w))/f,0.,1.),min(2.*w,1.),smoothstep(.35,1.1,f)); }
float above(float e,float x,float f){ return clamp((x-e)/max(f,1e-4)+.5,0.,1.); }     // step() softened over the pixel footprint f
float inside(vec2 q,vec2 lo,vec2 hi,vec2 f){ vec2 k=clamp((min(q+f*.5,hi)-max(q-f*.5,lo))/f,0.,1.); return k.x*k.y; }      // share of the pixel that a rectangle covers
float bar(float x,float c,float w,float f){ return clamp((min(x+f*.5,c+w)-max(x-f*.5,c-w))/f,0.,1.); }
vec3 desat(vec3 c,float s){ return mix(vec3(lum(c)),c,s); }
vec3 ambient(vec3 n,float y){                      // sky above, glow from the sun side, light bounced off sunny walls. Down in a street less sky shows, and more of what arrives has been thrown from wall to wall, which makes it warmer
  vec3 sf=normalize(vec3(uSky.x,0.,uSky.z)+1e-5); vec3 a=mix(uPal[9].rgb,uPal[8].rgb,n.y*.5+.5)+uPal[10].rgb*max(dot(n,sf),0.)+uPal[11].rgb*max(-dot(n,sf),0.); float open_=smoothstep(-.5,24.,y+n.y*4.);
  return a*mix(vec3(1.),vec3(1.42,1.33,1.20),uPal[16].w)*mix(mix(vec3(.80),vec3(1.08,.96,.82),uPal[16].w),vec3(1.),open_); }

// ---- standing water ----
#if defined(P_GROUND)||defined(P_RICH)
vec3 mirror(vec2 g){                               // half-resolution mirror image, four taps to smooth its edges
  vec2 u=gl_FragCoord.xy/uRes+g,e=1./vec2(textureSize(uRefl,0)); return .25*(texture(uRefl,u+e*vec2(.75,.3)).rgb+texture(uRefl,u+e*vec2(-.3,.75)).rgb+texture(uRefl,u-e*vec2(.75,.3)).rgb+texture(uRefl,u-e*vec2(-.3,.75)).rgb);
}
vec3 puddle(vec2 p){                               // the skate block's own puddles. x: damp ground, y: water cover, z: depth
  if(max(abs(p.x)-92.,abs(p.y-20.)-62.)>0.) return vec3(0.); float L=-9.; for(int i=0;i<uNPud;i++){ vec4 q=uPud[i]; if(q.z>.1) L=max(L,1.-length((p-q.xy)/vec2(1.,q.w))/q.z); }
  if(L<-.7) return vec3(0.);
  L+=(nsl(p*.13,3.)-.5)*.75+(nsl(p*.43+.3,2.)-.5)*.34-.08;
  return vec3(smoothstep(-.42,.02,L)*(.75+.5*nsl(p*.9,2.)),smoothstep(.0,.11,L),clamp(L*2.2,0.,1.));
}
vec2 waves(vec2 p,float k0){                       // slope of a few crossing wavelets
  vec2 g=vec2(0.); float ph=nsl(p*.21,3.)*9.; for(int i=0;i<5;i++){ float f=float(i),a=f*2.4+.7,k=k0*(1.+f*.62); vec2 d=vec2(cos(a),sin(a)); g+=d*cos(dot(p,d)*k+uTime*sqrt(9.8*k)*.55+ph)/(1.+f*.35); } return g;
}
vec2 wakeRings(vec2 p){ vec2 g=vec2(0.); for(int i=0;i<8;i++){ vec4 q=uRip[i]; if(q.w<=0.) continue; vec2 dv=p-q.xy; float r=length(dv),x=(r-q.z*.95)/(.07+q.z*.05); g+=dv/(r+.02)*sin(x*3.)*exp(-x*x*.35)*q.w*q.w; } return g; }
#endif

// ---- rooms behind glass ----
#if defined(P_WALL)||defined(P_RICH)
vec3 pack(float h){                                // printed packaging: a handful of ink colours rather than a rainbow
  const vec3 K[10]=vec3[10](vec3(.52,.07,.05),vec3(.62,.44,.09),vec3(.60,.57,.50),vec3(.07,.14,.36),vec3(.09,.27,.12),vec3(.58,.24,.06),vec3(.25,.15,.08),vec3(.55,.48,.36),vec3(.10,.30,.34),vec3(.44,.10,.16)); return desat(K[int(fract(h)*9.99)],.88);
}
// Light of a lit room by its hash: mostly warm bulbs, some tubes, a few televisions.
vec3 bulb(float r,float office){ vec3 c=mix(mix(vec3(1.0,.62,.31),vec3(1.0,.80,.54),h11(r*31.)),vec3(.80,.94,.98),step(1.-.22-.45*office,h11(r*53.))); float tv=step(.955,h11(r*71.))*(1.-office); return mix(c,vec3(.34,.50,.95)*(.65+.35*h11(floor(uTime*3.+r*90.)+r)),tv); }
// A box room seen from its window at p (x, y across the opening, z into the building) along d. r: its hash, lit: 0 dark, 1 lights on.
vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){
  vec3 inv=1./(max(abs(d),vec3(1e-4))*(step(vec3(0.),d)*2.-1.)),t=max(-p*inv,(room-p)*inv); t.z=(room.z-p.z)*inv.z; float k=min(t.x,min(t.y,t.z)); vec3 h=p+d*k,c=mix(vec3(.52,.44,.34),vec3(.36,.42,.42),h11(r*91.)); c=mix(c,vec3(.58,.58,.55),office); float gl=0.;
  if(k==t.z){ c*=.85; vec2 f=abs(h.xy-vec2(room.x*(.3+.4*h11(r*7.)),1.7)); if(f.x<.42&&f.y<.30&&office<.5) c=mix(vec3(.30,.13,.09),vec3(.10,.17,.24),h11(r*13.)); c*=1.-.6*step(h.y,.82)*step(abs(h.x-room.x*.5),.9); if(office>.5) c*=1.-.45*step(h.y,1.35)*step(.3,fract(h.x*.62+r)); }
  else if(k==t.y){ if(h.y>1.6){ c=vec3(.66,.62,.54); if(office>.5){ vec2 g=abs(fract(vec2(h.x/1.6,h.z/1.9))-.5); gl=step(g.x,.36)*step(g.y,.07); } else gl=smoothstep(.20,.13,length(h.xz-room.xz*.5)); } else c=vec3(.20,.13,.08); }
  else c*=1.-.5*step(h.y,.75+.9*h11(r*3.))*step(abs(h.z-room.z*.55),.7);
  vec3 b=bulb(r,office); return c*(b*uGain*lit*(.30+.62*smoothstep(.3,3.2,h.y))*exp(-h.z*.10)+vec3(.10,.12,.16)*uPal[16].w*exp(-h.z*.22)*(1.-h.z*.12))+b*gl*lit*uGain*1.5;
}
#endif
#ifdef P_WALL
float glint(){ return 1.+1.5*uNight*smoothstep(150.,1100.,distance(vP,uCam)); }      // lit windows read brighter against the dark from afar, as they do to the eye
// The glass of one window: q runs over the opening from lo to up (metres), id its hash, V3 the view in wall space (z inwards). Rooms up close, a flat average far away.
vec3 windowCol(vec2 q,vec2 lo,vec2 up,float r,vec3 d,vec3 N,vec3 V,float sh,float fw,float lit,float office,float far){
  vec2 cq=clamp((q-lo)/(up-lo),0.,1.); float near=1.-smoothstep(.03,.09,fw); vec3 b=bulb(r,office)*glint(),in_=mix(vec3(.028,.032,.042)*uPal[16].w,b*uGain*.36,lit);
  if(near>0.&&hi) in_=mix(in_,roomAt(vec3(q.x+1.6,q.y,0.),d,vec3(3.2,3.35,office>.5?7.:4.),r,lit,office),near);
  float bl=h11(r*37.),ty=h11(r*61.),m; vec3 day=ambient(N,vP.y)*.36+uSunCol*max(dot(N,uSun),0.)*sh*.42,bc; vec3 back=b*uGain*lit*(office>.5?.20:.30);
  if(office>.5){ m=above(1.-bl*bl*.95,cq.y,fw)*step(.25,ty); bc=vec3(.60,.60,.56)*mix(.55+.45*smoothstep(0.,.4,abs(fract(q.y/.055)-.5)*2.),.80,smoothstep(.012,.035,fw)); }      // venetian blinds, down by different amounts
  else if(ty>.55){ m=step(.34,bl)*above(.24+.05*bl,abs(cq.x-.5),fw); bc=mix(vec3(.60,.56,.47),mix(vec3(.42,.47,.48),vec3(.36,.20,.15),step(.7,h11(r*17.))),h11(r*5.))*(.72+.28*sin(q.x*70.+sin(q.y*2.)*.6)*(1.-smoothstep(.01,.04,fw))); }      // curtains
  else { m=step(.22,bl)*above(.92-bl*.62,cq.y,fw); bc=mix(vec3(.62,.58,.48),vec3(.50,.52,.50),h11(r*5.)); }                                                                       // roller shades
  in_=mix(in_,bc*(day+back),m);
  vec3 mean=mix(mix(vec3(.030,.034,.044)*uPal[16].w,b*uGain*.33,lit),vec3(.5,.48,.42)*(day+back),.33); return mix(in_,mean,far);
}
#endif
#ifdef P_RICH
// A shelf bay seen face on: groups of repeated products, shelf boards with a price strip, dark gaps.
vec3 shelves(vec2 q,float rh,float seed,float f,float gaudy){
  float row=floor(q.y/rh), y=fract(q.y/rh), fy=f/rh, gx=q.x/.42+row*.37; float gi=floor(gx); vec2 id=vec2(gi+seed*17.,row); float hh=h21(id),h2=h21(id+41.3),u=mix(.055,.14,h2),x=fract(q.x/u);
  vec3 c=mix(vec3(.46,.40,.31)*(.6+.6*h2),pack(mix(h11(floor(hh*3.)+seed*37.),hh,step(.72,h2))),step(h21(id+7.),.45+.5*gaudy));      // most goods in a shop share three colours of its own
  float near=1.-smoothstep(.03,.10,f), top=mix(.52,.86,h21(id+3.1));
  float item=(1.-above(top,y,fy))*mix(1.,.72+.28*smoothstep(.0,.18,min(x,1.-x)),near)*step(.06,h2); c*=1.-.35*near*above(.35*top,y,fy)*(1.-above(.62*top,y,fy))*step(.5,h21(id+19.));
  vec3 b=mix(vec3(.030,.026,.022),c*(.55+.45*y/top),item); return mix(b,mix(vec3(.62,.60,.54),vec3(.45,.10,.06),step(.8,h21(id+5.))),(1.-above(.075,y,fy))*.8*mix(.6,1.,near));
}
// A dressed shop behind its window; the trade follows from the position along the street.
vec3 rail_(vec2 q,float seed,float f,vec3 wall){      // clothes on a rail, folded things on the board above
  float g=q.x/.085,id=floor(g),lo=.52+.34*h11(floor(id*.13)+seed); vec3 c=pack(h11(floor(id*.34)+seed*9.))*(.50+.60*mix(fract(g+.18*sin(q.y*7.+id)),.5,smoothstep(.02,.07,f)));
  c=mix(wall,c,step(lo,q.y)*step(q.y,1.52)*step(.10,h11(id+seed))); c=mix(c,vec3(.55),(1.-smoothstep(.0,.012+f,abs(q.y-1.60)))); return q.y>1.78&&q.y<2.3?shelves(q-vec2(0.,1.78),.26,seed+5.,f,.5):c;
}
vec3 interior(vec3 N,vec3 V,vec2 uv,float dist,float fw,float sh){
  vec3 R=normalize(cross(vec3(0,1,0),N)+vec3(1e-5,0.,0.)),d=vec3(dot(-V,R),-V.y,max(dot(V,N),.03)); vec3 sl=vec3(dot(uSun,R),uSun.y,-dot(uSun,N));
  float si=floor(uv.x/25.2),i=mod(si,14.); vec3 p=vec3(uv.x-si*25.2,uv.y,0.); float sd=h11(si+4.7),D=5.4+1.8*sd;
  vec3 tone=mix(vec3(1.0,.90,.74),vec3(.84,.96,1.0),step(.45,h11(si*3.+.2))); bool cool=i==3.||i==7.; float vr=i==4.||i==10.||i==11.||i==2.||i==8.?mod(floor(si/14.),4.):0.; if(cool) tone=vec3(.74,.90,1.05);
  bool records=i==1.,food=i==2.||i==8.,net=i==3.,skate=i==5.,wash=i==7.,cuts=i==12.,desk=i==6.||i==9.||i==13.; float gaudy=i==11.?1.:i==10.?.25:.6;
  vec3 wall=mix(vec3(.46,.42,.35),.30+.22*cos(6.28*(h11(si*7.7)*.35+vec3(0.,.12,.25))),.55); if(net) wall=vec3(.07,.08,.15); if(cuts) wall=vec3(.50,.52,.52);
  float tb=D/d.z,ty=d.y>0.?(3.0-p.y)/d.y:-p.y/min(d.y,-1e-4),tx=d.x<0.&&p.x>2.6?(2.6-p.x)/min(d.x,-1e-4):1e4; float k=min(tb,min(ty,tx)); vec3 h=p+d*k,c; float glow=0.;
  float f=fw*(dist+k)/dist;
  if(k==tb){ vec2 q=h.xy; c=wall;                  // back wall, dressed for the trade
    if(records){ vec2 g=q/.36; vec2 id=floor(g); vec2 e=abs(fract(g)-.5); vec3 s=pack(h21(id+si))*mix(.35,1.2,h21(id+9.)); s=mix(s,pack(h21(id+27.)),step(length(fract(g)-.5),.2)); c=mix(wall,s,(1.-above(.43,max(e.x,e.y),f/.36))*step(1.0,q.y)*(1.-above(2.52,q.y,f))); if(q.y<1.) c=shelves(q,.33,sd,f,.9); }
    else if(skate){ float g=q.x/.27; vec2 e=vec2(abs(fract(g)-.5)*.27,abs(q.y-1.75)); float dk=length(max(vec2(e.x,e.y-.30),0.))-.095; vec3 s=pack(h11(floor(g)*1.7+si)); s=mix(s,pack(h11(floor(g)*3.1+4.)),step(abs(q.y-1.75),.14)); c=mix(wall,s,smoothstep(f,0.,dk)); if(q.y<1.05) c=shelves(q,.35,sd,f,.4); }
    else if(food&&vr==1.){ vec2 g=vec2(q.x/1.15,q.y); vec2 id=vec2(floor(g.x),3.),e=abs(vec2((fract(g.x)-.5)*1.15,q.y-1.72)); float fr=max(e.x-.20-.12*h21(id+si),e.y-.27); c=mix(pack(h11(si*8.7)),vec3(.48,.34,.22),.55)*.85; c=mix(c,mix(pack(h21(id+sd))*(.4+.7*fract(q.x*1.3+q.y)),vec3(.52,.40,.20),step(-.045,fr)),step(fr,0.));      // a dining room: panelling and pictures
      if(q.y<1.) c=vec3(.19,.105,.055)*(1.-.4*step(.93,fract(q.x/.45))*(1.-smoothstep(.02,.05,f)))*(q.y>.93?1.7:1.); }
    else if(food&&vr==3.){ float x=q.x/.115,b=floor(x),r=floor(q.y/.40),y=fract(q.y/.40),a=h21(vec2(b+si*3.,r)),bw=y<.42+.12*a?.34:.12; c=vec3(.17,.09,.05); if(q.y>1.2&&q.y<2.4){ c=vec3(.95,.52,.20)*(.45+.55*y); glow=.55; float s=step(y,.62+.18*a)*step(.12,a)*mix(step(abs(fract(x)-.5),bw),.55,smoothstep(.03,.08,f)); c=mix(c,mix(vec3(.05,.10,.04),vec3(.22,.07,.02),h21(vec2(b,r+9.)))*(.6+a),s); glow*=1.-s; if(y<.07){ c=vec3(.10,.055,.03); glow=0.; } } }      // a bar: bottles in front of a lit wall
    else if(food){ if(q.y>1.75&&q.y<2.5){ vec2 g=vec2(fract(q.x/1.3),(q.y-1.75)/.75); glow=step(.03,g.x)*step(g.x,.97); c=mix(mix(vec3(.75,.70,.58),vec3(.12,.11,.10),step(.5,h11(si*2.3))),pack(h11(si*5.1)),step(.8,g.y)); float tx1=step(.45,h21(vec2(floor(q.x/.05),floor(g.y*9.))))*step(.3,fract(g.y*9.))*step(g.y,.78); c=mix(c,vec3(.90,.86,.74)-c*.98,.75*mix(tx1,.35,smoothstep(.02,.06,f))); } else if(q.y<1.75){ vec3 tile=sd<.3?vec3(.42,.42,.40):mix(pack(h11(si*8.7)),vec3(.50,.47,.40),.35); c=mix(tile*(1.-.3*max(step(.92,fract(q.x/.2)),step(.92,fract(q.y/.2)))*(1.-smoothstep(.01,.03,f))),vec3(.10,.10,.10),step(abs(fract(q.x/1.7)-.5),.32)*step(.7,q.y)*step(q.y,1.5)); if(abs(fract(q.x/1.7)-.5)<.25&&q.y>.95&&q.y<1.1) { c=vec3(1.0,.42,.10); glow=.8; } } }
    else if(net){ c=wall*(.7+.6*q.y/3.); vec2 g=vec2(fract(q.x/2.4)-.5,q.y-2.); glow=step(length(g*vec2(2.4,1.)),.34)*step(.27,length(g*vec2(2.4,1.))); c=mix(c,vec3(.15,.75,.85),glow); }
    else if(wash){ vec2 g=vec2(fract(q.x/.74)-.5,q.y-(q.y>1.05?1.55:.52)); vec2 e=abs(g)*vec2(.74,1.); float r=length(g*vec2(.74,1.)); c=q.y<2.1?mix(vec3(.55,.57,.58),vec3(.60),step(r,.24)):wall; c=mix(c,vec3(.035,.05,.06),step(r,.19)); c*=1.-.6*step(.345,e.x); }
    else if(cuts){ vec2 e=abs(vec2(fract(q.x/1.8)-.5,(q.y-1.65)/1.8))*1.8; c=mix(wall,vec3(.20,.24,.27)+.12*step(.3,fract((q.x+q.y)*.9)),step(e.x,.55)*step(e.y,.55)); if(q.y<.95&&q.y>.8) c=vec3(.10,.08,.07); }
    else if(i==0.){ if(q.y<2.15){ float g=fract(q.x/.78); c=shelves(q,.36,sd,f,1.)*vec3(1.1,1.25,1.4); glow=.45; c=mix(c,vec3(.10,.10,.11),step(abs(g-.5),.5)*step(.455,abs(g-.5))); } else if(q.y<2.45){ c=vec3(.55,.05,.05); glow=.5; } }
    else if(desk&&i!=9.){ vec2 g=q/vec2(.24,.30); vec2 id=floor(g),e=abs(fract(g)-.5); c=mix(wall*.8,pack(h21(id+si)),step(max(e.x*1.2,e.y),.34)*step(1.,q.y)*step(q.y,2.4)*step(.2,h21(id+2.))); }
    else if(vr==1.) c=rail_(q,sd,f,wall);
    else if(vr==2.){ vec2 g=q/vec2(.72,.62)+vec2(0.,.12); vec2 id=floor(g),e=abs(fract(g)-.5)*vec2(.72,.62); float fr=max(e.x-.16-.12*h21(id+si),e.y-.20); c=mix(wall,mix(pack(h21(id+sd))*(.5+.7*fract(q.x*1.3+q.y)),vec3(.62,.56,.42),step(-.035,fr)),step(fr,0.)*step(1.,q.y)*step(q.y,2.6)); if(q.y<.95) c=shelves(q,.31,sd,f,gaudy); }
    else c=q.y<2.3?shelves(q,.36,sd,f,gaudy):wall;
    c*=mix(1.,.45,smoothstep(1.6,3.,abs(fract(q.x/6.3+sd)-.5)*6.3)*.6); }
  else if(k==ty){ if(d.y>0.){ c=vec3(.34,.33,.30); vec2 g=vec2(fract(h.x/1.9)-.5,fract(h.z/1.7)-.5); float s=smoothstep(.42+f,.40,abs(g.x))*(1.-smoothstep(.045,.05+f,abs(g.y))); glow=s*2.6; c=mix(c,vec3(1.),s); }
    else { vec2 g=floor(h.xz/.4); c=mix(vec3(.24,.21,.17),vec3(.33,.30,.26),mod(g.x+g.y,2.)*step(f,.2)*step(.35,sd)); } }
  else c=h.y<2.2&&!net&&!cuts&&!food?(vr==1.?rail_(h.zy,sd+3.,f,wall*.8):shelves(h.zy,.36,sd+3.,f,gaudy)):wall*.8;
  // an island or counter part way in gives the parallax that sells the depth
  float zc=desk||food?2.1:2.5,hc=food||desk?1.08:net?1.2:records?.98:wash?.55:cuts?1.15:1.38, tc=zc/d.z; vec3 q=p+d*tc; float px=net?1.15:cuts?1.8:desk||food?30.:3.1, gx=fract(q.x/px), gw=net||cuts?.62:desk||food?1.:.72; bool dine=food&&vr==1.,bar_=food&&vr==3.; if(dine){ px=1.75; gx=fract(q.x/px); }
  if(tc<k&&q.y<hc&&gx<gw){ float ff=fw*(dist+tc)/dist,gl=0.; vec2 u=vec2(gx*px,q.y); vec3 ci=vec3(.03); bool on=true;
    if(net){ vec2 e=abs(vec2(u.x-.36,q.y-.98)); if(q.y>.74){ on=max(e.x-.21,e.y-.18)<0.; ci=vec3(.42,.40,.35); if(e.x<.165&&e.y<.13){ ci=mix(vec3(.10,.30,.75),vec3(.35,.70,.90),h21(vec2(floor(q.x/px),floor(uTime*.4)))); gl=1.4; } } else if(q.y>.70) ci=vec3(.34,.24,.15); }
    else if(cuts){ float e=abs(u.x-.5); on=q.y>.45?e<.24:e<.09; ci=q.y>.45?vec3(.30,.03,.025):vec3(.45); }
    else if(records) ci=q.y>.70?mix(pack(h11(floor(q.x/.05)+si)),vec3(.32,.24,.17),smoothstep(.02,.06,ff)):vec3(.20,.13,.075)*(q.y<.12?.3:1.);
    else if(dine){ float tx_=abs(u.x-.54),cx=abs(u.x-1.40); bool tb_=tx_<.52&&q.y<.78&&(q.y>.50||tx_<.05); on=tb_||(cx<.19&&q.y<.95&&(q.y>.42||cx>.155)); ci=!tb_?vec3(.17,.09,.05)*(.75+.5*step(.12,fract(u.y/.11))):q.y>.50?mix(vec3(.60,.56,.48),pack(h11(si*3.9)),.55*step(.5,fract(q.x/.13))*step(ff,.08))*(q.y>.74?1.15:.8):vec3(.05); }
    else if(bar_) ci=q.y>1.02?vec3(.42,.24,.12):vec3(.20,.11,.06)*(1.-.45*step(.94,fract(q.x/.6)))*(q.y<.12?.4:1.);
    else if(food||desk){ ci=q.y>1.02?vec3(.50,.48,.44):mix(pack(h11(si*3.9)),vec3(.42,.40,.36),desk?.8:step(.6,sd)); if(q.y>.55&&q.y<1.&&food){ ci=mix(vec3(.10,.09,.08),vec3(.62,.40,.16),step(h21(vec2(floor(q.x/.28),1.)),.75)*step(abs(fract(q.x/.28)-.5),.4)*step(q.y,.78)); gl=.4; } ci*=q.y<.1?.3:1.; }
    else if(wash) ci=vec3(.52,.24,.05)*(q.y>.42?1.:.12);
    else if(vr==1.){ ci=rail_(vec2(q.x,q.y+.22),sd+1.,ff,vec3(.03)); on=q.y>.3; } else ci=shelves(vec2(q.x,q.y+.02),.34,sd+1.,ff,gaudy);
    if(on){ c=ci; glow=gl; h=q; k=tc; } }
  if(dine&&tc<k&&q.y>1.9&&q.y<3.&&abs(gx*px-.54)<(q.y>2.12?.012:.09+.55*(2.12-q.y))){ c=q.y>2.12?vec3(.04):vec3(1.,.66,.30); glow=q.y>2.12?0.:1.5; h=q; k=tc; }      // a lamp over every table
  // goods in the window itself, standing on the sill in daylight
  if(!net&&!wash&&!cuts&&!dine&&!bar_){ float tw=.42/d.z; vec3 w=p+d*tw; float g=w.x/.62; vec2 id=vec2(floor(g),si); float a=h21(id),bw=mix(.10,.24,h21(id+3.)),bh=.62+mix(.12,.50,h21(id+5.)); if(tw<k&&a>.42&&w.y<bh&&abs(fract(g)-.5)*.62<bw){ vec2 e=vec2(abs(fract(g)-.5)*.62/bw,(w.y-.6)/(bh-.6)); c=pack(h21(id+8.)); c=mix(c,pack(h21(id+13.)),step(.42,e.y)*step(e.y,.74)*step(e.x,.78)); c*=.75+.25*e.y; h=w; k=tw; glow=0.; } }
  float sy=h.y+uSun.y*h.z/max(-sl.z,.05); float beam=sl.z<0.&&h.z>.05?step(.62,sy)*step(sy,2.7)*sh:0.; if(h.z<.05) beam=0.;
  vec3 light=tone*uGain*(.34+.50*smoothstep(-.2,3.,h.y))*mix(1.,.66,h.z/D)+vec3(.24,.26,.30)*uPal[16].w*exp(-h.z*.9)+uSunCol*beam*.42; return c*(light+tone*uGain*glow*.80);
}
// ---- moving pictures on the big screens. u: 0..1 each way, a: width over height ----
float word(vec2 q,float k,float w){ q=q/vec2(w,w*.25)+.5; if(min(q.x,q.y)<0.||max(q.x,q.y)>1.) return 0.; return texture(uWords,vec2((mod(k,4.)+q.x)*.25,.25+(floor(k*.25)+1.-q.y)*.125)).r; }       // printed word k centred on the origin, w wide and a quarter as high
float ticker(float x,float y,float row,float sp){ return y<0.||y>1.?0.:texture(uWords,vec2(fract(x/32.+uTime*sp),(row+1.-y)/16.)).r; }    // x in letter heights
float blob(vec2 p,vec2 c,vec2 r){ return length((p-c)/r)-1.; }
float seg(vec2 p,vec2 a,vec2 b,float w){ vec2 e=b-a; return length(p-a-e*clamp(dot(p-a,e)/dot(e,e),0.,1.))-w; }
float dancer(vec2 p,float b){                    // distance to a figure dancing on the spot; b: the beat
  float s=sin(b),k=abs(sin(b*.5)),z=.05*s; vec2 h=vec2(z,-.06+.03*k),sl=h+vec2(-.085-z,.20),sr=h+vec2(.085-z,.20),el=sl+vec2(-.13,.05+.10*s),er=sr+vec2(.13,.05-.10*s),kl=h+vec2(-.12-.04*s,-.16+.05*k),kr=h+vec2(.12-.05*s,-.17),fl=vec2(-.15,-.40+.06*max(s,0.)),fr=vec2(.14,-.40+.06*max(-s,0.));
  float d=min(blob(p,h+vec2(-z*.6,.33),vec2(.070,.085))*.07,seg(p,h+vec2(0.,.02),h+vec2(-z*.8,.17),.090)); d=min(d,min(seg(p,h,kl,.066),seg(p,h,kr,.066))); d=min(d,min(seg(p,kl,fl,.048),seg(p,kr,fr,.048))); d=min(d,min(seg(p,fl,fl+vec2(-.05,-.005),.034),seg(p,fr,fr+vec2(.05,-.005),.034)));
  d=min(d,min(seg(p,sl,el,.038),seg(p,sr,er,.038))); return min(d,min(seg(p,el,el+vec2(.02+.05*s,.15),.030),seg(p,er,er+vec2(-.02+.05*s,.14),.030)));
}
vec3 screenCol(int ch,vec2 u,float a,float seed){
  vec2 p=(u-.5)*vec2(a,1.); float t=uTime,m=min(a,1.); vec3 c=vec3(0.); p/=m;
  if(ch==0){ vec2 q=vec2(u.x*a,fract(u.y*3.)); float r=floor(u.y*3.); float s=ticker(q.x*3.*1.3,(q.y-.16)*1.45,r,.010+.004*r); vec3 k=r<.5?vec3(1.,.55,.06):r<1.5?vec3(.95,.16,.10):vec3(.25,.95,.35); c=vec3(.012)+k*s; }
  else if(ch==1){ float b=floor(u.x*7.); c=vec3(step(b,1.)+step(4.,b)*step(b,5.),step(b,3.),1.-mod(b,2.)); c=u.y<.25?vec3(.03+.9*step(.4,u.x)*step(u.x,.6)):c*.75; c=mix(c,vec3(1.),smoothstep(.02,.0,abs(u.y-fract(t*.21)))*.5); }
  else if(ch==2){ float g=.5+.5*sin(t*.8); c=mix(vec3(.55,.02,.02),vec3(.95,.12,.03),u.y+.25*sin(p.x*3.+t)); vec2 q=p*mat2(cos(.12*sin(t)),sin(.12*sin(t)),-sin(.12*sin(t)),cos(.12*sin(t))); float w=.115-.055*smoothstep(.02,.20,q.y)+.02*smoothstep(-.10,-.25,q.y); float b=max(abs(q.x)-w,abs(q.y+.02)-.36); float sh=.35+.65*smoothstep(-w,w,q.x)*smoothstep(w,.2*w,q.x)*1.4; vec3 gl=vec3(.20,.06,.02)*sh+vec3(.7,.5,.4)*smoothstep(.012,.0,abs(q.x+w*.55)); gl=mix(gl,vec3(.95,.93,.88)*sh,step(abs(q.y+.08),.075)); c=mix(c,gl,step(b,0.)); vec2 bb=fract(vec2(p.x*7.,p.y*7.-t*.7))-.5; c+=.25*step(length(bb),.09)*step(.7,h21(floor(vec2(p.x*7.,p.y*7.-t*.7)))); c=mix(c,vec3(1.,.95,.85),word(p-vec2(0.,.40+.01*g),0.,.80)); }
  else if(ch==3){ float A=max(a,1.),nb=floor(A/.72+.5),bw=A/nb,i=floor((p.x+A*.5)/bw),b=t*7.5+i*2.1,k=clamp(1./a,1.,1.55),n=mod(floor(t*.4)+i,3.); vec3 bg=n<.5?vec3(.90,.36,.12):n<1.5?vec3(.10,.52,.56):vec3(.80,.62,.14); p.x-=(i+.5)*bw-A*.5; p/=k; c=bg*(1.05-.45*length(p))*(1.+.16*step(.5,fract(length(p-vec2(0.,.06))*4.5-t*.9))); c=mix(c,bg*.42,smoothstep(-.405,-.41,p.y));      // a dancer in each band of colour, over spreading rings, with two echoes of the step before
    c=mix(c,c*.72,step(dancer(p-vec2(-.17,0.),b-1.1),0.)); c=mix(c,c*.72,step(dancer(p-vec2(.17,0.),b-1.1),0.)); c=mix(c,vec3(.012,.010,.016),step(dancer(p,b),0.)); vec2 h=vec2(.02*sin(b),.27+.03*abs(sin(b*.5))); c=mix(c,vec3(1.,.93,.80),step(abs(blob(p,h,vec2(.085,.098)))-.09,0.)*step(h.y,p.y)); c=mix(c,vec3(1.,.93,.80),step(min(blob(p,h+vec2(-.078,-.008),vec2(.020,.034)),blob(p,h+vec2(.078,-.008),vec2(.020,.034))),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,-.46),1.,.42)); }
  else if(ch==4){ c=vec3(.01,.02,.05)+vec3(.02,.06,.12)*max(pline(u.x*12.,.03,.02),pline(u.y*7.,.03,.02)); float x=u.x+t*.03,y=.30+.42*nsl(vec2(x*.11,.37+seed),1.)+.10*nsl(vec2(x*.7,.7),0.); vec3 k=mix(vec3(.95,.15,.10),vec3(.2,.95,.35),step(.5,nsl(vec2(floor(x*8.)/8.*.11+.1,.37+seed),1.))); c+=k*(smoothstep(.02,.004,abs(u.y-y))+.22*step(u.y,y)*step(.17,u.y)); if(u.y<.15) c=vec3(.5,.04,.03)+ticker(u.x*a*7.,(u.y-.02)*8.5,3.,.012); }
  else if(ch==5){ c=mix(vec3(.90,.40,.02),vec3(.95,.70,.05),u.y); c=mix(c,vec3(1.,.9,.3),.45*step(.5,fract((p.x+p.y*.5)*3.-t*.4))); vec2 q=p-vec2(.03*sin(t*2.),.02+.05*abs(sin(t*2.))); float so=max(abs(q.x)-.36,abs(q.y+.13)-.030),up_=max(max(q.y-.10+.55*max(q.x+.02,0.),-q.y-.10),abs(q.x)-.34); up_=min(up_,max(abs(q.x+.24)-.10,abs(q.y-.04)-.13)); c=mix(c,vec3(.10,.14,.55),step(up_,0.)); c=mix(c,vec3(.98),step(so,0.)); float sw=abs(q.y+.02-.35*(q.x+.05)*(q.x+.05)-.02)-.022*(1.-smoothstep(-.2,.3,q.x)); c=mix(c,vec3(.95,.2,.1),step(max(sw,abs(q.x)-.22),0.)*step(up_,0.)); c=mix(c,vec3(.10,.08,.12),word(p-vec2(0.,-.36),2.,.85)); }
  else if(ch==6){ c=mix(vec3(.02,.10,.35),vec3(.10,.45,.75),u.y)+.10*sin(length(p-vec2(-.2,0.))*30.-t*4.); vec2 q=p-vec2(-.18,-.02); float bd=min(max(abs(q.x)-.11,abs(q.y+.14)-.15),max(abs(q.x)-.11,abs(q.y-.17)-.15)); c=mix(c,vec3(.72,.75,.80)*(.8+.3*q.y),step(bd,0.)); c=mix(c,mix(vec3(.15,.75,.35),vec3(.95,.8,.2),step(.5,fract(t*.5+q.y*3.))),step(max(abs(q.x)-.08,abs(q.y-.18)-.10),0.)); vec2 kp=abs(fract((q-vec2(-.09,-.27))/vec2(.06,.052))-.5); c=mix(c,vec3(.10,.12,.2),step(max(kp.x,kp.y),.34)*step(max(abs(q.x)-.09,abs(q.y+.16)-.11),0.)); c=mix(c,vec3(1.),word(p-vec2(.22,.10),3.,.42)+word(p-vec2(.22,.0),4.,.42)); }
  else if(ch==7){ c=mix(vec3(.02,.06,.20),vec3(.06,.18,.42),u.y)*(.8+.4*step(.5,fract(p.x*3.+t*.05))); float hd=blob(p,vec2(-.05+.006*sin(t*2.3),.12),vec2(.105,.135)); float bd=max(blob(p,vec2(-.05,-.34),vec2(.30,.32)),0.); c=mix(c,vec3(.08,.08,.12),step(bd,0.)); c=mix(c,vec3(.9),step(max(abs(p.x+.05)-.05,abs(p.y+.09)-.07),0.)); c=mix(c,vec3(.7,.1,.08),step(max(abs(p.x+.05)-.018,abs(p.y+.11)-.09),0.)); c=mix(c,vec3(.80,.55,.42),step(hd,0.)); c=mix(c,vec3(.16,.09,.05),step(hd,0.)*step(.175,p.y)); c=mix(c,vec3(.35,.08,.07),step(blob(p,vec2(-.05,.055),vec2(.032,.006+.012*abs(sin(t*9.)*sin(t*3.1)))),0.)); if(u.y<.24){ c=u.y>.13?vec3(.75,.05,.05):vec3(.93); c=mix(c,u.y>.13?vec3(1.):vec3(.05),u.y>.13?word(vec2(u.x*a-.30,u.y-.185),5.,.55):ticker(u.x*a*10.,(u.y-.015)*9.5,1.,.010)); } }
  else if(ch==8){ float n=22.,i=floor(u.x*n),e=.18+.70*nsl(vec2(i*.071,t*.35),0.)*(.6+.5*abs(sin(t*4.+i*.4))); vec3 k=.5+.5*cos(6.28*(u.y*.6+t*.1+vec3(0.,.33,.67))); c=k*step(u.y,e)*step(.14,fract(u.x*n))*step(.2,fract(u.y*26.)); c+=k.zxy*.12; }
  else if(ch==9){ if(abs(u.y-.5)<.36){ float n=nsl(p*.22+vec2(t*.012,-t*.02),1.),f=nsl(p*.5+n*.3-vec2(0.,t*.05),0.); c=mix(vec3(.02,.01,.03),vec3(1.0,.42,.08),smoothstep(.35,.75,f+.25-length(p)*.6))+vec3(1.,.9,.6)*pow(max(1.-length(p*vec2(1.,1.6))*1.6,0.),3.)*(.7+.3*sin(t*13.)); c=mix(c,vec3(1.),word(p,6.+step(.5,fract(t*.2)),.90)*smoothstep(0.,.2,abs(fract(t*.2+.5)-.5))); } }
  else if(ch==10){ float hr=floor(uPal[17].w),mi=floor(fract(uPal[17].w)*60.); vec2 q=p*vec2(5.2,3.1)+vec2(2.6,.0); float i=floor(q.x); if(i>=0.&&i<5.&&abs(q.y)<.75){ float dg=i<.5?floor(hr/10.):i<1.5?mod(hr,10.):i<2.5?-1.:i<3.5?floor(mi/10.):mod(mi,10.); vec2 g=vec2(fract(q.x)-.5,q.y); if(dg<-.5) c=vec3(1.,.25,.05)*step(length(vec2(g.x,abs(g.y)-.25)),.09); else { int s=int[10](0x77,0x12,0x5D,0x5B,0x3A,0x6B,0x6F,0x52,0x7F,0x7B)[int(dg)]; float w=.075,o=0.; vec2 e=abs(g); 
        o=max(o,float((s>>6)&1)*step(abs(g.y-.6),w)*step(e.x,.26)); o=max(o,float((s>>5)&1)*step(abs(g.x+.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>4)&1)*step(abs(g.x-.33),w)*step(abs(g.y-.3),.24)); o=max(o,float((s>>3)&1)*step(abs(g.y),w)*step(e.x,.26)); o=max(o,float((s>>2)&1)*step(abs(g.x+.33),w)*step(abs(g.y+.3),.24)); o=max(o,float((s>>1)&1)*step(abs(g.x-.33),w)*step(abs(g.y+.3),.24)); o=max(o,float(s&1)*step(abs(g.y+.6),w)*step(e.x,.26)); c=vec3(1.,.25,.05)*o; } } c+=vec3(.03,.01,.01); }
  else if(ch==11){ float hz=.06; c=u.y>.5+hz?mix(vec3(1.,.45,.15),vec3(.15,.12,.45),(u.y-.5)*2.):vec3(.05); if(u.y>.5+hz) c=mix(c,vec3(1.,.85,.4),smoothstep(.16,.15,length(p-vec2(0.,.16)))); if(u.y<.5+hz){ float z=.12/(.5+hz-u.y+.01),x=p.x*z; c=mix(vec3(.05,.05,.06),vec3(.9,.8,.3),step(abs(x),.03)*step(.5,fract(z*1.5+t*3.))); c=mix(c,vec3(.12,.05,.14),step(.55,abs(x))); } vec2 q=p-vec2(.03*sin(t*.9),-.20+.004*sin(t*21.)); float b=min(max(abs(q.x)-.25,abs(q.y)-.055),max(abs(q.x)-.17+max(q.y-.06,0.)*.7,abs(q.y-.10)-.055)); c=mix(c,vec3(.80,.05,.03),step(b,0.)); c=mix(c,vec3(1.,.1,.05)*1.5,step(max(abs(abs(q.x)-.18)-.05,abs(q.y-.01)-.017),0.)); c=mix(c,vec3(.02),step(max(abs(abs(q.x)-.17)-.05,abs(q.y+.075)-.03),0.)); c=mix(c,vec3(1.),word(p-vec2(0.,.40),8.,.75)); }
  else if(ch==12){ c=mix(vec3(.03,.02,.05),vec3(.45,.22,.30),smoothstep(.0,1.,u.x+.3*sin(u.y*3.+t*.4))); float f=blob(p,vec2(.14,.06),vec2(.20,.29)); f=min(f,seg(p,vec2(.16,-.2),vec2(.22,-.5),.09)); f=min(f,max(blob(p,vec2(-.055,.05),vec2(.045,.05)),0.)); c=mix(c,vec3(.02,.01,.02),step(f,0.)*.95); c=mix(c,vec3(.95,.70,.35),step(max(abs(p.x+.22)-.055,abs(p.y+.17)-.09),0.)*(.6+.5*smoothstep(-.28,-.17,p.x))); c=mix(c,vec3(.95,.85,.7),word(p-vec2(0.,-.40),9.,.6)); }
  else if(ch==13){ c=mix(vec3(.95,.70,.05),vec3(.90,.35,.02),length(p)*1.4); c=mix(c,vec3(1.,.85,.2),.4*step(.5,fract(atan(p.y,p.x)*1.91+t*.08))); vec2 q=p-vec2(0.,-.02); float o=.03*abs(sin(t*2.2)); 
    c=mix(c,vec3(.72,.38,.12),step(max(blob(q,vec2(0.,.06+o*2.),vec2(.30,.20)),-(q.y-.06-o*2.)),0.)); c=mix(c,vec3(.25,.65,.12),step(abs(q.y-.035-o*1.4-.012*sin(q.x*40.))-.018,0.)*step(abs(q.x),.32)); c=mix(c,vec3(.98,.75,.05),step(max(abs(q.y+.005-o)-.016,abs(q.x)-.30),0.)); c=mix(c,vec3(.28,.12,.05),step(max(abs(q.y+.055-o*.5)-.035,abs(q.x)-.29),0.)); c=mix(c,vec3(.75,.42,.15),step(max(abs(q.y+.14)-.045,abs(q.x)-.28),0.)); c=mix(c,vec3(.75,.05,.03),word(p-vec2(0.,.38),10.,.85)); }
  else if(ch==14){ float n=nsl(p*.12+vec2(t*.01,0.),2.),k=sin(p.x*5.+n*14.+t)+sin(p.y*6.-n*11.+t*.7); c=.5+.5*cos(k*1.5+vec3(0.,1.6,3.2)+t*.3); c*=c; c=mix(c,vec3(1.),word(p,11.,.80)*smoothstep(.1,.3,fract(t*.1))); }
  else { vec2 q=floor(p*56.); c=vec3(.01,.01,.04)+.5*step(.992,h21(q+floor(t*.5))); vec2 g=q-vec2(floor(sin(t*.6)*8.),4.); vec2 k=floor(g/vec2(12.,10.)); vec2 e=mod(g,vec2(12.,10.)); if(abs(k.x+.5)<2.&&k.y>=0.&&k.y<2.){ float x=abs(e.x-5.),y=e.y,fr=step(.5,fract(t*1.5)); bool on=(y==3.||y==4.)&&x<6.||y==5.&&x<5.&&x!=2.||y==6.&&x<4.||y==7.&&x==3.||y==2.&&(fr>.5?x==2.:x==4.)||y==1.&&(fr>.5?x==4.:x==1.); if(on) c=k.y<.5?vec3(.3,1.,.4):vec3(1.,.4,.9); } float sx=floor(sin(t*1.1)*16.); if(q.y>-22.&&q.y<-18.&&abs(q.x-sx)<(q.y<-20.?5.:1.5)) c=vec3(.3,.8,1.); if(q.x==sx&&mod(q.y+22.-floor(t*40.),44.)<3.&&q.y>-18.) c=vec3(1.,1.,.4); c=mix(c,vec3(1.,.9,.3),word(p-vec2(0.,.42),12.,.5)); }
  return c;
}
#endif

void main(){
  vec3 Ng=normalize(cross(dFdx(vP),dFdy(vP))); vec3 V=uCam-vP; float dist=length(V); V/=dist; if(dot(Ng,V)<0.) Ng=-Ng;
  vec3 N=normalize(vN.xyz); if(dot(N,Ng)<0.) N=-N;
  int id=vId&255; float par=float((vId>>8)&255)/255.; vec3 alb=vC.rgb; float rough=vC.a, metal=0., em=float((vId>>16)&255)/255.*8.*uGain, alpha=1., spec=.04, clear=0., wrap=0.; vec3 emi=alb*em; vec2 uv=vUV; vec3 wet=vec3(0.),film=vec3(0.);
  vec2 f2=max(abs(dFdx(uv)),abs(dFdy(uv)))+1e-6, fp=max(abs(dFdx(vP.xz)),abs(dFdy(vP.xz))); float fw=max(f2.x,f2.y), fg=max(fp.x,fp.y);     // pixel footprint in uv and on the ground
  float close=1.-smoothstep(.008,.05,fw);

#ifdef P_WALL
  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float bh=h11(floor(uv.x/64.)*1.7+3.),day=uPal[16].w; int st=int(par*8.+.5);
    if(fac){
      const vec4 WR[8]=vec4[8](vec4(.62,.90,2.75,.15),vec4(.74,.85,2.85,.24),vec4(1.34,.95,2.45,.07),vec4(.72,.72,2.92,.34),vec4(1.34,.62,3.04,.50),vec4(1.46,.98,3.18,.06),vec4(1.30,.72,3.02,.20),vec4(.70,.90,2.80,.20));      // half width, sill, head, depth of the reveal
      const vec2 P=vec2(3.2,3.4); vec4 w=WR[st]; vec2 id2=floor(uv/P),q=uv-id2*P-vec2(1.6,0.),lo=vec2(-w.x,w.y),up=vec2(w.x,w.z); float r=h21(id2*1.37+7.3),far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),mean=(up.x-lo.x)*(up.y-lo.y)/(P.x*P.y);
      vec2 g=q+d.xy/d.z*w.w*near; open=inside(q,lo,up,f2); pane=open*inside(g,lo,up,f2); open=mix(open,mean,far); pane=mix(pane,mean*.93,far);
      bool off=st>=3&&st<=5; float lv=max(log2(fw*2.2),0.),cs=exp2(floor(lv)); vec2 lc=floor(id2/cs); float share=off?uOffice*mix(.25,1.5,h21(vec2(floor(id2.y),floor(uv.x/64.)*3.1))):uHomes; share=clamp(share,0.,.96); float lit=mix(step(1.-share,h21(lc*2.13+.7)),share,1.-1./(cs*mix(1.,2.,fract(lv))));
      if(pane>.004){
        float shg=sh; if(near>0.&&sh>0.&&sl.z<0.){ vec2 s3=g+sl.xy/max(-sl.z,.04)*w.w; shg*=mix(1.,inside(s3,lo,up,vec2(.03)),near); }
        glass=windowCol(g,lo,up,r,d,N,V,shg,fw,lit,off?1.:0.,far);
        vec2 e=g; float fr=1.-inside(e,lo+.05,up-.05,f2),mid=(lo.y+up.y)*.5; vec3 fc=vec3(.42,.40,.36);
        if(st<=1||st==3||st==7){ fr=max(fr,bar(e.y,mid,.025,f2.y)); if(st==1) fr=max(fr,bar(e.x,0.,.018,f2.x)); fc=mix(vec3(.10,.09,.08),vec3(.50,.47,.40),step(.45,h11(bh*17.))); if(st==7) fc=vec3(.07,.10,.08); }
        else if(st==2){ fr=max(fr,max(bar(abs(e.x),.50,.03,f2.x),bar(e.y,1.45,.025,f2.y)*step(.50,abs(e.x)))); fc=vec3(.45,.46,.46); }
        else if(st==6){ vec2 mt=(e-lo)/vec2(.433,.46); fr=max(fr,max(pline(mt.x,.035,f2.x/.433),pline(mt.y,.035,f2.y/.46))); fc=vec3(.075,.095,.09); }
        else { fr=max(fr,max(bar(e.x,0.,.03,f2.x),st==4?bar(e.y,2.35,.03,f2.y):0.)); fc=vec3(.20,.20,.20); }
        fr=mix(fr,.16,far); vec2 tl=(h22(id2+bh*9.)-.5)*(.012+.02*step(3.,float(st)))*(1.-far); float wob=(nsl(g*vec2(.055,.04)+r,3.)-.5)*.03*near; vec3 n2=normalize(N+R3*(tl.x+wob)+vec3(0,1,0)*(tl.y+wob*.6)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,off?.20:.11);
        glass=mix(glass*mix(1.,.80,float(off)),ENV(R,mix(.14,.40,smoothstep(.03,.25,fw))),F)+uSunCol*pow(max(dot(R,uSun),0.),mix(900.,120.,far))*shg*mix(7.,1.2,far);
        glass=mix(glass,fc*(ambient(N,vP.y)*.8+uSunCol*max(dot(N,uSun),0.)*shg),fr);
        if((st==0||st==2||st==7)&&fract(r*13.7)<.17&&near>0.){ float ac=inside(q,vec2(-.33,lo.y-.02),vec2(.33,lo.y+.40),f2)*near; vec3 k=vec3(.42,.41,.37)*(.75+.25*smoothstep(.2,.5,abs(fract(q.y/.05)-.5)))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh); glass=mix(glass,k,ac); }      // a window air conditioner
      }
      float jam=clamp(open-pane,0.,1.),dress=0.; brick=st==0||st==2||st==6||st==7; stone=!brick; vec3 trim=mix(vec3(.50,.46,.38),vec3(.32,.20,.15),step(.6,h11(bh*7.)));
      if(st==2) alb=mix(alb,vec3(.50),.25);
      if(st==0||st==1||st==7||st==6){ float sill=inside(q,vec2(lo.x-.10,lo.y-.14),vec2(up.x+.10,lo.y),f2),lin=st==1?0.:inside(q,vec2(lo.x-.13,up.y),vec2(up.x+.13,up.y+.22),f2); dress=max(sill,lin); if(st==7) dress=max(dress,(inside(q,vec2(lo.x-.14,lo.y),vec2(up.x+.14,up.y),f2)-open)); if(st==1) trim=alb*1.08; if(st==6) trim=vec3(.34,.32,.29); dress=mix(dress,.07,far); }
      if(st==7||st==1){ float bd=pline((uv.y+.35)/(3.4*4.),.018,f2.y/13.6); dress=max(dress,bd); }
      if(st==3){ float rib=inside(vec2(abs(q.x),0.),vec2(1.12,-1.),vec2(1.7,1.),vec2(f2.x,.1)),sp=(1.-step(1.12,abs(q.x))); alb*=mix(mix(1.,.62,sp*(1.-far)),.85,far); N=normalize(N+R3*(.5*bar(q.x,-1.12,.05,f2.x)-.5*bar(q.x,1.12,.05,f2.x))*(1.-far)); dress=0.; }
      if(st==4){ float jt=max(pline(uv.x/3.2,.004,f2.x/3.2),pline(uv.y/3.4,.004,f2.y/3.4)); alb*=1.-.4*jt; }
      if(st==5){ float jt=max(pline(uv.x/1.6,.008,f2.x/1.6),max(bar(q.y,.86,.02,f2.y),bar(q.y,3.30,.02,f2.y))); alb*=1.-.55*mix(jt,.05,far); stone=false; rough=.35; metal=.15; }
      if(!off||st==4){ float str=ns(vec2(q.x*.9+r*3.,uv.y*.05)); alb*=1.-.20*smoothstep(.45,.75,str)*step(abs(q.x),w.x+.1)*smoothstep(lo.y,lo.y-.7,q.y)*step(q.y,lo.y)*(1.-far); }      // rain streaks under the sills
      alb=mix(alb,trim,dress); if(dress>.5) brick=stone=false,alb*=.8+.35*ns(uv*.23);
      if(jam>.01){ vec3 jn=g.x>up.x?-R3:g.x<lo.x?R3:g.y>up.y?vec3(0,-1,0):vec3(0,1,0); alb=mix(alb,(g.y<lo.y?trim:alb*.85),jam/max(1.-pane,.02)); N=normalize(mix(N,jn,jam)); brick=stone=false; }
    } else {                                       // curtain wall: mullions every 1.6 m, a spandrel band at every 3.9 m floor
      const vec3 TN[6]=vec3[6](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30)); vec3 tn=TN[clamp(st,0,5)]; const vec2 P=vec2(1.6,3.9); vec2 id2=floor(uv/P),q=uv-id2*P; float far=smoothstep(.40,1.0,max(f2.x/P.x,f2.y/P.y)),near=1.-smoothstep(.05,.14,fw),ofw=smoothstep(.35,.9,f2.y/P.y);
      float sp=mix(1.-above(.98,q.y,f2.y),.25,ofw),mu=max(pline(uv.x/P.x,.026,f2.x/P.x),max(bar(q.y,.98,.035,f2.y),bar(q.y,.03,.03,f2.y)+bar(q.y,3.9,.03,f2.y))); if(ofw>0.) mu=mix(mu,.08,ofw);
      float fh=h21(vec2(id2.y,floor(uv.x/64.)*7.7)),lv=max(log2(fw*3.4),0.),cs=exp2(floor(lv)); vec2 room=vec2(floor(id2.x/3.),id2.y),lc=floor(room/cs); float share=clamp(uOffice*mix(.15,1.7,fh),0.,.97),lit=mix(step(1.-share,h21(lc*2.13+4.1)),share,1.-1./(cs*mix(1.,2.,fract(lv)))),r=h21(room+bh*31.); vec3 b=mix(vec3(1.,.90,.72),vec3(.84,.96,1.),step(.5,fract(r*7.+bh)));
      vec3 in_=mix(vec3(.030,.034,.040)*day,b*uGain*.40*glint(),lit); if(near>0.&&hi){ vec3 rc=roomAt(vec3(uv.x-room.x*4.8,q.y,0.),d,vec3(4.8,3.25,9.),r,lit,1.); float bl=step(.45,fract(r*17.)),bd=bl*above(3.6-2.2*fract(r*41.),q.y,fw); in_=mix(in_,rc,near); in_=mix(in_,vec3(.55)*(ambient(N,vP.y)*.3+b*lit*uGain*.2),bd*near); }
      in_*=mix(vec3(.9),tn*3.2,.6); in_=mix(in_,tn*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)*.55,sp);
      vec2 tl=(h22(id2+bh*5.)-.5)*.016*(1.-far); vec2 pq=(q/P-.5)*vec2(1.,.6); vec3 n2=normalize(N+R3*(tl.x+pq.x*.010*(1.-far))+vec3(0,1,0)*(tl.y+pq.y*.010*(1.-far))),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,st==2?.42:st==3?.16:.30); vec3 rt=mix(vec3(1.),tn/max(max(tn.r,tn.g),tn.b),.45);
      glass=mix(in_,ENV(R,mix(.10,.35,smoothstep(.03,.25,fw)))*rt,F)+uSunCol*rt*pow(max(dot(R,uSun),0.),mix(1200.,160.,far))*sh*mix(9.,1.6,far); pane=1.-clamp(mu,0.,1.); alb=st==1?vec3(.17,.12,.07):st==3?vec3(.05):vec3(.36,.37,.38); metal=.5; rough=.4; open=1.;
    }
  }
  if(lid){ float g=texture(uNoise,vP.xz*.9).b,l=ns(vP.xz*.031); alb=mix(vec3(.17,.155,.14),vec3(.26,.245,.22),h21(floor(vP.xz/30.)))*(.6+.5*l)*(.8+.4*g); rough=.95; }      // the flat top of a box whose walls are one of these
  if(pane<.996&&brick){                            // running bond, sooty and uneven
    vec2 sz=vec2(.215,.075), b=uv/sz, fb=f2/sz; float rowf=floor(b.y); b.x+=.5*mod(rowf,2.); vec2 c=vec2(floor(b.x),rowf); float far=smoothstep(.25,.9,fb.y);
    float m=max(pline(b.y,.075,fb.y),pline(b.x,.028,fb.x)); float v=mix(h21(c),.5,far),v2=mix(h21(c+9.),.5,far);
    alb=desat(alb,.80); vec3 bc=alb*(.70+.52*v)*mix(vec3(1.06,.96,.92),vec3(.92,1.02,1.06),v2); bc*=mix(1.,.55,step(.95,v2)*(1.-far)); vec3 mort=mix(vec3(.21,.195,.18),alb,.25);
    alb=mix(bc,mort,m); float soot=ns(uv*vec2(.35,.035)), blot=ns(uv*.09); alb*=.80+.40*blot; alb*=mix(1.,.80,smoothstep(.48,.78,soot)); alb=mix(alb,alb*vec3(1.12,1.08,1.04)+.012,smoothstep(.62,.8,ns(uv*vec2(.22,.11)+.4))*.6);
    rough=.92; if(hi&&fb.y<.8) N=bump(N,v*.25*(1.-m)-m,.0032*(1.-far));
  } else if(pane<.996&&stone){                     // cut stone; param = block size
    vec2 bs=fac?vec2(1.6,.85):mix(vec2(.9,.45),vec2(2.4,1.0),par); vec2 b=uv/bs; b.x+=.5*mod(floor(b.y),2.); float fs=smoothstep(.4,1.2,fw/bs.y),j=max(pline(b.x,.007/bs.x,f2.x/bs.x),pline(b.y,.007/bs.y,f2.y/bs.y)); float g=texture(uNoise,uv*1.1).b,l=ns(uv*.13); alb*=(.74+.20*mix(h21(floor(b)),.5,fs))*(.72+.35*l+.18*g); alb*=1.-.45*j; alb*=mix(1.,.83,smoothstep(.5,.8,ns(uv*vec2(.5,.05)+.2))); rough=.85; if(hi) N=bump(N,g*.3*close-j,.003);
  } else if(id==4){                                // apartment glass with a room behind it, set in a modelled frame
    vec2 cid=floor(uv/vec2(3.1,3.3)),lq=vec2(uv.x-cid.x*3.1-1.55,uv.y-cid.y*3.3); float r=h21(cid*1.7+floor(vP.xz*.05)); vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); sh=shadowAt(vP,N); float share=mix(uHomes,uOffice*.6,step(.8,h21(floor(vP.xz*.02)))),far=smoothstep(.5,1.6,fw),lit=mix(step(1.-share,fract(r*7.13)),share,far);
    vec3 inn=windowCol(vec2(lq.x*1.05,lq.y),vec2(-.72,.9),vec2(.72,2.7),r,vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),N,V,sh,fw,lit,0.,far);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05*(1.-smoothstep(.05,.3,fw)); vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)),R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.14);
    vec3 c=inn*.90*(1.-F)+ENV(R,mix(.05,.4,smoothstep(.03,.25,fw)))*F; c=mix(c,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),ns(uv*vec2(.21,.33))*.025)+uSunCol*pow(max(dot(R,uSun),0.),900.)*sh*6.; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.25,0.,dl,sl); oC=vec4(fogged(c+dl*.04+sl*.5,vP),0.); return;
  }
#endif

#ifdef P_GROUND
  if(id==2||id==19){                               // asphalt, and paint worn into it
    vec2 p=vP.xz; float g=texture(uNoise,p*1.7).b, l=ns(p*.045), q=ns(p*.23+.4); vec4 w1=texture(uWear,p/12.); vec3 a; float ck=0.,seal=0.,oil=0.; bool block=abs(p.x)<88.&&abs(p.y)<6.&&vP.y<3.;
    if(block){                                     // the skate block keeps its own well-worn street
      vec4 w2=texture(uWear,mat2(.8,.6,-.6,.8)*p/17.+.37); a=vec3(.097,.095,.092)*(.72+.38*l+.24*q)*(.72+.56*g); a+=.05*smoothstep(.80,.95,g)*close;                     // aggregate showing through
      float ln=abs(abs(p.y)-2.); a*=1.+.10*smoothstep(.45,.15,abs(ln-.78)); a*=1.-.24*smoothstep(.55,.05,ln+(q-.5)*.5)*smoothstep(.25,.7,ns(vec2(p.x*.05,3.7))); a*=1.-.42*smoothstep(4.9,6.,abs(p.y)+(q-.5)*.8);      // wheel tracks, drip line, gutter grime
      vec2 cs=vec2(11.,5.2),pc=floor((p+vec2(3.,.8))/cs),pf=(fract((p+vec2(3.,.8))/cs)-.5)*cs; float hp=h21(pc); if(hp>.60){ vec2 hs=vec2(.6+4.*h21(pc+3.),.45+1.6*h21(pc+5.)); vec2 e=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e.x,e.y)+(q-.5)*.05; float in_=smoothstep(.012+fg,-.012,bd); a=mix(a,mix(vec3(.066,.066,.068),vec3(.150,.144,.135),step(.86,hp))*(.7+.35*l+.6*(g-.5)),in_*.9); seal=smoothstep(.034+fg,.02,abs(bd)); w1*=1.-in_; w2*=1.-in_*.8; }  // utility cuts
      float al=w1.b*smoothstep(.60,.72,ns(p*.052+.23)); ck=max(max(w1.r*smoothstep(.36,.50,l),w2.r*smoothstep(.56,.68,ns(p*.031+.6))),al); seal=max(seal,max(w1.g*smoothstep(.40,.46,ns(p*.027+.1)),smoothstep(.030+fg,.012,abs(p.y+.10*(ns(p*.05)-.5)-.42)))); a*=1.-.30*smoothstep(.62,.72,ns(p*.052+.23)); oil=max(smoothstep(.70,.82,ns(p*.13+.7)),w2.a);
    } else {                                       // the rest of the city: lanes worn along the grid, blocks resurfaced at different times, the odd trench
      bool isl=p.x>-478.&&p.x<1908.&&vP.y<2.; float ax=mod(p.x+528.,176.)-88.,sz=mod(p.y+38.,76.)-38.; bool av=isl&&abs(ax)<13.; float s=av?p.y:p.x,t=av?ax:sz,e=isl?(av?abs(ax)-8.:abs(sz)-6.):-9.; if(isl&&e>4.) t=p.x*.96-p.y*.19,s=p.y,e=-9.; vec2 blk=isl?floor(vec2((p.x+(av?528.:440.))/176.,(p.y+38.)/(av?152.:76.))):floor(p/90.); float age=h21(blk+(av?31.:0.)),big=ns(p*.0063+.2),mid=ns(p*.017+.7);
      a=mix(vec3(.040,.041,.044),vec3(.063,.062,.061),age*.7+.3*big)*(.82+.24*mid+.14*l+.10*q)*(.76+.48*g); a+=.028*smoothstep(.80,.95,g)*close*age;
      float ln=isl||vP.y>3.?(av?abs(fract(t/3.5+.5)-.5)*3.5:abs(abs(t)-1.8)):9.; a*=1.+.09*smoothstep(.50,.10,abs(ln-.78)); a*=1.-.20*smoothstep(.60,.05,ln+(q-.5)*.6)*smoothstep(.30,.75,ns(vec2(s*.031,floor(t/3.5+.5)*.13+.3)));      // polished wheel tracks, a darker drip line between them
      a*=1.-.38*smoothstep(-1.3,.1,e+(q-.5)*1.2)*step(e,3.);
      vec2 cs=vec2(37.,3.3),k=vec2(s+11.*h11(floor(t/cs.y)+3.),t)/cs,pc=floor(k),pf=(k-pc-.5)*cs; float hp=h21(pc+blk*3.); if(hp>.80&&isl){ vec2 hs=vec2(1.2+15.*h21(pc+3.)*h21(pc+4.),.30+1.0*h21(pc+5.)); vec2 e2=abs(pf-(h22(pc+8.)-.5)*(cs-hs*2.)*.9)-hs; float bd=max(e2.x,e2.y)+(q-.5)*.10+(l-.5)*.2,in_=smoothstep(.03+fg,-.03,bd),nw=h21(pc+9.); a=mix(a,mix(vec3(.052,.053,.056),vec3(.104,.102,.098),nw)*(.75+.35*l+.5*(g-.5)),in_*.75); seal=.6*smoothstep(.05+fg,.02,abs(bd))*(1.-smoothstep(.05,.3,fg)); w1*=1.-in_; }
      float m1=smoothstep(.54,.70,ns(p*.0137+.4))*age; ck=max(w1.r*m1,w1.b*smoothstep(.70,.78,ns(p*.0191+.23))*step(.4,age)*.8); seal=max(seal,w1.g*smoothstep(.55,.62,ns(p*.0113+.1))*.8); 
      if(isl&&h21(floor(p/7.)+3.)>.9875){ vec2 mc=fract(p/7.)*7.-3.5-2.*(h22(floor(p/7.))-.5),mk=abs(fract(mc/.075)-.5); float mr=length(mc),st=mix(smoothstep(.34,.24,max(mk.x,mk.y)),.4,smoothstep(.015,.05,fg)); a=mix(a,mix(vec3(.026,.025,.024),vec3(.085,.080,.074),mr>.345?smoothstep(.006+fg,.0,abs(mr-.352))*-.8+.8:st),smoothstep(.41+fg,.40,mr)); }      // cast iron covers: a waffle of studs in a ring
      vec2 r2=mat2(.8,.6,-.6,.8)*p; oil=max(smoothstep(.60,.74,ns(r2*.057+.7)*.55+ns(p*.0127+.2)*.45),texture(uWear,r2/23.+.2).a*smoothstep(.55,.70,ns(p*.0091+.5)))*.7;
    }
    a*=1.-.80*ck; a=mix(a,vec3(.020,.020,.022),seal*.88); a*=1.-.36*oil; rough=.94-.20*oil-.14*seal;
    if(id==19){ float w=smoothstep(.26,.50,texture(uNoise,p*.9+.3).r*.6+ns(p*.17)*.55); w*=1.-.85*ck; a=mix(a,desat(alb,.82)*(.55+.30*q+.16*g),mix(w*.90,.72,smoothstep(.05,.3,fg))); rough=.75; }
    alb=a; if(vP.y<3.&&p.y>-7.) wet=puddle(p); film=pools(p); if(hi&&fg<.05) N=bump(N,g*.55*close*(1.-seal)+l*.3,.0042*(1.-smoothstep(.01,.05,fg)));
  } else if(id==3){                                // sidewalk flags with joints, gum, stains and the odd hairline crack
    vec2 p=vP.xz; vec2 c=p/1.52; float j=max(pline(c.x,.0065,fp.x/1.52),pline(c.y,.0065,fp.y/1.52)),ff=smoothstep(.4,1.1,fg/1.52); vec2 ci=floor(c); float t=mix(h21(ci),.5,ff);
    float g=texture(uNoise,p*1.3).b,l=ns(p*.07),q=ns(p*.31); alb*=(.60+.20*t)*(.68+.36*l+.24*q)*(.84+.32*g)*mix(vec3(1.02,1.,.96),vec3(.96,1.,1.04),mix(h21(ci+2.),.5,ff));
    vec2 gc=p*2.3; vec2 gi=floor(gc); vec2 go=h22(gi); float gz=h21(gi+4.),gum=smoothstep(.30,.75,ns(p*.043+.6))*step(.74,gz)*smoothstep(.02+fg*2.,-.01,length((fract(gc)-.15-.7*go)*vec2(1.,.8+.5*go.x))-.045-.3*(gz-.74)); alb=mix(alb,vec3(.055),gum*.7);
    float ck=texture(uWear,p/9.+h22(ci)).r*step(.78,h21(ci+6.))*(1.-ff); alb*=1.-.7*ck; alb*=1.-.60*j; alb*=1.-.30*smoothstep(.58,.78,ns(p*.11+.3)); alb*=1.-.45*texture(uWear,p/10.).a;
    wet=puddle(p); film=pools(p)*vec3(1.,.55,1.); rough=.90; if(hi&&fg<.05) N=bump(N,g*.4*close-j,.0035*(1.-smoothstep(.01,.05,fg)));
  } else if(id==15){                               // hexagonal plaza pavers
    vec2 p=vP.xz/.32; const vec2 s=vec2(1.,1.7320508); vec4 hc=floor(vec4(p,p-vec2(.5,1.))/s.xyxy)+.5; vec4 h=vec4(p-hc.xy*s,p-(hc.zw+.5)*s); vec4 z=dot(h.xy,h.xy)<dot(h.zw,h.zw)?vec4(h.xy,hc.xy):vec4(h.zw,hc.zw+.5);
    vec2 a=abs(z.xy); float d=.5-max(dot(a,s*.5),a.x); float k=fg/.32; float j=mix(clamp((.034-d)/max(k,.02)+.5,0.,1.),.13,smoothstep(.12,.45,k)); float fd=1.-smoothstep(.2,.7,k),l=ns(vP.xz*.06),g=texture(uNoise,vP.xz*1.4).b,q=ns(vP.xz*.27+.1),t=mix(.5,h21(z.zw),fd);
    alb*=(.70+.30*t)*(.66+.42*l+.16*q)*(.84+.32*g)*mix(vec3(1.05,.98,.93),vec3(.95,1.,1.05),mix(.5,h21(z.zw+7.),fd)); alb*=1.-.52*j; alb*=1.-.35*smoothstep(.60,.78,ns(vP.xz*.10+.5)); alb*=1.-.4*texture(uWear,vP.xz/11.).a; wet=puddle(vP.xz); rough=.88; if(hi&&k<.5) N=bump(N,g*.35*close-j,.0045*fd);
    film=pools(vP.xz)*vec3(1.,.55,1.);
  }
#endif

#ifdef P_RICH
  if(id==5){                                       // shop glass with a dressed interior behind it
    float lit,sh=shadowAt(vP,N); vec3 inn=interior(N,V,uv,dist,fw,sh);
    float wob=(nsl(uv*vec2(.055,.04),3.)-.5)*.05; vec3 n2=normalize(N+vec3(wob,wob*.6,-wob)); vec3 R=reflect(-V,n2); float F=.05+.95*pow(1.-clamp(dot(N,V),0.,1.),5.); F=mix(F,1.,.10);
    vec3 e=ENV(R,.10); float s=pow(max(dot(R,uSun),0.),900.)*sh; float dirt=ns(uv*vec2(.21,.33))*.25+smoothstep(1.0,.55,uv.y)*.5; vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.2,0.,dl,sl);
    vec3 c=mix(inn*.90*(1.-F)+e*F,vec3(.30,.27,.22)*(ambient(N,vP.y)*.4+uSunCol*sh*.2),dirt*.10)+uSunCol*s*6.+sl*.6+dl*.05; oC=out_(c,0.); return;
  } else if(id==30){                               // video billboard: LED dots up close
    if(dot(vN.xyz,V)<0.){ oC=out_(vec3(.045,.047,.050)*(.7+.6*ns(vP.xz*.7+vP.y*1.3))*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*shadowAt(vP,N)),0.); return; }
    vec3 Px=dFdx(vP),Py=dFdy(vP); vec2 ux=dFdx(uv),uy=dFdy(uv); float det=ux.x*uy.y-uy.x*ux.y; det=abs(det)<1e-12?1e-12:det; float su=length(Px*uy.y-Py*ux.y),sv=length(Py*ux.x-Px*uy.x),a=clamp(su/max(sv,1e-9),.1,10.); a=exp2(floor(log2(a)*4.+.5)*.25); float W=su/abs(det);
    int ch=int(par*16.+.5)&15; vec2 cell=clamp(vec2(W,W/a)/.055,vec2(1.),vec2(4e3)),u=uv; float px=max(f2.x*cell.x,f2.y*cell.y),led=1.-smoothstep(.25,.6,px); u=mix(u,(floor(u*cell)+.5)/cell,led); vec3 c=pow(max(screenCol(ch,clamp(u,0.,1.),a,h21(floor(vP.xz*.1))),0.),vec3(1.6)); vec2 e=fract(uv*cell)-.5; c*=mix(1.,smoothstep(.55,.25,length(e))*1.9,led*.85);
    vec3 R=reflect(-V,N); float sh=shadowAt(vP,N); c=c*max(em,1.2*uGain)*mix(.34,.52,uNight)+vec3(.008)*(ambient(N,vP.y)+uSunCol*max(dot(N,uSun),0.)*sh)+ENV(R,.5)*.012; oC=out_(c,0.); return;
  } else if(id==10){                               // fountain water over a tiled floor
    vec2 p=vP.xz,c0=p-uPud[0].xy; float r=length(c0),sh=shadowAt(vP,vec3(0,1,0)); bool pool=par<.5; vec2 g=waves(p,9.)*.016; float turb=0.;
    if(pool){ float a=atan(c0.y,c0.x),sg=PI*.2,ai=(a-sg*floor(a/sg+.5)); vec2 dv=vec2(r*cos(ai)-1.8,r*sin(ai)); float rr=length(dv); vec2 er=c0/max(r,.01),et=vec2(-er.y,er.x); vec2 dd=(er*dv.x+et*dv.y)/(rr+.02);          // rings where the ten rim jets and the overflow land
      g+=dd*sin(rr*34.-uTime*11.)*exp(-rr*1.9)*.13; float r2=r-1.42; g+=er*sign(r2)*sin(abs(r2)*30.-uTime*9.)*exp(-abs(r2)*2.4)*.10; turb=smoothstep(.34,.05,rr)+smoothstep(.22,.02,abs(r2)); g+=dropRings(p,.55,1.6)*.10*smoothstep(3.2,1.8,r); }
    else { g+=c0/max(r,.01)*sin(r*26.-uTime*8.)*.09*exp(-r*.8); turb=smoothstep(.36,.10,r); }
    g*=1.-.75*smoothstep(.012,.09,fg); g+=(vec2(nsl(p*1.3+uTime*.11,1.),nsl(p*1.3-uTime*.13+.4,1.))-.5)*turb*.35; N=normalize(vec3(-g.x,1.,-g.y));
    vec3 R=reflect(-V,N); R.y=abs(R.y); float nv=max(dot(N,V),0.),F=.02+.98*pow(1.-nv,5.); bool mir=hi&&pool&&abs(vP.y-uPlane)<.12; vec3 rf=mir?mirror(g*vec2(.55,.35)):ENV(R,.05);
    float dep=pool?.30:.12; vec3 T=refract(-V,N,.75); vec2 b=p+T.xz/max(-T.y,.2)*dep; vec2 bw=b-uPud[0].xy; float bf=fg*1.3/.22; float tl=max(pline(b.x/.22,.035,bf),pline(b.y/.22,.035,bf)); float tv=h21(floor(b/.22));
    vec3 bed=mix(vec3(.20,.33,.34),vec3(.26,.40,.39),mix(tv,.5,smoothstep(.3,1.,bf)))*(1.-.35*tl); if(!pool) bed=vec3(.24,.29,.27); bed*=.72+.4*ns(b*.3);
    vec2 cu=b*2.1+vec2(uTime*.10,-uTime*.07); float c1=1.-abs(nsl(cu*.13,2.)*2.-1.),c2=1.-abs(nsl(cu*.17+.3-uTime*.013,2.)*2.-1.); float cau=pow(clamp(c1*c2*1.12,0.,1.),7.)*2.6;
    vec3 deep=bed*(vec3(.16,.21,.27)*uPal[16].w+uSunCol*sh*.52*(.62+cau))*mix(vec3(1.),vec3(.66,.90,.92),clamp(dep*2.4/max(nv,.3),0.,1.)); vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,.12,0.,dl,sl); deep+=bed*dl; vec3 H=normalize(V+uSun); float s=pow(max(dot(N,H),0.),700.)*sh;
    float foam=turb*smoothstep(.42,.70,nsl(p*1.1+vec2(uTime*.23,-uTime*.19),.5)); vec3 c=deep*(1.-F)+rf*F+uSunCol*s*8.+sl; c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+uSunCol*sh*.42),foam*.72); oC=out_(c,0.); return;
  } else if(id==27){                               // big water: wind waves, a sun path, foam along the shore; colour = its body, param = how rough
    vec2 p=vP.xz; float amp=.35+1.1*par+.25*uRain,sh=shadowAt(vP,vec3(0,1,0)); vec4 wv=river(p,amp); float shore=min(min(abs(p.x+478.),abs(p.x+1270.)),abs(p.x-1908.)); if(min(shore,0.)<0.) shore=0.; vec2 g=wv.xy; if(uRain>.05&&fg<.12) g+=dropRings(p,.9,1.1)*.10*uRain;
    N=normalize(vec3(-g.x,1.,-g.y)); float nv=max(dot(N,V),.001),flat_=max(V.y,.001),F=.02+.98*pow(1.-max(nv,.06),5.); F*=1./(1.+wv.z*9.); vec3 R=reflect(-V,N); R.y=abs(R.y)+.02+wv.z*.6; R=normalize(R);
    vec3 body=alb*(uPal[8].rgb*.42+uSunCol*sh*.16*max(uSun.y,0.))*mix(.75,1.35,wv.w); vec3 c=body*(1.-F)+ENV(R,clamp(.12+wv.z*2.,0.,.6))*F;
    vec3 H=normalize(V+uSun); float a2=clamp(.0009+wv.z*1.1,.0009,.25); float ch=max(dot(N,H),1e-3),tn=(1.-ch*ch)/(ch*ch),D=exp(-tn/a2)/(PI*a2*ch*ch*ch*ch); c+=uSunCol*sh*min(D*.06,14.)*(.02+.98*pow(1.-max(dot(V,H),0.),5.))*max(uSun.y*2.,.12)/max(nv,.08);      // slopes inside the pixel widen the highlight, so the glitter path never sparkles
    float fn=nsl(p*.11+uTime*vec2(.011,-.007),0.)*.6+nsl(p*.031-uTime*vec2(.004,.006),0.)*.4,lace=1.-5.*abs(nsl(p*.19+(fn-.5)*.35+uTime*vec2(.004,-.003),0.)-.5),edge=smoothstep(7.,.2,shore+(fn-.5)*7.+sin(uTime*.6+p.y*.07)*.8),fo=edge*mix(smoothstep(.35,.95,lace),.8,smoothstep(.9,.1,shore+sin(uTime*.9+p.y*.21)*.4))*smoothstep(.02,.35,lace+edge*.5); fo=max(fo,smoothstep(.70,.80,wv.w+.12*(fn-.5))*.5*par*(1.-smoothstep(.2,1.2,fg))); c=mix(c,vec3(.62,.66,.68)*(uPal[8].rgb*.55+uSunCol*sh*.35),fo*.75);
    vec3 dl=vec3(0.),sl=dl; lamps(vP,N,V,clamp(.12+wv.z*2.,0.,.7),0.,dl,sl); c+=sl*.5+dl*alb*.3; oC=out_(c,F*(1.-fo)*(1.-hazeAmt(vP))*step(.5,float(hi))); return;
  } else if(id==25){                               // grass: clumps, blades close by, worn paths and fallen leaves
    vec2 p=vP.xz; float l=ns(p*.021),q=ns(p*.13+.3),g=texture(uNoise,p*1.9).b,b=ns(p*vec2(2.7,2.1)); float bl=1.-smoothstep(.006,.03,fg); alb=desat(alb,.50)*vec3(1.04,1.,.90)*(.50+.36*l+.26*q)*(.72+.56*g)*mix(vec3(.94,1.,.88),vec3(1.20,1.02,.78),smoothstep(.30,.72,ns(p*.037+.6))); alb*=mix(1.,.62+.75*b,bl); float dry=smoothstep(.62,.80,ns(p*.05+.13)+.18*(q-.5)); alb=mix(alb,vec3(.170,.135,.085)*(.7+.6*q),dry*.60);
    vec2 lp=p*3.1,li=floor(lp),lo=h22(li+5.),lv=(fract(lp)-.25-.5*lo)*mat2(cos(lo.x*6.),sin(lo.x*6.),-sin(lo.x*6.),cos(lo.x*6.)); float lf=step(.72,h21(li+1.)+.30*(ns(p*.06)-.5))*smoothstep(.17+fg*3.,.14,length(lv*vec2(1.,1.8)))*(1.-smoothstep(.05,.2,fg)); alb=mix(alb,mix(vec3(.36,.20,.03),vec3(.30,.09,.02),h21(li+9.)),lf*.9); rough=.92; wrap=.25; if(hi) N=bump(N,(b+g)*bl*.5+q*.5,.02*bl+.004); alb*=mix(1.,mix(.72,.88,uNight),uWet)*(1.+.8*uNight);
  } else if(id==26){                               // rock: weathered beds that tilt a little, broken by joints, with stains running down and lichen on the ledges
    vec3 an=pow(abs(N),vec3(6.)); an/=an.x+an.y+an.z; vec2 h=vec2(ns(vP.xz*.013),ns(vP.zy*.017+.4))-.5; float bed=vP.y+dot(vP.xz,vec2(.07,-.05))+h.x*3.5+h.y*1.5,along=vP.x*.75-vP.z*.66,b1=floor(bed/1.35+.35*h.y),s1=h11(b1*1.7+3.),fy=fract(bed/1.35+.35*h.y);
    float g=an.x*texture(uNoise,vP.zy*.75).b+an.y*texture(uNoise,vP.xz*.75).b+an.z*texture(uNoise,vP.xy*.75).b,m=an.x*ns(vP.zy*vec2(.11,.17))+an.y*ns(vP.xz*.12)+an.z*ns(vP.xy*vec2(.11,.17)),f=an.x*ns(vP.zy*vec2(.62,.85)+.3)+an.y*ns(vP.xz*.66+.3)+an.z*ns(vP.xy*vec2(.62,.85)+.3); float wd=2.2+3.*h11(b1+9.),jx=along/wd+s1*7.+(m-.5)*.5,jt=smoothstep(.030+fg*.3,.0,abs(fract(jx)-.5)*step(.35,h21(vec2(floor(jx+.5),b1)))+.0)*(1.-an.y),lb=smoothstep(.10,.0,min(fy,1.-fy)*1.35)*(1.-an.y),blk=h21(vec2(floor(jx+.5),b1+5.));
    alb=desat(alb,.75)*(.62+.42*m+.34*f)*(.78+.44*g)*mix(.86,1.12,blk*.7+.3*s1)*mix(vec3(1.04,.99,.94),vec3(.96,1.,1.04),s1); alb*=1.-.50*jt; alb*=1.-.22*lb; float run=ns(vec2(along*.42,vP.y*.021)); alb*=mix(1.,.66,smoothstep(.52,.78,run)*(1.-an.y)); alb=mix(alb,vec3(.17,.17,.115)*(.6+.8*g),smoothstep(.50,.74,f*.45+m*.35+.32*(N.y-.25))*.55); alb=mix(alb,vec3(.16,.135,.095)*(.6+.8*f),smoothstep(.70,.95,N.y)*.55); alb*=mix(1.,.6,uWet); rough=mix(.90,.45,uWet*.8);
    if(hi) N=bump(N,(m*1.3+f*.9+g*.25+blk*.5)*(1.-smoothstep(.12,.9,fg))-jt*.5-lb*.45,.085*(1.-smoothstep(.15,1.2,fg)));
  }
#endif

#ifdef P_CUT
  if(id==6){                                       // printed signage
    vec4 t=texture(uAtlas,vec3(fract(uv.x),uv.y,floor(uv.x))); alpha=t.a; if(alpha<.35) discard; alb=desat(t.rgb,.90)*vC.rgb*.90; emi=alb*em; alb*=.80+.3*ns(vP.xz*.4+vP.y*.3); if(par>.5) alpha=1.; if(rough<.68&&dot(vN.xyz,V)<0.){ alb=vec3(.115,.118,.122)*(.7+.6*ns(vP.xz*.9+vP.y*1.7)); emi=vec3(0.); } rough=.55;      // from behind: plain sheet metal; cloth (rough) shows through
  } else if(id==12){                               // foliage: cards cut out by a picture of twigs, lit as one soft crown
    vec2 dx=dFdx(uv),dy=dFdy(uv); float lay=leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7)); vec4 t=textureGrad(uLeaf,vec3(leafUV(uv,par),lay),dx,dy); alpha=clamp((t.a-.5)/max(fwidth(t.a),.02)+.5,0.,1.); if(alpha<.02) discard;
    float sh=t.r*1.35+.10,hue=t.g-.5; alb=desat(alb,.86)*mix(vec3(1.),vec3(1.22,.96,.62),hue)*sh*(.60+.62*t.b); N=normalize(vN.xyz+vec3(0,.25,0)+V*.6*max(1.-length(vN.xyz),0.)); wrap=.45; rough=.72; spec=.03; alb*=mix(1.,.8,uWet);
    float back=max(dot(-N,uSun),0.)*.55+pow(max(dot(-V,uSun),0.),4.)*.8; if(uSunCol.g>.002) emi+=alb*vec3(1.05,1.,.55)*uSunCol*back*shadowAt(vP+uSun*.35,uSun)*.62;      // the sun shining through
  } else {                                         // chain link
    vec2 g=vec2(uv.x+uv.y,uv.x-uv.y)/.085; vec2 f=abs(fract(g)-.5); float d=.5-max(f.x,f.y); float k=fw/.085; alpha=mix(1.-smoothstep(.10,.10+k*1.4,d),.36,smoothstep(.5,1.4,k)); if(alpha<.06) discard; metal=.7; rough=.45;
  }
#endif
#ifdef P_PANE
  { vec3 R=reflect(-V,N); float F=.06+.94*pow(1.-clamp(dot(N,V),0.,1.),5.); vec3 c=mix(alb*.25*uPal[16].w,ENV(R,.05),F),dl=vec3(0.),sl=dl; lamps(vP,N,V,.15,0.,dl,sl); c+=uSunCol*pow(max(dot(R,uSun),0.),700.)*5.*shadowAt(vP,N)+sl*.6; oC=out_(c,clamp(F+.16+par,0.,1.)); return; }      // clear panes, blended
#endif

#ifdef P_BASE
  if(id==7){                                // metal; param = bare metal amount
    metal=par; float s=ns(uv*vec2(.7,3.)); rough=clamp(rough*(.75+.5*s),.05,1.); alb*=.82+.3*s; float rust=smoothstep(.60,.86,ns(uv*vec2(.37,.21)+vP.zx*.043)*.65+ns(uv*vec2(1.9,.55))*.45)*(1.-par); alb=mix(desat(alb,.82)*mix(.92,1.,par),vec3(.16,.075,.035),rust*.40); clear=(1.-par)*.35*(1.-rust);
  } else if(id==8||id==9){                         // planks / skate-lite plywood
    if(id==8&&par>.5){ float br=ns(uv*vec2(1.7,.30)); alb*=.45+1.0*br; rough=.95; if(hi) N=bump(N,br*close,.010); }      // bark: furrows running up the trunk
    else { float w=id==8?.14:1.22; float k=floor(uv.y/w); float f=fract(uv.y/w); vec2 q=vec2(uv.x*.35+h11(k)*7.,uv.y*(id==8?3.5:1.2)); float gr=ns(q)*.7+ns(q*vec2(3.,4.))*.3;
    alb=desat(alb,.86)*(.62+.55*gr)*(id==8?.82+.3*h11(k+2.):1.); float j=pline(uv.y/w,.004/w,f2.y/w); alb*=1.-.65*j; rough=id==8?.75:.55; if(hi) N=bump(N,gr*close-j,.0016);
    if(id==9){ float sc=smoothstep(.56,.72,texture(uNoise,uv*vec2(.12,1.9)).r); alb=mix(alb,alb*.58,sc*.5); alb*=1.-.35*smoothstep(.55,.8,ns(uv*.17+.2)); } }
  } else if(id==11){ float w=ns(uv*2.3); alb=desat(alb,.94)*(.88+.10*w+.08*ns(uv*7.1)); wrap=.30; rough=.95; spec=.03;           // cloth
  } else if(id==16){ emi=alb*(em+1.5*uGain);             // neon, lamps
  } else if(id==17){                               // car paint under clear coat. Some colours carry flakes, all carry dust near the sills and streaks where the rain ran down
    vec3 b=vB; float sat_=max(alb.r,max(alb.g,alb.b)),fl=(vId>>24&1)!=0?step(sat_,.62):0.; clear=1.; rough=max(rough,.42); alb=desat(alb,.94)*(.80+.08*ns(vP.xz*.5));
    float dust=smoothstep(.85,.22,b.y)*(.45+.55*ns(b.xy*vec2(.7,1.3)+b.z)),run=smoothstep(.50,.95,ns(vec2(b.x*2.1+b.z*1.7,b.y*.16+.3)))*smoothstep(.55,.25,abs(N.y)); dust=max(dust,run*.30)*mix(.45,1.,smoothstep(.02,.22,lum(alb))); alb=mix(alb,vec3(.13,.115,.10),dust*.42); clear=1.-dust*.62;
    if(hi&&fl>0.){ alb*=mix(.74,1.22,pow(clamp(dot(N,V),0.,1.),1.4)); metal=.38; rough=.38; float c0=smoothstep(.0035,.0012,length(fwidth(b))); if(c0>0.) alb*=1.+c0*(1.1*step(.955,h21(floor(b.xy*620.)+floor(b.z*620.)*7.))-.05); }
    if((vId>>25&1)!=0){                      // bent: the folds again, sharp to the pixel, scuffs where something rubbed, and a little bare metal where a fold is sharp enough to crack the paint
      vec4 f=folds(b); vec3 k=max(vK-.015,0.); float bent=smoothstep(.01,.06,vN.w),dm=min(k.x+k.y+k.z,1.); if(hi) N=bump(N,crease(f,k)*bent,.8);
      float n=ns(b.xy*.42+b.z*.31),m=ns(b.zy*1.3+b.x*.9),near=smoothstep(.10,.42,vN.w),rub=near*smoothstep(.55,.72,n*.5+m*.5+dm*.10),lines=ns(vec2(b.x*.55+b.z*.5,b.y*4.6)); rub*=smoothstep(.40,.64,lines)*.9+.1;
      vec4 e4=smoothstep(vec4(.80),vec4(.985),abs(f))*vec4(k.x+k.z*.5,k.x+k.z*.5,k.x*.6,k.y); float crack=max(max(e4.x,e4.y),max(e4.z,e4.w)); crack=smoothstep(.16,.46,crack*(.35+1.3*m)*smoothstep(.42,.60,n+dm*.12));
      vec3 mark=mix(vec3(.115,.11,.105),vec3(.05,.047,.044),smoothstep(.03,.30,lum(alb))); alb=mix(alb*mix(1.,.80,smoothstep(.05,.7,dm)),mark,rub*.62); alb=mix(alb,vec3(.20,.195,.19),crack*.75); metal=max(metal,crack*.55); clear*=1.-.80*max(rub,crack); rough=mix(rough,mix(.66,.42,crack),max(rub,crack)); }
  } else if(id==18){ wrap=.25; rough=.6; alb=desat(alb,1.12)*.86;            // skin
  } else if(id==20){ float g=texture(uNoise,uv*.9).b,l=ns(uv*.07); alb*=(.6+.6*l)*(.8+.4*g); rough=.95;
  } else if(id==21){ float f=fract(uv.y/.09),k=smoothstep(.045,.012,f2.y); f=sqrt(max(4.*f*(1.-f),0.)); alb*=mix(.92,.52+.48*f,k); if(hi) N=bump(N,f*k,.004); metal=.35; rough=.5;
  } else if(id==23){ rough=.9; alb*=.8+.4*texture(uNoise,uv*2.).b;
  } else if(id==24){ float g=texture(uNoise,uv*9.).b; alb*=.6+.9*g; rough=.95; }
#endif

  // ---- lighting
  float damp=max(min(wet.x,1.),film.x), mw=0.;
  if(damp>0.){ alb*=mix(1.,.46,damp); alb=desat(alb,1.+.25*damp); rough=mix(rough,mix(.38,.27,film.x),damp*.85); spec=mix(spec,.05,damp); N=normalize(mix(N,vec3(0.,1.,0.),damp*.6+.35*film.y)); }
#if defined(P_BASE)||defined(P_WALL)
  if(uWet>0.){ float k=uWet*smoothstep(.1,.7,Ng.y+.12); alb*=1.-.35*k; rough=mix(rough,min(rough,.42),k); }
#endif
  float ndl=dot(N,uSun),sn=ndl>-wrap&&uSunCol.g>.002?shadowAt(vP,Ng):0.,dif=max((ndl+wrap)/(1.+wrap),0.)*sn; vec3 ld=uPal[17].rgb*(lampGlow(vP)*(.6+.4*N.y)),ls=vec3(0.); lamps(vP,N,V,rough,wrap,ld,ls); vec3 amb=ambient(N,vP.y);
  vec3 F0=mix(vec3(spec),alb,metal); vec3 dcol=alb*(1.-metal);
  vec3 H=normalize(V+uSun); float a=max(rough*rough,.012),nh=max(dot(N,H),0.),vh=clamp(dot(V,H),0.,1.),nv=clamp(dot(N,V),.03,1.); float dd=nh*nh*(a*a-1.)+1.; float D=a*a/(PI*dd*dd); float k=(rough+1.)*(rough+1.)/8.; float nl=max(ndl,0.); float G=1./((nv*(1.-k)+k)*(nl*(1.-k)+k)); vec3 F=F0+(1.-F0)*pow(1.-vh,5.);
  vec3 c=dcol*(uSunCol*dif+amb+ld)+uSunCol*F*min(D*G*.25,16.)*nl*sn+ls*mix(vec3(1.),alb*14.,metal);
  vec3 R=reflect(-V,N); vec3 Fe=F0+(max(vec3(1.-rough),F0)-F0)*pow(1.-nv,5.);
#ifdef P_GROUND
  if(film.x>0.&&Ng.y>.6){ mw=(.04+.96*pow(1.-clamp(dot(normalize(mix(N,vec3(0,1,0),film.y)),V),0.,1.),mix(3.6,5.,film.y)))*mix(film.x*.95,1.,film.y)*(1.-wet.y); c*=1.-.35*film.y*film.z; } else if(hi&&uNight>.01&&Ng.y>.6) mw=uNight*(id==2||id==19?.62:.20)*pow(1.-max(V.y,0.),3.)*(1.-wet.y)*(.55+.9*ns(vP.xz*.05));      // the reflection itself is added by the screen-space pass
  if(!hi||mw==0.||film.x<=0.)
#endif
  if(rough<.86||metal>.3) c+=ENV(R,rough)*Fe*mix(.55,1.,metal)*(1.-rough*.55);
#ifdef P_BASE
  if(clear>0.){ float Fc=.04+.96*pow(1.-nv,5.); vec3 dl=vec3(0.),sl=dl; if(uGridP.w>.5) lamps(vP,N,V,.12,0.,dl,sl); c=mix(c,ENV(R,id==17?.21:mix(.05,.20,uNight)),Fc*clear); c+=(uSunCol*pow(max(dot(R,uSun),0.),420.)*5.*sn+sl)*clear; }
  if(id==18) c+=vec3(.5,.13,.06)*dcol*uSunCol*smoothstep(-.35,.15,ndl)*smoothstep(.45,.05,ndl)*sn*.5;
  if((id==18||id==11)&&uNight>.01) c+=dcol*vec3(.70,.82,1.)*uNight*(.055+.24*pow(1.-nv,2.5)*max(.35+N.y,0.))*smoothstep(16.,6.,distance(vP,uCam));      // people close by never sink into the dark altogether
#endif
  if(uRainP.x>0.){ float L=distance(vP,uCam); c+=dcol*vec3(1.,.93,.82)*uRainP.x*max(dot(N,V),0.)/(1.+.07*L*L); }      // the lamp on the video camera, in replays of tricks after dark
#ifdef P_GROUND
  if(wet.y>.004&&Ng.y>.6){                         // the block's puddles: a clean mirror of the scene, disturbed by drops and wheels
    vec2 p=vP.xz; vec2 g=waves(p,13.)*.0022; vec2 jp=p-uPud[1].xy+vec2(.5,.75); float jet=uNPud>1?smoothstep(2.2,.2,length(jp)):0.; if(jet>.01) g+=dropRings(p,.34,1.9)*.085*jet+waves(p*1.7,16.)*.012*jet; g+=dropRings(p,1.7,.35)*.012; if(uRain>.02) g+=dropRings(p,.5,1.6)*.05*uRain; g+=wakeRings(p)*.075; g*=1.-.8*smoothstep(.01,.08,fg);
    vec3 wn=normalize(vec3(-g.x,1.,-g.y)); float Fw=.05+.95*pow(1.-clamp(dot(wn,V),0.,1.),3.4); bool mir=hi&&abs(vP.y-uPlane)<.2;
    vec3 rf=mir?mirror(g*vec2(.75,.55)):ENV(reflect(-V,wn),.05); float s=pow(max(dot(wn,H),0.),900.)*sn; c=mix(c,c*mix(.85,.50,wet.z)*(1.-Fw)+rf*Fw+uSunCol*s*6.,wet.y);
    if(jet>.3){ float fo=smoothstep(.45,1.,jet)*smoothstep(.40,.86,nsl(p*.9+vec2(-uTime*.05,uTime*.21),.5)*.6+nsl(p*2.3-vec2(uTime*.11,uTime*.33),0.)*.4); c=mix(c,vec3(.80,.84,.86)*(uPal[8].rgb*.52+ld*.28+uSunCol*sn*.42),fo*.75*wet.y); }      // churned white where the hydrant lands
  }
#endif
#ifdef P_WALL
  c=mix(c,glass+ls*.5,pane);
#endif
  c+=emi;
#ifdef P_CUT
  oC=out_(c,alpha);
#else
  oC=out_(c,mw*(1.-hazeAmt(vP)));
#endif
}
)GLSL";
// ---- helper, particle and post shaders ----

static const char *FS_DEPTH = R"GLSL(
in vec3 vP; in vec2 vUV; flat in int vId;
uniform sampler2DArray uAtlas;
void main(){ int id=vId&255; if(id==13){ vec2 g=vec2(vUV.x+vUV.y,vUV.x-vUV.y)/.085; vec2 f=abs(fract(g)-.5); if(.5-max(f.x,f.y)>.13) discard; }
  if(id==12){ float par=float((vId>>8)&255)/255.; vec2 dx=dFdx(vUV),dy=dFdy(vUV); if(textureGrad(uLeaf,vec3(leafUV(vUV,par),leafLayer(par,length(dFdx(vP))/max(length(dx),1e-7))),dx,dy).a<.5) discard; }
  if(id==6&&texture(uAtlas,vec3(fract(vUV.x),vUV.y,floor(vUV.x))).a<.4) discard; }
)GLSL";

static const char *VS_FULL = R"GLSL(
out vec2 q; void main(){ q=vec2((gl_VertexID<<1)&2,gl_VertexID&2); gl_Position=vec4(q*2.-1.,.99999,1.); }
)GLSL";

static const char *FS_SKY = R"GLSL(
in vec2 q; out vec4 o; uniform mat4 uIVP;
float dens(vec2 p){ vec2 w=vec2(texture(uNoise,p*.7+.31).g,texture(uNoise,p*.7+.77).g)-.5; return texture(uNoise,p+w*.05).r*.72+texture(uNoise,p*3.1+w*.12+.4).r*.28; }
void main(){ vec4 f=uIVP*vec4(q*2.-1.,1.,1.); vec3 d=normalize(f.xyz/f.w-uCam); vec3 c=skyCol(d); float s=dot(d,uSky.xyz),mu=max(s,0.),ms=max(dot(d,uMoon.xyz),0.);
  if(uSky.w>.01&&d.y>0.){ vec3 a=abs(d); vec3 k=a.x>a.y&&a.x>a.z?vec3(d.yz/a.x,sign(d.x)):a.y>a.z?vec3(d.xz/a.y,sign(d.y)*2.):vec3(d.xy/a.z,sign(d.z)*3.); vec2 g=k.xy*95.,gi=floor(g); vec2 h=h22(gi+k.z*37.); float m=h21(gi+k.z*11.); float r=length(fract(g)-.2-.6*h),w=max((fwidth(g.x)+fwidth(g.y))*.55,.03); if(w<.8) c+=vec3(.85,.92,1.)*uSky.w*step(.95,m)*pow((m-.95)*20.,3.)*smoothstep(w,0.,r)*.30*smoothstep(.06,.55,d.y)*(.75+.25*sin(uTime*(2.+m*5.)+m*90.)); }      // stars, few of them over a lit city
  if(uMoon.w>.001){ float md=smoothstep(.99990,.99994,ms); vec3 mx=normalize(cross(uMoon.xyz,vec3(0,1,0))),my=cross(mx,uMoon.xyz); vec2 mp=vec2(dot(d,mx),dot(d,my))*70.; float mr=.72+.5*(nsl(mp*.11+.2,1.)-.5)-.35*smoothstep(.5,.62,nsl(mp*.05+.6,1.)); c+=uMoon.w*(vec3(1.,.96,.88)*md*mr*1.6+vec3(.20,.24,.34)*(pow(ms,900.)*.30+pow(ms,60.)*.05)); }
  if(d.y>.004){ vec2 p=d.xz/(d.y+.11); vec2 e=normalize(uSky.xz+1e-5);
    float ci=texture(uNoise,vec2(dot(p,vec2(.8,.6))*.012,dot(p,vec2(-.6,.8))*.060)+uTime*.0002).r; c=mix(c,uPal[12].rgb*.74+uPal[14].rgb*.53*mu*mu,smoothstep(.52,.80,ci)*.34*smoothstep(.05,.3,d.y));                          // high streaks
    vec2 u=p*.046+vec2(uTime*.0006,.17); float n=dens(u)+uCloud*.32,n2=dens(u+e*.011)+uCloud*.32; float cl=smoothstep(.515,.625,n)*smoothstep(.015,.13,d.y); float lit=clamp(.5+(n-n2)*5.5,0.,1.)*mix(1.,.62,smoothstep(.60,.80,n))*(1.-.55*uCloud);       // fair-weather heaps, lit from the sun side
    vec3 cc=mix(uPal[13].rgb,uPal[12].rgb,lit)+uPal[14].rgb*pow(mu,6.)*(1.-.6*cl)*(1.-uCloud)+uMoon.w*vec3(.10,.12,.17)*pow(ms,24.)*(1.-cl*.7); c=mix(c,mix(cc,hazeCol(d),smoothstep(.22,.03,d.y)*.7),cl*.90); }
  c+=uPal[15].rgb*smoothstep(.99955,.99985,s)*(1.-uCloud); if(d.y<0.) c=mix(c,hazeCol(d),smoothstep(0.,-.03,d.y)); o=vec4(mix(c,hazeCol(d),uFog.w*exp(-max(d.y,0.)*5.)),0.); }
)GLSL";

static const char *VS_PART = R"GLSL(
layout(location=0) in vec4 aPS; layout(location=1) in vec4 aCol; layout(location=2) in vec2 aQ; layout(location=3) in vec2 aK;
uniform mat4 uVP; out vec4 vC; out vec2 vQ; flat out vec2 vK; flat out float vS; out vec3 vP; out vec3 vL;
void main(){ vC=aCol; vQ=aQ; vK=aK; vS=aPS.w; vP=aPS.xyz; vL=vec3(0.); if(aK.x<7.5){ vL=uPal[17].rgb*lampGlow(vP); vec3 sp=vec3(0.); lamps(vP,vec3(0.,1.,0.),vec3(0.,1.,0.),1.,3.,vL,sp); vL/=max(1.,max(vL.r,vL.g)); } gl_Position=uVP*vec4(aPS.xyz,1.); }
)GLSL";
// kinds: 0 water drop, 1 vapour or dust, 2 spark, 3 leaf, 4 water jet (q.y = seconds in flight), 5 falling water sheet, 6 flame, 7 mark on the ground, 8
// contact shadow, 9 crumbs of glass and trim
static const char *FS_PART = R"GLSL(
in vec4 vC; in vec2 vQ; flat in vec2 vK; flat in float vS; in vec3 vP; in vec3 vL; out vec4 o; uniform sampler2DArrayShadow uShadow;
void main(){ float r=length(vQ),a,k=vK.x,sd=vK.y; vec3 c=vC.rgb;
  if(k>7.5&&k<8.5){ float R=min(min(vS,sd),.35); vec2 e=abs(vQ)-vec2(vS,sd)+R; float d=length(max(e,0.))+min(max(e.x,e.y),0.)-R; a=(1.-smoothstep(-c.r*.25,c.r,d))*vC.a*(1.-hazeAmt(vP)); if(a<.004) discard; o=vec4(0.,0.,0.,a); return; }      // 8 contact shadow: a soft box, vQ in metres from its middle, vS and sd its half sizes, c.r the width of the rim
  if(k>1.5&&k<2.5){ a=exp(-vQ.y*vQ.y*4.)*smoothstep(1.,.3,abs(vQ.x))*vC.a; o=vec4(c*10.*a*mix(uGain,1.,.4),0.); return; }
  if(k>5.5&&k<6.5){ vec2 u=vQ*vec2(.17,.13)+vec2(sd*.37,sd*.71-uTime*.42); float n=nsl(u,0.)*.62+nsl(u*2.7+vec2(0.,-uTime*.5),0.)*.38,e=(1.-r)*1.25+(n-.5)*1.5-max(vQ.y,0.)*.25; a=smoothstep(.02,.75,e)*smoothstep(1.,.75,r); vec3 h=mix(vec3(.85,.10,.01),vec3(1.,.42,.06),smoothstep(.0,.45,a)); h=mix(h,vec3(1.,.82,.45),smoothstep(.45,1.,a)); float bg=smoothstep(.45,1.1,vS); o=vec4(h*c*(a*vC.a*mix(7.,2.3,bg)*(1.-.45*uNight)),a*vC.a*mix(.35,.88,bg)); return; }      // 6 flame. Big ones hide each other, so that a fireball keeps its billows
  vec3 vd=normalize(vP-uCam); float mu=max(dot(vd,uSun),0.),sh=1.; for(int i=0;i<4;i++){ vec3 t=(uSh[i]*vec4(vP,1.)).xyz*.5+.5; if(all(greaterThan(t.xy,vec2(.01)))&&all(lessThan(t.xy,vec2(.99)))){ sh=texture(uShadow,vec4(t.xy,float(i),t.z-.001)); break; } }
  vec3 sky=uPal[8].rgb*vec3(.47,.53,.60)+vL*.8;
  if(k<.5){ a=smoothstep(1.,.45,r); float gl=smoothstep(.5,.0,length(vQ-vec2(.2,.3))); c=c*(sky*1.15+uSunCol*sh*(.13+.50*pow(mu,5.)))+(uSunCol*sh+vL)*gl*.30; }
  else if(k<1.5){ float n=nsl(vQ*.085+sd*.37-vec2(0.,uTime*.012),1.)*.62+nsl(vQ*.24+sd*.71,1.)*.38; a=clamp((1.-r*r)*1.15-smoothstep(.10,1.1,vS)*(1.-n)*1.25,0.,1.); a*=a*(3.-2.*a)*max(smoothstep(-.10,.12+vS*.3,vP.y),step(vP.y,-1.)); c*=sky*1.15+uSunCol*sh*(.16+.75*pow(mu,5.)); }
  else if(k>8.5){ vec2 g=vP.xz*31.,i=floor(g); float h=h21(i+sd),z=max(fwidth(g.x),fwidth(g.y)),t=h21(i+7.7),cv=smoothstep(1.,.1,r)*vC.a; vec2 p=(fract(g)-.5)*mat2(cos(h*40.),sin(h*40.),-sin(h*40.),cos(h*40.))*vec2(1.,1.+1.6*t); a=mix(step(1.-.55*cv,h)*step(max(abs(p.x),abs(p.y)),.16+.22*t),cv*.10,smoothstep(.25,.9,z)); c=t<.55?vec3(.42,.55,.55):t<.85?vec3(.03):c; c*=sky*1.1+uSunCol*sh*(.45+1.6*step(.93,h21(i+2.))); }      // 9 crumbs of glass, plastic and paint
  else if(k>6.5){ float e=max(abs(vQ.x),length(vQ)*step(.001,abs(vQ.y)+abs(dFdx(vQ.y))+abs(dFdy(vQ.y)))),n=nsl(vP.xz*.9+sd,0.); a=smoothstep(1.,.62,e+(n-.5)*.35)*(.72+.5*(n-.3)); c*=sky*1.1+uSunCol*sh*.5; }      // 7 tyre mark, scorch, foam
  else if(k<3.5){ float w=.62*(1.-vQ.x*vQ.x)*(.85+.3*vQ.x); a=smoothstep(w,w-.12,abs(vQ.y)); c*=(.75+.35*smoothstep(.0,.12,abs(vQ.y)))*(sky*1.1+uSunCol*sh*(.42+.5*pow(mu,3.))); }
  else { float t=vQ.y,e=k<4.5?abs(vQ.x):0.; vec2 u=k<4.5?vec2(vQ.x*.035+sd,(t-uTime)*.42):vec2(vQ.x*.16,(t*.55-uTime)*.30);      // moving water: long streaks that travel with the flow and tear apart as it falls
    float n=nsl(u*vec2(1.,.55),0.)*.55+nsl(u*vec2(3.1,1.4)+.37,0.)*.45,br=k<4.5?smoothstep(.10,vK.y<0.?.6:.8,t):smoothstep(.05,.5,t)*.75; a=smoothstep(.30+br*.30,.44+br*.36,n+(1.-br)*.22)*smoothstep(1.,.35,e+(n-.5)*.9*br);
    a*=k<4.5?.70+.45*n:mix(.60,1.,smoothstep(.02,.40,t)); float gl=smoothstep(.60,.74,n); c=c*(sky*1.05+uSunCol*sh*(.12+.55*pow(mu,5.)))*(.78+.5*n)+(uSunCol*sh+vL)*gl*.30; }
  a*=vC.a; if(a<.004) discard; o=vec4(fogged(c,vP)*a,a); }
)GLSL";

// Falling rain: streaks in a box that travels with the camera, placed from their number alone. They catch the light of lamps they fall past.
static const char *VS_RAIN = R"GLSL(
uniform mat4 uVP; uniform sampler2D uRoof; out vec2 vQ; out vec3 vC; 
void main(){ int i=gl_VertexID/6,c=gl_VertexID%6; vec2 q=vec2(c==1||c==2||c==4?1.:-1.,c>1&&c!=3?1.:0.); float s=float(i); vec3 h=vec3(h11(s*.717+1.),h11(s*1.313+7.),h11(s*.531+3.)); const vec3 B=vec3(30.,16.,30.); vec3 v=vec3(-1.1,-8.6-1.6*h.x,.7);
  vec3 p=uCam+mod(h*B+v*uTime-uCam,B)-B*.5; vec4 t=uRainM*vec4(p,1.); vec2 u=t.xy*.5+.5; bool dry=min(u.x,u.y)>0.&&max(u.x,u.y)<1.&&texture(uRoof,u).r<t.z*.5+.5-.0005;
  vec3 e=p-uCam; float d=length(e); vec3 dir=normalize(v),sd=normalize(cross(dir,e)); float w=max(.0018,d*1.1/uRes.y),al=min(.0018/w*2.,1.)*smoothstep(15.,8.,d)*smoothstep(.8,3.5,d); vec3 l=uPal[8].rgb*.50+uSunCol*.05,sp=vec3(0.); lamps(p,vec3(0,1,0),vec3(0,1,0),1.,3.,l,sp); vC=min(l,vec3(.8))*al; vQ=vec2(q.x,q.y);
  p+=sd*q.x*w+dir*(q.y*(.22+.16*h.x)); gl_Position=dry||h.z>uRain*1.05?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }
)GLSL";
static const char *FS_RAIN = R"GLSL(
in vec2 vQ; in vec3 vC; out vec4 o; void main(){ float a=(1.-abs(vQ.x))*smoothstep(0.,.25,vQ.y)*smoothstep(1.,.6,vQ.y)*.62; o=vec4(vC*a,a*.16); }
)GLSL";

static const char *FS_LINZ = R"GLSL(
out vec4 o; uniform sampler2DMS uDepth; uniform mat4 uP; void main(){ o=vec4(uP[3][2]/(texelFetch(uDepth,ivec2(gl_FragCoord.xy)*2,0).r*2.-1.+uP[2][2])); }        // half-size view depth
)GLSL";
// Reflections on wet streets and water: follows the mirrored ray through the picture itself, half size. What it cannot find there comes from the sky and the
// stand-in canyon.
static const char *FS_SSR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform mat4 uVP; uniform vec3 uRight,uUp,uFwd;
vec3 at(vec2 u,float z){ return uCam+(uFwd+uRight*(u.x*2.-1.)+uUp*(u.y*2.-1.))*z; }
void main(){ float m=textureLod(uTex,q,0.).a; if(m<.004){ o=vec4(0.); return; } float z=texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r; vec3 p=at(q,z),V=normalize(uCam-p); float d=length(uCam-p); ivec2 t4=ivec2(gl_FragCoord.xy)&3; int b4=(t4.x^t4.y)&1,c4=t4.y&1,d4=((t4.x^t4.y)>>1)&1,e4=t4.y>>1; vec2 r=(vec2(b4*8+c4*4+d4*2+e4,e4*8+d4*4+c4*2+b4)+h21(gl_FragCoord.xy+7.))/16.;      // sixteen directions in every 4 x 4 pixels, which the pass that adds the reflections averages
  vec3 n; float rg;
  if(p.y<-1.2){ vec4 w=river(p.xz,.55+.25*uRain); n=normalize(vec3(-w.x,1.,-w.y)); rg=sqrt(w.z)*.8; }      // open water
  else { vec3 k=pools(p.xz); float g=nsl(p.xz*1.7,0.); vec2 b=(vec2(texture(uNoise,p.xz*2.3).b,texture(uNoise,p.zx*2.3+.4).b)-.5)*.16*(1.-k.y)/(1.+d*.05); if(uRain>.02) b+=dropRings(p.xz,.42,1.7)*.07*uRain*k.y/(1.+d*.12); n=normalize(vec3(b.x,1.,b.y)); rg=mix(mix(.20,.10+.05*g,min(k.x*1.6,1.)),.006,k.y); }
  vec3 f=normalize(vec3(-V.x,0.,-V.z)+1e-5); n=normalize(n+f*(r.x-.5)*rg*1.2+cross(f,vec3(0,1,0))*(r.y-.5)*rg*.22);                   // roughness smears along the line of sight, which is what draws lamps out into long streaks
  vec3 R=reflect(-V,n); if(R.y<.01) R=normalize(vec3(R.x,.01,R.z)); vec3 c=envAt(R,.12,p.y+1.); float t=.12+z*.012,s0=0.,L=0.; bool hit=false,hid=false; float grow=1.24+.06*r.x;
  for(int i=0;i<26;i++){ vec3 w=p+R*t; vec4 h=uVP*vec4(w,1.); if(h.w<.1) break; vec2 u=h.xy/h.w*.5+.5; if(min(u.x,u.y)<0.||max(u.x,u.y)>1.) break; float zz=textureLod(uZ,u,0.).r,dz=h.w-zz; if(dz>0.&&dz<.6+(t-s0)*1.5){ hit=true; L=t; break; } hid=hid||dz>0.; s0=t; t=t*grow+.10; if(t>900.) break; }
  if(hit){ float a=s0,b=L; for(int i=0;i<5;i++){ float mt=(a+b)*.5; vec4 h=uVP*vec4(p+R*mt,1.); vec2 u=h.xy/h.w*.5+.5; if(h.w>textureLod(uZ,u,0.).r) b=mt; else a=mt; } vec4 h=uVP*vec4(p+R*b,1.); vec2 u=h.xy/h.w*.5+.5; vec2 e=smoothstep(vec2(0.),vec2(.06,.10),min(u,1.-u)); float sp=rg*b/(z+b*.6)*uRes.y*1.5; float ml=clamp(log2(max(sp,1.)),0.,5.); vec3 k=textureLod(uTex,u+(r.yx-.5)*exp2(ml)*.6/uRes,ml).rgb; float l=lum(k)*uExp; k*=min(1.+uNight*4.5*smoothstep(.06,.5,l),mix(6.,1.5,smoothstep(.01,.10,rg))/max(l,1e-3)); c=mix(c,k,e.x*e.y); }        // signs are far brighter than a picture can show: their reflections say so
  else if(hid) c*=mix(.85,.40,uNight);           // lost behind something close: most likely a dark wall, not open sky
  o=vec4(c*m,m); }
)GLSL";
static const char *FS_SSRMIX = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uSsr,uZ; void main(){ float m=textureLod(uTex,q,0.).a; if(m<.004) discard; vec2 e=1./vec2(textureSize(uSsr,0)); float z=texture(uZ,q).r; vec4 s=vec4(0.); float w=1e-4; for(int y=0;y<4;y++)for(int x=0;x<4;x++){ vec2 u=q+(vec2(x,y)-1.5)*1.25*e; vec4 t=texture(uSsr,u); float k=step(.004,t.a)/((1.+abs(texture(uZ,u).r-z)*.6)*(1.+lum(t.rgb)*uExp*.35)); s+=t*k; w+=k; } o=vec4(s.rgb/max(s.a,1e-4)*m,0.); }
)GLSL";
// Light scattered by the air between the eye and what it sees, half size: halos around lamps and the beams of headlights. uL: place and beam (cosine of its
// half angle, 0 all round), colour, direction of each of the strongest lights in view.
static const char *FS_AIR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform vec3 uRight,uUp,uFwd; uniform vec4 uL[45]; uniform int uN; uniform float uDens;
void main(){ float z=min(texelFetch(uZ,ivec2(gl_FragCoord.xy),0).r,900.); vec3 d=uFwd+uRight*(q.x*2.-1.)+uUp*(q.y*2.-1.); float k=length(d),D=z*k; d/=k; vec3 s=vec3(0.);
  for(int i=0;i<uN;i++){ vec4 A=uL[i*3]; vec3 B=uL[i*3+1].rgb,l=A.xyz-uCam; float b=dot(l,d),h=sqrt(max(dot(l,l)-b*b,0.)+.06),g=(atan((D-b)/h)+atan(b/h))/h; if(A.w>0.){ vec3 e=d*clamp(b,0.,D)-l; float c=dot(e,uL[i*3+2].xyz)/(length(e)+1e-3); g*=smoothstep(A.w-.05,1.,c)*1.6+.05; } s+=B*max(g-.02,0.); }
  o=vec4(min(s*uDens,vec3(6.)),1.); }
)GLSL";
static const char *FS_COPY = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ o=vec4(texture(uTex,q).rgb,0.); }
)GLSL";
// The eye's own exposure: brightness of the picture, weighted to its middle and the ground, smoothed over time in a single pixel. uRate 1 takes the new value
// at once.
static const char *FS_METER = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform float uRate; void main(){ float s=0.,w=0.; for(int y=0;y<11;y++)for(int x=0;x<17;x++){ vec2 u=(vec2(x,y)+.5)/vec2(17.,11.),c=u-vec2(.5,.42); float k=exp(-dot(c,c)*5.)*(texture(uZ,u).r>3000.?.25:1.); s+=k*log2(clamp(lum(textureLod(uTex,u,0.).rgb)*uExp,.006,2.5)); w+=k; }
  float want=exp2(clamp((log2(mix(.185,.074,uNight))-s/w)*mix(.42,.30,uNight),-.55,mix(.55,.70,uNight))); if(!(want>.05&&want<20.)) want=1.; float m=s/w; if(!(abs(m)<50.)) m=0.; o=vec4(want,m,0.,clamp(uRate,0.,1.)); }
)GLSL";
static const char *FS_AO = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uZ; uniform mat4 uP;
vec3 pos(vec2 u){ u=floor(u*uRes); float z=texture(uZ,(u+.5)/uRes).r; u=(u+.25)/uRes; return vec3((u*2.-1.)*z/vec2(uP[0][0],uP[1][1]),-z); }      // rebuilt where the depth was taken, else flat ground shades itself in bands
void main(){ vec3 p=pos(q); if(-p.z>120.){ o=vec4(1); return; } vec2 e=1./uRes; vec3 a=pos(q+vec2(e.x,0))-p,b=p-pos(q-vec2(e.x,0)),c=pos(q+vec2(0,e.y))-p,d=p-pos(q-vec2(0,e.y)); vec3 dx=abs(a.z)<abs(b.z)?a:b,dy=abs(c.z)<abs(d.z)?c:d; vec3 n=normalize(cross(dx,dy));
  float R=.80, occ=0.; vec2 g=mod(gl_FragCoord.xy,4.); float ph=(g.x+g.y*4.)*.3927+mod(g.x*7.+g.y*3.,5.); float sr=min(R*uP[1][1]*.5/max(-p.z,.3),.16);
  for(int i=0;i<12;i++){ float t=(float(i)+.5)/12.; float an=ph+float(i)*2.39996; vec2 u=q+vec2(cos(an)*uRes.y/uRes.x,sin(an))*sr*sqrt(t); vec3 v=pos(u)-p; float l=length(v); occ+=max(dot(n,v)/(l+1e-4)-.09,0.)*smoothstep(R*1.6,R*.2,l); }
  float ao=clamp(1.-occ/12.*2.2,0.,1.); o=vec4(mix(ao,1.,smoothstep(50.,110.,-p.z)),-p.z/120.,0.,1.); }
)GLSL";
static const char *FS_BLUR = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uZ; uniform vec3 uSunS;
float rays(vec2 u){ vec2 d=uSunS.xy-u; float g=0.,jt=h21(gl_FragCoord.xy); for(int i=0;i<16;i++){ vec2 v=u+d*(float(i)+jt)/16.*.85; if(v.x<0.||v.y<0.||v.x>=1.||v.y>=1.) break; g+=step(3000.,texture(uZ,v).r)*(1.-float(i)/21.); } vec2 a=d*vec2(uRes.x/uRes.y,1.); return g/16.*exp(-dot(a,a)*2.2); }      // open sky between this pixel and the sun
void main(){ vec2 e=1./uRes; float z=texture(uTex,q).g,s=0.,w=1e-4; for(int y=-2;y<2;y++)for(int x=-2;x<2;x++){ vec2 t=texture(uTex,q+(vec2(x,y)+.5)*e).rg; float k=.02+max(0.,1.-abs(t.g-z)/(.004+z*.06)); s+=t.r*k; w+=k; } o=vec4(s/w,uSunS.z>0.?rays(q):0.,0.,1.); }
)GLSL";
static const char *FS_DOWN = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; uniform float uFirst; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=vec3(0); float w=0.; for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ vec3 t=min(textureLod(uTex,q+vec2(x,y)*e*mix(1.5,1.9,uFirst),0.).rgb,vec3(40.)); float k=uFirst>.5?1./(1.+max(t.r,max(t.g,t.b))):1.; c+=t*k; w+=k; } c/=w; if(uFirst>.5){ float l=max(c.r,max(c.g,c.b))*uExp/.94; c*=smoothstep(1.5,3.6,l); } o=vec4(c,1.); }
)GLSL";
static const char *FS_UP = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex; void main(){ vec2 e=1./vec2(textureSize(uTex,0)); vec3 c=texture(uTex,q).rgb*4.; c+=(texture(uTex,q+vec2(e.x,0)).rgb+texture(uTex,q-vec2(e.x,0)).rgb+texture(uTex,q+vec2(0,e.y)).rgb+texture(uTex,q-vec2(0,e.y)).rgb)*2.; c+=texture(uTex,q+e).rgb+texture(uTex,q-e).rgb+texture(uTex,q+vec2(e.x,-e.y)).rgb+texture(uTex,q+vec2(-e.x,e.y)).rgb; o=vec4(c/16.,1.); }
)GLSL";
static const char *FS_POST = R"GLSL(
in vec2 q; out vec4 o; uniform sampler2D uTex,uBloom,uAO,uZ,uMeter; uniform sampler2DMS uDepth; uniform vec3 uSunS; uniform float uVhs,uDof,uFocus,uFade,uSat,uNear,uFar;
float lin(vec2 u){ ivec2 sz=textureSize(uDepth); float z=texelFetch(uDepth,clamp(ivec2(u*vec2(sz)),ivec2(0),sz-1),0).r*2.-1.; return 2.*uNear*uFar/(uFar+uNear-z*(uFar-uNear)); }
vec3 scene(vec2 u){ vec3 c=textureLod(uTex,u,0.).rgb; return c*mix(1.,texture(uAO,u).r,.90-.55*smoothstep(.35,1.4,lum(c)*uExp)); }        // occlusion mostly dims ambient light
vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.,1.); }
void main(){ vec2 u=q; float t=uTime;
  if(uVhs>.01){ vec2 c=u-.5; float r2=dot(c*vec2(uRes.x/uRes.y,1.),c*vec2(uRes.x/uRes.y,1.)); u=.5+c*(1.-.15*uVhs+.13*uVhs*r2); float ln=floor(u.y*240.); u.x+=(h21(vec2(ln,floor(t*30.)))-.5)*.0012*uVhs; float tr=smoothstep(.03,.0,abs(fract(u.y*.4+t*.09)-.5)); u.x+=tr*(h21(vec2(ln,floor(t*24.)))-.35)*.0035*uVhs; }
  vec3 c;
  if(uDof>.01){ float z=lin(u),coc=clamp((z-uFocus)/z*uDof,-1.,1.); float mr=.012; vec3 s=vec3(0); float w=0.; float ph=h21(gl_FragCoord.xy)*6.28; for(int i=0;i<36;i++){ float r=sqrt((float(i)+.5)/36.),a=float(i)*2.39996+ph; vec2 v=u+vec2(cos(a)*uRes.y/uRes.x,sin(a))*r*mr; float zz=texture(uZ,v).r; float cc=clamp((zz-uFocus)/zz*uDof,-1.,1.); if(zz>z+.3) cc=min(abs(cc),abs(coc)); float k=smoothstep(r-.15,r+.15,abs(cc))+.004; s+=min(scene(v),vec3(12.))*k; w+=k; } c=s/w; c=mix(scene(u),c,smoothstep(.02,.10,max(abs(coc),.0)+.02)); }
  else c=scene(u);
  if(uVhs>.01){ vec2 e=vec2(.0015*uVhs,0.); c.r=mix(c.r,scene(u+e).r,.8); c.b=mix(c.b,scene(u-e).b,.8); }
  c+=texture(uBloom,u).rgb*.065*(1.+.7*uVhs)*mix(1.,1.5,uNight);
  c+=min(uSunCol*vec3(.35,.34,.31),vec3(1.))*texture(uAO,u).g*.24*uSunS.z;
  c=aces(c*uExp*texelFetch(uMeter,ivec2(0),0).r*(1.+.16*uVhs)); c=pow(c,vec3(1./2.2));
  float l=dot(c,vec3(.299,.587,.114)); c=mix(vec3(l),c,uSat*mix(1.,.45+.55*smoothstep(.02,.32,l),uNight)); c=mix(c,c*c*(3.-2.*c),.24*(1.-.45*uNight)); c*=mix(mix(vec3(1.005,1.,.995),vec3(.97,1.,1.05),uNight),vec3(1.035,1.0,.945),smoothstep(.12,.80,l)); c+=vec3(.012,.008,.004)*(1.-l)*(1.-uNight);
  vec2 vq=q-.5; c*=1.-dot(vq,vq)*(.50+.22*uVhs); 
  if(uVhs>.01){ float ln=.5+.5*sin(q.y*uRes.y*PI*.5); c*=1.-.05*uVhs*ln; c=mix(c,c*vec3(1.03,1.,.95)+vec3(.012,.010,.022),uVhs); c+=(h21(gl_FragCoord.xy+floor(t*30.)*7.)-.5)*.045*uVhs; }
  c+=(h21(gl_FragCoord.xy+fract(t)*91.)-.5)*.012; o=vec4(c*uFade,1.); }
)GLSL";

static const char *VS_UI = R"GLSL(
layout(location=0) in vec2 aP; layout(location=1) in vec2 aUV; layout(location=2) in vec4 aC; uniform vec2 uScr; out vec2 vU; out vec4 vC; void main(){ vU=aUV; vC=aC; gl_Position=vec4(aP.x/uScr.x*2.-1.,1.-aP.y/uScr.y*2.,0.,1.); }
)GLSL";
static const char *FS_UI = R"GLSL(
in vec2 vU; in vec4 vC; out vec4 o; uniform sampler2D uFont; void main(){ float a=vU.x<0.?1.:texture(uFont,vU).r; o=vec4(vC.rgb,vC.a*a); }
)GLSL";

struct Prog {
  GLuint id = 0;
  std::vector<std::pair<std::string, GLint>> loc;
  GLint u(const char *n) {
    for (auto &l : loc)
      if (l.first == n) return l.second;
    GLint g = glGetUniformLocation(id, n);
    loc.push_back({n, g});
    return g;
  }
  void use() { glUseProgram(id); }
  void f(const char *n, float a) { glUniform1f(u(n), a); }
  void i(const char *n, int a) { glUniform1i(u(n), a); }
  void v2(const char *n, float a, float b) { glUniform2f(u(n), a, b); }
  void v3(const char *n, vec3 a) { glUniform3f(u(n), a.x, a.y, a.z); }
  void m(const char *n, const mat4 &a) { glUniformMatrix4fv(u(n), 1, GL_FALSE, a.m); }
};
// Every sampler keeps one texture unit for good, so a pass only binds what changes.
enum Unit { TU_NOISE, TU_ATLAS, TU_REFL, TU_SHADOW, TU_WEAR, TU_LDAT, TU_LIDX, TU_WAVE, TU_WORDS, TU_DEF, TU_A, TU_B, TU_C, TU_D, TU_E, TU_LEAF, TU_METER };
static GLuint compileStage(GLenum t, const char *name, const char *src, bool common, const std::string &defs) {
  GLuint s = glCreateShader(t);
  const char *p[4] = {"#version 410 core\n", defs.c_str(), common ? GLSL_COMMON : "", src};
  glShaderSource(s, 4, p, nullptr);
  glCompileShader(s);
  GLint ok;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetShaderInfoLog(s, sizeof log, nullptr, log);
    fatalError("shader %s failed:\n%s", name, log);
    exit(1);
  }
  return s;
}
static Prog makeProg(const char *name, const char *vs, const char *fs, const std::string &defs = "", bool vsCommon = false, bool fsCommon = true) {
  Prog p;
  p.id = glCreateProgram();
  GLuint a = compileStage(GL_VERTEX_SHADER, name, vs, vsCommon, defs), b = compileStage(GL_FRAGMENT_SHADER, name, fs, fsCommon, defs);
  glAttachShader(p.id, a);
  glAttachShader(p.id, b);
  glLinkProgram(p.id);
  GLint ok;
  glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
  if (!ok) {
    char log[4096];
    glGetProgramInfoLog(p.id, sizeof log, nullptr, log);
    fatalError("link %s failed:\n%s", name, log);
    exit(1);
  }
  glDeleteShader(a);
  glDeleteShader(b);
  GLuint k = glGetUniformBlockIndex(p.id, "Frame");
  if (k != GL_INVALID_INDEX) glUniformBlockBinding(p.id, k, 0);
  p.use();
  static const std::pair<const char *, int> un[] = {{"uNoise", TU_NOISE}, {"uAtlas", TU_ATLAS}, {"uRefl", TU_REFL}, {"uShadow", TU_SHADOW}, {"uWear", TU_WEAR},
                                                    {"uLDat", TU_LDAT},   {"uLIdx", TU_LIDX},   {"uWave", TU_WAVE}, {"uWords", TU_WORDS},   {"uDef", TU_DEF},
                                                    {"uLeaf", TU_LEAF},   {"uMeter", TU_METER}, {"uTex", TU_A},     {"uZ", TU_B},           {"uDepth", TU_C},
                                                    {"uBloom", TU_D},     {"uSsr", TU_D},       {"uAO", TU_E},      {"uRoof", TU_E},        {"uFont", TU_A}};
  for (auto &q : un) {
    GLint l = glGetUniformLocation(p.id, q.first);
    if (l >= 0) glUniform1i(l, q.second);
  }
  return p;
}

// Side planes of a view volume; meshes are skipped chunk by chunk when they fall outside.
struct Cull {
  vec4 p[5];
  int n;
  Cull(const mat4 &a, bool persp) : n(persp ? 5 : 4) {  // shadow volumes only use the four sides (casters may sit nearer the sun)
    const float *m = a.m;
    for (int i = 0; i < n; i++) {
      int r = i / 2;
      float s = i & 1 ? -1.f : 1.f;
      vec4 q{m[3] + s * m[r], m[7] + s * m[4 + r], m[11] + s * m[8 + r], m[15] + s * m[12 + r]};
      float l = 1 / len(vec3{q.x, q.y, q.z});
      p[i] = {q.x * l, q.y * l, q.z * l, q.w * l};
    }
  }
  bool out(vec3 c, vec3 h) const {
    for (int i = 0; i < n; i++) {
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -(fabsf(q.x) * h.x + fabsf(q.y) * h.y + fabsf(q.z) * h.z)) return true;
    }
    return false;
  }
  bool out(vec3 c, float r) const {
    for (int i = 0; i < n; i++) {
      const vec4 &q = p[i];
      if (q.x * c.x + q.y * c.y + q.z * c.z + q.w < -r) return true;
    }
    return false;
  }
};

// What tall walls hide: a small picture of 1 / distance, drawn on the CPU from the big walls nearest the camera. Whatever lies wholly behind it is never sent
// to the GPU.
struct Veil {
  static const int VW = 320, VH = 192, BK = 8;
  std::vector<float> z, lo;
  mat4 M;  // z: per pixel; lo: smallest value of each 8 x 8 block
  void begin(const mat4 &vp) {
    M = vp;
    z.assign(VW * VH, 0.f);
    lo.assign(VW / BK * (VH / BK), 0.f);
  }
  vec4 clip(vec3 p) const {
    const float *m = M.m;
    return {m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], 0, m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]};
  }
  static vec3 pixel(vec4 c) {
    float i = 1 / c.w;
    return {(c.x * i * .5f + .5f) * VW, (c.y * i * .5f + .5f) * VH, i};
  }
  void wall(const vec3 *p) {
    vec4 a[3] = {clip(p[0]), clip(p[1]), clip(p[2])};
    vec3 q[4];
    int n = 0;
    const float N = .4f;
    for (int i = 0; i < 3; i++) {
      const vec4 &u = a[i], &v = a[(i + 1) % 3];
      if (u.w > N) q[n++] = pixel(u);
      if ((u.w > N) != (v.w > N)) {
        float t = (N - u.w) / (v.w - u.w);
        q[n++] = pixel({lerp(u.x, v.x, t), lerp(u.y, v.y, t), 0, N});
      }
    }
    for (int k = 2; k < n; k++) {
      vec3 A = q[0], B = q[k - 1], C = q[k];
      float ar = (B.x - A.x) * (C.y - A.y) - (B.y - A.y) * (C.x - A.x);
      if (fabsf(ar) < .5f) continue;
      if (ar < 0) {
        std::swap(B, C);
        ar = -ar;
      }
      float gx = ((B.z - A.z) * (C.y - A.y) - (C.z - A.z) * (B.y - A.y)) / ar, gy = ((C.z - A.z) * (B.x - A.x) - (B.z - A.z) * (C.x - A.x)) / ar,
            z0 = A.z - gx * A.x - gy * A.y - .5f * (fabsf(gx) + fabsf(gy));
      int y0 = std::max(0, (int)std::min({A.y, B.y, C.y})), y1 = std::min(VH - 1, (int)std::max({A.y, B.y, C.y}));
      const vec3 *e[4] = {&A, &B, &C, &A};
      for (int y = y0; y <= y1; y++) {
        float cy = y + .5f, l = 0, r = VW;
        for (int i = 0; i < 3; i++) {
          float dx = e[i + 1]->x - e[i]->x, dy = e[i + 1]->y - e[i]->y, f = dx * (cy - e[i]->y) + dy * e[i]->x;
          if (dy > 1e-6f)
            r = std::min(r, f / dy);
          else if (dy < -1e-6f)
            l = std::max(l, f / dy);
          else if (f < 0)
            r = -1;
        }
        float *o = &z[y * VW], v = z0 + gy * cy + gx * .5f;
        for (int x = std::max(0, (int)ceilf(l - .5f)), xe = std::min(VW - 1, (int)floorf(r - .5f)); x <= xe; x++) o[x] = std::max(o[x], v + gx * x);
      }
    }
  }
  void finish() {
    for (int b = 0; b < VH / BK; b++)
      for (int a = 0; a < VW / BK; a++) {
        float m = 1e9f;
        for (int y = 0; y < BK; y++)
          for (int x = 0; x < BK; x++) m = std::min(m, z[(b * BK + y) * VW + a * BK + x]);
        lo[b * (VW / BK) + a] = m;
      }
  }
  bool hides(vec3 c, vec3 h) const {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f, zn = 0;
    for (int i = 0; i < 8; i++) {
      vec4 q = clip({c.x + (i & 1 ? h.x : -h.x), c.y + (i & 2 ? h.y : -h.y), c.z + (i & 4 ? h.z : -h.z)});
      if (q.w < .3f) return false;
      vec3 s = pixel(q);
      x0 = std::min(x0, s.x);
      x1 = std::max(x1, s.x);
      y0 = std::min(y0, s.y);
      y1 = std::max(y1, s.y);
      zn = std::max(zn, s.z);
    }
    int a0 = std::max(0, (int)floorf(x0) - 1), a1 = std::min(VW - 1, (int)floorf(x1) + 1), b0 = std::max(0, (int)floorf(y0) - 1),
        b1 = std::min(VH - 1, (int)floorf(y1) + 1);
    zn *= 1.002f;  // a pixel of margin, so nothing peeps past the edge of a wall
    for (int b = b0 / BK; b <= b1 / BK; b++)
      for (int a = a0 / BK; a <= a1 / BK; a++) {
        if (lo[b * (VW / BK) + a] > zn) continue;
        for (int y = std::max(b0, b * BK), ye = std::min(b1, b * BK + BK - 1); y <= ye; y++)
          for (int x = std::max(a0, a * BK), xe = std::min(a1, a * BK + BK - 1); x <= xe; x++)
            if (z[y * VW + x] <= zn) return false;
      }
    return true;
  }
};

// Families of materials, one shader each. Ground never casts shadows; panes are blended last.
enum Fam : uint8_t { FM_BASE, FM_GROUND, FM_WALL, FM_RICH, FM_CUT, FM_PANE, FM_N };
static Fam famOf(uint8_t m) {
  switch (m) {
    case M_ASPHALT:
    case M_PAINT:
    case M_SIDEWALK:
    case M_PAVER:
      return FM_GROUND;
    case M_BRICK:
    case M_STONE:
    case M_WINDOW:
    case M_FACADE:
    case M_CURTAIN:
      return FM_WALL;
    case M_SHOPWIN:
    case M_WATER:
    case M_RIVER:
    case M_SCREEN:
    case M_GRASS:
    case M_ROCK:
      return FM_RICH;
    case M_SIGN:
    case M_LEAF:
    case M_FENCE:
      return FM_CUT;
    case M_PANE:
      return FM_PANE;
    default:
      return FM_BASE;
  }
}
struct GVtx {
  vec3 p;
  uint32_t n;
  vec2 uv;
  uint8_t c[4], m[4];
};  // what the GPU gets: 32 bytes, normal in 10 bits an axis
static const int LODS = 4;
static const float LOD_SIZE[LODS] = {0, .06f, .15f, .4f};  // levels of detail: parts below this size in metres are gone and points closer than it are merged
struct Chunk {
  vec3 c, h;
  uint32_t first[LODS], n[LODS];
  Fam fam;
};  // centre, half size, index range of each level
struct Cooked {
  std::vector<GVtx> v;
  std::vector<uint32_t> i;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 lo, hi;
};  // a mesh sorted for the GPU, and the corners of its biggest walls; made on any thread
// Finds equal keys: same(i, j) compares two items, hash(i) mixes one; returns for each item the first one equal to it.
template <class H, class E>
static std::vector<uint32_t> firstOf(uint32_t n, H &&hash, E &&same) {
  uint32_t cap = 16;
  while (cap < n * 2) cap *= 2;
  std::vector<uint32_t> tab(cap, ~0u), o(n);
  for (uint32_t i = 0; i < n; i++) {
    uint32_t h = hash(i) * 2654435761u;
    for (h = (h ^ h >> 15) & (cap - 1);; h = (h + 1) & (cap - 1)) {
      if (tab[h] == ~0u) {
        tab[h] = o[i] = i;
        break;
      }
      if (same(tab[h], i)) {
        o[i] = tab[h];
        break;
      }
    }
  }
  return o;
}
struct Cell3 {
  int x, y, z;
  bool operator==(const Cell3 &o) const { return x == o.x && y == o.y && z == o.z; }
  uint32_t mix() const { return (uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u ^ (uint32_t)z * 83492791u; }
};
static std::vector<Cell3> cellsOf(const Mesh &m, float k) {
  std::vector<Cell3> o(m.v.size());
  for (size_t i = 0; i < o.size(); i++) {
    vec3 p = m.v[i].p;
    o[i] = {(int)floorf(p.x * k), (int)floorf(p.y * k), (int)floorf(p.z * k)};
  }
  return o;
}
// Coarsest level at which each triangle still shows, judged by the whole connected piece it belongs to: a small box counts as small, a sliver of a wall does
// not.
static std::vector<uint8_t> partLevels(const Mesh &m) {
  const uint32_t nv = (uint32_t)m.v.size();
  auto cl = cellsOf(m, 512);
  auto up = firstOf(nv, [&](uint32_t i) { return cl[i].mix(); }, [&](uint32_t a, uint32_t b) { return cl[a] == cl[b]; });
  auto root = [&](uint32_t i) {
    while (up[i] != i) i = up[i] = up[up[i]];
    return i;
  };
  for (size_t t = 0; t + 2 < m.i.size(); t += 3) {
    uint32_t a = root(m.i[t]), b = root(m.i[t + 1]), c = root(m.i[t + 2]);
    up[b] = a;
    up[root(c)] = a;
  }
  std::vector<vec3> lo(nv, vec3{1e9f, 1e9f, 1e9f}), hi(nv, vec3{-1e9f, -1e9f, -1e9f});
  for (uint32_t i = 0; i < nv; i++) {
    uint32_t r = root(i);
    vec3 p = m.v[i].p;
    lo[r] = {std::min(lo[r].x, p.x), std::min(lo[r].y, p.y), std::min(lo[r].z, p.z)};
    hi[r] = {std::max(hi[r].x, p.x), std::max(hi[r].y, p.y), std::max(hi[r].z, p.z)};
  }
  std::vector<uint8_t> o(m.i.size() / 3);
  for (size_t t = 0; t < o.size(); t++) {
    uint32_t r = root(m.i[t * 3]);
    vec3 d = hi[r] - lo[r];
    float a = std::max(d.x, std::max(d.y, d.z)), c = std::min(d.x, std::min(d.y, d.z)), b = d.x + d.y + d.z - a - c, s = sqrtf(a * std::max(b, a * .02f));
    int k = LODS - 1;
    while (k > 0 && s < LOD_SIZE[k] * 1.5f) k--;
    o[t] = famOf(m.v[m.i[t * 3]].m[0]) == FM_CUT ? LODS - 1 : (uint8_t)k;
  }
  return o;  // leaves are small but make up a tree
}
// Sorts triangles by family and cell, turns them to face along their normals, and adds the coarser levels, which use the same vertices. grain: cell size in
// metres, 0 for a single cell; lod: false for meshes that are rebuilt every frame.
static Cooked cook(const Mesh &m, float grain, bool lod = true) {
  Cooked o;
  size_t nt = m.i.size() / 3;
  o.i.resize(nt * 3);
  o.v.resize(m.v.size());
  o.lo = {1e9f, 1e9f, 1e9f};
  o.hi = {-1e9f, -1e9f, -1e9f};
  auto cell = [&](float v) { return (uint32_t)std::max(0, std::min(1023, (int)floorf((v + 4096) / grain))); };
  for (size_t k = 0; k < m.v.size(); k++) {
    const Vtx &a = m.v[k];
    auto q = [](float f) { return (uint32_t)((int)lrintf(clampf(f, -1, 1) * 511) & 1023); };
    GVtx &g = o.v[k];
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
  }
  std::vector<uint64_t> key(nt);
  for (size_t t = 0; t < nt; t++) {
    const Vtx &a = m.v[m.i[t * 3]];
    key[t] = (uint64_t)((uint32_t)famOf(a.m[0]) << 20 | (grain > 0 ? cell(a.p.x) << 10 | cell(a.p.z) : 0)) << 32 | (uint32_t)t;
  }
  if (grain > 0)
    std::sort(key.begin(), key.end());
  else {
    size_t at[FM_N + 1] = {};
    for (uint64_t k : key) at[(k >> 52) + 1]++;
    for (int f = 0; f < FM_N; f++) at[f + 1] += at[f];
    std::vector<uint64_t> t(nt);
    for (uint64_t k : key) t[at[k >> 52]++] = k;
    key.swap(t);
  }
  for (size_t t = 0; t < nt;) {
    size_t e = t;
    uint64_t k0 = key[t] >> 32;
    vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    Chunk c{};
    for (; e < nt && key[e] >> 32 == k0; e++) {
      const uint32_t *w = &m.i[(size_t)(uint32_t)key[e] * 3];
      const Vtx &va = m.v[w[0]], &vb = m.v[w[1]], &vc = m.v[w[2]];
      bool rev = lod && dot(cross(vb.p - va.p, vc.p - va.p), va.n + vb.n + vc.n) < 0;
      for (int j = 0; j < 3; j++) {
        uint32_t q = o.i[e * 3 + j] = w[rev ? 2 - j : j];
        vec3 p = m.v[q].p;
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
      }
    }
    c.c = (lo + hi) * .5f;
    c.h = (hi - lo) * .5f;
    c.fam = (Fam)(k0 >> 20);
    for (int l = 0; l < LODS; l++) {
      c.first[l] = (uint32_t)t * 3;
      c.n[l] = (uint32_t)(e - t) * 3;
    }
    o.ch.push_back(c);
    o.lo = {std::min(lo.x, o.lo.x), std::min(lo.y, o.lo.y), std::min(lo.z, o.lo.z)};
    o.hi = {std::max(hi.x, o.hi.x), std::max(hi.y, o.hi.y), std::max(hi.z, o.hi.z)};
    t = e;
  }
  for (size_t t = 0; t < nt && lod; t++) {
    const Vtx &a = m.v[o.i[t * 3]], &b = m.v[o.i[t * 3 + 1]], &c = m.v[o.i[t * 3 + 2]];
    if ((famOf(a.m[0]) == FM_WALL || a.m[0] == M_ROOF) && len(cross(b.p - a.p, c.p - a.p)) > 20)
      for (vec3 p : {a.p, b.p, c.p}) o.wall.push_back(p);
  }
  if (!lod || nt < 60) return o;
  auto lev = partLevels(m);
  const std::vector<uint32_t> full = o.i;
  o.i.reserve(nt * 6);
  auto near_ = [&](uint32_t a, uint32_t b) {  // two house fronts share a corner but not their windows: there the texture coordinates have to agree too
    const uint8_t k = m.v[a].m[0];
    if (k != M_FACADE && k != M_CURTAIN && k != M_WINDOW && k != M_SHOPWIN && k != M_SCREEN) return true;
    vec2 d = m.v[a].uv - m.v[b].uv;
    const float t = k == M_SCREEN ? .01f : .8f;
    return fabsf(d.x) < t && fabsf(d.y) < t && abs(m.v[a].c[0] - m.v[b].c[0]) + abs(m.v[a].c[1] - m.v[b].c[1]) + abs(m.v[a].c[2] - m.v[b].c[2]) < 12;
  };
  for (int l = 1; l < LODS; l++) {  // merge points of one material that face the same way and share a cell of this level's size
    auto cl = cellsOf(m, 1 / LOD_SIZE[l]);
    std::vector<uint32_t> tag(m.v.size());
    for (size_t i = 0; i < tag.size(); i++) {
      const Vtx &v = m.v[i];
      tag[i] = (uint32_t)(lrintf(v.n.x * 1.4f) + 1) | (uint32_t)(lrintf(v.n.y * 1.4f) + 1) << 2 | (uint32_t)(lrintf(v.n.z * 1.4f) + 1) << 4 |
               (uint32_t)v.m[0] << 6 | (uint32_t)(v.c[0] >> 6) << 14 | (uint32_t)(v.c[1] >> 6) << 16 | (uint32_t)(v.c[2] >> 6) << 18 |
               (uint32_t)(v.m[2] >> 5) << 20;
    }
    auto rep = firstOf((uint32_t)m.v.size(), [&](uint32_t i) { return cl[i].mix() ^ tag[i] * 40503u; },
                       [&](uint32_t a, uint32_t b) { return tag[a] == tag[b] && cl[a] == cl[b] && near_(a, b); });
    for (auto &c : o.ch) {
      uint32_t f = (uint32_t)o.i.size();
      for (uint32_t k = c.first[0], e = k + c.n[0]; k < e; k += 3) {
        if (lev[(uint32_t)key[k / 3]] < l) continue;
        uint32_t q[3] = {full[k], full[k + 1], full[k + 2]};
        if (c.fam != FM_CUT)
          for (uint32_t &i : q) i = rep[i];
        else if (l > 1 && m.v[q[0]].m[0] == M_LEAF && (uint32_t)key[k / 3] / 2 * 2654435761u >> 24 > (l == 2 ? 190u : 130u))
          continue;
        if (q[0] == q[1] || q[1] == q[2] || q[0] == q[2]) continue;
        o.i.insert(o.i.end(), q, q + 3);
      }
      c.first[l] = f;
      c.n[l] = (uint32_t)o.i.size() - f;
    }
  }
  return o;
}
// The short form of cook() for the mesh of all that moves, which is made anew for every picture: one part per family, a single level, one box around
// everything, and the memory is kept.
static void brew(const Mesh &m, Cooked &o) {
  static const std::array<uint8_t, 256> FAM = [] {
    std::array<uint8_t, 256> t;
    for (int i = 0; i < 256; i++) t[i] = famOf((uint8_t)i);
    return t;
  }();
  const size_t nv = m.v.size(), nt = m.i.size() / 3;
  o.v.resize(nv);
  o.i.resize(nt * 3);
  o.ch.clear();
  float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
  for (size_t k = 0; k < nv; k++) {
    const Vtx &a = m.v[k];
    GVtx &g = o.v[k];
    auto q = [](float f) { return (uint32_t)((int)(clampf(f, -1, 1) * 511 + 512.5f) - 512) & 1023; };
    g.p = a.p;
    g.n = q(a.n.x) | q(a.n.y) << 10 | q(a.n.z) << 20;
    g.uv = a.uv;
    memcpy(g.c, a.c, 4);
    memcpy(g.m, a.m, 4);
    const float p[3] = {a.p.x, a.p.y, a.p.z};
    for (int j = 0; j < 3; j++) {
      lo[j] = std::min(lo[j], p[j]);
      hi[j] = std::max(hi[j], p[j]);
    }
  }
  uint32_t n[FM_N] = {}, at[FM_N] = {};
  for (size_t t = 0; t < nt; t++) n[FAM[m.v[m.i[t * 3]].m[0]]] += 3;
  for (int f = 1; f < FM_N; f++) at[f] = at[f - 1] + n[f - 1];
  o.lo = {lo[0], lo[1], lo[2]};
  o.hi = {hi[0], hi[1], hi[2]};
  for (int f = 0; f < FM_N; f++)
    if (n[f]) {
      Chunk c{};
      c.c = (o.lo + o.hi) * .5f;
      c.h = (o.hi - o.lo) * .5f;
      c.fam = (Fam)f;
      for (int l = 0; l < LODS; l++) {
        c.first[l] = at[f];
        c.n[l] = n[f];
      }
      o.ch.push_back(c);
    }
  for (size_t t = 0; t < nt; t++) {
    const uint32_t *w = &m.i[t * 3];
    uint32_t &k = at[FAM[m.v[w[0]].m[0]]];
    memcpy(&o.i[k], w, 12);
    k += 3;
  }
}
struct InstV {
  float m[12];
  float tint[4];
  float def, pad[3];
};  // one instance as the vertex shader reads it
struct GpuMesh {
  GLuint vao = 0, vb = 0, ib = 0;
  mutable GLuint vaoI = 0;
  GLsizei n = 0;
  std::vector<Chunk> ch;
  std::vector<vec3> wall;
  vec3 c, h;  // vaoI: the same buffers with per-instance attributes; wall: big walls, three corners each; c, h: bounds
  void layout(GLuint &a) const {
    glGenVertexArrays(1, &a);
    glBindVertexArray(a);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    for (int k = 0; k < 5; k++) glEnableVertexAttribArray(k);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, p));
    glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, sizeof(GVtx), (void *)offsetof(GVtx, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(GVtx), (void *)offsetof(GVtx, uv));
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, c));
    glVertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, 1, sizeof(GVtx), (void *)offsetof(GVtx, m));
  }
  void commit(const Cooked &m, bool dyn = false) {  // GL thread only
    if (!vb) {
      glGenBuffers(1, &vb);
      glGenBuffers(1, &ib);
      layout(vao);
    }
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    GLenum use = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
    ch = m.ch;
    wall = m.wall;
    c = (m.lo + m.hi) * .5f;
    h = (m.hi - m.lo) * .5f;
    glBufferData(GL_ARRAY_BUFFER, m.v.size() * sizeof(GVtx), m.v.data(), use);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, m.i.size() * 4, m.i.data(), use);
    n = 0;
    for (auto &q : ch) n += (GLsizei)q.n[0];
  }
  void upload(const Mesh &m, bool dyn = false) {
    if (!dyn) return commit(cook(m, 0));
    static Cooked o;
    brew(m, o);
    commit(o, true);
  }  // small things that move or repeat; tiles are cooked with a grain
  void free() {
    if (vb) {
      glDeleteVertexArrays(1, &vao);
      if (vaoI) glDeleteVertexArrays(1, &vaoI);
      glDeleteBuffers(1, &vb);
      glDeleteBuffers(1, &ib);
    }
    vao = vaoI = vb = ib = 0;
    n = 0;
    ch.clear();
    wall.clear();
  }
  // Draws k instances of one family, whose data starts at byte `at` of the instance buffer.
  void instances(GLuint ivb, size_t at, int k, int fam, int lod) const {
    for (auto &q : ch)
      if (q.fam == fam && q.n[lod]) {
        if (!vaoI) {
          layout(vaoI);
          for (int a = 5; a < 10; a++) {
            glEnableVertexAttribArray(a);
            glVertexAttribDivisor(a, 1);
          }
        }
        glBindVertexArray(vaoI);
        glBindBuffer(GL_ARRAY_BUFFER, ivb);
        for (int a = 0; a < 4; a++) glVertexAttribPointer(5 + a, 4, GL_FLOAT, 0, sizeof(InstV), (void *)(at + a * 16));
        glVertexAttribPointer(9, 1, GL_FLOAT, 0, sizeof(InstV), (void *)(at + offsetof(InstV, def)));
        glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)q.n[lod], GL_UNSIGNED_INT, (void *)(size_t)(q.first[lod] * 4), k);
      }
  }
};

struct Target {
  GLuint fb = 0, tex = 0, depth = 0;
  int w = 0, h = 0;
};
static GLuint makeTex(int w, int h, GLenum ifmt, GLenum fmt, GLenum type, const void *px, bool lin = true, GLenum wrap = GL_CLAMP_TO_EDGE) {
  GLuint t;
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexImage2D(GL_TEXTURE_2D, 0, ifmt, w, h, 0, fmt, type, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, lin ? GL_LINEAR : GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
  return t;
}
static void mips() {
  glGenerateMipmap(GL_TEXTURE_2D);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, 8);
}

struct View {
  vec3 eye, at;
  float fov = 1.0f, roll = 0;
  vec3 up{0, 1, 0};
  float dof = 0, focus = 6, vhs = 0, fade = 1, sat = 1.04f;
  vec3 keep;
  float low = 0;
  bool live = false;
};  // live: the camera behind the player. What moves in between it and keep, or the point low metres below, is drawn thin
struct Puddle {
  float x, z, r, sq;
};
struct PartV {
  float px, py, pz, s;
  uint8_t c[4];
  float qx, qy, k, pad;
};

// Time of day and weather. hour runs 0..24; everything that changes with it reads it here.
struct Env {
  float hour = 17.1f, rain = 0, wet = 0, fog = 0, rate = .5f;  // rate: game minutes per real second
  float night() const {
    float h = fmodf(hour + 24, 24.f);
    return h > 12 ? smooth(18.6f, 20.4f, h) : 1 - smooth(5.2f, 6.8f, h);
  }
  bool lamps() const { return night() > .25f; }
  // Towards the sun (or, half a day behind it, the moon) as seen from the turned Manhattan grid in late summer: it sets over New Jersey. In the afternoon it
  // lags a little to the south, so that it still reaches into the cross streets.
  static vec3 orb(float hour, float dec) {
    float ha = (hour - 12.9f) * PI / 12, la = 40.7f * PI / 180;
    dec *= PI / 180;
    float up = sinf(la) * sinf(dec) + cosf(la) * cosf(dec) * cosf(ha), east = -cosf(dec) * sinf(ha),
          north = cosf(la) * sinf(dec) - sinf(la) * cosf(dec) * cosf(ha),
          g = (29 + (dec > 0 ? 38 * smooth(12.5f, 16.5f, hour) * smooth(19.8f, 17.3f, hour) : 0)) * PI / 180;
    return norm(vec3{east * cosf(g) - north * sinf(g), up, -(north * cosf(g) + east * sinf(g))});
  }
};
static Env gEnv;

// Colours of sky and light by the height of the sun, in linear HDR units; blended between rows.
enum Pal {
  PA_HOR,
  PA_HOR2,
  PA_MID,
  PA_MID2,
  PA_ZEN,
  PA_GLOW,
  PA_HAZE,
  PA_HAZE2,
  PA_UP,
  PA_DOWN,
  PA_SIDE,
  PA_BACK,
  PA_CLOUD,
  PA_CLOUD2,
  PA_RIM,
  PA_SUN,
  PA_N
};  // horizon on the sun's side and opposite, the same further up, zenith, glow around the sun, haze likewise, ambient light from above, below, the sun's side
    // and behind, clouds lit, shaded and rimmed, sunlight
struct SkyKey {
  float e, exp;
  vec3 c[PA_N];
};  // e: degrees above the horizon; exp: exposure
static const SkyKey SKY[] = {{-18,
                              1.95f,
                              {{.066f, .044f, .034f},
                               {.056f, .040f, .036f},
                               {.021f, .019f, .026f},
                               {.018f, .018f, .028f},
                               {.0055f, .0075f, .017f},
                               {0, 0, 0},
                               {.050f, .036f, .029f},
                               {.044f, .034f, .031f},
                               {.072f, .074f, .100f},
                               {.082f, .062f, .048f},
                               {0, 0, 0},
                               {0, 0, 0},
                               {.030f, .029f, .038f},
                               {.014f, .014f, .020f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-9,
                              1.75f,
                              {{.080f, .050f, .050f},
                               {.050f, .050f, .078f},
                               {.035f, .038f, .078f},
                               {.026f, .034f, .082f},
                               {.012f, .018f, .050f},
                               {.05f, .02f, .01f},
                               {.060f, .046f, .046f},
                               {.044f, .045f, .066f},
                               {.072f, .085f, .145f},
                               {.060f, .050f, .050f},
                               {.004f, .003f, .002f},
                               {0, 0, 0},
                               {.055f, .050f, .070f},
                               {.028f, .028f, .046f},
                               {0, 0, 0},
                               {0, 0, 0}}},
                             {-4,
                              1.42f,
                              {{.60f, .22f, .11f},
                               {.16f, .15f, .23f},
                               {.30f, .20f, .26f},
                               {.085f, .11f, .24f},
                               {.030f, .055f, .16f},
                               {.75f, .30f, .10f},
                               {.36f, .20f, .14f},
                               {.13f, .13f, .19f},
                               {.17f, .19f, .30f},
                               {.085f, .075f, .085f},
                               {.06f, .035f, .025f},
                               {.02f, .014f, .012f},
                               {.60f, .28f, .20f},
                               {.12f, .11f, .18f},
                               {.5f, .18f, .07f},
                               {0, 0, 0}}},
                             {0,
                              1.12f,
                              {{1.32f, .53f, .20f},
                               {.40f, .31f, .42f},
                               {.74f, .39f, .37f},
                               {.19f, .24f, .46f},
                               {.050f, .105f, .29f},
                               {1.3f, .44f, .13f},
                               {.86f, .41f, .23f},
                               {.29f, .27f, .36f},
                               {.40f, .40f, .52f},
                               {.19f, .16f, .16f},
                               {.15f, .085f, .05f},
                               {.08f, .05f, .035f},
                               {1.45f, .66f, .36f},
                               {.28f, .24f, .34f},
                               {1.1f, .45f, .15f},
                               {1.15f, .44f, .14f}}},
                             {6,
                              .99f,
                              {{1.42f, .82f, .42f},
                               {.50f, .44f, .52f},
                               {.78f, .56f, .44f},
                               {.22f, .33f, .60f},
                               {.062f, .145f, .38f},
                               {1.1f, .58f, .24f},
                               {.92f, .60f, .37f},
                               {.38f, .40f, .50f},
                               {.56f, .58f, .70f},
                               {.27f, .22f, .195f},
                               {.17f, .11f, .07f},
                               {.115f, .075f, .05f},
                               {1.45f, .92f, .60f},
                               {.38f, .36f, .46f},
                               {1.0f, .55f, .22f},
                               {2.35f, 1.22f, .55f}}},
                             {15,
                              .94f,
                              {{1.36f, .88f, .49f},
                               {.52f, .50f, .60f},
                               {.78f, .60f, .45f},
                               {.23f, .37f, .65f},
                               {.068f, .168f, .43f},
                               {1.0f, .58f, .25f},
                               {.92f, .65f, .42f},
                               {.40f, .45f, .58f},
                               {.62f, .67f, .79f},
                               {.30f, .25f, .215f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.25f, .98f, .76f},
                               {.40f, .41f, .51f},
                               {.95f, .55f, .22f},
                               {2.75f, 1.72f, .95f}}},
                             {30,
                              .94f,
                              {{1.30f, .88f, .50f},
                               {.52f, .53f, .64f},
                               {.78f, .60f, .44f},
                               {.23f, .38f, .66f},
                               {.070f, .175f, .44f},
                               {1.0f, .58f, .25f},
                               {.90f, .65f, .43f},
                               {.40f, .46f, .60f},
                               {.64f, .70f, .82f},
                               {.31f, .26f, .22f},
                               {.17f, .12f, .075f},
                               {.125f, .085f, .055f},
                               {1.16f, .98f, .82f},
                               {.40f, .42f, .52f},
                               {.95f, .55f, .22f},
                               {2.62f, 1.80f, 1.10f}}},
                             {62,
                              .84f,
                              {{.86f, .92f, 1.0f},
                               {.66f, .76f, .92f},
                               {.42f, .58f, .86f},
                               {.27f, .46f, .80f},
                               {.075f, .20f, .52f},
                               {.55f, .50f, .42f},
                               {.62f, .70f, .80f},
                               {.50f, .62f, .80f},
                               {.72f, .82f, .98f},
                               {.40f, .38f, .35f},
                               {.10f, .09f, .08f},
                               {.11f, .10f, .085f},
                               {1.20f, 1.18f, 1.15f},
                               {.52f, .56f, .64f},
                               {.3f, .28f, .24f},
                               {2.62f, 2.32f, 1.94f}}}};

struct Light {
  vec3 p, c;
  float r;
  vec3 d;
  float cone;
};  // point light when cone is 0, else a spot along d with cos half-angle cone
struct FrameU {
  mat4 sh[4];
  vec4 pal[18], pud[16], rip[8];
  vec4 sunT, sunC, sky, moon, envA, envB, grid, fog, rainP;
  mat4 rainM;
};  // the shaders' Frame block, std140

struct Renderer {
  static const int SM = 2048, CASC = 4, GRID = 96, LMAX = 480, DMAX = 80;
  static constexpr float CELL = 7;  // shadow map size and cascades, light grid cells and their size in metres, lights and bent vehicles per frame
  Prog scene[FM_N], low[FM_N], depth, depthCut, sky, part, rainP, linz, ssr, ssrMix, air, copy, meter, ao, blur, down, up, post, ui;
  GpuMesh dyn;
  std::vector<const GpuMesh *> statics, glassy;
  struct Fade {
    const GpuMesh *m;
    float k;
    bool rest;
  };
  std::vector<Fade> fades;  // fades: pairs of meshes changing places in the main view. The first covers k of each pixel's samples, the other the rest
  std::vector<Light> lights;
  int statVer = 0;
  GLuint noise = 0, wear = 0, wave = 0, atlas = 0, font = 0, words = 0, emptyVao = 0, ubo = 0, ivb = 0, defTex = 0, leaf = 0, lDat = 0, lIdx = 0, smTex = 0,
         smFb[CASC] = {}, keepTex = 0, keepFb[2] = {}, roofTex = 0, roofFb = 0;
  int W = 0, H = 0;
  GLuint msFb = 0, msCol = 0, msDep = 0;
  static const int BL = 5;
  Target hdr, refl, zT, ssrT, aoT, aoB, airT, eyeT, bloom[BL];
  vec3 lastEye{1e9f, 0, 0};
  float lastHour = -9, lastT = 0;
  GLuint partVao = 0, partVb = 0, uiVao = 0, uiVb = 0;
  vec3 sun{0, 1, 0}, sunCol, shSun{0, 0, 0};
  float exposure = .94f, scale = 1;
  std::vector<Puddle> pud;
  vec4 rip[8];
  const float nearZ = .16f, farZ = 6000;
  FrameU fr;
  std::vector<PartV> parts;
  struct Inst {
    const GpuMesh *m;
    mat4 x;
    vec4 tint;
    int def, thin;
  };
  std::vector<Inst> insts;
  int thin = 0;  // thin: how many of a pixel's four samples to leave out, for things that stand in the way of the camera
  // Queue a mesh for this frame. tint.rgb multiplies car paint (tint.w > 0 turns it on); def is a row of the deformation texture, or -1.
  void inst(const GpuMesh *m, const mat4 &x, vec4 tint = {1, 1, 1, 0}, int def = -1) { insts.push_back({m, x, tint, def, thin}); }
  // Uploads one vehicle's lattice for this frame (displacement of each node in the body frame, metres; node (i, j, k) is at index (i * LY + j) * LZ + k) and
  // returns the row to pass to inst(), or -1 when the frame is full.
  std::vector<vec4> defs;
  int defN = 0;
  int defRow(vec3 half, float cy, const vec3 *d) {
    if (defN >= DMAX) return -1;
    vec4 *o = &defs[defN * (LN + 1)];
    for (int i = 0; i < LN; i++) o[i] = {d[i].x, d[i].y, d[i].z, 0};
    o[LN] = {half.x, half.y, half.z, cy};
    return defN++;
  }
  // Queue a light for this frame. col: linear light on a surface close to it (1 is a pool under a street lamp, daylight is about 3; it falls to a third a
  // quarter of the way out). r: reach in metres. d, cone: spot direction and cosine of its half angle; leave out for a point light.
  void light(vec3 p, vec3 col, float r, vec3 d = {0, 0, 0}, float cone = 0) { lights.push_back({p, col, r, d, cone}); }

  std::vector<vec3> bulbs;
  void lamp(vec3 p) { bulbs.push_back(p); }  // the standard sodium street lamp; p: its bulb
  void lampLights(vec3 eye) {
    for (vec3 p : bulbs)
      if (float k = smooth(185, 125, len(flat(p - eye))) * smooth(.22f, .60f, gEnv.night()); k > 0) light(p, vec3{2.5f, 1.43f, .60f} * k, 22, {0, -1, 0}, .26f);
    bulbs.clear();
  }  // farther away lampGlow in the shaders takes over

  void init(const std::function<void(float)> &show) {  // show: told now and then how far it has come, 0 .. 1 of the whole start
    static const char *fam[FM_N] = {"P_BASE", "P_GROUND", "P_WALL", "P_RICH", "P_CUT", "P_PANE"};
    for (int f = 0; f < FM_N; f++) {
      std::string d = std::string("#define COLOUR\n#define ") + fam[f] + "\n" + (f == FM_CUT ? LEAF_GLSL : "");
      scene[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d);
      if (f != FM_PANE) low[f] = makeProg(fam[f], VS_SCENE, FS_SCENE, d + "#define LOW\n#define MIRROR\n");
      show(.1f + .05f * (f + 1));
    }
    depth = makeProg("depth", VS_SCENE, "void main(){}", "", false, false);
    depthCut = makeProg("depth cut-out", VS_SCENE, FS_DEPTH, std::string("#define CUTDEPTH\n") + LEAF_GLSL, false, false);
    sky = makeProg("sky", VS_FULL, FS_SKY);
    part = makeProg("particles", VS_PART, FS_PART, "", true);
    rainP = makeProg("rain", VS_RAIN, FS_RAIN, "", true);
    linz = makeProg("depth resolve", VS_FULL, FS_LINZ);
    ssr = makeProg("reflections", VS_FULL, FS_SSR);
    ssrMix = makeProg("reflection mix", VS_FULL, FS_SSRMIX);
    air = makeProg("air light", VS_FULL, FS_AIR);
    copy = makeProg("copy", VS_FULL, FS_COPY);
    meter = makeProg("exposure meter", VS_FULL, FS_METER);
    ao = makeProg("ao", VS_FULL, FS_AO);
    blur = makeProg("blur", VS_FULL, FS_BLUR);
    down = makeProg("down", VS_FULL, FS_DOWN);
    up = makeProg("up", VS_FULL, FS_UP);
    post = makeProg("post", VS_FULL, FS_POST);
    ui = makeProg("ui", VS_UI, FS_UI, "", false, false);
    glGenVertexArrays(1, &emptyVao);
    makeWear();
    makeWaves();
    makeLeaves();
    glGenBuffers(1, &ubo);
    glGenBuffers(1, &ivb);
    auto depthArray = [&](GLuint &t, GLuint *fb, int n, bool cmp) {
      glGenTextures(1, &t);
      glBindTexture(GL_TEXTURE_2D_ARRAY, t);
      glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, SM, SM, n, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
      GLenum f = cmp ? GL_LINEAR : GL_NEAREST;
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, f);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      if (cmp) {
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
      }
      glGenFramebuffers(n, fb);
      for (int i = 0; i < n; i++) {
        glBindFramebuffer(GL_FRAMEBUFFER, fb[i]);
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, t, 0, i);
        glDrawBuffer(GL_NONE);
        glReadBuffer(GL_NONE);
        glClear(GL_DEPTH_BUFFER_BIT);
      }
    };
    depthArray(smTex, smFb, CASC, true);
    depthArray(keepTex, keepFb, 2, false);
    roofTex = makeTex(512, 512, GL_DEPTH_COMPONENT24, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
    glGenFramebuffers(1, &roofFb);
    glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, roofTex, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    defs.resize(DMAX * (LN + 1));
    defTex = makeTex(LN + 1, DMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, defs.data(), false);
    lDat = makeTex(3, LMAX, GL_RGBA32F, GL_RGBA, GL_FLOAT, nullptr, false);
    lIdx = makeTex(GRID * 4, GRID, GL_RGBA16UI, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, nullptr, false);
    glGenVertexArrays(1, &partVao);
    glGenBuffers(1, &partVb);
    glBindVertexArray(partVao);
    glBindBuffer(GL_ARRAY_BUFFER, partVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, 0, sizeof(PartV), (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(PartV), (void *)16);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, 0, sizeof(PartV), (void *)20);
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 2, GL_FLOAT, 0, sizeof(PartV), (void *)28);
    glGenVertexArrays(1, &uiVao);
    glGenBuffers(1, &uiVb);
    glBindVertexArray(uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, uiVb);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, 0, 32, (void *)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, 0, 32, (void *)8);
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_FLOAT, 0, 32, (void *)16);
  }
  void makeNoise() {  // R,G: tiling fbm   B: fine grain   A: fbm for cracks
    const int N = 512;
    std::vector<uint16_t> px(N * N * 4);
    Rng r(5);
    std::vector<float> g(N * N * 4);
    auto b16 = [](float v) { return (uint16_t)(sat(v) * 65535 + .5f); };  // 16 bits, or the broad layers would show steps
    auto layer = [&](int ch, int f, float amp) {
      std::vector<float> l(f * f);
      for (auto &v : l) v = r.f();
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float u = (float)x * f / N, v = (float)y * f / N;
          int a = (int)u, b = (int)v;
          u -= a;
          v -= b;
          u = u * u * (3 - 2 * u);
          v = v * v * (3 - 2 * v);
          float t = lerp(lerp(l[b * f + a], l[b * f + (a + 1) % f], u), lerp(l[(b + 1) % f * f + a], l[(b + 1) % f * f + (a + 1) % f], u), v);
          g[(y * N + x) * 4 + ch] += t * amp;
        }
    };
    for (int c : {0, 1, 3}) {
      float a = .5f;
      for (int f = 8; f <= 256; f *= 2) {
        layer(c, f, a);
        a *= .5f;
      }
    }
    for (int i = 0; i < N * N; i++) {
      for (int c : {0, 1, 3}) px[i * 4 + c] = b16((g[i * 4 + c] / .984f - .5f) * 1.5f + .5f);
    }
    std::vector<float> w(N * N), b(N * N);
    for (auto &v : w) v = r.f() - .5f;  // grain with its low frequencies removed, so tiling never shows as bands
    for (int pass = 0; pass < 2; pass++) {
      const auto &src = pass ? b : w;
      std::vector<float> t(N * N);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          float sum = 0;
          for (int k = -3; k <= 3; k++) sum += pass ? src[((y + k) & (N - 1)) * N + x] : src[y * N + ((x + k) & (N - 1))];
          t[y * N + x] = sum / 7;
        }
      b.swap(t);
    }
    for (int i = 0; i < N * N; i++) px[i * 4 + 2] = b16(w[i] - b[i] + .5f);
    noise = makeTex(N, N, GL_RGBA16, GL_RGBA, GL_UNSIGNED_SHORT, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWear() {  // tiling road wear, 12 m across.  R: cracks  G: tar sealant  B: alligator cracking  A: drips
    const int N = 2048;
    const float S = N / 12.f;
    std::vector<uint8_t> px((size_t)N * N * 4, 0);
    Rng r(41);
    auto dab = [&](float x, float y, float rad, int ch, float v) {
      int q = (int)ceilf(rad + .5f), ix = (int)floorf(x), iy = (int)floorf(y);
      for (int j = -q; j <= q; j++)
        for (int i = -q; i <= q; i++) {
          float dx = ix + i + .5f - x, dy = iy + j + .5f - y, a = sat(rad + .5f - sqrtf(dx * dx + dy * dy)) * v;
          uint8_t &o = px[((size_t)((iy + j) & (N - 1)) * N + ((ix + i) & (N - 1))) * 4 + ch];
          o = std::max(o, MB::b8(a));
        }
    };
    std::function<void(float, float, float, float, float, int)> crack = [&](float x, float y, float dir, float L, float w,
                                                                            int depth) {  // jagged walk with side branches, tapering out
      float a = dir, k = 1;
      for (float s = 0; s < L; s += 1) {
        if (r.chance(.22f)) a += r.r(-.75f, .75f);
        a += (dir - a) * .07f;
        dir += r.r(-.012f, .012f);
        if (r.chance(.03f)) k = r.r(.35f, 1.25f);
        x += cosf(a);
        y += sinf(a);
        dab(x, y, w * k * (1 - .7f * s / L), 0, .95f);
        if (depth < 2 && r.chance(.0035f)) crack(x, y, dir + (r.chance(.5f) ? 1 : -1) * r.r(.5f, 1.3f), L * r.r(.10f, .32f), w * .75f, depth + 1);
      }
    };
    for (int i = 0; i < 17; i++) crack(r.r(0, N), r.r(0, N), (r.chance(.6f) ? 0 : PI / 2) + r.r(-.35f, .35f), S * r.r(2.5f, 9), r.r(.7f, 1.35f), 0);
    for (int i = 0; i < 7; i++) {
      float x = r.r(0, N), y = r.r(0, N), d = r.r(0, TAU), a = d, w = r.r(3.2f, 4.6f), k = 1, L = S * r.r(2, 6);
      for (float s = 0; s < L; s += 1.5f) {
        a += r.r(-.09f, .09f) + (d - a) * .012f;
        k = clampf(k + r.r(-.05f, .05f), .7f, 1.25f);
        x += cosf(a) * 1.5f;
        y += sinf(a) * 1.5f;
        dab(x, y, w * k * smooth(0, 30, std::min(s, L - s)), 1, 1);
      }
    }
    const int C = 80;
    std::vector<vec2> P(C * C);
    for (int i = 0; i < C * C; i++) P[i] = {(i % C + r.r(.12f, .88f)) * N / C, (i / C + r.r(.12f, .88f)) * N / C};
    for (int j = 0; j < C; j++)
      for (int i = 0; i < C; i++)
        for (int e = 0; e < 2; e++) {
          if (r.chance(.13f)) continue;
          int i2 = i + (e == 0), j2 = j + (e == 1);
          vec2 a = P[j * C + i], b = P[(j2 % C) * C + i2 % C];
          if (i2 == C) b.x += N;
          if (j2 == C) b.y += N;
          vec2 m = (a + b) * .5f + vec2{r.r(-4, 4), r.r(-4, 4)};
          float w = r.r(.45f, 1.0f);
          for (int h = 0; h < 2; h++) {
            vec2 u = h ? m : a, v = h ? b : m;
            float L = len(v - u);
            for (float s = 0; s < L; s += 1) {
              vec2 q = u + (v - u) * (s / L);
              dab(q.x, q.y, w, 2, .9f);
            }
          }
        }
    for (int i = 0; i < 34; i++) {
      float x = r.r(0, N), y = r.r(0, N), sp = r.r(8, 60);
      for (int k = r.i(26) + 4; k > 0; k--) {
        float a = r.r(0, TAU), d = sp * r.f();
        dab(x + cosf(a) * d, y + sinf(a) * d, r.r(.8f, 5.5f) * (1 - .6f * d / sp), 3, r.r(.25f, .8f));
      }
    }
    wear = makeTex(N, N, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, px.data(), true, GL_REPEAT);
    mips();
  }
  void makeWaves() {  // tiling wind waves. RG: slope  B: slope squared, so that mip levels know how rough the water inside a pixel is  A: height
    const int N = 256;
    std::vector<float> g((size_t)N * N * 4, 0);
    Rng r(99);
    struct Wv {
      int a, b;
      float ph, amp;
    };
    std::vector<Wv> w;
    for (int i = 0; i < 46; i++) {
      float k = 1.5f * powf(1.075f, (float)i), t = r.r(-1.15f, 1.15f);
      Wv q{(int)lrintf(k * cosf(t)), (int)lrintf(k * sinf(t)), r.r(0, TAU), 0};
      float kk = sqrtf((float)(q.a * q.a + q.b * q.b));
      if (kk < 1) continue;
      q.amp = .085f / (kk * powf(kk, .12f));
      w.push_back(q);
    }
    std::vector<float> sn(N), cs(N);
    for (int i = 0; i < N; i++) {
      sn[i] = sinf(TAU * i / N);
      cs[i] = cosf(TAU * i / N);
    }
    for (auto &q : w) {
      float sp = sinf(q.ph), cp = cosf(q.ph);
      for (int y = 0; y < N; y++)
        for (int x = 0; x < N; x++) {
          int k = ((q.a * x + q.b * y) % N + N) % N;
          float s = sn[k] * cp + cs[k] * sp, c = cs[k] * cp - sn[k] * sp;
          float *o = &g[((size_t)y * N + x) * 4];
          o[0] += q.amp * q.a * c;
          o[1] += q.amp * q.b * c;
          o[3] += q.amp * s;
        }
    }
    for (size_t i = 0; i < g.size(); i += 4) {
      g[i + 2] = g[i] * g[i] + g[i + 1] * g[i + 1];
      g[i + 3] = sat(g[i + 3] * 1.4f + .5f);
    }
    wave = makeTex(N, N, GL_RGBA16F, GL_RGBA, GL_FLOAT, g.data(), true, GL_REPEAT);
    mips();
  }
  void makeLeaves() {  // R: light and shade on each leaf  G: its hue  B: how near the front it lies  A: cover. See LEAF_GLSL for the layers
    const int N = 512, K = 5;
    std::vector<vec4> px((size_t)N * N);
    std::vector<uint8_t> out;
    glGenTextures(1, &leaf);
    glBindTexture(GL_TEXTURE_2D_ARRAY, leaf);
    for (int l = 0, n = N; n; l++, n /= 2) glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_RGBA8, n, n, K, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 4);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    for (int k = 0; k < K; k++) {
      Rng r(77 + k);
      std::fill(px.begin(), px.end(), vec4{0, 0, 0, 0});
      auto one = [&](float cx, float cy, float a, float L, float w, float tone, float hue,
                     float front) {  // a pointed oval from its stalk at (cx, cy), one half in shade, with a pale midrib
        cx *= N;
        cy *= N;
        L *= N;
        w *= N;
        float c = cosf(a), s = sinf(a);
        int x0 = (int)floorf(cx + std::min(0.f, c * L) - w), x1 = (int)ceilf(cx + std::max(0.f, c * L) + w), y0 = (int)floorf(cy + std::min(0.f, s * L) - w),
            y1 = (int)ceilf(cy + std::max(0.f, s * L) + w);
        for (int y = y0; y <= y1; y++)
          for (int x = x0; x <= x1; x++) {
            float dx = x + .5f - cx, dy = y + .5f - cy, u = (dx * c + dy * s) / L, v = dy * c - dx * s;
            if (u <= 0 || u >= 1) continue;
            float cov = sat(w * powf(sinf(PI * powf(u, .72f)), .85f) - fabsf(v) + .5f);
            if (cov <= 0) continue;
            vec4 &o = px[(size_t)(y & (N - 1)) * N + (x & (N - 1))];
            float t = tone * (v > 0 ? 1.f : .74f) * (1 + .22f * sat(1 - fabsf(v) / (w * .16f + .4f)) - .12f * u);
            o = {lerp(o.x, t, cov), lerp(o.y, hue, cov), lerp(o.z, front, cov), std::max(o.w, cov)};
          }
      };
      auto twig = [&](int n, float size, float R0) {
        float ph = r.r(0, 9);
        for (int i = 0; i < n; i++) {
          float t = r.r(0, TAU), q = R0 * powf(r.f(), .56f) * (.74f + .20f * sinf(t * 3 + ph) + .20f * sinf(t * 7 + ph * 2)), k_ = size * r.r(.8f, 1.2f);
          one(.5f + cosf(t) * q, .5f + sinf(t) * q, t + r.r(-1.1f, 1.1f), k_, k_ * r.r(.25f, .33f), r.r(.42f, .92f), r.f(), (float)i / n);
        }
      };
      if (k == 0)
        twig(300, .078f, .43f);
      else if (k == 1)
        twig(84, .150f, .35f);
      else if (k == 2)
        for (int i = 0; i < 760; i++) {
          float q = .115f * r.r(.8f, 1.2f);
          one(r.f(), r.f(), r.r(0, TAU), q, q * r.r(.25f, .33f), r.r(.40f, .92f), r.f(), i / 760.f);
        }
      else if (k == 3)
        for (int c = 0; c < 46; c++) {
          float t = r.r(0, TAU), q = .37f * powf(r.f(), .55f), x = .5f + cosf(t) * q, y = .5f + sinf(t) * q, R0 = r.r(.055f, .095f),
                up = .62f + .30f * (y - .3f), h = r.f();
          for (int i = 0; i < 70; i++) {
            float a = r.r(0, TAU), d = R0 * sqrtf(r.f()), k_ = r.r(.026f, .038f);
            one(x + cosf(a) * d, y + sinf(a) * d, r.r(0, TAU), k_, k_ * .36f, sat(up + .34f * sinf(a) * d / R0 + r.r(-.12f, .12f)), lerp(h, r.f(), .4f),
                c / 46.f);
          }
        }  // y runs up a crown, so its top is lit and its underside dark
      else
        for (int i = 0; i < 17; i++) {
          float q = r.r(.13f, .20f);
          one(r.r(.14f, .86f), r.r(.14f, .86f), r.r(0, TAU), q, q * r.r(.27f, .36f), r.r(.45f, .92f), r.f(), 1);
        }
      vec4 mean{0, 0, 0, 0};
      float cov = 0;
      for (vec4 &q : px) {
        mean.x += q.x * q.w;
        mean.y += q.y * q.w;
        mean.z += q.z * q.w;
        mean.w += q.w;
        cov += q.w > .5f;
      }
      mean = {mean.x / mean.w, mean.y / mean.w, mean.z / mean.w, 0};
      cov /= N * N;
      std::vector<vec4> a = px, b;
      for (vec4 &q : a) q = {q.x * q.w, q.y * q.w, q.z * q.w, q.w};
      for (int l = 0, n = N; n; l++, n /= 2) {  // smaller copies keep the same share of cover, so that trees do not thin out with distance
        if (l) {
          b.assign((size_t)n * n, vec4{0, 0, 0, 0});
          for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++)
              for (int e = 0; e < 4; e++) {
                const vec4 &q = a[(size_t)(y * 2 + (e >> 1)) * n * 2 + x * 2 + (e & 1)];
                vec4 &o = b[(size_t)y * n + x];
                o = {o.x + q.x * .25f, o.y + q.y * .25f, o.z + q.z * .25f, o.w + q.w * .25f};
              }
          a.swap(b);
        }
        float lo = .5f, hi = 6;
        for (int i = 0; i < 12 && l; i++) {
          float m = (lo + hi) * .5f, c = 0;
          for (auto &q : a) c += q.w * m > .5f;
          (c / (n * n) < cov ? lo : hi) = m;
        }
        float sc = l ? lo : 1;
        out.resize((size_t)n * n * 4);
        for (int i = 0; i < n * n; i++) {
          const vec4 &q = a[i];
          float w = q.w > 1e-3f ? 1 / q.w : 0;
          vec4 o = w > 0 ? vec4{q.x * w, q.y * w, q.z * w, q.w * sc} : mean;
          out[i * 4] = MB::b8(o.x);
          out[i * 4 + 1] = MB::b8(o.y);
          out[i * 4 + 2] = MB::b8(o.z);
          out[i * 4 + 3] = MB::b8(o.w);
        }
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, l, 0, 0, k, n, n, 1, GL_RGBA, GL_UNSIGNED_BYTE, out.data());
      }
    }
  }
  // Height of the mirror plane: the street, the raised park or the fountain pool, whichever water is closest in view.
  float mirrorPlane(vec3 eye, vec3 fwd) const {
    float best = 1e9f, y = 0;
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.2f : q.r, dx = std::max(0.f, fabsf(q.x - eye.x) - r), dz = std::max(0.f, fabsf(q.z - eye.z) - r * q.sq), d = dx * dx + dz * dz;
      if ((q.x - eye.x) * fwd.x + (q.z - eye.z) * fwd.z < -r) d += 900;
      if (d < best) {
        best = d;
        y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f;
      }
    }
    return y;
  }
  // Screen rectangle, in mirror-texture pixels, that covers the skate block's visible puddles. Returns false when there are none within sight.
  bool mirrorRect(const mat4 &VP, vec3 eye, int *rc) const {
    float x0 = 1, y0 = 1, x1 = -1, y1 = -1;
    Cull cu(VP, true);
    for (auto &q : pud) {
      bool pool = q.r < .1f;
      float r = pool ? 3.4f : q.r * 1.1f, y = pool ? .42f : fabsf(q.z) < 6 ? 0.f : .14f, hz = pool ? r : r * q.sq;
      if (fabsf(q.x - eye.x) + fabsf(q.z - eye.z) > 95 || eye.y > 30 || cu.out({q.x, y, q.z}, {r, .05f, hz})) continue;
      for (int i = 0; i < 4; i++) {
        vec3 p{q.x + (i & 1 ? r : -r), y, q.z + (i & 2 ? hz : -hz)};
        float w = VP.m[3] * p.x + VP.m[7] * p.y + VP.m[11] * p.z + VP.m[15];
        if (w < .2f) {
          x0 = y0 = -1;
          x1 = y1 = 1;
          break;
        }
        vec3 c = xform(VP, p) / w;
        x0 = std::min(x0, c.x);
        x1 = std::max(x1, c.x);
        y0 = std::min(y0, c.y);
        y1 = std::max(y1, c.y);
      }
    }
    x0 = clampf(x0 - .06f, -1, 1);
    y0 = clampf(y0 - .10f, -1, 1);
    x1 = clampf(x1 + .06f, -1, 1);
    y1 = clampf(y1 + .10f, -1, 1);
    if (x1 <= x0 || y1 <= y0) return false;
    rc[0] = (int)((x0 * .5f + .5f) * refl.w);
    rc[1] = (int)((y0 * .5f + .5f) * refl.h);
    rc[2] = (int)((x1 - x0) * .5f * refl.w) + 1;
    rc[3] = (int)((y1 - y0) * .5f * refl.h) + 1;
    return true;
  }
  static Target makeTarget(int w, int h, GLenum fmt, bool dep) {
    Target t;
    t.w = w;
    t.h = h;
    glGenFramebuffers(1, &t.fb);
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    t.tex = makeTex(w, h, fmt, GL_RGBA, GL_FLOAT, nullptr);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.tex, 0);
    if (dep) {
      t.depth = makeTex(w, h, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr, false);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.depth, 0);
    }
    return t;
  }
  static void freeTarget(Target &t) {
    if (t.fb) {
      glDeleteFramebuffers(1, &t.fb);
      glDeleteTextures(1, &t.tex);
      if (t.depth) glDeleteTextures(1, &t.depth);
    }
    t = Target();
  }
  void resize(int w, int h) {
    if (w == W && h == H) return;
    W = w;
    H = h;
    if (msFb) {
      glDeleteFramebuffers(1, &msFb);
      glDeleteRenderbuffers(1, &msCol);
      glDeleteTextures(1, &msDep);
    }
    glGenFramebuffers(1, &msFb);
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
    glGenRenderbuffers(1, &msCol);
    glBindRenderbuffer(GL_RENDERBUFFER, msCol);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA16F, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, msCol);
    glGenTextures(1, &msDep);
    glBindTexture(GL_TEXTURE_2D_MULTISAMPLE, msDep);
    glTexImage2DMultisample(GL_TEXTURE_2D_MULTISAMPLE, 4, GL_DEPTH_COMPONENT32F, w, h, GL_TRUE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D_MULTISAMPLE, msDep,
                           0);  // a texture, so the post passes can read depth without a resolve
    for (Target *t : {&hdr, &refl, &zT, &ssrT, &aoT, &aoB, &airT}) freeTarget(*t);
    for (auto &b : bloom) freeTarget(b);
    int hw = std::max(1, w / 2), hh = std::max(1, h / 2);
    hdr = makeTarget(w, h, GL_RGBA16F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 5);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    airT = makeTarget(std::max(1, w / 2), std::max(1, h / 2), GL_R11F_G11F_B10F, false);
    if (!eyeT.fb) eyeT = makeTarget(1, 1, GL_RGBA16F, false), lastHour = -9;
    refl = makeTarget(hw, hh, GL_RGBA16F, true);
    zT = makeTarget(hw, hh, GL_R32F, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    ssrT = makeTarget(hw, hh, GL_RGBA16F, false);
    aoT = makeTarget(hw, hh, GL_RG16F, false);
    aoB = makeTarget(hw, hh, GL_RG8, false);
    int bw = w / 2, bh = h / 2;
    for (auto &b : bloom) {
      bw = std::max(1, bw / 2);
      bh = std::max(1, bh / 2);
      b = makeTarget(bw, bh, GL_R11F_G11F_B10F, false);
    }
  }
  static void tex(int u, GLenum t, GLuint id) {
    glActiveTexture(GL_TEXTURE0 + u);
    glBindTexture(t, id);
  }
  static void common(Prog &p, vec3 cam, float w, float h) {
    p.use();
    p.v3("uCam", cam);
    p.v2("uRes", w, h);
  }
  void full(Target &t) {
    glBindFramebuffer(GL_FRAMEBUFFER, t.fb);
    glViewport(0, 0, t.w, t.h);
    glBindVertexArray(emptyVao);
  }

  // ---- light and weather of this moment -----------------------------------
  static float byHour(const float (*k)[2], int n, float h) {
    for (int i = 1; i < n; i++)
      if (h < k[i][0]) return lerp(k[i - 1][1], k[i][1], (h - k[i - 1][0]) / (k[i][0] - k[i - 1][0]));
    return k[n - 1][1];
  }
  void environment() {
    const float hr = fmodf(gEnv.hour + 48, 24.f), rain = sat(gEnv.rain), fog = sat(gEnv.fog), nt = gEnv.night(), grey = sat(rain * 1.4f);
    vec3 s = Env::orb(hr, 15), mo = Env::orb(hr + 11, -8), c[PA_N];
    float e = asinf(s.y) * 180 / PI, ex;
    const int NK = (int)(sizeof SKY / sizeof *SKY);
    int k = 1;
    while (k + 1 < NK && SKY[k].e < e) k++;
    float t = sat((e - SKY[k - 1].e) / (SKY[k].e - SKY[k - 1].e));
    for (int i = 0; i < PA_N; i++) c[i] = lerp(SKY[k - 1].c[i], SKY[k].c[i], t);
    ex = lerp(SKY[k - 1].exp, SKY[k].exp, t);
    auto lum = [](vec3 v) { return v.x * .25f + v.y * .66f + v.z * .09f; };
    float L = lum(c[PA_HOR2]) * .8f + lum(c[PA_ZEN]) * .3f;
    vec3 g = lerp(vec3{.93f, 1, 1.09f} * L, vec3{.082f, .067f, .060f}, nt);
    for (int i : {PA_HOR, PA_HOR2}) c[i] = lerp(c[i], g, grey * .92f);
    for (int i : {PA_MID, PA_MID2}) c[i] = lerp(c[i], g * .82f, grey * .92f);
    c[PA_ZEN] = lerp(c[PA_ZEN], g * .62f, grey * .92f);
    for (int i : {PA_HAZE, PA_HAZE2}) c[i] = lerp(c[i], g * .86f, std::max(grey * .92f, fog));
    for (int i : {PA_GLOW, PA_SIDE, PA_BACK, PA_RIM})
      c[i] *= 1 - .93f * grey;  // an overcast flattens everything towards grey; at night it throws the light of the city back
    c[PA_CLOUD] = lerp(c[PA_CLOUD], g * .86f, grey);
    c[PA_CLOUD2] = lerp(c[PA_CLOUD2], g * .50f, grey);
    c[PA_UP] = lerp(c[PA_UP], lerp(vec3{.95f, 1, 1.05f} * (lum(c[PA_UP]) * .80f), vec3{.112f, .098f, .094f}, nt), grey);
    c[PA_DOWN] = lerp(c[PA_DOWN], vec3{1, 1, 1} * (lum(c[PA_DOWN]) * lerp(.75f, 1.2f, nt)), grey);
    ex *= 1 + .20f * grey;
    bool moon = e < -2.5f;
    float mi = smooth(-3, -10, e) * smooth(.02f, .2f, mo.y) * (1 - .9f * grey);
    sun = moon ? mo : s;
    sunCol = moon ? vec3{.105f, .14f, .22f} * mi : c[PA_SUN] * (smooth(-1.5f, 2.f, e) * (1 - .97f * grey) * (1 - .7f * fog));
    exposure = ex;
    static const float HM[][2] = {{0, .30f},  {2, .13f},     {4.5f, .06f},  {6.5f, .30f},  {8, .28f}, {10, .16f},
                                  {15, .18f}, {17.1f, .34f}, {19.5f, .60f}, {21.5f, .62f}, {24, .30f}},
                       OF[][2] = {{0, .17f},  {3, .10f},  {5.5f, .12f}, {8, .55f}, {16, .55f},
                                  {18, .72f}, {20, .52f}, {22, .30f},   {24, .17f}};  // share of windows lit through the day: homes, offices
    for (int i = 0; i < PA_SUN; i++) fr.pal[i] = {c[i].x, c[i].y, c[i].z, 0};
    vec3 d = c[PA_SUN] * 8.f * smooth(-3, 0, e);
    fr.pal[15] = {d.x, d.y, d.z, 0};
    float day = lum(c[PA_UP]) / .70f, gain = .94f / ex * lerp(1, 1.2f, nt);
    fr.pal[16] = {.16f * day + .012f, .145f * day + .008f, .135f * day + .005f, day};
    fr.pal[17] = {.62f * gain, .36f * gain, .155f * gain, hr};
    fr.sunT = {sun.x, sun.y, sun.z, gTime};
    fr.sunC = {sunCol.x, sunCol.y, sunCol.z, ex};
    fr.sky = {s.x, s.y, s.z, smooth(-5, -14, e) * (1 - grey)};
    fr.moon = {mo.x, mo.y, mo.z, smooth(-1, -9, e) * smooth(-.01f, .06f, mo.y) * (1 - .97f * grey)};
    fr.envA = {nt, sat(gEnv.wet), rain, byHour(HM, 11, hr)};
    fr.envB = {byHour(OF, 9, hr), gain, grey, (float)std::min<int>(16, (int)pud.size())};
    fr.fog = {.00017f + .00005f * smooth(35, 8, fabsf(e)) + .0010f * rain * rain + .009f * fog * fog, 200,
              .05f + .05f * smooth(45, 10, fabsf(e)) + .15f * rain + .3f * fog, sat(.35f * rain + fog)};
    for (int i = 0; i < 16; i++) fr.pud[i] = i < (int)pud.size() ? vec4{pud[i].x, pud[i].z, pud[i].r, pud[i].sq} : vec4{};
    for (int i = 0; i < 8; i++) fr.rip[i] = rip[i];
  }
  // Lights go into a texture, and each 7 m cell of a grid around the camera lists the ones that reach it.
  void gridLights(vec3 eye) {
    const float R = CELL * GRID * .5f;
    float x0 = floorf(eye.x / CELL) * CELL - R, z0 = floorf(eye.z / CELL) * CELL - R;
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> ord;
    ord.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      Light &l = lights[i];
      float d = len(vec3{l.p.x - eye.x, 0, l.p.z - eye.z}), f = 1 - smooth(R * .72f, R * .93f, d);
      if (f <= 0 || l.r <= 0) continue;
      l.c *= f;
      ord.push_back({d / l.r, i});
    }
    if (ord.size() > (size_t)LMAX) {
      std::nth_element(ord.begin(), ord.begin() + LMAX, ord.end(), [](const Q &a, const Q &b) { return a.k < b.k; });
      ord.resize(LMAX);
    }
    fr.grid = {x0, z0, 1 / CELL, (float)ord.size()};
    if (ord.empty()) return;
    static std::vector<vec4> dat;
    dat.assign((size_t)LMAX * 3, vec4{});
    struct Slot {
      float k;
      uint16_t i;
    };
    static std::vector<Slot> cell;
    static std::vector<uint8_t> cnt;
    cell.resize((size_t)GRID * GRID * 16);
    cnt.assign((size_t)GRID * GRID, 0);
    for (int n = 0; n < (int)ord.size(); n++) {
      const Light &l = lights[ord[n].i];
      bool spot = l.cone > 0;
      vec3 dir = spot ? norm(l.d) : vec3{0, -1, 0};
      vec3 c = l.c * fr.envB.y;
      dat[n * 3] = {l.p.x, l.p.y, l.p.z, 1 / (l.r * l.r)};
      dat[n * 3 + 1] = {c.x, c.y, c.z, spot ? l.cone : 0};
      dat[n * 3 + 2] = {dir.x, dir.y, dir.z, spot && fabsf(dir.y) < .3f ? 1.f : 0.f};
      float pw = c.x + c.y + c.z, sn = spot ? sqrtf(std::max(0.f, 1 - l.cone * l.cone)) : 0, fl = sqrtf(dir.x * dir.x + dir.z * dir.z);
      int a0 = std::max(0, (int)((l.p.x - l.r - x0) / CELL)), a1 = std::min(GRID - 1, (int)((l.p.x + l.r - x0) / CELL)),
          b0 = std::max(0, (int)((l.p.z - l.r - z0) / CELL)), b1 = std::min(GRID - 1, (int)((l.p.z + l.r - z0) / CELL));
      for (int b = b0; b <= b1; b++)
        for (int a = a0; a <= a1; a++) {
          float cx = x0 + (a + .5f) * CELL - l.p.x, cz = z0 + (b + .5f) * CELL - l.p.z, d = sqrtf(cx * cx + cz * cz), m = CELL * .71f;
          if (d > l.r + m) continue;
          if (spot && fl > .6f && d > m) {
            float along = (cx * dir.x + cz * dir.z) / fl, off = fabsf(cx * dir.z - cz * dir.x) / fl;
            if (along < -m || (off - m) * l.cone > (along + m) * sn * 1.05f) continue;
          }  // cells beside a headlight's cone
          float q = std::max(0.f, d - m) / l.r, k = pw * (1 - q * q) / (1 + 7 * q * q);
          int ci = b * GRID + a;
          Slot *s = &cell[(size_t)ci * 16];
          int nn = cnt[ci];
          if (nn == 16) {
            if (s[15].k >= k) continue;
            nn = 15;
          }
          int at = nn;
          while (at > 0 && s[at - 1].k < k) {
            s[at] = s[at - 1];
            at--;
          }
          s[at] = {k, (uint16_t)(n + 1)};
          cnt[ci] = (uint8_t)(nn + 1);
        }
    }
    static std::vector<uint16_t> ix;
    ix.assign((size_t)GRID * GRID * 16, 0);
    for (int i = 0; i < GRID * GRID; i++)
      for (int j = 0; j < cnt[i]; j++) ix[(size_t)i * 16 + j] = cell[(size_t)i * 16 + j].i;
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 3, (GLsizei)ord.size(), GL_RGBA, GL_FLOAT, dat.data());
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GRID * 4, GRID, GL_RGBA_INTEGER, GL_UNSIGNED_SHORT, ix.data());
  }

  // Picks the twenty lights that glow most in the air in front of the camera.
  void airLights(vec3 eye, vec3 fwd) {
    struct Q {
      float k;
      int i;
    };
    static std::vector<Q> o;
    o.clear();
    air_.clear();
    for (int i = 0; i < (int)lights.size(); i++) {
      const Light &l = lights[i];
      vec3 e = l.p - eye;
      float d = len(e), a = dot(e, fwd);
      if (a < -l.r * .5f || d > 260) continue;
      o.push_back({(l.c.x + l.c.y + l.c.z) * smooth(260, 150, d) * (a > d * .5f ? 1.f : .45f) / (d + 6), i});
    }
    size_t n = std::min<size_t>(o.size(), 15);
    std::partial_sort(o.begin(), o.begin() + n, o.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
    const float last = o.size() > n && n ? o[n - 1].k : 0;
    for (size_t i = 0; i < n; i++) {
      const Light &l = lights[o[i].i];
      vec3 c = l.c * (fr.envB.y * smooth(260, 150, len(l.p - eye)) * (last > 0 ? sat((o[i].k - last) / (last * .5f + 1e-6f)) : 1) *
                      (l.cone > .5f ? .55f
                       : l.r > 24   ? .25f
                                    : sat(l.r * .09f - .15f))),
           d = l.cone > .5f ? norm(l.d) : vec3{0, 0, 0};
      air_.push_back({l.p.x, l.p.y, l.p.z, l.cone > .5f ? l.cone : 0});
      air_.push_back({c.x, c.y, c.z, 0});
      air_.push_back({d.x, d.y, d.z, 0});
    }  // the weakest fade out, so that none pops
  }

  // ---- geometry -------------------------------------------------------------
  struct Run {
    GLuint vao;
    uint32_t first, n;
  };
  std::vector<Run> runs[FM_N];
  // Collects the index ranges of whatever a view can see, one list per family, neighbours joined. Detail finer than fine metres, or than small times its
  // distance from eye, is left out.
  void see(const Cull &cu, const std::vector<const GpuMesh *> &src, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr) {
    for (auto &r : runs) r.clear();
    auto gap = [&](vec3 c, vec3 h) {
      vec3 d{std::max(0.f, fabsf(c.x - eye.x) - h.x), std::max(0.f, fabsf(c.y - eye.y) - h.y), std::max(0.f, fabsf(c.z - eye.z) - h.z)};
      return len(d);
    };
    for (const GpuMesh *m : src) {
      if (!m->n || cu.out(m->c, m->h) || (maxD < 1e8f && gap(m->c, m->h) > maxD) || (veil && veil->hides(m->c, m->h))) continue;
      for (auto &q : m->ch) {
        if (m->ch.size() > 1 && (cu.out(q.c, q.h) || (veil && veil->hides(q.c, q.h)))) continue;
        int l = level(std::max(fine, small * gap(q.c, q.h)));
        uint32_t n = q.n[l], at = q.first[l];
        if (!n) continue;
        auto &r = runs[q.fam];
        if (!r.empty() && r.back().vao == m->vao && r.back().first + r.back().n == at)
          r.back().n += n;
        else
          r.push_back({m->vao, at, n});
      }
    }
  }
  static int level(float size) {
    int l = 0;
    while (l + 1 < LODS && LOD_SIZE[l + 1] <= size) l++;
    return l;
  }  // the coarsest level whose losses stay below this size
  static void solidSides(int f, bool mirrored) {
    if (f == FM_WALL || f == FM_GROUND) {
      glEnable(GL_CULL_FACE);
      glFrontFace(mirrored ? GL_CW : GL_CCW);
    } else
      glDisable(GL_CULL_FACE);
  }  // walls and roads are closed bodies: their far sides need no drawing
  static void still() {
    glVertexAttrib4f(5, 1, 0, 0, 0);
    glVertexAttrib4f(6, 0, 1, 0, 0);
    glVertexAttrib4f(7, 0, 0, 1, 0);
    glVertexAttrib4f(8, 1, 1, 1, 0);
    glVertexAttrib1f(9, 0);
  }  // identity placement for meshes that are not instances
  void play(int f) const {
    GLuint v = 0;
    still();
    for (auto &r : runs[f]) {
      if (r.vao != v) glBindVertexArray(v = r.vao);
      glDrawElements(GL_TRIANGLES, (GLsizei)r.n, GL_UNSIGNED_INT, (void *)(size_t)(r.first * 4));
    }
  }
  struct Batch {
    const GpuMesh *m;
    int at, n, lod;
  };
  std::vector<InstV> iv;
  std::vector<vec4> sph;
  // Sorts the queue by mesh so that every pass can draw each mesh once.
  void sortInsts() {
    std::stable_sort(insts.begin(), insts.end(), [](const Inst &a, const Inst &b) { return a.m < b.m; });
    iv.clear();
    sph.clear();
    for (auto &i : insts) {
      vec3 c = xform(i.x, i.m->c);
      float s = len(vec3{i.x.m[0], i.x.m[1], i.x.m[2]});
      sph.push_back({c.x, c.y, c.z, (len(i.m->h) + (i.def >= 0 ? .4f : 0)) * std::max(s, .01f)});
    }
  }
  Veil veil;
  std::vector<vec4> air_;                                // what FS_AIR needs: the lights in view that show in the air
  void hang(const Cull &cu, const mat4 &vp, vec3 eye) {  // draws the veil from the walls that fill most of the view
    struct Q {
      float k;
      const vec3 *p;
    };
    static std::vector<Q> w;
    w.clear();
    veil.begin(vp);
    for (const GpuMesh *m : statics) {
      if (m->wall.empty() || cu.out(m->c, m->h)) continue;
      for (size_t i = 0; i < m->wall.size(); i += 3) {
        const vec3 *p = &m->wall[i];
        vec3 n = cross(p[1] - p[0], p[2] - p[0]), e = eye - p[0];
        float f = dot(n, e);
        if (f <= 0) continue;
        vec3 c = (p[0] + p[1] + p[2]) / 3;
        float d = std::max(4.f, len(c - eye) - .5f * sqrtf(len(n))), k = len(n) / (d * d);
        if (k > .003f) w.push_back({k, p});
      }
    }
    if (w.size() > 400) {
      std::nth_element(w.begin(), w.begin() + 400, w.end(), [](const Q &a, const Q &b) { return a.k > b.k; });
      w.resize(400);
    }
    for (auto &q : w) veil.wall(q.p);
    veil.finish();
  }
  // Instances inside a view, grouped by mesh and detail. small and fine as in see(); whole things below these sizes go as well.
  std::vector<Batch> pick(const Cull &cu, vec3 eye, float small, float fine = 0, float maxD = 1e9f, const Veil *veil = nullptr, int only = -1) {
    std::vector<Batch> o;
    static std::vector<InstV> by[LODS];
    for (size_t i = 0; i < insts.size();) {
      const GpuMesh *m = insts[i].m;
      for (; i < insts.size() && insts[i].m == m; i++) {
        if (only >= 0 && insts[i].thin != only) continue;
        const vec4 &s = sph[i];
        vec3 c{s.x, s.y, s.z};
        float d = std::max(0.f, len(c - eye) - s.w), sz = std::max(fine, small * d);
        if (s.w * 2 < sz || d > maxD || cu.out(c, s.w) || (veil && veil->hides(c, {s.w, s.w, s.w}))) continue;
        const Inst &q = insts[i];
        InstV v{};
        for (int r = 0; r < 3; r++)
          for (int k = 0; k < 4; k++) v.m[r * 4 + k] = q.x.m[k * 4 + r];
        v.tint[0] = q.tint.x;
        v.tint[1] = q.tint.y;
        v.tint[2] = q.tint.z;
        v.tint[3] = q.tint.w;
        v.def = (float)(q.def + 1);
        by[level(sz)].push_back(v);
      }
      for (int l = 0; l < LODS; l++)
        if (!by[l].empty()) {
          if (m->n) o.push_back({m, (int)iv.size(), (int)by[l].size(), l});
          iv.insert(iv.end(), by[l].begin(), by[l].end());
          by[l].clear();
        }
    }
    return o;
  }
  void play(const std::vector<Batch> &b, int f) const {
    for (auto &q : b) q.m->instances(ivb, (size_t)q.at * sizeof(InstV), q.n, f, q.lod);
  }

  // ---- shadows ---------------------------------------------------------------
  // Cascade 0 hugs the player and is drawn afresh. The still parts of 1 and 2 are kept and only the moving things added; 3 covers the skyline and holds nothing
  // that moves.
  bool farTurn = false;
  struct Casc {
    mat4 M;
    vec3 at{1e9f, 0, 0}, sun;
    int ver = -1, age = 0;
  };
  Casc cs[CASC];
  static mat4 sunView(vec3 ctr, vec3 sn, float r) {  // orthographic, snapped to whole texels so that edges hold still while the camera moves
    const float D = r > 300 ? 2200.f : 420.f;
    mat4 L = mLook(ctr + sn * D, ctr, {0, 1, 0});
    float tx = 2 * r / SM;
    vec3 o = xform(L, {0, 0, 0});
    L.m[12] -= fmodf(o.x, tx);
    L.m[13] -= fmodf(o.y, tx);
    return mOrtho(-r, r, -r, r, 1, D * 2 + 60) * L;
  }
  void cast(const mat4 &vp, bool still_, const std::vector<Batch> *moving, float fine) {
    Cull cu(vp, false);
    static std::vector<const GpuMesh *> dy;
    dy = {&dyn};
    for (int k = 0; k < 2; k++) {
      if (k ? !moving : !still_) continue;
      see(cu, k ? dy : statics, {0, 0, 0}, 0, k ? 0 : fine);
      for (int cut = 0; cut < 2; cut++) {
        Prog &p = cut ? depthCut : depth;
        p.use();
        p.m("uVP", vp);
        p.f("uGust", gTime);
        for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_CUT})
          if ((f == FM_CUT) == (cut == 1)) {
            solidSides(f, false);
            play(f);
            if (k) play(*moving, f);
          }
      }
    }
    glDisable(GL_CULL_FACE);
  }

  // ---- profiling, and the resolution the main loop should use ----------------
  // scale follows the GPU's own time: down in steps when a frame needs more than the budget, back up when there is plenty to spare.
  GLuint tq[4] = {};
  int tqAt = 0;
  bool tqOn[4] = {};
  float gpuMs = 0;
  int calm = 0;
  float budget = 13.5f;
  bool dozing = false;  // dozing: only a few pictures a second are made and the chip runs at its slowest, which says nothing about what it can do
  int tqTurn = 0;       // only one picture in four is timed: asking costs a break in the GPU's work
  void clockStart() {
    if (tqTurn = (tqTurn + 1) & 3; tqTurn) return;
    if (!tq[0]) glGenQueries(4, tq);
    if (tqOn[tqAt]) {
      GLint ok = 0;
      glGetQueryObjectiv(tq[tqAt], GL_QUERY_RESULT_AVAILABLE, &ok);
      if (ok) {
        GLuint64 ns = 0;
        glGetQueryObjectui64v(tq[tqAt], GL_QUERY_RESULT, &ns);
        float ms = ns * 1e-6f;
        if (ms > .05f && ms < 400) {
          gpuMs = gpuMs == 0 ? ms : lerp(gpuMs, ms, .2f);
          pace();
        }
      }
    }
    glBeginQuery(GL_TIME_ELAPSED, tq[tqAt]);
  }
  void clockStop() {
    if (tqTurn) return;
    glEndQuery(GL_TIME_ELAPSED);
    tqOn[tqAt] = true;
    tqAt = (tqAt + 1) & 3;
  }
  bool lite =
      false;  // the last resort for slow graphics: coarser meshes sooner, no mirrored scene, no beams of light, no reflections of the screen on dry ground
  void pace() {
    if (dozing) calm = 0;
    if (++calm < 12) return;
    float s = scale;
    if (gpuMs > budget) {
      if (scale > .55f)
        s = std::max(.55f, scale * .88f);
      else if (!lite && gpuMs > budget * 1.1f) {
        lite = true;
        calm = 0;
      }
    } else if (gpuMs < budget * .62f && calm > 60) {
      if (scale < 1)
        s = std::min(1.f, scale / .88f);
      else if (lite && gpuMs < budget * .3f) {
        lite = false;
        calm = 0;
      }
    }
    if (s != scale) {
      gpuMs *= s * s / (scale * scale);
      scale = s;
      calm = 0;
    }
  }

  void render(const View &v, vec3 focus, GLuint outFb, int outW, int outH) {
    clockStart();
    mat4 P = mPersp(v.fov, (float)W / H, nearZ, farZ);
    vec3 fwd = norm(v.at - v.eye), upv = v.up;
    if (v.roll != 0) upv = qrot(qaxis(fwd, v.roll), upv);
    mat4 Vm = mLook(v.eye, v.at, upv), VP = P * Vm;
    environment();
    lampLights(v.eye);
    airLights(v.eye, fwd);
    gridLights(v.eye);
    lights.clear();
    sortInsts();
    // which shadow maps need work: the sun moves in steps of a thirtieth of a degree, the big maps take turns
    static const float R[CASC] = {12, 48, 175, 760}, SNAP[CASC] = {0, 8, 24, 110};
    static const int WAIT[CASC] = {0, 0, 14, 45};
    vec3 ls = norm(vec3{sun.x, std::max(sun.y, .055f), sun.z});
    if (len(ls - shSun) > .0005f) shSun = ls;
    const bool lit = sunCol.y > .002f;
    bool redo[CASC] = {true, false, false, false};
    int budget = 1;
    for (int c = 0; c < CASC; c++) {
      Casc &k = cs[c];
      float g = SNAP[c];
      vec3 a = c == 0 ? focus : v.eye + flat(fwd) * (c == 1 ? 16.f : c == 2 ? 40.f : 0.f);
      if (c) a = {floorf(a.x / g + .5f) * g, c == 1 ? floorf(a.y / 6) * 6 : 0.f, floorf(a.z / g + .5f) * g};
      k.age++;
      bool moved = len(a - k.at) > .01f, far = len(a - k.at) > R[c] * .4f;
      if (c) {
        redo[c] = lit && (far || ((moved || k.ver != statVer || len(k.sun - shSun) > 1e-6f) && k.age > WAIT[c]));
        if (c >= 2 && redo[c] && !far && budget-- <= 0) redo[c] = false;
      }
      if (redo[c]) {
        k.at = a;
        k.sun = shSun;
        k.ver = statVer;
        k.age = 0;
        k.M = sunView(a, shSun, R[c]);
      }
      fr.sh[c] = k.M;
    }
    const bool raining = gEnv.rain > .02f || gEnv.wet > .02f;
    vec3 ra{floorf(v.eye.x / 10) * 10, 0, floorf(v.eye.z / 10) * 10};
    fr.rainM = mOrtho(-45, 45, -45, 45, 1, 460) * mLook(ra + vec3{0, 420, 0}, ra, {0, 0, -1});
    fr.rainP = {fr.envA.x * smooth(.2f, .45f, v.vhs) * .9f, 0, 0, 0};
    const float plane = mirrorPlane(v.eye, fwd);
    int rc[4];
    const bool mirror = mirrorRect(VP, v.eye, rc) && !lite;
    mat4 M;
    M.m[5] = -1;
    M.m[13] = 2 * plane;
    mat4 RVP = P * Vm * M;
    vec3 rcam{v.eye.x, 2 * plane - v.eye.y, v.eye.z};
    const float px = 2 * tanf(v.fov * .5f) / H * (lite ? 2.8f : 1.6f), crude = lite ? 6.f : 3.f;
    auto TX = [crude](int c) { return R[c] / SM * crude; };
    const Cull view(VP, true);
    hang(view, VP, v.eye);
    std::vector<Batch> inMain = pick(view, v.eye, px, 0, 1e9f, &veil, 0), inMirror, inSh[3], inThin[3];
    bool any = false;
    for (auto &q : insts) any |= q.thin > 0;
    if (any)
      for (int k = 0; k < 3; k++) inThin[k] = pick(view, v.eye, px, 0, 1e9f, nullptr, k + 1);
    if (mirror) inMirror = pick(Cull(RVP, true), rcam, px * 3, 0, 130);
    if (lit)
      for (int c = 0; c < 3; c++) inSh[c] = pick(Cull(fr.sh[c], false), v.eye, c ? .004f : 0.f, TX(c));
    glBindBuffer(GL_ARRAY_BUFFER, ivb);
    if (!iv.empty()) glBufferData(GL_ARRAY_BUFFER, iv.size() * sizeof(InstV), iv.data(), GL_STREAM_DRAW);
    tex(TU_DEF, GL_TEXTURE_2D, defTex);
    if (defN) glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, LN + 1, defN, GL_RGBA, GL_FLOAT, defs.data());
    defN = 0;
    glBindBuffer(GL_UNIFORM_BUFFER, ubo);
    glBufferData(GL_UNIFORM_BUFFER, sizeof fr, &fr, GL_STREAM_DRAW);
    glBindBufferBase(GL_UNIFORM_BUFFER, 0, ubo);
    tex(TU_NOISE, GL_TEXTURE_2D, noise);
    tex(TU_ATLAS, GL_TEXTURE_2D_ARRAY, atlas);
    tex(TU_WEAR, GL_TEXTURE_2D, wear);
    tex(TU_WAVE, GL_TEXTURE_2D, wave);
    tex(TU_LEAF, GL_TEXTURE_2D_ARRAY, leaf);
    tex(TU_WORDS, GL_TEXTURE_2D, words);
    tex(TU_LDAT, GL_TEXTURE_2D, lDat);
    tex(TU_LIDX, GL_TEXTURE_2D, lIdx);
    tex(TU_REFL, GL_TEXTURE_2D, noise);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.6f, 2.f);
    glEnable(GL_DEPTH_CLAMP);
    glViewport(0, 0, SM, SM);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, 0);
    if (lit)
      for (int c = 0; c < CASC; c++) {
        const mat4 &M_ = fr.sh[c];
        if (c == 0 || c == 3) {
          if (!redo[c]) continue;
          glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(M_, true, c ? nullptr : &inSh[0], TX(c));
          continue;
        }
        if (redo[c]) {
          glBindFramebuffer(GL_FRAMEBUFFER, keepFb[c - 1]);
          glClear(GL_DEPTH_BUFFER_BIT);
          cast(M_, true, nullptr, TX(c));
        }
        if (c == 2 && !redo[2] && (farTurn = !farTurn)) continue;  // what moves more than fifty metres away may do so every other picture
        glBindFramebuffer(GL_READ_FRAMEBUFFER, keepFb[c - 1]);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, smFb[c]);
        glBlitFramebuffer(0, 0, SM, SM, 0, 0, SM, SM, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        glBindFramebuffer(GL_FRAMEBUFFER, smFb[c]);
        cast(M_, false, &inSh[c], 0);
      }
    if (raining && (len(ra - roofAt) > .1f || roofVer != statVer)) {
      roofAt = ra;
      roofVer = statVer;
      glBindFramebuffer(GL_FRAMEBUFFER, roofFb);
      glViewport(0, 0, 512, 512);
      glClear(GL_DEPTH_BUFFER_BIT);
      cast(fr.rainM, true, nullptr, .6f);
    }  // what shelters the ground from the rain
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_DEPTH_CLAMP);
    tex(TU_SHADOW, GL_TEXTURE_2D_ARRAY, smTex);
    tex(TU_E, GL_TEXTURE_2D, roofTex);

    if (!parts.empty()) {
      glBindBuffer(GL_ARRAY_BUFFER, partVb);
      glBufferData(GL_ARRAY_BUFFER, parts.size() * sizeof(PartV), parts.data(), GL_STREAM_DRAW);
    }
    auto drawParts = [&](const mat4 &vp, vec3 cam, float w, float h) {
      if (parts.empty()) return;
      common(part, cam, w, h);
      part.m("uVP", vp);
      glBindVertexArray(partVao);
      glDrawArrays(GL_TRIANGLES, 0, (GLsizei)parts.size());
    };
    auto drawSky = [&](const mat4 &vp, vec3 cam, float w, float h) {
      common(sky, cam, w, h);
      sky.m("uIVP", mInv(vp));
      glBindVertexArray(emptyVao);
      glDepthMask(GL_FALSE);
      glDrawArrays(GL_TRIANGLES, 0, 3);
      glDepthMask(GL_TRUE);
    };
    auto opaque = [&](Prog *pr, const mat4 &vp, vec3 cam, float w, float h, const std::vector<Batch> &b) {
      for (int f : {(int)FM_BASE, (int)FM_WALL, (int)FM_RICH, (int)FM_GROUND, (int)FM_CUT}) {
        if (f == FM_CUT) {
          glEnable(GL_BLEND);
          glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ZERO, GL_ZERO);
          if (pr == scene) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
        }
        Prog &p = pr[f];
        common(p, cam, w, h);
        p.m("uVP", vp);
        p.f("uPlane", plane);
        p.f("uGust", gTime);
        solidSides(f, pr == low);
        play(f);
        play(b, f);
      }
      glDisable(GL_CULL_FACE);
      glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
      glDisable(GL_BLEND);
    };
    static std::vector<const GpuMesh *> all;
    all = statics;
    all.push_back(&dyn);
    for (auto &q : fades)
      if (!q.rest) all.erase(std::find(all.begin(), all.end(), q.m));
    if (mirror) {  // mirrored scene for the puddles; only the part of the screen that shows them is worth drawing
      full(refl);
      glEnable(GL_SCISSOR_TEST);
      glScissor(rc[0], rc[1], rc[2], rc[3]);
      glClearColor(0, 0, 0, 0);
      glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
      glEnable(GL_CLIP_DISTANCE0);
      see(Cull(RVP, true), all, rcam, px * 3, 0, 260);
      float w = (float)refl.w, h = (float)refl.h;
      opaque(low, RVP, rcam, w, h, inMirror);
      glDisable(GL_CLIP_DISTANCE0);
      drawSky(RVP, rcam, w, h);
      glEnable(GL_BLEND);
      glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
      glDepthMask(GL_FALSE);
      drawParts(RVP, rcam, w, h);
      glDepthMask(GL_TRUE);
      glDisable(GL_BLEND);
      glDisable(GL_SCISSOR_TEST);
      tex(TU_REFL, GL_TEXTURE_2D, refl.tex);
    }
    // main view
    const float fw = (float)W, fh = (float)H;
    glBindFramebuffer(GL_FRAMEBUFFER, msFb);
    glViewport(0, 0, W, H);
    glClearColor(0, 0, 0, 0);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_MULTISAMPLE);
    see(view, all, v.eye, px, 0, 1e9f, &veil);
    opaque(scene, VP, v.eye, fw, fh, inMain);
    if (!fades.empty()) {
      static const GLbitfield some[] = {0, 1, 9, 11, 15};
      glEnable(GL_SAMPLE_MASK);
      for (auto &q : fades) {
        const GLbitfield b = some[(int)(q.k * 4 + .5f)];
        glSampleMaski(0, q.rest ? 15 & ~b : b);
        see(view, {q.m}, v.eye, px, 0, 1e9f, &veil);
        opaque(scene, VP, v.eye, fw, fh, {});
      }
      glDisable(GL_SAMPLE_MASK);
    }
    auto thinly = [&](const std::function<void(const std::vector<Batch> &)> &draw) {
      static const GLbitfield some[] = {11, 9, 1};
      if (!any) return;
      glEnable(GL_SAMPLE_MASK);
      for (int k = 0; k < 3; k++)
        if (!inThin[k].empty()) {
          glSampleMaski(0, some[k]);
          draw(inThin[k]);
        }
      glDisable(GL_SAMPLE_MASK);
    };
    thinly([&](const std::vector<Batch> &b) {
      see(view, {}, v.eye, px);
      opaque(scene, VP, v.eye, fw, fh, b);
    });
    drawSky(VP, v.eye, fw, fh);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    see(view, glassy, v.eye, px, 0, 1e9f, &veil);
    common(scene[FM_PANE], v.eye, fw, fh);
    scene[FM_PANE].m("uVP", VP);
    play(FM_PANE);
    play(inMain, FM_PANE);
    thinly([&](const std::vector<Batch> &b) { play(b, FM_PANE); });
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
    drawParts(VP, v.eye, fw, fh);
    if (gEnv.rain > .02f) {
      common(rainP, v.eye, fw, fh);
      rainP.m("uVP", VP);
      glBindVertexArray(emptyVao);
      glDrawArrays(GL_TRIANGLES, 0, 6 * 14000);
    }
    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msFb);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hdr.fb);
    glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    // post
    vec3 sp = v.eye + sun * 100.f;
    const float *m = VP.m;
    float cw = m[3] * sp.x + m[7] * sp.y + m[11] * sp.z + m[15];
    vec3 c = xform(VP, sp);
    vec3 ss{0, 0, 0};
    if (cw > 0 && sunCol.x > .3f) ss = {c.x / cw * .5f + .5f, c.y / cw * .5f + .5f, sat(dot(fwd, sun) * 2.f - .4f) * sat(sunCol.x)};
    glDisable(GL_DEPTH_TEST);
    auto tri = [] { glDrawArrays(GL_TRIANGLES, 0, 3); };
    full(zT);
    linz.use();
    tex(TU_C, GL_TEXTURE_2D_MULTISAMPLE, msDep);
    linz.m("uP", P);
    tri();
    tex(TU_B, GL_TEXTURE_2D, zT.tex);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    const bool river = v.eye.x < -150 || v.eye.x > 1500 || v.eye.y > 25;
    const float th = tanf(v.fov * .5f);
    const vec3 rt = norm(cross(fwd, upv)), rgt = rt * (th * W / H), top = cross(rt, fwd) * th;
    auto rays = [&](Prog &p) {
      p.v3("uFwd", fwd);
      p.v3("uRight", rgt);
      p.v3("uUp", top);
    };
    if (raining || ((river || fr.envA.x > .05f) && !lite)) {  // wet streets, open water and, after dark, polished asphalt mirror what is on the screen
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
      glGenerateMipmap(GL_TEXTURE_2D);
      full(ssrT);
      common(ssr, v.eye, (float)ssrT.w, (float)ssrT.h);
      ssr.m("uVP", VP);
      rays(ssr);
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_D, GL_TEXTURE_2D, ssrT.tex);
      ssrMix.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_DST_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
    }
    if (!air_.empty() && !lite) {
      full(airT);
      common(air, v.eye, (float)airT.w, (float)airT.h);
      rays(air);
      glUniform4fv(air.u("uL"), (GLsizei)air_.size(), &air_[0].x);
      air.i("uN", (int)air_.size() / 3);
      air.f("uDens", .010f + .018f * fr.envA.z + .10f * sat(gEnv.fog));
      tri();
      glBindFramebuffer(GL_FRAMEBUFFER, hdr.fb);
      glViewport(0, 0, W, H);
      tex(TU_A, GL_TEXTURE_2D, airT.tex);
      copy.use();
      glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    }
    {
      const bool cut = len(v.eye - lastEye) > 12 || fabsf(gEnv.hour - lastHour) > .2f;
      const float dt = clampf(gTime - lastT, 0, .1f);
      lastEye = v.eye;
      lastHour = gEnv.hour;
      lastT = gTime;
      full(eyeT);
      common(meter, v.eye, 1, 1);
      meter.f("uRate", cut ? 1.f : 1 - expf(-1.4f * dt));
      if (cut)
        glDisable(GL_BLEND);
      else
        glEnable(GL_BLEND);
      glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
      tri();
      glDisable(GL_BLEND);
      tex(TU_METER, GL_TEXTURE_2D, eyeT.tex);
    }
    full(aoT);
    common(ao, v.eye, (float)aoT.w, (float)aoT.h);
    ao.m("uP", P);
    tri();
    full(aoB);
    common(blur, v.eye, (float)aoT.w, (float)aoT.h);
    tex(TU_A, GL_TEXTURE_2D, aoT.tex);
    blur.v3("uSunS", ss);
    tri();
    down.use();
    for (int i = 0; i < BL; i++) {
      full(bloom[i]);
      tex(TU_A, GL_TEXTURE_2D, i ? bloom[i - 1].tex : hdr.tex);
      down.f("uFirst", i ? 0 : 1);
      tri();
    }
    up.use();
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    for (int i = BL - 1; i > 0; i--) {
      full(bloom[i - 1]);
      tex(TU_A, GL_TEXTURE_2D, bloom[i].tex);
      tri();
    }
    glDisable(GL_BLEND);
    glBindFramebuffer(GL_FRAMEBUFFER, outFb);
    glViewport(0, 0, outW, outH);
    glBindVertexArray(emptyVao);
    common(post, v.eye, (float)outW, (float)outH);
    tex(TU_A, GL_TEXTURE_2D, hdr.tex);
    tex(TU_D, GL_TEXTURE_2D, bloom[0].tex);
    tex(TU_E, GL_TEXTURE_2D, aoB.tex);
    post.v3("uSunS", ss);
    post.f("uVhs", v.vhs);
    post.f("uDof", v.dof);
    post.f("uFocus", v.focus);
    post.f("uFade", v.fade);
    post.f("uSat", v.sat);
    post.f("uNear", nearZ);
    post.f("uFar", farZ);
    tri();
    clockStop();
  }
  vec3 roofAt{1e9f, 0, 0};
  int roofVer = -1;
};
static Renderer R;
