// ui_kit.h - pecas comuns das telas no visual do jogo real (referencia: video do usuario); incluido DENTRO de namespace nui (modern_ui.h).
// Arte: atlas originais em converted/ui e recortes em converted/ui2 (tools/ui3_export.py). Pixels 640x480, y para baixo.
static Tex atl(const char* n) { static std::map<std::string, Tex> m; auto i = m.find(n); if (i != m.end()) return i->second; std::string p = gRoot + "/ui/" + n + ".tex"; Tex t; if (exists(p)) t = loadTex(p); return m[n] = t; }
static void sprt(const Tex& t, float u, float v, float w, float h, float x, float y, float sw, float sh, Col c = WHITE, float a = 1, float in = 0.5f) {   // recorte do atlas, com tinta; in = margem em texel
    if (!t.id || sw <= 0 || sh <= 0) return; y = H - y - sh; tela::grid(x, y, sw, sh); float m[16] = {2 * sw / W, 0, 0, 0, 0, 2 * sh / H, 0, 0, 0, 0, 1, 0, 2 * x / W - 1, 2 * y / H - 1, 0.99f, 1};
    glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, (u + in) / t.w, (v + in) / t.h, (w - 2 * in) / t.w, (h - 2 * in) / t.h); glUniform4f(fTint, c.r, c.g, c.b, a); bindTex(t.id); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
static void spr(const char* at, float u, float v, float w, float h, float x, float y, float sw, float sh, Col c = WHITE, float a = 1) { sprt(atl(at), u, v, w, h, x, y, sw, sh, c, a); }
static void sprFit(const Tex& t, float u, float v, float w, float h, float cx, float cy, float s, Col c = WHITE, float a = 1) { float k = s / fmaxf(w, h); sprt(t, u, v, w, h, cx - w * k / 2, cy - h * k / 2, w * k, h * k, c, a); }
static void nine(const char* at, float u, float v, float w, float h, float c, float x, float y, float dw, float dh, Col k = WHITE, float a = 1, float cd = 0) {   // 9 fatias: canto c (texel) desenhado com cd px
    if (!cd) cd = c; cd = fminf(cd, fminf(dw, dh) / 2); float us[4] = {u, u + c, u + w - c, u + w}, vs[4] = {v, v + c, v + h - c, v + h}, xs[4] = {x, x + cd, x + dw - cd, x + dw}, ys[4] = {y, y + cd, y + dh - cd, y + dh}; Tex t = atl(at);
    for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) sprt(t, us[i], vs[j], us[i + 1] - us[i], vs[j + 1] - vs[j], xs[i], ys[j], xs[i + 1] - xs[i], ys[j + 1] - ys[j], k, a, 0.1f); }
static void grad(float x, float y, float w, float h, Col a, Col b, int n = 0) { if (!n) n = (int)h; for (int i = 0; i < n; i++) { float k = n > 1 ? i / (n - 1.f) : 0, y0 = roundf(y + h * i / n), y1 = roundf(y + h * (i + 1) / n); box(x, y0, w, y1 - y0, {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}); } }
static float textO(const std::string& s, float x, float y, float px, Col c = WHITE, int al = 0, float mw = 0, Col o = hx(0x05070c)) { for (int i = 0; i < 4; i++) text(s, x + (i == 0) - (i == 1), y + (i == 2) - (i == 3), px, o, al, mw); return text(s, x, y, px, c, al, mw); }

enum { K_BLUE, K_GRAY, K_GOLD, K_TEAL, K_SKY, K_PURPLE, K_STEEL };   // botoes do atlas mission_04
static void btn(const std::string& t, float x, float y, float w, float h, int k, int id, bool on = true, float px = 12) {
    static const float U[] = {1, 41, 81, 121}; if (k <= K_TEAL) nine("mission_04", U[k], 395, 39, 39, 6, x, y, w, h, on ? WHITE : hx(0x8a8f98), 1, 5); else panel(x, y, w, h, on ? k == K_SKY ? BSKY : k == K_PURPLE ? BPUR : BSTL : GREY);
    if (k == K_GOLD && on) textO(t, x + w / 2, y + (h - px) / 2, px, WHITE, 1, w - 6, hx(0x8a5a14)); else text(t, x + w / 2, y + (h - px) / 2, px, on ? WHITE : hx(0xa3a9b6), 1, w - 6); hot(x, y, w, h, id); }
