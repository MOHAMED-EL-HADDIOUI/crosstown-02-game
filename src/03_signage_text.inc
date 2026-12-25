// ============================================================================
//  3. SIGNAGE + TEXT
//     Core Graphics paints every shop sign, poster and tag into one atlas at
//     start-up, and bakes the HUD typefaces.
// ============================================================================

static const char *F_COND = "HelveticaNeue-CondensedBlack", *F_HELV = "Helvetica-Bold", *F_MARK = "MarkerFelt-Wide", *F_IMPACT = "Impact",
                  *F_FUTURA = "Futura-CondensedExtraBold", *F_COPPER = "Copperplate-Bold", *F_BRUSH = "BrushScriptMT", *F_ROCK = "Rockwell-Bold",
                  *F_CHALK = "Chalkduster", *F_VCR = "Menlo-Bold";

struct Paint {  // thin drawing helper around a CGContext, y up, pixels
  CGContextRef g;
  float w, h;
  void col(vec3 c, float a = 1) {
    CGContextSetRGBFillColor(g, c.x, c.y, c.z, a);
    CGContextSetRGBStrokeColor(g, c.x, c.y, c.z, a);
  }
  void fill(unsigned c, float x, float y, float W, float H, float a = 1) {
    col(rgb(c), a);
    CGContextFillRect(g, CGRectMake(x, y, W, H));
  }
  void all(unsigned c) { fill(c, 0, 0, w, h); }
  void frame(unsigned c, float inset, float lw) {
    col(rgb(c));
    CGContextSetLineWidth(g, lw);
    CGContextStrokeRect(g, CGRectMake(inset, inset, w - 2 * inset, h - 2 * inset));
  }
  void disc(unsigned c, float x, float y, float rx, float ry = -1, float a = 1) {
    if (ry < 0) ry = rx;
    col(rgb(c), a);
    CGContextFillEllipseInRect(g, CGRectMake(x - rx, y - ry, 2 * rx, 2 * ry));
  }
  void ring(unsigned c, float x, float y, float r, float lw) {
    col(rgb(c));
    CGContextSetLineWidth(g, lw);
    CGContextStrokeEllipseInRect(g, CGRectMake(x - r, y - r, 2 * r, 2 * r));
  }
  void line(unsigned c, float x0, float y0, float x1, float y1, float lw) {
    col(rgb(c));
    CGContextSetLineWidth(g, lw);
    CGContextSetLineCap(g, kCGLineCapRound);
    CGContextMoveToPoint(g, x0, y0);
    CGContextAddLineToPoint(g, x1, y1);
    CGContextStrokePath(g);
  }
  void poly(unsigned c, std::vector<vec2> p, float a = 1) {
    col(rgb(c), a);
    CGContextMoveToPoint(g, p[0].x, p[0].y);
    for (size_t i = 1; i < p.size(); i++) CGContextAddLineToPoint(g, p[i].x, p[i].y);
    CGContextClosePath(g);
    CGContextFillPath(g);
  }
  // Centred text, shrunk to fit maxW. align: -1 left, 0 centre, 1 right. outline > 0 draws a stroke behind the fill.
  void text(const char *s, const char *font, float size, float x, float y, unsigned c, float maxW = 1e9f, int align = 0, unsigned oc = 0, float outline = 0,
            float rot = 0) {
    CFStringRef fs = CFStringCreateWithCString(nullptr, font, kCFStringEncodingUTF8), str = CFStringCreateWithCString(nullptr, s, kCFStringEncodingUTF8);
    for (int pass = 0; pass < 2; pass++) {
      CTFontRef f = CTFontCreateWithName(fs, size, nullptr);
      const void *k[] = {kCTFontAttributeName, kCTForegroundColorFromContextAttributeName}, *v[] = {f, kCFBooleanTrue};
      CFDictionaryRef d = CFDictionaryCreate(nullptr, k, v, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
      CFAttributedStringRef a = CFAttributedStringCreate(nullptr, str, d);
      CTLineRef ln = CTLineCreateWithAttributedString(a);
      float W = (float)CTLineGetTypographicBounds(ln, nullptr, nullptr, nullptr), cap = (float)CTFontGetCapHeight(f);
      if (pass == 0 && W > maxW)
        size *= maxW / W;
      else {
        CGContextSaveGState(g);
        CGContextTranslateCTM(g, x, y);
        CGContextRotateCTM(g, rot);
        float ox = align < 0 ? 0 : align > 0 ? -W : -W * .5f;
        CGContextSetTextMatrix(g, CGAffineTransformIdentity);
        if (outline > 0) {
          col(rgb(oc));
          CGContextSetLineWidth(g, outline);
          CGContextSetLineJoin(g, kCGLineJoinRound);
          CGContextSetTextDrawingMode(g, kCGTextFillStroke);
          CGContextSetTextPosition(g, ox, -cap * .5f);
          CTLineDraw(ln, g);
          CGContextSetTextDrawingMode(g, kCGTextFill);
        }
        col(rgb(c));
        CGContextSetTextPosition(g, ox, -cap * .5f);
        CTLineDraw(ln, g);
        CGContextRestoreGState(g);
        pass = 2;
      }
      CFRelease(ln);
      CFRelease(a);
      CFRelease(d);
      CFRelease(f);
    }
    CFRelease(fs);
    CFRelease(str);
  }
};

struct Atlas {  // pages of a texture array. A UV's page is the whole part of its u, so any mesh can use any page
  static const int N = 2048;
  static constexpr size_t BYTES = (size_t)N * N * 4;
  std::vector<uint8_t *> page;
  std::vector<CGContextRef> ctx;
  int cx = 4, cy = 4, rowH = 0;
  void turn() {
    page.push_back((uint8_t *)platformAllocPages(BYTES));
    if (!page.back()) {
      fatalError("Could not allocate an atlas page (%zu bytes).", BYTES);
      exit(1);
    }
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceRGB();
    ctx.push_back(CGBitmapContextCreate(page.back(), N, N, 8, N * 4, cs, kCGImageAlphaPremultipliedLast));
    CGColorSpaceRelease(cs);
    cx = cy = 4;
    rowH = 0;
  }
  void begin() { turn(); }
  // Paints a w x h pixel picture (at most 2040 each way) and returns its UVs as (left, bottom, right, top). Similar heights in a row pack best.
  vec4 add(int w, int h, const std::function<void(Paint &)> &fn) {
    if (cx + w + 4 > N) {
      cx = 4;
      cy += rowH + 8;
      rowH = 0;
    }
    if (cy + h + 4 > N) turn();
    CGContextRef g = ctx.back();
    float pg = (float)page.size() - 1;
    CGContextSaveGState(g);
    CGContextTranslateCTM(g, cx, cy);
    CGContextClipToRect(g, CGRectMake(0, 0, w, h));
    Paint p{g, (float)w, (float)h};
    fn(p);
    CGContextRestoreGState(g);
    float o = .5f;
    vec4 r{pg + (cx + o) / N, (N - cy - o) / N, pg + (cx + w - o) / N, (N - cy - h + o) / N};
    cx += w + 8;
    rowH = std::max(rowH, h);
    return r;
  }
  void finish() {
    glGenTextures(1, &R.atlas);
    glBindTexture(GL_TEXTURE_2D_ARRAY, R.atlas);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 5);
    for (int l = 0; l < 6; l++)
      glTexImage3D(GL_TEXTURE_2D_ARRAY, l, GL_SRGB8_ALPHA8, N >> l, N >> l, (GLsizei)page.size(), 0, GL_RGBA, GL_UNSIGNED_BYTE,
                   nullptr);  // all sizes at once, and every page waited for: else the driver keeps two more copies of the lot, 400 MB
    for (size_t k = 0; k < page.size(); k++) {
      uint8_t *px = page[k];
#ifdef _WIN32
      winCGSwapBGRA(px, (size_t)N * N);
#endif
      for (size_t i = 0; i < BYTES; i += 4) {
        int a = px[i + 3];
        if (a && a < 255)
          for (int c = 0; c < 3; c++) px[i + c] = (uint8_t)std::min(255, px[i + c] * 255 / a);
      }
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, (GLint)k, N, N, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
      glFinish();
      CGContextRelease(ctx[k]);
      platformFreePages(px, BYTES);
    }  // from the system and back to it: freed the usual way these pages would stay with the program
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameterf(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_ANISOTROPY_EXT, 16);
    page.clear();
    ctx.clear();
    page.shrink_to_fit();
  }
};
static Atlas gAtlas;

