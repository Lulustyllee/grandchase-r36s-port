// expcurve.h - [telas] EXP para passar de cada nivel. A tabela oficial vinha do servidor (nao esta nos scripts nem no executavel): curva [EST],
// calibrada (build/ag3_telas/sim4.py) com os dados reais do cliente: EXP dos monstros de cada fase (MonsterStat.lua), EXP da dungeon (Dungeon_ExpGp.lua) e EXP
// das missoes (InitMission.lua). Meta: vencer cada dungeon 1 a 2 vezes, na ordem do mapa, chega perto do nivel da proxima.
#pragma once
#include <cmath>
namespace expc {
inline float old(int lv) { return 100.f * powf((float)lv, 1.6f); }            // regra anterior: so para converter saves
inline float need(int lv) {                                                    // pontos (nivel, EXP); entre dois pontos cresce em proporcao constante
    static const float K[][2] = {{1, 85}, {3, 120}, {6, 200}, {9, 290}, {12, 480}, {14, 620}, {16, 820}, {20, 1150}, {24, 1800}, {26, 2300}, {29, 4900}, {32, 8800}, {35, 16000}, {38, 20500}, {42, 20500}, {46, 26000}, {50, 34000}, {54, 60000}, {58, 68000}, {62, 95000}, {66, 150000}, {70, 270000}, {74, 370000}, {76, 440000}, {78, 640000}, {80, 780000}, {84, 1150000}};
    const int n = sizeof K / sizeof *K; if (lv <= 1) return K[0][1];
    for (int i = 1; i < n; i++) if (lv <= K[i][0]) return floorf(K[i - 1][1] * powf(K[i][1] / K[i - 1][1], (lv - K[i - 1][0]) / (K[i][0] - K[i - 1][0])));
    return K[n - 1][1]; }
inline float convert(int lv, float exp) { return floorf(fminf(0.999f, fmaxf(0, exp / old(lv))) * need(lv)); }   // save antigo: mesmo nivel e mesma fracao da barra
inline float byDiff(float normal, float hard, int diff) { return diff <= 0 || hard <= normal ? normal : diff >= 2 ? hard : (normal + hard) / 2; }   // 0 e 255 sao reais; Dificil = meio [EST]
}
