// ai_test.cpp - valida ai_vm.h: compila todas as AIs, simula orc6/troll35 10 s contra um alvo fixo e mede desempenho.
// g++ -std=c++17 -O2 -Iengine engine/ai_test.cpp -o build/ai_test && ./build/ai_test [dir _mon]
#include "ai_vm.h"
#include <chrono>
#include <filesystem>

using namespace aivm;

static int animFrames(const std::string& path) {
    FILE* f = fopen(path.c_str(), "rb"); if (!f) return 0;
    char h[16] = {}; size_t n = fread(h, 1, 16, f); fclose(f);
    if (n < 16 || memcmp(h, "GCA2", 4)) return 0;
    uint32_t nf; memcpy(&nf, h + 4, 4); return (int)nf;
}

struct TestHost : AiHost {
    std::string dir; const MonsterInfo* mi = nullptr; bool log = true;
    float x = 0, y = 0, vx = 0, vy = 0, hp = 100; bool right = true, contact = true, fly = false;
    int lf = 40, noCheck = 0; std::string motion;
    std::vector<AiTarget> players;
    int* tickp = nullptr;
    float getX() override { return x; } float getY() override { return y; }
    void setX(float v) override { x = v; } void setY(float v) override { y = v; }
    float getSpeedX() override { return vx; } float getSpeedY() override { return vy; }
    void setSpeedX(float v) override { vx = v; } void setSpeedY(float v) override { vy = v; }
    bool isRight() override { return right; } void setRight(bool r) override { right = r; }
    bool isContact() override { return contact; }
    float getHP() override { return hp; } void setHP(float v) override { hp = v; } float getMaxHP() override { return 100; }
    float walkSpeed() override { return mi ? mi->walkSpeed : 0.005f; }
    void setMotion(const char* frm) override {
        motion = frm; int nf = 0;
        static std::unordered_map<std::string, int> cache; auto it = cache.find((mi ? mi->ai : std::string()) + frm);
        if (it != cache.end()) { lf = it->second; return; }
        if (mi) { const char* a = mi->anim(frm); if (a && strcmp(a, "-")) nf = animFrames(dir + "/" + a);
                  if (!nf && !mi->motions.empty()) nf = animFrames(dir + "/" + mi->motions[0].second); }
        lf = (nf > 0 ? nf : 41) - 1; cache[(mi ? mi->ai : std::string()) + frm] = lf;
    }
    int lastFrame() override { return lf; }
    int playerCount() override { return (int)players.size(); }
    AiTarget player(int i) override { return players[i]; }
    void setNoCheckContact(int n) override { noCheck = n; }
    void setFly(bool f) override { fly = f; } bool getFly() override { return fly; }
    void addDamage(const DamageDef* d, int dt, DamageKind k, const float* a, int n) override {
        if (!log) return;
        printf("  %6.2fs   AddDamage %s kind=%d%s", *tickp / 55.0, CS(dt), (int)k, d ? "" : " (sem tabela)");
        if (d) printf(" life=%g box=(%.2f,%.2f %gx%g) dmg=%g%% knock=%g", d->life, d->locX, d->locY, d->scaleX, d->scaleX * d->scaleYPerX, -d->toPlayer, d->xspeed);
        for (int i = 0; i < n; i++) printf(" a%d=%.3f", i, a[i]);
        printf("\n");
    }
    void physics() {   // fisica de teste (gravidade/chao estimados, so para exercitar Land)
        x += vx * (right ? 1 : -1);
        if (!fly) vy -= 0.0015f;
        y += vy; if (noCheck > 0) noCheck--;
        if (y <= 0 && vy <= 0 && !fly) { y = 0; vy = 0; contact = true; } else contact = fly ? false : y <= 0;
    }
};

