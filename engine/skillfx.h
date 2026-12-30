// skillfx.h: efeitos de combate dos BUFFS e PASSIVAS da arvore de skills + barra de MP / nivel / evolucao dos PETS.
// Autocontido (so biblioteca padrao). Dados: converted/skillfx/{skillfx,pets}.txt (tools/skillfx_export.py). Integracao: docs/skillfx.md
// Unidades: MP em barras; HP em pontos do jogo; tempo em segundos; velocidades viram multiplicadores.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace skillfx {

struct Fx {   // uma linha `fx`
    int id = 0, ch = 0, job = -1, lv = 1; std::string trig, grp, src, est, ref;
    std::vector<int> req, tgt; int req2 = 0, whileId = 0; std::string tgtKind, tgtgrp, excl;
    float dur = 0, cd = 0, cost = 0; std::map<std::string, float> v;
    float g(const char* k, float d = 0) const { auto it = v.find(k); return it == v.end() ? d : it->second; }
    bool has(const char* k) const { return v.count(k) > 0; }
    bool toggle() const { return has("toggle"); }
};
struct Active { const Fx* f; float t, dur; int stack; };   // t = tempo restante
enum Kind { ATK_NORMAL, ATK_DASH, ATK_JUMP, ATK_CRIT, ATK_SPECIAL };
struct Hurt { float dmg = 0, reflect = 0; bool noStagger = false, blocked = false; };

inline std::vector<Fx> db;                       // todas as linhas
inline std::vector<const Fx*> mine;              // linhas validas para o personagem/classe/skills atuais
inline std::vector<Active> act;                  // buffs ativos
inline std::map<std::string, float> cds;         // recarga por grupo
inline std::set<int> learnedSet, baseSet;     // baseSet: skills que o personagem ja tem de inicio (base=1)
inline int curCh = -1, curJob = 0;
inline float baseWalk = 0.007f, baseRun = 0.015f, baseJump = 0.035f, baseHpRegen = 1.375f;
inline int comboHits = 0, hurts = 0; inline float comboT = 0, hurtT = 0, idleT = 0, drainT = 0, spCoolNow = 0, revMpCut = 0, superJumpV = 0;
inline bool aiSeesHide = false;                  // o motor poe true quando a IA ja ignora o heroi com hidden(); ai um golpe que ainda acerte fere e revela (regra original)
inline const float FPS = 55.f;

