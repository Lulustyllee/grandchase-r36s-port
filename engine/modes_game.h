// modes_game.h - liga modes.h ao jogo: monta os monstros sorteados, prepara o mapa e desenha avisos. Incluido depois de gHost.
#pragma once
namespace mgame {
static flow::Alarm alarm; static std::string note; static float noteT = 0, healX = 0, healY = 0, gateX = 0, gateY = 0, dmgIn0 = 0; static std::map<int, MonType*> types; static MonType* gateType = nullptr; static int kills0 = 0;
static std::string mapDir(const std::string& dir) {   // sala virtual -> mapa real (o portal sorteia um da lista a cada entrada)
    if (auto* q = modes::infOf(dir)) { const char* e = getenv("GCTEST_INFMAP"); size_t k = e ? atoi(e) % q->maps.size() : rand() % q->maps.size(); return gRoot + "/" + q->maps[k]; }
    if (auto* c = modes::cruzOf(dir)) return gRoot + "/" + c->map; return dir; }
static MonType* typeOf(Stage& S, int id, int lv) {
    auto& T0 = types[id]; auto mi = modes::mons.find(id); if (mi == modes::mons.end()) return nullptr; const modes::Mon& M = mi->second; modes::Lv L = modes::level(lv);
    if (!T0) { MonType* T = new MonType(); std::string md = gRoot + "/" + M.dir + "/_mon", b = md + "/" + M.slug; T->name = M.slug; T->wpx = M.w; T->hpx = M.h; T->fscale = M.esc; T->monDir = md;
        T->model.mesh = loadModel(b + ".bin"); T->model.tex = loadTex(b + ".tex"); static const std::pair<int, const char*> A[] = {{A_IDLE, "_anim"}, {A_WALK, "_walk_anim"}, {A_ATK1, "_atk_anim"}, {A_HIT, "_hit_anim"}, {A_DIE, "_die_anim"}}; for (auto& a : A) T->model.anims[a.first] = loadAnim(b + a.second + ".bin");
        if (!T->model.mesh.nidx) { fprintf(stderr, "modo: sem modelo %s\n", b.c_str()); delete T; types.erase(id); return nullptr; }
        if (gUseAi && T->mi.load(b + "_ai.txt") && !T->mi.ai.empty()) { std::string ad = gRoot + "/stages/_mon/ai/"; if (!gDmgLoaded) { gDmgLoaded = true; gDmgTab.load(ad + "damage.txt"); } auto& P = gAiProgs[T->mi.ai]; if (!P) { std::string err; P = aivm::AiProgram::load(ad + T->mi.ai + ".ai", &gDmgTab, &err); if (!P) fprintf(stderr, "ai %s: %s\n", T->mi.ai.c_str(), err.c_str()); } T->ai = P.get(); }
        fitModel(T->model, T->hpx, T->fscale * MODEL_PX); T->model.cx = T->model.cy = T->model.cz = 0; if (T->hpx < T->model.heightPx * 0.8f) T->hpx = T->model.heightPx * 0.8f;
        T->speed = M.speed; T->range = M.range; T->sight = M.sight; T->cooldown = M.cool; T->fly = M.fly; T->defN = M.defN; T->defS = M.defS; T->basePct = M.pct; T->exact = true; T0 = T; S.types.push_back(T); }
    T0->hp = fmaxf(1, L.vit * M.wvit); T0->atk = L.atk * M.watk * M.pct / 100; T0->exp = L.exp * M.wexp; return T0; }
static void put(Stage& S, const Ent& e) { for (auto& m : S.mobs) if (m.gone && !m.gate && (m.looted || m.hp > 0)) { m = e; return; } S.mobs.push_back(e); }   // reusa a vaga: a lista nao cresce e os ponteiros dos objetos de golpe continuam validos
static void spot(const Stage& S, float hx, float& x, float& y) {   // ponto sorteado no chao, longe do heroi [INF]
    float sum = 0; for (auto& p : S.plats) sum += fmaxf(0, p.x2 - p.x1 - 60); x = S.worldW / 2; for (int k = 0; k < 8; k++) { float r = (rand() % 10000) / 10000.f * sum; for (auto& p : S.plats) { float w = fmaxf(0, p.x2 - p.x1 - 60); if (r > w || w <= 0) { r -= w; continue; } x = p.x1 + 30 + r; y = p.y1 + (p.y2 - p.y1) * ((x - p.x1) / fmaxf(p.x2 - p.x1, 1)); break; } if (fabsf(x - hx) > 160) break; } x = fmaxf(30, fminf(S.worldW - 30, x)); }
static void spawn(Stage& S, float hx, int id, int lv, bool boss, float x = -1, float y = 0) {
    MonType* T = typeOf(S, id, lv); if (!T) return; Ent m; m.type = T; m.model = &T->model; if (x < 0) spot(S, hx, x, y); m.x = x; m.y = y + 3; m.dir = hx > x ? 1.f : -1.f; m.hp = m.maxHp = m.hpShow = m.hpMark = T->hp; m.boss = boss; m.lv = lv; m.inf = boss ? 2 : 1; put(S, m); if (boss) { S.boss = true; gBossCam = false; }
    if (getenv("GCTEST_CLEAR")) printf("modo: nasce %s nv=%d%s hp=%.0f\n", T->name.c_str(), lv, boss ? " CHEFE" : "", T->hp); }
static void floorAt(const Stage& S, float x, float& y) { float g = groundUnder(S, x, y, false); if (g < -1e8f) g = lowestGround(S, x); y = g > 1e8f || g < -1e8f ? 60 : g; }
static bool enter(Stage& S, const std::string& dir) {   // no lugar de loadStage: devolve false em sala comum
    modes::run.commit(false); types.clear(); gateType = nullptr; if (!modes::find(dir)) { modes::run = modes::Run(); return false; }
    loadStage(S, mapDir(dir)); for (auto* T : S.types) delete T; S.types.clear(); S.mobs.clear(); S.pending.clear(); S.boss = false; S.gateX = S.inX = -1; S.name = modes::base(dir); S.mobs.reserve(64); { float y = S.startY + 40; floorAt(S, S.startX, y); S.startY = y; }
    modes::run.begin(dir); alarm = flow::Alarm(); noteT = 0; dmgIn0 = 0; auto& R = modes::run;
    if (R.q) { S.bgm.clear(); S.bgm[0] = "modo_infinito"; gateX = fminf(1682.1f * .8f, S.worldW - 60); gateY = 119.97f * .8f + 60; floorAt(S, gateX, gateY); healX = S.worldW / 2; healY = .36f * 320 + 60; floorAt(S, healX, healY);
        gateType = new MonType(); gateType->name = "infinitydungeongate863"; gateType->wpx = 110; gateType->hpx = 190; S.types.push_back(gateType); Ent g; g.type = gateType; g.model = &gateType->model; g.x = gateX; g.y = gateY; g.dir = -1; g.gate = true; g.hp = g.maxHp = g.hpShow = 1e9f; g.lv = 80; g.uid = 1 << 30; g.noticed = true; S.mobs.push_back(g); note = modes::msgs[12978]; noteT = 800 / 55.f; }   // [EST] tamanho do alvo do portao
    if (R.c) { float x = fminf(S.startX + 420, S.worldW - 80), y = S.startY + 60; floorAt(S, x, y); spawn(S, S.startX, R.c->mon, R.c->lv, true, x, y); for (int e : R.c->extra) { MonType* T = typeOf(S, e, R.c->lv); if (T) { x = fminf(x + 60, S.worldW - 40); spawn(S, S.startX, e, R.c->lv, true, x, y); } } }
    return true; }
static void loop(const char* const* names, int n, float* tm, float dt, float x, float y) { for (int i = 0; i < n; i++) { if ((tm[i] -= dt) > 0) continue; auto q = fxDefs.find(names[i]); if (q == fxDefs.end()) { tm[i] = 5; continue; } tm[i] = fmaxf(.2f, q->second[0].life); spawnFx(names[i], x, y, 1); } }
static void tick(Stage& S, Ent& P, float dt, long killsNow, float hpMax) {
    auto& R = modes::run; if (!R.on || dt <= 0) return; if (noteT > 0) noteT -= dt; R.cur.kills = (int)killsNow; if (!R.q) { R.t += dt; for (auto& m : S.mobs) if (!m.dead && !m.gone) { R.cur.time = (int)R.t; break; } return; }
    if (gDmgIn < dmgIn0) dmgIn0 = 0; float dealt = 0; int nn = 0, nb = 0; for (auto& m : S.mobs) if (m.inf) { float h = fmaxf(0, m.hp); if (h < m.hpMark) dealt += m.hpMark - h; m.hpMark = h; if (!m.dead && !m.gone) (m.inf == 2 ? nb : nn)++; }
    R.damage(dealt, gDmgIn - dmgIn0); dmgIn0 = gDmgIn; if (!gMonNames.empty() && !gMonNames.count("infinitydungeongate863")) { gMonNames["infinitydungeongate863"] = {0, ""}; for (auto& q : modes::mons) if (!gMonNames.count(q.second.slug)) gMonNames[q.second.slug] = {q.second.shadow, q.second.name}; }
    modes::Host h; h.spawn = [&](int id, int lv, bool b) { spawn(S, P.x, id, lv, b); }; h.alarm = [&] { alarm.start(55, 2); sfx("boss_alarm"); }; h.msg = [&](const std::string& s, float t) { note = s; noteT = t; }; h.rest = [&] { sfx("stage_clear"); };
    h.killNormals = [&] { for (auto& m : S.mobs) if (m.inf == 1 && !m.dead && !m.gone) { m.hp = 0; m.hpMark = 0; m.dead = m.looted = true; setState(m, S_DIE, A_DIE); m.vx = 0; } S.boss = false; };
    if (getenv("GCTEST_INFGATE")) { static float dbg = 0; if ((dbg += dt) > 4) { dbg = 0; printf("modo: heroi %.0f %.0f portao %.0f %.0f golpes %d\n", P.x, P.y, gateX, gateY, R.gateN); fflush(stdout); } }
    if (const char* e = getenv("GCTEST_INFBREAK")) if (R.gate && R.t > atof(e)) for (int k = 0; k < R.GHITS; k++) R.gateHit();   // teste: quebra o portao no segundo dado
    int b0 = R.cur.bosses; if (P.state != S_DIE) R.tick(dt, nn, nb, h); if (R.cur.bosses != b0) { printf("modo: ciclo %d em %.0fs pontos=%.0f rank=%s vagas=%zu tipos=%zu\n", R.cur.bosses, R.t, R.sc.v, modes::rankName(R.rank()), S.mobs.size(), S.types.size()); fflush(stdout); if (R.commit(false)) saveGame(); }
    static float gt[5], ht[6]; static const char* const GN[] = {"Chaoss_Portal_01", "Chaoss_Portal_02", "Chaoss_Portal_03", "Chaoss_Portal_04", "Chaoss_Portal_05"}; static const char* const HN[] = {"UI_Modakbull_01", "UI_Modakbull_02", "UI_Modakbull_03", "UI_Modakbull_04", "UI_Modakbull_05", "UI_Modakbull_06"}; float gy = gateY + 128;
    if (R.gate) loop(GN, 5, gt, dt, gateX, gy); if (R.hitFx > 0) { R.hitFx = 0; for (const char* n : {"Chaos_Portal_HIT_01", "Chaos_Portal_HIT_02", "Chaos_Portal_HIT_03"}) spawnFx(n, gateX, gy, 1); }
    for (auto& m : S.mobs) if (m.gate && !m.gone) { m.hp = m.maxHp; if (!R.gate) { m.dead = m.gone = m.looted = true; note = modes::msgs[12964]; noteT = 10; sfx("gate_open", "portal"); for (const char* n : {"Chaos_Portal_Boom_01", "Chaos_Portal_Boom_02", "Chaos_Portal_Boom_03", "Tanatos_Gravity_Boom_03", "Sieg04_Special3_01"}) spawnFx(n, gateX, gy, 1); printf("modo: portao quebrado em %.0fs\n", R.t); } }
    if (R.resting()) { loop(HN, 6, ht, dt, healX, healY); if (P.state != S_DIE && fabsf(P.x - healX) < 94 && fabsf(P.y - healY) < 90) P.hp = fminf(hpMax, P.hp + hpMax * .05f * dt); }   // [EST] 5% (DAMAGETO_PLAYER da area) a cada segundo
}
static std::string endText() { auto& R = modes::run; return (R.newRec ? "Novo recorde: " : "Resultado: ") + std::to_string(R.cur.bosses) + (R.cur.bosses == 1 ? " chefe, " : " chefes, ") + std::to_string(R.cur.kills) + " abates em " + modes::mmss(R.cur.time); }
}
