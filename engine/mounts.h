// Montarias (aviao do Ra Canyon, bunker do deserto, reliquia de Osiris): modelo, cavaleiro, tiros, barras e queda. As regras de movimento ficam em trg::Mount (triggers.h).
// Dados: build/game/mounts (tools/mounts_export.py) e stages/embark.txt. Incluir depois de dmgobj.h; nada e carregado ate a primeira sala que usa montaria.
#pragma once
#include <climits>
namespace mnt {
static std::string root, charDir;   // charDir: pasta do modelo do personagem atual
struct Skel { std::vector<int> par; std::vector<float> off; };      // pai e deslocamento em relacao ao pai
struct Rot { int nf = 0, nb = 0; std::vector<float> d; };           // por quadro: altura da raiz + nb x 9 (rotacao local)
enum St { WAIT, CWAIT, MOVE, UP, DOWN, LAND, ON, ATK1, ATK2, READY, FALL, DIE, NST };
static const char* STN[3][NST] = {
    {"wait", "cwait", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "die"},                       // bunker
    {"wait", "cwait", "cmove", "cup", "cdown", nullptr, nullptr, nullptr, nullptr, nullptr, "down", "die"},                          // aviao
    {"wait", "cwait", "move", "jup", "jdown", "jland", "on", "atk1", "atk2", "ready", nullptr, "die"}};                              // reliquia
struct Kit { bool ok = false; Model body, part; Anim an[NST]; int bone = -1; float scale = 1, half = 80; };
static std::map<int, Kit> kits; static std::map<int, Rot> rots; static std::map<int, std::string> snd; static Model gun; static Skel sk, relSk; static std::string skDir; static Tex bar[6]; static bool base = false;
struct Unit { int type; trg::Mount m; int st = WAIT; float f = 0; float shake = 0, cur = 0; int gone = 0, landT = 0; bool wasGround = true; float charge0 = 0, boost = 0; int phase = 0; };
static std::vector<Unit> units; static int ride = -1; static int roomNo = 0; static float lastHp = 0, holdF = 0; static bool keyWas = false; static float camWas = 1;
static int kidx(int type) { return type == trg::M_BUNKER ? 0 : type == trg::M_PLANE ? 1 : 2; }
static bool riding() { return ride >= 0 && ride < (int)units.size(); }

static bool skelOf(const std::string& p, Skel& s) {   // cauda do GCM1: pai (i16) + posicao de repouso
    auto d = readFile(p); if (d.size() < 16 || memcmp(d.data(), "GCM1", 4)) return false; uint32_t nv, ni, nb; memcpy(&nv, &d[4], 4); memcpy(&ni, &d[8], 4); memcpy(&nb, &d[12], 4);
    size_t o = 16 + size_t(nv) * 22 + size_t(ni) * 2; if (d.size() < o + nb * 14) return false; std::vector<float> w(nb * 3); s.par.assign(nb, -1); s.off.assign(nb * 3, 0);
    for (uint32_t i = 0; i < nb; i++) { int16_t q; memcpy(&q, &d[o + i * 14], 2); s.par[i] = q; memcpy(&w[i * 3], &d[o + i * 14 + 2], 12); }
    for (uint32_t i = 0; i < nb; i++) for (int k = 0; k < 3; k++) s.off[i * 3 + k] = w[i * 3 + k] - (s.par[i] >= 0 ? w[s.par[i] * 3 + k] : 0); return true; }
static const Rot& rot(int id) { Rot& r = rots[id]; if (r.nf) return r; auto d = readFile(root + "/mounts/m" + std::to_string(id) + ".rot"); uint32_t nf = 0, nb = 0;
    if (d.size() > 16 && !memcmp(d.data(), "GCR1", 4)) { memcpy(&nf, &d[4], 4); memcpy(&nb, &d[8], 4); size_t n = size_t(nf) * (1 + nb * 9); if (d.size() >= 16 + n * 4) { r.nf = nf; r.nb = nb; r.d.resize(n); memcpy(r.d.data(), &d[16], n * 4); } } return r; }
static void mul(const float* A, const float* B, float* o) { for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) o[r * 3 + c] = A[r * 3] * B[c] + A[r * 3 + 1] * B[3 + c] + A[r * 3 + 2] * B[6 + c]; }
// pose de um quadro no esqueleto do personagem atual; aim = mira do tronco (osso 7 e filhos), em radianos
static void pose(const Rot& r, int f, float aim, Anim& out) {
    int n = (int)sk.par.size(); out.nframes = 1; out.nbones = n; out.fps = 55; out.m.resize(n * 12); if (!r.nf || !n) return; f = std::min(std::max(f, 0), r.nf - 1); const float* q = &r.d[size_t(f) * (1 + r.nb * 9)]; float h = q[0]; q++;
    static const float I[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}; std::vector<float>& m = out.m;
    for (int i = 0; i < n; i++) { const float* L = i < r.nb ? q + i * 9 : I; int p = sk.par[i]; const float* o = &sk.off[i * 3]; float R[9], t[3], T[9];
        if (aim != 0 && i == 7) { float c = cosf(aim), s = sinf(aim), Z[9] = {c, -s, 0, s, c, 0, 0, 0, 1}; mul(Z, L, T); L = T; }
        if (p < 0) { memcpy(R, L, 36); t[0] = o[0]; t[1] = o[1] + h; t[2] = o[2]; }
        else { const float* W = &m[p * 12]; float pr[9] = {W[0], W[1], W[2], W[4], W[5], W[6], W[8], W[9], W[10]}; mul(pr, L, R); for (int k = 0; k < 3; k++) t[k] = W[k * 4 + 3] + pr[k * 3] * o[0] + pr[k * 3 + 1] * o[1] + pr[k * 3 + 2] * o[2]; }
        for (int k = 0; k < 3; k++) { memcpy(&m[i * 12 + k * 4], R + k * 3, 12); m[i * 12 + k * 4 + 3] = t[k]; } } }

