// rank.h - nota da dungeon (F..SS) e contador de combo. Regras em docs/exe_ritmo.md; dados de tools/rank_export.py. Sem SDL/GL.
#pragma once
#include <algorithm>
#include <cstdio>
#include <map>
#include <utility>
namespace rank {
constexpr float FPS = 55.f;
enum Grade { F, E, D, C, B, A, S, SS, N };
inline const char* NAME[N] = {"F", "E", "D", "C", "B", "A", "S", "SS"};
inline const float CUT[N] = {0, 4.19152f, 9.6405f, 16.7242f, 25.9329f, 37.9043f, 53.4672f, 73.6988f};   // piso de cada nota, em % do total
constexpr float START = 0.213286f;                                        // comeca no meio do C
inline int expBonus(int g) { return g == B ? 3 : g == A ? 6 : g == S ? 10 : g == SS ? 15 : 0; }   // [INF] % de EXP: do proprio aviso UI_Rank_EXP_*
struct Row { float total = 0, dec = 0, hit = 0; };
inline std::map<std::pair<int, int>, Row> rows;
inline float gAtk = 1, gDec = 1, gDecCombo = 0.33f, gGrade[N] = {0.1594f, 0.2693f, 0.4552f, 0.8008f, 1, 1, 1, 1};
inline bool load(const char* path) {
    FILE* f = fopen(path, "r"); if (!f) return false; char l[256]; int i, d; Row r; float v[8];
    while (fgets(l, sizeof l, f)) {
        if (sscanf(l, "row %d %d %f %f %f", &i, &d, &r.total, &r.dec, &r.hit) == 5) rows[{i, d}] = r;
        else if (sscanf(l, "atk %f", v) == 1) gAtk = v[0]; else if (sscanf(l, "dec %f", v) == 1) gDec = v[0]; else if (sscanf(l, "dec_inf %f", v) == 1) gDecCombo = v[0];
        else if (sscanf(l, "grade %f %f %f %f %f %f %f %f", v, v + 1, v + 2, v + 3, v + 4, v + 5, v + 6, v + 7) == 8) std::copy(v, v + 8, gGrade); }
    fclose(f); return !rows.empty();
}
struct Score {
    Row row; float s = 0; int last = C;
    void begin(int dungeon, int diff, float hpGuess, float playerHp) {   // sem linha propria usa a do Normal; sem nenhuma, estima pela vida dos monstros [EST]
        auto i = rows.find({dungeon, diff}); if (i == rows.end()) i = rows.find({dungeon, 0});
        if (i != rows.end()) row = i->second; else { row.total = std::max(1000.f, hpGuess / 1.2f); row.dec = row.total / 35000; row.hit = row.total / std::max(1.f, playerHp); }
        s = row.total * START; last = grade(); }
    float pct() const { return row.total > 0 ? s / row.total * 100 : 0; }
    int grade() const { float p = pct(); int g = SS; while (g > 0 && p < CUT[g]) g--; return g; }
    float progress() const { int g = grade(); float hi = g == SS ? 100.f : CUT[g + 1]; return std::max(0.f, std::min(1.f, (pct() - CUT[g]) / (hi - CUT[g]))); }
    void add(float v) { s = std::max(0.f, std::min(row.total, s + v)); }
    void hit(float dmg) { add(dmg * gAtk); }                               // dano cru, mesmo o que passa da vida do monstro
    void hurt(float dmg) { add(-dmg * row.hit * gGrade[grade()]); }
    void tick(float dt, bool combo) { add(-row.dec * dt * FPS * (combo ? gDecCombo : gDec)); }   // so com inimigo vivo e fase em andamento
    int rose() { int g = grade(), o = last; last = g; return g > o ? g : -1; }   // nota nova quando subiu
};
struct Combo {
    static constexpr float LIMIT = 2.f;                                    // 2000 ms sem acertar
    int n = 0, kills = 0, maxN = 0, maxKills = 0; float dmg = 0, maxDmg = 0, t = 0; bool on = false;
    void clear() { *this = Combo(); }
    void breakIt() { n = kills = 0; dmg = t = 0; on = false; }             // apanhou
    void hit(float d, float hpLeft) {
        if (!on && n >= 2) breakIt();                                      // um golpe solto nao zera: o proximo ainda conta 2
        n++; on = n >= 2; t = 0; dmg += std::max(0.f, std::min(d, hpLeft)); maxN = std::max(maxN, n); maxDmg = std::max(maxDmg, dmg); }
    void kill() { kills++; maxKills = std::max(maxKills, kills); }
    bool step(float dt, bool held) { if (held) t = 0; else t += dt; if (on && t > LIMIT) { on = false; return true; } return false; }   // true = acabou agora
};
// particulas da nota ao subir (nomes de rank_particle.KTP)
inline const char* const* upFx(int g) {
    static const char* const e[] = {"E_01", "E_02", "04", "07", "E_03", 0}, * const d[] = {"D_01", "D_02", "04", "06", "D_03", 0}, * const c[] = {"C_01", "C_02", "04", "06", "C_03", 0},
        * const b[] = {"B_01", "B_02", "01", "04", "05", "B_03", 0}, * const a[] = {"A_01", "A_02", "01", "04", "05", "A_03", 0}, * const s[] = {"S_01", "S_02", "01", "02", "03", "04", "05", "S_03", 0},
        * const ss[] = {"SS_01", "SS_02", "01", "02", "03", "04", "05", "SS_03", 0}, * const no[] = {0};
    switch (g) { case E: return e; case D: return d; case C: return c; case B: return b; case A: return a; case S: return s; case SS: return ss; } return no; }
}
