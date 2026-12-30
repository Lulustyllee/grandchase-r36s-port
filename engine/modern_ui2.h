// modern_ui2.h - segunda leva das telas novas; incluido DENTRO de namespace nui (modern_ui.h). Mesmas regras: 640x480, y para baixo.
// Regras e dados: gcsys::Systems (gSys) e sysui::Ui (SU). Nada aqui inventa valor: os [EST] continuam em systems.h.
template <class F> static gcsys::Result sys(F f, const char* snd = nullptr) {   // chama uma regra com GP/VP espelhados, avisa e salva
    SU.pull(); gcsys::Result r = f(); SU.push(); if (r.ok) gSys.noteCards(inventory);
    toast(pretty(lockText(r.msg, r.ok))); /* [menus] [telas] */ sfx(r.ok ? (snd ? snd : "item_take") : "ui_err", "ui_back"); if (r.ok) saveGame(); return r; }
static bool sure(const std::string& key, const std::string& msg) {   // acao que gasta/perde algo: pede o mesmo botao duas vezes
    static std::string k; static Uint32 until = 0; if (k == key && SDL_GetTicks() < until) { k.clear(); return true; }
    k = key; until = SDL_GetTicks() + 4000; toast(msg + ": aperte de novo para confirmar"); sfx("ui_move"); return false; }
static bool isGear(int id) { return SU.isGear(id); }
static const Col INK = hx(0x26324a), INK2 = hx(0x56627e);

static void bottomBar() {   // barra do rodape do jogo: retrato, nivel, EXP e moedas
    box(0, 458, 640, 22, hx(0x18202f)); box(0, 458, 640, 1, hx(0x44567a)); face(uiVar["char"], 4, 459, 20); int c = uiVar["char"];
    text("Nv." + S_(plLevel), 30, 463, 12, WHITE); text(CHAR_NAME[c], 74, 463, 12, charCol(c), 0, 60); float ef = fminf(1.f, plExp / expNeed(plLevel)); char p[16]; snprintf(p, sizeof p, "%.1f%%", ef * 100); text("EXP", 140, 463, 11, SOFT); bar(166, 462, 130, 14, ef, hx(0x4aa3e8), p);
    text("GP", 330, 463, 12, hx(0x6fb6ff)); text(dots(gpCoins), 352, 463, 12, WHITE); text("VP", 440, 463, 12, GOLD); text(dots(cashCoins), 462, 463, 12, WHITE); text("Pontos", 530, 463, 12, hx(0x9fe08a)); text(dots((long)gSys.st.points), 576, 463, 12, WHITE); }
static void topBar(const std::string& t) { box(0, 0, 640, 480, hx(0xc9d2e4)); box(0, 0, 640, 26, hx(0x2b3a56)); box(0, 0, 640, 12, hx(0x36486a)); box(0, 26, 640, 2, hx(0x16202f)); if (!t.empty()) text(t, 12, 4, 17, WHITE); button("Sair", 574, 3, 60, 20, BLUE, ID_X); }
static void status(float x, float y, float w) {
    panel(x, y, w, 90, STAT); panel(x, y, w, 20, NAVY); text("Status", x + 8, y + 4, 12, WHITE); float at = equipStat(&ItemDef::atk), df = equipStat(&ItemDef::def), hp = equipStat(&ItemDef::hp);
    const char* n[] = {"Ataque Total", "Ataque", "Defesa", "HP"}; float v[] = {at + 1.5f * df + hp, at, df, hp}; for (int i = 0; i < 4; i++) { text(n[i], x + 8, y + 24 + 16 * i, 12, i ? WHITE : GOLD); text(dots((long)v[i]), x + w - 8, y + 24 + 16 * i, 12, i ? WHITE : GOLD, 2); } }
