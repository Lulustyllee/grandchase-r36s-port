#pragma once
// Golpes que nenhum botao pede direto: guarda automatica, defesa de flecha, contra-ataque, giro ao levantar, emendas,
// e as regras de objetos que so existem no executavel (simbolos, circulo da Lire, muros, bomba do Dio).
// Dados: blows/<personagem>[_<classe>].txt (tools/blows_export.py). Regras e valores: docs/exe_golpes.md. [EST] estimado, [INF] deduzido.
// Usa os tipos da engine (Ent, Anim, HitBox, AtkMove, dob::*) e os slots K_BLOW/A_BLOW; sem SDL/GL.
namespace blows {
struct Role { Anim an; std::vector<HitBox> h; std::vector<std::pair<int, int>> inv, arm; std::vector<AtkMove> mv; std::vector<dob::Spawn> sp; std::vector<dob::FxS> fx; std::vector<std::pair<int, std::string>> snd; std::vector<int> turn; bool own = false; };   // turn: [combo]
static std::map<std::string, Role> roles; static std::string now; static int refl = 0, nextCnt = 0, sixth = -1;   // sixth: [combo] quadro do atk5 em que entra o 6o golpe (papel atk6)
static int cid = 0, job = 0; static bool form = false;   // heroi carregado
static float gauge = 0, rollCd = 0, bp = 1; static bool alt = false; static const std::string* hitDt = nullptr; static dob::Ob* hitOb = nullptr;
static bool has(const char* r) { return roles.count(r) > 0; }
static bool in(const Ent& P, const char* r) { return P.state == S_ATK && P.combo == K_BLOW && now == r; }

static void load(const std::string& root, int c, int j, bool fm, std::set<std::string>& wavs) {
    roles.clear(); refl = 0; sixth = -1; now.clear(); gauge = 0; cid = c < 0 ? 0 : c; job = j; form = fm; if (fm) return;
    FILE* f = fopen((root + "/blows/" + std::to_string(cid) + (job > 0 ? "_" + std::to_string(job) : "") + ".txt").c_str(), "r"); if (!f) return;
    char l[1024]; while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string k, r; is >> k >> r; if (k.empty() || k[0] == '#') continue;
        if (k == "refl") { refl = atoi(r.c_str()); continue; } if (k == "nextcnt") { nextCnt = atoi(r.c_str()); continue; } if (k == "sixth") { sixth = atoi(r.c_str()); continue; }
        if (k == "role") { std::string a; is >> a; Anim an = loadAnim(root + "/" + a); if (an.nframes) roles[r].an = std::move(an); continue; }
        auto it = roles.find(r); if (it == roles.end()) continue; Role& R = it->second;
        if (k == "hit") { std::string rs; HitBox h{}; is >> h.f0 >> h.f1 >> h.x >> h.y >> h.w >> h.h >> h.dmg >> h.kx >> h.ky >> rs; if (is.fail()) continue; int sl = 0; if (is >> sl) h.slow = std::max(0, std::min(20, sl));
            h.react = rs == "heavy" ? 1 : rs == "down" ? 2 : rs == "launch" ? 3 : 0; h.obj = strstr(l, "box=dt") != nullptr; char d[96]; if (const char* q = strstr(l, " dt=")) if (sscanf(q + 4, "%95s", d) == 1) h.dt = d; R.h.push_back(h); }
        else if (k == "invul" || k == "armor") { int a = 0, b = 0; is >> a >> b; if (!is.fail()) (k == "invul" ? R.inv : R.arm).push_back({a, b}); }
        else if (k == "move") { std::string ax, ad; AtkMove m{}; is >> m.f >> ax >> m.v; if (is.fail()) continue; is >> ad; m.y = ax == "y"; m.add = ad == "add"; if (!m.y) m.v = fabsf(m.v); R.mv.push_back(m); }
        else if (k == "spawn") { int fr; std::string d; float x, y; is >> fr >> d >> x >> y; auto q = dob::defs.find(d); if (!is.fail() && q != dob::defs.end()) { R.sp.push_back({fr, &q->second, x, y, strstr(l, " flip=1") != nullptr}); if (dob::deals(q->second)) R.own = true; } }
        else if (k == "turn") { int fr; if (is >> fr) R.turn.push_back(fr); }   // [combo]
        else if (k == "fx") { char a[96], d[128]; int fr, nd = 0, tr = 0; float x, y; if (sscanf(l, "fx %95s %d %127s %f %f nd=%d tr=%d", a, &fr, d, &x, &y, &nd, &tr) == 7) R.fx.push_back({fr, d, x, y, nd > 0, tr > 0}); }
        else if (k == "snd") { int fr; std::string w; is >> fr >> w; if (!is.fail()) { R.snd.push_back({fr, w}); wavs.insert("cs/" + w); } } }
    fclose(f);
    for (auto& q : roles) { Role& R = q.second; if (R.own) R.h.erase(std::remove_if(R.h.begin(), R.h.end(), [](const HitBox& h) { return h.obj; }), R.h.end()); }   // o objeto ja acerta
}
// poe o papel no slot de golpe e comeca; frame inicial opcional
static bool start(const std::string& r, Ent& P, Model& pm) { auto it = roles.find(r); if (it == roles.end()) return false; Role& R = it->second; const int k = K_BLOW;
    pm.anims[A_BLOW] = R.an; HITS[k] = R.h; INVUL[k] = R.inv; ARMOR[k] = R.arm; MOVES[k] = R.mv; dob::cur[k] = R.sp; dob::curF[k] = R.fx; dob::curT[k] = R.turn; dob::owns[k] = R.own; curSnd[ATK_NAME[k]] = R.snd; curFx.erase(ATK_NAME[k]);
    P.hitMask = 0; P.queued = false; now = r; setState(P, S_ATK, A_BLOW); P.combo = k; static const char* dbg = getenv("GCTEST_BLOWDBG"); if (dbg) fprintf(stderr, "PAPEL %s x=%.0f dir=%.0f\n", r.c_str(), P.x, P.dir); return true; }

