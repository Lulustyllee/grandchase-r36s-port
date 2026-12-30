"""Aplica a integracao de engine/skillfx.h no gcgame.cpp (mesmos passos de docs/skillfx.md, por ancora de texto e nao por numero de linha).
Uso: python tools/skillfx_apply.py <entrada.cpp> <saida.cpp>     ou   --doc para imprimir os passos em markdown.
Para sem gravar nada se alguma ancora sumiu ou nao for unica."""
import sys
E = []   # (titulo, ancora, substituto)
def e(t, a, b): E.append((t, a, b))
def after(t, a, ins): e(t, a, a + ins)
def before(t, a, ins): e(t, a, ins + a)

after('Include', '#include "herocoll.h"\n', '#include "skillfx.h"\n')
before('Skill de cada slot, custo e recarga efetivos (antes de `struct SkillDef`)', 'struct SkillDef { int id, ch, job;', '''static int spSkill[4] = {0, 0, 0, 0}; static int fxHits = 0; static bool fxCrit = false; static float fxHp = 1;   // skill do slot; golpes do quadro; multiplicador de HP max aplicado
static float spc(int i) { if (skillfx::isActive(spSkill[i])) for (auto& a : skillfx::act) if (a.f->id == spSkill[i] && a.f->toggle()) return 0; if (skillfx::noSpecial()) return 99; return spCost[i] * skillfx::costMul(spSkill[i], i == 3); }   // aura ligada: desligar e de graca
static float spcd(int i) { return skillfx::cooldown(spCool[i], spSkill[i], spCost[i] < 0.85f, i == 3); }
''')
e('Salvar exp/fome/forma dos pets', 'static void saveExtra(FILE* f) { fprintf(f, "pet %d', '')
E.pop()
e('Salvar exp/fome/forma dos pets', 'static void saveExtra(FILE* f) { fprintf(f, "pet %d', 'static void saveExtra(FILE* f) { fprintf(f, "petfx %s\\n", skillfx::savePets().c_str()); fprintf(f, "pet %d')
e('Carregar exp/fome/forma dos pets', 'else if (k == "pet") is >> activePet;', 'else if (k == "petfx") { std::string q; skillfx::pets.clear(); while (is >> q) skillfx::parsePet(q); } else if (k == "pet") is >> activePet;')
before('Usar itens de pet no inventario (evolucao, regressao, racao)', 'if (petByItem.count(d.id)) { activePet = activePet == petByItem[d.id]', '''if (skillfx::isPetItem(d.id)) { auto r = skillfx::petUseItem(d.id, activePet);
                            static const char* why[] = {"", "", "Equipe um pet primeiro.", "O pet ainda não tem nível para esta evolução.", "Este pet não evolui.", "O pet já está satisfeito."};
                            if (r == skillfx::PET_OK) { inventory.erase(inventory.begin() + ii); sfx("item_use"); saveGame(); } else { toast(why[r]); sfx("ui_back"); } }
                        else ''')
