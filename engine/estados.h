// [cobertura] regras de movimento do jogador medidas na build de 2022 (docs/exe_cobertura.md, secao 2)
#pragma once
#include <string>
namespace mov {
// quadro da animacao de pulo que divide subida e queda: subindo a animacao espera nele, caindo ela salta para ele. 0 = a classe nao sincroniza
inline int apexFrame(int c, int job) {
    static const struct { int c, j, f; } T[] = {{0, 2, 25}, {0, 3, 25}, {10, 0, 0}, {10, 1, 0}, {10, 2, 0}, {10, 3, 0}, {12, 0, 0}, {12, 1, 0}, {12, 2, 0}, {12, 3, 0}, {1, 2, 21}, {2, 2, 16}, {2, 3, 39}, {3, 2, 24}, {4, 0, 21}, {4, 1, 0}, {5, 2, 49}, {5, 3, 49}, {6, 0, 0}, {6, 1, 0}, {6, 2, 0}, {6, 3, 0}, {7, 0, 0}, {7, 1, 0}, {7, 2, 0}};
    for (auto& t : T) if (t.c == c && t.j == job) return t.f;
    return 20;
}
static const float TAP = 15 / 55.f;        // janela do toque duplo: 15 quadros
static const float PIT = 0.3f;             // cair no buraco tira 30% da vida maxima
}