// ---------------------------------------------------------------- valores confirmados que corrigem estimativas do skillfx.txt
// Origem: Char_Script (duracao/custo dentro da acao), BuffInfo.stg e regras observadas no executavel. ERASE = o campo nao existe no original.
inline const float ERASE = -12345.f;
struct Fix { int id, lvMin, lvMax; const char* k; float v; };   // vale para as linhas `id` com lvMin <= lv <= lvMax
inline const Fix FIXES[] = {
    {145, 0, 99, "dur", 5}, {146, 0, 99, "dur", 5}, {147, 0, 99, "dur", 5}, {145, 0, 99, "cd", 10}, {146, 0, 99, "cd", 10}, {147, 0, 99, "cd", 10},   // Lire: marca de dano (BuffInfo MonAttribute)
    {145, 0, 99, "mdef", 0.95f}, {146, 0, 99, "mdef", 0.95f}, {147, 0, 99, "mdef", 0.95f},
    {189, 0, 99, "dur", 0}, {189, 0, 99, "cd", 10}, {189, 0, 99, "jumpmul", ERASE}, {189, 0, 99, "sjump", 0.06f},      // Lass Super Pulo: e UM pulo (0.06 u/quadro); os 10 s sao a recarga
    {222, 0, 99, "dur", 5}, {338, 0, 99, "dur", 10}, {339, 0, 99, "dur", 15},                                          // Ryan rugido; Amy deusa nv1/nv2
    {482, 0, 99, "dur", 10}, {484, 0, 99, "cd", 20},                                                                   // Elesis
    {503, 0, 99, "revhp", 12}, {504, 0, 99, "revhp", 18}, {505, 0, 99, "revhp", 24}, {556, 0, 99, "revhp", 30}, {557, 0, 99, "revhp", 36},   // Dio: 6% x (nivel + 1)
    {1023, 0, 99, "dur", 9999}, {1023, 0, 99, "revhp", 20}, {1023, 0, 99, "mphalf", 1},                                // Lime Redencao: dura ate usar
    {1097, 0, 99, "atk", ERASE}, {1099, 0, 99, "atk", ERASE},                                                          // Mari: a tabela nao da ataque; o 1097 so prolonga o WDW
    {1259, 0, 99, "dur", 3}, {1260, 0, 99, "dur", 5}, {1342, 0, 99, "hpcost", 10}, {1418, 0, 99, "mprec", 0.15f},      // Dio garra; Rin carga nv3; Zero no fatal
    {1494, 0, 99, "dur", 3.2f}, {1605, 0, 99, "dur", 10},                                                              // zonas: 165 quadros + pulso de 0.2 s; 550 quadros
};
inline void applyFixes(std::vector<Fx>& rows) {
    auto unest = [](std::string& e, const std::string& k) { std::string r; size_t i = 0; while (i < e.size()) { size_t j = e.find(',', i); if (j == std::string::npos) j = e.size(); std::string t = e.substr(i, j - i); if (t != k && !t.empty()) r += (r.empty() ? "" : ",") + t; i = j + 1; } e = r; };
    for (auto& x : rows) {
        for (auto& f : FIXES) if (x.id == f.id && x.lv >= f.lvMin && x.lv <= f.lvMax) { std::string k = f.k; if (k == "dur") x.dur = f.v; else if (k == "cd") x.cd = f.v; else if (f.v == ERASE) x.v.erase(k); else x.v[k] = f.v; unest(x.est, k); }
        if (x.grp == "di_life") {   // Dio: exige mais que a metade do HP e paga 50% do MAXIMO; com o Pecado da Luxuria exige 30% e paga 30% do HP ATUAL
            bool up = std::find(x.req.begin(), x.req.end(), 1274) != x.req.end(); x.v["mphalf"] = 1; x.v["minhp"] = up ? 0.3f : 0.5f;
            if (up) x.v["hpcostcur"] = 30; else { x.v.erase("hpcostcur"); x.v["hpcost"] = 50; } } }
}
// ---------------------------------------------------------------- carga
inline std::vector<int> ints(const std::string& s) { std::vector<int> r; size_t i = 0; while (i < s.size()) { r.push_back(atoi(s.c_str() + i)); i = s.find('|', i); if (i == std::string::npos) break; i++; } return r; }
inline bool loadPets(const std::string& path);
inline bool load(const std::string& dir) {
    db.clear(); mine.clear(); act.clear(); cds.clear(); baseSet.clear();
    FILE* f = fopen((dir + "/skillfx.txt").c_str(), "r"); if (!f) return false; char l[2048];
    while (fgets(l, sizeof l, f)) {
        if (!strncmp(l, "base ", 5)) { if (const char* p = strstr(l, "hpregen=")) baseHpRegen = (float)atof(p + 8); continue; }
        if (strncmp(l, "fx ", 3)) continue;
        Fx x; int n = 0; for (char* t = strtok(l, " \r\n"); t; t = strtok(nullptr, " \r\n"), n++) {
            if (n == 1) { x.id = atoi(t); continue; } char* e = strchr(t, '='); if (!e) continue;
            std::string k(t, e - t), v(e + 1); float fv = (float)atof(v.c_str());
            if (k == "trig") x.trig = v; else if (k == "grp") x.grp = v; else if (k == "src") x.src = v; else if (k == "est") x.est = v; else if (k == "ref") x.ref = v;
            else if (k == "char") x.ch = (int)fv; else if (k == "job") x.job = (int)fv; else if (k == "lv") x.lv = (int)fv; else if (k == "req") x.req = ints(v); else if (k == "req2") x.req2 = (int)fv;
            else if (k == "tgt") { if (v[0] >= '0' && v[0] <= '9') x.tgt = ints(v); else x.tgtKind = v; }
            else if (k == "tgtgrp") x.tgtgrp = v; else if (k == "excl") x.excl = v; else if (k == "while") x.whileId = (int)fv; else if (k == "flag") {} else if (k == "base") baseSet.insert(x.id);
            else if (k == "dur") x.dur = fv; else if (k == "cd") x.cd = fv; else if (k == "cost") x.cost = fv; else x.v[k] = fv; }
        db.push_back(x); }
    fclose(f); applyFixes(db); loadPets(dir + "/pets.txt"); return !db.empty();
}