static Kit& kit(int type) {
    Kit& k = kits[type]; if (k.ok) return k; k.ok = true; const std::string d = root + "/mounts/"; int i = kidx(type); static const char* N[3] = {"bunker", "heli", "relic"};
    if (!base) { base = true; loadFx(root + "/mounts"); dob::load(root, "/mounts/dmgobj.txt"); static const char* B[6] = {"back", "upback", "blue", "red", "lock", "up"}; for (int q = 0; q < 6; q++) bar[q] = loadTex(d + "bar_" + B[q] + ".tex");
        if (FILE* f = fopen((d + "snd.txt").c_str(), "r")) { int a; char n[160]; while (fscanf(f, "%d %159s", &a, n) == 2) snd[a] = n; fclose(f); } snd[983073] = "mon_racanyon_hoodcrow_shoot.wav"; }
    if (FILE* f = fopen((root + "/stages/embark.txt").c_str(), "r")) { char l[512]; while (fgets(l, sizeof l, f)) if (!strncmp(l, "embark ", 7) && atoi(l + 7) == type) { k.scale = kv(l, " scale=", 1); k.bone = (int)kv(l, " bone=", -1); k.half = kv(l, " aw=", 160) / 2; } fclose(f); }
    for (int s = 0; s < NST; s++) if (STN[i][s]) k.an[s] = loadAnim(d + N[i] + "_" + STN[i][s] + ".bin");
    auto mdl = [&](Model& M, const char* n, const Anim& a, float px) { M.mesh = loadModel(d + n + ".bin"); M.tex = loadTex(d + n + ".tex"); M.anims[A_IDLE] = a; fitModel(M, 100, px); M.cx = M.cy = M.cz = 0; };
    mdl(k.body, N[i], k.an[WAIT], k.scale * MODEL_PX);
    if (type == trg::M_BUNKER) { mdl(k.part, "bunkgun", k.an[WAIT], k.scale * MODEL_PX); mdl(gun, "gun", loadAnim(d + "gun_anim.bin"), 2.5f * PLAYER_PX); gun.tex = k.part.tex; }
    if (type == trg::M_RELIC) skelOf(d + "relic.bin", relSk);
    fprintf(stderr, "montaria %s: malha %d, osso %d\n", N[i], k.body.mesh.nidx, k.bone); return k; }

static void drop(int ph);
static void clear(int room) { for (auto& u : units) drop(u.phase); units.clear(); ride = -1; roomNo = room; keyWas = true; }
static void add(int type, int slot, float x, float y, bool right) {   // chamado pelo gatilho (TGEmbark)
    if (type != trg::M_BUNKER && type != trg::M_PLANE && type != trg::M_RELIC) return;
    for (auto& u : units) if (u.m.slot == slot) return; Unit u{type}; u.m.init(type, slot, x, y, right, type == trg::M_PLANE && roomNo == 2); units.push_back(u); kit(type); }
static void play(int id) { auto i = snd.find(id); if (i != snd.end()) playSfx(("@cs/" + i->second).c_str(), 0.8f); }
static void fx3(const char* pre, int n, const char* suf, float x, float y) { char b[96]; for (int i = 1; i <= n; i++) { snprintf(b, sizeof b, "%s_%02d%s", pre, i, suf); spawnFx(b, x, y, 1); } }

