// modern_ui3.h - sala da dungeon e resultado (incluido DENTRO do namespace nui, depois de modern_ui2.h)
static int dungId(const std::string& k) { auto i = dungIds.find(k); return i == dungIds.end() ? -1 : i->second; }
static Tex loadArt(const std::string& k) { return art("load_" + S_(dungId(k))); }
static const char* DIFN[3] = {"Normal", "Difícil", "Expert"}; static const char* RKN[6] = {"D", "C", "B", "A", "S", "SS"};
static Col rankCol(int r) { static const Col c[6] = {hx(0x9aa5c8), hx(0x8fd07a), hx(0x6fc3ff), hx(0xc79bff), hx(0xffc83d), hx(0xff7a2f)}; return c[std::max(0, std::min(5, r))]; }
static std::string mmss(int s) { char b[16]; snprintf(b, sizeof b, "%d:%02d", s / 60, s % 60); return s > 0 ? b : "-"; }
static void banner(const std::string& k, float x, float y, float w, float h) {   // recorte da arte da dungeon, sem o titulo original
    Tex a = loadArt(k); box(x, y, w, h, hx(0x0b1020)); if (a.id) { float uw = 0.62f, vh = uw * 512 / 384 * h / w; quadUV(a.id, x, H - y - h, w, h, 0.36f, 0.42f, uw, std::min(vh, 0.5f)); }
    box(x, y, w, 1, hx(0x8fb4ff)); box(x, y + h - 1, w, 1, hx(0x8fb4ff)); box(x, y, 1, h, hx(0x8fb4ff)); box(x + w - 1, y, 1, h, hx(0x8fb4ff)); }

