// ============================================================================
//  11. STREET LIFE
//     The crowd: who is about at this hour, where they are going, what they
//     stop for, and what they make of the player. Pigeons and dogs. Traffic and
//     the police follow at the end.
// ============================================================================

// ---- what people say ---------------------------------------------------------
// One table for each situation. Life::speak picks a line nobody nearby is using and that has not been heard lately.
struct Lines {
  const char *const *v;
  int n;
};
#define SAY(name, ...)                                 \
  static const char *const name##_v[] = {__VA_ARGS__}; \
  static const Lines name{name##_v, (int)(sizeof name##_v / sizeof *name##_v)};

// the player on wheels
SAY(L_NEAR, "Watch it!", "Yo!", "Hey, I'm walkin' here!", "Whoa!", "Slow down!", "Sidewalk's for walkin'!", "You crazy?!", "Easy, hotshot!",
    "Where's the fire, kid?", "My knees can't take this.", "You got brakes on that thing?", "Learn to steer!", "I almost dropped my knish!", "Nice. Real nice.",
    "Your mother know you do this?")
SAY(L_BUMP, "Ow! What the--", "Are you KIDDING me?", "My coffee!", "Unbelievable!", "I'm calling the cops!", "Every. Single. Day.", "That was my good hip!",
    "You're paying for this suit!", "I just had this cleaned!", "Only in New York.", "I'll sue! My cousin's a lawyer!", "What am I, a speed bump?")
SAY(L_GASP, "Ohhh!", "Ooh, that hurt.", "You good?", "He's okay!", "Oof!", "Walk it off!", "Shake it off, kid!", "I felt that from here.",
    "That's gonna leave a mark.", "Put some ice on it!", "Somebody get him a bagel.", "And THAT is why I take the bus.")
SAY(L_CHEER, "YOOO!", "Did you see that?!", "That was crazy!", "Aw, sick!", "Get it!", "Do it again!", "Off the hook!", "Somebody film this kid!",
    "How is that even possible?", "Ten outta ten!", "My man!", "That's what I'm talkin' about!", "Bananas! Absolutely bananas!", "Kid's got rubber bones!",
    "Ma, you gotta see this!", "I'd pay to see that!", "Physics just quit!")
SAY(L_STUNT, "Did that thing just FLY?!", "He jumped it! He JUMPED it!", "Is this a movie?", "Where's the camera crew?", "Whoa-ho-ho!",
    "I gotta get my eyes checked.", "They do that every day here?", "Who gave him a license?!", "That's comin' outta the deposit!", "Look, up in the sky!")
SAY(L_WATCH, "This kid's pretty good.", "I used to skate. Then I got knees.", "Show us something!", "Do a kickflip!", "Is this gonna be on TV?",
    "My nephew does that. Not that good.", "Go big or go home!", "Keep it movin', kid!", "Five bucks says he falls.", "Ten says he doesn't.")
// cars and crashes
SAY(L_DODGE, "WHOA!", "Are you out of your MIND?!", "It's a SIDEWALK!", "Watch where you're goin'!", "Hey! HEY!", "You drive like my mother-in-law!",
    "The road's over THERE!", "Sweet mercy!", "Who taught you to drive?!", "I got a family!", "That's it, I'm movin' to Jersey!", "You nearly took my hat off!")
SAY(L_HORN, "Yeah, yeah, I hear ya!", "Honk at THIS!", "Lean on it, why don't ya!", "Hold your horses!", "I'm walkin' here!", "What, you got a baby in there?",
    "Go around!", "Relax, pal!")
SAY(L_CRASH, "Ooh, that's gonna cost him.", "Somebody call 911!", "Everybody okay?", "Did you see that?!", "And that's why I take the subway.",
    "There goes his insurance.", "That'll buff right out.", "He came outta nowhere!", "I saw the whole thing!", "Is that a hubcap?",
    "Alternate side parking, huh?", "Wait'll the wife hears about this.", "That was a nice car, too.")
SAY(L_LOOK, "What happened here?", "Give 'em some room, people!", "Anybody a doctor?", "I'm getting a picture of this.",
    "Nothin' to see here. Move over, I can't see.", "Oh, this is gonna be on the news.", "Is he breathing? He's breathing.", "Somebody get the guy some water!")
SAY(L_ROAD, "Come on, come on...", "Longest light in the city.", "Walk. Don't walk. Make up your mind.", "I could've been there by now.",
    "After you. No, after you.", "This light hates me.", "Is this thing even working?")
// guns, fists and trouble
SAY(L_GUN, "GUN!", "RUN!", "He's got a gun!", "Get down! GET DOWN!", "Oh no, oh no, oh no--", "Somebody call the cops!", "Not today! NOT TODAY!",
    "Get inside! Go!", "Move! Move! Move!", "I am NOT dying on a Tuesday!")
SAY(L_BOOM, "WHAT WAS THAT?!", "It's gonna blow!", "Everybody back!", "RUN! RUN!", "Holy smokes!", "My ears!", "Get away from the car!")
SAY(L_FIGHT, "Fight! Fight!", "Hey, break it up!", "Hit him with the left!", "Fuhgeddaboudit!", "I got five on the little guy!", "Take it to the Garden!",
    "Somebody do something! Not me.", "Ooooh, he felt that!", "Leave him alone!", "What is this, a hockey game?")
SAY(L_ANGRY, "You wanna go? Let's GO!", "Big mistake, pal!", "Oh, now you done it!", "You picked the wrong guy!", "I boxed Golden Gloves, ya bum!",
    "C'mere! C'MERE!", "Nobody touches the hat!", "That all you got?!", "I grew up on Flatbush Avenue!", "Put 'em up!")
SAY(L_HURT, "Ow! What's your problem?!", "Oh, COME on!", "Why?!", "What'd I ever do to you?", "Somebody help!", "Take the wallet! Take it!",
    "You're nuts! NUTS!", "Leave me alone!", "I have a dentist appointment!", "Not the face!")
SAY(L_RISE, "Ooh, my back...", "Did anybody get the plate?", "I'm alright. I'm alright.", "What hit me?", "I'm gonna feel that tomorrow.", "Where's my shoe?",
    "I need to sit down.", "That's it. I'm movin' to Florida.", "Is this heaven? No... it's Midtown.", "Ow. Ow. Ow. Ow.")
SAY(L_JACKED, "HEY! THAT'S MY CAR!", "Get outta my car!", "Stop! THIEF!", "I still got payments on that!", "My sandwich is in there!",
    "You won't get far, it's outta gas!", "That's my BROTHER'S car!", "Bring that back! BRING IT BACK!", "I just had it washed!")
SAY(L_JACKBIKE, "HEY! THAT'S MY BIKE!", "Get offa my bike!", "Stop! THIEF!", "My lunch is on that!", "I only just got that!",
    "It pulls to the left! Serves you right!", "That's my BROTHER'S bike!", "Bring that back! BRING IT BACK!", "I locked it! I ALWAYS lock it!")
SAY(L_JACKBUS, "HEY! That's a city BUS!", "There's people on there!", "You need exact change, pal!", "You can't steal the CROSSTOWN!", "Fine! YOU drive it!",
    "I got a schedule to keep!", "Bring that back! BRING IT BACK!")
SAY(L_JACKTRUCK, "HEY! THAT'S MY TRUCK!", "I got deliveries in there!", "The boss is gonna KILL me!", "Stop! THIEF!", "There's a piano in there!",
    "Bring that back! BRING IT BACK!")
SAY(L_JACKCOP, "That's a POLICE car, genius!", "You are in SO much trouble!", "Officer needs assistance! And a ride!",
    "Bring back that car! My lunch is in it!", "Stop! That's city property!")
SAY(L_YANK, "Outta the car! OUT!", "Gimme my car back!", "Got ya, ya punk!", "This is MY seat!")
SAY(L_COPS, "Hello, 911? You're not gonna believe this.", "Yeah, police? Send everybody.", "Officer! OFFICER!", "Yes, I'll hold. I'll HOLD?!",
    "I need the cops, corner of right here!", "He's wearing... clothes. Regular clothes!", "Yes ma'am, I can describe him.",
    "They're putting me on hold again!")
SAY(L_AIMED, "Okay! Okay! Easy!", "Take it, take whatever you want!", "I got forty bucks and a MetroCard!",
    "Don't shoot! I'm a baseball fan, I've suffered enough!", "Be cool, man. Be cool.", "Hands are up! See? Up!")
SAY(L_FLEE, "AAAH!", "Help!", "Outta my way!", "Go, go, go!", "Taxi! TAXI!", "He's nuts!", "I'm too young! I'm fifty-three!", "Somebody stop him!", "Mommyyy!")
// daily life
SAY(L_PHONE, "I'm on the corner. No, the OTHER corner.", "Can you hear me now? ...Now?", "Buy low! Low! LOW!", "You're breaking up. No, the phone!",
    "I'm five minutes away. (I'm not.)", "Tell him I'm in a meeting.", "Ma. Ma. MA. I ate.", "So I says to him, I says...",
    "What do you mean the deal fell through?", "I got nights and weekends free!", "Who is this? No, who is THIS?", "Yeah, I'm in the city. It's loud.",
    "He sent it by fax. By FAX!", "No, you hang up.", "I paid three hundred for this phone.")
SAY(L_CHAT, "So he says to me, he says...", "Get outta here!", "No! He did NOT.", "Two bedrooms, eighteen hundred. Can you believe it?",
    "I'm tellin' ya, best slice in the city.", "You gotta see this show.", "She moved to HOBOKEN.", "That's what I said!",
    "It's not the heat, it's the humidity.", "Next year's their year. I can feel it.", "Rent-controlled! Since 1974!",
    "And then the pigeon took the WHOLE sandwich.", "I don't cook. I have menus.", "The seven train? Don't get me started.", "You call that a bagel?",
    "He's an actor. So, a waiter.")
SAY(L_TOURIST, "Excuse me, is this the Empire State?", "Everything is so TALL!", "Honey, get the billboard in!", "Which way is Times Square?",
    "Are we in Brooklyn?", "Say cheese!", "It smells... historic.", "Is that a real cowboy?", "The guidebook said nothing about this.",
    "Eleven dollars for a SANDWICH?", "Do we tip him?", "I think that man is famous.", "Look! Steam! From the street!", "One more picture. Just one more.")
SAY(L_BIZ, "Outta the way, I'm late.", "Move it, people!", "Sell. SELL!", "I need it yesterday.", "Lunch is for interns.", "Synergy. Remember that word.",
    "I bill by the minute, pal.", "The market's down again...")
SAY(L_WALK, "Smells like pretzels.", "Pigeons. Rats with wings.", "Where'd I park?", "Love this town.", "Eight million people and I step in gum.",
    "Is that a cloud? I don't trust it.", "Coffee first. Then the world.", "They're digging up the street AGAIN?", "I walked thirty blocks today. Thirty!",
    "Every shoe store has a going-out-of-business sale. For ten years.", "Best city in the world. Worst parking.", "Home team lost again.")
SAY(L_VEND, "Hot dogs! Get 'em while they're hot!", "Mustard, onions, the works!", "Pretzels here! Pretzels!", "Three dollars, my friend!",
    "Cold soda! Ice cold!", "Hey boss, you hungry?", "Best dog in the city! Ask anybody!", "Who's next? You? You!", "No sauerkraut? Who raised you?")
SAY(L_BUY, "One with everything.", "Extra mustard, chief.", "That's a hot dog.", "Three dollars? It was one-fifty!", "Mmm. Worth it.",
    "Hold the onions, I got a date.", "Keep the change.")
SAY(L_HAIL, "TAXI!", "Yo, taxi!", "Hey! Over here!", "He was empty! He was EMPTY!", "Midtown! I'm going to Midtown!", "Come on, light's on!",
    "Fifteen minutes. Fifteen!")
SAY(L_PAPER, "Huh. Page Six is all lies.", "They blew it in the ninth.", "Says here it might rain.", "Seven letters... 'nuisance'...", "Rents are up. Shocker.",
    "Horoscope says stay home.")
SAY(L_PIC, "Say cheese!", "Smile! You're in New York!", "A little to the left!", "This is going in the album.", "Did you blink? You blinked.",
    "Twenty-four exposures, make it count.")
SAY(L_JOG, "On your left!", "Pace... is... good...", "Six more miles!", "Coming through!", "Why do I do this?")
SAY(L_DOG, "Good boy!", "He doesn't bite. Much.", "Come on, do your business.", "Leave the pigeon alone, Rocky.", "Heel! HEEL! ...Close enough.",
    "He's a rescue. So am I.")
SAY(L_RAIN, "Five bucks for this umbrella. Five!", "There goes my hair.", "Told ya it was gonna rain.", "Every cab's taken. Of course.",
    "I just HAD these shoes shined!", "Nice weather for ducks.")
SAY(L_NIGHT, "City that never sleeps. I'm tryin' to.", "You know a place that's open?", "One more, then home.", "I love this town at night.",
    "Which way's the after-party?", "Hold the last train!")
SAY(L_PARK, "You forget you're in the city.", "Smell that? Trees!", "Watch out for the horses.", "Leaves are turning.", "I'd live here if they let me.",
    "Did that squirrel just wink at me?")
SAY(L_BRIDGE, "Don't look down.", "What a view, huh?", "Halfway! I think.", "You can see Jersey from here. Sorry.", "It's windy up here!",
    "Get the skyline behind us!")
SAY(L_JERSEY, "We got parking here, y'know.", "That's the best view of the city. From HERE.", "City people...", "Right on red, buddy!",
    "Tomatoes are comin' in nice.", "Nobody pumps their own gas.", "Turnpike's a mess.")
SAY(L_DANCE, "Drop it!", "That's my JOINT!", "Turn it up!", "Ayyyy!", "Uh! Uh!", "Rock with it!", "Who brought the tape? RESPECT.")
SAY(L_STARE, "Can I help you?", "You want somethin'?", "Do I know you?", "What are you lookin' at?", "Personal space, pal.", "Nice shoes.",
    "I don't have any change.")
SAY(L_THANKS, "Thanks, bub.", "Watch your step.", "'Scuse me.", "Pardon.", "Comin' through.")
SAY(L_SPLASH, "He went IN!", "In the HUDSON?! Oh, buddy, no.", "Man overboard!", "You're gonna need shots for that.", "Hope he can swim!")
#undef SAY
// ---- where people walk -------------------------------------------------------
// Straight stretches of pavement, crosswalks, park paths, the bridge's walkways and the plaza, joined at nodes. Every link exists twice, once for each
// direction. Built once from the map; what stands in the way is seen by the walkers themselves.
struct WalkNet {
  enum Kind { SIDE, CROSS, PATH, DRIVE, PLAZA, DECK, PIER, TOWN };  // DRIVE: the park loop, shared with joggers. DECK: the bridge
  struct Link {
    int a = 0, b = 0, rev = 0;
    vec3 p, d;
    float len = 0, lo = -1, hi = 1;
    int kind = SIDE, nd = -1, ph = 0;
  };  // lo..hi: room to either side, right positive. nd, ph: the signal and the traffic a crosswalk waits for, nd -1 without one
  struct Node {
    vec3 p;
    std::vector<int> out;
  };
  std::vector<Node> node;
  std::vector<Link> link;
  static constexpr float CELL = 40;
  static const int CX = 100, CZ = 66;
  std::vector<std::vector<int>> cell;
  struct Corner {
    int n;
    const Poly *pad;
    int id;
  };
  std::vector<Corner> corner;
  std::deque<Poly> own;

  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }  // right hand of a heading
  int add(vec3 p) {
    node.push_back({p, {}});
    return (int)node.size() - 1;
  }
  int join(int a, int b, int kind, float lo, float hi) {
    vec3 e = node[b].p - node[a].p;
    float L = len(e);
    if (a == b || L < .1f) return -1;
    int i = (int)link.size();
    Link l;
    l.a = a;
    l.b = b;
    l.rev = i + 1;
    l.p = node[a].p;
    l.d = e / L;
    l.len = L;
    l.lo = lo;
    l.hi = hi;
    l.kind = kind;
    link.push_back(l);
    l.a = b;
    l.b = a;
    l.rev = i;
    l.p = node[b].p;
    l.d = l.d * -1.f;
    l.lo = -hi;
    l.hi = -lo;
    link.push_back(l);
    node[a].out.push_back(i);
    node[b].out.push_back(i + 1);
    return i;
  }
  // Puts a node on a link at the point nearest q, or returns the end that is close by.
  int split(int i, vec3 q) {
    Link A = link[i];
    float s = clampf(dot(q - A.p, A.d), 0, A.len);
    if (s < 2.5f) return A.a;
    if (A.len - s < 2.5f) return A.b;
    int m = add(A.p + A.d * s), r = A.rev, n = (int)link.size();
    Link f = A, g = link[r];
    link[i].b = m;
    link[i].len = s;
    link[r].b = m;
    link[r].len = A.len - s;
    f.a = m;
    f.p = node[m].p;
    f.len = A.len - s;
    f.rev = r;
    g.a = m;
    g.p = node[m].p;
    g.len = s;
    g.rev = i;
    link.push_back(f);
    link.push_back(g);
    link[i].rev = n + 1;
    link[r].rev = n;
    node[m].out = {n, n + 1};
    return m;
  }
  int nearest(vec3 p, float maxD, int skip = 0) const {  // brute force, for building; skip: bit per kind
    int b = -1;
    float bd = maxD;
    for (size_t i = 0; i < link.size(); i++) {
      const Link &l = link[i];
      if (skip >> l.kind & 1) continue;
      float s = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * s);
      if (d < bd) {
        bd = d;
        b = (int)i;
      }
    }
    return b;
  }
  void tie(int n, float maxD, int kind, int skip) {
    int l = nearest(node[n].p, maxD, skip | 1 << CROSS);
    if (l < 0) return;
    int m = split(l, node[n].p);
    if (m != n) join(n, m, kind, -1, 1);
  }
  std::vector<int> strip(std::vector<vec3> p, int kind, float lo, float hi, bool closed = false) {
    std::vector<int> o;
    for (vec3 q : p) o.push_back(add(q));
    for (size_t i = 0; i + 1 < o.size(); i++) join(o[i], o[i + 1], kind, lo, hi);
    if (closed) join(o.back(), o[0], kind, lo, hi);
    return o;
  }
  // A loop of pavement inside a kerb outline.
  void loop(const Poly &pad, float in, float walk, float y, int id, int kind, const std::function<bool(vec3, vec3)> &skip = nullptr) {
    Poly q = insetPoly(pad, [&](vec2) { return in; });
    if (q.size() < 3) return;
    float sg = polyArea(q) > 0 ? 1.f : -1.f;
    own.push_back(pad);
    std::vector<int> n;
    for (vec2 c : q) {
      n.push_back(add({c.x, y, c.y}));
      corner.push_back({n.back(), &own.back(), id});
    }
    for (size_t i = 0; i < n.size(); i++) {
      int a = n[i], b = n[(i + 1) % n.size()];
      vec3 e = node[b].p - node[a].p;
      if (len(e) < .5f || (skip && skip(node[a].p, node[b].p))) continue;
      vec3 r = side(norm(e));
      vec2 inw = vec2{-e.z, e.x} * sg;
      bool in_ = r.x * inw.x + r.z * inw.y > 0;
      float k = in - .75f, w = walk - in - .45f;
      join(a, b, kind, in_ ? -k : -w, in_ ? w : k);
    }
  }
  static bool inside(const Poly &p, float x, float z) {
    float s = polyArea(p) > 0 ? 1.f : -1.f;
    for (size_t i = 0; i < p.size(); i++) {
      vec2 a = p[i], b = p[(i + 1) % p.size()];
      if (((b.x - a.x) * (z - a.y) - (b.y - a.y) * (x - a.x)) * s < 0) return false;
    }
    return true;
  }
  // Crosswalks: from every corner straight ahead to the nearest corner on the far side of the road.
  void crossings() {
    const vec3 D[4] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}};
    std::vector<std::vector<int>> grid(CX * CZ);
    for (size_t i = 0; i < corner.size(); i++) grid[cellOf(node[corner[i].n].p)].push_back((int)i);
    for (size_t i = 0; i < corner.size(); i++)
      for (int k = 0; k < 4; k++) {
        vec3 c = node[corner[i].n].p;
        if (inside(*corner[i].pad, c.x + D[k].x * 4, c.z + D[k].z * 4)) continue;
        int best = -1;
        float bd = 36;
        int g = cellOf(c);
        for (int dz = -1; dz <= 1; dz++)
          for (int dx = -1; dx <= 1; dx++) {
            int h = g + dz * CX + dx;
            if (h < 0 || h >= CX * CZ) continue;
            for (int j : grid[h])
              if (corner[j].id != corner[i].id) {
                vec3 e = node[corner[j].n].p - c;
                float a = dot(e, D[k]);
                if (a > 9 && a < bd && len(e - D[k] * a) < 4.2f) {
                  bd = a;
                  best = j;
                }
              }
          }
        if (best <= (int)i) continue;
        vec3 m = (c + node[corner[best].n].p) * .5f;
        int nd = -1;
        float nb = 30;
        for (size_t q = 0; q < gMap.node.size(); q++)
          if (gMap.node[q].signal) {
            float d = len(gMap.node[q].p - m);
            if (d < nb) {
              nb = d;
              nd = (int)q;
            }
          }
        int l = join(corner[i].n, corner[best].n, CROSS, -1.5f, 1.5f);
        if (l >= 0)
          for (int q : {l, l + 1}) {
            link[q].nd = nd;
            link[q].ph = k < 2 ? 0 : 1;
            if (nd >= 0 && len(gMap.node[nd].p - vec3{264, 0, -912}) < 1) {
              const bool r = dot(m - gMap.node[nd].p, side(link[q].d)) > 0;
              link[q].lo = r ? -.2f : -2;
              link[q].hi = r ? 2 : .2f;
            }
          }  // at the rotary they keep off the ring
      }
  }
  static int cellOf(vec3 p) {
    int a = std::max(0, std::min(CX - 1, (int)((p.x - MAP_X0) / CELL))), b = std::max(0, std::min(CZ - 1, (int)((p.z - MAP_Z0) / CELL)));
    return b * CX + a;
  }
  void build() {
    // the city's own blocks; the pavements of 57th Street under the bridge approach belong to the viaduct
    for (auto &b : gMap.block) {
      if (b.special == BK_PARK || (b.special == BK_BRYANT && b.n == 40)) continue;
      int k = 0;
      for (auto &p : b.pad)
        if (fabsf(polyArea(p)) > 260)
          loop(p, 2.4f, 5.1f, CURB, b.id * 4 + k++, SIDE,
               [](vec3 a, vec3 c) { return fabsf(a.z - BR_Z) < 14 && fabsf(c.z - BR_Z) < 14 && std::min(a.x, c.x) < avX(A10) - 9; });
    }
    {
      Poly pk = {{272, -1405}, {784, -1405}, {784, -921}, {272, -921}};
      loop(pk, 2.4f, 4.7f, CURB, 9000, SIDE);
      for (int s = 0; s < 2; s++) {
        float z = stZ(60) + 8.4f;
        int l = nearest({s ? 781.6f : 274.4f, CURB, z}, 3);
        if (l >= 0) corner.push_back({split(l, {s ? 781.6f : 274.4f, CURB, z}), corner.back().pad, 9000});
      }
    }
    auto stops = [&](float x, float z0, float z1, float y, int kind, float lo, float hi, std::vector<float> at, float out, int id) {
      std::vector<vec3> p{{x, y, z0}};
      std::sort(at.begin(), at.end());
      for (float z : at)
        if (z > z0 + 3 && z < z1 - 3) p.push_back({x, y, z});
      p.push_back({x, y, z1});
      own.push_back({{x - out, z0}, {x + out, z0}, {x + out, z1}, {x - out, z1}});
      const Poly *pad = &own.back();
      auto n = strip(p, kind, lo, hi);
      for (int q : n) corner.push_back({q, pad, id});
      return n;
    };
    std::vector<float> zs;
    for (int n = ST_LO; n <= ST_HI; n++)
      for (float s : {-1.f, 1.f}) zs.push_back(stZ(n) + s * (stHW(n) + 2.4f));
    const float RZ = RAMP_FOOT.z, G = RAMP_HW + 3;
    for (vec2 z : {vec2{-985, RZ - G}, vec2{RZ + G, 1000}}) {
      stops(-454.9f, z.x, z.y, CURB, SIDE, -.6f, 1.0f, zs, 3, 9001);
      std::vector<vec3> p;
      for (float a = z.x + 4; a < z.y; a += 38) p.push_back({-471.5f, CURB, a});
      auto n = strip(p, PIER, -3.2f, 3.2f);
      for (size_t i = 1; i < n.size(); i += 3) tie(n[i], 20, PIER, 1 << PIER);
    }
    {
      const float x = avX(A1) + 8 + 2.4f;
      float z = stZ(ST_HI);
      for (int s : {59, 42, 34, 32}) {
        float e = s == 32 ? stZ(33) : stZ(s) - stHW(s);
        stops(x, z + 2.4f, e - 2.4f, CURB, SIDE, -1.7f, 1.7f, zs, 3, 9100 + s);
        z = s == 32 ? 0 : stZ(s) + stHW(s);
      }
    }
    // Jersey: two columns of blocks, and one pavement along either edge of town
    std::vector<float> nz;
    for (float q : NJ_ST)
      for (float s : {-1.f, 1.f}) nz.push_back(q + s * (NJ_HW + 1.7f));
    const float NY = NJ_Y + CURB;
    for (int k = 0; k < 9; k++)
      for (int c = 0; c < 2; c++) {
        float a = NJ_ST[k] + NJ_HW, b = NJ_ST[k + 1] - NJ_HW;
        if (!c && k == 2) a = BR_Z + TOLL_HW;
        if (!c && k == 1) b = BR_Z - TOLL_HW;
        Poly q = c ? Poly{{NJ_AV[2] + NJ_HW, a}, {NJ_AV[1] - NJ_HW, a}, {NJ_AV[1] - NJ_HW, b}, {NJ_AV[2] + NJ_HW, b}}
                   : Poly{{NJ_AV[1] + NJ_HW, a}, {NJ_AV[0] - NJ_HW, a}, {NJ_AV[0] - NJ_HW, b}, {NJ_AV[1] + NJ_HW, b}};
        loop(q, 1.8f, 3.5f, NY, 9200 + k * 2 + c, TOWN);
      }
    for (int s = 0; s < 2; s++) {
      float x = s ? NJ_AV[0] + NJ_HW + 2 : NJ_AV[2] - NJ_HW - 1.8f, h = s ? BR_HW + 3 : 11;
      stops(x, NJ_ST[0], BR_Z - h, NY, TOWN, -1.2f, 1.2f, nz, 3, 9300 + s * 4);
      stops(x, BR_Z + h, NJ_ST[9], NY, TOWN, -1.2f, 1.2f, nz, 3, 9301 + s * 4);
    }
    crossings();
    for (int k = 0; k < (int)link.size(); k += 2)
      if (link[k].kind == CROSS && link[k].p.x < NJ_SHORE && link[k].nd >= 0 && len(gMap.node[link[k].nd].p - link[k].p) > 24) link[k].nd = link[k + 1].nd = -1;
    // the bridge, with a gap to look both ways where the ramps join
    for (float s : {-1.f, 1.f}) {
      int last = -1;
      float w0 = s > 0 ? -559 : -566, w1 = s > 0 ? -535 : -550;
      std::vector<float> xs;
      for (float x = -104; x > w1 + 6; x -= 24) xs.push_back(x);
      xs.push_back(w1 + 3);
      xs.push_back(w0 - 3);
      for (float x = w0 - 24; x > BR_X2 + 6; x -= 24) xs.push_back(x);
      xs.push_back(BR_X2 - 1);
      for (float x : xs) {
        int n = add({x, x < BR_X2 ? NY : bridgeY(x) + .17f, BR_Z + s * 11.5f});
        if (last >= 0)
          join(last, n, x == w0 - 3 ? CROSS : DECK, -.75f, .75f);
        else
          tie(n, 16, SIDE, 0);
        last = n;
      }
      tie(last, 45, TOWN, 1 << DECK);
    }
    // Central Park
    const auto &ways = Kit::East::ways();
    size_t first = node.size();
    for (auto &w : ways) {
      std::vector<vec3> p;
      int n = (int)w.p.size(), k = w.road ? 4 : 3;
      for (int i = 0; i < n; i += k) p.push_back({w.p[i].x, terrainY(w.p[i].x, w.p[i].y) + .02f, w.p[i].y});
      if ((n - 1) % k) p.push_back({w.p[n - 1].x, terrainY(w.p[n - 1].x, w.p[n - 1].y) + .02f, w.p[n - 1].y});
      bool loop_ = &w == &ways[0];
      if (loop_) p.pop_back();
      float h = w.w * .5f - .45f;
      auto o = strip(p, w.road ? DRIVE : PATH, -h, h, loop_);
      if (!loop_)
        for (int e : {o.front(), o.back()}) {
          int b = -1;
          float bd = 12;
          for (size_t i = 0; i < node.size(); i++)
            if (std::find(o.begin(), o.end(), (int)i) == o.end()) {
              float d = len(node[i].p - node[e].p);
              if (d < bd && i >= first) {
                bd = d;
                b = (int)i;
              }
            }
          if (b >= 0)
            join(e, b, PATH, -h, h);
          else
            tie(e, 9, PATH, 1 << PATH | 1 << DRIVE);
        }
    }
    // the skate block: a loop through the plaza, and ways over the closed street
    auto pl = strip({{-.5f, CURB, 10.4f},
                     {.8f, CURB, 14.4f},
                     {-1.f, CURB, 27},
                     {-1, CURB, 36},
                     {6.4f, CURB, 37.2f},
                     {7, CURB, 41},
                     {-7.4f, 1.4f, 41},
                     {-20, 1.4f, 37.4f},
                     {-34.4f, 1.4f, 36},
                     {-34.2f, CURB, 26.6f},
                     {-35.6f, CURB, 21.6f},
                     {-31, CURB, 15},
                     {-22, CURB, 14.1f},
                     {-12, CURB, 14.7f}},
                    PLAZA, -.8f, .8f, true);
    tie(pl[0], 6, PLAZA, 1 << PLAZA);
    tie(pl[12], 9, PLAZA, 1 << PLAZA);
    for (float x : {-37.f, 6.f, 30.f, 47.f}) {
      int a = nearest({x, CURB, -8.4f}, 3, 1 << PLAZA), b = nearest({x, CURB, 8.4f}, 3, 1 << PLAZA);
      if (a < 0 || b < 0) continue;
      a = split(a, {x, CURB, -8.4f});
      b = split(b, {x, CURB, 8.4f});
      join(a, b, PLAZA, -1.4f, 1.4f);
    }
    cell.assign(CX * CZ, {});
    for (int i = 0; i < (int)link.size(); i++)
      if (link[i].rev > i) {
        int last = -1;
        const Link &l = link[i];
        for (float s = 0;; s += 10) {
          int c = cellOf(l.p + l.d * std::min(s, l.len));
          if (c != last) cell[c].push_back(i);
          last = c;
          if (s >= l.len) break;
        }
      }
    corner.clear();
    own.clear();
  }
  template <class F>
  void near(vec3 p, float r, F &&fn) const {
    int a0 = (int)((p.x - r - MAP_X0) / CELL), a1 = (int)((p.x + r - MAP_X0) / CELL), b0 = (int)((p.z - r - MAP_Z0) / CELL),
        b1 = (int)((p.z + r - MAP_Z0) / CELL);
    for (int b = std::max(0, b0); b <= std::min(CZ - 1, b1); b++)
      for (int a = std::max(0, a0); a <= std::min(CX - 1, a1); a++)
        for (int i : cell[b * CX + a]) fn(i);
  }
  // The stretch of pavement nearest to p, -1 when there is none within r. s: how far along it.
  int find(vec3 p, float r, float *s = nullptr) const {
    int b = -1;
    float bd = r, bs = 0;
    near(p, r, [&](int i) {
      const Link &l = link[i];
      float q = clampf(dot(p - l.p, l.d), 0, l.len), d = len(p - l.p - l.d * q) + (l.kind == CROSS ? 2 : 0);
      if (d < bd) {
        bd = d;
        b = i;
        bs = q;
      }
    });
    if (s) *s = bs;
    return b;
  }
};
// ---- gestures, and the things people carry -----------------------------------
// All of it works from the snapshot: NpcS::hold says what the free hand is busy with, NpcS::phone how far into it, NpcS::kit what comes along.
enum Hold {
  HD_NONE,
  HD_CALL,
  HD_TEXT,
  HD_BOOTH,
  HD_PAPER,
  HD_SMOKE,
  HD_CAMERA,
  HD_EAT,
  HD_MAP,
  HD_HAIL,
  HD_NOD,
  HD_DANCE,
  HD_DIVE,
  HD_TONGS,
  HD_POINT,
  HD_FOLD,
  HD_LIMP
};                                                                       // DIVE: rolling out of the way, NpcS::a seconds into it. DANCE: b which dance
enum KitBits { KT_UMBRELLA = 1, KT_DOG = 2, KT_PRAM = 4, KT_LEFT = 8 };  // LEFT: the right hand is loaded, so gestures use the left

