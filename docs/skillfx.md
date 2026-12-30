# skillfx: buffs e passivas da árvore de skills + barra de MP e evolução dos pets

Arquivos: `tools/skillfx_export.py` (gera `converted/skillfx/skillfx.txt` e `pets.txt`), `engine/skillfx.h` (lógica, só biblioteca padrão), `build/skillfx_test.cpp` (teste), `tools/skillfx_apply.py` (aplica a integração abaixo).

## Integração em gcgame.cpp

Forma recomendada, que faz exatamente os passos listados no fim deste arquivo (por âncora de texto; se alguma âncora mudou, não grava nada e diz qual):

```
PYTHONIOENCODING=utf-8 python tools/skillfx_export.py
python tools/skillfx_apply.py engine/gcgame.cpp engine/gcgame.new.cpp     # conferir o diff e trocar
```

Fora do .cpp:
1. Copiar `converted/skillfx/` para `skillfx/` na raiz de dados do jogo (ao lado de `skills/`, `chars/`, `pets/`). Sem a pasta, o jogo imprime `sem skillfx` e segue como antes.
2. `converted/pets/<id>_1/` precisa estar junto dos outros pets, e `pets.txt` do motor com as linhas `<id>_1`.

Controles: segurar BAIXO e apertar o botão de especial 1..4 liga o 1º..4º buff aprendido. Auras são liga/desliga. Buffs que no original saem de uma skill de slot (`trig=cast`) ligam ao soltar o especial.

Mudanças visíveis de regra: a barra de MP passa a ter 3 divisões; a 4ª exige a passiva "Aumenta o Limite de MP". O pet carrega pela taxa do script mais ganho por golpe (sai o x3 provisório), então fica mais lento quando não se ataca.

## Formato de skillfx.txt

`fx <id> trig=<gatilho> char= job= grp= lv= [req=ids] [while=id] [dur=s] [cd=s] <efeitos> src=real|texto|est [est=campos] ref=<origem>`

- Gatilhos: `passive`, `buff` (BAIXO + especial), `cast` (ao soltar a skill do slot), `castof`, `hit`, `crit`, `multihit`, `combo`, `kill`, `hurt`, `hurtmany`, `idle`, `lowhp`, `start`, `mod` (altera a duração de outro grupo).
- Por `grp` só vale o maior nível aprendido. `base=1`: o personagem já tem de início.
- `src=real`: BuffInfo.stg, Char_Script, skills.txt ou GlobalConst. `texto`: interpretado da descrição. `est`: estimativa. `est=dur,cd` diz quais campos da linha são estimados mesmo quando o resto é real.
- `move <id>`: passiva que só libera golpe/movimento; não há número para aplicar aqui.

## O que é estimativa [EST]

- Campos listados em `est=` de cada linha (principalmente recarga e duração de buffs sem valor no script).
- "Atingido continuamente" = 3 golpes em 3 s; roubo de HP no máximo 4x por segundo; unidade da regeneração de HP; conversão dano/MP do escudo de mana.
- Debuffs e atordoamento valem para todos os monstros da tela, não por alvo. Dano contínuo é por monstro, dura 3 s e não mata.
- Pet: curva de exp e nível, exp por abate, fome, +1% de dano por nível, combinação das constantes (os valores `onhit`, `mprec` e `atkrate` são reais). Preço dos itens de pet.

## O que não funciona ainda

- Exportado mas sem sistema na engine que consuma: barra de fúria do Jin, resistência a queda, ameaça, dreno de MP do inimigo, velocidade de ataque, duração de forma, imunidade a debuff.
- Contra-ataque (COUNT_COOLTIME), atributos de invocações da Ley, armadilhas e golpes/combos novos (linhas `move`).
- Evolução de pet só com modelo convertido: ids 0 a 6 e 29. Os pets 28 e 59 têm template mas o modelo não existe no depot convertido.

## Passos exatos

### 1. Include

Procurar:
```cpp
#include "herocoll.h"
```
Trocar por:
```cpp
#include "herocoll.h"
#include "skillfx.h"
```

### 2. Skill de cada slot, custo e recarga efetivos (antes de `struct SkillDef`)