// ---- HUD text and shapes, in a virtual 720-high canvas ----------------------
enum Font { T_COND, T_MARK, T_VCR, T_COUNT };
struct UI {
  struct V {
    float x, y, u, v, r, g, b, a;
  };
  struct Glyph {
    float u0, v0, u1, v1, w, h, ox, oy, adv;
  };
  std::vector<V> vb;
  Glyph gl[T_COUNT][96];
  float cap[T_COUNT];
  float W = 1280, H = 720;
  static constexpr float BAKE = 88;
  void init() {
    const int N = 2048;
    std::vector<uint8_t> px(N * N, 0);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceGray();
    CGContextRef g = CGBitmapContextCreate(px.data(), N, N, 8, N, cs, kCGImageAlphaNone);
    CGColorSpaceRelease(cs);
    CGContextSetGrayFillColor(g, 1, 1);
    const char *names[] = {F_COND, F_MARK, F_VCR};
    int cx = 4, cy = 4, row = 0;
    for (int f = 0; f < T_COUNT; f++) {
      CFStringRef s = CFStringCreateWithCString(nullptr, names[f], kCFStringEncodingUTF8);
      CTFontRef ft = CTFontCreateWithName(s, BAKE, nullptr);
      CFRelease(s);
      cap[f] = (float)CTFontGetCapHeight(ft) / BAKE;
      for (int c = 32; c < 127; c++) {
        UniChar u = (UniChar)c;
        CGGlyph gg;
        CTFontGetGlyphsForCharacters(ft, &u, &gg, 1);
        CGRect b;
        CGSize ad;
        CTFontGetBoundingRectsForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &b, 1);
        CTFontGetAdvancesForGlyphs(ft, kCTFontOrientationHorizontal, &gg, &ad, 1);
        int w = (int)ceil(b.size.width) + 6, h = (int)ceil(b.size.height) + 6;
        if (cx + w + 4 > N) {
          cx = 4;
          cy += row + 4;
          row = 0;
        }
        CGPoint p{cx + 3 - b.origin.x, cy + 3 - b.origin.y};
        CTFontDrawGlyphs(ft, &gg, &p, 1, g);
        gl[f][c - 32] = {(float)cx / N,
                         (float)(N - cy - h) / N,
                         (float)(cx + w) / N,
                         (float)(N - cy) / N,
                         w / BAKE,
                         h / BAKE,
                         (float)(b.origin.x - 3) / BAKE,
                         (float)(b.origin.y - 3) / BAKE,
                         (float)ad.width / BAKE};
        cx += w + 4;
        row = std::max(row, h);
      }
      CFRelease(ft);
    }
    words();
#ifdef _WIN32
    winCGReadGray(g, px.data());
#endif
    CGContextRelease(g);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    R.font = makeTex(N, N, GL_R8, GL_RED, GL_UNSIGNED_BYTE, px.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
  }
  // Lettering for the animated screens: four long lines that scroll, then words of 512 x 128 pixels. The order is the one the screen shader asks for.
  static void words() {
    const int N = 2048, M = 1024;
    std::vector<uint8_t> px((size_t)N * M, 0);
    CGColorSpaceRef cs = CGColorSpaceCreateDeviceGray();
    CGContextRef g = CGBitmapContextCreate(px.data(), N, M, 8, N, cs, kCGImageAlphaNone);
    CGColorSpaceRelease(cs);
    Paint p{g, (float)N, (float)M};
    static const char *line[] = {"SUBWAY FARE STAYS AT $1.50 ... CITY PLANTS 10,000 TREES ... FERRIES ADD LATE BOATS ... CAB STRIKE CALLED OFF ... ",
                                 "RAIN BY EVENING, CLEARING LATE ... PALISADE HEIGHTS BEATS THE NETS ... STREET FAIR ON W 47 ST ... ",
                                 "HUDSON BRIDGE: 10 MIN DELAY ... 7 AV: SLOW ... 10 AV: CLEAR ... TUNNEL: DON'T ASK ... EXPECT HORNS ... ",
                                 "ACME 41.20 +0.85   HUMM 18.02 +1.10   TELLO 7.41 -0.33   KROM 22.90 +0.05   ZAP 63.75 -1.40   MTRX 9.88 +0.21   "};
    for (int i = 0; i < 4; i++) p.text(line[i], F_HELV, 52, 2, M - 32 - i * 64.f, 0xffffff, 2044, -1);
    static const char *word[] = {"ZAP COLA",    "HUMM",       "STRYDE", "TELLO",     "CALL ME",      "CITY NEWS 9", "THIS FRIDAY",
                                 "NIGHT TRAIN", "BANDIT 427", "NOIR",   "BIG BOB'S", "MIDTOWN LIVE", "GAMEBOX"},
                      *face[] = {F_BRUSH, F_HELV, F_FUTURA, F_HELV, F_FUTURA, F_COND, F_COPPER, F_IMPACT, F_IMPACT, F_COPPER, F_ROCK, F_COND, F_COND};
    for (int i = 0; i < 13; i++) p.text(word[i], face[i], 96, 256 + (i % 4) * 512.f, M - 256 - 64 - (i / 4) * 128.f, 0xffffff, 460);
#ifdef _WIN32
    winCGReadGray(g, px.data());
#endif
    CGContextRelease(g);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    R.words = makeTex(N, M, GL_R8, GL_RED, GL_UNSIGNED_BYTE, px.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    mips();
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, 3);
  }
  void quad(vec2 a, vec2 b, vec2 c, vec2 d, vec4 t, vec4 ca, vec4 cb) {  // a b top edge, d c bottom edge
    V v[4] = {{a.x, a.y, t.x, t.y, ca.x, ca.y, ca.z, ca.w},
              {b.x, b.y, t.z, t.y, ca.x, ca.y, ca.z, ca.w},
              {c.x, c.y, t.z, t.w, cb.x, cb.y, cb.z, cb.w},
              {d.x, d.y, t.x, t.w, cb.x, cb.y, cb.z, cb.w}};
    for (int i : {0, 1, 2, 0, 2, 3}) vb.push_back(v[i]);
  }
  void rect(float x, float y, float w, float h, vec4 c) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, c, c); }
  void grad(float x, float y, float w, float h, vec4 a, vec4 b) { quad({x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}, {-1, -1, -1, -1}, a, b); }
  void line(vec2 a, vec2 b, float t, vec4 c) {
    vec2 d = norm(b - a), n{-d.y * t * .5f, d.x * t * .5f};
    quad(a + n, b + n, b - n, a - n, {-1, -1, -1, -1}, c, c);
  }
  float width(Font f, float sz, const std::string &s, float track = 0) {
    float x = 0;
    for (char ch : s) {
      int c = (uint8_t)ch;
      if (c < 32 || c > 126) c = '?';
      x += (gl[f][c - 32].adv + track) * sz;
    }
    return x;
  }
  // y is the vertical centre of the capitals. align -1/0/1.
  void text(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float track = 0) {
    if (align >= 0) x -= width(f, sz, s, track) * (align ? 1.f : .5f);
    float base = y + cap[f] * sz * .5f;
    for (char ch : s) {
      int c = (uint8_t)ch;
      if (c < 32 || c > 126) c = '?';
      const Glyph &g = gl[f][c - 32];
      float x0 = x + g.ox * sz, y1 = base - g.oy * sz, y0 = y1 - g.h * sz, w = g.w * sz, s0 = slant * (base - y0), s1 = slant * (base - y1);
      quad({x0 + s0, y0}, {x0 + w + s0, y0}, {x0 + w + s1, y1}, {x0 + s1, y1}, {g.u0, g.v0, g.u1, g.v1}, col, col);
      x += (g.adv + track) * sz;
    }
  }
  void outlined(Font f, float sz, float x, float y, vec4 col, const std::string &s, int align = -1, float slant = 0, float t = 2,
                vec4 oc = {.05f, .04f, .06f, 1}) {
    oc.w *= col.w;
    for (int i = 0; i < 8; i++) {
      float a = TAU * i / 8;
      text(f, sz, x + cosf(a) * t, y + sinf(a) * t + t * .6f, oc, s, align, slant);
    }
    text(f, sz, x, y, col, s, align, slant);
  }
  void begin(int pw, int ph) {
    vb.clear();
    H = 720;
    W = H * pw / std::max(1, ph);
  }
  void flush(GLuint fb, int pw, int ph) {
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glViewport(0, 0, pw, ph);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    R.ui.use();
    R.ui.v2("uScr", W, H);
    Renderer::tex(TU_A, GL_TEXTURE_2D, R.font);
    glBindVertexArray(R.uiVao);
    glBindBuffer(GL_ARRAY_BUFFER, R.uiVb);
    glBufferData(GL_ARRAY_BUFFER, vb.size() * sizeof(V), vb.data(), GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)vb.size());
    glDisable(GL_BLEND);
  }
};
static UI ui;

