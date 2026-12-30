// events.h - eventos oficiais jogados sozinho: Natal da Misty, Tabuleiro GC, Esfinge, Quebra-Cabeca, Meias, Floresta GC, Cartao Premiado, Tornado da Sorte e album de fotos.
// Layout, arte, textos e sons: converted/events (tools/events_export.py). Regras e o que e estimado: docs/exe_eventos.md.
// Sem video/som: roda em passos de 1/55 s e devolve uma lista de minigame::Draw (SPRITE com s = "#id" e o icone do item do jogo). Progresso em contadores "ev_*" do save.
#pragma once
#include "minigame.h"
namespace events {
using minigame::Draw; using minigame::Rng; using minigame::TICK;
struct Q { std::string tex; float u = 0, v = 0, w = 0, h = 0; bool on = false; };
struct Nd { std::string path; float x = 0, y = 0, w = 0, h = 0; bool vis = true; Q q[4]; };   // q: normal, foco, apertado, desligado
struct Prize { int w = 0, id = 0, n = 0; };   // id 0 = GP
struct Quiz { std::string right, ask; std::vector<std::string> wrong; };
struct Pad { bool left = false, right = false, a = false, b = false, x = false, l1 = false, r1 = false, start = false, leftHit = false, rightHit = false, upHit = false, downHit = false; void clear() { bool l = left, r = right; *this = Pad(); left = l; right = r; } };
struct Host {   // o que o jogo fornece
    std::function<int(const std::string&)> get; std::function<void(const std::string&, int)> set; std::function<int()> gp; std::function<void(int)> addGp; std::function<void(int, int)> give;
    std::function<std::string(int)> item; std::function<float(const std::string&, float)> width; std::function<void(const std::string&)> sfx, bgm; std::function<int()> minute, day, md;   // md = mes*100+dia
    void add(const std::string& k, int n, int cap = 1 << 30) { set(k, std::max(0, std::min(cap, get(k) + n))); } };
struct Data {
    std::map<std::string, std::vector<Nd>> nodes; std::map<int, std::string> str; std::map<std::string, std::string> snd; std::map<std::string, float> k; std::map<int, std::pair<Q, std::string>> icon; std::map<std::string, Q> post; std::vector<Quiz> quiz; std::vector<std::string> photo; std::vector<Prize> zone[4]; bool ok = false;
    bool load(const std::string& dir) {
        std::ifstream f(dir + "/events.txt"); std::string l; *this = Data();
        while (std::getline(f, l)) { std::istringstream s(l); std::string c; s >> c; auto rest = [&] { std::string r; std::getline(s, r); return r.empty() ? r : r.substr(1); };
            if (c == "N") { std::string scr, t, e; Nd n; int v = 1; s >> scr >> n.path >> t >> n.x >> n.y >> n.w >> n.h >> v; n.vis = v != 0; while (s >> e) { Q q; s >> q.u >> q.v >> q.w >> q.h >> q.tex; q.on = true; n.q[e == "d" ? 0 : e == "h" ? 1 : e == "a" ? 2 : 3] = q; } nodes[scr].push_back(n); }
            else if (c == "T") { int i; s >> i; std::string r = rest(); for (size_t p; (p = r.find("\\n")) != std::string::npos;) r.replace(p, 2, "\n"); str[i] = r; }
            else if (c == "S") { std::string n, w; s >> n >> w; snd[n] = w; } else if (c == "K") { std::string n; float v; s >> n >> v; k[n] = v; }
            else if (c == "I") { int i; Q q; s >> i >> q.u >> q.v >> q.w >> q.h; q.tex = "icons0"; q.on = q.w > 4; icon[i] = {q, rest()}; } else if (c == "H") { std::string n; Q q; s >> n >> q.u >> q.v >> q.w >> q.h; q.tex = "icons0"; q.on = true; post[n] = q; }
            else if (c == "Z") { int z = 0; Prize p; s >> z >> p.w >> p.id >> p.n; zone[z & 3].push_back(p); } else if (c == "A") { int i; s >> i; photo.push_back(rest()); }
            else if (c == "Q") { std::string r = rest(); size_t a = r.find('|'), b = r.find('|', a + 1); Quiz q; q.right = r.substr(0, a); q.ask = r.substr(b + 1); std::istringstream w(r.substr(a + 1, b - a - 1)); std::string x; while (std::getline(w, x, ';')) q.wrong.push_back(x); quiz.push_back(q); } }
        return ok = !nodes["ritas"].empty() && !zone[3].empty() && !photo.empty(); } };

enum Id { RITAS, DICE, SPHINX, PUZZLE, SOCKS, TREE, LOTTERY, TORNADO, ALBUM, N_EV };
static const char* const KEY[N_EV] = {"ritas", "dice", "sphinx", "puzzle", "socks", "tree", "lottery", "tornado", "album"};
static inline bool usesCoin(int e) { return e == RITAS || e == DICE || e == SPHINX || e == LOTTERY || e == TORNADO; }
// Epoca de cada evento: o servidor ligava e desligava; as datas daqui sao [EST]. Fora dela tudo continua jogavel; dentro, as moedas gratis vem no dobro da velocidade.
static inline bool within(int md, int a, int b) { return a <= b ? md >= a && md <= b : md >= a || md <= b; }
static inline bool season(int e, int md) { return e == RITAS || e == SOCKS ? within(md, 1201, 106) : e == DICE ? within(md, 1020, 1105) : e == TREE ? within(md, 921, 1005) : false; }
static inline bool newYear(int md) { return within(md, 1231, 107); }   // NewYearContributionEvent: +10% de EXP e GP
static inline std::string key(int e, const char* s) { return std::string("ev_") + KEY[e] + "_" + s; }

// Fim de dungeon: pecas, la das meias, agua, fertilizante e uma moeda. Quantidades [EST]; Floresta do Desafio e Torre Sombria nao dao fertilizante (str 8472).
static inline std::string onClear(Host& h, Rng& r, const std::string& dungeon) {
    std::string m; static const int FILL[3] = {25, 15, 10}; for (int i = 0; i < 3; i++) { std::string g = "ev_sk" + std::to_string(i); int v = h.get(g) + FILL[i]; if (v >= 100) { v -= 100; h.add("ev_sn" + std::to_string(i), 1, 9); m = "Meia pronta para pendurar"; } h.set(g, v); }
    h.add("ev_water", 2, 20); if (r.below(100) < 20 && dungeon.find("Floresta do Desafio") == std::string::npos && dungeon.find("Torre Sombria") == std::string::npos) { h.add("ev_fert", 1, 20); m = "Você encontrou: Fertilizante"; }
    static const int C[5] = {RITAS, DICE, SPHINX, LOTTERY, TORNADO}; h.add(key(C[r.below(5)], "c"), 1, 20);
    if (r.below(100) < 35) { int p = r.below(9) + 1; h.add("ev_pz" + std::to_string(p), 1, 99); m = "Você encontrou: Peça do Quebra-Cabeça " + std::to_string(p); } return m; }

struct App {
    Data D; Host H; Rng rng; int ev = -1, cur = 0, frame = 0, msgT = 0; std::string msg, popT; Prize popP; bool pop = false; float acc = 0; Pad pend; std::vector<Draw> list; float ox = 0, oy = 0, sc = 1, bx = 0, by = 0; const std::vector<Nd>* N = nullptr;
    float K(const char* n, float d) const { auto i = D.k.find(n); return i == D.k.end() ? d : i->second; }
    std::string T(int id, const std::string& a = "", const std::string& b = "") const { auto i = D.str.find(id); std::string s = i == D.str.end() ? "" : i->second; size_t p; if ((p = s.find("@1")) != std::string::npos) s.replace(p, 2, a); else if ((p = s.find('@')) != std::string::npos) s.replace(p, 1, a); if ((p = s.find("@2")) != std::string::npos) s.replace(p, 2, b); return s; }
    static std::string S(int v) { return std::to_string(v); }
    void snd(const char* n) { auto i = D.snd.find(n); if (i != D.snd.end() && H.sfx) H.sfx(i->second); }
    void say(const std::string& s) { msg = s; msgT = 150; }
    std::string name(int e) const { static const int I[N_EV] = {11230, 8788, 8791, 8792, 8793, 8794, 10772, 8795, 0}; if (!I[e]) return "Álbum da História"; if (e == TORNADO) return "Tornado Texugo";   // nome escrito na arte @br
         std::string n = T(I[e]); return n.substr(0, n.find('(')); }   // o texto traz a data da epoca entre parenteses