// ---- guarda: devolve o fator do dano. 1 = golpe entra normal; 0 = anulado; entre os dois = flecha defendida
static bool arrow(const std::string& d) { static const std::set<std::string> A = {"DT_D_SKELETON_ATK3", "DT_MONSTER_KAZEAZE03", "DT_MONSTER_SKELETONARCHER01", "DT_MONSTER_SKELETONARCHER02", "DT__SKELETONARCHERCHIEF_01", "DT_PLANTSMALL_SEED", "DT_BUBBLEGUM_BOMB_MISSILE"}; return A.count(d) > 0; }   // DA_DEFENCEABLE nos dados
static float guard(int mx, Ent& P, Model& pm, float& mp, float* cds, int ncd) {
    const std::string* dt = hitDt; dob::Ob* ob = hitOb; hitDt = nullptr; hitOb = nullptr;
    if (form || P.hp <= 0 || P.state == S_DIE || P.state == S_DOWN) return 1;
    const bool arr = dt && arrow(*dt), missile = arr || (ob && fabsf(ob->vx) > 1);
    if (cid == 15 && !missile) {   // Asin: atingido na pose de espera troca o golpe pelo revide
        if (in(P, "stance") && learned.count(1500) && start("counter", P, pm)) return 0;
        if (in(P, "stance") && learned.count(1501) && start("tele", P, pm)) return 0;
        if (in(P, "ready") && start(job == 1 && learned.count(1501) ? "tele" : "send", P, pm)) return 0; }
    if (mx && mx == (P.dir > 0 ? 1 : -1) && has("guard")) {   // guarda automatica: segurando para a frente
        bool ok = (cid == 5 && job == 2) || (cid == 8 && learned.count(427) && bp >= 0.5f) || (cid == 16 && learned.count(1530) && mp >= 0.3f);
        if (ok) { if (cid == 8) bp -= 0.5f; if (cid == 16) mp -= 0.3f; start("guard", P, pm); return 0; } }
    if (arr && has("ads") && (mx || !P.ground)) {
        if (in(P, "refl")) { if (ob) { ob->foe = false; ob->own = nullptr; ob->dir = -ob->dir; ob->slot = K_BLOW; ob->done.clear(); ob->life = fmaxf(ob->life, 60); } return 0; }   // ja refletindo: a flecha volta
        if (P.ground && refl > 0 && rand() % 100 < refl && start("refl", P, pm)) return 0.2f;
        const char* r = !P.ground ? "ads" : (alt = !alt) ? "adg1" : "adg2"; if (start(r, P, pm)) return 0.2f; }
    if (gauge >= 1 && mp >= gauge) {   // contra-ataque: carga de pelo menos 1 barra quando e atingido
        mp -= gauge; gauge = 0; for (int i = 0; i < ncd; i++) cds[i] = fmaxf(cds[i], 10);
        Role R; R.an = pm.anims[A_DIE]; if (!R.an.nframes) return 1; R.inv.push_back({0, R.an.nframes}); auto q = dob::defs.find("DT_COUNTER"); if (q != dob::defs.end()) R.sp.push_back({1, &q->second, 0, 0});
        roles["cnt"] = std::move(R); start("cnt", P, pm); P.invul = 100.f / 55; return 0; }
    return 1;
}
static void charge(float dt, bool held, bool can, float mp) { if (held && can) gauge = fminf(fminf(gauge + 0.03f * 55 * dt, 3.02f), mp); else gauge = 0; }   // 0,03 barra por tick segurando o ataque
static void timers(float dt, int combo) { static int last = 0; rollCd = fmaxf(0, rollCd - dt); if (cid == 8) bp = fminf(3, bp + 0.03f * dt + (combo > last ? 0.02f * (combo - last) : 0)); last = combo; }   // [EST] barra do Sieg: 0,03/s e 0,02 por acerto