// Everybody drawn lately, so that a snapshot can name its clothes even after its owner is gone.
struct Wardrobe {
  static const int N = 4096;
  std::vector<Look> l = std::vector<Look>(N);
  std::vector<float> worn = std::vector<float>(N, -100.f);
  int at = 0;
  int put(const Look &k) {
    for (int i = 0; i < N; i++) {
      at = (at + 1) % N;
      if (gTime - worn[at] > 30 || gTime < worn[at]) break;
    }
    l[at] = k;
    worn[at] = gTime;
    return at;
  }
  const Look &operator[](int i) const { return l[i & (N - 1)]; }
};  // worn: when somebody last had it on, so that a replay finds it
static Wardrobe gWardrobe;

// Somebody a long way off: a coat, four sticks and a hat, a third of the work of drawPerson's coarsest level.
static void drawFar(MB &b, const Skel &s, const Look &L) {
  const vec3 *j = s.j;
  const vec3 up = norm(j[J_CHEST] - j[J_PELVIS]), hr = norm(j[J_HIPR] - j[J_HIPL]), sr = norm(j[J_SHR] - j[J_SHL]), f = norm(cross(up, hr)),
             T = L.top * std::min(1.f, .62f / std::max(L.top.x, std::max(L.top.y, L.top.z)));
  const float w = L.bulk * (L.topT == 0 ? 1 : 1.1f);
  const bool longs = L.topT == 3 || L.skirt, bare = L.wear & WR_SHORTS;
  vec3 lo = j[J_PELVIS] - up * (longs ? .50f : .14f), c = L.wear & WR_VEST ? vec3{.80f, .30f, .04f} : T, leg = L.skirt ? L.trim : L.pants,
       arm = L.topT == 0 && !L.longS ? L.skin : T;
  Ring r[] = {{lo, f * (.13f * w), hr * (.185f * w), L.skirt ? L.pants : c * .85f, M_CLOTH},
              {j[J_PELVIS] + up * .13f, f * (.115f * w), hr * (.165f * w), c, M_CLOTH},
              {j[J_CHEST] + up * .02f, f * (.125f * w), sr * (.20f * w), c, M_CLOTH},
              {j[J_NECK] - up * .01f, f * .055f, sr * .075f, c * .9f, M_CLOTH}};
  b.loft(r, 4, 5);
  for (int q = 0; q < 2; q++) {
    int h = q ? J_HIPR : J_HIPL, a = q ? J_SHR : J_SHL;
    b.st = S(leg, M_CLOTH, .9f);
    b.cyl(j[h], j[h + 1], .085f, .068f, 4, false);
    b.st = S(bare ? L.skin : leg, M_CLOTH, .9f);
    b.cyl(j[h + 1], j[h + 2], .066f, .054f, 4, false);
    b.st = S(L.shoe, M_CLOTH, .7f);
    b.cyl(j[h + 2] - vec3{0, .035f, 0}, j[q ? J_TOER : J_TOEL], .050f, .030f, 3, false);
    b.st = S(T, M_CLOTH, .9f);
    b.cyl(j[a], j[a + 1], .056f * w, .050f * w, 3, false);
    b.st = S(arm, M_CLOTH, .9f);
    b.cyl(j[a + 1], j[a + 2], .048f, .036f, 3, false);
  }
  vec3 fw = norm(j[J_LOOK] - j[J_HEAD]);
  b.st = S(L.skin, M_SKIN, .55f);
  b.ball(j[J_HEAD] + fw * .012f, {.088f, .122f, .088f}, 5, 4);
  b.st = S(L.hatT ? L.hat : L.hair, M_CLOTH, .9f);
  b.ball(j[J_HEAD] - fw * .025f + vec3{0, .045f, 0}, {.098f, .100f, .098f}, 5, 3);
  if (L.bag == 1) {
    b.st = S(L.bagC, M_CLOTH, .9f);
    b.box(j[J_CHEST] - f * .19f - up * .06f, {.09f, .19f, .09f});
  }
}
static vec3 petCoat(int id) {
  static const unsigned c[] = {0x8a5c34, 0x2a2420, 0xb09468, 0xc8bca8, 0x5a4030, 0xa8743c};
  return rgb(c[(unsigned)id % 6]);
}
static float petSize(int id) {
  static const float s[] = {1.f, .92f, .55f, .62f, 1.12f, .5f};
  return s[(unsigned)id * 7 % 6];
}

static Skel personSkel(const NpcS &n, const Look &L, const Snap &s) {
  if (n.hold == HD_DIVE) return clipSkel(n.p, n.yaw, CL_ROLL, n.a, L);
  if (n.pose == PK_SIT && n.a < .98f) {
    vec3 f = yawDir(n.yaw), g = n.p + f * ((n.b < 0 ? -.55f : .55f) * (1 - n.a));
    g.y = std::max(W.ground(g.x, g.z, n.p.y + .05f).y, n.p.y - .52f);
    return blendSkel(walkSkel(g, n.yaw, n.phase, 0, 0, 0, false, L, 0), walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, L, 0), smooth(0, 1, n.a));
  }
  Skel k = npcSkel(n, L, s);
  if (n.pose == PK_SIT)
    for (int h : {(int)J_HIPL, (int)J_HIPR})
      if (float g = W.ground(k.j[h + 2].x, k.j[h + 2].z, n.p.y).y + .085f - k.j[h + 2].y; g > .005f && g < .5f) {
        for (int q : {h + 2, (int)(h == J_HIPL ? J_TOEL : J_TOER), (int)(h == J_HIPL ? J_SOL : J_SOR)}) k.j[q].y += g;
        k.j[h + 1] = ik2(k.j[h], k.j[h + 2], THIGH * L.scale, SHIN * L.scale, yawDir(n.yaw) + vec3{0, .3f, 0});
      }  // feet up on a step
  if (n.pose == PK_RAGDOLL || n.pose == PK_FALLEN || n.pose == PK_COWER || n.pose == PK_PUNCH || n.pose == PK_HANDSUP || n.pose == PK_AIM) return k;
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x};
  vec3 *j = k.j;
  const float sc = L.scale, t0 = s.t;
  const int id = n.id;
  const bool left = n.kit & KT_LEFT;
  const float S0 = left ? -1.f : 1.f;
  auto reach = [&](int q, vec3 h, float w, vec3 pole, vec3 palm) {
    int a = q ? J_SHR : J_SHL;
    vec3 e = lerp(j[a + 2], h, w);
    j[a + 1] = ik2(j[a], e, UARM * sc, FARM * sc, pole);
    j[a + 2] = e;
    int pm = q ? J_PMR : J_PML;
    j[pm] = lerp(j[pm] - j[a + 2] + e, e + palm, w);
  };
  const int fr = left ? 0 : 1;
  vec3 lk = norm(j[J_LOOK] - j[J_HEAD]);
  if (fabsf(n.gaze) > .01f) lk = qrot(qaxis(U, -n.gaze), lk);
  const vec3 ch = j[J_CHEST], hd = j[J_HEAD];
  float w = smooth(0, 1, n.phone);
  const vec3 out = Rt * S0;
  if (w > .01f) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH:
        reach(fr, hd + out * .145f + F * .015f - U * .065f, w, out * .55f - U - F * .1f, out * -.075f);
        break;
      case HD_TEXT:
        reach(fr, ch + F * .25f - U * .05f + out * .05f, w, out * .5f - U, U * -.075f);
        lk = lerp(lk, norm(F * .75f - U * .7f), w);
        break;
      case HD_SMOKE: {
        float u = fmodf(t0 * .16f + id * .37f, 1.f), up = smooth(0, .12f, u) * smooth(.38f, .26f, u);
        reach(fr, lerp(j[left ? J_HIPL : J_HIPR] + out * .16f + F * .10f - U * .02f, hd + F * .125f + out * .02f - U * .085f, up), w, out - U * .8f, F * -.07f);
        break;
      }
      case HD_EAT: {
        float u = fmodf(t0 * .30f + id * .61f, 1.f), up = smooth(0, .18f, u) * smooth(.45f, .32f, u);
        reach(fr, lerp(ch + F * .24f + out * .08f - U * .14f, hd + F * .135f - U * .08f, up), w, out * .6f - U, F * -.05f + U * -.05f);
        break;
      }
      case HD_CAMERA:
      case HD_PAPER:
      case HD_MAP: {
        bool cam = n.hold == HD_CAMERA;
        vec3 c = cam ? hd + F * .175f - U * .02f : ch + F * .34f + U * (n.pose == PK_SIT ? .02f : .06f);
        float g = cam ? .055f : .25f;
        for (int q = 0; q < 2; q++) {
          if (!q && L.hold) continue;
          if (q && left && !cam) continue;
          float z = q ? 1.f : -1.f;
          reach(q, c + Rt * (z * g), w, Rt * z * .8f - U, cam ? Rt * (z * -.06f) : Rt * (z * -.03f) + U * .07f);
        }
        if (!cam) lk = lerp(lk, norm(F * .8f - U * .45f), w * .9f);
        break;
      }
      case HD_HAIL:
        reach(fr, j[fr ? J_SHR : J_SHL] + U * (.46f + .03f * sinf(t0 * 5 + id)) + F * .20f + out * .06f, w, out + F * .2f, F * .07f);
        break;
      case HD_POINT:
        reach(fr, j[fr ? J_SHR : J_SHL] + yawDir(n.yaw + n.gaze) * .52f + U * .10f, w, out - U * .4f, U * -.07f);
        break;
      case HD_FOLD:
        reach(1, ch - Rt * .115f + F * .185f - U * .145f, w, Rt * .7f - U, F * -.07f);
        reach(0, ch + Rt * .085f + F * .165f - U * .205f, w, Rt * -.7f - U, F * -.07f);
        break;
      case HD_TONGS: {
        float a = t0 * 1.4f + id;
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f;
          reach(q, ch + F * (.36f + .05f * sinf(a * (q ? 1.f : .7f))) + Rt * (z * .15f + .06f * sinf(a * .6f)) - U * (.26f - .03f * sinf(a * 2.1f)), w,
                Rt * z * .8f - U, U * -.07f);
        }
        lk = lerp(lk, norm(F * .8f - U * .5f), w * .5f * (1 + sinf(a * .3f)));
        break;
      }
      case HD_LIMP: {
        float d = .5f + .5f * sinf(n.phase);
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR})
          j[q] += (F * .10f - U * (.05f + .03f * d) + out * .03f) * w;
        reach(fr, j[left ? J_HIPL : J_HIPR] + out * .11f + F * .06f + U * .06f, w, out - F * .4f, out * -.07f);
        lk = norm(lk - U * .35f);
        break;
      }
      case HD_NOD: {
        float t = t0 * TAU * 1.5f, nod = .5f + .5f * cosf(t), sw = sinf(t * .5f) * .022f;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += Rt * (sw * w);
        lk = norm(lk - U * (.25f * nod * w));
        j[J_HEAD] += (F * .018f - U * .010f) * (nod * w);
        break;
      }
      case HD_DANCE: {  // two-step on the beat, arms by style
        float t = t0 * TAU * 1.5f * .5f, b = sinf(t), dip = fabsf(cosf(t));
        int kind = (int)(n.b + .5f);
        vec3 mv = Rt * (.085f * b * w) - U * (.06f * dip * w);
        for (int q : {J_PELVIS, J_HIPL, J_HIPR}) j[q] += mv;
        for (int q : {J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_HAL, J_HAR, J_PML, J_PMR}) j[q] += mv * 1.25f + F * (.03f * sinf(t * 2) * w);
        for (int q = 0; q < 2; q++) {
          int h = q ? J_HIPR : J_HIPL, an = h + 2;
          float z = q ? 1.f : -1.f, lift = std::max(0.f, z * -b) * .10f * w;
          vec3 d = Rt * (z * .05f * w) + F * (.10f * z * b * w) + U * lift;
          j[an] += d;
          j[q ? J_TOER : J_TOEL] += d;
          j[q ? J_SOR : J_SOL] += d;
          j[h + 1] = ik2(j[h], j[an], THIGH * sc, SHIN * sc, F + Rt * (z * .35f));
        }
        for (int q = 0; q < 2; q++) {
          float z = q ? 1.f : -1.f, a = t * 2 + (q ? 0 : PI);
          vec3 sh = j[q ? J_SHR : J_SHL], h = kind == 0   ? sh + F * (.30f + .08f * sinf(a)) + U * (-.10f + .16f * cosf(a)) + Rt * (z * .08f)
                                              : kind == 1 ? sh + U * (.36f + .10f * sinf(a)) + Rt * (z * .20f) + F * .10f
                                                          : sh + Rt * (z * (.40f + .06f * b)) + U * (.10f * sinf(t + z)) + F * (.12f * b * z);
          reach(q, h, w, Rt * z - U * (kind == 1 ? -.2f : .6f), U * -.06f);
        }
        break;
      }
      default:
        break;
    }
  if (n.talk > .05f && n.hold != HD_PAPER && n.hold != HD_CAMERA) {
    float t = t0 * 2.3f + id;
    for (int q = 0; q < 2; q++) {
      if ((q == fr && w > .3f) || (!q && L.hold) || (q && left)) continue;
      float z = q ? 1.f : -1.f, e = n.talk * smooth(-.2f, .5f, sinf(t * (q ? 1.f : .8f) + (q ? 0 : 2)));
      int a = q ? J_SHR : J_SHL;
      reach(q, j[a] + F * (.30f + .05f * sinf(t * 2.1f)) + U * (-.20f + .10f * sinf(t * 1.7f + q)) - Rt * (z * .04f), e * .9f, Rt * z * .6f - U, U * .07f);
    }
    lk = norm(lk + U * (.09f * n.talk * sinf(t * 2.7f)));
  }
  if (n.clap > .02f && n.cheer < .3f && !left && !L.hold) {
    float e = smooth(0, .3f, n.clap), g = .03f + .08f * fabsf(sinf(t0 * 13 + id * 2));
    vec3 c = ch + F * .32f + U * .02f;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, c + Rt * (z * g), e, Rt * (z * .8f) - U, Rt * (z * -.07f));
    }
  }
  if (n.cheer > .04f && n.react < .5f && w < .5f) {
    float e = smooth(0, .3f, n.cheer), t = t0 * 9 + id * 1.9f;
    int kind = id % 3;
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      if ((kind == 1 && !q) || (q && left) || (!q && L.hold)) continue;
      vec3 h = kind == 2 ? hd + U * .10f + Rt * (z * .13f) - F * .02f
                         : j[q ? J_SHR : J_SHL] + U * (.40f + .11f * sinf(t + q * kind * 2.f)) + Rt * (z * .13f) + F * .12f;
      reach(q, h, e, Rt * z + F * .3f - U * (kind == 2 ? -.3f : .4f), F * .06f);
    }
  }  // both arms up, one fist pumping, or hands on the head in disbelief
  if (n.kit & KT_PRAM)
    for (int q = 0; q < 2; q++) {
      float z = q ? 1.f : -1.f;
      reach(q, n.p + F * .46f + U * 1.0f + Rt * (z * .17f), 1, Rt * z * .6f - U, U * -.075f);
    }
  else if (n.kit & KT_UMBRELLA)
    reach(fr, ch + F * .20f + out * .13f - U * .06f, 1, out * .6f - U, out * -.08f);
  if ((n.kit & KT_DOG) && !(n.kit & KT_UMBRELLA && left)) {
    vec3 d = norm(n.pet - n.p);
    reach(0, j[J_HIPL] - Rt * .12f + d * .16f + U * .05f, 1, -F - U * .4f - Rt * .4f, Rt * .07f);
  }
  j[J_LOOK] = j[J_HEAD] + norm(lk) * (.2f * sc);
  return k;
}

static void dog(MB &b, const NpcS &n, bool fine) {
  const int id = n.id;
  const float s = petSize(id), ph = n.petPh;
  const vec3 c = petCoat(id), dk = c * .7f;
  const bool small = s < .7f;
  b.X = mAt(n.pet, n.petYaw) * mQuat({0, 0, 0, 1});
  for (int k = 0; k < 12; k++) b.X.m[k] *= s;
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .9f}; };
  const int seg = fine ? 9 : 5;
  float bob = .008f * sinf(ph * 2), nod = .02f * sinf(ph);
  Ring body[] = {G(-.33f, .46f + bob, .03f, .04f, dk),  G(-.29f, .455f + bob, .085f, .075f, c), G(-.10f, .45f + bob, .09f, .085f, c),
                 G(.12f, .445f - bob, .115f, .095f, c), G(.26f, .475f - bob, .095f, .080f, c),  G(.36f, .56f - bob + nod * .4f, .070f, .055f, c)};
  b.loft(body, 6, seg);
  float hy = .64f - bob + nod;
  Ring head[] = {G(.34f, hy, .05f, .05f, c), G(.40f, hy + .01f, .072f, .064f, c), G(.47f, hy, .062f, .055f, c),
                 G(.51f, hy - .025f, .036f, .036f, small ? c : dk), G(.60f, hy - .035f, .028f, .028f, dk)};
  b.loft(head, 5, seg);
  if (fine) {
    b.st = S(0x141210, M_PLAIN, .3f);
    b.ball({.61f, hy - .02f, 0}, {.014f, .012f, .014f}, 6, 4);
    for (float z : {-.036f, .036f}) b.ball({.485f, hy + .03f, z}, {.009f, .009f, .007f}, 5, 4);
  }
  for (float z : {-1.f, 1.f}) {
    b.st = S(dk, M_CLOTH, .9f);
    vec3 r{.39f, hy + .06f, z * .045f};
    if (id & 1)
      b.quad(r, r + vec3{.05f, 0, z * .012f}, r + vec3{.035f, -.10f, z * .035f}, r + vec3{-.01f, -.08f, z * .03f});
    else
      b.cyl(r - vec3{0, .02f, 0}, r + vec3{-.012f, .075f, z * .012f}, .024f, .003f, 4, false);
  }
  for (int q = 0; q < 4; q++) {
    bool front = q < 2;
    float z = q & 1 ? .055f : -.055f, a = ph + (q == 0 || q == 3 ? 0 : PI), x = front ? .23f : -.24f, sw = sinf(a) * .11f, up = std::max(0.f, cosf(a)) * .05f;
    b.st = S(c * .92f, M_CLOTH, .9f);
    vec3 h{x, .42f, z}, f{x + sw, .02f + up, z}, k{x + sw * .5f + (front ? .015f : -.045f), .22f + up * .5f, z};
    b.cyl(h, k, .042f, .026f, fine ? 6 : 4, false);
    b.cyl(k, f, .026f, .018f, fine ? 6 : 4, false);
    if (fine) b.box(f + vec3{.012f, -.005f, 0}, {.028f, .014f, .019f});
  }
  b.st = S(c, M_CLOTH, .9f);
  float wag = sinf(ph * .9f + n.phase * 3) * .06f;
  b.cyl({-.32f, .49f, 0}, {-.46f, .60f, wag}, .022f, .010f, 5, false);
  b.st = S(0xa02a20, M_CLOTH, .6f);
  b.cyl({.315f, .53f, 0}, {.345f, .57f, 0}, .078f, .072f, 8, false);
  b.X = mat4();
}
static void leash(MB &b, vec3 a, vec3 c) {
  b.st = S(0x7a2420, M_CLOTH, .7f);
  vec3 p = a;
  const float L = len(c - a), sag = std::max(0.f, 1.35f - L) * .3f + .03f;
  for (int i = 1; i <= 5; i++) {
    float t = i / 5.f;
    vec3 q = lerp(a, c, t) - vec3{0, sag * 4 * t * (1 - t), 0};
    b.cyl(p, q, .006f, .006f, 3, false);
    p = q;
  }
}