struct Room : Screen {
    int lv = 1, c = 0; std::string nm; std::pair<int, int> best{0, -1}; std::vector<int> dr;
    std::vector<const MissionDef*> ml; Grid mg; bool inMis = false; int mv = -1, mlv = -1;   // [telas] janela "Desafio": lista da dungeon, com foco proprio
    void misBuild() { dmis::list(dmis::dung(pickedDungeon), ml); mv = misVer; mlv = plLevel; if (ml.empty()) inMis = false; }
    void misOk(int i) { if (i < 0 || i >= (int)ml.size()) return; const MissionDef m = *ml[i]; if (!dmis::ready(m)) { say("Em andamento: " + misGoal(m), false); return; }
        completeMission(m); sfx("stage_clear"); toast("Desafio concluído: " + m.name); saveGame(); misBuild(); mg.sel = 0; if (ml.empty() || !dmis::ready(*ml[0])) inMis = false; }
    bool misKey(MenuIn& in) { if (in.down && !ml.empty()) { if (!inMis) { inMis = true; mg.sel = 0; sfx("ui_move"); } else { MenuIn k{}; k.down = true; mg.key(k); } return true; }
        if (in.up && inMis) { if (!mg.sel) { inMis = false; sfx("ui_move"); } else { MenuIn k{}; k.up = true; mg.key(k); } return true; } if (in.ok && inMis) { misOk(mg.sel); return true; } return false; }
    void tick(float dt) override { if (mv != misVer || mlv != plLevel) misBuild(); mg.ease(dt); }
    void refresh() { best = {0, -1}; std::string k = pickedDungeon; size_t u = k.find_last_of('_'); if (u != std::string::npos) k = k.substr(0, u); auto b = gBest.find(k + ":" + S_(uiVar["diff"])); if (b != gBest.end()) best = b->second;
        dr.clear(); for (int id : dropTab(pickedDungeon, uiVar["diff"]).ids) if (itemDb.count(id) && itemDb[id].icon.id && dr.size() < 14) dr.push_back(id); }
    void enter(const std::string&) override { lv = 1; nm = dungId(pickedDungeon) >= 0 ? dungName[dungId(pickedDungeon)] : pretty(pickedDungeon); for (auto& h : heroDung) if (h.second == pickedDungeon) lv = h.first; if (auto* q = modes::cruzOf(pickedDungeon)) lv = q->lv;   /* [modos] */
        if (FILE* f = fopen((gRoot + "/stages/dungeons.txt").c_str(), "r")) { static char l[4096]; while (fgets(l, sizeof l, f)) if (strstr(l, (" " + pickedDungeon + " ").c_str())) if (const char* q = strstr(l, " lv=")) lv = std::max(lv, atoi(q + 4)); fclose(f); } c = std::max(0, std::min(2, uiVar["diff"])); refresh(); inMis = false; mg.sel = 0; misBuild(); }
    bool novos() { if (t < 0.35f) return false; int d = dmis::dung(pickedDungeon); if (!dmis::first(d)) return false; Missions::novo() = d; sfx("ui_ok"); res = "missoes"; return true; }   // [desafios] primeira entrada no mapa
    std::string autoRes() override { return "loading_dungeon"; }
    void go() { sfx("ui_ok"); res = "loading_dungeon"; }
    void diff(int d) { c = uiVar["diff"] = d; sfx("ui_move"); refresh(); }
    void key(MenuIn& in) override { if (novos()) return; if (misKey(in)) return; if (in.left && c) diff(c - 1); else if (in.right && c < 2) diff(c + 1); if (in.ok) go(); else if (in.x) { sfx("ui_ok"); res = "inventario"; } else if (in.l1) { sfx("ui_ok"); res = "skilltree"; } else if (in.r1) { sfx("ui_ok"); res = "missoes"; } }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 3) diff(i - ID_TAB); else if (i == ID_BTN) go(); else if (i == ID_BTN + 1) res = "inventario"; else if (i == ID_BTN + 2) res = "back"; else if (i == ID_BTN + 3) res = "missoes"; else if (i >= 0 && i < (int)ml.size()) misOk(i); }
    static void seal(int r, float x, float y, float s) { /* [ritmo] 0..7 = F..SS; F e E so existem no atlas de letras da fase */ if (r < 2) { static Tex rk = loadTex(gRoot + "/hudx/rank.tex"); if (rk.id) sprt(rk, 3, r * 88 + 3, 119, 83, x - s * 0.15f, y, s * 1.3f, s * 0.91f); return; } r -= 2; static const int v[] = {2, 66, 130, 194, 258, 322}; spr("dungeon_room01", 369, v[std::max(0, std::min(5, r))], 30, 31, x, y, s, s); }
    Room() { dim = false; }
    void draw() override {
        gameTop("", inMis ? "Cima/Baixo: escolher   " + K(B_OK) + ": receber a recompensa   " + K(B_BACK) + ": voltar" : std::string(ml.empty() ? "" : "Baixo: desafios   ") + "Esq./Dir.: dificuldade   " + K(B_OK) + ": iniciar   " + K(B_X) + ": inventário   L1: talentos   R1: desafios   " + K(B_BACK) + ": voltar"); panel(13, 18, 300, 20, HDR); text(nm, 24, 21, 13, WHITE, 0, 190); text("Jogo solo", 304, 22, 11, SOFT, 2);
        panel(13, 45, 435, 405, FRM); for (int k = 0; k < 4; k++) { float x = 17 + 214 * (k % 2), y = 49 + 154 * (k / 2); spr("dungeon_room01", 4, k ? 257 : 5, 336, 241, x, y, 212, 152); if (k) { spr("dungeon_room00", 228, 400, 111, 111, x + 84, y + 44, 44, 44, WHITE, 0.75f); spr("dungeon_room_text02", 40, 411, 100, 25, x + 62, y + 104, 88, 20); } }
        int c = uiVar["char"]; box(20, 52, 206, 29, hx(0x22344e), 0.9f); face(c, 22, 53, 27); frame(22, 53, 27, 27, hx(0xf0a030), 1); text("Nv." + S_(plLevel), 54, 54, 12, hx(0x9fe85a)); text(std::string(CHAR_NAME[c]) + "  -  " + jobName(c, uiVar["job"]), 54, 67, 12, WHITE, 0, 168);
        doll(56, 74, 128, 124, t); if (activePet && gDrawPet) { gDrawPet(activePet, 142, 124, 56, 70, t); beginFlat(); } spr("dungeon_room_text01", 441, 111, 69, 82, 21, 84, 30, 36); auto qs = quickSlots(); for (int i = 0; i < 5; i++) { panel(203, 86 + 22 * i, 21, 21, SLOT); if (i < (int)qs.size()) icon(qs[i], 204, 87 + 22 * i, 19); }
        panel(17, 357, 427, 89, LIST); float y = 363; auto ln = [&](const std::string& a, Col k, const std::string& b = "", Col q = WHITE) { text(a, 25, y, 12, k); if (!b.empty()) text(b, 25 + textWidth(a, 12) + 4, y, 12, q, 0, 300); y += 16; };
        ln("[Classe]", hx(0xffe14a), jobName(c, uiVar["job"])); ln("[Ataque Total]", hx(0xffe14a), dots((long)totalPower())); ln("[Melhor tempo]", hx(0xffe14a), mmss(best.first)); ln("[Mascote]", hx(0xffe14a), activePet ? "acompanha você na missão" : "nenhum: escolha em Coleção"); if (modes::find(pickedDungeon)) ln("[Recorde]", hx(0x7fd8ff), modes::recText(pickedDungeon)); else   /* [modos] */
        ln("[Dica]", hx(0x7fd8ff), "a dificuldade maior melhora EXP, GP e itens", SOFT);
        panel(454, 45, 173, 124, FRM); int rid = dungId(pickedDungeon); Tex a = art("room_" + S_(rid)); if (a.id) img(a, 458, 49, 165, 90); else { box(458, 49, 165, 90, hx(0x1a2844)); text(nm, 616, 60, 14, WHITE, 2, 150); }
        if (best.second >= 0) { seal(best.second, 462, 114, 22); textO("Rank", 486, 119, 12); } textO("Grupo : 1 ~ 1", 617, 106, 11, WHITE, 2); textO("Nv : " + S_(lv), 617, 120, 11, plLevel < lv ? hx(0xff8a7a) : WHITE, 2);
        btn("Alterar Missão", 458, 143, 84, 21, K_STEEL, ID_BTN + 2, true, 11); btn("Desafios", 545, 143, 78, 21, K_BLUE, ID_BTN + 3, true, 11);
        panel(454, 172, 173, 233, FRM); box(457, 175, 167, 117, hx(0x3c4c69)); box(457, 294, 167, 108, hx(0x3c4c69)); auto hd = [&](const char* n, float Y) { grad(457, Y, 167, 20, hx(0x6a7cac), hx(0x5a6c9c), 4); spr("dungeon_room_text01", 2, 29, 14, 14, 462, Y + 5, 10, 10); text(n, 477, Y + 4, 12, WHITE); }; hd("Itens Raros", 175); hd("Desafio", 294);
        for (int i = 0; i < 10; i++) { float X = 459 + 33 * (i % 5), Y = 197 + 32 * (i / 5); panel(X, Y, 31, 30, LIST); if (i < (int)dr.size()) icon(dr[i], X + 2, Y + 1, 27); }
        for (int i = 0; i < 3; i++) { float X = 459 + 55 * i; panel(X, 264, 53, 23, i == c_() ? BSKY : STEELD); text(DIFN[i], X + 26, 269, 12, i == c_() ? WHITE : hx(0xb8c6de), 1); if (i == c_()) spr("dungeon_room00", 246, 30, 30, 30, X + 38, 256, 18, 18); hot(X, 264, 53, 23, ID_TAB + i); }
        mg.set((int)ml.size(), 1, 460, 317, 150, 84, 28); if (inMis) frame(456, 293, 169, 110, GOLD, 2);   // [telas] so as missoes desta dungeon
        mg.draw([&](int i, float X, float Y, bool on) { const MissionDef& m = *ml[i]; bool rd = dmis::ready(m), f = on && inMis; panel(X, Y, 150, 26, f ? ROWON : LIST); text(m.name, X + 5, Y + 2, 11, rd ? GREEN : m.mode == rid ? hx(0xffe45e) : WHITE, 0, 141); text(rd ? "Pronto: receber" : misGoal(m), X + 5, Y + 14, 10, rd ? GREEN : SOFT, 0, 103); text(misProgTxt(m), X + 146, Y + 13, 11, rd ? GREEN : GOLD, 2); });
        if (ml.empty()) spr("dungeon_room_text01", 3, 205, 178, 32, 470, 340, 142, 24); panel(596, 297, 24, 14, HDR); text(S_(ml.size()), 608, 299, 11, hx(0x8fe0ff), 1);
        btn("Iniciar", 454, 409, 106, 40, K_GOLD, ID_BTN, true, 17); btn("Inventário", 563, 409, 64, 40, K_BLUE, ID_BTN + 1, true, 12); gameBar(); }
    int c_() { return this->c; }
};

