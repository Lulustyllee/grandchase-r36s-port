// modern_ui5.h - Menu em grade, menu de pausa, Opcoes, Runas (aba do Inventario) e Configuracao de Atalhos, como no jogo real (referencia: video do usuario).
// Incluido DENTRO do namespace nui, depois de modern_ui4.h.
struct TileMenu : Screen {   // base: botoes quadrados com a arte do jogo; go "-" = so existe no jogo online
    struct T { const char* tile; const char* name; const char* go; };
    std::vector<T> v; Grid g; bool cfg = false; int cols = 6; float X0 = 50, Y0 = 82, WW = 540, HH = 346;
    void layout() { g.set((int)v.size(), cols, X0, Y0, WW, HH, 86); }
    void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) act(); }
    void act() {
        std::string a = v[g.sel].go;
        if (a == "-") { say("Só existe no jogo online", false); sfx("ui_back"); return; }
        if (a == "exit" && !sure("exit", "Sair do jogo")) return;
        sfx("ui_ok"); if (a == "@cfg") cfg = true; else if (a == "@mini") gWantMini = true; else if (a == "@agit") gWantAgit = true; else res = a; }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; }
    void click(int i) override { if (i >= 0 && i < g.n) act(); }
    void tick(float dt) override { layout(); g.ease(dt); }
    static int itemLike(const std::string& t) {   // primeiro item com icone cujo nome contem t
        static std::map<std::string, int> ic; auto f = ic.find(t); if (f != ic.end()) return f->second;
        int id = 0; for (auto& z : itemDb) if (z.second.icon.id && z.second.name.find(t) != std::string::npos) { id = z.first; break; }
        return ic[t] = id; }
    void tiles() {
        g.draw([&](int i, float x, float y, bool on) {
            auto& q = v[i]; float X = x + 4, Y = y + 2, s = 82, cx = X + s / 2, cy = Y + 29; bool off = !strcmp(q.go, "-"); std::string t = q.tile;
            if (!t.empty() && t[0] != '*' && img(art("tile_" + t), X, Y, s, s, off ? 0.45f : 1)) {}
            else if (!t.empty() && t[0] != '*') {   // sem a arte recortada do video: botao com o nome
                static const std::map<std::string, const char*> NM = {{"armazem", "Armazém"}, {"missao", "Missão"}, {"correio", "Correio"}, {"evento", "Evento"}, {"comprados", "Itens\nComprados"}, {"recompensa", "Sistema de\nRecompensa"},
                    {"mensagem", "Mensagem"}, {"herois", "Coleção\nde Heróis"}, {"guilda", "Guilda"}, {"plaza", "Plaza"}, {"atendimento", "Serviço de\nAtendimento"}, {"cupons", "Caixa de\nCupons"}, {"personagem", "Selecionar\nPersonagem"}, {"servidor", "Selecionar\nServidor"},
                    {"twitch", "Drops da\nTwitch"}, {"discord", "Discord"}, {"expressao", "Expressão"}, {"predefinicao", "Predefinição"}, {"planejador", "Aventura\nPlanejador"}, {"atalhos", "Configurar\nAtalhos"}, {"opcao", "Opções"}, {"fechar", "Fechar"}};
                auto f = NM.find(t); std::string n = f == NM.end() ? t : f->second; size_t k = n.find('\n'); bool two = k != std::string::npos; Col c = off ? DIM : hx(0xe6ecfa);
                panel(X, Y, s, s, TILE); text(n.substr(0, k), cx, Y + (two ? 25 : 33), 14, c, 1, s - 6); if (two) text(n.substr(k + 1), cx, Y + 42, 14, c, 1, s - 6); }
            else {
                panel(X, Y, s, s, TILE); std::string n = q.name; size_t k = n.find('\n'); bool two = k != std::string::npos;
                if (t == "*play") for (int j = 0; j < 30; j++) box(cx - 11, cy - 15 + j, 26 * (1 - fabsf(j - 14.5f) / 15), 1, hx(0x3fd0c8));
                else if (t == "*mapa") { if (!imgFit(art("brasao"), cx - 22, cy - 22, 44, 44)) spr("worldmenu", 1, 276, 78, 78, cx - 20, cy - 20, 40, 40); }
                else if (t == "*casa") { static Tex q = loadTex(gRoot + "/agit/ui/azit_text.tex"); if (q.id) quadUV(q.id, cx - 37, H - cy - 14, 74, 27, 220 / 512.f, 356 / 512.f, 98 / 512.f, 36 / 512.f); }   // [agit]
                else if (t.rfind("*card", 0) == 0 || t.rfind("*title", 0) == 0) imgFit(art(t.substr(1)), cx - 22, cy - 22, 44, 44);
                else if (int id = itemLike(t.substr(1))) icon(id, cx - 21, cy - 21, 42);
                text(n.substr(0, k), cx, Y + (two ? 50 : 58), 13, hx(0xe6ecfa), 1, s - 4); if (two) text(n.substr(k + 1), cx, Y + 64, 13, hx(0xe6ecfa), 1, s - 4); }
            if (on) frame(X - 1, Y - 1, s + 2, s + 2, GOLD, 3); }); }
};
struct MainMenu : TileMenu {   // mesma ordem do jogo; os extras offline ficam no fim
    MainMenu() { v = {{"armazem", "", "armazem"}, {"missao", "", "missoes"}, {"correio", "", "-"}, {"evento", "", "missao_evento"}, {"comprados", "", "-"}, {"recompensa", "", "presenca"},
        {"mensagem", "", "-"}, {"herois", "", "colecao_herois"}, {"guilda", "", "-"}, {"plaza", "", "-"}, {"atendimento", "", "-"}, {"cupons", "", "-"},
        {"personagem", "", "selecao_personagem"}, {"servidor", "", "-"}, {"twitch", "", "-"}, {"discord", "", "-"}, {"expressao", "", "colecao"}, {"predefinicao", "", "skilltree"},
        {"planejador", "", "diaria"}, {"atalhos", "", "@cfg"}, {"opcao", "", "opcoes"}, {"fechar", "", "exit"}, {"*card225400", "Fusão de\nCartas", "cartas_fusao"}, {"*card225110", "Encaixe de\nCartas", "socket"},
        {"*title206960", "Crescimento", "growth"}, {"*Gema", "Baú da\nSorte", "gacha"}, {"*Runa", "Runas", "runas"}, {"*title206970", "Missão\nEspecial", "hero_dungeon"}, {"*Armadura", "Conjuntos", "sets"}, {"*Anel", "VIP", "vip"}, {"*play", "Minijogos", "@mini"},
        {"*Pedra_de_Fort", "Oficina", "oficina"}, {"*Topázio", "Criação", "forja"}, {"*card225400", "Fantasia de\nMascote", "pet_fantasia"}};   // [forja]
        v.push_back({"*casa", "Casa", "@agit"}); }   // [agit]
    void draw() override { layout(); window("Menu", 32, 40, 576, 416); panel(42, 76, 556, 356, INSET); tiles(); hints(K(B_OK) + ": abrir   " + K(B_BACK) + ": voltar", 320, 437); }
};
struct EscMenu : TileMenu {   // pausa dentro da fase
    EscMenu() { cols = 4; X0 = 140; Y0 = 152; WW = 360; HH = 174;
        v = {{"*play", "Continuar", "back"}, {"armazem", "", "inventario"}, {"missao", "", "missoes"}, {"personagem", "", "selecao_personagem"}, {"atalhos", "", "@cfg"}, {"opcao", "", "opcoes"}, {"*mapa", "Voltar\nao Mapa", "mapa_mundi"}, {"fechar", "", "exit"}}; }
    void enter(const std::string&) override { g.sel = 0; }
    bool rclick() override { sfx("ui_back"); res = "back"; return true; }
    void draw() override { layout(); window("Menu", 122, 110, 396, 246); panel(132, 146, 376, 186, INSET); tiles(); hints(K(B_OK) + ": escolher   " + K(B_BACK) + ": continuar", 320, 337); }
};

