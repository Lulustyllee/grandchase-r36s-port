// weather.h: agua, oxigenio, vento, chuva e neve. Regras em docs/exe_clima.md. 1 u = 320 px, 55 quadros/s.
// Logica sem GL; desenho no fim (usa quadUV do gcgame.cpp: incluir depois dele e de dialog.h).
#pragma once
namespace wth {
constexpr float U = 320, FPS = 55, O2MAX = 35;
struct Bubble { float x, y, tx, ty, s, t; };
struct Emit { std::string fx; float x, y, acc; };
struct Zone { float x, y, acc; };
inline bool on = false; inline float level = 0, o2 = O2MAX, clock = 0, impactCd = 0; inline std::vector<Bubble> bub; inline std::vector<Emit> emits; inline std::vector<Zone> zones; inline std::map<int, bool> side;
inline int skyNext = 0; inline float skyWait = 0, skySec = 0; inline int sky = 0; inline float skyT = 0, skyV[3] = {0, 0, 0}, skyU[3] = {0, 0, 0}, lastCam = 0;   // 1 chuva, 2 neve
inline std::string root; inline std::function<void(const char*, float, float)> fx;
inline float rnd() { return rand() / (float)RAND_MAX; }

inline void loadRoom(const std::string& path) { on = false; o2 = O2MAX; bub.clear(); emits.clear(); zones.clear(); side.clear(); sky = 0; skyWait = 0; std::ifstream f(path); std::string l, k; while (std::getline(f, l)) { std::istringstream is(l); Emit e{"", 0, 0, 0}; if (is >> k && k == "wfx" && is >> e.fx >> e.x >> e.y) { e.acc = rnd() * 0.05f; emits.push_back(e); } } }
inline bool under(float footY) { return on && footY < level - 0.18f * U; }   // cabeca coberta: pes a mais de 0,18 u abaixo da linha
inline bool wet(float footY) { return on && footY < level; }
// poeira do pe trocada por bolhas dentro da agua: 10 por passo, 20 quadros
inline bool dust(const std::string& n, float x, float y) { if (!wet(y) || n.compare(0, 9, "Dash_Dust")) return false;
    for (int i = 0; i < 10 && bub.size() < 60; i++) { float a = rnd() * 6.2831853f, r = rnd() * 0.2f * U; bub.push_back({x + 0.5f * r * cosf(a), y, x + r * cosf(a), y + 0.2f * r * (sinf(a) + 1), (rnd() * 0.3f + 0.2f), 0}); } return true; }
inline void cross(int uid, float x, float y) { if (!on) return; bool w = y < level; auto i = side.find(uid); if (i == side.end()) side[uid] = w; else if (i->second != w) { i->second = w; if (fx && fabsf(y - level) < U) fx("WaterImpact", x, level + 0.05f * U); } }
inline void setSky(int kind, float sec, float wait = 0) { if (wait > 0) { skyNext = kind; skySec = sec; skyWait = wait; return; } if (sky != kind) for (int i = 0; i < 3; i++) skyU[i] = skyV[i] = 0; sky = kind; skyT = sec; }
struct Hero { float x, y; bool alive, exempt, paused; };
// devolve o HP a tirar neste quadro (3 por quadro logico sem ar)
inline float tick(float dt, const Hero& h) {
    clock += dt; for (auto& b : bub) { float k = 1 - powf(0.9f, dt * FPS); b.x += (b.tx - b.x) * k; b.y += (b.ty - b.y) * k; b.t += dt; }
    bub.erase(std::remove_if(bub.begin(), bub.end(), [](const Bubble& b) { return b.t > 20 / FPS; }), bub.end());
    for (auto& e : emits) if (fabsf(e.x - h.x) < 700) for (e.acc += dt; e.acc >= 0.05f; e.acc -= 0.05f) if (fx) fx(e.fx.c_str(), e.x, e.y);   // emitrate 20/s
    for (auto& z : zones) if (fabsf(z.x - h.x) < 500) for (z.acc += dt; z.acc >= 0.25f; z.acc -= 0.25f) if (fx) fx("O2Zone", z.x, z.y + 0.1f * U);   // emitrate 2 a 6/s
    if (skyWait > 0 && (skyWait -= dt) <= 0) setSky(skyNext, skySec);
    if (skyT > 0 && (skyT -= dt) <= 0) sky = 0;
    if (!on || h.paused || !h.alive) { if (!h.alive) o2 = O2MAX; return 0; }   // renasce com 35 s
    if (!under(h.y)) o2 += 10 * dt; else { bool z = false; for (auto& q : zones) if (hypotf(q.x - h.x, q.y - h.y) < 0.4f * U) z = true; if (z) o2 += 3 * dt; else if (!h.exempt) o2 -= dt; }
    o2 = fminf(O2MAX, fmaxf(0, o2)); return o2 <= 0 ? 3 * FPS * dt : 0;
}
// deslocamento do vento em px/s. box = {x, y, w, h} em coordenada desenhada (mundo = +1 u, +0,5 u); wx ja em px/s por quadro
inline float wind(const float* box, float wx, float jump, float x, float y, bool ground, bool pressing) {
    if (wx == 0) return 0; float bx = box[0] + U, by = box[1] + U / 2; if (x < bx || x > bx + box[2] || y < by || y > by + box[3]) return 0;
    if (ground) return pressing ? wx : 0;   // parado no chao o atrito segura o corpo
    return wx * jump * (pressing ? 1 : 1.5f); }

// ---------------------------------------------------------------- desenho
inline Tex art(const char* n) { return loadTex(root + "/clima/" + n + ".tex"); }
inline void drawZones(float cx, float cy) { if (!on) return; for (auto& z : zones) if (z.x > cx - 200 && z.x < cx + W + 200) { Tex q = art("o2_zone"); if (q.id) quadUV(q.id, z.x - 0.45f * U - cx, z.y - cy, 0.7f * U, 0.665f * U, 0, 0, 1, 1); } }
inline void draw(float cx, float cy, float worldW) {   // na frente dos personagens
    if (!bub.empty()) { static Tex q = art("spark43"); for (auto& b : bub) quadUV(q.id, b.x - cx - 32 * b.s, b.y - cy - 32 * b.s, 64 * b.s, 64 * b.s, 0, 0, 1, 1); }
    if (!on) return; float top = level + 0.01f * U; if (top < cy) return;
    static Tex wa = art("water"), w1 = art("wavesurface1"), w2 = art("wavesurface2"); float ww = worldW * 1.5f; quadUV(wa.id, -cx, 3 - cy, ww, top - 3, 0, 0, 1, 1);
    float n = floorf(worldW / U) + 1, tw = ww / n, mid = level - 0.05f * U, off = 0.00606061f * FPS * clock; if (mid + U < cy || mid - U > cy + H) return;
    for (int k = 0; k < 2; k++) { float o = fmodf(off, 1) * tw * (k ? -1 : 1), x = o - tw; for (; x < ww; x += tw) if (x + tw > cx && x < cx + W) quadUV((k ? w1 : w2).id, x - cx, mid - U - cy, tw, 2 * U, 0, 0, 1, 1); }
}
inline void drawSky(float dt, float cx) {   // tres camadas de tela inteira, sem zoom
    float d = (cx - lastCam) / U; lastCam = cx; if (!sky || skyT <= 0) return; if (fabsf(d) > 1) d = 0;
    static const float VY[2][3] = {{0.3f, 0.7f, 1}, {3, 5, 7}}, VX[3] = {1.5f, 1.3f, 1}; static const char* N[2][3] = {{"map_rain_large", "map_rain_middle", "map_rain_small"}, {"map_snow_large", "map_snow_middle", "map_snow_small"}};
    for (int i = 0; i < 3; i++) { Tex q = art(N[sky - 1][i]); skyV[i] = fmodf(skyV[i] + dt / VY[sky - 1][i], 1); skyU[i] += VX[i] * d; skyU[i] -= floorf(skyU[i]); float x = -skyU[i] * W, y = -skyV[i] * H;
        for (int a = 0; a < 2; a++) for (int b = 0; b < 2; b++) quadUV(q.id, x + a * W, y + b * H, W, H, 0, 0, 1, 1); }
}
inline void drawBar() {   // barra de ar: janela em (17,497) de 1024x768; aparece em toda sala com agua
    if (!on) return; static Tex fr = art("o2_frame"), sg = art("o2_seg"); dlg::img(fr, 17, 497, 23, 134); int pct = int(o2 / O2MAX * 100), n = pct / 10;
    for (int i = 0; i < 10; i++) if (i < n || (i == n && pct > 0 && (pct % 10 >= 5 || int(clock * FPS) % 30 > 9))) dlg::img(sg, 19, 497 + 2 + 12 * (9 - i), 19, 11);
}
}
