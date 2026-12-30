// ai_vm.h - interpretador da IA de monstros (IR de tools/ai_export.py, spec em docs/ai.md). Header-only, C++17.
//
// COMO INTEGRAR (o host = monstro da engine):
//  1. Uma vez: aivm::DamageTable dt; dt.load("converted/stages/_mon/ai/damage.txt");
//     Por monstro do estagio: aivm::MonsterInfo mi; mi.load("<_mon>/<slug>_ai.txt")  (ai, init, walkspeed, motion->anim)
//     auto prog = aivm::AiProgram::load("<_mon>/ai/" + mi.ai + ".ai", &dt);   // 1 programa por AI (compartilhe entre monstros)
//  2. Implemente aivm::AiHost (1 objeto por monstro, ou um so reapontado antes de cada chamada):
//     - corpo: getX/getY/setX/setY (mundo, y p/ cima, pes), get/setSpeedX/Y (un. mundo/frame; speedX RELATIVO ao facing:
//       + = para frente [EST]), isRight/setRight, isContact (no chao), getHP/setHP/getMaxHP, walkSpeed/runSpeed (_ai.txt).
//     - anim: setMotion(frm) e chamado em todo SetState (mapeie via MonsterInfo::motions; '-' -> anim idle);
//       lastFrame() = nframes-1 da motion atual.
//     - alvos: playerCount()/player(i) -> AiTarget{x,y (pes, mundo), w,h, alive, contact, right}.
//     - fisica: setNoCheckContact(n) (ignorar chao n frames), setIgnoreFHCheck, setFly/getFly, setPushCheck. Gravidade,
//       atrito e colisao sao do host (nao existem no lua).
//     - combate: addDamage(def, dtName, kind, args, n) cria a hitbox/projetil (def = Damage[DT] ja com PARENT
//       resolvido; pode ser nullptr). endMonster() remove o monstro. rand01() em [0,1).
//     - resto (opcional): playSound, get/setMapTemp (variaveis do estagio), ext() p/ metodos fora do nucleo
//       (SummonMonster, timers, chefes...) e getField/setField (pMon.fX etc). Default = nil/no-op.
//  3. Spawn: aivm::AiInstance inst; aivm::start(inst, *prog, monIdx, host, mi.init.c_str());  (roda Init, estado = 1o state)
//  4. Todo frame logico (55 Hz), ANTES da fisica do host: aivm::tick(inst, host);
//     tick: callback Land (se isContact passou false->true), Func(idx,iFrame) do estado, triggers do estado, avanca iFrame.
//  5. Ao receber golpe (host ja descontou HP): aivm::onDamage(inst, host, attackType, attackDir);
//     -> RegistReaction (salvo SuperArmor/Invincible), callback Damage e, se HP<=0, callback Die (uma vez).
//     Se aivm::moveCheck(inst) e o monstro bateu em parede/borda andando: aivm::onMoveFail(inst, host).
//  6. inst.ended => EndMonster foi chamado (remova). aivm::stateName(inst) p/ debug.
// Unidades: caixas de CheckTargetInRange/SetTarget em px GC (1 un. mundo = 400 px GC), convertidas aqui.
// Desempenho: sem alocacao por frame (pilha estatica, strings internadas, metodos resolvidos na carga). Alocam so:
// construtor (tbl) e closure executados em runtime (raros, chefes) e '..' com string inedita. NAO thread-safe.
// Triggers [EST, difere de docs/ai.md]: AICheckFrame = intervalo de sondagem; quando o AIFunc decide (chama
// ResetDelay) esse trigger espera DelayFrame. Contadores persistem entre estados (so contam no estado deles).
// (A leitura "ResetDelay zera todos" travava tudo: Check_Targeting a cada 10 frames impedia Walk/Attack; e rearmar
// na troca de estado impedia o Attack01 do Orc, ja que WAIT<->WALK alterna a cada 55 frames.)
// Limitacoes: retorno de 1 valor por funcao; closures capturam por valor (copia no momento da criacao).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace aivm {

// ------------------------------------------------------------------ strings internadas
struct StrPool {
    std::unordered_map<std::string, int> map;
    std::deque<std::string> strs;
    int intern(const std::string& s) {
        auto it = map.find(s);
        if (it != map.end()) return it->second;
        int id = (int)strs.size(); strs.push_back(s); map.emplace(s, id); return id;
    }
    static StrPool& get() { static StrPool p; return p; }
};
inline int S(const std::string& s) { return StrPool::get().intern(s); }
inline const char* CS(int id) { return id >= 0 ? StrPool::get().strs[id].c_str() : ""; }

// ------------------------------------------------------------------ valores
enum class VT : uint8_t { Nil, Bool, Num, Str, Sym, Tab, Fn, Obj };
struct Table; struct Closure;
struct Value {
    VT t = VT::Nil;
    union { double n; int i; bool b; Table* tab; Closure* cl; };
    Value() : n(0) {}
    static Value num(double v) { Value r; r.t = VT::Num; r.n = v; return r; }
    static Value boolean(bool v) { Value r; r.t = VT::Bool; r.b = v; return r; }
    static Value str(int id) { Value r; r.t = VT::Str; r.i = id; return r; }
    static Value sym(int id) { Value r; r.t = VT::Sym; r.i = id; return r; }
    static Value obj(int idx) { Value r; r.t = VT::Obj; r.i = idx; return r; }   // -1 = MonsterManager, >=0 = monstro
    bool truthy() const { return !(t == VT::Nil || (t == VT::Bool && !b)); }
    double toNum() const {
        switch (t) {
        case VT::Num: return n;
        case VT::Bool: return b ? 1.0 : 0.0;
        case VT::Str: return atof(CS(i));
        default: return 0.0;
        }
    }
};
inline bool rawEq(const Value& a, const Value& b) {
    if (a.t != b.t) return false;
    switch (a.t) {
    case VT::Nil: return true;
    case VT::Bool: return a.b == b.b;
    case VT::Num: return a.n == b.n;
    case VT::Str: case VT::Sym: case VT::Obj: return a.i == b.i;
    case VT::Tab: return a.tab == b.tab;
    case VT::Fn: return a.cl == b.cl;
    }
    return false;
}
// '==' do IR: true==1 / false==0 aceitos [EST] (o lua mistura TRUE=1 e ==true); Str==Sym pelo nome.
inline bool looseEq(const Value& a, const Value& b) {
    if ((a.t == VT::Bool && b.t == VT::Num) || (a.t == VT::Num && b.t == VT::Bool)) return a.toNum() == b.toNum();
    if ((a.t == VT::Str && b.t == VT::Sym) || (a.t == VT::Sym && b.t == VT::Str)) return a.i == b.i;
    return rawEq(a, b);
}

struct Table {
    std::vector<Value> arr;                         // chaves 1..n
    std::vector<std::pair<Value, Value>> hash;
    Value get(const Value& k) const {
        if (k.t == VT::Num) { double d = k.n; if (d >= 1 && d <= arr.size() && d == std::floor(d)) return arr[size_t(d) - 1]; }
        for (auto& kv : hash) if (rawEq(kv.first, k)) return kv.second;
        return Value();
    }
    void set(const Value& k, const Value& v) {
        if (k.t == VT::Nil) return;
        if (k.t == VT::Num && k.n == std::floor(k.n) && k.n >= 1) {
            size_t i = size_t(k.n);
            if (i <= arr.size()) { arr[i - 1] = v; return; }
            if (i == arr.size() + 1) { arr.push_back(v); return; }
        }
        for (auto& kv : hash) if (rawEq(kv.first, k)) { kv.second = v; return; }
        hash.emplace_back(k, v);
    }
};
struct Closure { int fn; std::vector<Value> caps; };   // fn < 0 = nativa (-1-id)

// ------------------------------------------------------------------ dano (damage.txt)
struct DamageDef {
    int name = -1;
    std::vector<std::pair<std::string, std::string>> kv;
    float life = 0, scaleX = 0, scaleYPerX = 0, locX = 0, locY = 0, toPlayer = 0, xspeed = 0, yspeed = 0, speedX = 0, speedY = 0;
    const char* get(const char* key) const { for (auto& p : kv) if (p.first == key) return p.second.c_str(); return nullptr; }
    float f(const char* key, float d = 0) const { const char* v = get(key); return v ? (float)atof(v) : d; }
};
struct DamageTable {
    std::vector<DamageDef> defs;
    std::unordered_map<int, int> byName;
    const DamageDef* find(int strid) const { auto it = byName.find(strid); return it == byName.end() ? nullptr : &defs[it->second]; }
    bool load(const std::string& path) {
        FILE* fp = fopen(path.c_str(), "rb"); if (!fp) return false;
        char line[8192];
        while (fgets(line, sizeof line, fp)) {
            if (strncmp(line, "dt ", 3)) continue;
            DamageDef d; char* save = nullptr; char* tok = strtok_r(line + 3, " \t\r\n", &save);
            if (!tok) continue;
            d.name = S(tok);
            while ((tok = strtok_r(nullptr, " \t\r\n", &save))) {
                char* eq = strchr(tok, '='); if (!eq) continue; *eq = 0;
                d.kv.emplace_back(tok, eq + 1);
            }
            byName[d.name] = (int)defs.size(); defs.push_back(std::move(d));
        }
        fclose(fp);
        for (auto& d : defs) {                       // heranca PARENT (so nomes DT_*; numeros = template do exe, ignorado)
            const char* par = d.get("PARENT");
            for (int depth = 0; par && depth < 8; depth++) {
                auto it = byName.find(S(par)); if (it == byName.end()) break;
                const DamageDef& p = defs[it->second];
                for (auto& kv : p.kv) if (kv.first != "PARENT" && !d.get(kv.first.c_str())) d.kv.push_back(kv);
                par = p.get("PARENT");
            }
            d.life = d.f("START_LIFE"); d.scaleX = d.f("START_SCALE_X"); d.scaleYPerX = d.f("SCALE_Y_PER_X", 1);
            d.locX = d.f("START_LOCATE_X"); d.locY = d.f("START_LOCATE_Y"); d.toPlayer = d.f("DAMAGETO_PLAYER");
            d.xspeed = d.f("DAMAGE_XSPEED"); d.yspeed = d.f("DAMAGE_YSPEED"); d.speedX = d.f("SPEED_X"); d.speedY = d.f("SPEED_Y");
        }
        return true;
    }
};