Procurar:
```cpp
struct SkillDef { int id, ch, job;
```
Trocar por:
```cpp
static int spSkill[4] = {0, 0, 0, 0}; static int fxHits = 0; static bool fxCrit = false; static float fxHp = 1;   // skill do slot; golpes do quadro; multiplicador de HP max aplicado
static float spc(int i) { if (skillfx::isActive(spSkill[i])) for (auto& a : skillfx::act) if (a.f->id == spSkill[i] && a.f->toggle()) return 0; if (skillfx::noSpecial()) return 99; return spCost[i] * skillfx::costMul(spSkill[i], i == 3); }   // aura ligada: desligar e de graca
static float spcd(int i) { return skillfx::cooldown(spCool[i], spSkill[i], spCost[i] < 0.85f, i == 3); }
struct SkillDef { int id, ch, job;
```

### 3. Salvar exp/fome/forma dos pets

Procurar:
```cpp
static void saveExtra(FILE* f) { fprintf(f, "pet %d
```
Trocar por:
```cpp
static void saveExtra(FILE* f) { fprintf(f, "petfx %s\n", skillfx::savePets().c_str()); fprintf(f, "pet %d
```

### 4. Carregar exp/fome/forma dos pets

Procurar:
```cpp
else if (k == "pet") is >> activePet;
```
Trocar por:
```cpp
else if (k == "petfx") { std::string q; skillfx::pets.clear(); while (is >> q) skillfx::parsePet(q); } else if (k == "pet") is >> activePet;
```

### 5. Usar itens de pet no inventario (evolucao, regressao, racao)

Procurar:
```cpp
if (petByItem.count(d.id)) { activePet = activePet == petByItem[d.id]
```
Trocar por:
```cpp
if (skillfx::isPetItem(d.id)) { auto r = skillfx::petUseItem(d.id, activePet);
                            static const char* why[] = {"", "", "Equipe um pet primeiro.", "O pet ainda não tem nível para esta evolução.", "Este pet não evolui.", "O pet já está satisfeito."};
                            if (r == skillfx::PET_OK) { inventory.erase(inventory.begin() + ii); sfx("item_use"); saveGame(); } else { toast(why[r]); sfx("ui_back"); } }
                        else if (petByItem.count(d.id)) { activePet = activePet == petByItem[d.id]
```

### 6. Recalcular passivas ao trocar de personagem/classe ou aprender skill (loadPlayer)

Procurar:
```cpp
if (key == loadedChar && !gReloadChar) return true; gReloadChar = false;
```
Trocar por:
```cpp
if (key == loadedChar && !gReloadChar) return true; gReloadChar = false; skillfx::recompute(learned, cid < 0 ? 0 : cid, job);
```

### 7. Guardar a skill de cada slot (loadPlayer)

Procurar:
```cpp
int want = best.count(K_SP1 + q) ? best[K_SP1 + q].first : 0;
```
Trocar por:
```cpp
int want = best.count(K_SP1 + q) ? best[K_SP1 + q].first : fall.count(K_SP1 + q) ? fall[K_SP1 + q].first : 0; spSkill[q] = want;
```

### 8. Bases de velocidade do personagem (loadPlayer)

Procurar:
```cpp
if (cdef.run > 0) RUN_SPEED = cdef.run;
```
Trocar por:
```cpp
if (cdef.run > 0) RUN_SPEED = cdef.run; skillfx::baseWalk = (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED) / 22000; skillfx::baseRun = (PHYS.run > 0 ? PHYS.run : RUN_SPEED) / 22000; skillfx::baseJump = PHYS.jumpY / 17600;
```

### 9. Limite de MP: 3 barras, 4 com "Aumenta o Limite de MP"

Procurar:
```cpp
float mp = 1; const float mpMax = 4.f;
```
Trocar por:
```cpp
float mp = 1; float mpMax = 4.f;
```

### 10. Inicio da fase

Procurar:
```cpp
fminf(playerHpMax, keepHp + playerHpMax * 0.3f);
```
Trocar por:
```cpp
fminf(playerHpMax, keepHp + playerHpMax * 0.3f);
        fxHp = skillfx::maxHpMul(); playerHpMax *= fxHp; hero.maxHp = playerHpMax; hero.hp = resetHp || keepHp <= 0 ? playerHpMax : fminf(playerHpMax, keepHp + playerHpMax * 0.3f); hero.hpShow = hero.hp; if (idx == 0) skillfx::onStage(hero.hp, playerHpMax, mp); else if (resetHp) skillfx::onDeath();
```