// ---------------------------------------------------------------- passivas: chamar quando aprender skill, trocar de personagem/classe ou carregar o save
inline bool knows(int id) { return learnedSet.count(id) > 0 || baseSet.count(id) > 0; }
inline void recompute(const std::set<int>& learned, int ch, int job) {
    bool swap = ch != curCh || job != curJob; learnedSet = learned; curCh = ch; curJob = job; mine.clear();
    auto valid = [&](const Fx& x) { if (x.ch != ch || (x.job >= 0 && x.job != job) || !knows(x.id)) return false;
        if (x.req2 && !knows(x.req2)) return false; if (x.req.empty()) return true; for (int r : x.req) if (knows(r)) return true; return false; };
    // em cada grupo so vale o maior nivel; `cast`/`buff` competem por (grupo, skill) porque sao acionados pelo id
    std::map<std::string, const Fx*> best;
    for (auto& x : db) if (valid(x)) { std::string k = x.grp + (x.trig == "castof" ? "#cast" : "#" + x.trig); if (x.trig == "cast" || (x.trig == "castof" && x.req.empty())) k += "@" + std::to_string(x.trig == "cast" ? x.id : 0); auto& b = best[k]; if (!b || x.lv >= b->lv) b = &x; }
    // upgrade `castof` com req (ex.: Zero Aumentar SS/OS/DS) substitui a linha `cast` do mesmo grupo
    for (auto& kv : best) { const Fx* x = kv.second; if (x->trig == "cast") { auto it = best.find(x->grp + "#cast"); if (it != best.end() && it->second != x && it->second->lv > x->lv && it->second->trig == "castof") continue; } mine.push_back(x); }
    if (swap) { act.clear(); cds.clear(); comboHits = hurts = 0; }
    else act.erase(std::remove_if(act.begin(), act.end(), [&](const Active& a) { return !knows(a.f->id); }), act.end());
}

// ---------------------------------------------------------------- consulta (passivas + buffs ativos)
inline bool fits(const Fx& f, int skillId, Kind k) {
    if (!f.tgt.empty()) return std::find(f.tgt.begin(), f.tgt.end(), skillId) != f.tgt.end();
    if (f.tgtKind.empty()) return true;
    return f.tgtKind == "dash" ? k == ATK_DASH : f.tgtKind == "jump" ? k == ATK_JUMP : f.tgtKind == "crit" ? k == ATK_CRIT : k == ATK_NORMAL;
}
inline float sum(const char* k) { float s = 0; for (auto* f : mine) if (f->trig == "passive" && f->tgt.empty() && f->tgtKind.empty()) s += f->g(k); for (auto& a : act) s += a.f->g(k) * a.stack; return s; }
inline float prod(const char* k, int id = 0, Kind kd = ATK_NORMAL) { float p = 1; for (auto* f : mine) if (f->trig == "passive" && fits(*f, id, kd)) p *= f->g(k, 1); for (auto& a : act) p *= a.f->g(k, 1); return p; }
inline bool any(const char* k) { for (auto& a : act) if (a.f->has(k) && a.f->g(k) != 0) return true; for (auto* f : mine) if (f->trig == "passive" && f->g(k) != 0) return true; return false; }

