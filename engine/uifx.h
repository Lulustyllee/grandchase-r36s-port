// uifx.h - ritmo dos menus, medido no executavel de 07/2022 (docs/exe_menus.md). Um ponto so para todas as telas: nui::run, runScreen e o laco da fase.
// Incluido por modern_ui.h antes de namespace nui; usa sfx/gRoot/rect do gcgame.cpp.
#pragma once
namespace ufx {
static const float DIM_IN = 176 / 255.f;    // escuro atras da janela modal: entra inteiro no primeiro quadro
static const float DIM_OUT = 25 / 55.f;     // ao fechar, a janela some na hora e o escuro clareia em linha reta por 25 quadros de 55
static const float POP = 0.2f;              // move_gap dos avisos: opacidade linear 0 -> 1
static const float T_FOCUS = 1 - 0xAA / 255.f, T_PRESS = 1 - 0x88 / 255.f;   // tinta do botao sem arte propria: foco 0xAAAAAA, apertado 0x888888
static const Uint32 TIP_MS = 100;           // a dica do original nao espera; 0,1 s [EST] so para nao piscar com o direcional segurado
static const Uint32 HOLD_MS = 500;          // SELECT segurado abre a escolha de emote [EST, controle nosso]
static float gFade = 0;
static void opened() { gFade = 0; }                  // outra janela modal por cima: o escuro dela ja vale
static void closed() { gFade = DIM_OUT; }            // chamada quando uma janela modal fecha
static void overlay(float dt) {                      // fim do quadro da tela que ficou embaixo
    if (gFade <= 0) return; rect(0, 0, W, H, 0, 0, 0, DIM_IN * gFade / DIM_OUT); gFade -= fminf(dt, 0.05f); }
static float popAlpha(float left, float total) { return fmaxf(0, fminf(1, fminf(left, total - left) / POP)); }
static void sounds() {   // 30 Near.wav = foco em botao, 32 Ship.wav = caixa de erro, 78 MVP.wav = compra feita; carregados uma vez
    static bool ok = false; if (ok) return; ok = true; auto& s = gcaudio::S(); if (!s.ok) return;
    for (const char* e : {"focus", "err", "buy"}) { gcaudio::Clip c; std::string f = gRoot + "/uimenu/" + e + ".wav", k = std::string("ui_") + e; if (s.sfxFile.count(k) || !gcaudio::loadClip(f, c)) continue; SDL_LockAudioDevice(s.dev); s.sfx[k] = std::move(c); s.sfxFile[k] = f; SDL_UnlockAudioDevice(s.dev); } }
}