### 11. Carregar os dados

Procurar:
```cpp
loadSkills(root); loadFont(
```
Trocar por:
```cpp
loadSkills(root); if (!skillfx::load(root + "/skillfx")) fprintf(stderr, "sem skillfx\n"); loadFont(
```

### 12. Pets: formas evoluidas com chave propria (1000 + id)

Procurar:
```cpp
PetDef d; d.id = atoi(l + 4);
```
Trocar por:
```cpp
PetDef d; d.id = atoi(l + 4); if (const char* us = strpbrk(l + 4, " _")) if (*us == '_') d.id = skillfx::petKey(d.id, atoi(us + 1));
```

### 13. Pets: a forma evoluida nao vira item separado

Procurar:
```cpp
petDb[d.id] = d; if (it) {
```
Trocar por:
```cpp
petDb[d.id] = d; if (it && d.id < 1000) {
```

### 14. Pets: itens de evolucao/racao existem no jogo

Procurar:
```cpp
/* [EST] preco: pets eram cash */
```
Trocar por:
```cpp
for (auto& kv : skillfx::petItems) if (!itemDb.count(kv.first)) { ItemDef pi; pi.id = kv.first; pi.slot = "consumivel"; pi.name = kv.second.op == "feed" ? "Ração de Pet" : kv.second.op == "regress" ? "Livro de Regressão de Pet" : "Evolução de Pet" + (kv.second.minLv ? " Nv" + std::to_string(kv.second.minLv) : std::string()); pi.price = kv.second.op == "feed" ? 500 : 3000; itemDb[kv.first] = pi; }   // [EST] precos
        /* [EST] preco: pets eram cash */
```

### 15. Pets: modelo da forma atual

Procurar:
```cpp
if (activePet == petLoaded) return; petLoaded = activePet; petModel = Model(); auto it = petDb.find(activePet);
```
Trocar por:
```cpp
int pk = skillfx::petActiveKey(activePet); if (pk == petLoaded) return; petLoaded = pk; petModel = Model(); auto it = petDb.find(pk);
```

### 16. Quadro: MP, HP, buffs, veneno nos monstros

Procurar:
```cpp
if (hero.state != S_DIE) mp = fminf(mpMax, mp + gMpRegen * dt);
```
Trocar por:
```cpp
mpMax = skillfx::mpMax(); if (hero.state != S_DIE) {
            if (fxHits) { skillfx::onHit(fxHits, fxCrit, hero.hp, playerHpMax, mp); for (int i = 0; i < fxHits; i++) skillfx::petOnHit(activePet); fxHits = 0; fxCrit = false; }
            skillfx::tick(dt, hero.hp, playerHpMax, mp, hero.state == S_IDLE); mp = fmaxf(0, fminf(mpMax, mp + skillfx::mpRegen(gMpRegen) * dt));
            if (float hm = skillfx::maxHpMul(); fabsf(hm - fxHp) > 1e-4f) { playerHpMax *= hm / fxHp; hero.hp *= hm / fxHp; hero.maxHp = playerHpMax; fxHp = hm; }
            if (float cut = skillfx::takeCooldownCut()) for (float& c : spCd) c = fmaxf(0, c - cut); }
        for (auto& m : S.mobs) if (m.fxDotT > 0 && !m.dead) { m.fxDotT -= dt; m.hp = fmaxf(1, m.hp - m.fxDot * dt); }
```

### 17. Campos de dano continuo no monstro (struct Ent)

Procurar:
```cpp
const Anim* rootAn = nullptr; int rootFr = -1; int lv = 1;
```
Trocar por:
```cpp
const Anim* rootAn = nullptr; int rootFr = -1; int lv = 1; float fxDot = 0, fxDotT = 0;
```

### 18. Autoplay: custo efetivo

Procurar:
```cpp
return mp >= spCost[i] && spCd[i] <= 0 && pm.has(ATK[K_SP1 + i].anim); };
```
Trocar por:
```cpp
return mp >= spc(i) && spCd[i] <= 0 && pm.has(ATK[K_SP1 + i].anim); };
```

