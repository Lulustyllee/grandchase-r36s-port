// Liga os eventos (events.h) ao jogo: entrada, desenho, som, itens, GP e save. Incluido por minigame_ui.h. [eventos]
#pragma once
#include "events.h"
static events::App gEv;
static int evMd() { if (const char* d = getenv("GCTEST_DATE")) return atoi(d); time_t t = time(nullptr); struct tm* l = localtime(&t); return (l->tm_mon + 1) * 100 + l->tm_mday; }   // GCTEST_DATE=MMDD testa outra epoca
static events::Host& evHost() {
    events::Host& h = gEv.H; if (h.get) return h; static const std::string dir = gRoot + "/events";
    h.get = [](const std::string& k) { auto i = gSys.st.counters.find(k); return i == gSys.st.counters.end() ? 0 : i->second; }; h.set = [](const std::string& k, int v) { gSys.st.counters[k] = v; };
    h.gp = [] { return (int)gpCoins; }; h.addGp = [](int n) { gpCoins += n; }; h.give = [](int id, int n) { giveItem(id, n); }; h.item = [](int id) { auto i = itemDb.find(id); std::string s = i == itemDb.end() ? "?" : i->second.name; std::replace(s.begin(), s.end(), '_', ' '); return s; };
    h.width = [](const std::string& s, float px) { return textWidth(s, px * H / 480.f) * 640.f / W; }; h.sfx = [](const std::string& w) { sfxFile(dir + "/" + w); }; h.bgm = [](const std::string& m) { if (m.empty()) playBgm("menu"); else playBgmFile(dir + "/" + m); };
    h.minute = [] { static const int skip = getenv("GCTEST_EVMIN") ? atoi(getenv("GCTEST_EVMIN")) : 0; return (int)(time(nullptr) / 60) + skip; }; h.day = [] { return (int)gSys.today(); }; h.md = evMd; return h; }
static void evDungeonClear(const std::string& dungeon, int& gp, float& exp) {   // fim de dungeon: itens de evento e bonus de Ano Novo
    static minigame::Rng r(SDL_GetTicks() | 1); std::string m = events::onClear(evHost(), r, dungeon); if (!m.empty()) toast(m); if (events::newYear(evMd())) { int b = gp / 10; gpCoins += b; gp += b; exp *= 1.1f; } }
static void runEvents(SDL_Window* win) {
    evHost(); const std::string dir = gRoot + "/events"; if (!gEv.open(dir, SDL_GetTicks())) { toast("Eventos: arquivos não encontrados"); return; }
    std::map<std::string, Tex> tc; auto tex = [&](const std::string& n) -> Tex& { auto i = tc.find(n); return i != tc.end() ? i->second : tc[n] = loadTex(dir + "/" + n + ".tex"); };
    Uint64 last = SDL_GetPerformanceCounter(); bool quit = false; int gp0 = (int)gpCoins; const char* hold = getenv("GCTEST_EVBOT"); int evWas = -1;
    while (!quit) {
        Uint64 now = SDL_GetPerformanceCounter(); float dt = fminf(0.1f, float(now - last) / SDL_GetPerformanceFrequency()); last = now;
        MenuIn in = pollMenu(quit); if (in.cfg) { portConfig(win); last = SDL_GetPerformanceCounter(); continue; }
        events::Pad p; p.left = actHeld(B_LEFT); p.right = actHeld(B_RIGHT); p.a = in.ok; p.b = in.back || in.esc || (in.l1 && gEv.ev < 0); p.x = in.x; p.l1 = in.l1; p.r1 = in.r1; p.start = in.start; p.leftHit = in.left; p.rightHit = in.right; p.upHit = in.up; p.downHit = in.down;
        if (hold && gEv.ev == events::RITAS && gEv.st == events::App::R_PLAY) {   // teste: joga a Misty sozinho pelas mesmas entradas
            float c = gEv.px + 58, goal = 790; if ((int)gEv.basket.size() < 5) { float by = -1; goal = c; for (auto& o : gEv.ro) if (!o.land && o.y > by && o.y < 485) { by = o.y; goal = o.x + 20; } } bool ok = fabsf(goal - c) < 30; p.left = !ok && goal < c; p.right = !ok && goal > c; p.a = gEv.basket.size() >= 5 && ok; }
        if (!gEv.update(dt, p)) break; if (gEv.ev != evWas) { evWas = gEv.ev; saveGame(); }
        glViewport(0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); const float kx = W / 640.f, ky = H / 480.f;
        for (auto& d : gEv.drawList()) { using K = minigame::Draw; float r = (d.rgb >> 16 & 255) / 255.f, g = (d.rgb >> 8 & 255) / 255.f, b = (d.rgb & 255) / 255.f;
            if (d.k == K::RECT) rect(d.x * kx, H - (d.y + d.sh) * ky, d.sw * kx, d.sh * ky, r, g, b, d.a);
            else if (d.k == K::TEXT) { float px = d.sh * ky; const std::string ds = padHint(d.s); float w = textWidth(ds, px); drawText(ds, d.x * kx - (d.n == 1 ? w * 0.5f : d.n == 2 ? w : 0), H - d.y * ky - px, px, r, g, b); }
            else if (d.s[0] == '#') { drawIcon(atoi(d.s.c_str() + 1), d.x * 1.6f, d.y * 1.6f, d.sw * 1.6f, d.sh * 1.6f); beginFlat(); }
            else { Tex& T = tex(d.s); if (!T.id) continue; float u = 0, v = 0, w = 1, h = 1; if (d.w > 0) { u = d.u / T.w; v = d.v / T.h; w = d.w / T.w; h = d.h / T.h; } quadUV(T.id, d.x * kx, H - (d.y + d.sh) * ky, d.sw * kx, d.sh * ky, u, v, w, h, d.a); } }
        texFrame(); if (gKeyShot) { gKeyShot = 0; static int n = 0; char fn[260]; snprintf(fn, sizeof fn, "%s_%02d.ppm", getenv("GCTEST_MENUSHOT") ? getenv("GCTEST_MENUSHOT") : "evento", n++); std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); if (FILE* f = fopen(fn, "wb")) { fprintf(f, "P6 %d %d 255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f); fclose(f); } fprintf(stderr, "ev=%d st=%d gp=%d itens=%zu fase=%d pontos=%d\n", gEv.ev, gEv.st, (int)gpCoins - gp0, inventory.size(), gEv.stage, gEv.score); }
        present(win); }
    saveGame(); playBgm("menu"); }