    // ---- moedas: 1 a cada 30 min (str 11217), ate 5 gratis; em falta, troca por GP ganho jogando
    int coins(int e) { int per = std::max(1, (int)K("coinMin", 30) / (season(e, H.md()) ? 2 : 1)), cap = (int)K("coinCap", 5), now = H.minute(), t = H.get(key(e, "t")), c = H.get(key(e, "c")); if (!t || t > now) { if (!t) c += 3; H.set(key(e, "c"), c); H.set(key(e, "t"), now); return c; }
        int n = (now - t) / per; if (n > 0) { if (c < cap) { c = std::min(cap, c + n); H.set(key(e, "c"), c); } H.set(key(e, "t"), t + n * per); } return c; }
    bool pay(int e) { int c = coins(e); if (c <= 0) { say("Sem moedas. X: trocar " + S((int)K("coinGp", 1000)) + " GP por 1 moeda"); return false; } H.set(key(e, "c"), c - 1); return true; }
    void buy(int e) { int g = (int)K("coinGp", 1000); if (H.gp() < g) { say("GP insuficiente"); return; } H.addGp(-g); H.add(key(e, "c"), 1, 99); say("+1 moeda"); }
    // ---- premios
    Prize roll(int z) { auto& v = D.zone[z]; int s = 0; for (auto& p : v) s += p.w; int r = rng.below(s); for (auto& p : v) if ((r -= p.w) < 0) return p; return v[0]; }
    std::string label(const Prize& p) const { return p.id ? H.item(p.id) + (p.n > 1 ? " x" + S(p.n) : "") : S(p.n) + " GP"; }
    void win(const Prize& p, const std::string& t) { if (p.id) H.give(p.id, p.n); else if (p.n) H.addGp(p.n); popP = p; popT = t; pop = true; }

    bool open(const std::string& dir, uint32_t seed) { if (!D.ok && !D.load(dir)) return false; rng = Rng(seed | 1); ev = -1; pop = false; msgT = 0; acc = 0; pend = Pad(); int d = H.day(); if (H.get("ev_day") != d) { H.set("ev_day", d); H.add("ev_water", 3, 20); int p = rng.below(9) + 1; H.add("ev_pz" + S(p), 1, 99); say("Presente do dia: Peça do Quebra-Cabeça " + S(p)); } return true; }
    bool update(float dt, const Pad& p) { pend.left = p.left; pend.right = p.right;
#define EVP(f) pend.f |= p.f
        EVP(a); EVP(b); EVP(x); EVP(l1); EVP(r1); EVP(start); EVP(leftHit); EVP(rightHit); EVP(upHit); EVP(downHit);
#undef EVP
        acc = std::min(acc + dt, 0.2f); while (acc >= TICK) { acc -= TICK; if (!tick(pend)) return false; pend.clear(); } return true; }
    void enter(int e) { ev = e; st = 0; t = 0; pop = false; msgT = 0; sel = 0; if (usesCoin(e)) coins(e); if (e == RITAS && H.bgm) { auto i = D.snd.find("bgm_natal"); H.bgm(i == D.snd.end() ? "" : i->second); } if (e == DICE) board(); if (e == LOTTERY || e == TORNADO) fillShow(); }
    void leave() { if (ev == RITAS && H.bgm) H.bgm(""); ev = -1; }
    int st = 0, sel = 0; float t = 0;   // estado do evento aberto
    bool tick(const Pad& p) {
        frame++; if (msgT > 0) msgT--;
        if (pop) { if (p.a || p.b) pop = false; return true; }
        if (ev < 0) { if (p.b) return false; int c = cur % 3, r = cur / 3; if (p.leftHit) c = (c + 2) % 3; if (p.rightHit) c = (c + 1) % 3; if (p.upHit) r = (r + 2) % 3; if (p.downHit) r = (r + 1) % 3; cur = r * 3 + c; if (p.a) enter(cur); return true; }
        t += TICK; if (p.a) msgT = 0;
        switch (ev) { case RITAS: ritas(p); break; case DICE: dice(p); break; case SPHINX: sphinx(p); break; case PUZZLE: puzzle(p); break; case SOCKS: socks(p); break; case TREE: treeStep(p); break; case LOTTERY: lottery(p); break; case TORNADO: tornado(p); break; default: album(p); }
        return true; }

