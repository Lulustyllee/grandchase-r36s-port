#pragma once
// [combo] Medicao automatica do combo basico: GCTEST_COMBOTEST=1 alvo parado a frente, =2 alvo reagindo (empurrao e queda), =3 seis segundos apertando sem parar, =4 golpes de arrancada e corte do combo: para que lado (mundo) saem os projeteis e como o heroi termina.
// GCTEST_COMBODIST distancia inicial em px (60); GCTEST_COMBORND rodadas (2). So roda com a variavel ligada.
namespace ct {
static const int mode = getenv("GCTEST_COMBOTEST") ? atoi(getenv("GCTEST_COMBOTEST")) : 0;
struct Sw { int slot; std::string n; int hits = 0; float dmg = 0; int f = 0; float x; float tx = 0, ty = 0; };
static std::vector<Sw> sw; static float t = 0, tEnd = -1; static int rnd = -1, tick = 0; static bool stop = false;
static void hit(int slot, float dmg) { for (size_t i = sw.size(); i-- > 0;) if (sw[i].slot == slot) { sw[i].hits++; sw[i].dmg += dmg; return; } if (!sw.empty()) { sw.back().hits++; sw.back().dmg += dmg; } }
static void dash(float dt, Ent& P, Stage& S, Model& pm, bool& run) {   // modo 4: heroi comeca virado para a direita (dir=1), sem alvo
    static const char* const R[] = {"dashatk", "crit", "dbl"}; static int i = -1, last = 0, d0 = 1; static bool on = false; static float x0 = 0; for (auto& m : S.mobs) if (!m.boss) m.gone = m.dead = true; P.invul = 9; if (dt <= 0) return;
    if (on) { for (auto& o : dob::obs) if (o.id > last) { last = o.id; if (!o.foe && fabsf(o.vx) > 1) fprintf(stderr, "LADO %s %s sai=%s dx=%.0f\n", R[i], o.d->name.c_str(), o.dir * o.vx > 0 ? "FRENTE" : "TRAS", o.x - P.x); }
        if (P.state != S_ATK) { fprintf(stderr, "FIM %s andou=%.0f lado final=%s\n", R[i], P.x - x0, P.dir > 0 ? "FRENTE" : "TRAS"); on = false; } return; }
    if (P.state != S_IDLE || !P.ground) return; if (++i >= 3) { run = false; return; } P.x = 420; P.dir = 1; P.vx = 0; x0 = P.x; dob::reset(); for (auto& o : dob::obs) last = std::max(last, o.id); last = std::max(last, dob::nextId - 1); P.queued = false; P.hitMask = 0;
    if (i == 0) { if (!pm.has(ATK[K_DASH].anim)) return; setState(P, S_ATK, ATK[K_DASH].anim); P.combo = K_DASH; on = true; } else on = blows::start(R[i], P, pm); }
static bool step(float dt, Ent& P, Stage& S, Model& pm, bool& ap, bool& run) {   // antes do estado do heroi; ap = ataque apertado neste quadro
    static const float dist = getenv("GCTEST_COMBODIST") ? (float)atof(getenv("GCTEST_COMBODIST")) : 60; static const int nr = getenv("GCTEST_COMBORND") ? atoi(getenv("GCTEST_COMBORND")) : 2;
    if (mode == 4) { ap = false; dash(dt, P, S, pm, run); return true; }
    static float lastT = 0, wait = 1; static int lastC = -1; ap = false; P.invul = 9; if (dt <= 0) return true; t += dt; tick++;
    Ent* tg = nullptr; for (auto& m : S.mobs) if (!m.boss) { if (!tg) tg = &m; else { m.gone = m.dead = true; } }
    if (tg) { auto* mt = const_cast<std::remove_const_t<std::remove_pointer_t<decltype(tg->type)>>*>(tg->type); mt->hpx = 112; mt->wpx = 60; tg->gone = tg->dead = false; tg->hp = 1e8f; tg->stunHits = 0; tg->armorT = 0; }
    if (wait > 0) { wait -= dt; if (wait > 0 || P.state != S_IDLE) { if (P.state != S_IDLE) wait = 0.01f; return true; } rnd++; if (rnd >= nr) { run = false; return true; }
        sw.clear(); t = 0; tEnd = -1; stop = false; lastC = -1; P.x = 420; P.dir = 1; P.vx = P.vy = 0; dob::reset(); if (tg) { tg->x = P.x + dist; tg->y = P.y; tg->vx = tg->vy = 0; } }
    if (tg && (mode == 1 || mode == 3)) { tg->x = P.x + P.dir * dist; tg->y = P.y; tg->vx = tg->vy = 0; }
    if (P.state == S_ATK) { if (P.combo != lastC || P.stateT < lastT - 0.03f) { if (!sw.empty() && P.combo == sw[0].slot && mode != 3) stop = true; if (!stop) sw.push_back({P.combo, P.combo == K_BLOW ? "blow:" + blows::now : ATK_NAME[P.combo], 0, 0, 0, P.x, tg ? (tg->x - P.x) * P.dir : 0, tg ? tg->y - P.y : 0}); }
        if (!sw.empty() && !stop) sw.back().f = int(P.stateT * 55); lastC = P.combo; lastT = P.stateT; }
    else lastC = -1;
    if (tEnd < 0 && (stop || (mode != 3 ? !sw.empty() && P.state != S_ATK && t > 0.3f : t > 6) || t > 9)) tEnd = t;
    if (tEnd < 0 && tick % 5 == 0) ap = true;
    if (tEnd >= 0 && t > tEnd + 1.6f) { std::string o; char b[128]; int h = 0; float d = 0; for (auto& s : sw) { snprintf(b, sizeof b, " | %s h=%d d=%.0f f=%d alvo=%.0f,%.0f", s.n.c_str(), s.hits, s.dmg, s.f, s.tx, s.ty); o += b; h += s.hits; d += s.dmg; }
        fprintf(stderr, "COMBO r%d golpes=%zu hits=%d dano=%.0f t=%.2f dir=%.0f%s\n", rnd, sw.size(), h, d, tEnd, P.dir, o.c_str()); wait = 0.3f; }
    return true; }
}
