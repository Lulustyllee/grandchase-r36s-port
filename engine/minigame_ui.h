// Liga os minijogos (minigame.h) as telas do jogo: entrada, desenho, som e premio em GP. Incluido pelo gcgame.cpp depois dos menus.
#pragma once
#include "minigame.h"
#include "events_ui.h"   // [eventos]
static minigame::App gMini;
static void runMinigames(SDL_Window* win) {
    static std::map<std::string, Tex> tc; const std::string dir = gRoot + "/minigame"; if (!gMini.open(dir, SDL_GetTicks())) { toast("Minijogos: arquivos não encontrados"); return; }
    auto tex = [&](const std::string& n) -> Tex& { auto i = tc.find(n); if (i != tc.end()) return i->second; return tc[n] = loadTex(dir + "/" + n + (n.find(".tex") == std::string::npos ? ".tex" : "")); };
    gMini.heroReady = (bool)gDrawChar; gMini.G.sfx = [&](const std::string& w, float v) { sfxFile(dir + "/" + w, v); }; gMini.G.bgm = [&](const std::string& m) { if (m.empty()) playBgm("menu"); else playBgmFile(dir + "/" + m); };
    const int keepChar = uiVar["char"]; Uint64 last = SDL_GetPerformanceCounter(); bool quit = false; int shot = 0; float t = 0;
    while (!quit) {
        Uint64 now = SDL_GetPerformanceCounter(); float dt = fminf(0.1f, float(now - last) / SDL_GetPerformanceFrequency()); last = now; t += dt;
        MenuIn in = pollMenu(quit); if (in.cfg) { portConfig(win); last = SDL_GetPerformanceCounter(); continue; }
        if (in.r1 && gMini.st == minigame::App::MENU) { runEvents(win); last = SDL_GetPerformanceCounter(); continue; }   // [eventos]
        minigame::Pad p; p.left = actHeld(B_LEFT); p.right = actHeld(B_RIGHT); p.up = actHeld(B_UP) || actHeld(B_JMP); p.down = actHeld(B_DOWN); p.aHit = in.ok; p.bHit = in.back || in.esc; p.leftHit = in.left; p.rightHit = in.right; p.upHit = in.up; p.downHit = in.down;
        if (gMini.st == minigame::App::PLAY && gMini.game <= minigame::App::TREE) { p.bHit = in.esc || in.start; p.upHit = in.up || in.back; }   // nos dois de acao o botao de pulo pula; START sai
        if (const char* k = getenv("GCTEST_MINI")) { int g = atoi(k); if (gMini.st == minigame::App::MENU && t > 0.3f) { gMini.cur = g; p.aHit = true; } else if (t > 1) { p.right = fmodf(t, 2.f) < 1; p.left = !p.right; p.aHit = fmodf(t, 0.7f) < dt; } }
        if (!gMini.update(dt, p)) break;
        glViewport(0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); const float kx = W / 640.f, ky = H / 480.f;
        for (auto& d : gMini.drawList()) { float r = (d.rgb >> 16 & 255) / 255.f, g = (d.rgb >> 8 & 255) / 255.f, b = (d.rgb & 255) / 255.f; using K = minigame::Draw;
            if (d.k == K::RECT) rect(d.x * kx, H - (d.y + d.sh) * ky, d.sw * kx, d.sh * ky, r, g, b, d.a);
            else if (d.k == K::TEXT) { float px = d.sh * ky; const std::string ds = padHint(d.s); float w = textWidth(ds, px); drawText(ds, d.x * kx - (d.n == 1 ? w * 0.5f : d.n == 2 ? w : 0), H - d.y * ky - px, px, r, g, b); }
            else if (d.k == K::SPRITE) { Tex& T = tex(d.s); if (!T.id) continue; float u = 0, v = 0, w = 1, h = 1; if (d.w > 0) { u = d.u / T.w; v = d.v / T.h; w = d.w / T.w; h = d.h / T.h; } quadUV(T.id, d.x * kx, H - (d.y + d.sh) * ky, d.sw * kx, d.sh * ky, u, v, w, h, d.a); }
            else if (gDrawChar) { uiVar["char"] = d.n; const std::string& a = d.s; gDollAnim = a == "run" ? A_RUN : a == "walk" ? A_WALK : a == "jump" ? A_JUMP : a == "attack" ? A_ATK1 : a == "down" ? A_DIE : A_IDLE; gDollDir = d.dir; gDollFrame = (float)d.tick;
                float hp = d.sh * 0.32f; gDrawChar((d.x - 60) * 1.6f, (d.y - hp * 1.2f) * 1.6f, 120 * 1.6f, hp * 1.6f / 0.78f, t); gDollAnim = -1; gDollDir = 0; beginFlat(); } }
        if (gMini.st == minigame::App::MENU) { float px = 16 * ky; drawText(padHint("R1: Eventos"), 500 * kx, H - 20 * ky - px, px, 1, 0.83f, 0.35f); }   // [eventos]
        texFrame(); if (getenv("GCTEST_MINI") && shot < 8 && t > 1.5f + shot * 2) { char fn[200]; snprintf(fn, sizeof fn, "mini%s_%d.ppm", getenv("GCTEST_MINI"), shot++); { std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); if (FILE* f = fopen(fn, "wb")) { fprintf(f, "P6 %d %d 255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f); fclose(f); } } if (shot == 8) quit = true; } present(win);
    }
    uiVar["char"] = keepChar; if (int g = gMini.takeGp()) { gpCoins += g; toast("+" + dots(g) + " GP"); } saveGame(); playBgm("menu");
}