    // ================= Natal da Misty (medidas em px do layout 1024x768; passos e estados do painel original)
    struct RObj { float x, y; int k; int land; }; std::vector<RObj> ro; std::vector<int> basket; float px = 221, tm = 0, spawnT = 0, fev = 0; int dir = 1, walk = 0, stage = 1, got = 0, goal = 0, score = 0, fcount = 0, need[3] = {0}; bool done[3] = {false}, won = false, record = false;
    enum { R_DLG, R_COUNT, R_PLAY, R_END, R_RES };
    void missions() { for (int i = 0; i < 3; i++) { need[i] = 2 + rng.below(3); done[i] = false; } }
    void rstage() { ro.clear(); basket.clear(); px = 221; dir = 1; walk = 0; tm = K("ritasTime", 60); goal = (int)K("ritasGoal", 12) + 4 * (stage - 1); got = fcount = 0; fev = 0; spawnT = 0; missions(); st = R_COUNT; t = 0; snd("ritas_countdown"); }
    void ritas(const Pad& p) {
        if (st == R_DLG) { if (p.b) { leave(); return; } if (p.x) buy(RITAS); if (p.upHit || p.downHit) sel ^= 1;
            if (p.a && sel == 0 && pay(RITAS)) { stage = 1; score = 0; rstage(); } else if (p.a && sel == 1) { if (H.get("ev_ritas_box") > 0) { H.add("ev_ritas_box", -1); snd("ritas_reward_open"); int q = rng.below(100); win(roll(q < 5 ? 2 : q < 30 ? 1 : 0), T(11215)); } else say("Nenhuma caixa. Vença uma fase para ganhar uma."); } return; }
        if (st == R_COUNT) { int a = (int)(t - TICK), b = (int)t; if (a != b && b < 4) snd(b == 3 ? "ritas_countdown_start" : "ritas_countdown"); if (t >= 4) { st = R_PLAY; t = 0; } return; }
        if (st == R_END) { if (t >= 4) { if (won) { stage++; rstage(); } else { st = R_RES; t = 0; int b = H.get("ev_ritas_best"); record = score > b; if (record) H.set("ev_ritas_best", score); } } return; }
        if (st == R_RES) { if (p.a || p.b) { st = R_DLG; sel = 0; } return; }
        if (p.start || p.b) { finish(false); return; }
        int d = (int)p.right - (int)p.left; if (d) { dir = d; walk++; px = std::max(240.f - 20, std::min(705.f, px + d * K("ritasStep", 5))); }
        if (fev > 0) { fev -= TICK; if (fev <= 0) { fev = 0; missions(); fcount = 0; ro.erase(std::remove_if(ro.begin(), ro.end(), [](const RObj& o) { return o.k == 3; }), ro.end()); } } else { float was = tm; tm -= TICK; if (tm <= 10 && (int)was != (int)tm && tm > 0) snd("ritas_countdown"); }
        float sp = 1 + 0.12f * std::min(stage - 1, 8);
        if ((spawnT -= TICK) <= 0) { spawnT = fev > 0 ? 0.28f : 0.95f / sp; ro.push_back({250.f + 47 * rng.below(12), 150, fev > 0 ? 3 : rng.below(3), 0}); }
        float cx = dir > 0 ? 55 : 4, cw = dir > 0 ? 59 : 53, cy = 520; static const float V[4] = {150, 175, 200, 260};   // retangulos de coleta do layout
        for (auto& o : ro) { if (o.land) { o.land++; continue; } float y0 = o.y + 40; o.y += V[o.k] * sp * TICK; float y1 = o.y + 40, m = o.x + 20;
            if (y1 >= cy && y0 <= cy + 28 && m >= px + cx && m <= px + cx + cw && (o.k == 3 || (int)basket.size() < (int)K("ritasCap", 10))) { o.land = 99; score += o.k == 3 ? 30 : 10; snd(o.k == 3 ? "ritas_get_object_bonus" : "ritas_get_object"); if (o.k == 3) fcount++; else basket.push_back(o.k); }
            else if (o.y + 40 >= 571) { o.y = 531; o.land = 1; if (o.k < 3 && fev <= 0) tm -= 1; } }   // item perdido tira tempo
        ro.erase(std::remove_if(ro.begin(), ro.end(), [](const RObj& o) { return o.land > 11; }), ro.end());
        if (p.upHit && !basket.empty()) { basket.pop_back(); snd("ritas_empty_basket_top"); }
        float c = px + 58; if (p.a && !basket.empty() && c >= 745 && c <= 848) {   // entrega: conta tudo e procura sequencias iguais ao pedido
            got += (int)basket.size(); score += 5 * (int)basket.size(); snd("ritas_empty_basket"); int run = 0, last = -1; auto close = [&] { if (last >= 0 && run == need[last]) done[last] = true; };
            for (int k : basket) { if (k == last) run++; else { close(); last = k; run = 1; } } close(); basket.clear();
            if (done[0] && done[1] && done[2] && fev <= 0) { fev = K("ritasFever", 10); spawnT = 0; ro.clear(); snd("ritas_bonus_time_start"); } }
        if (got >= goal && fev <= 0) finish(true); else if (tm <= 0) { tm = 0; finish(false); } }
    void finish(bool ok) { won = ok; st = R_END; t = 0; snd(ok ? "ritas_stageclear" : "ritas_gameover"); if (ok) { H.add("ev_ritas_box", 1, 99); score += 100 * stage; } }

    // ================= Tabuleiro GC: 24 casas, dois dados, dupla joga de novo, premio por casa e por volta
    enum { B_IDLE, B_ROLL, B_MOVE }; int die[2] = {0, 0}, left = 0, lap = 0, pos = 0; bool twice = false; Prize tile[24];
    void board() { pos = H.get("ev_dice_pos") % 24; lap = H.get("ev_dice_lap"); Rng keep = rng; rng = Rng(lap * 7919u + 77); rng.next(); for (int i = 0; i < 24; i++) tile[i] = i ? roll(i % 6 ? 0 : 1) : Prize(); rng = keep; }
    void dice(const Pad& p) {
        if (st == B_IDLE) { if (p.b) { leave(); return; } if (p.x) buy(DICE); if (p.a) { if (twice) twice = false; else if (!pay(DICE)) return; st = B_ROLL; t = 0; snd("rolldice"); } return; }
        if (st == B_ROLL) { if (frame % 4 == 0) { die[0] = rng.below(6); die[1] = rng.below(6); } if (t >= 1) { left = die[0] + die[1] + 2; twice = die[0] == die[1]; st = B_MOVE; t = 0; } return; }
        if (t < 25 * TICK) return; t = 0; snd("dice"); pos = (pos + 1) % 24; left--; Prize lp; bool lapped = pos == 0;
        if (lapped) { lap++; H.set("ev_dice_lap", lap); board(); pos = 0; lp = roll(lap % 5 ? 1 : 2); }
        H.set("ev_dice_pos", pos); if (left <= 0) { st = B_IDLE; if (pos) win(tile[pos], twice ? T(4987) : "Prêmio da casa"); else if (twice) say(T(4987)); }
        if (lapped) { bool both = pop; Prize q = popP; std::string qt = popT; win(lp, T(4970, label(lp))); if (both) popT = qt + " " + label(q); } }