static const char* SLOTN[12] = {"Elmo", "Armadura", "Calça", "Luvas", "Botas", "Manto", "Arma", "Acessório", "Acessório", "Acessório", "Acessório", "Acessório"};
static const char* SLOTK[N_EQ] = {"elmo", "armadura", "calca", "luva", "bota", "manto", "arma", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio", "acessorio"};
static std::string slotLabel(const std::string& s) { for (int i = 0; i < 8; i++) if (s == SLOTK[i]) return SLOTN[i]; return s == "pet" ? "Mascote" : s == "coordi" ? "Roupa Visual" : s == "caixa" ? "Pacote para abrir" : s == "pergaminho" ? "Pergaminho" : s == "consumivel" ? "Item de uso" : "Material"; }
static std::vector<TipLine> itemLines(int id, bool cmp) {   // atributos + diferenca para o equipado no mesmo lugar
    std::vector<TipLine> L; auto it = itemDb.find(id); if (it == itemDb.end()) return L; auto& d = it->second; int e = 0; if (cmp && d.slot != "acessorio") for (int i = 0; i < 12; i++) if (d.slot == SLOTK[i]) { e = equipped[i]; break; }
    auto add = [&](const char* n, float v, float o) { if (!v && !o) return; char b[96]; float k = v - o; snprintf(b, sizeof b, !cmp || k == 0 ? "%s %.0f" : k > 0 ? "%s %.0f  (+%.0f)" : "%s %.0f  (%.0f)", n, v, k); L.push_back({b, !cmp || k == 0 ? WHITE : k > 0 ? GREEN : RED, 12}); };
    if (auto bx = boxDb.find(id); bx != boxDb.end()) { if (bx->second.pick) L.push_back({"Abra para receber 1 item do personagem", GOLD, 12}); else { L.push_back({"Abra para receber:", GOLD, 12}); for (int q : bx->second.ids) if (itemDb.count(q)) L.push_back({slotLabel(itemDb[q].slot), WHITE, 12}); } } if (neck::items.count(id)) L.push_back({neck::note(id), CYAN, 12}); if (auto q = scr::all.find(id); q != scr::all.end()) { L.push_back({scr::note(q->second), CYAN, 12}); std::string w = scr::why(q->second); if (!w.empty()) L.push_back({w, RED, 12}); }   // [pergaminhos]
    ItemDef z; const ItemDef& o = e && itemDb.count(e) ? itemDb[e] : z; add("Ataque", d.atk, o.atk); add("Defesa", d.def, o.def); add("HP", d.hp, o.hp);
    auto a = gSys.st.itemAttrs.find(id); if (a != gSys.st.itemAttrs.end() && !a->second.empty()) L.push_back({effText(a->second, true), CYAN, 12}); else if (d.nsel) L.push_back({"Escolha " + S_(d.nsel) + " propriedades ao equipar", GOLD, 12});
    auto so = gSys.st.sockets.find(id); if (so != gSys.st.sockets.end()) for (int c : so->second) if (c) L.push_back({pretty(gSys.cards[c].name) + ": " + effText(gSys.cards[c].effects), LILAC, 12});
    auto c = gSys.cards.find(id); if (c != gSys.cards.end()) L.push_back({effText(c->second.effects), CYAN, 12});
    auto p = potionDb.find(id); if (p != potionDb.end()) { char b[96]; auto pv = [&](const char* n, float v) { if (v > 0) { snprintf(b, sizeof b, p->second.pct ? "Recupera %.0f%% de %s" : "Recupera %.0f de %s", p->second.pct ? v * 100 : v, n); L.push_back({b, GREEN, 12}); } }; pv("HP", p->second.hp); if (p->second.pct) pv("MP", p->second.mp); else if (p->second.mp > 0) { snprintf(b, sizeof b, p->second.mp == 1 ? "Recupera 1 barra de MP" : "Recupera %.2g barra de MP", p->second.mp); for (char* c = b; *c; c++) if (*c == '.') *c = ','; L.push_back({b, GREEN, 12}); } }
    itemNote(id, L); setTip(id, L);   // [itens]
    return L; }
static void itemTip(int id, float ax, float ay, float aw, bool cmp, const std::string& extra = "", Col ec = GOLD) {
    auto it = itemDb.find(id); if (it == itemDb.end()) return; auto& d = it->second; auto L = itemLines(id, cmp); if (!extra.empty()) L.push_back({extra, ec, 12});
    std::string k = slotLabel(d.slot) + "\n" + (d.ch >= 0 && d.ch < 20 ? CHAR_NAME[d.ch] : "Todos os personagens") + "\nNv. " + S_((long)d.lv); tipIcon = id; tip(ax, ay, aw, itemName(id), WHITE, Tex(), k, L);
    if (cmp && d.slot != "acessorio") for (int i = 0; i < 12; i++) if (d.slot == SLOTK[i]) { int e = equipped[i]; if (!e || e == id || !itemDb.count(e)) break;   // [menus] caixa dupla: item focado + equipado
        auto& q = itemDb[e]; float x1 = tipX, y1 = tipY, h1 = tipH, x2 = x1 + 107 < ax ? x1 - 218 : ax - 220; if (x2 < 4 && x1 > ax && x1 + 218 + 214 <= 636) x2 = x1 + 218; tipFy = y1; if (x2 < 4) { x2 = x1; tipFy = y1 + h1 + 4; }
        std::string kq = slotLabel(q.slot) + "\n" + (q.ch >= 0 && q.ch < 20 ? CHAR_NAME[q.ch] : "Todos os personagens") + "\nNv. " + S_((long)q.lv); auto L2 = itemLines(e, false); L2.push_back({"Equipado", GOLD, 12}); tipFx = x2; tipIcon = e; tip(ax, ay, aw, itemName(e), GOLD, Tex(), kq, L2); break; } }
static int gAttrItem = 0;   // item cujas propriedades estao sendo escolhidas
static bool still(int id) { if (!tipOn()) return false; /* [telas] */ static int k = 0; static Uint32 t0 = 0; if (k != id) { k = id; t0 = SDL_GetTicks(); } return SDL_GetTicks() - t0 > ufx::TIP_MS; }   // a caixa do item so abre com o foco parado, como o mouse parado no jogo
static void doll(float x, float y, float w, float h, float t) { if (gDrawChar) { gDrawChar(x * 1.6f, y * 1.6f, w * 1.6f, h * 1.6f, t); beginFlat(); } }

// ======================================================================== Propriedades (tabelas SELECTIVE: o jogador escolhe)
struct AttrPick : Screen {
    int sel = 0; std::vector<int> pk; const std::vector<gcsys::Effect>* L = nullptr; int need = 0; float cx = 170, cy = 92;
    void enter(const std::string&) override { sel = 0; pk.clear(); L = nullptr; auto it = itemDb.find(gAttrItem); if (it == itemDb.end()) return; need = it->second.nsel; auto a = gSys.attrs.find(it->second.attr); if (a == gSys.attrs.end()) return; L = &a->second.list; need = std::min(need, (int)L->size());
        auto o = gSys.st.itemAttrs.find(gAttrItem); if (o != gSys.st.itemAttrs.end()) for (auto& e : o->second) for (int i = 0; i < (int)L->size(); i++) if ((*L)[i].attr == e.attr) pk.push_back(i); }
    bool has(int i) { return std::find(pk.begin(), pk.end(), i) != pk.end(); }
    void tog(int i) { if (has(i)) pk.erase(std::find(pk.begin(), pk.end(), i)); else if ((int)pk.size() < need) pk.push_back(i); else { say("Desmarque uma propriedade antes", false); return; } sfx("ui_move"); }
    void done() { if ((int)pk.size() < need) { say("Escolha " + S_(need) + " propriedades", false); return; } std::vector<gcsys::Effect> v; for (int i : pk) v.push_back((*L)[i]); gSys.st.itemAttrs[gAttrItem] = v; gReloadChar = true; saveGame(); say("Propriedades aplicadas", true); res = "back"; }
    void key(MenuIn& in) override { if (!L) { res = "back"; return; } int n = (int)L->size(); if (in.up && sel > 1) { sel -= 2; sfx("ui_move"); } if (in.down && sel + 2 < n) { sel += 2; sfx("ui_move"); } if (in.left && sel % 2) { sel--; sfx("ui_move"); } if (in.right && sel % 2 == 0 && sel + 1 < n) { sel++; sfx("ui_move"); } if (in.ok) tog(sel); if (in.x) done(); }
    void hover(int i) override { if (i >= 0 && L && i < (int)L->size()) sel = i; } void click(int i) override { if (i == ID_BTN) done(); else if (i >= 0 && L && i < (int)L->size()) tog(i); }
    void draw() override { window("Escolher Propriedades", 90, 62, 460, 350); if (!L) return; panel(104, 98, 432, 58, INSET); itemCell(gAttrItem, 112, 104, 46, 46); text(itemName(gAttrItem), 168, 108, 16, WHITE); text("Escolha " + S_(need) + " de " + S_((int)L->size()) + " propriedades", 168, 130, 12, SOFT); text(S_((int)pk.size()) + "/" + S_(need), 526, 116, 18, (int)pk.size() == need ? GREEN : GOLD, 2);
        for (int i = 0; i < (int)L->size(); i++) { float x = 104 + 218 * (i % 2), y = 164 + 32 * (i / 2); bool on = has(i); panel(x, y, 214, 29, on ? TABON : CELL); text(effText({(*L)[i]}, true), x + 10, y + 8, 12, on ? WHITE : SOFT, 0, 170); if (on) spr("mission_04", 268, 47, 30, 30, x + 190, y + 6, 17, 17); if (i == sel) frame(x - 1, y - 1, 216, 31, GOLD); hot(x, y, 214, 29, i); }
        btn("Aplicar", 260, 366, 120, 24, K_GOLD, ID_BTN, (int)pk.size() == need, 14); hints(K(B_OK) + ": marcar   " + K(B_X) + ": aplicar   " + K(B_BACK) + ": voltar", 320, 394, 420); }
};

// ======================================================================== Inventario
struct Bag : Screen {
    int side = 0, es = 0; Grid g; std::vector<int> v; size_t ver = 0; Bag() { dim = false; }   // side 1 = foco no boneco
    std::map<int, int> cnt; void build() { v = invView(); ver = inventory.size(); cnt.clear(); for (int i : inventory) cnt[i]++; }
    void enter(const std::string&) override { side = 0; if (uiVar["inv_aba"] == 6) uiVar["inv_aba"] = 0; build(); }
    void layout() { if (ver != inventory.size()) build(); g.set((int)v.size(), 8, 314, 86, 300, 295, 42.2f); }
    int cur() { return side ? equipped[es] : g.n ? inventory[v[g.sel]] : 0; }
    static void slotPos(int i, float& x, float& y) { x = i < 6 ? 23 : i == 6 ? 247 : 255 + 25 * ((i - 7) / 5); y = i < 6 ? 97 + 34 * i : i == 6 ? 97 : 163 + 27 * ((i - 7) % 5); }
    void setTab(int k) { k = (k + 8) % 8; sfx("ui_move"); if (k == 6) { uiVar["inv_esq"] = 0; res = "runas"; return; } uiVar["inv_aba"] = k; uiVar["inv_esq"] = k == 4 ? 2 : 0; g.sel = 0; side = 0; build(); }
    static bool petTab() { return uiVar["inv_esq"] == 2; }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { setTab(uiVar["inv_aba"] + (in.r1 ? 1 : 7)); return; }
        if (side) {
            int o = es; if (in.up && es != 0 && es != 6) es = es == 12 ? 6 : es - 1; if (in.down && es != 5 && es != 11 && es != 16) es++; if (in.left && es > 5) es = es > 11 ? es - 5 : std::min(5, es - 6); if (in.right) { if (es < 6) es += 6; else if (es > 6 && es < 12) es += 5; else { side = 0; sfx("ui_move"); return; } } if (o != es) sfx("ui_move"); }
        else if (in.left && !petTab() && (g.n == 0 || g.sel % 8 == 0)) { side = 1; es = 6; sfx("ui_move"); }
        else g.key(in);
        if (in.ok) act(); if (in.x) sell(); if (in.alt) res = "socket"; if (in.lock) lock(); }
    void lock() { int id = cur(); if (!id) return; bool on = itemlock::toggle(id); int n = invCount(id) + (int)std::count(equipped, equipped + N_EQ, id); sfx("ui_ok"); toast(itemName(id) + (on ? ": trancado" : ": destrancado") + (n > 1 ? " (" + S_(n) + " unidades)" : "")); saveGame(); }   // [telas]
    // fortalecer colar com Gemas: 1 por tentativa; +1 a +5 sempre, depois 70/60/50/40% e sem perder nivel [EST]
    bool upNeck(int id) { auto n = neck::items.find(id); auto tz = itn::plus.find(id); if (n == neck::items.end() && tz == itn::plus.end()) return false; int pl = tz != itn::plus.end() ? tz->second : n->second.plus; /* [itens] tornozeleiras */ if (pl >= 9) { say("Este item já está em +9", false); return true; } auto g = std::find(inventory.begin(), inventory.end(), 8880); if (g == inventory.end()) { say("Precisa de 1 Gema (cai nas fases ou compre na Forja)", false); return true; }
        static const int CH[9] = {100, 100, 100, 100, 100, 70, 60, 50, 40}; if (!sure("neck" + S_(id), "Fortalecer para +" + S_(pl + 1) + " (" + S_(CH[pl]) + "%) com 1 Gema")) return true; if (itemlock::block(8880)) { say("", false); return true; } /* [telas] */ inventory.erase(g); if (rand() % 100 < CH[pl]) { if (invCount(id) + (int)std::count(equipped, equipped + N_EQ, id) <= 1) itemlock::moved(id, id + 10); else if (itemlock::on(id)) itemlock::ids.insert(id + 10);   /* [telas] */ if (side) equipped[es] = id + 10; else { auto i = std::find(inventory.begin(), inventory.end(), id); if (i != inventory.end()) *i = id + 10; } sfx("levelup"); say("Fortalecido para +" + S_(pl + 1), true); } else { sfx("ui_back"); say("Não deu certo; continua em +" + S_(pl), false); } saveGame(); build(); return true; }
    bool rclick() override { int id = cur(); if (upNeck(id)) return true; auto it = itemDb.find(id); if (it != itemDb.end() && it->second.nsel) { gAttrItem = id; res = "atributos"; return true; } return false; }
    void act() {
        if (side && equipped[es] && itemDb[equipped[es]].nsel && !gSys.st.itemAttrs.count(equipped[es])) { gAttrItem = equipped[es]; res = "atributos"; return; }   // [itens] vestido sem ter escolhido as propriedades
        if (side) { if (!equipped[es]) { res = ""; say("Espaço vazio: escolha um item na bolsa", false); return; } inventory.push_back(equipped[es]); equipped[es] = 0; gReloadChar = true; sfx("item_use"); saveGame(); build(); return; }
        if (!g.n) return; int ii = v[g.sel], id = inventory[ii]; auto it = itemDb.find(id); if (it == itemDb.end()) return; ItemDef& d = it->second; int c = uiVar["char"];
        if (petByItem.count(id)) { int p = petByItem[id]; activePet = activePet == p ? 0 : p; say(activePet ? "Mascote ativo" : "Mascote guardado", true); }
        else if (d.ch >= 0 && d.ch != c) { say(std::string("Item exclusivo: ") + CHAR_NAME[d.ch % 20], false); return; }
        else if (d.slot == "coordi") { int& w = coordiWorn[c]; w = w == id ? 0 : id; gReloadChar = true; sfx("item_use"); }
        else if (potionDb.count(id)) { say("Poções são usadas na fase com " + K(B_ITEM), false); return; }
        else if (scr::all.count(id)) { if (itemlock::block(id)) { say("", false); return; } std::string w = scr::use(id); if (!w.empty()) { say(w, false); return; } inventory.erase(inventory.begin() + ii); sfx("levelup"); }   // [pergaminhos]
        else if (boxDb.count(id) && itemlock::block(id)) { say("", false); return; }   // [telas]
        else if (boxDb.count(id)) { size_t n0 = inventory.size(); std::string r = epic::rnd.count(id) ? epic::open(id) : openBox(id, c); /* [telas] */ if (r.empty()) { say("Nada neste pacote serve para " + std::string(CHAR_NAME[c]), false); return; } (void)n0; inventory.erase(inventory.begin() + ii); sfx("item_take"); say(r, true); }
        else if (gSys.isRuneChest(id)) { res = "runas"; return; }
        else if (gSys.cards.count(id)) { res = "socket"; return; }
        else if (isGear(id)) { if (d.slot == "acessorio") for (int e : equipped) if (e == id) { say("Esse acessório já está equipado", false); return; } if (d.nsel && !gSys.st.itemAttrs.count(id)) { gAttrItem = id; res = "atributos"; return; } int s = -1; for (int i = 0; i < N_EQ; i++) if (d.slot == SLOTK[i]) { if (s < 0 || !equipped[i]) { s = i; if (!equipped[i]) break; } } if (neck::items.count(id)) for (int i = 0; i < N_EQ; i++) if (neck::items.count(equipped[i])) s = i; if (s < 0) return; int old = equipped[s]; equipped[s] = id; inventory.erase(inventory.begin() + ii); if (old) inventory.push_back(old); gReloadChar = true; sfx("item_use"); }
        else { say("Material: use em Criação, Runas ou no Baú da Sorte", false); return; }
        saveGame(); build(); }
    void sell() {
        if (side || !g.n) return; int ii = v[g.sel], id = inventory[ii]; if (!itemDb.count(id)) return; if (itemlock::on(id)) { say("Item trancado: aperte " + K(B_LOCK) + " para destrancar antes de vender", false); return; }   /* [telas] */ ItemDef& d = itemDb[id]; if (isCashItem(d)) { say("Itens de VP não podem ser vendidos", false); return; }
        long pr = (long)(d.price / 4); if (!sure("sell" + S_(id), "Vender " + pretty(d.name) + " por " + dots(pr) + " GP")) return; gpCoins += (int)pr; inventory.erase(inventory.begin() + ii); SU.notify("SellItem"); say("Vendido por " + dots(pr) + " GP", true); saveGame(); build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) { g.sel = i; side = 0; } else if (i >= 500000 && i < 500000 + N_EQ) { side = 1; es = i - 500000; } }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 8) setTab(i - ID_TAB); else if (i == ID_BTN) sell(); else if (i == ID_BTN + 1) res = "forja_desmontar"; else if (i == ID_BTN + 2) res = "socket"; else if (i == ID_BTN + 3) res = "loja"; else if (i == ID_BTN + 4) res = "coordi_colecao"; else if (i == ID_BTN + 5) lock(); /* [telas] */ else if (i == ID_BTN + 7) { if (g.n) act(); } else if (i >= ID_SUB && i < ID_SUB + 4) { int k = i - ID_SUB; if (k == 0) setTab(0); else if (k == 1) res = "coordi_colecao"; else setTab(k == 2 ? 4 : 6); } else act(); }
    void tick(float dt) override { layout(); g.ease(dt); }
    void petPanel() {   // aba Mascote: nome, nivel, EXP, saude, mascote em 3D e o golpe dela
        int p = activePet, it = 0; if (!side && g.n) { auto q = petByItem.find(inventory[v[g.sel]]); if (q != petByItem.end()) p = q->second; } for (auto& q : petByItem) if (q.second == p) it = q.first;
        img(art("pet_fundo"), 20, 69, 283, 190); box(20, 69, 283, 42, hx(0x3a2f66), 0.8f); cat(5, 0, 31, 79, 13, WHITE); text(it ? itemName(it) : "Nenhuma mascote ativa", 42, 73, 13, WHITE, 0, 180); if (it && p == activePet) text("Ativa", 297, 73, 12, GREEN, 2);
        box(20, 259, 283, 187, hx(0xd3dcea)); if (!it) { text("Escolha uma mascote na bolsa", 161, 170, 13, WHITE, 1); return; }
        int lv = skillfx::petLevel(p); auto sv = skillfx::pets.find(p); float food = sv == skillfx::pets.end() ? 6000.f : sv->second.food, ex = skillfx::petExpFrac(p); char b[48]; snprintf(b, sizeof b, "%.1f%%", ex * 100); text("Nv." + S_(lv), 26, 88, 11, WHITE); bar(78, 87, 168, 10, ex, hx(0x6fd040), b); text("Saúde", 26, 99, 11, WHITE); bar(78, 98, 168, 10, food / 6000, hx(0xa06ae0), S_((int)food) + " / 6000");
        if (gDrawPet) { gDrawPet(p, 66, 112, 150, 144, t); beginFlat(); } auto d = skillfx::petDefs.find(skillfx::petActiveKey(p)); bool ev = skillfx::petCanEvolve(p); snprintf(b, sizeof b, "x%.2f", skillfx::petDamageMul(p));
        for (int i = 0; i < 2; i++) { float y = 150 + 52.f * i; panel(234, y, 64, 46, SLOT); if (i) { icon(it, 251, y + 4, 28); text("Golpe", 266, y + 33, 11, SOFT, 1); } else text(ev ? "Evolui" : "Sem evolução", 266, y + 17, 10, ev ? GREEN : DIM, 1, 60); }
        panel(20, 262, 283, 19, HDR); text("Mascote", 28, 265, 12, WHITE); panel(20, 281, 283, 96, BODY); struct L { const char* n; std::string v; } l[] = {{"Dano da mascote", b}, {"Barra de golpe", p == activePet ? S_((int)(skillfx::petGauge * 100)) + "%" : "-"}, {"Forma", sv != skillfx::pets.end() && sv->second.form ? "Evoluída" : "Inicial"}, {"Evolução", d != skillfx::petDefs.end() && d->second.maxEvo ? "a partir do Nv." + S_(skillfx::xEvo) : "não tem"}};
        for (int i = 0; i < 4; i++) { text(l[i].n, 28, 287 + 22.f * i, 12, WHITE); text(l[i].v, 296, 287 + 22.f * i, 12, GOLD, 2); } btn(p == activePet ? "Guardar mascote" : "Ativar mascote", 96, 392, 132, 24, K_BLUE, ID_BTN + 7, true, 12); text("A mascote ganha EXP com os monstros vencidos.", 161, 424, 11, INK2, 1); }
    void draw() override {
        layout(); int c = uiVar["char"], ab = uiVar["inv_aba"]; gameTop("Inventário", K(B_OK) + (side ? ": desequipar   " : ": usar   ") + K(B_X) + ": vender   " + K(B_LOCK) + ": cadeado   L1/R1: aba   Esq.: equipados   L3: cartas   " + K(B_BACK) + ": voltar");
        static const int LC[4][2] = {{0, 0}, {7, 0}, {5, 0}, {2, 0}}, RC[8][2] = {{0, 0}, {0, 0}, {1, 0}, {1, 3}, {5, 0}, {3, 3}, {2, 0}, {7, 0}};
        silverTabs(4, petTab() ? 2 : 0, 20, 49, 37, 18, ID_SUB, [&](int i, float x, float y, Col k) { cat(LC[i][0], LC[i][1], x, y, 15, k); });
        silverTabs(8, ab, 311, 49, 32, 18, ID_TAB, [&](int i, float x, float y, Col k) { if (!i) text("Todos", x, y - 6, 12, k, 1); else cat(RC[i][0], RC[i][1], x, y, 15, k); }, 46);
        panel(16, 65, 291, 384, FRM); panel(310, 65, 317, 384, FRM); if (petTab()) petPanel(); else {
        panel(19, 68, 285, 21, HDR); spr("mission_04", 303 + 26 * 5, 26.3f * 2, 26, 26, 23, 71, 15, 15, hx(0xf09a62)); text(std::string(CHAR_NAME[c]) + "  -  " + jobName(c, uiVar["job"]), 42, 72, 12, WHITE, 0, 170); text("Nv." + S_(plLevel), 298, 72, 12, GOLD, 2);
        box(20, 90, 283, 213, hx(0xd5deea)); grad(20, 90, 283, 213, hx(0xccd6e6), hx(0xe4eaf3), 10); doll(48, 88, 200, 214, t);
        for (int i = 0; i < N_EQ; i++) { float x, y, z = i < 7 ? 31 : 24; slotPos(i, x, y); eqSlot(i, x, y, z, z, side && es == i); hot(x, y, z, z, 500000 + i); }
        ghost(11, 279, 97, 24, 31, 0.8f);
        statusBox(19, 306, 168, 84); int ti = gSys.st.equippedTitle; panel(190, 306, 114, 37, BODY); panel(192, 308, 32, 33, HDR); if (ti > 0) imgFit(art("title" + S_(ti)), 193, 309, 30, 31); panel(226, 308, 76, 16, HDR); text("Título", 231, 310, 11, WHITE); text(ti > 0 ? pretty(gSys.titles[ti].name) : "Nenhum", 228, 327, 11, WHITE, 0, 74);
        panel(190, 345, 114, 21, HDR); text("Mascote", 195, 350, 11, WHITE); int pi = 0; for (auto& q : petByItem) if (q.second == activePet) pi = q.first; text(activePet && pi ? itemName(pi) : "-", 300, 350, 11, SOFT, 2, 56); panel(190, 369, 114, 21, HDR); text("SP livre", 195, 374, 11, WHITE); text(S_(spFree()), 300, 374, 11, SOFT, 2);
        panel(19, 393, 285, 18, HDR); spr("mission_04", 303 + 26, 26.3f * 3, 26, 26, 23, 395, 14, 14, hx(0x7fd0f0)); text("Itens Rápidos", 42, 396, 12, WHITE); panel(19, 412, 285, 33, BODY); auto qs = quickSlots(); for (int i = 0; i < 5; i++) { float x = 24 + 27 * i; if (i < (int)qs.size()) { itemCell(qs[i], x, 416, 25, 25); textO(S_(itemCount(qs[i])), x + 24, 429, 11, WHITE, 2); } else ghost(17, x, 416, 25, 25); float X = 170 + 27 * i; if (!i && gEmote) { panel(X, 416, 25, 25, SLOT); emoteFrame(gEmote, X + 1, 417, 23, t); } else ghost(16, X, 416, 25, 25); }
        }
        static const char* tn[] = {"Todos", "Equipamentos", "Acessórios", "Itens de uso", "Mascotes", "Outros", "Runas", "Visual"}; panel(313, 68, 96, 15, HDR); text(tn[ab], 318, 70, 11, WHITE); spr("mission_04", 87, 87, 14, 14, 396, 69, 11, 12); panel(411, 68, 118, 15, PRC); if (int q = cur()) text(itemName(q), 415, 70, 11, SOFT, 0, 110); panel(532, 68, 92, 15, HDR); { std::string u = S_(std::count_if(inventory.begin(), inventory.end(), mineItem)) + " itens"; text(u, 578, 70, 11, hx(0xffb4b4), 1); }
        for (int r = 0; r < 7; r++) for (int k = 0; k < 8; k++) panel(315 + 37.5f * k, 87 + 42.2f * r, 35, 40, LCELL);
        g.draw([&](int i, float x, float y, bool on) { int id = inventory[v[i]]; auto it = itemDb.find(id); bool no = it != itemDb.end() && it->second.ch >= 0 && it->second.ch != c; itemCell(id, x + 1, roundf(y) + 1, 35, 40, no ? 0.45f : 1);
            if (int q = stackable(id) ? cnt[id] : 0) if (q > 1) textO(S_(q), x + 4, y + 28, 11); if ((petByItem.count(id) && petByItem[id] == activePet) || coordiWorn[c] == id) spr("mission_04", 268, 47, 30, 30, x + 21, y + 26, 14, 14); if (on && !side) frame(x, y, 37, 42, hx(0xfff06a), 2); });
        if (!g.n) text("Nada nesta aba", 464, 220, 14, INK2, 1);
        panel(313, 384, 311, 20, BODY); btn("Venda", 316, 386, 58, 16, K_GRAY, ID_BTN, true, 11); btn("Encaixe", 377, 386, 58, 16, K_GRAY, ID_BTN + 2, true, 11); btn("Desmanchar", 438, 386, 74, 16, K_GRAY, ID_BTN + 1, true, 11); btn("Personalizar Visual", 520, 386, 102, 16, K_PURPLE, ID_BTN + 4, true, 11);
        btn("Comprar mais itens na Loja", 376, 407, 176, 16, K_GOLD, ID_BTN + 3, true, 12); btn(cur() && itemlock::on(cur()) ? "Destrancar" : "Trancar", 556, 407, 66, 16, K_GRAY, ID_BTN + 5, cur() != 0, 11);   /* [telas] */ panel(313, 426, 311, 19, BODY); cat(1, 3, 325, 436, 14, hx(0xffb0c8)); int np = 0; for (int p : potionOrder) np += itemCount(p); text(S_(np), 336, 430, 12, WHITE); micon(3, 412, 429, 13); text(S_(invCount(gSys.EPIC_COIN)), 430, 430, 12, WHITE);
        gameBar(1); if (int id = cur()) if (still(id)) { float x, y; if (side) slotPos(es, x, y); else { x = g.cellX(); y = g.cellY(); } auto& d = itemDb[id]; itemTip(id, x, y, 38, !side && isGear(id), isCashItem(d) ? "Item de VP" : "Venda: " + dots((long)(d.price / 4)) + " GP"); } }
};

