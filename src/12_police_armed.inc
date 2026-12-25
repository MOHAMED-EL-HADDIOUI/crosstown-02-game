// ============================================================================
//  12. POLICE AND ARMED PEOPLE
//      Wanted stars, officers on foot and in cars, roadblocks, a helicopter,
//      and the gangsters that missions call in. The code is in 64_police.inc.
// ============================================================================
static const int LAW_N = NPC_ALL - NPC_N;
enum ActorRole { AR_COP, AR_SWAT, AR_THUG };
struct Actor {  // slot k is person NPC_N + k for everybody else (life.npc, Snap::npc, `who` of an event)
  enum Job {
    BEAT,
    HUNT,
    BOARD,
    POST,
    FLEE
  };  // walking his round or standing about; after the player; back to his car; keeping to a spot and shooting from there; running for his life
  bool on = false, hostile = false, out = false;
  int id = 0, role = AR_COP, job = BEAT, unit = -1, weapon = WP_PISTOL, rag = -1, turn = 0, blow = 0, shots = 0,
      block = -1;  // out: he will not get up again. unit: the car he belongs to. turn: which way round he goes about an obstacle
  vec3 p, v, post, dir, at;
  float yaw = 0, sp = 0, phase = 0, hp = 1, react = 0, t = 0, probe = 0, think = 0, fire = 1, aim = 0, pitch = 0, kick = 0, hold = 0, stun = 0, swing = -1,
        struck = -9, lost = 9, downT = 0, crouch = 0, duck = 0, beat = 0, flash = 0, sayT = 0;
  bool sees = false, open = true;
  const char *say = nullptr;
  Look look;  // at: what the gun points at. hold: seconds of having a grip on the suspect. lost: seconds since he saw him. duck: seconds left behind cover.
              // open: his last look along the barrel showed nothing in the way
  bool gun() const { return weapon >= WP_PISTOL; }
};
struct Squad {  // a car with people in it who act together
  enum Task { PATROL, CHASE, BLOCK, LEAVE, CROOK, ANSWER };
  bool on = false, law = true, boots = false;
  int car = -1, crew = 2, task = CHASE, rank = 0, weapon = WP_PISTOL, foe = -1;
  uint32_t gen = 0;
  Pilot pilot;
  float t = 0, still = 0, fire = 2, over = 0, toT = 0;
  vec3 to, was;  // crew: how many are inside; boots: a Boot Boy's crew; rank: 0 the closest pursuer; foe: vehicle it is after, -1 the player; CROOK: runs from
                 // the police; ANSWER: somebody has called them to that place. was: velocity a tick ago
};
struct Chopper {
  bool on = false, down = false;
  vec3 p, v, beam, via;
  quat q;
  float yaw = 0, hp = 1, rotor = 0, t = 0, think = 0, fire = 3;
};
struct Police {
  static const int UNITS = 14, STRIPS = 4;
  Actor a[LAW_N];
  Squad u[UNITS];
  Ragdoll rag[RAG_ALL - RAG_N];
  int ragOf[RAG_ALL - RAG_N];
  Chopper heli;
  LawS::Strip strip[STRIPS];
  float stripT[STRIPS] = {};
  Rng r{9111};
  Look faces[64];
  int ids = 0;
  uint8_t holes[VEH_MAX] = {};
  uint32_t holesGen[VEH_MAX] = {};
  struct Report {
    float t, stars;
    int least;
    vec3 p;
  };
  std::vector<Report> calls;
  vec3 last, heroV;
  float unseen = 0, evade = 0, shown = 0, armed = 0, fought = 0, crimeT[4] = {}, spawnT = 0, blockT = 12, heliT = 0, rankT = 0, crookT = 140, answerT = 0,
        hurtT = 0, hp0 = 1, talkT = 0, beatT = 0;
  uint32_t known = 0;
  int shooters = 0, melee = 0, quick = 0;
  long tick = 0;
  float cap = 5, grip = 1;  // faces: looks by person number, so that a replay can still show who has left. last: where he was last seen; unseen: seconds ago;
                            // evade: 0..1 of the way to being forgotten; armed, fought: seconds left of "he has a gun", "he hits back"; known: the car they
                            // look for; quick: cars that come at once, after them a lost one takes its time to be replaced. Set by a running job every tick:
                            // cap: no more stars than this; grip: how many times longer an arrest takes