inline float atkMul() { return std::max(0.1f, 1 + sum("atk")); }
inline bool invincible() { return any("inv") || sum("def") >= 100; }
inline float defMul() { return invincible() ? 0 : 1 / std::max(0.2f, 1 + sum("def")); }        // multiplica o dano RECEBIDO
inline float walkMul() { return std::max(0.2f, 1 + sum("walk") / baseWalk); }
inline float runMul() { return std::max(0.2f, 1 + sum("run") / baseRun); }
inline float jumpMul() { return std::max(0.2f, 1 + sum("jump") / baseJump) * prod("jumpmul"); }
inline float attackSpeedMul() { return 1 + sum("aspd"); }
inline float critAdd() { return 100 * sum("crit"); }                                          // pontos percentuais
inline float critDmgAdd() { return sum("critdmg"); }                                          // soma no multiplicador
inline float maxHpMul() { return 1 + sum("maxhp"); }
inline float mpMax() { return 3 + std::min(1.f, sum("mpmax")); }                              // 3 barras; "Aumenta o Limite de MP" da a 4a
inline float mpGainMul() { return std::max(0.f, 1 + sum("mprec")); }                          // ganho por golpe
inline float mpRegen(float base) { bool fix = false; float r = 0; for (auto& a : act) if (a.f->has("mpfix")) { fix = true; r += a.f->g("mpfix"); } return fix ? r * FPS : base * mpGainMul() + sum("mpr") * FPS; }   // barras/s
inline float hpRegenPct() { return baseHpRegen * std::max(0.f, sum("hpr")) + sum("hpt") * 5.5f + sum("hprate"); }        // % do HP max por segundo
inline float costMul(int skillId = 0, bool sp4 = false) { float p = prod("costmul", skillId, ATK_SPECIAL) * prod("spcost"); return curCh == 18 && sp4 ? p : p * prod("mpcost"); }
inline float cooldown(float base, int skillId = 0, bool tecnica = false, bool sp4 = false) { float p = 1; if (!(curCh == 18 && sp4)) p = prod("coolmul", skillId, ATK_SPECIAL) * prod(tecnica ? "uniqcool" : "spcool"); return std::max(0.5f, base * p - sum("coolsub")); }
inline float monAtkMul() { return prod("matk"); }
inline float monDefDiv() { return std::max(0.2f, prod("mdef")); }
inline bool monStunned() { return any("mstun"); }                                             // monstros confusos: nao atacam
inline bool hidden() { return any("hide"); }                                                  // monstros perdem o alvo
inline bool rooted() { return any("root"); }
inline bool noSpecial() { return any("nospec"); }
inline bool superArmor() { return any("sarm") || any("harm"); }                               // leva dano mas nao trava
inline float dealMul(int skillId, Kind k) {                                                   // multiplica o dano CAUSADO
    bool sp = k == ATK_SPECIAL; float d = atkMul() / monDefDiv(); for (auto* f : mine) if (f->trig == "passive" && f->has("dmg") && fits(*f, sp ? skillId : 0, k)) d *= f->g("dmg", 1);
    return sp ? d * (1 + sum("spdmg")) : d; }
inline float dotPerSec(float playerAtk) { float m = 0; for (auto& a : act) m += std::fabs(a.f->g("mdot")); return playerAtk * m / 9.45f * 5.5f; }   // script: valor a cada 10 quadros; 9.45 = golpe base