static void micon(int k, float x, float y, float h) {   // moedas: 0 GP 1 VP 2 pontos 3 moeda epica
    static const struct { const char* a; float u, v, w, h; } M[] = {{"ninventory_text", 311, 373, 17, 12}, {"gccash_text", 193, 101, 18, 12}, {"ui_calendar", 235, 142, 19, 20}, {"monster_card", 463, 5, 25, 26}}; auto& m = M[k]; spr(m.a, m.u, m.v, m.w, m.h, x, y, h * m.w / m.h, h); }
static int gradeCol(int id) {   // 0 cinza 1 azul 2 laranja 3 roxo: grau do ItemTable.lua (converted/ui2/grades.txt)
    static std::map<int, int> g; static bool ok = false; if (!ok) { ok = true; if (FILE* f = fopen((gRoot + "/ui2/grades.txt").c_str(), "r")) { int a, b; while (fscanf(f, "%d %d", &a, &b) == 2) g[a] = b; fclose(f); } } auto i = g.find(id); return i == g.end() ? 0 : i->second; }
static void lockIcon(float x, float y, float h) { for (int i = 0; i < 4; i++) spr("mission_04", 104, 475, 25, 32, x + (i == 0) - (i == 1), y + (i == 2) - (i == 3), h * 25 / 32, h, hx(0x05070c)); spr("mission_04", 104, 475, 25, 32, x, y, h * 25 / 32, h, hx(0xffd84a)); }   // [telas] cadeado original
static void itemCell(int id, float x, float y, float w, float h, float lum = 1) { panel(x, y, w, h, GR0 + gradeCol(id)); float s = fminf(w, h) - 4; icon(id, x + (w - s) / 2, y + (h - s) / 2, s); if (lum < 1) box(x, y, w, h, hx(0x14141c), 1 - lum); if (itemlock::on(id)) lockIcon(x + w - 11, y + 1, 13); }
static void roundFace(int c, float x, float y, float s, Col k = WHITE) { auto sc = screens.find("mapa_serdin"); if (sc == screens.end()) return; for (auto& e : sc->second.imgs) if (e.var == "char" && e.val == c) { sprt(e.t, e.u, e.v, e.w, e.h, x, y, s, s, k); return; } }
static float totalPower() { return equipStat(&ItemDef::atk) + 1.5f * equipStat(&ItemDef::def) + equipStat(&ItemDef::hp); }
static void rankImg(float x, float y, float h) {   // selo do grau (SS+..): mesma faixa [EST] da tela classica
    float tot = totalPower(); int g = 17 - (tot < 500 ? 0 : std::min(17, (int)(logf(tot / 500) / logf(1.48f)))); auto sc = screens.find("inventario"); if (sc == screens.end()) return;
    for (auto& e : sc->second.imgs) if (e.var == "rank_grau" && e.val == g) { float w = h * e.w / e.h; sprt(e.t, e.u, e.v, e.w, e.h, x - w, y, w, h); return; } }
// icone de categoria (celulas de 26 px do mission_04): coluna, linha
static void cat(int col, int row, float cx, float cy, float s, Col c) { spr("mission_04", 303 + 26 * col, 26.3f * row, 26, 26, cx - s / 2, cy - s / 2, s, s, c); }