static const char* PH[4] = {"", "Dun_Atum7_Tank_Energy2", "Dun_Atum7_Tank_Energy2_Full", "Dun_Atum7_Tank_Energy3_Full"};
static void drop(int ph) { if (!ph) return; char b[96]; for (int i = 1; i <= 5; i++) { snprintf(b, sizeof b, "%s_%02d", PH[ph], i); auto q = fxDefs.find(b); if (q == fxDefs.end()) continue; auto mine = [&](const FxDef* d) { for (auto& e : q->second) if (&e == d) return true; return false; };
    fxInst.erase(std::remove_if(fxInst.begin(), fxInst.end(), [&](const FxInst& I) { return mine(I.d); }), fxInst.end()); parts.erase(std::remove_if(parts.begin(), parts.end(), [&](const Particle& p) { return mine(p.d); }), parts.end()); } }

struct Env { Stage* S; Ent* P; trg::MountIn in; bool key, canUse; std::function<float(int)> monHp; };   // monHp(vaga): 1..0 vivo, <=0 morto ou ausente
static bool alive(const Env& E, int slot) { return E.monHp && E.monHp(slot) > 0; }
static void leave(Unit& u, Ent& P, bool dead) {
    float vy; drop(u.phase); u.phase = 0; u.m.dismount(vy); ride = -1; P.vy = dead ? 0.03f * 17600 : u.type == trg::M_BUNKER ? 0 : u.type == trg::M_RELIC ? 0.025f * 17600 : vy; P.vx = dead ? -P.dir * 0.02f * 17600 : 0; P.ground = false; P.y += 1;
    if (!dead && u.type == trg::M_RELIC) { P.invul = fmaxf(P.invul, 1.f); play(978025); } if (dead) { u.st = DIE; u.f = 0; } else { u.st = u.type == trg::M_PLANE ? FALL : WAIT; u.f = 0; } gCam.setBase(camWas); }
