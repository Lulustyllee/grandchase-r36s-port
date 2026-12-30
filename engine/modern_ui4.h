// modern_ui4.h - mapa-mundi e mapas de continente no visual do jogo real (incluido DENTRO do namespace nui). Arte e posicoes: ui/screens_rt.txt (telas mapa_*); recortes do video em ui2 (brasao, passe, top_*).
struct MapScreen : Screen {
    struct It { float x, y, w, h; int id; }; std::vector<It> it; std::string nm; bool world = false; std::vector<std::string> bt; std::map<std::string, int> mem; int foc = 0;
    enum { M_ESP = 800, M_LOJA, M_PRES, M_BAU, M_REL, M_LANT, M_PASSE, M_GUIA, M_BACK, M_MISS, M_PVP, M_EVT, M_BAR = 900 };
    MapScreen() { dim = false; }
    RtScreen& sc() { return screens[nm]; }
    static std::string act(RtScreen& s, const std::string& b, const char* k) { auto o = s.on.find(b); if (o != s.on.end()) for (auto& a : o->second) if (a.rfind(k, 0) == 0) return a.substr(strlen(k)); return ""; }
    std::string dung(int i) { return act(sc(), bt[i], "pick_dungeon "); }
    std::string dest(int i) { return act(sc(), bt[i], "goto "); }
    bool open(int i) { return world ? contOpen(dest(i)) : dungOpen(dung(i)); }
    void bounds(int i, float& x, float& y, float& w, float& h) { float x0 = 1e9f, y0 = 1e9f, x1 = 0, y1 = 0; for (auto& p : sc().parts) if (p.btn == bt[i]) { x0 = fminf(x0, p.x); y0 = fminf(y0, p.y); x1 = fmaxf(x1, p.x + p.w); y1 = fmaxf(y1, p.y + p.h); } x = x0 / 1.6f; y = y0 / 1.6f; w = (x1 - x0) / 1.6f; h = (y1 - y0) / 1.6f; }
    void enter(const std::string& n) override {
        nm = n; world = n == "mapa_mundi"; bt.clear(); it.clear(); for (auto& f : sc().focus) if (f.rfind("cont_", 0) == 0 || (f.size() == 3 && f[0] == 'd' && isdigit((unsigned char)f[1]))) bt.push_back(f);
        for (int i = 0; i < (int)bt.size(); i++) { float x, y, w, h; bounds(i, x, y, w, h); if (world) { y -= 34; h += 34; } it.push_back({x, y, w, h, i}); }
        it.push_back({466, 50, 46, 46, M_EVT}); it.push_back({523, 50, 46, 46, M_ESP}); it.push_back({580, 50, 46, 46, M_LOJA}); static const int T[] = {M_LANT, M_PRES, M_REL, M_BAU}; for (int k = 0; k < 4; k++) it.push_back({232 + 32.f * k, 13, 27, 27, T[k]});
        it.push_back({583, 366, 52, 52, M_PASSE}); it.push_back({546, 420, 88, 28, M_GUIA}); if (!world) it.push_back({15, 84, 90, 24, M_BACK}); for (int i = 0; i < 13; i++) it.push_back({barX(i) - 11, 454, 22, 26, M_BAR + i});
        auto m = mem.find(n); foc = m != mem.end() && m->second < (int)it.size() ? m->second : 0; if (m == mem.end()) for (int i = 0; i < (int)bt.size(); i++) if (open(i) && (world || !hasClr(dungOf(dung(i))))) { foc = i; break; } }
    std::string autoRes() override { if (world) return "mapa_kanavan"; for (int i = 0; i < (int)bt.size(); i++) if (dung(i) == pickedDungeon) return "sala_dungeon"; if (bt.empty()) return "back"; pickedDungeon = dung(0); return "sala_dungeon"; }
    void go(const std::string& s) { mem[nm] = foc; sfx("ui_ok"); res = s; }
    void act(int id) {
        if (id < 100) { if (!open(id)) { toast(world ? contMsg(dest(id)) : lockMsg(dung(id))); sfx("ui_back"); return; } if (!world) pickedDungeon = dung(id); go(dest(id)); return; }
        if (id >= M_BAR) { barGo(*this, nm, id - M_BAR); mem[nm] = foc; return; }
        switch (id) { case M_ESP: go("hero_dungeon"); break; case M_EVT: go("missao_evento"); break; case M_LOJA: go("hero_loja"); break; case M_PRES: go("presenca"); break; case M_BAU: go("gacha"); break; case M_REL: go("diaria"); break; case M_LANT: go("growth"); break; case M_PASSE: go("chase"); break; case M_GUIA: go("forja"); break; case M_BACK: go("mapa_mundi"); break; case M_PVP: say("PvP: só existe no jogo online", false); break; } }
    void key(MenuIn& in) override {
        if (dmis::ended && t > 0.5f && dmis::popup()) { Missions::fim() = true; go("missoes"); return; }   // [telas] fim da fase: abre os desafios concluidos
        if (in.x) { go("hero_dungeon"); return; } if (in.r2) { go("hero_loja"); return; } if (in.l2) { go("presenca"); return; }
        if ((in.l1 || in.r1) && !world) { std::string d; for (const char* k : in.r1 ? std::initializer_list<const char*>{"_next", "next"} : std::initializer_list<const char*>{"_prev", "prev"}) if (d.empty()) d = act(sc(), k, "goto "); if (!d.empty()) { if (contOpen(d)) go(d); else { toast(contMsg(d)); sfx("ui_back"); } } return; }
        if (in.up || in.down || in.left || in.right) { auto& a = it[foc]; float ax = a.x + a.w / 2, ay = a.y + a.h / 2, bs = 1e9f; int b = -1; bool ver = in.up || in.down; float s = in.up || in.left ? -1.f : 1.f;
            for (int i = 0; i < (int)it.size(); i++) if (i != foc) { float dx = it[i].x + it[i].w / 2 - ax, dy = it[i].y + it[i].h / 2 - ay, f = (ver ? dy : dx) * s, o = fabsf(ver ? dx : dy); if (f < 5 || (!ver && a.id >= M_BAR && it[i].id < M_BAR)) continue; if (o > f * 2.4f + 6) continue; float q = f + o * 1.3f; if (q < bs) { bs = q; b = i; } }
            if (b >= 0) { foc = b; sfx("ui_move"); } }
        if (in.ok) act(it[foc].id); }
    void hover(int id) override { for (int i = 0; i < (int)it.size(); i++) if (it[i].id == id) foc = i; } void click(int id) override { hover(id); act(id); }
    static void grayOf(const RtPart& p, float lum) {   // icone cinza da dungeon bloqueada (dgray.txt), senao o proprio escurecido
        struct G { float u, v; Tex t; float gu, gv, gw, gh; }; static std::map<GLuint, std::vector<G>> m; static bool ok = false; if (!ok) { ok = true; if (FILE* f = fopen((gRoot + "/ui2/dgray.txt").c_str(), "r")) { char a[64], b[64]; G g; while (fscanf(f, "%63s %f %f %63s %f %f %f %f", a, &g.u, &g.v, b, &g.gu, &g.gv, &g.gw, &g.gh) == 8) { g.t = atl(b); GLuint id = atl(a).id; if (id && g.t.id) m[id].push_back(g); } fclose(f); } }
        float X = p.x / 1.6f, Y = p.y / 1.6f, w = p.w / 1.6f, h = p.h / 1.6f; for (auto& g : m[p.t[0].id]) if (fabsf(g.u - p.uv[0][0]) < 3 && fabsf(g.v - p.uv[0][1]) < 3) { sprt(g.t, g.gu, g.gv, g.gw, g.gh, X + (w - g.gw / 1.6f) / 2, Y + (h - g.gh / 1.6f) / 2, g.gw / 1.6f, g.gh / 1.6f); return; }
        sprt(p.t[0], p.uv[0][0], p.uv[0][1], p.uv[0][2], p.uv[0][3], X, Y, w, h, {lum, lum, lum}); }
    static void lock(float cx, float cy, float h = 14) { spr("mission_04", 104, 475, 25, 32, cx - h * 0.39f - 1, cy - h / 2 + 1, h * 0.78f, h, hx(0)); spr("mission_04", 104, 475, 25, 32, cx - h * 0.39f, cy - h / 2, h * 0.78f, h); }
    void arrow(float cx, float top) { int c = uiVar["char"]; float s = 40, h = s * 96 / 63, b = 3 * sinf(t * 5); spr("worldmap_charicon", (c % 8) * 63 + 3, (c / 8) * 96 + 3, 58, 91, cx - s / 2, fmaxf(42, top - h + 4 + b), s, h); }
    bool quest(int i) { int id = dungOf(dung(i)); return dmis::any(id); }   // [telas] mesma lista da sala
    void draw() override {
        static std::map<std::string, std::vector<RtImg>> roads; static std::set<GLuint> rid; static bool rl = false; if (!rl) { rl = true; if (FILE* f = fopen((gRoot + "/ui2/roads.txt").c_str(), "r")) { char a[64], b[64]; RtImg e; int vis; while (fscanf(f, "%63s %63s %f %f %f %f %f %f %d", a, b, &e.u, &e.v, &e.w, &e.h, &e.x, &e.y, &vis) == 9) { e.t = atl(b); e.sw = e.w; e.sh = e.h; if (e.t.id) rid.insert(e.t.id); if (vis) roads[a].push_back(e); } fclose(f); } }
        auto& S = sc(); bool rd = false; auto road = [&] { if (!rd) for (auto& e : roads[nm]) drawRt(e); rd = true; }; for (auto& e : S.imgs) { if (rid.count(e.t.id)) { road(); continue; } if (!e.var.empty() || e.y >= 700 || e.x > 1024) continue; if (world && e.y > 140 && e.y < 160 && e.sw < 200) continue; drawRt(e); }
        for (auto& p : S.parts) if (p.btn == "voltar" && p.has[0]) sprt(p.t[0], p.uv[0][0], p.uv[0][1], p.uv[0][2], p.uv[0][3], p.x / 1.6f, p.y / 1.6f, p.w / 1.6f, p.h / 1.6f); road();
        int fid = it[foc].id; float ax = -1, ay = 0;
        for (int i = 0; i < (int)bt.size(); i++) { bool on = fid == i, op = open(i); float x, y, w, h; bounds(i, x, y, w, h); int k = 0; bool q = !world && op && quest(i);
            if (world) { float cx = x + w / 2; Tex a = art("brasao"); if (a.id) sprt(a, 0, 0, a.w, a.h, cx - 21, y - 31, 42, 42, op ? WHITE : hx(0x55555c)); else spr("worldmenu", 1, 276, 78, 78, cx - 15, y - 28, 30, 30, op ? WHITE : hx(0x55555c)); for (auto& p : S.parts) if (p.btn == bt[i]) sprt(p.t[0], p.uv[0][0], p.uv[0][1], p.uv[0][2], p.uv[0][3], p.x / 1.6f, p.y / 1.6f, p.w / 1.6f, p.h / 1.6f, op ? (on ? WHITE : hx(0xeeeeee)) : hx(0x8a8a90)); if (!op) lock(cx + 15, y + 2); if (on) { ax = cx; ay = y - 31; } }
            else { float it0 = 0; for (auto& p : S.parts) if (p.btn == bt[i]) { bool ic = !k++; if (!op) grayOf(p, ic ? 0.45f : 0.62f); else { int st = on && p.has[1] ? 1 : 0; sprt(p.t[st], p.uv[st][0], p.uv[st][1], p.uv[st][2], p.uv[st][3], p.x / 1.6f, p.y / 1.6f, p.w / 1.6f, p.h / 1.6f); } if (ic) { it0 = p.y / 1.6f; if (!op) lock((p.x + p.w) / 1.6f - 6, (p.y + p.h) / 1.6f - 8); if (q) { panel((p.x + p.w) / 1.6f - 8, (p.y + p.h) / 1.6f - 20, 18, 18, RING); textO("Q", (p.x + p.w) / 1.6f + 1, (p.y + p.h) / 1.6f - 18, 13, hx(0xfff0a0), 1); } if (on) { ax = (p.x + p.w / 2) / 1.6f; ay = it0; } } } }
            hot(it[i].x, it[i].y, it[i].w, it[i].h, i); }
        if (ax >= 0) arrow(ax, ay);
        text(K(B_OK) + ": entrar   " + K(B_BACK) + ": voltar   " + (world ? "" : "L1/R1: continente   ") + K(B_X) + ": especial   L2: presença   R2: loja   SELECT: menu", 636 - gMeterW, 2, 11, hx(0xb7c9e6), 2); text("PvP", 74, 23, 12, hx(0x8fa3c4), 1); hot(58, 16, 34, 24, M_PVP);
        for (auto& q : it) { if (q.id < M_ESP || q.id >= M_BAR) continue; bool on = q.id == fid; hot(q.x, q.y, q.w, q.h, q.id);
            if (q.id == M_ESP || q.id == M_LOJA) { float u = q.id == M_ESP ? 0 : 272; spr("worldmenu", u + (on ? 82 : 1), 276, 78, 78, q.x, q.y, 46, 46); textO(q.id == M_ESP ? "Missão" : "Loja", q.x + 23, q.y + 47, 10, WHITE, 1); textO(q.id == M_ESP ? "Especial" : "Heróica", q.x + 23, q.y + 58, 10, WHITE, 1); }
            else if (q.id == M_EVT) { float g = on ? 2 : 0; if (!img(art("bt_evento"), q.x - g, q.y - g, q.w + 2 * g, q.h + 2 * g, on ? 1.15f : 1)) spr("worldmenu", on ? 82 : 1, 276, 78, 78, q.x, q.y, 46, 46, hx(0xffe08a)); textO("Missão", q.x + 23, q.y + 47, 10, WHITE, 1); textO("de Evento", q.x + 23, q.y + 58, 10, WHITE, 1); }
            else if (q.id >= M_PRES && q.id <= M_LANT) { static const char* a[] = {"top_presenca", "top_bau", "top_relogio", "top_lanterna"}; float g = on ? 2 : 0; if (!img(art(a[q.id - M_PRES]), q.x - g, q.y - g, q.w + 2 * g, q.h + 2 * g)) { static const char* L[] = {"P", "B", "D", "C"}; panel(q.x - g, q.y - g, q.w + 2 * g, q.h + 2 * g, RING); text(L[q.id - M_PRES], q.x + 13.5f, q.y + 6, 14, WHITE, 1); } if (on) { static const char* n[] = {"Presença", "Baú da Sorte", "Planejador", "Crescimento"}; float w = textWidth(n[q.id - M_PRES], 12) + 12; box(q.x + 13 - w / 2, 43, w, 18, hx(0x15181f), 0.92f); text(n[q.id - M_PRES], q.x + 13, 46, 12, WHITE, 1); } }
            else if (q.id == M_PASSE) { float g = on ? 3 : 0; Tex a = art("passe"); if (!a.id) panel(q.x - g, q.y - g, q.w + 2 * g, q.h + 2 * g, RING); sprt(a, 0, 0, 90, 84, q.x - g, q.y - g, q.w + 2 * g, q.h - 4 + 2 * g); text(S_(gSys.st.chaseLevel), q.x + 26, q.y + 18, 14, WHITE, 1); text("Lv", q.x + 26, q.y + 32, 9, WHITE, 1); textO("Chase", q.x + 26, q.y + 41, 10, hx(0xf6e6a8), 1); }
            else if (q.id == M_GUIA) { box(q.x, q.y, q.w, q.h, hx(0x1c2433), 0.86f); frame(q.x, q.y, q.w, q.h, on ? GOLD : hx(0x3c4a63), on ? 2 : 1); spr("mission_04", 469, 216, 40, 34, q.x + 4, q.y + 6, 19, 16, hx(0xffe45e)); text("Evolução de", q.x + 27, q.y + 4, 10, hx(0xf2e39a)); text("Equipamento", q.x + 27, q.y + 15, 10, hx(0xf2e39a)); }
            else if (q.id == M_BACK && on) frame(q.x, q.y, q.w, q.h, GOLD, 2); }
        gameBar(-1, fid >= M_BAR ? fid - M_BAR : -1); if (!res.empty()) captureBack(); }
};