// ---------------------------------------------------------------- ativacao
inline float extraDur(const Fx& f) { float d = 0; for (auto* m : mine) if (m->trig == "mod" && f.grp.rfind(m->tgtgrp, 0) == 0) d += m->g("adddur"); if (curCh == 6 && f.trig == "cast") d += sum("buffdur"); return d; }
inline bool isActive(int id) { for (auto& a : act) if (a.f->id == id) return true; return false; }
inline void drop(int id) { act.erase(std::remove_if(act.begin(), act.end(), [&](const Active& a) { return a.f->id == id || a.f->whileId == id; }), act.end()); }
inline void start(const Fx& f, float& hp, float maxHp, float& mp) {
    if (f.has("healpct")) hp = std::min(maxHp, hp + maxHp * f.g("healpct") / 100);
    if (f.has("mpadd")) mp = std::min(mpMax(), mp + f.g("mpadd"));
    if (f.has("hpcost")) hp = std::max(1.f, hp - maxHp * f.g("hpcost") / 100);
    if (f.has("hpcostcur")) hp = std::max(1.f, hp * (1 - f.g("hpcostcur") / 100));
    if (f.has("sjump")) superJumpV = f.g("sjump");
    if (f.has("coolnow")) spCoolNow = f.g("coolnow");
    if (f.cd > 0) cds[f.grp] = f.cd;
    if (f.dur <= 0) return;
    if (!f.excl.empty()) { std::vector<int> off; for (auto& a : act) if (a.f->excl == f.excl && a.f->id != f.id) off.push_back(a.f->id); for (int i : off) drop(i); }
    float d = f.dur >= 9000 ? f.dur : f.dur + extraDur(f); if (f.has("wdw") && isActive(1097)) d = 30;   // Mari: WDW passa de 20 para 30 s com o Poder Dinamico
    int mx = std::max(1, (int)f.g("stack", 1));
    for (auto& a : act) if (a.f->grp == f.grp && a.f->trig[0] == f.trig[0]) { a.stack = a.f == &f ? std::min(mx, a.stack + 1) : 1; if (a.f != &f || d > a.t) a.t = a.dur = d; a.f = &f; return; }   // renovar nunca encurta o tempo restante
    act.push_back({&f, d, d, 1});
}
inline void fire(const char* trig, float& hp, float maxHp, float& mp) { for (size_t i = 0; i < mine.size(); i++) if (mine[i]->trig == trig && cds[mine[i]->grp] <= 0) start(*mine[i], hp, maxHp, mp); }
// buffs que se acionam sozinhos (nao ocupam slot de especial). A lista ja vem so com o maior nivel de cada um.
inline std::vector<int> activables() { std::vector<int> r; for (auto* f : mine) if (f->trig == "buff" && std::find(r.begin(), r.end(), f->id) == r.end()) r.push_back(f->id); std::sort(r.begin(), r.end()); return r; }
inline const Fx* find(int id) { for (auto* f : mine) if (f->id == id && f->trig != "passive") return f; return nullptr; }
inline float cdLeft(int id) { const Fx* f = find(id); if (!f) return 0; auto it = cds.find(f->grp); return it == cds.end() ? 0 : std::max(0.f, it->second); }
enum Res { OK, OFF, NO_SKILL, NO_MP, COOLING, NO_HP };
inline Res activate(int id, float& hp, float maxHp, float& mp) {
    const Fx* f = nullptr; for (auto* x : mine) if (x->id == id && x->trig == "buff") f = x;
    if (!f) return NO_SKILL; if (f->toggle() && isActive(id)) { drop(id); return OFF; }
    if (cds[f->grp] > 0) return COOLING; float c = f->cost * costMul(id); if (mp + 1e-4f < c) return NO_MP;
    if (f->toggle() && f->g("mpfix") < 0 && mp <= 0.05f) return NO_MP;
    if (f->has("maxhpfrac") && hp > maxHp * f->g("maxhpfrac")) return NO_HP; if (f->has("hpcost") && hp <= maxHp * f->g("hpcost") / 100 + 1) return NO_HP;
    mp -= c; start(*f, hp, maxHp, mp); return OK; }
// chamar quando um especial/tecnica de slot (skillatk) comeca; o custo e a recarga ja sao do motor. skillId = id da skill que ocupa o slot.
inline void onSpecial(int skillId, float& hp, float maxHp, float& mp) {
    float ch = sum("casthp"); if (ch > 0) hp = std::max(1.f, hp - maxHp * ch / 100);
    bool tog = false; for (auto* f : mine) if (f->trig == "cast" && f->id == skillId && f->toggle()) tog = true;
    if (tog && isActive(skillId)) { drop(skillId); return; }
    std::vector<const Fx*> go; for (auto* f : mine) if ((f->trig == "cast" && f->id == skillId) || (f->trig == "castof" && std::find(f->tgt.begin(), f->tgt.end(), skillId) != f->tgt.end())) go.push_back(f);
    std::stable_sort(go.begin(), go.end(), [](const Fx* a, const Fx* b) { return a->trig < b->trig; }); for (auto* f : go) { if (f->has("minhp") && (isActive(f->id) || hp <= maxHp * f->g("minhp"))) continue; start(*f, hp, maxHp, mp); } }
inline bool healsOnCast(int skillId) { for (auto* f : mine) if (f->trig == "cast" && f->id == skillId && f->has("healpct")) return true; return false; }
inline bool handles(int skillId) { for (auto* f : mine) if (f->trig == "cast" && f->id == skillId) return true; return false; }