// What n has in his hands. k is his skeleton after personSkel.
static void carry(MB &b, const NpcS &n, const Look &L, const Skel &k, const Snap &s, bool fine) {
  const vec3 F = yawDir(n.yaw), U{0, 1, 0}, Rt{-F.z, 0, F.x}, *j = k.j;
  const bool left = n.kit & KT_LEFT;
  const int ha = left ? J_HAL : J_HAR;
  const float S0 = left ? -1.f : 1.f;
  const bool up = n.pose == PK_NONE || n.pose == PK_SIT;
  if (n.phone > .5f && up) switch (n.hold) {
      case HD_CALL:
      case HD_BOOTH: {
        vec3 h = j[ha], fc = Rt * -S0, d = norm(U * .95f - F * .30f);
        mat4 X = b.X;
        b.X = mTrans(h + d * .05f + fc * .035f) * mQuat(qbasis(d, fc));
        if (n.hold == HD_BOOTH) {
          b.st = S(0x101112, M_RUBBER, .5f);
          b.cyl({-.10f, 0, 0}, {.10f, 0, 0}, .014f, .014f, 6);
          for (float x : {-.10f, .10f}) b.cyl({x, 0, 0}, {x, .028f, 0}, .030f, .030f, 8);
          b.X = X;
          vec3 a = h - d * .05f, c = n.p + F * .52f + U * 1.30f;
          b.st = S(0x9aa0a4, M_METAL, .35f, 0, .8f);
          vec3 p = a;
          for (int i = 1; i <= 5; i++) {
            float t = i / 5.f;
            vec3 q = lerp(a, c, t) - U * (.30f * 4 * t * (1 - t) * .5f);
            b.cyl(p, q, .007f, .007f, 4, false);
            p = q;
          }
        } else {
          b.st = S(0x9aa2ac, M_METAL, .35f, 0, .5f);
          b.box({0, 0, 0}, {.048f, .009f, .022f});
          b.X = X;
        }
        break;
      }
      case HD_TEXT: {
        vec3 c = j[ha] + F * .05f + U * .035f, d = norm(U * .75f + F * .65f), f = norm(U * .65f - F * .75f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(d, f));
        b.st = S(0x5a6474, M_METAL, .35f, 0, .5f);
        b.box({0, 0, 0}, {.048f, .009f, .022f});
        b.st = S(0x8fd0f0, M_GLOW, .4f, .05f);
        b.box({.020f, .0098f, 0}, {.018f, .001f, .015f});
        b.X = X;
        break;
      }
      case HD_SMOKE: {
        vec3 c = j[ha] + F * .07f + U * .02f;
        b.st = S(0xf0ece2, M_PLAIN, .7f);
        b.cyl(c, c + F * .05f, .0042f, .0042f, 4);
        b.st = S(0xff6a20, M_GLOW, .5f, 1.2f);
        b.cyl(c + F * .05f, c + F * .056f, .0045f, .004f, 4);
        break;
      }
      case HD_EAT: {
        vec3 c = j[ha] + F * .05f + U * .045f;
        b.st = S(0xc8904c, M_PLAIN, .8f);
        for (float z : {-.018f, .018f}) b.cyl(c - Rt * .065f + F * z, c + Rt * .065f + F * z, .020f, .020f, 6);
        b.st = S(0x9a3a20, M_PLAIN, .4f);
        b.cyl(c - Rt * .080f + U * .014f, c + Rt * .080f + U * .014f, .015f, .015f, 6);
        b.st = S(0xe0b020, M_PLAIN, .4f);
        b.cyl(c - Rt * .060f + U * .029f, c + Rt * .060f + U * .029f, .004f, .004f, 4);
        break;
      }
      case HD_CAMERA: {
        vec3 c = (j[J_HAL] + j[J_HAR]) * .5f;
        c = lerp(c, j[J_HEAD] + F * .17f, .6f);
        mat4 X = b.X;
        b.X = mTrans(c) * mQuat(qbasis(F, U));
        b.st = S(0x202226, M_PLAIN, .4f);
        b.box({0, 0, 0}, {.030f, .040f, .065f});
        b.st = S(0xb8bcc0, M_METAL, .3f, 0, .7f);
        b.cyl({.03f, 0, 0}, {.065f, 0, 0}, .028f, .026f, 8);
        float u = fmodf(s.t * .29f + n.id * .43f, 1.f);
        if (u < .02f) {
          b.st = S(0xffffff, M_GLOW, .5f, 9);
          b.box({.034f, .032f, .04f}, {.006f, .02f, .03f});
        }
        b.X = X;
        break;
      }
      case HD_PAPER:
      case HD_MAP: {
        bool map = n.hold == HD_MAP;
        vec3 a = j[J_HAL], c = j[J_HAR];
        if (len(c - a) < .3f) {
          a = lerp(a, c, .5f) - Rt * .24f;
          c = a + Rt * .48f;
        }
        vec3 m = (a + c) * .5f + F * .07f, u = norm(U * .9f + F * .40f) * (map ? .20f : .29f), lo = u * -.62f;
        a += u * .1f;
        c += u * .1f;
        m += u * .1f;
        for (int q = 0; q < 2; q++) {
          vec3 e = q ? c + Rt * .07f : a - Rt * .07f;
          b.st = S(map ? 0xd8dcb0 : 0xd6d0c0, M_PLAIN, .9f);
          if (q)
            b.quad(m + lo, e + lo, e + u, m + u);
          else
            b.quad(e + lo, m + lo, m + u, e + u);
          if (fine) {
            vec3 nn = norm(cross(q ? e - m : m - e, u));
            b.st = S(map ? 0x5a9a6a : 0x5a5850, M_PLAIN, .9f);
            for (float sd : {-1.f, 1.f})
              for (int i = 0; i < 6; i++) {
                float v0 = -.52f + i * .235f, x0 = .10f + .12f * ((i * 7 + n.id) % 3);
                vec3 o = nn * (.004f * sd), g0 = lerp(m, e, x0) + u * v0 + o, g1 = lerp(m, e, .92f) + u * v0 + o, h = u * (i == 5 ? .16f : .06f);
                if ((dot(nn, F) * sd > 0) == (q == 1))
                  b.quad(g0, g1, g1 + h, g0 + h);
                else
                  b.quad(g1, g0, g0 + h, g1 + h);
              }
          }
        }
        break;
      }
      case HD_TONGS: {
        vec3 c = j[J_HAR] + F * .04f;
        b.st = S(0xc0c4c8, M_METAL, .3f, 0, .9f);
        for (float z : {-.012f, .012f}) b.cyl(c, c + F * .20f - U * .06f + Rt * z, .005f, .005f, 4, false);
        break;
      }
      default:
        break;
    }
  if (n.kit & KT_UMBRELLA && up) {  // eight ribs, tipped a little forward
    static const unsigned col[] = {0x17181c, 0x17181c, 0x1c2438, 0x6a1a20, 0x1f3a2c, 0xc8a020, 0x24407a, 0x2a2a2e};
    vec3 ax = norm(U + F * .12f), h = j[ha] - ax * .10f, t = h + ax * .92f;
    if (t.y < j[J_HEAD].y + .30f) t = t + ax * (j[J_HEAD].y + .30f - t.y);
    b.st = S(0x9a9ea2, M_METAL, .3f, 0, .8f);
    b.cyl(h, t + ax * .05f, .007f, .006f, 5, false);
    b.st = S(0x2a1a12, M_WOOD, .5f);
    b.cyl(h, h + ax * .10f, .013f, .013f, 6);
    vec3 e = norm(cross(ax, F)), f = cross(e, ax);
    b.st = S(col[(unsigned)n.id * 5 % 8], M_CLOTH, .55f);
    const int N = fine ? 8 : 6;
    for (int i = 0; i < N; i++) {
      float p = TAU * i / N, q = TAU * (i + 1) / N;
      auto R0 = [&](float a, float r, float d) { return t + (e * cosf(a) + f * sinf(a)) * r - ax * d; };
      vec3 a0 = R0(p, .32f, .05f), a1 = R0(q, .32f, .05f), c0 = R0(p, .56f, .19f), c1 = R0(q, .56f, .19f);
      uint32_t v = b.vert(t, ax, {0, 0});
      b.vert(a0, a0 - h, {0, 0});
      b.vert(a1, a1 - h, {0, 0});
      b.tri(v, v + 2, v + 1);
      b.quad(a0, a1, c1, c0);
    }
  }
  if (n.kit & KT_PRAM && up) {
    static const unsigned col[] = {0x24407a, 0x6a1a20, 0x2f4a3a, 0x26262c};
    mat4 X = b.X;
    b.X = mAt(n.p, n.yaw);
    vec3 c = rgb(col[(unsigned)n.id % 4]);
    b.st = S(c, M_CLOTH, .8f);
    b.roundBox({.88f, .56f, 0}, {.34f, .13f, .20f}, .05f);
    Ring hood[] = {{{.60f, .72f, 0}, {.04f, .26f, 0}, {0, 0, .21f}, c, M_CLOTH, .8f},
                   {{.74f, .74f, 0}, {.10f, .24f, 0}, {0, 0, .21f}, c * .9f, M_CLOTH, .8f},
                   {{.86f, .70f, 0}, {.12f, .14f, 0}, {0, 0, .21f}, c * .8f, M_CLOTH, .8f}};
    b.loft(hood, 3, 8);
    b.st = S(0xb8bcc0, M_METAL, .3f, 0, .8f);
    for (float z : {-.17f, .17f}) {
      b.cyl({.46f, 1.0f, z}, {.70f, .50f, z}, .010f, .010f, 5, false);
      b.cyl({.70f, .46f, z}, {1.12f, .13f, z}, .009f, .009f, 5, false);
      b.cyl({1.04f, .46f, z}, {.62f, .13f, z}, .009f, .009f, 5, false);
    }
    b.cyl({.46f, 1.0f, -.20f}, {.46f, 1.0f, .20f}, .013f, .013f, 6);
    b.st = S(0x18181a, M_RUBBER, .8f);
    for (float x : {.62f, 1.12f})
      for (float z : {-.19f, .19f}) b.cyl({x, .12f, z - .015f}, {x, .12f, z + .015f}, .12f, .12f, fine ? 14 : 9);
    b.X = X;
  }
  if (n.kit & KT_DOG && n.pose != PK_RAGDOLL && n.pose != PK_FALLEN) {
    dog(b, n, fine);
    if (fine) {
      float z = petSize(n.id);
      leash(b, j[J_HAL], n.pet + yawDir(n.petYaw) * (.33f * z) + vec3{0, .60f * z, 0});
    }
  }
  (void)L;
}

static void pigeon(MB &b, const BirdS &q, int i, bool fine) {
  bool pale = i % 5 == 0;
  vec3 c = pale         ? rgb(0xd8d2c8)
           : i % 3 == 0 ? rgb(0x8a8f98)
                        : rgb(0x6d747e),
       dk = pale ? rgb(0x9a7a66) : rgb(0x363c46), nk = pale ? rgb(0xb8a494) : rgb(0x3d6a5e);
  float fl = q.fly, pk = q.peck * (1 - fl), walk = sinf(q.flap) * .012f * (1 - fl);
  b.X = mAt(q.p + vec3{0, .095f, 0}, q.yaw) * mQuat(qaxis({0, 0, 1}, lerp(.30f - pk * .98f, .05f, fl)));
  auto G = [&](float x, float y, float h, float w, vec3 col) { return Ring{{x, y, 0}, {0, h, 0}, {0, 0, w}, col, M_CLOTH, .8f}; };
  Ring body[] = {G(-.200f, .004f, .004f, .030f + .035f * fl, dk),
                 G(-.125f, .006f, .013f, .032f, dk),
                 G(-.080f, .006f, .038f, .042f, c),
                 G(-.01f, .004f, .058f, .058f, c),
                 G(.045f, .014f, .054f, .050f, c),
                 G(.075f, .026f, .036f, .036f, c)};
  b.loft(body, 6, fine ? 9 : 5);
  vec3 hd = vec3{.092f + walk + pk * .030f, .096f - pk * .040f, 0};
  Ring neck[] = {{{.040f, .024f, 0}, {.024f, .036f, 0}, {0, 0, .044f}, c, M_CLOTH, .6f},
                 {{.070f + pk * .008f, .054f - pk * .008f, 0}, {.027f, .010f, 0}, {0, 0, .034f}, nk, M_CLOTH, .45f},
                 {hd - vec3{.007f, .016f, 0}, {.020f, .004f, 0}, {0, 0, .021f}, nk * 1.1f, M_CLOTH, .45f}};
  b.loft(neck, 3, fine ? 9 : 5);
  b.st = S(dk * 1.15f, M_CLOTH, .7f);
  b.ball(hd, {.026f, .022f, .020f}, fine ? 9 : 5, fine ? 6 : 4);
  if (fine) {
    b.st = S(0x2a2624, M_PLAIN, .5f);
    b.cyl(hd + vec3{.018f, -.003f, 0}, hd + vec3{.043f, -.011f, 0}, .007f, .002f, 5);
    b.st = S(0xe8842a, M_PLAIN, .3f);
    for (float s : {-.017f, .017f}) b.ball(hd + vec3{.008f, .004f, s}, {.004f, .004f, .003f}, 5, 4);
  }
  if (fl > .06f) {
    float a = sinf(q.flap) * .95f * fl + .15f, a2 = a + sinf(q.flap - .9f) * .5f * fl;
    for (float s : {-1.f, 1.f}) {
      auto P = [&](float x, float l1, float l2) { return vec3{x, .036f + sinf(a) * l1 + sinf(a2) * l2, s * (.03f + cosf(a) * l1 + cosf(a2) * l2)}; };
      for (int k = 0; k < 2; k++) {
        vec3 v[2][4] = {{P(-.07f, 0, 0), P(.055f, 0, 0), P(.065f, .13f * fl, 0), P(-.075f, .13f * fl, 0)},
                        {P(-.075f, .13f * fl, 0), P(.065f, .13f * fl, 0), P(.005f, .13f * fl, .17f * fl), P(-.055f, .13f * fl, .13f * fl)}};
        b.st = S(k ? dk : c * .92f, M_CLOTH);
        b.quad(v[k][0], v[k][1], v[k][2], v[k][3]);
      }
    }
  } else
    for (float s : {-1.f, 1.f}) {
      Ring wing[] = {{{.035f, .016f, s * .043f}, {0, .026f, 0}, {0, 0, .010f}, c * .95f},
                     {{-.03f, .018f, s * .047f}, {0, .032f, 0}, {0, 0, .012f}, c * .9f},
                     {{-.075f, .014f, s * .040f}, {0, .024f, 0}, {0, 0, .010f}, dk},
                     {{-.165f, .010f, s * .014f}, {0, .007f, 0}, {0, 0, .005f}, dk}};
      b.loft(wing, 4, fine ? 6 : 4);
    }
  b.X = mAt(q.p, q.yaw);
  b.st = S(0xc4604a, M_PLAIN, .6f);
  if (fl < .5f && fine)
    for (float s : {-1.f, 1.f}) {
      float st = s * sinf(q.flap * .5f) * .028f;
      b.cyl({.005f, .075f, s * .020f}, {.012f + st, .006f, s * .022f}, .0045f, .0035f, 5, false);
      b.box({.026f + st, .004f, s * .022f}, {.018f, .003f, .009f});
    }
  b.X = mat4();
}

static void lawHit(int i, vec3 at, vec3 dv, float dmg);  // an officer or gangster is struck: see the police module
struct Life {
  enum Mode {
    M_WALK,
    M_GO,
    M_ACT,
    M_SIT,
    M_STAND,
    M_FLEE,
    M_COWER,
    M_GAWK,
    M_FIGHT,
    M_DIVE,
    M_DOWN,
    M_CHASE,
    M_HANDS,
    M_PUPPET
  };  // GO: heading for a spot to do something; ACT: doing it. STAND: has a place of his own. CHASE: after the car that was taken from him. PUPPET: another
      // module moves this one
  enum Act {
    AC_NONE,
    AC_SHOP,
    AC_TEXT,
    AC_CALL,
    AC_BOOTH,
    AC_SMOKE,
    AC_PAPER,
    AC_PHOTO,
    AC_CHAT,
    AC_HAIL,
    AC_BUY,
    AC_VEND,
    AC_BUS,
    AC_NOD,
    AC_DANCE,
    AC_WATCH,
    AC_COPS,
    AC_MAP,
    AC_REST
  };
  struct Npc {
    bool on = false;
    int id = 0;
    vec3 p, v;
    float yaw = 0, want = 1.3f, sp = 0, phase = 0, react = 0, sayT = 0;
    const char *say = nullptr;
    Look look;
    int rag = -1;
    int pal = -1, mode = M_WALK, act = AC_NONE, lk = -1, link = -1, next = -1, mate = -1, site = -1, post = -1, car = -1, hold = HD_NONE, kit = 0, by = 0,
        pose = PK_NONE;
    bool lead = true, jog = false, fan = false, tourist = false, vendor = false, jay = false, puppet = false, mood = false;
    const Lines *lines = nullptr;  // lk: his clothes in gWardrobe. lead: of a pair, the one who picks the way. pal: who sits next to him. by: who floored him.
                                   // mood: gets up angry. lines: what he will say when it sinks in. pose: for a puppet
    float lat = 0, t = 0, think = 0, stopT = 20, stun = 0, cool = 0, hp = 1, cheer = 0, clap = 0, phone = 0, talk = 0, gaze = 0, hype = 0, hypeT = 0,
          guts = .5f, stuck = 0, limp = 0, a = 0, b = 0, face = 0, bite = 0, eyeT = 0, dread = 0, downT = 0, fuss = 0, slow = 1, petYaw = 0, petPh = 0,
          petV = 0, gy = 0;
    vec3 dir{1, 0, 0}, goal, home, slide, from, eye, pet,
        was;  // t: seconds left, or since it began. dread: until fear takes over, fuss: how long it then lasts, from: of what. eye: what he looks at for eyeT
              // seconds. guts: 0 timid .. 1 brave. was: where he stood when last checked for progress. gy: the floor under him
  };
  struct Site {
    int kind;
    vec3 p;
    float yaw;
    int who = -1;
    float cool = 0;
  };  // a place to do something: see survey()
  enum SiteKind {
    ST_SEAT,
    ST_PICNIC,
    ST_BOOTH,
    ST_VEND,
    ST_COUNTER,
    ST_NEWS,
    ST_BUS,
    ST_BUSSEAT,
    ST_LEDGE
  };  // LEDGE: a wall or a rim that skaters use as well
  struct Bird {
    vec3 p, v, home, tgt;
    float yaw = 0, flap = 0, t = 0, fly = 0, peck = 0, pt = 0, scare = -1, top = 0, low = 0;
    int st = 0;
  };  // st: -1 none, 0 on the ground, 1 in the air
  Ragdoll rag[RAG_N];
  int ragOf[RAG_N];
  Npc npc[NPC_ALL];
  Bird bird[BIRD_N];
  Rng r{4242};
  GpuMesh boardMesh;
  WalkNet net;
  std::vector<Site> sites;
  std::vector<std::pair<float, int>> pool;
  int ids = 0;
  long tick = 0;  // pool: running length of the walks near the player
  vec3 me{1e6f, 0, 1e6f}, mv, seenAt{1e6f, 0, 1e6f}, poolAt{1e6f, 0, 1e6f}, nestAt{1e6f, 0, 1e6f};
  float spd = 0, hitT[NPC_N] = {}, hushT = 0, fightT = 0, gawkT = 0, calling = 0, wingT = -9;
  int seenVer = -1, count = 0;
  bool wasBailed = false;
  const char *heard[32] = {};
  int heardAt = 0;
  struct Call {
    vec3 p;
    float t;
  };
  std::vector<Call> calls;  // people who got through to the police: where the trouble was, and when (gTime). The police module empties it

  template <class T>
  struct Span {
    T *b, *e;
    T *begin() const { return b; }
    T *end() const { return e; }
  };
  Span<Npc> folk() { return {npc, npc + NPC_N}; }
  Span<const Npc> folk() const { return {npc, npc + NPC_N}; }  // passers-by only: the slots behind them mirror the police module's people
  void init() {
    for (int &i : ragOf) i = -1;
    net.build();
    nestAt = me;
    for (Bird &b : bird) b.st = -1;
  }

  // ---- who is about, and how they get around ----
  static vec3 side(vec3 d) { return {-d.z, 0, d.x}; }
  template <class F>
  static bool solidNear(vec3 p, float r, F &&fn) {
    bool o = false;
    W.near(p.x, p.z, r, [&](int, const Solid &s) { return o = fn(s); });
    return o;
  }
  static float toYaw(vec3 d) { return atan2f(d.z, d.x); }
  const WalkNet::Link &at(int i) const { return net.link[i]; }
  static float hourly(float h, float day, float eve, float dead) {
    float n = smooth(20.5f, 23.5f, h) + smooth(6.5f, 4.5f, h) * (h < 12), e = smooth(17, 19.5f, h) * (1 - smooth(21.5f, 24, h)),
          rush = expf(-(h - 8.4f) * (h - 8.4f)) + expf(-(h - 12.7f) * (h - 12.7f)) + expf(-(h - 17.6f) * (h - 17.6f));
    float w = lerp(lerp(day, eve, e), dead, sat(n));
    return w * (1 + .22f * rush * (1 - sat(n)));
  }
  // How busy the pavement is around p, 0..1 of the whole crowd.
  static float bustle(vec3 p) {
    const float h = gEnv.hour;
    float a;
    if (p.x > 262 && p.x < 640 && p.z > -10 && p.z < 400)
      a = hourly(h, .97f, 1.1f, .55f);
    else if (p.x > -96 && p.x < 80 && fabsf(p.z) < 75)
      a = hourly(h, .74f, .74f, .40f);
    else
      switch (districtAt(p)) {
        case DS_THEATER:
          a = hourly(h, .85f, 1.f, .38f);
          break;
        case DS_MIDTOWN:
          a = hourly(h, .95f, .75f, .20f);
          break;
        case DS_GARMENT:
          a = hourly(h, .88f, .6f, .16f);
          break;
        case DS_EAST:
          a = hourly(h, .74f, .62f, .16f);
          break;
        case DS_TURTLE:
          a = hourly(h, .52f, .46f, .14f);
          break;
        case DS_UPPER:
          a = hourly(h, .56f, .5f, .14f);
          break;
        case DS_HELLS:
          a = hourly(h, .50f, .56f, .20f);
          break;
        case DS_PARK:
          a = hourly(h, .62f, .4f, .07f);
          break;
        case DS_PIERS:
          a = hourly(h, .22f, .18f, .05f);
          break;
        case DS_BRIDGE:
          a = hourly(h, .20f, .16f, .04f);
          break;
        case DS_JERSEY:
          a = hourly(h, .16f, .14f, .04f);
          break;
        default:
          a = hourly(h, .2f, .15f, .05f);
      }
    return a * (1 - .28f * gEnv.rain);
  }