// Um quadro. Devolve true enquanto o jogador esta montado (os comandos dele ja foram consumidos).
static bool update(float dt, Env& E) {
    if (units.empty()) return false; Ent& P = *E.P; Stage& S = *E.S; bool edge = E.key && !keyWas; keyWas = E.key;
    if (edge && dt > 0) {
        if (riding()) { Unit& u = units[ride]; bool busy = u.type == trg::M_RELIC && (!u.m.ground || u.m.atk >= 0 || u.m.charge > 0 || u.st == ON); if (roomNo == 2 && u.type == trg::M_PLANE && u.m.x > .45f * 320 && u.m.x < 11.6f * 320) busy = true; if (!busy) leave(u, P, false); }
        else if (E.canUse && P.state != S_DIE) for (int i = 0; i < (int)units.size(); i++) { Unit& u = units[i];
            if (u.type == trg::M_PLANE && ((roomNo == 6 && !alive(E, 0)) || (roomNo == 2 && P.x > .45f * 320 && P.x < 11.6f * 320))) continue; if (u.type == trg::M_BUNKER && roomNo == 5 && !alive(E, 2)) continue; if (u.st == DIE) continue;
            if (u.m.tryMount(P.x, P.y, P.ground, true)) { ride = i; u.f = 0; u.st = u.type == trg::M_RELIC ? ON : CWAIT; u.m.busy = u.type == trg::M_RELIC ? kit(u.type).an[ON].nframes : 0; lastHp = P.hp; camWas = gCam.baseZoom(); gCam.setBase(u.type == trg::M_RELIC ? .6f : .55f); if (u.type == trg::M_RELIC) play(978024); fprintf(stderr, "montou tipo %d vaga %d\n", u.type, u.m.slot); break; } } }
    for (int i = 0; i < (int)units.size(); i++) { Unit& u = units[i]; Kit& k = kit(u.type); bool me = i == ride; float ox = u.m.x; int c0 = u.m.charge;
        u.m.floorAt = [&S](float x, float y) { float g = groundUnder(S, x, y, false); return g < -1e8f ? 0.f : g; }; u.m.canDrop = [&S](float x, float y) { return !onSolid(S, x, y); };
        if (getenv("GCTEST_FULLMP")) u.m.special = u.m.specMax();   // teste
        u.m.shoot = [&](const trg::MountShot& s) { auto d = dob::defs.find(s.dt); if (d == dob::defs.end()) { fprintf(stderr, "tiro sem dados: %s\n", s.dt); return; } float dir = s.right ? 1.f : -1.f; dob::Ob* o = dob::add(&d->second, s.x, s.y, dir, K_C1, ++dob::atkSerial, 0, 0); if (o && s.angle != 0) o->ang += s.angle;
            if (getenv("GCTEST_TRACE")) printf("tiro %s x=%.0f y=%.0f ang=%.2f calor=%d\n", s.dt, s.x, s.y, s.angle, u.m.heat);
            if (u.type == trg::M_PLANE && strstr(s.dt, "01")) fx3("Dun_Atum6_Windcop_Shot", 4, dir > 0 ? "" : "_R", s.x + dir * .35f * 320, s.y); else if (u.type == trg::M_RELIC) play(strstr(s.dt, "BIG") ? 978033 : strstr(s.dt, "SMALL") ? 978031 : 978029); };
        u.m.tick(dt, me ? E.in : trg::MountIn()); u.m.x = fminf(fmaxf(u.m.x, k.half), S.worldW - k.half); u.f += dt * 55; u.shake -= dt * 55; (void)ox;
        int st = u.st; const Anim* a = &k.an[u.st]; bool end = u.f >= a->nframes;
        if (!me) { if (u.st == FALL) { if (u.m.ground && end) st = WAIT; } else if (u.st == DIE) { if (end && u.type != trg::M_PLANE) st = WAIT; } else st = WAIT; }
        else if (u.type == trg::M_PLANE) st = u.m.atk >= 0 ? CWAIT : E.in.left || E.in.right ? MOVE : (E.in.up && u.m.y < u.m.maxY) || u.m.vy > 88 ? UP : E.in.down && u.m.y > u.m.minY ? DOWN : CWAIT;
        else if (u.type == trg::M_BUNKER) st = CWAIT;
        else { bool g = u.m.ground; if (u.st == ON && !end) st = ON; else if (u.m.charge > 0) st = READY; else if (u.m.atk >= 0 && u.m.atkKind == 2) st = ATK2; else if (!g) st = u.m.vy > 0 ? UP : DOWN; else if (!u.wasGround) st = LAND; else if (u.st == LAND && !end && !E.in.left && !E.in.right) st = LAND; else if (u.m.atk >= 0) st = ATK1; else st = u.m.vx != 0 ? MOVE : CWAIT;
            if (st == UP && u.st != UP) play(978027); if (st == LAND && u.st != LAND) play(978028); if (st == MOVE && u.st == MOVE) for (int q : {14, 35}) { float n = (float)a->nframes; if (n > 0) { float c = fmodf(u.f, n), p = fmodf(u.f - dt * 55, n); if (p < q && c >= q) play(978026); } }
            if (c0 == 0 && u.m.charge > 0) play(978030); if (c0 < 54 && u.m.charge >= 54) { play(978032); } if (c0 < 135 && u.m.charge >= 135) play(978034);
            if (st == UP && (u.boost -= dt) <= 0) { u.boost = .15f; fx3("Dun_Atum7_Tank_Booster", 3, "", u.m.x - 64, u.m.y - 6); fx3("Dun_Atum7_Tank_Booster", 3, "_R", u.m.x + 64, u.m.y - 6); }
            int ph = u.m.charge >= 135 ? 3 : u.m.charge >= 54 ? 2 : u.m.charge > 0 ? 1 : 0; const Anim& ra = k.an[READY]; float bx = u.m.x, by = u.m.y + 120;   // particulas da carga no osso 4, desfeitas quando ela muda ou acaba
            if (ra.nbones > 4 && ra.nframes) { const float* b = &ra.m[(size_t(std::min((int)u.f, ra.nframes - 1)) * ra.nbones + 4) * 12]; float d = u.m.right ? 1.f : -1.f; bx += d * (b[3] * k.body.scale + 32); by = u.m.y + b[7] * k.body.scale; }
            if (ph != u.phase) { drop(u.phase); if (ph == 2) fx3("Dun_Atum7_Tank_Energy3_Change", 4, "", bx, by); u.phase = ph; u.charge0 = 0; }
            if (ph && (u.charge0 -= dt) <= 0) { u.charge0 = ph == 1 ? 2.7f : 3.f; fx3(PH[ph], ph == 1 ? 5 : 3, "", bx, by); } }
        if (st != u.st) { u.st = st; u.f = 0; } u.wasGround = u.m.ground;
        }   // o aviso da tecla e texto (prompts), porque a placa original diz SPACE
    if (!riding()) return false; Unit& u = units[ride]; Kit& k = kit(u.type);
    if (P.state == S_DIE || P.hp <= 0) { leave(u, P, true); return false; }
    if (P.hp < lastHp - .5f) u.shake = 25; lastHp = P.hp;
    if ((u.type == trg::M_PLANE && roomNo == 6 && !alive(E, 0)) || (u.type == trg::M_BUNKER && roomNo == 5 && !alive(E, 2))) { leave(u, P, false); return false; }
    P.x = u.m.x; P.y = u.m.y; P.vx = P.vy = 0; P.ground = u.type != trg::M_PLANE && u.m.ground; P.dir = u.m.right ? 1.f : -1.f; if (P.state != S_IDLE) setState(P, S_IDLE, A_IDLE); P.combo = 0; (void)k; return true;
}
static void pin(Ent& P) { if (!riding()) return; const auto& m = units[ride].m; P.x = m.x; P.y = m.y; P.vx = P.vy = 0; if (P.state != S_DIE && P.state != S_IDLE) setState(P, S_IDLE, A_IDLE); }
template<class F> static void prompts(const Ent& P, F f) { if (riding()) return; for (auto& u : units) if (u.m.upCool == 0 && u.st == WAIT && fabsf(u.m.x - P.x) < 640) f(u.m.x, u.m.y + (u.type == trg::M_BUNKER ? 160.f : 240.f)); }
static bool usesKey(float x, float y) { if (riding()) return true; for (auto& u : units) if (u.m.upCool == 0 && fabsf(u.m.x - x) <= 80 && fabsf(u.m.y - y) <= 80) return true; return false; }   // a tecla e da montaria, nao do mascote
static Anim rp, mp1;
static const Anim& frame(const Kit& k, const Unit& u, int& fr) { const Anim& a = k.an[u.st].nframes ? k.an[u.st] : k.an[WAIT]; int n = std::max(1, a.nframes); fr = (int)u.f; bool loop = u.st <= MOVE || u.st == FALL; if (loop) fr %= n;
    if (u.st == ATK2) { int hold = u.m.holdF; fr = fr <= 19 ? fr : fr <= 19 + hold ? 19 : fr - hold; } fr = std::min(fr, n - 1); return a; }