// ======================================================================== Loja
struct Shop : Screen {
    int top = 2, sub = 0, cat_ = 0, row = 0; Grid g; std::vector<int> L; std::map<int, int> pidx; std::set<int> own; Shop() { dim = false; }   // row 1 = foco na linha de categorias
    struct Sub { int c, r; const char* n; std::vector<std::pair<int, const char*>> cats; };   // icone (coluna, linha) do mission_04; categorias: icone col + linha*8 e slot
    static const std::vector<Sub>& subs(int top) {
        static const std::vector<std::pair<int, const char*>> EQ = {{-1, ""}, {9, "elmo"}, {10, "armadura"}, {11, "calca"}, {12, "luva"}, {13, "bota"}, {14, "manto"}, {15, "arma"}}, T0 = {{-1, ""}};
        static const std::vector<Sub> C[4] = {{{0, 0, "eq", EQ}, {1, 0, "acessorio", T0}, {5, 0, "pet", T0}, {4, 0, "pergaminho", T0}, {3, 0, "outro", T0}}, {{7, 0, "coordi", T0}}, {{0, 0, "eq", EQ}, {1, 0, "acessorio", T0}, {1, 3, "consumivel", T0}, {4, 0, "pergaminho", T0}}, {{2, 0, "", T0}}}; return C[top]; }
    static int slotOrd(const std::string& s) { for (int i = 0; i < 8; i++) if (s == SLOTK[i]) return i; return 9; }
    void build() {
        L.clear(); pidx.clear(); own = std::set<int>(inventory.begin(), inventory.end()); for (int e : equipped) if (e) own.insert(e); int c = uiVar["char"];
        if (top == 3) { for (auto& p : gSys.pointShop) { int id = p.itemId * 10; if (!itemDb.count(id) || (itemDb[id].ch >= 0 && itemDb[id].ch != c) /* [telas] */) continue; L.push_back(id); pidx[id] = p.idx; pprice[id] = p.price; } return; }
        const Sub& S = subs(top)[sub]; std::string sn = S.n, cs = S.cats[cat_].second;
        for (auto& kv : itemDb) { const ItemDef& d = kv.second; if (d.slot == "pergaminho") { auto& q = scr::all[d.id]; if (sn == d.slot && q.sell && q.vp == (top == 0) && d.ch == c && !scr::useless(q) && !invCount(d.id)) L.push_back(d.id); continue; }   /* [pergaminhos] */ if (sysItemIds.count(d.id) && !potionDb.count(d.id) && d.slot != "pet") continue; if (epic::only(d.id)) continue; /* [telas] */ if (d.ch >= 0 && d.ch != c) continue; { auto nk = neck::items.find(d.id); if (nk != neck::items.end() && nk->second.plus) continue; } if (itn::shopHide(d.id)) continue; /* [itens] */ if (d.slot.empty() || !d.icon.id) continue; bool cash = isCashItem(d), co = d.slot == "coordi", eq = isGear(d.id) && d.slot != "acessorio";
            if (top == 1 ? !co : co) continue; if (top != 1 && cash != (top == 0)) continue;
            if (sn == "eq" ? !eq || (!cs.empty() && d.slot != cs) : sn == "outro" ? eq || d.slot == "acessorio" || d.slot == "pet" : d.slot != sn) continue; L.push_back(d.id); }
        std::stable_sort(L.begin(), L.end(), [](int a, int b) { auto &x = itemDb[a], &y = itemDb[b]; bool na = neck::items.count(a), nb = neck::items.count(b); if (na != nb) return na; int o = slotOrd(x.slot), p = slotOrd(y.slot); return o != p ? o < p : o == 7 && gradeCol(a) != gradeCol(b) ? gradeCol(a) > gradeCol(b) : x.lv != y.lv ? x.lv < y.lv : x.price < y.price; }); }
    std::map<int, int> pprice;
    long price(int id) { return top == 3 ? pprice[id] : (long)itemDb[id].price; }
    void enter(const std::string&) override { gCart.clear(); gPreview.clear(); build(); }
    void leave() { gCart.clear(); if (!gPreview.empty()) { gPreview.clear(); gReloadChar = true; } }
    void layout() { g.set((int)L.size(), 3, 19, 86, 425, 258, 51.5f); }
    void reset() { g.sel = 0; row = 0; build(); sfx("ui_move"); }
    void setTop(int k) { top = (k + 4) % 4; sub = cat_ = 0; reset(); while (L.empty() && sub + 1 < (int)subs(top).size()) { sub++; build(); } }   // [itens] nao abre em secao vazia
    void setSub(int k) { int n = (int)subs(top).size(); sub = (k + n) % n; cat_ = 0; reset(); }
    void setCat(int k) { int n = (int)subs(top)[sub].cats.size(); cat_ = (k + n) % n; int r = row; reset(); row = r; }
    int pages() const { return std::max(1, (g.n + 14) / 15); }
    void page(int p) { p = std::max(0, std::min(pages() - 1, p)); if (g.n) { g.sel = std::min(g.n - 1, p * 15); sfx("ui_move"); } }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { setTop(top + (in.r1 ? 1 : 3)); return; } if (in.l2 || in.r2) { setSub(sub + (in.r2 ? 1 : -1)); return; }
        if (row) { if (in.left || in.right) setCat(cat_ + (in.right ? 1 : -1)); if (in.down || in.ok) { row = 0; sfx("ui_move"); } if (in.x) buy(); return; }
        if (in.up && g.sel < 3 && subs(top)[sub].cats.size() > 1) { row = 1; sfx("ui_move"); return; }
        if (in.right && g.sel % 3 == 2) { page(g.sel / 15 + 1); return; } if (in.left && g.sel % 3 == 0 && g.sel >= 15) { page(g.sel / 15 - 1); return; }
        g.key(in); if (in.ok) pick(); if (in.x) buy(); if (in.alt) { leave(); sfx("ui_back"); } }
    void pick() {
        if (!g.n) return; int id = L[g.sel]; auto& d = itemDb[id];
        if (top == 3) { if (sure("pt" + S_(id), pretty(d.name) + " por " + dots(price(id)) + " pontos")) { sys([&] { return gSys.buyPointShop(pidx[id], inventory); }); build(); } return; }
        auto c = std::find(gCart.begin(), gCart.end(), id); bool multi = d.slot == "consumivel";
        if (c != gCart.end() && !multi) gCart.erase(c); else if (isCashItem(d) && own.count(id) && !multi) { say("Você já tem este item", false); return; } else if (gCart.size() >= 11) { say("Carrinho cheio", false); return; } else gCart.push_back(id);
        gPreview = gCart; gReloadChar = true; sfx("ui_move"); }
    long total(bool vp) { long s = 0; for (int id : gCart) if (isCashItem(itemDb[id]) == vp) s += (long)itemDb[id].price; return s; }
    void buy() {
        if (top == 3) { pick(); return; } if (gCart.empty()) { say("Ponha itens no carrinho com " + K(B_OK), false); return; } long a = total(false), b = total(true);
        if (a > gpCoins || b > cashCoins) { say(a > gpCoins ? "GP insuficiente" : "VP insuficiente: ganhe VP concluindo fases", false); return; }
        if (!sure("cart", "Comprar " + S_(gCart.size()) + " item(ns)")) return; gpCoins -= (int)a; cashCoins -= (int)b; int n = 0; for (int id : gCart) { if (!itn::onBuy(id)) inventory.push_back(id); /* [itens] */ SU.notify("BuyItem"); n++; }
        leave(); gSys.noteCards(inventory); sfx("item_take"); if (!itn::club() || n > 1 || gToast.find("Clube") == std::string::npos) /* [itens] */ toast(S_(n) + " item(ns) no inventário"); saveGame(); build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 4) setTop(i - ID_TAB); else if (i >= ID_SUB && i < ID_SUB + 10) setSub(i - ID_SUB); else if (i >= ID_SUB + 20 && i < ID_SUB + 30) setCat(i - ID_SUB - 20); else if (i >= ID_SUB + 40 && i < ID_SUB + 44) { int p = g.sel / 15, k = i - ID_SUB - 40; page(k == 0 ? 0 : k == 1 ? p - 1 : k == 2 ? p + 1 : pages() - 1); }
        else if (i == ID_BTN) buy(); else if (i == ID_BTN + 1) leave(); else if (i == ID_BTN + 2) say("Offline: o VP é ganho concluindo fases", false); else if (i == ID_BTN + 3) mine = !mine; else if (i >= 700000 && i < 700000 + (int)gCart.size()) { gCart.erase(gCart.begin() + (i - 700000)); gPreview = gCart; gReloadChar = true; } else if (i >= 0 && i < g.n) pick(); }
    bool mine = true; void tick(float) override { layout(); }
    void draw() override {
        layout(); gameTop("", K(B_OK) + (top == 3 ? ": comprar   " : ": pôr no carrinho   ") + K(B_X) + ": comprar   L1/R1: loja   L2/R2: seção   L3: limpar   " + K(B_BACK) + ": voltar"); static const char* tn[] = {"Loja de Itens", "Visual", "Loja GP", "Loja de Pontos"}; for (int i = 0; i < 4; i++) trapTab(tn[i], i == top, 10 + 124 * i, 21, 132, 20, ID_TAB + i);
        auto& SB = subs(top); silverTabs((int)SB.size(), sub, 17, 46, 32, 17, ID_SUB, [&](int i, float x, float y, Col k) { cat(SB[i].c, SB[i].r, x, y, 15, k); });
        panel(13, 61, 437, 317, FRM); panel(453, 46, 174, 332, FRM); panel(15, 63, 433, 19, BODY); auto& C = SB[sub].cats; for (size_t i = 0; i < C.size(); i++) { bool on = (int)i == cat_; float x = 15 + 33 * i; if (on) panel(x, 63, 32, 19, LIST); if (C[i].first < 0) text("Todos", x + 16, 66, 11, WHITE, 1); else cat(C[i].first % 8, C[i].first / 8, x + 16, 72.5f, 17, on ? WHITE : hx(0x1f2c44)); if (on && row) frame(x, 63, 32, 19, GOLD, 2); hot(x, 63, 32, 19, ID_SUB + 20 + (int)i); }
        text(top == 3 ? "Compre com os pontos das fases" : top == 2 ? "Você tem " + dots(gpCoins) + " GP" : "Você tem " + dots(cashCoins) + " VP", 442, 66, 11, WHITE, 2); panel(15, 82, 433, 264, LIST);
        int pg = g.sel / 15; for (int q = 0; q < 15 && pg * 15 + q < g.n; q++) { int i = pg * 15 + q, id = L[i]; float x = 18 + 142.5f * (q % 3), y = roundf(85 + 51.8f * (q / 3)); bool on = i == g.sel && !row, vp = top < 2; auto& d = itemDb[id]; int nc = (int)std::count(gCart.begin(), gCart.end(), id); bool lk = d.lv > plLevel;
            panel(x, y, 140, 49, on ? CRDON : CRD); panel(x + 4, y + 6, 37, 37, SLOT); grad(x + 5, y + 7, 35, 35, hx(0x203759), hx(0x345d86), 6); icon(id, x + 5, y + 7, 35, lk ? 0.75f : 1); text(itemName(id), x + 45, y + 9, 11, lk ? hx(0xb4bfd4) : WHITE, 0, 92);
            panel(x + 45, y + 25, 74, 18, PRC); long p = price(id), w = top == 3 ? (long)gSys.st.points : vp ? cashCoins : gpCoins; micon(top == 3 ? 2 : vp ? 1 : 0, x + 48, y + 28, 12); text(dots(p), x + 68, y + 28, 12, w >= p ? WHITE : RED); panel(x + 121, y + 25, 15, 18, PRC); if (nc || vp) spr("mission_04", 57, 33, 19, 18, x + 122, y + 28, 13, 12, nc ? hx(0xffe45e) : WHITE); else spr("mission_04", 105, 34, 23, 15, x + 122, y + 30, 13, 8);
            if (nc > 1) textO("x" + S_(nc), x + 39, y + 31, 11, GOLD, 2); else if (!nc && vp && own.count(id)) spr("mission_04", 268, 47, 30, 30, x + 27, y + 29, 14, 14); hot(x, y, 140, 49, i); }
        if (!g.n) text("Nada à venda nesta seção", 231, 200, 14, SOFT, 1);
        panel(18, 352, 142, 18, PRC); if (g.n) text(itemName(L[g.sel]), 23, 355, 11, WHITE, 0, 116); spr("mission_04", 57, 33, 19, 18, -40, 0, 1, 1); panel(140, 353, 19, 16, BSTL); spr("ninventory", 9, 33, 20, 12, 142, 356, 15, 10);
        static const float PX[] = {168, 188, 272, 292}; static const char* pn[] = {"|<", "<", ">", ">|"}; panel(208, 352, 64, 18, HDR); text(S_(pg + 1) + " / " + S_(pages()), 240, 355, 12, WHITE, 1); for (int i = 0; i < 4; i++) { panel(PX[i], 352, 19, 18, STAT); text(pn[i], PX[i] + 10, 355, 12, hx(0x22304a), 1); hot(PX[i], 352, 19, 18, ID_SUB + 40 + i); }
        int id = g.n && !row ? L[g.sel] : 0; if (id && lkMsg(id)) text("Precisa do nível " + S_((long)itemDb[id].lv), 444, 355, 11, hx(0xb03028), 2);
        bool pet = id && itemDb[id].slot == "pet" && petByItem.count(id); if (pet && gDrawPet) { spr("ninventory", 5, 287, 353, 220, 457, 50, 166, 196); gDrawPet(petByItem[id], 460, 60, 160, 180, t); beginFlat(); }
        else { doll(478, 50, 112, 192, t); if (mine) { for (int i = 0; i < N_EQ; i++) { float z = i < 7 ? 28 : 21, x = i < 6 ? 459 : i == 6 ? 570 : 578 + 23 * ((i - 7) / 5), y = i < 6 ? 52 + 31 * i : i == 6 ? 52 : 116 + 24 * ((i - 7) % 5); eqSlot(i, x, y, z, z, false, 0.85f); } ghost(11, 600, 52, 23, 28);  } }
        spr("mission_04", mine ? 378 : 378, mine ? 268 : 352, 40, 40, 458, 248, 18, 18); text("Ver meus itens", 480, 251, 12, hx(0x5a6680)); hot(458, 248, 110, 18, ID_BTN + 3); btn("Remover Item", 458, 270, 164, 22, K_TEAL, ID_BTN + 1, !gCart.empty()); statusBox(458, 297, 164, 77);
        grad(0, 380, 640, 73, hx(0x1a283f), hx(0x2d3a4d), 6); panel(13, 385, 404, 64, BAREA); spr("mission_04", 132, 33, 19, 18, 19, 388, 13, 13, hx(0x8fa0bd)); text("Carrinho", 36, 389, 12, hx(0x8fa0bd)); for (int i = 0; i < 15; i++) { float x = 18 + 26.4f * i; box(x, 407, 25, 36, hx(0x121b28)); if (i < (int)gCart.size()) { itemCell(gCart[i], x, 412, 25, 26); hot(x, 407, 25, 36, 700000 + i); } }
        long a = total(false), b = total(true); panel(422, 385, 100, 64, BAREA); panel(428, 389, 88, 13, BODY); text(b ? "VP " + dots(b) : a ? "GP " + dots(a) : "Total", 472, 390, 11, (a > gpCoins || b > cashCoins) ? hx(0xffb0a8) : WHITE, 1); btn("Comprar", 428, 405, 88, 38, K_GOLD, ID_BTN, true, 16);
        panel(527, 385, 100, 64, BAREA); panel(532, 389, 90, 18, BPUR); text(S_(gCart.size()) + " no carrinho", 577, 392, 11, WHITE, 1); btn("Carregar VP", 532, 411, 90, 32, K_BLUE, ID_BTN + 2, true, 13);
        gameBar(10); if (id && !row && still(id)) { int q = g.sel % 15; itemTip(id, 18 + 142.5f * (q % 3), 85 + 51.8f * (q / 3), 140, isGear(id), top != 3 && isCashItem(itemDb[id]) && own.count(id) ? "Você já tem este item" : ""); } }
    bool lkMsg(int id) { return itemDb[id].lv > plLevel; }
};

