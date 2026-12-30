// Golpes cujo comportamento nao esta nos scripts (familia CHardDamage* do executavel): so LOGICA, sem desenho nem dependencia da engine.
// Numeros (vida, caixa, velocidade, dano) vem de fx/dmgobj.txt; aqui ficam apenas as regras. px, y para cima, 55 ticks/s, 1 u = 320 px. [EST] = estimado.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>
namespace hdm {
constexpr float U = 320, TK = 55;
enum Kind { NONE, METEO, WINDBLADE, BIGMETEO, METEO_READY, BOLT_READY, BOLT, GEN1, GEN2, STONE, STONE_DOT, STONE_BODY, ICESTRIKE, STAR, HOMING, RETURN_MP, GORGOS, ARC, ARC_LIMIT, CURSOR, GUIDE, BEAD, SUCKER, BALL, POT };
enum Status { ST_NONE = 0, ST_STONE = 2, ST_SHOCK = 3, ST_ICE = 4 };   // numeros do executavel; nomes [EST]
struct Auto { std::string dt; float x, y; int when; };
struct Def { std::string name; Kind kind = NONE; float life = 255, dl = -1, sx = 0, sy = 0, x = 0, y = 0, vx = 0, vy = 0, ang = 0, dang = 0, ds = 1, dmg = 0, kx = 0, ky = 0, cs = 1e9f, ce = 0; int react = 0, rehit = 0; bool hit = false, follow = false, once = false, onehit = false; std::vector<Auto> au; };
struct Mob { int id, type; float x, y, w, h; bool ok = true, held = false; };   // x = centro, y = pes; type = id original do monstro; ok = vivo e atingivel; held = preso/agarrado
struct Env { float worldW = 0, worldH = 0, hx = 0, hy = 0, dir = 1, aim = 0; int frame = 0; bool left = false, right = false, up = false, down = false, attack = false, charged = false, stone = false;
    std::vector<Mob> mobs; std::function<float(float, float)> ground;                       // ground(x, y) = topo do chao sob o ponto, < -1e8 se nao ha
    std::function<bool(float&, float&, float&)> mouth; };                                    // boca do Gorgos (x, y, angulo no referencial da direita); vazio = [EST]
enum EvType { HIT, SPAWN, CREATED, PULL, QUAKE, MP };
struct Ev { EvType type; int obj = 0, mob = -1; std::string dt; float x = 0, y = 0, dir = 1, ang = 0, sx = 0, dmg = 0, kx = 0, ky = 0; int react = 0, status = 0; };   // HIT: dmg em % do ataque, kx/ky px/s. SPAWN: objeto comum (dob::add) em posicao absoluta; ang/sx 0 = os do proprio objeto. PULL: kx/ky = velocidade do alvo. MP: dmg = barras
struct Obj { int id; const Def* d; float x, y, dir, life, ang, vx, vy, sx, sy, ang0, turned = 0; int age = 0, wait = 0, target = -1, hp = 1; bool picked = false, dead = false, landed = false; std::map<int, float> last; };
static std::map<std::string, Def> defs; static std::list<Obj> objs; static std::vector<Ev> evs; static int nextId = 1, readyN = 0, boltN = 0; static float acc = 0, boltX = 0, boltY = 0;

static bool pre(const std::string& s, const char* p) { return s.compare(0, strlen(p), p) == 0; }
static Kind kindOf(const std::string& n) {
    static const std::map<std::string, Kind> K = {{"DT_METEO", METEO}, {"DT_METEO_ICE", METEO}, {"DT_METEO_SHINING", METEO}, {"DT_METEO_LOVE", METEO}, {"DT_METEO_LIFE", METEO}, {"DT_METEO_ELIA", METEO}, {"DT_WIND_BLADE1", WINDBLADE}, {"DT_WIND_BLADE2", WINDBLADE}, {"DT_WIND_BLADE3", WINDBLADE},
        {"DT_ARME4_SPECIAL3_METEO_READY", METEO_READY}, {"DT_ARME4_SPECIAL2_BLACK_READY", BOLT_READY}, {"DT_LIGHTNING_BOLT", BOLT}, {"DT_LIGHTNING_BOLT_BLUE", BOLT}, {"DT_LIGHTNING_GENERATE1", GEN1}, {"DT_LIGHTNING_GENERATE1_BLUE", GEN1}, {"DT_LIGHTNING_GENERATE2", GEN2}, {"DT_LIGHTNING_GENERATE2_BLUE", GEN2},
        {"DT_STONE_CURSE", STONE}, {"DT_ARME_SKILL_STONE_CURSE_LV2_DAMAGE", STONE}, {"DT_ARME3_ICE_STONE_CURSE", STONE}, {"DT_ARME_SKILL_STONECURSE_LV2_MONDAMAGE", STONE_DOT}, {"DT_STONE_BODY", STONE_BODY}, {"DT_STONE_BODY_ICE", STONE_BODY}, {"DT_ARME_SKILL_ICESTRIKE_FREEING_SPACE", ICESTRIKE}, {"DT_ARME_SKILL_ICECIRCULAR_LV2_FREEZING", ICESTRIKE},
        {"DT_MAGIC_STAR", STAR}, {"DT_ARME3_TORNADO3", STAR}, {"DT_ARME_SKILL_BLOODPEST_TRACE_OBJECT", HOMING}, {"DT_ARME_SKILL_BLOODPEST_CATCHED_MP", RETURN_MP}, {"DT_ARME_SKILL_W3_GORGOSFLAME_LV1", GORGOS}, {"DT_ARME_SKILL_W3_GORGOSFLAME_LV2", GORGOS},
        {"DT_ARME3_FIRESPOT", ARC_LIMIT}, {"DT_RYAN3_SEED", ARC_LIMIT}, {"DT_ARME3_ICEBOLT1", ARC}, {"DT_ARME3_ICEBOLT2", ARC}, {"DT_ARME3_ICEBOLT3", ARC}, {"DT_MARI2_BUILD_LV2_BIG_MISSILE", ARC},
        {"DT_SKILL_MAGIC_MISSILE_READY", CURSOR}, {"DT_MARI1_SPECIAL3_TYPE_C_READY", CURSOR}, {"DT_BEIGAS1_SPECIAL_TYPE2_LV3_READY", CURSOR}, {"DT_BEIGAS1_SPECIAL_TYPE3_LV1_GUIDE_BALL", GUIDE}, {"DT_MARI2_CHARGE_2", BEAD},
        {"DT_JIN4_SP3_DMG_1", SUCKER}, {"DT_JIN4_BURNNING_SP3_DMG_1", SUCKER}, {"DT_JIN4_BURNNING_SP3_DMG_3", SUCKER}, {"DT_JIN4_ENERGY_BALL", BALL}, {"DT_SKILL_LAS_TRADWARM_POT", POT}};
    auto i = K.find(n); if (i != K.end()) return i->second; const char* b = "DT_ARME4_SPECIAL3_BLACK"; if (!pre(n, b)) return NONE;
    std::string r = n.substr(strlen(b)); if (!r.empty() && r[0] == '5') r = r.substr(1); return r.empty() || (r[0] == '_' && !pre(r, "_BOOM")) ? BIGMETEO : NONE; }   // BLACK2..4 sao so enfeite
static bool load(const std::string& root) {
    FILE* f = fopen((root + "/fx/dmgobj.txt").c_str(), "r"); if (!f) return false; static char l[8192]; defs.clear();
    while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string k, n, w, c; is >> k >> n; if (k != "obj" && k != "obja") continue; std::map<std::string, float> v; while (is >> w) { size_t e = w.find('='); if (e == std::string::npos) { if (c.empty()) c = w; } else v[w.substr(0, e)] = (float)atof(w.c_str() + e + 1); }
        auto g = [&](const char* q, float d = 0) { auto i = v.find(q); return i == v.end() ? d : i->second; }; Def& d = defs[n];
        if (k == "obja") { d.au.push_back({c, g("x"), g("y"), (int)g("when", 1)}); continue; }
        d.name = n; d.kind = kindOf(n); d.life = g("life", 255); d.dl = g("dl", -1); d.sx = g("sx"); d.sy = g("sy"); d.x = g("x"); d.y = g("y"); d.vx = g("vx"); d.vy = g("vy"); d.ang = g("ang"); d.dang = g("dang"); d.ds = g("ds", 1); d.dmg = g("dmg"); d.kx = g("kx"); d.ky = g("ky"); d.cs = g("cs", 1e9f); d.ce = g("ce");
        d.react = (int)g("react"); d.rehit = (int)g("rehit"); d.hit = g("hit") > 0; d.follow = g("follow") > 0; d.once = g("once") > 0; d.onehit = g("onehit") > 0; }
    fclose(f); return true; }