// ---- topo: faixa com as dicas de botao (no lugar do relogio do jogo), linha do titulo ou das abas, botao Sair
static void gameTop(const std::string& t, const std::string& hint) {
    grad(0, 42, 640, 411, hx(0xdbe0ea), hx(0xd3dcea), 12); grad(0, 0, 640, 15, hx(0x242e42), hx(0x232d3f)); grad(0, 15, 640, 26, hx(0x33425a), hx(0x1b2940)); box(0, 41, 640, 1, hx(0x141e30));
    { std::string q = padHint(tipHint(hint), false); /* [telas] */ const float mw = 626 - gMeterW; text(q, 634 - gMeterW, 2, textWidth(q, 11) > mw ? 10 : 11, hx(0x9db4d6), 2, mw); } if (tipHas) { panel(526, 18, 64, 20, gTipOn ? BSKY : STEELD); text("Status", 558, 22, 12, WHITE, 1); hot(526, 18, 64, 20, ID_TIPB); } if (!t.empty()) text(t, 8, 18, 18, WHITE);
    panel(594, 18, 42, 20, BSKY); spr("mission_04", 184, 84, 24, 16, 597, 23, 14, 10); text("Sair", 612, 22, 12, WHITE); hot(594, 18, 42, 20, ID_X);
    clubBadge(6, 0, 15); }   // [itens]
static void silverTabs(int n, int cur, float x, float y, float w1, float h, int id, const std::function<void(int, float, float, Col)>& ic, float w0 = 0) {   // abas prateadas arredondadas: clara, atual escura
    for (int i = 0; i < n; i++) { bool on = i == cur; float X = x, u = on ? 158 : 109, w = i || !w0 ? w1 : w0; x += w + 1; spr("mission_04", u, 56, 7, 23, X, y, 6, h); spr("mission_04", u + 7, 56, 9, 23, X + 6, y, w - 12, h); spr("mission_04", u + 15, 56, 7, 23, X + w - 6, y, 6, h); ic(i, X + w / 2, y + h / 2 + 1, on ? WHITE : hx(0x34435a)); hot(X, y, w, h, id + i); } }
static void trapTab(const std::string& t, bool on, float x, float y, float w, float h, int id) { float u = on ? 4 : 55, v = on ? 281 : 213, sh = on ? 32 : 29; spr("mission_04", u, v, 8, sh, x, y, 8, h); spr("mission_04", u + 8, v, 14, sh, x + 8, y, w - 34, h); spr("mission_04", u + 22, v, 26, sh, x + w - 26, y, 26, h); text(t, x + w / 2 - 6, y + (h - 13) / 2 + 1, 13, WHITE, 1, w - 26); hot(x, y, w - 8, h, id); }
static void head(const std::string& t, float x, float y, float w, float h = 18) { panel(x, y, w, h, HDR); spr("dungeon_room_text01", 2, 29, 14, 14, x + 5, y + (h - 9) / 2, 9, 9); text(t, x + 18, y + (h - 13) / 2, 13, WHITE, 0, w - 22); }
static void statusBox(float x, float y, float w, float h) {
    panel(x, y, w, h, BODY); head("Status", x + 1, y + 1, w - 2, 19); rankImg(x + w - 6, y + 2, 17); float at = equipStat(&ItemDef::atk), df = equipStat(&ItemDef::def), hp = equipStat(&ItemDef::hp), p = (h - 24) / 4; box(x + w - 74, y + 22, 72, h - 25, hx(0x3c4c70), 0.45f);
    const char* n[] = {"Ataque Total", "Ataque", "Defesa", "HP"}; float v[] = {at + 1.5f * df + hp, at, df, hp}; for (int i = 0; i < 4; i++) { float Y = y + 23 + p * i; text(n[i], x + 7, Y, 12, i ? WHITE : GOLD); text(dots((long)v[i]), x + w - 7, Y, 12, i ? WHITE : GOLD, 2); } }

