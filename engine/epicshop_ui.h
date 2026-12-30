// epicshop_ui.h - [telas] Loja de Moedas Epicas como no video (incluido DENTRO do namespace nui, em modern_ui2.h).
// Aba Aprimorar: o video mostra as pecas do Verdadeiro Dragao de Ferro, que nao existem na build de 2022; ficam ali os aneis heroicos (comprar e aprimorar), como antes.
struct EpicShop : Screen {
    int tab = 0, fil = 0; Grid g; std::vector<int> L;   // L: linha do estoque; na aba Aprimorar, indice do anel (+1000 = aprimorar)
    static constexpr float LW = 432;
    static Col gcol(int id) { auto i = epic::grade.find(id); int k = i == epic::grade.end() ? gradeCol(id) + (gradeCol(id) ? 2 : 0) : i->second; return k == 5 ? hx(0xff5cf4) : k == 4 ? hx(0xfff04a) : k == 3 ? hx(0x4aa8ff) : WHITE; }
    void build() { L.clear(); if (tab == 1) { for (size_t i = 0; i < gSys.heroItems.size(); i++) if (gSys.heroItems[i].next >= 0 && invCount(gSys.heroItems[i].itemId)) L.push_back(1000 + (int)i); for (int i : gSys.heroStock()) L.push_back(i); }
        else for (size_t i = 0; i < epic::stock.size(); i++) if (epic::stock[i].tab == tab && (!fil || epic::stock[i].filt == fil) && epic::pick(epic::stock[i], uiVar["char"])) L.push_back((int)i); }
    void enter(const std::string&) override { epic::turn(); build(); } void layout() { g.set((int)L.size(), 2, 13, 90, 400, 334, 66.8f); }
    void setTab(int k) { tab = k; fil = 0; g.sel = 0; g.scr = g.tgt = 0; build(); sfx("ui_move"); } void setFil(int k) { if (tab) return; fil = k; g.sel = 0; g.scr = g.tgt = 0; build(); sfx("ui_move"); }
    struct Row { int id = 0, cur = 0, price = 0, qty = 1, week = 0, left = 1; bool up = false; };
    Row row(int l) { Row r; if (tab == 1) { int i = l % 1000; r.up = l >= 1000; int n = r.up ? gSys.heroItems[i].next : i; r.id = gSys.heroItems[n].itemId; r.cur = epic::PIECE; r.price = gSys.heroPrice(n); }
        else { auto& s = epic::stock[l]; r.id = epic::pick(s, uiVar["char"]); r.cur = s.cur; r.price = s.price; r.qty = s.qty; r.week = s.week; r.left = epic::left(l); } return r; }
    static const char* why(int id) { return epic::dead.count(id) ? "Ainda sem uso nesta versão" : ""; }
    void key(MenuIn& in) override { layout(); if (in.l1 || in.r1) { setTab((tab + (in.r1 ? 1 : 3)) % 4); return; } if (in.x && !tab) { setFil((fil + 1) % 4); return; } g.key(in); if (in.ok) act(); }
    void act() { if (!g.n) return; int l = L[g.sel]; Row r = row(l); int id = r.id; std::string coin = r.cur == epic::COIN ? "Moeda Épica" : "Pedaço de Moeda Épica";
        if (*why(id)) { say(itemName(id) + ": ainda sem uso nesta versão, a compra está bloqueada", false); return; }
        if (r.left <= 0) { say("Limite de compra da semana atingido", false); return; }
        if (gSys.titles.count(id) && gSys.st.titles.count(id)) { say("Você já tem este título", false); return; }
        if (invCount(r.cur) < r.price) { say("Faltam moedas: custa " + S_(r.price) + " " + coin + (r.cur == epic::COIN ? ". Ganhe nas Missões Especiais ou troque 10 Pedaços" : ". Ganhe nas missões diárias"), false); return; }
        if (!sure("ep" + S_(tab) + "_" + S_(l), (r.up ? "Aprimorar para " : "Comprar ") + itemName(id) + (r.qty > 1 ? " x" + S_(r.qty) : "") + " por " + S_(r.price) + " " + coin)) return;
        if (tab == 1) { int i = l % 1000; sys([&] { return r.up ? gSys.heroUpgrade(i, inventory) : gSys.heroBuy(i, inventory); }, "ui_buy"); build(); return; }
        if (itemlock::on(r.cur)) { itemlock::hit = r.cur; say(lockText("", false), false); return; }
        if (gSys.titles.count(id)) { auto u = gSys.unlockTitle(id); if (!u.ok) { say(u.msg, false); return; } gSys.takeItem(inventory, r.cur, r.price); }
        else { if (!gSys.takeItem(inventory, r.cur, r.price)) return; for (int k = 0; k < r.qty; k++) inventory.push_back(id); }
        if (r.week) epic::bought[l]++; sfx("ui_buy"); toast("Comprado: " + itemName(id) + (r.qty > 1 ? " x" + S_(r.qty) : "")); saveGame(); build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 4) setTab(i - ID_TAB); else if (i >= ID_SUB && i < ID_SUB + 4) setFil(i - ID_SUB); else if (i == ID_BTN || (i >= 0 && i < g.n)) act(); }
    void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Visualizar", LW + 6, 3, 198, 474); panel(LW + 12, 36, 186, 290, DOLL); doll(LW + 22, 46, 166, 270, t);   // antes: a arma do boneco passa por tras da loja
        window("Loja de Moedas Épicas", 4, 3, LW, 474); tabs({"Item Épico", "Aprimorar", "Item do Abismo", "Item do Julgamento"}, tab, 10, 36, LW - 12, 24); panel(10, 62, LW - 14, 24, INSET);
        int nf = tab ? 1 : 4; for (int i = 0; i < nf; i++) { float x = 14 + 46 * i; bool on = i == fil; if (!i) text("ALL", x + 20, 67, 14, on ? LILAC : DIM, 1); else ficon(i, x + 20, 74, on); if (on) box(x + 2, 83, 36, 2, hx(0x8d95f0)); hot(x, 62, 42, 24, ID_SUB + i); }
        g.draw([&](int i, float x, float y, bool on) { Row r = row(L[i]); bool dead = *why(r.id), can = !dead && r.left > 0; panel(x + 1, y + 1, 197, 64, on ? ROWON : CELL); panel(x + 7, y + 9, 48, 48, SLOT); icon(r.id, x + 10, y + 12, 42); if (itemDb[r.id].slot != "acessorio" && itemDb[r.id].slot != "titulo" && tab != 1) textO("x" + S_(r.qty), x + 52, y + 44, 11, WHITE, 2);
            text(itemName(r.id), x + 126, y + 7, 12, gcol(r.id), 1, 134); box(x + 60, y + 23, 132, 1, hx(0x3a4468)); panel(x + 60, y + 27, 74, 20, SLOT); coinIc(r.cur, x + 63, y + 29); text(S_(r.price), x + 130, y + 31, 13, invCount(r.cur) >= r.price ? WHITE : RED, 2); panel(x + 137, y + 27, 55, 20, can ? BSTL : GREY); text(r.up ? "Aprimorar" : "Comprar", x + 164, y + 31, 11, can ? WHITE : DIM, 1, 52);
            if (dead) text(why(r.id), x + 126, y + 50, 10, DIM, 1, 136); else if (r.week) text("Limite de Compra Semanal(" + S_(r.week - r.left) + "/" + S_(r.week) + ")", x + 126, y + 50, 10, r.left > 0 ? WHITE : RED, 1, 136); if (on) frame(x, y, 199, 66, GOLD); });
        if (!g.n) text("Sem itens", 215, 230, 14, DIM, 1);
        auto coin = [&](float x, int id) { panel(x, 432, 78, 18, PILL); coinIc(id, x + 4, 433); text(dots(invCount(id)), x + 72, 435, 12, WHITE, 2); }; coin(268, epic::COIN); coin(350, epic::PIECE);
        if (g.n) { Row r = row(L[g.sel]); float y = 332; text(itemName(r.id), LW + 105, y, 13, gcol(r.id), 1, 184); y += 18; auto& d = itemDb[r.id]; std::string s = r.id == epic::PIECE ? "" : epic::rnd.count(r.id) ? "Baú de sorteio: abra no inventário" : gSys.titles.count(r.id) ? "Título: use em Coleção" : d.ch >= 0 ? std::string("Para ") + CHAR_NAME[d.ch % 20] : ""; if (!s.empty()) { text(s, LW + 105, y, 11, SOFT, 1, 184); y += 16; }
            if (tab > 1) para("A moeda original desta aba não existe nesta versão: aqui custa Moeda Épica.", LW + 16, y, 178, 11, DIM, 3); btn(r.up ? "Aprimorar" : "Comprar", LW + 45, 440, 120, 26, K_BLUE, ID_BTN, !*why(r.id) && r.left > 0); }
        hints(K(B_OK) + ": comprar   L1/R1: aba   " + (tab ? "" : K(B_X) + ": filtro   ") + K(B_BACK) + ": voltar", 218, 457, 410);
        if (g.n) { int id = row(L[g.sel]).id; if (still(id) && g.cellY() > 60) itemTip(id, g.cellX(), g.cellY(), 199, isGear(id)); } }
    static void coinIc(int id, float x, float y) { if (id == epic::COIN) micon(3, x, y, 16); else icon(id, x, y, 16); }
    static void ficon(int k, float cx, float cy, bool on) { Col c = on ? WHITE : hx(0x7f8bb0); if (k == 1) cat(1, 0, cx, cy, 18, c); else if (k == 2) cat(6, 3, cx, cy, 18, c); else cat(3, 0, cx, cy, 18, c); }
};