### 19. Botoes: BAIXO + botao de especial liga o buff 1..4

Procurar:
```cpp
bool any = s1 || s2 || s3 || s4; if (any && !spHeld)
```
Trocar por:
```cpp
{ static bool fh = false; int bi = s1 ? 0 : s2 ? 1 : s3 ? 2 : s4 ? 3 : -1; if (bi < 0) fh = false; else if (fh) s1 = s2 = s3 = s4 = false;
              else if (down && hero.state != S_DIE) { auto v = skillfx::activables(); if (bi < (int)v.size()) { fh = true; s1 = s2 = s3 = s4 = false; auto r = skillfx::activate(v[bi], hero.hp, playerHpMax, mp); sfx(r == skillfx::OK || r == skillfx::OFF ? "item_use" : "ui_back"); } } }
            bool any = s1 || s2 || s3 || s4; if (any && !spHeld)
```

### 20. Pedido de especial: custo efetivo

Procurar:
```cpp
else if (mp < spCost[spReq - 1] || spCd[spReq - 1] > 0) { spReq = 0; sfx("ui_back"); }
```
Trocar por:
```cpp
else if (mp < spc(spReq - 1) || spCd[spReq - 1] > 0) { spReq = 0; sfx("ui_back"); }
```

### 21. Buff que prende o heroi (Vida Facil)

Procurar:
```cpp
prevMx = mx;
```
Trocar por:
```cpp
if (skillfx::rooted()) mx = 0; prevMx = mx;
```

### 22. Golpe: dano

Procurar:
```cpp
* (A.dmgPct / 9.45f) * (0.9f + 0.2f * (rand() / (float)RAND_MAX));
```
Trocar por:
```cpp
* (A.dmgPct / 9.45f) * (0.9f + 0.2f * (rand() / (float)RAND_MAX));
                    { int ci = int(&A - ATK); int si = A.special && ci >= K_SP1 && ci <= K_SP4 ? spSkill[ci - K_SP1] : 0; dmg *= skillfx::dealMul(si, A.special ? skillfx::ATK_SPECIAL : ci == K_DASH ? skillfx::ATK_DASH : ci == K_AIR || ci == K_FLY ? skillfx::ATK_JUMP : skillfx::ATK_NORMAL); }
```

### 23. Golpe: critico

Procurar:
```cpp
int kd = rand() % 1000 < gCritP * 10 ? 1
```
Trocar por:
```cpp
int kd = rand() % 1000 < (gCritP + skillfx::critAdd()) * 10 ? 1
```

### 24. Golpe: dano critico e gatilhos

Procurar:
```cpp
if (kd == 1) dmg *= gCritM;
```
Trocar por:
```cpp
if (kd == 1) { dmg *= gCritM + skillfx::critDmgAdd(); fxCrit = true; } fxHits++; if (float dd = skillfx::dotPerSec(playerAtk)) { m.fxDot = dd; m.fxDotT = 3; }
```

### 25. Golpe: MP ganho

Procurar:
```cpp
if (!A.special) mp = fminf(mpMax, mp + gMpGain);
```
Trocar por:
```cpp
if (!A.special) mp = fminf(mpMax, mp + gMpGain * skillfx::mpGainMul());
```

### 26. Abate

Procurar:
```cpp
if (m.hp <= 0) { m.dead = true; kills++; if (gainExp(m.type->exp)) {
```
Trocar por:
```cpp
if (m.hp <= 0) { m.dead = true; kills++; skillfx::onKill(P.hp, playerHpMax, mp); if (skillfx::petOnKill(activePet, m.type->exp)) toast("Seu pet subiu para o nível " + std::to_string(skillfx::petLevel(activePet)) + "!"); if (gainExp(m.type->exp)) { P.hp /= fxHp; playerHpMax /= fxHp; fxHp = 1;
```

### 27. Especial: condicao

Procurar:
```cpp
if (!spReq || !P.ground || mp < spCost[spReq - 1] || spCd[spReq - 1] > 0) return false;
```
Trocar por:
```cpp
if (!spReq || !P.ground || mp < spc(spReq - 1) || spCd[spReq - 1] > 0) return false;
```

### 28. Especial: custo, recarga e buff da skill