static const Def* find(const std::string& n) { auto i = defs.find(n); return i == defs.end() || i->second.name.empty() ? nullptr : &i->second; }
static bool handles(const std::string& n) { const Def* d = find(n); return d && d->kind != NONE; }
static Obj* byId(int id) { for (auto& o : objs) if (o.id == id) return &o; return nullptr; }

static Obj* put(const Def* d, float x, float y, float dir, float ang) {
    if (objs.size() >= 200) return nullptr; Obj o{}; o.id = nextId++; o.d = d; o.x = x; o.y = y; o.dir = dir; o.life = d->life; o.ang = o.ang0 = ang; o.vx = d->vx / TK; o.vy = d->vy / TK; o.sx = d->sx; o.sy = d->sy; o.hp = 1; objs.push_back(o);
    Ev e{CREATED}; e.obj = o.id; e.dt = d->name; e.x = x; e.y = y; e.dir = dir; e.ang = ang; evs.push_back(e); return &objs.back(); }
// filho em posicao absoluta: tratado aqui se tiver regra propria, senao vira SPAWN para o modulo de objetos comum
static void child(const std::string& n, float x, float y, float dir, float ang = 0, float sx = 0) { const Def* d = find(n); if (!d) return; if (d->kind != NONE) { if (Obj* o = put(d, x, y, dir, ang ? ang : d->ang)) if (sx > 0) o->sx = sx; return; } Ev e{SPAWN}; e.dt = n; e.x = x; e.y = y; e.dir = dir; e.ang = ang; e.sx = sx; evs.push_back(e); }
static std::string suffix(const std::string& n, const char* base) { std::string s = n.substr(strlen(base)); if (!s.empty() && s[0] >= '0' && s[0] <= '9') s = s.substr(1); return s; }
static void childV(const std::string& base, const std::string& suf, float x, float y, float dir) { child(find(base + suf) ? base + suf : base, x, y, dir); }   // variante do elemento, senao a comum