// ======================================================================== Opcoes (lista a esquerda, painel a direita)
struct Options : Screen {
    int cat_ = 1, row = 0; bool side = true, cfg = false;
    int rows() const { return cat_ == 0 ? 3 : cat_ == 1 ? 4 : 1; }
    void enter(const std::string&) override { side = true; row = 0; }
    static float& vol(int i) { return i == 0 ? volAll : i == 1 ? volSfx : i == 2 ? volBgm : volVoz; }
    void setVol(int i, float x) { vol(i) = fmaxf(0, fminf(1, roundf(x * 20) / 20)); applyVol(); sfx("ui_move"); saveGame(); }
    void act() {
        if (cat_ == 2) { sfx("ui_ok"); cfg = true; return; } if (cat_ != 0) return;
        if (row == 0) optToon = !optToon; else if (row == 1) optEdge = !optEdge;
        else if (SDL_Window* w = SDL_GL_GetCurrentWindow()) SDL_SetWindowFullscreen(w, (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN_DESKTOP) ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
        sfx("ui_ok"); saveGame(); }
    void key(MenuIn& in) override {
        if (side) {
            if (in.up) { cat_ = (cat_ + 2) % 3; sfx("ui_move"); } if (in.down) { cat_ = (cat_ + 1) % 3; sfx("ui_move"); }
            if (in.right || in.ok) { side = false; row = 0; sfx("ui_move"); } return; }
        if (in.up) { row = (row + rows() - 1) % rows(); sfx("ui_move"); } if (in.down) { row = (row + 1) % rows(); sfx("ui_move"); }
        if (cat_ == 1 && (in.left || in.right)) setVol(row, vol(row) + (in.right ? 0.05f : -0.05f));
        else if (in.left || in.l1) { side = true; sfx("ui_move"); }
        if (in.ok) { if (cat_ == 1) { side = true; sfx("ui_move"); } else act(); } }
    void hover(int i) override { if (i >= 0 && i < rows()) { row = i; side = false; } }
    void click(int i) override {
        if (i >= ID_TAB && i < ID_TAB + 3) { cat_ = i - ID_TAB; side = true; row = 0; sfx("ui_move"); }
        else if (i >= ID_BTN && i < ID_BTN + 4) { row = i - ID_BTN; side = false; setVol(row, (gScrX * W / 1024.f - 440) / 110); }
        else if (i >= 0 && i < rows()) { row = i; side = false; act(); } }
    static void check(float x, float y, bool on) { panel(x, y, 15, 15, SLOT); if (on) for (int i = 0; i < 11; i++) box(x + 2 + i, i < 4 ? y + 6 + i : y + 13 - i, 2, 3, WHITE); }
    void draw() override {
        static const char* cn[] = {"Gráficos", "Áudio", "Configurações de Jogo"};
        window("Opções", 40, 20, 560, 440); panel(48, 54, 168, 366, INSET); panel(220, 54, 372, 366, INSET);
        for (int i = 0; i < 3; i++) { float y = 58 + 32.f * i; bool on = cat_ == i; panel(52, y, 160, 29, ROWON); if (on) frame(52, y, 160, 29, side ? GOLD : hx(0x8a83f0), 2); panel(60, y + 9, 11, 11, INDIGO); text(cn[i], 78, y + 8, 13, WHITE); hot(52, y, 160, 29, ID_TAB + i); }
        auto hd = [&](const char* t, float y) { panel(226, y, 360, 24, HEAD); text(t, 234, y + 5, 14, hx(0xaebaf0)); };
        auto rw = [&](int i, float y) { bool on = !side && row == i; if (on) panel(226, y, 360, 26, ROWON); else if (i & 1) box(226, y, 360, 26, hx(0x262b42)); hot(226, y, 360, 26, i); };
        if (cat_ == 1) {
            static const char* n[] = {"Volume Total", "Efeitos", "Música", "Voz de Personagem"}; hd("Ajustar Volume", 60);
            for (int i = 0; i < 4; i++) { float y = 88 + 28.f * i, q = vol(i); rw(i, y); text(n[i], 238, y + 6, 13, WHITE); for (int k = 0; k < 3; k++) box(424 + 4.f * k, y + 13 - 2.f * k, 2, 2 + 4.f * k, WHITE);
                box(438, y + 8, 114, 10, hx(0)); grad(440, y + 9, 110 * q, 8, hx(0xa5aaff), hx(0x6d73d8), 4); panel(436 + 110 * q, y + 5, 8, 16, LIGHT); text(S_((int)roundf(q * 100)) + "%", 586, y + 6, 11, WHITE, 2); hot(438, y + 2, 118, 22, ID_BTN + i); }
            hd("Configuração de Voz de Personagem", 210); text("Idioma de Voz", 238, 243, 13, WHITE); box(440, 240, 132, 20, hx(0)); text("Português", 448, 244, 12, WHITE); }
        else if (cat_ == 0) {
            static const char* n[] = {"Utilizar Efeitos Cartoon", "Utilizar Contorno Desenhado", "Usar Tela Cheia"}; SDL_Window* w = SDL_GL_GetCurrentWindow(); bool b[] = {optToon, optEdge, w && (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN_DESKTOP)};
            hd("Qualidade", 60); hd("Tela", 146); for (int i = 0; i < 3; i++) { float y = i < 2 ? 88 + 28.f * i : 174; rw(i, y); check(238, y + 6, b[i]); text(n[i], 262, y + 6, 13, WHITE); } }
        else { hd("Controles", 60); rw(0, 88); text("Configuração de Atalhos (teclado e controle)", 238, 94, 13, WHITE); text(">", 574, 94, 13, GOLD, 1); text("O botão FN (ou F1) abre as configurações do port, com um atalho para esta tela.", 238, 120, 11, DIM); }
        hints(side ? "Cima/Baixo: categoria   Dir.: ajustar   " + K(B_BACK) + ": voltar" : cat_ == 1 ? "Esq./Dir.: volume   " + K(B_OK) + ": categorias   " + K(B_BACK) + ": voltar" : K(B_OK) + ": mudar   Esq.: categorias   " + K(B_BACK) + ": voltar", 320, 430, 540); }
};

static int gRuneUid = 0;   // [forja] runa aberta no aprimoramento
// ======================================================================== Runas: aba do Inventario
struct Runes : Screen {
    int tab = 0, ds = 0; bool dial = false; Grid g, s; Runes() { dim = false; }   // tab 0 runas, 1 baus; dial = foco no painel das equipadas
    static int chests() { int n = 0; for (int i : inventory) n += gSys.isRuneChest(i); return n; }
    void enter(const std::string&) override { tab = gSys.st.runes.empty() ? 1 : 0; dial = false; }
    void layout() { g.set((int)gSys.st.runes.size(), 8, 314, 108, 300, 274, 39.2f); s.set(1 + (int)gSys.runeShop.size(), 1, 315, 108, 296, 274, 45.6f); }
    static gcsys::Rune* worn(int sl) { for (auto& r : gSys.st.runes) if (r.equipped && r.slot == sl) return &r; return nullptr; }
    gcsys::Rune* cur() { if (dial) return worn(ds); return tab || !g.n ? nullptr : &gSys.st.runes[g.sel]; }
    void setTab(int k) { tab = k; dial = false; sfx("ui_move"); }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { uiVar["inv_aba"] = in.r1 ? 7 : 5; uiVar["inv_esq"] = 0; sfx("ui_move"); res = "inventario"; return; } if (in.alt) { setTab(!tab); return; }
        if (dial) { if (in.left && ds) { ds--; sfx("ui_move"); } if (in.right) { if (ds < 4) ds++; else dial = false; sfx("ui_move"); } }
        else if (in.left && (tab || !g.n || g.sel % 8 == 0)) { dial = true; ds = 4; sfx("ui_move"); }
        else (tab ? s : g).key(in);
        if (in.ok) act(); if (in.x) ench(); }
    void act() {
        if (!dial && tab) {
            if (s.sel == 0) { int uid = 0; if (sys([&] { return gSys.openRuneChest(inventory, &uid); }, "levelup").ok) { tab = 0; layout(); g.sel = g.n - 1; } }
            else { auto& r = gSys.runeShop[s.sel - 1]; if (sure("rs" + S_(r.id), "Comprar " + itemName(r.itemId))) sys([&] { return gSys.buyRuneShop(r.id, inventory); }); }
            return; }
        auto* r = cur(); if (!r) { if (dial) say("Espaço vazio: escolha uma runa na bolsa", false); return; }
        int u = r->uid; bool e = r->equipped; sys([&] { return gSys.equipRune(u, !e); }, "item_use"); }
    void ench() { if (auto* r = cur()) { gRuneUid = r->uid; sfx("ui_ok"); res = "runa_aprimorar"; } }   // [forja] Pedras Sombrias + GP, na tela propria
    void hover(int i) override { if (i >= ID_SUB && i < ID_SUB + 5) { dial = true; ds = i - ID_SUB; } else if (i >= 0 && i < (tab ? s.n : g.n)) { dial = false; (tab ? s : g).sel = i; } }
    void click(int i) override {
        if (i >= ID_TAB && i < ID_TAB + 8) { int k = i - ID_TAB; if (k != 6) { uiVar["inv_aba"] = k; uiVar["inv_esq"] = 0; res = "inventario"; } }
        else if (i >= ID_TAB + 20 && i < ID_TAB + 22) setTab(i - ID_TAB - 20);
        else if (i >= ID_TAB + 30 && i < ID_TAB + 33) { int k = i - ID_TAB - 30; uiVar["inv_esq"] = k == 2 ? 2 : 0; uiVar["inv_aba"] = k == 2 ? 4 : 0; res = k == 1 ? "coordi_colecao" : "inventario"; }
        else if (i == ID_BTN) ench(); else if (i < ID_TAB || i == ID_BTN + 1 || (i >= ID_SUB && i < ID_SUB + 5)) act(); }
    void tick(float dt) override { layout(); g.ease(dt); s.ease(dt); }
    static std::string val(const gcsys::Rune& r, int second, bool full) {   // [forja] -1 = principal, 0.. = secundario
          // valor do atributo principal ou secundario: calcula com a runa sozinha
        gcsys::Rune q = r; q.equipped = 1; std::string an = q.main; if (second >= 0) { auto x = q.sec[second]; an = x.first; q.main.clear(); q.sec = {x}; } else q.sec.clear();
        std::vector<gcsys::Rune> one{q}; std::swap(one, gSys.st.runes); auto st = gSys.runeStats(); std::swap(one, gSys.st.runes);
        struct F { float v; const char* n; bool pc; } f[] = {{st.atk, "Ataque", false}, {st.def, "Defesa", false}, {st.hp, "Vitalidade", false}, {st.spAtk, "Ataque Especial", false}, {st.spDef, "Defesa Especial", false}, {st.crit, "Chance de Crítico", true}, {st.critDmg, "Dano Crítico", true}, {st.critResist, "Redução de Dano Crítico", true}, {st.hpRec, "Recuperação de HP", true}, {st.mpRec, "Recuperação de MP", true}, {st.counterDef, "Defesa de Contra-ataque", false}, {st.gpBonus, "Ganho de GP", true}, {st.areaResist, "Resistência a Área", true}, {st.darkDmg, "Dano das Trevas", false}};
        char b[96]; for (auto& x : f) if (x.v != 0) { snprintf(b, sizeof b, x.pc ? "%.2f%%" : "%.0f", x.v); return full ? std::string(x.n) + " +" + b : std::string(b); }
        for (auto& o : st.other) if (o.second != 0) { std::string e = effText({{an, o.second, 0}}); size_t p = e.find('+'); return full || p == std::string::npos ? e : e.substr(p + 1); }
        return ""; }
    static void cell(const gcsys::Rune& r, float x, float y, float z) {
        int gr = std::max(0, std::min(3, r.grade)), sl = std::max(0, std::min(4, r.slot)); static const int nv[] = {4, 4, 4, 2, 4}; float q = z * 0.8f;
        panel(x, y, z, z, GR0 + gr); if (!img(art("runa" + S_(sl) + "_" + S_(r.uid % nv[sl])), x + (z - q) / 2, y + z * 0.06f, q, q)) if (int id = TileMenu::itemLike("Runa")) icon(id, x + (z - q) / 2, y + z * 0.06f, q);
        box(x + 1, y + 1, 13, 10, hx(0x20222c), 0.55f); text("T" + S_(r.tier + 1), x + 2, y + 1, 10, hx(0xf0a020)); box(x + 1, y + z - 11, z - 2, 10, hx(0x20222c), 0.6f); text(val(r, -1, false), x + z / 2, y + z - 11, 10, hx(0xf0a020), 1);
        if (r.enchant) textO("+" + S_(r.enchant), x + z - 2, y + z - 22, 11, WHITE, 2); }
    void draw() override {
        layout(); static const int LC[4][2] = {{0, 0}, {7, 0}, {5, 0}, {2, 0}}, RC[8][2] = {{0, 0}, {0, 0}, {1, 0}, {1, 3}, {5, 0}, {3, 3}, {2, 0}, {7, 0}};
        static const float SX[5] = {144, 253, 362, 471, 580}, SY[5] = {147, 98, 72, 98, 147}; auto px = [&](int i) { return roundf(19 + SX[i] * 285 / 720 - 15.5f); }; auto py = [&](int i) { return roundf(91 + SY[i] * 128 / 322 - 15.5f); };
        gameTop("Inventário", K(B_OK) + (tab && !dial ? ": abrir / comprar   " : ": equipar   ") + K(B_X) + ": fortalecer   L3: " + (tab ? "runas   " : "baús   ") + "L1/R1: aba   " + K(B_BACK) + ": voltar");
        silverTabs(4, 3, 20, 49, 37, 18, ID_TAB + 30, [&](int i, float x, float y, Col k) { cat(LC[i][0], LC[i][1], x, y, 15, k); });
        silverTabs(8, 6, 311, 49, 32, 18, ID_TAB, [&](int i, float x, float y, Col k) { if (!i) text("Todos", x, y - 6, 12, k, 1); else cat(RC[i][0], RC[i][1], x, y, 15, k); }, 46);
        panel(16, 65, 291, 384, FRM); panel(310, 65, 317, 384, FRM); panel(19, 68, 285, 21, HDR); text(std::string(CHAR_NAME[uiVar["char"]]) + "  -  Runas equipadas", 26, 72, 12, WHITE); text("Nv." + S_(plLevel), 298, 72, 12, GOLD, 2);
        if (!img(art("runa_painel"), 19, 91, 285, 128)) panel(19, 91, 285, 128, INSET);
        for (int i = 0; i < 5; i++) { float x = px(i), y = py(i); if (auto* r = worn(i)) cell(*r, x, y, 31); else { panel(x, y, 31, 31, NAVY); img(art("runa" + S_(i) + "_0"), x + 5, y + 5, 21, 21, 0.3f); } if (dial && ds == i) frame(x - 1, y - 1, 33, 33, hx(0xfff02a), 2); hot(x, y, 31, 31, ID_SUB + i); }
        panel(19, 222, 285, 18, HDR); text("Efeito de Atributo", 161, 225, 12, WHITE, 1); panel(19, 241, 285, 205, BODY); head("Status", 20, 242, 150, 18); text("Atributos de Runas", 298, 246, 11, hx(0xd5ddf0), 2);
        auto st = gSys.runeStats(); struct F { const char* n; float a, r; bool pc; } f[] = {{"Ataque Total", totalPower(), st.atk + 1.5f * st.def + st.hp, false}, {"Ataque", equipStat(&ItemDef::atk), st.atk, false}, {"Defesa", equipStat(&ItemDef::def), st.def, false}, {"HP", equipStat(&ItemDef::hp), st.hp, false}, {"Ataque Especial", -1, st.spAtk, false}, {"Defesa Especial", -1, st.spDef, false}, {"Chance de Crítico", -1, st.crit, true}, {"Dano Crítico", -1, st.critDmg, true}, {"Recuperação de HP", -1, st.hpRec, true}, {"Recuperação de MP", -1, st.mpRec, true}, {"Ganho de GP", -1, st.gpBonus, true}};
        for (int i = 0; i < 11; i++) { float y = 262 + 16.6f * i; char b[32]; if (i & 1) box(21, y, 281, 16, hx(0x3c4c70), 0.45f); text(f[i].n, 27, y + 2, 12, i ? WHITE : GOLD); if (f[i].a >= 0) text(dots((long)f[i].a), 210, y + 2, 12, i ? WHITE : GOLD, 2); snprintf(b, sizeof b, f[i].pc ? "%.2f%%" : "%.0f", f[i].r); text(f[i].r != 0 ? b : "-", 298, y + 2, 12, f[i].r != 0 ? hx(0x8ff0b0) : SOFT, 2); }
        silverTabs(2, tab, 314, 69, 84, 18, ID_TAB + 20, [&](int i, float x, float y, Col k) { text(i ? "Baús" : "Runas", x, y - 6, 12, k, 1); }); panel(532, 69, 92, 15, HDR); text(S_(gSys.st.runes.size()) + " runas", 578, 71, 11, hx(0xffb4b4), 1);
        box(313, 88, 311, 17, hx(0x5c6c94)); text(tab ? "Abra baús para receber runas" : "Só uma runa de cada forma pode ser equipada", 319, 91, 11, WHITE);
        if (!tab) {
            for (int r = 0; r < 7; r++) for (int k = 0; k < 8; k++) panel(315 + 37.5f * k, 109 + 39.2f * r, 35, 37, LCELL);
            g.draw([&](int i, float x, float y, bool on) { auto& r = gSys.st.runes[i]; cell(r, x + 1, roundf(y) + 1, 36); if (r.equipped) spr("mission_04", 268, 47, 30, 30, x + 23, y + 2, 13, 13); if (on && !dial) frame(x, y, 38, 38, hx(0xfff06a), 2); }); if (!g.n) text("Nenhuma runa: abra um baú", 464, 230, 13, INK2, 1); }
        else s.draw([&](int i, float x, float y, bool on) {
            panel(x, y + 1, 294, 43, on && !dial ? CRDON : CRD); if (!i) { itemCell(1637780, x + 4, y + 5, 35, 35); text("Abrir baú de runa", x + 46, y + 9, 13, WHITE); text("Você tem " + S_(chests()), x + 46, y + 26, 12, chests() ? GREEN : SOFT); return; }
            auto& r = gSys.runeShop[i - 1]; itemCell(r.itemId, x + 4, y + 5, 35, 35); text(itemName(r.itemId) + (r.count > 1 ? " x" + S_(r.count) : ""), x + 46, y + 7, 12, WHITE, 0, 244); panel(x + 46, y + 23, 130, 17, PRC); micon(r.vp ? 1 : 0, x + 50, y + 26, 11); text(dots((long)(r.vp ? r.vp : r.gp)), x + 72, y + 25, 12, WHITE); if (r.limit > 0) text("Limite " + S_(gSys.st.runeShopBought[r.id]) + "/" + S_(r.limit), x + 288, y + 27, 11, SOFT, 2); });
        auto* r = cur(); bool up = r && r->enchant < 10; panel(313, 386, 311, 20, BODY); btn("Fortalecer", 316, 388, 86, 16, K_GRAY, ID_BTN, up, 11); btn(r && r->equipped ? "Remover" : "Equipar", 405, 388, 86, 16, K_GRAY, ID_BTN + 1, r != nullptr, 11);
        panel(313, 409, 311, 37, BODY); micon(0, 320, 421, 13); text(dots(gpCoins), 344, 421, 13, WHITE); text("Pedras Sombrias: " + dots(craft::st.dark), 616, 421, 12, GOLD, 2);   // [forja]
        gameBar(1); if (!r || !still(r->uid)) return;
        float X = dial ? px(ds) : g.cellX(), Y = dial ? py(ds) : g.cellY(), tx = X > 320 ? X - 212 : X + 38, ty = fmaxf(46, fminf(Y, 300)); static const char* fm[] = {"Forma: círculo", "Forma: escudo", "Forma: losango", "Forma: pentágono", "Forma: hexágono"};
        panel(tx, ty, 208, 142, TIP); text("Runa T" + S_(r->tier + 1) + " (+" + S_(r->enchant) + ")", tx + 104, ty + 8, 14, hx(0xe06cf0), 1); cell(*r, tx + 10, ty + 28, 36); text("Runa de Atributo", tx + 54, ty + 31, 12, WHITE); text(fm[std::max(0, std::min(4, r->slot))], tx + 54, ty + 47, 12, SOFT);
        text(val(*r, -1, true), tx + 10, ty + 70, 12, CYAN, 0, 190); for (size_t i = 0; i < r->sec.size(); i++) text(val(*r, (int)i, true), tx + 10, ty + 84 + 13.f * i, 11, WHITE, 0, 190); text(r->equipped ? "Equipada" : "Não equipada", tx + 10, ty + 124, 11, r->equipped ? GREEN : DIM); }
};