// ------------------------------------------------------------------ <slug>_ai.txt
struct MonsterInfo {
    std::string ai, init; float walkSpeed = 0;
    std::vector<std::pair<std::string, std::string>> motions;   // frm -> anim .bin ('-' = sem anim)
    const char* anim(const char* frm) const { for (auto& m : motions) if (m.first == frm) return m.second.c_str(); return nullptr; }
    bool load(const std::string& path) {
        FILE* fp = fopen(path.c_str(), "rb"); if (!fp) return false;
        char l[1024], a[512], b[512];
        while (fgets(l, sizeof l, fp)) {
            if (sscanf(l, "ai %511s", a) == 1) ai = a;
            else if (sscanf(l, "init %511s", a) == 1) init = a;
            else if (sscanf(l, "walkspeed %f", &walkSpeed) == 1) {}
            else if (sscanf(l, "motion %511s %511s", a, b) == 2) motions.emplace_back(a, b);
        }
        fclose(fp); return true;
    }
};

// ------------------------------------------------------------------ interface com a engine
struct AiTarget { float x = 0, y = 0, w = 0, h = 0; bool alive = true, contact = true, right = true; };
enum class DamageKind : uint8_t { Normal, Locate, LocateAngle, Speed, Static, Static2, Angle, LocateDirect, Other };

struct AiHost {
    virtual ~AiHost() {}
    virtual float getX() = 0; virtual float getY() = 0; virtual void setX(float) = 0; virtual void setY(float) = 0;
    virtual float getSpeedX() = 0; virtual float getSpeedY() = 0; virtual void setSpeedX(float) = 0; virtual void setSpeedY(float) = 0;
    virtual bool isRight() = 0; virtual void setRight(bool) = 0;
    virtual bool isContact() = 0;
    virtual float getHP() = 0; virtual void setHP(float) {} virtual float getMaxHP() { return getHP(); }
    virtual float walkSpeed() = 0; virtual float runSpeed() { return walkSpeed() * 2; }   // [EST] run = 2*walk
    virtual void setMotion(const char* frm) = 0;
    virtual int lastFrame() = 0;
    virtual int playerCount() = 0; virtual AiTarget player(int i) = 0;
    virtual void setNoCheckContact(int) {} virtual void setIgnoreFHCheck(bool) {}
    virtual void setFly(bool) {} virtual bool getFly() { return false; } virtual void setPushCheck(bool) {}
    virtual void endMonster() {}
    // args = floats depois do DT (Locate: x,y[,..]; Angle: ang; Speed: sx,sy; LocateAngle: x,y,ang...). Caixa/velocidades
    // de def estao em unidades de mundo relativas ao monstro e espelham com o facing.
    virtual void addDamage(const DamageDef* def, int dtName, DamageKind kind, const float* args, int nargs) {}
    virtual float rand01() { static uint32_t s = 2463534242u; s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s >> 8) * (1.0f / 16777216.0f); }
    virtual void playSound(int) {}
    virtual void effect(const char* method, const Value* args, int nargs) {}   // AddParticle* / PlaySound / EarthQuake: so visual
    virtual float getMapTemp(int i) { return (i >= 0 && i < 64) ? mapTemp_[i] : 0; }
    virtual void setMapTemp(int i, float v) { if (i >= 0 && i < 64) mapTemp_[i] = v; }
    // obj = -1 (MonsterManager) ou indice do monstro; method/field = id do StrPool (CS(id) = nome)
    virtual Value ext(int obj, int method, const Value* args, int nargs) { return Value(); }
    virtual Value getField(int obj, int field) { return Value(); }
    virtual void setField(int obj, int field, const Value& v) {}
private:
    float mapTemp_[64] = {};
};

// ------------------------------------------------------------------ IR compilado
enum EOp : uint8_t { E_NUM, E_STR, E_NIL, E_TRUE, E_FALSE, E_LOCAL, E_UPVAL, E_GLOBAL, E_SYM, E_INDEX, E_CALL, E_METHOD,
    E_TABLE, E_KV, E_NOT, E_NEG, E_LEN, E_ADD, E_SUB, E_MUL, E_DIV, E_MOD, E_POW, E_CONCAT, E_EQ, E_NE, E_LT, E_GT, E_LE, E_GE,
    E_AND, E_OR, E_CLOSURE };
struct Expr { uint8_t op = E_NIL; int a = -1, b = -1, id = 0, argBegin = 0, argCount = 0; double num = 0; };
enum SOp : uint8_t { S_LOCAL, S_SET, S_CALL, S_IF, S_WHILE, S_REPEAT, S_FORNUM, S_FORIN, S_DO, S_RETURN, S_BREAK };
struct Stmt { uint8_t op = S_CALL; int a = -1, body = -1, body2 = -1, l1 = 0, n1 = 0, l2 = 0, n2 = 0, slot = 0, flag = 0; };
struct Block { int begin = 0, count = 0; };
struct FuncDef { int name = -1, nparams = 0, nslots = 0, body = -1; std::vector<int> capSlots; };
struct StateDef { int name = -1, motion = -1, func = -1, movefail = -1; bool movecheck = false, falldown = false; std::vector<int> trigs; };
struct TrigDef { int state = 0, check = 0, delay = 0, func = -1; };

#define AIVM_METHODS(X) X(GetMonster) X(SetState) X(CheckState) X(CheckPreState) X(GetState) X(GetLastFrame) X(GetFrame) \
  X(SetFrameLock) X(GetFrameLock) X(SetSpeedX) X(SetSpeedY) X(GetSpeedX) X(GetSpeedY) X(SetSuperArmor) X(IsSuperArmor) \
  X(SetInvincible) X(SetInvincibleFrame) X(ResetDelay) X(SetDelay) X(CheckTargetInRange) X(SetTarget) X(ReleaseTarget) \
  X(IsTarget) X(TurnToTarget) X(GetTargetX) X(GetTargetY) X(GetTargetIsContact) X(GetTargetIsRight) X(SetTargetNearPlayer) \
  X(SetTargetAllRange) X(SetTargetToPlayer) X(GetEnemyCntInRange) X(CheckPlayerInRange) X(ComputeAngleToTarget) \
  X(GetAngleToTarget) X(RegistReaction) X(FloatRand) X(FloatAbs) X(SetPushCheck) X(GetIsRight) X(SetIsRight) X(SetRight) \
  X(Turn) X(SetNoCheckContact) X(SetIgnoreFHCheck) X(GetHP) X(SetHP) X(GetMaxHP) X(GetWalkSpeed) X(GetRunSpeed) \
  X(GetIsContact) X(GetX) X(GetY) X(SetX) X(SetY) X(SetDownDelay) X(GetDownDelay) X(SetMapTempValue) X(GetMapTempValue) \
  X(EndMonster) X(AddCountValue) X(SetCountValue) X(GetCountValue) X(SetFly) X(GetFly) X(AddDamage) X(AddDamageWithLocate) \
  X(AddDamageWithLocateAngle) X(AddDamageWithSpeed) X(AddDamageWithStatic) X(AddDamageWithStatic2) X(AddDamageWithAngle) \
  X(AddDamageWithLocateDirect) X(SetNoChangeState) X(IsHost) X(PlaySound) X(GetMonsterIndex) X(IsLive) X(SetInitAI) \
  X(GetInitAI) X(SetAttackPoint) X(GetAttackPoint) X(SetDamageDiff) X(GetDamageDiff)
enum MethodId : int16_t { M_EXT = 0, M_NOOP,
#define AIVM_X(n) M_##n,
    AIVM_METHODS(AIVM_X)
#undef AIVM_X
    M_COUNT };
