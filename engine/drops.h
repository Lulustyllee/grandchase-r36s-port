// drops.h - itens no chao (moeda, caixa, carta). Regras medidas no jogo original (build 2022); ver docs/exe_drops.md.
// Sem SDL/GL. Unidades daqui: px e s por fora; por dentro o passo e fixo em 1/55 s e 1 u = 320 px.
#pragma once
#include <cstdlib>
#include <cmath>
#include <functional>
#include <vector>
namespace drp {
static const float U = 320, STEP = 1 / 55.f;
enum Kind { SILVER, GOLD, SPREAD, BOX, CARD };   // SPREAD = moeda de prata que se espalha mais
enum State { FALL, RISE, GONE };
struct Phys {
    Kind kind = BOX; State st = FALL; float vx = 0, vy = 0;   // u por quadro
    int ticks = 0, bounces = 0; float acc = 0, rise = 0, homeX = 0, homeY = 0; int startF = 0;
    bool isCoin() const { return kind <= SPREAD; }
    float spin() const { return st != RISE ? 1.f : kind == GOLD ? 5.f : isCoin() ? 3.f : 1.f; }   // depois de pega a moeda gira mais rapido
    bool ready() const { return st == FALL && ticks >= 50; }
};
inline float pxPerU(Kind k) { return k == GOLD ? 240.f : k <= SPREAD ? 160.f : 384.f; }
inline float hover(Kind k) { return k == BOX ? 15.f : k == CARD ? 7.f : 0.f; }   // folga do modelo sobre o chao, px
inline float sym(int n) { return (float)(rand() % (2 * n + 1) - n); }
inline void spawn(Phys& p, Kind k, float x, float y) {
    p = Phys(); p.kind = k; p.homeX = x; p.homeY = y;
    p.vx = sym(50) / (k == SPREAD ? 3000.f : 4000.f); p.vy = 0.03f + fabsf(sym(200)) / 240000.f; p.startF = rand() % 55;
}
struct Rect { float l, t, r, b; };   // px da sala
// duas masmorras limitam onde o item pode ficar (vagao do trem fantasma e Ra Canyon)
inline std::vector<Rect> zones(int mode, int stage) {
    auto R = [](float l, float t, float r, float b) { return Rect{(l + 1) * U, (t - 0.5f) * U, (r + 1) * U, (b - 0.5f) * U}; };   // a posicao do item fica 0,5 u acima do chao: em Ra Canyon 0,75 -> 80 px, o piso da sala
    if (mode == 71 && (stage == 0 || stage == 2)) return {R(-0.6f, 1.5f, 3.15f, -0.15f)};
    if (mode == 71 && stage == 1) return {R(-1, 2, 0.7f, -0.15f), R(1.8f, 2, 3.15f, -0.15f)};
    if (mode == 79 && stage == 2) return {R(0, 1.5f, 10, 0.75f)};
    return {};
}
// floorAt(x, y): plataforma mais alta em y ou abaixo; <= -1e8 = nao ha
template <class F> inline void tick(Phys& p, float& x, float& y, float worldW, const std::vector<Rect>& Z, F&& floorAt) {
    p.ticks++;
    if (p.st == RISE) {   // sobe por 25 quadros e some
        if (p.isCoin()) y += 0.003f * U; else { y += (0.00015f + p.rise) * U; p.rise = fmaxf(0, p.rise - 0.0008f); }
        if (p.ticks >= 25) p.st = GONE; return; }
    if (p.st != FALL) return;
    if (x + p.vx * U < 0 || x + p.vx * U > worldW) p.vx = -p.vx;
    float oy = y; x += p.vx * U; y += p.vy * U; bool floor = false;
    if (p.vy < 0 || fabsf(p.vy) < 1e-7f) { float g = floorAt(x, oy); if (g > -1e8f && y <= g + 0.01f) { y = g; floor = true; } }
    if (!floor) p.vy -= 0.0015f;
    else if (p.vy < -0.0016f) { p.vy = -p.vy / 1.7f; p.vx /= 1.7f; p.bounces++; }   // o ultimo quique menor que 1 quadro de gravidade para o item
    else p.vx = p.vy = 0;
    if (!Z.empty()) { const Rect* b = nullptr; float bd = 1e9f; for (auto& r : Z) { float d = x < r.l ? r.l - x : x > r.r ? x - r.r : 0; if (d < bd) { bd = d; b = &r; } }
        if (x < b->l) { x = b->l + 0.1f * U; p.vx = 0; } else if (x > b->r) { x = b->r - 0.1f * U; p.vx = 0; }
        if (y > b->t) { y = b->t; p.vy = 0; } else if (y < b->b) { y = b->b; p.vy = 0.03f; } }
    if (y < -120) { float g = floorAt(p.homeX, p.homeY + 4); x = p.homeX; y = g > -1e8f ? g : p.homeY; p.vx = p.vy = 0; }   // [INF] buraco: volta para onde nasceu, para nao perder o item
}
template <class F> inline void update(Phys& p, float& x, float& y, float dt, float worldW, const std::vector<Rect>& Z, F&& floorAt) {
    p.acc += dt; if (p.acc > 0.25f) p.acc = 0.25f;
    while (p.acc >= STEP && p.st != GONE) { p.acc -= STEP; tick(p, x, y, worldW, Z, floorAt); }
}
// encostar pega. Alcance horizontal: caixa do corpo (~0,05 u) + 0,1 do corpo + 0,1 do item = 80 px. [INF] vertical: mesma altura do corpo
inline bool touch(const Phys& p, float x, float y, float px, float py, float bodyH) { return p.ready() && fabsf(x - px) < 80 && y < py + bodyH && y > py - 30; }
inline void take(Phys& p) { p.st = RISE; p.ticks = 0; p.vx = p.vy = 0; p.rise = 0.01f; }
}
