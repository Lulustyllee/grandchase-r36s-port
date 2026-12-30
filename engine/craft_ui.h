// craft_ui.h - Oficina (refinamento, transmutar, extrair, visual, pergaminhos), Armazem, aprimoramento/desmanche de runas e fantasia de mascote.
// Incluido DENTRO do namespace nui, depois de modern_ui5.h. Regras: craft.h. Textos: str@br do jogo quando existem.
static std::string upName(int id) { return craft::plus(id) + itemName(id); }
static int stoneIcon(int kind) { return kind == 2 && itemDb.count(craft::STONE_EPIC) && itemDb[craft::STONE_EPIC].icon.id ? craft::STONE_EPIC : craft::STONE; }
static const char* pieceStat(int p) { return p < 0 ? "" : p == 3 || p == 6 ? "Ataque" : p < 3 ? "Defesa" : "HP"; }
static int bonusVal(const craft::Bonus& b) { return b.atk + b.def + b.hp; }

struct Workshop : Screen {
    struct Opt { int id, kind, lv, n; };   // pergaminho ou pedra a usar; id 0 = nenhum
    struct Sale { int id; long price; bool vp; };
    int tab = 0, o = 0, a = 0, b = 0; Grid g; std::vector<int> L; std::vector<Opt> O; std::vector<Sale> V; std::string last; bool lastOk = true;
    int cur() const { return tab == 4 || !g.n ? 0 : L[g.sel]; }
    void build() {
        L.clear(); if (tab == 4) { stock(); g.sel = std::min(g.sel, (int)V.size() - 1); return; }
        for (int id : SU.gear()) { if (!mineItem(id)) continue; if (craft::pieceOf(craft::host.slot(id)) < 0) continue; if ((tab == 1 || tab == 2) && !craft::forged(id)) continue; if (tab == 1 && !invCount(id)) continue; L.push_back(id); }
        if (!std::count(L.begin(), L.end(), a) || (tab && !invCount(a))) a = b, b = 0; if (b && !invCount(b)) b = 0; opts(); }
    void opts() {
        O.clear(); auto add = [&](int id) { if (int n = invCount(id)) O.push_back({id, 0, 0, n}); }; int id = g.n && g.sel < (int)L.size() ? L[g.sel] : L.empty() ? 0 : L[0];
        if (tab == 0) { auto* f = craft::forged(id); if (f) { O.push_back({0, 0, 0, 0}); for (auto& s : craft::scrolls()) if (craft::scrollFits(s, f->lv)) add(s.id); }
            else { if (int n = invCount(craft::STONE)) O.push_back({craft::STONE, 0, 0, n}); if (int n = invCount(craft::STONE_EPIC)) O.push_back({craft::STONE_EPIC, 2, 0, n}); std::map<std::pair<int, int>, int> m; for (auto& s : craft::st.stones) m[{s.kind, s.lv}]++; for (auto& q : m) O.push_back({q.first.first == 2 ? craft::STONE_EPIC : craft::STONE, q.first.first, q.first.second, q.second}); } }
        else if (tab == 1) { add(627340); add(627350); } else if (tab == 2) for (int s : craft::removeScrolls()) add(s); else if (tab == 3) add(craft::LOOK_SCROLL);
        if (o >= (int)O.size()) o = 0; }
    void stock() {   // a loja online vendia estes itens; precos [EST]
        V = {{craft::STONE, 20000, false}, {craft::STONE_EPIC, 900, true}, {627290, 100, true}, {627300, 200, true}, {71780, 10000, false}, {58700, 25000, false}, {71770, 45000, false}, {799350, 490, true}, {627360, 500, true}, {627370, 800, true}, {627380, 1200, true}, {627390, 1800, true},
             {627320, 30000, false}, {627330, 200, true}, {627340, 50000, false}, {627350, 300, true}, {craft::LOOK_SCROLL, 300, true}, {craft::REMOVER, 20000, false}, {8880, 500, false}, {craft::WH_SLOTS, 500, true}, {craft::WH_CHEST, 1000, true}};
        int c = uiVar["char"]; std::set<int> got; for (auto& r : gSys.recipesAll) { auto it = itemDb.find(r.itemId); if (it == itemDb.end() || (it->second.ch >= 0 && it->second.ch != c)) continue; for (auto& m : r.mats) if (itemName(m.first).rfind("Livro", 0) == 0 && got.insert(m.first).second) V.push_back({m.first, 5000, false}); } }
    void enter(const std::string&) override { a = b = o = 0; last.clear(); build(); }
    void layout() { g.set(tab == 4 ? (int)V.size() : (int)L.size(), 1, 14, 74, 256, 368, 38); }
    void setTab(int t) { tab = (t + 5) % 5; g = Grid(); a = b = o = 0; last.clear(); build(); layout(); opts(); sfx("ui_move"); }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { setTab(tab + (in.r1 ? 1 : 4)); return; }
        if (tab != 4 && (in.left || in.right) && O.size() > 1) { o = (o + (in.right ? 1 : (int)O.size() - 1)) % (int)O.size(); sfx("ui_move"); return; }
        if (g.key(in)) { last.clear(); if (tab == 0) { o = 0; opts(); } }
        if (in.ok) act(); if (in.x) { if (tab == 4) buy(10); else if (tab) go(); else act(); } }
    void end(const craft::Res& r, bool up = false) { last = lockText(r.msg, r.ok); /* [telas] */ lastOk = r.ok && r.code == 0; toast(last); sfx(!r.ok ? "ui_back" : r.code ? "gate_locked" : up ? "levelup" : "item_use"); if (r.ok) { sysBonus(true); saveGame(); } int k = cur(); build(); layout(); for (size_t i = 0; i < L.size(); i++) if (L[i] == k) g.sel = (int)i; opts(); }
    void act() {
        if (tab == 4) { buy(1); return; } int id = cur(); if (!id) return;
        if (tab == 0) {
            auto* f = craft::forged(id); if (!f) { if (O.empty()) { say("Você precisa de Pedras de Refinamento para aprimorar.", false); return; } end(craft::fit(id, O[o].kind, O[o].lv, inventory)); return; }
            int s = o < (int)O.size() ? O[o].id : 0; auto* q = s ? craft::scroll(s) : nullptr; if (f->lv > 8 && !(q && (q->protect || q->setTo)) && !sure("ench" + S_(id) + "_" + S_(f->lv), "A Pedra de Fortificação pode ser destruída")) return;
            long gp = gpCoins; auto r = craft::enchant(id, s, inventory, gp); gpCoins = (int)gp; if (r.ok) gSys.st.counters["Enchant_Item"]++; end(r, r.code == 0); }
        else if (tab == 2) go();
        else if (!invCount(id)) say("Tire o equipamento antes", false); else { if (a == id) { a = b; b = 0; } else if (b == id) b = 0; else if (!a) a = id; else b = id; sfx("ui_move"); } }
    void go() {
        if (O.empty()) { say(tab == 3 ? "Você precisa do Pergaminho de Transformação Visual" : tab == 1 ? "Você precisa de um Pergaminho de Transformação" : "Você precisa de um Pergaminho de Remoção", false); return; }
        if (tab == 2) { int id = cur(); if (id && sure("ext" + S_(id), "Remover a pedra")) end(craft::extract(id, O[o].id, inventory)); return; }
        if (!a || !b) { say("Marque dois itens com " + K(B_OK), false); return; } if (!sure("two" + S_(tab), tab == 1 ? "Os dois itens serão destruídos" : "O item visual será consumido")) return;
        if (tab == 1) { int x = a, y = b; auto r = craft::transmute(x, y, O[o].id, inventory); if (r.ok) a = b = 0; end(r, true); } else { auto r = craft::compose(a, b, inventory); if (r.ok) { gReloadChar = true; a = b = 0; } end(r); } }
    void buy(int n) { if (V.empty()) return; auto& v = V[g.sel]; int& w = v.vp ? cashCoins : gpCoins; int k = 0; while (k < n && w >= v.price) { w -= (int)v.price; inventory.push_back(v.id); k++; } if (k) { say("Comprado: " + itemName(v.id) + (k > 1 ? " x" + S_(k) : ""), true); saveGame(); } else say(v.vp ? "VP insuficiente" : "GP insuficiente", false); }
    void hover(int i) override { if (i >= 0 && i < g.n && i != g.sel) { g.sel = i; last.clear(); if (tab == 0) { o = 0; opts(); } } }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 5) setTab(i - ID_TAB); else if (i == ID_BTN) { if (tab && tab != 4) go(); else act(); } else if (i == ID_BTN + 1 && O.size() > 1) { o = (o + 1) % (int)O.size(); } else if (i >= 0 && i < g.n) act(); }
    void tick(float dt) override { layout(); g.ease(dt); }
    void optBox(float y, const char* t) {
        panel(286, y, 346, 54, INSET); text(t, 296, y + 6, 12, SOFT); if (O.empty()) { text("Você não tem: veja a aba Pergaminhos", 296, y + 28, 12, RED); return; } auto& q = O[o];
        panel(480, y + 6, 42, 42, SLOT); if (q.id) icon(q.kind == 2 ? stoneIcon(2) : q.id, 483, y + 9, 36); text(!q.id ? "Nenhum" : (q.lv ? "+" + S_(q.lv) + " " : "") + itemName(q.id), 296, y + 26, 13, WHITE, 0, 180); if (q.id) text("x" + S_(q.n), 530, y + 22, 13, GREEN);
        if (O.size() > 1) text("< " + S_(o + 1) + "/" + S_(O.size()) + " >", 624, y + 22, 12, GOLD, 2); hot(286, y, 346, 54, ID_BTN + 1); }
    void slotBox(int id, float x, const char* t) { panel(x, 92, 150, 118, INSET); text(t, x + 75, 98, 12, SOFT, 1); panel(x + 45, 116, 60, 60, SLOT); if (id) { icon(id, x + 50, 121, 50); text(upName(id), x + 75, 186, 12, WHITE, 1, 144); } }
    void draw() override {
        static const char* T[] = {"Refinamento", "Transmutar", "Extrair", "Visual", "Pergaminhos"}; window("Oficina"); tabs({T[0], T[1], T[2], T[3], T[4]}, tab, 8, 38, 624); layout(); panel(8, 68, 274, 380, INSET);
        std::set<int> w; for (int e : equipped) if (e) w.insert(e);
        g.draw([&](int i, float x, float y, bool on) {
            int id = tab == 4 ? V[i].id : L[i]; bool mk = tab && id && (id == a || id == b); panel(x, y + 1, 254, 36, on ? ROWON : ROW); if (mk) text(id == a ? "1" : "2", x + 246, y + 11, 16, GREEN, 1); panel(x + 2, y + 3, 32, 32, SLOT); icon(id == craft::STONE_EPIC ? stoneIcon(2) : id, x + 4, y + 5, 28); text(tab == 4 ? itemName(id) : upName(id), x + 40, y + 6, 12, craft::forged(id) && tab != 4 ? CYAN : WHITE, 0, 210);
            if (tab == 4) { micon(V[i].vp ? 1 : 0, x + 40, y + 21, 12); text(dots(V[i].price), x + 56, y + 21, 12, (V[i].vp ? cashCoins : gpCoins) >= V[i].price ? GOLD : RED); text("Tem " + S_(invCount(id)), x + 248, y + 21, 11, SOFT, 2); } else text((w.count(id) ? std::string("Equipado") : std::string("Na bolsa")) + "   Nv. " + S_(craft::host.level(id)), x + 40, y + 22, 11, w.count(id) ? GOLD : DIM);
            if (on) frame(x, y + 1, 254, 36, GOLD); });
        if (!g.n) para(tab == 1 || tab == 2 ? "Nenhum equipamento fortificado." : "Nenhum equipamento.", 50, 220, 180, 14, DIM); int id = cur();
        if (tab == 0 && id) {
            auto* f = craft::forged(id); int p = craft::pieceOf(craft::host.slot(id)), lv = f ? f->lv : 0; panel(286, 68, 346, 126, INSET); panel(296, 78, 72, 72, SLOT); icon(id, 302, 84, 60); text(upName(id), 380, 80, 15, WHITE, 0, 244);
            text(f ? (f->kind == 2 ? "Pedra de Refinamento Épica" : "Pedra de Fortificação") : "Sem Pedra de Fortificação", 380, 102, 12, f ? CYAN : DIM); text("Nível de Aprimoramento: +" + S_(lv), 380, 120, 12, SOFT); int kd = f ? f->kind : O.empty() ? 0 : O[o].kind;
            int v0 = bonusVal(craft::bonusOf(p, kd, lv)), v1 = bonusVal(craft::bonusOf(p, kd, lv + 1)); text(pieceStat(p), 300, 164, 14, WHITE); text("+" + S_(v0), 430, 164, 15, WHITE, 2); text(">", 456, 164, 15, GOLD, 1); text("+" + S_(v1), 520, 164, 15, GREEN, 2); text("no +" + S_(lv + 1), 532, 166, 12, DIM);
            optBox(200, f ? "Pergaminho" : "Pedra de Fortificação");
            if (f && lv < craft::MAXLV) { auto* s = o < (int)O.size() && O[o].id ? craft::scroll(O[o].id) : nullptr; int fl = craft::failOf(lv); panel(286, 260, 346, 78, INSET); long c = craft::cost(id, lv); text("Custo de GP", 296, 268, 13, SOFT); text(dots(c), 624, 268, 14, gpCoins >= c ? WHITE : RED, 2); text("GP Possuído", 296, 288, 13, SOFT); text(dots(gpCoins), 624, 288, 14, WHITE, 2);
                text("Chance " + S_(craft::chance(lv, s)) + "%", 296, 314, 14, GOLD); text(s && s->protect ? "Protegido" : s && s->setTo ? "Garantido" : fl == craft::FAIL_NONE ? "" : fl == craft::FAIL_DOWN ? "Falha: perde 1 nível" : fl == craft::FAIL_RESET ? "Falha: volta para +0" : "Falha: destrói a pedra", 624, 315, 12, s && (s->protect || s->setTo) ? GREEN : RED, 2); }
            button(f ? "Fortificar" : "Equipar pedra", 399, 402, 120, 30, GOLDB, ID_BTN, f ? lv < craft::MAXLV && gpCoins >= craft::cost(id, lv) : !O.empty()); }
        else if (tab == 1 || tab == 3) { slotBox(a, 296, tab == 1 ? "Item 1" : "Aparência"); slotBox(b, 472, tab == 1 ? "Item 2" : "Atributos"); text("+", 459, 140, 20, GOLD, 1); optBox(220, "Pergaminho"); para(tab == 1 ? "Dois itens fortificados viram uma Pedra de Fortificação, com nível maior ou menor. Os itens são consumidos." : "Junta a aparência do primeiro com os atributos do segundo. O primeiro é consumido.", 296, 286, 326, 13, SOFT, 4); button(tab == 1 ? "Transmutar" : "Combinar", 399, 402, 120, 30, GOLDB, ID_BTN, a && b && !O.empty()); }
        else if (tab == 2 && id) { auto* f = craft::forged(id); panel(286, 68, 346, 126, INSET); panel(296, 86, 72, 72, SLOT); icon(id, 302, 92, 60); text(upName(id), 380, 92, 15, WHITE, 0, 244); if (f) text("Pedra +" + S_(f->lv) + (f->kind == 2 ? " Épica" : ""), 380, 116, 13, CYAN); optBox(200, "Pergaminho"); if (!O.empty()) para(O[o].id == 627320 ? "Em caso de falha a pedra é destruída." : "Mesmo em caso de falha a pedra não será destruída.", 296, 268, 326, 13, O[o].id == 627320 ? RED : GREEN, 2); button("Extrair", 399, 402, 120, 30, GOLDB, ID_BTN, !O.empty()); }
        else if (tab == 4 && g.n) { auto& v = V[g.sel]; panel(286, 68, 346, 126, INSET); panel(296, 86, 72, 72, SLOT); icon(v.id == craft::STONE_EPIC ? stoneIcon(2) : v.id, 302, 92, 60); para(itemName(v.id), 380, 90, 244, 15, WHITE, 2); micon(v.vp ? 1 : 0, 380, 134, 14); text(dots(v.price), 400, 133, 15, GOLD); text("GP Possuído", 296, 212, 13, SOFT); text(dots(gpCoins), 624, 212, 14, WHITE, 2); text("VP", 296, 232, 13, SOFT); text(dots(cashCoins), 624, 232, 14, WHITE, 2); button("Comprar", 399, 402, 120, 30, GOLDB, ID_BTN, (v.vp ? cashCoins : gpCoins) >= v.price); }
        if (!last.empty()) para(last, 296, 350, 326, 14, lastOk ? GREEN : RED, 3);
        hints(tab == 4 ? K(B_OK) + ": comprar   " + K(B_X) + ": comprar 10   L1/R1: aba   " + K(B_BACK) + ": voltar" : K(B_OK) + (tab == 0 ? ": fortificar" : tab == 2 ? ": extrair" : ": marcar   " + K(B_X) + (tab == 1 ? ": transmutar" : ": combinar")) + "   Esq./Dir.: trocar material   L1/R1: aba   " + K(B_BACK) + ": voltar", 320, 456, 610); }
};