static void simulate(const std::string& dir, const std::string& slug, const DamageTable& dt) {
    MonsterInfo mi; if (!mi.load(dir + "/" + slug + "_ai.txt")) { printf("sem %s_ai.txt\n", slug.c_str()); return; }
    std::string err; auto P = AiProgram::load(dir + "/ai/" + mi.ai + ".ai", &dt, &err);
    if (!P) { printf("erro %s: %s\n", mi.ai.c_str(), err.c_str()); return; }
    printf("\n=== %s (%s, init %s, walk %.4f) alvo parado a 0.9 un (360 px GC) a direita ===\n", slug.c_str(), mi.ai.c_str(), mi.init.c_str(), mi.walkSpeed);
    TestHost H; H.dir = dir; H.mi = &mi; int tk = 0; H.tickp = &tk;
    AiTarget p; p.x = 0.9f; p.y = 0; p.w = 0.1f; p.h = 0.4f; H.players.push_back(p);
    AiInstance I; start(I, *P, 0, H, mi.init.c_str());
    std::string last = stateName(I);
    printf("  %6.2fs   -> %s (lastFrame %d)\n", 0.0, last.c_str(), H.lastFrame());
    for (tk = 1; tk <= 550; tk++) {
        if (H.contact) H.vx = 0;   // atrito de chao (teste)
        if (tk == 330) { H.hp -= 10; printf("  %6.2fs   ** golpe NORMAL/MIDDLE (hp %g)\n", tk / 55.0, H.hp); onDamage(I, H, 0, 1); }
        if (tk == 440) { H.hp -= 10; H.vy = 0.03f; H.contact = false; printf("  %6.2fs   ** golpe DOWN/UP (lancado)\n", tk / 55.0); onDamage(I, H, 1, 0); }
        tick(I, H);
        H.physics();
        std::string s = stateName(I);
        if (s != last) {
            printf("  %6.2fs   %s -> %s (lastFrame %d) x=%.3f y=%.3f\n", tk / 55.0, last.c_str(), s.c_str(), H.lastFrame(), H.x, H.y);
            last = s;
        }
    }
    printf("  fim: estado %s, count=%d, x=%.3f, avisos=%d\n", stateName(I), I.countValue, H.x, P->warnings);
}

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : "converted/stages/_mon";
    DamageTable dt; if (!dt.load(dir + "/ai/damage.txt")) { printf("sem damage.txt\n"); return 1; }
    printf("damage.txt: %zu DTs\n", dt.defs.size());

    // 1) compila todas as AIs e roda 2 s de cada com host generico (procura crash/erro de runtime)
    int ok = 0, bad = 0;
    std::vector<std::unique_ptr<AiProgram>> keep;
    for (auto& e : std::filesystem::directory_iterator(dir + "/ai")) {
        if (e.path().extension() != ".ai") continue;
        std::string err; auto P = AiProgram::load(e.path().string(), &dt, &err);
        if (!P) { if (bad++ < 10) printf("FALHA %s: %s\n", e.path().filename().string().c_str(), err.c_str()); continue; }
        ok++;
        TestHost H; H.log = false; int tk = 0; H.tickp = &tk; AiTarget p; p.x = 0.3f; H.players.push_back(p);
        std::string init; for (auto& kv : P->gmap) { const char* n = CS(kv.first); if (!strncmp(n, "Init", 4) && P->globals[kv.second].t == VT::Fn) { init = n; break; } }
        AiInstance I; start(I, *P, 0, H, init.c_str());
        for (tk = 0; tk < 110; tk++) { tick(I, H); H.physics(); }
        keep.push_back(std::move(P));
    }
    printf("AIs compiladas: %d ok, %d falhas (cada uma rodou 110 frames)\n", ok, bad);

    simulate(dir, "orc6", dt);
    simulate(dir, "troll35", dt);

    // 3) desempenho: 40 orcs x 55 Hz x 60 s
    {
        MonsterInfo mi; mi.load(dir + "/orc6_ai.txt"); auto P = AiProgram::load(dir + "/ai/" + mi.ai + ".ai", &dt);
        std::vector<TestHost> hs(40); std::vector<AiInstance> is(40); int tk = 0;
        for (int k = 0; k < 40; k++) { hs[k].dir = dir; hs[k].mi = &mi; hs[k].log = false; hs[k].tickp = &tk; hs[k].x = k * 0.1f;
            AiTarget p; p.x = 2.0f; hs[k].players.push_back(p); start(is[k], *P, k, hs[k], mi.init.c_str()); }
        auto t0 = std::chrono::steady_clock::now();
        for (tk = 0; tk < 55 * 60; tk++) for (int k = 0; k < 40; k++) { if (hs[k].contact) hs[k].vx = 0; tick(is[k], hs[k]); hs[k].physics(); }
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        printf("\ndesempenho: 40 orcs x %d frames = %.1f ms (%.3f ms por frame logico com 40 monstros)\n", 55 * 60, ms, ms / (55 * 60));
    }
    return 0;
}