inline int methodId(int strid) {
    static std::unordered_map<int, int> m;
    if (m.empty()) {
        int k = M_NOOP + 1;
#define AIVM_X(n) m[S(#n)] = k++;
        AIVM_METHODS(AIVM_X)
#undef AIVM_X
        const char* noop = "AddParticleNoDirection AddParticle AddTraceParticleToBone AddTraceParticle AddTraceParticleOffset "
            "AddTraceParticleDieToClear ToggleRender StartText EarthQuake SetDrawSlash CameraVib SkillReadyEffectNoStop SkillReadyEffect "
            "AddParticleBorn AddTraceParticleNoDirection AddParticleToChildMeshBone ClearTraceIcon SetShakeEffectFrame SetChildMeshMotion "
            "SetChildMeshMotion_Front ClearChildMeshOneTimeMotion EarthQuakeWithRange ToggleMonsterInfo AddParticleModel StartAfterImage "
            "EndAfterImage SetTitleText SetRealMiniMap_AddTexture SetRealMiniMap_BaseRender SetRealMiniMap_StaticScale SetTexture "
            "AddBlackHoleEffect ToggleExtraMesh ToggleExtraMeshAll SetMeshRender SetShieldEffect SetZPos KamikiLightningReady "
            "KamikiLightning SetEarthQuake EndBlur RenderHitNumber AddParticleArg FlashScreen SendMonsterKill ToggleBaseMesh RenderBox "
            "BroadInGameMessage SetMagicEffect ClearMagicEffect SetMagicPlayerEffect ClearMagicPlayerEffect AddParticleNoDirectionPos";
        std::string w; for (const char* p = noop;; p++) { if (*p == ' ' || !*p) { if (!w.empty()) m[S(w)] = M_NOOP; w.clear(); if (!*p) break; } else w += *p; }
    }
    auto it = m.find(strid); return it == m.end() ? M_EXT : it->second;
}
enum NativeId { N_ABS, N_SIN, N_COS, N_FLOOR, N_CEIL, N_MOD, N_SQRT, N_RANDOM, N_MAX, N_MIN, N_TYPE, N_PRINT, N_PAIRS,
    N_TOSTRING, N_TONUMBER, N_GETN, N_INSERT, N_COUNT };

struct AiProgram {
    std::string name;
    std::vector<StateDef> states; std::vector<TrigDef> trigs;
    int cbLand = -1, cbDie = -1, cbDamage = -1;          // slots globais
    std::vector<Expr> ex; std::vector<int> exl; std::vector<Stmt> st; std::vector<int> stl; std::vector<Block> blocks;
    std::vector<FuncDef> fns; std::vector<int> il;
    std::vector<Value> globals; std::unordered_map<int, int> gmap;
    std::deque<Table> tables; std::deque<Closure> closures;
    const DamageTable* dmg = nullptr;
    int mainBlock = -1, mainSlots = 0, warnings = 0;
    bool verbose = false, mainRan = false;

    int global(int strid) {
        auto it = gmap.find(strid); if (it != gmap.end()) return it->second;
        int g = (int)globals.size(); globals.emplace_back(); gmap[strid] = g; return g;
    }
    int findGlobal(const char* n) const { auto it = gmap.find(S(n)); return it == gmap.end() ? -1 : it->second; }
    int stateIndex(int strid) const { for (size_t i = 0; i < states.size(); i++) if (states[i].name == strid) return (int)i; return -1; }
    Table* newTable() { tables.emplace_back(); return &tables.back(); }
    Value newClosure(int fn) { closures.push_back(Closure{fn, {}}); Value v; v.t = VT::Fn; v.cl = &closures.back(); return v; }
    void warn(const char* fmt, const char* a = "", const char* b = "") {
        if (warnings++ < 20) { fprintf(stderr, "[ai %s] ", name.c_str()); fprintf(stderr, fmt, a, b); fputc('\n', stderr); }
    }
    static std::unique_ptr<AiProgram> load(const std::string& path, const DamageTable* dt, std::string* err = nullptr);
};

// ------------------------------------------------------------------ compilador (texto IR -> arvore)
namespace detail {
struct SN { bool list = false, isStr = false; std::string atom; std::vector<SN> kids; };
struct Line { std::string kw; std::vector<SN> args; int no = 0; };

inline bool tokenizeLine(const std::string& s, size_t p, std::vector<SN>& out) {
    std::vector<SN*> stk; auto push = [&](SN&& n) -> SN* {
        if (stk.empty()) { out.push_back(std::move(n)); return &out.back(); }
        stk.back()->kids.push_back(std::move(n)); return &stk.back()->kids.back(); };
    // obs: ponteiros em stk ficam validos pois so se insere no ultimo nivel aberto
    while (p < s.size()) {
        char c = s[p];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { p++; continue; }
        if (c == '(') { SN n; n.list = true; SN* q = push(std::move(n)); stk.push_back(q); p++; continue; }
        if (c == ')') { if (stk.empty()) return false; stk.pop_back(); p++; continue; }
        SN n;
        if (c == '"') {
            n.isStr = true; p++;
            while (p < s.size() && s[p] != '"') { if (s[p] == '\\' && p + 1 < s.size()) { p++; char e = s[p]; n.atom += e == 'n' ? '\n' : e == 't' ? '\t' : e; } else n.atom += s[p]; p++; }
            p++;
        } else {
            while (p < s.size() && s[p] != ' ' && s[p] != '(' && s[p] != ')' && s[p] != '\t' && s[p] != '\r') n.atom += s[p++];
        }
        push(std::move(n));
    }
    return stk.empty();
}
inline bool isNumber(const std::string& a, double& v) {
    if (a.empty()) return false; char c = a[0];
    if (!(isdigit((unsigned char)c) || ((c == '-' || c == '.') && a.size() > 1 && (isdigit((unsigned char)a[1]) || a[1] == '.')))) return false;
    char* e; v = strtod(a.c_str(), &e); return *e == 0;
}

struct FnCtx {
    int fn = -1; bool isMain = false; FnCtx* parent = nullptr;
    std::vector<std::pair<int, int>> scope;   // (nome, slot)
    int nslots = 0, maxslots = 0;
    int declare(int name) { int s = nslots++; if (nslots > maxslots) maxslots = nslots; scope.emplace_back(name, s); return s; }
};

struct Compiler {
    AiProgram& P; std::vector<Line>& L; size_t pos = 0; std::string err;
    Compiler(AiProgram& p, std::vector<Line>& l) : P(p), L(l) {}

    int addE(const Expr& e) { P.ex.push_back(e); return (int)P.ex.size() - 1; }
    int addS(const Stmt& s) { P.st.push_back(s); return (int)P.st.size() - 1; }
    int addB(const std::vector<int>& v) { Block b; b.begin = (int)P.stl.size(); b.count = (int)v.size(); P.stl.insert(P.stl.end(), v.begin(), v.end()); P.blocks.push_back(b); return (int)P.blocks.size() - 1; }
    int exprList(FnCtx& c, const std::vector<SN>& v, size_t from) {
        std::vector<int> ids; for (size_t i = from; i < v.size(); i++) ids.push_back(expr(c, v[i]));
        int b = (int)P.exl.size(); P.exl.insert(P.exl.end(), ids.begin(), ids.end()); return b;
    }
    int resolve(FnCtx& c, int name, Expr& e) {   // preenche op/id
        for (int i = (int)c.scope.size() - 1; i >= 0; i--) if (c.scope[i].first == name) { e.op = E_LOCAL; e.id = c.scope[i].second; return 0; }
        if (c.parent && !c.parent->isMain) {
            for (int i = (int)c.parent->scope.size() - 1; i >= 0; i--) if (c.parent->scope[i].first == name) {
                auto& caps = P.fns[c.fn].capSlots; int slot = c.parent->scope[i].second;
                int k = -1; for (size_t j = 0; j < caps.size(); j++) if (caps[j] == slot) k = (int)j;
                if (k < 0) { k = (int)caps.size(); caps.push_back(slot); }
                e.op = E_UPVAL; e.id = k; return 0;
            }
        }
        e.op = E_GLOBAL; e.id = P.global(name); return 0;
    }
    int expr(FnCtx& c, const SN& n) {
        Expr e;
        if (!n.list) {
            double v;
            if (n.isStr) { e.op = E_STR; e.id = S(n.atom); }
            else if (isNumber(n.atom, v)) { e.op = E_NUM; e.num = v; }
            else if (n.atom == "true") e.op = E_TRUE;
            else if (n.atom == "false") e.op = E_FALSE;
            else if (n.atom == "nil" || n.atom.empty()) e.op = E_NIL;
            else resolve(c, S(n.atom), e);
            return addE(e);
        }
        if (n.kids.empty()) return addE(e);
        const SN& h = n.kids[0];
        if (h.list || h.isStr) return expr(c, h);   // nao deveria ocorrer
        const std::string& op = h.atom; size_t nk = n.kids.size();
        auto K = [&](size_t i) { return i < nk ? expr(c, n.kids[i]) : addE(Expr()); };
        if (op == "sym") { e.op = E_SYM; int nm = S(nk > 1 ? n.kids[1].atom : ""); e.id = P.global(nm); e.b = nm; return addE(e); }
        if (op == ".") { e.op = E_INDEX; e.a = K(1); Expr k; k.op = E_STR; k.id = S(nk > 2 ? n.kids[2].atom : ""); e.b = addE(k); return addE(e); }
        if (op == "[]") { e.op = E_INDEX; e.a = K(1); e.b = K(2); return addE(e); }
        if (op == "call") { e.op = E_CALL; e.a = K(1); e.argCount = (int)(nk > 2 ? nk - 2 : 0); e.argBegin = exprList(c, n.kids, 2); return addE(e); }
        if (op == ":") {
            e.op = E_METHOD; e.a = K(1); e.id = S(nk > 2 ? n.kids[2].atom : ""); e.b = methodId(e.id);
            e.argCount = (int)(nk > 3 ? nk - 3 : 0); e.argBegin = exprList(c, n.kids, 3); return addE(e);
        }
        if (op == "tbl") { e.op = E_TABLE; e.argCount = (int)nk - 1; e.argBegin = exprList(c, n.kids, 1); return addE(e); }
        if (op == "kv") { e.op = E_KV; e.a = K(1); e.b = K(2); return addE(e); }
        if (op == "not") { e.op = E_NOT; e.a = K(1); return addE(e); }
        if (op == "neg") { e.op = E_NEG; e.a = K(1); return addE(e); }
        if (op == "len") { e.op = E_LEN; e.a = K(1); return addE(e); }
        static const struct { const char* s; EOp o; } bin[] = { {"+", E_ADD}, {"-", E_SUB}, {"*", E_MUL}, {"/", E_DIV}, {"%", E_MOD},
            {"^", E_POW}, {"..", E_CONCAT}, {"==", E_EQ}, {"~=", E_NE}, {"<", E_LT}, {">", E_GT}, {"<=", E_LE}, {">=", E_GE},
            {"and", E_AND}, {"or", E_OR} };
        for (auto& bo : bin) if (op == bo.s) { e.op = bo.o; e.a = K(1); e.b = K(2); return addE(e); }
        // lista sem operador: (a) -> a
        if (nk == 1) return expr(c, h);
        err = "operador desconhecido: " + op; return addE(e);
    }
    int target(FnCtx& c, const SN& n) { return expr(c, n); }   // E_LOCAL/E_UPVAL/E_GLOBAL/E_SYM/E_INDEX

