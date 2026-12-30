// modern_ui6.h - Criar Sala, calendario de presenca, escolha e desenho dos emotes; incluido DENTRO de namespace nui (modern_ui.h).
static Tex mart(const std::string& n) { static std::map<std::string, Tex> m; auto i = m.find(n); if (i != m.end()) return i->second; std::string p = gRoot + "/uimenu/" + n + ".tex"; Tex t; if (exists(p)) t = loadTex(p); return m[n] = t; }

// ======================================================================== Emotes (EmoticonList.stg, 55 quadros/s)
struct EmoDef { int id; float size; bool dir; std::vector<std::pair<int, int>> fr; int len = 0; };
static std::vector<EmoDef>& emoDefs() { static std::vector<EmoDef> v; static bool ok = false; if (ok) return v; ok = true;
    if (FILE* f = fopen((gRoot + "/uimenu/emotes.txt").c_str(), "r")) { EmoDef d; int n, k; while (fscanf(f, " emote %d %f %d %d", &d.id, &d.size, &k, &n) == 4) { d.dir = k; d.fr.clear(); d.len = 0; for (int a, b; n > 0 && fscanf(f, "%d %d", &a, &b) == 2; n--) { d.fr.push_back({a & 3, b}); d.len += b; } v.push_back(d); } fclose(f); } return v; }
static const EmoDef* emoDef(int id) { for (auto& d : emoDefs()) if (d.id == id) return &d; return nullptr; }
static float emoteDur(int id) { auto* d = emoDef(id); return d ? d->len / 55.f : 0; }
static void emoteSeq(int id, float x, float y, float w, float h, float t, bool flip = false) {   // quadro certo da sequencia; t < 0 = parado no primeiro
    auto* d = emoDef(id); Tex a = art("emo" + S_(id)); if (!d || !a.id || d->fr.empty()) return; int k = d->fr[0].first; if (t >= 0) { int q = int(t * 55) % std::max(1, d->len); for (auto& f : d->fr) { k = f.first; if ((q -= f.second) < 0) break; } }
    float u = (k % 2) * 0.5f, v = (k / 2) * 0.5f; quadUV(a.id, x, H - y - h, w, h, flip ? u + 0.5f : u, v, flip ? -0.5f : 0.5f, 0.5f); }
static void balloon(float x, float y, float w, float h, bool flip) { Tex b = mart("balao"); if (b.id) quadUV(b.id, x, H - y - h, w, h, flip ? 1 : 0, 0, flip ? -1 : 1, 1); }
static void emoteStage(int id, float cx, float cy, bool left, float z, float t) {   // balao 80x80 deslocado (-2,-15) e figura 50x50, vezes o tamanho do emote (1 u = 320 px)
    auto* d = emoDef(id); if (!d) return; float k = d->size * 320 * z, b = 80 * k, s = 50 * k; beginFlat(); balloon(cx + (left ? 2 : -2) * k - b / 2, cy + 15 * k - b / 2, b, b, left); emoteSeq(id, cx - s / 2, cy - s / 2, s, s, t, left && d->dir); }
struct EmoteSel : Screen {   // ui_emoticon_select: 349x362, 8 colunas x 7 linhas de 40 px a cada 42; so o focado anima
    Grid g; float ft = 0; int os = -1;
    void layout() { g.set((int)emoDefs().size(), 8, 153, 64, 336, 294, 42); }
    void enter(const std::string&) override { layout(); for (int i = 0; i < g.n; i++) if (emoDefs()[i].id == gEmote) g.sel = i; os = -1; }
    void pick() { if (!g.n) return; gEmote = emoDefs()[g.sel].id; gEmoteT = emoteDur(gEmote); saveGame(); sfx("ui_ok"); res = "back"; }
    void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) pick(); if (in.x) { gEmote = 0; gEmoteT = 0; saveGame(); say("Emote removido", true); } }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i >= 0 && i < g.n) { g.sel = i; pick(); } }
    void tick(float dt) override { layout(); g.ease(dt); ft += dt; if (os != g.sel) { os = g.sel; ft = 0; } }
    void draw() override { layout(); panel(146, 36, 358, 362, WIN); text("Emotes", 325, 42, 15, WHITE, 1); panel(480, 40, 19, 19, CELL); text("X", 489, 43, 12, SOFT, 1); hot(480, 40, 19, 19, ID_X);
        g.draw([&](int i, float x, float y, bool on) { int id = emoDefs()[i].id; panel(x + 1, y + 1, 40, 40, on ? ROWON : SLOT); balloon(x + 1, y + 9, 40, 40, false); emoteSeq(id, x + 8, y + 7, 27, 27, on ? ft : -1); if (id == gEmote) spr("mission_04", 268, 47, 30, 30, x + 28, y + 28, 12, 12); if (on) frame(x, y, 42, 42, GOLD); });
        hints(K(B_OK) + ": usar   " + K(B_X) + ": remover   " + K(B_BACK) + ": voltar", 325, 372, 340); }
};