// ======================================================================== Configuracao de Atalhos (pelo menu do FN ou por Opcoes)
namespace keycfg {
static const Col CC[4] = {hx(0xe8c440), hx(0x4d9be8), hx(0x43b85c), hx(0xb93a62)};
static const char* CN[4] = {"Controles de Personagem", "Atalho Rápido", "Controles de Interface", "Sistema"};
static const std::vector<int> CA[4] = {{B_UP, B_DOWN, B_LEFT, B_RIGHT, B_ATK, B_JMP, B_S1, B_S2, B_S3, B_S4, B_FORM}, {B_ITEM, B_PET, B_ESC, B_SKIP}, {B_OK, B_BACK, B_X, B_L1, B_R1, B_ALT, B_TIP, B_LOCK}, {B_MENU, B_CFG}};
static int catOf(int a) { for (int c = 0; c < 4; c++) for (int q : CA[c]) if (q == a) return c; return 0; }
struct Key { float w; int sc; const char* n; float x = 0, y = 0, h = 22; };
static const std::vector<Key>& kb() {
    static std::vector<Key> v; if (!v.empty()) return v; const float U = 25.6f;
    auto row = [&](float y, float x, std::initializer_list<Key> l) { for (Key k : l) { k.x = roundf(32 + x * U); k.y = y; x += k.w; k.w = floorf(k.w * U - 2); v.push_back(k); } };
    #define Q(n, s) Key{1, SDL_SCANCODE_##s, n}
    row(80, 0, {Q("Esc", ESCAPE)}); row(80, 1.5f, {Q("F1", F1), Q("F2", F2), Q("F3", F3), Q("F4", F4)}); row(80, 6, {Q("F5", F5), Q("F6", F6), Q("F7", F7), Q("F8", F8)}); row(80, 10.5f, {Q("F9", F9), Q("F10", F10), Q("F11", F11), Q("F12", F12)});
    row(107, 0, {Q("'", GRAVE), Q("1", 1), Q("2", 2), Q("3", 3), Q("4", 4), Q("5", 5), Q("6", 6), Q("7", 7), Q("8", 8), Q("9", 9), Q("0", 0), Q("-", MINUS), Q("=", EQUALS), {1.6f, SDL_SCANCODE_BACKSPACE, "<--"}});
    row(131, 0, {{1.5f, SDL_SCANCODE_TAB, "Tab"}, Q("Q", Q), Q("W", W), Q("E", E), Q("R", R), Q("T", T), Q("Y", Y), Q("U", U), Q("I", I), Q("O", O), Q("P", P), Q("[", LEFTBRACKET), Q("]", RIGHTBRACKET), {1.1f, SDL_SCANCODE_BACKSLASH, "\\"}});
    row(155, 0, {{1.75f, SDL_SCANCODE_CAPSLOCK, "Caps"}, Q("A", A), Q("S", S), Q("D", D), Q("F", F), Q("G", G), Q("H", H), Q("J", J), Q("K", K), Q("L", L), Q(";", SEMICOLON), Q("'", APOSTROPHE), {1.85f, SDL_SCANCODE_RETURN, "Enter"}});
    row(179, 0, {{2.3f, SDL_SCANCODE_LSHIFT, "Shift"}, Q("Z", Z), Q("X", X), Q("C", C), Q("V", V), Q("B", B), Q("N", N), Q("M", M), Q(",", COMMA), Q(".", PERIOD), Q("/", SLASH), {2.3f, SDL_SCANCODE_RSHIFT, "Shift"}});
    row(203, 0, {{1.5f, SDL_SCANCODE_LCTRL, "Ctrl"}, {1.5f, SDL_SCANCODE_LALT, "Alt"}, {7.1f, SDL_SCANCODE_SPACE, "Espaço"}, {1.5f, SDL_SCANCODE_RALT, "Alt"}, {1.5f, SDL_SCANCODE_RCTRL, "Ctrl"}});
    row(107, 15, {Q("Ins", INSERT), Q("Hom", HOME), Q("PgU", PAGEUP)}); row(131, 15, {Q("Del", DELETE), Q("End", END), Q("PgD", PAGEDOWN)}); row(179, 16, {Q("^", UP)}); row(203, 15, {Q("<", LEFT), Q("v", DOWN), Q(">", RIGHT)});
    row(131, 18.4f, {Q("7", KP_7), Q("8", KP_8), Q("9", KP_9), Q("+", KP_PLUS)}); row(155, 18.4f, {Q("4", KP_4), Q("5", KP_5), Q("6", KP_6), Q("*", KP_MULTIPLY)}); row(179, 18.4f, {Q("1", KP_1), Q("2", KP_2), Q("3", KP_3), Q("-", KP_MINUS)}); row(203, 18.4f, {{2, SDL_SCANCODE_KP_0, "0"}, Q(".", KP_PERIOD), Q("Ent", KP_ENTER)});
    #undef Q
    return v; }
static const std::vector<Key>& pad() {   // desenho do R36S: sc = numero do botao
    static const std::vector<Key> v = {{62, 4, "L1", 66, 80, 18}, {62, 6, "L2", 66, 100, 18}, {62, 5, "R1", 512, 80, 18}, {62, 7, "R2", 512, 100, 18}, {24, 8, "^", 92, 130, 22}, {24, 10, "<", 68, 152, 22}, {24, 11, ">", 116, 152, 22}, {24, 9, "v", 92, 174, 22},
        {26, 2, "X", 526, 128, 24}, {26, 3, "Y", 500, 151, 24}, {26, 1, "A", 552, 151, 24}, {26, 0, "B", 526, 174, 24}, {40, 14, "L3", 156, 192, 26}, {40, 15, "R3", 444, 192, 26}, {62, 12, "SELECT", 214, 206, 18}, {60, 16, "FN", 290, 206, 18}, {62, 13, "START", 364, 206, 18}};
    return v; }
static bool fixedKey(int k) { return k == SDL_SCANCODE_F5 || k == SDL_SCANCODE_F11 || k == SDL_SCANCODE_RETURN; }
}
static void configScreen(SDL_Window* win) {
    using namespace keycfg; enum { C_X = 99, C_TAB = 100, C_CAT = 110, C_ACT = 200, C_BT = 300, C_KEY = 1000 };
    bool key = gKbd, waiting = false, done = false; int ct = 0, zone = 1, sel = 0, bt = 0; const int dz0 = gDz; float hold = 0.2f, noteT = 0, csT = 0.6f; std::string note; Uint64 last = SDL_GetPerformanceCounter(); std::vector<Hot> hs;
    int b0[B_N], c0[B_N], k0[B_N], pend = -1; memcpy(b0, binds, sizeof b0); memcpy(c0, binds2, sizeof c0); memcpy(k0, kbinds, sizeof k0); const char* cs = getenv("GCTEST_CFGKEYS");   // teste: scancodes separados por virgula
    SDL_Event inj{}; bool hasInj = false;   // evento de teste
    auto tell = [&](const std::string& s) { note = s; noteT = 4; };
    auto apply = [&](bool kbd, int v, int v2 = -1) {
        int a = CA[ct][sel], o = -1; pend = -1; if (kbd) { for (int i = 0; i < B_N; i++) if (i != a && kbinds[i] == v && (actGrp(i) & actGrp(a))) o = i; setBind(kbinds, a, v); } else o = setPad(a, v, v2); saveBinds(); sfx("ui_ok"); waiting = false; hold = 0.25f; key = kbd; tell(std::string(actName[a]) + " = " + (kbd ? keyName(v) : padLabel(a)) + (o >= 0 ? std::string("   (trocou com ") + actName[o] + ")" : "")); };
    auto press = [&](int b) {
        sfx("ui_ok"); if (b == 3) { done = true; return; } if (b == 1) { gDz = gDz >= 50 ? 15 : gDz + 5; saveBinds(); tell("Folga do analógico direito: " + std::to_string(gDz) + "%   (aumente se o cursor andar sozinho)"); return; } gDz = b ? dz0 : DZ_DEF; memcpy(binds, b ? b0 : bindDef, sizeof b0); for (int i = 0; i < B_N; i++) binds2[i] = b ? c0[i] : -1; memcpy(kbinds, b ? k0 : kbindDef, sizeof k0); saveBinds(); tell(b ? "Mudanças desfeitas" : "Controles padrão restaurados"); };
    auto ask = [&] { waiting = true; pend = -1; hold = 0.12f; sfx("ui_ok"); };
    auto at = [&](float x, float y) { for (auto& h : hs) if (x >= h.x && x < h.x + h.w && y >= h.y && y < h.y + h.h) return h.id; return -1; };
    for (float tt = 0; !done;) {
        Uint64 now = SDL_GetPerformanceCounter(); float dt = float(now - last) / SDL_GetPerformanceFrequency(); last = now; tt += dt; hold -= dt; noteT -= dt; gCurVis -= dt;
        if (cs && *cs && tt > csT) { csT = tt + 0.35f; SDL_Event e{}; const int kv = atoi(cs); if (kv >= 1000) { e.type = kv >= 2000 ? SDL_JOYBUTTONUP : SDL_JOYBUTTONDOWN; e.jbutton.button = kv % 1000; } else { e.type = SDL_KEYDOWN; e.key.keysym.scancode = (SDL_Scancode)kv; } inj = e; hasInj = true; cs = strchr(cs, ','); if (cs) cs++; }
        { float ax, ay; stickR(ax, ay); if (ax != 0 || ay != 0) { gScrX = fmaxf(0, fminf(1023, gScrX + ax * 700 * dt)); gScrY = fmaxf(0, fminf(767, gScrY + ay * 700 * dt)); gCurVis = 3; } }   // analogico direito = cursor
        SDL_Event ev;
        while (hasInj ? (ev = inj, hasInj = false, true) : SDL_PollEvent(&ev) != 0) {
            const int n = (int)CA[ct].size(); if (ev.type == SDL_QUIT) { SDL_PushEvent(&ev); return; } if (ev.type == SDL_KEYDOWN && ev.key.repeat) continue;
            const int k = ev.type == SDL_KEYDOWN ? ev.key.keysym.scancode : 0, b = ev.type == SDL_JOYBUTTONDOWN ? ev.jbutton.button : -1; if (k) gKbd = true; if (b >= 0) gKbd = false;
            bool mv = ev.type == SDL_MOUSEMOTION, md = ev.type == SDL_MOUSEBUTTONDOWN, ck = md && ev.button.button == SDL_BUTTON_LEFT;
            if (mv) { gScrX = tela::mouseX(ev.motion.x); gScrY = tela::mouseY(ev.motion.y); gCurVis = 3; } if (ck) { gScrX = tela::mouseX(ev.button.x); gScrY = tela::mouseY(ev.button.y); } if (b == 15 && gCurVis > 0 && !waiting) ck = true;
            int hv = at(gScrX * W / 1024.f, gScrY * H / 768.f);
            if (waiting) {
                if (hold > 0) continue;
                if (k == SDL_SCANCODE_ESCAPE || (md && !(ck && hv >= C_KEY))) { waiting = false; hold = 0.15f; sfx("ui_back"); }
                else if (fixedKey(k) || (ck && key && fixedKey(hv - C_KEY))) tell("Essa tecla é fixa do jogo: escolha outra");
                else if (ck) apply(key, hv - C_KEY); else if (k) apply(true, k);
                else if (b >= 0) {   // acoes da fase aceitam 2 botoes juntos: segura um e aperta o outro; soltar o primeiro sem par = botao unico
                    if (!comboOk(CA[ct][sel])) apply(false, b); else if (pend < 0) pend = b;
                    else if (b != pend) { if ((b == 12 && pend == 13) || (b == 13 && pend == 12)) { pend = -1; tell("SELECT + START fecha o jogo: escolha outra combinação"); } else apply(false, pend, b); } }
                else if (ev.type == SDL_JOYBUTTONUP && ev.jbutton.button == pend) apply(false, pend);
                continue; }
            if (hold > 0) continue; if (md && !ck) { done = true; continue; }
            if (mv || ck) {
                if (hv >= C_ACT && hv < C_ACT + n) { zone = 1; sel = hv - C_ACT; if (ck) ask(); } else if (hv >= C_BT && hv < C_BT + 4) { zone = 2; bt = hv - C_BT; if (ck) press(bt); }
                else if (ck && hv == C_X) done = true; else if (ck && (hv == C_TAB || hv == C_TAB + 1)) { key = hv == C_TAB; sfx("ui_move"); }
                else if (ck && hv >= C_CAT && hv < C_CAT + 4) { ct = hv - C_CAT; sel = 0; zone = 0; sfx("ui_move"); }
                else if (ck && hv >= C_KEY) { bool ok = false; for (int c = 0; c < 4 && !ok; c++) for (size_t i = 0; i < CA[c].size() && !ok; i++) if ((key ? kbinds : binds)[CA[c][i]] == hv - C_KEY) { ct = c; sel = (int)i; zone = 1; ok = true; sfx("ui_move"); } }
                continue; }
            bool u = b == 8 || k == SDL_SCANCODE_UP, d = b == 9 || k == SDL_SCANCODE_DOWN, l = b == 10 || k == SDL_SCANCODE_LEFT, r = b == 11 || k == SDL_SCANCODE_RIGHT;
            if (ev.type == SDL_JOYHATMOTION) { int v = ev.jhat.value; u = v & SDL_HAT_UP; d = v & SDL_HAT_DOWN; l = v & SDL_HAT_LEFT; r = v & SDL_HAT_RIGHT; }
            static int axh[2] = {0, 0}; if (ev.type == SDL_JOYAXISMOTION && ev.jaxis.axis < 2) { int v = ev.jaxis.value, z = v < -24000 ? -1 : v > 24000 ? 1 : 0; int& h = axh[ev.jaxis.axis]; if (z != h) { h = z; if (ev.jaxis.axis) { u = z < 0; d = z > 0; } else { l = z < 0; r = z > 0; } } }
            if (u || d || l || r) { gCurVis = 0; sfx("ui_move");
                if (zone == 0) { if (u && ct) { ct--; sel = 0; } else if (d) { if (ct < 3) { ct++; sel = 0; } else { zone = 2; bt = 0; } } else if (r) { zone = 1; sel = 0; } }
                else if (zone == 1) { if (u && sel >= 2) sel -= 2; else if (d) { if (sel + 2 < n) sel += 2; else { zone = 2; bt = 2; } } else if (l) { if (sel & 1) sel--; else zone = 0; } else if (r && !(sel & 1) && sel + 1 < n) sel++; }
                else if (u) zone = bt ? 1 : 0; else if (l && bt) bt--; else if (r && bt < 3) bt++; }
            else if (b == 4 || b == 5 || k == SDL_SCANCODE_TAB) { key = !key; sfx("ui_move"); }
            else if (b == 1 || k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_SPACE) { if (zone == 0) { zone = 1; sel = 0; sfx("ui_move"); } else if (zone == 1) ask(); else press(bt); }
            else if (b == 0 || b == 16 || k == SDL_SCANCODE_ESCAPE || k == SDL_SCANCODE_BACKSPACE || k == SDL_SCANCODE_F1) done = true; }
        if (getenv("GCTEST_CFGSHOT") && (!cs || !*cs) && tt > csT + 0.3f) done = true;
        // ---- desenho
        glViewport(0, 0, W, H); glClearColor(0.03f, 0.04f, 0.09f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); box(0, 0, 640, 480, hx(0x03050c), 0.62f); hs.clear();
        const std::vector<int>& L = CA[ct]; const int* tb = key ? kbinds : binds; int cur = tb[L[sel]], cur2 = key ? -1 : binds2[L[sel]]; bool blink = waiting && fmodf(tt, 0.4f) < 0.2f;
        panel(18, 8, 604, 464, WIN); text("Configuração de Atalhos", 320, 15, 17, WHITE, 1); panel(594, 13, 22, 22, CELL); text("X", 605, 17, 14, SOFT, 1); hs.push_back({594, 13, 22, 22, C_X}); panel(24, 40, 592, 30, INSET);
        for (int i = 0; i < 2; i++) { bool on = key == !i; float x = 150 + 172.f * i; panel(x, 43, 168, 24, on ? TABON : TABOFF); text(i ? "Configurações de Controle" : "Configurações de Teclado", x + 84, 48, 13, on ? WHITE : hx(0xa5adc9), 1, 164); hs.push_back({x, 43, 168, 24, C_TAB + i}); }
        panel(24, 73, 592, 160, INSET); if (!key) { panel(48, 120, 544, 108, TILE); panel(222, 78, 196, 122, SLOT); box(228, 84, 184, 110, hx(0x0a0f1d)); text("R36S", 320, 112, 26, hx(0x3a4c80), 1); text("Analógico esquerdo: andar", 320, 150, 11, DIM, 1); text("Analógico direito: roda / cursor", 320, 166, 11, DIM, 1); }
        for (auto& k : key ? kb() : pad()) {
            bool m[4] = {false, false, false, false}; int nb = 0; for (int a = 0; a < B_N; a++) if (tb[a] == k.sc || (!key && binds2[a] == k.sc)) m[catOf(a)] = true; if (key && (k.sc == SDL_SCANCODE_ESCAPE || fixedKey(k.sc))) m[3] = true; for (bool q : m) nb += q;
            panel(k.x, k.y, k.w, k.h, NAVY); float y = k.y + 1; for (int c = 0; c < 4; c++) if (m[c]) { float h = (k.h - 2) / nb; box(k.x + 1, y, k.w - 2, h, CC[c], 0.72f); y += h; }
            int px = strlen(k.n) > 2 && k.w < 30 ? 10 : 12; if (nb) textO(k.n, k.x + k.w / 2, k.y + (k.h - px) / 2, px, WHITE, 1); else text(k.n, k.x + k.w / 2, k.y + (k.h - px) / 2, px, hx(0xc8d2ea), 1);
            if (k.sc == cur || k.sc == cur2) frame(k.x - 1, k.y - 1, k.w + 2, k.h + 2, blink ? hx(0xff7a50) : WHITE, 2); hs.push_back({k.x, k.y, k.w, k.h, C_KEY + k.sc}); }
        panel(24, 237, 172, 150, INSET); for (int c = 0; c < 4; c++) { float y = 241 + 36.f * c; bool on = c == ct; panel(28, y, 164, 33, on ? TABON : ROW); if (zone == 0 && on) frame(28, y, 164, 33, GOLD); box(33, y + 7, 18, 18, CC[c]); text(CN[c], 57, y + 10, 12, on ? WHITE : SOFT, 0, 133); hs.push_back({28, y, 164, 33, C_CAT + c}); }
        panel(200, 237, 416, 150, INSET); for (int i = 0; i < (int)L.size(); i++) { float x = 205 + 204.f * (i % 2), y = roundf(241 + 23.6f * (i / 2)); bool on = zone == 1 && i == sel, wt = waiting && on; panel(x, y, 202, 22, on ? ROWON : ROW); if (on) frame(x, y, 202, 22, GOLD, 1); text(actName[L[i]], x + 6, y + 5, 12, WHITE, 0, 120);
            box(x + 128, y + 3, 70, 16, wt ? hx(0x8a2a20) : hx(0x05070d)); text(wt ? (pend >= 0 ? std::string(btnName(pend)) + " + ?" : std::string("aperte...")) : key ? keyName(tb[L[i]]) : padLabel(L[i]), x + 163, y + 5, 12, wt ? WHITE : hx(0xffd84a), 1, 68); hs.push_back({x, y, 202, 22, C_ACT + i}); }
        text(noteT > 0 ? note : waiting ? (key ? "Aperte a tecla desejada ou clique nela no desenho.   Esc: cancelar" : comboOk(CA[ct][sel]) ? "Aperte um botão, ou segure um e aperte outro para usar os dois juntos." : "Aperte o botão desejado no controle.") : gKbd ? "Setas: escolher   Enter ou clique: mudar   Tab: teclado / controle   Esc: sair" : "Direcional: escolher   " + std::string(btnName(binds[B_OK])) + ": mudar   L1/R1: teclado / controle   " + btnName(binds[B_BACK]) + ": sair", 320, 396, 12, noteT > 0 ? hx(0x9dffb0) : hx(0x9fb0ff), 1, 590);
        text("As mudanças valem na hora. REVERTER volta ao que era quando a tela abriu.", 320, 412, 11, DIM, 1, 590);
        const std::string bn[] = {"PADRÃO", "Folga do analógico direito: " + std::to_string(gDz) + "%", "REVERTER", "SALVAR"}; static const float bx[] = {28, 146, 388, 504}, bw[] = {108, 232, 108, 108}; for (int i = 0; i < 4; i++) { panel(bx[i], 432, bw[i], 30, i == 1 || i == 2 ? GREY : INDIGO); text(bn[i], bx[i] + bw[i] / 2, i == 1 ? 441 : 440, i == 1 ? 12 : 14, WHITE, 1, bw[i] - 8); if (zone == 2 && bt == i) frame(bx[i] - 1, 431, bw[i] + 2, 32, GOLD); hs.push_back({bx[i], 432, bw[i], 30, C_BT + i}); }
        if (gCurVis > 0) { float mx = gScrX * W / 1024.f, my = gScrY * H / 768.f; for (int r = 0; r < 16; r++) rect(mx - 1, H - my - r, (16 - r) * 0.8f + 3, 2, 0, 0, 0); for (int r = 1; r < 14; r++) rect(mx + 1, H - my - r, (14 - r) * 0.8f, 1, 1, 1, 1); }
        if (const char* shot = getenv("GCTEST_CFGSHOT")) if (tt > 0.4f) { std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            if (FILE* sf = fopen(shot, "wb")) { fprintf(sf, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, sf); fclose(sf); } }
        texFrame(); present(win); }
}