    // compila "fn/closure Nome (params)" a partir da linha atual (ja consumida)
    int function(FnCtx* parent, const Line& ln) {
        FuncDef f; f.name = S(ln.args.size() > 0 ? ln.args[0].atom : "?");
        P.fns.push_back(f); int fi = (int)P.fns.size() - 1;
        FnCtx c; c.fn = fi; c.parent = parent;
        if (ln.args.size() > 1) for (auto& p : ln.args[1].kids) c.declare(S(p.atom));
        P.fns[fi].nparams = c.nslots;
        std::string term; int body = block(c, term);
        if (term != "end") err = "fn sem end: " + std::string(CS(f.name)); else pos++;
        P.fns[fi].body = body; P.fns[fi].nslots = c.maxslots;
        return fi;
    }
    int ifStmt(FnCtx& c, int cond) {
        Stmt s; s.op = S_IF; s.a = cond; std::string term; s.body = block(c, term);
        if (term == "elseif") {
            const Line& ln = L[pos++];
            int c2 = ln.args.empty() ? addE(Expr()) : expr(c, ln.args[0]);
            int inner = ifStmt(c, c2); s.body2 = addB({inner});
        } else if (term == "else") {
            pos++; std::string t2; s.body2 = block(c, t2);
            if (t2 == "end") pos++; else err = "else sem end";
        } else if (term == "end") pos++;
        else err = "if sem end";
        return addS(s);
    }
    int block(FnCtx& c, std::string& term) {
        size_t mark = c.scope.size(); int slotMark = c.nslots;
        std::vector<int> v; term.clear();
        while (pos < L.size() && err.empty()) {
            const Line& ln = L[pos]; const std::string& kw = ln.kw;
            if (kw == "end" || kw == "elseif" || kw == "else" || kw == "until") { term = kw; break; }
            pos++;
            int si = stmt(c, ln); if (si >= 0) v.push_back(si);
        }
        c.scope.resize(mark); c.nslots = slotMark;
        return addB(v);
    }
    int stmt(FnCtx& c, const Line& ln) {
        const std::string& kw = ln.kw; const auto& A = ln.args; Stmt s;
        if (kw == "fn" || kw == "localfn") {
            int fi = function(nullptr, ln);
            Value fv = P.newClosure(fi);
            if (c.isMain) { P.globals[P.global(P.fns[fi].name)] = fv; return -1; }
            // fn aninhada (nao ocorre no IR atual): vira local
            s.op = S_LOCAL; Expr e; e.op = E_CLOSURE; e.id = fi; int ei = addE(e);
            s.l2 = (int)P.exl.size(); P.exl.push_back(ei); s.n2 = 1;
            s.l1 = (int)P.il.size(); P.il.push_back(c.declare(P.fns[fi].name)); s.n1 = 1; return addS(s);
        }
        if (kw == "closure") {
            int name = S(A.empty() ? "?" : A[0].atom);
            int slot = c.isMain ? -1 : c.declare(name);   // declarado antes: permite recursao
            int fi = function(&c, ln);
            Expr e; e.op = E_CLOSURE; e.id = fi; int ei = addE(e);
            if (c.isMain) { Expr t; t.op = E_GLOBAL; t.id = P.global(name); int ti = addE(t);
                s.op = S_SET; s.l1 = (int)P.exl.size(); P.exl.push_back(ti); s.n1 = 1; s.l2 = (int)P.exl.size(); P.exl.push_back(ei); s.n2 = 1; return addS(s); }
            s.op = S_LOCAL; s.l2 = (int)P.exl.size(); P.exl.push_back(ei); s.n2 = 1;
            s.l1 = (int)P.il.size(); P.il.push_back(slot); s.n1 = 1; return addS(s);
        }
        if (kw == "local") {
            const SN* names = A.size() > 0 ? &A[0] : nullptr; const SN* vals = A.size() > 1 ? &A[1] : nullptr;
            std::vector<int> ve; if (vals) for (auto& k : vals->kids) ve.push_back(expr(c, k));
            s.l2 = (int)P.exl.size(); P.exl.insert(P.exl.end(), ve.begin(), ve.end()); s.n2 = (int)ve.size();
            if (c.isMain) {   // local de arquivo = global do programa
                s.op = S_SET; std::vector<int> ts;
                if (names) for (auto& k : names->kids) { Expr t; t.op = E_GLOBAL; t.id = P.global(S(k.atom)); ts.push_back(addE(t)); }
                s.l1 = (int)P.exl.size(); P.exl.insert(P.exl.end(), ts.begin(), ts.end()); s.n1 = (int)ts.size(); return addS(s);
            }
            s.op = S_LOCAL; std::vector<int> sl; if (names) for (auto& k : names->kids) sl.push_back(c.declare(S(k.atom)));
            s.l1 = (int)P.il.size(); P.il.insert(P.il.end(), sl.begin(), sl.end()); s.n1 = (int)sl.size(); return addS(s);
        }
        if (kw == "set") {
            s.op = S_SET; std::vector<int> ts, ve;
            if (A.size() > 0) for (auto& k : A[0].kids) ts.push_back(target(c, k));
            if (A.size() > 1) for (auto& k : A[1].kids) ve.push_back(expr(c, k));
            s.l1 = (int)P.exl.size(); P.exl.insert(P.exl.end(), ts.begin(), ts.end()); s.n1 = (int)ts.size();
            s.l2 = (int)P.exl.size(); P.exl.insert(P.exl.end(), ve.begin(), ve.end()); s.n2 = (int)ve.size();
            return addS(s);
        }
        if (kw == "call") { s.op = S_CALL; s.a = A.empty() ? addE(Expr()) : expr(c, A[0]); return addS(s); }
        if (kw == "if") return ifStmt(c, A.empty() ? addE(Expr()) : expr(c, A[0]));
        if (kw == "while") {
            s.op = S_WHILE; s.a = A.empty() ? addE(Expr()) : expr(c, A[0]); std::string t; s.body = block(c, t);
            if (t == "end") pos++; else err = "while sem end"; return addS(s);
        }
        if (kw == "repeat") {
            s.op = S_REPEAT; std::string t; s.body = block(c, t);
            if (t == "until") { const Line& u = L[pos++]; s.a = u.args.empty() ? addE(Expr()) : expr(c, u.args[0]); } else err = "repeat sem until";
            return addS(s);
        }
        if (kw == "do") { s.op = S_DO; std::string t; s.body = block(c, t); if (t == "end") pos++; else err = "do sem end"; return addS(s); }
        if (kw == "for") {
            s.op = S_FORNUM; std::vector<int> ve;
            for (size_t i = 1; i < 4; i++) ve.push_back(i < A.size() ? expr(c, A[i]) : -1);
            if (ve[2] < 0) { Expr one; one.op = E_NUM; one.num = 1; ve[2] = addE(one); }
            s.l2 = (int)P.exl.size(); P.exl.insert(P.exl.end(), ve.begin(), ve.end()); s.n2 = 3;
            size_t mark = c.scope.size(); int sm = c.nslots;
            s.slot = c.declare(S(A.empty() ? "?" : A[0].atom));
            std::string t; s.body = block(c, t); if (t == "end") pos++; else err = "for sem end";
            c.scope.resize(mark); c.nslots = sm; return addS(s);
        }
        if (kw == "forin") {
            s.op = S_FORIN;
            const SN* ex = (A.size() > 1 && !A[1].kids.empty()) ? &A[1].kids[0] : nullptr;
            // (call pairs T) / (call ipairs T): iteracao nativa
            if (ex && ex->list && ex->kids.size() == 3 && ex->kids[0].atom == "call" && !ex->kids[1].list &&
                (ex->kids[1].atom == "pairs" || ex->kids[1].atom == "ipairs")) { s.flag = ex->kids[1].atom == "pairs" ? 1 : 2; s.a = expr(c, ex->kids[2]); }
            else s.a = ex ? expr(c, *ex) : addE(Expr());
            size_t mark = c.scope.size(); int sm = c.nslots; std::vector<int> sl;
            if (!A.empty()) for (auto& k : A[0].kids) sl.push_back(c.declare(S(k.atom)));
            s.l1 = (int)P.il.size(); P.il.insert(P.il.end(), sl.begin(), sl.end()); s.n1 = (int)sl.size();
            std::string t; s.body = block(c, t); if (t == "end") pos++; else err = "forin sem end";
            c.scope.resize(mark); c.nslots = sm; return addS(s);
        }
        if (kw == "return") { s.op = S_RETURN; s.n2 = (int)A.size(); s.l2 = exprList(c, A, 0); return addS(s); }
        if (kw == "break") { s.op = S_BREAK; return addS(s); }
        err = "statement desconhecido: " + kw; return -1;
    }
};
} // namespace detail