  void leave(Npc &n) {
    if (n.site >= 0 && n.site < (int)sites.size()) {
      sites[n.site].who = -1;
      sites[n.site].cool = r.r(4, 20);
    }
    n.site = -1;
  }
  void part(int i) {
    Npc &n = npc[i];
    if (n.mate >= 0) {
      npc[n.mate].mate = -1;
      npc[n.mate].lead = true;
    }
    n.mate = -1;
    n.lead = true;
  }
  void drop(int i) {
    Npc &n = npc[i];
    leave(n);
    part(i);
    if (n.rag >= 0) ragOf[n.rag] = -1;
    n = Npc();
  }
  void reset() {
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && !((npc[i].want == 0 || npc[i].mode == M_PUPPET) && len(npc[i].p - me) < 60)) drop(i);
    sites.clear();
    seenVer = -1;
    for (Bird &b : bird) b.st = -1;
  }
  bool seen(vec3 p) const {
    vec3 d = p - me;
    float L = len(d);
    if (L > 130) return false;
    if (L > 13 && dot(flat(d) / L, norm(flat(hero.look))) < .05f) return false;
    return W.clear(me + vec3{0, 2.2f, 0}, p + vec3{0, 1.3f, 0});
  }
  bool crowded(vec3 p, float rad, int skip = -1) const {
    for (int i = 0; i < NPC_N; i++)
      if (i != skip && npc[i].on && len(npc[i].p - p) < rad) return true;
    return false;
  }
  int slot() const {
    for (int i = NPC_N; i-- > 0;)
      if (!npc[i].on) return i;
    return -1;
  }

  // The walks near the player, weighted by how many people use them, and from that how far out he meets people and how far out figures.
  void poll() {
    struct Run {
      int link;
      float w, c, off;
    };
    std::vector<Run> v;
    poolAt = me;
    net.near(me, 160, [&](int i) {
      const auto &l = at(i);
      if (l.kind == WalkNet::CROSS) return;
      float q = dot(me - l.p, l.d);
      vec3 c = l.p + l.d * clampf(q, 0, l.len);
      float off = len(flat(me - l.p - l.d * q));
      if (off > 158 || fabsf(c.y - me.y) > 14) return;
      const bool ave = fabsf(l.d.x) < .5f;
      float w = l.kind == WalkNet::SIDE    ? (ave ? 1.25f : .55f)
                : l.kind == WalkNet::PLAZA ? 1.5f
                : l.kind == WalkNet::DRIVE ? .8f
                : l.kind == WalkNet::PIER  ? .6f
                : l.kind == WalkNet::TOWN  ? .7f
                                           : 1.f;
      const int ds = districtAt(c + vec3{0, 5, 0});
      if (l.kind == WalkNet::SIDE && inPark(l.p.x, l.p.z)) w = .6f;
      if (ds == DS_THEATER && c.x > 264 && c.x < 616 && ave) w = c.z > -90 ? 3.2f : 2.2f;
      if (c.x < -98 && l.kind == WalkNet::SIDE) w *= .7f;
      v.push_back({i, w * bustle(c), q, off});
    });
    auto span = [&](const Run &u, float R) {
      if (u.off >= R) return 0.f;
      float h = sqrtf(R * R - u.off * u.off);
      return std::max(0.f, std::min(at(u.link).len, u.c + h) - std::max(0.f, u.c - h));
    };
    auto mass = [&](float R) {
      float m = 0;
      for (auto &u : v) m += u.w * span(u, R);
      return m * .18f;
    };
    for (rIn = 74; rIn > 34 && mass(rIn) > 58; rIn -= 4) {
    }
    wantIn = std::min(60.f, mass(rIn));
    for (rOut = 150; rOut > 90 && mass(rOut) - wantIn > FAR_N - 14; rOut -= 6) {
    }
    wantFar = std::min(FAR_N - 14.f, mass(rOut) - wantIn);
    pool.clear();
    float sum = 0;
    for (auto &u : v)
      if (float m = u.w * span(u, rOut); m > 0) pool.push_back({sum += m, u.link});
  }
  // A place on the pavement between r0 and r1 metres from the player, busy streets first.
  int somewhere(float r0, float r1, float &s, float &lat, vec3 &p) {
    if (pool.empty()) return -1;
    size_t k = std::lower_bound(pool.begin(), pool.end(), std::make_pair(r.f() * pool.back().first, -1)) - pool.begin();
    if (k >= pool.size()) return -1;
    int id = r.chance(.5f) ? pool[k].second : at(pool[k].second).rev;
    const auto &l = at(id);
    float c = dot(me - l.p, l.d), a = std::max(0.f, c - r1), b = std::min(l.len, c + r1);
    if (b <= a) return -1;
    s = r.r(a, b);
    lat = r.r(l.lo, l.hi) * .85f;
    p = l.p + l.d * s + side(l.d) * lat;
    float d = len(p - me);
    return d < r0 || d > r1 ? -1 : id;
  }
  // Puts a new person on the pavement close by. now: at once and anywhere, for a fresh start; otherwise only where the player cannot see it happen.
  int arrive(bool now) {
    int i = slot();
    if (i < 0) return -1;
    float s, lat;
    vec3 p;
    int id = somewhere(now ? 3.5f : 16, rIn, s, lat, p);
    if (id < 0 || crowded(p, .9f) || (!now && seen(p)) || !stand(p) || carAt(p, .5f) >= 0) return -1;
    const auto &l = at(id);
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.link = id;
    n.lat = lat;
    n.p = p;
    n.dir = l.d;
    n.yaw = toYaw(l.d);
    cast(n);
    n.sp = n.want;
    n.v = l.d * n.want;
    n.gy = p.y;
    if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return i;
    int m = slot();
    vec3 e = p + side(l.d) * (lat > 0 ? -.72f : .72f);
    if (m < 0 || !stand(e)) return i;
    Npc &o = npc[m];
    o = Npc();
    o.on = true;
    o.id = ++ids & 0x7fff;
    o.link = id;
    o.p = e;
    o.gy = e.y;
    o.dir = l.d;
    o.yaw = n.yaw;
    o.look = randomLook(r);
    if (o.look.bag > 1) o.look.bag = 0;
    o.look.hold = 0;
    o.want = n.want = std::min(n.want, 1.25f);
    pair(i, m, lat > 0 ? -.68f : .68f);
    o.v = n.v;
    o.sp = n.sp;
    o.guts = r.f();
    o.lk = gWardrobe.put(o.look);
    if (gEnv.rain > .3f && r.chance(.6f)) shelter(o);
    return i;
  }
  void pair(int i, int m, float lat) {
    npc[m].lead = false;
    npc[m].mate = i;
    npc[i].mate = m;
    npc[m].lat = lat;
  }
  // Room to stand at p? Moves p onto the floor and clear of what is close.
  static bool stand(vec3 &p) {
    Ground g = W.ground(p.x, p.z, p.y + .9f);
    if (g.y < p.y - .9f || (g.y > p.y + .4f && solidNear(p, .1f, [](const Solid &s) { return s.thin; }))) return false;
    vec3 q{p.x, g.y, p.z}, nn;
    W.collide(q, .30f, .34f, 1.7f, nn);
    if (len(flat(q - p)) > .5f) return false;
    p = {q.x, W.ground(q.x, q.z, g.y + .4f).y, q.z};
    return !blocked(p, .2f);
  }
  void shelter(Npc &n) {
    if (n.kit) return;
    n.kit |= KT_UMBRELLA;
    if (n.look.bag == 2 || n.look.bag == 3) {
      n.kit |= KT_LEFT;
      if (n.look.hold) {
        n.look.hold = 0;
        n.lk = gWardrobe.put(n.look);
      }
    }
    n.hold = HD_NONE;
  }
  // Makes somebody of him: clothes, pace, temper and what he carries, by place and hour.
  void cast(Npc &n) {
    const vec3 p = n.p;
    const int ds = districtAt(p), kind = at(n.link).kind;
    const float h = gEnv.hour, u = r.f();
    const bool light = h > 6.2f && h < 20, times = ds == DS_THEATER && p.x > 200;
    n.want = r.r(1.05f, 1.62f);
    n.lat = clampf(n.lat, at(n.link).lo, at(n.link).hi);
    n.look = randomLook(r);
    const bool green = kind == WalkNet::PATH || kind == WalkNet::DRIVE || kind == WalkNet::PIER,
               home = kind == WalkNet::TOWN || ds == DS_HELLS || ds == DS_TURTLE || ds == DS_UPPER;
    if ((times || ds == DS_BRIDGE) && u < .34f) {
      n.look = roleLook(RL_TOURIST, r);
      n.tourist = true;
    } else if (ds == DS_MIDTOWN && light && u < .30f)
      n.look = roleLook(RL_CLERK, r);
    else if (light && u < (kind == WalkNet::DRIVE ? .55f : green ? .20f : home ? .05f : ds == DS_BRIDGE ? .5f : .012f)) {
      Look &l = n.look;
      l = citizenLook(r);
      l.topT = r.chance(.5f) ? 0 : 6;
      l.stripes = l.topT == 6;
      l.longS = l.topT == 6;
      l.open = l.skirt = false;
      l.wear = r.chance(.65f) ? WR_SHORTS : 0;
      l.bag = l.hold = 0;
      l.hatT = r.chance(.25f) ? 2 : 0;
      l.shoeT = 0;
      l.shoe = rgb(0xd8d4ca);
      l.baggy = 1.1f;
      l.phones = !l.hatT && r.chance(.6f);
      l.belly = 0;
      l.bulk = std::min(l.bulk, 1.02f);
      n.jog = true;
      n.want = r.r(2.7f, 3.5f);
    } else if (u > (green || home ? .84f : .965f) && light) {
      n.kit = KT_DOG;
      n.look.bag = n.look.bag > 1 ? 0 : n.look.bag;
      n.look.hold = 0;
      n.pet = n.p + n.dir * .8f;
      n.petYaw = n.yaw;
      n.want = r.r(.95f, 1.2f);
    } else if (u > (green || home ? .74f : .945f) && light) {
      n.kit = KT_PRAM;
      n.look = citizenLook(r);
      n.look.bag = n.look.hold = 0;
      n.want = r.r(.95f, 1.2f);
    }
    n.guts = r.f();
    n.jay = r.chance(.42f);
    n.stopT = r.r(3, 38);
    n.phase = r.r(0, 6);
    if (n.look.bag == 2 || n.look.bag == 3) n.kit |= KT_LEFT;
    if (gEnv.rain > .3f && !n.jog) {
      if (r.chance(.68f))
        shelter(n);
      else
        n.want = std::min(2.05f, n.want * 1.4f);
    }
    if (!n.kit && !n.look.hold && r.chance(.07f)) {
      n.hold = HD_CALL;
      n.phone = 1;
      n.act = AC_CALL;
      n.t = r.r(15, 60);
    } else if (!n.kit && !n.look.hold && r.chance(.03f)) {
      n.hold = HD_SMOKE;
      n.phone = 1;
    }
    n.lk = gWardrobe.put(n.look);
  }

  // ---- places to do something: benches, telephones, food carts, bus stops ----
  // Low walls, fountain rims and steps that people like to sit on. Tells where along a rail there is a face to dangle the legs from and room in front of it.
  void perches(const Rail &q, const Rail *twin) {
    if (twin) {
      vec3 a = (q.p[0] + twin->p[0]) * .5f, b = (q.p[1] + twin->p[1]) * .5f;
      if (a.y > b.y) std::swap(a, b);
      vec3 u = norm(flat(b - a)), s = side(u);
      const float base = W.ground(a.x - u.x * .6f, a.z - u.z * .6f, a.y + .1f).y;
      for (float o : {-.32f, .32f})
        for (float t = -.3f; t < 1.4f; t += .07f) {
          vec3 p = a + u * t + s * o;
          p.y = W.ground(p.x, p.z, base + .7f).y;
          if (p.y < base + .40f || p.y > base + .66f) continue;
          sites.push_back({ST_SEAT, p + u * .10f, toYaw(-u)});
          break;
        }
      return;
    }
    for (size_t i = 0; i + 1 < q.p.size(); i++) {
      vec3 a = q.p[i], e = q.p[i + 1] - a;
      float L = len(e);
      if (L < .5f || fabsf(e.y) > .1f * L) continue;
      e = e / L;
      for (float t = std::min(.8f, L * .5f); t < L - .2f; t += 1.9f) {
        vec3 m = a + e * t;
        if (((int)floorf(m.x * 3) * 7 + (int)floorf(m.z * 3) * 13) % 3 == 0 || len(m - me) > 70 || sites.size() > 90) continue;
        bool tight = false;
        for (auto &s : sites) tight |= len(s.p - m) < 1.1f;
        if (tight) continue;
        for (float o : {1.f, -1.f}) {
          if (o * q.side > 0) continue;
          vec3 d = flat(side(e)) * o, f = m + d * .75f;
          float g = W.ground(f.x, f.z, m.y - .1f).y, h = m.y - g;
          if (h < .34f || h > .68f || g < waterY(f.x, f.z)) continue;
          f.y = g;
          if (blocked(f, .2f)) continue;
          float r_ = W.ray({m.x + d.x * .8f, m.y - .12f, m.z + d.z * .8f}, -d, .95f, true);
          if (r_ > .9f) continue;
          vec3 p = m + d * (.8f - r_ - .15f);
          if (fabsf(W.ground(p.x, p.z, m.y + .2f).y - m.y) > .12f || W.ray(p + vec3{0, .5f, 0}, -d, .35f) < .3f) continue;
          p.y = m.y;
          if (net.find(p, 13) >= 0) sites.push_back({ST_LEDGE, p, toYaw(d)});
          break;
        }
      }
    }
  }
  void survey() {
    std::vector<Site> old;
    old.swap(sites);
    seenAt = me;
    seenVer = W.version;
    auto put = [&](int k, vec3 p, float yaw) { sites.push_back({k, p, yaw}); };
    const float R = 92;
    for (auto &t : W.tile)
      if (t->state == Tile::LIVE && t->dist(me) < R) {
        for (int i = t->rail0; i < t->rail0 + t->nrail; i++) {
          const Rail &q = W.rails[i];
          if (!q.name || q.p.size() < 2 || q.p[0].y < -100) continue;
          if (strstr(q.name, "Fountain") || (strstr(q.name, "Ledge") && strcmp(q.name, "Stoop Ledge") && strcmp(q.name, "Hubba Ledge")) ||
              !strcmp(q.name, "Circle Bench") || !strcmp(q.name, "Park Wall") || !strcmp(q.name, "Monument Ring") || !strcmp(q.name, "Square Stage")) {
            perches(q, nullptr);
            continue;
          }
          if (q.p.size() != 2) continue;
          vec3 f = norm(q.p[1] - q.p[0]), m = (q.p[0] + q.p[1]) * .5f;
          if (len(m - me) > R) continue;
          if (!strcmp(q.name, "Park Bench") || !strcmp(q.name, "Dugout Bench")) {
            vec3 b = m + side(f) * .20f;
            for (float o : {-.55f, .45f}) put(ST_SEAT, b + f * o, toYaw(side(f) * -1.f));
          } else if (!strcmp(q.name, "Picnic Table") && i + 1 < t->rail0 + t->nrail && W.rails[i + 1].name == q.name) {
            vec3 m2 = (W.rails[i + 1].p[0] + W.rails[i + 1].p[1]) * .5f;
            if (len(m2 - m) > .9f || len(m2 - m) < .5f) continue;
            vec3 u = norm(m2 - m), c = (m + m2) * .5f;
            c.y -= .305f;
            put(ST_PICNIC, c - u * .74f + f * .3f, toYaw(u));
            put(ST_PICNIC, c + u * .74f - f * .1f, toYaw(u * -1.f));
          } else if (!strcmp(q.name, "Stoop Ledge")) {
            if (i + 3 < t->rail0 + t->nrail && !strcmp(W.rails[i + 3].name ? W.rails[i + 3].name : "", "Stoop Ledge") &&
                len(W.rails[i + 3].p[0] - q.p[0]) < 4) {
              perches(W.rails[i + 1], &W.rails[i + 2]);
              i += 3;
            }
          }
        }
        for (int i = t->prop0; i < t->prop0 + t->nprop; i++) {
          const Prop &q = W.props[i];
          if (q.broken || len(q.p - me) > R) continue;
          vec3 f = yawDir(q.yaw), s = side(f);
          if (q.kind == PR_PHONE)
            put(ST_BOOTH, q.p + f * .74f, wrapPi(q.yaw + PI));
          else if (q.kind == PR_HOTDOG) {
            put(ST_VEND, q.p + f * .1f - s * .86f, wrapPi(q.yaw + PI / 2));
            for (float x : {-.35f, .45f}) put(ST_COUNTER, q.p + f * x + s * 1.02f, wrapPi(q.yaw - PI / 2));
          } else if (q.kind == PR_CART) {
            put(ST_VEND, q.p + f * .1f + s * .10f, wrapPi(q.yaw - PI / 2));
            for (float x : {-.4f, .45f}) put(ST_COUNTER, q.p + f * x - s * 1.42f, wrapPi(q.yaw + PI / 2));
          } else if (q.kind == PR_NEWSSTAND)
            for (float z : {-1.f, .2f, 1.2f}) put(ST_NEWS, q.p + f * 1.15f + s * z, wrapPi(q.yaw + PI));
          else if (q.kind == PR_SHELTER) {
            for (float x : {-.6f, .5f}) put(ST_BUSSEAT, q.p + f * x + s * .33f + vec3{0, .53f, 0}, wrapPi(q.yaw - PI / 2));
            for (float x : {-1.5f, 1.3f}) put(ST_BUS, q.p + f * x - s * .15f, wrapPi(q.yaw - PI / 2));
          }
        }
      }
    std::vector<int> to(old.size(), -1);
    for (size_t i = 0; i < old.size(); i++)
      if (old[i].who >= 0 || old[i].cool > 0)
        for (size_t k = 0; k < sites.size(); k++)
          if (sites[k].kind == old[i].kind && len(sites[k].p - old[i].p) < .05f) {
            sites[k].who = old[i].who;
            sites[k].cool = old[i].cool;
            to[i] = (int)k;
            break;
          }
    for (auto &n : folk())
      if (n.on && n.site >= 0) {
        n.site = n.site < (int)to.size() ? to[n.site] : -1;
        if (n.site < 0 && n.mode != M_WALK) resume(n);
      }
  }
  // The regulars of the skate block, who are always there.
  struct Post {
    vec3 p;
    float yaw;
    int act, mode;
    bool fan;
  };
  static const std::vector<Post> &posts() {
    static const std::vector<Post> o = {{{-9.3f, CURB, 21.0f}, 2.3f, AC_NOD, M_STAND, true},      {{-8.0f, CURB, 22.4f}, 2.8f, AC_DANCE, M_STAND, true},
                                        {{-8.6f, CURB, 24.3f}, -2.4f, AC_NOD, M_STAND, true},     {{-11.9f, CURB, 20.6f}, .9f, AC_DANCE, M_STAND, true},
                                        {{11.0f, CURB, 19.5f}, .7f, AC_WATCH, M_STAND, true},     {{13.0f, CURB, 34.6f}, -.6f, AC_WATCH, M_STAND, true},
                                        {{-22.5f, CURB, 15.2f}, 1.2f, AC_WATCH, M_STAND, true},   {{-24.6f, CURB, 24.6f}, -.5f, AC_PHOTO, M_STAND, true},
                                        {{31.4f, CURB, 20.2f}, 2.6f, AC_WATCH, M_STAND, true},    {{32.3f, CURB, 21.1f}, 2.9f, AC_WATCH, M_STAND, true},
                                        {{-30.4f, CURB, 9.8f}, -PI / 2, AC_WATCH, M_STAND, true}, {{4.4f, CURB, -8.0f}, PI / 2, AC_WATCH, M_STAND, true}};
    return o;
  }
  int settle(vec3 p, float yaw, int mode, int act) {
    int i = slot();
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = randomLook(r);
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.p = n.home = n.goal = p;
    n.yaw = n.face = yaw;
    n.dir = yawDir(yaw);
    n.mode = mode;
    n.act = act;
    n.guts = r.f();
    n.phase = r.r(0, 6);
    n.link = net.find(p, 14);
    n.a = mode == M_SIT ? 1 : 0;
    return i;
  }
  // Fills the fixed places: vendors at their carts, the skate block's regulars, some of the seats.
  void staff(bool now) {
    auto free_ = [&](vec3 p) {
      float d = len(p - me);
      return d < 85 && !crowded(p, .6f) && (now || d > 60 || !seen(p));
    };
    const auto &ps = posts();
    if (len(me - vec3{-10, 0, 10}) < 110)
      for (size_t k = 0; k < ps.size(); k++) {
        bool has = false;
        for (auto &n : folk()) has |= n.on && n.post == (int)k;
        if (has || !free_(ps[k].p)) continue;
        int i = settle(ps[k].p, ps[k].yaw, ps[k].mode, ps[k].act);
        if (i < 0) return;
        Npc &n = npc[i];
        n.post = (int)k;
        n.fan = ps[k].fan;
        n.look.hold = 0;
        n.b = (float)(k % 3);
        n.lk = gWardrobe.put(n.look);
      }
    const float busy = sat(bustle(me)), h = gEnv.hour;
    int sat_ = 0;
    for (auto &n : folk()) sat_ += n.on && n.site >= 0 && n.mode == M_SIT;
    for (size_t k = 0; k < sites.size(); k++) {
      Site &s = sites[k];
      if (s.who >= 0 || (s.cool > 0 && (s.cool -= 1) > 0) || !free_(s.p)) continue;
      if (s.kind == ST_VEND) {
        if (h < 6 || (h > 23 && busy < .5f)) continue;
        int i = settle(s.p, s.yaw, M_STAND, AC_VEND);
        if (i < 0) return;
        Npc &n = npc[i];
        Look &l = n.look;
        l = roleLook(RL_COOK, r);
        l.top = rgb(r.chance(.5f) ? 0xf0ede4 : 0x3a5a8a);
        l.topT = 0;
        l.longS = r.chance(.5f);
        l.hatT = 2;
        l.hat = rgb(r.chance(.5f) ? 0xc21d1d : 0xe0b020);
        l.wear = WR_APRON;
        n.vendor = true;
        n.hold = HD_TONGS;
        n.phone = 1;
        n.site = (int)k;
        s.who = i;
        n.lk = gWardrobe.put(l);
      } else if ((s.kind == ST_SEAT || s.kind == ST_LEDGE || s.kind == ST_PICNIC || s.kind == ST_BUSSEAT) && sat_ < 16 && gEnv.rain < .4f &&
                 r.chance((now ? .55f : .03f) * busy * (s.kind == ST_LEDGE ? .45f : 1.f))) {
        int i = settle(s.p, s.yaw, M_SIT, r.chance(.25f) ? AC_PAPER : r.chance(.2f) ? AC_BUY : AC_REST);
        if (i < 0) return;
        Npc &n = npc[i];
        n.look.bag = n.look.bag == 1 ? 0 : n.look.bag;
        n.site = (int)k;
        s.who = i;
        n.t = r.r(30, 160);
        n.fan = s.p.x > -48 && s.p.x < 46 && s.p.z > 6 && s.p.z < 46;
        n.lk = gWardrobe.put(n.look);
        sat_++;
        if (n.act == AC_PAPER) n.look.hold = 0, n.hold = HD_PAPER, n.lk = gWardrobe.put(n.look);
      }
    }
  }

  // ---- walking ----
  int carAt(vec3 p, float pad) const {
    for (auto &c : cars.v)
      if (c.on && fabsf(c.p.x - p.x) < 8 && fabsf(c.p.z - p.z) < 8) {
        vec3 q = c.local(p);
        const vec3 h = c.s().half;
        if (fabsf(q.x) < h.x + pad && fabsf(q.z) < h.z + pad && q.y > -1.6f && q.y < 2.6f) return c.id;
      }
    return -1;
  }
  // Is the stretch of road under a crosswalk free of cars that would get there before him?
  bool roadClear(const WalkNet::Link &l, float need) const {
    vec3 rt = side(l.d);
    for (auto &c : cars.v) {
      if (!c.on || fabsf(c.p.x - l.p.x) > 60 || fabsf(c.p.z - l.p.z) > 60 || fabsf(c.p.y - l.p.y) > 4) continue;
      vec3 q = c.p - l.p;
      float s = dot(q, l.d), o = dot(q, rt);
      if (s < -1 || s > l.len + 1) continue;
      float v = -dot(c.v, rt) * sgn(o), gap = fabsf(o) - c.s().half.x - 1.8f;
      if (gap < 0 && len(c.v) > .6f) return false;
      if (l.nd >= 0 && c.mode == VM_RAIL && c.lane >= 0 && gap > -2 * c.s().half.x &&
          gMap.light(l.nd, l.ph, gTime - 10) != SG_RED) {  // whom the lights have caught in the middle is let out first, for ten seconds
        const Lane &q = gMap.lane[c.lane];
        const vec3 e = q.p.back() - l.p;
        if (q.link && q.n0 == l.nd && gMap.light(q.n0, q.phase, gTime) != SG_GREEN &&
            (gap < 0 || (fabsf(dot(e, rt)) < 5 && dot(e, l.d) > 0 && dot(e, l.d) < l.len && o * dot(gMap.node[l.nd].p - l.p, rt) > 0)))
          return false;
      }
      if (gap < 0 && gap > -2 * c.s().half.x) continue;
      if (v > .8f && gap / v < need) return false;
    }
    return true;
  }
  bool mayCross(const Npc &n, const WalkNet::Link &l) const {
    float T = l.len / 1.9f;
    if (l.nd >= 0) {
      if (gMap.walk(l.nd, l.ph, gTime, clampf(T - 2, 4, 8)) && roadClear(l, 2.2f)) return true;
      return n.jay && len(l.p - me) < 70 && gMap.light(l.nd, l.ph, gTime) != SG_GREEN && roadClear(l, T + 1.5f);
    }
    return roadClear(l, T * .8f);
  }
  // Which way at the next corner: seldom back, gladly over the road when the light allows it. away: the danger he runs from.
  int choose(bool jog, int from, const vec3 *away = nullptr) {
    const auto &l = at(from);
    const auto &out = net.node[l.b].out;
    int best = l.rev;
    float bw = -1;
    for (int o : out) {
      if (o == l.rev && out.size() > 1) continue;
      const auto &q = at(o);
      float w = r.f() + .25f * std::max(0.f, dot(q.d, l.d));
      if (away)
        w = dot(q.d, norm(flat(q.p - *away))) + .2f * r.f() - (q.kind == WalkNet::CROSS && !roadClear(q, 3) ? 2.f : 0.f);
      else {
        if (q.kind == WalkNet::CROSS) {
          w *= q.nd < 0 ? .6f : .45f;
          if (q.nd >= 0 && gMap.walk(q.nd, q.ph, gTime, 6)) w += .55f;
          if (len(q.p + q.d * q.len - me) > 100) w *= .5f;
        }
        if (jog && (q.kind == WalkNet::DRIVE || q.kind == WalkNet::PIER || q.kind == WalkNet::DECK)) w += .8f;
        if (jog && q.kind == WalkNet::CROSS) w -= .5f;
        if (l.kind == WalkNet::DRIVE && q.kind != WalkNet::DRIVE && !jog) w += .2f;
        if (l.kind == WalkNet::PLAZA && q.kind == WalkNet::PLAZA) w += .5f;
      }
      if (w > bw) {
        bw = w;
        best = o;
      }
    }
    return best;
  }
  // Moves n's goal along his link and over to the next one. Returns false while he has to wait at the kerb.
  bool follow(Npc &n, float ahead, bool panic) {
    const auto *l = &at(n.link);
    float s = dot(n.p - l->p, l->d);
    if (n.next < 0 || at(n.next).a != l->b) n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
    const auto *x = &at(n.next);
    bool cross = x->kind == WalkNet::CROSS && l->kind != WalkNet::CROSS,
         go = !cross || panic || (n.lead || n.mate < 0 ? s < l->len - 2.6f || mayCross(n, *x) : true);
    if (cross && go && !panic && s > l->len - 2.6f && n.bite <= 0) n.bite = 3;  // he has made up his mind and does not turn back for a few seconds
    if (cross && !go && n.bite > 0) go = true;
    float turn = x->a == l->b && dot(x->d, l->d) < .5f && !cross ? 1.5f : .8f;
    if (s > l->len - turn && go) {
      n.link = n.next;
      n.next = -1;
      l = &at(n.link);
      n.next = choose(n.jog, n.link, panic ? &n.from : nullptr);
      x = &at(n.next);
      s = dot(n.p - l->p, l->d);
      n.lat = clampf(n.lat, l->lo, l->hi);
      if (l->kind != WalkNet::CROSS && !panic) n.lat = damp(n.lat, r.r(l->lo, l->hi) * .8f, 1, .7f);
    }
    float t = s + ahead;
    vec3 rt = side(l->d);
    if (t <= l->len || (cross && !go)) {
      n.goal = l->p + l->d * std::min(t, l->len + (cross && !go ? 0.f : 9.f)) + rt * n.lat;
      if (cross && !go && s > l->len - 2.6f) {
        n.goal = l->p + l->d * l->len + x->d * 1.25f + side(x->d) * clampf(n.lat, -1.5f, 1.5f);
        return false;
      }
    } else
      n.goal = x->p + x->d * (t - l->len) + side(x->d) * clampf(n.lat, x->lo, x->hi);
    return true;
  }
  // Picks a heading towards the goal that is free of walls, things, cars and people, and slows him behind others. Called a few times a second for each person.
  void steer(Npc &n, int i, float speed, bool keep) {
    vec3 g = flat(n.goal - n.p);
    float D = len(g);
    if (D < .04f) {
      n.slow = 0;
      return;
    }
    g = g / D;
    const float base = toYaw(g), was = toYaw(n.dir);
    static const float off[] = {0, .3f, -.3f, .6f, -.6f, .95f, -.95f, 1.35f, -1.35f, 1.9f, -1.9f}, T[] = {.35f, .7f, 1.1f, 1.6f, 2.2f};
    const Solid *sol[64];
    int ns = 0;
    const float y = n.p.y, pad = n.kit & KT_PRAM ? .42f : .30f;
    W.near(n.p.x, n.p.z, 2.6f, [&](int, const Solid &s) {
      float u, v;
      if (ns < 64 && std::max(s.ya, s.yb) > y + .30f && s.y0 < y + 1.75f && s.local(n.p.x, n.p.z, u, v, 2.6f)) sol[ns++] = &s;
      return false;
    });
    const Vehicle *car[8];
    int nc = 0;
    for (auto &c : cars.v)
      if (nc < 8 && c.on && fabsf(c.p.x - n.p.x) < 9 && fabsf(c.p.z - n.p.z) < 9 && fabsf(c.p.y - y) < 3) car[nc++] = &c;
    const Npc *per[12];
    int np = 0;
    bool me_ = false;
    for (int k = 0; k < NPC_N && np < 12; k++)
      if (k != i && npc[k].on && k != n.mate && fabsf(npc[k].p.x - n.p.x) < 3.6f && fabsf(npc[k].p.z - n.p.z) < 3.6f && fabsf(npc[k].p.y - y) < 1.4f)
        per[np++] = &npc[k];
    me_ = len(me - n.p) < 4 && spd < 3 && hero.veh < 0;
    const auto *l = n.link >= 0 && keep ? &at(n.link) : nullptr;
    const bool edge = !l || l->kind == WalkNet::PLAZA || l->kind == WalkNet::PIER || l->kind == WalkNet::DECK || l->kind == WalkNet::PATH;
    float bc = 1e9f, bf = 0;
    vec3 bd = g;
    for (float o : off) {
      vec3 d = yawDir(base + o);
      float c = fabsf(o) * .60f - .05f * o + .14f * fabsf(wrapPi(base + o - was)), fr = 2.4f;
      for (float t : T) {
        if (t > D + .3f) break;
        vec3 q = n.p + d * t;
        bool hit = false;
        for (int k = 0; k < ns && !hit; k++) {
          float u, v;
          hit = sol[k]->local(q.x, q.z, u, v, pad) && sol[k]->top(clampf(u, -sol[k]->hx, sol[k]->hx)) > y + .36f;
        }
        for (int k = 0; k < nc && !hit; k++) {
          vec3 w = car[k]->local(q);
          const vec3 h = car[k]->s().half;
          hit = fabsf(w.x) < h.x + pad && fabsf(w.z) < h.z + pad;
        }
        if (!hit && edge && t > .6f && t < 1.7f) hit = W.ground(q.x, q.z, y + .6f).y < y - .55f;
        if (hit) {
          fr = t - .2f;
          break;
        }
      }
      if (fr < 2.3f) c += 9 * (1 - fr / 2.4f) + (fr < .3f ? 25 : 0);
      if (l) {
        vec3 q = n.p + d * std::min(1.7f, D) - l->p;
        float e = dot(q, side(l->d)), over = std::max(l->lo - .2f - e, e - l->hi - .2f), was_ = dot(n.p - l->p, side(l->d));
        if (over > 0 && dot(q, l->d) > 1 && dot(q, l->d) < l->len - 1) c += std::min(over, 2.f) * 4 + (was_ > l->lo - .3f && was_ < l->hi + .3f ? 1.f : 0.f);
      }
      for (int k = -1; k < np; k++) {
        if (k < 0 && !me_) continue;
        vec3 a = flat((k < 0 ? me : per[k]->p) - n.p), rel = d * speed - (k < 0 ? flat(mv) : per[k]->v);
        float ww = dot(rel, rel), t = ww > 1e-3f ? clampf(dot(a, rel) / ww, 0, 2.4f) : 0, md = len(a - rel * t),
              R = k < 0 ? .8f : .66f + (per[k]->kit & (KT_PRAM | KT_DOG) ? .3f : 0) + (n.kit & KT_PRAM ? .2f : 0);
        if (md < R) c += (R - md) / R * 2.4f / (.35f + t);
      }
      if (c < bc) {
        bc = c;
        bd = d;
        bf = fr;
      }
    }
    n.dir = bd;
    float sl = bf < .32f ? 0 : sat(bf / .8f);
    for (int k = 0; k < np; k++) {
      vec3 a = flat(per[k]->p - n.p);
      float ah = dot(a, bd);
      if (ah > .1f && ah < 1.25f && fabsf(dot(a, side(bd))) < .42f) {
        float vf = std::max(0.f, dot(per[k]->v, bd));
        sl = std::min(sl, clampf((vf + (ah - .72f) * 1.5f) / std::max(.3f, speed), .0f, 1.f));
      }
    }
    if (l && l->kind == WalkNet::CROSS && l->nd >= 0 && gMap.light(l->nd, l->ph, gTime - 6) != SG_RED)
      for (int k = 0; k < nc; k++) {  // he stops for a car the lights have caught in the junction
        const Vehicle &c = *car[k];
        if (c.mode != VM_RAIL || c.lane < 0 || len(c.v) > 2.5f || !gMap.lane[c.lane].link || gMap.lane[c.lane].n0 != l->nd ||
            gMap.light(l->nd, gMap.lane[c.lane].phase, gTime) == SG_GREEN)
          continue;
        const vec3 w = c.local(n.p), t = c.local(n.p + bd * 1.3f), h = c.s().half;
        if (!(w.x > 0 && fabsf(w.z) < h.z + .9f) && (fabsf(t.z) < h.z + .9f || w.z * t.z < 0) && t.x > h.x && t.x < h.x + 6) sl = 0;
      }
    n.slow = sl;
  }
  // Keeps people out of each other. Soft, so a crowd squeezes past.
  void apart(float dt) {
    static int id[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].rag < 0 && npc[i].mode != M_DOWN) id[n++] = i;
    for (int a = 0; a < n; a++) {
      Npc &p = npc[id[a]];
      for (int b = a + 1; b < n; b++) {
        Npc &q = npc[id[b]];
        float dx = q.p.x - p.p.x, dz = q.p.z - p.p.z, m = dx * dx + dz * dz;
        if (m > .3f || fabsf(p.p.y - q.p.y) > 1.2f) continue;
        float L = sqrtf(m), R = p.mate == id[b] ? .46f : .54f;
        if (L >= R) continue;
        vec3 u = L > .01f ? vec3{dx / L, 0, dz / L} : yawDir((float)id[a]);
        bool fa = p.mode == M_SIT || p.mode == M_STAND || p.mode == M_PUPPET, fb = q.mode == M_SIT || q.mode == M_STAND || q.mode == M_PUPPET;
        if (fa && fb) continue;
        float k = (R - L) * std::min(1.f, 9 * dt);
        if (!fa) p.p -= u * (fb ? k : k * .5f);
        if (!fb) q.p += u * (fa ? k : k * .5f);
      }
    }
  }
  // ---- voices ----
  static bool up(const Npc &n) { return n.on && n.rag < 0 && n.mode != M_DOWN && n.mode != M_DIVE; }  // on his feet and able to react
  static bool upset(const Npc &n) {
    return n.mode == M_FLEE || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_CHASE || n.mode == M_HANDS || n.mode == M_DIVE;
  }
  // One voice at a time in a huddle, and nothing that was heard a moment ago. loud: he speaks over whatever is being said.
  void speak(Npc &n, const Lines &l, bool loud = false) {
    if ((n.sayT > 0 && !loud) || len(n.p - me) > 24) return;
    int near = 0;
    for (auto &m : folk())
      if (&m != &n && m.on && m.sayT > .3f && m.say) {
        near += len(m.p - me) < 22;
        if (!loud && len(m.p - n.p) < 4.5f) return;
      }
    if (near >= (loud ? 6 : 4)) return;
    const char *w = nullptr;
    for (int k = 0; k < 9; k++) {
      const char *q = l.v[r.i(l.n)];
      bool old = false;
      for (const char *h : heard) old |= h == q;
      if (!old) {
        w = q;
        break;
      }
    }
    if (!w) return;
    heard[heardAt++ & 31] = w;
    n.say = w;
    n.sayT = 1.5f + .034f * (float)strlen(w);
  }
  void shout(const Npc &n, float vol) { noiseAt(SX_SHOUT, n.p, vol, n.look.fem ? r.r(1.45f, 1.7f) : r.r(.85f, 1.05f)); }
  void look(Npc &n, vec3 at, float t) {
    n.eye = at;
    n.eyeT = std::max(n.eyeT, t);
  }
  // A big combo was banked, or somebody flew over a taxi: whoever saw it goes off.
  void cheer(vec3 at, float amt) { applaud(at, amt, 24, L_CHEER); }
  // A small trick: whoever is close looks up, and one or two like it.
  void admire(vec3 at) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 12) {
        look(n, at, 1.8f);
        if (c < 3 && n.hypeT <= 0 && r.chance(.3f)) n.hype = r.r(.25f, .45f), n.hypeT = r.r(.2f, .8f), n.lines = &L_CHEER, c++;
      }
  }
  void applaud(vec3 at, float amt, float R, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < R) {
        n.hype = amt * r.r(.6f, 1);
        n.hypeT = r.r(.05f, .5f);
        n.lines = &l;
        look(n, at, 2.5f);
        c++;
      }
    if (c) noiseAt(SX_CHEER, at, (.30f * amt + .12f) * sat(.5f + c * .1f), r.r(.95f, 1.08f));
  }
  void gasp(vec3 at, const Lines &l) {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !upset(n) && len(n.p - at) < 15) {
        n.react = std::max(n.react, .55f);
        look(n, at, 2.5f);
        if (r.chance(.4f)) speak(n, l);
        c++;
      }
    if (c) noiseAt(SX_OOH, at, .16f + .02f * std::min(c, 8), r.r(.95f, 1.05f));
  }

  // ---- changes of heart ----
  // Back to the ordinary business of the day.
  void resume(Npc &n) {
    if (!n.vendor) leave(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.t = n.a = n.b = 0;
    n.next = -1;
    n.stopT = r.r(12, 50);
    n.dread = 0;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.vendor) {
      n.mode = M_STAND;
      n.act = AC_VEND;
      return;
    }
    if (n.post >= 0) {
      n.mode = M_STAND;
      n.act = posts()[n.post].act;
      n.b = (float)(n.post % 3);
      return;
    }
    int l = n.link >= 0 && len(at(n.link).p + at(n.link).d * clampf(dot(n.p - at(n.link).p, at(n.link).d), 0, at(n.link).len) - n.p) < 6 ? n.link
                                                                                                                                         : net.find(n.p, 34);
    if (l < 0) {
      n.mode = M_STAND;
      n.home = n.goal = n.p;
      n.face = n.yaw;
      return;
    }
    if (dot(at(l).d, yawDir(n.yaw)) < 0) l = at(l).rev;
    n.link = l;
    n.mode = M_WALK;
    n.lat = clampf(dot(n.p - at(l).p, side(at(l).d)), at(l).lo, at(l).hi);
  }
  void startle(Npc &n, vec3 at, float k) {
    n.react = std::max(n.react, k);
    look(n, at, 1.8f);
  }
  // Runs from a place for t seconds; the timid duck where they are when it is close.
  void flee(int i, vec3 from, float t) {
    Npc &n = npc[i];
    if (!up(n) || n.puppet) return;
    n.dread = 0;
    n.from = from;
    if (n.mode == M_FLEE || n.mode == M_COWER) {
      n.fuss = std::max(n.fuss, n.t + t * .7f);
      return;
    }
    bool sat_ = n.mode == M_SIT;
    part(i);
    if (!n.vendor) leave(n);
    if (sat_) unseat(n);
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= ~KT_UMBRELLA;
    n.t = n.a = 0;
    n.fuss = t * r.r(.8f, 1.3f);
    n.next = -1;
    n.think = 0;
    if (len(n.p - from) < 13 && n.guts < .26f && !(n.kit & KT_PRAM)) {
      n.mode = M_COWER;
      n.fuss = t * r.r(.5f, .9f);
      return;
    }
    n.mode = M_FLEE;
    int l = net.find(n.p, 30);
    if (l >= 0) n.link = l;
    if (n.link >= 0) {
      const auto &q = at(n.link);
      if (dot(q.d, n.p - from) < 0) n.link = q.rev;
      n.lat = clampf(dot(n.p - at(n.link).p, side(at(n.link).d)), at(n.link).lo, at(n.link).hi);
    }
  }
  // Something frightening at `at`: everybody within R hears it and most of them run, the nearest first.
  void alarm(vec3 at, float R, const Lines &l, float t) {
    float best = 1e9f;
    int who = -1;
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (!up(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > R) continue;
      if (n.mode == M_FLEE || n.mode == M_COWER) {
        n.from = at;
        n.fuss = std::max(n.fuss, n.t + t * .5f);
        continue;
      }
      startle(n, at, d < R * .5f ? .9f : .5f);
      if (n.mode == M_FIGHT && r.chance(.5f)) continue;
      if (n.dread <= 0 && r.chance(1.1f - .7f * d / R)) {
        n.dread = r.r(.06f, .35f) + d * .012f;
        n.from = at;
        n.fuss = t;
        n.lines = &l;
        if (d < best) {
          best = d;
          who = i;
        }
      }
    }
    if (who >= 0 && fightT <= 0) {
      fightT = .8f;
      noiseAt(SX_SCREAM, npc[who].p, .5f, r.r(.92f, 1.12f));
    }
  }
  // Curious people come over, keep to their own pavement, and stand around it.
  void gather(vec3 at_, float R, float share, const Lines &l) {
    int c = 0;
    for (auto &n : folk()) c += n.on && n.mode == M_GAWK && len(n.eye - at_) < 6;
    for (int i = 0; i < NPC_N && c < 11; i++) {
      Npc &n = npc[i];
      if (!up(n) || upset(n) || n.mode == M_GAWK || n.vendor || n.post >= 0 || n.jog || n.puppet || n.link < 0 || n.want == 0 ||
          (n.mode == M_SIT && !r.chance(.3f)))
        continue;
      float d = len(n.p - at_);
      if (d > R || !r.chance(share)) continue;
      if (at(n.link).kind == WalkNet::CROSS) continue;
      const auto &q = at(n.link);
      float s = dot(at_ - q.p, q.d) + r.r(-3.2f, 3.2f), o = dot(at_ - q.p, side(q.d)), e = clampf(o, q.lo, q.hi);
      if (s < -9 || s > q.len + 9) continue;
      s = clampf(s, .5f, q.len - .5f);
      e = clampf(e - sgn(e) * r.r(0, 1.3f), q.lo, q.hi);
      vec3 g = q.p + q.d * s + side(q.d) * e, u = flat(g - at_);
      float m = len(u);
      if (m < 2.6f) g += (m > .1f ? u / m : q.d) * (2.6f - m);
      if (crowded(g, .55f, i)) continue;
      if (n.mode == M_SIT) unseat(n);
      part(i);
      leave(n);
      n.mode = M_GAWK;
      n.goal = g;
      n.goal.y = n.p.y;
      n.t = 0;
      n.fuss = r.r(9, 24);
      n.act = r.chance(.22f) ? AC_PHOTO : r.chance(.18f) ? AC_COPS : AC_NONE;
      n.hold = HD_NONE;
      n.lines = &l;
      look(n, at_, n.fuss);
      c++;
    }
  }
  // How many people within r metres of p can see what goes on there.
  int witness(vec3 p, float r_) const {
    int c = 0;
    for (auto &n : folk())
      if (up(n) && !n.puppet && n.mode != M_COWER && len(n.p - p) < r_ && W.clear(n.p + vec3{0, 1.6f, 0}, p + vec3{0, 1.2f, 0})) c++;
    return c;
  }
  // Somebody saw it, and somebody has a telephone.
  void report(vec3 at, float R, float share) {
    if (calling > 0) return;
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      int i = (i0 + k) % NPC_N;
      Npc &n = npc[i];
      if (!up(n) || n.puppet || n.vendor || n.mode == M_COWER || n.mode == M_FIGHT || n.mode == M_SIT || n.look.hold || n.kit) continue;
      float d = len(n.p - at);
      if (d > R || d < 5 || !r.chance(share) || !W.clear(n.p + vec3{0, 1.6f, 0}, at + vec3{0, 1.2f, 0})) continue;
      part(i);
      leave(n);
      n.mode = M_ACT;
      n.act = AC_COPS;
      n.t = r.r(6, 9);
      n.face = toYaw(at - n.p);
      n.eye = at;
      n.eyeT = n.t;
      n.goal = n.p;
      n.from = at;
      calling = 12;
      return;
    }
  }

  // ---- what just happened ----
  void hear(float dt, bool bailed) {
    if (bailed && !wasBailed) gasp(me, L_GASP);
    wasBailed = bailed;
    calling -= dt;
    for (const Event &e : gEvents.last) switch (e.type) {
        case EV_SHOT:
          alarm(e.p, 44, L_GUN, 11);
          if (e.by == 0) report(e.p, 60, .3f);
          break;
        case EV_EXPLODE:
          for (int i = 0; i < NPC_N; i++)
            if (npc[i].on) {
              vec3 d = npc[i].p + vec3{0, .9f, 0} - e.p;
              float l = len(d);
              if (l < 9) {
                float k = 1 - l / 9;
                hit(i, npc[i].p + vec3{0, .8f, 0}, norm(d) * (3 + 11 * k) + vec3{0, 2 + 4 * k, 0}, k * 1.2f);
              }
            }
          alarm(e.p, 62, L_BOOM, 14);
          report(e.p, 90, .5f);
          break;
        case EV_WRECKED:
          gather(e.p, 30, .3f, L_LOOK);
          break;
        case EV_PUNCH:
          if (e.who >= 0 && e.who < PED_HERO) {
            brawl(e.p, e.who);
          }
          break;
        case EV_JACK:
          if (e.by == 0) {
            for (auto &n : folk())
              if (up(n) && len(n.p - e.p) < 16) startle(n, e.p, .5f);
            report(e.p, 45, .5f);
          }
          break;
        case EV_CRASH:
          if (e.mag > 4.5f) {
            bool first = true;
            for (auto &n : folk())
              if (up(n) && !upset(n)) {
                float d = len(n.p - e.p);
                if (d > 12 + e.mag * 1.4f) continue;
                startle(n, e.p, d < 9 ? .8f : .35f);
                if (first && d < 22 && r.chance(.3f)) {
                  speak(n, L_CRASH);
                  first = false;
                }
              }
            if (e.mag > 8 && gawkT <= 0) {
              gawkT = 5;
              gather(e.p, 26, .4f, L_LOOK);
              if (e.by == 0) report(e.p, 40, .25f);
            }
          }
          break;
        case EV_PED_HIT:
          struck(e);
          break;
        case EV_HORN: {
          int c = 0;
          for (auto &n : folk())
            if (up(n) && !upset(n) && len(n.p - e.p) < 9 && ++c < 5) {
              startle(n, e.p, len(n.p - e.p) < 5 ? .6f : .2f);
              if (n.link >= 0 && at(n.link).kind == WalkNet::CROSS && r.chance(.3f)) speak(n, L_HORN);
            }
          break;
        }
        case EV_TRICK:
          applaud(e.p, sat(e.mag / 4000.f + .35f), 30, L_STUNT);
          break;
        case EV_AIR:
          if (e.by == 0 && e.mag > .8f) applaud(e.p, sat(e.mag * .45f), 34, L_STUNT);
          break;
        case EV_BAIL:
          if (e.by == 0) gasp(e.p, L_GASP);
          break;
        case EV_SPLASH:
          gasp(e.p, L_SPLASH);
          if (e.mag > 3) gather(e.p, 30, .3f, L_SPLASH);
          break;
        case EV_WASTED:
          gather(e.p, 24, .4f, L_LOOK);
          break;
        default:
          break;
      }
    gawkT -= dt;
  }
  // A fight breaks out: some leave, some watch, somebody always knows better.
  void brawl(vec3 at, int victim) {
    for (int i = 0; i < NPC_N; i++) {
      Npc &n = npc[i];
      if (i == victim || !up(n) || upset(n) || n.puppet) continue;
      float d = len(n.p - at);
      if (d > 13) continue;
      startle(n, at, d < 5 ? .7f : .3f);
      if (fightT > 0) continue;
      if (n.guts < .34f && d < 9) {
        n.dread = r.r(.1f, .6f);
        n.from = at;
        n.fuss = 7;
        n.lines = &L_FLEE;
      } else if (r.chance(.25f))
        speak(n, L_FIGHT);
    }
    if (fightT <= 0) {
      fightT = 3;
      gather(at, 14, .45f, L_FIGHT);
      report(at, 40, .4f);
      noiseAt(SX_OOH, at, .22f, r.r(.95f, 1.05f));
    }
  }
  // A vehicle ran into somebody.
  void struck(const Event &e) {
    if (e.who < 0 || e.who >= NPC_N) {
      if (e.by != 0) gather(e.p, 22, .4f, L_LOOK);
      return;
    }
    Npc &n = npc[e.who];
    if (!n.on || gTime - hitT[e.who] < .03f) return;
    const Vehicle *c = nullptr;
    float bd = 6;
    for (auto &q : cars.v)
      if (q.on && len(q.v) > .7f) {
        vec3 l = q.local(n.p);
        float d = len(vec3{std::max(0.f, fabsf(l.x) - q.s().half.x), 0, std::max(0.f, fabsf(l.z) - q.s().half.z)});
        if (d < bd) {
          bd = d;
          c = &q;
        }
      }
    if (!c || n.rag >= 0) return;
    vec3 cv = flat(c->v), out = flat(n.p - c->p);
    out = norm(out - norm(cv) * dot(out, norm(cv)) * .4f);
    if (e.mag < 2.4f) {
      n.slide = out * (1.2f + e.mag * .5f);
      n.stun = .5f;
      n.react = 1;
      speak(n, L_DODGE);
      shout(n, .3f);
      if (!upset(n)) {
        n.dread = .4f;
        n.from = c->p;
        n.fuss = 4;
      }
      return;
    }
    float v = std::min(len(cv), 24.f);
    hit(e.who, n.p + vec3{0, .7f + r.r(-.2f, .2f), 0}, cv * .85f + out * (1 + v * .10f) + vec3{0, 1.2f + v * .13f, 0}, sat((v - 4) / 13) * r.r(.8f, 1.2f));
    n.by = c->driver == DR_PLAYER ? 0 : c->driver;
    for (auto &m : folk())
      if (up(m) && !upset(m) && len(m.p - n.p) < 20) startle(m, n.p, .8f);
    noiseAt(SX_OOH, n.p, .3f, r.r(.9f, 1.05f));
    gather(n.p, 26, .5f, L_LOOK);
    if (c->driver == DR_PLAYER) report(n.p, 60, .7f);
  }

  // ---- being hit ----
  // A free ragdoll. When all are taken, whoever has been lying still the longest, best out of sight, goes on lying there without one.
  int limp(int i) {
    for (int k = 0; k < RAG_N; k++)
      if (ragOf[k] < 0) {
        ragOf[k] = i;
        return k;
      }
    int b = -1;
    float bs = -1;
    for (int k = 0; k < RAG_N; k++) {
      const Npc &n = npc[ragOf[k]];
      float s = rag[k].t + rag[k].still * 3 + (n.hp <= 0 ? 4 : 0) + (seen(n.p) ? 0 : 30) + len(n.p - me) * .1f;
      if (rag[k].upT >= 0) s += 6;
      if (s > bs) {
        bs = s;
        b = k;
      }
    }
    Npc &o = npc[ragOf[b]];
    vec3 u = flat(rag[b].p[J_NECK] - rag[b].p[J_PELVIS]);
    if (rag[b].upT >= 0) {
      o.p = rag[b].foot;
      o.yaw = rag[b].yaw;
      o.rag = -1;
      o.v = {0, 0, 0};
      resume(o);
    } else {
      o.yaw = toYaw(u) + PI;
      o.rag = -1;
      o.mode = M_DOWN;
      o.downT = 6;
    }
    ragOf[b] = i;
    return b;
  }
  // A blow at a point, dv is the change of speed it gives, dmg how much of him it takes (1 is all). Light ones stagger, harder ones floor him.
  void hit(int i, vec3 at_, vec3 dv, float dmg) {
    if (i >= NPC_N) {
      lawHit(i, at_, dv, dmg);
      return;
    }
    Npc &n = npc[i];
    if (!n.on) return;
    hitT[i] = gTime;
    n.hp -= dmg;
    n.by = 0;
    float k = len(dv);
    vec3 from = n.p - norm(flat(dv)) * 1.2f;
    if (n.rag >= 0) {
      if (rag[n.rag].upT >= 0) {
        Skel s = rag[n.rag].skel(n.look);
        rag[n.rag].start(s, {0, 0, 0});
      }
      rag[n.rag].hit(at_, dv);
      return;
    }
    if (n.mode == M_DOWN) return;
    bool sat_ = n.mode == M_SIT;
    if (k < 2.2f && n.hp > 0) {
      if (sat_) unseat(n);
      n.slide = flat(dv) * 1.1f;
      n.stun = .42f;
      n.react = 1;
      speak(n, n.mode == M_FIGHT ? L_ANGRY : L_HURT, true);
      shout(n, .3f);
      if (n.mode != M_FIGHT) provoke(i, from);
      return;
    }
    Skel s = sat_                ? walkSkel(n.p, n.yaw, n.phase, 0, 0, 0, true, n.look, n.id)
             : n.mode == M_DIVE  ? clipSkel(n.p, n.yaw, CL_ROLL, n.a, n.look)
             : n.mode == M_COWER ? clipSkel(n.p, n.yaw, CL_COWER, .3f, n.look)
                                 : walkSkel(n.p, n.yaw, n.phase, n.sp, 1, 0, false, n.look, n.id);
    part(i);
    if (!n.vendor) leave(n);
    int q = limp(i);
    n.rag = q;
    n.mood = n.mode == M_FIGHT || n.guts > .74f;
    n.mode = M_WALK;
    n.act = AC_NONE;
    n.hold = HD_NONE;
    n.kit &= KT_LEFT | KT_DOG;
    n.stun = n.dread = n.downT = 0;
    n.cheer = n.clap = 0;
    n.from = from;
    rag[q].start(s, n.v);
    rag[q].hit(at_, dv);
    shout(n, .45f);
    if (n.hp > 0) speak(n, L_HURT, true);
  }
  // Hit, and still standing: some have had enough of this town.
  void provoke(int i, vec3 from) {
    Npc &n = npc[i];
    if (n.puppet) return;
    bool armed = hero.weapon >= WP_PISTOL;
    if (n.guts > (armed ? .97f : .62f) && !(n.kit & (KT_PRAM | KT_DOG)) && hero.veh < 0) {
      part(i);
      if (!n.vendor) leave(n);
      n.mode = M_FIGHT;
      n.t = 0;
      n.a = 9;
      n.b = 0;
      n.kit &= ~KT_UMBRELLA;
      n.hold = HD_NONE;
      n.fuss = r.r(12, 26);
      n.next = -1;
      speak(n, L_ANGRY, true);
    } else {
      n.dread = .35f;
      n.from = from;
      n.fuss = 9;
      n.lines = &L_FLEE;
    }
  }
  // What the owner has to say depends on what he has just lost.
  static const Lines &robbed(int car) {
    const int k = car >= 0 ? cars.v[car].kind : 0;
    return k >= VK_SPORTBIKE ? L_JACKBIKE : k == VK_BUS ? L_JACKBUS : k == VK_TRUCK || k == VK_VAN ? L_JACKTRUCK : k == VK_POLICE ? L_JACKCOP : L_JACKED;
  }
  // Puts somebody on the ground here who was somewhere else until now: a driver pulled out of his car. from: his pose this instant; car: what he fell out of.
  int eject(vec3 p, float yaw, const Look &k, const Skel *from = nullptr, vec3 v = {0, 0, 0}, int car = -1) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80) + (npc[q].want == 0 ? -200 : 0);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = p;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = r.f();
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    hit(i, p + vec3{0, 1.1f, 0}, yawDir(yaw) * 2.6f + vec3{0, .4f, 0}, .05f);
    n.car = car;
    n.mood = false;
    n.sayT = 0;
    speak(n, robbed(car), true);
    if (from && n.rag >= 0) rag[n.rag].start(*from, v, {0, 0, 0}, car);
    return i;
  }
  // A driver gets out of his car by himself and stands at p. mood 0: he is angry and has a word with the player, 1: he runs for it. Returns his slot or -1.
  int stepOut(vec3 p, float yaw, const Look &k, int mood) {
    int i = slot();
    if (i < 0) {
      float b = 0;
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].rag < 0 && !npc[q].puppet) {
          float s = len(npc[q].p - p) + (seen(npc[q].p) ? 0 : 80);
          if (s > b) {
            b = s;
            i = q;
          }
        }
      if (i < 0) return -1;
      drop(i);
    }
    Npc &n = npc[i];
    n = Npc();
    n.on = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.look.hold = 0;
    if (n.look.bag == 2 || n.look.bag == 3) n.look.bag = 0;
    n.lk = gWardrobe.put(n.look);
    n.p = n.was = p;
    n.gy = p.y;
    n.yaw = yaw;
    n.dir = yawDir(yaw);
    n.guts = mood ? .2f : r.r(.5f, 1);
    n.want = r.r(1.2f, 1.6f);
    n.stopT = 60;
    n.link = net.find(p, 34);
    if (mood) {
      n.dread = .15f;
      n.from = me;
      n.fuss = r.r(7, 12);
      n.lines = &L_FLEE;
    } else if (n.guts > .72f && hero.veh < 0 && hero.weapon < WP_PISTOL) {
      n.mode = M_FIGHT;
      n.a = 9;
      n.fuss = r.r(8, 15);
      speak(n, L_ANGRY, true);
    } else {
      n.mode = M_ACT;
      n.act = AC_REST;
      n.goal = p;
      n.face = yaw;
      n.fuss = r.r(5, 9);
      look(n, me + vec3{0, 1, 0}, 6);
      speak(n, L_ANGRY, true);
      shout(n, .4f);
    }
    return i;
  }
  // For the police and the missions: somebody who does only what the caller says. The caller writes p, v, yaw, pose, a and b each tick; walking, falling over
  // and drawing are done here.
  int hire(const Look &k, vec3 p, float yaw) {
    int i = slot();
    if (i < 0)
      for (int q = 0; q < NPC_N; q++)
        if (npc[q].on && npc[q].rag < 0 && !npc[q].puppet && len(npc[q].p - me) > 25 && !seen(npc[q].p)) {
          drop(q);
          i = q;
          break;
        }
    if (i < 0) return -1;
    Npc &n = npc[i];
    n = Npc();
    n.on = n.puppet = true;
    n.id = ++ids & 0x7fff;
    n.look = k;
    n.lk = gWardrobe.put(k);
    n.p = p;
    n.yaw = yaw;
    n.mode = M_PUPPET;
    return i;
  }
  void release(int i) {
    Npc &n = npc[i];
    n.puppet = false;
    n.link = net.find(n.p, 34);
    n.guts = r.f();
    if (n.mode == M_PUPPET) resume(n);
  }
  // ---- one person, one tick ----
  static float kerbSide(const WalkNet::Link &l) { return l.hi > -l.lo ? -1.f : 1.f; }  // which hand the road is on: 1 right, -1 left
  void unseat(Npc &n) {
    vec3 f = yawDir(n.yaw) * (n.b < 0 ? -.55f : .55f);
    n.p += f;
    n.p.y = W.ground(n.p.x, n.p.z, n.p.y + .2f).y;
    n.a = n.b = 0;
  }
  void sit(Npc &n, const Site &s) {
    n.mode = M_SIT;
    n.p = s.p;
    n.yaw = n.face = s.yaw;
    n.a = 0;
    n.b = s.kind == ST_PICNIC ? -1.f : 0.f;
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
  }
  bool aimedAt(const Npc &n) const {
    if (hero.aim < .6f || hero.weapon < WP_PISTOL || hero.veh >= 0) return false;
    vec3 d = n.p + vec3{0, 1.1f, 0} - (me + vec3{0, 1.5f, 0});
    float L = len(d);
    return L < 13 && dot(d / std::max(L, .1f), norm(hero.look)) > cosf(std::min(.5f, .45f / std::max(L, .8f) + .05f));
  }

  // Cars that are about to go through somebody: he throws himself aside at the last moment, or steps back in time.
  void threats(float dt) {
    for (auto &c : cars.v) {
      float v = len(flat(c.v));
      if (!c.on || v < 2.4f || len(c.p - me) > 95) continue;
      vec3 f = flat(c.v) / v, rt = side(f);
      const float hx = c.s().half.x, w = c.s().half.z + .38f;
      const bool wild = c.driver == DR_PLAYER || c.driver == DR_NONE || c.driver == DR_RACER || c.driver == DR_COP;
      for (int i = 0; i < NPC_N; i++) {
        Npc &n = npc[i];
        if (!up(n) || fabsf(n.p.y - c.p.y) > 2.5f) continue;
        vec3 d = flat(n.p - c.p);
        float ah = dot(d, f) - hx, o = dot(d, rt);
        if (ah < -.6f || ah > v * 1.5f + 2 || fabsf(o) > w + 2.2f) continue;
        float t = std::max(0.f, ah) / v;
        const bool on = fabsf(o) < w;
        if (!wild && (!on || t > .45f)) continue;
        if (n.mode == M_SIT && t > .5f) {
          startle(n, c.p, .8f);
          continue;
        }
        if (on && t < .62f + .18f * n.guts && v > 3.6f && !(n.kit & KT_PRAM)) {
          if (n.stun > 0 || (n.id * 7 + (int)c.gen) % 11 == 0) continue;
          float s = fabsf(o) > .1f ? sgn(o) : n.id & 1 ? 1.f : -1.f;
          vec3 a = n.p + vec3{0, .8f, 0};
          if (W.ray(a, rt * s, 2.4f, true) < 2.2f && W.ray(a, rt * -s, 2.6f, true) > 2.5f && fabsf(o) < .6f) s = -s;
          if (n.mode == M_SIT) unseat(n);
          part(i);
          if (!n.vendor) leave(n);
          n.mode = M_DIVE;
          n.a = 0;
          n.t = 0;
          n.dir = norm(rt * s + f * .25f);
          n.yaw = toYaw(n.dir);
          n.from = c.p;
          n.hold = HD_NONE;
          n.kit &= KT_LEFT | KT_DOG;
          n.act = AC_NONE;
          n.slide = n.dir * 1.2f;
          speak(n, L_DODGE, true);
          shout(n, .4f);
          if (c.driver == DR_PLAYER) gEvents.push(EV_PED_SCARED, n.p, v, i, 0);
        } else if (wild && t < 1.5f && n.cool <= 0 && len(c.v) > 4) {
          vec3 out = rt * (fabsf(o) > .1f ? sgn(o) : 1.f);
          n.cool = 1.6f;
          n.react = std::max(n.react, .9f);
          look(n, c.p, 2);
          if (n.mode == M_SIT) continue;
          if (W.ray(n.p + vec3{0, .8f, 0}, out, 1.6f, true) > 1.3f && W.ground(n.p.x + out.x, n.p.z + out.z, n.p.y + .4f).y > n.p.y - .4f)
            n.slide = out * clampf((w + .9f - fabsf(o)) * 3.4f, 1.f, 5.5f);
          if (r.chance(.5f)) speak(n, L_DODGE);
          if (r.chance(.4f)) shout(n, .3f);
          if (c.p.y > n.p.y - .05f && r.chance(.6f)) {
            n.dread = .5f;
            n.from = c.p;
            n.fuss = 5;
            n.lines = &L_DODGE;
          }
        }
      }
    }
    (void)dt;
  }
  // Now and then somebody near the player says something that fits what he is doing.
  void chatter() {
    if (hushT > 0) return;
    hushT = r.r(1.6f, 4.2f);
    for (int k = 0, i0 = r.i(NPC_N); k < NPC_N; k++) {
      Npc &n = npc[(i0 + k) % NPC_N];
      if (!up(n) || upset(n) || n.sayT > 0 || n.puppet) continue;
      float d = len(n.p - me);
      if (d > 17) continue;
      if (d < 1.5f && spd < .3f && hero.veh < 0 && n.sp < .3f) {
        speak(n, L_STARE);
        return;
      }
      if (d < 1.8f && spd > .5f && n.sp > .5f && hero.mode == PM_FOOT) {
        speak(n, L_THANKS);
        return;
      }
      const Lines *l = &L_WALK;
      const int kind = n.link >= 0 ? at(n.link).kind : WalkNet::SIDE, ds = districtAt(n.p);
      if (n.act == AC_COPS)
        l = &L_COPS;
      else if (n.hold == HD_CALL || n.hold == HD_BOOTH)
        l = &L_PHONE;
      else if (n.vendor)
        l = &L_VEND;
      else if (n.hold == HD_HAIL)
        l = &L_HAIL;
      else if (n.act == AC_BUY || n.hold == HD_EAT)
        l = &L_BUY;
      else if (n.hold == HD_PAPER)
        l = &L_PAPER;
      else if (n.act == AC_PHOTO)
        l = n.mode == M_GAWK ? &L_LOOK : &L_PIC;
      else if (n.act == AC_DANCE || n.act == AC_NOD)
        l = &L_DANCE;
      else if (n.fan && hero.mode == PM_BOARD)
        l = &L_WATCH;
      else if (n.mode == M_GAWK)
        l = &L_LOOK;
      else if ((n.mate >= 0 || (n.mode == M_SIT && n.pal >= 0)) && r.chance(.75f))
        l = &L_CHAT;
      else if (n.kit & KT_DOG)
        l = &L_DOG;
      else if (n.jog)
        l = &L_JOG;
      else if (n.tourist)
        l = kind == WalkNet::DECK ? &L_BRIDGE : &L_TOURIST;
      else if (gEnv.rain > .3f && r.chance(.5f))
        l = &L_RAIN;
      else if (n.slow == 0 && n.next >= 0 && at(n.next).kind == WalkNet::CROSS)
        l = &L_ROAD;
      else if (kind == WalkNet::DECK)
        l = &L_BRIDGE;
      else if (kind == WalkNet::TOWN)
        l = &L_JERSEY;
      else if (kind == WalkNet::PATH || kind == WalkNet::DRIVE)
        l = &L_PARK;
      else if (gEnv.night() > .6f && r.chance(.4f))
        l = &L_NIGHT;
      else if (ds == DS_MIDTOWN && n.look.bag == 3)
        l = &L_BIZ;
      speak(n, *l);
      return;
    }
  }
  // Something to stop for: whatever is near on this pavement, or just a moment to himself.
  void pause(int i) {
    Npc &n = npc[i];
    n.stopT = r.r(7, 26);
    const auto &l = at(n.link);
    if (l.kind == WalkNet::CROSS || l.kind == WalkNet::DRIVE || n.jog || n.limp > 0 || (n.mate >= 0 && !n.lead)) return;
    float s = dot(n.p - l.p, l.d);
    if (l.kind != WalkNet::PATH && l.kind != WalkNet::PLAZA && (s < 5 || s > l.len - 5)) return;
    auto go = [&](vec3 g, float yaw, int act, float t) {
      n.mode = M_GO;
      n.goal = g;
      n.goal.y = n.p.y;
      n.face = yaw;
      n.act = act;
      n.fuss = t;
      n.t = 0;
      n.think = 0;
    };
    const bool alone = n.mate < 0, hands = !n.kit && !n.look.hold;
    const vec3 rt = side(l.d);
    if (alone && !(n.kit & (KT_PRAM | KT_DOG)))
      for (size_t k = 0; k < sites.size(); k++) {
        Site &q = sites[k];
        vec3 d = q.p - n.p;
        if (q.who >= 0 || q.cool > 0 || q.kind == ST_VEND || fabsf(d.x) > 8 || fabsf(d.z) > 8 || fabsf(d.y) > 1.2f || dot(d, l.d) < -1 || crowded(q.p, .5f, i))
          continue;
        float w = q.kind == ST_COUNTER  ? .5f
                  : q.kind == ST_BOOTH  ? .3f
                  : q.kind == ST_NEWS   ? .3f
                  : q.kind == ST_BUS    ? .25f
                  : q.kind == ST_PICNIC ? 0.f
                  : gEnv.rain > .3f     ? 0.f
                                        : .22f;
        if (n.kit && q.kind != ST_BUS) w = 0;
        if (!r.chance(w)) continue;
        if (q.kind == ST_COUNTER) {
          bool open = false;
          for (auto &m : folk()) open |= m.on && m.vendor && m.mode == M_STAND && len(m.p - q.p) < 3.2f;
          if (!open) continue;
        }
        n.site = (int)k;
        q.who = i;
        bool seat = q.kind == ST_SEAT || q.kind == ST_BUSSEAT || q.kind == ST_LEDGE;
        go(seat ? q.p + yawDir(q.yaw) * .55f : q.p, q.yaw,
           q.kind == ST_COUNTER            ? AC_BUY
           : q.kind == ST_BOOTH            ? AC_BOOTH
           : q.kind == ST_NEWS             ? AC_SHOP
           : q.kind == ST_BUS              ? AC_BUS
           : r.chance(.4f) && !n.look.hold ? AC_PAPER
                                           : AC_REST,
           seat                   ? r.r(25, 90)
           : q.kind == ST_BUS     ? r.r(20, 60)
           : q.kind == ST_BOOTH   ? r.r(14, 40)
           : q.kind == ST_COUNTER ? r.r(7, 12)
                                  : r.r(5, 12));
        return;
      }
    const bool street = l.kind == WalkNet::SIDE || l.kind == WalkNet::TOWN;
    const float ks = kerbSide(l), u = r.f();
    if (hero.mode == PM_BOARD && len(n.p - me) < 17 && r.chance(.6f)) {
      go(n.p + l.d * .8f, toYaw(me - n.p), AC_WATCH, r.r(5, 14));
      return;
    }
    if (street && alone && hands && u < .10f && districtAt(n.p) != DS_JERSEY) {
      vec3 g = l.p + l.d * (s + 2) + rt * (ks * 1.75f);
      if (!blocked(g, .3f) && !crowded(g, 1, i)) {
        go(g, toYaw(rt * ks), AC_HAIL, r.r(7, 18));
        return;
      }
    }
    if (street && u < .62f && l.p.y < 1) {  // a shop window, or the wall between two of them to lean and wait at
      vec3 o = l.p + l.d * (s + r.r(1.5f, 3)) + vec3{0, 1.2f, 0};
      float w = W.ray(o, rt * -ks, 5.2f);
      if (w > .9f && w < 5) {
        vec3 g = o + rt * (-ks * (w - (u < .40f ? .75f : .42f))) - vec3{0, 1.2f, 0};
        if (!crowded(g, .8f, i) && !blocked(g, .22f)) {
          bool shop = u < .40f || !alone;
          go(g, toYaw(rt * (shop ? -ks : ks)) + r.r(-.15f, .15f),
             shop    ? AC_SHOP
             : hands ? (r.chance(.5f)   ? AC_SMOKE
                        : r.chance(.5f) ? AC_PAPER
                                        : AC_CALL)
                     : AC_REST,
             shop ? r.r(4, 11) : r.r(12, 40));
          return;
        }
      }
    }
    vec3 g = n.p + l.d * 1.1f + rt * ((street ? -ks : n.id & 1 ? 1.f : -1.f) * .7f);
    if (blocked(g, .3f) || crowded(g, .9f, i)) return;
    const float in = toYaw(rt * (street ? ks : -1.f)) + r.r(-.6f, .6f);
    if (!alone) {
      go(g, toYaw(l.d), AC_CHAT, r.r(6, 18));
      return;
    }
    if (!hands) return;
    if (n.tourist) {
      go(g, r.r(0, TAU), r.chance(.7f) ? AC_PHOTO : AC_MAP, r.r(5, 13));
      return;
    }
    go(g, in, r.chance(.4f) ? AC_TEXT : r.chance(.5f) ? AC_CALL : AC_SMOKE, r.r(6, 18));
  }
  static bool blocked(vec3 p, float rad) {
    return solidNear(p, rad, [&](const Solid &s) {
      float u, v;
      return std::max(s.ya, s.yb) > p.y + .3f && s.y0 < p.y + 1.7f && s.local(p.x, p.z, u, v, rad) && s.top(clampf(u, -s.hx, s.hx)) > p.y + .3f;
    });
  }

  // Lying about, then getting up.
  void ragged(Npc &n, int i, float dt) {
    Ragdoll &q = rag[n.rag];
    const bool out = n.hp <= 0;
    if (out && q.settled()) {
      n.downT += dt;
      q.t += dt;
    } else
      q.step(dt);
    vec3 b = q.p[J_PELVIS];
    if (q.upT >= 0) {
      n.p = q.foot;
      n.yaw = q.yaw;
    } else
      n.p = {b.x, std::min(b.y, W.ground(b.x, b.z, b.y + .3f).y), b.z};
    n.v = n.slide = {0, 0, 0};
    n.sp = 0;
    n.react = 0;
    if (q.upT < 0) {
      if (!out && q.settled() && q.t > .9f) q.rise();
      return;
    }
    if (!q.standing()) return;
    n.p = q.foot;
    n.yaw = n.face = q.yaw;
    n.dir = yawDir(n.yaw);
    ragOf[n.rag] = -1;
    n.rag = -1;
    n.kit &= ~KT_UMBRELLA;
    n.a = n.b = 0;
    if (q.slam > 5 || n.hp < .55f) n.limp = r.r(9, 24);
    n.stun = .3f;
    n.gy = n.p.y;
    if (n.puppet) {
      n.mode = M_PUPPET;
      return;
    }
    if (n.car >= 0) {
      const Vehicle &c = cars.v[n.car];
      if (c.on && len(c.p - n.p) < 45 && n.guts > .3f) {
        n.mode = M_CHASE;
        n.t = 0;
        n.limp = 0;
        n.fuss = 6 + 12 * n.guts;
        speak(n, robbed(n.car), true);
        shout(n, .5f);
        return;
      }
      n.car = -1;
      report(n.p, 40, 1);
      resume(n);
      n.dread = .25f;
      n.from = c.p;
      n.fuss = 6;
      n.lines = &L_FLEE;
      n.limp = 0;
      return;
    }
    if (n.mood && n.by == 0) {
      provoke(i, n.from);
      if (n.mode == M_FIGHT) return;
    }
    speak(n, L_RISE, true);
    resume(n);
    if (n.mode == M_WALK && n.by == 0 && len(n.p - me) < 12 && n.limp <= 0) {
      n.dread = .2f;
      n.from = me;
      n.fuss = 7;
    }
    n.stopT = 30;
  }
  // The phase that keeps the feet where they are while the body moves on.
  static void stride(Npc &n, float dt) {
    float v = n.sp;
    n.phase += v < 2.1f && (n.mode != M_FLEE || v < 2) ? v * dt * 4.75f / n.look.scale : v * dt * TAU / strideOf(v);
    if (n.phase > 1000 * TAU) n.phase -= 1000 * TAU;
  }
  void heel(Npc &n, float dt) {  // the dog: keeps to his left on a slack leash and stops to sniff
    vec3 g = n.p + yawDir(n.yaw) * (n.sp > .3f ? .95f : .5f) - side(yawDir(n.yaw)) * .55f, d = flat(g - n.pet);
    float L = len(d);
    if (len(n.pet - n.p) > 4) {
      n.pet = g;
      n.petV = 0;
    }
    float v = n.sp < .3f && L < .7f ? 0 : clampf(L * 2.6f, 0, std::max(1.6f, n.sp * 1.5f));
    n.petV = damp(n.petV, v, 6, dt);
    if (L > .02f) n.pet += d * (std::min(n.petV * dt, L) / L);
    if (L > .15f && n.petV > .1f) n.petYaw += wrapPi(toYaw(d) - n.petYaw) * (1 - expf(-6 * dt));
    vec3 nn;
    if ((tick + n.id) % 4 == 0) {
      W.collide(n.pet, .17f, .3f, .6f, nn);
      n.pet.y = damp(n.pet.y, W.ground(n.pet.x, n.pet.z, n.p.y + .5f).y, 14, dt * 4);
    }
    n.petPh += n.petV * dt * 7.6f / petSize(n.id);
    if (n.petV < .05f) n.petPh += dt * .4f;
  }

  // Returns true when the player ran into him.
  bool person(int i, float dt, bool bailed) {
    Npc &n = npc[i];
    if (n.lk < 0) {
      n.lk = gWardrobe.put(n.look);
      n.home = n.goal = n.p;
      n.face = n.yaw;
      n.gy = n.p.y;
      if (n.want == 0) n.mode = M_STAND;
    }
    n.sayT -= dt;
    n.stun -= dt;
    n.cool -= dt;
    n.eyeT -= dt;
    n.bite -= dt;
    n.limp -= dt;
    n.cheer = std::max(0.f, n.cheer - dt * .42f);
    n.clap = std::max(0.f, n.clap - dt * .3f);
    if (n.rag >= 0) {
      ragged(n, i, dt);
      return false;
    }
    if (n.mode == M_DOWN) {
      n.downT += dt;
      if (n.hp > 0 && n.downT > 14) {
        n.limp = 15;
        resume(n);
      }
      return false;
    }
    if (n.puppet) {
      n.sp = len(flat(n.v));
      stride(n, dt);
      return false;
    }
    const vec3 to = flat(n.p - me), at0 = n.p;
    const float d = len(to), dy = me.y - n.p.y;
    const bool near = d < 38, slot_ = (tick + i) % 4 == 0;
    bool hit_ = false;
    if (n.hypeT > 0 && (n.hypeT -= dt) <= 0) {
      if (n.fan || r.chance(.55f))
        n.cheer = std::max(n.cheer, n.hype);
      else
        n.clap = 1;
      if (r.chance(.4f)) speak(n, n.lines ? *n.lines : L_CHEER);
    }
    if (n.dread > 0 && (n.dread -= dt) <= 0 && up(n) && !upset(n)) {
      const Lines *l = n.lines;
      flee(i, n.from, n.fuss);
      if (r.chance(.5f)) speak(n, l ? *l : L_FLEE);
      if (r.chance(.3f)) shout(n, .35f);
    }
    if (slot_ && (tick + i) % 12 == 0 && d < 14 && hero.aim > .3f && up(n) && !upset(n) && hero.weapon >= WP_PISTOL && !hero.dead &&
        W.clear(n.p + vec3{0, 1.5f, 0}, me + vec3{0, 1.3f, 0})) {
      if (aimedAt(n) && n.guts > .24f && d < 11) {
        if (n.mode == M_SIT) unseat(n);
        part(i);
        if (!n.vendor) leave(n);
        n.mode = M_HANDS;
        n.t = 0;
        n.a = 0;
        n.hold = HD_NONE;
        n.kit &= ~KT_UMBRELLA;
        n.fuss = r.r(1.6f, 4);
        speak(n, L_AIMED, true);
      } else if (d < 11) {
        startle(n, me, .8f);
        n.dread = r.r(.1f, .7f);
        n.from = me;
        n.fuss = 9;
        n.lines = &L_GUN;
      }
    }

    // ---- what he is about: where to, how fast, and what his hands do
    float speed = 0, face = n.face, arm = 0, talk = 0;
    bool keep = false, turnTo = false, collide = true;
    const bool excited = n.cheer > .22f && d < 24;
    const Npc *m = n.mate >= 0 ? &npc[n.mate] : nullptr;
    n.t += dt;
    switch (n.mode) {
      case M_WALK: {
        if (n.link < 0) {
          n.link = net.find(n.p, 34);
          if (n.link < 0) {
            n.mode = M_STAND;
            n.home = n.goal = n.p;
            n.face = n.yaw;
            break;
          }
        }
        keep = true;
        arm = n.hold ? 1.f : 0.f;
        if (n.hold == HD_CALL && n.act == AC_CALL && n.t > 45) {
          n.hold = HD_NONE;
          n.act = AC_NONE;
        }
        if (n.hold == HD_EAT && n.t > 28) n.hold = HD_NONE;
        if (n.limp > 0 && n.hold == HD_NONE) n.hold = HD_LIMP;
        if (n.hold == HD_LIMP && n.limp <= 0) n.hold = HD_NONE;
        if (m && !n.lead) {
          n.link = m->link;
          n.next = m->next;
          keep = false;
          if (m->mode == M_WALK) {
            vec3 u = len(m->v) > .2f ? norm(m->v) : yawDir(m->yaw);
            n.goal = m->p + u * .9f + side(u) * n.lat;
            float a = dot(m->p - n.p, u);
            speed = clampf(m->sp + a * 1.3f, 0, 2);
            if (m->sp < .1f && len(m->p - n.p) < 1.3f) speed = 0;
            turnTo = speed < .05f;
            face = m->yaw;
          } else {
            n.goal = m->goal + yawDir(m->face) * .85f;
            speed = std::min(n.want, len(flat(n.goal - n.p)) * 2);
            turnTo = true;
            face = m->act == AC_CHAT ? m->face + PI : m->face;
            if (speed < .25f) speed = 0;
          }
          if (len(m->p - n.p) > 9) part(i);
          break;
        }
        bool go = n.slow > 0 || slot_ ? follow(n, 2.6f, false) : true;
        const auto &l = at(n.link);
        speed = n.want * (n.limp > 0 ? .56f : 1.f);
        if (l.kind == WalkNet::CROSS) {
          bool late = l.nd < 0 || !gMap.walk(l.nd, l.ph, gTime, 2.5f);
          speed = std::max(speed, late ? 2.05f : 1.35f);
          if (n.limp > 0) speed = 1;
        }
        if (!go) {
          float D = len(flat(n.goal - n.p));
          speed = D < .35f ? 0 : std::min(speed, D * 1.8f);
          turnTo = speed == 0;
          face = toYaw(at(n.next).d);
          if (speed == 0) n.slow = 0;
        }
        if (excited && l.kind != WalkNet::CROSS) {
          speed = 0;
          turnTo = true;
          face = toYaw(-to);
        } else if (l.kind != WalkNet::CROSS && go && (n.stopT -= dt) < 0)
          pause(i);
        break;
      }
      case M_GO: {
        float D = len(flat(n.goal - n.p));
        speed = std::min(n.want, D * 2.4f + .1f);
        if (D < .10f || (n.t > 5 && D < .4f)) {
          n.t = 0;
          n.p.x = D < .1f ? n.goal.x : n.p.x;
          n.p.z = D < .1f ? n.goal.z : n.p.z;
          if (n.site >= 0 && n.site < (int)sites.size() &&
              (sites[n.site].kind == ST_SEAT || sites[n.site].kind == ST_BUSSEAT || sites[n.site].kind == ST_LEDGE))
            sit(n, sites[n.site]);
          else
            n.mode = M_ACT;
        } else if (n.t > 9)
          resume(n);
        break;
      }
      case M_ACT:
      case M_STAND: {
        const bool stand = n.mode == M_STAND;
        vec3 h = stand ? n.home : n.goal;
        float D = len(flat(h - n.p));
        if (D > (stand ? .14f : .35f) && n.stun <= 0 && n.cool < .3f && n.want > 0) {
          n.goal = h;
          speed = std::min(1.3f, D * 1.9f);
        }
        turnTo = speed < .3f;
        arm = 1;
        if (n.fan && d < 26 && hero.veh < 0 && (spd > 1 || d < 7)) face = toYaw(-to);
        if (excited) {
          face = toYaw(-to);
          arm = 0;
        }
        switch (n.act) {
          case AC_TEXT:
            n.hold = HD_TEXT;
            break;
          case AC_CALL:
            n.hold = HD_CALL;
            break;
          case AC_BOOTH:
            n.hold = HD_BOOTH;
            break;
          case AC_SMOKE:
            n.hold = HD_SMOKE;
            if (near && (tick + i * 5) % 300 == 0)
              fx.add(n.p + vec3{0, 1.55f, 0} + yawDir(n.yaw) * .2f, yawDir(n.yaw) * .35f + vec3{0, .25f, 0}, 1.6f, .03f, .16f, {.8f, .8f, .8f}, .22f,
                     Fx::VAPOUR, -.1f);
            break;
          case AC_PAPER:
            n.hold = HD_PAPER;
            break;
          case AC_PHOTO:
            n.hold = HD_CAMERA;
            break;
          case AC_MAP:
            n.hold = HD_MAP;
            break;
          case AC_HAIL:
            n.hold = HD_HAIL;
            arm = sinf(gTime * .8f + i) > -.45f ? 1.f : 0.f;
            break;
          case AC_BUY:
            n.hold = n.t > n.fuss * .55f ? HD_EAT : HD_NONE;
            if (n.t < n.fuss * .5f) talk = 1;
            break;
          case AC_VEND:
            n.hold = HD_TONGS;
            if (d < 3 && hero.veh < 0) look(n, me, .3f);
            break;
          case AC_NOD:
            n.hold = HD_NOD;
            break;
          case AC_DANCE:
            n.hold = HD_DANCE;
            break;
          case AC_COPS:
            n.hold = HD_CALL;
            talk = .5f;
            if (n.t > n.fuss) {
              calls.push_back({n.from, gTime});
              if (calls.size() > 8) calls.erase(calls.begin());
            }
            break;
          case AC_CHAT:
            talk = 1;
            break;
          case AC_WATCH:
            if (n.fan || hero.mode == PM_BOARD) {
              n.hold = n.guts > .5f ? HD_FOLD : HD_NONE;
              if (d < 30) look(n, me + vec3{0, 1, 0}, .3f);
            }
            break;
          case AC_BUS:
            if (n.link >= 0) look(n, n.p + yawDir(n.face - .9f) * 9, .2f);
            break;
          default:
            break;
        }
        if (!stand && n.t > n.fuss && !excited) {
          int eat = n.act == AC_BUY ? HD_EAT : HD_NONE;
          if (m) {
            npc[n.mate].stopT = 30;
            npc[n.mate].mode = M_WALK;
          }
          resume(n);
          n.hold = eat;
          if (n.site >= 0) leave(n);
        }
        break;
      }
      case M_SIT: {
        const bool leaving = n.t > n.fuss && !n.vendor && n.fuss > 0;
        n.a = clampf(n.a + (leaving ? -dt : dt) * 1.5f, 0, 1);
        collide = false;
        turnTo = true;
        arm = n.act == AC_PAPER && n.a > .95f ? 1.f : 0.f;
        if (n.act == AC_PAPER) n.hold = HD_PAPER;
        if (n.site < 0 && !leaving) n.fuss = .01f;
        if ((tick + i) % 90 == 0) {
          n.pal = -1;
          for (int k = 0; k < NPC_N; k++)
            if (k != i && npc[k].on && npc[k].mode == M_SIT && len(npc[k].p - n.p) < 1.5f) n.pal = k;
        }
        if (n.pal >= 0 && npc[n.pal].mode != M_SIT) n.pal = -1;
        if (n.act == AC_BUY) n.hold = HD_EAT, arm = n.a > .95f ? 1.f : 0.f;
        if (leaving && n.a <= 0) {
          unseat(n);
          resume(n);
        }
        break;
      }
      case M_FLEE: {
        if (n.link >= 0) {
          follow(n, 3.2f, true);
          speed = n.limp > 0 ? 1.4f : n.kit & KT_PRAM ? 3 : lerp(3.6f, 5.3f, fmodf(n.id * .377f, 1.f)) * lerp(1.f, .72f, smooth(6, 14, n.t));
          keep = n.t > 1.2f;
        } else {
          n.goal = n.p + norm(flat(n.p - n.from)) * 5;
          speed = 4;
        }
        if (n.t > n.fuss && len(n.p - n.from) > 13) {
          n.v = n.v * .6f;
          resume(n);
          n.react = .5f;
        } else if (n.t > n.fuss + 6)
          resume(n);
        break;
      }
      case M_COWER:
        n.a = clampf(n.a + (n.t > n.fuss ? -dt * 2 : dt * 4), 0, 1);
        if (n.t > n.fuss && n.a <= 0) {
          vec3 f = n.from;
          resume(n);
          if (len(f - n.p) < 15) n.guts = std::max(n.guts, .26f), flee(i, f, 6);
        }
        break;  // now he runs: whoever only ducks again never gets up
      case M_HANDS: {
        turnTo = true;
        face = toYaw(-to);
        look(n, me + vec3{0, 1.4f, 0}, .3f);
        bool still = aimedAt(n) && !hero.dead;
        if (still) n.fuss = std::max(n.fuss, n.t + .7f);
        if (n.t > n.fuss) flee(i, me, 10);
        break;
      }
      case M_GAWK: {
        float D = len(flat(n.goal - n.p));
        speed = D > .15f && n.t < 9 ? std::min(n.want * 1.35f, D * 2) : 0;
        turnTo = speed < .3f;
        face = toYaw(n.eye - n.p);
        if (turnTo) {
          arm = 1;
          n.hold = n.act == AC_PHOTO                       ? HD_CAMERA
                   : n.act == AC_COPS                      ? HD_CALL
                   : n.id % 5 == 0 && fmodf(n.t, 6) < 2.5f ? HD_POINT
                   : n.id % 3 == 0                         ? HD_FOLD
                                                           : HD_NONE;
          if (r.chance(.05f * dt)) speak(n, *n.lines);
          talk = n.id % 4 == 1 ? .8f : 0;
        }
        n.eyeT = .3f;
        if (n.t > n.fuss) resume(n);
        break;
      }
      case M_DIVE:
        n.a += dt;
        n.sp = 0;
        speed = 0;
        n.v = n.dir * (4.4f * smooth(.02f, .12f, n.a) * smooth(.75f, .42f, n.a));
        if (n.a > .78f) {
          n.v = {0, 0, 0};
          n.a = 0;
          n.stun = .25f;
          vec3 f = n.from;
          if (n.guts > .55f) {
            resume(n);
            n.stopT = 20;
            look(n, f, 3);
            n.react = .4f;
          } else {
            n.mode = M_WALK;
            flee(i, f, 6);
          }
        }
        break;
      case M_CHASE: {
        const Vehicle &c = cars.v[std::max(0, n.car)];
        bool mine = c.on && hero.veh == n.car;
        vec3 g = c.p - c.right() * (c.s().half.z + .45f) * sgn(-dot(n.p - c.p, c.right()));
        n.goal = g;
        float D = len(flat(g - n.p));
        speed = D < .3f ? 0 : 5.4f;
        look(n, c.p + vec3{0, 1, 0}, .3f);
        if (fmodf(n.t, 2.6f) < dt) {
          speak(n, robbed(n.car));
          shout(n, .35f);
        }
        if (mine && D < .75f && len(c.v) < 2.2f && hero.mode == PM_CAR && n.t > .6f) {
          gEvents.push(EV_JACK, n.p, 0, n.car, DR_CIVIL);
          speak(n, L_YANK, true);
          shout(n, .5f);
          n.car = -1;
          n.mode = M_FIGHT;
          n.t = 0;
          n.a = 9;
          n.fuss = 14;
          n.cool = 1.2f;
          break;
        }
        if (n.t > n.fuss || !mine || D > 60) {
          n.car = -1;
          resume(n);
          if (n.mode == M_WALK) {
            n.mode = M_ACT;
            n.act = AC_COPS;
            n.goal = n.p;
            n.face = toYaw(c.p - n.p);
            n.from = c.p;
            n.t = 0;
            n.fuss = 7;
          }
        }
        break;
      }
      case M_FIGHT: {  // his turn: circle in, and swing when there is somebody to hit
        static const float LEN[] = {.42f, .5f, .6f, .7f}, AT[] = {.10f, .15f, .21f, .24f};
        bool on = hero.mode == PM_FOOT || hero.mode == PM_BOARD;
        n.goal = me;
        look(n, me + vec3{0, 1.5f, 0}, .3f);
        int k = (int)n.b;
        turnTo = true;
        face = toYaw(-to);
        if (n.a < 9) {
          float a0 = n.a;
          n.a += dt;
          if (a0 < AT[k] && n.a >= AT[k] && on && d < 1.25f && fabsf(dy) < 1) {
            float f = k == 3 ? 4.2f : k == 2 ? 3 : 1.4f;
            gEvents.push(EV_PUNCH, me + vec3{0, 1.35f, 0} + norm(to) * .15f, f, PED_HERO, DR_CIVIL);
            noiseAt(SX_PUNCH, me, .6f, r.r(.9f, 1.1f));
          }
          if (n.a > LEN[k] + .1f) {
            n.a = 9;
            n.cool = r.r(.25f, .9f);
          }
        } else if (d > .98f)
          speed = d > 2 ? 4.6f : 1.5f;
        else if (n.cool <= 0 && on && n.stun <= 0) {
          n.a = 0;
          n.b = (float)(r.chance(.12f) ? 3 : r.i(3));
        }
        if (n.t > n.fuss || d > 24 || hero.dead || (hero.veh >= 0 && d > 3)) {
          speak(n, L_ANGRY);
          resume(n);
        }
        break;
      }
      default:
        break;
    }

    // ---- the player close by: a near miss gets a sidestep, contact a stumble
    const vec3 sd = spd > .1f ? flat(mv) / spd : vec3{1, 0, 0};
    const bool level = fabsf(dy) < 1.35f && hero.veh < 0 && hero.mode != PM_RAGDOLL && !hero.dead, fast = hero.mode == PM_BOARD || spd > 4;
    if (n.mode == M_SIT && hero.mode == PM_BOARD && spd > 2.4f && d < 13 && n.site >= 0 && (sites[n.site].kind == ST_LEDGE || sites[n.site].kind == ST_SEAT)) {
      float ah = dot(to, sd);
      if (ah > 0 && ah < spd * 1.25f + 1 && len(to - sd * ah) < 1.1f) {
        n.slide = yawDir(n.yaw) * 3.6f;
        unseat(n);
        resume(n);
        n.cool = 1.7f;
        look(n, me, 3);
        speak(n, L_NEAR);
        shout(n, .2f);
      }
    }  // hops off the ledge before the board arrives
    if (!bailed && level && fast && n.stun <= 0 && n.mode != M_SIT && n.mode != M_DIVE && n.mode != M_FIGHT && spd > 2.4f && d < 9) {
      float ah = dot(to, sd);
      vec3 off = to - sd * ah;
      float w = len(off);
      if (n.cool > 0 && ah > -.3f && ah < 6) n.cool = std::max(n.cool, .7f);
      if (ah > 0 && ah < spd * .80f + .4f && w < .85f && (n.cool < .55f || (w < .6f && len(n.slide) < 1))) {
        vec3 away = w > .06f ? off / w : side(sd) * (i & 1 ? 1.f : -1.f);
        auto free = [&](vec3 u) { return !blocked(n.p + u * .55f, .22f) && !blocked(n.p + u, .22f); };
        if (!free(away)) {
          if (free(-away))
            away = -away;
          else
            away = sd;
        }
        float need = std::max(.35f, 1.f - w * (dot(away, off) > 0 ? 1.f : -1.f));
        n.slide = away * (need * 5.2f);
        n.cool = 1.5f;
        look(n, me, 2.5f);
        if (n.mode == M_GO || n.mode == M_ACT) resume(n);
        if (r.chance(.65f)) {
          speak(n, L_NEAR);
          shout(n, .22f);
        }
      }
    }
    if (!bailed && level && n.stun <= 0 && d < .47f && spd > (hero.mode == PM_BOARD ? 1.1f : 3.4f) && n.mode != M_FIGHT && dy > -1.2f &&
        (n.mode != M_SIT || hero.mode == PM_BOARD)) {
      hit_ = true;
      n.stun = 1.4f;
      n.cool = 2.2f;
      look(n, me, 3);
      if (n.mode != M_SIT) n.slide = norm(sd + norm(to + sd * .01f) * .7f) * std::min(4.8f, 2.6f + spd * .28f);
      if (n.mode == M_GO || n.mode == M_ACT) resume(n);
      speak(n, L_BUMP, true);
      shout(n, .34f);
    }

    // ---- move
    if (n.stun > 0 || (n.cool > .6f && n.mode != M_FIGHT && n.mode != M_FLEE && n.mode != M_CHASE)) speed = 0;
    if (n.mode != M_DIVE) {
      if (speed > .05f && (n.think -= dt) <= 0) {
        n.think = (near ? .10f : .22f) + .04f * (i & 3) * .5f;
        steer(n, i, speed, keep);
      }
      vec3 want = n.dir * (speed * (speed > 0 && n.next >= 0 && n.slow == 0 && n.mode == M_WALK ? 0.f : n.slow));
      if (speed <= .05f) want = {0, 0, 0};
      n.v = damp(n.v, want, n.stun > 0 ? 5 : n.mode == M_FLEE ? 4 : 6.5f, dt);
    }
    n.slide = damp(n.slide, {0, 0, 0}, 5.2f, dt);
    if (n.mode != M_SIT) {
      n.p += (n.v + n.slide) * dt;
      const bool moves = dot(n.v, n.v) + dot(n.slide, n.slide) > .01f;
      if (moves && collide && (near || slot_)) {
        vec3 nn;
        W.collide(n.p, .23f, .34f, 1.7f, nn);
      }
      if (slot_ && moves) {
        for (auto &c : cars.v)
          if (carNear(c, n.p, .5f))
            for (float h : {.5f, 1.1f}) {
              vec3 nn;
              float dp = carBall(c, n.p + vec3{0, h, 0}, .26f, nn);
              if (dp > 0) n.p += norm(flat(nn)) * std::min(dp, .12f);
            }
      }
      if (near || slot_) n.gy = W.ground(n.p.x, n.p.z, n.p.y + .45f).y;
      n.p.y = n.p.y < n.gy ? damp(n.p.y, n.gy, 16, dt) : std::max(n.gy, n.p.y - std::max(.4f, (n.p.y - n.gy) * 9) * dt);
    }
    float sp = len(flat(n.p - at0 - n.slide * dt)) / dt;
    n.sp = n.mode == M_SIT || n.mode == M_DIVE ? 0 : damp(n.sp, sp > 12 ? 0 : sp, 14, dt);
    if (n.sp < .04f) n.sp = 0;
    stride(n, dt);
    if (n.kit & KT_DOG) heel(n, dt);
    if (speed > .5f && n.mode != M_FIGHT) {
      n.stuck += dt;
      if (n.stuck > 2.2f) {
        if (len(flat(n.p - n.was)) < .45f) unstick(n, i);
        n.stuck = 0;
        n.was = n.p;
      }
    } else {
      n.stuck = 0;
      n.was = n.p;
    }
    const vec3 mvd = n.v;
    if (n.mode != M_SIT && n.mode != M_DIVE) {
      if (dot(flat(mvd), flat(mvd)) > .06f && !turnTo)
        face = toYaw(mvd);
      else if (n.cool > .1f && n.mode != M_FLEE)
        face = toYaw(-to);
      else if (!turnTo)
        face = n.yaw;
      float cap = n.mode == M_FLEE || n.mode == M_FIGHT ? 9.f : 4.5f;
      n.yaw = wrapPi(n.yaw + clampf(wrapPi(face - n.yaw) * (1 - expf(-(cap + 2.5f) * dt)), -cap * dt, cap * dt));
    }

    // ---- the finer points of his pose
    if (n.mode == M_SIT && n.pal >= 0 && n.act != AC_PAPER) m = &npc[n.pal];
    const int other = m ? (int)(m - npc) : -1;
    const bool pals = m && len(m->p - n.p) < 2 && n.cool <= 0 && n.cheer < .05f && n.mode != M_FLEE;
    if (pals) {
      bool first = std::min(i, other) == i;
      talk = (sinf(gTime * .55f + std::min(i, other) * 1.7f) > 0) == first ? 1.f : 0.f;
    }
    float tr = n.stun > 0 ? .9f * smooth(.1f, 1.f, n.stun) : n.cool > .75f && n.cool < 1.6f ? .8f : 0;
    n.react = damp(n.react, tr, tr > n.react ? 12 : 2.2f, dt);
    n.talk = damp(n.talk, talk, 4, dt);
    if (n.cool > 0 || n.cheer > .1f) arm = 0;
    n.phone = damp(n.phone, n.hold ? arm : 0, 5, dt);
    float gz = 0;
    vec3 look_ = n.eye;
    bool eye = n.eyeT > 0;
    if (!eye && d < (n.fan ? 26.f : 7.f) && fabsf(dy) < 6 && ((hero.mode == PM_BOARD && spd > 2) || n.fan || bailed || n.cool > 0)) {
      eye = true;
      look_ = me;
    }
    if (!eye && pals) {
      eye = true;
      look_ = m->p;
    }
    if (eye)
      gz = wrapPi(toYaw(look_ - n.p) - n.yaw);
    else if (n.mode == M_WALK && !n.jog)
      gz = .35f * sinf(gTime * .31f + n.id) * smooth(.4f, .9f, sinf(gTime * .17f + n.id * 2.3f));
    if (fabsf(gz) > 2.0f || (n.phone > .5f && n.hold != HD_CALL && n.hold != HD_SMOKE && n.hold != HD_FOLD && n.hold != HD_POINT && n.hold != HD_TONGS)) gz = 0;
    n.gaze = damp(n.gaze, clampf(gz, -1.15f, 1.15f), 5, dt);
    return hit_;
  }
  // No progress for a while: turn round, or give up on what he was heading for.
  void unstick(Npc &n, int i) {
    if (n.mode == M_WALK && n.link >= 0 && (n.lead || n.mate < 0)) {
      n.lat = -n.lat;
      n.think = 0;
      if (++n.b >= 2) {
        n.b = 0;
        n.link = at(n.link).rev;
        n.next = -1;
        n.dir = at(n.link).d;
      }
    } else if (n.mode == M_WALK)
      part(i);
    else if (n.mode == M_FLEE) {
      if (n.link >= 0) {
        n.link = at(n.link).rev;
        n.next = -1;
      }
      if (n.guts < .5f) {
        n.mode = M_COWER;
        n.t = n.a = 0;
        n.fuss = 4;
      }
    } else if (n.mode == M_STAND)
      n.home = n.p;
    else if (n.mode == M_GAWK)
      n.goal = n.p;
    else if (n.mode != M_FIGHT)
      resume(n);
  }
  // ---- pigeons ----
  static bool openGround(vec3 p) {
    return !solidNear(p, .4f, [&](const Solid &s) {
      float u, v;
      return !(s.thin && s.yb > p.y + 40) && s.local(p.x, p.z, u, v, .16f) && s.y0 < p.y + .3f && s.top(clampf(u, -s.hx, s.hx)) > p.y + .05f;
    });
  }
  vec3 roost(vec3 c) {
    for (int k = 0; k < 14; k++) {
      vec3 p = c + vec3{r.r(-2.8f, 2.8f), 0, r.r(-1.8f, 1.8f)};
      Ground g = W.ground(p.x, p.z, c.y + .6f);
      p.y = g.y;
      if (fabsf(p.y - c.y) < .8f && g.n.y > .97f && openGround(p)) return p;
    }
    return c;
  }
  // Finds two or three spots with room for a flock: the plaza first, then lawns, piers and quiet stretches of pavement.
  void nest() {
    vec3 h[3];
    int n = 0;
    if (len(me - vec3{-14, 0, 24}) < 60) {
      h[n++] = {-24, CURB, 24.2f};
      h[n++] = {-3, CURB, 31};
      h[n++] = {-14, CURB, 24.6f};
    }
    for (int k = 0; k < 60 && n < 3; k++) {
      vec3 p = me + yawDir(r.r(0, TAU)) * r.r(9, 48);
      int l = net.find(p, 14);
      if (l < 0) continue;
      const auto &q = at(l);
      bool green = q.kind == WalkNet::PATH || q.kind == WalkNet::PIER || q.kind == WalkNet::PLAZA;
      if (q.kind == WalkNet::CROSS || q.kind == WalkNet::DRIVE || q.kind == WalkNet::DECK || (!green && k < 30)) continue;
      p.y = q.p.y;
      if (!green) p = q.p + q.d * clampf(dot(p - q.p, q.d), 0, q.len) + side(q.d) * r.r(q.lo, q.hi);
      Ground g = W.ground(p.x, p.z, p.y + 1);
      if (fabsf(g.y - p.y) > 1.2f || g.y < waterY(p.x, p.z) + .1f) continue;
      p.y = g.y;
      if (!openGround(p) || carAt(p, 1.5f) >= 0) continue;
      bool far = true;
      for (int i = 0; i < n; i++) far &= len(h[i] - p) > 9;
      if (far) h[n++] = p;
    }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st > 0 && len(b.p - me) < 60) continue;
      if (!n || gEnv.night() > .7f || gEnv.rain > .6f) {
        b.st = -1;
        continue;
      }
      vec3 c = h[i < 10 ? 0 : i < 15 ? std::min(1, n - 1) : n - 1];
      if (b.st == 0 && len(b.p - me) < 30 && len(b.home - c) < 60) continue;
      b = Bird();
      b.home = b.p = b.tgt = roost(c);
      b.yaw = r.r(0, 6);
      b.t = r.r(0, 5);
    }
    nestAt = me;
  }
  void flock(float dt) {
    if (tick % 120 == 0 && (len(me - nestAt) > 34 || bird[0].st < 0)) nest();
    bool scared = false;
    vec3 rise;
    vec3 loud;
    float boom = 0;
    for (const Event &e : gEvents.last)
      if (e.type == EV_SHOT || e.type == EV_EXPLODE || (e.type == EV_CRASH && e.mag > 4)) {
        loud = e.p;
        boom = 40;
      }
    for (int i = 0; i < BIRD_N; i++) {
      Bird &b = bird[i];
      if (b.st < 0) continue;
      b.t -= dt;
      const float ds = len(b.p - me);
      if (b.scare > 0) b.scare -= dt;
      if (b.st == 0) {  // on the ground: potter about, peck, look up
        b.pt += dt;
        float pk = 0;
        if (b.t < 0) {
          b.t = r.r(.7f, 2.6f);
          b.pt = 0;
          float c = r.f();
          b.v = {0, 0, 0};
          if (c < .45f)
            b.peck = std::max(b.peck, .01f);
          else if (c < .85f) {
            b.peck = 0;
            for (int k = 0; k < 6; k++) {
              vec3 h = b.home - b.p;
              float a = len(flat(h)) > 2.2f && k < 4 ? toYaw(h) + r.r(-.5f, .5f) : b.yaw + r.r(-1.3f, 1.3f) * (1 + k * .3f);
              vec3 u = yawDir(a);
              float L = r.r(.3f, .8f);
              if (openGround(b.p + u * (L * .5f)) && openGround(b.p + u * (L + .15f)) &&
                  fabsf(W.ground(b.p.x + u.x * L, b.p.z + u.z * L, b.p.y + .3f).y - b.p.y) < .2f) {
                b.v = u * .34f;
                b.t = L / .34f;
                break;
              }
            }
          } else
            b.peck = 0;
        }
        bool eat = b.peck > 0;
        if (eat) pk = std::max(0.f, sinf(b.pt * 13)) * (sinf(b.pt * 3.1f + i) > -.35f ? 1.f : 0.f);
        b.peck = eat ? std::max(.01f, damp(b.peck, pk, 30, dt)) : damp(b.peck, 0, 20, dt);
        if (len(b.v) > .05f) b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-9 * dt));
        if ((tick + i) % 6 == 0) {
          for (auto &n : folk())
            if (n.on && n.sp > .3f) {
              vec3 a = flat(b.p - n.p);
              float L = len(a), m = n.kit & KT_DOG ? 1.7f : n.sp > 2 ? 1.5f : .95f;
              if (L < m && L > .01f && fabsf(n.p.y - b.p.y) < .5f) {
                if ((L < .45f || n.sp > 2 || n.kit & KT_DOG) && b.scare <= 0)
                  b.scare = .05f;
                else {
                  vec3 u = a / L;
                  if (openGround(b.p + u * .3f)) {
                    b.v = u * .75f;
                    b.t = std::max(b.t, .3f);
                    b.peck = 0;
                  }
                }
              }
            }
          for (auto &c : cars.v)
            if (c.on && fabsf(c.p.x - b.p.x) < 12 && fabsf(c.p.z - b.p.z) < 12 && len(c.v) > 1.5f && len(c.p - b.p) < 3.2f + len(c.v) * .45f && b.scare <= 0)
              b.scare = r.r(.01f, .2f);
        }
        b.p += b.v * dt;
        if ((tick + i) % 4 == 0) b.home.y = W.ground(b.p.x, b.p.z, b.p.y + .3f).y;
        b.p.y = damp(b.p.y, b.home.y, 12, dt);
        b.fly = damp(b.fly, 0, 9, dt);
        b.flap += len(b.v) * 42 * dt;
        if (ds < 1.6f + spd * .28f && spd > 1.2f && fabsf(b.p.y - me.y) < 2.5f && b.scare <= 0) b.scare = .01f + r.r(0, .10f) * ds;
        if (len(b.p - loud) < boom && b.scare <= 0) b.scare = r.r(.02f, .3f);
        if (b.scare > 0 && b.scare - dt <= 0) {
          b.scare = -1;
          vec3 aw = norm(flat(b.p - me) + flat(r.dir()) * 1.2f);
          b.v = {aw.x * 3.2f, r.r(3.6f, 5.2f), aw.z * 3.2f};
          b.st = 1;
          b.t = r.r(4.5f, 8.5f);
          b.tgt = roost(b.home);
          b.peck = 0;
          if (ds < 40) scared = true, rise = b.p;
          for (auto &o : bird)
            if (o.st == 0 && o.scare <= 0 && len(o.p - b.p) < 1.6f) o.scare = r.r(.06f, .35f);
        }
      } else {  // in the air: wheel around together, then glide back down
        bool down = b.t < 0;
        if (down && b.t > -.1f && len(b.tgt - me) < 5 && spd > 1) b.t = 1.5f;
        float a = gTime * .55f + (i % 7) * .16f + b.home.x, rad = 9 + (i % 5) * .8f;
        vec3 tgt = down ? b.tgt + vec3{0, std::max(0.f, len(flat(b.tgt - b.p)) * .55f - .4f), 0}
                        : b.home + vec3{cosf(a) * rad, 8.5f + (i % 4) * .7f, sinf(a) * rad * .7f},
             to = tgt - b.p;
        float L = len(to), vm = down ? std::min(6.5f, L * 1.7f + .5f) : 7.f;
        b.v = damp(b.v, norm(to) * vm, down ? 3.2f : 1.5f, dt);
        if ((tick + i) % 5 == 0) {
          float top = W.ground(b.p.x + b.v.x * .2f, b.p.z + b.v.z * .2f, b.p.y + 6).y;
          b.top = b.p.y < top + .25f && len(flat(b.tgt - b.p)) > .3f ? 26.f : 0;
          b.low = W.ground(b.p.x, b.p.z, b.p.y + .2f).y;
        }
        b.v.y += b.top * dt;
        b.p += b.v * dt;
        b.yaw += wrapPi(toYaw(b.v) - b.yaw) * (1 - expf(-8 * dt));
        bool glide = !down && b.v.y < .4f && sinf(gTime * .9f + i) > .2f;
        b.flap += dt * (glide ? 6 : 36);
        b.fly = damp(b.fly, 1, 14, dt);
        b.p.y = std::max(b.p.y, b.low);
        if (down && len(b.p - b.tgt) < .12f) {
          b.st = 0;
          b.home.y = b.p.y;
          b.v = {0, 0, 0};
          b.t = r.r(.4f, 1.4f);
          b.peck = 0;
          b.scare = -1;
        }
      }
    }
    if (scared) {
      const float p = r.r(.92f, 1.1f);
      if (fabsf(gTime - wingT) > .35f) {
        wingT = gTime;
        noiseAt(SX_FLUTTER, rise, .55f, p);
      }
    }  // they go up one after another, but it is one rush of wings
  }
  // ---- the crowd beyond ----
  // Past a few dozen metres people are only figures: they follow the pavement and the lights and nothing else. One who comes close becomes somebody, and
  // somebody who wanders off becomes a figure again.
  enum FarBits { FG_JOG = 16, FG_STILL = 32, FG_TOUR = 64, FG_RUN = 128 };
  struct Fig {
    int link = -1, next = -1, look = 0, id = 0, kit = 0, mate = -1;
    float s = 0, lat = 0, want = 1.3f, v = 0, wait = 0, to = 0;
  };  // mate: the figure he walks behind. to: where he would rather walk, to pass a lamp post
  Fig fig[FAR_N];
  int figs = 0;
  float rIn = 60, rOut = 130, wantIn = 30, wantFar = 100;  // rIn: people live within, rOut: figures within
  vec3 spot(const WalkNet::Link &l, float s, float lat) const { return l.p + l.d * s + side(l.d) * lat; }
  static float figPhase(int kit, float s, float scale) { return kit & (FG_JOG | FG_RUN) ? s * TAU / strideOf(kit & FG_RUN ? 4.5f : 3.1f) : s * 4.75f / scale; }
  int blank() const {
    for (int i = 0; i < FAR_N; i++)
      if (fig[i].link < 0) return i;
    return -1;
  }
  void lose(int i) {
    for (Fig &o : fig)
      if (o.mate == i) o.mate = -1;
    fig[i].link = -1;
  }

  void newcomer(bool now) {
    int i = blank();
    float s, lat;
    vec3 p;
    if (i < 0) return;
    int id = somewhere(now ? rIn : spd > 6 ? rIn + 25 : rIn, rOut, s, lat, p);
    if (id < 0 || (!now && len(p - me) < rOut - 9 && (seen(p) || (spd > 8 && len(p - me) < 80)))) return;
    Npc n;
    n.link = id;
    n.p = p;
    n.dir = at(id).d;
    n.yaw = toYaw(n.dir);
    n.lat = lat;
    cast(n);
    Fig &f = fig[i];
    f = Fig();
    f.link = id;
    f.s = s;
    f.lat = f.to = n.lat;
    f.want = n.jog ? 3.1f : n.want;
    f.look = n.lk;
    f.kit = n.kit | (n.jog ? FG_JOG : 0) | (n.tourist ? FG_TOUR : 0);
    f.id = ++ids & 0x7fff;
    figs++;
    if (n.jog || n.kit || n.tourist || !r.chance(.24f)) return;
    int m = blank();
    if (m < 0) return;
    Look k = randomLook(r);
    if (k.bag > 1) k.bag = 0;
    k.hold = 0;
    f.want = std::min(f.want, 1.25f);
    Fig &o = fig[m];
    o = f;
    o.look = gWardrobe.put(k);
    o.id = ++ids & 0x7fff;
    o.mate = i;
    o.lat = o.to = f.lat + (f.lat > 0 ? -.68f : .68f);
    if (gEnv.rain > .3f) o.kit |= KT_UMBRELLA;
    figs++;
  }
  // A figure is close enough to be looked at: gives him a body. The two of a pair come together.
  bool promote(int i) {
    Fig &f = fig[i];
    if (f.mate >= 0 && fig[f.mate].link >= 0) return promote(f.mate);
    int m = -1;
    for (int k = 0; k < FAR_N; k++)
      if (fig[k].link >= 0 && fig[k].mate == i) m = k;
    int a[2] = {i, m}, who[2] = {-1, -1};
    for (int k = 0; k < 2; k++) {
      if (a[k] < 0) continue;
      Fig &g = fig[a[k]];
      int q = slot();
      if (q < 0) break;
      const auto &l = at(g.link);
      vec3 p = spot(l, g.s, g.lat);
      if (!stand(p)) {
        p = spot(l, g.s, 0);
        if (!stand(p)) break;
      }
      if (carAt(p, .3f) >= 0 || crowded(p, .45f)) break;
      Npc &n = npc[q];
      n = Npc();
      n.on = true;
      n.id = g.id;
      n.lk = g.look;
      n.look = gWardrobe[g.look];
      n.link = g.link;
      n.lat = g.lat;
      n.p = p;
      n.gy = p.y;
      n.dir = l.d;
      n.yaw = n.face = toYaw(l.d);
      n.want = g.want;
      n.v = l.d * g.v;
      n.sp = g.v;
      n.phase = figPhase(g.kit, g.s, n.look.scale);
      n.kit = g.kit & 15;
      n.jog = g.kit & FG_JOG;
      n.tourist = g.kit & FG_TOUR;
      n.guts = r.f();
      n.jay = r.chance(.42f);
      n.stopT = r.r(2, 30);
      if (n.kit & KT_DOG) {
        n.pet = p + l.d * .8f;
        n.petYaw = n.yaw;
      }
      if (g.kit & FG_RUN) {
        n.dread = .05f;
        n.from = p - l.d * 9;
        n.fuss = 5;
      }
      who[k] = q;
    }
    if (who[0] < 0) return false;
    if (who[1] >= 0) pair(who[0], who[1], fig[m].lat - f.lat);
    if (who[1] >= 0) fig[m].link = -1, figs--;
    lose(i);
    figs--;
    return true;
  }
  // And back again. Only somebody who is simply walking along.
  bool demote(int i) {
    Npc &n = npc[i];
    if (n.mode != M_WALK || n.link < 0 || n.rag >= 0 || n.dread > 0 || n.stun > 0 || n.limp > 0 || n.puppet || n.vendor || n.post >= 0 || n.car >= 0 ||
        n.want == 0 || n.hp < .7f || n.cheer > .1f)
      return false;
    if (n.mate >= 0 && !n.lead) return demote(n.mate);
    int m = n.mate, a = blank();
    if (a < 0) return false;
    if (m >= 0 && (npc[m].mode != M_WALK || npc[m].rag >= 0)) return false;
    auto put = [&](int k, const Npc &q) {
      Fig &f = fig[k];
      const auto &l = at(n.link);
      f = Fig();
      f.link = n.link;
      f.s = clampf(dot(q.p - l.p, l.d), 0, l.len);
      f.lat = clampf(dot(q.p - l.p, side(l.d)), l.lo - 1, l.hi + 1);
      f.want = q.want;
      f.to = f.lat;
      f.v = q.sp;
      f.look = q.lk;
      f.id = q.id;
      f.kit = q.kit | (q.jog ? FG_JOG : 0) | (q.tourist ? FG_TOUR : 0);
      figs++;
    };
    put(a, n);
    if (m >= 0) {
      int b = blank();
      if (b >= 0) {
        put(b, npc[m]);
        fig[b].mate = a;
      }
      drop(m);
    }
    drop(i);
    return true;
  }
  void figures(float dt) {
    const float rain = gEnv.rain;
    for (int i = (int)(tick & 1); i < FAR_N; i += 2) {
      Fig &f = fig[i];
      if (f.link < 0) continue;
      const auto *l = &at(f.link);
      const float h = dt * 2;
      if (f.mate >= 0) {
        const Fig &o = fig[f.mate];
        if (o.link < 0)
          f.mate = -1;
        else {
          f.link = o.link;
          f.s = o.s;
          f.v = o.v;
          f.kit = (f.kit & ~(FG_STILL | FG_RUN)) | (o.kit & (FG_STILL | FG_RUN));
        }
      } else {
        float want = f.kit & FG_RUN ? 4.5f : f.want;
        if (l->kind == WalkNet::CROSS) want = std::max(want, 1.5f);
        if (f.s > l->len - .1f) {
          if (f.next < 0) {
            f.next = choose(f.kit & FG_JOG, f.link);
            if (at(f.next).kind == WalkNet::CROSS && at(f.next).nd < 0 && l->kind == WalkNet::CROSS) f.next = l->rev;
            f.wait = 0;
          }
          const auto &x = at(f.next);
          bool go = x.kind != WalkNet::CROSS || x.nd < 0 || f.kit & FG_RUN || gMap.walk(x.nd, x.ph, gTime, clampf(x.len / 1.6f - 2, 4, 8));
          if (go) {
            f.link = f.next;
            f.next = -1;
            f.s = 0;
            l = &x;
            f.to = clampf(f.to, x.lo, x.hi);
          } else {
            want = 0;
            if ((f.wait += h) > 50) f.next = -1;
          }
        }
        if (want == 0) f.v = 0;
        f.v = damp(f.v, want, 5, h);
        f.s += f.v * h;
        f.lat += clampf(f.to - f.lat, -.6f * h, .6f * h);
        f.kit = f.v < .1f ? f.kit | FG_STILL : f.kit & ~FG_STILL;
        if (f.kit & FG_RUN && (f.wait += h) > 9) f.kit &= ~FG_RUN, f.wait = 0;
      }
      if ((tick / 2 + i) % 16 == 0) {
        const auto &q = at(f.link);
        if (f.v > .5f && f.mate < 0 && q.kind != WalkNet::CROSS && blocked(spot(q, std::min(q.len, f.s + 2), f.to), .3f))
          for (float o : {.7f, -.7f, 1.4f, -1.4f, 2.1f, -2.1f})
            if (f.to + o > q.lo && f.to + o < q.hi && !blocked(spot(q, std::min(q.len, f.s + 2), f.to + o), .3f)) {
              f.to += o;
              break;
            }
        float d = len(flat(spot(at(f.link), f.s, f.lat) - me));
        if (rain > .3f && !(f.kit & (15 | FG_JOG)) && f.id % 3) f.kit |= KT_UMBRELLA;
        if (rain < .1f) f.kit &= ~KT_UMBRELLA;
        if (d > rOut + 7 || fabsf(at(f.link).p.y - me.y) > 30) {
          lose(i);
          figs--;
        } else if (d < rIn && f.mate < 0 && !promote(i) && d < rIn - 9 && f.s > 1 && at(f.link).kind != WalkNet::CROSS && !makeRoom()) {
          f.link = at(f.link).rev;
          f.s = at(f.link).len - f.s;
          f.lat = -f.lat;
          f.to = -f.to;
          f.next = -1;
        }
      }
    }
  }
  // All bodies are taken and one more is needed: somebody strolling at the edge gives his up.
  bool makeRoom() {
    int b = -1;
    float bd = rIn - 12;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && npc[i].mode == M_WALK) {
        float d = len(npc[i].p - me) + (seen(npc[i].p) ? 0 : 20);
        if (d > bd) {
          bd = d;
          b = i;
        }
      }
    return b >= 0 && slot() < 0 && demote(b);
  }
  int tally() {
    count = 0;
    for (auto &n : folk()) count += n.on;
    return count;
  }
  void fill() {
    for (Fig &f : fig) f.link = -1;
    figs = 0;
    staff(true);
    for (int k = 0; k < 900 && tally() < wantIn; k++) arrive(true);
    for (Npc &n : folk())
      if (n.on && n.mode == M_WALK) n.stopT *= r.f();
    for (int k = 0; k < 2400 && figs < wantFar; k++) newcomer(true);
  }
  void populate(float dt) {
    if (tick % 60 == 0) {
      tally();
      staff(false);
      for (auto &q : folk())
        if (q.on && q.lk >= 0) gWardrobe.worn[q.lk] = gTime;
      for (auto &q : fig)
        if (q.link >= 0) gWardrobe.worn[q.look] = gTime;
    }
    int i = (int)(tick % NPC_N);
    Npc &n = npc[i];
    if (n.on && !n.puppet) {
      vec3 d = n.p - me;
      float L = len(flat(d));
      const bool hid = L > 24 && !seen(n.p);
      if (L > rIn + 5 && demote(i))
        count--;
      else if (L > rIn + 45 || fabsf(d.y) > 40 || (hid && (L > rIn + 8 || (spd > 7 && L > 45) || count > wantIn + 14 || n.downT > 40))) {
        drop(i);
        count--;
      } else if (n.on && gEnv.rain > .3f && !n.kit && !n.jog && n.mode == M_WALK && !n.look.hold && r.chance(.08f))
        shelter(n);
      else if (gEnv.rain < .1f)
        n.kit &= ~KT_UMBRELLA;
    }
    if (count < wantIn * .7f && count < NPC_N - 4 && arrive(false) >= 0) count++;
    if (figs < wantFar)
      for (int k = 0; k < (spd > 8 ? 4 : 2); k++) newcomer(false);
    figures(dt);
  }

  // One tick of everybody. Returns the slot of someone the player ran into, or -1.
  int step(float dt, vec3 sp, vec3 sv, bool bailed) {
    tick++;
    float jump = len(sp - me);
    me = sp;
    mv = sv;
    spd = len(flat(sv));
    bool fresh = jump > 30;
    if (fresh) reset();
    if (fresh || ((W.version != seenVer || len(flat(me - seenAt)) > 28) && tick % 12 == 0)) survey();
    if (fresh || len(flat(me - poolAt)) > 14) poll();
    hear(dt, bailed);
    if (tick % 3 == 0) threats(dt * 3);
    if (fresh)
      fill();
    else
      populate(dt);
    hushT -= dt;
    fightT -= dt;
    chatter();
    int hit = -1;
    for (int i = 0; i < NPC_N; i++)
      if (npc[i].on && person(i, dt, bailed)) hit = i;
    apart(dt);
    flock(dt);
    return hit;
  }
  void write(Snap &s) const {
    for (int i = 0; i < NPC_N; i++) {
      const Npc &n = npc[i];
      NpcS o;
      if (!n.on) {
        s.npc[i] = o;
        continue;
      }
      o.id = (int16_t)n.id;
      o.look = (int16_t)n.lk;
      o.p = n.p;
      o.yaw = n.yaw;
      o.phase = n.phase;
      o.speed = n.sp;
      o.react = n.react;
      o.cheer = n.cheer;
      o.phone = n.phone;
      o.talk = n.talk;
      o.clap = n.clap;
      o.gaze = n.gaze;
      o.hold = (int8_t)n.hold;
      o.kit = (int8_t)n.kit;
      o.pet = n.pet;
      o.petYaw = n.petYaw;
      o.petPh = n.petPh;
      o.a = n.a;
      o.b = n.b;
      if (n.rag >= 0) {
        o.pose = PK_RAGDOLL;
        o.a = (float)n.rag;
        s.rag[n.rag].npc = (int16_t)i;
        s.rag[n.rag].k = rag[n.rag].skel(n.look);
        s.npc[i] = o;
        continue;
      }
      switch (n.mode) {
        case M_FLEE:
        case M_CHASE:
          o.pose = PK_RUN;
          o.b = n.mode == M_FLEE && n.limp <= 0 ? .85f * sat(n.t) * (n.id % 3 ? 1.f : 0.f) : 0;
          if (n.limp > 0 || n.sp < 2) o.pose = PK_NONE;
          break;
        case M_COWER:
          o.pose = PK_COWER;
          break;
        case M_HANDS:
          o.pose = PK_HANDSUP;
          break;
        case M_SIT:
          o.pose = PK_SIT;
          break;
        case M_DOWN:
          o.pose = PK_FALLEN;
          o.a = .5f;
          break;
        case M_FIGHT:
          o.pose = n.sp > 1.2f ? PK_RUN : PK_PUNCH;
          if (n.sp > 1.2f) o.b = 0;
          break;
        case M_DIVE:
          o.hold = HD_DIVE;
          break;
        case M_PUPPET:
          o.pose = (int16_t)n.pose;
          break;
        default:
          if (n.sp > 2.1f) {
            o.pose = PK_RUN;
            o.b = 0;
          }
      }
      s.npc[i] = o;
    }
    for (int i = 0; i < FAR_N; i++) {
      const Fig &f = fig[i];
      FarS &o = s.far[i];
      if (f.link < 0) continue;
      o.link = (int16_t)f.link;
      o.look = (int16_t)f.look;
      o.id = (int16_t)f.id;
      o.lat = (int8_t)clampf(f.lat * 16, -127, 127);
      o.kit = (uint8_t)f.kit;
      o.s = f.s;
    }
    for (int i = 0; i < BIRD_N; i++) {
      const Bird &b = bird[i];
      s.bird[i] = {b.st < 0 ? vec3{0, -50, 0} : b.p, b.yaw, b.flap, b.fly, b.peck};
    }
  }
  // Everybody in view, from a snapshot. The nearest get every detail; how near counts by their size on the screen.
  void draw(MB &b, const Snap &s, const View &v) {
    const vec3 f = norm(v.at - v.eye), rt = norm(cross(f, vec3{0, 1, 0})), up = cross(rt, f);
    const float ty = tanf(v.fov * .5f), tx = ty * R.W / std::max(1, R.H), zoom = ty / tanf(.5f);
    struct D {
      float d;
      int i;
    };
    D q[NPC_N];
    int n = 0;
    for (int i = 0; i < NPC_N; i++) {
      const NpcS &o = s.npc[i];
      if (o.id < 0) continue;
      vec3 d = o.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f), m = L < 25 ? 3.2f : 1.4f;
      if (L > 135 || z < -m || fabsf(dot(d, rt)) > std::max(z, 0.f) * tx * 1.03f + m || fabsf(dot(d, up)) > std::max(z, 0.f) * ty * 1.03f + m + 1) continue;
      q[n++] = {L * zoom, i};
    }
    std::sort(q, q + n, [](const D &a, const D &c) { return a.d < c.d; });
    for (int k = 0; k < n; k++) {
      const NpcS &o = s.npc[q[k].i];
      const Look &l = gWardrobe[o.look];
      int lod = q[k].d < 8.5f && k < 7 ? 0 : q[k].d < 25 && k < 30 ? 1 : 2;
      Skel sk = personSkel(o, l, s);
      drawPerson(b, sk, l, lod);
      fx.feet(sk, len(o.p - v.eye));
      if (q[k].d < 60 && (o.hold || o.kit)) carry(b, o, l, sk, s, lod == 0);
    }
    for (const FarS &o : s.far) {
      if (o.link < 0) continue;
      const auto &l = net.link[o.link];
      NpcS k;
      k.p = spot(l, o.s, o.lat / 16.f);
      vec3 d = k.p + vec3{0, .9f, 0} - v.eye;
      float L = len(d), z = dot(d, f);
      if (z < 0 || fabsf(dot(d, rt)) > z * tx + 1.5f || fabsf(dot(d, up)) > z * ty + 2) continue;
      k.yaw = toYaw(l.d);
      k.id = o.id;
      k.kit = o.kit & 15;
      const Look &w = gWardrobe[o.look];
      k.phase = figPhase(o.kit, o.s, w.scale);
      k.speed = o.kit & FG_STILL ? 0 : o.kit & FG_RUN ? 4.5f : o.kit & FG_JOG ? 3.1f : 1.4f;
      k.pet = k.p + l.d * .9f - side(l.d) * .5f;
      k.petYaw = k.yaw;
      k.petPh = o.s * 7.6f;
      Skel sk = personSkel(k, w, s);
      if (L * zoom < 58)
        drawPerson(b, sk, w, 2), fx.feet(sk, L);
      else
        drawFar(b, sk, w);
      if (k.kit && L * zoom < 80) carry(b, k, w, sk, s, false);
    }
    for (int i = 0; i < BIRD_N; i++) {
      const BirdS &o = s.bird[i];
      vec3 d = o.p - v.eye;
      float L = len(d);
      if (L < 55 && dot(d, f) > -1) pigeon(b, o, i, L * zoom < 12);
    }
  }
};
static Life life;
// ---- traffic -----------------------------------------------------------------
// Everybody who drives in the neighbourhood is an Agent that follows the lanes of gMap. The ones close to the player also hold a slot in `cars`, on rails, so
// that they can be hit, stolen and heard; the rest exist only here and are handed to the vehicle renderer as extra VehS, so a car looks the same on both sides
// of that border and the streets stay full as far as one can see. Parked cars work the same way: every legal space has its car for good, and only the nearest
// ones are real. The code is in 73_traffic.inc.
struct Traffic {
  static const int AG = 560, KEEP = 14,
                   FAR_N = 30 * 29;  // agents; slots of `cars` left to others; far records kept, 30 a second for as long as a replay can reach back
  static constexpr float SIGHT = 300, GONE = 330, INF = 1e9f;
  static const uint32_t PARKED = 0x40000000;               // agents appear in the open no nearer than SIGHT; PARKED + index is the gen of a parked car
  enum Stage : uint8_t { T_DRIVE, T_HIT, T_BACK };         // on the lane; knocked off it, physics has the car; steering back to it
  enum Halt : uint8_t { H_NONE, H_BUS, H_FARE, H_GOODS };  // bus stop; a cab letting somebody in or out; a van double-parked with its hazards on
  struct Agent {
    bool on = false;
    uint8_t kind = 0;
    Stage st = T_DRIVE;
    Halt halt = H_NONE;
    int8_t drv = DR_CIVIL;
    uint32_t gen = 0;
    vec3 col;
    int car = -1;  // car: slot in cars, or -1
    int plan[4] = {-1, -1, -1, -1}, back[2] = {-1, -1};
    float s = 0, v = 0, acc = 0, want = 0;  // plan: this lane and the next three pieces of the way. s: front axle along plan[0]. want: acceleration asked for
    vec3 F, T, p, dir{1, 0, 0};
    float lat = 0, latV = 0, latT = 0, steer = 0, odo = 0;  // front and rear axle on the road, middle of the body, heading. lat: how far the front axle is
                                                            // right of the lane's middle, latT: where it should be
    float pace = 1, head = 1.2f, s0 = 2, A = 2, off = 1,
          rude = 0;  // share of the speed limit, headway, standing gap, acceleration, distance kept from the stop line, 0 polite .. 1 cab driver on a bad day
    float wait = 0, slow = 0, clear = 0, give = 0, honk = 0, panic = 0, way = 0, haltT = 0, haltS = 0, haltLat = 0, mindT = 0, sigT = 0, dive = 0, diveV = 0,
          roll = 0, tm = 0, age = 0, quiet = 0, back_ = 0, lastBack = 0, push = 0, asked = 0;
    int askLane = -1, haltLane = -1, sig = 0,
        foe = -1;  // wait: seconds held up by something other than a light; slow: seconds in this queue, red lights included; clear: a siren is behind him and
                   // he makes room by going on over the crossing, give: he stops short of it because one is coming from the side; way: seconds left of making
                   // way; back_: metres still to reverse; push: somebody in front needs him to back up; askLane: stuck and asking to be let into that lane;
                   // shut: somebody is in the way of moving over; foe: what is in front, see Ob
    uint32_t ticket = 0;
    long at = 0;
    int lights = 0;
    bool shut = false, run = false, limp = false, late = false, vacant = false;
    vec3 fear;  // at: tick of the last move    // ticket: order of entering the junction; run: going through on this yellow; late: the brakes are on
    float cd[3] = {};
    char why = 0;  // why: what the junction in front makes him wait for: l the light, x no room beyond it, c somebody crossing, y right of way (for tests).
                   // held: distance to the car ahead, the junction, anything else (for tests)
  };
  struct Ob {
    vec3 p, f, v;
    float hx, hz;
    int who, next;
  };  // something solid on or near the road, as a box. who: agent index, 1000 + slot in cars, 2000 + pedestrian, 3000 the player on foot
  struct Geo {
    bool line = true, level = true;
    vec3 d;
    std::vector<vec3> t;
    std::vector<float> lim;
    float vmin = 99, pr = 0, early = 0, ease = 1;
    int from = -1;
    bool shut = false;
    std::vector<int> over;
  };  // per lane: straight, flat, its direction, tangents and speed limits at its points, lowest limit, right of way, and for links the lane they leave. shut:
      // nobody drives there: it lies over another road's lane, or is a turn that would only hold others up; ease: how well the traffic gets away at the end of
      // it, 1 as usual; early: how much sooner than at its end one has to stop because a path across the junction cuts the corner; over: lanes of another road
      // that this one crosses at a flat angle without a junction
  struct Clash {
    int o;
    float a0, a1, b0, b1;
    bool merge;
  };  // where another path across the junction comes too close: stretch of this one, stretch of the other. merge: side by side for a while, not across
  struct Spot {
    vec3 p;
    float yaw = 0;
    int8_t kind = -1;
    bool locked = false;
    vec3 col;
    int car = -1;
    float gone = -INF;
  };  // a parking space and the car in it; gone: when that car was taken away
  struct FarS {
    vec3 p;
    float v, yaw, pitch, odo;
    uint32_t gen;
    int lights;
    uint8_t kind, r, g, b;
  };
  struct Ask {
    int lane, who;
    float s;
  };
  struct Act {
    int lane;
    float want;
  };
  struct Hit {
    float d = INF, v = 0;
    int who = -1;
  };
  std::vector<Agent> ag;
  std::vector<Geo> geo;
  std::vector<std::vector<Clash>> clash;
  std::vector<std::vector<float>> stops;
  std::vector<Spot> spot;
  std::vector<std::vector<int>> spotBin;
  std::vector<Act> act;
  std::vector<Ask> asks;
  std::vector<int> ord, near_;
  std::vector<int> lo, hi, touched;  // ord: agents by lane and distance; lo..hi: the part of it on each lane
  std::vector<Ob> ob;
  std::vector<int> cell;
  std::vector<std::vector<FarS>> rec;
  std::vector<float> recT;
  long recN = 0;
  std::vector<VehS> extra;
  struct Stray {
    int car;
    uint32_t gen;
    float t;
  };
  std::vector<Stray> stray;
  uint32_t slot[VEH_MAX] = {};  // gen of the car this module put in each slot of `cars`, 0 for other people's
  Rng r{313};
  long tick = 0;
  uint32_t tickets = 0;
  vec3 last{1e6f, 0, 0}, mid{1e6f, 0, 0}, spotMid{1e6f, 0, 0};
  float actT = 0, jam = 0, hum = 0, hornAt = 0, clock_ = 0, ease = 1;
  bool ready = false;
  int kerb = 0;  // ease: share of the usual traffic, set by a running job every tick. clock_: the time the drivers live in; behind gTime while the streets are
                 // being filled. kerb: parked cars close enough to want a slot
  float px_[32] = {};
  vec3 pp[32], pd[32];
  int pn = 0;
  std::vector<int> cand;

