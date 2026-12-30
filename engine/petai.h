// petai.h : comportamento do mascote (seguir, pular, teleportar, barra de golpe, ataque). Modulo independente: nao desenha nem aplica dano.
// Regras observadas no cliente jul/2022 e nos scripts do usuario (PetTemplate, PetSkill, GlobalConst). [EST] = valor nosso, nao achado.
// Entrada e saida em px do mundo (1 u = 320 px) e segundos; por dentro roda em quadros fixos de 1/55 s, igual em qualquer FPS.
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <vector>

namespace petai {

constexpr float U = 320, FPS = 55;
constexpr int   TRAIL = 12;                      // rastro do dono, em quadros
constexpr float FOLLOW = 1.f / 11;               // fracao da distancia em x vencida por quadro
constexpr float TELE2 = 0.8f, TELE2_FAST = 1.5f; // (u^2) distancia ao quadrado que forca o teleporte: 286 px; 392 px em certos movimentos do dono
constexpr float STILL = 0.0025f;                 // (u/quadro) abaixo disso conta como parado
constexpr float GROUND_TOL = 0.2f;               // (u) tolerancia para assentar no piso
constexpr int   HIDE_SPAWN = 20, HIDE_ARRIVE = 15; // quadros invisivel ao surgir e ao chegar do teleporte
constexpr float RATE_CONST = 0.71f, RATE_FIXED = 0.4f; // fPetAttackRate e o fator fixo aplicado junto
constexpr float OWNER_MP_SCALE = 0.1f;           // golpe do mascote rende ao DONO 10% do MP que o mesmo golpe dele renderia

enum Motion { NONE = -1, WAIT, MOVE, JUMP_READY, JUMP_UP, JUMP_DOWN, START, WIN, LOSE, ATTACK, MAGIC, TELEPORT_READY, TELEPORT_ARRIVE, ROOM, SHOP, JUMP_LAND, GAME_LOADING, SHOP_ACTION, MOVE_END, MOTIONS };

struct Def {
    float distX = 0.15f, distY = 0;              // (u) fDistX: atras do dono; fDistY: altura extra so no desenho
    float regen = 0.00071f;                      // barra por quadro (PetSkill / ManaRegen); 0.00071 = cheia em 25,6 s
    int frames[MOTIONS] = {};                    // quadros a 55/s de cada movimento; 0 = sem animacao, passa direto
    std::vector<int> hits;                       // quadros do ATTACK que causam dano; vazio = meio da animacao [EST]
};

struct Owner {
    float x = 0, y = 0; int dir = 1;             // px, y para cima; dir +1 direita, -1 esquerda
    bool ground = true, alive = true;
    bool fast = false;                           // movimentos que alargam o limite de teleporte; quais sao nao foi identificado
    bool fire = false;                           // tecla do mascote apertada NESTE quadro
    float regenPct = 0, regenAdd = 0;            // bonus de recarga: pct em %, add em fracao
};
struct Enemy { float x, y; bool alive; };

struct Out {
    float x = 0, y = 0; int dir = 1;             // onde desenhar (ja interpolado)
    int motion = NONE, frame = 0; bool visible = false;
    bool attack = false;                         // o golpe comecou nesta chamada (som, efeito do circulo)
    int hits = 0;                                // quantos golpes de dano aplicar nesta chamada, a partir de (hitX, hitY, dir)
    float hitX = 0, hitY = 0;
    bool startFx = false, teleOut = false, teleIn = false;
};

using Ground = std::function<float(float x, float y)>;   // altura do piso sob o ponto, em px; NAN = sem piso

// Dano: base * damageFactor(bonus de ataque do mascote em fracao)
inline float damageFactor(float bonus = 0) { return RATE_CONST * RATE_FIXED * (1 + bonus); }

class Pet {
public:
    Def def;
    float gauge = 0, modeScale = 1;              // barra 0..1; modeScale 0.5 no modo 0x66 do cliente
    bool win = false, lose = false;              // ligar uma vez no fim da fase: toca quando o mascote para no chao
    // O original nao escolhe alvo: quem dispara e o jogador. autoFire dispara sozinho com inimigo perto [EST].
    bool autoFire = false; float autoX = 300, autoY = 160;   // px [EST]

    void reset(bool keepGauge = true) { float g = keepGauge ? gauge : 0; Def d = def; bool a = autoFire; float ms = modeScale; *this = Pet(); def = d; gauge = g; autoFire = a; modeScale = ms; }

    bool canFire() const { return shown && gauge >= 1 && !(motion >= WIN && motion <= TELEPORT_ARRIVE); }

