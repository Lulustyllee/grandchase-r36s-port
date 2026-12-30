// modes.h - modos de um jogador fora do mapa: Portal Dimensional (dungeon infinita) e Cruzada de Monstros. Sem SDL/GL.
// Dados: <root>/modos/modos.txt e mons.txt (tools/modos_export.py). Regras em docs/exe_modos.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
namespace modes {
struct Group { int lv = 1; std::vector<int> mon; std::vector<std::pair<int, int>> rate; bool one = true; };
struct Inf { int id = 0, lv = 1, req = -1, maxn = 6, bossRank = 7; float total = 1, dec = 0, hit = 0, regen = 20, wait = 18, minT = 120, maxT = 240; std::string slug, name; std::vector<std::string> maps; std::vector<int> ini; Group rank[8], boss[8]; };
struct Cruz { int mon = 0, lv = 1; float exp = 0, gp = 0; std::vector<int> extra; std::string map, slug; };
struct Mon { int id = 0; std::string slug, dir, name; float esc = 1, w = 70, h = 120, wexp = 1, watk = 1, wvit = 1, pct = 15, speed = 80, range = 100, sight = 300, cool = 3, defN = 0, defS = 0, shadow = 0.7f; bool fly = false; };
struct Lv { float atk = 1, vit = 1, exp = 0; };
struct Rec { int bosses = 0, kills = 0, time = 0, rank = 0, score = 0; };
inline std::vector<Inf> infs; inline std::vector<Cruz> cruz; inline std::map<int, Mon> mons; inline std::map<int, Lv> lvs; inline std::map<std::string, Rec> best; inline std::map<int, std::string> msgs;
inline std::string field(const char* l, const char* k) { std::string q = std::string(" ") + k + "="; const char* p = strstr(l, q.c_str()); if (!p) return ""; p += q.size(); const char* e = strcmp(k, "nome") ? strpbrk(p, " \n") : strchr(p, '\n'); return e ? std::string(p, e) : p; }
inline float num(const char* l, const char* k, float d = 0) { auto s = field(l, k); return s.empty() ? d : (float)atof(s.c_str()); }
inline std::vector<int> list(const std::string& s) { std::vector<int> r; for (const char* p = s.c_str(); *p;) { if (*p >= '0' && *p <= '9') r.push_back((int)strtol(p, const_cast<char**>(&p), 10)); else p++; } return r; }
inline void load(const std::string& root) {
    infs.clear(); cruz.clear(); char l[2048], a[256];
    if (FILE* f = fopen((root + "/modos/modos.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { int n = 0, r = 0;
            if (sscanf(l, "inf %d", &n) == 1) { Inf q; q.id = (int)num(l, "id"); q.lv = (int)num(l, "lv"); q.req = (int)num(l, "req", -1); q.total = num(l, "total", 1); q.dec = num(l, "dec"); q.hit = num(l, "hit"); q.regen = num(l, "regen", 20); q.wait = num(l, "wait", 18); q.minT = num(l, "min", 120); q.maxT = num(l, "max", 240); q.bossRank = (int)num(l, "bossrank", 7); q.slug = field(l, "slug"); q.name = field(l, "nome"); infs.push_back(q); }
            else if (sscanf(l, "cruz %d", &n) == 1) { Cruz c; c.mon = (int)num(l, "mon"); c.lv = (int)num(l, "lv", 1); c.exp = num(l, "exp"); c.gp = num(l, "gp"); c.extra = list(field(l, "junto")); c.map = field(l, "mapa"); char b[32]; snprintf(b, sizeof b, "cruzada_%02d", n); c.slug = b; cruz.push_back(c); }
            else if (sscanf(l, "msg %d", &n) == 1) { const char* p = strchr(l + 4, ' '); std::string s = p ? p + 1 : ""; while (!s.empty() && s.back() < ' ' && s.back() >= 0) s.pop_back(); msgs[n] = s; }
            else if (infs.empty()) continue;
            else if (sscanf(l, "maxn %d %d", &n, &r) == 2) infs.back().maxn = r;
            else if (sscanf(l, "mapa %d %255s", &n, a) == 2) infs.back().maps.push_back(a);
            else if (sscanf(l, "ini %d %255s", &n, a) == 2) infs.back().ini = list(a);
            else if (sscanf(l, "rank %d %d", &n, &r) == 2 && r >= 0 && r < 8) { Group& g = infs.back().rank[r]; g.lv = (int)num(l, "lv", 1); g.mon = list(field(l, "mon")); auto t = list(field(l, "taxa")); for (size_t i = 0; i + 1 < t.size(); i += 2) g.rate.push_back({t[i], t[i + 1]}); }
            else if (sscanf(l, "chefe %d %d", &n, &r) == 2 && r >= 0 && r < 8) { Group& g = infs.back().boss[r]; g.lv = (int)num(l, "lv", 1); g.one = num(l, "um", 1) > 0; g.mon = list(field(l, "mon")); } } fclose(f); }
    if (FILE* f = fopen((root + "/modos/mons.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { int n = 0; Lv v; char s[128], d[32];
            if (sscanf(l, "nv %d %f %f %f", &n, &v.atk, &v.vit, &v.exp) == 4) lvs[n] = v;
            else if (sscanf(l, "mon %d %127s %31s", &n, s, d) == 3) { Mon m; m.id = n; m.slug = s; m.dir = d; m.esc = num(l, "esc", 1); m.w = num(l, "larg", 70); m.h = num(l, "alt", 120); m.wexp = num(l, "wexp", 1); m.watk = num(l, "watk", 1); m.wvit = num(l, "wvit", 1); m.pct = num(l, "pct", 15); m.speed = num(l, "vel", 80); m.range = num(l, "alc", 100); m.sight = num(l, "visao", 300); m.cool = num(l, "rec", 3); m.fly = num(l, "voa") > 0; m.defN = num(l, "defn"); m.defS = num(l, "defs"); m.shadow = num(l, "sombra", 0.7f); m.name = field(l, "nome"); mons[n] = m; } } fclose(f); }
}
inline Lv level(int lv) { auto i = lvs.upper_bound(lv); if (i == lvs.begin()) return Lv(); return (--i)->second; }
inline std::string base(const std::string& p) { size_t u = p.find_last_of('/'); return u == std::string::npos ? p : p.substr(u + 1); }
inline const Inf* infOf(const std::string& p) { auto b = base(p); for (auto& q : infs) if (q.slug == b) return &q; return nullptr; }
inline const Cruz* cruzOf(const std::string& p) { auto b = base(p); for (auto& q : cruz) if (q.slug == b) return &q; return nullptr; }
inline bool find(const std::string& p) { return infOf(p) || cruzOf(p); }
inline int reqOf(int id) { for (auto& q : infs) if (q.id == id) return q.req; return -1; }
inline std::string mmss(int s) { char b[24]; snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); return b; }
inline const char* rankName(int r) { static const char* n[] = {"F", "E", "D", "C", "B", "A", "S", "SS"}; return n[std::max(0, std::min(7, r))]; }
inline std::string recText(const std::string& slug) { auto b = best.find(base(slug)); if (b == best.end()) return "nenhum ainda"; const Rec& r = b->second; if (cruzOf(slug)) return "vencida em " + mmss(r.time); return std::to_string(r.bosses) + (r.bosses == 1 ? " chefe, " : " chefes, ") + std::to_string(r.kills) + " abates, " + mmss(r.time) + ", rank " + rankName(r.rank); }

// Pontuacao da sala: sobe com o dano causado, cai com o tempo e com o dano recebido. O rank e a fatia do total.
struct Score { float v = 0, total = 1; static constexpr float LIM[7] = {.0419152f, .096405f, .167242f, .259329f, .379043f, .534672f, .736988f}, HURT[8] = {.1594f, .2693f, .4552f, .8008f, 1, 1, 1, 1};
    void reset(float t) { total = t; v = t * .213286f; } int rank() const { int r = 0; while (r < 7 && v >= total * LIM[r]) r++; return r; } void add(float d) { v = std::max(0.f, std::min(total, v + d)); }
    void hurt(float d, float k) { add(-d * k * HURT[rank()]); } };

struct Host { std::function<void(int, int, bool)> spawn;   // monstro, nivel, chefe
    std::function<void()> killNormals, alarm, rest, gateBroken; std::function<void(const std::string&, float)> msg; };
struct Run {
    bool on = false; const Inf* q = nullptr; const Cruz* c = nullptr; Score sc; Rec cur; float t = 0, regenT = 0, rankT = 0, maxT = 0, minT = 0, restT = 0; bool started = false, gate = false, bossUp = false, newRec = false; int gateN = 0; float gateCool = 0, hitFx = 0; float speed = 1;   // speed: so para teste
    static constexpr float START = 550 / 55.f, REST = 1650 / 55.f, GCOOL = 165 / 55.f; static constexpr int GHITS = 40;   // cruzada: o fim so e conferido depois de 1100 quadros
    void begin(const std::string& slug) { *this = Run(); q = infOf(slug); c = cruzOf(slug); on = q || c; if (q) { sc.reset(q->total); gate = true; } if (const char* s = getenv("GCTEST_INFFAST")) speed = std::max(1.f, (float)atof(s)); }
    bool inf() const { return on && q; } int rank() const { return sc.rank(); }
    bool mayEnd() const { if (on && c) return t >= 1100 / 55.f; return !inf() || (started && !gate); }
    bool resting() const { return restT > 0; }
    static int pick(const std::vector<int>& v) { return v.empty() ? -1 : v[rand() % v.size()]; }
    void bosses(Host& h, int grp, int lv) { const Group& g = q->boss[grp]; if (g.one) h.spawn(pick(g.mon), lv, true); else for (int m : g.mon) h.spawn(m, lv, true); regenT = rankT = maxT = 0; bossUp = true; h.alarm(); }
    void refill(Host& h, int normals) { const Group& R = q->rank[rank()]; regenT = 0; for (int k = normals; k < q->maxn; k++) { int s = 0, g = rank(); for (auto& r : R.rate) s += r.second; s = s ? rand() % s : 0; for (auto& r : R.rate) if ((s -= r.second) < 0) { g = std::max(0, std::min(7, r.first)); break; } h.spawn(pick(q->rank[g].mon), R.lv, false); } }
    void damage(float dealt, float taken) { if (!inf()) return; if (dealt > 0) sc.add(dealt); if (taken > 0) sc.hurt(taken, q->hit); }
    bool gateHit() { if (!gate || !started) return false; gateCool = 0; hitFx = 1; if (++gateN >= GHITS) { gate = false; return true; } return false; }
    float gateHp() const { return gate ? 1.f - std::min(39, gateN) / 39.f : 0; }
    void tick(float rdt, int normals, int nb, Host& h) {   // uma vez por quadro
        if (!on) return; float dt = rdt * speed; t += rdt; cur.time = (int)t; if (!q) return;
        if (gateN && (gateCool += rdt) >= GCOOL) { gateN = 0; gateCool = 0; }
        if (!started) { if (t * speed < START) return; started = true; for (int k = 0; k < q->maxn; k++) h.spawn(pick(q->ini), q->lv, false); return; }
        cur.score = std::max(cur.score, (int)sc.v); cur.rank = std::max(cur.rank, rank());
        if (normals + nb > 0) sc.add(-q->dec * .33f * 55 * rdt);
        if (bossUp && nb == 0) { bossUp = false; cur.bosses++; h.killNormals(); regenT = rankT = maxT = 0; minT = q->minT; if (gate) { restT = REST; h.rest(); h.msg(msgs[12963], REST); } return; }
        if (!gate) return;                                              // portao quebrado: nada mais nasce
        if (minT > 0) minT -= dt;
        if (restT > 0) { if ((restT -= dt) <= 0) { restT = 0; refill(h, normals); } return; }
        if (bossUp) return;
        if (minT <= 0) { maxT += dt; rankT = rank() >= q->bossRank ? rankT + dt : 0;
            if (rankT >= q->wait) { bosses(h, rand() % 8, q->rank[rank()].lv); return; }
            if (maxT >= q->maxT) { bosses(h, rank(), q->boss[rank()].lv); return; } }
        if ((regenT += dt) >= q->regen) refill(h, normals);
    }
    bool commit(bool win) {   // guarda a melhor marca; true = recorde novo
        if (!on) return false; std::string s = q ? q->slug : c->slug; auto b = best.find(s); bool better;
        if (c) { if (!win) return false; better = b == best.end() || cur.time < b->second.time; }
        else { if (!cur.kills && !cur.bosses) return false; auto& o = b == best.end() ? cur : b->second; better = b == best.end() || cur.bosses > o.bosses || (cur.bosses == o.bosses && cur.kills > o.kills); }
        if (better) { best[s] = cur; newRec = true; } return better; }
};
inline Run run;
inline void save(FILE* f) { for (auto& b : best) fprintf(f, "modo %s %d %d %d %d %d\n", b.first.c_str(), b.second.bosses, b.second.kills, b.second.time, b.second.rank, b.second.score); }
inline bool loadLine(const char* l) { char s[64]; Rec r; if (sscanf(l, "modo %63s %d %d %d %d %d", s, &r.bosses, &r.kills, &r.time, &r.rank, &r.score) != 6) return false; best[s] = r; return true; }
}