// Desenha as montarias; draw = funcao de desenho de atores da engine; hero = modelo do personagem.
static void draw(Ent& P, Model* hero, float camX, float viewW, const std::function<void(Ent&)>& paint) {
    for (int i = 0; i < (int)units.size(); i++) { Unit& u = units[i]; if (u.m.x < camX - 200 || u.m.x > camX + viewW + 200) continue; Kit& k = kit(u.type); bool me = i == ride; int fr; const Anim& a = frame(k, u, fr); float dir = u.m.right ? 1.f : -1.f, sh = u.shake > 0 ? (((int)u.shake & 1) ? 3.2f : -3.2f) : 0;
        static Ent e; e = Ent(); e.dir = dir; e.x = u.m.x + sh; e.y = u.m.y; e.state = S_ATK; e.atkAnim = &a; e.animT = fr / a.fps + .001f;
        if (u.type == trg::M_RELIC && !relSk.par.empty() && a.nbones == (int)relSk.par.size()) {   // cano: osso 2 girado -0,45 rad no eixo x dele
            int n = a.nbones; mp1.nframes = 1; mp1.nbones = n; mp1.fps = 55; mp1.m.assign(&a.m[size_t(fr) * n * 12], &a.m[size_t(fr) * n * 12] + n * 12); float B[12]; memcpy(B, &mp1.m[2 * 12], 48); float c = cosf(-.45f), s = sinf(-.45f), X[9] = {1, 0, 0, 0, c, -s, 0, s, c}, R[9] = {B[0], B[1], B[2], B[4], B[5], B[6], B[8], B[9], B[10]}, Rt[9] = {R[0], R[3], R[6], R[1], R[4], R[7], R[2], R[5], R[8]}, T[9], Q[9]; mul(R, X, T); mul(T, Rt, Q);
            for (int b = 2; b < n; b++) { int p = b; while (p > 2) p = relSk.par[p]; if (p != 2) continue; float* w = &mp1.m[b * 12]; float r0[9] = {w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]}, r1[9]; mul(Q, r0, r1); float d[3] = {w[3] - B[3], w[7] - B[7], w[11] - B[11]};
                for (int q = 0; q < 3; q++) { memcpy(&w[q * 4], r1 + q * 3, 12); w[q * 4 + 3] = B[q * 4 + 3] + Q[q * 3] * d[0] + Q[q * 3 + 1] * d[1] + Q[q * 3 + 2] * d[2]; } } e.atkAnim = &mp1; e.animT = 0; }
        k.body.cz = k.part.cz = me ? 8.f : -8.f; e.model = &k.body; paint(e); if (u.type == trg::M_BUNKER && !me) { e.model = &k.part; paint(e); }
        if (!me || u.type == trg::M_RELIC) continue;   // na reliquia o corpo do personagem some
        if (skDir != charDir) { skDir = charDir; if (!skelOf(charDir + "player.bin", sk)) sk = Skel(); }
        int id = u.m.atk < 0 ? (u.type == trg::M_PLANE ? 3927 : 3906) : (u.type == trg::M_PLANE ? 3925 : 3904) + (u.m.atkKind == 2); const Rot& r = rot(id); pose(r, u.m.atk < 0 ? (int)holdF % std::max(1, r.nf) : u.m.atk, u.m.angle, rp);
        static Ent h; h = Ent(); h.model = hero; h.dir = dir; h.state = S_ATK; h.atkAnim = &rp; h.x = e.x; h.y = e.y; if (k.bone >= 0 && k.bone < a.nbones) { const float* b = &a.m[(size_t(fr) * a.nbones + k.bone) * 12]; h.x += dir * b[3] * k.body.scale; h.y += b[7] * k.body.scale; } h.flash = P.flash; h.invul = 0; paint(h);
        if (u.type == trg::M_BUNKER && rp.nbones > 14) { static Anim g; const float* w = &rp.m[14 * 12]; const Anim& ga = gun.get(A_IDLE); const float* q = ga.nframes ? &ga.m[size_t(u.m.atk < 0 ? 0 : std::min(u.m.atk % 10, ga.nframes - 1)) * 12] : nullptr; float s = 2.5f; g.nframes = g.nbones = 1; g.fps = 55; g.m.resize(12);   // arma presa na mao direita (osso 14), escala 2,5
            float A[9] = {w[0], w[1], w[2], w[4], w[5], w[6], w[8], w[9], w[10]}, L[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, R[9]; if (q) for (int y = 0; y < 3; y++) memcpy(L + y * 3, q + y * 4, 12); mul(A, L, R); for (int y = 0; y < 3; y++) { for (int x = 0; x < 3; x++) g.m[y * 4 + x] = R[y * 3 + x]; g.m[y * 4 + 3] = w[y * 4 + 3] / s; }
            h.model = &gun; h.atkAnim = &g; h.x = e.x; h.y = e.y; paint(h); } }
}
static void bars(float camX, float camY) {   // barras de carga (azul), calor (vermelha) e recarga de subida; posicao em relacao a montaria [INF]
    const float K = .8f; auto gauge = [&](float x, float y, int back, int t, float v, float bh) { (void)bh; if (back >= 0) quadUV(bar[back].id, x, y, bar[back].w * K, bar[back].h * K, 0, 0, 1, 1); if (v > 0) quadUV(bar[t].id, x + 27 * K, y + (back == 0 ? bar[0].h - 15 : back == 1 ? 8 : 9) * K, 160 * K * v, 7 * K, 0, 0, v, 1); };
    for (int i = 0; i < (int)units.size(); i++) { Unit& u = units[i]; float x = u.m.x - camX - 98 * K, y = u.m.y - camY;
        if (i == ride) { y -= 64; if (y < 4) y = 4; int sm = u.m.specMax(); gauge(x, y, 0, 2, u.m.special / (float)sm, 7); gauge(x, y, -1, 3, u.m.heat / 1000.f, 6); if (u.m.special < sm) quadUV(bar[4].id, x + 2 * K, y + 25 * K, 23 * K, 23 * K, 0, 0, 1, 1, .8f); if (u.m.heatLock > 0) quadUV(bar[4].id, x + 2 * K, y + 1 * K, 23 * K, 23 * K, 0, 0, 1, 1, .8f); }
        else if (u.m.upCool > 0) { y += 134; gauge(x, y, 1, 2, u.m.upCool / 550.f, 7); quadUV(bar[5].id, x - 12 * K, y - 8 * K, 49 * K, 44 * K, 0, 0, 1, 1); } } }
}