    Out update(float dt, const Owner& o, const std::vector<Enemy>& foes = {}, const Ground& ground = nullptr) {
        out = Out(); own = o; gnd = &ground;
        shown = o.alive;                         // dono morto: some, congela no lugar e a barra para
        if (!shown) { acc = 0; return out; }
        bool want = o.fire;
        if (autoFire && !want) for (auto& e : foes) if (e.alive && std::fabs(e.x - o.x) < autoX && std::fabs(e.y - o.y) < autoY) { want = true; break; }
        if (want && motion != NONE && canFire()) { gauge = 0; dir = o.dir; set(ATTACK); out.attack = true; }   // gasta a barra inteira; para onde o dono olha
        acc += std::fmin(dt, 0.25f) * FPS;
        if (motion == NONE && acc < 1) acc = 1;  // nasce ja na primeira chamada
        while (acc >= 1) { acc -= 1; from = pos; tick(); }
        bool snap = hide > 0 || std::fabs(pos.x - from.x) > 0.3f || std::fabs(pos.y - from.y) > 0.3f;
        V p = snap ? pos : V{from.x + (pos.x - from.x) * acc, from.y + (pos.y - from.y) * acc};
        out.x = p.x * U; out.y = (p.y + def.distY) * U; out.dir = dir; out.motion = motion; out.frame = frame; out.visible = hide == 0;
        return out;
    }

private:
    struct V { float x = 0, y = 0; };
    struct Step { V p; int dir = 1; bool ground = true; };
    Step trail[TRAIL]; V pos, prev, from; Owner own; Out out; const Ground* gnd = nullptr;
    int motion = NONE, frame = 0, hide = 0, dir = 1; float acc = 0;
    bool touching = true, airborne = false, arrived = false, introDone = false, shown = false;

    void set(int m) { motion = m; frame = 0; if (m == TELEPORT_READY) out.teleOut = true; if (m == TELEPORT_ARRIVE) out.teleIn = true; }
    int length(int m) const { return def.frames[m] > 0 ? def.frames[m] : m == ATTACK ? 55 : 0; }   // golpe sem animacao: 1 s [EST]

    Step anchor() const {                        // ponto atras do dono, assentado no piso quando ele esta no chao
        Step s; s.dir = own.dir; s.ground = own.ground; s.p = {own.x / U - own.dir * def.distX, own.y / U};
        if (own.ground && gnd && *gnd) { float g = (*gnd)(s.p.x * U, (s.p.y + GROUND_TOL) * U) / U; if (std::fabs(s.p.y + def.distY - g) < GROUND_TOL) s.p.y = g; }
        return s;
    }

    void follow() {
        bool spawn = motion == NONE, arrive = motion == TELEPORT_ARRIVE && !arrived;
        if (spawn || arrive) {
            for (auto& s : trail) s = anchor();
            if (spawn) { set(START); hide = HIDE_SPAWN; from = trail[0].p; } else { hide = HIDE_ARRIVE; arrived = true; }
        }
        prev = pos; pos = trail[0].p; dir = trail[0].dir; touching = trail[0].ground; if (spawn || arrive) prev = from = pos;
        for (int i = 0; i + 1 < TRAIL; i++) trail[i] = trail[i + 1];
        trail[TRAIL - 1] = anchor();
        const V a = trail[0].p; float dx = trail[TRAIL - 1].p.x - a.x, dy = trail[TRAIL - 1].p.y - a.y;
        if (dx * dx + dy * dy > (own.fast ? TELE2_FAST : TELE2)) { if (motion != TELEPORT_ARRIVE) set(TELEPORT_READY); return; }
        // x: aproxima 1/11 por quadro. y: no chao alisa degraus; no ar repete o pulo do dono 11 quadros depois
        for (int i = 1; i + 1 < TRAIL; i++) { trail[i].p.x = a.x + dx * FOLLOW / i; if (trail[i].ground) trail[i].p.y = (trail[i - 1].p.y + trail[i + 1].p.y) / 2; }
    }

    void walkOrJump(int cur) {
        if (!touching) { if (!airborne) set(JUMP_READY); airborne = true; }
        else if (cur != JUMP_LAND) {
            bool still = std::fabs(pos.x - trail[0].p.x) < STILL;
            if (airborne) set(JUMP_LAND);
            else if (!still) { if (cur != MOVE) set(MOVE); }
            else if (cur == MOVE) set(MOVE_END);
            else if (cur != MOVE_END) { if (cur != WAIT) set(WAIT); if (win) { set(WIN); win = false; } else if (lose) { set(LOSE); lose = false; } }
            airborne = false;
        }
        if ((cur == JUMP_UP || (cur == JUMP_READY && frame > 4)) && pos.y < prev.y) set(JUMP_DOWN);
        if (cur == JUMP_DOWN && pos.y > prev.y) set(JUMP_UP);
    }