struct Warehouse : Screen {
    int chest = 0; bool bag = false; Grid c, g; std::vector<std::pair<int, int>> L;
    void build() { std::map<int, int> m; for (int i : inventory) if (mineItem(i)) m[i]++; L.assign(m.begin(), m.end()); layout(); } void enter(const std::string&) override { chest = std::min(chest, (int)craft::st.wh.size() - 1); bag = craft::st.wh[chest].v.empty(); build(); }
    void layout() { c.set(30, 5, 14, 98, 290, 318, 53); g.set((int)L.size(), 5, 328, 98, 290, 318, 53); }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { chest = (chest + (in.r1 ? 1 : 4)) % 5; c.sel = 0; sfx("ui_move"); return; }
        if (!bag && in.right && c.sel % 5 == 4) { bag = true; sfx("ui_move"); return; } if (bag && in.left && g.sel % 5 == 0) { bag = false; sfx("ui_move"); return; } (bag ? g : c).key(in);
        if (in.ok) move(1); if (in.x) move(99999); if (in.alt) expand(); }
    void move(int n) { craft::Res r{false, "Baú fechado"}; if (chest < (int)craft::st.wh.size()) { if (bag) { if (!g.n) return; r = craft::whPut(chest, L[g.sel].first, n, inventory); } else r = craft::whGet(chest, c.sel, n, inventory); } say(r.msg, r.ok); if (r.ok) saveGame(); build(); }
    void expand() { bool open = chest >= (int)craft::st.wh.size(); auto r = open ? craft::whOpen(inventory) : craft::whSlots(chest, inventory); if (r.ok && open) chest = (int)craft::st.wh.size() - 1; say(r.msg, r.ok); if (r.ok) saveGame(); build(); }
    void hover(int i) override { if (i >= 700000) { bag = true; g.sel = std::min(g.n - 1, i - 700000); } else if (i >= 0 && i < 30) { bag = false; c.sel = i; } } void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 5) chest = i - ID_TAB; else if (i == ID_BTN) expand(); else if (i >= 700000 || (i >= 0 && i < 30)) move(1); }
    void tick(float dt) override { layout(); c.ease(dt); g.ease(dt); }
    void draw() override {
        layout(); window("Armazém de Ernas"); bool op = chest < (int)craft::st.wh.size(); static const std::vector<std::pair<int, int>> none; auto& v = op ? craft::st.wh[chest].v : none; int sl = op ? craft::st.wh[chest].slots : 0;
        tabs({"Baú 1", "Baú 2", "Baú 3", "Baú 4", "Baú 5"}, chest, 8, 38, 308); panel(8, 68, 308, 380, INSET); text(op ? "Capacidade do Armazém: " + S_(v.size()) + " / " + S_(sl) : "Baú fechado", 18, 76, 13, op ? WHITE : RED); button(op ? "+10 Espaços" : "Abrir baú", 214, 72, 94, 22, INDIGO, ID_BTN);
        c.draw([&](int i, float x, float y, bool on) { panel(x + 2, y + 2, 52, 49, i < sl ? CELL : SLOT); if (i < (int)v.size()) { icon(v[i].first, x + 9, y + 6, 38); if (v[i].second > 1) text(S_(v[i].second), x + 51, y + 37, 11, WHITE, 2); } else if (i >= sl) box(x + 3, y + 3, 50, 47, hx(0x05070e), 0.6f); if (on && !bag) frame(x + 1, y + 1, 54, 51, GOLD); });
        panel(322, 38, 310, 26, HEAD); text("Inventário", 477, 44, 14, WHITE, 1); panel(322, 68, 310, 380, INSET); text(S_(std::count_if(inventory.begin(), inventory.end(), mineItem)) + " itens", 332, 76, 13, SOFT);
        size_t h0 = hots.size(); g.draw([&](int i, float x, float y, bool on) { panel(x + 2, y + 2, 52, 49, CELL); icon(L[i].first, x + 9, y + 6, 38); if (L[i].second > 1) text(S_(L[i].second), x + 51, y + 37, 11, WHITE, 2); if (on && bag) frame(x + 1, y + 1, 54, 51, GOLD); }); for (size_t i = h0; i < hots.size(); i++) hots[i].id += 700000;
        int id = bag ? (g.n ? L[g.sel].first : 0) : c.sel < (int)v.size() ? v[c.sel].first : 0; if (id) text(upName(id), bag ? 477 : 162, 426, 13, CYAN, 1, 290);
        hints(K(B_OK) + (bag ? ": guardar   " : ": retirar   ") + K(B_X) + ": pilha toda   L3: " + (op ? "+10 espaços" : "abrir baú") + "   L1/R1: baú   " + K(B_BACK) + ": voltar", 320, 456, 610); }
};