// ---- barra inferior do jogo: retrato, nivel, EXP, moedas e 13 atalhos
static const char* BARGO[13] = {"diaria", "inventario", "skilltree", "missoes", "forja", "colecao", "colecao_herois", "", "", "", "loja", "gacha", "sistemas"};
static const char* BARN[13] = {"Planejador", "Inventário", "Árvore de Talentos", "Desafios", "Criação", "Coleção", "Coleção de Heróis", "Guilda", "Chat", "Correio", "Loja", "Baú da Sorte", "Menu"};
static float barX(int i) { return 352.5f + 22.7f * i; }   // centro do atalho
static void gameBar(int cur = -1, int foc = -1) {
    grad(0, 453, 640, 27, hx(0x4e5a70), hx(0x222b3c)); box(0, 453, 640, 1, hx(0x7c8798)); int c = uiVar["char"]; roundFace(c, 3, 455, 23); std::string nv = "Nv." + S_(plLevel) + " "; float w = text(nv, 29, 456, 11, WHITE); text(CHAR_NAME[c], 29 + w, 456, 11, hx(0xe6ecf8), 0, 96 - w);
    float ef = fminf(1.f, plExp / expNeed(plLevel)); char p[16]; snprintf(p, sizeof p, "%.1f%%", ef * 100); text("EXP", 29, 468, 10, WHITE); box(54, 468, 78, 9, hx(0x5a678a)); box(55, 469, 76, 7, hx(0x232d4e)); box(55, 469, 76 * ef, 7, hx(0x3fb6e8)); text(p, 93, 467, 10, WHITE, 1);
    box(141, 457, 1, 19, hx(0x1d2636)); box(338, 457, 1, 19, hx(0x1d2636)); auto cn = [&](int k, float x, float y, const std::string& v) { micon(k, x, y + 1, 10); text(v, x + 18, y, 11, WHITE); }; cn(1, 150, 455, dots(cashCoins)); cn(2, 150, 467, dots((long)gSys.st.points)); cn(0, 238, 455, dots(gpCoins)); cn(3, 238, 467, S_(invCount(gSys.EPIC_COIN)));   // [telas]
    Tex t = art("barra"); for (int i = 0; i < 13; i++) { float cx = barX(i); if (i == cur || i == foc) { grad(cx - 11, 454, 22, 26, hx(0x2c63a8), hx(0x4aa9f0), 6); } bool off = !*BARGO[i]; sprt(t, 22 * i, 0, 22, 22, roundf(cx) - 11, 455, 22, 22, off ? hx(0x8d97a8) : WHITE, 1, 0);
        if (!t.id) { static const char* AB[13] = {"Dia", "Inv", "Tal", "Mis", "Cri", "Col", "Her", "Gui", "Chat", "Cor", "Loja", "Baú", "Menu"}; text(AB[i], cx, 461, 10, off ? hx(0x8d97a8) : WHITE, 1, 22); }   // sem a arte do video
        hot(cx - 11, 454, 22, 26, ID_BAR + i); }
    int show = foc; if (gCurVis > 0) { float mx = gScrX * W / 1024.f, my = gScrY * H / 768.f; if (my > 453) for (int i = 0; i < 13; i++) if (fabsf(mx - barX(i)) < 11) show = i; }
    if (show >= 0) { float tw = textWidth(BARN[show], 12) + 16, x = fmaxf(2, fminf(638 - tw, barX(show) - tw / 2)); box(x, 432, tw, 19, hx(0x15181f), 0.92f); frame(x, 432, tw, 19, hx(0x5b6272), 1); text(BARN[show], x + tw / 2, 435, 12, WHITE, 1); } }
// silhuetas de espaco vazio (ninventory_slot original): coluna, linha
static void ghost(int k, float x, float y, float w, float h, float a = 1) { sprt(art("a_ninventory_slot"), (k % 4) * 102 + 2, (k / 4) * 102 + 2, 98, 98, x, y, w, h, WHITE, a); }
static const int GHOST[N_EQ] = {0, 1, 2, 3, 4, 5, 11, 7, 12, 13, 15, 14, 9, 6, 8, 10, 7};   // elmo cota calca luva bota manto espada | mascara anel colar brinco cinto
static void eqSlot(int i, float x, float y, float w, float h, bool sel, float lum = 1) { int id = equipped[i]; if (id) itemCell(id, x, y, w, h, lum); else ghost(GHOST[i], x, y, w, h); if (sel) frame(x - 1, y - 1, w + 2, h + 2, GOLD); }