    // ================= Esfinge: O ou X; errar ou deixar o tempo acabar encerra
    enum { QZ_DLG, QZ_ASK, QZ_OK, QZ_BAD }; int right = 0, img = -1; bool truth = false, usedQ = false; std::string ask, prop; std::vector<int> old;
    void question() { st = QZ_ASK; t = 0; truth = rng.below(2); img = -1; int n = (int)D.photo.size(), id, tries = 0; bool ph = rng.below(2);
        do { id = ph ? rng.below(n) : 1000 + rng.below((int)D.quiz.size()); } while (std::find(old.begin(), old.end(), id) != old.end() && ++tries < 50); old.push_back(id);
        if (ph) { img = id; ask = "O nome desta foto é"; prop = D.photo[id]; if (!truth) do prop = D.photo[rng.below(n)]; while (prop == D.photo[id]); } else { auto& q = D.quiz[id - 1000]; ask = q.ask; prop = truth ? q.right : q.wrong[rng.below((int)q.wrong.size())]; } }
    void sphinx(const Pad& p) {
        int mx = (int)K("quizMax", 10); if (st == QZ_DLG) { if (p.b) { leave(); return; } if (p.x) buy(SPHINX); if (p.a && pay(SPHINX)) { right = 0; old.clear(); sel = 0; question(); } return; }
        if (st == QZ_ASK) { if (p.leftHit || p.rightHit) sel ^= 1; if (p.a || t >= K("quizTime", 10)) { bool ok = p.a && (sel == 0) == truth; st = ok ? QZ_OK : QZ_BAD; t = 0; if (ok) right++; snd(ok ? "ritas_get_object_bonus" : "ritas_gameover"); } return; }
        if (t < 3 && !p.a) return; if (st == QZ_OK && right < mx) { question(); return; }
        st = QZ_DLG; if (right > H.get("ev_sphinx_best")) H.set("ev_sphinx_best", right); if (right >= 3) { bool first = right >= mx && H.get("ev_sphinx_day") != H.day(); if (first) H.set("ev_sphinx_day", H.day()); win(roll(first ? 2 : right >= mx ? 1 : 0), "Respostas certas: " + S(right)); }   // premio alto so na 1a vez do dia
         else say("Respostas certas: " + S(right) + ". Prêmio a partir de 3."); }

    // ================= Quebra-Cabeca Premiado: 9 pecas
    void puzzle(const Pad& p) {
        if (p.b) { leave(); return; } if (p.leftHit) sel = sel == 9 ? 8 : sel % 3 ? sel - 1 : sel + 2; if (p.rightHit) sel = sel == 9 ? 6 : sel % 3 < 2 ? sel + 1 : sel - 2; if (p.upHit) sel = sel == 9 ? 8 : sel < 3 ? 9 : sel - 3; if (p.downHit) sel = sel == 9 ? 2 : sel > 5 ? 9 : sel + 3; if (!p.a) return;
        auto k = [](int i) { return "ev_pz" + std::to_string(i + 1); };
        if (sel < 9) { if (H.get(k(sel)) > 0) { H.add(k(sel), -1); win(roll(0), T(5971)); } else say("Você não tem esta peça"); return; }
        for (int i = 0; i < 9; i++) if (H.get(k(i)) < 1) { say("Faltam peças do quebra-cabeça"); return; } for (int i = 0; i < 9; i++) H.add(k(i), -1); snd("ritas_reward_open"); win(roll(3), T(5972)); }

    // ================= Pendurar Meia
    int sockWait(int i) { int h = H.get("ev_sh" + S(i)); return h ? std::max(0, h + (int)K("sockMin", 30) - H.minute()) : -1; }
    bool sock(int i, bool quiet) { std::string n = "ev_sn" + S(i), h = "ev_sh" + S(i); int w = sockWait(i); if (w == 0) { H.set(h, 0); static const int Z[3] = {0, 1, 2}; win(roll(Z[i]), "Presente da meia"); return true; }
        if (w > 0) { if (!quiet) say(T(8251)); return false; } if (H.get(n) < 1) { if (!quiet) say(T(8214)); return false; } H.add(n, -1); H.set(h, H.minute()); say(T(8213, S((int)K("sockMin", 30)))); return true; }
    void socks(const Pad& p) { if (p.b) { leave(); return; } if (p.upHit) sel = (sel + 2) % 3; if (p.downHit) sel = (sel + 1) % 3; if (p.a) sock(sel, false); if (p.x) for (int i = 0; i < 3; i++) if (sock(i, true) && pop) break; }

    // ================= Floresta GC: estado*10+regas (0 vazio, 1-4 verde, 5-8 dourada, 9 seca)
    int land = 0; std::string trk(int i) const { return "ev_tr" + std::to_string(land) + "_" + std::to_string(i); }
    static void spot(int i, float& x, float& y) { x = 262 + (i % 5) * 80 + (i / 5) * 34; y = 215 + (i / 5) * 84 + (i % 2) * 26; }   // [EST] as posicoes nao estao no cliente
    void treeStep(const Pad& p) {
        if (p.b) { leave(); return; } if (p.l1) land = (land + 3) % 4; if (p.r1) land = (land + 1) % 4; if (p.leftHit) sel = sel / 5 * 5 + (sel + 4) % 5; if (p.rightHit) sel = sel / 5 * 5 + (sel % 5 + 1) % 5; if (p.upHit || p.downHit) sel = (sel + 5) % 10;
        int v = H.get(trk(sel)), s = v / 10, w = v % 10; bool grow = s && s != 4 && s < 8;
        if (p.a) { if (!s) { H.set(trk(sel), 10); snd("asnd_treefruit"); } else if (s == 9) H.set(trk(sel), 0);
            else if (grow) { if (H.get("ev_water") < 1) { say("Sem água no regador. Complete missões para conseguir mais."); return; } H.add("ev_water", -1); snd("asnd_treewater"); if (++w >= 3) { s++; w = 0; } H.set(trk(sel), s * 10 + w); }
            else { H.set(trk(sel), 0); snd("asnd_treefruit"); std::string k = "ev_tw" + S(land); H.add(k, 1); if (H.get(k) >= 10) { H.set(k, 0); win(roll(3), "Prêmio continental"); } else win(roll(s == 8 ? 2 : 1), s == 8 ? T(8475) : T(8474)); } }
        if (p.x) { if (s < 1 || s > 3) { say(T(8459)); return; } if (H.get("ev_fert") < 1) { say("Sem fertilizante. " + T(8472).substr(3)); return; } H.add("ev_fert", -1); snd("asnd_treewater"); int r = rng.below(100), g = (int)K("fertGold", 35), d = (int)K("fertKill", 20); H.set(trk(sel), r < g ? (s + 4) * 10 + w : r < g + d ? 90 : (s + 1) * 10); } }

