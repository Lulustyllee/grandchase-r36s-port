// Gatilhos de fase, paredes magicas, pisos que barram de lado e montarias. Independente de SDL/GL e do resto da engine.
// Dados: converted/stages/<sala>/triggers.txt, ../walls.txt, ../embark.txt (tools/triggers_export.py, lidos dos arquivos do usuario).
// Unidades: px da engine (320 px = 1 u), y para cima, relogio proprio de 55 passos/s. NAO e thread-safe: chamar so da thread do jogo.
// Marcas: [INF] deduzido dos dados, nao confirmado no executavel; [EST] estimativa nossa.
//
// Uso:
//   trg::Host h; h.openDialogue = [&](const std::string& n){...}; h.nextStage = [&](int st){...};      // so os que interessam
//   trg::System T; T.loadWalls(dir + "/../walls.txt"); T.load(dir + "/triggers.txt"); T.host = h;
//   cada quadro: T.tick(dt, {P.x, P.y, P.hp > 0});  P.x = T.clampX(P.x);  P.x = T.blockTiles(P.x, P.y, P.vx);
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace trg {
constexpr float HZ = 55.f, U = 320.f;
constexpr int SLOTS = 40, AREA_TICKS = 55;   // 40 vagas de porta/objeto; permanencia de 1 s na area coletiva

struct MonSpawn { int slot, type, level, boss; bool right; float x, y; int prob, random; };
struct DamageDef { int id; float x, y, recycle; int life; float start, dur; int dir; };   // tempos em s
enum ObjState { OBJ_CLOSED = 0, OBJ_OPEN = 1, OBJ_HP0 = 2, OBJ_HP1 = 3, OBJ_DEAD = 4 };   // valores de State nos dados
struct Obj { bool on = false, gate = false, right = true, crash = false; int type = 0, dir = 0, state = OBJ_CLOSED; float x = 0, y = 0, prop = 0, delay = 0; };
struct In { float x = 0, y = 0; bool alive = true; };   // jogador neste quadro

// Tudo opcional: o que ficar vazio vira "feito" sem efeito.
struct Host {
    std::function<int(int)> monState;            // vaga -> -1 nunca existiu, 0 morto, 1 vivo (ja 1 assim que spawnMon volta)
    std::function<float(int)> monHp;             // vaga -> 0..1 (-1 = nao existe)
    std::function<bool(int, float&, float&)> monPos;
    std::function<int()> monstersAlive;          // inimigos comuns vivos (sem contar invocados)
    std::function<void(const MonSpawn&)> spawnMon;
    std::function<void(int)> deleteMon;          // -1 = todos
    std::function<bool()> dialogueOpen;
    std::function<void(const std::string&)> openDialogue;
    std::function<void(const std::string&, bool)> sound;   // arquivo, tocar/parar
    std::function<void(int)> title;              // id do texto nos arquivos do jogo
    std::function<void(float, float, bool)> movePlayer;
    std::function<void(int, Obj&)> objChanged;   // porta/objeto criado, removido ou mudou de estado
    std::function<void(const DamageDef&)> damage;
    std::function<void(bool, int, bool)> freeze; // (jogador?, vaga, pode mover)
    std::function<void(bool, int, float)> setHp;
    std::function<void(int)> motion;
    std::function<void(int)> subject;            // [clima] desafio relampago: ordem da linha `subject` na sala
    std::function<bool(float, float, float, float)> walkTo;   // anda ate a area; devolve true ao chegar
    std::function<void(int)> nextStage;          // numero do estagio na mesma dungeon
    std::function<void()> win, lose;
    std::function<void(const char*, float, float)> fx;
    std::function<void(int, int, float, float, bool)> embark; // tipo, vaga, x, y, direita
};

enum Fk : uint8_t { F_NONE, C_KILL, C_TIMER, C_AREA, C_OBJDEAD, C_DLG, C_HP, C_WALL, C_KILLALL, A_WIN, A_LOSE, A_MON, A_MOVE, A_SOUND, A_TRIGGER, A_NEXT, A_PPOS, A_OBJ,
                    A_TITLE, A_READY, A_DIALOGUE, A_DELMON, A_FADE, A_HP, A_MOTION, A_WALKTO, A_OBJSTATE, A_GATE, A_DAMAGE, A_WATER, A_WEATHER, A_EMBARK, A_WALL, A_SUBJECT };   // [clima] A_SUBJECT
inline Fk kindOf(const std::string& s, bool cond) {
    static const std::map<std::string, Fk> c = {{"kill", C_KILL}, {"timer", C_TIMER}, {"area", C_AREA}, {"objdead", C_OBJDEAD}, {"dlgstate", C_DLG}, {"hp", C_HP}, {"wall", C_WALL}, {"killall", C_KILLALL}},
        a = {{"win", A_WIN}, {"lose", A_LOSE}, {"mon", A_MON}, {"move", A_MOVE}, {"sound", A_SOUND}, {"trigger", A_TRIGGER}, {"nextstage", A_NEXT}, {"playerpos", A_PPOS}, {"obj", A_OBJ}, {"title", A_TITLE},
             {"ready", A_READY}, {"dialogue", A_DIALOGUE}, {"delmon", A_DELMON}, {"fade", A_FADE}, {"sethp", A_HP}, {"motion", A_MOTION}, {"walkto", A_WALKTO}, {"objstate", A_OBJSTATE}, {"gate", A_GATE},
             {"damage", A_DAMAGE}, {"water", A_WATER}, {"weather", A_WEATHER}, {"embark", A_EMBARK}, {"setwall", A_WALL}, {"subject", A_SUBJECT}};
    auto& m = cond ? c : a; auto i = m.find(s); return i == m.end() ? F_NONE : i->second;
}
struct Fn {
    Fk k = F_NONE; bool rep = false, done = false; float t = 0; int n = 0; std::vector<float> v; std::string s;
    float f(size_t i, float d = 0) const { return i < v.size() ? v[i] : d; }
    int i(size_t q, int d = 0) const { return int(f(q, float(d))); }
};
struct Trigger { std::string name; bool active = false, use = true, done = false; std::vector<Fn> ev, cond, act; };
struct WallFx { std::string name; float dx, dy; };
struct WallType { int side = 0; float inbound = 0; std::vector<WallFx> on, off; };   // side 0: barra quem vai para a direita; 1: para a esquerda
struct Wall { int type; float x; bool check; };
struct Tile { float x, y0, y1; int side; };

class System {
public:
    Host host;
    std::vector<Trigger> trigs; Obj objs[SLOTS]; std::map<int, Wall> walls; std::map<int, WallType> wallTypes; std::vector<Tile> tiles;
    float fade = 0; uint8_t fr = 0, fgc = 0, fb = 0;   // escurecimento: desenhar retangulo (fr,fgc,fb) com alfa = fade (0..1)
    bool water = false; float waterY = 0; int weather = 0; float windX = 0, windY = 0, windJump = 0, windBox[4] = {0, 0, 0, 0};
    uint32_t seed = 1;

    bool loadWalls(const std::string& path) {
        std::ifstream f(path); std::string l; WallType* w = nullptr;
        while (std::getline(f, l)) {
            std::istringstream is(l); std::string k; is >> k;
            if (k == "wall") { int id = 0; WallType q; is >> id >> q.side >> q.inbound; w = &(wallTypes[id] = q); }
            else if (w && (k == "on" || k == "off")) { WallFx x{}; is >> x.name >> x.dx >> x.dy; (k == "on" ? w->on : w->off).push_back(x); }
        }
        return !wallTypes.empty();
    }
    // Troca de sala: apaga tudo da anterior (menos os tipos de parede) e le a nova. Devolve false se o arquivo nao existe.
    // Funcao sem Repetir que ja rodou nesta sala nao roda de novo quando o jogador volta a ela na mesma partida (Karuel: a sala 3 manda para a 7 so na 1a visita).
    std::map<std::string, std::vector<bool>> past; std::string room;
    void newRun() { past.clear(); room.clear(); }
    template <class F> void each(F fn) { size_t n = 0; for (auto& t : trigs) for (auto* L : {&t.ev, &t.cond, &t.act}) for (auto& q : *L) fn(q, n++); }
    bool load(const std::string& path) {
        if (!room.empty()) { auto& v = past[room]; each([&](Fn& q, size_t) { v.push_back(!q.rep && q.done); }); }
        room = path;
        trigs.clear(); walls.clear(); tiles.clear(); for (auto& o : objs) o = Obj(); acc = 0; fade = 0; water = false; weather = 0; windX = windY = windJump = 0;
        std::ifstream f(path); if (!f) return false;
        std::string l, k, w; int nSubj = 0;
        while (std::getline(f, l)) {
            std::istringstream is(l); if (!(is >> k) || k[0] == '#') continue;
            if (k == "trig") { Trigger t; int a = 0, u = 1; is >> t.name >> a >> u; t.active = a != 0; t.use = u != 0; trigs.push_back(t); }
            else if (k == "bloq") { Tile t{}; is >> t.x >> t.y0 >> t.y1 >> t.side; tiles.push_back(t); }
            else if (!trigs.empty() && k.size() == 1) {
                Fn q; int rep = 0; is >> w >> rep; q.k = kindOf(w, k == "c"); q.rep = rep != 0;
                while (is >> w) { char* e = nullptr; float x = strtof(w.c_str(), &e); if (e && *e == ':') { q.v.push_back(x); q.v.push_back(strtof(e + 1, nullptr)); } else if (e && !*e) q.v.push_back(x); else q.s = w; }
                if (q.k == A_SUBJECT) q.v.assign(1, float(nSubj++));   // [clima]
                if (q.k == F_NONE) q.done = true;   // funcoes de servidor/carregamento: nada a fazer aqui
                rearm(q); auto& T = trigs.back(); (k == "e" ? T.ev : k == "c" ? T.cond : T.act).push_back(q);
            }
        }
        if (auto i = past.find(path); i != past.end()) { each([&](Fn& q, size_t n) { if (n < i->second.size() && i->second[n]) q.done = true; }); past.erase(i); }
        return true;
    }
    void tick(float dt, const In& in) {
        acc += dt * HZ; if (acc > 8) acc = 8;   // engasgo nao vira rajada
        for (; acc >= 1; acc -= 1) step(in);
    }
    // Um passo de 1/55 s. Ordem por gatilho: eventos e condicoes juntos; com TODAS as condicoes cumpridas, acoes; conclui quando eventos e acoes terminam.
    void step(const In& in) {
        P = in; jumped = false;
        for (size_t i = 0; i < trigs.size() && !jumped; i++) {
            if (!trigs[i].use || trigs[i].done || !trigs[i].active) continue;
            run(i, 0); run(i, 1); if (!all(trigs[i].cond)) continue;
            run(i, 2); if (all(trigs[i].ev) && all(trigs[i].act)) trigs[i].done = true;
        }
        stepWalls();
    }
    // Paredes magicas: ninguem (jogador ou monstro) passa da linha. Chamar para cada corpo depois de mover.
    float clampX(float x) const {
        for (auto& q : walls) { auto t = wallTypes.find(q.second.type); int side = t == wallTypes.end() ? 0 : t->second.side; const float e = .0005f * U;
            if (side == 0 && x > q.second.x) x = q.second.x - e; else if (side == 1 && x < q.second.x) x = q.second.x + e; }
        return x;
    }
    // Pisos que barram de lado: lado 1 segura quem anda para a direita, 2 para a esquerda. Para a 0,07 u do centro da celula de 16 px [INF: centro].
    float blockTiles(float x, float y, float vx) const {
        const float m = .07f * U;
        for (auto& t : tiles) { if (y < t.y0 - 1 || y >= t.y1) continue; float c = t.x + 8;
            if ((t.side & 1) && vx > 0 && x > c - m && x <= c) x = c - m; else if ((t.side & 2) && vx < 0 && x < c + m && x >= c) x = c + m; }
        return x;
    }
    // Trampolim (objeto tipo 2): so troca a velocidade vertical quando a atual e menor; a horizontal continua. Caixa de contato [EST].
    bool jumpZone(float x, float y, float& vy) const {
        for (auto& o : objs) if (o.on && !o.gate && o.type == 2 && fabsf(x - o.x) < 30 && fabsf(y - o.y) < 24 && vy < o.prop * U * HZ) { vy = o.prop * U * HZ; return true; }
        return false;
    }
    // Entrada na sala. 1o: posicao mandada pelo gatilho inicial (evento, ou acao sem condicao). 2o: a porta que volta para a sala anterior [INF].
    // backDir: 1 dir, 2 baixo, 4 esq, 8 cima; 0 = nao sei, usa a unica porta que nenhum gatilho abre. false = usar player_start do stage.txt.
    bool entry(int backDir, float& x, float& y, bool& right) const {
        bool hit = false;   // varias ordens no mesmo instante: vale a ultima
        for (int q = 0; q < 2 && !hit; q++) for (auto& t : trigs) if (t.active && t.use && (!q || t.cond.empty())) for (auto& e : q ? t.act : t.ev) if (e.k == A_PPOS && e.i(0) == 0) { x = e.f(1); y = e.f(2); right = e.i(3, 1) != 0; hit = true; }
        if (hit) return true;
        const Fn* g = nullptr; int c = 0;
        for (auto& t : trigs) for (auto& e : t.ev) if (e.k == A_GATE && e.i(2, 1) && e.i(1) != 1 && (backDir ? e.i(3) == backDir : !opens(e.i(0)))) { g = &e; c++; }
        if (!g || (!backDir && c != 1)) return false;
        x = g->f(5); y = g->f(6); right = g->i(3) != 1; return true;
    }
    // Porta de saida da sala antes mesmo de abrir (para desenhar fechada). dir = lado da proxima sala, 0 = a primeira que algum gatilho abre.
    bool exitGate(int dir, float& x, float& y) const {
        for (auto& t : trigs) for (auto& e : t.ev) if (e.k == A_GATE && e.i(2, 1) && e.i(1) != 1 && opens(e.i(0)) && (!dir || e.i(3) == dir)) { x = e.f(5); y = e.f(6); return true; }
        return false;
    }
    // Porta de saida aberta agora, a mais proxima do jogador (nullptr = nenhuma). internal = true procura os teleportes de dentro da sala (tipo 1).
    bool gateOpens(int slot) const { return opens(slot); }   // [montaria]
    const Obj* openGate(float x, float y, bool internal = false) const {
        const Obj* b = nullptr; float bd = 1e18f; for (auto& o : objs) if (o.on && o.gate && o.state == OBJ_OPEN && (o.type == 1) == internal) { float d = (o.x - x) * (o.x - x) + (o.y - y) * (o.y - y); if (d < bd) { bd = d; b = &o; } }
        return b;
    }
    // Ponto onde o jogador precisa chegar agora para a sala andar (area de um gatilho ativo que so espera por isso). Devolve o centro na base da area.
    bool goal(float& x, float& y) const {
        for (auto& t : trigs) if (t.active && !t.done) { const Fn* g = nullptr; bool wait = false; for (auto& q : t.cond) if (!q.done) { if (q.k == C_AREA && q.i(4, 1) && q.i(7, 1)) g = &q; else wait = true; }
            bool ev = true; for (auto& q : t.ev) if (!q.done) ev = false;
            if (g && !wait && ev && leads(t, 0)) { x = (g->f(0) + g->f(2)) / 2; y = fminf(g->f(1), g->f(3)); return true; } }
        return false;
    }
    // A sala passa sozinha para outro estagio (sem portal)?
    bool autoNext() const { for (auto& t : trigs) for (auto& a : t.act) if (a.k == A_NEXT) return true; return false; }
    void setObj(int s, int state) { if (s < 0 || s >= SLOTS || !objs[s].on) return; objs[s].state = state; if (host.objChanged) host.objChanged(s, objs[s]); }
    void objDestroyed(int s) { setObj(s, OBJ_DEAD); }   // a engine avisa quando o jogador quebra um objeto

private:
    float acc = 0; In P; bool jumped = false;
    bool leads(const Trigger& t, int depth) const {   // o gatilho leva a trocar de sala, vencer ou chamar outro que leva?
        if (depth > 6) return false; for (auto& a : t.act) { if (a.k == A_NEXT || a.k == A_WIN) return true; if (a.k == A_TRIGGER && a.i(0)) for (auto& u : trigs) if (u.name == a.s && !u.done && &u != &t && leads(u, depth + 1)) return true; } return false; }
    static bool all(const std::vector<Fn>& f) { for (auto& q : f) if (!q.done) return false; return true; }
    static void rearm(Fn& f) { f.t = f.k == C_TIMER ? f.f(0) : 0; f.n = f.k == C_AREA ? AREA_TICKS : 0; }
    Trigger* find(const std::string& n) { for (auto& t : trigs) if (t.name == n) return &t; return nullptr; }
    int rnd(int n) { seed = seed * 1103515245u + 12345u; return n > 0 ? int((seed >> 16) % uint32_t(n)) : 0; }
    bool opens(int slot) const { for (auto& t : trigs) for (auto* L : {&t.ev, &t.act}) for (auto& q : *L) if (q.k == A_OBJSTATE && q.i(0) == slot && q.i(2) == OBJ_OPEN && q.i(3) == 0) return true; return false; }
    bool willSpawn(int slot) const {   // sem host.spawnMon as ondas sao de fora: basta existir o gerador
        for (auto& t : trigs) for (auto* L : {&t.ev, &t.act}) for (auto& q : *L) if (q.k == A_MON && q.i(0) == slot && (!host.spawnMon || !q.done)) return true;
        return false;
    }
    void run(size_t ti, int part) {
        auto pick = [&]() -> std::vector<Fn>& { return part == 0 ? trigs[ti].ev : part == 1 ? trigs[ti].cond : trigs[ti].act; };
        for (size_t i = 0; i < pick().size() && !jumped; i++) if (!pick()[i].done) exec(pick()[i]);
    }
    void addWall(int slot, const Wall& w) {
        if (slot == 0) { while (walls.count(++slot)) {} }   // vaga 0 = proxima livre
        dropWall(slot, false); walls[slot] = w; auto t = wallTypes.find(w.type);
        if (host.fx && t != wallTypes.end()) for (auto& e : t->second.on) host.fx(e.name.c_str(), w.x + e.dx, e.dy);
    }
    void dropWall(int slot, bool burst) {
        auto i = walls.find(slot); if (i == walls.end()) return; auto t = wallTypes.find(i->second.type);
        if (burst && host.fx && t != wallTypes.end()) for (auto& e : t->second.off) host.fx(e.name.c_str(), i->second.x + e.dx, e.dy);
        walls.erase(i);
    }
    // Parede com checagem some quando nao ha inimigo comum vivo E o jogador esta a menos de meia largura da linha.
    void stepWalls() {
        if (walls.empty() || (host.monstersAlive && host.monstersAlive() > 0)) return;
        std::vector<int> out; for (auto& q : walls) { auto t = wallTypes.find(q.second.type); float h = (t == wallTypes.end() ? 80.f : t->second.inbound) / 2; if (q.second.check && P.alive && fabsf(P.x - q.second.x) <= h) out.push_back(q.first); }
        for (int s : out) dropWall(s, true);
    }
    void exec(Fn& f) {
        auto ok = [&](bool b = true) { f.done = b; };
        switch (f.k) {
        case F_NONE: ok(); break;
        case C_KILL: {   // vaga que ainda vai receber monstro nao conta como morta; vaga que nenhum gatilho enche (ou cujo sorteio falhou) conta [EST: evita sala presa]
            if (!host.monState) { ok(!host.monstersAlive || host.monstersAlive() == 0); break; }
            int s = host.monState(f.i(0)); ok(s >= 0 ? (s == 0) != (f.i(1) != 0) : !f.i(1) && !willSpawn(f.i(0))); break; }
        case C_TIMER: f.t -= 1 / HZ; ok(f.t <= 0); break;
        case C_AREA: {
            float x = P.x, y = P.y; bool has = P.alive; if (!f.i(4, 1)) has = host.monPos && host.monPos(f.i(6), x, y);
            float t = fminf(f.f(1), f.f(3)), b = fmaxf(f.f(1), f.f(3)); bool in = has && x >= f.f(0) && x <= f.f(2) && y >= t && y <= b; if (has && !f.i(7, 1)) in = !in;   // InOut [INF]
            if (!f.i(5)) ok(in); else if (!in) f.n = AREA_TICKS; else ok(--f.n <= 0); break; }
        case C_OBJDEAD: { int s = f.i(0); ok(s >= 0 && s < SLOTS && objs[s].on && objs[s].state == OBJ_DEAD); break; }
        case C_DLG: ok((host.dialogueOpen && host.dialogueOpen()) == (f.i(0) != 0)); break;
        case C_HP: { float h = f.i(2) == 1 ? (host.monHp ? host.monHp(f.i(0)) : 0) : -1; ok(h >= 0 && h <= f.f(1)); break; }   // so monstros aparecem nos dados
        case C_WALL: ok((walls.count(f.i(0)) != 0) == (f.i(1) != 0)); break;
        case C_KILLALL: ok(!host.monstersAlive || host.monstersAlive() == 0); break;
        case A_WIN: if (host.win) host.win(); ok(); break;
        case A_LOSE: if (host.lose) host.lose(); ok(); break;
        case A_MON: if (host.spawnMon && (f.i(7, 100) >= 100 || rnd(100) < f.i(7, 100))) host.spawnMon({f.i(0), f.i(1), f.i(2), f.i(3), f.i(4) != 0, f.f(5), f.f(6), f.i(7, 100), f.i(8)}); ok(); break;
        case A_MOVE: if (host.freeze) host.freeze(f.i(0) != 0, f.i(1), f.i(2) != 0); ok(); break;
        case A_SOUND: if (host.sound) host.sound(f.s, f.i(0) != 0); ok(); break;
        case A_TRIGGER: { Trigger* t = find(f.s); ok(t != nullptr); if (t) t->active = f.i(0) != 0; break; }
        case A_READY: {   // volta ao estado inicial, desligado; so as funcoes com Repetir rodam de novo
            Trigger* t = find(f.s); if (!t) break; ok();
            for (auto* g : {&t->ev, &t->cond, &t->act}) for (auto& q : *g) { rearm(q); if (q.rep && q.k != F_NONE) q.done = false; }
            t->active = false; t->done = false; break; }
        case A_NEXT: {
            int r = 0; for (size_t i = 2; i < f.v.size(); i += 2) r += f.i(i);
            r = rnd(r); int st = f.i(1, -1); for (size_t i = 1; i + 1 < f.v.size(); i += 2) { st = f.i(i); if ((r -= f.i(i + 1)) < 0) break; }
            ok(); jumped = true; if (host.nextStage && st >= 0) host.nextStage(st); break; }
        case A_PPOS: if (f.i(0) == 0 && host.movePlayer) host.movePlayer(f.f(1), f.f(2), f.i(3, 1) != 0); ok(); break;
        case A_GATE: case A_OBJ: {
            int s = f.i(0); ok(); if (s < 0 || s >= SLOTS) break; Obj o; o.on = f.i(2, 1) != 0; o.type = f.i(1);
            if (f.k == A_GATE) { o.gate = true; o.dir = f.i(3); o.delay = f.f(4); o.x = f.f(5); o.y = f.f(6); if (o.type == 1) o.state = OBJ_OPEN; }   // tipo 1 = teleporte interno, sempre aberto
            else { o.crash = f.i(3) != 0; o.right = f.i(4, 1) != 0; o.x = f.f(5); o.y = f.f(6); o.prop = f.f(7); if (o.crash) o.state = OBJ_OPEN; }
            objs[s] = o; if (host.objChanged) host.objChanged(s, objs[s]); break; }
        case A_OBJSTATE: { int s = f.i(0); if (f.i(3) == 0 && (s < 0 || s >= SLOTS || !objs[s].on)) break;   // vaga vazia: tenta de novo no proximo passo
            if (f.i(3) == 0) setObj(s, f.i(2)); ok(); break; }
        case A_TITLE: if (host.title) host.title(f.i(0)); ok(); break;
        case A_DIALOGUE: if (f.i(0, 1) && host.openDialogue) host.openDialogue(f.s); ok(); break;
        case A_DELMON: if (host.deleteMon) host.deleteMon(f.i(0) ? -1 : f.i(1)); ok(); break;
        case A_FADE: { float a = fminf(255, float(f.n)); fr = uint8_t(f.i(2)); fgc = uint8_t(f.i(3)); fb = uint8_t(f.i(4)); fade = (f.i(0) ? 255 - a : a) / 255; f.n += f.i(1, 9) > 0 ? f.i(1, 9) : 1; if (f.n > 255) { fade = f.i(0) ? 0.f : 1.f; ok(); } break; }
        case A_HP: if (host.setHp) host.setHp(f.i(0) != 0, f.i(1), f.f(2)); ok(); break;
        case A_MOTION: if (f.i(0) == 0 && host.motion) host.motion(f.i(1)); ok(); break;
        case A_WALKTO: ok(!host.walkTo || !f.i(0, 1) || f.i(1) != 0 || host.walkTo(f.f(2), fminf(f.f(3), f.f(5)), f.f(4), fmaxf(f.f(3), f.f(5)))); break;
        case A_DAMAGE: if (host.damage) host.damage({f.i(0), f.f(1), f.f(2), f.f(3), f.i(4, 1), f.f(5), f.f(6), f.i(7)}); ok(); break;
        case A_SUBJECT: if (host.subject) host.subject(f.i(0)); ok(); break;   // [clima]
        case A_WATER: water = f.i(0, 1) != 0; waterY = f.f(1); ok(); break;
        case A_WEATHER: weather = f.i(0); for (int i = 0; i < 4; i++) windBox[i] = f.f(size_t(1 + i)); windX = f.f(5) * U * HZ; windY = f.f(6) * U * HZ; windJump = f.f(7); ok(); break;
        case A_EMBARK: if (host.embark) host.embark(f.i(0), f.i(1), f.f(2), f.f(3), f.i(4) != 0); ok(); break;
        case A_WALL: if (f.i(3)) dropWall(f.i(1), true); else addWall(f.i(1), {f.i(0), f.f(2), f.i(4, 1) != 0}); ok(); break;
        }
    }
};

// ---------------------------------------------------------------- montarias
enum MountType { M_BUNKER = 1, M_PLANE = 2, M_RELIC = 4 };
struct MountIn { bool up = false, down = false, left = false, right = false, attack = false, special = false, key = false; };   // attack/special seguraveis; key = borda de subida
struct MountShot { const char* dt; float x, y, angle; bool right; };   // dt = nome do dano nos arquivos do jogo
// Uma montaria. Regras dos scripts do usuario: calor 1000 trava o tiro 550 passos; especial carrega em 825 passos; apos descer do aviao, 550 passos ate poder subir.
struct Mount {
    int type = 0, slot = 0; float x = 0, y = 0, vx = 0, vy = 0, angle = 0; bool right = true, ridden = false, ground = true;
    int heat = 0, heatLock = 0, special = 0, upCool = 0, atk = -1, atkKind = 0, charge = 0;
    int busy = 0, holdF = 0; std::function<bool(float, float)> canDrop; int specMax() const { return type == M_RELIC ? 1000 : 825; }   // [montaria] busy: sem comando (subindo); holdF: tiro carregado parado no quadro 19
    float minY = .6f * U, maxY = 3.f * U;        // faixa de voo; na sala 2 do Ra Canyon: 1,0 a 2,1 u
    std::function<void(const MountShot&)> shoot;
    std::function<float(float, float)> floorAt;  // (x, y) -> piso logo abaixo; vazio = fica na altura em que nasceu

    void init(int t, int s, float px, float py, bool r, bool platformRoom = false) {
        type = t; slot = s; x = px; y = home = py; right = r; ridden = false; ground = true; vx = vy = angle = acc = 0; heat = heatLock = special = charge = 0; atk = -1;
        upCool = t == M_PLANE && !platformRoom ? 550 : 0; if (platformRoom) { minY = U; maxY = 2.1f * U; special = 825; }
    }
    // Precisa estar no chao, vivo e a menos de 80 px (100 px do jogo) [INF: caixa]. Devolve true se subiu.
    bool tryMount(float px, float py, bool grounded, bool alive) {
        if (ridden || upCool > 0 || !grounded || !alive || fabsf(px - x) > 80 || fabsf(py - y) > 80) return false;
        ridden = true; charge = 0; busy = 0; atk = -1; if (type == M_PLANE) { vy = .05f * U * HZ; ground = false; } return true;
    }
    // Descer. O jogador sai com velocidade vertical outVy (px/s).
    void dismount(float& outVy) { outVy = type == M_PLANE ? .02f * U * HZ : 0; ridden = false; vx = 0; atk = -1; if (type == M_PLANE) upCool = 550; }
    void tick(float dt, const MountIn& in) { acc += dt * HZ; if (acc > 8) acc = 8; for (; acc >= 1; acc -= 1) step(in); }

private:
    float home = 0, acc = 0; int jumpT = 0;
    int skipFloor = 0; const char* pend = nullptr;
    int atkLen() const { return type == M_PLANE ? (atkKind == 2 ? 25 : 17) : type == M_BUNKER ? (atkKind == 2 ? 40 : 25) : atkKind == 2 ? 38 + holdF : 25; }   // [montaria] quadros das animacoes 3925/3926, 3904/3905, 3955 e Attack02 da reliquia
    void step(const MountIn& in) {
        if (upCool > 0) upCool--;
        if (heatLock > 0) heatLock--; else if (heat >= 1000) { heatLock = 550; heat = 999; } else if (heat > 0) heat--;
        if (special < specMax()) special++;
        if (!ridden) { fall(); return; }
        if (busy > 0) { busy--; vx = 0; fall(); return; }   // [montaria]
        if (type == M_PLANE) fly(in); else if (type == M_RELIC) walk(in); else turret(in);
        fire(in);
    }
    void fly(const MountIn& in) {
        const float v = .02f * U * HZ, z = .0001f * U * HZ; vx = fabsf(vx) > z ? vx * .9f : 0; vy = fabsf(vy) > z ? vy * .9f : 0;
        if (in.up) { if (y < maxY) vy = v; } else if (in.down && y > minY) vy = -v;
        if (in.left) { right = false; vx = -v; } if (in.right) { right = true; vx = v; }
        x += vx / HZ; y += vy / HZ;
    }
    void turret(const MountIn& in) {
        if (in.left) right = false; else if (in.right) right = true;
        if (in.up) angle = fminf(1.f, angle + .02f); else if (in.down) angle = fmaxf(-.8f, angle - .02f);
    }
    void walk(const MountIn& in) {   // reliquia: 0,012 u/passo; segurar Cima sustenta o salto por ate 75 passos
        const float v = .012f * U * HZ; if (atkKind == 2 && (charge > 0 || atk >= 0)) { vx = 0; if (!ground) fall(); return; }
        vx = in.left ? -v : in.right ? v : 0; if (in.left || in.right) right = in.right && !in.left;
        if (ground && in.down && canDrop && canDrop(x, y)) { ground = false; vy = -.01f * U * HZ; skipFloor = 10; }   // [montaria] desce da plataforma: 10 passos sem contato
        else if (ground && in.up) { ground = false; jumpT = 1; vy = .0022f * U * HZ; }   // nao ha impulso: o salto e so a sustentacao; gravidade igual a do jogador [INF]
        else if (!ground && vy > 0 && jumpT++ < 75 && in.up) vy += .0022f * U * HZ;
        x += vx / HZ; fall();
    }
    void fall() {
        if (type == M_BUNKER) return;
        if (skipFloor > 0) { skipFloor--; ground = false; y += vy / HZ; vy -= .0015f * U * HZ; if (skipFloor == 0) y = fmaxf(y, 0); return; }
        float g = floorAt ? floorAt(x, y) : home; if (ground && y <= g + 1) { y = g; vy = 0; return; }
        ground = false; vy -= .0015f * U * HZ; y += vy / HZ; if (y <= g && vy <= 0) { y = g; vy = 0; ground = true; }
    }
    void emit(const char* dt) { if (shoot) shoot({dt, x, y, angle, right}); }
    void fire(const MountIn& in) {
        if (atk >= 0) {
            atk++; int k = atkKind;
            if (type == M_PLANE) { if (k == 1 && atk % 5 == 0) { emit("DT_RACANYON_AIRPLANE_ATTACK01"); heat += 30; } if (k == 2 && atk == 10) { emit("DT_RACANYON_AIRPLANE_ATTACK02_SHOT"); special = 0; } }
            else if (type == M_BUNKER) { if (k == 1 && (atk == 5 || atk == 15)) { emit("DT_DESERT_CHAR_BUNKER_ARROW"); heat += 30; } if (k == 2 && atk == 5) { emit("DT_DESERT_CHAR_BUNKER_FIREARROW"); special = 0; } }
            else if (k == 1 && (atk == 5 || atk == 10 || atk == 15)) { emit("DT_PYRAMID_PO_ATTACK01"); heat += 15; }
            if (type == M_RELIC && k == 2 && atk == 5 && pend) { emit(pend); special = 0; pend = nullptr; }   // [montaria]
            if (heat > 1000) heat = 1000;
            if (atk >= atkLen()) { atk = -1; atkKind = 0; }
            return;
        }
        if (type == M_RELIC && charge == 0 && (!in.special || special < specMax() || !ground)) { if (in.attack && heatLock == 0) { atk = 0; atkKind = 1; } return; }
        if (type == M_RELIC) {   // carga (exige a barra especial cheia, no chao): 54 passos = pequeno, 135 = grande
            atkKind = 2; if (in.special) { if (charge < 135) charge++; return; }
            pend = charge >= 135 ? (right ? "DT_PYRAMID_PO_ATTACK02_BIG_R" : "DT_PYRAMID_PO_ATTACK02_BIG") : charge >= 54 ? (right ? "DT_PYRAMID_PO_ATTACK02_SMALL_R" : "DT_PYRAMID_PO_ATTACK02_SMALL") : nullptr; holdF = charge >= 135 ? 145 : 65;   // [montaria] sai no quadro 5; _R = direita
            atk = charge >= 54 ? 0 : -1; if (atk < 0) atkKind = 0; charge = 0; return;
        }
        if (in.attack && heatLock == 0) { atk = 0; atkKind = 1; } else if (in.special && special >= 825) { atk = 0; atkKind = 2; }
    }
};
}   // namespace trg