  void init();
  void step(float dt, vec3 c);
  void drawSignals(MB &b, vec3 eye);
  void gather(const Snap &s, const View &v);  // gather fills `extra` for the renderer
  // For the police and the missions: take a car out of traffic for good (it keeps its driver and becomes VM_SIM), or give a VM_SIM car with a driver back to
  // it. The second returns false when it does not stand on a lane.
  void release(int car);
  bool adopt(int car, bool steer = false);
  bool fetch(int car);
  void sweep(vec3 p, float R);  // adopt: takes over a car with its driver, steer: also one that stands askew; fetch: somebody on foot takes what stands about;
                                // sweep: nobody within R of p any more, for places nobody can see
  int count(int *moving = nullptr) const {
    int n = 0, m = 0;
    for (auto &a : ag)
      if (a.on) {
        n++;
        m += a.v > 1;
      }
    if (moving) *moving = m;
    return n;
  }

 private:
  friend struct TrafficTest;
  void reset(vec3 c);
  void survey();
  void coverage(vec3 c);
  void eval(int id, float s, vec3 &p, vec3 &d) const;
  void along(const Agent &a, float ds, vec3 &p, vec3 &d) const;
  void sort();
  void obstacles();
  void refill(vec3 c);
  float density(int lane) const;
  int kindFor(int lane);
  bool put(int lane, float s, bool open);
  void drop(Agent &a);
  int pick(const Agent &a, int lane);
  void extend(Agent &a, int from);
  void think(int i);
  void ponder(int i, float dt);
  void move(int i, float dt);
  void stand(Agent &a);
  bool beside(const Agent &a, float lat);
  float space(const Agent &a, int me, float way, int *who = nullptr) const;
  Hit probe(const Agent &a, float lat, float margin);
  float junction(Agent &a, float &hold);
  void gather_(const Agent &a, float reach);
  bool change(int i, int to, float gain);
  void promote(vec3 c);
  void sync(int i, float dt);
  void crashed(int i, float dt);
  bool rejoin(Agent &a);
  void getOut(Agent &a, int mood);
  void parked(vec3 c);
  void hear(vec3 c);
  void blow(Agent &a, float loud);
  void record();
  float rearOf(const Agent &a) const { return VEH[a.kind].axF + VEH[a.kind].half.x; }
  float noseOf(const Agent &a) const { return VEH[a.kind].half.x - VEH[a.kind].axF; }
  static bool seen(vec3 p, float reach = INF);
  static uint8_t b8(float x) { return (uint8_t)clampf(x * 255 + .5f, 0, 255); }
};
static Traffic traffic;