// ======================================================================== Menu ESC

// ======================================================================== Missao Especial / de Evento
struct Special : Screen {   // evt = janela Missao de Evento; senao Missao Especial (4 por fileira, como no jogo)
    struct D { int lv; std::string id, name; }; std::vector<D> v; Grid g; bool evt = false;
    void enter(const std::string&) override {
        if (!v.empty()) return; for (auto& h : heroDung) { bool ev = h.second.rfind("event", 0) == 0 || h.second.rfind("angry", 0) == 0 || h.second.rfind("landofgolden", 0) == 0; if (ev == evt) v.push_back({h.first, h.second, dungIds.count(h.second) ? dungName[dungIds[h.second]] : h.second}); }
        if (!evt && !modes::cruz.empty()) v.push_back({1, "cruzada", "Cruzada de Monstros"}); }   // [modos]
    float hh() { return 92.f * ((v.size() + 3) / 4); } float top() { return (480 - (evt ? 86 : 116) - hh()) / 2; }
    void layout() { g.set((int)v.size(), 4, 141, top() + (evt ? 42 : 72), 346, hh(), 92); }
    void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) act(); if (in.x) { res = "hero_loja"; sfx("ui_ok"); } if (in.alt) { res = "diaria"; sfx("ui_ok"); } if (in.l1 || in.r1) { res = evt ? "hero_dungeon" : "missao_evento"; sfx("ui_move"); } }
    void act() { if (v.empty()) return; auto& d = v[g.sel]; if (d.id == "cruzada") { res = "cruzada"; sfx("ui_ok"); return; } if (!dungOpen(d.id)) { say(lockMsg(d.id), false); return; } if (plLevel < d.lv && !sure("lv" + d.id, "Nível recomendado " + S_(d.lv))) return; pickedDungeon = d.id; res = "sala_dungeon"; sfx("ui_ok"); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i == ID_BTN) res = "diaria"; else if (i >= 0 && i < g.n) act(); }
    void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); float Y0 = top(), h = hh() + (evt ? 86 : 116); window(evt ? "Missão de Evento" : "Missão Especial", 132, Y0, 376, h); panel(138, Y0 + 36, 364, (int)(h - 64), INSET); if (!evt) { panel(141, Y0 + 40, 358, 24, HEAD); text("|  Desafio Épico", 150, Y0 + 45, 14, WHITE); }
        g.draw([&](int i, float x, float y, bool on) { auto& d = v[i]; bool lk = plLevel < d.lv; float s = 66, X = x + (g.cw - s) / 2, w = g.cw - 4; if (!img(art("dun_" + d.id), X, y + 1, s, s, lk ? 0.6f : 1)) { panel(X, y + 1, s, s, TILE); text("?", X + s / 2, y + 22, 24, SOFT, 1); }
            if (lk) textO("Nv." + S_(d.lv), X + s / 2, y + 24, 15, RED, 1); size_t n = d.name.size(), k = std::string::npos; if (textWidth(d.name, 11) > w - 8) { k = d.name.rfind(' ', n / 2 + 4); if (k == std::string::npos) k = d.name.find(' '); } bool two = k != std::string::npos; float bh = two ? 28 : 17, by = y + 60; panel(x + 2, by, w, bh, PILL);
            Col c = on ? hx(0xffef70) : WHITE; if (two) { text(d.name.substr(0, k), x + g.cw / 2, by + 2, 11, c, 1, w - 4); text(d.name.substr(k + 1), x + g.cw / 2, by + 15, 11, c, 1, w - 4); } else text(d.name, x + g.cw / 2, by + 3, 11, c, 1, w - 4);
            if (on) frame(x + 1, y, g.cw - 2, 90, GOLD); });
        hints(K(B_OK) + ": entrar   L1/R1: " + (evt ? "especial   " : "evento   ") + K(B_X) + ": loja   " + K(B_BACK) + ": voltar", 320, Y0 + h - 21, 360); }
};