    // ================= Cartao Premiado
    Prize show[8], card[3]; int open_ = 0, grade = 0; bool hit = false;
    void fillShow() { for (int i = 0; i < 8; i++) { static const int Z[8] = {0, 0, 0, 1, 1, 1, 2, 3}; int k = 0; do { show[i] = D.zone[Z[i]][rng.below((int)D.zone[Z[i]].size())]; bool dup = false; for (int j = 0; j < i; j++) dup |= show[j].id == show[i].id && show[j].n == show[i].n; if (!dup) break; } while (++k < 40); } }
    int pickShow() { int r = rng.below(100); return r < 60 ? rng.below(3) : r < 90 ? 3 + rng.below(3) : r < 98 ? 6 : 7; }
    void three(Prize* o, int& idx) { int a = rng.below(8), b = (a + 1 + rng.below(3)) % 8, c = (b + 1 + rng.below(3)) % 8; if (idx >= 0) a = b = c = idx; o[0] = show[a]; o[1] = show[b]; o[2] = show[c]; }
    void lottery(const Pad& p) {
        if (st == 0) { if (p.b) { leave(); return; } if (p.x) buy(LOTTERY); if (p.a && pay(LOTTERY)) { hit = rng.below(100) < 30; int i = hit ? pickShow() : -1; three(card, i); open_ = 0; st = 1; } return; }
        if (st == 1) { if (p.a || p.x) { open_ = p.x ? 3 : open_ + 1; snd("rickoon_tornado_swap"); if (open_ >= 3) { st = 2; t = 0; } } return; }
        if (t > 0.6f) { st = 0; if (hit) { snd("rickoon_tornado_congratulation"); win(card[0], T(10772)); } else { H.add("ev_dream", 1); say("Sonho Perdido x" + S(H.get("ev_dream"))); } } }

    // ================= Tornado da Sorte: troca a cada 0,1 s; tres diferentes = 1 ponto; 5 pontos = giro da sorte
    Prize slot[3]; bool lucky = false;
    void tornado(const Pad& p) {
        if (st == 0) { if (p.b) { leave(); return; } if (p.x) buy(TORNADO); if (p.a) { lucky = H.get("ev_tornado_pt") >= 5; if (lucky) H.add("ev_tornado_pt", -5); else if (!pay(TORNADO)) return; st = 1; t = 0; snd("rickoon_tornado_skill"); } return; }
        if (st == 1) { if (frame % 6 == 0) for (auto& q : slot) q = show[rng.below(8)]; if (p.a || t > 6) { int r = rng.below(100), i = lucky ? 6 + rng.below(2) : r < 25 ? pickShow() : -1; three(slot, i); if (!lucky && r >= 80) slot[1] = slot[0]; st = 2; t = 0; snd(lucky ? "rickoon_tornado_lucky" : "rickoon_tornado_stop"); } return; }
        if (t < 0.8f) return; st = 0; auto eq = [](const Prize& a, const Prize& b) { return a.id == b.id && a.n == b.n; };
        if (lucky || (eq(slot[0], slot[1]) && eq(slot[1], slot[2]))) { snd("rickoon_tornado_congratulation"); win(slot[0], name(TORNADO)); } else if (!eq(slot[0], slot[1]) && !eq(slot[1], slot[2]) && !eq(slot[0], slot[2])) { H.add("ev_tornado_pt", 1); say("+1 ponto"); } else say("Tente outra vez"); }
    void album(const Pad& p) { int n = (int)D.photo.size(), d = (int)p.rightHit - (int)p.leftHit + 10 * ((int)p.downHit - (int)p.upHit + (int)p.r1 - (int)p.l1); if (p.b) { leave(); return; } sel = (sel + d + n) % n; }

    // ================= desenho (640x480)
    Draw& add(Draw::K k, const std::string& s) { list.emplace_back(); list.back().k = k; list.back().s = s; return list.back(); }
    void rect(float x, float y, float w, float h, uint32_t c, float a = 1) { Draw& d = add(Draw::RECT, ""); d.x = x; d.y = y; d.sw = w; d.sh = h; d.rgb = c; d.a = a; }
    void text(const std::string& s, float x, float y, float px_, uint32_t c = 0xffffff, int al = 1) { if (s.empty()) return; Draw& d = add(Draw::TEXT, s); d.x = x; d.y = y; d.sh = px_; d.rgb = c; d.n = al; }
    float wrap(const std::string& s, float x, float y, float w, float px_, uint32_t c, int al) { std::istringstream in(s); std::string l; while (std::getline(in, l)) { std::istringstream q(l); std::string a, o; while (q >> a) { std::string n = o.empty() ? a : o + " " + a; if (!o.empty() && H.width(n, px_) > w) { text(o, x, y, px_, c, al); y += px_ * 1.25f; o = a; } else o = n; } text(o, x, y, px_, c, al); y += px_ * 1.25f; } return y; }
    void spr(const Q& q, float x, float y, float w, float h, float a = 1) { if (!q.on) return; Draw& d = add(Draw::SPRITE, q.tex); d.u = q.u; d.v = q.v; d.w = q.w; d.h = q.h; d.x = x; d.y = y; d.sw = w; d.sh = h; d.a = a; }
    void prize(const Prize& p, float x, float y, float s) { if (p.id) { Draw& d = add(Draw::SPRITE, "#" + S(p.id)); d.x = x; d.y = y; d.sw = d.sh = s; if (p.n > 1) text(S(p.n), x + s - 1, y + s * 0.66f, s * 0.32f, 0xffffff, 2); } else if (p.n) { rect(x + s * 0.08f, y + s * 0.1f, s * 0.84f, s * 0.8f, 0x101828, 0.6f); text(S(p.n), x + s / 2, y + s * 0.18f, s * 0.36f, 0xffd35a); text("GP", x + s / 2, y + s * 0.55f, s * 0.3f, 0xffd35a); } }
    void fit(const char* scr, float x, float y, float w, float h, float bottom = 456, float cx = 320) { N = &D.nodes[scr]; sc = std::min(640 / w, bottom / h); ox = x; oy = y; bx = cx - w * sc / 2; by = (bottom - h * sc) / 2; }
    float X(float v) const { return bx + (v - ox) * sc; } float Y(float v) const { return by + (v - oy) * sc; }
    static bool ends(const std::string& a, const std::string& b) { return a.size() >= b.size() && !a.compare(a.size() - b.size(), b.size(), b); }
    const Nd* nd(const std::string& tail) const { for (auto& n : *N) if (ends(n.path, tail)) return &n; return nullptr; }
    void put(const Nd& n, int s = 0, float dx = 0, float dy = 0, float a = 1) { spr(n.q[n.q[s].on ? s : 0], X(n.x + dx), Y(n.y + dy), n.w * sc, n.h * sc, a); }
    void one(const std::string& tail, int s = 0) { if (auto n = nd(tail)) put(*n, s); }
    void at(const std::string& tail, float x, float y, int s = 0) { if (auto n = nd(tail)) put(*n, s, x - n->x, y - n->y); }
    void group(const std::string& has, std::initializer_list<const char*> skip = {}) { for (auto& n : *N) if (n.vis && n.q[0].on && n.path.find(has) != std::string::npos) { bool no = false; for (auto s : skip) no |= n.path.find(s) != std::string::npos; if (!no) put(n); } }
    void val(const std::string& tail, const std::string& s, uint32_t c = 0xffffff, int al = 1) { if (auto n = nd(tail)) { float h = std::max(11.f, std::min(n->h, 22.f) * sc * 0.8f); text(s, al == 0 ? X(n->x) : al == 2 ? X(n->x + n->w) : X(n->x + n->w / 2), Y(n->y + n->h / 2) - h * 0.85f, h, c, al); } }
    const std::vector<Draw>& drawList() {
        list.clear(); rect(0, 0, 640, 480, 0x0e1624);
        switch (ev) { case RITAS: dRitas(); break; case DICE: dDice(); break; case SPHINX: dSphinx(); break; case PUZZLE: dPuzzle(); break; case SOCKS: dSocks(); break; case TREE: dTree(); break; case LOTTERY: dLottery(); break; case TORNADO: dTornado(); break; case ALBUM: dAlbum(); break; default: dMenu(); }
        if (msgT > 0 && !pop) { float w = std::min(600.f, H.width(msg, 15) + 24); int nl = 1 + (int)(H.width(msg, 15) / 570) + (int)std::count(msg.begin(), msg.end(), '\n'); rect(320 - w / 2, 226, w, 10 + 19.f * nl, 0x05080f, 0.9f); wrap(msg, 320, 231, 580, 15, 0xffd35a, 1); }
        if (pop) { rect(0, 0, 640, 480, 0, 0.55f); rect(150, 150, 340, 176, 0x3d5272); rect(152, 152, 336, 172, 0x1a2740); wrap(popT, 320, 164, 320, 15, 0xffd35a, 1); prize(popP, 292, 214, 56); text(label(popP), 320, 280, 15); text("A: continuar", 320, 304, 12, 0xa9b8d0); }
        return list; }
    void hint(const std::string& s) { text(s, 320, 460, 13, 0xc8d2e6); }
    std::string buyHint() { return "    X: moeda por " + S((int)K("coinGp", 1000)) + " GP    B: voltar"; }

