// necklace.h - colares elementais (loja de VP): efeito na arma, no acerto e ao usar especial. Regras medidas no original (build 2022):
// fortificacao +5..+7 = efeito 1, +8 = 2, +9 = 3; abaixo de +5 nao ha efeito. Dados: fx/neck.txt (tools/necklace_export.py).
#pragma once
namespace neck {
struct W { std::string el, lv; std::vector<std::string> pos; std::set<std::string> ch; float yo = 0; std::vector<std::string> fx; }; struct H { char k; std::string el, fx; int lv = 0, e0 = 1, e1 = 1; float mt = 0; };
struct Item { std::string el; int plus = 0; };
static std::vector<W> ws; static std::vector<H> hs; static std::map<int, Item> items; static std::string el; static int tier = 0;
struct Late { std::string fx; float x, y, dir, t; }; static std::vector<Late> late;
static std::vector<std::string> cut(const std::string& s) { std::vector<std::string> v; std::istringstream is(s); std::string a; while (std::getline(is, a, ',')) if (!a.empty()) v.push_back(a); return v; }
static int tierOf(int plus) { return plus < 5 ? 0 : plus < 8 ? 1 : plus == 8 ? 2 : 3; }
static void load(const std::string& f) { std::ifstream in(f); std::string l; while (std::getline(in, l)) { std::istringstream is(l); std::string k, a, b, c; is >> k; if (k == "w") { W w; float tr; is >> w.el >> w.lv >> a >> b >> w.yo >> tr >> c; w.pos = cut(a); if (b != "*") for (auto& q : cut(b)) w.ch.insert(q); w.fx = cut(c); ws.push_back(w); }
        else if (k == "h" || k == "s") { H h; h.k = k[0]; is >> h.el >> h.lv >> h.fx >> h.e0 >> h.e1 >> h.mt; hs.push_back(h); } } }
static void refresh() { static int last = -1; int cur = 0; el.clear(); tier = 0; for (int e : equipped) { auto i = items.find(e); if (i != items.end()) { el = i->second.el; tier = tierOf(i->second.plus); cur = e; } } if (cur != last) { if (last >= 0 && cur && !tier) toast("O efeito deste colar aparece a partir de +5"); last = cur; } }
static void fire(char k, float x, float y, float dir) { if (tier) for (auto& h : hs) if (h.k == k && h.lv == tier && h.el == el) { int n = h.e0 + (h.e1 > h.e0 ? rand() % (h.e1 - h.e0 + 1) : 0); for (int i = 0; i < n; i++) late.push_back({h.fx, x, y, dir, h.mt * i / std::max(1, n)}); } }
// circulo/criatura do corpo: uma vez por especial, junto com as explosoes do elemento
static void cast(float x, float y, float dir) { if (getenv("GCTEST_HITLOG")) { fprintf(stderr, "colar no especial: el=%s nivel=%d eq=", el.c_str(), tier); for (int e : equipped) if (e) fprintf(stderr, "%d ", e); fprintf(stderr, "\n"); } fire('s', x, y, dir); if (!tier) return; const std::string me = std::to_string(uiVar["char"]) + "_" + std::to_string(uiVar["job"]);
    for (auto& w : ws) if (w.el == el && w.lv.find(char('0' + tier)) != std::string::npos && (w.ch.empty() || w.ch.count(me)) && std::count(w.pos.begin(), w.pos.end(), "BODY_CENTER")) for (auto& n : w.fx) late.push_back({n, x, y + w.yo, dir, 0}); }
static void tick(float dt) { for (size_t i = 0; i < late.size();) { if ((late[i].t -= dt) <= 0) { Late q = late[i]; late.erase(late.begin() + i); spawnFx(q.fx, q.x, q.y, q.dir); } else i++; } }
// emissor continuo preso a arma/corpo. pts: 0 centro do corpo, 1 mao, 2 meio da arma, 3 ponta; +4 = mao esquerda
static void aura(const float (*pts)[2], const bool* ok, float dir, float dt) {
    if (!tier || dt <= 0) return; static std::map<std::pair<const void*, int>, float> acc; const std::string me = std::to_string(uiVar["char"]) + "_" + std::to_string(uiVar["job"]);
    for (auto& w : ws) { if (w.el != el || w.lv.find(char('0' + tier)) == std::string::npos || (!w.ch.empty() && !w.ch.count(me))) continue;
        for (size_t pi = 0; pi < w.pos.size(); pi++) { const std::string& p = w.pos[pi]; if (p == "BODY_CENTER") continue; bool L = p.rfind("LEFT", 0) == 0 || p == "EFFECT_LHAND" || p.find("_TWO") != std::string::npos; int k = p == "BODY_CENTER" ? 0 : p.find("HAND") != std::string::npos ? 1 : p.find("TIP") != std::string::npos ? 3 : 2; if (k && L) k += 4; if (!ok[k]) continue;
            for (auto& n : w.fx) { auto it = fxDefs.find(n); if (it == fxDefs.end()) continue; for (auto& d : it->second) { float rate = std::min(d.rate > 0 ? d.rate : 10.f, std::max(1.f, d.count) / std::max(0.05f, d.life)); float& a = acc[{&d, (int)pi}]; a += rate * dt; if (a > 3) a = 3;
                    while (a >= 1) { a -= 1; if (parts.size() > 450) break; parts.push_back({&d, pts[k][0] + dir * (d.ex + (frand() * 2 - 1) * d.erx), pts[k][1] + w.yo + d.ey + (frand() * 2 - 1) * d.ery, dir * (d.vx + (frand() * 2 - 1) * d.spread), d.vy + (frand() * 2 - 1) * d.spready, 0, d.life, d.rot + (frand() * 2 - 1) * d.rotr, d.rot1, dir}); } } } } } }
static std::string note(int id) { auto i = items.find(id); if (i == items.end()) return ""; int t = tierOf(i->second.plus); return t == 0 ? "Efeito do elemento a partir de +5" : t == 1 ? "Efeito do elemento: fraco" : t == 2 ? "Efeito do elemento: médio" : "Efeito do elemento: completo"; }
}
