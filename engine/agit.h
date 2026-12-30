// Casa do jogador (Agit), um jogador, offline: regras puras (sem SDL/GL). Dados: agit/*.txt (tools/agitmap_export.py). Regras em docs/exe_agit.md.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <sstream>
#include <string>
#include <vector>
namespace agit {
static const float T = 16;   // px da engine por tile (0,05 u)
static const float V55 = 320.f * 55.f;   // u/quadro -> px/s
struct Cell { int x, y, f; };
struct Fx { std::string n; float x, y; int k = 0; };
struct Sub { std::string t; float x, y, w, h; };
struct Def { int id = 0, layer = 0; bool contact = false, stack = false, only = false, sit = false, lie = false, cash = false; float w = 0, h = 0; std::vector<std::string> tex; std::vector<Cell> cells; std::vector<Fx> pot, fx; std::vector<Sub> sub; std::string name, desc; };
struct Special { char kind = 0; float jump = 0; int basic = 0; std::vector<std::string> fx; };   // j pula, d dados, f bandeira
struct MapInfo { std::string name; int tx = 10, ty = 3; };
struct Layer { std::string tex; float x, y, w, h, sx, sy; };
struct World { int w = 60, h = 60; std::vector<Layer> layers; std::vector<signed char> f; int at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? -1 : f[y * w + x]; } };
struct TreeLv { std::string tex; float w = 0, h = 0, gauge = 0; std::vector<Fx> fruit, fx; };
struct Npc { std::vector<std::string> man, girl; std::string name; };
enum { POT = 605280, GOLDPOT = 605290, DUMMY = 605300, BOOK = 605310, LOG = 605320 };
enum { NO_DOWN = 1, NO_UP = 2, NO_RIGHT = 4, NO_LEFT = 8, NO_ACT = 32 };
struct Plant { int min, stars; };
static const Plant PLANT[3] = {{1, 1}, {30, 5}, {120, 10}};   // tabela fixa do exe: minutos, estrelas (1 semente cada)
static const int MAX_POT = 5, MAX_GOLD = 2, MAX_LOG = 10, SEEDS = 20, CHAR_COST = 50;
static const int MAX_CHARS = 3;        // [EST] vinha do servidor
static const int LOG_SECS = 1800;      // [EST] uma tora a cada 30 min
static const float LOG_EXP = 0.02f;    // [EST] fracao da EXP do nivel por tora
static const int MOVE_COST = 30;       // [EST] mudar de casa
static const int MAX_PLACED = 60;      // [EST] teto por mapa (R36S)
struct Placed { int id, ox, oy; int pot = -1; long t0 = 0; float fall = 0, vf = 0; };   // pot: -1 vazio, 0..2 tipo plantado; fall = px acima do lugar final
struct Guest { int ch, act; float x, y; };
struct Data {
    std::map<int, Def> defs; std::vector<int> order; std::vector<MapInfo> maps; TreeLv tree[8]; std::map<int, Special> sp; std::vector<Npc> npc; std::vector<std::vector<std::string>> greet; std::vector<std::pair<std::string, std::string>> ask; std::vector<std::string> intro; std::map<int, std::string> str; bool ok = false;
    bool load(const std::string& dir) {
        if (ok) return true; char l[2048]; FILE* f = fopen((dir + "/obj.txt").c_str(), "r"); if (!f) return false; Def* d = nullptr;
        while (fgets(l, sizeof l, f)) { std::string s(l); while (!s.empty() && (unsigned char)s.back() < 32) s.pop_back(); if (s.size() < 2 || s[0] == '#') continue; std::istringstream is(s.substr(2)); char k = s[0];
            if (k == 'o') { int a[8]; is >> a[0]; d = &defs[a[0]]; order.push_back(a[0]); d->id = a[0]; is >> d->layer >> d->contact >> d->stack >> d->only >> d->sit >> d->lie >> d->cash >> d->w >> d->h; }
            else if (!d) continue; else if (k == 't') d->tex.push_back(s.substr(2)); else if (k == 'c') { Cell c; is >> c.x >> c.y >> c.f; d->cells.push_back(c); }
            else if (k == 'p') { Fx q; is >> q.k >> q.n >> q.x >> q.y; d->pot.push_back(q); } else if (k == 'f') { Fx q; is >> q.n >> q.x >> q.y; d->fx.push_back(q); } else if (k == 's') { Sub q; is >> q.t >> q.x >> q.y >> q.w >> q.h; d->sub.push_back(q); }
            else if (k == 'n') d->name = s.substr(2); else if (k == 'd') d->desc = s.substr(2); }
        fclose(f); f = fopen((dir + "/agit.txt").c_str(), "r"); if (!f) return false;
        while (fgets(l, sizeof l, f)) { std::string s(l); while (!s.empty() && (unsigned char)s.back() < 32) s.pop_back(); std::istringstream is(s); std::string k, r; is >> k; auto rest = [&] { std::getline(is, r); size_t p = r.find_first_not_of(' '); return p == std::string::npos ? std::string() : r.substr(p); }; auto csv = [](std::string q) { std::vector<std::string> v; std::istringstream z(q); while (std::getline(z, q, ',')) v.push_back(q); return v; }; int n = 0;
            if (k == "map") { MapInfo m; is >> n >> m.tx >> m.ty; m.name = rest(); maps.push_back(m); }
            else if (k == "tree") { is >> n; if (n > 0 && n < 8) is >> tree[n].tex >> tree[n].w >> tree[n].h; }
            else if (k == "fruit" || k == "treefx") { Fx q; is >> n >> q.n >> q.x >> q.y; if (n > 0 && n < 8) (k == "fruit" ? tree[n].fruit : tree[n].fx).push_back(q); }
            else if (k == "gauge") { is >> n; if (n > 0 && n < 8) is >> tree[n].gauge; }
            else if (k == "special") { std::string t; is >> t >> n; Special q; q.kind = t[0]; is >> q.jump >> q.basic; while (is >> t) q.fx.push_back(t); sp[n] = q; }
            else if (k == "npc") { std::string a, b; is >> n >> a >> b; npc.push_back({csv(a), csv(b), rest()}); }
            else if (k == "greet") { is >> n; if ((int)greet.size() <= n) greet.resize(n + 1); greet[n].push_back(rest()); }
            else if (k == "ask") { std::string q = rest(); size_t p = q.find('|'); if (p != std::string::npos) ask.push_back({q.substr(0, p), q.substr(p + 1)}); }
            else if (k == "intro") intro.push_back(rest()); else if (k == "str") { is >> n; str[n] = rest(); } }
        fclose(f); return ok = !maps.empty() && !defs.empty(); }
};
static bool loadWorld(World& W, const std::string& dir) {
    FILE* f = fopen((dir + "/stage.txt").c_str(), "r"); if (!f) return false; W = World(); char l[512], t[256];
    while (fgets(l, sizeof l, f)) { float a, b; int x, y, g; Layer L;
        if (sscanf(l, "size %f %f", &a, &b) == 2) { W.w = int(a / T); W.h = int(b / T); W.f.assign(W.w * W.h, -1); }
        else if (sscanf(l, "layer %255s %f %f %f %f %f %f", t, &L.x, &L.y, &L.w, &L.h, &L.sx, &L.sy) == 7) { L.tex = t; W.layers.push_back(L); }
        else if (sscanf(l, "cell %d %d %d", &x, &y, &g) == 3 && x >= 0 && y >= 0 && x < W.w && y < W.h) W.f[y * W.w + x] = (signed char)g; }
    fclose(f); return true; }
