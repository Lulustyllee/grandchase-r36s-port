// craft.h - regras de oficina, armazem, runas e fantasia de mascote (sem SDL/GL). Estudo: docs/exe_forja.md.
// Todo estado por equipamento e por id de item (o inventario do jogo nao guarda unidades). [EST] = taxa/preco que vinha do servidor.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include "itemlock.h"   // [telas]
namespace craft {
struct Host { std::function<int(int)> level = [](int) { return 1; }, grade = [](int) { return 0; }; std::function<std::string(int)> slot = [](int) { return std::string(); }; };
inline Host host; inline std::mt19937 rng{std::random_device{}()};
inline int roll(int n) { return n > 0 ? (int)(rng() % (unsigned)n) : 0; }
struct Res { bool ok; std::string msg; int code = 0; };
using Inv = std::vector<int>;
inline int count(const Inv& v, int id) { return (int)std::count(v.begin(), v.end(), id); }
inline bool take(Inv& v, int id, int n = 1) { if (count(v, id) < n || itemlock::block(id)) return false; for (int k = 0; k < n; k++) v.erase(std::find(v.begin(), v.end(), id)); return true; }   // [telas] trancado nao e consumido
inline void move(Inv& v, int id, int n) { while (n-- > 0) { auto i = std::find(v.begin(), v.end(), id); if (i == v.end()) return; v.erase(i); } }   // [telas] guardar no armazem nao e consumir
inline int pieceOf(const std::string& s) { static const char* P[] = {"elmo", "armadura", "calca", "luva", "bota", "manto", "arma"}; for (int i = 0; i < 7; i++) if (s == P[i]) return i; return -1; }
inline bool isGear(int id) {
    std::string s = host.slot(id); return pieceOf(s) >= 0 || s == "acessorio"; }

// ================================================================ fortificacao
enum { STONE = 627270, STONE_EPIC = 627280, DARK = 1636370, REMOVER = 287060, WH_SLOTS = 801520, WH_CHEST = 801530, LOOK_SCROLL = 1290200, MAXLV = 20 };   // MAXLV [EST]: a tabela do cliente vai ate 34, os pergaminhos ate 17
struct Forged { int kind = 0, lv = 0; };                       // kind 0 = pedra normal, 2 = epica (mesmos codigos do jogo)
struct State {
    std::map<int, Forged> gear; std::vector<Forged> stones;    // stones: pedras soltas que ja tem nivel
    struct Chest { int slots = 10; std::vector<std::pair<int, int>> v; }; std::vector<Chest> wh{Chest()};
    int dark = 0; std::map<int, int> look, petCos;             // equipamento -> visual composto; mascote -> fantasia
};
inline State st;
inline float curve(int n) {                                    // tabela que o cliente monta: o passo cresce cada vez menos
    static std::vector<float> A; if (A.empty()) { A = {0, 55, 74}; for (int i = 3; i <= 34; i++) A.push_back(A[i - 1] + (A[i - 1] - A[i - 2]) * (1.45f - 0.029f * i)); }
    return A[std::max(0, std::min(34, n))]; }
struct Bonus { int atk = 0, def = 0, hp = 0; };
inline Bonus bonusOf(int piece, int kind, int n) {
    Bonus b; if (piece < 0 || n <= 0) return b; static const float R[] = {0.30f, 0.35f, 0.35f, 0.30f, 0.50f, 0.50f, 0.70f}; float a = curve(n), k = R[piece] * (kind == 2 ? 1.f : 0.7f + 0.005f * n);
    if (piece == 3 || piece == 6) b.atk = (int)std::lround(a * k * 1.3f); else if (piece < 3) b.def = (int)std::lround((a * 0.6f + 400) * k); else b.hp = (int)std::lround(a * 0.4f * k); return b; }
inline Bonus bonusFor(int id) { auto g = st.gear.find(id); return g == st.gear.end() ? Bonus() : bonusOf(pieceOf(host.slot(id)), g->second.kind, g->second.lv); }
inline const Forged* forged(int id) { auto g = st.gear.find(id); return g == st.gear.end() ? nullptr : &g->second; }
inline std::string plus(int id) { auto* f = forged(id); return f && f->lv > 0 ? "+" + std::to_string(f->lv) + " " : ""; }

inline Res fit(int id, int kind, int lv, Inv& inv) {           // encaixa a pedra; lv > 0 usa uma pedra solta que ja tem nivel
    if (pieceOf(host.slot(id)) < 0) return {false, "Selecione um equipamento para aprimorar"};
    if (forged(id)) return {false, "Este equipamento já tem Pedra de Fortificação"};
    int need = kind == 2 ? 50 : 20; if (host.level(id) < need) return {false, "Precisa de equipamento nível " + std::to_string(need) + " ou maior"};
    if (lv > 0) { auto i = std::find_if(st.stones.begin(), st.stones.end(), [&](const Forged& f) { return f.kind == kind && f.lv == lv; }); if (i == st.stones.end()) return {false, "Pedra não possuída"}; st.stones.erase(i); }
    else if (!take(inv, kind == 2 ? STONE_EPIC : STONE)) return {false, "Você precisa de Pedras de Refinamento para aprimorar."};
    st.gear[id] = {kind, lv}; return {true, "Pedra de Fortificação equipada"}; }
struct Scroll { int id, add, setTo; bool protect; };           // add = pontos de chance; setTo = nivel garantido
inline const std::vector<Scroll>& scrolls() { static const std::vector<Scroll> v = {{627290, 10, 0, false}, {627300, 20, 0, false}, {71780, 5, 0, false}, {58700, 10, 0, false}, {71770, 15, 0, false}, {799350, 15, 0, true},   // 5/10/15 = nome do item; 627290/627300/799350 [EST]
    {627360, 0, 7, false}, {627370, 0, 8, false}, {627380, 0, 9, false}, {627390, 0, 10, false}, {650310, 0, 11, false}, {650320, 0, 12, false}, {650330, 0, 13, false}, {650340, 0, 14, false}, {725140, 0, 15, false}, {799410, 0, 16, false}}; return v; }
inline const Scroll* scroll(int id) { for (auto& s : scrolls()) if (s.id == id) return &s; return nullptr; }
inline bool scrollFits(const Scroll& s, int lv) { return s.setTo ? lv < s.setTo : !s.protect || lv < 17; }
inline int chance(int lv, const Scroll* s) {                   // [EST] fora 0-2, em que a falha tambem conta como sucesso (InitEnchant.lua)
    static const int C[] = {100, 100, 100, 80, 70, 60, 50, 42, 35, 28, 22, 18, 14, 11, 9, 7, 5, 4, 3, 2}; if (s && s->setTo) return 100; return std::min(100, C[std::max(0, std::min(19, lv))] + (s ? s->add : 0)); }
inline long cost(int id, int lv) { return (long)std::max(1, host.level(id)) * (lv + 1) * (host.slot(id) == "arma" ? 60 : 40); }   // [EST]
enum { FAIL_NONE, FAIL_DOWN, FAIL_RESET, FAIL_BREAK };
inline int failOf(int lv) { return lv < 3 ? FAIL_NONE : lv < 6 ? FAIL_DOWN : lv < 9 ? FAIL_RESET : FAIL_BREAK; }      // SetEnchantFailResult 0/1/4; 9+ quebra a pedra (texto oficial)
inline Res enchant(int id, int scrollId, Inv& inv, long& gp) {
    auto g = st.gear.find(id); if (g == st.gear.end()) return {false, "Você precisa de Pedras de Refinamento para aprimorar."}; int lv = g->second.lv; if (lv >= MAXLV) return {false, "Nível máximo de fortificação"};
    const Scroll* s = scrollId ? scroll(scrollId) : nullptr; if (scrollId && (!s || !scrollFits(*s, lv))) return {false, "Este pergaminho não serve para o nível atual"};
    long c = cost(id, lv); if (gp < c) return {false, "GP insuficiente"}; if (s && !take(inv, scrollId)) return {false, "Pergaminho não possuído"}; gp -= c;
    if (roll(100) < chance(lv, s)) { g->second.lv = s && s->setTo ? s->setTo : lv + 1; return {true, "Fortificação concluída: +" + std::to_string(g->second.lv), FAIL_NONE}; }
    if (s && s->protect) return {true, "A fortificação falhou, mas o item foi protegido", -1};
    int f = failOf(lv); if (f == FAIL_DOWN) { g->second.lv--; return {true, "Oh, parece que você falhou e o nível de fortificação do seu item diminuiu.", f}; }
    if (f == FAIL_RESET) { g->second.lv = 0; return {true, "A fortificação falhou e o nível voltou para +0", f}; }
    st.gear.erase(g); return {true, "A fortificação falhou e a Pedra de Fortificação foi destruída", FAIL_BREAK}; }
inline const std::vector<int>& removeScrolls() { static const std::vector<int> v = {627320, 627330, 762790}; return v; }
inline Res extract(int id, int scrollId, Inv& inv) {           // tira a pedra do equipamento
    auto g = st.gear.find(id); if (g == st.gear.end()) return {false, "Este equipamento não tem Pedra de Fortificação"}; if (!take(inv, scrollId)) return {false, "Você precisa de um Pergaminho de Remoção"};
    if (roll(100) >= (scrollId == 627320 ? 50 : 70)) { if (scrollId == 627320) { st.gear.erase(g); return {true, "Falha na remoção: a pedra foi destruída", FAIL_BREAK}; } return {true, "Falha na remoção: a pedra continua no equipamento", -1}; }   // [EST]
    Forged f = g->second; st.gear.erase(g); if (f.lv && f.lv < MAXLV && roll(100) < 5) f.lv++;   // [EST] o texto oficial diz que o nivel pode subir
    if (f.lv) st.stones.push_back(f); else inv.push_back(f.kind == 2 ? STONE_EPIC : STONE); return {true, "Sucesso na remoção: Pedra +" + std::to_string(f.lv)}; }
inline Res transmute(int a, int b, int scrollId, Inv& inv, Forged* out = nullptr) {   // dois fortificados viram uma pedra
    if (a == b || !forged(a) || !forged(b)) return {false, "Escolha dois equipamentos fortificados"}; if (!count(inv, a) || !count(inv, b)) return {false, "Tire o equipamento antes de transmutar"}; if (itemlock::block(a) || itemlock::block(b)) return {false, "Item trancado"};   // [telas]
    if (!take(inv, scrollId)) return {false, "Você precisa de um Pergaminho de Transformação"}; bool sp = scrollId == 627350; Forged x = st.gear[a], y = st.gear[b], r; take(inv, a); take(inv, b); st.gear.erase(a); st.gear.erase(b);
    int d = sp ? roll(5) - 1 : roll(5) - 2; r.lv = std::max(0, std::min((int)MAXLV, std::max(x.lv, y.lv) + d)); r.kind = (x.kind == 2 && y.kind == 2) || roll(100) < (sp ? 25 : 10) ? 2 : 0;   // [EST]
    if (r.lv) st.stones.push_back(r); else inv.push_back(r.kind == 2 ? STONE_EPIC : STONE); if (out) *out = r;
    return {true, "Você mudou com sucesso o seu item para uma +" + std::to_string(r.lv) + " Pedra de Fortificação" + (r.kind == 2 ? " Épica." : ".")}; }

// ================================================================ desmanchar: o elemento depende do nivel e da raridade (descricoes oficiais dos itens)
inline std::vector<std::pair<int, int>> yield(int id) {
    std::vector<std::pair<int, int>> v; if (!isGear(id)) return v; int l = host.level(id), g = std::max(0, std::min(3, host.grade(id)));
    int base = l >= 72 ? 440800 : l >= 57 ? 440770 : l >= 42 ? 440740 : 301710, n = host.slot(id) == "arma" ? 40 : host.slot(id) == "acessorio" ? 12 : 24;   // < 42: "Item Desfeito" [INF]; quantidades [EST]
    v.push_back({base, n}); if (g >= 1) v.push_back({base + 10, n * 3 / 4}); if (g >= 2) v.push_back({base + 20, n / (g == 3 ? 1 : 2)}); return v; }
inline void sweep(const std::function<bool(int)>& owned) {      // vendido, desmanchado ou consumido: some a pedra e o visual presos ao id
    auto kept = [&](int id) { if (owned(id)) return true; for (auto& c : st.wh) for (auto& p : c.v) if (p.first == id) return true; return false; };
    for (auto i = st.gear.begin(); i != st.gear.end();) if (kept(i->first)) ++i; else i = st.gear.erase(i); for (auto i = st.look.begin(); i != st.look.end();) if (kept(i->first)) ++i; else i = st.look.erase(i); }

// ================================================================ composicao visual: aparencia de um + atributos do outro
inline Res compose(int look, int abil, Inv& inv) {
    if (look == abil || host.slot(look) != host.slot(abil) || pieceOf(host.slot(look)) < 0) return {false, "Os dois itens precisam ser do mesmo tipo"};
    if (!count(inv, look)) return {false, "Tire o item visual antes de combinar"}; if (itemlock::block(look)) return {false, "Item trancado"}; /* [telas] */ if (!take(inv, LOOK_SCROLL)) return {false, "Você precisa do Pergaminho de Transformação Visual"};
    take(inv, look); st.look[abil] = look; return {true, "Visual combinado"}; }

// ================================================================ armazem: ate 5 baus de ate 30 casas
inline bool whStack(int id) { return !isGear(id); }
inline Res whPut(int chest, int id, int n, Inv& inv) {
    if (chest < 0 || chest >= (int)st.wh.size()) return {false, "Baú fechado"}; auto& c = st.wh[chest]; n = std::min(n, count(inv, id)); if (n < 1) return {false, "Item não possuído"};
    if (whStack(id)) for (auto& p : c.v) if (p.first == id) { move(inv, id, n); p.second += n; return {true, "Guardado"}; }
    if ((int)c.v.size() >= c.slots) return {false, "Armazém cheio"}; if (!whStack(id)) n = 1; move(inv, id, n); c.v.push_back({id, n}); return {true, "Guardado"}; }
inline Res whGet(int chest, int cell, int n, Inv& inv) {
    if (chest < 0 || chest >= (int)st.wh.size() || cell < 0 || cell >= (int)st.wh[chest].v.size()) return {false, "Casa vazia"}; auto& v = st.wh[chest].v; auto& p = v[cell]; n = std::min(n, p.second);
    inv.insert(inv.end(), n, p.first); if (!(p.second -= n)) v.erase(v.begin() + cell); return {true, "Retirado"}; }
inline Res whSlots(int chest, Inv& inv) { if (chest < 0 || chest >= (int)st.wh.size()) return {false, "Baú fechado"}; if (st.wh[chest].slots >= 30) return {false, "Este baú já tem 30 espaços"}; if (!take(inv, WH_SLOTS)) return {false, "Você precisa de +10 Espaços do Armazém"}; st.wh[chest].slots += 10; return {true, "O baú ganhou 10 espaços"}; }
inline Res whOpen(Inv& inv) { if (st.wh.size() >= 5) return {false, "O armazém já tem 5 baús"}; if (!take(inv, WH_CHEST)) return {false, "Você precisa de +1 Baú do Armazém"}; st.wh.push_back({}); return {true, "Novo baú aberto"}; }

// ================================================================ fantasia de mascote
struct Costume { int item, pet; std::string model, tex; }; inline std::vector<Costume> costumes;
inline void loadPets(const std::string& dir) { costumes.clear(); if (FILE* f = fopen((dir + "/pets.txt").c_str(), "r")) { char l[512], m[200], t[200]; Costume c; while (fgets(l, sizeof l, f)) if (sscanf(l, "costume %d %d model=%199s tex=%199s", &c.item, &c.pet, m, t) == 4) { c.model = dir + "/" + m; c.tex = dir + "/" + t; costumes.push_back(c); } fclose(f); } }
inline const Costume* costume(int item) { for (auto& c : costumes) if (c.item == item) return &c; return nullptr; }
inline const Costume* worn(int pet) { auto i = st.petCos.find(pet ? pet : 999); return i == st.petCos.end() ? nullptr : costume(i->second); }
inline int petKey(int pet) { return pet ? pet : 999; }         // Luna e a mascote 0 dos dados e 999 na engine

// materiais por continente que nao estao em nenhuma lista de drop do cliente: a descricao diz de que continente vem [INF]; chance [EST]
inline int contDrop(int gcid, bool boss) { int id = gcid >= 7 && gcid <= 18 ? 189530 : gcid >= 39 && gcid <= 46 && gcid != 42 ? 189560 : 0; return id && roll(100) < (boss ? 50 : 6) ? id : 0; }
inline int unpack(int id, Inv& inv) { static const std::map<int, int> P = {{1637930, 700}, {1637940, 2000}, {1637950, 2000}}; auto p = P.find(id); if (p == P.end() || !take(inv, id)) return 0; st.dark += p->second; return p->second; }

// ================================================================ save
inline void save(FILE* f) {
    fprintf(f, "craft_dark %d\n", st.dark);   // primeira linha: a carga limpa o estado antes das outras
    for (auto& g : st.gear) fprintf(f, "craft_gear %d %d %d\n", g.first, g.second.kind, g.second.lv); for (auto& s : st.stones) fprintf(f, "craft_stone %d %d\n", s.kind, s.lv);
    for (auto& l : st.look) fprintf(f, "craft_look %d %d\n", l.first, l.second); for (auto& p : st.petCos) fprintf(f, "craft_pet %d %d\n", p.first, p.second);
    for (size_t i = 0; i < st.wh.size(); i++) { fprintf(f, "craft_wh %d %d", (int)i, st.wh[i].slots); for (auto& p : st.wh[i].v) fprintf(f, " %d:%d", p.first, p.second); fprintf(f, "\n"); } }
inline bool loadLine(const char* l) {
    if (std::string(l).rfind("craft_", 0) != 0) return false; std::istringstream is(l); std::string k; int a = 0, b = 0, c = 0; is >> k;
    if (k == "craft_dark") { st = State(); is >> st.dark; }
    else if (k == "craft_wh") { is >> a >> b; if (a < 0 || a > 4) return true; if ((int)st.wh.size() <= a) st.wh.resize(a + 1); auto& w = st.wh[a]; w.slots = std::max(10, std::min(30, b)); w.v.clear(); std::string t; while (is >> t) if (sscanf(t.c_str(), "%d:%d", &a, &b) == 2 && b > 0) w.v.push_back({a, b}); }
    else if (k == "craft_gear") { is >> a >> b >> c; st.gear[a] = {b, c}; } else if (k == "craft_stone") { is >> a >> b; st.stones.push_back({a, b}); } else if (k == "craft_look") { is >> a >> b; st.look[a] = b; } else if (k == "craft_pet") { is >> a >> b; st.petCos[a] = b; }
    return true; }
}   // namespace craft