// ======================================================================== Loja de Moedas Epicas
#include "epicshop_ui.h"   // [telas]

// ======================================================================== Aventura Planejador (missoes diarias)
struct Planner : Screen {
    Grid g; std::vector<const gcsys::DailyQuest*> L; struct P { int cur, need; bool done, ready; std::string mode; };
    P prog(const gcsys::DailyQuest& q) { P p{0, 1, false, false, ""}; auto s = gSys.dailyState(q, gSys.today()); int mask = 0; for (size_t k = 0; k < q.sub.size(); k++) { mask |= 1 << k; auto d = gSys.dailySubs.find(q.sub[k].second); if (d == gSys.dailySubs.end()) continue; p.need = std::max(p.need, d->second.need); p.mode = d->second.mode; if (!(s.mask >> k & 1) && s.count >= d->second.need) p.ready = true; } p.cur = std::min(s.count, p.need); p.done = s.mask == mask && mask; return p; }
    void enter(const std::string&) override { L.clear(); for (auto& q : gSys.daily) if (q.stringId != 17390) L.push_back(&q);   /* 17390 = PVP, so online */ std::stable_sort(L.begin(), L.end(), [](auto* a, auto* b) { return a->cycleMin < b->cycleMin; }); }
    void layout() { g.set((int)L.size(), 1, 14, 66, 604, 230, 23); }
    void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) act(); }
    void act() { if (!g.n) return; auto& q = *L[g.sel]; P p = prog(q); if (p.done) { say("Recompensa já recebida neste ciclo", false); return; }
        if (p.ready) { long long e = 0; if (sys([&] { return gSys.claimDailyRewards(q.id, plLevel, inventory, e); }, "stage_clear").ok && e > 0) gainExp((float)e); return; }
        std::string d = SU.b.heroStage ? SU.b.heroStage(p.mode) : ""; if (d.empty()) { say("Esta missão não existe nesta versão", false); return; } pickedDungeon = d; res = "sala_dungeon"; sfx("ui_ok"); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i == ID_BTN || (i >= 0 && i < g.n)) act(); } void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Aventura Planejador"); panel(8, 38, 624, 262, INSET); text("Nome do Conteúdo", 150, 46, 12, SOFT, 1); text("Nv", 330, 46, 12, SOFT, 1); text("Participação", 430, 46, 12, SOFT, 1); text("Estado", 560, 46, 12, SOFT, 1); box(12, 63, 612, 1, hx(0x3a4468));
        g.draw([&](int i, float x, float y, bool on) { auto& q = *L[i]; P p = prog(q); bool wk = q.cycleMin >= 10080; int lv = q.startLevel; { std::string d = SU.b.heroStage ? SU.b.heroStage(p.mode) : ""; if (!d.empty()) for (auto& h : heroDung) if (h.second == d) lv = std::max(lv, (int)h.first); } bool lk = plLevel < lv; panel(x, y + 1, 602, 21, on ? ROWON : ROW); panel(x + 6, y + 4, 58, 15, wk ? VPC : TABON); text(wk ? "Semanal" : "Diário", x + 35, y + 6, 11, WHITE, 1); text(q.sub.size() > 1 && SU.modeName(p.mode).empty() ? SU.text(q.stringId) : SU.modeName(p.mode), x + 72, y + 6, 12, lk ? DIM : hx(0x9fb4ff), 0, 220); text("Nv " + S_(lv), x + 316, y + 6, 12, lk ? RED : SOFT, 1); text(S_(p.cur) + " / " + S_(p.need), x + 416, y + 6, 12, WHITE, 1); text(p.done ? "Recebida" : p.ready ? "Receber!" : "Entrar", x + 546, y + 6, 12, p.done ? DIM : p.ready ? GREEN : CYAN, 1); });
        panel(8, 304, 624, 144, INSET); panel(10, 306, 620, 22, HEAD); text("Recompensas", 320, 310, 13, WHITE, 1);
        if (g.n) { auto& q = *L[g.sel]; P p = prog(q); long long e = 0, gp = 0; std::map<int, int> it; for (auto& x : q.sub) if (gSys.dailySubs.count(x.second)) { auto& d = gSys.dailySubs[x.second]; e += d.exp; gp += d.gp; for (auto& r : d.items) it[r.first] += r.second; }
            text("EXP", 22, 338, 14, GOLD); text(dots((long)e), 150, 338, 14, WHITE, 2); text("GP", 22, 360, 14, hx(0x6fb6ff)); text(dots((long)gp), 150, 360, 14, WHITE, 2); int k = 0; for (auto& r : it) { if (k > 6) break; float X = 176 + 62 * k; panel(X, 336, 48, 48, SLOT); icon(r.first, X + 4, 340, 40); text("x" + S_(r.second), X + 45, 370, 11, WHITE, 2); k++; } if (!it.empty()) text(itemName(it.begin()->first), 176, 390, 12, CYAN, 0, 440);
            button(p.done ? "Recebida" : p.ready ? "Receber" : "Entrar", 250, 412, 140, 28, GOLDB, ID_BTN, !p.done); }
        hints(K(B_OK) + ": entrar / receber   L2/R2: página   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};

// ======================================================================== Fusao de Cartas
struct Fusion : Screen {
    Grid g; std::vector<std::pair<int, int>> L; std::vector<int> m; int won = 0; float wt = 0;
    void build() { std::map<int, int> c; for (int i : inventory) if (gSys.cards.count(i)) c[i]++; for (int i : m) c[i]--; L.clear(); for (auto& k : c) if (k.second > 0) L.push_back(k); std::stable_sort(L.begin(), L.end(), [](auto& a, auto& b) { return gSys.cards[a.first].tier < gSys.cards[b.first].tier; }); }
    void enter(const std::string&) override { m.clear(); won = 0; build(); } void layout() { g.set((int)L.size(), 7, 14, 226, 602, 218, 142); }
    void key(MenuIn& in) override { layout(); if (won) { if (in.ok || in.x) { if (wt < 4.07f) wt = 4.08f; else won = 0; } return; } g.key(in);   // [forja] 1o toque pula a roleta
        if (in.ok) add(); if (in.x) fuse(); }
    bool rclick() override { if (won) { won = 0; return true; } if (!m.empty()) { m.pop_back(); sfx("ui_back"); build(); } return true; }
    void add() { if (!g.n) return; if (itemlock::block(L[g.sel].first)) { say("", false); return; }   /* [telas] */ if ((int)m.size() >= gSys.mixMax) { say("Máximo de " + S_(gSys.mixMax) + " cartas", false); return; } m.push_back(L[g.sel].first); sfx("ui_move"); build(); }
    void fuse() { if ((int)m.size() < gSys.mixMin) { say("Escolha de " + S_(gSys.mixMin) + " a " + S_(gSys.mixMax) + " cartas", false); return; } if (!sure("fuse", "As cartas serão consumidas")) return; int out = 0; if (sys([&] { return gSys.fuseCards(m, inventory, &out); }, "levelup").ok) { gSys.st.counters["CardFusion"]++; won = out; wt = 0; m.clear(); saveGame(); } build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (won) { won = 0; return; } if (i == ID_BTN) fuse(); else if (i >= 600000 && i < 600007 && i - 600000 < (int)m.size()) { m.erase(m.begin() + i - 600000); build(); } else if (i >= 0 && i < g.n) add(); } void tick(float dt) override { layout(); g.ease(dt); wt += dt; }
    void draw() override {
        layout(); window("Fusão de Cartas"); panel(8, 38, 624, 178, INSET); int pts = 0; for (int i : m) { int k = gSys.cards[i].tier; pts += gSys.mixPts.count(k) ? gSys.mixPts[k] : 1; }
        for (int i = 0; i < 7; i++) { float X = 18 + 87 * i; panel(X, 46, 82, 116, SLOT); if (i < (int)m.size()) img(art("card" + S_(m[i])), X + 2, 48, 78, 112); else text("+", X + 41, 92, 22, DIM, 1); hot(X, 46, 82, 116, 600000 + i); }
        std::string rg; for (auto& r : gSys.mixRanges) if (pts >= r.lo && pts <= r.hi) for (auto& q : r.groups) { char b[48]; snprintf(b, sizeof b, "%sGrupo %d: %.4g%%", rg.empty() ? "" : "   ", q.first, q.second); rg += b; } text(m.empty() ? "Quanto mais raras as cartas, melhor o resultado" : "Pontos: " + S_(pts) + "   " + rg, 20, 176, 12, SOFT, 0, 440); button("Fundir", 500, 172, 120, 30, GOLDB, ID_BTN, (int)m.size() >= gSys.mixMin);
        panel(8, 220, 624, 228, INSET); g.draw([&](int i, float x, float y, bool on) { float w = 82, X = x + 2; if (!img(art("card" + S_(L[i].first)), X, y + 3, w, 116)) { panel(X, y + 3, w, 116, CELL); para(pretty(gSys.cards[L[i].first].name), X + 6, y + 40, w - 12, 11, WHITE); } box(X, y + 119, w, 16, hx(0x3d5578)); text("x " + S_(L[i].second), X + w / 2, y + 122, 12, WHITE, 1); if (itemlock::on(L[i].first)) lockIcon(X + w - 18, y + 7, 20); if (on) frame(X - 2, y + 1, w + 4, 136, GOLD); });
        if (!g.n) para("Você não tem cartas para fundir. Elas caem dos monstros nas fases.", 170, 310, 300, 14, DIM);
        else if (!won && tipOn()) { int id = L[g.sel].first; tip(g.cellX(), 60, g.cw, pretty(gSys.cards[id].name), CYAN, art("card" + S_(id)), "Carta de Monstro\nVocê tem: " + S_(invCount(id)), {{effText(gSys.cards[id].effects), CYAN, 12}}); }
        hints(K(B_OK) + ": pôr   START: tirar a última   " + K(B_X) + ": fundir   " + K(B_BACK) + ": voltar", 320, 456, 600);
        if (won && wt < 224 / 55.f) { gToastT = 0; static int show = 0; int k = (int)(wt * 11); static int pk = -1; if (k != pk) { pk = k; auto i = gSys.cards.begin(); std::advance(i, rand() % gSys.cards.size()); show = i->first; sfx("ui_move"); }   // [forja] roleta: troca de carta a cada 5 quadros por 224 quadros
            box(0, 0, 640, 480, hx(0x03050c), 0.75f); img(art("card" + S_(show)), 232, 75, 176, 250); frame(228, 71, 184, 258, GOLD, 3); text("Fusão de Cartas", 320, 344, 18, GOLD, 1); return; }
        if (won) { box(0, 0, 640, 480, hx(0x03050c), 0.75f); float s = fminf(1, wt * 3); s = s * (2 - s); float w = 176 * s, h = 250 * s; img(art("card" + S_(won)), 320 - w / 2, 200 - h / 2, w, h); text("Você conseguiu: " + pretty(gSys.cards[won].name), 320, 344, 18, GOLD, 1); float y = 370; std::istringstream is(effText(gSys.cards[won].effects)); std::string l; while (std::getline(is, l)) { text(l, 320, y, 14, CYAN, 1); y += 18; } text(K(B_OK) + ": continuar", 320, 440, 13, SOFT, 1); } }
};

// ======================================================================== Encaixe de Cartas
struct Socket : Screen {
    int side = 0; Grid g, c; std::vector<int> G; std::vector<std::pair<int, int>> L;
    void build() { G = SU.gear(); G.erase(std::remove_if(G.begin(), G.end(), [](int i) { return !mineItem(i); }), G.end()); std::map<int, int> m; for (int i : inventory) if (gSys.cards.count(i)) m[i]++; L.assign(m.begin(), m.end()); std::stable_sort(L.begin(), L.end(), [](auto& a, auto& b) { return gSys.cards[a.first].tier > gSys.cards[b.first].tier; }); }
    void enter(const std::string&) override { side = 0; build(); } void layout() { g.set((int)G.size(), 1, 14, 68, 226, 376, 40); c.set((int)L.size(), 4, 266, 224, 352, 220, 130); }
    int at(int id, int k) { auto s = gSys.st.sockets.find(id); return s != gSys.st.sockets.end() && k < (int)s->second.size() ? s->second[k] : 0; }
    void key(MenuIn& in) override { layout(); if (!G.empty()) { if (!side && (in.right || in.ok)) { if (c.n) { side = 1; sfx("ui_move"); } else say("Você não tem cartas: elas caem dos monstros", false); return; } if (side && in.left && c.sel % 4 == 0) { side = 0; sfx("ui_move"); return; } }
        (side ? c : g).key(in); if (side && in.ok) put(); if (in.x) take(); if (in.alt) { SU.pull(); SU.autoEquip(); SU.push(); toast(SU.msg); saveGame(); build(); } }
    void put() { if (G.empty() || !c.n) return; int id = G[g.sel], gr = SU.gradeOf(id), n = gSys.socketCount(gr), i = 0; while (i < n && at(id, i)) i++; if (i >= n) { say("Todos os encaixes estão ocupados: retire uma carta com " + K(B_X), false); return; } bool worn = !invCount(id); if (worn) inventory.push_back(id); auto r = sys([&] { return gSys.socketCard(id, i, L[c.sel].first, inventory, gr); }, "item_use"); if (worn) inventory.erase(std::find(inventory.begin(), inventory.end(), id)); if (r.ok) gSys.st.counters["Socket"]++; saveGame(); keep(id); }
    void take() { if (G.empty()) return; int id = G[g.sel], i = gSys.socketCount(SU.gradeOf(id)) - 1; while (i >= 0 && !at(id, i)) i--; if (i < 0) { say("Nenhuma carta neste equipamento", false); return; } sys([&] { return gSys.unsocketCard(id, i, inventory); }); keep(id); }
    void keep(int id) { build(); for (size_t i = 0; i < G.size(); i++) if (G[i] == id) g.sel = (int)i; layout(); if (!c.n) side = 0; }
    void hover(int i) override { if (i >= 700000) { side = 1; c.sel = std::min(c.n - 1, i - 700000); } else if (i >= 0 && i < g.n) { side = 0; g.sel = i; } } void click(int i) override { if (i == ID_BTN) take(); else if (i >= 700000) put(); } void tick(float dt) override { layout(); g.ease(dt); c.ease(dt); }
    void draw() override {
        layout(); window("Encaixe de Cartas"); panel(8, 38, 244, 412, INSET); panel(10, 40, 240, 22, HEAD); text("Equipamentos", 130, 44, 13, WHITE, 1); std::set<int> w; for (int e : equipped) if (e) w.insert(e);
        g.draw([&](int i, float x, float y, bool on) { int id = G[i], n = gSys.socketCount(SU.gradeOf(id)), u = 0; for (int k = 0; k < n; k++) u += at(id, k) != 0; panel(x, y + 1, 224, 38, on ? ROWON : ROW); panel(x + 3, y + 3, 34, 34, SLOT); icon(id, x + 5, y + 5, 30); text(itemName(id), x + 42, y + 7, 12, WHITE, 0, 176); text(w.count(id) ? "Equipado" : "Na bolsa", x + 42, y + 23, 11, w.count(id) ? GOLD : DIM); text(S_(u) + "/" + S_(n), x + 216, y + 23, 11, u ? GREEN : DIM, 2); if (on && !side) frame(x, y + 1, 224, 38, GOLD); });
        if (!g.n) para("Nenhum equipamento. Compre na Loja GP.", 50, 200, 160, 13, DIM);
        panel(258, 38, 374, 174, INSET); if (g.n) { int id = G[g.sel], n = gSys.socketCount(SU.gradeOf(id)); text(itemName(id), 445, 44, 14, WHITE, 1, 360); std::vector<gcsys::Effect> all; for (int k = 0; k < std::min(4, n); k++) { float X = 268 + 78 * k; panel(X, 66, 72, 102, SLOT); if (int q = at(id, k)) { img(art("card" + S_(q)), X + 2, 68, 68, 98); for (auto& e : gSys.cards[q].effects) all.push_back(e); } else text("vazio", X + 36, 110, 12, DIM, 1); } button("Retirar", 520, 178, 104, 26, INDIGO, ID_BTN); std::string e = effText(all); std::replace(e.begin(), e.end(), '\n', ' '); text(e.empty() ? "Sem efeito de cartas" : e, 268, 184, 12, e.empty() ? DIM : CYAN, 0, 246); }
        panel(258, 216, 374, 234, INSET); size_t h0 = hots.size(); c.draw([&](int i, float x, float y, bool on) { float X = x + 7; if (!img(art("card" + S_(L[i].first)), X, y + 3, 74, 105)) { panel(X, y + 3, 74, 105, CELL); para(pretty(gSys.cards[L[i].first].name), X + 5, y + 30, 66, 11, WHITE); } text("x " + S_(L[i].second), X + 37, y + 111, 12, WHITE, 1); if (on && side) frame(X - 2, y + 1, 78, 124, GOLD); }); for (size_t i = h0; i < hots.size(); i++) if (hots[i].id < 100000) hots[i].id += 700000;
        if (!c.n) para("Sem cartas na bolsa. Elas caem dos monstros nas fases.", 330, 310, 240, 14, DIM); else if (side && tipOn()) { auto& q = gSys.cards[L[c.sel].first]; tip(c.cellX() + 0, 70, 0, pretty(q.name), CYAN, art("card" + S_(q.id)), "Carta de Monstro", {{effText(q.effects), CYAN, 12}}); }
        hints((side ? K(B_OK) + ": encaixar   " : K(B_OK) + ": escolher carta   ") + K(B_X) + ": retirar   L3: encaixar as melhores   " + K(B_BACK) + ": voltar", 320, 456, 610); }
};

// ======================================================================== Runas

// ======================================================================== Chase
struct Chase : Screen {
    int r = 0, c = 0; static int id(int c, int r) { return SU.chaseAt(c * 5 + r); }
    static const gcsys::ChaseSkill* sk(int i) { for (auto& k : gSys.chaseSkills_) if (k.skillId == i) return &k; return nullptr; }
    static int lv(int i) { auto k = gSys.st.chaseSkillLv.find(i); return k == gSys.st.chaseSkillLv.end() ? 0 : k->second; }
    void key(MenuIn& in) override { int oc = c, o = r; if (in.left && c) c--; if (in.right && c < 2) c++; if (in.up && r) r--; if (in.down && r < 4) r++; while (r && id(c, r) < 0) r--; if (oc != c || o != r) sfx("ui_move");
        if (in.l1 || in.r1) sys([&] { return gSys.chaseSetPage((gSys.st.chasePage + (in.r1 ? 1 : 5)) % 6); }, "ui_move"); if (in.ok) up(1); if (in.x) up(10); if (in.alt && sure("chr", "Zerar esta coluna e devolver os pontos")) sys([&] { return gSys.chaseReset(c); }); }
    void up(int n) { gcsys::Result q = gcsys::FAIL("Sem pontos de Chase"); int ok = 0; for (int i = 0; i < n; i++) { if (gSys.chasePointsFree() <= 0) gSys.useChasePoint(inventory); q = gSys.chaseLearn(id(c, r)); if (!q.ok) break; ok++; } if (ok) { sfx("levelup"); toast("Nível aumentado em " + S_(ok)); saveGame(); } else say(q.msg + ": suba o nível Chase concluindo fases", false); }
    void hover(int i) override { if (i >= 0 && i < 15) { c = i / 5; r = i % 5; } } void click(int i) override { if (i >= ID_SUB && i < ID_SUB + 6) sys([&] { return gSys.chaseSetPage(i - ID_SUB); }, "ui_move"); else if (i >= 0 && i < 15) up(1); }
    void draw() override {
        window("Nível Chase"); auto& s = gSys; long long need = s.chaseExpNeeded(s.st.chaseLevel); panel(8, 38, 624, 60, INSET); text("Nível", 22, 46, 12, SOFT); text(S_(s.st.chaseLevel), 22, 62, 26, GOLD); bar(90, 60, 330, 18, need > 0 ? (float)s.st.chaseExp / need : 1, hx(0x8d95f0), need > 0 ? dots((long)s.st.chaseExp) + " / " + dots((long)need) : "Máximo"); text("Pontos livres", 520, 46, 12, SOFT, 1); text(S_(s.chasePointsFree()), 520, 62, 24, s.chasePointsFree() ? GREEN : WHITE, 1);
        for (int i = 0; i < 6; i++) { bool on = i == s.st.chasePage; panel(12 + 40 * i, 102, 36, 22, on ? TABON : TABOFF); text(S_(i + 1), 30 + 40 * i, 106, 13, WHITE, 1); hot(12 + 40 * i, 102, 36, 22, ID_SUB + i); } text("Página de pontos (L1/R1)", 262, 107, 12, DIM);
        static const char* cn[] = {"Básico", "Combate", "Utilidade"}; for (int k = 0; k < 3; k++) { float X = 8 + 209 * k; panel(X, 128, 206, 320, INSET); panel(X + 2, 130, 202, 24, HEAD); text(cn[k], X + 103, 135, 14, WHITE, 1);
            for (int j = 0; j < 5; j++) { int i = id(k, j); if (i < 0) continue; auto* q = sk(i); float Y = 159 + 57 * j; bool on = k == c && j == r; panel(X + 6, Y, 194, 53, on ? ROWON : ROW); text(SU.chaseName(q->statType), X + 14, Y + 6, 13, WHITE, 0, 120); text(S_(lv(i)) + "/" + S_(q->maxLevel), X + 192, Y + 6, 12, lv(i) ? GREEN : SOFT, 2); bar(X + 14, Y + 23, 178, 7, (float)lv(i) / q->maxLevel, hx(0x59d640)); bool pc = q->statType != 0 && q->statType != 1 && q->statType != 50; char b[80]; float m = pc ? 100 : 1; snprintf(b, sizeof b, pc ? "+%.4g%% por nível (agora +%.4g%%)" : "+%.4g por nível (agora +%.4g)", q->value * m, q->value * m * lv(i)); text(b, X + 14, Y + 35, 11, CYAN, 0, 182); if (on) frame(X + 5, Y - 1, 196, 55, GOLD); hot(X + 6, Y, 194, 53, k * 5 + j); } }
        hints(K(B_OK) + ": +1   " + K(B_X) + ": +10   L3: zerar coluna   L1/R1: página   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};

// ======================================================================== Bau da Sorte (gacha)
struct Gacha : Screen {
    Grid g; std::vector<int> L; int prize = 0; float pt = 0; void enter(const std::string&) override { L = SU.gachaIds(); std::stable_sort(L.begin(), L.end(), [](int a, int b) { return invCount(a) > invCount(b); }); prize = 0; }
    void layout() { g.set((int)L.size(), 1, 14, 68, 266, 376, 36); } void key(MenuIn& in) override { layout(); if (g.key(in)) prize = 0; if (in.ok) pull(); if (in.x) buy(); }
    void pull() { if (!g.n || (prize && pt < 0.9f)) return; int out = 0, id = L[g.sel]; if (sys([&] { return gSys.gachaPull(id, inventory, &out); }, "levelup").ok) { prize = out; pt = 0; gSys.st.counters["Gacha"]++; saveGame(); gToast.clear(); gToastT = 0; } }
    void buy() { if (!g.n) return; int id = L[g.sel]; long c = (long)(gSys.est("gacha_gem_gp") + gSys.est("gacha_scroll_gp")); if (sure("gb" + S_(id), "Gema e pergaminho por " + dots(c) + " GP")) sys([&] { return gSys.gachaBuySet(id, inventory); }); }
    void hover(int i) override { if (i >= 0 && i < g.n && i != g.sel) { g.sel = i; prize = 0; } } void click(int i) override { if (i == ID_BTN) pull(); else if (i == ID_BTN + 1) buy(); } void tick(float dt) override { layout(); g.ease(dt); pt += dt; }
    void draw() override {
        layout(); window("Baú da Sorte"); panel(8, 38, 284, 412, INSET); panel(10, 40, 280, 22, HEAD); text("Selecionar Gema", 150, 44, 13, WHITE, 1); g.draw([&](int i, float x, float y, bool on) { int n = invCount(L[i]); panel(x, y + 1, 264, 34, on ? ROWON : ROW); icon(L[i], x + 4, y + 3, 30, n ? 1 : 0.65f); text(itemName(L[i]), x + 40, y + 11, 13, n ? WHITE : SOFT, 0, 180); text("x " + S_(n), x + 256, y + 11, 13, n ? GREEN : DIM, 2); if (on) frame(x, y + 1, 264, 34, GOLD); });
        panel(298, 38, 334, 412, INSET); if (!g.n) return; int id = L[g.sel], sh = prize && pt > 0.9f ? prize : id; panel(326, 50, 278, 226, PURPLE); float wob = prize && pt < 0.9f ? sinf(pt * 60) * 7 : 0; icon(sh, 395 + wob, 88, 140); if (prize && pt >= 0.9f) { text("Você ganhou!", 465, 56, 20, hx(0xfff2a0), 1); text(itemName(prize), 465, 246, 15, WHITE, 1, 264); } else text(itemName(id), 465, 246, 15, WHITE, 1, 264);
        text("Gemas", 330, 288, 13, SOFT); text(S_(invCount(id)), 600, 288, 14, invCount(id) ? GREEN : RED, 2); text("Pergaminhos de selo", 330, 310, 13, SOFT); int sc = gSys.gachaScrolls(id, inventory); text(S_(sc), 600, 310, 14, sc ? GREEN : RED, 2); text("Aberturas feitas", 330, 332, 13, SOFT); text(S_(gSys.st.counters["Gacha"]), 600, 332, 14, WHITE, 2);
        button("Abrir", 326, 366, 134, 34, GOLDB, ID_BTN, invCount(id) && sc); button("Comprar 1 + 1", 470, 366, 134, 34, INDIGO, ID_BTN + 1); text(dots((long)(gSys.est("gacha_gem_gp") + gSys.est("gacha_scroll_gp"))) + " GP cada tentativa", 465, 412, 12, hx(0x6fb6ff), 1);
        hints(K(B_OK) + ": abrir   " + K(B_X) + ": comprar gema e pergaminho   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};

// ======================================================================== Conjuntos de equipamento
struct Sets : Screen {
    Grid g; std::vector<int> L; std::map<int, int> hv; std::set<int> eq, own;
    void enter(const std::string&) override { L.clear(); hv.clear(); eq.clear(); own = std::set<int>(inventory.begin(), inventory.end()); for (int e : equipped) if (e) { eq.insert(e); own.insert(e); } auto& S = gSys.sets; std::map<int, int> ow; int c = uiVar["char"];
        for (int i = 0; i < (int)S.size(); i++) { if (S[i].bonus.empty() || S[i].parts.empty()) continue; int n = 0; bool ok = false, me = true; for (int p : S[i].parts) { hv[i] += eq.count(p) > 0; n += own.count(p) > 0; auto d = itemDb.find(p); if (d != itemDb.end()) { ok = true; if (d->second.ch >= 0 && d->second.ch != c) me = false; } } if (!ok || !me) continue; ow[i] = n; L.push_back(i); }
        std::stable_sort(L.begin(), L.end(), [&](int a, int b) { return hv[a] != hv[b] ? hv[a] > hv[b] : ow[a] > ow[b]; }); }
    static std::string name(const gcsys::ItemSet& s) { std::string n = pretty(s.nameBr.empty() ? s.name : s.nameBr); size_t p; while ((p = n.find("(Avito)")) != std::string::npos) n.erase(p, 7); return n; }
    void layout() { g.set((int)L.size(), 1, 14, 68, 286, 376, 29); } void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) { res = "inventario"; sfx("ui_ok"); } } void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Conjuntos"); panel(8, 38, 304, 412, INSET); panel(10, 40, 300, 22, HEAD); text("Conjuntos do personagem", 160, 44, 13, WHITE, 1); g.draw([&](int i, float x, float y, bool on) { auto& s = gSys.sets[L[i]]; int h = hv[L[i]]; panel(x, y + 1, 284, 27, on ? ROWON : ROW); text(name(s), x + 10, y + 8, 13, h ? GOLD : WHITE, 0, 220); text(S_(h) + "/" + S_(s.parts.size()), x + 276, y + 8, 13, h ? GREEN : DIM, 2); });
        panel(316, 38, 316, 412, INSET); if (!g.n) { text("Nenhum conjunto para este personagem", 474, 220, 13, DIM, 1); return; } auto& s = gSys.sets[L[g.sel]]; int h = hv[L[g.sel]]; panel(318, 40, 312, 24, HEAD); text(name(s), 474, 45, 14, GOLD, 1, 300);
        std::vector<int> ps; for (int p : s.parts) if (itemDb.count(p) && itemDb[p].icon.id) ps.push_back(p); for (int k = 0; k < (int)ps.size() && k < 12; k++) { float X = 326 + 50 * (k % 6), Y = 72 + 50 * (k / 6); int p = ps[k]; panel(X, Y, 46, 46, SLOT); icon(p, X + 4, Y + 4, 38, own.count(p) ? 1 : 0.35f); if (eq.count(p)) frame(X, Y, 46, 46, GREEN); }
        float y = ps.size() > 6 ? 180 : 130; y = para("Verde: equipada. Apagada: você ainda não tem.", 326, y, 296, 11, DIM) + 6; for (auto& b : s.bonus) { bool on = b.pieces <= h; if (y > 425) break; text(S_(b.pieces) + " peças", 326, y, 13, on ? GREEN : GOLD); y = para(effText(b.eff), 400, y, 224, 12, on ? WHITE : DIM) + 5; }
        hints(K(B_OK) + ": abrir o inventário   L2/R2: página   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};

// ======================================================================== Sistema de Recompensa: presenca, crescimento, VIP
struct Rewards : Screen {
    int tab = 0, off = 0; Grid g[2]; void enter(const std::string& n) override { tab = n == "growth" ? 1 : n == "vip" ? 2 : 0; off = 0; if (tab == 1) toNext(); }
    void toNext() { auto* x = gSys.nextGrowth(); for (size_t i = 0; x && i < gSys.growth.size(); i++) if (gSys.growth[i].id == x->id) g[0].sel = (int)i; }
    void layout() { g[0].set((int)gSys.growth.size(), 1, 14, 74, 604, 372, 46); g[1].set((int)gSys.vip.size(), 1, 14, 124, 604, 322, 54); }
    void setTab(int k) { if (!k) { res = "=presenca"; sfx("ui_move"); return; } tab = k; sfx("ui_move"); if (tab == 1) toNext(); }   // [menus]
    void month(int& y, int& m) { int d; gSys.civil(gSys.today(), y, m, d); int k = y * 12 + m - 1 + off; y = k / 12; m = k % 12 + 1; }
    void key(MenuIn& in) override { layout(); if (in.l1 || in.r1) { setTab((tab + (in.r1 ? 1 : 2)) % 3); return; } if (!tab) { if (in.left) { off = std::max(-24, off - 1); sfx("ui_move"); } if (in.right) { off = std::min(0, off + 1); sfx("ui_move"); } if (in.x) bonus(); } else g[tab - 1].key(in); if (in.ok) act(); }
    void bonus() { int y, m; month(y, m); bool full = gSys.monthPresences(y, m) >= gSys.monthLen(y, m); sys([&] { return gSys.attendanceMonth(y, m, full && gSys.st.attBonus.count((y * 12 + m) * 2), inventory); }); }
    void act() { if (!tab) { off = 0; sys([&] { return gSys.claimAttendance(inventory); }, "stage_clear"); } else if (tab == 1) { SU.pull(); SU.msg.clear(); SU.scr_ = "growth"; SU.page_ = g[0].sel / 18; SU.growthClaim(g[0].sel % 18); SU.push(); toast(SU.msg); saveGame(); toNext(); } else sys([&] { return gSys.vipClaim(g[1].sel, inventory); }, "stage_clear"); }
    void hover(int i) override { if (tab && i >= 0 && i < g[tab - 1].n) g[tab - 1].sel = i; } void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 3) setTab(i - ID_TAB); else if (i == ID_BTN) act(); else if (i == ID_BTN + 1) bonus(); else if (tab && i >= 0 && i < g[tab - 1].n) act(); } void tick(float dt) override { layout(); if (tab) g[tab - 1].ease(dt); }
    void draw() override {
        layout(); window("Sistema de Recompensa"); tabs({"Presença", "Crescimento", "VIP"}, tab, 10, 38, 622); panel(8, 68, 624, 380, INSET); std::string nav = "L1/R1: aba   " + K(B_BACK) + ": voltar";
        if (!tab) { auto& s = gSys; int y, m; month(y, m); long long d0 = s.daysFromCivil(y, m, 1), td = s.today(), last = s.st.attendanceLastDay, nx = last >= td ? last + 1 : td; int o = (int)((d0 + 4) % 7), len = s.monthLen(y, m), n = (int)s.attendance.size(); static const char* mn[] = {"Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho", "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"}; static const char* dn[] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
            text(std::string("<  ") + mn[m - 1] + " " + S_(y) + "  >", 226, 74, 15, GOLD, 1); float ch = o + len > 35 ? 55 : 66; for (int k = 0; k < 7; k++) text(dn[k], 45 + 61 * k, 94, 12, k ? SOFT : RED, 1);
            for (int d = 1; d <= len; d++) { int k = o + d - 1; float X = 16 + 61 * (k % 7), Y = 110 + ch * (k / 7); long long day = d0 + d - 1; auto a = s.st.attDays.find(day); bool got = a != s.st.attDays.end(), now = day == td; panel(X, Y, 58, ch - 3, now ? ROWON : CELL); int it = 0; if (n) { if (got) it = s.attendance[a->second % n].itemId; else if (day >= nx) it = s.attendance[(s.st.attendanceDay + (day - nx)) % n].itemId; } if (it) icon(it, X + 14, Y + ch - 41, 34, got ? 0.5f : 1); text(S_(d), X + 5, Y + 4, 12, now ? GOLD : SOFT); if (got) text("OK", X + 53, Y + 4, 11, GREEN, 2); if (now) frame(X, Y, 58, ch - 3, GOLD); }
            panel(450, 74, 176, 366, CELL); bool ok = last != td; text("Prêmio de hoje", 538, 82, 14, WHITE, 1); if (n) { int ix = ok ? s.st.attendanceDay % n : (s.st.attendanceDay + n - 1) % n; auto& a = s.attendance[ix]; panel(502, 104, 72, 72, SLOT); icon(a.itemId, 508, 110, 60, ok ? 1 : 0.5f); para(itemName(a.itemId) + " x" + S_(std::max(1, a.count)), 458, 184, 160, 12, CYAN, 3); } button(ok ? "Receber" : "Recebido", 468, 236, 140, 30, GOLDB, ID_BTN, ok);
            int pr = s.monthPresences(y, m), need = (int)s.est("month_days"); bool mt = s.st.attBonus.count((y * 12 + m) * 2); text("Prêmio mensal", 538, 296, 14, WHITE, 1); bar(462, 318, 152, 16, (float)pr / need, hx(0x59d640), S_(pr) + " / " + S_(mt ? len : need) + " dias"); para(mt ? "Mensal recebido. Falta o de presença perfeita." : "Prêmio por " + S_(need) + " dias no mês e outro por presença perfeita.", 458, 342, 160, 11, DIM, 4); button("Prêmio mensal", 468, 400, 140, 28, INDIGO, ID_BTN + 1, pr >= (mt ? len : need));
            hints(K(B_OK) + ": receber   " + K(B_X) + ": prêmio mensal   Esq./Dir.: mês   " + nav, 320, 456, 600); }
        else if (tab == 1) { auto* nx = gSys.nextGrowth(); g[0].draw([&](int i, float x, float y, bool on) { auto& q = gSys.growth[i]; int c, n; SU.growthProg(q, c, n); bool dn = SU.growthDone(q), cur = nx && nx->id == q.id, rd = cur && c >= n; panel(x, y + 1, 602, 44, on ? ROWON : ROW); text(S_(i + 1), x + 20, y + 16, 14, dn ? DIM : GOLD, 1); text(SU.growthName(q), x + 44, y + 7, 13, dn ? DIM : WHITE); if (cur) bar(x + 44, y + 25, 200, 13, (float)c / n, hx(0x59d640), S_(std::min(c, n)) + " / " + S_(n)); else text(dn ? "Concluída" : "Conclua a anterior", x + 44, y + 25, 12, dn ? GREEN : DIM); text("VP " + S_(q.vp), x + 330, y + 16, 13, GOLD, 1); panel(x + 376, y + 4, 38, 38, SLOT); icon(q.itemId, x + 379, y + 7, 32, dn ? 0.5f : 1); text(itemName(q.itemId) + " x" + S_(std::max(1, q.count)), x + 420, y + 16, 12, SOFT, 0, 112); text(dn ? "Recebida" : rd ? "Receber!" : cur ? "Em andamento" : "", x + 594, y + 28, 11, rd ? GREEN : DIM, 2); if (on) frame(x, y + 1, 602, 44, GOLD); });
            hints(K(B_OK) + ": receber   L2/R2: página   " + nav, 320, 456, 600); }
        else { text("Dias de presença: " + S_(gSys.st.attendanceDay), 320, 78, 16, GOLD, 1); text("No jogo online o VIP era comprado. Aqui ele é liberado com dias de presença.", 320, 102, 12, DIM, 1); g[1].draw([&](int i, float x, float y, bool on) { auto& q = gSys.vip[i]; int nd = gSys.vipNeed(i); bool got = gSys.st.vipClaimed.count(i), rd = !got && gSys.st.attendanceDay >= nd; panel(x, y + 1, 602, 52, on ? ROWON : ROW); text("Semana " + S_(q.key), x + 14, y + 19, 14, GOLD); panel(x + 110, y + 5, 44, 44, SLOT); icon(q.itemId, x + 114, y + 9, 36, got ? 0.5f : 1); text(itemName(q.itemId) + " x" + S_(q.count), x + 164, y + 9, 13, WHITE, 0, 300); bar(x + 164, y + 29, 240, 14, (float)gSys.st.attendanceDay / std::max(1, nd), hx(0x59d640), S_(std::min(nd, gSys.st.attendanceDay)) + " / " + S_(nd)); text(got ? "Recebido" : rd ? "Receber!" : "Bloqueado", x + 590, y + 19, 13, rd ? GREEN : DIM, 2); if (on) frame(x, y + 1, 602, 52, GOLD); }); hints(K(B_OK) + ": receber   " + nav, 320, 456, 600); } }
};

// ======================================================================== Desmanchar
struct Breakup : Screen {
    Grid g; std::vector<int> L; std::set<int> p; void build() { L = SU.breakList(); L.erase(std::remove_if(L.begin(), L.end(), [](int i) { return !mineItem(i); }), L.end()); std::set<int> q; for (int i : p) if (invCount(i)) q.insert(i); p = q; } void enter(const std::string&) override { p.clear(); build(); } void layout() { g.set((int)L.size(), 7, 14, 74, 350, 370, 50); }
    void key(MenuIn& in) override { layout(); if (in.l1 || in.r1) { res = "forja"; sfx("ui_move"); return; } g.key(in); if (in.ok && g.n) mark(g.sel); if (in.x) go(); }
    void mark(int i) { if (itemlock::block(L[i])) { say("", false); return; } if (!p.erase(L[i])) p.insert(L[i]); sfx("ui_move"); }   // [telas]
    void go() { if (p.empty()) { say("Marque os itens com " + K(B_OK), false); return; } if (!sure("brk", "Desmanchar " + S_(p.size()) + " item(ns)")) return; int n = 0; for (int id : p) n += gSys.forgeBreakup(id, 1, inventory).ok; say("Itens desmanchados: " + S_(n), n > 0); saveGame(); build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i == ID_BTN) go(); else if (i == ID_TAB) res = "forja"; else if (i >= 0 && i < g.n) mark(i); } void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Criação"); tabs({"Criar", "Desmanchar"}, 1, 10, 38, 380); panel(8, 68, 372, 380, INSET); g.draw([&](int i, float x, float y, bool on) { int id = L[i]; bool k = p.count(id); panel(x + 1, y + 1, 48, 48, k ? ROWON : CELL); icon(id, x + 5, y + 5, 40); if (itemlock::on(id)) lockIcon(x + 36, y + 3, 14); text(S_(invCount(id)), x + 46, y + 36, 11, WHITE, 2); if (k) { box(x + 2, y + 2, 16, 14, hx(0xc08a1e)); text("X", x + 10, y + 3, 11, WHITE, 1); } if (on) frame(x, y, 50, 50, GOLD); }); if (!g.n) para("Nenhum item que possa ser desmanchado.", 90, 220, 220, 14, DIM);
        panel(384, 38, 248, 410, INSET); panel(386, 40, 244, 24, HEAD); text("Materiais obtidos", 508, 45, 14, WHITE, 1); if (g.n) text(itemName(L[g.sel]), 508, 72, 13, CYAN, 1, 236); std::map<int, int> y; if (p.empty() && g.n) for (auto& m : gSys.breakupYield(L[g.sel])) y[m.first] += m.second; for (int id : p) for (auto& m : gSys.breakupYield(id)) y[m.first] += m.second; float Y = 96; for (auto& m : y) { if (Y > 360) break; panel(390, Y, 236, 34, ROW); icon(m.first, 394, Y + 3, 28); text(itemName(m.first), 428, Y + 11, 12, WHITE, 0, 150); text("x" + S_(m.second), 618, Y + 11, 13, GREEN, 2); Y += 36; }
        text(S_(p.size()) + " marcado(s)", 508, 392, 12, SOFT, 1); button("Desmanchar", 448, 410, 120, 28, GOLDB, ID_BTN, !p.empty()); hints(K(B_OK) + ": marcar   " + K(B_X) + ": desmanchar   L1/R1: criar   " + K(B_BACK) + ": voltar", 320, 456, 600); }
};