struct Result : Screen {
    flow::Result fl; float lt = 0;   // [ritmo] ordem dos numeros
    void enter(const std::string&) override { if (const char* q = getenv("GCTEST_RESF")) fl.f = (float)atof(q); if (getenv("GCTEST_WINDOW") && !gRes.time) { gRes = {71, 64, 5, 6, 1, false, true}; lastCash = 420; uiNum["pontos"] = 7182; uiNum["exp"] = 255; uiNum["gp"] = 1625; } }
    std::string autoRes() override { return fl.done() ? "mapa_mundi" : ""; }
    void key(MenuIn& in) override { if (t < 0.3f) return; if (!fl.done() && (in.ok || in.x)) { fl.skip(); return; } if (in.ok) { sfx("ui_ok"); res = "mapa_mundi"; } else if (in.x) { sfx("ui_ok"); res = "loading_dungeon"; } }
    void click(int i) override { if (i == ID_BTN) res = "mapa_mundi"; else if (i == ID_BTN + 1) res = "loading_dungeon"; }
    void draw() override {
        if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); else { Tex a = loadArt(pickedDungeon); if (a.id) quadUV(a.id, 0, 0, W, H, 0, 0, 1, 1); }
        fl.step(fmaxf(0, fminf(0.1f, t - lt))); if (lt <= 0) sfx("result_pop"); lt = t > 0 ? t : 1e-4f; float k = fminf(1, t * 4), X = 640 - 246 * (k * (2 - k)); box(X, 56, 238, 352, hx(0x0b1c26), 0.88f); frame(X, 56, 238, 352, hx(0x3c5a6c), 1); textO("RESULTADO", X + 119, 65, 20, WHITE, 1, 0, hx(0x24506a)); int id = dungId(pickedDungeon); if (id >= 0) text(dungName[id], X + 119, 88, 11, hx(0x9fc4d8), 1, 220);
        auto row = [&](const char* n, float y, float h) { box(X + 5, y, 228, h, hx(0x16303e), 0.95f); frame(X + 5, y, 228, h, hx(0x2c4a5a), 1); para(n, X + 12, y + h / 2 - (strchr(n, '\n') ? 14 : 6), 84, 12, hx(0xdceefa)); };
        auto num = [&](const std::string& v, float y, Col c = hx(0xffd21e), float px = 17) { textO(v, X + 226, y, px, c, 2); }; auto blk = [&](const char* n, float y) { box(X + 94, y, 134, 20, hx(0x07121a)); textO(n, X + 98, y + 4, 12, WHITE, 0, 0, hx(0x1a3ab8)); };
        int df = std::max(0, std::min(2, gRes.diff)), r = std::max(0, std::min(7, gRes.rank)); row("Dificuldade", 106, 30); box(X + 94, 111, 134, 20, hx(0x07121a)); for (int i = 0; i < 3; i++) sprt(art("a_skilltree_renew"), 74, 142, 18, 17, X + 130 + 22 * i, 112, 18, 17, i <= df ? WHITE : hx(0x1c2c38));
        row("Tempo de\nConclusão", 140, 50); auto rl = [](int q) { char b[16]; snprintf(b, sizeof b, "%02d ' %02d", q / 60, q % 60); return std::string(b); }; auto part = [&](int v, float y, int n) { std::string q = rl(v); size_t c = n == 0 ? 0 : n == 1 ? 1 : n == 2 ? 2 : n == 3 ? 5 : n == 4 ? 6 : 7; if (v < 3660 && c) textO(q.substr(0, c), X + 226 - textWidth(q, 17), y, 17, hx(0xffd21e)); }; blk("Tempo", 144); part(gRes.time, 145, fl.digits(false)); blk("Melhor Tempo", 166); part(gRes.best, 167, fl.digits(true)); if (gRes.newTime && fl.stampA() > 0) { box(X + 60, 155, 66, 15, hx(0xb01818), fl.stampA()); if (fl.stampA() > 0.5f) text("Novo Recorde", X + 93, 157, 10, WHITE, 1); }
        row("Rank", 194, 50); blk("Rank", 198); blk("Melhor Rank", 220); float z = 1; if (fl.grade(false)) Room::seal(r, X + 206 - 10 * (z - 1), 197 - 10 * (z - 1), 21 * z); if (gRes.bestRank >= 0 && fl.grade(true)) Room::seal(gRes.bestRank, X + 206, 219, 21); if (gRes.newRank && fl.stampA() > 0) { box(X + 14, 226, 66, 15, hx(0xb01818), fl.stampA()); if (fl.stampA() > 0.5f) text("Novo Recorde", X + 47, 228, 10, WHITE, 1); }
        static float nxS = 0; if (t < nxS - 1) nxS = 0; if (fl.f > fl.REWARD && fl.f < fl.REWARD + 80 && t > nxS) { nxS = t + 0.12f; sfx("result_score"); } int rwN = 0; auto rw = [&](const char* n, long v, float y, Col c) { box(X + 5, y, 228, 24, hx(0x16303e), 0.95f); frame(X + 5, y, 228, 24, hx(0x2c4a5a), 1); textO(n, X + 12, y + 5, 14, c); box(X + 94, y + 2, 134, 20, hx(0x07121a)); float f = fl.line(rwN++); if (f > 0) num(dots((long)(v * f)), y + 4); };
        rw("PONTOS", (long)uiNum["pontos"], 248, hx(0xc8e0a0)); rw("EXP", (long)uiNum["exp"], 274, hx(0xe8f06a)); rw("GP", (long)uiNum["gp"], 300, hx(0x8fd0ff)); rw("VP", lastCash, 326, hx(0xffe066));
        text("Nv." + S_(plLevel), X + 12, 356, 12, WHITE); float ef = fminf(1, plExp / expNeed(plLevel)); char pc[16]; snprintf(pc, sizeof pc, "%.1f%%", ef * 100); bar(X + 60, 355, 168, 14, ef, hx(0x3fb6e8), pc);
        btn("Repetir (" + K(B_X) + ")", X + 6, 377, 96, 25, K_BLUE, ID_BTN + 1); btn("Confirmar (" + K(B_OK) + ")", X + 106, 377, 126, 25, K_GOLD, ID_BTN); }
};