inline std::unique_ptr<AiProgram> AiProgram::load(const std::string& path, const DamageTable* dt, std::string* errOut) {
    using namespace detail;
    auto P = std::make_unique<AiProgram>(); P->dmg = dt;
    { size_t s = path.find_last_of("/\\"); P->name = path.substr(s == std::string::npos ? 0 : s + 1); }
    FILE* fp = fopen(path.c_str(), "rb");
    if (!fp) { if (errOut) *errOut = "nao abriu " + path; return nullptr; }
    std::string text; { char buf[65536]; size_t n; while ((n = fread(buf, 1, sizeof buf, fp)) > 0) text.append(buf, n); } fclose(fp);

    // nativas
    auto nat = [&](int id) { Value v = P->newClosure(-1 - id); return v; };
    Table* math = P->newTable();
    const struct { const char* n; int id; } mf[] = { {"abs", N_ABS}, {"sin", N_SIN}, {"cos", N_COS}, {"floor", N_FLOOR}, {"ceil", N_CEIL},
        {"mod", N_MOD}, {"fmod", N_MOD}, {"sqrt", N_SQRT}, {"random", N_RANDOM}, {"max", N_MAX}, {"min", N_MIN} };
    for (auto& m : mf) math->set(Value::str(S(m.n)), nat(m.id));
    math->set(Value::str(S("pi")), Value::num(3.14159265358979323846));
    Value mv; mv.t = VT::Tab; mv.tab = math; P->globals[P->global(S("math"))] = mv;
    Table* tb = P->newTable(); tb->set(Value::str(S("getn")), nat(N_GETN)); tb->set(Value::str(S("insert")), nat(N_INSERT));
    Value tv; tv.t = VT::Tab; tv.tab = tb; P->globals[P->global(S("table"))] = tv;
    const struct { const char* n; int id; } gf[] = { {"type", N_TYPE}, {"print", N_PRINT}, {"pairs", N_PAIRS}, {"ipairs", N_PAIRS},
        {"tostring", N_TOSTRING}, {"tonumber", N_TONUMBER}, {"getn", N_GETN} };
    for (auto& g : gf) P->globals[P->global(S(g.n))] = nat(g.id);
    P->globals[P->global(S("MonsterManager"))] = Value::obj(-1);

    // linhas
    std::vector<Line> lines; std::vector<std::string> hdr;
    size_t i = 0; int no = 0;
    while (i < text.size()) {
        size_t e = text.find('\n', i); if (e == std::string::npos) e = text.size();
        std::string l = text.substr(i, e - i); i = e + 1; no++;
        while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.pop_back();
        size_t p = l.find_first_not_of(" \t"); if (p == std::string::npos || l[p] == '#') continue;
        size_t q = l.find(' ', p); std::string kw = l.substr(p, q == std::string::npos ? std::string::npos : q - p);
        if (kw == "state" || kw == "trig" || kw == "cb") { hdr.push_back(l.substr(p)); continue; }
        Line ln; ln.kw = kw; ln.no = no;
        if (q != std::string::npos && !tokenizeLine(l, q, ln.args)) { if (errOut) *errOut = "parenteses na linha " + std::to_string(no); return nullptr; }
        lines.push_back(std::move(ln));
    }
    Compiler C(*P, lines); FnCtx mainc; mainc.isMain = true;
    std::vector<int> mainStmts;
    while (C.pos < lines.size() && C.err.empty()) {
        const Line& ln = lines[C.pos++];
        int si = C.stmt(mainc, ln); if (si >= 0) mainStmts.push_back(si);
    }
    if (!C.err.empty()) { if (errOut) *errOut = C.err + " (linha ~" + std::to_string(C.pos < lines.size() ? lines[C.pos].no : -1) + ")"; return nullptr; }
    P->mainBlock = C.addB(mainStmts); P->mainSlots = mainc.maxslots;

    // cabecalho
    for (auto& h : hdr) {
        std::vector<std::string> t; { std::string w; for (char ch : h) { if (ch == ' ') { if (!w.empty()) t.push_back(w); w.clear(); } else w += ch; } if (!w.empty()) t.push_back(w); }
        if (t[0] == "state" && t.size() >= 2) {
            StateDef s; s.name = S(t[1]);
            for (size_t k = 2; k < t.size(); k++) {
                if (t[k] == "motion" && k + 1 < t.size()) s.motion = S(t[++k]);
                else if (t[k] == "func" && k + 1 < t.size()) s.func = P->global(S(t[++k]));
                else if (t[k] == "movefail" && k + 1 < t.size()) s.movefail = P->global(S(t[++k]));
                else if (t[k] == "movecheck") s.movecheck = true;
                else if (t[k] == "falldown") s.falldown = true;
            }
            P->states.push_back(s);
        } else if (t[0] == "trig" && t.size() >= 2) {
            TrigDef g; g.state = P->stateIndex(S(t[1]));
            if (g.state < 0) continue;
            int chk = -1, dly = -1;
            for (size_t k = 2; k < t.size(); k++) {
                size_t eq = t[k].find('='); if (eq == std::string::npos) continue;
                std::string key = t[k].substr(0, eq), val = t[k].substr(eq + 1);
                if (key == "check") chk = atoi(val.c_str()); else if (key == "delay") dly = atoi(val.c_str());
                else if (key == "func") g.func = P->global(S(val));
                // AICheckFrame1/2/3, DelayFrame1/2/3/255: variantes por dificuldade [EST] -> usa o valor base
            }
            g.check = chk < 0 ? 0 : chk; g.delay = dly < 0 ? g.check : dly;
            P->states[g.state].trigs.push_back((int)P->trigs.size()); P->trigs.push_back(g);
        } else if (t[0] == "cb" && t.size() >= 3) {
            int g = P->global(S(t[2]));
            if (t[1] == "Land") P->cbLand = g; else if (t[1] == "Die") P->cbDie = g; else if (t[1] == "Damage") P->cbDamage = g;
        }
    }
    if (P->states.empty()) { if (errOut) *errOut = "sem states"; return nullptr; }
    return P;
}

// ------------------------------------------------------------------ instancia
struct AiInstance {
    AiProgram* P = nullptr;
    int index = 0, state = -1, preState = -1, iFrame = 0;
    bool frameLock = false, superArmor = false, invincible = false, noChangeState = false, ended = false, dieCalled = false,
         prevContact = true, changed = false, initAI = false;
    int invincibleFrame = 0, downDelay = 0, countValue = 0, target = -1;
    float angle = 0, attackPoint = 0, damageDiff = 0;
    int16_t reaction[8][4];
    std::vector<int> trigCnt;       // frames ate a proxima avaliacao de cada trigger
    int curTrig = -1;               // trigger em execucao (alvo do ResetDelay)
    uint32_t ticks = 0;
};
inline const char* stateName(const AiInstance& I) { return (I.P && I.state >= 0) ? CS(I.P->states[I.state].name) : "?"; }
inline bool moveCheck(const AiInstance& I) { return I.P && I.state >= 0 && I.P->states[I.state].movecheck; }

// ------------------------------------------------------------------ executor
namespace detail {
enum { FL_NONE = 0, FL_BREAK = 1, FL_RET = 2 };
constexpr int STACK = 16384;
inline Value* stackBase() { static Value s[STACK]; return s; }
inline int& stackTop() { static int t = 0; return t; }

struct Exec {
    AiProgram& P; AiInstance& I; AiHost& H; Value* stk = stackBase(); int& top = stackTop(); Value ret; int depth = 0;
    Exec(AiInstance& i, AiHost& h) : P(*i.P), I(i), H(h) {}

    bool reserve(int n) { if (top + n > STACK) { P.warn("pilha estourou%s%s"); return false; } top += n; return true; }