e('Recalcular passivas ao trocar de personagem/classe ou aprender skill (loadPlayer)', 'if (key == loadedChar && !gReloadChar) return true; gReloadChar = false;', 'if (key == loadedChar && !gReloadChar) return true; gReloadChar = false; skillfx::recompute(learned, cid < 0 ? 0 : cid, job);')
e('Guardar a skill de cada slot (loadPlayer)', 'int want = best.count(K_SP1 + q) ? best[K_SP1 + q].first : 0;', 'int want = best.count(K_SP1 + q) ? best[K_SP1 + q].first : fall.count(K_SP1 + q) ? fall[K_SP1 + q].first : 0; spSkill[q] = want;')
after('Bases de velocidade do personagem (loadPlayer)', 'if (cdef.run > 0) RUN_SPEED = cdef.run;', ' skillfx::baseWalk = (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED) / 22000; skillfx::baseRun = (PHYS.run > 0 ? PHYS.run : RUN_SPEED) / 22000; skillfx::baseJump = PHYS.jumpY / 17600;')
e('Limite de MP: 3 barras, 4 com "Aumenta o Limite de MP"', 'float mp = 1; const float mpMax = 4.f;', 'float mp = 1; float mpMax = 4.f;')
after('Inicio da fase', 'fminf(playerHpMax, keepHp + playerHpMax * 0.3f);\n', '''        fxHp = skillfx::maxHpMul(); playerHpMax *= fxHp; hero.maxHp = playerHpMax; hero.hp = resetHp || keepHp <= 0 ? playerHpMax : fminf(playerHpMax, keepHp + playerHpMax * 0.3f); hero.hpShow = hero.hp; if (idx == 0) skillfx::onStage(hero.hp, playerHpMax, mp); else if (resetHp) skillfx::onDeath();
''')
e('Carregar os dados', 'loadSkills(root); loadFont(', 'loadSkills(root); if (!skillfx::load(root + "/skillfx")) fprintf(stderr, "sem skillfx\\n"); loadFont(')
e('Pets: formas evoluidas com chave propria (1000 + id)', 'PetDef d; d.id = atoi(l + 4);', 'PetDef d; d.id = atoi(l + 4); if (const char* us = strpbrk(l + 4, " _")) if (*us == \'_\') d.id = skillfx::petKey(d.id, atoi(us + 1));')
e('Pets: a forma evoluida nao vira item separado', 'petDb[d.id] = d; if (it) {', 'petDb[d.id] = d; if (it && d.id < 1000) {')
e('Pets: itens de evolucao/racao existem no jogo', '/* [EST] preco: pets eram cash */', '''for (auto& kv : skillfx::petItems) if (!itemDb.count(kv.first)) { ItemDef pi; pi.id = kv.first; pi.slot = "consumivel"; pi.name = kv.second.op == "feed" ? "Ração de Pet" : kv.second.op == "regress" ? "Livro de Regressão de Pet" : "Evolução de Pet" + (kv.second.minLv ? " Nv" + std::to_string(kv.second.minLv) : std::string()); pi.price = kv.second.op == "feed" ? 500 : 3000; itemDb[kv.first] = pi; }   // [EST] precos
        /* [EST] preco: pets eram cash */''')
e('Pets: modelo da forma atual', 'if (activePet == petLoaded) return; petLoaded = activePet; petModel = Model(); auto it = petDb.find(activePet);', 'int pk = skillfx::petActiveKey(activePet); if (pk == petLoaded) return; petLoaded = pk; petModel = Model(); auto it = petDb.find(pk);')
e('Quadro: MP, HP, buffs, veneno nos monstros', 'if (hero.state != S_DIE) mp = fminf(mpMax, mp + gMpRegen * dt);', '''mpMax = skillfx::mpMax(); if (hero.state != S_DIE) {
            if (fxHits) { skillfx::onHit(fxHits, fxCrit, hero.hp, playerHpMax, mp); for (int i = 0; i < fxHits; i++) skillfx::petOnHit(activePet); fxHits = 0; fxCrit = false; }
            skillfx::tick(dt, hero.hp, playerHpMax, mp, hero.state == S_IDLE); mp = fmaxf(0, fminf(mpMax, mp + skillfx::mpRegen(gMpRegen) * dt));
            if (float hm = skillfx::maxHpMul(); fabsf(hm - fxHp) > 1e-4f) { playerHpMax *= hm / fxHp; hero.hp *= hm / fxHp; hero.maxHp = playerHpMax; fxHp = hm; }
            if (float cut = skillfx::takeCooldownCut()) for (float& c : spCd) c = fmaxf(0, c - cut); }
        for (auto& m : S.mobs) if (m.fxDotT > 0 && !m.dead) { m.fxDotT -= dt; m.hp = fmaxf(1, m.hp - m.fxDot * dt); }''')