    void dMenu() {
        text("Eventos", 320, 10, 22); int md = H.md();
        for (int i = 0; i < N_EV; i++) { float x = 14 + (i % 3) * 206, y = 42 + (i / 3) * 136; rect(x, y, 200, 130, i == cur ? 0xffd35a : 0x3d5272); rect(x + 2, y + 2, 196, 126, 0x24344c); auto q = D.post.find(KEY[i]); if (i == TORNADO) { spr(D.icon[582430].first, x + 60, y + 8, 80, 80); q = D.post.end(); } if (q != D.post.end()) { float k = std::min(80 / q->second.h, 90 / q->second.w); spr(q->second, x + 100 - q->second.w * k / 2, y + 8, q->second.w * k, q->second.h * k); }
            text(name(i), x + 100, y + 92, 14); if (season(i, md)) { rect(x + 4, y + 4, 62, 16, 0xb03030); text("EVENTO", x + 35, y + 6, 11); }
            text(usesCoin(i) ? "Moedas: " + S(H.get(key(i, "c"))) : "", x + 100, y + 110, 12, 0xa9b8d0); }
        hint(std::string(newYear(md) ? "Ano Novo: EXP e GP +10% nas missões    " : "") + "A: abrir    B / L1: minijogos"); }

    void dRitas() {
        if (st == R_DLG || st == R_RES) {
            if (st == R_DLG) { fit("ritas", 374, 60, 310, 543); const std::string R = "/rankingdlg/"; group(R, {"help_plancard", "_over", "btn_start", "btn_openbox", "btn_help", "myrank_back", "level_img", "divideline", "btn_allrank", "btn_myrank", "btn_close"}); one("rankingdlg/myrank_over");
                int c = coins(RITAS), b = H.get("ev_ritas_best"), bx_ = H.get("ev_ritas_box"); val("static_left_coin", T(11231), 0xffffff, 0); val("static_left_coin_value", S(c)); text(T(11213), X(529), Y(275), 15, 0xffd35a); text(S(b), X(529), Y(300), 34); if (!b) wrap(T(11212), X(529), Y(355), 190, 12, 0xe8d8c0, 1);
                val("static_primium", T(11215), 0xffffff, 0); val("static_primium_value", S(bx_), 0xffd35a); one("btn_start", sel == 0); one("btn_openbox", sel == 1); hint("A: escolher" + buyHint()); }
            else { fit("ritas", 374, 184, 312, 380); group("/resultdlg/", {"static", "specialbox", "btn_", "divideline"}); text("Pontos", X(530), Y(262), 15, 0xffd35a); text(S(score), X(530), Y(284), 32); text((record ? "Novo recorde!  " : T(11213) + ": ") + S(H.get("ev_ritas_best")), X(530), Y(352), 14, record ? 0xffd35a : 0xffffff); one("specialbox_img"); text(T(11232) + ": " + S(H.get("ev_ritas_box")), X(530), Y(480), 14); hint("A: continuar"); }
            return; }
        fit("ritas", 181, 125, 700, 538, 480); const std::string P = "ritaspanel/"; group("/ritaspanel/back/"); group("/goal_basket/speech"); one("goal_basket/npc"); one("stage_back"); val("static_stage_num", T(11221, S(stage)));
        for (int i = 0; i < 3; i++) { one("goal_basket/obj_icon" + S(i), done[i]); if (!done[i]) val("static_obj" + S(i), "x" + S(need[i]), 0x303030); }
        for (int i = 0; i < (int)basket.size() && i < 10; i++) if (auto n = nd(P + "ritas_obj_icon" + S(i))) put(*n, basket[i] == 1 ? 1 : basket[i] == 2 ? 3 : 0);
        for (auto& o : ro) if (auto n = nd(P + "obj" + S(o.k))) put(*n, 0, o.x - n->x, o.y - n->y, o.land ? 1 - o.land / 12.f : 1);
        static const int F[4] = {0, 1, 2, 3}; at(dir > 0 ? "lime_right" : "lime_left", px, 474, F[walk / 5 % 4]);
        one("score_back"); one("fever_icon"); one("box_icon"); val("static_fever_obj_num", S(fcount)); val("static_box_num", S(H.get("ev_ritas_box"))); val("static_game_score", S(score), 0xffd35a); text(S(got) + "/" + S(goal), X(320), Y(605), 16);
        { float k = std::max(0.f, std::min(1.f, tm / K("ritasTime", 60))); if (auto n = nd("progressbar/progressbar")) { Q q = n->q[0]; q.w *= k; spr(q, X(361), Y(643), 324 * sc * k, 10 * sc); } if (auto n = nd("time_back")) { float x = 361 + 324 * k - 24; put(*n, 0, x - n->x, 0); char b[8]; snprintf(b, sizeof b, "%02d:%02d", (int)ceilf(tm) / 60, (int)ceilf(tm) % 60); text(b, X(x + 24), Y(642), 12, tm <= 10 ? 0xffd35a : 0xffffff); } }
        if (fev > 0) text(std::string("Modo Especial ") + S((int)ceilf(fev)), X(530), Y(205), 20, 0xd03030);
        if (st == R_COUNT) { if (t < 3) one("cnt" + S(3 - (int)t)); else one("cnt0"); } if (st == R_END) one(won ? "gameclear_img" : "gameover_img");
        else if (t < 5) { rect(130, 100, 380, 40, 0x402010, 0.75f); text("A: passar os itens pra Misty", 320, 104, 13); text("Cima: descartar o último item    START: sair", 320, 121, 13); } }