// Bases originais do portal, trampolim e teleporte (sprite GameObjectBase; quadro por masmorra), seta do teleporte e particulas da zona de salto.
// Dados: build/game/gobj (tools/mounts_export.py). Sem quadro nos arquivos do usuario (9 masmorras) ok() e falso e a engine segue com a base antiga.
namespace gob {
static Tex base, pad, tele, arrow[3]; static bool ready = false; struct P2 { float x, y; }; static std::vector<P2> pads, teles; 
static void enter(const std::string& root, const std::string& stageDir) {
    const std::string d = root + "/gobj/"; std::string s = stageDir.substr(stageDir.find_last_of('/') + 1), pre = s.substr(0, s.find_last_of('_')); int fr = 2;
    if (!ready) { ready = true; loadFx(root + "/gobj"); pad = loadTex(d + "base0.tex"); tele = loadTex(d + "base1.tex"); for (int i = 0; i < 3; i++) arrow[i] = loadTex(d + "arrow" + std::to_string(i) + ".tex"); }
    if (FILE* f = fopen((d + "bases.txt").c_str(), "r")) { char l[160], n[128]; int v; while (fgets(l, sizeof l, f)) if (l[0] != '#' && sscanf(l, "%127s %d", n, &v) == 2) { std::string q = n; if (q.substr(0, q.find_last_of('_')) == pre) { fr = v; break; } } fclose(f); }
    std::string p = d + "base" + std::to_string(fr) + ".tex"; base = exists(p) ? loadTex(p) : Tex(); }
static bool ok() { return base.id != 0; }
static void put(std::vector<P2>& v, float x, float y) { for (auto& p : v) if (fabsf(p.x - x) < 40 && fabsf(p.y - y) < 60) return; v.push_back({x, y}); }
// Junta trampolins e teleportes do estagio (stage.txt) e os criados por gatilho. Chamar uma vez por quadro.
static void collect(const Stage& S, const trg::System& TR) {
    pads.clear(); teles.clear(); for (auto& z : S.pads) put(pads, z.x, z.y); for (auto& w : S.warps) { put(teles, w.x1, w.y1); put(teles, w.x2, w.y2); }
    for (auto& o : TR.objs) if (o.on && !(o.gate ? o.type != 1 : o.type != 2)) { float g = groundUnder(S, o.x, o.y + 20, false); put(o.gate ? teles : pads, o.x, g > o.y - 100 ? g : o.y); } }
static void tick(float dt) {   // brilho da zona de salto, cada camada no seu ciclo (3,9 / 3 / 2 s)
    static float zt[3]; if (pads.empty()) { zt[0] = zt[1] = zt[2] = 0; return; } static const char* N[3] = {"Jump_Zone01", "Jump_Zone02", "Jump_Zone03"}; static const float L[3] = {3.9f, 3.f, 2.f};
    for (int i = 0; i < 3; i++) if ((zt[i] -= dt) <= 0) { zt[i] = L[i]; for (auto& p : pads) spawnFx(N[i], p.x, p.y + 6, 1); } }
static void used(float x, float y) { spawnFx("Jump_Zone_effect01", x, y + 6, 1); spawnFx("Jump_Zone_effect02", x, y + 6, 1); }
static void one(const Tex& t, float px, float x, float y, float camX, float camY, float viewW) { if (!t.id || x < camX - 80 || x > camX + viewW + 80) return; float h = px * t.h / fmaxf(1, t.w); quad(t.id, x - camX - px / 2, y - camY - h / 2, px, h); }
static void drawBases(float camX, float camY, float viewW) { for (auto& p : pads) one(pad, 102, p.x, p.y, camX, camY, viewW); for (auto& p : teles) one(tele, 102, p.x, p.y, camX, camY, viewW); }
static void drawGate(float x, float y, float camX, float camY, float viewW) { one(base, 115, x, y, camX, camY, viewW); }
static void drawArrow(float px, float py, float t, float camX, float camY, float viewW) { for (auto& p : teles) if (fabsf(px - p.x) < 45 && fabsf(py - p.y) < 40) one(arrow[int(t * 10) % 3], 51, p.x, p.y + 16, camX, camY, viewW); }   // 100 ms por quadro
}