after('Campos de dano continuo no monstro (struct Ent)', 'const Anim* rootAn = nullptr; int rootFr = -1; int lv = 1;', ' float fxDot = 0, fxDotT = 0;')
e('Autoplay: custo efetivo', 'return mp >= spCost[i] && spCd[i] <= 0 && pm.has(ATK[K_SP1 + i].anim); };', 'return mp >= spc(i) && spCd[i] <= 0 && pm.has(ATK[K_SP1 + i].anim); };')
e('Botoes: BAIXO + botao de especial liga o buff 1..4', 'bool any = s1 || s2 || s3 || s4; if (any && !spHeld)', '''{ static bool fh = false; int bi = s1 ? 0 : s2 ? 1 : s3 ? 2 : s4 ? 3 : -1; if (bi < 0) fh = false; else if (fh) s1 = s2 = s3 = s4 = false;
              else if (down && hero.state != S_DIE) { auto v = skillfx::activables(); if (bi < (int)v.size()) { fh = true; s1 = s2 = s3 = s4 = false; auto r = skillfx::activate(v[bi], hero.hp, playerHpMax, mp); sfx(r == skillfx::OK || r == skillfx::OFF ? "item_use" : "ui_back"); } } }
            bool any = s1 || s2 || s3 || s4; if (any && !spHeld)''')
