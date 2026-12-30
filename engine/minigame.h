// minigame.h - minijogos offline: Baloes, Barris, Balao d'Agua e Pedra-Papel-Tesoura.
// Regras, padroes, tempos e layout vem de converted/minigame/minigame.txt (tools/minigame_export.py, a partir dos arquivos do usuario).
// Logica (Arena, Water, Rps) nao depende de video/som: roda em passos de 1/55 s e devolve eventos. App = menu + telas: update(dt, entradas) e drawList() (o que desenhar, em ordem).
// O que nao existe nos dados nem no executavel esta em linhas `K est ...` do minigame.txt e marcado [EST].
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace minigame {
static const float TICK = 1.f / 55.f;

struct Rng {   // xorshift: mesma semente = mesma partida (testes)
    uint32_t s = 0x9E3779B9u;
    explicit Rng(uint32_t seed = 0) { if (seed) s = seed; }
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    int below(int n) { return n > 0 ? (int)(next() % (uint32_t)n) : 0; }
    float range(float a, float b) { return a + (b - a) * (next() % 10000) / 9999.f; }
};

// curvas 6 e 9 do KGCMath dos scripts
static inline float curve6(float x) { return sinf(6.2831853f * x); }
static inline float curve9(float x) { return sinf(6.2831853f * x) * cosf(0.9f * x) * cosf(2.1f * x); }

// ------------------------------------------------------------------ dados
struct Spawn { float t = 0; int pos = 0, kind = 0; float spd = 0; };
struct Line { enum K { TEXT, LEVEL, MUSIC, PATTERN } k = TEXT; std::string s; std::vector<std::string> pats; };
struct Target { float speed = 1; int score = 5; float period = 1, reset = 1; };
struct Uv { float u = 0, v = 0, w = 0, h = 0; bool on = false; };
struct Node { std::string path, tex; float x = 0, y = 0, w = 0, h = 0; bool vis = true; Uv d, h_, a, s; };

struct Data {
    std::map<std::string, std::map<std::string, float>> k;
    std::map<std::string, std::map<std::string, std::vector<Spawn>>> pat;
    std::map<std::string, std::vector<Line>> line;
    std::map<std::string, std::vector<std::vector<std::pair<float, bool>>>> foot;   // coluna -> (altura, nao desce)
    std::vector<Target> targets;
    std::map<std::string, std::vector<Node>> nodes;
    std::map<std::string, std::string> snd, mus;
    bool ok = false;

    float num(const std::string& g, const std::string& n, float def) const {
        auto a = k.find(g); if (a == k.end()) return def; auto b = a->second.find(n); return b == a->second.end() ? def : b->second; }
    float est(const std::string& n, float def) const { return num("est", n, def); }
    const Node* node(const std::string& scr, const std::string& tail, int nth = 0) const {   // busca pelo fim do caminho
        auto i = nodes.find(scr); if (i == nodes.end()) return nullptr;
        for (auto& n : i->second) if (n.path.size() >= tail.size() && !n.path.compare(n.path.size() - tail.size(), tail.size(), tail) && !nth--) return &n;
        return nullptr; }

    bool load(const std::string& dir) {
        std::ifstream f(dir + "/minigame.txt"); std::string l; *this = Data();
        while (std::getline(f, l)) {
            std::istringstream s(l); std::string c, g; s >> c >> g;
            if (c == "K") { std::string n; float v = 0; s >> n >> v; k[g][n] = v; }
            else if (c == "P") { std::string n; Spawn p; s >> n >> p.t >> p.pos >> p.kind >> p.spd; pat[g][n].push_back(p); }
            else if (c == "L") { Line q; std::string t; s >> t; q.k = t == "text" ? Line::TEXT : t == "level" ? Line::LEVEL : t == "music" ? Line::MUSIC : Line::PATTERN;
                if (q.k == Line::PATTERN) { while (s >> t) q.pats.push_back(t); } else { std::getline(s, q.s); while (!q.s.empty() && q.s[0] == ' ') q.s.erase(0, 1); }
                line[g].push_back(q); }
            else if (c == "F") { int col = 0, row = 0, lock = 0; s >> col >> row >> lock; auto& v = foot[g]; if ((int)v.size() <= col) v.resize(col + 1); v[col].push_back({row * 0.05f + 0.07f, lock != 0}); }
            else if (c == "G") { int type; Target t; s >> type >> t.speed >> t.score >> t.period >> t.reset; targets.push_back(t); }
            else if (c == "S") { std::string w; s >> w; snd[g] = w; }
            else if (c == "M") { std::string w; s >> w; mus[g] = w; }
            else if (c == "N") { Node n; int vis = 1; s >> n.path >> n.tex >> n.x >> n.y >> n.w >> n.h >> vis; n.vis = vis != 0; std::string e;
                while (s >> e) { Uv q; s >> q.u >> q.v >> q.w >> q.h; q.on = true; (e == "d" ? n.d : e == "h" ? n.h_ : e == "a" ? n.a : n.s) = q; }
                nodes[g].push_back(n); }
        }
        return ok = !line["balloon"].empty() && !line["tree"].empty() && targets.size() == 5; }
};

struct Ev { enum K { SFX, FX, TEXT, MUSIC } k = SFX; std::string s; float x = 0, y = 0; };
struct Pad { bool left = false, right = false, up = false, down = false; bool aHit = false, bHit = false, leftHit = false, rightHit = false, upHit = false, downHit = false;
    void clearHits() { aHit = bHit = leftHit = rightHit = upHit = downHit = false; } };

// ------------------------------------------------------------------ Baloes e Barris (mesma linha do tempo, objetos diferentes)
// Unidades do jogo: mapa 2.75 x 2, y para cima, velocidade por passo.
struct Hero { float x = 1.3f, y = 0.3f, vy = 0; int dir = 1, atk = -1, hurt = 0, serial = 0; bool ground = false, run = false; float hp = 1, mp = 0; const char* anim() const { return hurt > 0 ? "down" : atk >= 0 ? "attack" : !ground ? "jump" : run ? "run" : "wait"; } };

struct Obj {
    enum St { START, DELAY, FALL, LANDED, FLOAT_TOP, FLOAT_LEFT, FLOAT_RIGHT, STAR_LEFT, STAR_RIGHT, BREAK, BOOM, GONE } st = START;
    float x = 0, y = 0, vx = 0, vy = 0, g = 0, sx = 0.3f, sy = 0.3f, speed = 0;   // canto inferior esquerdo
    int kind = 0, pos = 0, frame = 0, age = 0, delay = 0, fuse = 0, hits = 0, tex = 0, seen = 0; bool slow = false, warn = false, solid = false;
};

struct Arena {
    const Data* D = nullptr; std::string game; bool tree = false; Rng rng; Hero hero; std::vector<Obj> objs; std::vector<Ev> ev;
    int intro = 0, slot = 0, sel = 0, clock = 0, level = 1, score = 0, star = 0; bool over = false; float mapW = 2.75f;

    float K(const char* n, float d) const { return D->num(game, n, d); }
    void start(const Data& d, bool isTree, uint32_t seed) {
        D = &d; tree = isTree; game = tree ? "tree" : "balloon"; rng = Rng(seed); hero = Hero(); hero.hp = d.est("hpMax", 1); objs.clear(); ev.clear();
        intro = slot = clock = score = star = 0; level = 1; over = false; pick(); }
    const std::vector<Line>& lines() const { return D->line.at(game); }
    void pick() { if (slot < (int)lines().size() && lines()[slot].k == Line::PATTERN) sel = rng.below((int)lines()[slot].pats.size()); }
    void emit(Ev::K k, const std::string& s, float x = 0, float y = 0) { ev.push_back({k, s, x, y}); }
    void sound(const char* n) { emit(Ev::SFX, std::to_string((int)K(n, 0))); }
    bool star3(const Obj& o) const { return o.kind == (int)(tree ? K("STAR_TREE", 1) : K("STAR_BALLOON", 3)); }

    // caixa que recebe golpe: barril inteiro; balao so o corpo, por tamanho
    void bound(const Obj& o, float& x0, float& y0, float& x1, float& y1) const {
        static const float S[4] = {0.25f, 0.16f, 0.12f, 0.2f}, GX[4] = {0.03f, 0.07f, 0.09f, 0.05f}, GY[4] = {0.08f, 0.15f, 0.13f, 0.1f};
        int k = std::max(0, std::min(3, o.kind)); if (tree) { x0 = o.x; y0 = o.y; x1 = o.x + 0.3f; y1 = o.y + 0.3f; } else { x0 = o.x + GX[k]; y0 = o.y + GY[k]; x1 = x0 + S[k]; y1 = y0 + S[k]; } }

    float floorBelow(float x, float from, float to) const {   // piso cruzado na descida; -1 = nenhum
        auto i = D->foot.find(game); if (i == D->foot.end() || i->second.empty()) return from >= 0.12f && to <= 0.12f ? 0.12f : -1;
        int c = std::max(0, std::min((int)i->second.size() - 1, (int)(x / 0.05f))); float b = -1; for (auto& f : i->second[c]) if (f.first <= from + 1e-4f && f.first >= to && f.first > b) b = f.first; return b; }
    bool lockedFloor(float x, float y) const { auto i = D->foot.find(game); if (i == D->foot.end() || i->second.empty()) return true; int c = std::max(0, std::min((int)i->second.size() - 1, (int)(x / 0.05f))); for (auto& f : i->second[c]) if (fabsf(f.first - y) < 0.01f) return f.second; return true; }

    void spawn(const Spawn& p) {
        Obj o; o.kind = p.kind; o.speed = p.spd;
        if (tree) { if (p.kind < 0) return;   // tipo com nome errado no script: o jogo tambem nao solta nada
            o.pos = std::max(1, std::min(15, p.pos)); o.tex = p.kind == (int)K("BOOM_TREE", 0) ? 0 : p.kind == (int)K("BOOM2_TREE", 2) ? 1 : 2; o.fuse = (int)(55 * K("TreeBoomTime", 5)); o.delay = (int)(55 * K("TreeDropDelayTime", 0.6f)); }
        else { o.pos = std::max(0, std::min(2, p.pos)); o.kind = std::max(0, std::min(3, p.kind)); o.tex = o.kind == 3 ? 9 : 3 * rng.below(3) + o.kind; o.frame = rng.below(100000) + 1; }
        objs.push_back(o); }

    static float rowFoot(int pos) { return pos <= 5 ? 0.82f : pos <= 10 ? 0.47f : 0.12f; }
    static float rowCrash(int pos) { return pos <= 5 ? 1.f : pos <= 10 ? 0.6f : 0.2f; }

    void begin(Obj& o) {
        if (tree) { float w = K("Minigame_RangeWidth", 0.48f); int c = (o.pos - 1) % 5; o.x = rng.range(w * c, w * (c + 1)); o.y = 2.04f; o.st = Obj::DELAY; emit(Ev::FX, "Jump_Zone_effect01", o.x + 0.15f, rowFoot(o.pos)); return; }
        bool s = star3(o); if (s && o.pos == 1) o.pos = 0;
        o.y = o.pos == 1 ? 2.2f : rng.range(1, 2); o.x = o.pos == 0 ? -0.2f : o.pos == 2 ? 2.55f : o.x; o.vy = s ? 0 : o.speed; o.vx = o.pos == 1 ? 0 : (o.pos == 0 ? 1 : -1) * (s ? 0.003f : 0.001f);
        o.st = s ? (o.pos == 0 ? Obj::STAR_LEFT : Obj::STAR_RIGHT) : o.pos == 1 ? Obj::FLOAT_TOP : o.pos == 0 ? Obj::FLOAT_LEFT : Obj::FLOAT_RIGHT; }

    void timeline() {
        auto& L = lines(); if (slot >= (int)L.size()) return; clock++; const Line& l = L[slot]; bool done = true;
        if (l.k == Line::PATTERN) { auto& ps = D->pat.at(game); auto i = ps.find(l.pats.empty() ? "" : l.pats[sel]);
            if (i != ps.end()) for (auto& p : i->second) { float t = p.t * 55; if (t <= clock && t + 1 > clock) spawn(p); if (t + 1 >= clock) done = false; } }
        else if (l.k == Line::TEXT) emit(Ev::TEXT, l.s); else if (l.k == Line::MUSIC) emit(Ev::MUSIC, l.s); else level = atoi(l.s.c_str());
        if (done) { if (slot + 1 < (int)L.size()) slot++; clock = 0; pick(); } }   // acabou a lista: repete a ultima entrada

    void starEffect() {
        if (rng.below(2) == 0) { for (auto& o : objs) if (o.st != Obj::GONE) o.st = Obj::BREAK; }   // limpa a tela
        else star = (int)(K("EffectSlowTime", 10) * 55); }
    void slowTick() {
        if (star <= 0) return; bool end = --star == 0;
        for (auto& o : objs) {
            if (tree) { if (o.st == Obj::FALL || o.st == Obj::LANDED) o.g = end ? -0.001f : -0.00045f; if (!end && star % 2 == 0 && o.st == Obj::LANDED) { o.age--; o.fuse++; } }
            else if (end) { if (o.slow) { o.vy *= 5; o.slow = false; } }
            else { if (!o.slow && o.st != Obj::START) { o.vy /= 5; o.slow = true; } if (star % 4 == 0 && o.st >= Obj::FLOAT_TOP && o.st <= Obj::FLOAT_RIGHT) o.frame -= 3; } } }

    void hurt(float dhp) { hero.hp = std::max(0.f, hero.hp + dhp); if (hero.hp <= 0) { hero.hurt = (int)D->est("hurtTicks", 60); over = true; } }

    void moveHero(const Pad& p) {
        Hero& h = hero; h.run = false; if (h.hurt > 0) h.hurt--;
        bool free = h.hurt <= 0; int len = (int)D->est("atkTicks", 22);
        if (h.atk >= 0 && ++h.atk >= len) h.atk = -1;
        if (free && p.aHit && h.atk < 0) { h.atk = 0; h.serial++; }
        if (free && (h.atk < 0 || !h.ground)) { int d = (int)p.right - (int)p.left; if (d) { h.dir = d; h.x += d * D->est("heroRun", 0.010f); h.run = true; } }
        h.x = std::max(0.06f, std::min(mapW - 0.06f, h.x));
        if (free && h.ground && h.atk < 0) { if (p.upHit) { h.vy = D->est("heroJump", 0.0325f); h.ground = false; } else if (p.downHit && !lockedFloor(h.x, h.y)) { h.y -= 0.01f; h.vy = 0; h.ground = false; } }
        if (h.ground && floorBelow(h.x, h.y + 0.001f, h.y - 0.002f) < 0) { h.ground = false; h.vy = 0; }
        if (!h.ground) { float ny = h.y + h.vy, f = h.vy <= 0 ? floorBelow(h.x, h.y, ny) : -1; h.vy -= D->est("heroGravity", 0.0015f); if (f >= 0) { h.y = f; h.vy = 0; h.ground = true; } else h.y = ny; }
        if (h.y < 0.12f) { h.y = 0.12f; h.vy = 0; h.ground = true; } }

    void hits(Obj& o) {
        if (hero.atk < (int)D->est("atkFrom", 5) || hero.atk > (int)D->est("atkTo", 14) || o.seen == hero.serial) return;
        float x0, y0, x1, y1; bound(o, x0, y0, x1, y1); float r = D->est("atkReach", 0.3f), a = hero.dir > 0 ? hero.x - 0.04f : hero.x - r, b = hero.dir > 0 ? hero.x + r : hero.x + 0.04f;
        if (b < x0 || a > x1 || hero.y + D->est("atkHigh", 0.36f) < y0 || hero.y > y1) return;
        o.seen = hero.serial; o.hits++; int need = tree && o.kind == (int)K("BOOM2_TREE", 2) ? 2 : 1; if (o.hits < need) { sound("snd_Break2"); return; }
        o.st = Obj::BREAK; if (star3(o)) starEffect(); }

    bool pushes(Obj& o) {   // barril ocupa espaco: empurra o heroi para a borda mais proxima
        if (hero.y >= o.y + 0.3f * 0.9f || o.y > hero.y + 0.02f || hero.x <= o.x || hero.x >= o.x + 0.3f) return false;
        hero.x = hero.x >= o.x + 0.15f ? o.x + 0.3f : o.x; hero.x = std::max(0.06f, std::min(mapW - 0.06f, hero.x)); return true; }

    void physics(Obj& o) {
        o.x += o.vx; float ny = o.y + o.vy;
        if (o.solid && o.vy < 0) { float f = rowFoot(o.pos); if (ny <= f) { ny = f; o.vy = 0.2f * -o.vy; if (o.vy < fabsf(o.g)) o.vy = 0; if (o.st == Obj::FALL) { emit(Ev::FX, "tomb_hand_up_04", o.x + 0.15f, f + 0.15f); o.st = Obj::LANDED; } o.y = ny; return; } }
        o.y = ny; if (o.g != 0 && !(o.st == Obj::LANDED && o.vy == 0)) o.vy += o.g; }

    void think(Obj& o) {
        o.age++; float f9, s6;
        switch (o.st) {
        case Obj::START: begin(o); o.age = 0; break;
        case Obj::DELAY: if (--o.delay < 0) { o.g = star > 0 ? -0.00045f : -0.001f; o.st = Obj::FALL; } break;
        case Obj::FALL: if (o.y < rowCrash(o.pos)) o.solid = true; if (pushes(o) && hero.hurt <= 0) hero.hurt = (int)D->est("hurtTicks", 60); hits(o); break;
        case Obj::LANDED: { if (--o.fuse < 0) { o.st = Obj::BOOM; break; } if (o.age < 0) o.age = 0; int total = (int)(K("TreeBoomTime", 5) * 55), a = total - o.fuse;
            float s = curve6(a * (float)a * 0.0002f); if (a % 7 == 0) { float q = a / (float)total; emit(Ev::FX, "BombFreshOneTime", o.x + 0.25f - q * 0.1f, o.y + 0.28f - q * q * q * 0.06f); }
            if (a > 165) { o.sx = 0.3f + s * 0.01f; o.sy = 0.3f - s * 0.01f; o.warn = s > 0; } pushes(o); hits(o); break; }
        case Obj::FLOAT_TOP: f9 = curve9(o.frame * 0.0005f); s6 = curve6(o.frame * 0.0001f); o.x = ((f9 + s6) * 0.5f + 0.9f) * mapW * 0.5f; o.frame++; air(o); break;
        case Obj::FLOAT_LEFT: o.x += fabsf(curve9(o.frame * 0.0005f)) * 0.003f; o.frame += 2; air(o); break;
        case Obj::FLOAT_RIGHT: o.x -= fabsf(curve9(o.frame * 0.0005f)) * 0.003f; o.frame += 2; air(o); break;
        case Obj::STAR_LEFT: o.y = curve9(o.frame * 0.0001f) * 0.001f + 1.3f; o.frame += 2; if (o.x > mapW + 0.1f) o.st = Obj::GONE; else hits(o); break;
        case Obj::STAR_RIGHT: o.y = curve9(o.frame * 0.002f) * 0.1f + 1.3f; o.frame += 2; if (o.x < -0.4f) o.st = Obj::GONE; else hits(o); break;
        default: break; }
        if (o.st == Obj::BREAK) { float cx = o.x + 0.15f, cy = o.y + 0.15f + (tree ? 0 : 0.05f); if (tree) emit(Ev::FX, "Treebomb_chop01", cx, cy); for (int i = 1; i <= 4; i++) emit(Ev::FX, "Balloon_boom0" + std::to_string(i), cx, cy);
            hero.mp = std::min(3.f, hero.mp + K(tree ? "TreeBoomChangeMP" : "BalloonBreakChangeMP", 0.1f)); score = std::min(1000, score + 1); sound(tree && o.kind == (int)K("BOOM2_TREE", 2) ? "snd_Break2" : "snd_Break"); o.st = Obj::GONE; }
        else if (o.st == Obj::BOOM) { emit(Ev::FX, "BombMon_boom01", o.x + 0.15f, o.y + 0.15f); if (!(tree && star3(o))) hurt(K(tree ? "TreeBoomChangeHP" : "BalloonBoomChangeHP", -0.4f)); sound("snd_Boom"); o.st = Obj::GONE; } }
    void air(Obj& o) { o.warn = o.y < 0.4f && curve6(o.age * 0.06f) > 0; if (o.y < 0) o.st = Obj::BOOM; else hits(o); }

    void step(const Pad& p) {
        if (over) return;
        if (intro < 300) { if (intro == 0) emit(Ev::TEXT, "READY"); if (p.aHit && intro < 200) intro = 199; if (++intro == 200) emit(Ev::TEXT, "START"); moveHero(Pad()); return; }
        moveHero(p); timeline(); slowTick(); for (size_t i = 0; i < objs.size(); i++) { physics(objs[i]); think(objs[i]); }
        objs.erase(std::remove_if(objs.begin(), objs.end(), [](const Obj& o) { return o.st == Obj::GONE; }), objs.end()); }
};

// ------------------------------------------------------------------ Balao d'Agua (coordenadas do dialogo 536x480)
struct Water {
    const Data* D = nullptr; Rng rng; std::vector<Ev> ev; enum St { AIM, FLY, SPLASH } st = AIM;
    float px = 188, bx = 0, by = -1000, bstep = 0, tx[5] = {0}, ty[5] = {0}, tw[5] = {0}, v[3] = {0}; int ts[5] = {0}, tc[5] = {0}, hop[2] = {0}, tick = 0, wait = 0, bombs = 0, score = 0, last = 0, lastHits = 0; bool over = false;
    static float slotX(int i) { return 53.f + 40.f * i; }
    float scope() const { return px + 46; }   // centro da mira = centro do lancador
    void start(const Data& d, uint32_t seed) {
        D = &d; rng = Rng(seed); ev.clear(); st = AIM; px = 188; by = -1000; tick = wait = score = last = lastHits = 0; over = false; bombs = (int)d.est("waterBombs", 10);
        int s[6] = {0, 2, 4, 6, 8, 10}; for (int i = 5; i > 0; i--) std::swap(s[i], s[rng.below(i + 1)]);
        for (int i = 0; i < 5; i++) { const Node* n = d.node("water", "char_target0" + std::to_string(i)); tx[i] = slotX(s[i]); ty[i] = n ? n->y - 159 : 100; tw[i] = n ? n->w : 40; ts[i] = tc[i] = 0; }
        for (int i = 0; i < 3; i++) v[i] = d.targets[i].speed * (rng.below(2) ? 1 : -1); hop[0] = hop[1] = 0; }
    void explode() {
        float a = bx, b = bx + D->num("water", "WaterBombRange", 20) * 2; int n = 0, sum = 0;
        for (int i = 0; i < 5; i++) if (!ts[i] && tx[i] <= b && tx[i] + tw[i] >= a) { n++; sum += D->targets[i].score; ts[i] = 1; tc[i] = 0; }
        if (n > 1) sum *= 2; score += sum; last = sum; lastHits = n; st = SPLASH; wait = 0; by = -1000;
        ev.push_back({Ev::SFX, "songkran_3"}); ev.push_back({Ev::SFX, n > 1 ? "songkran_6" : n ? "songkran_5" : "songkran_4"}); }
    void step(const Pad& p) {
        if (over) return; tick++;
        if (st == FLY) { bx += bstep; by -= D->num("water", "WaterBombFylingSpeed", 10); if (by < 130) explode(); }
        else if (st == SPLASH && ++wait > 55) { st = AIM; if (bombs <= 0) { over = true; return; } }
        for (int i = 0; i < 5; i++) if (ts[i] && ++tc[i] >= (int)(D->targets[i].reset * 55)) { ts[i] = tc[i] = 0; if (i > 2) hop[i - 3] = (int)(D->targets[i].period * 55); }   // volta e ja pula de lugar
        for (int i = 0; i < 3; i++) if (!ts[i]) { tx[i] += v[i]; if (tx[i] < 53) { tx[i] = 53; v[i] = fabsf(v[i]); } else if (tx[i] > 453) { tx[i] = 453; v[i] = -fabsf(v[i]); } }
        if (!ts[3] && ++hop[0] >= (int)(D->targets[3].period * 55)) { hop[0] = 0; tx[3] = slotX(rng.below(11)); }
        if (!ts[4] && ++hop[1] >= (int)(D->targets[4].period * 55)) { hop[1] = 0; tx[4] += tx[4] - 40 < 53 ? 40 : tx[4] + 40 > 453 ? -40 : rng.below(2) ? 40 : -40; }
        float s = D->num("water", "PlayerMoveSpeed", 3); if (p.right) px = std::min(420.f, px + s); if (p.left) px = std::max(23.f, px - s);
        if (p.aHit && st == AIM && bombs > 0) { bombs--; st = FLY; bx = px + 67; by = 271; float land = scope() - D->num("water", "WaterBombRange", 20); bstep = (land - bx) / 15; ev.push_back({Ev::SFX, "songkran_2"}); } }
};

// ------------------------------------------------------------------ Pedra, Papel e Tesoura (1 tesoura, 2 pedra, 3 papel, 4 sorteia)
// Na arte @br as mesmas figuras sao 1 fogo, 2 agua, 3 madeira: 2 vence 1, 1 vence 3, 3 vence 2 vale nas duas artes.
// Os recortes dos dois primeiros botoes estao trocados em relacao as figuras (nas artes @br e @us); pick() faz o botao valer o que ele mostra.
struct Rps {
    const Data* D = nullptr; Rng rng; std::vector<Ev> ev; enum St { INFO, CHOOSE, SPIN, SHOW, LOST } st = INFO; enum Res { LOSE = 0, WIN = 1, DRAW = 2 };
    int boss = 0, bosses = 5, sets = 0, turns = 3, redo = 3, mine = 0, his = 0, res = -1, hand = 0, div = 0, count = 0, tick = 0, cur = 0, gp = 0; bool answered = false, over = false;
    static int pick(int button) { static const int V[4] = {2, 1, 3, 4}; return V[button & 3]; }
    static int judge(int a, int b) { return a == b ? DRAW : (a == 1 && b == 3) || (a == 2 && b == 1) || (a == 3 && b == 2) ? WIN : LOSE; }
    void start(const Data& d, uint32_t seed) { D = &d; rng = Rng(seed); ev.clear(); st = INFO; boss = sets = gp = cur = 0; over = false; res = -1; bosses = (int)d.est("rpsBosses", 5); turns = (int)d.est("rpsTurns", 3); redo = (int)d.est("rpsRedo", 3); }
    void choose(int m) {   // no original o servidor decide o resultado; aqui a mao do rival e sorteada, 1/3 cada [EST]
        mine = m == 4 ? rng.below(3) + 1 : m; his = rng.below(3) + 1; res = judge(mine, his); st = SPIN; tick = 0; div = (int)D->est("rpsDiv", 6); count = 7; answered = true; }
    void begin(bool newTurn) { if (newTurn) { turns--; boss = 0; } st = CHOOSE; cur = 0; res = -1; }
    void step(const Pad& p) {
        if (over) return; tick++; int n = st == INFO ? 1 : st == LOST ? 2 : 4; if (p.leftHit) cur = (cur + n - 1) % n; if (p.rightHit) cur = (cur + 1) % n;
        switch (st) {
        case INFO: if (p.aHit) { if (turns > 0) begin(true); else over = true; } break;
        case CHOOSE: if (p.aHit) choose(pick(cur)); break;
        case SPIN: hand = (hand + 1) % 3; if (tick % div) { hand = (hand + 2) % 3; break; }   // troca a cada `div` passos e acelera ate 2
            count--; if (count < 1) { if (answered) { if (div < 3) { count = 30; answered = false; } else { div--; count = 7; } } else { st = SHOW; count = 60; hand = his - 1; if (res == WIN) ev.push_back({Ev::SFX, "GwibawiboMinigame_RPC_Win"}); } } break;
        case SHOW: if (--count > 0) break;
            if (res == DRAW) { st = CHOOSE; break; }
            if (res == LOSE) { st = LOST; cur = redo > 0 ? 0 : 1; break; }
            gp += (int)D->est("gpBoss", 150) * (boss + 1); if (++boss >= bosses) { sets++; gp += (int)D->est("gpSet", 1000); finish(); } else begin(false); break;
        case LOST: if (!p.aHit) break; if (cur == 0) { if (redo > 0) { redo--; begin(false); } } else finish(); break; } }
    void finish() { cur = 0; res = -1; if (turns > 0) { boss = 0; st = INFO; } else over = true; }
};

// ------------------------------------------------------------------ apresentacao (640x480, y para baixo)
struct Gfx {
    std::function<void(const std::string& tex, float u, float v, float w, float h, float x, float y, float sw, float sh, float a, uint32_t tint)> spr;   // tex = nome em converted/minigame; w <= 0: imagem toda
    std::function<void(const std::string& s, float x, float y, float px, uint32_t rgb, int align)> text;                                                // y = topo; 0 esq, 1 centro, 2 dir
    std::function<void(float x, float y, float w, float h, uint32_t rgb, float a)> rect;
    std::function<void(const std::string& wav, float vol)> sfx; std::function<void(const std::string& mp3)> bgm;                                        // wav em converted/minigame; "" para a musica
    std::function<void(const std::string& fx, float x, float y)> fx;                                                                                    // particula do jogo pelo nome (opcional)
    std::function<void(int charId, float x, float feetY, float pxPerUnit, int dir, const char* anim, int animTick)> hero;                               // sem isto, Baloes e Barris ficam bloqueados
};

// Um elemento da tela: SPRITE usa s = textura e u,v,w,h = quadro em texels (w <= 0: imagem toda); x,y,sw,sh = destino.
struct Draw { enum K { SPRITE, TEXT, RECT, HERO } k = SPRITE; std::string s; float u = 0, v = 0, w = 0, h = 0, x = 0, y = 0, sw = 0, sh = 0, a = 1; uint32_t rgb = 0xffffff; int n = 0, dir = 1, tick = 0; };   // TEXT: sh = altura, n = alinhamento | HERO: s = anim, n = personagem, y = pes, sh = px por unidade

struct App {
    enum Game { BALLOON, TREE, WATER, RPS, N_GAME }; enum St { MENU, PLAY, RESULT } st = MENU;
    Data D; Gfx G; Arena ar; Water wa; Rps rp; int cur = 0, game = 0, score = 0, reward = 0, best[N_GAME] = {0}, banT = 0, popT = 0, frame = 0; bool record = false; std::string ban; float acc = 0; Pad pend; uint32_t seed = 1; int pendingGp = 0; bool heroReady = false;   // o jogo liga heroReady quando sabe desenhar Draw::HERO
    std::vector<Draw> list;

    bool open(const std::string& dir, uint32_t sd) { if (!D.ok && !D.load(dir)) return false; seed = sd | 1; st = MENU; acc = 0; pend = Pad(); return true; }
    bool locked(int g) const { return (g == BALLOON || g == TREE) && !heroReady && !G.hero; }
    int takeGp() { int g = pendingGp; pendingGp = 0; return g; }   // o jogo soma isto no GP do jogador e salva
    std::string save() const { std::ostringstream s; for (int b : best) s << b << ' '; return s.str(); }
    void restore(const std::string& t) { std::istringstream s(t); for (int& b : best) if (!(s >> b)) b = 0; }
    const char* name(int g) const { static const char* N[] = {"Balões", "Barris", "Balão d'Água", "Pedra, Papel e Tesoura", "Batalha Elemental"}; return N[g == RPS && D.est("rpsElement", 0) > 0 ? 4 : g]; }

    void play(int g) { game = g; st = PLAY; banT = popT = 0; seed = seed * 1664525u + 1013904223u; if (g == WATER) wa.start(D, seed | 1); else if (g == RPS) rp.start(D, seed | 1); else ar.start(D, g == TREE, seed | 1); }
    void finish() {
        score = game == WATER ? wa.score : game == RPS ? rp.sets * rp.bosses + rp.boss : ar.score; reward = game == RPS ? rp.gp : score * (int)D.est(game == WATER ? "gpWater" : game == TREE ? "gpTree" : "gpBalloon", 20);
        record = score > best[game]; best[game] = std::max(best[game], score); pendingGp += reward; st = RESULT; music("GC_BGM_MINIGAME_RESULT"); }
    void music(const std::string& id) { if (!G.bgm) return; auto i = D.mus.find(id); G.bgm(i == D.mus.end() ? "" : i->second); }
    float camX() const { return std::max(0.f, std::min(ar.mapW - 2, ar.hero.x - 1)); }
    float camY() const { return std::max(0.f, std::min(0.5f, ar.hero.y - 0.5f)); }
    void drain(std::vector<Ev>& e) {
        for (auto& q : e) { if (q.k == Ev::SFX) { auto i = D.snd.find(q.s); if (i != D.snd.end() && G.sfx) G.sfx(i->second, 1); } else if (q.k == Ev::MUSIC) music(q.s); else if (q.k == Ev::TEXT) { ban = q.s; banT = 90; } else if (G.fx) G.fx(q.s, (q.x - camX()) * 320, 480 - (q.y - camY()) * 320); }
        e.clear(); }

    const std::vector<Draw>& drawList() {   // monta a tela atual sem desenhar nada
        list.clear(); Gfx keep = G; auto add = [this](Draw::K k, const std::string& s) -> Draw& { list.push_back(Draw()); list.back().k = k; list.back().s = s; return list.back(); };
        G.spr = [add](const std::string& t, float u, float v, float w, float h, float x, float y, float sw, float sh, float a, uint32_t c) { Draw& d = add(Draw::SPRITE, t); d.u = u; d.v = v; d.w = w; d.h = h; d.x = x; d.y = y; d.sw = sw; d.sh = sh; d.a = a; d.rgb = c; };
        G.text = [add](const std::string& s, float x, float y, float px, uint32_t c, int al) { Draw& d = add(Draw::TEXT, s); d.x = x; d.y = y; d.sh = px; d.rgb = c; d.n = al; };
        G.rect = [add](float x, float y, float w, float h, uint32_t c, float a) { Draw& d = add(Draw::RECT, ""); d.x = x; d.y = y; d.sw = w; d.sh = h; d.rgb = c; d.a = a; };
        if (heroReady) G.hero = [add](int id, float x, float y, float scale, int dir, const char* an, int tk) { Draw& d = add(Draw::HERO, an); d.x = x; d.y = y; d.sh = scale; d.n = id; d.dir = dir; d.tick = tk; };
        draw(); G = keep; return list; }

    // false = sair para a tela anterior
    bool update(float dt, const Pad& p) {
        pend.left = p.left; pend.right = p.right; pend.up = p.up; pend.down = p.down; pend.aHit |= p.aHit; pend.bHit |= p.bHit; pend.leftHit |= p.leftHit; pend.rightHit |= p.rightHit; pend.upHit |= p.upHit; pend.downHit |= p.downHit;
        acc = std::min(acc + dt, 0.2f);
        while (acc >= TICK) { acc -= TICK; if (!tick(pend)) return false; pend.clearHits(); }
        return true; }
    bool tick(const Pad& p) {
        frame++; if (banT > 0) banT--; if (popT > 0) popT--;
        if (st == MENU) { if (p.bHit) return false; if (p.leftHit) cur ^= 1; if (p.rightHit) cur ^= 1; if (p.upHit || p.downHit) cur ^= 2; if (p.aHit && !locked(cur)) play(cur); return true; }
        if (st == RESULT) { if (p.aHit) play(game); else if (p.bHit) { st = MENU; if (G.bgm) G.bgm(""); } return true; }
        if (p.bHit) { finish(); return true; }   // desistir vale o que ja foi feito
        if (game == WATER) { int s = wa.st; wa.step(p); if (s != Water::SPLASH && wa.st == Water::SPLASH) popT = 50; drain(wa.ev); if (wa.over) finish(); }
        else if (game == RPS) { rp.step(p); drain(rp.ev); if (rp.over) finish(); }
        else { ar.step(p); drain(ar.ev); if (ar.over) finish(); }
        return true; }

    // ---- desenho
    float ox = 0, oy = 0, sc = 1;   // origem e escala do dialogo original na tela
    void put(const Node& n, const Uv& q, float dx = 0, float dy = 0, uint32_t tint = 0xffffff, float a = 1) { if (q.on && G.spr) G.spr(n.tex, q.u, q.v, q.w, q.h, (n.x + dx - ox) * sc, (n.y + dy - oy) * sc, n.w * sc, n.h * sc, a, tint); }
    void putAt(const Node& n, const Uv& q, float x, float y) { put(n, q, x - n.x, y - n.y); }
    void one(const char* scr, const std::string& tail, int nth = 0) { if (const Node* n = D.node(scr, tail, nth)) put(*n, n->d); }
    void group(const char* scr, const std::string& has) { for (auto& n : D.nodes[scr]) if (n.vis && n.path.find(has) != std::string::npos) put(n, n.d); }
    void label(const std::string& s, float x, float y, float px, uint32_t c = 0xffffff, int al = 1) { if (G.text) G.text(s, x, y, px, c, al); }
    void labelAt(const Node* n, const std::string& s, uint32_t c = 0xffffff) { if (n) label(s, (n->x + n->w / 2 - ox) * sc, (n->y - oy) * sc, n->h * sc * 0.85f, c); }

    void draw() {
        if (st == PLAY || st == RESULT) { if (game == WATER) drawWater(); else if (game == RPS) drawRps(); else drawArena(); } else drawMenu();
        if (st == RESULT && G.rect) { G.rect(0, 0, 640, 480, 0, 0.6f); label(name(game), 320, 120, 26, 0xffd35a); label("Pontos: " + std::to_string(score), 320, 180, 22); label((record ? "Novo recorde!" : "Recorde: " + std::to_string(best[game])), 320, 214, 18, record ? 0xffd35a : 0xc8d2e6); label("+" + std::to_string(reward) + " GP", 320, 250, 20, 0x9be66a); label("A: jogar de novo    B: voltar", 320, 330, 16, 0xc8d2e6); } }

    void drawMenu() {
        if (!G.rect) return; G.rect(0, 0, 640, 480, 0x16202f, 1); label("Minijogos", 320, 16, 24);
        for (int g = 0; g < N_GAME; g++) { float x = 16 + (g % 2) * 308, y = 56 + (g / 2) * 196; G.rect(x, y, 300, 188, g == cur ? 0xffd35a : 0x3d5272, 1); G.rect(x + 2, y + 2, 296, 184, 0x24344c, 1); float a = locked(g) ? 0.35f : 1;
            if (G.spr) { if (g == BALLOON) { G.spr("balloon_large", 0, 0, 0, 0, x + 60, y + 14, 110, 110, a, 0xffffff); G.spr("balloon_medium2", 0, 0, 0, 0, x + 130, y + 20, 110, 110, a, 0xffffff); } else if (g == TREE) { G.spr("hit1_tree", 0, 0, 0, 0, x + 55, y + 14, 110, 110, a, 0xffffff); G.spr("hit2_tree", 0, 0, 0, 0, x + 135, y + 14, 110, 110, a, 0xffffff); }
                else if (const Node* n = g == WATER ? D.node("water", "back/title") : D.node("rps", "leftbackbord", 1)) { float k = std::min(200 / n->d.w, 118 / n->d.h); G.spr(n->tex, n->d.u, n->d.v, n->d.w, n->d.h, x + 150 - n->d.w * k / 2, y + 12, n->d.w * k, n->d.h * k, a, 0xffffff); } }
            label(name(g), x + 150, y + 136, 17, locked(g) ? 0x8793a8 : 0xffffff); label("Recorde: " + std::to_string(best[g]), x + 150, y + 160, 13, 0xa9b8d0); }
        label("A: jogar    B: voltar", 320, 452, 15, 0xc8d2e6); }

    void drawArena() {
        if (!G.spr) return; float cx = camX(), cy = camY(); const char* m = ar.tree ? "tree" : "balloon"; G.spr(ar.tree ? "sky40_original" : "sky10", 0, 0, 0, 0, 0, 0, 640, 480, 1, 0xffffff);
        for (int i = 0; i < 2; i++) G.spr("minigame_map_" + std::string(m) + "_" + std::to_string(i), 0, 0, 0, 0, (1.5f * i - cx) * 320, 480 - (1.5f - cy) * 320, 480, 480, 1, 0xffffff);
        static const char* BT[10] = {"balloon_large", "balloon_medium", "balloon_small", "balloon_large2", "balloon_medium2", "balloon_small2", "balloon_large3", "balloon_medium3", "balloon_small3", "balloon_star"}; static const char* TT[3] = {"hit1_tree", "hit2_tree", "star_tree"};
        auto obj = [&](const Obj& o) { if (o.st == Obj::START || o.st == Obj::GONE) return; G.spr(ar.tree ? TT[o.tex] : BT[o.tex], 0, 0, 0, 0, (o.x - cx) * 320, 480 - (o.y + o.sy - cy) * 320, o.sx * 320, o.sy * 320, 1, o.warn ? (ar.tree ? 0xff9696 : 0xffd2d2) : 0xffffff); };
        for (auto& o : ar.objs) obj(o);
        if (G.hero) G.hero(ar.tree ? 0 : 4, (ar.hero.x - cx) * 320, 480 - (ar.hero.y - cy) * 320, 320, ar.hero.dir, ar.hero.anim(), ar.hero.atk >= 0 ? ar.hero.atk : frame);   // personagens fixos do MinigameData.lua: Elesis e Ryan
        if (G.rect) { float h = std::max(0.f, ar.hero.hp / D.est("hpMax", 1)); G.rect(12, 12, 204, 16, 0x10151f, 0.8f); G.rect(14, 14, 200 * h, 12, h > 0.4f ? 0x5ad05a : 0xe05050, 1); }
        label("Pontos " + std::to_string(ar.score), 628, 10, 20, 0xffffff, 2); label("Nível " + std::to_string(ar.level), 320, 10, 18, 0xffd35a); if (banT > 0) label(ban, 320, 190, 40, 0xffd35a); }

    void drawWater() {
        if (G.rect) G.rect(0, 0, 640, 480, 0x0e1624, 1); sc = 0.84f; ox = 253 - 95 / sc; oy = 69;
        for (auto& n : D.nodes["water"]) if (n.path.find("/back/") != std::string::npos || n.path.find("cur_point/") != std::string::npos) if (n.path.find("/key") == std::string::npos) put(n, n.d);
        float X = 253, Y = 159; auto N = [&](const char* s) { return D.node("water", s); };
        for (int i = 0; i < 5; i++) if (const Node* n = D.node("water", "char_target0" + std::to_string(i))) { bool hit = wa.ts[i] != 0; if (hit && wa.tc[i] % 10 >= 5) continue; const Uv& q = hit ? n->h_ : wa.tick % 21 > 10 ? n->a : n->d; put(*n, q, X + wa.tx[i] - n->x, 0); }
        if (auto n = N("bomb_scope")) put(*n, n->d, X + wa.scope() - n->w / 2 - n->x, 0);
        if (auto n = N("char_player")) put(*n, wa.st == Water::FLY ? n->a : n->d, X + wa.px - n->x, 0);
        if (auto n = N("char_bomb")) { if (wa.st == Water::AIM && wa.bombs > 0) putAt(*n, n->d, X + wa.px + 72, Y + 292); else if (wa.st == Water::FLY) putAt(*n, n->d, X + wa.bx + 8, Y + wa.by); }
        labelAt(N("static_game_score"), std::to_string(wa.score)); labelAt(N("static_bomb_num"), std::to_string(wa.bombs));
        if (popT > 0) label(wa.lastHits ? (wa.lastHits > 1 ? "+" + std::to_string(wa.last) + "  x2" : "+" + std::to_string(wa.last)) : "0", 320, 200 - (50 - popT) * 0.6f, 26, wa.lastHits ? 0xffd35a : 0xd0d8e4);
        label("Direcional: mirar   A: lançar   B: sair", 320, 456, 14, 0xc8d2e6); }

    void drawRps() {
        if (G.rect) G.rect(0, 0, 640, 480, 0x0e1624, 1); sc = 0.9f; ox = 167; oy = 96; const char* S = "rps"; const std::string B = "gawibawibo_game_box/";
        one(S, B + "leftbackbord", 0); one(S, B + "rihgtbackbord"); one(S, B + "leftbackbord", 1); group(S, B + "bk_description_box/"); group(S, B + "description_box/");
        const std::string I = B + "gawibawibo_game_boss_info/"; float step = 622.f / std::max(1, rp.bosses - 1);   // o jogo distribui as paradas por codigo
        for (int i = 0; i < rp.bosses; i++) { float x = 180 + step * i; const Node* f = i == rp.bosses - 1 ? D.node(S, I + "btn_bossfinal") : D.node(S, I + "btn_boss" + std::to_string(i % 4 + 1)); const Node *bk = D.node(S, I + "bk_boss1"), *cl = D.node(S, "clear_boss1"), *pt = D.node(S, "bk_boss_point");
            if (bk && i == rp.boss && rp.st != Rps::INFO) putAt(*bk, bk->d, x + 2, bk->y); if (f) putAt(*f, f->d, x, f->y); if (cl && i < rp.boss) putAt(*cl, cl->d, x - 4, cl->y); if (pt && i == rp.boss) putAt(*pt, pt->d, x + 15, pt->y - 4); }
        // INFO: os rotulos em portugues sao mais largos que o recorte do layout, por isso comecam em u=400
        if (rp.st == Rps::INFO) { const std::string P = B + "gawibawibo_game_info_box/"; group(S, P + "bk_"); for (int i = 0; i < 3; i++) if (auto n = D.node(S, P + "challenge_point", i)) { Node m = *n; float ex = m.d.u - 400; if (ex > 0) { m.d.u -= ex; m.d.w += ex; m.x -= ex; m.w += ex; } put(m, m.d); } int v[3] = {rp.turns, rp.redo, rp.sets}; const char* L[3] = {"static_challenge_point", "static_re_challenge_point", "static_clear_cnt"}; for (int i = 0; i < 3; i++) labelAt(D.node(S, P + L[i]), std::to_string(v[i])); if (auto n = D.node(S, P + "btn_challenge")) put(*n, rp.turns > 0 ? n->h_ : n->s); }
        else if (rp.st == Rps::LOST) { const std::string P = B + "gawibawibo_game_lose_info_box/"; group(S, P + "bk_description_box/"); labelAt(D.node(S, P + "static_title1"), "Você perdeu!", 0xffd35a); labelAt(D.node(S, P + "static_clear"), "Séries completas: " + std::to_string(rp.sets)); labelAt(D.node(S, P + "static_rechallenge"), "Novas tentativas: " + std::to_string(rp.redo));
            if (auto n = D.node(S, P + "btn_retry")) put(*n, rp.redo <= 0 ? n->s : rp.cur == 0 ? n->h_ : n->d); if (auto n = D.node(S, P + "btn_ok")) put(*n, rp.cur == 1 ? n->h_ : n->d); }
        else { const std::string P = B + "gawibawibo_game_play/"; group(S, P + "left_balloon/"); group(S, P + "right_balloon/"); static const char* H[3] = {"gawi", "bawi", "bo"}; bool show = rp.st == Rps::SHOW;
            if (rp.st == Rps::CHOOSE) one(S, P + "wait"); else one(S, P + H[rp.mine - 1] + "1"); one(S, P + H[rp.st == Rps::CHOOSE ? (frame / 6) % 3 : rp.hand] + "2");
            static const char* BN[4] = {"btn_gawi", "btn_bawi", "btn_bo", "btn_random"}; for (int i = 0; i < 4; i++) if (auto n = D.node(S, P + BN[i])) put(*n, rp.st != Rps::CHOOSE ? n->s : i == rp.cur ? n->h_ : n->d);
            if (show) label(rp.res == Rps::WIN ? "Venceu!" : rp.res == Rps::DRAW ? "Empate" : "Perdeu", 320, 118, 26, rp.res == Rps::WIN ? 0xffd35a : 0xffffff); }
        static const char* T[4] = {D.est("rpsElement", 0) > 0 ? "Água vence fogo, fogo vence madeira, madeira vence água. Vença todos os chefes." : "Vença todos os rivais em sequência para completar a série.", "Empate repete a rodada. Se perder, use uma nova tentativa ou recomece.", "Direcional: escolher    A: confirmar    B: sair", "Prêmio acumulado: "};
        for (int i = 0; i < 4; i++) if (auto n = D.node(S, B + "static_description" + std::to_string(i + 1))) label(i == 3 ? T[3] + std::to_string(rp.gp) + " GP" : std::string(T[i]), (n->x + 6 - ox) * sc, (n->y - oy) * sc, 12, 0xffffff, 0); }
};
}   // namespace minigame
