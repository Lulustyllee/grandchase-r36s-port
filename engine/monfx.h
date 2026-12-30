// monfx.h - efeitos dos scripts de monstro presos ao corpo ou a um osso (AddTraceParticle*, SetShieldEffect). Ossos: tools/monfx_export.py.
// Reaproveita os emissores presos de dmgobj.h (Trail/Glue) com ancoras de id < -1.
#pragma once
namespace mfx {
struct Bone { int node, b; float p[3]; }; static std::map<std::string, std::vector<Bone>> bones; static bool loaded = false;
static void load(const std::string& dir) { loaded = true; FILE* f = fopen((dir + "/bones.txt").c_str(), "r"); if (!f) return; static char l[8192]; while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string s, w; is >> s; auto& v = bones[s]; while (is >> w) { Bone q{}; if (sscanf(w.c_str(), "%d:%d:%f:%f:%f", &q.node, &q.b, q.p, q.p + 1, q.p + 2) == 5) v.push_back(q); } } fclose(f); }
static const Bone* bone(const Ent& m, int node) { if (!loaded) load(m.type->monDir); auto i = bones.find(m.type->slug); if (i == bones.end()) return nullptr; for (auto& q : i->second) if (q.node == node) return &q; return nullptr; }
// posicao na tela do mundo: osso no quadro atual da animacao (mesma conta do desenho)
static void where(const Ent& m, int node, float& x, float& y) { x = m.x; y = m.y; if (node < 0 || !m.model) return; const Bone* q = bone(m, node); const Model& M = *m.model;
    const Anim& an = m.ai && m.aiAnim ? *m.aiAnim : M.get(m.anim); if (!q) { y += m.type->hpx * 0.5f; return; } float v[3] = {q->p[0], q->p[1], q->p[2]};
    if (an.nframes && q->b < an.nbones) { int fr = m.ai && m.aiAnim ? m.ai->iFrame : int(m.animT * an.fps) % an.nframes; fr = std::max(0, std::min(fr, an.nframes - 1)); vis::bonePoint(&an.m[(size_t(fr) * an.nbones + q->b) * 12], q->p, v); }
    x = m.x + m.dir * M.scale * (v[0] - M.cx); y = m.y + M.scale * (v[1] - M.cy); }
static int anchor(const Ent& m, int node) { static int next = -2; auto k = std::make_pair(m.uid, node); auto i = dob::anchorOf.find(k); int id; if (i == dob::anchorOf.end()) { id = next--; dob::anchorOf[k] = id; } else id = i->second; dob::Ob o{}; where(m, node, o.x, o.y); dob::anchors[id] = o; return id; }
static void trace(const Ent& m, const std::string& n0, float time, int node, float ox, float oy, float dir, bool one = false) {
    std::string n = n0; std::replace(n.begin(), n.end(), ' ', '_'); auto it = fxDefs.find(n); if (it == fxDefs.end()) return; int id = anchor(m, node); const dob::Ob& a = dob::anchors[id];
    if (one) for (auto& T : dob::trails) if (T.ob == id && T.I.d >= &it->second.front() && T.I.d <= &it->second.back()) return;   // ja esta ligado
    for (auto& d : it->second) { if (dob::trails.size() > 260) return; bool still = true;   // no original as particulas acompanham o deslocamento do dono enquanto presas
        dob::Trail T{{&d, a.x + ox, a.y + oy, dir}, id, ox, oy, true, still}; T.until = one ? 0 : d.dur > 0 || d.burst ? (time > 0 ? time : 0) : time > 0 ? time : fmaxf(d.life, 0.05f); dob::trails.push_back(T); } }
static void update(Stage& S) { if (dob::anchorOf.empty()) return; for (auto i = dob::anchorOf.begin(); i != dob::anchorOf.end();) { const Ent* m = nullptr; for (auto& e : S.mobs) if (e.uid == i->first.first && !e.gone) m = &e;
        if (!m || (m->state == S_DIE && !m->aiDie)) { dob::anchors.erase(i->second); i = dob::anchorOf.erase(i); continue; } auto& o = dob::anchors[i->second]; where(*m, i->first.second, o.x, o.y); ++i; } }
// GCTEST_STATES=<s>: um monstro de cada tipo da sala usa todos os golpes do script, um a cada <s> segundos; conta efeitos com e sem dado
static std::string tag; static std::map<std::string, std::pair<int, int>> cnt; static std::map<std::string, std::set<std::string>> lost;
static void note(const char* n) { if (tag.empty()) return; std::string q = n; std::replace(q.begin(), q.end(), ' ', '_'); if (fxDefs.count(q)) cnt[tag].first++; else { cnt[tag].second++; lost[tag].insert(q); } }
template <class HT> static bool drive(Stage& S, Ent& P, HT& H, float dt) { static const char* ev = getenv("GCTEST_STATES"); if (!ev) return false; static float t = 99; static size_t ti = 0; static int si = -1; static std::vector<Ent*> L; static bool end = false; t += dt; if (end) return true; float per = (float)atof(ev);
    std::vector<Ent*> now; std::set<MonType*> had; for (auto& m : S.mobs) if (!m.gone && !m.dead && m.ai && had.insert(m.type).second) now.push_back(&m); if (now.empty()) return true; if (t < per) return true; t = 0;
    for (;;) { if (ti >= now.size()) { end = true; for (auto& c : cnt) { fprintf(stderr, "efeito %s ok=%d falta=%d", c.first.c_str(), c.second.first, c.second.second); for (auto& x : lost[c.first]) fprintf(stderr, " %s", x.c_str()); fprintf(stderr, "\n"); } fprintf(stderr, "efeitos fim\n"); return true; }
        Ent& m = *now[ti]; auto& st = m.ai->P->states; for (si++; si < (int)st.size(); si++) { std::string n = aivm::CS(st[si].name); if (n.size() > 2 && n.substr(n.size() - 2) == "_R") continue; if (n.find("WAIT") == 0 || n.find("WALK") == 0 || n.find("DAMAGE") == 0 || n.find("DIE") == 0 || n.find("TURN") == 0 || n.find("DOWN") == 0) continue; break; }
        if (si >= (int)st.size()) { si = -1; ti++; continue; } tag = m.type->name + ":" + aivm::CS(st[si].name); cnt[tag]; P.x = m.x + (m.x < S.worldW / 2 ? 150 : -150); P.y = m.y + 4; m.dir = P.x > m.x ? 1.f : -1.f; H.m = &m; H.hero = &P; aivm::force(*m.ai, H, si); fprintf(stderr, "forca %s\n", tag.c_str()); return true; } }
}
