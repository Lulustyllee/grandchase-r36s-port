// buffs.h: buffs com alvo e regras proprias que o skillfx.h nao cobre: confusao (heroi e monstros), invisibilidade, Ankh da Ressurreicao,
// maldicoes do espectro da Ley por monstro, tiro rapido da Lire. Autocontido + skillfx.h. Nao desenha nada: so estado e consultas.
// Tempo em segundos; o original conta quadros de 1/55 s. [EST] = nao achado nos dados nem no executavel.
// Congelar, atordoar, veneno e queimadura sao do status.h; aqui ficam so os numeros de ligacao (DOTS).
#pragma once
#include "skillfx.h"

namespace buffs {
enum Id { CONFUSION, INVISIBLE, ANKH, BACKSTEP, APPEAR, CURSE_DEF, CURSE_ATK, CURSE_DOT, N_IDS };
struct Def { const char* egc; float dur, atk, mdef, matk, tick; bool endOnDie, endOnStage; };
inline const Def DEFS[N_IDS] = {
    {"EGC_EFFECT_CONFUSION",                4, 0,    1,     1,     0,    true,  true},    // 3 a 15 s conforme o golpe (4 = o mais comum nas fases): passe a duracao do golpe
    {"EGC_EFFECT_INVISIBLE",               20, 0,    1,     1,     0,    true,  true},    // acompanha o esconder do Lass
    {"EGC_EFFECT_ANKH_OF_RESURRECTION",    50, 0,    1,     1,     0,    false, false},   // duracao dada por quem aplica [EST 50]
    {"EGC_EFFECT_BACKSTEP",                10, 0.5f, 1,     1,     0,    true,  true},    // [EST] duracao: vem do item
    {"EGC_EFFECT_BACKSTEP_APPEAR",          3, 0.5f, 1,     1,     0,    true,  true},    // 3 s reais ao reaparecer
    {"EGC_EFFECT_LEY3_HAUNT_CURSE01_MON",   7, 0,    0.93f, 1,     0,    true,  true},
    {"EGC_EFFECT_LEY3_HAUNT_CURSE02_MON",   7, 0,    1,     0.93f, 0,    true,  true},
    {"EGC_EFFECT_LEY3_HAUNT_CURSE03_MON",   7, 0,    1,     1,     -160, true,  true},
};
struct On { float t = 0, dur = 0; bool longAnkh = false; };
struct Set { On a[N_IDS]; bool has(Id i) const { return a[i].t > 0; } };
inline Set hero; inline std::map<int, Set> mons;   // mons: chave = id unico do monstro no motor

// ---------------------------------------------------------------- aplicar / tirar
inline void put(Set& s, Id i, float dur) { On& o = s.a[i]; if (dur <= 0) dur = DEFS[i].dur; bool fresh = o.t <= 0; if (dur > o.t) o.t = o.dur = dur; if (fresh && i == ANKH) o.longAnkh = o.t > 50; }   // renovar nunca encurta
inline void giveHero(Id i, float dur = 0) { put(hero, i, dur); }
inline void giveMon(int uid, Id i, float dur = 0) { put(mons[uid], i, dur); }
inline void dropHero(Id i) { bool on = hero.has(i); hero.a[i] = On(); if (on && i == BACKSTEP) put(hero, APPEAR, 0); }
inline void forgetMon(int uid) { mons.erase(uid); }                                   // monstro morreu ou saiu
inline void clean(Set& s, bool stage) { for (int i = 0; i < N_IDS; i++) if (stage ? DEFS[i].endOnStage : DEFS[i].endOnDie) s.a[i] = On(); }
inline void onStage() { clean(hero, true); mons.clear(); }
inline void onDeath() { clean(hero, false); }
inline void step(Set& s, float dt) { for (auto& o : s.a) if (o.t > 0) o.t = std::max(0.f, o.t - dt); }
inline void tick(float dt) { bool bs = hero.has(BACKSTEP); step(hero, dt); if (bs && !hero.has(BACKSTEP)) put(hero, APPEAR, 0);
    for (auto it = mons.begin(); it != mons.end();) { step(it->second, dt); bool any = false; for (auto& o : it->second.a) any |= o.t > 0; it = any ? std::next(it) : mons.erase(it); } }

// ---------------------------------------------------------------- heroi
inline float invertX(float mx) { return hero.has(CONFUSION) ? -mx : mx; }              // confusao troca esquerda e direita
inline bool hidden() { return skillfx::hidden() || hero.has(INVISIBLE) || hero.has(BACKSTEP); }   // a IA nao deve escolher o heroi como alvo
inline float alpha() { return hidden() ? 0.4f : 1.f; }                                 // [EST] opacidade: o original usa um modo de desenho proprio
inline float atkMul() { float m = 0; for (int i = 0; i < N_IDS; i++) if (hero.has((Id)i)) m += DEFS[i].atk; return 1 + m; }
inline void reveal() { hero.a[INVISIBLE] = On(); dropHero(BACKSTEP); }                 // chamar quando o heroi ataca ou entra em animacao de dano
inline float speedVx() { return 0.02f; }                                               // Super Pulo do Lass: avanco em u/quadro no primeiro quadro
// Tiro Veloz da Lire: nao acelera a animacao; deixa emendar o proximo tiro a partir deste quadro. shot = 1..3; -1 = buff desligado
inline int shotChainFrame(int shot) { if (!skillfx::isActive(150)) return -1; return shot == 1 ? 24 : 22; }
// Ordem: Ankh (100%) e depois as sobrevidas de skill (Dio, Lime, Ryan). Chamar com hp <= 0 no lugar de skillfx::tryRevive.
inline bool tryRevive(float& hp, float maxHp) {
    if (hero.has(ANKH)) { hp = maxHp * (hero.a[ANKH].longAnkh ? 0.5f : 0.2f); hero.a[ANKH] = On(); return true; }
    if (!skillfx::tryRevive(hp, maxHp)) return false; return true; }

// ---------------------------------------------------------------- monstros
inline const Set* mon(int uid) { auto it = mons.find(uid); return it == mons.end() ? nullptr : &it->second; }
inline bool confused(int uid) { auto* s = mon(uid); return s && s->has(CONFUSION); }   // [EST] em monstro: anda ao contrario e nao ataca
inline float monAtkMul(int uid) { auto* s = mon(uid); float m = 1; if (s) for (int i = 0; i < N_IDS; i++) if (s->has((Id)i)) m *= DEFS[i].matk; return m; }
inline float dmgTakenMul(int uid) { auto* s = mon(uid); float d = 1; if (s) for (int i = 0; i < N_IDS; i++) if (s->has((Id)i)) d *= DEFS[i].mdef; return 1 / d; }   // defesa x0.93 = dano /0.93
inline float monDot(int uid) { auto* s = mon(uid); return s && s->has(CURSE_DOT) ? -DEFS[CURSE_DOT].tick : 0; }   // valor cru do script por pulso; a conversao para HP e do status.h
// Espectro da Ley acertou um monstro. Dados: 7 s no nivel 1 e 10 s no nivel 2. [EST] quais skills ligam cada maldicao de monstro (pelos nomes)
inline void leyHauntHit(int uid) { static const struct { int lv1, lv2; Id id; } T[] = {{1431, 1432, CURSE_DEF}, {1429, 1430, CURSE_ATK}, {1433, 1434, CURSE_DOT}};
    for (auto& c : T) if (skillfx::knows(c.lv2)) giveMon(uid, c.id, 10); else if (skillfx::knows(c.lv1)) giveMon(uid, c.id, 7); }

// ---------------------------------------------------------------- ligacao com o status.h (duracao em s; tick = valor cru do BuffInfo)
struct Dot { const char* attack; const char* egc; float dur, tick; };
inline const Dot DOTS[] = {
    {"DT_FIRE_ARROW", "EGC_SKILLEFFECT_FIREARROW_DOTDAMAGE", 5, -0.8f}, {"DT_FIRE_ARROW_EX", "EGC_SKILLEFFECT_FIREARROW_DOTDAMAGE", 5, -0.8f},
    {"DT_POISON_ARROW", "EGC_SKILLEFFECT_POISONARROW_DOTDAMAGE", 6, 0},   // no heroi: -0.0035 de MP por quadro, um pulso de dano a cada 10 quadros; 5 toques em duas das teclas de entrada tiram o veneno (quais teclas: [EST] esquerda/direita)
};
}   // namespace buffs