    void advance(int cur) {
        if (hide > 0) { hide--; return; }
        if (motion != cur) return;
        int n = length(cur); bool end = frame >= n - 1;
        switch (cur) {
        case JUMP_UP: case JUMP_DOWN: case WIN: case LOSE: if (!end) frame++; break;             // segura o ultimo quadro
        case START: case JUMP_LAND: case MOVE_END: if (end) set(WAIT); else frame++; break;
        case ATTACK: case MAGIC: if (end) set(TELEPORT_READY); else frame++; break;               // todo golpe termina voltando por teleporte
        case TELEPORT_READY: if (end) set(TELEPORT_ARRIVE); else frame++; break;
        case TELEPORT_ARRIVE: if (end) { set(WAIT); arrived = airborne = false; } else frame++; break;
        case JUMP_READY: if (end) set(pos.y >= prev.y ? JUMP_UP : JUMP_DOWN); else frame++; break;
        case WAIT: if (!introDone) { introDone = true; out.startFx = true; set(START); break; }   // entrada uma vez por fase
        default: if (n > 0) frame = (frame + 1) % n;
        }
    }

    void tick() {
        const int cur = motion;
        if (cur == ATTACK) {
            int n = 0; if (def.hits.empty()) n = frame == length(ATTACK) / 2; else for (int h : def.hits) n += h == frame;
            if (n) { out.hits += n; out.hitX = pos.x * U; out.hitY = pos.y * U; }
        }
        if (cur != ATTACK && cur != MAGIC && cur != TELEPORT_READY) {    // parado no lugar durante o golpe e a saida do teleporte
            follow();
            if (motion == cur && cur != WIN && cur != LOSE && cur != TELEPORT_ARRIVE && cur != START) walkOrJump(cur);
        }
        advance(cur);
        gauge = std::fmin(1.f, gauge + def.regen * (1 + own.regenPct / 100 + own.regenAdd) * modeScale);   // so o tempo enche; acertar golpe nao enche
    }
};

// Le dist_x=, dist_y=, mp_regen= e hits=a,b,c das linhas "pet <id>[_forma]" de pets.txt; campo ausente fica no padrao. Chave = id + forma * 1000, Luna (0) = 999.
inline std::map<int, Def> loadDefs(const char* path) {
    std::map<int, Def> r; FILE* f = fopen(path, "r"); if (!f) return r; char l[1024];
    while (fgets(l, sizeof l, f)) {
        if (strncmp(l, "pet ", 4)) continue;
        char* e; int id = (int)strtol(l + 4, &e, 10); if (!id) id = 999; if (*e == '_') id += atoi(e + 1) * 1000;
        Def d; auto num = [&](const char* k, float v) { const char* p = strstr(l, k); return p ? (float)atof(p + strlen(k)) : v; };
        d.distX = num(" dist_x=", d.distX); d.distY = num(" dist_y=", d.distY); d.regen = num(" mp_regen=", d.regen);
        if (const char* p = strstr(l, " hits=")) for (p += 6; *p >= '0' && *p <= '9';) { d.hits.push_back((int)strtol(p, &e, 10)); p = *e == ',' ? e + 1 : e; }
        r[id] = d;
    }
    fclose(f); return r;
}

// Mini-mascote voador dos itens PET_AI (classe CPetAI, arquivos PetAI*.stg): flutua perto do dono e nao usa barra nem tecla.
struct MiniDef { float gapX = -0.15f, gapY = 0.1f, scaleX = 0.1f, scaleY = 0.05f, speed = 1, rotate = 0, rotateSpeed = 0, track = 0.02f; };   // valores de PetAIAmy.stg
class Mini {
public:
    MiniDef def; float x = 0, y = 0; int dir = 1, anim = 0;      // px; anim 0..3 = PM_FLY1..4
    // (ox, oy) = ponto de referencia no corpo do dono; qual osso o cliente usa nao foi identificado: usar o peito [EST]
    void update(float dt, float ox, float oy, int ownerDir) {
        dir = ownerDir; float tx = ox / U + dir * def.gapX, ty = oy / U + def.gapY;
        if (!init) { cx = tx; cy = ty; init = true; }
        t += dt; float k = 1 - std::pow(1 - def.track, dt * FPS); cx += (tx - cx) * k; cy += (ty - cy) * k;   // MOVE_TRACK_RATE por quadro
        float a = std::cos(t * def.speed) * def.scaleX, b = std::sin(t * def.speed) * def.scaleY, w = def.rotate + t * def.rotateSpeed, c = std::cos(w), s = std::sin(w);
        x = (cx + a * c - b * s) * U; y = (cy + a * s + b * c) * U;
    }
    void animEnded() { int r = rand() % 10; anim = r < 7 ? 0 : r - 6; }   // 70% PM_FLY1, 10% cada uma das outras tres
private:
    float cx = 0, cy = 0, t = 0; bool init = false;
};

}  // namespace petai