Procurar:
```cpp
mp -= spCost[spReq - 1]; spCd[spReq - 1] = spCool[spReq - 1];
```
Trocar por:
```cpp
mp = fmaxf(0, mp - spc(spReq - 1)); spCd[spReq - 1] = spcd(spReq - 1); skillfx::onSpecial(spSkill[spReq - 1], P.hp, playerHpMax, mp);
```

### 29. Pulo parado

Procurar:
```cpp
if (P.stateT * 55 >= rf) { P.vy = PHYS.jumpY;
```
Trocar por:
```cpp
if (P.stateT * 55 >= rf) { P.vy = PHYS.jumpY * skillfx::jumpMul();
```

### 30. Pulo andando/correndo

Procurar:
```cpp
P.vy = running ? PHYS.runJumpY : PHYS.jumpY; if (running)
```
Trocar por:
```cpp
P.vy = (running ? PHYS.runJumpY : PHYS.jumpY) * skillfx::jumpMul(); if (running)
```

### 31. Velocidade de andar/correr

Procurar:
```cpp
float sp = running ? (PHYS.run > 0 ? PHYS.run : RUN_SPEED) : (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED);
```
Trocar por:
```cpp
float sp = running ? (PHYS.run > 0 ? PHYS.run : RUN_SPEED) : (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED); sp *= running ? skillfx::runMul() : skillfx::walkMul();
```

### 32. Pet: dados da forma atual

Procurar:
```cpp
auto& pdf = petDb[activePet];
```
Trocar por:
```cpp
auto& pdf = petDb[skillfx::petActiveKey(activePet)];
```

### 33. Pet: barra de MP (taxa do script + ganho por golpe; sai o x3)

Procurar:
```cpp
petMp = fminf(1.f, petMp + pdf.mpRegen * 55 * dt * 3);   // [EST] x3: a taxa do script assume ganho tambem por golpe
```
Trocar por:
```cpp
skillfx::petTick(activePet, dt); petMp = skillfx::petGauge;
```

### 34. Pet: dano

Procurar:
```cpp
float dmg = playerAtk * (pdf.dmg > 0 ? pdf.dmg : 9.f) / 9.45f;
```
Trocar por:
```cpp
float dmg = playerAtk * (pdf.dmg > 0 ? pdf.dmg : 9.f) / 9.45f * skillfx::petDamageMul(activePet);
```

### 35. Pet: abate da exp ao pet

Procurar:
```cpp
missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); }
```
Trocar por:
```cpp
missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); skillfx::petOnKill(activePet, m.type->exp); }
```

### 36. Pet: gastar a barra

Procurar:
```cpp
if (petMp >= 1 && near) { petMp = 0;
```
Trocar por:
```cpp
if (petMp >= 1 && near) { petMp = 0; skillfx::petFire();
```

### 37. Dano recebido 1 (golpes da IA original)

Procurar:
```cpp
gHost.hurt = [&](float dmg, float dir, float vx, float vy, int react) { dmg *= gDefMul * supDef();
```
Trocar por:
```cpp
gHost.hurt = [&](float dmg, float dir, float vx, float vy, int react) { auto fh = skillfx::onHurt(dmg * gDefMul * supDef(), false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.blocked) return;
```

### 38. Dano recebido 1: ressuscitar

Procurar:
```cpp
gDmgIn += dmg; P.hp -= dmg; P.flash = 0.15f; hitStop =
```
Trocar por:
```cpp
gDmgIn += dmg; P.hp -= dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; hitStop =
```

### 39. Dano recebido 1: super armadura

Procurar:
```cpp
if (P.hp > 0 && arm) return;
```
Trocar por:
```cpp
if (P.hp > 0 && (arm || fh.noStagger)) return;
```

### 40. Dano recebido 2 (corpo a corpo simples)

Procurar:
```cpp
                        dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg;
                        P.hp -= dmg; P.flash = 0.15f; P.invul = m.atkHits > 1 ? 0.12f : 0.8f; P.vx = m.dir * 220; P.vy = 220; P.combo = 0;
```
Trocar por:
```cpp
                        auto fh = skillfx::onHurt(dmg, false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.reflect > 0) m.hp = fmaxf(1, m.hp - fh.reflect); if (fh.blocked) { P.invul = 0.12f; continue; }
                        dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg;
                        P.hp -= dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = m.atkHits > 1 ? 0.12f : 0.8f; if (P.hp > 0 && fh.noStagger) continue; P.vx = m.dir * 220; P.vy = 220; P.combo = 0;
```

