// Estados especiais dos golpes (veneno, queimadura, atordoar, cegar, lentidao, travar especial...), guiados por fx/status.txt
// (tools/status_export.py). As regras gerais: pulso de dano a cada 3, 5 ou 10 quadros; valor fixo vence o proporcional ao ataque;
// invencivel nao sofre pulso; no monstro vale MAGIC_EFF_TO_MONSTER; UNIQUE_MAGIC_EFF nao renova. [EST] = estimativa nossa.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
namespace stt {
struct Part { std::string fx; float delay, x, y; };
struct Eff { std::string name; bool lock = false, mlock = false, nosp = false, armor = false, keepdie = false, keepstage = false; int every = 0; float dp = 0, ap = 0, dm = 0, am = 0, dmp = 0, walk = 0, run = 0, atk = 0, def = 0, matk = 1, mdef = 1, blind = 0, mstop = 0, mpfix = -1, delay = 0; std::vector<Part> parts; };
struct Src { float t = 0; const Eff *hero = nullptr, *mon = nullptr; bool once = false; int type = 0; };
struct On { const Eff* e; float t, clock, base, partT; };   // base = ataque de quem aplicou
inline std::map<std::string, Eff> effs; inline std::map<std::string, Src> srcs;
inline std::vector<On> hero; inline std::map<int, std::vector<On>> mons;
inline void reset() { hero.clear(); mons.clear(); }
inline void load(const std::string& root) {
    effs.clear(); srcs.clear(); reset(); FILE* f = fopen((root + "/fx/status.txt").c_str(), "r"); if (!f) return; char l[1024];
    while (fgets(l, sizeof l, f)) { std::vector<char*> w; for (char* q = strtok(l, " \r\n"); q; q = strtok(nullptr, " \r\n")) w.push_back(q); if (w.size() < 2) continue;
        auto kv = [&](const char* k, const char* d = nullptr) -> const char* { size_t n = strlen(k); for (size_t i = 2; i < w.size(); i++) if (!strncmp(w[i], k, n) && w[i][n] == '=') return w[i] + n + 1; return d; };
        auto g = [&](const char* k, float d = 0) { const char* v = kv(k); return v ? (float)atof(v) : d; };
        if (!strcmp(w[0], "eff")) { Eff& e = effs[w[1]]; e.name = w[1]; e.lock = g("lock"); e.mlock = g("mlock"); e.nosp = g("nosp"); e.armor = g("armor"); e.keepdie = g("keepdie"); e.keepstage = g("keepstage"); e.every = (int)g("every"); e.dp = g("dp"); e.ap = g("ap"); e.dm = g("dm"); e.am = g("am"); e.dmp = g("dmp"); e.walk = g("walk"); e.run = g("run");
            e.atk = g("atk"); e.def = g("def"); e.matk = g("matk", 1); e.mdef = g("mdef", 1); e.blind = g("blind"); e.mstop = g("mstop"); e.mpfix = g("mpfix", -1); e.delay = g("delay"); }
        else if (!strcmp(w[0], "effp") && w.size() >= 6) effs[w[1]].parts.push_back({w[2], (float)atof(w[3]), (float)atof(w[4]), (float)atof(w[5])});
        else if (!strcmp(w[0], "dt")) { Src& s = srcs[w[1]]; s.t = g("t"); if (const char* v = kv("hero")) s.hero = &effs[v]; if (const char* v = kv("mon")) s.mon = &effs[v]; s.once = g("once"); s.type = (int)g("type"); } }
    fclose(f); fprintf(stderr, "estados: %zu efeitos, %zu golpes\n", effs.size(), srcs.size());
}
inline const Src* src(const std::string& dt) { if (dt.empty()) return nullptr; auto i = srcs.find(dt); return i == srcs.end() ? nullptr : &i->second; }
inline int reaction(const std::string& dt) { const Src* s = src(dt); return s ? s->type : 0; }   // ATTACKTYPE: 2 pedra 3 choque 4 gelo 5 prender
inline void put(std::vector<On>& v, const Eff* e, float t, bool once, float base) {
    if (!e || t <= 0) return; for (auto& o : v) if (o.e == e) { if (!once) o.t = fmaxf(o.t, t); return; } v.push_back({e, t, 0, base, 0}); }
inline void (*onConfuse)(int uid, float t) = nullptr;   // confusao: quem inverte os comandos e o buffs.h
inline bool conf(const Eff* e) { return e && !strncmp(e->name.c_str(), "EGC_EFFECT_CONFUSION", 20); }
inline void hitHero(const std::string& dt, float base) { if (const Src* s = src(dt)) { put(hero, s->hero, s->t, s->once, base); if (onConfuse && conf(s->hero)) onConfuse(-1, s->t); } }
inline void hitMon(int uid, const std::string& dt, float base) { if (const Src* s = src(dt)) if (s->mon) { put(mons[uid], s->mon, s->t, s->once, base); if (onConfuse && conf(s->mon)) onConfuse(uid, s->t); } }
inline void forget(int uid) { mons.erase(uid); }
inline void onStage() { mons.clear(); hero.erase(std::remove_if(hero.begin(), hero.end(), [](const On& o) { return !o.e->keepstage; }), hero.end()); }
inline void onDeath() { hero.erase(std::remove_if(hero.begin(), hero.end(), [](const On& o) { return !o.e->keepdie; }), hero.end()); }
template <class F> inline bool any(const std::vector<On>& v, F f) { for (auto& o : v) if (f(*o.e)) return true; return false; }
// ---- consultas do heroi
inline bool heroLocked() { return any(hero, [](const Eff& e) { return e.lock || e.mlock; }); }        // nao aceita comando
inline bool heroFrozen() { return any(hero, [](const Eff& e) { return e.mlock; }); }                   // nem a animacao anda
inline bool noSpecial() { return any(hero, [](const Eff& e) { return e.nosp; }); }
inline float heroSpeed(bool run) { float v = 0; for (auto& o : hero) v += run ? o.e->run : o.e->walk; return v; }   // u/quadro
inline float heroAtk() { float v = 1; for (auto& o : hero) v += o.e->atk; return fmaxf(v, 0.1f); }
inline float heroTaken() { float v = 1; for (auto& o : hero) v -= o.e->def; return fmaxf(v, 0.1f); }
inline float mpRate() { for (auto& o : hero) if (o.e->mpfix >= 0) return o.e->mpfix; return 1; }
// ---- consultas do monstro
inline const std::vector<On>* mon(int uid) { auto i = mons.find(uid); return i == mons.end() || i->second.empty() ? nullptr : &i->second; }
inline bool monBlind(int uid) { auto* v = mon(uid); return v && any(*v, [](const Eff& e) { return e.blind > 0; }); }   // perde o alvo
inline bool monStopped(int uid) { auto* v = mon(uid); return v && any(*v, [](const Eff& e) { return e.lock || e.mlock || e.mstop > 0; }); }
inline float monAtk(int uid) { float m = 1; if (auto* v = mon(uid)) for (auto& o : *v) m *= o.e->matk; return m; }
inline float monTaken(int uid) { float m = 1; if (auto* v = mon(uid)) for (auto& o : *v) m *= o.e->mdef; return 1 / fmaxf(m, 0.1f); }
// ---- avanco: pulse(uid ou -1, dano, mp perdido) e part(uid ou -1, nome, dx, dy)
template <class P, class Q> inline void run(std::vector<On>& v, int uid, float dt, P pulse, Q part) {
    for (auto& o : v) { const Eff& e = *o.e; float c0 = o.clock; o.clock += dt; o.t -= dt;
        for (auto& p : e.parts) { float at = p.delay; while (at < c0) at += 1.0f; if (at < o.clock || (c0 == 0 && p.delay <= 0)) part(uid, p.fx, p.x, p.y); }   // [EST] a particula do efeito repete a cada segundo
        if (e.every > 0) { float per = e.every / 55.f, st = e.delay / 55.f; int a = c0 < st ? 0 : int((c0 - st) / per), b = o.clock < st ? 0 : int((o.clock - st) / per);
            for (int k = a; k < b; k++) { float fix = uid < 0 ? e.dp : e.dm, add = uid < 0 ? e.ap : e.am; pulse(uid, fix != 0 ? fix : add * o.base, uid < 0 ? e.dmp : 0.f); } } }
    v.erase(std::remove_if(v.begin(), v.end(), [](const On& o) { return o.t <= 0; }), v.end()); }
template <class P, class Q> inline void tick(float dt, P pulse, Q part) { if (dt <= 0) return; run(hero, -1, dt, pulse, part); for (auto i = mons.begin(); i != mons.end();) { run(i->second, i->first, dt, pulse, part); if (i->second.empty()) i = mons.erase(i); else ++i; } }
}   // namespace stt
