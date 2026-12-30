// modes_ui.h - lista da Cruzada de Monstros (entra pela Missao Especial). Incluido dentro de namespace nui.
struct Crusade : Screen {   // 21 chefes, 7 por fileira, com o quadro original de cada um
    Grid g; void layout() { g.set((int)modes::cruz.size(), 7, 58, 118, 512, 252, 84); }
    void act() { if (modes::cruz.empty()) return; auto& c = modes::cruz[g.sel]; if (plLevel < c.lv && !sure("cz" + c.slug, "Nível recomendado " + S_(c.lv))) return; pickedDungeon = c.slug; res = "sala_dungeon"; sfx("ui_ok"); }
    void key(MenuIn& in) override { layout(); g.key(in); if (in.ok) act(); if (in.x || in.l1 || in.r1) { res = "hero_dungeon"; sfx("ui_move"); } }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; } void click(int i) override { if (i >= 0 && i < g.n) { g.sel = i; act(); } }
    void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        layout(); window("Cruzada de Monstros", 50, 70, 540, 350); panel(56, 106, 528, 270, INSET); if (modes::cruz.empty()) return;
        g.draw([&](int i, float x, float y, bool on) { auto& c = modes::cruz[i]; float s = 66, X = x + (g.cw - s) / 2; bool won = modes::best.count(c.slug); if (!img(art("dun_" + c.slug), X, y + 4, s, s, plLevel < c.lv ? 0.6f : 1)) { panel(X, y + 4, s, s, TILE); text("?", X + s / 2, y + 25, 24, SOFT, 1); }
            textO("Nv." + S_(c.lv), X + 3, y + 6, 11, plLevel < c.lv ? RED : WHITE); if (won) { panel(X, y + 56, s, 14, PILL); text(modes::mmss(modes::best[c.slug].time), X + s / 2, y + 58, 11, GOLD, 1); } frame(X - 1, y + 3, s + 2, s + 2, on ? GOLD : hx(0x54628c), on ? 3 : 1); });
        auto& c = modes::cruz[g.sel]; text(modes::mons[c.mon].name, 62, 381, 14, WHITE, 0, 250); text(modes::recText(c.slug), 578, 381, 13, GOLD, 2, 250);
        hints(K(B_OK) + ": enfrentar   " + K(B_X) + ": missões especiais   " + K(B_BACK) + ": voltar", 320, 401, 500); }
};