// create: chamar no quadro em que o script faz AddDamage(dt). false = o golpe nao tem regra propria (usar o modulo comum)
static bool create(const std::string& n, const Env& E, float ox = 0, float oy = 0) {
    const Def* d = find(n); if (!d || d->kind == NONE) return false; float x = E.hx + E.dir * (d->x + ox), y = E.hy + d->y + oy, a = d->ang; int f = E.frame;
    switch (d->kind) {
    case METEO: if (f >= 70) { x -= E.dir * (f - 70) * 0.5f * U; y += (f - 70) * 0.25f * U; } else { x -= E.dir * (f - 64) * 0.6f * U; y += (f - 64) * 0.2f * U; } break;   // duas passadas: quadros 60-69 e 71-84 do especial
    case METEO_READY: { static const float T[9][3] = {{-2.6f, 2, 10}, {-1.8f, 2, 30}, {-1, 2, 50}, {-0.2f, 2, 40}, {0.6f, 2, 20}, {-2.4f, 3, 15}, {-1.6f, 3, 35}, {-0.8f, 3, 45}, {0, 3, 25}};   // quadros 65..73: x, y (u) e espera (ticks)
        int i = f >= 65 && f <= 73 ? f - 65 : readyN % 9; readyN = i + 1; if (Obj* o = put(d, E.hx + E.dir * T[i][0] * U, E.hy + T[i][1] * U, E.dir, 0)) o->wait = (int)T[i][2]; return true; }
    case BOLT_READY: { static const float X[5] = {-0.4f, 0.4f, -0.25f, 0.25f, 0}, Y[5] = {0.48f, 0.48f, 0.55f, 0.55f, 0.58f}; if (f == 16 && boltN != 1) boltN = 0; if (!boltN) { boltX = E.hx; boltY = E.hy; } boltN++;   // 5 colunas em volta da posicao do 1o disparo
        int i = boltN > 4 ? 0 : boltN; if (Obj* o = put(d, boltX + (X[i] + 0.1f * E.dir) * U, boltY + Y[i] * U, E.dir, 0)) o->wait = 7; if (boltN > 4) boltN = 0; return true; }
    case BOLT: { float c = cosf(E.aim), s = sinf(E.aim); x += E.dir * (c - 1) * 0.57f * U; y += s * 0.57f * U;   // corrente: um segmento por unidade ate sair do mapa
        for (int i = 0; i < 40 && x > 0 && y > 0 && x < E.worldW && y < E.worldH + U; i++) { put(d, x, y, E.dir, E.aim); x += E.dir * c * U; y += s * U; } return true; }
    case GEN1: x += E.dir * (cosf(E.aim) * 0.15f - 0.01f) * U; y += (sinf(E.aim) * 0.09f - 0.03f) * U; a = E.aim; break;
    case POT: put(d, x, y, 1, a); return true;   // o pote sempre nasce virado para a direita
    default: break; }
    put(d, x, y, E.dir, a); return true; }