// ---- giro ao levantar (Edel 2a classe e Beigas): arrancada pedida ainda no chao
static bool roll(int f, bool dash, int side, Ent& P, Model& pm, float worldW) { static bool want = false; static int sd = 1; if (f < 2) want = false;
    if (dash) { want = true; sd = side; } if (!want || rollCd > 0 || P.hp <= 0 || !P.ground || !has("roll")) return false;
    if (cid == 17 && learned.count(1668) && f >= 20 && f <= 35) { want = false; P.dir = (float)-sd; rollCd = 5; return start("roll", P, pm); }
    if (cid == 18 && learned.count(1615) && f >= 23) { want = false; P.x = fminf(fmaxf(P.x + sd * 0.45f * 320, 20), worldW - 20); rollCd = 5; if (!start("roll", P, pm)) return false; if (INVUL[K_BLOW].empty()) INVUL[K_BLOW].push_back({0, 40}); return true; }   // media de 0,4 e 0,5 u
    return false; }

// ---- emendas e golpes pedidos com baixo + ataque (no original, tecla de item, que o portatil nao tem)
static bool c4Alive() { for (auto& o : dob::obs) if (!o.foe && o.d->name.compare(0, 13, "DT_DIO2_C4_LV") == 0) return true; return false; }
static void boom() { std::vector<std::array<float, 4>> at; for (auto& o : dob::obs) if (!o.foe && o.d->name.compare(0, 13, "DT_DIO2_C4_LV") == 0) { at.push_back({o.x, o.y, o.dir, (float)atoi(o.d->name.c_str() + 13)}); o.life = 0; }
    for (auto& a : at) { auto q = dob::defs.find("DT_DIO2_C4_BOOM_LV" + std::to_string((int)a[3])); if (q == dob::defs.end()) continue; if (dob::Ob* o = dob::add(&q->second, a[0], a[1], a[2], K_BLOW, dob::atkSerial, 0, 0)) { o->x = a[0]; o->y = a[1]; } } }
static bool ask(bool atkPress, bool down, Ent& P, Model& pm) {   // no chao, antes do ataque comum
    if (!atkPress || !down || !P.ground) return false;
    if (cid == 10 && has("c4") && c4Alive()) return start("c4", P, pm);
    if (cid == 15 && learned.count(959) && has("ready")) return start("ready", P, pm);
    return false; }
// dentro do S_ATK: pf/f = quadro anterior e atual. true = trocou de golpe
static bool chain(float dt, bool ap, bool down, bool dash, int side, int skill1, Ent& P, Model& pm, Stage& S) { if (P.state != S_ATK || dt <= 0) return false; const int f = int(P.stateT * 55), pf = P.stateT <= dt * 1.01f ? -1 : int((P.stateT - dt) * 55);
    if (P.combo == K_SP1 && skill1 == 1187 && pf < 29 && f >= 29) return start("sk1187", P, pm);          // Ronan 4a: a pose vira o corte
    if (dash && P.ground && P.combo <= K_C5 && (P.queued || f < nextCnt) && has("crit")) { const char* n = P.combo == K_C2 && has("dbl") ? "dbl" : "crit"; P.dir = (float)side; return start(n, P, pm); }   // toque duplo no meio do combo: corte
    if (P.combo == K_C5 && sixth >= 0 && P.queued && f >= sixth && has("atk6")) return start("atk6", P, pm);   // [combo]
    if (P.combo == K_BLOW && now == "c4" && pf < 22 && f >= 22) { boom(); return false; }
    if (P.combo == K_BLOW && now == "tele" && pf < 1 && f >= 1) { P.dir = -P.dir; P.x = fminf(fmaxf(P.x - P.dir * 112, 20), S.worldW - 20); P.y += 80; P.ground = false; return false; }   // 0,35 u para tras, 0,25 u acima
    if (P.combo <= K_C5 && ap && down && f >= 1 && learned.count(1486) && has("stance")) return start("stance", P, pm);
    if (P.combo == K_BLOW && now == "stance" && ap && f > 2 && has("stanceatk")) {   // investida ate o alvo mais perto (0,55 u), parando a 0,15 u
        Ent* b = nullptr; float bd = 0.55f * 320; for (auto& m : S.mobs) if (!m.dead && !m.gone && fabsf(m.y - P.y) < 120 && fabsf(m.x - P.x) < bd) { bd = fabsf(m.x - P.x); b = &m; }
        if (b) { P.dir = b->x >= P.x ? 1.f : -1.f; P.x = b->x - P.dir * 48; } return start("stanceatk", P, pm); }
    return false; }