  // ---- for everyone else ----
  void init() {
    for (int &i : ragOf) i = -1;
  }
  void step(float dt);
  void write(Snap &s) const;
  void draw(MB &b, const Snap &s, const View &v);
  void crime(
      float stars, int least, vec3 p,
      bool certain = false);  // something the law minds: adds stars (fewer the more there are), at least `least`, if anybody saw it; certain: no witness needed
  void raise(float stars, int least) { hero.heat = std::max(hero.heat, std::min(cap, std::max(hero.heat + stars / (1 + .45f * hero.heat), least - .7f))); }
  void clear();  // resprayed, changed, forgiven: nobody looks for him any more
  void bribe() {
    if (hero.heat > 0) {
      hero.heat = std::max(0.f, ceilf(hero.heat - .01f) - 1);
      shown = hero.heat;
      if (hero.heat <= 0) clear();
    }
  }
  int thug(vec3 p, float yaw, int weapon, const Look &k, bool hostile = true,
           float hp = .6f);  // a gangster on foot; hostile: attacks on sight, else only when provoked. Returns his person number or -1
  int gang(int kind, vec3 p, float yaw, int crew, int weapon);  // a car full of them that hunts the player. Returns the vehicle or -1
  void enlist(int car, int crew);                               // a mission car whose Boot Boys come after the player from now on, bare-knuckled
  void rouse(int who, const char *s) {
    if (alive(who)) {
      Actor &n = a[who - NPC_N];
      if (!n.hostile) {
        n.hostile = true;
        n.job = Actor::HUNT;
        n.sayT = 0;
        say(n, s, 2.2f);
      }
    }
  }                // somebody hired by thug() has seen enough
  void callOff();  // the gangsters of a job go home
  bool alive(int who) const { return who >= NPC_N && who < NPC_ALL && a[who - NPC_N].on && !a[who - NPC_N].out; }
  void dismiss(int who) {
    if (who >= NPC_N && who < NPC_ALL) drop(who - NPC_N);
  }
  void puncture(int car, int wheel);
  bool wanted() const { return hero.heat > 0; }
  bool hunted() const { return hero.heat > 0 && unseen < 1.2f; }

  // ---- inside ----
  int person(int role, vec3 p, float yaw, int weapon, int unit = -1);
  void dress(int k, const Look &l);
  void drop(int k);
  void hit(int k, vec3 at, vec3 dv, float dmg);
  void hear();
  void watch(float dt);
  void spotted();
  void bust();
  int witness(vec3 p);
  void say(Actor &n, const char *s, float t = 1.6f);
  void act(int k, float dt);
  void brawl(int k, vec3 h, float d, float dt);
  void shootout(int k, vec3 h, float d, float dt);
  void go(Actor &n, vec3 to, float sp, float dt, bool face = true);
  vec3 course(Actor &n, vec3 d, float L);
  void shoot(int k);
  bool lineFree(vec3 o, vec3 to, int self);
  vec3 outOfCars(vec3 p, float r);
  vec3 mark(bool tyre = false);
  int unit(int kind, vec3 p, float yaw, int crew, int task);
  void drive(int i, float dt);
  void getOut(int i);
  void dispatch(float dt);
  bool spot(float r0, float r1, int side, vec3 &p, float &yaw);
  bool adopt();
  int room();
  void barricade(float left);
  void crooks();
  void answer(vec3 p);
  void stroll(Actor &n, float d, float dt);
  void tyres(float dt);
  void fly(float dt);
  int insiders(int i) const {
    int n = 0;
    for (auto &q : a) n += q.on && !q.out && q.unit == i;
    return n;
  }
  static vec3 eye(const Actor &n) { return n.p + vec3{0, 1.6f - .55f * n.crouch, 0}; }
};
static Police police;
// Somebody you would rather not meet: dark hood or track top, no tourist's camera. gang 0..3 gives a crew its colour.
static Look thugLook(Rng &r, int gang = 0) {
  static const uint32_t C[] = {0x7a1a1c, 0x1f4a2c, 0x23346e, 0x4a2a66};
  Look l = randomLook(r);
  l.fem = l.skirt = l.phones = l.open = false;
  l.bag = l.hold = l.wear = 0;
  l.topT = r.chance(.45f) ? 1 : r.chance(.5f) ? 6 : 2;
  l.top = r.chance(.55f) ? rgb(C[gang & 3]) : rgb(r.chance(.5f) ? 0x202227 : 0x2c2a28);
  l.top2 = rgb(C[gang & 3]);
  l.pants = rgb(r.chance(.5f) ? 0x1b1d22 : 0x2f3a4e);
  l.baggy = r.r(1.1f, 1.4f);
  l.shoeT = 0;
  l.shoe = rgb(0xd8d8d4);
  l.hatT = l.topT == 1 && r.chance(.5f) ? 5 : r.chance(.6f) ? 1 : 0;
  l.hat = l.hatT == 5 ? l.top : rgb(C[gang & 3]);
  if (l.hairT == 1 || l.hairT == 4 || l.hairT == 5 || l.hairT == 9) l.hairT = 3;
  l.beard = r.i(4);
  l.belly = 0;
  l.bulk = r.r(1.0f, 1.16f);
  l.glasses = r.chance(.2f);
  return l;
}
// Lott's men: helmet, reflective vest, big yellow boots.
static Look bootLook(Rng &r) {
  Look l = thugLook(r);
  l.topT = 2;
  l.top = l.top2 = l.hat = rgb(0xf5c518);
  l.pants = rgb(0x26282c);
  l.hatT = 7;
  l.wear = WR_VEST | WR_BELT;
  l.shoeT = 2;
  l.shoe = rgb(0xe8b81a);
  l.belly = r.r(0, .5f);
  return l;
}
static void lawHit(int i, vec3 at, vec3 dv, float dmg) { police.hit(i - NPC_N, at, dv, dmg); }