// ---------------------------------------------------------------- eventos do combate
inline void onStage(float& hp, float maxHp, float& mp) { act.erase(std::remove_if(act.begin(), act.end(), [](const Active& a) { return !a.f->toggle() && a.f->dur < 9000; }), act.end()); cds.clear(); comboHits = hurts = 0; idleT = 0; for (auto* f : mine) if (f->trig == "start") start(*f, hp, maxHp, mp); }
inline void onHit(int targets, bool crit, float& hp, float maxHp, float& mp) {   // uma vez por golpe que acertou (targets = inimigos no golpe)
    idleT = 0; comboT = 2; comboHits += targets; for (size_t i = act.size(); i--;) if (act[i].f->has("hide")) act.erase(act.begin() + i);   // atacar revela
    if (drainT <= 0) { float d = sum("drain"); if (d > 0) { hp = std::min(maxHp, hp + maxHp * d); drainT = 0.25f; } }   // [EST] no maximo 4x/s
    fire("hit", hp, maxHp, mp); if (crit) fire("crit", hp, maxHp, mp);
    for (size_t i = 0; i < mine.size(); i++) { const Fx* f = mine[i]; if (cds[f->grp] > 0) continue;
        if (f->trig == "multihit" && targets >= (int)f->g("count", 3)) start(*f, hp, maxHp, mp);
        if (f->trig == "combo") { int c = std::max(1, (int)f->g("count", 10)); if (comboHits / c > (comboHits - targets) / c) start(*f, hp, maxHp, mp); } } }
inline void onKill(float& hp, float maxHp, float& mp) { fire("kill", hp, maxHp, mp); }
inline Hurt onHurt(float dmg, bool projectile, float& hp, float maxHp, float& mp) {   // devolve o dano final; NAO desconta do hp
    Hurt r; idleT = 0; hurtT = 3; hurts++;
    for (size_t i = 0; i < act.size(); i++) if (act[i].f->has("shield")) { act.erase(act.begin() + i); r.blocked = r.noStagger = true; return r; }
    if (hidden() && aiSeesHide) act.erase(std::remove_if(act.begin(), act.end(), [](const Active& a) { return a.f->has("hide"); }), act.end());
    if (monStunned() || hidden()) { r.blocked = r.noStagger = true; return r; }   // confusos/sem alvo nao acertam [EST: vale para todos na tela]
    r.reflect = dmg * sum("reflect"); r.dmg = dmg * defMul() * monAtkMul(); if (projectile) r.dmg *= 1 - std::min(0.9f, sum("mres")); if (r.dmg <= 0) { r.blocked = r.noStagger = true; }
    float ms = 0; for (auto& a : act) ms = std::max(ms, a.f->g("mshield")); if (ms > 0 && r.dmg > 0 && mp > 0) { float need = r.dmg / maxHp * ms, use = std::min(mp, need); mp -= use; r.dmg *= 1 - use / need; r.noStagger = true; }   // [EST] conversao dano->barras
    if (superArmor()) r.noStagger = true; mp = std::min(mpMax(), mp + sum("hurtmp"));
    fire("hurt", hp, maxHp, mp); if (hurts >= 3) { hurts = 0; fire("hurtmany", hp, maxHp, mp); }   // [EST] "atingido continuamente" = 3 golpes em 3 s
    return r; }
inline bool tryRevive(float& hp, float maxHp) {   // chamar quando hp <= 0, antes de matar o heroi
    for (size_t i = 0; i < act.size(); i++) if (act[i].f->has("revchance")) { bool ok = rand() % 100 < act[i].f->g("revchance"); float h = act[i].f->g("revhp", 20), cut = act[i].f->has("mphalf") ? 0.5f : 0; act.erase(act.begin() + i);
        if (ok) { hp = maxHp * h / 100; revMpCut = cut; act.erase(std::remove_if(act.begin(), act.end(), [](const Active& a) { return a.f->has("revchance"); }), act.end()); return true; } i--; }   // reviver gasta todas as sobrevidas; Dio e Lime perdem metade do MP
    return false; }
