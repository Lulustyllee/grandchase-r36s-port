// Regras de camera e de fase, escritas do zero a partir do comportamento medido na build jul/2022.
// So logica: nao desenha, nao toca som, nao le arquivo. Tudo em px da engine (1 u = 320 px) e em quadros logicos de 1/55 s.
// Marcas: [INF] = deduzido, nao confirmado por inteiro; [EST] = estimativa nossa.
#pragma once
#include <algorithm>
#include <cmath>

namespace rules {

constexpr float UNIT = 320.f, FPS = 55.f;

// Converte dt em quadros logicos inteiros; frac() serve para interpolar o desenho.
struct Ticker {
    float acc = 0;
    int step(float dt, int maxTicks = 6) {
        if (dt <= 0) return 0;
        acc += dt * FPS;
        int n = (int)acc; acc -= n;
        return std::min(n, maxTicks);
    }
    float frac() const { return acc; }
};

// ------------------------------------------------------------------ camera
struct CameraCfg {
    float follow = 0.03f;              // fracao da distancia vencida por quadro
    float farY = 120.f;                // acima desta distancia vertical (0,375 u) a fracao dobra
    float aimY = 0.6f * UNIT;          // ponto de mira: y do personagem menos isto
    float footY = 44.f;                // [movimento] medido no video: em plataforma alta a borda de baixo fica 124 px (e nao 168) abaixo dos pes do jogador
    float lookFloor = 0.45f;           // limite de baixo da mira, em u, dividido pelo zoom
    float originY = 0.5f, dropY = 0.325f;   // originY [INF]: fecha com os 35% medidos no video e com o chao fixo em qualquer zoom
    float returnStep = 0.01f;          // volta do zoom por quadro
    float inRate = 0.08f, outRate = 0.06f;  // aproximar / afastar, por quadro
    int   inTicks = 10, outTicks = 30; // por quanto tempo um pedido de zoom vale
    float closeZoom = 1.5f, closeRate = 0.2f;
    float bossZoom = 1.5f, bossSecs = 3.0f, bossSpeed = 0.75f;   // bossSpeed [INF]: ritmo do jogo durante o efeito
};

class Camera {
public:
    CameraCfg cfg;

    // Sala nova. baseZoom: ver dungeonZoom().
    void reset(float px, float py, float worldW, float worldH, float viewW, float viewH, float baseZoom = 1.f) {
        base_ = baseZoom; zoom_ = 1.f; hold_ = 0; close_ = lock_ = false; quake_ = 0; vibAmp_ = 0; bossT_ = 0; tick_ = Ticker();
        lookX_ = px - UNIT; lookY_ = py + cfg.footY - cfg.aimY;
        clamp(worldW, worldH, viewW, viewH); oldX_ = lookX_; oldY_ = lookY_; oldZ_ = zoom_;
    }
    // Pedido de zoom dos golpes. Abaixo do zoom da masmorra e ignorado: por isso corrida e pulo (0,75) nao afastam a camera em fase.
    void setZoom(float z) {
        if (z < base()) { hold_ = 0; return; }
        want_ = z; hold_ = z < 1.f ? cfg.outTicks : cfg.inTicks;
    }
    void setBase(float z) { base_ = z; } float baseZoom() const { return base_; }   // [montaria] camera aberta (WideMode / 10)
    void setClose(bool on) { close_ = on; }              // aproximacao da pose de vitoria (1,5)
    void setHold(bool on) { lock_ = on; }                // especial em curso: a aproximacao nao volta ate ele acabar
    void earthquake(int ticks) { quake_ = std::max(0, ticks); }   // o ultimo pedido substitui o anterior
    void vibrate(int axis, float ampUnits, float decay) { vibAxis_ = axis; vibAmp_ = ampUnits; vibDecay_ = decay; }  // axis 0 = x, outro = y
    void bossDeath(float bx, float by) { bossT_ = cfg.bossSecs; bossX_ = bx; bossY_ = by; }
    bool bossView() const { return bossT_ > 0; }
    float gameSpeed() const { return bossView() ? cfg.bossSpeed : 1.f; }