### 41. Dano recebido 3 (projeteis)

Procurar:
```cpp
                dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)(pr.dmg * gDefMul * supDef()), true}); gDmgIn += pr.dmg * gDefMul * supDef();
                pr.life = 0; P.hp -= pr.dmg * gDefMul * supDef(); P.flash = 0.15f; P.invul = 0.8f;
```
Trocar por:
```cpp
                pr.life = 0; auto fh = skillfx::onHurt(pr.dmg * gDefMul * supDef(), true, P.hp, playerHpMax, mp); if (fh.blocked) { P.invul = 0.12f; continue; }
                dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)fh.dmg, true}); gDmgIn += fh.dmg;
                P.hp -= fh.dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = 0.8f; if (P.hp > 0 && fh.noStagger) continue;
```

### 42. HUD: disponibilidade do slot

Procurar:
```cpp
ok = has && mp >= spCost[i] && spCd[i] <= 0;
```
Trocar por:
```cpp
ok = has && mp >= spc(i) && spCd[i] <= 0;
```

### 43. HUD: sombra da recarga

Procurar:
```cpp
(sh - 4) * spCd[i] / spCool[i], 0, 0, 0, 0.55f);
```
Trocar por:
```cpp
(sh - 4) * fminf(1, spCd[i] / spCool[i]), 0, 0, 0, 0.55f);
```

### 44. HUD: icones dos buffs (ativos e em recarga) e barra do pet

Procurar:
```cpp
for (int i = 0; i < 4; i++) {   // slots de skill originais: icone, recarga e o botao do R36S
```
Trocar por:
```cpp
{   float bx = 158 * W / 1024.f, by = H - 108 * H / 768.f + 4, bs = 20; by = H - (111 - 8) * H / 768.f; auto ic = [&](int id, float fr, bool on) {
                    const SkillDef* k = nullptr; for (auto& q : skillDb) if (q.id == id) { k = &q; break; } if (!k) return; if (k->icon.id) quadUV(k->icon.id, bx, by, bs, bs, k->u / k->icon.w, k->v / k->icon.h, k->w / k->icon.w, k->h / k->icon.h); else rect(bx, by, bs, bs, 0.2f, 0.4f, 0.8f, 0.9f);
                    rect(bx, by, bs, bs * (1 - fr), 0, 0, 0, 0.6f); if (on) rect(bx, by - 3, bs * fr, 2, 0.4f, 1, 0.4f); bx += bs + 3; };
                auto v = skillfx::activables(); for (int id : v) if (!skillfx::isActive(id)) { float c = skillfx::cdLeft(id); auto* f = skillfx::find(id); ic(id, f && f->cd > 0 ? 1 - fminf(1, c / f->cd) : 1, false); }
                std::set<int> dn; for (auto& a : skillfx::act) if (dn.insert(a.f->id).second) ic(a.f->id, a.dur >= 9000 ? 1 : fmaxf(0, a.t / a.dur), true);
                if (activePet) { rect(bx + 4, by + 4, 60, 6, 0, 0, 0, 0.7f); rect(bx + 5, by + 5, 58 * skillfx::petGauge, 4, 0.35f, 0.75f, 1); drawText("Pet Nv" + std::to_string(skillfx::petLevel(activePet)), bx + 4, by + 12, 9, 1, 1, 1); } beginFlat(); }
            for (int i = 0; i < 4; i++) {   // slots de skill originais: icone, recarga e o botao do R36S
```

### 45. Especial de suporte generico: nao somar com o buff que o skillfx ja aplica

Procurar:
```cpp
for (auto& q : su->second) if (pf < q.frame && f >= q.frame) { if (q.kind == 'h') {
```
Trocar por:
```cpp
for (auto& q : su->second) if (pf < q.frame && f >= q.frame) { int ss = P.combo >= K_SP1 && P.combo <= K_SP4 ? spSkill[P.combo - K_SP1] : 0; if (ss && skillfx::handles(ss) && (q.kind != 'h' || skillfx::healsOnCast(ss))) continue; if (q.kind == 'h') {
```