// Objetos criados por gatilho (CTGObjectGenerater): essencias da Ruina (tipos 3 a 7), gema de defesa (8) e nucleo do chefe (9).
namespace gob {
struct Thing { bool on = false; int type = 0, prop = 0, hits = 10; float x = 0, y = 0, cool = 0, fx[8] = {}, cur = 0; int lastOb = -1, lastSwing = -1; };
static std::map<int, Thing> things; static std::map<int, float> guard; static Tex tEss, tGem, tCore, tCore2; static bool tReady = false;
static bool live(const Thing& t) { return t.on && t.cool <= 0; }
static const char* essName(int type) { static const char* N[5] = {"Circulation", "Tuning", "Ruin", "Fire", "Life"}; return N[type - 3]; }
static std::string thName(const Thing& t) { return t.type <= 7 ? std::string(essName(t.type)) + "_Integer_Effect" : t.type == 9 ? (t.prop == 300 ? "Demoncore2nd" : "Demoncore") : t.prop == 281 ? "Golem_Gem" : t.prop == 282 ? "IGolem_Gem" : "FGolem_Gem"; }
static std::string breakName(const Thing& t) { return t.type <= 7 ? std::string(essName(t.type)) + "_Integer_Run" : t.type == 9 ? thName(t) + "_Boom" : thName(t) + "_Run"; }
static float regen(const Thing& t) { switch (t.type) { case 3: case 7: return 275 / 55.f; case 4: return 110 / 55.f; case 5: return 825 / 55.f; case 6: return 550 / 55.f; case 8: return 1650 / 55.f; default: return 3300 / 55.f; } }
static bool shields(const Thing& t, const Ent& m) {   // gema: protege o monstro do numero em Property; nucleo: todos [INF]
    if (!live(t) || t.type < 8) return false; if (t.type == 9) return true; std::string id = std::to_string(t.prop); const std::string& n = m.type->name; return n.size() > id.size() && n.compare(n.size() - id.size(), id.size(), id) == 0; }
static void burst(Thing& t) { std::string b = breakName(t); char n[96]; for (int i = 1; i <= 4; i++) { snprintf(n, sizeof n, "%s_%02d", b.c_str(), i); spawnFx(n, t.x, t.y + 48, 1); } }
static void strike(Thing& t, int slot, trg::System& TR) {   // cada acerto tira 1 dos 10 pontos
    if (!live(t) || t.type < 8 || --t.hits > 0) return; burst(t); t.cool = regen(t); t.hits = 10; playSfx("@cs/gateopen.wav", 0.6f); TR.objDestroyed(slot); fprintf(stderr, "objeto %d (tipo %d) quebrado\n", slot, t.type); }
static void swing(const Ent& P, trg::System& TR) {   // golpe do jogador perto do objeto: um acerto por golpe, a partir do quadro 6 [EST]
    static int serial = 0, combo = -1; static float at = 0; static bool in = false; bool a = P.state == S_ATK; if (a && (!in || P.combo != combo || P.animT < at)) serial++; in = a; combo = P.combo; at = P.animT; if (!a || P.animT * 55 < 6) return;
    for (auto& q : things) { Thing& t = q.second; float dx = (t.x - P.x) * P.dir; if (live(t) && t.type >= 8 && t.lastSwing != serial && dx > -40 && dx < 110 && fabsf(t.y - P.y) < 90) { t.lastSwing = serial; strike(t, q.first, TR); } } }
struct Use { bool act = false; std::function<void(int)> effect; };   // effect(tipo): 3 enche MP, 6 sacrificio, 7 enche a vida
static void tickThings(float dt, Stage& S, trg::System& TR, Ent& P, Use u) {
    for (int s = 0; s < trg::SLOTS; s++) { auto& o = TR.objs[s]; bool want = o.on && !o.gate && o.type >= 3 && o.type <= 9; auto i = things.find(s);
        if (!want) { if (i != things.end()) things.erase(i); continue; }
        if (i == things.end()) { Thing t; t.on = true; t.type = o.type; t.prop = (int)o.prop; t.x = o.x; float g = groundUnder(S, o.x, o.y + 20, false); t.y = g > o.y - 100 ? g : o.y; things[s] = t;
            if (!tReady) { tReady = true; const std::string d = gRoot + "/gobj/"; tEss = loadTex(d + "base_jungsu.tex"); tGem = loadTex(d + "monbuff_base.tex"); tCore = loadTex(d + "demoncore_base.tex"); tCore2 = loadTex(d + "demoncore_base_1.tex"); } fprintf(stderr, "objeto %d tipo %d prop %d em %.0f,%.0f\n", s, t.type, t.prop, t.x, t.y); } }
    if (things.empty()) return; swing(P, TR);
    for (auto& q : things) { Thing& t = q.second; if (t.cool > 0) { t.cool -= dt; continue; } std::string b = thName(t); char n[96];
        for (int i = 0; i < 4; i++) if ((t.fx[i] -= dt) <= 0) { snprintf(n, sizeof n, "%s_%02d", b.c_str(), i + 1); auto f = fxDefs.find(n); if (f == fxDefs.end() || f->second.empty()) { t.fx[i] = 1e9f; continue; } t.fx[i] = f->second[0].life; spawnFx(n, t.x, t.y + 48, 1); }
        if (t.type >= 8) { for (auto& o : dob::obs) if (!o.foe && !o.born && o.d->dmg > 0 && o.id != t.lastOb && fabsf(o.x - t.x) < 70 && o.y > t.y - 40 && o.y < t.y + 120) { t.lastOb = o.id; strike(t, q.first, TR); break; } continue; }
        if (P.ground && P.state != S_DIE && fabsf(P.x - t.x) < 40 && fabsf(P.y - t.y) < 30) {
            if ((t.cur -= dt) <= 0) { t.cur = .8f; for (const char* c : {"Cursor_Z_01", "Cursor_Z_02", "cursor03", "cursor04"}) spawnFx(c, t.x, t.y + 150, 1); }
            if (u.act) { u.act = false; burst(t); t.cool = regen(t); fprintf(stderr, "essencia %s\n", essName(t.type)); if (u.effect) u.effect(t.type); } } }
    for (auto& m : S.mobs) if (!m.dead && !m.gone) { bool g = false; for (auto& q : things) if (shields(q.second, m)) g = true;   // protegido: nao perde vida enquanto o objeto existir [INF: efeito 0xf6]
        auto i = guard.find(m.uid); if (!g) { if (i != guard.end()) guard.erase(i); } else if (i == guard.end()) guard[m.uid] = m.hp; else if (m.hp < i->second) m.hp = i->second; else i->second = m.hp; }
}
static bool onEssence(const Ent& P) { for (auto& q : things) { auto& t = q.second; if (live(t) && t.type <= 7 && P.ground && fabsf(P.x - t.x) < 40 && fabsf(P.y - t.y) < 30) return true; } return false; }
static void clearThings() { things.clear(); guard.clear(); }
static void drawThings(float camX, float camY, float viewW) { for (auto& q : things) { auto& t = q.second; one(t.type <= 7 ? tEss : t.type == 8 ? tGem : t.prop == 300 ? tCore2 : tCore, 102, t.x, t.y, camX, camY, viewW); } }
}
