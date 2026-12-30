// Objetos de ataque originais (Damage[DT_x]; doc: extracted/Char_Script/FireInfo.stg). Dados: fx/dmgobj.txt + chars/<dir>/obj.txt (tools/dmgobj_export.py).
// Vida em ticks (55/s) contando para baixo; posicoes = centro da caixa, relativas ao criador; medidas em px.
#pragma once
namespace dob {
struct Part { char kind; std::string fx; float at, x, y; bool trace, die, contact; float tt; };
struct Auto { std::string dt; float x, y, at; bool contact; int when; float lim = -1, ang = 0; bool die = false, keep = false, nodir = false; };   // lim: so no contato com vida <= lim; die: o pai acaba; keep: repete a cada acerto
struct Guide { int cond = 0; float turn = 5, ox = 0, oy = 0, sx = 0, sy = 0, wait = 0, wx = 0, wy = 0, end = 0, ax = 0, ay = 0, dx = 0, dy = 0, none = -1, l = 0, t = 0, r = 0, b = 0; bool again = false, face = false, line = false, stop = false, rect = false; };   // GUIDEDMISSILE
struct Walls { bool on = false, end = false, noground = true; float l = 0, r = 0, b = 0, t = 960, dec = 1; };   // BOUNDARY_REFLECTION
struct Trig { char type; float v1, v2; std::map<std::string, float> set; };
struct Def { std::string name; float life = 255, dl = -1, sx = 0, sy = 0, x = 0, y = 0, vx = 0, vy = 0, ang = 0, dang = 0, ds = 1, g = 0, rx0 = 0, rx1 = 0, ry0 = 0, ry1 = 0, decx = 1, decy = 1, dmg = 0, kx = 0, ky = 0, cs = 1e9f, ce = 0;
    int react = 0, rehit = 0, ohp = 0, shake = 0, shakeat = -1, rows = 1, texdelay = 0; bool angmove = false, hit = false, once = false, onehit = false, follow = false, fhit = false, fires = false, pull = false, mtrace = false, ptx = false, pty = false,
        gstop = false, gend = false, one = false, udep = false, noalpha = false, gbox = false, hide = false, add = false, special = false; float nogr = 0, pd = 0, px = 0, py = 0; int pr = 0; bool ptouch = false; float mtend = -1, fx = 0, fy = 0; bool touch = false;
    bool total = false, acc = false, cb = false, okill = false; int slow = 0, hitn = 0, hitp = 0, maxn = 0; float cvx = 0, cvy = 0, drmp = 0, abmax = 0; Guide gm; Walls br;
    std::string tex, mesh; float mscale = 112, mx = 0, my = 0; std::vector<std::pair<int, int>> manim; Tex t; bool tl = false; Model* model = nullptr; bool ml = false; std::vector<Anim> an;
    std::vector<Part> ps; std::vector<Auto> au; std::vector<Trig> tr; };
struct Spawn { int frame; const Def* d; float x, y; bool flip = false; /* [combo] nasce virado para tras */ }; struct FxS { int frame; std::string fx; float x, y; bool nd, tr; };
struct Ob { bool near = false; float nearX = 0;   /* golpe normal: tambem acerta quem esta entre o inicio do golpe e a caixa */
    int hz = 0;   /* perigo de fase que criou o objeto */ const Def* d; int id; float x, y, dir, life, ang, vx, vy, dang, ds, g, sx, sy, vg = 0, age = 0; bool angmove, hit, born = true, ground = false; int slot, hp; std::set<void*> done; Ent* stuck = nullptr; int serial; float lastHitLife = 1e9f; int trigDone = 0; bool foe = false; Ent* own = nullptr; float opx = 0, opy = 0, base = 0;
    float life0 = 0, hx = 0, hy = 0, ax = 0, ay = 0; int clk = 0; bool aimed = false, hitNow = false; Ent* tgt = nullptr; int pup = 0; unsigned long long auDone = 0; std::map<void*, int> cnt; };
static std::map<std::string, Def> defs; static std::map<std::string, std::vector<Spawn>> lib; static std::vector<Spawn> cur[K_COUNT]; static bool owns[K_COUNT]; static std::map<std::string, std::vector<int>> turnLib; static std::vector<int> curT[K_COUNT]; /* [combo] quadros em que o golpe vira o personagem */ static std::list<Ob> obs; static int nextId = 1, atkSerial = 0; static std::string root;
static std::map<std::string, std::vector<FxS>> fxLib; static std::vector<FxS> curF[K_COUNT]; static Ob heroOb{};
static bool hitFirst = false;     // durante o callback de acerto: e o 1o acerto deste objeto?
#ifndef DOB_CAD
#define DOB_CAD 5                 // sem HIT_PER_FRAME o original testa contato a cada 5 ticks; 0 = um acerto por alvo (comportamento antigo)
#endif
static bool hideOwner = false; static float quake = 0, acc = 0, lastPx = 0, lastPy = 0;
struct Trail { FxInst I; int ob; float ox, oy; bool die, stick;  float until = 0; }; static std::list<Trail> trails;
struct Glue { Particle p; int ob; float dx, dy; bool die; }; static std::list<Glue> glued;   // particula presa ao objeto

static hdm::Env henv; static int pupSlot = 0;   // golpes programados (harddmg.h)
static bool deals(const Def& d, int dep = 0) { if (d.dmg > 0 || hdm::handles(d.name)) return true; for (auto& t : d.tr) if (t.set.count("hit") && d.dmg > 0) return true; if (dep < 8) for (auto& a : d.au) { auto i = defs.find(a.dt); if (i != defs.end() && deals(i->second, dep + 1)) return true; } return false; }
static bool dealsP(const Def& d, int dep = 0) { if (d.pd > 0) return true; if (dep < 8) for (auto& a : d.au) { auto i = defs.find(a.dt); if (i != defs.end() && dealsP(i->second, dep + 1)) return true; } return false; }
// [golpes] depois do dmgobj.txt vem o blows_obj.txt (tools/blows_export.py), no mesmo formato
static bool blowsNext(FILE*& f, char* l, int n, const std::string& r) { static bool second = false; if (second) { second = false; return false; } FILE* g = fopen((r + "/fx/blows_obj.txt").c_str(), "r"); if (!g) return false; fclose(f); f = g; if (!fgets(l, n, f)) return false; second = true; return true; }
static void load(const std::string& r, const char* fn = nullptr) {   // [montaria] fn: arquivo extra de objetos
    if (!fn) { root = r; hdm::load(r); } static char l[8192]; FILE* f = fopen((r + (fn ? fn : "/fx/dmgobj.txt")).c_str(), "r"); if (!f) return;
    while (fgets(l, sizeof l, f) || blowsNext(f, l, sizeof l, r)) { std::istringstream is(l); std::string k, n, w; is >> k >> n; Def& d = defs[n]; std::map<std::string, std::string> kv; std::vector<std::string> pos;
        while (is >> w) { size_t e = w.find('='); if (e == std::string::npos) pos.push_back(w); else kv[w.substr(0, e)] = w.substr(e + 1); }
        auto g = [&](const char* q, float df = 0) { auto i = kv.find(q); return i == kv.end() ? df : (float)atof(i->second.c_str()); };
        if (k == "obj") { d.name = n; d.life = g("life", 255); d.dl = g("dl", -1); d.sx = g("sx"); d.sy = g("sy"); d.x = g("x"); d.y = g("y"); d.vx = g("vx"); d.vy = g("vy"); d.ang = g("ang"); d.dang = g("dang"); d.ds = g("ds", 1); d.g = g("g"); d.decx = g("decx", 1); d.decy = g("decy", 1);
            d.dmg = g("dmg"); d.kx = g("kx"); d.ky = g("ky"); d.cs = g("cs", 1e9f); d.ce = g("ce"); d.react = (int)g("react"); d.rehit = (int)g("rehit"); d.ohp = (int)g("ohp"); d.shake = (int)g("shake"); d.shakeat = (int)g("shakeat", -1); d.rows = std::max(1, (int)g("rows", 1)); d.texdelay = (int)g("texdelay");
            d.angmove = g("angmove"); d.hit = g("hit"); d.once = g("once"); d.onehit = g("onehit"); d.follow = g("follow"); d.fhit = g("fhit"); d.fires = g("fires"); d.pull = g("pull"); d.mtrace = g("mtrace"); d.ptx = g("ptx"); d.pty = g("pty"); d.gstop = g("gstop"); d.gend = g("gend"); d.one = g("one");
            d.udep = g("udep"); d.noalpha = g("noalpha"); d.gbox = g("gbox"); d.hide = g("hide"); d.add = g("add"); d.special = g("special"); d.nogr = g("nogr"); d.pd = g("pd"); d.px = g("px"); d.py = g("py"); d.pr = (int)g("pr"); d.mtend = g("mtend", -1); d.fx = g("fx"); d.fy = g("fy");
            d.total = g("total"); d.acc = g("acc"); d.cb = g("cb"); d.okill = g("okill"); d.slow = (int)g("slow"); d.hitn = (int)g("hitn"); d.hitp = (int)g("hitp"); d.maxn = (int)g("maxn"); d.cvx = g("cvx"); d.cvy = g("cvy"); d.drmp = g("drmp"); d.abmax = g("abmax");
            if (kv.count("gm")) { Guide& m = d.gm; int q[4] = {0, 0, 0, 0}; sscanf(kv["gm"].c_str(), "%d:%f:%f:%f:%f:%f:%f:%f:%f:%f:%f:%f:%f:%f:%f:%d:%d:%d:%d", &m.cond, &m.turn, &m.ox, &m.oy, &m.sx, &m.sy, &m.wait, &m.wx, &m.wy, &m.end, &m.ax, &m.ay, &m.dx, &m.dy, &m.none, q, q + 1, q + 2, q + 3); m.again = q[0]; m.face = q[1]; m.line = q[2]; m.stop = q[3]; }
            if (kv.count("gr")) d.gm.rect = sscanf(kv["gr"].c_str(), "%f:%f:%f:%f", &d.gm.l, &d.gm.t, &d.gm.r, &d.gm.b) == 4;
            if (kv.count("br")) { int e = 0, n = 1; d.br.on = sscanf(kv["br"].c_str(), "%f:%f:%f:%f:%f:%d:%d", &d.br.l, &d.br.r, &d.br.b, &d.br.t, &d.br.dec, &e, &n) >= 5; d.br.end = e; d.br.noground = n; }
            if (kv.count("rx")) sscanf(kv["rx"].c_str(), "%f:%f", &d.rx0, &d.rx1); if (kv.count("ry")) sscanf(kv["ry"].c_str(), "%f:%f", &d.ry0, &d.ry1);
            if (kv.count("tex")) d.tex = kv["tex"]; if (kv.count("mesh")) { d.mesh = kv["mesh"]; d.mscale = g("mscale", 112); d.mx = g("mx"); d.my = g("my"); std::istringstream m(kv["manim"]); while (std::getline(m, w, ',')) { int a = 0, b = 0; if (sscanf(w.c_str(), "%d:%d", &a, &b) == 2) d.manim.push_back({a, b}); } } }
        else if (k == "objp" && pos.size() > 1) d.ps.push_back({pos[0][0], pos[1], g("at", -1), g("x"), g("y"), g("trace") > 0, g("die") > 0, g("contact") > 0, g("tt")});
        else if (k == "obja" && pos.size()) d.au.push_back({pos[0], g("x"), g("y"), g("at", -1), g("contact") > 0, (int)g("when", 1), g("lim", -1), g("ang"), g("die") > 0, g("keep") > 0, g("nodir") > 0});
        else if (k == "objt" && pos.size()) { Trig t{pos[0][0], g("v1"), g("v2"), {}}; for (auto& q : kv) if (q.first != "v1" && q.first != "v2") t.set[q.first] = (float)atof(q.second.c_str()); d.tr.push_back(t); } }
    fclose(f); for (auto& q : defs) { Def& d = q.second; d.touch = d.dmg > 0; d.ptouch = d.pd > 0; for (auto& a : d.au) if (a.when & 1) { auto i = defs.find(a.dt); if (i != defs.end() && dealsP(i->second)) d.ptouch = true; } for (auto& a : d.au) if (a.when & 1) { auto i = defs.find(a.dt); if (i != defs.end() && (deals(i->second) || i->second.fhit)) d.touch = true; } for (auto& t : d.tr) if (t.type == 'c') d.touch = true; }
    fprintf(stderr, "objetos de ataque: %zu\n", defs.size());
}
static void setSlot(int i, const std::string& key) { cur[i].clear(); curF[i].clear(); { auto q = turnLib.find(key); if (q != turnLib.end()) curT[i] = q->second; else curT[i].clear(); } { auto q = fxLib.find(key); if (q != fxLib.end()) curF[i] = q->second; } owns[i] = false; auto it = lib.find(key); if (it == lib.end()) return; cur[i] = it->second; for (auto& s : cur[i]) if (deals(*s.d)) owns[i] = true;
    if (owns[i]) HITS[i].erase(std::remove_if(HITS[i].begin(), HITS[i].end(), [&](const HitBox& h) { if (h.obj) return true; for (auto& s : cur[i]) if (s.d->name == h.dt && deals(*s.d)) return true; return false; }), HITS[i].end()); }
static void loadChar(const std::string& dir) {
    turnLib.clear(); lib.clear(); fxLib.clear(); obs.clear(); trails.clear(); glued.clear(); for (int i = 0; i < K_COUNT; i++) { cur[i].clear(); curF[i].clear(); curT[i].clear(); owns[i] = false; }
    FILE* f = fopen((dir + "/obj.txt").c_str(), "r"); if (!f) return; char l[256], a[96], d[128]; int fr; float x, y; int nd, tr;
    while (fgets(l, sizeof l, f)) if (sscanf(l, "fx %95s %d %127s %f %f nd=%d tr=%d", a, &fr, d, &x, &y, &nd, &tr) == 7) fxLib[a].push_back({fr, d, x, y, nd > 0, tr > 0}); else if (sscanf(l, "spawn %95s %d %127s %f %f", a, &fr, d, &x, &y) == 5) { auto i = defs.find(d); if (i != defs.end()) lib[a].push_back({fr, &i->second, x, y, strstr(l, " flip=1") != nullptr}); } else if (sscanf(l, "turn %95s %d", a, &fr) == 2) turnLib[a].push_back(fr);
    fclose(f); for (int i = 0; i < K_COUNT; i++) setSlot(i, ATK_NAME[i]);
}
static bool any(int slot) { return !cur[slot].empty(); }
static bool turned(int slot, int f0, int f1) { bool t = false; for (int q : curT[slot]) if (q > f0 && q <= f1) t = !t; return t; }   // [combo]
static bool hasFx(int slot) { return !curF[slot].empty(); }
static void addFx(const std::string& n, float x, float y, float dir, int ob, bool die, float ox, float oy, float remain) {
    auto it = fxDefs.find(n); if (it == fxDefs.end()) return;
    for (auto& d : it->second) { if (trails.size() > 260) return; bool stick = ob && (d.life * 55 > 12 || d.count <= 2) && die; Trail t{{&d, x, y, dir}, ob, ox, oy, die, stick}; (void)remain; trails.push_back(t); } }
static Ob* add(const Def* d, float x, float y, float dir, int slot, int serial, float ox, float oy, Ent* stuck = nullptr) {
    if (obs.size() > 160) return nullptr; auto rnd = [](float a, float b) { return a + (b - a) * frand(); };
    Ob o{}; o.d = d; o.id = nextId++; o.dir = dir; o.life = o.life0 = d->life; o.ang = d->ang; o.vx = d->vx; o.vy = d->vy; o.dang = d->dang; o.ds = d->ds; o.g = d->g; o.sx = d->sx; o.sy = d->sy; o.angmove = d->angmove; o.hit = d->hit; o.slot = slot; o.hp = d->ohp; o.stuck = stuck; o.serial = serial; o.born = true; o.lastHitLife = 1e9f;
    o.x = x + dir * (d->x + ox + rnd(d->rx0, d->rx1)); o.y = y + d->y + oy + rnd(d->ry0, d->ry1); obs.push_back(o); return &obs.back(); }
static void inherit(Ob* n, bool foe, Ent* own, float base) { if (!n) return; n->foe = foe; n->own = own; n->base = base; if (own) { n->opx = own->x; n->opy = own->y; } }
static float atkX0 = 0;   // x do jogador quando o golpe comecou
static void fire(int slot, int f0, int f1, const Ent& P) {   // quadros (f0, f1]
    for (auto& s : cur[slot]) if (s.frame > f0 && s.frame <= f1) { if (hdm::handles(s.d->name)) { henv.hx = P.x; henv.hy = P.y; henv.dir = P.dir; henv.frame = s.frame; pupSlot = slot; if (hdm::create(s.d->name, henv, s.x, s.y)) continue; } Ob* n = add(s.d, P.x, P.y, s.flip ? -P.dir : P.dir, slot, atkSerial, s.x, s.y); if (n && (slot <= K_C5 || slot == K_DASH)) { n->near = true; n->nearX = atkX0; } }
    heroOb.x = P.x; heroOb.y = P.y; for (auto& s : curF[slot]) if (s.frame > f0 && s.frame <= f1) { float ox = P.dir * s.x; addFx(s.fx, P.x + ox, P.y + s.y, s.nd ? 1.f : P.dir, s.tr ? -1 : 0, false, ox, s.y, 0); } }
enum { P_BORN, P_TIME, P_HIT };
static void emitParts(Ob& o, char kind, int mode, float hi, float lo, float cx, float cy) {   // P_TIME: particulas marcadas para uma vida em [lo, hi)
    for (auto& p : o.d->ps) { if (p.kind != kind) continue; bool go = mode == P_BORN ? p.at < 0 || p.at >= o.d->life : mode == P_HIT ? p.at < 0 : p.at >= 0 && p.at >= lo && p.at < hi; if (!go) continue; float bx = o.x, by = o.y; if (mode == P_HIT && p.contact) { bx = cx; by = cy; }
        addFx(p.fx, bx + o.dir * p.x, by + p.y, o.dir, p.trace ? o.id : 0, p.die, o.dir * p.x, p.y, o.life); } }
using Queue = std::vector<std::function<void()>>;
static void child(Ob& o, const Auto& a, float bx, float by, Ent* m, Queue& q) {   // nasce no fim do tick, com dono e golpe do pai; so TRACE_HITTED fica preso ao alvo
    auto i = defs.find(a.dt); if (i == defs.end()) return; const Def* d = &i->second; float dir = o.dir, x = a.nodir ? a.x * dir : a.x, y = a.y, ang = a.ang, base = o.base; int sl = o.slot, se = o.serial; bool foe = o.foe; Ent* own = o.own; Ent* st = d->fhit ? m : nullptr;
    q.push_back([=] { Ob* n = add(d, bx, by, dir, sl, se, x, y, st); inherit(n, foe, own, base); if (n && ang != 0) { n->ang += ang; n->angmove = true; } }); }
static void timed(Ob& o, float hi, float lo, Queue& q) { emitParts(o, 'c', P_TIME, hi, lo, 0, 0); emitParts(o, 'h', P_TIME, hi, lo, 0, 0); for (auto& a : o.d->au) if ((a.when & 2) && a.at > 0 && a.at >= lo && a.at < hi) { child(o, a, o.x, o.y, nullptr, q); if (a.die) o.life = fminf(o.life, 1); } }
static void endAt(Ob& o, float v, Queue& q) { if (o.life <= v) return; o.life = v; timed(o, v + 0.5f, v, q); if (o.d->dl >= 0) o.life = 0; }   // encurta a vida: o que estava marcado para a vida v ainda acontece
static void autos(Ob& o, int when, float cx, float cy, Ent* m, Queue& q) {   // when: 1 contato, 0x24 chao
    int k = -1; bool die = false; for (auto& a : o.d->au) { k++; if (!(a.when & when)) continue; bool ground = when != 1;
        if (!ground) { if (a.lim >= 0 && o.life > a.lim) continue; if (!a.keep && !o.d->onehit) { unsigned long long bit = 1ull << (k & 63); if (o.auDone & bit) continue; o.auDone |= bit; } }
        bool at = ground || a.contact; child(o, a, at ? cx : o.x, at ? cy : o.y, m, q); die = die || a.die; }
    if (die) endAt(o, 1, q); }
static void trig(Ob& o, char ty) { int k = 0; for (auto& t : o.d->tr) { k++; if (t.type != ty) continue; if (ty == 't') { float a = fminf(t.v1, t.v2), b = fmaxf(t.v1, t.v2); if (o.life < a || o.life > b) continue; }
        if (o.trigDone & (1 << k)) continue; o.trigDone |= 1 << k; for (auto& s : t.set) { float v = s.second; const std::string& n = s.first; if (n == "vx") o.vx = v; else if (n == "vy") o.vy = v; else if (n == "dang") o.dang = v; else if (n == "ds") o.ds = v; else if (n == "g") o.g = v; else if (n == "ang") o.ang = v; else if (n == "angmove") o.angmove = v; else if (n == "hit") o.hit = v; else if (n == "setlife") o.life = o.life0 = v; else if (n == "relife") o.life = v; } } }
static bool stuckAlive(const Stage& S, Ent* e) { for (auto& m : S.mobs) if (&m == e) return !m.gone; return false; }
// caixa de acerto: meia largura 0.5 e meia altura 0.4 da escala, ou a escala inteira com IS_TOTAL_RANGE; nao gira com o desenho
static void box(const Ob& o, float& bx, float& by) { bool t = o.d->total; bx = o.sx * (t ? 1.f : 0.5f); by = fabsf(o.sy) * (t ? 1.f : 0.4f); }
// relogio de contato do objeto: HIT_PER_FRAME=N pulsa a cada N; sem ele, a cada DOB_CAD. Quem so acerta uma vez por alvo testa todo tick para nao atravessar o alvo entre dois testes [EST]
static bool pulse(Ob& o) { const Def& d = *o.d; int n = d.rehit > 0 ? d.rehit : d.onehit || d.once || DOB_CAD < 1 ? 1 : DOB_CAD; return o.clk++ % n == 0; }
static bool mayHit(Ob& o, void* e, int lim) { if ((o.d->onehit || (DOB_CAD < 1 && !o.d->rehit)) && o.done.count(e)) return false; if (lim > 0) { int& c = o.cnt[e]; if (c >= lim) return false; c++; } return true; }
// ---- perseguicao (GUIDEDMISSILE)
static Ent* pick(Stage& S, Ent& P, const Ob& o, const Ent* O) {
    const Guide& g = o.d->gm; if (g.cond == 9) return const_cast<Ent*>(O); if (g.cond == 10) return nullptr;
    auto in = [&](const Ent& e) { if (!g.rect) return true; float x = (e.x - O->x) * O->dir, y = e.y - O->y; return x >= fminf(g.l, g.r) && x <= fmaxf(g.l, g.r) && y >= fminf(g.t, g.b) && y <= fmaxf(g.t, g.b); };   // [EST] retangulo espelhado pelo lado do dono
    if (o.foe || (g.cond >= 5 && g.cond <= 8) || g.cond == 12 || g.cond == 13) return P.state != S_DIE && (!o.foe || P.invul <= 0) && in(P) ? &P : nullptr;
    Ent* r = nullptr; float best = 0; for (auto& m : S.mobs) { if (m.dead || m.gone || !in(m)) continue; float far = hypotf(m.x - o.x, m.y - o.y), hp = m.maxHp > 0 ? m.hp / m.maxHp : 1, v = g.cond == 2 ? far : g.cond == 3 ? -hp : g.cond == 4 ? hp : -far; if (!r || v > best) { r = &m; best = v; } }
    return r; }
static void guide(Stage& S, Ent& P, Ob& o, const Ent* O, float& mx, float& my, Queue& q) {   // deslocamento do tick, em coordenadas do mundo
    const Guide& g = o.d->gm; if (o.age <= g.wait) { mx = o.dir * g.wx / 55; my = g.wy / 55; return; }
    if (!o.aimed || g.again) o.tgt = pick(S, P, o, O); else if (o.tgt && o.tgt != &P && (!stuckAlive(S, o.tgt) || o.tgt->dead)) o.tgt = nullptr;
    float dx = 0, dy = 0; if (o.tgt) { dx = o.tgt->x + g.ox - o.x; dy = o.tgt->y + (o.tgt->type ? o.tgt->type->hpx : PLAYER_PX) * 0.5f + g.oy - o.y; }
    float D = hypotf(dx, dy); if (!o.aimed) { o.aimed = true; float L = hypotf(g.sx, g.sy); o.hx = L > 0 ? o.dir * g.sx / L : o.dir; o.hy = L > 0 ? g.sy / L : 0; if (g.line && D > 0) { o.hx = dx / D; o.hy = dy / D; } }   // [EST] direcao inicial = SHOPTTING_DIST espelhado
    if (!o.tgt) { if (g.none >= 0) endAt(o, g.none, q); }
    else { if (g.face) o.dir = dx < 0 ? -1.f : 1.f;
        if (!g.line && o.life >= g.end && D > 0) { float now = atan2f(o.hy, o.hx), df = remainderf(atan2f(dy, dx) - now, 6.2831853f), lim = g.turn * 0.01745329f; now += fminf(fmaxf(df, -lim), lim); o.hx = cosf(now); o.hy = sinf(now); }
        if (g.line && g.stop && (fabsf(dx) <= g.dx || fabsf(dy) <= g.dy)) endAt(o, 2, q); }
    o.ax += g.ax; o.ay += g.ay; mx = (o.vx + o.ax) / 55 * o.hx; my = (o.vy + o.ay) / 55 * o.hy; }
// ---- limites da fase
static void walls(const Stage& S, Ob& o, Queue& q) {
    const Def& d = *o.d; float right = S.worldW - 32;
    if (d.cb) { float bx, by; box(o, bx, by); if (o.x < 0) { o.x = bx; o.vx = 0; } else if (o.x > right) { o.x = right - bx; o.vx = 0; } if (o.y < 0) { o.vy = 0; o.g = 0; o.vg = 0; } }
    const Walls& w = d.br; if (!w.on || o.life <= 2) return; bool sideL = o.x < w.l, sideR = o.x > right + w.r, bot = o.y < w.b, top = o.y > w.t; if (!sideL && !sideR && !bot && !top) return;
    if (w.end) { endAt(o, 2, q); return; } float go = o.dir * o.vx * (o.angmove ? cosf(o.ang) : 1.f);
    if ((sideL && go < 0) || (sideR && go > 0)) { o.vx *= -w.dec; o.hx = -o.hx; } if ((bot && o.vy < 0) || (top && o.vy > 0)) { o.vy *= -w.dec; o.hy = -o.hy; } }
// cura do dono por acerto. ABSORB_HP_TO_MAXHP = parte da vida maxima a cada acerto; DRAIN_MP so no 1o acerto do objeto, em barras (3 = cheio) [EST]
static void drain(const Def& d, float& hp, float hpMax, float& mp, float mpMax) { if (d.abmax > 0) hp = fminf(hpMax, hp + hpMax * d.abmax); if (d.drmp > 0 && hitFirst) mp = fminf(mpMax, mp + d.drmp * mpMax / 3); }
// hit(ent, def, slot, dirx)
template <class F, class G> static void tick(Stage& S, Ent& P, int curSlot, F&& hitCb, G&& foeCb) {
    float hdx = P.x - lastPx, hdy = P.y - lastPy; lastPx = P.x; lastPy = P.y; if (fabsf(hdx) > 200 || fabsf(hdy) > 200) hdx = hdy = 0; Queue q; hideOwner = false;
    for (auto& o : obs) { if (o.life <= 0) continue; const Def& d = *o.d; float dx = hdx, dy = hdy; const Ent* O = &P;
        if (o.pup) { const hdm::Obj* h = hdm::byId(o.pup); if (!h) { o.life = 0; continue; } float prev = o.life; if (o.born) { o.born = false; emitParts(o, 'c', P_BORN, 0, 0, o.x, o.y); } else o.age++;
            o.x = h->x; o.y = h->y; o.dir = h->dir; o.ang = h->ang; o.sx = h->sx; o.sy = h->sy; o.life = fmaxf(h->life, 0.01f); if (o.life < prev) { emitParts(o, 'c', P_TIME, prev, o.life, 0, 0); emitParts(o, 'h', P_TIME, prev, o.life, 0, 0); } continue; }
        if (o.foe) { dx = dy = 0; if (o.own && stuckAlive(S, o.own)) { O = o.own; dx = O->x - o.opx; dy = O->y - o.opy; o.opx = O->x; o.opy = O->y; if (fabsf(dx) > 200 || fabsf(dy) > 200) dx = dy = 0; } else { o.own = nullptr; if (d.follow && !o.born) o.life = 0; } }
        if (d.okill && (o.foe ? !o.own || o.own->dead : P.state == S_DIE)) endAt(o, 1, q);   // OWNER_KILL_DAMAGE
        if (o.born) { o.born = false; if (d.maxn > 0) { int n = 0; for (auto r = obs.rbegin(); r != obs.rend(); ++r) if (r->d == o.d && r->foe == o.foe && r->own == o.own && r->life > 0 && ++n > d.maxn) r->life = 0; }   // MAX_INSTANCE_NUM: some o mais antigo
            emitParts(o, 'c', P_BORN, 0, 0, o.x, o.y); for (auto& a : d.au) if ((a.when & 2) && a.at == o.life) child(o, a, o.x, o.y, nullptr, q); }
        else { o.age++;
            if (o.stuck) { if (o.stuck == &P) { o.x = P.x; o.y = P.y + 50; } else if (stuckAlive(S, o.stuck)) { o.x = o.stuck->x; o.y = o.stuck->y + (o.stuck->type ? o.stuck->type->hpx * 0.5f : 40); if (o.stuck->dead) endAt(o, 1, q); } else o.stuck = nullptr; }
            else if (d.follow || (d.mtrace && o.life > d.mtend)) { o.x += dx; o.y += dy; if (d.follow && o.dir != O->dir && (!o.foe || o.own)) { o.x = O->x - (o.x - O->x); o.dir = O->dir; } } else { if (d.ptx) o.x += dx; if (d.pty) o.y += dy; }
            float mx = 0, my = 0; if (d.gm.cond > 0 && !o.stuck) guide(S, P, o, O, mx, my, q);
            else { float vx = (o.hitNow && d.cvx != 0 ? d.cvx : o.vx) / 55, vy = (o.hitNow && d.cvy != 0 ? d.cvy : o.vy) / 55;   // CRASH_SPEED vale enquanto esta acertando
                if (o.angmove) { float V = hypotf(vx, vy), a = o.ang + (V > 0 ? acosf(fminf(1, fmaxf(-1, vx / V))) : 0); vx = V * cosf(a); vy = V * sinf(a); } mx = o.dir * vx; my = vy; }
            o.ang += o.dang;
            if (o.g != 0) { float el = d.dl != 0 ? fmaxf(0, (o.life0 - o.life) / fabsf(d.dl)) : o.age; o.vg = d.acc ? o.vg + o.g / 3025 : o.g / 3025 * el; my -= o.vg; }   // queda: G x ticks de vida; IS_ACCGRAVITY acumula e zera no chao
            float ny = o.y + my, off = d.gbox ? o.sy : 0; o.x += mx; o.vx *= d.decx; o.vy *= d.decy; o.sx *= o.ds; o.sy *= o.ds;
            if (my < 0 && !(d.br.on && d.br.noground) && (d.nogr <= 0 || o.life <= d.nogr) && !o.ground) { float g = groundUnder(S, o.x, o.y - off, false);
                bool ga = false; for (auto& a : d.au) if (a.when & 0x24) ga = true; bool care = d.gstop || d.gend || ga; for (auto& t : d.tr) if (t.type == 'g') care = true;
                if (care && g > -1e8f && ny - off <= g) { ny = o.y = g + off; o.ground = true; o.vg = 0; trig(o, 'g'); emitParts(o, 'h', P_HIT, 0, 0, o.x, g); if (d.gstop) { o.vx = o.vy = o.g = 0; o.angmove = false; }
                    autos(o, 0x24, o.x, g, nullptr, q); if (ga) endAt(o, 1, q); else if (d.gend) endAt(o, 2, q); } }
            o.y = ny; walls(S, o, q); float prev = o.life; o.life += d.dl; timed(o, prev, o.life, q); if (d.shakeat >= 0 && o.life <= d.shakeat && prev > d.shakeat) quake = fmaxf(quake, d.shake); }
        { static const char* dbg = getenv("GCTEST_OBJDBG"); if (dbg) for (auto& m : S.mobs) if (!m.gone) { fprintf(stderr, "OBJ %s life=%.0f x=%.0f y=%.0f sx=%.0f sy=%.0f hit=%d touch=%d cs=%.0f ce=%.0f | heroi %.0f %.0f alvo %.0f %.0f dead=%d\n", d.name.c_str(), o.life, o.x, o.y, o.sx, o.sy, o.hit, d.touch, d.cs, d.ce, P.x, P.y, m.x, m.y, m.dead); break; } }
        if (o.life > 0) trig(o, 't');
        if (!o.foe && d.udep && (curSlot != o.slot || atkSerial != o.serial)) o.life = 0; if (!o.foe && d.hide && o.life > 0) hideOwner = true;
        if (o.x < -400 || o.x > S.worldW + 400) o.life = 0;
        if (!o.hit || o.life <= 0 || o.life > d.cs || o.life < d.ce) continue; float bx, by; box(o, bx, by);
        if (o.foe) { if (!d.ptouch || P.state == S_DIE || P.invul > 0 || !pulse(o)) continue; o.hitNow = false;
            if (fabsf(P.x - o.x) > bx + 20 || o.y + by < P.y || o.y - by > P.y + PLAYER_PX || !mayHit(o, &P, d.hitp)) continue;
            o.hitNow = true; hitFirst = o.done.empty(); o.done.insert(&P); float cx = fminf(fmaxf(P.x, o.x - bx), o.x + bx), cy = fminf(fmaxf(P.y + PLAYER_PX * 0.5f, o.y - by), o.y + by);
            if (d.pd > 0) foeCb(d, o); if (d.shake && (d.shakeat < 0 || o.life > d.shakeat)) quake = fmaxf(quake, d.shake);   // EARTH_QUAKE: so quando acerta um jogador
            emitParts(o, 'h', P_HIT, 0, 0, cx, cy); if (d.fhit && !o.stuck) o.stuck = &P; trig(o, 'c'); autos(o, 1, cx, cy, &P, q); if (d.once) endAt(o, 1, q); continue; }
        if (!d.touch || !pulse(o)) continue; o.hitNow = false;
        for (auto& m : S.mobs) { if (m.dead || m.gone) continue; float mw = m.type->wpx * 0.5f; float L0 = o.x - bx, R0 = o.x + bx; if (o.near && (o.vx == 0 || o.age < 3)) { L0 = fminf(L0, o.nearX); R0 = fmaxf(R0, o.nearX); } if (m.x + mw < L0 || m.x - mw > R0 || o.y + by < m.y || o.y - by > m.y + m.type->hpx || !mayHit(o, &m, d.hitn)) continue;
            o.hitNow = true; hitFirst = o.done.empty(); o.done.insert(&m); float cx = fminf(fmaxf(m.x, o.x - bx), o.x + bx), cy = fminf(fmaxf(m.y + m.type->hpx * 0.5f, o.y - by), o.y + by); if (d.dmg > 0) hitCb(m, d, o.slot, o.dir);
            emitParts(o, 'h', P_HIT, 0, 0, cx, cy); if (d.fhit && !o.stuck) o.stuck = &m; trig(o, 'c'); autos(o, 1, cx, cy, &m, q); if (d.once) { endAt(o, 1, q); break; } if (d.one) break; } }
    obs.remove_if([](const Ob& o) { return o.life <= 0; }); for (auto& f : q) f();
}
static std::map<int, Ob> anchors; static std::map<std::pair<int, int>, int> anchorOf;   // [monfx] pontos presos a monstros: (uid, osso) -> id < -1
static const Ob* byId(int id) { if (id == -1) return &heroOb; if (id < -1) { auto a = anchors.find(id); return a == anchors.end() ? nullptr : &a->second; } for (auto& o : obs) if (o.id == id) return &o; return nullptr; }
static void updateTrails(float dt) {   // emissores presos ao objeto
    for (auto& T : trails) { FxInst& I = T.I; const FxDef& d = *I.d; const Ob* o = T.ob ? byId(T.ob) : nullptr; if (o) { I.x = o->x + T.ox; I.y = o->y + T.oy; } bool gone = T.ob && !o; if (T.until > 0 && I.t >= T.until) { I.d = nullptr; continue; } if (gone && T.die) { I.d = nullptr; continue; }
        I.t += dt; int want; if (!d.burst && d.dur <= 0) want = o ? std::min(1 + (int)(I.t * d.rate), (int)d.count * (1 + (int)(I.t / fmaxf(d.life, 0.02f)))) : T.ob ? I.emitted : (int)d.count;   /* preso a algo: nasce no ritmo de emitrate, com no maximo numparticles vivas */ else { want = d.dur > 0 && I.t > d.dur + dt ? I.emitted : 1 + (int)(I.t * d.rate); if (d.burst) want = std::min(want, d.kill); want = std::min(want, (int)d.count * (1 + (int)(I.t / fmaxf(d.life, 0.01f)))); }
        for (; I.emitted < want && parts.size() + glued.size() < 800; I.emitted++) { Particle p{&d, I.x + I.dir * (d.ex + (frand() * 2 - 1) * d.erx), I.y + d.ey + (frand() * 2 - 1) * d.ery, I.dir * (d.vx + (frand() * 2 - 1) * d.spread), d.vy + (frand() * 2 - 1) * d.spready, 0, d.life, d.rot + (frand() * 2 - 1) * d.rotr, d.rot1, I.dir};
            if (T.stick && o) glued.push_back({p, T.ob, p.x - o->x, p.y - o->y, T.die}); else parts.push_back(p); }
        if (d.burst ? (I.emitted >= d.kill || (d.dur > 0 && I.t > d.dur) || I.t > 10) : d.dur > 0 ? I.t > d.dur : (!o && I.t > 0.05f)) I.d = nullptr; if (gone || (T.ob == -1 && d.dur <= 0 && I.t > fmaxf(d.life, 0.05f))) I.d = nullptr; }
    trails.remove_if([](const Trail& t) { return !t.I.d; });
    for (auto& g : glued) { Particle& p = g.p; const Ob* o = byId(g.ob); float sx, sy; fxStep(p, dt, sx, sy); g.dx += sx; g.dy += sy; if (o) { p.x = o->x + g.dx; p.y = o->y + g.dy; } else if (g.die) p.age = p.life; }
    glued.remove_if([](const Glue& g) { return g.p.age >= g.p.life; });
}
template <class F, class G> static void update(float dt, Stage& S, Ent& P, int curSlot, F&& cb, G&& foeCb) { if (dt <= 0) return; heroOb.x = P.x; heroOb.y = P.y; acc += dt * 55; int n = 0; while (acc >= 1 && n++ < 6) { acc -= 1; tick(S, P, curSlot, cb, foeCb); } if (acc > 6) acc = 0; updateTrails(dt); quake = fmaxf(0, quake - dt * 30); }
static void reset() { hdm::reset(); obs.clear(); trails.clear(); glued.clear(); anchors.clear(); anchorOf.clear(); hideOwner = false; quake = 0; }
static Model* meshOf(const Def* cd) { Def& d = *const_cast<Def*>(cd); if (d.ml) return d.model; d.ml = true; if (d.mesh.empty()) return nullptr; bool own = d.mesh[0] == '@'; std::string k = own ? d.mesh.substr(1) : d.mesh, b = root + "/fx/mesh/" + k; auto* m = new Model();
    if (!own) { m->mesh = loadModel(b + ".bin"); m->tex = loadTex(b + ".tex"); if (!m->mesh.nidx) { delete m; return nullptr; } } m->mesh.cpu.clear(); m->scale = d.mscale; for (int i = 0; i < 8; i++) { Anim a = loadAnim(b + "_" + std::to_string(i) + ".bin"); if (!a.nframes && i) break; d.an.push_back(a); } d.model = m; return m; }
static const Anim* poseOf(const Ob& o, int& fr) { const Def& d = *o.d; if (d.an.empty()) return nullptr; int idx = 0; float st = d.life; for (auto& q : d.manim) if (o.life <= q.first) { idx = q.second; st = fminf(d.life, q.first); } if (idx >= (int)d.an.size() || !d.an[idx].nframes) return nullptr; const Anim& a = d.an[idx]; fr = std::min(std::max(0, int((st - o.life) / fmaxf(0.01f, fabsf(d.dl)))), a.nframes - 1); return &a; }
static void drawSprites(float camX, float camY) {
    for (auto& o : obs) { Def& d = *const_cast<Def*>(o.d); if (d.tex.empty() || o.born || o.age < d.texdelay) continue; if (!d.tl) { d.tl = true; d.t = loadTex(root + "/fx/" + d.tex); } if (!d.t.id || o.sx < 0.5f) continue;
        float a = d.noalpha ? 1 : fminf(1, d.life >= 200 ? o.life / 200 : o.life / fmaxf(1, d.life) * 1.5f), r = o.ang, co = cosf(r), si = sinf(r), w = o.sx * 2, h = fabsf(o.sy) * 2, dx = o.dir; int row = d.rows > 1 ? int(o.age / 3) % d.rows : 0;
        glBlendFunc(GL_SRC_ALPHA, d.add ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA); float ux = co * w * dx, uy = si * w, vx = -si * h * dx, vy = co * h, cx = o.x - camX, cy = o.y - camY;
        float m[16] = {2 * ux / W, 2 * uy / H, 0, 0, 2 * vx / W, 2 * vy / H, 0, 0, 0, 0, 1, 0, 2 * (cx - (ux + vx) / 2) / W - 1, 2 * (cy - (uy + vy) / 2) / H - 1, 0.99f, 1};
        glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, 0, float(row) / d.rows, 1, 1.f / d.rows); glUniform4f(fTint, 1, 1, 1, a); bindTex(d.t.id); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    if (!glued.empty()) { static std::vector<Particle> sv; sv.swap(parts); parts.clear(); for (auto& g : glued) parts.push_back(g.p); drawFx(camX, camY); parts.swap(sv); sv.clear(); }
}
}