e('Pedido de especial: custo efetivo', 'else if (mp < spCost[spReq - 1] || spCd[spReq - 1] > 0) { spReq = 0; sfx("ui_back"); }', 'else if (mp < spc(spReq - 1) || spCd[spReq - 1] > 0) { spReq = 0; sfx("ui_back"); }')
before('Buff que prende o heroi (Vida Facil)', 'prevMx = mx;\n', 'if (skillfx::rooted()) mx = 0; ')
e('Golpe: dano', '* (A.dmgPct / 9.45f) * (0.9f + 0.2f * (rand() / (float)RAND_MAX));\n', '''* (A.dmgPct / 9.45f) * (0.9f + 0.2f * (rand() / (float)RAND_MAX));
                    { int ci = int(&A - ATK); int si = A.special && ci >= K_SP1 && ci <= K_SP4 ? spSkill[ci - K_SP1] : 0; dmg *= skillfx::dealMul(si, A.special ? skillfx::ATK_SPECIAL : ci == K_DASH ? skillfx::ATK_DASH : ci == K_AIR || ci == K_FLY ? skillfx::ATK_JUMP : skillfx::ATK_NORMAL); }
''')
e('Golpe: critico', 'int kd = rand() % 1000 < gCritP * 10 ? 1', 'int kd = rand() % 1000 < (gCritP + skillfx::critAdd()) * 10 ? 1')
e('Golpe: dano critico e gatilhos', 'if (kd == 1) dmg *= gCritM;', 'if (kd == 1) { dmg *= gCritM + skillfx::critDmgAdd(); fxCrit = true; } fxHits++; if (float dd = skillfx::dotPerSec(playerAtk)) { m.fxDot = dd; m.fxDotT = 3; }')
e('Golpe: MP ganho', 'if (!A.special) mp = fminf(mpMax, mp + gMpGain);', 'if (!A.special) mp = fminf(mpMax, mp + gMpGain * skillfx::mpGainMul());')
e('Abate', 'if (m.hp <= 0) { m.dead = true; kills++; if (gainExp(m.type->exp)) {', 'if (m.hp <= 0) { m.dead = true; kills++; skillfx::onKill(P.hp, playerHpMax, mp); if (skillfx::petOnKill(activePet, m.type->exp)) toast("Seu pet subiu para o nível " + std::to_string(skillfx::petLevel(activePet)) + "!"); if (gainExp(m.type->exp)) { P.hp /= fxHp; playerHpMax /= fxHp; fxHp = 1;')
e('Especial: condicao', 'if (!spReq || !P.ground || mp < spCost[spReq - 1] || spCd[spReq - 1] > 0) return false;', 'if (!spReq || !P.ground || mp < spc(spReq - 1) || spCd[spReq - 1] > 0) return false;')
e('Especial: custo, recarga e buff da skill', 'mp -= spCost[spReq - 1]; spCd[spReq - 1] = spCool[spReq - 1];', 'mp = fmaxf(0, mp - spc(spReq - 1)); spCd[spReq - 1] = spcd(spReq - 1); skillfx::onSpecial(spSkill[spReq - 1], P.hp, playerHpMax, mp);')
e('Pulo parado', 'if (P.stateT * 55 >= rf) { P.vy = PHYS.jumpY;', 'if (P.stateT * 55 >= rf) { P.vy = PHYS.jumpY * skillfx::jumpMul();')
e('Pulo andando/correndo', 'P.vy = running ? PHYS.runJumpY : PHYS.jumpY; if (running)', 'P.vy = (running ? PHYS.runJumpY : PHYS.jumpY) * skillfx::jumpMul(); if (running)')
after('Velocidade de andar/correr', 'float sp = running ? (PHYS.run > 0 ? PHYS.run : RUN_SPEED) : (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED);', ' sp *= running ? skillfx::runMul() : skillfx::walkMul();')
e('Pet: dados da forma atual', 'auto& pdf = petDb[activePet];', 'auto& pdf = petDb[skillfx::petActiveKey(activePet)];')
e('Pet: barra de MP (taxa do script + ganho por golpe; sai o x3)', 'petMp = fminf(1.f, petMp + pdf.mpRegen * 55 * dt * 3);   // [EST] x3: a taxa do script assume ganho tambem por golpe', 'skillfx::petTick(activePet, dt); petMp = skillfx::petGauge;')
e('Pet: dano', 'float dmg = playerAtk * (pdf.dmg > 0 ? pdf.dmg : 9.f) / 9.45f;', 'float dmg = playerAtk * (pdf.dmg > 0 ? pdf.dmg : 9.f) / 9.45f * skillfx::petDamageMul(activePet);')
e('Pet: abate da exp ao pet', 'missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); }', 'missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); skillfx::petOnKill(activePet, m.type->exp); }')
e('Pet: gastar a barra', 'if (petMp >= 1 && near) { petMp = 0;', 'if (petMp >= 1 && near) { petMp = 0; skillfx::petFire();')
e('Dano recebido 1 (golpes da IA original)', 'gHost.hurt = [&](float dmg, float dir, float vx, float vy, int react) { dmg *= gDefMul * supDef();', 'gHost.hurt = [&](float dmg, float dir, float vx, float vy, int react) { auto fh = skillfx::onHurt(dmg * gDefMul * supDef(), false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.blocked) return;')
e('Dano recebido 1: ressuscitar', 'gDmgIn += dmg; P.hp -= dmg; P.flash = 0.15f; hitStop =', 'gDmgIn += dmg; P.hp -= dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; hitStop =')
e('Dano recebido 1: super armadura', 'if (P.hp > 0 && arm) return;', 'if (P.hp > 0 && (arm || fh.noStagger)) return;')
e('Dano recebido 2 (corpo a corpo simples)', '''                        dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg;
                        P.hp -= dmg; P.flash = 0.15f; P.invul = m.atkHits > 1 ? 0.12f : 0.8f; P.vx = m.dir * 220; P.vy = 220; P.combo = 0;
''', '''                        auto fh = skillfx::onHurt(dmg, false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.reflect > 0) m.hp = fmaxf(1, m.hp - fh.reflect); if (fh.blocked) { P.invul = 0.12f; continue; }
                        dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg;
                        P.hp -= dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = m.atkHits > 1 ? 0.12f : 0.8f; if (P.hp > 0 && fh.noStagger) continue; P.vx = m.dir * 220; P.vy = 220; P.combo = 0;
''')
e('Dano recebido 3 (projeteis)', '''                dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)(pr.dmg * gDefMul * supDef()), true}); gDmgIn += pr.dmg * gDefMul * supDef();
                pr.life = 0; P.hp -= pr.dmg * gDefMul * supDef(); P.flash = 0.15f; P.invul = 0.8f;''', '''                pr.life = 0; auto fh = skillfx::onHurt(pr.dmg * gDefMul * supDef(), true, P.hp, playerHpMax, mp); if (fh.blocked) { P.invul = 0.12f; continue; }
                dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)fh.dmg, true}); gDmgIn += fh.dmg;
                P.hp -= fh.dmg; if (P.hp <= 0) skillfx::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = 0.8f; if (P.hp > 0 && fh.noStagger) continue;''')