struct RuneUp : Screen {
    int n = 1, m = 1; std::string last; gcsys::Rune* r() { return gSys.runeOf(gRuneUid); }
    void enter(const std::string&) override { last.clear(); int k = 0; for (int p : {1637930, 1637940, 1637950}) while (int q = craft::unpack(p, inventory)) k += q; if (k) { say("Pedras Sombrias +" + S_(k), true); saveGame(); } n = 1; fix(); }
    int maxN() { auto* q = r(); return q ? (int)std::min((long)std::min(gSys.runeStonesToMax(*q), craft::st.dark), (long)gpCoins / 600) : 0; } void fix() { n = std::max(0, std::min(n, maxN())); }
    void add(int d) { int o = n; n += d; fix(); if (n != o) sfx("ui_move"); }
    void key(MenuIn& in) override { if (!r()) { res = "runas"; return; } if (in.right) add(1); if (in.left) add(-1); if (in.up) add(10); if (in.down) add(-10); if (in.r1) add(100); if (in.l1) add(-100); if (in.r2) add(1000); if (in.l2) add(-1000); if (in.ok) go(); if (in.x) brk(); }
    void go() { fix(); auto q = sys([&] { return gSys.runeEnchant(gRuneUid, n, craft::st.dark, &m); }, "levelup"); last = q.msg; if (q.ok) { gSys.st.counters["Enchant_Item"]++; sysBonus(true); } fix(); if (!n) { n = 1; fix(); } }
    void brk() { auto* q = r(); if (!q || !sure("rb" + S_(gRuneUid), "Desmontar por " + S_(gSys.runeBreakYield(*q)) + " Pedras Sombrias")) return; if (sys([&] { return gSys.runeBreak(gRuneUid, craft::st.dark); }).ok) res = "runas"; }
    void click(int i) override { static const int D[] = {-1000, -100, -10, -1, 1, 10, 100, 1000}; if (i == ID_BTN) go(); else if (i == ID_BTN + 1) brk(); else if (i >= ID_SUB && i < ID_SUB + 8) add(D[i - ID_SUB]); }
    void draw() override {
        window("Aprimoramento de Runa", 100, 40, 440, 400); auto* q = r(); if (!q) return; static const char* gn[] = {"Comum", "Raro", "Épico", "Lendário"}; static const int gc[] = {0xc3cae0, 0x5fd3f2, 0xffd75e, 0xd98cff}; int gr = std::max(0, std::min(3, q->grade));
        panel(110, 74, 420, 150, INSET); Runes::cell(*q, 122, 86, 64); text("Runa T" + S_(q->tier + 1) + " +" + S_(q->enchant), 200, 86, 16, WHITE); text(gn[gr], 520, 88, 13, hx(gc[gr]), 2); text(Runes::val(*q, -1, true), 200, 108, 13, CYAN, 0, 320); for (size_t i = 0; i < q->sec.size(); i++) text(Runes::val(*q, (int)i, true) + (q->sec[i].second ? "  (+" + S_(q->sec[i].second) + ")" : ""), 200, 126 + 16.f * i, 12, WHITE, 0, 320);
        auto& E = gSys.runeExp[q->tier]; long long mx = gSys.runeExpMax(*q), e2 = std::min(mx, q->exp + n * 100LL); int l2 = std::max(q->enchant, gSys.runeLevelAt(*q, e2)); long long lo = q->enchant ? E[q->enchant - 1] : 0, hi = q->enchant < 10 ? E[q->enchant] : mx; float f = q->enchant >= 10 ? 1 : (float)(q->exp - lo) / std::max(1LL, hi - lo), f2 = l2 > q->enchant ? 1 : (float)(e2 - lo) / std::max(1LL, hi - lo);
        text("Nv." + S_(q->enchant) + (l2 > q->enchant ? " > Nv." + S_(l2) : ""), 122, 186, 13, l2 > q->enchant ? GREEN : WHITE); char b[40]; snprintf(b, sizeof b, "%.1f%%", f * 100); text(q->enchant >= 10 ? "Máx." : b, 520, 186, 13, SOFT, 2); box(122, 204, 398, 12, hx(0x141a2e)); box(123, 205, 396 * fminf(1, f2), 10, GREEN, 0.5f); box(123, 205, 396 * fminf(1, f), 10, hx(0x5fd3f2));
        panel(110, 230, 420, 126, INSET); panel(120, 240, 50, 50, SLOT); icon(craft::DARK, 125, 245, 40); text("Qtd. de Pedra Sombria", 180, 242, 13, SOFT); text(S_(n), 320, 262, 20, WHITE, 1); text("Pedra Sombrias em Posse", 180, 290, 12, DIM); text(dots(craft::st.dark), 520, 290, 13, WHITE, 2);
        static const char* bn[] = {"-1000", "-100", "-10", "-1", "+1", "+10", "+100", "+1000"}; for (int i = 0; i < 8; i++) button(bn[i], 120 + 50.f * i, 312, 48, 22, i < 4 ? GREY : INDIGO, ID_SUB + i); text("Custo de GP", 122, 339, 12, SOFT); text(dots(n * 600L), 520, 339, 13, gpCoins >= n * 600L ? GOLD : RED, 2);
        if (!last.empty()) text(last, 320, 364, 14, GREEN, 1); button("Aprimorar", 196, 384, 116, 28, GOLDB, ID_BTN, n > 0 && q->enchant < 10); button("Desmontar", 328, 384, 116, 28, INDIGO, ID_BTN + 1, !q->equipped);
        hints("Esq./Dir.: 1   Cima/Baixo: 10   L1/R1: 100   L2/R2: 1000   " + K(B_OK) + ": aprimorar   " + K(B_X) + ": desmontar", 320, 419, 430); }
};