    // realDt conta o efeito do chefe (relogio de parede); dt e o tempo do jogo (0 na pausa de impacto).
    void update(float dt, float realDt, float px, float py, float worldW, float worldH, float viewW, float viewH) {
        if (bossT_ > 0 && (bossT_ -= realDt) <= 0) { bossT_ = 0; zoom_ = oldZ_ = 1.f; hold_ = 0; close_ = false; }
        if (bossView()) { px = bossX_; py = bossY_; } else py += cfg.footY;
        for (int n = tick_.step(dt); n > 0; n--) {
            oldX_ = lookX_; oldY_ = lookY_; oldZ_ = zoom_;
            stepZoom();
            float sx = 0, sy = 0; stepShake(sx, sy);
            // o tremor desloca a mira, nao a tela: o acompanhamento lento e que da a amplitude final
            const float tx = px - UNIT + sx * UNIT, ty = py - cfg.aimY + sy * UNIT, dy = ty - lookY_;
            lookX_ += (tx - lookX_) * cfg.follow;
            lookY_ += dy * cfg.follow * (std::fabs(dy) > cfg.farY ? 2.f : 1.f);
            clamp(worldW, worldH, viewW, viewH);
        }
    }

    float zoom() const { return mix(oldZ_, zoom_); }
    static float anchorX(float viewW) { return viewW * 0.5f; }                                   // ponto da tela que o zoom mantem parado
    float anchorY(float viewH) const { return viewH * 0.5f - cfg.dropY * UNIT * viewH / 480.f; }
    float left(float viewW) const { return leftOf(mix(oldX_, lookX_), zoom(), viewW); }      // borda esquerda visivel, px do mundo
    float bottom(float viewH) const { return bottomOf(mix(oldY_, lookY_), zoom(), viewH); }  // borda de baixo visivel, px do mundo

private:
    float base() const { return bossView() ? cfg.bossZoom : base_; }
    float mix(float a, float b) const { return a + (b - a) * tick_.frac(); }
    static float leftOf(float look, float z, float viewW) { return look + UNIT - viewW * 0.5f / z; }
    float bottomOf(float look, float z, float viewH) const { return look + cfg.originY * UNIT - (viewH * 0.5f - cfg.dropY * UNIT * viewH / 480.f) / z; }

    void stepZoom() {
        const float b = base();
        if (hold_ > 0) { hold_--; zoom_ += (want_ - zoom_) * (want_ > b ? cfg.inRate : cfg.outRate); }
        else if (lock_ && !bossView()) {}
        else if (zoom_ > b) zoom_ = std::max(b, zoom_ - cfg.returnStep);
        else if (zoom_ < b) zoom_ = std::min(b, zoom_ + cfg.returnStep);
        if (close_) zoom_ += (cfg.closeZoom - zoom_) * cfg.closeRate;
    }
    void stepShake(float& sx, float& sy) {
        if (quake_ > 0) { quake_--; sx = sy = std::cos(quake_ / 3.f) * (quake_ + 10) * 0.02f; }
        if (vibAmp_ > 0) {
            (vibAxis_ == 0 ? sx : sy) = vibSide_ * vibAmp_;
            vibSide_ = -vibSide_; vibAmp_ = std::max(0.f, vibAmp_ - vibDecay_);
        }
    }
    void clamp(float worldW, float worldH, float viewW, float viewH) {
        const float l = leftOf(lookX_, zoom_, viewW), maxL = std::max(0.f, worldW - viewW / zoom_);
        lookX_ += std::min(std::max(l, 0.f), maxL) - l;
        // [EST] teto: protecao nossa para nao mostrar fora do cenario (nao achei limite de cima no original)
        const float b = bottomOf(lookY_, zoom_, viewH), maxB = std::max(0.f, worldH - viewH / zoom_);
        const float minB = std::min(bottomOf((cfg.lookFloor / zoom_ - cfg.originY) * UNIT, zoom_, viewH), maxB);
        lookY_ += std::min(std::max(b, minB), maxB) - b;
    }