e('HUD: disponibilidade do slot', 'ok = has && mp >= spCost[i] && spCd[i] <= 0;', 'ok = has && mp >= spc(i) && spCd[i] <= 0;')
e('HUD: sombra da recarga', '(sh - 4) * spCd[i] / spCool[i], 0, 0, 0, 0.55f);', '(sh - 4) * fminf(1, spCd[i] / spCool[i]), 0, 0, 0, 0.55f);')
before('HUD: icones dos buffs (ativos e em recarga) e barra do pet', 'for (int i = 0; i < 4; i++) {   // slots de skill originais: icone, recarga e o botao do R36S\n', '''{   float bx = 158 * W / 1024.f, by = H - 108 * H / 768.f + 4, bs = 20; by = H - (111 - 8) * H / 768.f; auto ic = [&](int id, float fr, bool on) {
                    const SkillDef* k = nullptr; for (auto& q : skillDb) if (q.id == id) { k = &q; break; } if (!k) return; if (k->icon.id) quadUV(k->icon.id, bx, by, bs, bs, k->u / k->icon.w, k->v / k->icon.h, k->w / k->icon.w, k->h / k->icon.h); else rect(bx, by, bs, bs, 0.2f, 0.4f, 0.8f, 0.9f);
                    rect(bx, by, bs, bs * (1 - fr), 0, 0, 0, 0.6f); if (on) rect(bx, by - 3, bs * fr, 2, 0.4f, 1, 0.4f); bx += bs + 3; };
                auto v = skillfx::activables(); for (int id : v) if (!skillfx::isActive(id)) { float c = skillfx::cdLeft(id); auto* f = skillfx::find(id); ic(id, f && f->cd > 0 ? 1 - fminf(1, c / f->cd) : 1, false); }
                std::set<int> dn; for (auto& a : skillfx::act) if (dn.insert(a.f->id).second) ic(a.f->id, a.dur >= 9000 ? 1 : fmaxf(0, a.t / a.dur), true);
                if (activePet) { rect(bx + 4, by + 4, 60, 6, 0, 0, 0, 0.7f); rect(bx + 5, by + 5, 58 * skillfx::petGauge, 4, 0.35f, 0.75f, 1); drawText("Pet Nv" + std::to_string(skillfx::petLevel(activePet)), bx + 4, by + 12, 9, 1, 1, 1); } beginFlat(); }
            ''')
e('Especial de suporte generico: nao somar com o buff que o skillfx ja aplica', "for (auto& q : su->second) if (pf < q.frame && f >= q.frame) { if (q.kind == 'h') {", "for (auto& q : su->second) if (pf < q.frame && f >= q.frame) { int ss = P.combo >= K_SP1 && P.combo <= K_SP4 ? spSkill[P.combo - K_SP1] : 0; if (ss && skillfx::handles(ss) && (q.kind != 'h' || skillfx::healsOnCast(ss))) continue; if (q.kind == 'h') {")
E = [x for x in E if x[1] != x[2]]

def main():
    if sys.argv[1:] == ['--doc']:
        for i, (t, a, b) in enumerate(E, 1): print('### %d. %s\n\nProcurar:\n```cpp\n%s\n```\nTrocar por:\n```cpp\n%s\n```\n' % (i, t, a.strip('\n'), b.strip('\n')))
        return
    s = open(sys.argv[1], encoding='utf-8', newline='').read(); crlf = '\r\n' in s; s = s.replace('\r\n', '\n'); bad = 0
    if 'skillfx::' in s: sys.exit('ja integrado')
    for t, a, b in E:
        n = s.count(a)
        if n != 1: bad += 1; print('ANCORA %s (%d ocorrencias): %s' % (t, n, a[:120])); continue
        s = s.replace(a, b, 1)
    if bad: sys.exit('%d ancoras com problema; nada gravado' % bad)
    open(sys.argv[2], 'w', encoding='utf-8', newline='').write(s.replace('\n', '\r\n') if crlf else s); print('%d alteracoes aplicadas em %s' % (len(E), sys.argv[2]))
main()