inline void onDeath() { act.clear(); comboHits = hurts = 0; }
// um passo por quadro. idle = heroi parado sem atacar. O regen de MP e do motor: mp += mpRegen(gMpRegen)*dt; aqui so cai o HP/MP dos efeitos.
inline void tick(float dt, float& hp, float maxHp, float& mp, bool idle) {
    for (auto& c : cds) c.second = std::max(0.f, c.second - dt); drainT -= dt; if ((comboT -= dt) <= 0) comboHits = 0; if ((hurtT -= dt) <= 0) hurts = 0;
    if (revMpCut > 0) { mp *= 1 - revMpCut; revMpCut = 0; }
    for (auto& a : act) if (a.dur < 9000) a.t -= dt;
    if (mp < 0.1f) for (auto& a : act) if (a.f->has("mshield")) a.t = 0;   // escudo de mana cai abaixo de 0.1 barra
    std::vector<int> off; for (auto& a : act) if (a.f->toggle() && a.f->g("mpfix") < 0 && mp <= 0) off.push_back(a.f->id); for (int i : off) drop(i);
    act.erase(std::remove_if(act.begin(), act.end(), [](const Active& a) { return a.t <= 0; }), act.end());
    if (hp <= 0) return; idleT = idle ? idleT + dt : 0; if (idleT >= 5) { idleT = 0; fire("idle", hp, maxHp, mp); }        // 275 quadros a 55/s (real)
    for (size_t i = 0; i < mine.size(); i++) if (mine[i]->trig == "lowhp" && hp < maxHp * mine[i]->g("thr", 0.2f)) start(*mine[i], hp, maxHp, mp);
    float r = hpRegenPct(); if (r > 0) hp = std::min(maxHp, hp + maxHp * r / 100 * dt); }
inline float takeSuperJump() { float v = superJumpV; superJumpV = 0; return v; }   // > 0: velocidade vertical do pulo em u/quadro (x 17600 = px/s)
inline float takeCooldownCut() { float c = spCoolNow; spCoolNow = 0; return c; }   // skills que "reduzem o tempo de espera das outras": segundos a tirar de spCd

// ================================================================ PETS
struct PetDef { int id = 0, prom = 0, maxEvo = 0, item = 0; bool evo = false; float regen = 0.00071f; std::string name; };
struct PetItem { std::string op; int minLv = 0; float val = 0; };
struct PetSave { float exp = 0, food = 6000; int form = 0; };
inline std::map<int, PetDef> petDefs;            // chave petKey(id, forma)
inline std::map<int, PetItem> petItems; inline std::map<int, PetSave> pets; inline float petGauge = 0;
inline float pOnHit = 0.011458f, pMpRec = 1, pAtkRate = 0.71f, xBase = 5, xPow = 1.6f, xKill = 1; inline int xMax = 60, xEvo = 20;
inline int petKey(int id, int form) { return id + form * 1000; }                 // forma evoluida = pasta "<id>_1" -> chave 1000 + id
inline bool loadPets(const std::string& path) {
    petDefs.clear(); petItems.clear(); FILE* f = fopen(path.c_str(), "r"); if (!f) return false; char l[512];
    auto kv = [&](const char* k, float d) { const char* p = strstr(l, k); return p ? (float)atof(p + strlen(k)) : d; };
    while (fgets(l, sizeof l, f)) {
        if (!strncmp(l, "pet ", 4)) { PetDef d; d.id = atoi(l + 4); if (!d.id) d.id = 999; d.prom = (int)kv(" prom=", 0); d.maxEvo = (int)kv(" maxevo=", 0); d.evo = kv(" evo=", 0) > 0; d.regen = kv(" regen=", 0.00071f); d.item = (int)kv(" item=", 0); if (char* n = strstr(l, " name=")) { d.name = n + 6; while (!d.name.empty() && d.name.back() <= ' ') d.name.pop_back(); } petDefs[petKey(d.id, d.prom)] = d; }
        else if (!strncmp(l, "petconst", 8)) { pOnHit = kv(" onhit=", pOnHit); pMpRec = kv(" mprec=", 1); pAtkRate = kv(" atkrate=", pAtkRate); }
        else if (!strncmp(l, "petexp", 6)) { xBase = kv(" base=", xBase); xPow = kv(" pow=", xPow); xKill = kv(" killrate=", xKill); xMax = (int)kv(" maxlv=", 60); xEvo = (int)kv(" evolv=", 20); }
        else if (!strncmp(l, "petitem ", 8)) { int id; char op[32]; if (sscanf(l, "petitem %d %31s", &id, op) == 2) { PetItem it; it.op = op; it.minLv = (int)kv("minlv=", 0); it.val = kv("satiety=", kv("mul=", 0)); petItems[id] = it; } } }
    fclose(f); return true; }