// ======================================================================== Criar Sala (ui_dungeon_room_list_dlg_s6; medidas do video)
struct RoomCreate : Room {
    RoomCreate() { dim = true; }
    std::string autoRes() override { return "sala_dungeon"; }
    void make() { sfx("ui_ok"); res = "sala_dungeon"; } void fast() { sfx("ui_ok"); res = "loading_dungeon"; }
    void key(MenuIn& in) override { if (novos()) return; if ((in.up || in.left) && c) diff(c - 1); else if ((in.down || in.right) && c < 2) diff(c + 1); if (in.ok) make(); else if (in.x) fast(); }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 3) diff(i - ID_TAB); else if (i == ID_BTN) make(); else if (i == ID_BTN + 1) fast(); }
    void draw() override {
        static const char* DN[] = {"Normal", "Difícil", "Expert"}; const float X = 90, Y = 120, Hh = 236; int rid = dungId(pickedDungeon);
        panel(X + 158, Y + 2, 302, Hh - 4, WIN); panel(X, Y, 160, Hh, NAVY); frame(X, Y, 160, Hh, hx(0x9fc0dc), 2); text(nm, X + 80, Y + 8, 13, WHITE, 1, 148);
        Tex a = art("room_" + S_(rid)); box(X + 9, Y + 27, 142, 78, hx(0xd8dfe8)); if (a.id) img(a, X + 10, Y + 28, 140, 76); else box(X + 10, Y + 28, 140, 76, hx(0x1a2844));
        if (best.second >= 0) { seal(best.second, X + 13, Y + 83, 18); textO("Rank", X + 33, Y + 88, 10); } textO("Grupo : 1 ~ 1", X + 147, Y + 76, 10, WHITE, 2); textO("Nv : " + S_(lv), X + 147, Y + 90, 10, plLevel < lv ? hx(0xff8a7a) : WHITE, 2);
        spr("dungeon_room_text01", 2, 29, 14, 14, X + 10, Y + 111, 9, 9); text("Configuração de Dificuldade", X + 22, Y + 110, 11, WHITE, 0, 130);
        for (int i = 0; i < 3; i++) { float y = Y + 126 + 23 * i; bool on = i == c; panel(X + 14, y, 132, 20, on ? BSTL : STEELD); text(DN[i], X + 80, y + 4, 12, on ? WHITE : SOFT, 1, 100); if (on) spr("mission_04", 268, 47, 30, 30, X + 128, y - 3, 16, 16); hot(X + 14, y, 132, 20, ID_TAB + i); }
        for (int i = 0; i < 4; i++) { panel(X + 14 + 34 * i, Y + 199, 30, 30, SLOT); if (i < (int)dr.size()) icon(dr[i], X + 16 + 34 * i, Y + 201, 26); }
        text(DN[c], X + 172, Y + 28, 12, WHITE); panel(X + 436, Y + 7, 17, 17, CELL); text("X", X + 444, Y + 9, 12, SOFT, 1); hot(X + 436, Y + 7, 17, 17, ID_X); panel(X + 166, Y + 44, 286, 158, INSET); for (int i = 0; i < 8; i++) panel(X + 169, Y + 47 + 19 * i, 280, 18, LIST);
        btn("Entrada Rápida", X + 268, Y + 208, 92, 20, K_STEEL, ID_BTN + 1, true, 12); btn("Criar Sala", X + 364, Y + 208, 88, 20, K_SKY, ID_BTN, true, 12);
        box(120, 361, 400, 18, hx(0x15181f), 0.85f); hints("Dir.: dificuldade   " + K(B_OK) + ": criar sala   " + K(B_X) + ": entrada rápida   " + K(B_BACK) + ": voltar", 320, 366, 560); }
};

