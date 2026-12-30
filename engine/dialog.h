// dialog.h: dialogos abertos por gatilho no meio da fase, textos de titulo e desafios relampago. Regras em docs/exe_clima.md.
// Dados: build/game/clima/{dialogs,titles,subjects}.txt e stages/<sala>/clima.txt (tools/clima_export.py).
// Estado e regras nao usam GL; o desenho (fim do arquivo) usa quadUV/rect/drawText do gcgame.cpp: incluir depois deles.
#pragma once
namespace dlg {
constexpr float FPS = 55;
struct Line { bool right; std::string por, who, text; float ms, mn; };
struct SubjDef { std::string kind, buff, text; int goal = 0; float time = 0, dur = 0; int item = 0, n = 0; };
struct Roll { std::vector<int> chars; std::vector<std::pair<int, int>> ids; };
inline std::map<std::string, std::vector<Line>> db; inline std::map<int, std::pair<std::string, std::string>> charPor;   // char -> retrato, nome
inline std::map<int, std::string> titles; inline std::map<int, SubjDef> subjDefs; inline std::string subjTitle, root; inline std::map<int, Roll> rolls;

// ---------------------------------------------------------------- estado
inline const std::vector<Line>* cur = nullptr; inline size_t idx = 0; inline float t = 0; inline bool instant = false; inline int heroChar = 0; inline std::string porL, porR;
inline std::vector<std::string> titleL; inline float titleT = 0;
struct Subj { const SubjDef* d = nullptr; int now = 0, comboBase = 0; float acc = 0, left = 0, age = 0; bool timer = false, sawMon = false; };
inline Subj sj; inline std::string banner; inline float bannerT = 0; inline int bannerK = 0;   // 0 inicio, 1 sucesso, 2 falha
inline std::function<void(const std::string&)> uiFx; inline std::function<void(const SubjDef&)> reward;
inline int nBack = 0, nSpec = 0;   // contadores do gcgame.cpp: golpe pelas costas, especial usado
inline float bAtk = 0, bDef = 0, bCrit = 0, bHp = 0;   // bonus do desafio, em segundos
inline float atkMul() { return bAtk > 0 ? 1.1f : 1; } inline float critAdd() { return bCrit > 0 ? 100.f : 0; }   // StatAttribute do BuffInfo: +10% ataque, +1,0 de chance critica
inline float hurtMul() { return bDef > 0 ? 1 / 1.5f : 1; }   // defesa +50% [INF: dano dividido por 1,5]

inline std::vector<int> ints(const std::string& s) { std::vector<int> v; std::istringstream is(s); std::string w; while (std::getline(is, w, ',')) if (w != "-" && !w.empty()) v.push_back(atoi(w.c_str())); return v; }
inline void load(const std::string& r) {
    root = r; std::string l, k; const std::string D = r + "/clima/"; std::vector<Line>* q = nullptr;
    auto rest = [](std::istringstream& is) { std::string s; std::getline(is, s); while (!s.empty() && s[0] == ' ') s.erase(0, 1); while (!s.empty() && s.back() == '\r') s.pop_back(); return s; };
    { std::ifstream f(D + "dialogs.txt"); while (std::getline(f, l)) { std::istringstream is(l); is >> k; if (k == "dlg") { is >> k; q = &db[k]; q->clear(); }
        else if (k == "say" && q) { Line n; std::string s; is >> s >> n.por >> n.ms >> n.mn >> n.who; n.right = s == "R"; for (char& c : n.who) if (c == '_') c = ' '; n.text = rest(is); n.ms /= 1000; n.mn /= 1000; q->push_back(n); }
        else if (k == "char") { int c; std::string p; is >> c >> p; charPor[c] = {p, rest(is)}; } } }
    { std::ifstream f(D + "titles.txt"); while (std::getline(f, l)) { std::istringstream is(l); int i; if (is >> i) titles[i] = rest(is); } }
    { std::ifstream f(D + "subjects.txt"); while (std::getline(f, l)) { std::istringstream is(l); is >> k; if (k == "title") subjTitle = rest(is); else if (k == "subj") { int i; SubjDef d; is >> i >> d.kind >> d.goal >> d.time >> d.buff >> d.dur >> d.item >> d.n; d.text = rest(is); subjDefs[i] = d; } } }
}
inline void loadRoom(const std::string& path) {   // troca de sala: fecha tudo; le os sorteios
    cur = nullptr; titleT = 0; sj = Subj(); bannerT = 0; rolls.clear(); std::ifstream f(path); std::string l, k; int n;
    while (std::getline(f, l)) { std::istringstream is(l); if (!(is >> k) || k != "subject" || !(is >> n)) continue; Roll& r = rolls[n];
        while (is >> k) { if (!k.compare(0, 6, "chars=")) r.chars = ints(k.substr(6)); else if (!k.compare(0, 4, "ids=")) { std::istringstream q(k.substr(4)); while (std::getline(q, k, ',')) { int a, b; if (sscanf(k.c_str(), "%d:%d", &a, &b) == 2) r.ids.push_back({a, b}); } } } }
}
inline bool isOpen() { return cur != nullptr; }
inline void seat() { const Line& L = (*cur)[idx]; (L.right ? porR : porL) = L.who == "player" ? charPor[heroChar].first : L.por; }
inline void open(const std::string& n) { auto i = db.find(n); if (i == db.end() || i->second.empty()) return; cur = &i->second; idx = 0; t = 0; porL = porR = ""; seat(); if (getenv("GCTEST_TRDBG")) fprintf(stderr, "dialogo %s (%zu falas)\n", n.c_str(), cur->size()); }
inline void showTitle(int id) { auto i = titles.find(id); if (i == titles.end()) return; titleL.clear(); std::istringstream is(i->second); std::string w; while (std::getline(is, w, '|')) titleL.push_back(w); titleT = 4; }   // [EST] 4 s na tela
// adv/skip = toque novo do botao. Fala sem tempo: 7 s ou botao; fala com tempo proprio: so passa depois do minimo.
inline bool tick(float dt, bool adv, bool skip, bool autoplay) {
    titleT -= dt; if (!cur) return false; t += dt; const Line& L = (*cur)[idx];
    if (instant || skip) { cur = nullptr; return skip && !instant; }
    if (t > L.ms || ((adv || (autoplay && t > 0.4f)) && t >= L.mn && t > 0.15f)) { t = 0; if (++idx >= cur->size()) cur = nullptr; else seat(); return true; }
    return false;
}
// ---------------------------------------------------------------- desafio relampago
inline void say(const SubjDef& d, int k) { banner = d.text; bannerK = k; bannerT = (k == 0 ? 275 : k == 1 ? 145 : 110) / FPS;
    static const char* N[3] = {"Start", "Success", "Failed"}; if (uiFx) for (int i = 1; i <= (k == 1 ? 6 : 2); i++) uiFx("Dun_Mission_" + std::string(N[k]) + "_0" + std::to_string(i)); }
inline void subject(int ord, int combo) {   // sorteio em sequencia: cada id tem sua porcentagem, o proximo so roda se o anterior falhou
    auto r = rolls.find(ord); if (r == rolls.end()) return; auto& R = r->second; if (!R.chars.empty() && std::find(R.chars.begin(), R.chars.end(), heroChar) == R.chars.end()) return;
    static const char* force = getenv("GCTEST_SUBJ"); int pick = -1; for (auto& q : R.ids) if (rand() % 100 < q.second) { pick = q.first; break; } if (force) pick = atoi(force);
    auto d = subjDefs.find(pick); if (d == subjDefs.end()) return; sj = Subj(); sj.d = &d->second; sj.comboBase = combo; sj.left = sj.d->time; say(*sj.d, 0); fprintf(stderr, "desafio %d %s %d\n", pick, sj.d->kind.c_str(), sj.d->goal); }
struct Seen { int alive, combo; bool back; bool special; float dmg; bool died; };   // o que aconteceu neste quadro
inline void subjTick(float dt, const Seen& s) {
    for (float* b : {&bAtk, &bDef, &bCrit, &bHp}) *b = fmaxf(0, *b - dt); bannerT -= dt; if (!sj.d) return; const SubjDef& d = *sj.d; const std::string& k = d.kind; sj.age += dt;
    if (d.time > 0) { if (bannerT <= 0 && !sj.timer) { sj.timer = true; sj.now = 0; sj.comboBase = s.combo; } if (sj.timer) sj.left -= dt; }   // o relogio so anda depois que o aviso some
    if (s.alive > 0) sj.sawMon = true; bool clear = s.alive == 0 && (sj.sawMon || sj.age > 2);
    if (k == "combo") { if (s.combo < sj.comboBase) sj.comboBase = 0; sj.now = s.combo - sj.comboBase; }
    else if (k == "back") sj.now += s.back; else if (k == "special") sj.now += s.special; else if (k == "hit") sj.now += s.dmg > 0; else if (k == "damage") { sj.acc += s.dmg; sj.now = (int)sj.acc; } else if (k == "die") sj.now += s.died;
    bool reach = k == "combo" || k == "back", limit = !reach && k != "clear"; int r = 0;
    if (limit && sj.now > d.goal) r = 2; else if (reach && sj.now >= d.goal) r = 1; else if (d.time > 0 && sj.left <= 0) r = 2; else if (clear) r = reach ? 2 : 1;
    if (!r) return; say(d, r); fprintf(stderr, "desafio %s (%d/%d)\n", r == 1 ? "cumprido" : "falhou", sj.now, d.goal);
    if (r == 1) { (d.buff == "ATTACK_UP" ? bAtk : d.buff == "DEFFNSE_UP" ? bDef : d.buff == "CRITICAL_UP" ? bCrit : bHp) = d.dur; if (reward) reward(d); } sj.d = nullptr; }

// ---------------------------------------------------------------- desenho (coordenadas da tela original 1024x768, y para baixo)
inline Tex art(const char* n) { return loadTex(root + "/clima/" + n + ".tex"); }
inline void img(const Tex& q, float x, float y, float w, float h, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1, float a = 1) { float kx = W / 1024.f, ky = H / 768.f; if (q.id) quadUV(q.id, x * kx, H - (y + h) * ky, w * kx, h * ky, u0, v0, u1 - u0, v1 - v0, a); }
inline void nine(const Tex& q, float x, float y, float w, float h, float b, float cu, float cv) {   // moldura em 9 partes: borda b, canto cu/cv da textura
    float X[4] = {x, x + b, x + w - b, x + w}, Y[4] = {y, y + b, y + h - b, y + h}, U[4] = {0, cu, 1 - cu, 1}, V[4] = {0, cv, 1 - cv, 1};
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) img(q, X[i], Y[j], X[i + 1] - X[i], Y[j + 1] - Y[j], U[i], V[j], U[i + 1], V[j + 1]); }
inline std::vector<std::string> wrap(const std::string& s, float px, float maxw) { std::vector<std::string> v; std::istringstream is(s); std::string w, l; while (is >> w) { std::string n = l.empty() ? w : l + " " + w; if (textWidth(n, px) > maxw && !l.empty()) { v.push_back(l); l = w; } else l = n; } if (!l.empty()) v.push_back(l); return v; }
inline void outlined(const std::string& s, float x, float y, float px, float r, float g, float b, float a) { for (int i = 0; i < 4; i++) drawText(s, x + (i & 1 ? 1 : -1), y + (i & 2 ? 1 : -1), px, 0, 0, 0, a * 0.8f); drawText(s, x, y, px, r, g, b, a); }
inline void draw() {
    const float kx = W / 1024.f, ky = H / 768.f;
    if (titleT > 0 && !cur) { float a = fminf(1, titleT * 2), y = H - H / 3.f; for (auto& s : titleL) { float px = 18; while (px > 11 && textWidth(s, px) > W - 20) px--; outlined(s, (W - textWidth(s, px)) / 2, y, px, 1, 1, 1, a); y -= 22; } beginFlat(); }   // [EST] letra 18
    if (bannerT > 0 && !cur) { beginFlat(); nine(art("obj_box"), 222, 254, 580, 86, 12, 12 / 26.f, 10 / 22.f); auto v = wrap(banner, 13, 550 * kx); float y = H - (254 + 43) * ky + v.size() * 8 - 12; for (auto& s : v) { drawText(s, (W - textWidth(s, 13)) / 2, y, 13, 1, 0.85f, 0); y -= 16; } beginFlat(); }
    if (sj.d && !cur && bannerT <= 0) { beginFlat(); auto v = wrap(sj.d->text, 11, 205 * kx); float bh = 34 + v.size() * 21; nine(art("obj_box"), 741, 235, 235, bh, 12, 12 / 26.f, 10 / 22.f); img(art("obj_title"), 787, 212, 187, 25);   // tamanho acompanha o texto: a letra original nao caberia legivel em 640x480
        char b[48] = ""; if (sj.d->time > 0 && sj.d->kind == "clear") snprintf(b, sizeof b, "%d s", (int)ceilf(sj.left)); else if (sj.d->time > 0) snprintf(b, sizeof b, "%d/%d  %d s", sj.now, sj.d->goal, (int)ceilf(sj.left)); else if (sj.d->goal > 0) snprintf(b, sizeof b, "%d/%d", sj.now, sj.d->goal);   // alvo 0: o original nao mostra progresso
        float y = H - 254 * ky; for (auto& s : v) { drawText(s, 755 * kx, y, 11, 1, 1, 1); y -= 13; } drawText(b, 755 * kx, y, 11, 1, 0.85f, 0); beginFlat(); }
    if (!cur) return;
    const Line& L = (*cur)[idx]; const float X = 62 + 214, Y = 590; beginFlat(); img(art("dlg_mask"), 0, Y - 81, 1024, 260, 0.1f, 0, 0.9f, 1); nine(art("dlg_box"), X - 147, Y, 767, 154, 10, 10 / 32.f, 10 / 32.f);
    for (int s = 0; s < 2; s++) { const std::string& p = s ? porR : porL; if (p.empty() || p == "-") continue; static std::map<std::string, Tex> pc; auto pi = pc.find(p); if (pi == pc.end()) { Tex n; for (const char* d : {"/story/portraits/", "/clima/portraits/"}) { std::string fn = root + d + p + ".tex"; if (exists(fn)) { n = loadTex(fn); break; } } pi = pc.emplace(p, n).first; } const Tex& q = pi->second;
        img(q, s ? X + 460 + 31 : X - 148 + 7, Y - 30, 124, 178, 0, 0, 1, 1, L.right == (s == 1) ? 1 : 0.5f); }   // [EST] quem escuta fica apagado
    float px = 13; auto v = wrap(L.text, px, 473 * kx); if (v.size() > 5) v = wrap(L.text, px = 11, 473 * kx); float lh = px + 3, y = H - (Y + 7) * ky - 13; drawText(L.who == "player" ? charPor[heroChar].second : L.who, X * kx, y, 14, 0.988f, 0.278f, 0.004f); y -= 18;
    for (auto& s : v) { drawText(s, X * kx, y, px, 0.427f, 0.427f, 0.427f); y -= lh; }
    std::string h = actLabel(B_ATK) + ": próximo    " + actLabel(B_JMP) + ": pular tudo"; drawText(h, (W - textWidth(h, 11)) / 2, 3, 11, 0.478f, 0.478f, 0.478f); beginFlat();
}
}