    void dDice() {
        fit("dice", 289, 127, 484, 498); one("background");
        for (int i = 1; i < 24; i++) if (i % 6) if (auto n = nd("item_img" + S(i))) prize(tile[i], X(n->x + 2), Y(n->y + 2), 38 * sc);
        int c = coins(DICE), per = (int)K("coinMin", 30) / (season(DICE, H.md()) ? 2 : 1), w = std::max(0, H.get("ev_dice_t") + per - H.minute()); val("static_dice", S(c)); val("static_goal", S(lap)); val("static_min", c < (int)K("coinCap", 5) ? S(w) : "-"); val("static_sec", "min");
        for (int i = 0; i < 2; i++) if (auto n = nd("dice" + S(i) + "/dice_" + S(die[i]))) put(*n); one("play_button", st ? 3 : 1);
        if (auto n = nd("item_img" + S(pos))) { float hop = st == B_MOVE ? 14 * sinf(3.14159f * std::min(1.f, t / (25 * TICK))) : 0; at("player0", n->x + 1, n->y - 4 - hop); }
        hint((twice ? "A: jogar de novo" : "A: rolar os dados") + buyHint()); }

    void dSphinx() {
        bool q = st != QZ_DLG; fit("sphinx", 242, 150, 316, 359, 456, q && img >= 0 ? 432 : 320); for (auto& n : *N) if (n.vis && n.q[0].on && (n.path.find("dlg/background") != std::string::npos || n.path.find("sphinx_face_back") != std::string::npos || n.path.find("sphinx_info_view/") != std::string::npos) && n.path.find("btn") == std::string::npos) put(n); one("dlg/title");
        val("static_coin", T(8706), 0xffffff, 0); val("static_coin_num", S(coins(SPHINX))); val("static_difficulty", T(8707), 0xffffff, 0); val("static_difficulty_num", S(1 + std::min(2, right / 4)) + "/3", 0xffd35a); val("static_total_answer", T(8708), 0xffffff, 0); val("static_total_answer_num", S(q ? right : H.get("ev_sphinx_best")));
        float cx = X(400), w = 250 * sc; if (!q) { wrap(T(8702), cx, Y(335), w, 15, 0xffffff, 1); at("challenge_btn", 339, 442, 1); hint("A: desafiar" + buyHint()); return; }
        for (auto& n : *N) if (n.path.find("sphinx_quiz/background") != std::string::npos) put(n); val("static_second", T(8709), 0xffffff, 0); float k = st == QZ_ASK ? std::min(1.f, t / K("quizTime", 10)) : 0; for (int i = 0; i < 9; i++) at("sphinx_quiz/second", 352 + 18.f * i, 327, i / 9.f < k ? 0 : 1);
        if (img >= 0) { Q p; p.tex = "foto" + S(img); p.on = true; p.w = 0; spr(p, 18, 90, 190, 276); }
        if (st == QZ_ASK) { float y = wrap(ask, cx, Y(350), w, 14, 0xffffff, 1); text(prop + "?", cx, y + 2, 17, 0xffd35a); one("o_btn", sel == 0); one("x_btn", sel == 1); hint("Esquerda / direita: O ou X    A: responder"); }
        else if (st == QZ_OK) text("Resposta certa!", cx, Y(375), 20, 0x9be66a); else wrap(T(truth ? 8704 : 8705), cx, Y(360), w, 15, 0xff9090, 1); }

    void dPuzzle() {
        fit("puzzle", 164, 50, 483, 467); group("/back/"); one("/title"); val("static_1", T(5970), 0xffffff); val("static_2", T(5971), 0xffffff); val("static_4", T(5972)); one("btn_open", sel == 9);
        for (int i = 0; i < 9; i++) { int c = H.get("ev_pz" + S(i + 1)); auto a = nd("puzzle_board/piece_" + S(i + 1)), b = nd("reward_board/piece_" + S(i + 1)); if (!a || !b) continue; put(*a, 0, 0, 0, c ? 1 : 0.18f); text("x" + S(c), X(a->x + a->w - 5), Y(a->y + a->h - 17), 13, c ? 0xffffff : 0x8090a8, 2); put(*b, c ? (i == sel ? 1 : 0) : 3); if (i == sel) for (auto n : {a, b}) { float x = X(n->x), y = Y(n->y), w = n->w * sc, h = n->h * sc; rect(x, y, w, 2, 0xffd35a); rect(x, y + h - 2, w, 2, 0xffd35a); rect(x, y, 2, h, 0xffd35a); rect(x + w - 2, y, 2, h, 0xffd35a); } }
        wrap(T(5973), X(413), Y(424), 208 * sc, 10.5f, 0xd0dcec, 0); prize(D.zone[3][0], X(196), Y(447), 44 * sc); prize(D.zone[3][1], X(254), Y(447), 44 * sc); hint(sel < 9 ? "A: trocar a peça por um prêmio    B: voltar" : "A: abrir o Grande Prêmio    B: voltar"); }

    void dSocks() {
        fit("socks", 206, 136, 613, 487); group("/back_frame/"); one("socksTreeDlg/title"); static const char* C[3] = {"red", "blue", "yellow"}; static const int I[3] = {451100, 451110, 451120};
        for (int i = 0; i < 3; i++) { std::string c = C[i]; float k = H.get("ev_sk" + S(i)) / 100.f; int w = sockWait(i), n = H.get("ev_sn" + S(i)); if (auto m = nd("guage_socks_" + c + "/Middle")) { Q q = m->q[0]; spr(q, X(m->x - 3), Y(m->y), (m->w + 7) * k * sc, m->h * sc); } val("static_percent_socks_" + c, T(8215, S((int)(k * 100))));
            auto nm = D.icon.find(I[i]); val("static_socks_name_" + c, nm == D.icon.end() ? "" : nm->second.second, i == sel ? 0xffd35a : 0xffffff, 0); val("static_socks_number_pos_" + c, S(n), 0xffd35a); val("static_info_socks_" + c, w < 0 ? (n ? "Pronta para pendurar" : "") : w ? "Presente em " + S(w) + " min" : "Presente pronto!", w == 0 ? 0x9be66a : 0xc8d2e6);
            one("btn_hangup_socks_" + c, i == sel ? 1 : n || w == 0 ? 0 : 3); if (w >= 0) one("toggle_hangup_socks_" + c); }
        wrap(T(8214), X(512), Y(545), 540 * sc, 12, 0xd0dcec, 1); hint("Cima / baixo: meia    A: pendurar ou recolher    X: todas    B: voltar"); }