inline float petNeed(int lv) { return xBase * std::pow((float)lv, xPow); }        // [EST] exp do nivel lv para o seguinte
inline int petLevel(int id) { auto it = pets.find(id); float e = it == pets.end() ? 0 : it->second.exp; int lv = 1; while (lv < xMax && e >= petNeed(lv)) { e -= petNeed(lv); lv++; } return lv; }
inline float petExpFrac(int id) { auto it = pets.find(id); float e = it == pets.end() ? 0 : it->second.exp; int lv = 1; while (lv < xMax && e >= petNeed(lv)) { e -= petNeed(lv); lv++; } return lv >= xMax ? 1 : e / petNeed(lv); }
inline int petActiveKey(int id) { if (!id) return 0; auto it = pets.find(id); int fm = it == pets.end() ? 0 : it->second.form; return petDefs.count(petKey(id, fm)) ? petKey(id, fm) : id; }
inline float petDamageMul(int id) { auto it = pets.find(id); bool hungry = it != pets.end() && it->second.food <= 0; return pAtkRate * (1 + 0.01f * (petLevel(id) - 1)) * (hungry ? 0.5f : 1); }   // pAtkRate real; +1%/nivel e metade com fome [EST]
inline void petTick(int id, float dt) { if (!id) return; auto it = petDefs.find(petActiveKey(id)); petGauge = std::min(1.f, petGauge + (it == petDefs.end() ? 0.00071f : it->second.regen) * FPS * dt); auto& p = pets[id]; p.food = std::max(0.f, p.food - dt * 0.8f); }   // [EST] fome: 3000 ~ 1 h
inline void petOnHit(int id) { if (id) petGauge = std::min(1.f, petGauge + pOnHit * pMpRec); }                                  // constantes reais de GlobalConst; a combinacao e [EST]
inline bool petReady() { return petGauge >= 1; }
inline void petFire() { petGauge = 0; }
inline bool petOnKill(int id, float monsterExp) { if (!id) return false; int a = petLevel(id); pets[id].exp += xKill * (1 + std::log10(1 + std::max(0.f, monsterExp))); return petLevel(id) > a; }   // true = subiu de nivel [EST]
inline bool petCanEvolve(int id) { auto it = petDefs.find(id); return it != petDefs.end() && it->second.maxEvo > 0 && it->second.evo && pets[id].form < it->second.maxEvo; }
enum PetRes { PET_OK, PET_NOT_ITEM, PET_NONE, PET_LOW_LEVEL, PET_NO_EVO, PET_FULL };
inline bool isPetItem(int item) { return petItems.count(item) > 0; }
inline PetRes petUseItem(int item, int id) {   // PET_OK = consumir o item (e recarregar o modelo se a forma mudou)
    auto it = petItems.find(item); if (it == petItems.end()) return PET_NOT_ITEM; if (!id) return PET_NONE; auto& p = pets[id]; const PetItem& q = it->second;
    if (q.op == "evolve") { if (!petCanEvolve(id)) return PET_NO_EVO; if (petLevel(id) < q.minLv) return PET_LOW_LEVEL; p.form++; petGauge = 0; return PET_OK; }
    if (q.op == "regress") { if (p.form <= 0) return PET_NO_EVO; p.form--; petGauge = 0; return PET_OK; }
    if (q.op == "feed") { if (p.food >= 6000) return PET_FULL; p.food = std::min(6000.f, p.food + q.val); return PET_OK; }
    return PET_NOT_ITEM; }
inline std::string savePets() { std::string s; char b[64]; for (auto& kv : pets) { snprintf(b, sizeof b, "%s%d:%.0f:%.0f:%d", s.empty() ? "" : " ", kv.first, kv.second.exp, kv.second.food, kv.second.form); s += b; } return s; }
inline void parsePet(const std::string& tok) { int id, fm; float e, fo; if (sscanf(tok.c_str(), "%d:%f:%f:%d", &id, &e, &fo, &fm) == 4) { PetSave p; p.exp = e; p.food = fo; p.form = fm; pets[id] = p; } }
}   // namespace skillfx