// ======================================================================== [port] Medidores e menu do FN / F1
// temperatura do aparelho em graus; -1 = sem sensor (PC)
static int portTemp() {
    static int v = -1; static Uint32 nx = 0; if (nx && SDL_GetTicks() < nx) return v; nx = SDL_GetTicks() + 1000; if (const char* q = getenv("GCTEST_TEMP")) return v = atoi(q);
#ifndef _WIN32
    int m = 0; if (FILE* f = fopen("/sys/class/thermal/thermal_zone0/temp", "r")) { if (fscanf(f, "%d", &m) != 1) m = 0; fclose(f); } v = m > 1000 ? m / 1000 : m > 0 ? m : -1;
#endif
    return v; }
// canto de cima a direita, por cima de qualquer tela; devolve o estado grafico como estava
static void meters() {
    if (!pFlat || gRoot.empty()) return; static bool ready = false; if (!ready && !(ready = exists(gRoot + "/ui/font.ttf"))) return; const int tp = gShowTemp ? portTemp() : -1; if (!gShowFps && tp < 0) { gMeterW = 0; return; }
    GLint vp[4], pg, bs, bd; glGetIntegerv(GL_VIEWPORT, vp); glGetIntegerv(GL_CURRENT_PROGRAM, &pg); glGetIntegerv(GL_BLEND_SRC_ALPHA, &bs); glGetIntegerv(GL_BLEND_DST_ALPHA, &bd);
    const GLboolean dt = glIsEnabled(GL_DEPTH_TEST), bl = glIsEnabled(GL_BLEND), sc = glIsEnabled(GL_SCISSOR_TEST), cf = glIsEnabled(GL_CULL_FACE);
    glViewport(0, 0, W, H); glDisable(GL_DEPTH_TEST); glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); beginFlat();
    const std::string a = gShowFps ? std::to_string(gFpsNow) + " FPS" : "", b = tp >= 0 ? std::to_string(tp) + "°C" : ""; const float wa = a.empty() ? 0 : 42, wb = b.empty() ? 0 : 32, w = wa + wb + 6, x = 638 - w; gMeterW = w + 4;
    box(x, 1, w, 13, hx(0x05070d), 0.72f); if (wa) text(a, x + 3 + wa, 2, 11, gFpsNow >= 50 ? GREEN : gFpsNow >= 30 ? GOLD : RED, 2); if (wb) text(b, x + 3 + wa + wb, 2, 11, tp < 70 ? WHITE : tp < 80 ? GOLD : RED, 2);
    if (const char* sh = getenv("GCTEST_METERSHOT")) { static int k = 0; static Uint32 nx = SDL_GetTicks() + 1500; if (k < 12 && SDL_GetTicks() >= nx) { nx = SDL_GetTicks() + 1500;   // teste: foto com os medidores
        std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); if (FILE* f = fopen((sh + std::to_string(k++) + ".ppm").c_str(), "wb")) { fprintf(f, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int i = 0; i < W; i++) fwrite(&px[(y * W + i) * 4], 1, 3, f); fclose(f); } } }
    if (dt) glEnable(GL_DEPTH_TEST); if (!bl) glDisable(GL_BLEND); if (sc) glEnable(GL_SCISSOR_TEST); if (cf) glEnable(GL_CULL_FACE); glBlendFunc(bs, bd); { tela::Raw rw; glViewport(vp[0], vp[1], vp[2], vp[3]); } if ((GLuint)pg != pFlat) glUseProgram(pg);
}
static void portMenu(SDL_Window* win) {
    enum { FPS, TEMP, TOON, EDGE, RES, FILL, FULL, VOL, KEYS, QUIT, YES = 50, NO, SLIDER = 60, CLOSE = 99 };
    struct Row { int id; const char* head; const char* name; const char* tip; };
    std::vector<Row> rows; int seen[2] = {0, 0};
    auto build = [&] {   // Resolucao e Preencher so aparecem quando ha o que escolher nesta tela
    seen[0] = tela::dw; seen[1] = tela::dh; rows = {{FPS, "Medidores", "Mostrar FPS", "Quadros por segundo no canto de cima, em qualquer tela."}};
    if (portTemp() >= 0) rows.push_back({TEMP, nullptr, "Mostrar temperatura", "Temperatura do processador do aparelho, no mesmo canto."});
    rows.push_back({TOON, "Imagem", "Efeitos cartoon", "Sombreado estilo desenho nos personagens."}); rows.push_back({EDGE, nullptr, "Contorno dos personagens", "Linha escura em volta dos personagens. Desligar pode deixar o jogo mais leve."});
    if (tela::hasRes()) rows.push_back({RES, nullptr, "Resolução", "Rápida: mais leve. Nítida: usa todos os pontos da tela, mas pode ficar lenta."});
    if (tela::hasFill()) rows.push_back({FILL, nullptr, "Preencher a tela", "Estica a imagem até as bordas. Desligado, mantém a proporção original."});
#ifdef _WIN32
    rows.push_back({FULL, nullptr, "Tela cheia", "Usa o monitor inteiro."});
#endif
    rows.push_back({VOL, "Som", "Volume total", "Esquerda e direita mudam. Os outros volumes ficam em Opções, no menu do jogo."});
    rows.push_back({KEYS, "Jogo", "Configurar botões", "Troca os botões do controle e do teclado."}); rows.push_back({QUIT, nullptr, "Fechar o jogo", "Sai para o menu do aparelho."}); };
    build();
    int sel = 0, yn = 0; bool ask = false, quit = false; std::vector<Hot> hs; Uint64 last = SDL_GetPerformanceCounter(); sfx("ui_ok");
    auto full = [&] { return (SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP) != 0; };
    auto on = [&](int id) { return id == FPS ? gShowFps : id == TEMP ? gShowTemp : id == TOON ? optToon : id == EDGE ? optEdge : id == RES ? tela::sharp : id == FILL ? tela::fill : full(); };
    auto setVol = [&](float v) { v = fmaxf(0, fminf(1, roundf(v * 20) / 20)); if (v == volAll) return; volAll = v; applyVol(); sfx("ui_move"); saveGame(); };
    auto act = [&](int id) {
        if (id == VOL) return; sfx("ui_ok");
        if (id == FPS) gShowFps = !gShowFps; else if (id == TEMP) gShowTemp = !gShowTemp; else if (id == TOON) optToon = !optToon; else if (id == EDGE) optEdge = !optEdge; else if (id == RES) tela::sharp = !tela::sharp; else if (id == FILL) tela::fill = !tela::fill;
        else if (id == FULL) SDL_SetWindowFullscreen(win, full() ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); else if (id == KEYS) { configScreen(win); last = SDL_GetPerformanceCounter(); } else if (id == QUIT) { ask = true; yn = 0; }
        if (id == FPS || id == TEMP || id == RES || id == FILL) saveBinds(); if (id == TOON || id == EDGE) saveGame(); };
    auto bye = [&] { SDL_Event e{}; e.type = SDL_QUIT; SDL_PushEvent(&e); };   // quem abriu o menu fecha o jogo pelo caminho de sempre
    while (true) {
        const Uint64 now = SDL_GetPerformanceCounter(); const float dt = fminf(0.1f, float(now - last) / SDL_GetPerformanceFrequency()); last = now;
        MenuIn in = pollMenu(quit); if (quit) { bye(); return; } gCurVis -= dt;
        if (seen[0] != tela::dw || seen[1] != tela::dh) { const int id = rows[sel].id; build(); sel = std::min(sel, (int)rows.size() - 1); for (int i = 0; i < (int)rows.size(); i++) if (rows[i].id == id) sel = i; hs.clear(); }   // tela cheia no PC
        const int n = (int)rows.size();
        { float ax, ay; stickR(ax, ay); if (ax != 0 || ay != 0) { gScrX = fmaxf(0, fminf(1023, gScrX + ax * 700 * dt)); gScrY = fmaxf(0, fminf(767, gScrY + ay * 700 * dt)); gCurVis = 3; } }
        const float mx = gScrX * W / 1024.f, my = gScrY * H / 768.f; int hv = -1; for (auto& h : hs) if (mx >= h.x && mx < h.x + h.w && my >= h.y && my < h.y + h.h) hv = h.id; if (gCurVis <= 0 && !in.click) hv = -1;
        if (ask) {
            if (hv == YES || hv == NO) yn = hv == YES; if (in.left || in.right) { yn = !yn; sfx("ui_move"); }
            if (in.back || in.esc || in.cfg) { ask = false; sfx("ui_back"); } else if (in.ok || in.start || (in.click && (hv == YES || hv == NO))) { if (yn) { sfx("ui_ok"); bye(); return; } ask = false; sfx("ui_back"); } }
        else {
            if (hv >= 0 && hv < n) sel = hv; if (hv == SLIDER) for (int i = 0; i < n; i++) if (rows[i].id == VOL) sel = i;
            if (in.up) { sel = (sel + n - 1) % n; sfx("ui_move"); } if (in.down) { sel = (sel + 1) % n; sfx("ui_move"); } const int id = rows[sel].id;
            if (in.back || in.esc || in.cfg || (in.click && hv == CLOSE)) { sfx("ui_back"); return; }
            if (in.left || in.right) { if (id == VOL) setVol(volAll + (in.right ? 0.05f : -0.05f)); else if (id <= FULL && on(id) != in.right) act(id); }
            else if (in.click && hv == SLIDER) setVol((mx - 386) / 110); else if (in.ok || in.start || (in.click && hv >= 0 && hv < n)) act(id); }
        // ---- desenho
        glViewport(0, 0, W, H); glClearColor(0.03f, 0.04f, 0.09f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); box(0, 0, 640, 480, hx(0x03050c), 0.62f); hs.clear();
        const float X = 110, WW = 420; int nh = 0; for (auto& r : rows) nh += r.head != nullptr; const float hh = 42 + 27.f * nh + 28.f * n + 50, Y = roundf((480 - hh) / 2);
        panel(X, Y, WW, (int)hh, WIN); text("Configurações do Port", 320, Y + 9, 18, WHITE, 1); panel(X + WW - 28, Y + 7, 22, 22, CELL); text("X", X + WW - 17, Y + 11, 14, SOFT, 1); hs.push_back({X + WW - 28, Y + 7, 22, 22, CLOSE}); float y = Y + 38;
        for (int i = 0; i < n; i++) { const Row& r = rows[i]; if (r.head) { text(r.head, X + 16, y + 8, 12, LILAC); const float tw = textWidth(r.head, 12); box(X + 24 + tw, y + 15, WW - 40 - tw, 1, hx(0x4d5886)); y += 27; }
            const bool s = i == sel && !ask; panel(X + 12, y, WW - 24, 26, i == sel ? ROWON : ROW); if (s) frame(X + 12, y, WW - 24, 26, GOLD, 1); text(r.name, X + 24, y + 6, 14, r.id == QUIT ? RED : WHITE); hs.push_back({X + 12, y, WW - 24, 26, i});
            if (r.id == RES) { text(S_(tela::sharp ? tela::aw : W) + "x" + S_(tela::sharp ? tela::ah : H) + (tela::sharp ? " (nítida)" : " (rápida)"), X + WW - 44, y + 7, 12, GREEN, 2); text("<  >", X + WW - 32, y + 6, 13, GOLD, 1); }
            else if (r.id <= FULL) { const bool v = on(r.id); text(v ? "Sim" : "Não", X + WW - 70, y + 7, 12, v ? GREEN : DIM, 2); panel(X + WW - 62, y + 5, 36, 16, v ? TEAL : SLOT); panel(X + WW - (v ? 42 : 60), y + 6, 14, 14, LIGHT); }
            else if (r.id == VOL) { box(384, y + 8, 114, 10, hx(0)); grad(386, y + 9, 110 * volAll, 8, hx(0xa5aaff), hx(0x6d73d8), 4); panel(382 + 110 * volAll, y + 5, 8, 16, LIGHT); text(S_((int)roundf(volAll * 100)) + "%", 376, y + 7, 12, WHITE, 2); hs.push_back({380, y + 2, 122, 22, SLIDER}); }
            else text(">", X + WW - 32, y + 6, 14, GOLD, 1); y += 28; }
        text(rows[sel].tip, 320, y + 8, 12, SOFT, 1, WW - 24); hints(K(B_OK) + ": mudar   " + K(B_BACK) + " ou " + K(B_CFG) + ": voltar", 320, y + 30, WW - 24);
        if (ask) { box(0, 0, 640, 480, hx(0), 0.5f); panel(160, 170, 320, 136, WIN); text("Fechar o jogo?", 320, 182, 18, WHITE, 1); text("O jogo salva sozinho entre as fases.", 320, 212, 12, SOFT, 1, 300); text("Se estiver em uma fase, você perde o que fez nela.", 320, 229, 12, SOFT, 1, 300);
            hs.clear(); for (int i = 0; i < 2; i++) { const float x = 184 + 144.f * i; panel(x, 260, 128, 30, i ? REDT : INDIGO); text(i ? "Fechar" : "Continuar", x + 64, 268, 14, WHITE, 1); if (yn == i) frame(x - 1, 259, 130, 32, GOLD); hs.push_back({x, 260, 128, 30, i ? YES : NO}); } }
        if (gCurVis > 0) { for (int r = 0; r < 16; r++) rect(mx - 1, H - my - r, (16 - r) * 0.8f + 3, 2, 0, 0, 0); for (int r = 1; r < 14; r++) rect(mx + 1, H - my - r, (14 - r) * 0.8f, 1, 1, 1, 1); }
        keyShot(); texFrame(); present(win); }
}