    Value index(const Value& o, const Value& k) {
        if (o.t == VT::Tab) return o.tab->get(k);
        if (o.t == VT::Obj && k.t == VT::Str) return H.getField(o.i, k.i);
        return Value();
    }
    void setIndex(const Value& o, const Value& k, const Value& v) {
        if (o.t == VT::Tab) o.tab->set(k, v);
        else if (o.t == VT::Obj && k.t == VT::Str) H.setField(o.i, k.i, v);
    }
    int toStr(const Value& v) {
        char b[64];
        switch (v.t) {
        case VT::Str: case VT::Sym: return v.i;
        case VT::Num: snprintf(b, sizeof b, "%.14g", v.n); return S(b);
        case VT::Bool: return S(v.b ? "true" : "false");
        case VT::Nil: return S("nil");
        default: return S("<obj>");
        }
    }
    bool lessThan(const Value& a, const Value& b) {
        if (a.t == VT::Str && b.t == VT::Str) return strcmp(CS(a.i), CS(b.i)) < 0;
        return a.toNum() < b.toNum();
    }
    // avalia args de e no topo da pilha; retorna o topo salvo
    int evalArgs(const Expr& e, Value* base, Closure* cl, Value*& argv) {
        int save = top; argv = stk + top;
        if (!reserve(e.argCount)) { argv = stk + save; return save; }
        for (int k = 0; k < e.argCount; k++) argv[k] = eval(P.exl[e.argBegin + k], base, cl);
        return save;
    }
    Value eval(int ei, Value* base, Closure* cl) {
        const Expr& e = P.ex[ei];
        switch (e.op) {
        case E_NUM: return Value::num(e.num);
        case E_STR: return Value::str(e.id);
        case E_NIL: return Value();
        case E_TRUE: return Value::boolean(true);
        case E_FALSE: return Value::boolean(false);
        case E_LOCAL: return base[e.id];
        case E_UPVAL: return (cl && e.id < (int)cl->caps.size()) ? cl->caps[e.id] : Value();
        case E_GLOBAL: return P.globals[e.id];
        case E_SYM: { const Value& g = P.globals[e.id]; return g.t != VT::Nil ? g : Value::sym(e.b); }
        case E_INDEX: { Value o = eval(e.a, base, cl); Value k = eval(e.b, base, cl); return index(o, k); }
        case E_CALL: {
            Value f = eval(e.a, base, cl); Value* argv; int save = evalArgs(e, base, cl, argv);
            Value r = call(f, argv, e.argCount); top = save; return r;
        }
        case E_METHOD: {
            Value o = eval(e.a, base, cl); Value* argv; int save = evalArgs(e, base, cl, argv);
            Value r = method(e, o, argv, e.argCount); top = save; return r;
        }
        case E_TABLE: {
            Table* t = P.newTable(); double n = 1;
            for (int k = 0; k < e.argCount; k++) {
                int xi = P.exl[e.argBegin + k];
                if (P.ex[xi].op == E_KV) { Value kk = eval(P.ex[xi].a, base, cl); t->set(kk, eval(P.ex[xi].b, base, cl)); }
                else t->set(Value::num(n++), eval(xi, base, cl));
            }
            Value v; v.t = VT::Tab; v.tab = t; return v;
        }
        case E_KV: return Value();
        case E_NOT: return Value::boolean(!eval(e.a, base, cl).truthy());
        case E_NEG: return Value::num(-eval(e.a, base, cl).toNum());
        case E_LEN: { Value v = eval(e.a, base, cl); if (v.t == VT::Tab) return Value::num((double)v.tab->arr.size()); if (v.t == VT::Str) return Value::num((double)strlen(CS(v.i))); return Value::num(0); }
        case E_AND: { Value l = eval(e.a, base, cl); return l.truthy() ? eval(e.b, base, cl) : l; }
        case E_OR: { Value l = eval(e.a, base, cl); return l.truthy() ? l : eval(e.b, base, cl); }
        case E_CLOSURE: {
            Value v = P.newClosure(e.id); const FuncDef& f = P.fns[e.id];
            for (int s : f.capSlots) v.cl->caps.push_back(base[s]);
            return v;
        }
        default: break;
        }
        Value l = eval(e.a, base, cl), r = eval(e.b, base, cl);
        switch (e.op) {
        case E_ADD: return Value::num(l.toNum() + r.toNum());
        case E_SUB: return Value::num(l.toNum() - r.toNum());
        case E_MUL: return Value::num(l.toNum() * r.toNum());
        case E_DIV: return Value::num(l.toNum() / r.toNum());
        case E_MOD: { double a = l.toNum(), b = r.toNum(); return Value::num(b == 0 ? 0 : a - std::floor(a / b) * b); }
        case E_POW: return Value::num(std::pow(l.toNum(), r.toNum()));
        case E_CONCAT: { std::string s = CS(toStr(l)); s += CS(toStr(r)); return Value::str(S(s)); }
        case E_EQ: return Value::boolean(looseEq(l, r));
        case E_NE: return Value::boolean(!looseEq(l, r));
        case E_LT: return Value::boolean(lessThan(l, r));
        case E_GT: return Value::boolean(lessThan(r, l));
        case E_LE: return Value::boolean(!lessThan(r, l));
        case E_GE: return Value::boolean(!lessThan(l, r));
        }
        return Value();
    }
    void assign(int ti, const Value& v, Value* base, Closure* cl) {
        const Expr& t = P.ex[ti];
        switch (t.op) {
        case E_LOCAL: base[t.id] = v; break;
        case E_UPVAL: if (cl && t.id < (int)cl->caps.size()) cl->caps[t.id] = v; break;
        case E_GLOBAL: case E_SYM: P.globals[t.id] = v; break;
        case E_INDEX: { Value o = eval(t.a, base, cl); Value k = eval(t.b, base, cl); setIndex(o, k, v); break; }
        default: break;
        }
    }
    int execBlock(int bi, Value* base, Closure* cl) {
        const Block& b = P.blocks[bi];
        for (int k = 0; k < b.count; k++) { int fl = exec(P.stl[b.begin + k], base, cl); if (fl) return fl; }
        return FL_NONE;
    }
    int exec(int si, Value* base, Closure* cl) {
        const Stmt& s = P.st[si];
        switch (s.op) {
        case S_CALL: eval(s.a, base, cl); return FL_NONE;
        case S_LOCAL: case S_SET: {
            Value tmp[8]; int n = s.n2 < 8 ? s.n2 : 8;
            for (int k = 0; k < s.n2; k++) { Value v = eval(P.exl[s.l2 + k], base, cl); if (k < 8) tmp[k] = v; }
            for (int k = 0; k < s.n1; k++) {
                const Value& v = k < n ? tmp[k] : Value();
                if (s.op == S_LOCAL) base[P.il[s.l1 + k]] = v; else assign(P.exl[s.l1 + k], v, base, cl);
            }
            return FL_NONE;
        }
        case S_IF:
            if (eval(s.a, base, cl).truthy()) return execBlock(s.body, base, cl);
            return s.body2 >= 0 ? execBlock(s.body2, base, cl) : FL_NONE;
        case S_WHILE:
            for (int guard = 0; guard < 100000 && eval(s.a, base, cl).truthy(); guard++) {
                int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) break; if (fl == FL_RET) return fl;
            }
            return FL_NONE;
        case S_REPEAT:
            for (int guard = 0; guard < 100000; guard++) {
                int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) break; if (fl == FL_RET) return fl;
                if (eval(s.a, base, cl).truthy()) break;
            }
            return FL_NONE;
        case S_FORNUM: {
            double a = eval(P.exl[s.l2], base, cl).toNum(), b = eval(P.exl[s.l2 + 1], base, cl).toNum(), st = eval(P.exl[s.l2 + 2], base, cl).toNum();
            if (st == 0) return FL_NONE;
            for (double v = a; st > 0 ? v <= b : v >= b; v += st) {
                base[s.slot] = Value::num(v);
                int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) break; if (fl == FL_RET) return fl;
            }
            return FL_NONE;
        }
        case S_FORIN: {
            if (s.flag) {   // pairs/ipairs
                Value t = eval(s.a, base, cl); if (t.t != VT::Tab) return FL_NONE;
                Table* tb = t.tab;
                for (size_t k = 0; k < tb->arr.size(); k++) {
                    if (s.n1 > 0) base[P.il[s.l1]] = Value::num(double(k + 1));
                    if (s.n1 > 1) base[P.il[s.l1 + 1]] = tb->arr[k];
                    int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) return FL_NONE; if (fl == FL_RET) return fl;
                }
                if (s.flag == 1) for (size_t k = 0; k < tb->hash.size(); k++) {
                    if (s.n1 > 0) base[P.il[s.l1]] = tb->hash[k].first;
                    if (s.n1 > 1) base[P.il[s.l1 + 1]] = tb->hash[k].second;
                    int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) return FL_NONE; if (fl == FL_RET) return fl;
                }
                return FL_NONE;
            }
            Value f = eval(s.a, base, cl);
            for (int guard = 0; guard < 100000; guard++) {
                Value v = call(f, stk + top, 0); if (v.t == VT::Nil) break;
                if (s.n1 > 0) base[P.il[s.l1]] = v;
                int fl = execBlock(s.body, base, cl); if (fl == FL_BREAK) break; if (fl == FL_RET) return fl;
            }
            return FL_NONE;
        }
        case S_DO: return execBlock(s.body, base, cl);
        case S_RETURN: {
            Value r; for (int k = 0; k < s.n2; k++) { Value v = eval(P.exl[s.l2 + k], base, cl); if (k == 0) r = v; }
            ret = r; return FL_RET;
        }
        case S_BREAK: return FL_BREAK;
        }
        return FL_NONE;
    }
    Value call(const Value& f, Value* argv, int n) {
        if (f.t != VT::Fn) return Value();   // funcoes globais de evento/chefe nao definidas: stub nil
        Closure* c = f.cl;
        if (c->fn < 0) return native(-1 - c->fn, argv, n);
        const FuncDef& F = P.fns[c->fn];
        if (depth > 150) { P.warn("recursao demais em %s%s", CS(F.name)); return Value(); }
        int save = top; int baseIdx = int(argv - stk); int need = F.nslots > n ? F.nslots : n;
        if (baseIdx + need > STACK) { P.warn("pilha estourou%s%s"); return Value(); }
        top = baseIdx + need;
        for (int k = 0; k < need; k++) if (k >= n || k >= F.nparams) argv[k] = Value();
        depth++; ret = Value();
        int fl = execBlock(F.body, argv, c);
        depth--; top = save;
        Value r = fl == FL_RET ? ret : Value(); ret = Value(); return r;
    }
    Value native(int id, Value* a, int n) {
        auto A = [&](int k) { return k < n ? a[k].toNum() : 0.0; };
        switch (id) {
        case N_ABS: return Value::num(std::fabs(A(0)));
        case N_SIN: return Value::num(std::sin(A(0)));
        case N_COS: return Value::num(std::cos(A(0)));
        case N_FLOOR: return Value::num(std::floor(A(0)));
        case N_CEIL: return Value::num(std::ceil(A(0)));
        case N_MOD: return Value::num(A(1) == 0 ? 0 : std::fmod(A(0), A(1)));   // lua 5.0 math.mod = fmod
        case N_SQRT: return Value::num(std::sqrt(A(0)));
        case N_RANDOM: {
            double r = H.rand01();
            if (n == 0) return Value::num(r);
            double lo = n >= 2 ? A(0) : 1, hi = n >= 2 ? A(1) : A(0);
            return Value::num(std::floor(lo + r * (hi - lo + 1)));
        }
        case N_MAX: { double m = A(0); for (int k = 1; k < n; k++) m = std::max(m, a[k].toNum()); return Value::num(m); }
        case N_MIN: { double m = A(0); for (int k = 1; k < n; k++) m = std::min(m, a[k].toNum()); return Value::num(m); }
        case N_TYPE: {
            static const char* nm[] = {"nil", "boolean", "number", "string", "string", "table", "function", "userdata"};
            return Value::str(S(nm[n ? (int)a[0].t : 0]));
        }
        case N_PRINT: if (P.verbose) { for (int k = 0; k < n; k++) printf("%s ", CS(toStr(a[k]))); printf("\n"); } return Value();
        case N_PAIRS: return n ? a[0] : Value();
        case N_TOSTRING: return Value::str(toStr(n ? a[0] : Value()));
        case N_TONUMBER: return n ? Value::num(a[0].toNum()) : Value();
        case N_GETN: return Value::num(n && a[0].t == VT::Tab ? (double)a[0].tab->arr.size() : 0);
        case N_INSERT: if (n >= 2 && a[0].t == VT::Tab) a[0].tab->arr.push_back(a[n - 1]); return Value();
        }
        return Value();
    }

    // ---------- monstro
    bool validTarget() { return I.target >= 0 && I.target < H.playerCount() && H.player(I.target).alive; }
    bool inBox(const AiTarget& p, const Value* a, int n) {   // (dx, x0, y1, x1, y0) em px GC
        auto A = [&](int k) { return k < n ? (float)a[k].toNum() : 0.f; };
        float f = H.isRight() ? 1.f : -1.f;
        float rx = (p.x - H.getX()) * 400.f * f, ry = (p.y - H.getY()) * 400.f;
        float dx = A(0);
        return rx >= dx + A(1) && rx <= dx + A(3) && ry >= A(4) && ry <= A(2);
    }
    int nearest(const Value* box, int n) {
        int best = -1; float bd = 1e30f, mx = H.getX(), my = H.getY();
        for (int k = 0; k < H.playerCount(); k++) {
            AiTarget p = H.player(k); if (!p.alive) continue;
            if (box && !inBox(p, box, n)) continue;
            float d = std::fabs(p.x - mx) + std::fabs(p.y - my); if (d < bd) { bd = d; best = k; }
        }
        return best;
    }
    // ResetDelay [EST, ver nota de semantica no topo]: dentro de um trigger -> esse trigger espera DelayFrame;
    // fora (Func/callback) -> todos os triggers do estado atual esperam o seu DelayFrame.
    void resetDelay() {
        if (I.curTrig >= 0) { I.trigCnt[I.curTrig] = std::max(1, P.trigs[I.curTrig].delay); return; }
        if (I.state >= 0) for (int t : P.states[I.state].trigs) I.trigCnt[t] = std::max(1, P.trigs[t].delay);
    }
    void setState(int s) {
        if (s < 0) return;
        bool other = s != I.state;
        I.preState = I.state; I.state = s; I.iFrame = 0; I.frameLock = false; I.superArmor = false; I.changed = true;
        (void)other;   // contadores dos triggers NAO rearmam na troca de estado (so contam enquanto no estado) [EST]
        H.setMotion(CS(P.states[s].motion));
    }
    int strArg(const Value* a, int n) { return (n > 0 && (a[0].t == VT::Str || a[0].t == VT::Sym)) ? a[0].i : -1; }
    void damage(DamageKind k, const Value* a, int n) {
        int dn = strArg(a, n); const DamageDef* d = (dn >= 0 && P.dmg) ? P.dmg->find(dn) : nullptr;
        if (dn >= 0 && !d && P.dmg) P.warn("DT sem tabela: %s%s", CS(dn));
        float f[8]; int m = 0; for (int i = 1; i < n && m < 8; i++) f[m++] = (float)a[i].toNum();
        H.addDamage(d, dn, k, f, m);
    }
    Value method(const Expr& e, const Value& o, Value* a, int n) {
        int mid = e.b;
        if (mid == M_NOOP) {
            if (o.t == VT::Obj && o.i >= 0) H.effect(CS(e.id), a, n);
            return Value();
        }
        if (o.t != VT::Obj) return Value();                 // g_kCamera, Player... = stub
        if (o.i == -1) {                                     // MonsterManager
            if (mid == M_GetMonster) return Value::obj(n ? (int)a[0].toNum() : I.index);
            return H.ext(-1, e.id, a, n);
        }
        if (o.i != I.index) return H.ext(o.i, e.id, a, n);   // outro monstro
        auto A = [&](int k) { return k < n ? a[k].toNum() : 0.0; };
        auto B = [&](int k) { return k < n && a[k].truthy() && !(a[k].t == VT::Num && a[k].n == 0); };   // TRUE=1/FALSE=0
        using V = Value;
        switch (mid) {
        case M_GetMonster: return Value::obj(I.index);
        case M_SetState: { int s = strArg(a, n); int si = s >= 0 ? P.stateIndex(s) : -1;
            if (si < 0) { if (s >= 0) P.warn("estado inexistente %s%s", CS(s)); return V(); }
            setState(si); return V(); }
        case M_CheckState: { int s = strArg(a, n); return V::boolean(I.state >= 0 && P.states[I.state].name == s); }
        case M_CheckPreState: { int s = strArg(a, n); return V::boolean(I.preState >= 0 && P.states[I.preState].name == s); }
        case M_GetState: return I.state >= 0 ? V::str(P.states[I.state].name) : V();
        case M_GetLastFrame: return V::num(H.lastFrame());
        case M_GetFrame: return V::num(I.iFrame);
        case M_SetFrameLock: I.frameLock = B(0); return V();
        case M_GetFrameLock: return V::boolean(I.frameLock);
        case M_SetSpeedX: H.setSpeedX((float)A(0)); return V();
        case M_SetSpeedY: H.setSpeedY((float)A(0)); return V();
        case M_GetSpeedX: return V::num(H.getSpeedX());
        case M_GetSpeedY: return V::num(H.getSpeedY());
        case M_SetSuperArmor: I.superArmor = B(0); return V();
        case M_IsSuperArmor: return V::boolean(I.superArmor);
        case M_SetInvincible: I.invincible = B(0); return V();
        case M_SetInvincibleFrame: I.invincibleFrame = (int)A(0); return V();
        case M_ResetDelay: case M_SetDelay: resetDelay(); return V();
        case M_CheckTargetInRange: return V::boolean(validTarget() && inBox(H.player(I.target), a, n));
        case M_SetTarget: { int t = nearest(a, n); if (t >= 0) I.target = t; return V::boolean(t >= 0); }
        case M_ReleaseTarget: I.target = -1; return V();
        case M_IsTarget: return V::boolean(validTarget());
        case M_TurnToTarget: if (validTarget()) { float tx = H.player(I.target).x, mx = H.getX(); if (tx != mx) H.setRight(tx > mx); } return V();
        case M_GetTargetX: return V::num(validTarget() ? H.player(I.target).x : H.getX());
        case M_GetTargetY: return V::num(validTarget() ? H.player(I.target).y : H.getY());
        case M_GetTargetIsContact: return V::boolean(validTarget() && H.player(I.target).contact);
        case M_GetTargetIsRight: return V::boolean(validTarget() && H.player(I.target).right);
        case M_SetTargetNearPlayer: case M_SetTargetAllRange: { int t = nearest(nullptr, 0); if (t >= 0) I.target = t; return V::boolean(t >= 0); }
        case M_SetTargetToPlayer: { int t = (int)A(0); if (t >= 0 && t < H.playerCount()) I.target = t; return V(); }
        case M_GetEnemyCntInRange: { int c = 0; for (int k = 0; k < H.playerCount(); k++) { AiTarget p = H.player(k); if (p.alive && inBox(p, a, n)) c++; } return V::num(c); }
        case M_CheckPlayerInRange: { int k = (int)A(0); if (k < 0 || k >= H.playerCount()) return V::boolean(false); AiTarget p = H.player(k); return V::boolean(p.alive && inBox(p, a + 1, n - 1)); }
        case M_ComputeAngleToTarget: {   // angulo relativo ao facing (0 = frente, + = cima), radianos [EST]
            if (validTarget()) { AiTarget p = H.player(I.target); float f = H.isRight() ? 1.f : -1.f;
                float dx = (p.x - H.getX()) * f - (float)A(0), dy = (p.y + p.h * 0.5f) - (H.getY() + (float)A(1)); I.angle = std::atan2(dy, dx); }
            return V::num(I.angle); }
        case M_GetAngleToTarget: return V::num(I.angle);
        case M_RegistReaction: { int t = (int)A(0), d = (int)A(1); int s = n > 2 && a[2].t == VT::Str ? P.stateIndex(a[2].i) : -1;
            if (t >= 0 && t < 8 && d >= 0 && d < 4) I.reaction[t][d] = (int16_t)s; return V(); }
        case M_FloatRand: return V::num(H.rand01());
        case M_FloatAbs: return V::num(std::fabs(A(0)));
        case M_SetPushCheck: H.setPushCheck(B(0)); return V();
        case M_GetIsRight: return V::boolean(H.isRight());
        case M_SetIsRight: case M_SetRight: H.setRight(B(0)); return V();
        case M_Turn: H.setRight(!H.isRight()); return V();
        case M_SetNoCheckContact: H.setNoCheckContact((int)A(0)); return V();
        case M_SetIgnoreFHCheck: H.setIgnoreFHCheck(B(0)); return V();
        case M_GetHP: return V::num(H.getHP());
        case M_SetHP: H.setHP((float)A(0)); return V();
        case M_GetMaxHP: return V::num(H.getMaxHP());
        case M_GetWalkSpeed: return V::num(H.walkSpeed());
        case M_GetRunSpeed: return V::num(H.runSpeed());
        case M_GetIsContact: return V::boolean(H.isContact());
        case M_GetX: return V::num(H.getX());
        case M_GetY: return V::num(H.getY());
        case M_SetX: H.setX((float)A(0)); return V();
        case M_SetY: H.setY((float)A(0)); return V();
        case M_SetDownDelay: I.downDelay = (int)A(0); return V();
        case M_GetDownDelay: return V::num(I.downDelay);
        case M_SetMapTempValue: H.setMapTemp((int)A(0), (float)A(1)); return V();
        case M_GetMapTempValue: return V::num(H.getMapTemp((int)A(0)));
        case M_EndMonster: if (!I.ended) { I.ended = true; H.endMonster(); } return V();
        case M_AddCountValue: I.countValue += (int)A(0); return V();
        case M_SetCountValue: I.countValue = (int)A(0); return V();
        case M_GetCountValue: return V::num(I.countValue);
        case M_SetFly: H.setFly(B(0)); return V();
        case M_GetFly: return V::boolean(H.getFly());
        case M_AddDamage: damage(DamageKind::Normal, a, n); return V();
        case M_AddDamageWithLocate: damage(DamageKind::Locate, a, n); return V();
        case M_AddDamageWithLocateAngle: damage(DamageKind::LocateAngle, a, n); return V();
        case M_AddDamageWithSpeed: damage(DamageKind::Speed, a, n); return V();
        case M_AddDamageWithStatic: damage(DamageKind::Static, a, n); return V();
        case M_AddDamageWithStatic2: damage(DamageKind::Static2, a, n); return V();
        case M_AddDamageWithAngle: damage(DamageKind::Angle, a, n); return V();
        case M_AddDamageWithLocateDirect: damage(DamageKind::LocateDirect, a, n); return V();
        case M_SetNoChangeState: I.noChangeState = B(0); return V();
        case M_IsHost: return V::boolean(true);
        case M_PlaySound: H.playSound((int)A(0)); return V();
        case M_GetMonsterIndex: return V::num(I.index);
        case M_IsLive: return V::boolean(!I.ended && H.getHP() > 0);
        case M_SetInitAI: I.initAI = B(0); return V();
        case M_GetInitAI: return V::boolean(I.initAI);
        case M_SetAttackPoint: I.attackPoint = (float)A(0); return V();
        case M_GetAttackPoint: return V::num(I.attackPoint);
        case M_SetDamageDiff: I.damageDiff = (float)A(0); return V();
        case M_GetDamageDiff: return V::num(I.damageDiff);
        default: return H.ext(o.i, e.id, a, n);
        }
    }
    void callGlobal(int g, bool withFrame) {
        if (g < 0) return;
        Value f = P.globals[g]; if (f.t != VT::Fn) return;
        int save = top; Value* argv = stk + top; if (!reserve(2)) return;
        argv[0] = Value::num(I.index); argv[1] = Value::num(I.iFrame);
        call(f, argv, withFrame ? 2 : 1); top = save;
    }
};
} // namespace detail