    void dTree() {
        fit("tree", 185, 95, 655, 463); static const int M[4] = {1, 2, 3, 4}; for (auto& n : *N) if (n.path.find("/bk_frame_box") != std::string::npos) put(n); group("worldmap_set" + S(M[land]) + "/"); group("/worldmap_bk_box"); group("/bk_description_box"); group("/bk_static_box"); one("event_plant_tree_box/title");
        for (int i = 0; i < 10; i++) { float x, y; spot(i, x, y); int s = H.get(trk(i)) / 10; if (s == 4 || s == 8) y += 2 * sinf(frame * 0.1f); if (!s) { at("earth_1", x - 20, y - 14); } else if (auto n = nd("tree_state_" + S(s))) put(*n, 0, x - n->w / 2 - n->x, y + 6 - n->h - n->y); if (i == sel) { float b = 2 * sinf(frame * 0.15f); rect(X(x) - 5, Y(y + 12) + b, 10, 3, 0xffd35a); rect(X(x) - 3, Y(y + 12) - 3 + b, 6, 3, 0xffd35a); } }
        int v = H.get(trk(sel)), s = v / 10; val("static_green_tree", T(8474), 0xffffff, 0); val("static_water", T(8476), 0xffffff, 0); val("static_fertilizers", T(8477), 0xffffff, 0); val("static_green_tree_value", "Colhidas: " + S(H.get("ev_tw" + S(land))) + "/10", 0xffd35a, 0); val("static_water_value", S(H.get("ev_water"))); val("static_fertilizers_value", S(H.get("ev_fert")));
        bool ripe = s == 4 || s == 8; if (ripe) one("btn_tree_reward_item"); else if (!s) one("btn_green_tree_item"); else if (s < 9) { one("btn_water_item"); one("btn_fertilizers_item", s < 4 ? 0 : 3); }
        text(s && s < 9 && !ripe ? "Regas: " + S(v % 10) + "/3" : "", X(385), Y(460), 13); wrap(T(8470) + "\n" + T(8471), X(228), Y(489), 575 * sc, 11, 0xe0d0b0, 0);
        hint(std::string(ripe ? "A: colher" : !s ? "A: plantar" : s == 9 ? "A: limpar" : "A: regar    X: fertilizar") + "    L1 / R1: continente    B: voltar"); }

    void dLottery() {
        fit("lottery", 315, 94, 381, 461); group("/back/", {"explain", "title_reward"}); one("back/title_reward"); wrap(st == 0 ? T(10773) : "Raspe os três campos!", X(466), Y(190), 206 * sc, 13, 0x203040, 0); if (auto n = nd("static_num_lottery")) text(S(coins(LOTTERY)), X(n->x + n->w / 2), Y(n->y) - 1, 13); for (int i = 0; i < 2; i++) { one("explain_num" + S(i)); if (auto n = nd("static_explain" + S(i))) text(T(10774 + i), X(n->x), Y(n->y), 10.5f, 0xffffff, 0); }
        for (int i = 0; i < 3; i++) if (auto n = nd("img_rect" + S(i))) { if (st) prize(card[i], X(n->x + 4), Y(n->y + 4), 60 * sc); if (!st || i >= open_) { Q q = D.post["scratch"]; q.u += 103 * i; q.w = 103; spr(q, X(n->x - 9), Y(n->y - 8), 86 * sc, 86 * sc); } }
        if (auto r = nd("reward_box_rect")) for (int i = 0; i < 5; i++) { float x = r->x + i * 56; at("lottery_dlg/reward_box", x, 489); static const int J[5] = {7, 6, 3, 4, 0}; prize(show[J[i]], X(x + 5), Y(494), 44 * sc); }
        if (!st) one("title_guide"); hint(st ? "A: raspar    X: raspar tudo" : "A: usar um cartão" + buyHint()); }

    void dTornado() {
        fit("tornado", 369, 140, 314, 425); group("tornado/background"); group("/rickoon_tornado_view/"); one("tornado/title"); group("/reward_view/"); one("img_coin"); one("img_lucky_coin"); auto c = D.icon.find(582430); val("static_coin_name", c == D.icon.end() ? "" : c->second.second, 0xffffff, 0); val("static_lucky_name", "Pontos", 0xffffff, 0); int pt = H.get("ev_tornado_pt"); val("static_coin_count", S(coins(TORNADO))); val("static_lucky_count", S(pt) + "/5");
        if (st && lucky) { one("lucky_item_slot"); one("lucky_item_slot_one"); if (auto n = nd("img_item1")) prize(slot[0], X(n->x + 4), Y(n->y + 4), 55 * sc); } else for (int i = 0; i < 3; i++) if (auto n = nd("img_item" + S(i))) prize(slot[i], X(n->x + 4), Y(n->y + 4), 55 * sc);
        for (int i = 0; i < 3; i++) if (auto n = nd("img_reward_item" + S(i))) prize(show[(frame / 165 * 3 + i) % 8], X(n->x + 8), Y(n->y + 8), 47 * sc);
        one(st == 1 ? "btn_stop" : pt >= 5 ? "btn_luckystart" : "btn_start", 1); hint(st == 1 ? "A: parar" : (pt >= 5 ? "A: giro da sorte" : "A: girar") + buyHint()); }

    void dAlbum() { int n = (int)D.photo.size(); text(name(ALBUM), 320, 10, 20); for (int k : {-2, 2, -1, 1, 0}) { Q q; q.on = true; q.tex = "foto" + S((sel + k + n) % n); float h = k == 0 ? 340 : k * k == 1 ? 220 : 150, w = h * 0.69f, x = 320 + k * (k * k == 1 ? 185 : 132); spr(q, x - w / 2, 215 - h / 2 + 10, w, h, k == 0 ? 1 : k * k == 1 ? 0.6f : 0.3f); }
        text(D.photo[sel], 320, 406, 20, 0xffd35a); text(S(sel + 1) + " / " + S(n), 320, 434, 13, 0xa9b8d0); hint("Esquerda / direita: foto    L1 / R1: pular 10    B: voltar"); }
};
}   // namespace events