// ======================================================================== Registro de Presenca (ui_attendance_calendar, escala 0,7)
struct Attendance : Screen {
    int off = 0, sel = 0; float stamp = -1;
    static constexpr float k = 0.7f, OX = 92, OY = 54;
    static void nxy(const char* at, float u, float v, float cw, float ch, float mw, float mh, float x, float y, float w, float h) {   // 9 fatias com canto retangular, em pixels do layout
        Tex t = atl(at); float us[4] = {u, u + cw, u + cw + mw, 0}, vs[4] = {v, v + ch, v + ch + mh, 0}, sw[3] = {cw, mw, cw}, sh[3] = {ch, mh, ch}, xs[4] = {x, x + cw, x + w - cw, x + w}, ys[4] = {y, y + ch, y + h - ch, y + h};
        for (int j = 0; j < 3; j++) for (int i = 0; i < 3; i++) { float X0 = roundf(OX + xs[i] * k), X1 = roundf(OX + xs[i + 1] * k), Y0 = roundf(OY + ys[j] * k), Y1 = roundf(OY + ys[j + 1] * k); sprt(t, us[i], vs[j], sw[i], sh[j], X0, Y0, X1 - X0, Y1 - Y0, WHITE, 1, 0.3f); } }
    static void p(const char* at, float u, float v, float w, float h, float x, float y, float s = 1) { spr(at, u, v, w, h, OX + x * k, OY + y * k, w * k * s, h * k * s); }
    void ym(int& y, int& m) { int d; gSys.civil(gSys.today(), y, m, d); int q = y * 12 + m - 1 + off; y = q / 12; m = q % 12 + 1; }
    int len() { int y, m; ym(y, m); return gSys.monthLen(y, m); }
    void enter(const std::string&) override { off = 0; int y, m, d; gSys.civil(gSys.today(), y, m, d); sel = d - 1; stamp = -1; }
    std::string autoRes() override { return "back"; }
    void take() { off = 0; int y, m, d; gSys.civil(gSys.today(), y, m, d); sel = d - 1; sys([&] { return gSys.claimAttendance(inventory); }, "stage_clear"); }
    void bonus() { int y, m; ym(y, m); bool full = gSys.monthPresences(y, m) >= gSys.monthLen(y, m); if (sys([&] { return gSys.attendanceMonth(y, m, full && gSys.st.attBonus.count((y * 12 + m) * 2), inventory); }, "stage_clear").ok) stamp = 0; }
    void key(MenuIn& in) override { int o = sel, n = len(); if (in.l1 || in.r1) { res = in.r1 ? "=growth" : "=vip"; sfx("ui_move"); return; } if (in.left && sel) sel--; if (in.right && sel < n - 1) sel++; if (in.up && sel >= 7) sel -= 7; if (in.down && sel + 7 < n) sel += 7; if (in.l2) { off = std::max(-24, off - 1); o = -1; } if (in.r2 && off) { off++; o = -1; } sel = std::min(sel, len() - 1); if (o != sel) sfx("ui_move"); if (in.ok) take(); if (in.x) bonus(); }
    void hover(int i) override { if (i >= 0 && i < len()) sel = i; } void click(int i) override { if (i == ID_BTN + 1) bonus(); else if (i >= 0 && i < 31) take(); }
    void tick(float dt) override { if (stamp >= 0 && (stamp += dt) > 2) stamp = -1; }
    void draw() override {
        auto& s = gSys; int y, m; ym(y, m); long long d0 = s.daysFromCivil(y, m, 1), td = s.today(), last = s.st.attendanceLastDay, nx = last >= td ? last + 1 : td; int o = (int)((d0 + 4) % 7), ln = s.monthLen(y, m), n = (int)s.attendance.size(), need = (int)s.est("month_days"), pr = s.monthPresences(y, m); bool mt = s.st.attBonus.count((y * 12 + m) * 2), can = pr >= (mt ? ln : need);
        nxy("ui_game34", 200, 361, 74, 72, 2, 3, -2, -71, 468, 650); nxy("ui_attendance", 432, 2, 38, 159, 2, 2, 10, 47, 443, 486); nxy("ui_forge00", 82, 188, 10, 10, 139, 9, 31, 0, 407, 49);
        { float w = 171 * k; spr("ui_attendance_text", 1, 4, 171, 23, OX + 232 * k - w / 2, OY - 34, w, 23 * k); }
        spr("dungeon_n", 415, 287, 18, 18, OX + 435 * k, OY - 56 * k, 15, 15); hot(OX + 432 * k, OY - 59 * k, 19, 19, ID_X);
        static const char* mn[] = {"Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho", "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"}; static const char* dn[] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb"};
        text(std::string(mn[m - 1]) + " de " + S_(y), OX + 235 * k, OY + 11, 15, WHITE, 1); static const float mv[12][2] = {{360, 2}, {358, 49}, {358, 90}, {358, 136}, {358, 178}, {358, 219}, {358, 261}, {358, 305}, {360, 349}, {360, 391}, {360, 432}, {360, 473}};
        spr("ui_game14", mv[m - 1][0], mv[m - 1][1], 50, m == 12 ? 38 : 40, OX + 24 * k, OY + 52 * k, 54 * k, 44 * k);
        nxy("ui_attendance", 6, 115, 4, 4, 97, 15, 181, 66, 123, 23); text(S_(pr) + " / " + S_(mt ? ln : need) + " dias", OX + 242 * k, OY + 69 * k, 11, WHITE, 1); p("ui_calendar", 236, 142, 18, 19, 317, 68); nxy("ui_attendance", 6, 115, 4, 4, 97, 15, 339, 66, 99, 23); text(dots((long)s.st.points), OX + 433 * k, OY + 69 * k, 11, WHITE, 2);
        for (int i = 0; i < 7; i++) text(dn[i], OX + (58.5f + 47.6f * i) * k, OY + 105 * k, 11, i ? SOFT : RED, 1); int rows = (o + ln + 6) / 7;
        for (int r = 0; r < rows; r++) { int c0 = 0, ct = 0; for (int i = 0; i < 7; i++) { int d = r * 7 + i - o; if (d < 0 || d >= ln) continue; ct++; c0 += s.st.attDays.count(d0 + d) > 0; } float Y = 133 + 62.f * r; bool full = ct == c0; p("ui_attendance", full ? 205 : 145, 1, 59, 62, 371, Y); text(S_(c0) + "/" + S_(ct), OX + 400 * k, OY + (Y + 3) * k, 11, full ? GOLD : DIM, 1); if (full) p("ui_attendance", 183, 71, 39, 41, 381, Y + 20); }
        float tx = 0, ty = 0; int ti = 0, tn = 0; bool tg = false;
        for (int d = 0; d < ln; d++) { int q = o + d; float X = 35 + 47.6f * (q % 7), Y = 133 + 62.f * (q / 7); long long day = d0 + d; auto a = s.st.attDays.find(day); bool got = a != s.st.attDays.end(), now = day == td; int it = -1; if (n) { if (got) it = a->second % n; else if (day >= nx) it = (int)((s.st.attendanceDay + (day - nx)) % n); }
            p("ui_attendance", now ? 97 : day < td ? 1 : 49, 1, 47, 62, X, Y); float x = OX + X * k, yy = OY + Y * k; if (it >= 0 && !got) icon(s.attendance[it].itemId, x + 5, yy + 17, 23); text(S_(d + 1), x + 23.5f * k, yy + 2, 11, now ? WHITE : q % 7 ? SOFT : RED, 1);
            if (got) p("ui_attendance", 5, 69, 33, 34, X + 7, Y + 23); else if (day < td) p("ui_attendance", 87, 73, 24, 26, X + 12, Y + 27); else if (now && last != td) p("ui_attendance_text", 206, 212, 45, 23, X + 1, Y + 37);
            if (d == sel) { frame(x - 1, yy - 1, 35, 45, GOLD); tx = x; ty = yy; if (it >= 0) { ti = s.attendance[it].itemId; tn = s.attendance[it].count; tg = got; } } hot(x, yy, 33, 43, d); }
        spr("ui_attendance_text", 2, can ? 101 : 179, 103, 24, OX + 183 * k, OY + 541 * k, 103 * k * 1.1f, 24 * k * 1.1f); hot(OX + 183 * k, OY + 541 * k, 80, 19, ID_BTN + 1);
        if (stamp >= 0) { float z = 1; sprt(atl("ui_attendance_text"), 179, 299, 170, 210, OX + 143 * k, OY + 175 * k, 170 * k * z, 210 * k * z, WHITE, ufx::popAlpha(2 - stamp, 2)); }
        hints(K(B_OK) + ": presença   " + K(B_X) + ": mensal   L2/R2: mês   L1/R1: aba   " + K(B_BACK) + ": voltar", 320, 462, 620);
        if (ti && stamp < 0 && tipOn()) { tipFx = 422; tipFy = 90; itemTip(ti, tx, ty, 34, false, std::string(tg ? "Recebido" : "Prêmio do dia " + S_(sel + 1)) + (tn > 1 ? " x" + S_(tn) : "")); } }
};