    Ticker tick_;
    float lookX_ = 0, lookY_ = 0, zoom_ = 1, oldX_ = 0, oldY_ = 0, oldZ_ = 1, base_ = 1, want_ = 1;
    int hold_ = 0, quake_ = 0, vibAxis_ = 0;
    float vibAmp_ = 0, vibDecay_ = 0, vibSide_ = 1, bossT_ = 0, bossX_ = 0, bossY_ = 0;
    bool close_ = false, lock_ = false;
};

// Zoom inicial por masmorra (FirstZoom / 10 de DungeonInfo.lua). id = numero da linha "dungeon" de dungeons.txt. As demais usam 1,0.
inline float dungeonZoom(int id) {
    switch (id) {
        case 72: case 106: case 107: return 0.9f;
        case 98: case 99: case 100: case 101: case 103: return 0.8f;
        case 76: case 102: return 0.7f;
        default: return 1.f;
    }
}

// ------------------------------------------------------------------ entrada na sala
struct Point { float x, y; };
// Posicao marcada pelo roteiro da sala vence; senao, a porta oposta a direcao de saida; senao, player_start.
inline Point arrival(bool scripted, Point start, bool hasGateIn, Point gateIn) { return !scripted && hasGateIn ? gateIn : start; }

// ------------------------------------------------------------------ onda, sala limpa e fim da fase
struct RoomCfg {
    float waveDelay = 0;               // s apos a onda anterior cair; varia por sala (TGTimer / 100)
    float winTimer = 0;                // s extras antes da vitoria; varia por sala (TGTimer / 100)
    int winTicks = 275;                // espera fixa da vitoria (5,0 s)
    int resultTicks = 55;              // da vitoria ate a tela de resultado (1,0 s)
    int corpseTicks = 99, bossCorpseTicks = 220;   // corpo no chao depois da animacao de morte
};

enum class RoomEvent { None, SpawnWave, Cleared, Win, Result };

// Fight -> WaveWait -> Fight ... -> Cleared (sala comum) ou WinWait -> ResultWait -> Done (sala final)
class RoomFlow {
public:
    enum class Phase { Fight, WaveWait, Cleared, WinWait, ResultWait, Done };
    RoomCfg cfg;

    void reset() { phase_ = Phase::Fight; left_ = 0; }
    Phase phase() const { return phase_; }

    // enemies: inimigos vivos MAIS os que ainda tocam a animacao de morte (so contam como mortos quando ela acaba).
    // paused: jogador caido; segura a contagem do fim, como hoje. Devolve no maximo um evento por chamada.
    RoomEvent update(float dt, int enemies, bool wavesLeft, bool finalRoom, bool paused = false) {
        switch (phase_) {
            case Phase::Fight:
                if (enemies > 0) return RoomEvent::None;
                if (wavesLeft) { go(Phase::WaveWait, cfg.waveDelay); break; }
                if (finalRoom) go(Phase::WinWait, cfg.winTimer + cfg.winTicks / FPS); else go(Phase::Cleared, 0);
                return RoomEvent::Cleared;
            case Phase::Cleared: case Phase::WinWait:
                if (enemies > 0) { go(Phase::Fight, 0); return RoomEvent::None; }   // inimigo invocado depois
                if (phase_ == Phase::Cleared) return RoomEvent::None;
                break;
            case Phase::Done: return RoomEvent::None;
            default: break;
        }
        if (paused || (left_ -= dt) > 0) return RoomEvent::None;
        switch (phase_) {
            case Phase::WaveWait: go(Phase::Fight, 0); return RoomEvent::SpawnWave;   // quem chama poe a onda no mesmo quadro
            case Phase::WinWait: go(Phase::ResultWait, cfg.resultTicks / FPS); return RoomEvent::Win;
            default: go(Phase::Done, 0); return RoomEvent::Result;
        }
    }

private:
    void go(Phase p, float secs) { phase_ = p; left_ = secs; }
    Phase phase_ = Phase::Fight;
    float left_ = 0;
};

// ------------------------------------------------------------------ piso
// Freada no chao em px/s. O piso escorregadio so vale nos mapas de duelo: em masmorra, ice = false sempre.
inline float groundBrake(float vx, float dt, bool ice = false) {
    const float dv = (ice ? 0.0001f : 0.0005f) * UNIT * FPS * FPS * dt;
    return std::fabs(vx) <= dv ? 0.f : vx - std::copysign(dv, vx);
}

// ------------------------------------------------------------------ partes moveis
// As fases so tem camadas de cenario moveis (nuvens, ceu do trem), sem colisao. mov em px/s e rst em px, de stage.txt.
inline float layerShift(float mov, float rst, float t) {   // [EST] volta ao inicio depois de andar rst
    const float d = mov * t;
    return rst > 0 ? std::fmod(d, rst) : d;
}

}   // namespace rules