static bool touches(const Obj& o, const Mob& m) { float bx = o.sx, by = fabsf(o.sy); if (o.ang != 0 && o.d->kind != STAR) { float c = fabsf(cosf(o.ang)), s = fabsf(sinf(o.ang)), a = bx * c + by * s; by = bx * s + by * c; bx = a; } return fabsf(m.x - o.x) <= bx + m.w * 0.5f && o.y + by >= m.y && o.y - by <= m.y + m.h; }
static const Mob* mobOf(const Env& E, int id) { for (auto& m : E.mobs) if (m.id == id) return m.ok ? &m : nullptr; return nullptr; }
static float armor(Kind k, int t) { static const std::set<int> A = {0x76, 0xa8, 0xa3, 0xad, 0xb1, 0xb2}, B = {0xce, 0xcf, 0xd0, 0x18}; return (k == METEO || k == BIGMETEO || k == WINDBLADE) && (A.count(t) || (k == BIGMETEO && B.count(t))) ? 0.125f : 1; }   // estes monstros sofrem 1/8 dos meteoros
static bool inGround(const Env& E, const Obj& o, float& g) { if (!E.ground) return false; g = E.ground(o.x, o.y + 0.5f * U); return g > -1e8f && o.y <= g; }   // folga de 0,5 u [EST]: o original testa "dentro do solo"
static void arc(Obj& o, float limit) {   // o vetor velocidade gira com o angulo do objeto
    float v = hypotf(o.vx, o.vy); if (v <= 0) return; float ph = acosf(o.vx / v); o.x += o.dir * cosf(o.ang + ph) * v; if (limit <= 0 || o.turned < limit) { o.ang += o.d->dang; o.turned += fabsf(o.d->dang); } o.y += sinf(o.ang + ph) * v; }
static void seek(Obj& o, float tx, float ty) {   // passo cheio no eixo mais distante, dividido pela razao arredondada no outro
    float dx = fabsf(tx - o.x), dy = fabsf(ty - o.y), qx = 1, qy = 1; if (dx > dy) qy = dy > 0 ? floorf(dx / dy + 0.5f) : 1e9f; else if (dy > dx) qx = dx > 0 ? floorf(dy / dx + 0.5f) : 1e9f; o.x += (tx > o.x ? 1 : -1) * o.vx / qx; o.y += (ty > o.y ? 1 : -1) * o.vy / qy; }
static void quakeEv(const Obj& o) { Ev e{QUAKE}; e.obj = o.id; e.x = o.x; e.y = o.y; e.dmg = 5; evs.push_back(e); }   // 5 no executavel para o meteoro grande; [EST] nos demais

static void collide(Obj& o, const Env& E) {
    const Def& d = *o.d; Kind k = d.kind; float dmg = d.dmg, ce = d.ce; int st = ST_NONE;
    if (k == GEN1 || k == GEN2) { ce = 141; st = ST_SHOCK; dmg = k == GEN1 ? 0 : 2; }   // valores fixos no executavel (ignoram os 22/20 do script)
    else if (k == BOLT) st = ST_SHOCK; else if (k == STONE) st = d.name == "DT_ARME3_ICE_STONE_CURSE" ? ST_ICE : ST_STONE; else if (k == ICESTRIKE) st = ST_ICE;
    if (!d.hit || o.life <= 0 || o.life > d.cs || o.life < ce || (dmg <= 0 && !st)) return;
    for (auto& m : E.mobs) { if (!m.ok || !touches(o, m)) continue; if (k == HOMING && o.target >= 0 && m.id != o.target) continue;
        if (k == SUCKER) { float r = o.sx > 0 ? fabsf(o.x - m.x) / (o.sx / 4) : 1; Ev p{PULL}; p.obj = o.id; p.mob = m.id; p.kx = (o.x > m.x ? 1 : -1) * fabsf(d.kx) * fminf(1, r); p.ky = m.y + o.sy * 0.5f < o.y && !m.held ? (o.y + 0.1f * U - m.y) * 0.02f * TK : 0; evs.push_back(p); }   // puxa a cada tick [EST: cadencia]
        auto l = o.last.find(m.id); if (l != o.last.end() && (d.rehit <= 0 || l->second - o.life < d.rehit)) continue; if (d.onehit && k != ICESTRIKE && !o.last.empty() && d.rehit <= 0 && k == HOMING) continue; o.last[m.id] = o.life;
        Ev e{HIT}; e.obj = o.id; e.mob = m.id; e.dt = d.name; e.x = fminf(fmaxf(m.x, o.x - o.sx), o.x + o.sx); e.y = m.y + m.h * 0.5f; e.dir = o.dir; e.dmg = dmg * armor(k, m.type); e.kx = d.kx; e.ky = d.ky; e.react = d.react; e.status = st; evs.push_back(e);
        if (d.name == "DT_ARME_SKILL_STONE_CURSE_LV2_DAMAGE") if (const Def* q = find("DT_ARME_SKILL_STONECURSE_LV2_MONDAMAGE")) if (Obj* n = put(q, m.x, m.y, o.dir, 0)) n->target = m.id;   // dano continuo preso ao petrificado
        for (auto& a : d.au) if (a.when & 1) child(a.dt, e.x + o.dir * a.x, e.y + a.y, o.dir);
        if (d.once || k == HOMING) { o.life = 0; break; } } }

