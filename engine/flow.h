// flow.h - tempos da troca de sala, do alerta de chefe e da tela de resultado (55 quadros/s). Regras em docs/exe_ritmo.md. Sem SDL/GL.
#pragma once
#include <algorithm>
namespace flow {
constexpr float FPS = 55.f;
struct Move {                                                              // fim da sala -> 1 s de tela escurecendo -> troca -> tela clareando
    static constexpr float WAIT = 1.f, FADE = 25.5f / FPS;                 // preto sobe e desce 10/255 por quadro
    int to = -1; float t = 0, in = 0;
    bool busy() const { return to >= 0; }
    void start(int room) { if (to < 0) { to = room; t = 0; } }
    void cancel() { to = -1; t = in = 0; }
    int step(float dt) { if (in > 0) in -= dt; if (to < 0) return -1; if ((t += dt) < WAIT) return -1; int r = to; to = -1; in = FADE; return r; }   // sala a carregar, uma vez
    float black() const { return std::max(0.f, std::min(1.f, to >= 0 ? t / FADE : in / FADE)); }
};
struct Alarm {                                                             // so a IA do portao da dungeon infinita chama; chefe comum nao tem alerta
    float t = 0; int len = 55, times = 0;
    void start(int frames, int n) { len = std::max(1, frames); times = n; t = 0; }
    bool step(float dt) { if (times <= 0) return false; if ((t += dt * FPS) >= len) { t = 0; times--; } return times > 0; }
    float alpha() const { return std::max(0.f, 1 - int(t) * (255 / len) / 255.f); }
};
struct Result {                                                            // ordem em que os numeros aparecem
    static constexpr float OPEN = 51, TIME = OPEN, STAMP = OPEN + 115, REWARD = STAMP + 51;   // moldura surge a 5/255 por quadro
    float f = 0; bool stamp = false;
    void step(float dt) { f += dt * FPS; }
    bool done() const { return f >= REWARD + 120; }
    void skip() { f = f < STAMP - 1 ? STAMP - 1 : std::max(f, REWARD + 120); }   // tecla: pula o passo atual
    float panel() const { return std::min(1.f, f * 5 / 255); }
    int digits(bool best) const { static const int a[5] = {1, 10, 20, 30, 40}; int n = 0; for (int k : a) if (f >= TIME + (best ? 49 : 0) + k) n++; return n; }   // m m ' s s
    bool grade(bool best) const { return f >= TIME + (best ? 110 : 100); }
    float stampA() const { return std::max(0.f, std::min(1.f, (f - STAMP) * 5 / 255)); }
    float line(int i) const { return std::max(0.f, std::min(1.f, (f - REWARD - 20 * i) / 20)); }
};
}