// Cria a instancia: roda o chunk principal (uma vez por programa), init(idx) e entra no 1o estado.
inline void start(AiInstance& I, AiProgram& P, int index, AiHost& H, const char* initFn) {
    I = AiInstance(); I.P = &P; I.index = index;
    for (auto& r : I.reaction) for (auto& x : r) x = -1;
    I.trigCnt.resize(P.trigs.size()); for (size_t k = 0; k < P.trigs.size(); k++) I.trigCnt[k] = std::max(1, P.trigs[k].check);
    I.prevContact = H.isContact();
    detail::Exec X(I, H);
    if (!P.mainRan) {   // chunk de arquivo (locais de arquivo / tabelas): 1x por programa
        P.mainRan = true;
        int save = X.top; Value* base = X.stk + X.top;
        if (X.reserve(P.mainSlots + 1)) { for (int k = 0; k <= P.mainSlots; k++) base[k] = Value(); X.execBlock(P.mainBlock, base, nullptr); }
        X.top = save;
    }
    X.setState(0);
    if (initFn && *initFn) { int g = P.findGlobal(initFn); if (g >= 0) X.callGlobal(g, false); }
    I.changed = false;
}

// Um frame logico (55 Hz). Chamar antes da fisica do host.
inline void tick(AiInstance& I, AiHost& H) {
    if (!I.P || I.ended) return;
    AiProgram& P = *I.P; detail::Exec X(I, H);
    bool c = H.isContact();
    if (c && !I.prevContact) X.callGlobal(P.cbLand, false);
    I.prevContact = c;
    if (I.ended) return;
    I.changed = false;
    int s0 = I.state;
    X.callGlobal(P.states[s0].func, true);
    // triggers do estado (o atual, se Func ja trocou: os contadores dele foram zerados no SetState)
    if (!I.noChangeState && !I.ended) {
        int s = I.state;
        const auto& tl = P.states[s].trigs;
        for (size_t k = 0; k < tl.size(); k++) {
            int t = tl[k]; const TrigDef& d = P.trigs[t];
            if (--I.trigCnt[t] <= 0) {
                I.trigCnt[t] = std::max(1, d.check);   // sem ResetDelay: volta a sondar a cada AICheckFrame
                I.curTrig = t; X.callGlobal(d.func, true); I.curTrig = -1;
                if (I.state != s || I.ended) break;   // trocou de estado: os outros triggers eram do estado antigo
            }
        }
    }
    if (!I.changed && !I.frameLock) {
        int lf = H.lastFrame();
        if (++I.iFrame > lf) I.iFrame = 0;   // Func que nao trata o fim: anim em loop [EST]
    }
    if (I.downDelay > 0) I.downDelay--;
    if (I.invincibleFrame > 0) I.invincibleFrame--;
    I.ticks++;
}