static void step(Obj& o, const Env& E, float mvx, float mvy) {
    const Def& d = *o.d; float g; o.age++; if (d.follow) { o.x += mvx; o.y += mvy; if (o.dir != E.dir) { o.x = 2 * E.hx - o.x; o.dir = E.dir; } }
    switch (d.kind) {
    case ARC: arc(o, 0); break;
    case ARC_LIMIT: arc(o, 2.44f); break;
    case HOMING: { if (!o.picked) { o.picked = true; float b = 1e18f; for (auto& m : E.mobs) if (m.ok) { float q = (m.x - o.x) * (m.x - o.x) + (m.y - o.y) * (m.y - o.y); if (q < b) { b = q; o.target = m.id; } } }   // escolhe o mais proximo uma unica vez
        const Mob* m = mobOf(E, o.target); if (!m) { o.life = 0; return; } seek(o, m->x, m->y + 0.1f * U); break; }
    case RETURN_MP: seek(o, E.hx, E.hy + 0.1f * U); if (fabsf(E.hx - o.x) <= 0.05f * U && fabsf(E.hy + 0.1f * U - o.y) <= 0.05f * U) { Ev e{MP}; e.obj = o.id; e.dmg = 0.3f; evs.push_back(e); o.life = 0; return; } break;
    case CURSOR: if (o.life > 111) { o.x += ((int)E.right - (int)E.left) * 0.03f * U; o.y += ((int)E.up - (int)E.down) * 0.03f * U; } break;
    case GUIDE: if (o.life > 1 && o.life < 45 && E.attack && E.frame < 71) { o.life += 5; Ev e{MP}; e.obj = o.id; e.dmg = -0.2f; evs.push_back(e); } o.x += o.dir * o.vx; o.y += o.vy; break;   // cada toque prolonga a esfera e gasta MP; sentido do 0,2 [EST]
    case STONE_DOT: if (const Mob* m = mobOf(E, o.target)) { o.x = m->x; o.y = m->y; } else o.life = 0; break;
    case STONE_BODY: if (!E.stone) o.life = 0; break;
    case BEAD: if (!E.charged) o.life = 0; else if (o.life <= 1) o.life = d.life; break;   // renova enquanto a carga durar [EST: renovacao]
    case BALL: if (o.life < 40) o.vx = 0; o.x += o.dir * o.vx; break;
    case METEO_READY: if (o.age == o.wait) { std::string b = "DT_ARME4_SPECIAL3_BLACK"; child(b + (o.dir > 0 ? "" : "5"), o.x, o.y, o.dir, 0); for (const char* s : {"2", "3", "4"}) child(b + s, o.x, o.y, o.dir); o.life = 0; } return;
    case BOLT_READY: if (o.age == o.wait) { for (const char* s : {"", "_PARTICLE1", "_PARTICLE2"}) child(std::string("DT_ARME4_SPECIAL2_BLACK") + s, o.x, o.y, o.dir); o.life = 0; } return;
    case GORGOS: { bool one = d.name.back() == '1'; if (one ? o.age >= 80 && o.age <= 160 : o.age >= 50 && o.age <= 105) { float x = o.x + o.dir * 0.52f * U, y = o.y + 0.88f * U, a = -0.55f; if (E.mouth) E.mouth(x, y, a);   // boca sem osso: posicao e angulo [EST]
            auto r = [] { return 0.5f - (float)rand() / RAND_MAX; }; const char* n = one ? "DT_ARME_SKILL_GORGOSFLAME_LV1_BREATH" : "DT_ARME_SKILL_GORGOSFLAME_BREATH"; const Def *b = find(n), *q = find("DT_DRAGON_BREATH_DECO"); float s = one ? 1 : 0;
            if (b) child(n, x, y, one ? o.dir : -o.dir, one ? a + r() * 0.09f : b->ang, b->sx + r() * 0.06f * U); if (q) child(q->name, x, y, o.dir, s * (a + r()), q->sx + r() * 0.18f * U);   // nivel 2: nasce virada, com o angulo do proprio objeto (3,14)
            } break; }
    default: o.x += o.dir * o.vx; o.y += o.vy; o.ang += d.dang; }
    o.sx *= d.ds; o.sy *= d.ds; if (d.name == "DT_MAGIC_STAR" && o.sx > 0.4f * U) { o.sy *= 0.4f * U / o.sx; o.sx = 0.4f * U; }
    bool land = (d.kind == METEO && o.life < 200) || (d.kind == WINDBLADE && o.life < 245) || (d.kind == BIGMETEO && o.life < 155);   // antes disso atravessa plataformas
    if (land && !o.landed && inGround(E, o, g)) { o.landed = true; quakeEv(o); o.life = fminf(o.life, -2 * d.dl); float y = fmaxf(o.y, g);   // y preso a superficie [EST]
        if (d.kind == METEO) childV("DT_METEO_CRASH_WAVE", suffix(d.name, "DT_METEO"), o.x, y, o.dir);
        else if (d.kind == WINDBLADE) child("DT_WIND_BLADE_CRASH_WAVE_ICE", o.x + o.dir * 0.3f * U, y, o.dir);
        else { std::string s = suffix(d.name, "DT_ARME4_SPECIAL3_BLACK"), b = "DT_ARME4_SPECIAL3_BLACK_BOOM"; childV(b + "1", s, o.x, y, o.dir); for (const char* q : {"6", "2", "3", "8"}) childV(b + q, s, o.x, y - 0.2f * U, o.dir); childV(b + (o.dir > 0 ? "4" : "5"), s, o.x, y - 0.2f * U, o.dir); } }
    o.life += d.dl; if (o.x < -2 * U || o.x > E.worldW + 5 * U) o.life = 0; }