struct PetDress : Screen {   // fantasia de mascote: precisa ter o mascote e o cartao
    Grid g; std::vector<int> L; void build() { L.clear(); for (auto& c : craft::costumes) L.push_back(c.item); std::stable_sort(L.begin(), L.end(), [](int a, int b) { return has(a) > has(b); }); }
    static int petItem(int pet) { for (auto& q : petByItem) if (q.second == craft::petKey(pet)) return q.first; return 0; } static int has(int it) { auto* c = craft::costume(it); return (invCount(petItem(c->pet)) > 0) * 2 + (invCount(it) > 0 || on(it)); } static bool on(int it) { auto* c = craft::costume(it); auto* w = craft::worn(c->pet); return w && w->item == it; }
    void enter(const std::string&) override { build(); } void layout() { g.set((int)L.size(), 1, 14, 46, 300, 396, 44); } void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) act(); if (in.x) buy(); }
    void act() { if (!g.n) return; int it = L[g.sel]; auto* c = craft::costume(it); int k = craft::petKey(c->pet); if (on(it)) { craft::st.petCos.erase(k); inventory.push_back(it); say("Fantasia retirada", true); saveGame(); return; }
        if (!invCount(petItem(c->pet))) { say("Você precisa ter o mascote para equipar sua customização em particular.", false); return; } if (!craft::take(inventory, it)) { say("Você não tem um cartão de customização de mascote.", false); return; }
        auto o = craft::st.petCos.find(k); if (o != craft::st.petCos.end()) inventory.push_back(o->second); craft::st.petCos[k] = it; say("Fantasia colocada", true); saveGame(); }
    void buy() { if (!g.n) return; int it = L[g.sel]; if (invCount(it) || on(it)) { say("Você já tem este cartão", false); return; } if (cashCoins < 500) { say("VP insuficiente", false); return; } if (!sure("pc" + S_(it), "Comprar por 500 VP")) return; cashCoins -= 500; inventory.push_back(it); say("Comprado: " + itemName(it), true); saveGame(); }   // [EST] preco
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i == ID_BTN) act(); else if (i == ID_BTN + 1) buy(); else if (i >= 0 && i < g.n) act(); } void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Customização de Mascote"); panel(8, 38, 322, 410, INSET); g.draw([&](int i, float x, float y, bool s) { int it = L[i]; panel(x, y + 1, 298, 42, s ? ROWON : ROW); panel(x + 3, y + 4, 36, 36, SLOT); icon(it, x + 5, y + 6, 32, has(it) == 3 ? 1 : 0.6f); text(itemName(it), x + 46, y + 8, 12, WHITE, 0, 246); auto* c = craft::costume(it); text(itemName(petItem(c->pet)), x + 46, y + 25, 11, has(it) & 2 ? SOFT : RED, 0, 160); text(on(it) ? "Em uso" : invCount(it) ? "Na bolsa" : "500 VP", x + 292, y + 25, 11, on(it) ? GOLD : invCount(it) ? GREEN : DIM, 2); if (s) frame(x, y + 1, 298, 42, GOLD); });
        panel(336, 38, 296, 410, INSET); if (!g.n) return; int it = L[g.sel]; auto* c = craft::costume(it); panel(346, 48, 276, 290, DOLL); if (gDrawPet) { gDrawPet(-it, 346, 48, 276, 280, t); beginFlat(); } text(itemName(it), 484, 350, 13, CYAN, 1, 280);
        auto p = skillfx::pets.find(craft::petKey(c->pet)); float fd = p == skillfx::pets.end() ? 6000 : p->second.food; text("Satisfação", 352, 372, 12, SOFT); bar(430, 370, 190, 16, fd / 6000, fd > 3000 ? hx(0x6fd06a) : fd > 0 ? hx(0xf0b040) : hx(0xd04040), S_((long)fd) + " / 6000");
        button(on(it) ? "Retirar" : "Vestir", 366, 402, 110, 28, GOLDB, ID_BTN, on(it) || has(it) == 3); button("Comprar", 492, 402, 110, 28, INDIGO, ID_BTN + 1, !invCount(it) && !on(it)); hints(K(B_OK) + ": vestir / retirar   " + K(B_X) + ": comprar   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};
static Screen* craftScreen(const std::string& n) { static Workshop w; static Warehouse h; static RuneUp r; static PetDress p; return n == "oficina" ? (Screen*)&w : n == "armazem" ? (Screen*)&h : n == "runa_aprimorar" ? (Screen*)&r : n == "pet_fantasia" ? (Screen*)&p : nullptr; }