// Golpe recebido (HP ja descontado pelo host). attackType = ATTACKTYPE_* (0 normal,1 down,2 stone,4 ice,5 hold),
// attackDir = ATTACKDIR_* (0 up,1 middle,2 down,3 normal/qualquer).
inline void force(AiInstance& I, AiHost& H, int st) { detail::Exec X(I, H); X.setState(st); }   // so para teste
inline void onDamage(AiInstance& I, AiHost& H, int attackType, int attackDir) {
    if (!I.P || I.ended) return;
    AiProgram& P = *I.P; detail::Exec X(I, H);
    if (!I.superArmor && !I.invincible && I.invincibleFrame <= 0 && attackType >= 0 && attackType < 8) {
        int s = (attackDir >= 0 && attackDir < 4) ? I.reaction[attackType][attackDir] : -1;
        if (s < 0) s = I.reaction[attackType][3];
        if (s < 0 && attackType == 1) s = I.reaction[0][attackDir >= 0 && attackDir < 4 ? attackDir : 1];
        if (s >= 0) X.setState(s);
    }
    X.callGlobal(P.cbDamage, false);
    if (H.getHP() <= 0 && !I.dieCalled && !I.ended) { I.dieCalled = true; X.callGlobal(P.cbDie, false); }
}

// Estado com movecheck bateu em parede/borda.
inline void onMoveFail(AiInstance& I, AiHost& H) {
    if (!I.P || I.ended || I.state < 0) return;
    detail::Exec X(I, H); X.callGlobal(I.P->states[I.state].movefail, false);
}

} // namespace aivm