static float lastX = 0, lastY = 0;
static void tick(const Env& E) { float mx = E.hx - lastX, my = E.hy - lastY; lastX = E.hx; lastY = E.hy; if (fabsf(mx) > 200 || fabsf(my) > 200) mx = my = 0;
    std::vector<Obj*> now; for (auto& o : objs) now.push_back(&o); for (Obj* o : now) { collide(*o, E); if (o->life > 0) step(*o, E, mx, my); if (o->d->kind == POT && o->life < 1490) { float g = E.ground ? E.ground(o->x, o->y + fabsf(o->vy) + 2) : -1e9f; if (g > -1e8f && o->y <= g) { o->y = g; o->vy = 0; } } /* [golpes] o pote pousa e espera */ if (o->life <= 0) o->dead = true; }   // filhos so andam no tick seguinte
    objs.remove_if([](const Obj& o) { return o.dead; }); }
static void update(float dt, const Env& E) { acc += dt * TK; int n = 0; while (acc >= 1 && n++ < 6) { acc -= 1; tick(E); } if (acc > 6) acc = 0; }
static std::vector<Ev> take() { std::vector<Ev> r; r.swap(evs); return r; }   // acertos e demais eventos desde a ultima chamada
static bool strike(float x, float y, float w, float h) { bool any = false; for (auto& o : objs) if (o.d->kind == POT && !o.dead && o.life <= 1490 && fabsf(x - o.x) <= w * 0.5f + o.sx && y <= o.y + o.sy && y + h >= o.y - o.sy && --o.hp <= 0) { child("DT_SKILL_LAS_TRADWARM_BOMB", o.x, o.y, o.dir); o.life = 0; o.dead = true; any = true; } return any; }   // ataque do heroi quebra o pote (x = centro, y = base)
static void reset() { objs.clear(); evs.clear(); acc = 0; readyN = boltN = 0; }
}