static int today(long now) { time_t t = now; struct tm* m = localtime(&t); int off = m ? m->tm_hour * 3600 + m->tm_min * 60 + m->tm_sec : 0; return int((now - off + 43200) / 86400); }   // dia local
struct Body { float x = 0, y = 0, vx = 0, vy = 0; int dir = 1; bool ground = false; };

struct House {
    Data* D = nullptr; World W; std::string dir;
    // ---- gravado
    bool fresh = false;   // primeira visita (nao gravado): a Flora se apresenta
    bool started = false; int map = 0, stars = 0, seeds = 0, seedDay = 0, treeLv = 1, treePt = 0, waterDay = 0, fruitDay = 0, buff = 0, buffLv = 0, buffDay = 0, logs = 0, golds = 0; long logT = 0;
    std::map<int, int> bag; std::vector<Placed> put; std::vector<Guest> guests; std::vector<int> opened;   // opened: personagens ja habilitados
    // ---- textos do save (uma linha por assunto; versao antiga ignora)
    void save(FILE* f) const { if (!started) return;
        fprintf(f, "agit %d %d %d %d %d %d %d %d %d %d %d %d %d %ld\nagitbag", map, stars, seeds, seedDay, treeLv, treePt, waterDay, fruitDay, buff, buffLv, buffDay, logs, golds, logT); for (auto& b : bag) if (b.second > 0) fprintf(f, " %d %d", b.first, b.second);
        fprintf(f, "\nagitput"); for (auto& p : put) fprintf(f, " %d %d %d %d %ld", p.id, p.ox, p.oy, p.pot, p.t0);
        fprintf(f, "\nagitchar"); for (auto& g : guests) fprintf(f, " %d %d %d %d", g.ch, g.act, (int)g.x, (int)g.y); fprintf(f, "\nagitopen"); for (int c : opened) fprintf(f, " %d", c); fprintf(f, "\n"); }
    bool loadLine(const char* l) { if (strncmp(l, "agit", 4)) return false; std::istringstream is(l); std::string k; is >> k;
        if (k == "agit") { is >> map >> stars >> seeds >> seedDay >> treeLv >> treePt >> waterDay >> fruitDay >> buff >> buffLv >> buffDay >> logs >> golds >> logT; started = true; map = std::max(0, std::min(3, map)); treeLv = std::max(1, std::min(7, treeLv)); }
        else if (k == "agitbag") { bag.clear(); int a, b; while (is >> a >> b) bag[a] = b; } else if (k == "agitput") { put.clear(); Placed p; while (is >> p.id >> p.ox >> p.oy >> p.pot >> p.t0) put.push_back(p); }
        else if (k == "agitchar") { guests.clear(); Guest g; while (is >> g.ch >> g.act >> g.x >> g.y) guests.push_back(g); } else if (k == "agitopen") { opened.clear(); int c; while (is >> c) opened.push_back(c); } else return false; return true; }
    const Def* def(int id) const { auto i = D->defs.find(id); return i == D->defs.end() ? nullptr : &i->second; }
    bool open(Data& d, const std::string& root, long now) {
        D = &d; dir = root; if (!d.load(root)) return false;
        if (!started) { started = fresh = true; seeds = SEEDS; seedDay = today(now); bag[POT] = 1; bag[DUMMY] = 1; stars = 10; logT = now; }   // [EST] kit inicial: 1 vaso (a Flora fala dele na 1a visita), 1 espantalho e 10 estrelas
        put.erase(std::remove_if(put.begin(), put.end(), [&](const Placed& p) { return !def(p.id); }), put.end());
        if (!loadWorld(W, dir + "/map" + std::to_string(map))) return false; settle(nullptr); for (auto& p : put) p.fall = 0; tick(now); return true; }
    // ---- tempo real: sementes do dia, arvore, toras
    void tick(long now) { int d = today(now);
        if (d > seedDay) { seeds = std::min(SEEDS, seeds + SEEDS); seedDay = d; }
        if (waterDay && d - waterDay > 1) { int miss = d - waterDay - 1; waterDay = d - 1; while (miss-- > 0) { if (treePt > 0) treePt--; else if (treeLv > 1) { treeLv--; treePt = treeNeed() - 1; } } }   // um dia sem regar = encolhe [EST] 1 ponto por dia
        if (now < logT) logT = now; long n = (now - logT) / LOG_SECS; if (n > 0) { logs = (int)std::min<long>(MAX_LOG, logs + n); logT += n * LOG_SECS; } if (logs >= MAX_LOG) logT = now; }
    int treeNeed() const { return treeLv; }   // [EST] regas para passar do estagio n: n
    bool canWater(long now) const { return today(now) != waterDay; }
    bool water(long now) { if (!canWater(now)) return false; waterDay = today(now); if (treeLv >= 7) return false; if (++treePt >= treeNeed()) { treePt = 0; treeLv++; return true; } return false; }   // true = subiu
    const Fx* fruitToday(long now) const { auto& f = D->tree[treeLv].fruit; return f.empty() ? nullptr : &f[today(now) % f.size()]; }
    bool canFruit(long now) const { return treeLv >= 4 && fruitDay != today(now); }
    static int buffOf(const std::string& tex) { static const char* n[] = {"pink", "yellow", "red", "green", "violet", "rainbow", "gold"}; for (int i = 0; i < 7; i++) if (!tex.compare(0, strlen(n[i]), n[i])) return i + 1; return 0; }
    int takeFruit(long now) { if (!canFruit(now)) return 0; auto* f = fruitToday(now); if (!f) return 0; fruitDay = buffDay = today(now); buffLv = treeLv - 3; return buff = buffOf(f->n); }
    // bonus em vigor (BuffInfo): k 1 EXP 2 GP 3 ataque 4 reducao de dano 5 vida; fracao
    float bonus(int k, long now) const { static const float L[5] = {0, 0.10f, 0.15f, 0.20f, 0.25f}; if (!buff || buffDay != today(now)) return 0; if (buff <= 5) return buff == k ? L[std::max(0, std::min(4, buffLv))] : 0; if (buff == 6) return k >= 3 ? 0.5f : 0; return k <= 2 ? 0.10f : 0; }
    static const char* buffName(int b) { static const char* n[] = {"", "EXP", "GP", "Ataque", "Redução de dano", "Vida", "Ataque, defesa e vida", "EXP e GP"}; return n[b < 0 || b > 7 ? 0 : b]; }
    // ---- vaso
    int potState(const Placed& p, long now) const { return p.pot < 0 ? 0 : now - p.t0 >= PLANT[p.pot].min * 60 ? 2 : 1; }
    int potLeft(const Placed& p, long now) const { return std::max(0L, (PLANT[p.pot].min * 60 - (now - p.t0) + 59) / 60); }
    bool plant(Placed& p, int k, long now) { if (seeds < 1 || p.pot >= 0) return false; seeds--; p.pot = k; p.t0 = now; return true; }
    int harvest(Placed& p, bool perfect) { int s = PLANT[p.pot].stars; if (perfect) s += std::max(1, s / 2); stars += s; p.pot = -1; return s; }   // [EST] perfeito: +50%
    // ---- grade
    int owner(int x, int y, int skip = -1) const { for (int i = 0; i < (int)put.size(); i++) if (i != skip) for (auto& c : def(put[i].id)->cells) if (put[i].ox + c.x == x && put[i].oy + 1 + c.y == y) return i; return -1; }
    int floorRow(int x) const { for (int y = 0; y < W.h; y++) if (W.at(x, y) >= 0) return y; return W.h; }
    bool blocked(int x, int y, int skip = -1) const { return x < 0 || x >= W.w || y >= W.h || y < floorRow(x) || W.at(x, y) >= 0 || owner(x, y, skip) >= 0; }
    bool fits(const Def& d, int ox, int oy, int skip = -1) const { for (auto& c : d.cells) if (blocked(ox + c.x, oy + 1 + c.y, skip)) return false; return d.cells.empty() ? ox >= 0 && oy >= 2 && ox * T + d.w * 0.8f <= W.w * T && oy < W.h - 2 : true; }
    int count(int id) const { int n = 0; for (auto& p : put) n += p.id == id; return n; }
    // apoio logo abaixo da coluna: -2 mapa, >=0 objeto, -1 nada
    int support(int i) const { const Def& d = *def(put[i].id); int best = -1; for (auto& c : d.cells) { bool low = true; for (auto& e : d.cells) if (e.x == c.x && e.y < c.y) low = false; if (!low) continue; int x = put[i].ox + c.x, y = put[i].oy + c.y; if (int o = owner(x, y, i); o >= 0) best = o; else if (blocked(x, y, i)) return -2; } return best; }
    void toBag(int i) { if (put[i].pot >= 0) seeds = std::min(SEEDS, seeds + 1); bag[put[i].id]++; put.erase(put.begin() + i); }
    // objetos de contato caem ate apoiar; quem nao pode empilhar (ou caiu sobre um "so no topo") volta ao deposito
    void settle(std::vector<std::string>* back) {
        for (int guard = 0; guard < 400; guard++) { bool ch = false; std::vector<int> o(put.size()); for (int i = 0; i < (int)o.size(); i++) o[i] = i; std::sort(o.begin(), o.end(), [&](int a, int b) { return put[a].oy < put[b].oy; });
            for (int i : o) { const Def& d = *def(put[i].id); if (!d.contact || d.cells.empty()) continue; int s = support(i), n = 0; while (s == -1 && put[i].oy > 0 && n < 100) { put[i].oy--; n++; s = support(i); }
                if (n) { put[i].fall += n * T; ch = true; }
                if (s >= 0 && (!d.stack || def(put[s].id)->only)) { if (back) back->push_back(d.name); toBag(i); ch = true; break; } }
            if (!ch) break; } }
    // coloca do deposito; devolve o indice ou -1
    std::string why;
    int place(int id, int ox, int oy, std::vector<std::string>* back) { why.clear(); const Def* d = def(id); if (!d || bag[id] < 1) { why = "Sem esse objeto no depósito"; return -1; } if (!fits(*d, ox, oy)) { why = "Não cabe aqui"; return -1; }
        if (id == POT && count(POT) >= MAX_POT) { why = "Limite de " + std::to_string(MAX_POT) + " vasos na casa"; return -1; } if ((int)put.size() >= MAX_PLACED) { why = "A casa está cheia"; return -1; }
        bag[id]--; put.push_back({id, ox, oy}); size_t n = put.size(); settle(back); return put.size() == n ? (int)n - 1 : -2; }
    bool move(int i, int ox, int oy, std::vector<std::string>* back) { if (!fits(*def(put[i].id), ox, oy, i)) { why = "Não cabe aqui"; return false; } put[i].ox = ox; put[i].oy = oy; settle(back); return true; }
    void animFall(float dt) { for (auto& p : put) if (p.fall > 0) { p.vf += 0.0006f * 320 * 55 * 55 * dt; p.fall = std::max(0.f, p.fall - p.vf * dt); if (p.fall <= 0) p.vf = 0; } }   // 0,0006 u/quadro2
    int pick(int cx, int cy) const { int b = -1; for (int i = 0; i < (int)put.size(); i++) { const Def& d = *def(put[i].id); float x = (cx + 0.5f - put[i].ox) * 20, y = (cy + 0.5f - put[i].oy - 1) * 20; bool in = owner(cx, cy) == i; if (!in && d.cells.empty()) in = x >= 0 && y >= 0 && x < d.w && y < d.h; if (in && (b < 0 || d.layer >= def(put[b].id)->layer)) b = i; } return b; }
    // ---- loja: o preco vinha do servidor. [EST] pelo tamanho do objeto
    static bool forSale(const Def& d) { return d.id != LOG && d.id != BOOK; }
    int starPrice(const Def& d) const { return d.id == POT ? 10 : d.id == GOLDPOT ? 60 : 3 + (int)(d.w * d.h / 1600); }
    int gpPrice(const Def& d) const { return starPrice(d) * 500; }
    int vpPrice(const Def& d) const { return 100 + 10 * (int)(d.w * d.h / 1600); }
    std::string sell(int id) { if (id == POT || id == GOLDPOT) return D->str[9139]; if (bag[id] < 1) return "Guarde o objeto antes de vender"; bag[id]--; stars++; return ""; }   // regra do jogo: venda = 1 estrela
    bool changeMap(int m) { if (m == map) return false; World n; if (!loadWorld(n, dir + "/map" + std::to_string(m))) return false; for (auto& p : put) { bag[p.id]++; if (p.pot >= 0) seeds = std::min(SEEDS, seeds + 1); } put.clear(); guests.clear(); W = n; map = m; return true; }
    // ---- corpo do jogador na grade
    int foot(int x, int y) const { int m = W.at(x, y); if (m >= 0) return m; int o = owner(x, y); if (o < 0) return -1; for (auto& c : def(put[o].id)->cells) if (put[o].ox + c.x == x && put[o].oy + 1 + c.y == y) return c.f; return -1; }
    bool stand(int x, int y) const { int f = foot(x, y); if (f < 0 || (f & NO_ACT)) return false; int u = foot(x, y + 1); return u < 0 || (u & NO_ACT); }
    float groundAt(float x, float y) const { int c = int(x / T); for (int r = std::min(W.h - 1, int(y / T + 0.1f) - 1); r >= 0; r--) if (stand(c, r)) return (r + 1) * T; return -1; }
    bool canDrop(const Body& b) const { int c = int(b.x / T), r = int(b.y / T + 0.1f) - 1; int f = foot(c, r); return b.ground && f >= 0 && !(f & NO_DOWN) && groundAt(b.x, b.y - 4) > 0; }
    void step(Body& b, float dt, bool drop) const {
        if (drop && canDrop(b)) { b.y -= 3; b.vy = -176; b.ground = false; }
        int n = std::max(1, (int)std::ceil(std::max(std::fabs(b.vx), 1056.f) * dt / 6)); float h = dt / n;
        for (int i = 0; i < n; i++) { float nx = std::min(std::max(b.x + b.vx * h, 8.f), W.w * T - 8); int c0 = int(b.x / T), c1 = int(nx / T);
            if (c1 != c0) { int need = b.vx > 0 ? NO_LEFT : NO_RIGHT; bool wall = false; int r0 = int(b.y / T + 0.1f); for (int r = r0; r < r0 + 3; r++) { int f = W.at(c1, r); if (f >= 0 && (f & need)) wall = true; } if (wall) { nx = b.x; b.vx = 0; } }   // a parede barra quem vem do lado marcado
            b.x = nx; int c = int(b.x / T); float oy = b.y; b.vy = std::max(-528.f, b.vy - 1452.f * h); b.y += b.vy * h;
            if (b.vy > 0) { int r1 = int(b.y / T); if (r1 != int(oy / T)) { int f = W.at(c, r1); if (f >= 0 && (f & NO_UP)) { b.y = oy; b.vy = 0; } } b.ground = false; }
            else { float g = groundAt(b.x, oy + 0.5f); if (g >= 0 && b.y <= g) { b.y = g; b.vy = 0; b.ground = true; } else b.ground = false; if (b.y < T) { b.y = groundAt(b.x, W.h * T); b.vy = 0; b.ground = true; } } } }
};
// medidor da colheita: 12..131, 87..113 = perfeito; quanto mais raro, mais rapido
struct Gauge { bool on = false; float v = 12, spd = 0; int pot = -1; void start(int p, int roll) { on = true; pot = p; v = 12; int s = roll < 40 ? 4 : roll < 70 ? 3 : roll < 90 ? 2 : 1; spd = 119.f / s; } bool tick(float dt) { v += spd * dt; return v >= 131; } bool perfect() const { return v >= 87 && v <= 113; } };
}