// ---- regras de objetos, um passo por tick
template <class V> static void objects(float dt, const Ent& P, int mx, bool up, bool down, V& projs) { if (dt <= 0 || dob::obs.empty()) return;
    static const dob::Def *circ = nullptr, *rune = nullptr, *curs = nullptr, *w[3] = {}; static bool rd = false;
    if (!rd) { rd = true; auto g = [](const char* n) -> const dob::Def* { auto q = dob::defs.find(n); return q == dob::defs.end() ? nullptr : &q->second; };
        circ = g("DT_SHOTMAGICCIRCLE"); rune = g("DT_RONAN_METEOR_LV3_RUNE"); curs = g("DT_RONAN_ENERGY_CIRCLE_CURSOR"); w[0] = g("DT_RIN3_EVIL_UNIQUE_SKILL_BLOOD_WALL"); w[1] = g("DT_BEIGAS1_UNIQUE_SKILL2_VERTICAL_WALL"); w[2] = g("DT_BEIGAS1_UNIQUE_SKILL2_HORIZON_WALL"); }
    const float step = 4.8f * 55 * dt; static int cid_ = 0, cx = 0, cy = 0, left = 0; static std::set<int> fan; std::vector<dob::Ob*> cs, ws;
    for (auto& o : dob::obs) { if (o.foe || !o.d) continue;
        if (o.d == rune) o.x += mx * step;
        else if (o.d == curs) { o.x += mx * step; float a = P.x + P.dir * 160, b = P.x + P.dir * 384; o.x = fminf(fmaxf(o.x, fminf(a, b)), fmaxf(a, b)); }
        else if (o.d == circ) { if (o.id != cid_) { cid_ = o.id; cx = up || down ? mx != 0 : 1; cy = up ? 1 : down ? -1 : 0; left = 5; fan.clear(); }   // [EST] 5 flechas por circulo
            if (o.life > 1450) { float n = cx && cy ? 0.7071f : 1; o.x += o.dir * cx * step * n; o.y += cy * step * n; } cs.push_back(&o); }
        else if (o.d == w[0] || o.d == w[1] || o.d == w[2]) ws.push_back(&o); }
    if (!ws.empty()) { auto wall = [&](float x, float y) -> dob::Ob* { for (auto* q : ws) if (q->life > 0 && fabsf(x - q->x) < q->sx * 0.5f + 12 && fabsf(y - q->y) < q->sy * 0.5f + 12) return q; return nullptr; };
        auto wear = [](dob::Ob* q) { if (q->d->ohp < 9999 && --q->hp <= 0) q->life = 0; };
        for (auto& o : dob::obs) if (o.foe && o.life > 0 && fabsf(o.vx) > 1) if (dob::Ob* q = wall(o.x, o.y)) { o.life = 0; wear(q); }
        for (auto& p : projs) if (p.life > 0) if (dob::Ob* q = wall(p.x, p.y)) { p.life = 0; wear(q); } }
    if (!cs.empty() && left > 0) { std::vector<dob::Ob> add;
        for (auto& o : dob::obs) { if (o.foe || o.life <= 0 || o.slot > K_FLY || fabsf(o.vx) < 1 || o.d->dmg <= 0 || fan.count(o.id) || left <= 0) continue;
            for (auto* q : cs) if (fabsf(o.x - q->x) < q->sx * 0.5f + 10 && fabsf(o.y - q->y) < q->sy * 0.5f + 10) { for (int i = 0; i < 5; i++) { dob::Ob n = o; n.id = dob::nextId++; float a = (i - 2) * 0.125f, c = cosf(a), s = sinf(a); if (!n.angmove) { n.vx = o.vx * c - o.vy * s; n.vy = o.vx * s + o.vy * c; } n.ang = o.ang + a; n.done.clear(); fan.insert(n.id); add.push_back(n); }
                o.life = 0; if (--left <= 0) q->life = 0; break; } }
        for (auto& n : add) dob::obs.push_back(n); }
}
}
