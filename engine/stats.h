#pragma once
// Atributos e dano com as contas do jogo original (medidas no cliente de 07/2022 e nos scripts do proprio jogo; codigo nosso):
//   heroi sem roupa   AP = 200+100L   DP = 200+60L   HP = 200+10L                        (DevelopFunction.lua, PlayerStat_*)
//   heroi -> monstro  dano = golpe * AP/100 * 1.4 * (1 - defesa do monstro)
//   monstro -> heroi  dano = golpe * AP do monstro * 1.2 / DP do heroi
//   roupa             parte do total por peca e personagem                               (item_ability_calc.lua -> ability.txt)
// [EST] o total por nivel vinha do servidor: usamos o que leva o heroi vestido ao padrao GetStandardAP/DP/HP do mesmo script.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
namespace hstat {
constexpr float GIVE_TUNE = 1.6f;           // [EST] ajuste do usuario (23/12/2026): o heroi batia fraco; compensa o ataque de equipamento, que vinha do servidor
constexpr float HIT = 9.45f * 0.014f * GIVE_TUNE;      // ataque -> dano de um golpe basico (9.45), a unidade usada no resto da engine
// [EST] combo basico muito fraco nos dados (Arme 27, Lin 16, Azin 19...; Elesis 47): aproxima de COMBO_REF para o inimigo comum cair em cerca de 2 combos. So golpes normais.
constexpr float COMBO_REF = 40.f; inline float comboMul = 1;
inline float comboSum(const std::string& f, int& n) { n = 0; float t = 0; FILE* p = fopen(f.c_str(), "r"); if (!p) return 0; char l[1024], k[16], h[128]; int i;
    while (fgets(l, sizeof l, p)) if (sscanf(l, "atk %15s", k) == 1 && sscanf(k, "atk%d", &i) == 1) { const char *a = strstr(l, " hits="), *b = strstr(l, " dmg="); if (!a || !b || sscanf(a, " hits=%127s", h) != 1) continue; int c = 1; for (char* q = h; *q; q++) c += *q == ','; float d = (float)atof(b + 5); if (d > 0) { t += d * c; n++; } }
    fclose(p); return t; }
inline void setCombo(const std::string& dir, const std::string& dir0) { int n; float t = comboSum(dir + "char.txt", n); if (n < 2) { int m; float u = comboSum(dir0 + "char.txt", m); if (m > n) t = u; } comboMul = t > 0 ? std::fmin(1.6f, std::fmax(1.f, COMBO_REF / t)) : 1.f; }
struct Rate { float r = 0, a = 0, d = 0, v = 0; };
struct MonDef { float n = 0, s = 0, w = 0; };
inline std::map<std::pair<std::string, int>, Rate> rates; inline std::map<std::string, MonDef> mons; inline std::map<int, float> monAtk;
inline float base(int k, float L) { return k == 0 ? 200 + 100 * L : k == 1 ? 200 + 60 * L : 200 + 10 * L; }
inline float pool(float L) { return 30 + 228 * L + L * L / 8; }
inline void loadRates(const std::string& f) { FILE* p = fopen(f.c_str(), "r"); if (!p) return; char l[256], s[32]; int c; Rate q;
    while (fgets(l, sizeof l, p)) if (sscanf(l, "rate %31s %d %f %f %f %f", s, &c, &q.r, &q.a, &q.d, &q.v) == 6) rates[{s, c}] = q; fclose(p); }
inline void loadMons(const std::string& f) { FILE* p = fopen(f.c_str(), "r"); if (!p) return; char l[256], s[96]; int n; float a; MonDef m;
    while (fgets(l, sizeof l, p)) { if (sscanf(l, "lv %d %f", &n, &a) == 2) monAtk[n] = a; else if (sscanf(l, "def %95s %f %f %f", s, &m.n, &m.s, &m.w) == 4) mons[s] = m; } fclose(p); }
// valor basico de uma peca: k 0 ataque, 1 defesa, 2 vitalidade
inline float piece(const std::string& slot, int ch, float L, int k) { auto i = rates.find({slot, ch}); if (i == rates.end()) i = rates.find({slot, -1}); if (i == rates.end()) return 0;
    const Rate& q = i->second; return std::floor(pool(L) * q.r * (k == 0 ? q.a : k == 1 ? q.d : q.v)); }
static const float HURT_TUNE = 1.6f;   // [EST] ajuste do usuario (23/12/2026): os inimigos tiravam pouco; compensa a defesa de equipamento, que e estimada
inline float hurtMul(float dp) { return HURT_TUNE * (120.f / (dp > 1 ? dp : 1.f)); }   // sobre "golpe% do AP do monstro"
inline float monAp(const std::string& mon, int lv) { auto m = mons.find(mon); auto a = monAtk.find(lv); return m == mons.end() || a == monAtk.end() ? 0 : m->second.w * a->second; }
}
