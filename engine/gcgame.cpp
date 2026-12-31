#include <fstream>
#include <list>
// gcgame: dungeon jogavel (SDL2 + GLES2) com os dados convertidos do GC.
// Uso: gcgame <raiz> [estagio_inicial] [segundos_limite]
//   <raiz>/player/  : player.bin player.tex player_anim.bin player_walk_anim.bin [player_atk1..3/jump/hit/die.bin]
//   <raiz>/stages/<nome>/stage.txt
// Env: GCTEST_AUTOPLAY=1 (jogador automatico), GCTEST_SHOT=arquivo.ppm, GCTEST_WINDOW=1, GCTEST_DEBUG=1
#ifdef _WIN32
#define SDL_MAIN_HANDLED
#endif
#include <SDL2/SDL.h>
#include <GLES2/gl2.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <string>
#include <map>
#include <algorithm>
#include <sstream>
#include <array>
#include <set>
#ifdef _WIN32
#include "win/port.h"
#define GC_HIDDEN_DRV "windows"
#else
#define GC_HIDDEN_DRV "offscreen"
#endif
#include "screen.h"   // tela de qualquer tamanho; troca glViewport e afins
#define STB_TRUETYPE_IMPLEMENTATION
#include "third_party/stb_truetype.h"
#include "padmap.h"   // botoes de outros aparelhos na numeracao do R36S
#include "ai_vm.h"
#include "itemlock.h"   // [telas]
#include "systems.h"
static gcsys::Systems gSys;   // sistemas secundarios (cartas, sets, runas, forja, chase, titulos...)
#include "craft.h"      // [forja]
#include "sys_ui.h"
#include "herocoll.h"
#include "stats.h"
#include "buffs.h"
#include "status.h"      // inclui skillfx.h
#include "visual.h"
#include "rules.h"
#include "triggers.h"
#include "petai.h"
static rules::Camera gCam;
static sysui::Ui SU; static std::set<int> sysItemIds;
#include "drops.h"   // [drops]
#include "audio.h"
#include <set>   // [drops]
#include "sndrules.h"   // [drops]
#include <memory>
#include <functional>
#undef L
#undef C
#undef R
static bool hasSfx(const std::string& e) { return gcaudio::S().sfxFile.count(e) > 0; }
static void sfx(const std::string& e, const char* fb = nullptr) { if (hasSfx(e)) playSfx(e.c_str()); else if (fb) playSfx(fb); }
static std::map<std::string, int> uiVar = {{"char", 0}, {"diff", 0}, {"job", 0}};
static std::string gRoot;
// progressao offline (save.txt). Curva de EXP e ganho por nivel: [EST] (tabela nao esta nos scripts do depot)
static bool gShowFps = false, gShowTemp = false; static int gFpsNow = 0; static float gMeterW = 0; /* largura ocupada no canto: as dicas do topo desviam */ static void drawMeters();   // [port] medidores (menu do FN), gravados no binds.txt
static void present(SDL_Window* w) {   // GC_FPS=60: trava o passo no PC (no R36S o vsync ja limita)
    {   // media de meio segundo, contando toda tela apresentada
        static Uint64 t0 = SDL_GetPerformanceCounter(); static int n = 0; n++; const Uint64 t = SDL_GetPerformanceCounter(), q = SDL_GetPerformanceFrequency(); if (t - t0 >= q / 2) { gFpsNow = int(n * double(q) / double(t - t0) + 0.5); n = 0; t0 = t; } }
    if (gShowFps || gShowTemp) drawMeters(); else gMeterW = 0;
    tela::end(w); static const int cap = getenv("GC_FPS") ? atoi(getenv("GC_FPS")) : 0; if (cap <= 0) return;
    static Uint64 nx = 0; const Uint64 f = SDL_GetPerformanceFrequency(), st = f / cap; Uint64 n = SDL_GetPerformanceCounter();
    if (nx > n) { SDL_Delay((Uint32)((nx - n) * 1000 / f)); while (SDL_GetPerformanceCounter() < nx) {} nx += st; } else nx = n + st; }
static int plLevel = 1, gLastOwn = -1; static float plExp = 0; static std::string savePath, gSaveDir;   // GC_SAVEDIR: pasta do save (PC)
#include "expcurve.h"   // [telas]
static float expNeed(int lv) { return expc::need(lv); }   // [telas]
static int gExpVer = 1;   // [telas] save: 1 = curva antiga, 2 = expcurve.h
static float gDmgIn = 0;   // dano recebido na dungeon
#include "rank.h"   // [ritmo]
#include "flow.h"   // [ritmo]
static rank::Score gRank; static rank::Combo gCombo; static flow::Move gMove; static flow::Alarm gAlarm;   // [ritmo]
struct ResInfo { int time = 0, best = 0, rank = -1, bestRank = -1, diff = 0; bool newTime = false, newRank = false; /* [ritmo] nota 0..7 = F..SS */ }; static ResInfo gRes; static std::map<std::string, std::pair<int, int>> gBest;   // <dungeon>:<dif> -> melhor tempo (s), melhor rank
#include "modes.h"   // [modos]
static void saveExtra(FILE* f); static void loadExtra(const char* l);
// progresso por personagem: nivel, exp, classes liberadas (0..3), classe em uso, SP gasto e equipamento. Personagem so entra no mapa quando liberado (missao, VP ou 1a escolha gratis)
static const int N_EQ = 17;   // 7 pecas + 10 acessorios (2 colunas de 5, como no jogo)
struct CharProg { int lv = 1; float exp = 0; int jobs = 0, job = 0, sp = 0; int eq[N_EQ] = {0}; std::set<int> clr, seen; };   // seen: mapas que ja abriram os desafios na primeira visita; clr: dungeons concluidas por este personagem
static std::map<int, CharProg> charProg; static int gActive = -1, gCharVer = 0; static std::string gToast; static float gToastT = 0;
static bool gHasClr = false;
static void toast(const std::string& t) { gToast = t; gToastT = 4; }
static bool owned(int c) { return charProg.count(c) > 0; }
static int jobsOf(int c) { auto i = charProg.find(c); return i == charProg.end() ? 0 : i->second.jobs; }
static void stashChar(); static void setChar(int c); static void grantChar(int id); static void loadDone(bool legacy); static void expMigrate();
static void saveGame() { if (getenv("GCTEST_CHAR") || charProg.empty()) return; stashChar(); int cur = uiVar["char"]; if (!owned(cur)) cur = owned(gLastOwn) ? gLastOwn : charProg.begin()->first; CharProg& c = charProg[cur];
    std::string tmp = savePath + ".tmp"; if (FILE* f = fopen(tmp.c_str(), "w")) { fprintf(f, "level %d\nexp %.0f\nchar %d\njob %d\n", c.lv, c.exp, cur, c.job); saveExtra(f); modes::save(f);   // [modos]
        for (auto& k : charProg) { fprintf(f, "cp %d %d %.0f %d %d %d", k.first, k.second.lv, k.second.exp, k.second.jobs, k.second.job, k.second.sp); for (int e : k.second.eq) fprintf(f, " %d", e); fprintf(f, "\nclr %d", k.first); for (int d : k.second.clr) fprintf(f, " %d", d); fprintf(f, "\n"); if (!k.second.seen.empty()) { fprintf(f, "seen %d", k.first); for (int d : k.second.seen) fprintf(f, " %d", d); fprintf(f, "\n"); } }
        bool ok = !ferror(f); if (fclose(f) == 0 && ok) { remove(savePath.c_str()); rename(tmp.c_str(), savePath.c_str()); } } }
static void loadGame() { if (FILE* f = fopen(savePath.c_str(), "r")) { static char l[1 << 16]; int v;
    while (fgets(l, sizeof l, f)) { if (sscanf(l, "level %d", &v) == 1) plLevel = v; else if (sscanf(l, "exp %d", &v) == 1) plExp = (float)v; else if (sscanf(l, "char %d", &v) == 1) uiVar["char"] = v; else if (sscanf(l, "job %d", &v) == 1) uiVar["job"] = v;
        else if (!strncmp(l, "cp ", 3)) { std::istringstream is(l + 3); int id; CharProg c; if (is >> id >> c.lv >> c.exp >> c.jobs >> c.job >> c.sp) { for (int& e : c.eq) is >> e; charProg[id] = c; } }
        else if (!strncmp(l, "clr ", 4)) { std::istringstream is(l + 4); int id, d; if (is >> id && owned(id)) { gHasClr = true; while (is >> d) charProg[id].clr.insert(d); } }
        else if (!strncmp(l, "seen ", 5)) { std::istringstream is(l + 5); int id, d; if (is >> id && owned(id)) while (is >> d) charProg[id].seen.insert(d); }
        else loadExtra(l); } fclose(f); expMigrate(); /* [telas] */ loadDone(charProg.empty()); } else gExpVer = 2; }
static float lvUpT = 0, gHeroX = 0, gHeroY = 0; static void spawnFx(const std::string& name, float x, float y, float dir);
static std::vector<std::string> fxLevelUp;
static float gCritP = 5, gCritM = 1.5f, gSpAtk = 0, gExpMul = 1, gDefMul = 1, gGpMul = 1, gMpRec = 1, gHpRec = 0, gDark = 0, gSpDefMul = 1;   // atributos de conta/equipamento em combate
static void scrollHint(int from, int to);
static bool gainExp(float e) { bool up = false; const int lv0 = plLevel; plExp += e * gExpMul; while (plExp >= expNeed(plLevel) && plLevel < 85) { plExp -= expNeed(plLevel); plLevel++; up = true; } if (up) { lvUpT = 3; sfx("levelup"); for (auto& n : fxLevelUp) spawnFx(n, gHeroX, gHeroY, 1); scrollHint(lv0, plLevel); } saveGame(); return up; }
static const char* mapBgm(const std::string& n) {   // tema de cada continente (GC_BGM_CONTINENT_*)
    static const std::map<std::string, const char*> M = {{"mapa_serdin", "bermesiah"}, {"mapa_kanavan", "bermesiah"}, {"mapa_silverland", "silverland"}, {"mapa_ellia", "elia"}, {"mapa_xenia", "xenia"}, {"mapa_alcubra", "atum"}, {"mapa_archimedia", "achaemedia"}, {"mapa_frost", "frost"}, {"mapa_trivia", "trivia"}};
    auto i = M.find(n); return i == M.end() ? "world" : i->second; }
static void audioSetVolume(float b, float f) { SDL_LockAudio(); gcaudio::S().bgmVol = b; gcaudio::S().sfxVol = f; SDL_UnlockAudio(); }
static void stageBgm(const std::map<int, std::string>& M, int wave, bool cleared, float bossHp, bool enter) {   // stage.txt "bgm <onda> <faixa>": 0 = entrada; onda; 1000+p = vida do chefe <= p%; 999 = sala limpa
    static int cur = -1; if (enter) cur = -1; int best = -1, rank = -1; for (auto& m : M) { int k = m.first, r = k; bool ok = k < 999 ? k <= wave : k == 999 ? cleared : bossHp >= 0 && bossHp * 100 <= k - 1000; if (k > 1000) r = 900 - (k - 1000); if (ok && r > rank) { rank = r; best = k; } }
    if (best < 0) { if (enter && M.empty()) playBgm("world"); return; } if (rank > cur) { cur = rank; printf("musica: %s (gatilho %d)\n", M.at(best).c_str(), best); playBgm(M.at(best).c_str()); } }

static const int MAX_BONES = 88;   // chefes grandes: Harkyon 87, Setesh 83, Berkas 69, Kazeaze 68.    // formas da Rin usam 59; GPUs com poucos uniforms (< 210 vec4) caem para 32
static int W = tela::VW, H = tela::VH;   // tamanho em que o jogo desenha; o da tela real fica em screen.h

// ---------------------------------------------------------------- recursos
static std::vector<uint8_t> readFile(const std::string& p) {
    std::vector<uint8_t> d; FILE* f = fopen(p.c_str(), "rb"); if (!f) return d;
    fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET);
    if (!d.empty() && fread(d.data(), 1, d.size(), f) != d.size()) d.clear();
    fclose(f); return d;
}
static bool exists(const std::string& p) { FILE* f = fopen(p.c_str(), "rb"); if (f) fclose(f); return f != nullptr; }

struct Tex { GLuint id = 0; int w = 1, h = 1; };
static std::map<std::string, Tex> texCache;
struct LazyTex { std::string path; uint32_t used = 0; int bytes = 0; bool res = false; };
static std::vector<LazyTex> lazyTex; static uint32_t gTexTick = 1; static size_t gTexBytes = 0;
static bool onD3D12() { static const bool v = strstr((const char*)glGetString(GL_RENDERER), "D3D12") != nullptr; return v; }   // Mesa/D3D12 (WSL) trava ao subir textura no meio do quadro
static void texUpload(GLuint id) {
    LazyTex& z = lazyTex[id]; auto d = readFile(z.path); uint16_t w, h; uint32_t fmt; if (d.size() < 12) return; memcpy(&w, &d[4], 2); memcpy(&h, &d[6], 2); memcpy(&fmt, &d[8], 4);
    z.bytes = w * h * (fmt == 1 ? 2 : 4); if (d.size() < 12u + z.bytes) return;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    const bool wide = onD3D12();
    if (wide) { glFlush(); if (fmt == 1) { std::vector<uint8_t> e(12 + w * h * 4); for (int i = 0; i < w * h; i++) { uint16_t c; memcpy(&c, &d[12 + i * 2], 2); for (int k = 0; k < 4; k++) e[12 + i * 4 + k] = (c >> (12 - 4 * k) & 15) * 17; } d.swap(e); fmt = 0; z.bytes = w * h * 4; } }
    if (wide) {   // via PBO grande: nao passa pelo suballocator de staging do Mesa/D3D12, que entra em deadlock
        static GLuint pbo = 0; if (!pbo) glGenBuffers(1, &pbo); while (glGetError()) {} glBindBuffer(0x88EC, pbo);
        if (!glGetError()) { glBufferData(0x88EC, std::max(z.bytes, 4 << 20), nullptr, GL_STREAM_DRAW); glBufferSubData(0x88EC, 0, z.bytes, &d[12]); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); glBindBuffer(0x88EC, 0); z.res = true; gTexBytes += z.bytes; return; } }
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, fmt == 1 ? GL_UNSIGNED_SHORT_4_4_4_4 : GL_UNSIGNED_BYTE, &d[12]);
    z.res = true; gTexBytes += z.bytes;
}
static void bindTex(GLuint id) {   // sobe a textura no 1o uso
    glBindTexture(GL_TEXTURE_2D, id); if (id >= lazyTex.size() || lazyTex[id].path.empty()) return;
    lazyTex[id].used = gTexTick; if (!lazyTex[id].res) texUpload(id);
}
static void texFrame() {           // fim de quadro: acima do orcamento, solta as nao usadas ha mais tempo
    gTexTick++; const size_t MAXB = 96u << 20; if (gTexBytes <= MAXB || onD3D12()) return;
    std::vector<std::pair<uint32_t, GLuint>> o; for (size_t i = 0; i < lazyTex.size(); i++) if (lazyTex[i].res && gTexTick - lazyTex[i].used > 300) o.push_back({lazyTex[i].used, (GLuint)i});
    std::sort(o.begin(), o.end()); uint32_t px = 0;
    for (auto& q : o) { if (gTexBytes <= MAXB * 3 / 4) break; LazyTex& z = lazyTex[q.second]; glBindTexture(GL_TEXTURE_2D, q.second); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &px); z.res = false; gTexBytes -= z.bytes; }
}
static Tex loadTex(const std::string& p) {
    auto it = texCache.find(p); if (it != texCache.end()) return it->second;
    Tex t; unsigned char d[12]; FILE* f = fopen(p.c_str(), "rb"); size_t n = f ? fread(d, 1, 12, f) : 0; if (f) fclose(f);
    if (n < 12 || memcmp(d, "GCT1", 4)) { fprintf(stderr, "tex falhou: %s\n", p.c_str()); return t; }
    uint16_t w, h; memcpy(&w, &d[4], 2); memcpy(&h, &d[6], 2); t.w = w; t.h = h;
    glGenTextures(1, &t.id); if (lazyTex.size() <= t.id) lazyTex.resize(t.id + 256); lazyTex[t.id].path = p;
    texCache[p] = t; if (onD3D12()) { glBindTexture(GL_TEXTURE_2D, t.id); lazyTex[t.id].used = gTexTick; texUpload(t.id); } return t;
}

struct Mesh { GLuint vbo = 0, ibo = 0; int nidx = 0, hidIdx = 0; std::vector<float> cpu; };
// v: 6 floats por vertice (xyz uv osso); bp: posicao de bind por osso. Calcula normais suaves (cartoon/contorno); vertices coincidentes sao soldados
static Mesh buildMesh(const std::vector<float>& v, const uint16_t* ix, uint32_t ni, const std::vector<float>& bp) {
    Mesh m; uint32_t nv = v.size() / 6; int nbn = bp.size() / 3; std::vector<float> vn(nv * 9), w(nv * 3), n(nv * 3, 0.f); if (!nv || !ni) return m;
    std::vector<uint32_t> rep(nv); std::map<std::array<int, 3>, uint32_t> weld; float ce[3] = {0, 0, 0}; double vol = 0;
    for (uint32_t i = 0; i < nv; i++) { int b = (int)v[i * 6 + 5]; std::array<int, 3> k;
        for (int j = 0; j < 3; j++) { w[i * 3 + j] = v[i * 6 + j] + (b < nbn ? bp[b * 3 + j] : 0); ce[j] += w[i * 3 + j] / nv; k[j] = (int)lroundf(w[i * 3 + j] * 2000); }
        rep[i] = weld.emplace(k, i).first->second; }
    for (uint32_t t = 0; t + 2 < ni; t += 3) { const uint16_t* q = ix + t; if (q[0] >= nv || q[1] >= nv || q[2] >= nv) continue;
        const float *a = &w[q[0] * 3], *b = &w[q[1] * 3], *c = &w[q[2] * 3]; float e[3], f[3], g[3]; for (int j = 0; j < 3; j++) { e[j] = b[j] - a[j]; f[j] = c[j] - a[j]; }
        g[0] = e[1] * f[2] - e[2] * f[1]; g[1] = e[2] * f[0] - e[0] * f[2]; g[2] = e[0] * f[1] - e[1] * f[0];
        for (int j = 0; j < 3; j++) { vol += g[j] * (a[j] - ce[j]); for (int h = 0; h < 3; h++) n[rep[q[h]] * 3 + j] += g[j]; } }
    float sg = vol < 0 ? -1.f : 1.f;
    for (uint32_t i = 0; i < nv; i++) { const float* r = &n[rep[i] * 3]; float l = sqrtf(r[0] * r[0] + r[1] * r[1] + r[2] * r[2]); memcpy(&vn[i * 9], &v[i * 6], 24);
        for (int j = 0; j < 3; j++) vn[i * 9 + 6 + j] = l > 1e-12f ? sg * r[j] / l : 0; }
    glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, vn.size() * 4, vn.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &m.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, ix, GL_STATIC_DRAW);
    m.cpu = v; m.nidx = ni; return m;
}
static std::vector<float> readBind(const std::vector<uint8_t>& d) {   // cauda do GCM1: por osso i16 pai + 3 floats
    uint32_t nv, ni, nb; memcpy(&nv, &d[4], 4); memcpy(&ni, &d[8], 4); memcpy(&nb, &d[12], 4); size_t bo = 16 + nv * 22 + ni * 2; std::vector<float> bp(nb * 3, 0.f);
    if (d.size() >= bo + nb * 14) for (uint32_t i = 0; i < nb; i++) memcpy(&bp[i * 3], &d[bo + i * 14 + 2], 12); return bp; }
static Mesh loadModel(const std::string& p) {
    Mesh m; auto d = readFile(p);
    if (d.size() < 16 || memcmp(d.data(), "GCM1", 4)) { fprintf(stderr, "modelo falhou: %s\n", p.c_str()); return m; }
    uint32_t nv, ni; memcpy(&nv, &d[4], 4); memcpy(&ni, &d[8], 4);
    const size_t vs = 22, voff = 16, ioff = voff + nv * vs;
    if (d.size() < ioff + ni * 2) { fprintf(stderr, "modelo truncado: %s\n", p.c_str()); return m; }
    std::vector<float> v(nv * 6); std::vector<uint16_t> ix(ni); memcpy(ix.data(), &d[ioff], ni * 2);
    for (uint32_t i = 0; i < nv; i++) { memcpy(&v[i * 6], &d[voff + i * vs], 20); int b = d[voff + i * vs + 20]; v[i * 6 + 5] = float(b < MAX_BONES ? b : 0); }
    return buildMesh(v, ix.data(), ni, readBind(d));
}
// avatar modular: part_NN.prt da base + pecas Coordi (GCP1, slots 0 elmo 1 jaqueta 2 calca 3 luva 4 bota 5 manto 6 arma 7 rosto 8 arma so no ataque)
static Tex gAvatarTex; static int gFaceRow = -1; static std::string gFaceCur;
static bool headOrnament(const std::vector<uint8_t>& d) {   // tiara/chifre: peca de cabeca rasa, sem cabelo -> soma a base em vez de trocar
    uint32_t nv, sl; memcpy(&nv, &d[4], 4); memcpy(&sl, &d[12], 4); if (sl) return false; float a = 1e9f, b = -1e9f; for (uint32_t i = 0; i < nv; i++) { float z; memcpy(&z, &d[16 + i * 22 + 8], 4); a = fminf(a, z); b = fmaxf(b, z); } return b - a < 0.2f;
}
static int gWpnA = 0, gWpnB = 0;   // [agit] faixa de indices da arma no avatar
static bool loadAvatar(const std::string& pd, const std::vector<std::string>& over, const std::vector<std::string>& gear, Mesh& out, Tex& tex) {
    gWpnA = gWpnB = 0;   // [agit]
    gFaceRow = -1; gFaceCur = ""; auto base = readFile(pd + "player.bin"); if (base.size() < 16 || !exists(pd + "part_00.prt")) return false;
    std::vector<std::pair<int, std::vector<uint8_t>>> P; bool repl[9] = {};
    auto add = [&](const std::string& f, bool ov) { auto d = readFile(f); if (d.size() < 20 || memcmp(d.data(), "GCP1", 4)) return; uint32_t sl; memcpy(&sl, &d[12], 4); if (sl == 261) { P.push_back({5, std::move(d)}); return; } if (sl > 8) return;   // 261 = adorno
        if (ov) { if (!headOrnament(d)) repl[sl] = true; } else if (repl[sl]) return; P.push_back({(int)sl, std::move(d)}); };
    for (auto& f : over) add(f, true);
    bool co[9]; memcpy(co, repl, sizeof co);
    for (auto& f : gear) { auto d = readFile(f); uint32_t sl = 9; if (d.size() > 20) memcpy(&sl, &d[12], 4); if (sl == 261) add(f, true); else if (sl < 9 && !co[sl]) { add(f, true); if (sl == 6) repl[8] = true; } }
    for (int i = 0; i < 24; i++) { char b[32]; snprintf(b, sizeof b, "part_%02d.prt", i); if (!exists(pd + b)) break; add(pd + b, false); }
    std::stable_sort(P.begin(), P.end(), [](auto& a, auto& b) { return a.first < b.first; }); int n = P.size(); if (!n) return false;
    std::vector<float> v; std::vector<uint16_t> ix; std::vector<uint16_t> px(128 * 128 * n, 0); int hid = 0;
    for (int k = 0; k < n; k++) { auto& d = P[k].second; uint32_t nv, ni; memcpy(&nv, &d[4], 4); memcpy(&ni, &d[8], 4); size_t io = 16 + nv * 22, to = io + ni * 2; if (d.size() < to + 4 || v.size() / 6 + nv > 65535) continue;
        uint16_t w, h; memcpy(&w, &d[to], 2); memcpy(&h, &d[to + 2], 2); if (!w || !h || d.size() < to + 4 + size_t(w) * h * 2) continue; uint16_t v0 = v.size() / 6; if (P[k].first == 7) gFaceRow = k;
        for (uint32_t i = 0; i < nv; i++) { float f[5]; memcpy(f, &d[16 + i * 22], 20); int b = d[16 + i * 22 + 20]; v.insert(v.end(), {f[0], f[1], f[2], f[3], (f[4] + k) / n, float(b < MAX_BONES ? b : 0)}); }
        for (uint32_t i = 0; i < ni; i++) { uint16_t q; memcpy(&q, &d[io + i * 2], 2); ix.push_back(q + v0); } if (P[k].first == 8) hid += ni;
        if (P[k].first == 6) { if (!gWpnB) gWpnA = ix.size() - ni; gWpnB = ix.size(); }   // [agit]
        for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) memcpy(&px[(k * 128 + y) * 128 + x], &d[to + 4 + (size_t(y * h / 128) * w + x * w / 128) * 2], 2); }
    out = buildMesh(v, ix.data(), ix.size(), readBind(base)); out.hidIdx = hid;
    if (!gAvatarTex.id) glGenTextures(1, &gAvatarTex.id); gAvatarTex.w = 128; gAvatarTex.h = 128 * n; glBindTexture(GL_TEXTURE_2D, gAvatarTex.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 128, 128 * n, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, px.data()); tex = gAvatarTex; return true;
}
static int gHidIdx = 0;
struct Anim { int nframes = 0, nbones = 0; float fps = 55; std::vector<float> m; std::vector<float> rootX;   // rootX: deslocamento x da raiz por frame (.frm), un. do modelo
    float dur() const { return nframes / fps; } };
static Anim loadAnim(const std::string& p) {
    Anim a; if (p.empty() || !exists(p)) return a;
    auto d = readFile(p);
    if (d.size() < 16 || memcmp(d.data(), "GCA2", 4)) { fprintf(stderr, "anim invalida: %s\n", p.c_str()); return a; }
    uint32_t nf, nb; memcpy(&nf, &d[4], 4); memcpy(&nb, &d[8], 4); memcpy(&a.fps, &d[12], 4);
    if (nb > (uint32_t)MAX_BONES || d.size() < 16 + size_t(nf) * nb * 48) { fprintf(stderr, "anim invalida: %s\n", p.c_str()); return a; }
    a.nframes = nf; a.nbones = nb; a.m.resize(size_t(nf) * nb * 12); memcpy(a.m.data(), &d[16], a.m.size() * 4);
    if (a.fps <= 0) a.fps = 55;
    size_t tail = 16 + size_t(nf) * nb * 48;   // cauda opcional "RMX1" + nf floats (tools/convert.py)
    if (d.size() >= tail + 4 + nf * 4 && !memcmp(&d[tail], "RMX1", 4)) { a.rootX.resize(nf); memcpy(a.rootX.data(), &d[tail + 4], nf * 4); }
    return a;
}

enum AnimId { A_IDLE, A_WALK, A_ATK1, A_ATK2, A_ATK3, A_JUMP, A_HIT, A_DIE, A_ATK4, A_ATK5, A_RUN, A_DASHATK, A_AIRATK, A_FLYATK, A_SP1, A_SP2, A_SP3, A_SP4, A_DASH, A_JREADY, A_DJUMP, A_BRAKE, A_WAKE, A_WINPOS, A_JDASH, A_BLOW /* [golpes] */, A_PORTAL, A_COUNT };   // [cobertura] A_JDASH: arrancada no ar
// Movimento: NAO esta nos scripts (fica no executavel); valores estimados (ver converted/player_params.txt [EST])
static float WALK_SPEED = 154, RUN_SPEED = 330; static const float JUMP_V = 780;   // andar/correr: playertemplate0_0.lua
// Ataques da Elesis 1 (Elesis1Script.stg / ElesisDamagesTemplate): frames a 55 ticks/s
struct AtkDef { int anim; int nHits; int hitF[5]; int chainF, lenF, next; float dmgPct, knockX, reach, lunge, launchY; bool knockDown, air, flyFrom; bool special = false; };
enum { K_C1, K_C2, K_C3, K_C4, K_C5, K_DASH, K_AIR, K_FLY, K_SP1, K_SP2, K_SP3, K_SP4, K_WAKE, K_BLOW /* [golpes] */, K_COUNT };
static AtkDef ATK[K_COUNT] = {
    {A_ATK1,    1, {8, 0},   18, 30, K_C2, 9.45f,  0.006f, 95, 30, 0,   false, false, true},
    {A_ATK2,    1, {5, 0},   10, 24, K_C3, 9.45f,  0.004f, 95, 30, 0,   false, false, true},
    {A_ATK3,    1, {11, 0},  19, 30, K_C4, 9.45f,  0.010f, 100, 40, 0,  false, false, true},
    {A_ATK4,    2, {14, 18}, 20, 32, K_C5, 4.725f, 0.010f, 100, 40, 0,  false, false, true},
    {A_ATK5,    1, {17, 0},  99, 34, -1,   9.45f,  0.022f, 115, 60, 300, true, false, false},
    {A_DASHATK, 2, {8, 11},  99, 24, -1,   4.09f,  0.014f, 110, 160, 280, true, false, false},
    {A_AIRATK,  1, {3, 0},   99, 29, -1,   7.0f,   0.006f, 90, 0, 0,     false, true, false},
    {A_FLYATK,  2, {9, 33},  99, 44, -1,   12.65f, 0.010f, 100, 20, 520, true, false, false},
    // especiais (Elesis1Script SPECIAL1-3 Lv1): Mega Slash 5 hits, Sword Fire, Critical X; custam 1/2/3 barras de MP
    {A_SP1,     5, {14, 24, 34, 40, 42}, 99, 44, -1, 19.734f, 0.010f, 170, 0, 320, true, false, false, true},
    {A_SP2,     1, {19},     99, 24, -1,   40.922f, 0.020f, 330, 0, 360, true, false, false, true},
    {A_SP3,     1, {19},     99, 28, -1,   42.02f, 0.014f, 210, 0, 480, true, false, false, true},
    {A_SP4,     1, {10},     99, 28, -1,   85.05f, 0.010f, 260, 0, 480, true, false, false, true},   // so com skill sp4 aprendida
    {A_WAKE,    0, {0},      99, 60, -1,   5.25f, 0.010f, 90, 0, 300,    true, false, false},   // golpe ao levantar: acertos em moves/<id>_wake.txt
    {A_BLOW,    0, {0},      99, 30, -1,   5.25f, 0.010f, 90, 0, 0,      false, false, false},   // [golpes] guarda, contra-ataque, giro e emendas: dados em blows/<id>.txt
};
struct Model {
    Mesh mesh; Tex tex; Anim anims[A_COUNT]; float scale = 1, cx = 0, cy = 0, cz = 0, heightPx = 100;
    const Anim& get(int id) const {          // fallback: walk->idle, atk2/3->atk1, demais->idle
        if (anims[id].nframes) return anims[id];
        if ((id == A_ATK2 || id == A_ATK3 || id == A_ATK4 || id == A_ATK5 || id == A_DASHATK || id == A_AIRATK || id == A_FLYATK) && anims[A_ATK1].nframes) return anims[A_ATK1];
        if (id == A_RUN && anims[A_WALK].nframes) return anims[A_WALK];
        return anims[A_IDLE].nframes ? anims[A_IDLE] : anims[A_WALK];
    }
    bool has(int id) const { return anims[id].nframes > 0; }
};
// pxPerUnit > 0: escala fixa px por unidade do modelo (mantem os tamanhos relativos do jogo); senao ajusta a altura pedida
static const float MODEL_PX = 320;    // 1 un. do modelo = 1 un. do mundo (conferido no video: cogumelo 58 px)
static const float PLAYER_PX = 112;   // 320 * 0.35 (escala dos humanoides); conferido no video com o Uno
static const float PLAYER_H = 105;    // altura do corpo para acertos e textos
static void fitModel(Model& M, float heightPx, float pxPerUnit = 0) {        // bounds com a pose do frame 0
    float mn[3] = {1e9f,1e9f,1e9f}, mx[3] = {-1e9f,-1e9f,-1e9f};
    const Anim& A = M.get(A_IDLE);
    for (size_t i = 0; i + 5 < M.mesh.cpu.size(); i += 6) {
        const float* p = &M.mesh.cpu[i]; float q[3] = {p[0], p[1], p[2]}; int b = (int)p[5];
        if (A.nframes && b < A.nbones) { const float* m = &A.m[size_t(b) * 12]; for (int r = 0; r < 3; r++) q[r] = m[r*4]*p[0] + m[r*4+1]*p[1] + m[r*4+2]*p[2] + m[r*4+3]; }
        for (int k = 0; k < 3; k++) { mn[k] = fminf(mn[k], q[k]); mx[k] = fmaxf(mx[k], q[k]); }
    }
    M.mesh.cpu.clear(); M.mesh.cpu.shrink_to_fit();
    float h = mx[1] - mn[1]; if (h <= 0) h = 1;
    if (pxPerUnit > 0) heightPx = h * pxPerUnit;
    M.heightPx = heightPx; M.scale = heightPx / h; M.cx = (mn[0] + mx[0]) / 2; M.cy = mn[1]; M.cz = (mn[2] + mx[2]) / 2;
}

// ---------------------------------------------------------------- GL
static GLuint compile(GLenum t, const char* s) {
    GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &s, nullptr); glCompileShader(sh);
    GLint ok; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); fprintf(stderr, "shader: %s\n", log); }
    return sh;
}
static GLuint program(const char* vs, const char* fs) {
    GLuint p = glCreateProgram(); glAttachShader(p, compile(GL_VERTEX_SHADER, vs)); glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
    glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUV"); glBindAttribLocation(p, 2, "aBone"); glBindAttribLocation(p, 3, "aNrm"); glLinkProgram(p); return p;
}
// Rampa SHELL0VS.dds do jogo (2 tons, modulate2x): sombra (129,110,109), luz (140,138,140); contorno edgetexture.dds = (50,50,50). Direcao da luz [EST]
static std::string VS_SKIN =
    "attribute vec3 aPos; attribute vec2 aUV; attribute float aBone; attribute vec3 aNrm; uniform vec4 uBones[96]; uniform mat4 uMVP; uniform vec3 uLight; uniform vec4 uEdge; varying vec2 vUV; varying float vL;"
    "void main(){ int b=int(aBone)*3; vec4 p=vec4(aPos,1.0); vec3 q=vec3(dot(uBones[b],p),dot(uBones[b+1],p),dot(uBones[b+2],p));"
    " vec3 n=vec3(dot(uBones[b].xyz,aNrm),dot(uBones[b+1].xyz,aNrm),dot(uBones[b+2].xyz,aNrm)); vL=dot(n,uLight);"
    " vUV=aUV; vec4 g=uMVP*vec4(q,1.0); vec2 e=(uMVP*vec4(n,0.0)).xy/uEdge.xy; float l=length(e); if(l>0.0001) g.xy+=e/l*uEdge.xy*uEdge.z; g.z+=uEdge.w; gl_Position=g; }";
static const char* FS_SKIN =
    "precision mediump float; uniform sampler2D uTex; uniform vec4 uTint; uniform vec4 uAdd; uniform vec3 uSh; uniform vec3 uLt; varying vec2 vUV; varying float vL;"
    "void main(){ vec4 c=texture2D(uTex,vUV); if(c.a<0.35) discard; vec3 r=mix(uSh,uLt,smoothstep(-0.04,0.04,vL));"
    " gl_FragColor=vec4(mix(c.rgb*r*uTint.rgb,uAdd.rgb,uAdd.a),c.a*uTint.a); }";
static const char* VS_FLAT =
    "attribute vec3 aPos; attribute vec2 aUV; uniform mat4 uMVP; uniform vec4 uUV; varying vec2 vUV;"
    "void main(){ vUV=uUV.xy+aUV*uUV.zw; gl_Position=uMVP*vec4(aPos,1.0); }";
static const char* VS_TRAIL = "attribute vec4 aPos; attribute vec2 aUV; varying vec2 vUV; varying float vA; void main(){ vUV=aUV; vA=aPos.z; gl_Position=vec4(aPos.xy,-0.5,1.0); }";
static const char* FS_TRAIL = "precision mediump float; uniform sampler2D uTex; varying vec2 vUV; varying float vA; void main(){ vec4 c=texture2D(uTex,vUV); gl_FragColor=vec4(c.rgb*vA,1.0); }";
static const char* FS =
    "precision mediump float; uniform sampler2D uTex; uniform vec4 uTint; uniform vec4 uAdd; varying vec2 vUV;"
    "void main(){ vec4 c=texture2D(uTex,vUV)*uTint; if(c.a<0.1) discard; gl_FragColor=vec4(c.rgb+uAdd.rgb,c.a); }";

static GLuint pSkin, pFlat, pTrail, qvbo, whiteTex;
static GLint sLight, sEdge, sMVP, sBones, sTint, sAdd, fMVP, fUV, fTint, fAdd;
static float identity[MAX_BONES * 12];

static void beginFlat() {
    glUseProgram(pFlat); glDisableVertexAttribArray(2); glDisableVertexAttribArray(3); glBindBuffer(GL_ARRAY_BUFFER, qvbo);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
    glUniform4f(fAdd, 0, 0, 0, 0);
}
static void quad(GLuint tex, float x, float y, float w, float h, float r = 1, float g = 1, float b = 1, float a = 1) {
    float m[16] = { 2*w/W,0,0,0, 0,2*h/H,0,0, 0,0,1,0, 2*x/W-1, 2*y/H-1, 0.99f, 1 };
    glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, 0, 0, 1, 1); glUniform4f(fTint, r, g, b, a);
    bindTex(tex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
static void rect(float x, float y, float w, float h, float r, float g, float b, float a = 1) { quad(whiteTex, x, y, w, h, r, g, b, a); }

// ---------------------------------------------------------------- HUD original (converted/ui/hud.txt, referencia 1024x768)
// personagem data-driven: converted/chars/<id>/char.txt (formato em docs/chars.md); sobrescreve ATK e lista de animacoes
static const char* ATK_NAME[K_COUNT] = {"atk1", "atk2", "atk3", "atk4", "atk5", "dashatk", "airatk", "flyatk", "sp1", "sp2", "sp3", "sp4", "wake", "blow" /* [golpes] */};
static const char* ANIM_NAME[] = {"idle", "walk", "atk1", "atk2", "atk3", "jump", "hit", "die", "atk4", "atk5", "run", "dashatk", "airatk", "flyatk", "sp1", "sp2", "sp3", "sp4", "dash", "jumpready", "doublejump", "brake", "wake", "win", "jdash", "blow", "portal"};
static_assert(sizeof(ANIM_NAME) / sizeof(*ANIM_NAME) == A_COUNT, "ANIM_NAME fora de sincronia com AnimId");
static int nameIdx(const char* const* tab, int n, const std::string& s) { for (int i = 0; i < n; i++) if (s == tab[i]) return i; return -1; }
// caixas de acerto reais (linhas `hit` de tools/combat_export.py, docs/combate.md): frames f0..f1, caixa relativa aos pes (x para frente), dano, knock px/s, reacao
struct HitBox { int f0, f1; float x, y, w, h, dmg, kx, ky; int react; bool obj; std::string dt; int slow = 0; };   // slow = pausa no impacto (ticks) do script; react 0 leve 1 forte 2 derruba 3 lanca
static std::vector<HitBox> HITS[K_COUNT]; static std::map<std::string, std::vector<HitBox>> hitLib; static int comboFrom[K_COUNT]; static float gMpGain = 0.03f;   // barras por golpe
static float spCost[4] = {0.9f, 1.9f, 2.9f, 3.9f}, spCool[4] = {10, 20, 30, 45}, spCd[4] = {0, 0, 0, 0}, gMpRegen = 0.067f; static Tex spIcon[4]; static float spIconUV[4][4];   // custo/recarga: SlotSkill (reais); regen e ganho por golpe em barras [EST], proporcionais a fManaAutoRecoveryRatio/ByAttackMon do template
static std::vector<std::pair<int,int>> INVUL[K_COUNT], ARMOR[K_COUNT];
static struct ComboX { bool aut = false; int far = -1, end = -1; float dist = 0; } COMBOX[K_COUNT];   // [combo] aut: emenda sem apertar; far: proximo golpe quando nao ha inimigo ate dist px a frente; end: golpe que vem se a animacao acabar sem emenda
struct AtkMove { int f; bool y, add; float v; }; static std::vector<AtkMove> MOVES[K_COUNT]; static std::map<std::string, std::vector<AtkMove>> moveLib;   // velocidade por frame do golpe (px/s)
// ativacao do especial (tools/special_export.py): o cenario ganha a cor do golpe por 57 ticks, volta 5 por tick, e a camera aproxima
struct SpecCall { int f; float c[3], zoom; }; static std::vector<SpecCall> SPEC[K_COUNT]; static std::map<std::string, std::vector<SpecCall>> specLib;
static float gBgC[3] = {255, 255, 255}, gBgAcc = 0; static int gSpecT = 0; static bool gBossCam = false;
static vis::AfterImage gAfter;   // imagem residual do corpo (StartAfterImage dos scripts)
static void specStart(const SpecCall& s) { if (s.zoom < 0) { if (s.zoom > -1.5f) gAfter.start(); else gAfter.stop(); return; } for (int i = 0; i < 3; i++) gBgC[i] = s.c[i]; gSpecT = 57; if (s.zoom > 0) gCam.setZoom(s.zoom); }
static void specTick(float dt) { gBgAcc += dt * 55; int n = (int)gBgAcc; gBgAcc -= n; while (n-- > 0) { if (gSpecT > 0) gSpecT--; else for (float& c : gBgC) c = fminf(255, c + 5); } gCam.setHold(gSpecT > 0); }
static float roomZoom(const std::string& root, const std::string& stageDir) {   // camera mais aberta das masmorras de chefe gigante (stages/dungeons.txt: id do jogo)
    static std::map<std::string, int> ids; auto pre = [](std::string q) { size_t u = q.find_last_of('/'); if (u != std::string::npos) q = q.substr(u + 1); u = q.find_last_of('_'); return u == std::string::npos ? q : q.substr(0, u); };
    if (ids.empty()) { ids["-"] = 0; if (FILE* f = fopen((root + "/stages/dungeons.txt").c_str(), "r")) { char l[512], a[128], b[128], c[128]; int i; while (fgets(l, sizeof l, f)) if (sscanf(l, "dungeon %d %127s %127s %127s", &i, a, b, c) == 4) ids.emplace(pre(c), i); fclose(f); } }
    if (auto* q = modes::infOf(stageDir)) return rules::dungeonZoom(q->id);   // [modos]
    auto it = ids.find(pre(stageDir)); return it == ids.end() ? 1.f : rules::dungeonZoom(it->second); }
static void bgTint(float* o) { for (int i = 0; i < 3; i++) o[i] = gSpecT > 50 ? 1.f : (gBgC[i] / 255 * 205 + 50) / 255; }
static struct { float walk = 0, run = 0, jumpY = 616, runJumpY = 528, runJumpX = 440; } PHYS;   // template do personagem
static float GRAVITY = 1452; static int gLieFrame = 0;
struct CharDef { std::string name; float hp = 0, atk = 0, walk = 0, run = 0; std::string animFile[A_COUNT]; int maxCombo = 5; bool ok = false; bool upFly = true; };
static CharDef loadCharDef(const std::string& dir) {
    CharDef C; FILE* f = fopen((dir + "/char.txt").c_str(), "r"); if (!f) return C; C.ok = true;
    gHidIdx = 0; char l[1024]; int lastCombo = 0; hitLib.clear(); moveLib.clear(); PHYS = {}; for (int i = 0; i < K_COUNT; i++) { HITS[i].clear(); INVUL[i].clear(); ARMOR[i].clear(); MOVES[i].clear(); comboFrom[i] = -1; COMBOX[i] = {}; } gMpGain = 0.03f; gMpRegen = 0.067f;
    {   specLib.clear(); for (auto& v : SPEC) v.clear(); std::string b = dir; while (!b.empty() && b.back() == '/') b.pop_back(); size_t u = b.find_last_of('/'); std::string me = u == std::string::npos ? b : b.substr(u + 1);
        if (FILE* q = fopen((dir + "/../../fx/special.txt").c_str(), "r")) { char d[64], n[64]; SpecCall c; while (fgets(l, sizeof l, q)) if (sscanf(l, "special %63s %63s %d %f %f %f %f", d, n, &c.f, c.c, c.c + 1, c.c + 2, &c.zoom) == 7 && me == d) { specLib[n].push_back(c); int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0) SPEC[i].push_back(c); } fclose(q); } }
    { static const float c0[4] = {0.9f, 1.9f, 2.9f, 3.9f}, d0[4] = {10, 20, 30, 45}; memcpy(spCost, c0, sizeof c0); memcpy(spCool, d0, sizeof d0); }
    while (fgets(l, sizeof l, f)) {
        std::istringstream is(l); std::string k; is >> k;
        auto kvs = [&](const char* key, float def) { const char* p = strstr(l, key); return p ? (float)atof(p + strlen(key)) : def; };
        if (k == "name") { is >> C.name; C.upFly = false; }
        else if (k == "input") { std::string a2, b2; is >> a2 >> b2; if (a2 == "up") C.upFly = true; }
        else if (k == "stats") { C.hp = kvs("hp=", 0); C.atk = kvs("atk=", 0); C.walk = kvs("speed=", 0); C.run = kvs("run=", 0); }
        else if (k == "anim") { std::string n, fn; is >> n >> fn; int i = nameIdx(ANIM_NAME, A_COUNT, n == "wait" ? "idle" : n); if (i >= 0) C.animFile[i] = fn; }
        else if (k == "hit") { std::string n, rs; HitBox h{}; is >> n >> h.f0 >> h.f1 >> h.x >> h.y >> h.w >> h.h >> h.dmg >> h.kx >> h.ky >> rs; if (is.fail()) continue;
            { int sl = 0; if (is >> sl) h.slow = sl < 0 ? 0 : sl > 20 ? 20 : sl; }
            h.react = rs == "heavy" ? 1 : rs == "down" ? 2 : rs == "launch" ? 3 : 0; h.obj = strstr(l, "box=dt") != nullptr; if (const char* q = strstr(l, " dt=")) { char b[96] = ""; sscanf(q + 4, "%95s", b); h.dt = b; } hitLib[n].push_back(h); int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0) HITS[i].push_back(h); }
        else if (k == "combo") { std::string n, w; int fr = -1; is >> n >> w >> fr; int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0 && w == "next_from_frame") comboFrom[i] = fr;
            if (i >= 0) { ComboX& X = COMBOX[i]; char b[64]; X.aut = kvs(" auto=", 0) > 0; X.dist = kvs(" dist=", 160); if (const char* p = strstr(l, " far=")) if (sscanf(p + 5, "%63s", b) == 1) X.far = nameIdx(ATK_NAME, K_COUNT, b); if (const char* p = strstr(l, " end=")) if (sscanf(p + 5, "%63s", b) == 1) X.end = nameIdx(ATK_NAME, K_COUNT, b); } }   // [combo]
        else if (k == "invul") { std::string n; int a0 = 0, a1 = 0; is >> n >> a0 >> a1; int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0 && !is.fail()) INVUL[i].push_back({a0, a1}); }
        else if (k == "weapon_hidden_idx") is >> gHidIdx;
        else if (k == "armor") { std::string n; int a0 = 0, a1 = 0; is >> n >> a0 >> a1; int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0 && !is.fail()) ARMOR[i].push_back({a0, a1}); }
        else if (k == "move") { std::string n, ax, ad; AtkMove m{}; is >> n >> m.f >> ax >> m.v; if (is.fail()) continue; is >> ad; m.y = ax == "y"; m.add = ad == "add"; if (!m.y) m.v = fabsf(m.v);   // pares +v/-v = um por lado: sempre a frente
            auto& L = moveLib[n]; bool dup = false; for (auto& o : L) if (o.f == m.f && o.y == m.y && o.v == m.v) dup = true; if (dup) continue; L.push_back(m); int i = nameIdx(ATK_NAME, K_COUNT, n); if (i >= 0) MOVES[i].push_back(m); }
        else if (k == "phys") { PHYS.walk = kvs("walk=", 0); PHYS.run = kvs("run=", 0); PHYS.jumpY = kvs(" jumpy=", 616); PHYS.runJumpY = kvs("runjumpy=", PHYS.jumpY); PHYS.runJumpX = kvs("runjumpx=", PHYS.run); GRAVITY = kvs("gravity=", 1452); }
        else if (k == "mpgain") { float v = 0; is >> v; if (v > 0) gMpGain = 0.03f * v / 0.005156f; }
        else if (k == "mpregen") { float v = 0; is >> v; if (v > 0) gMpRegen = 0.067f * v / 0.55f; }
        else if (k == "mpcost") { std::string n; float v = 0; is >> n >> v; if (n.size() == 3 && n.rfind("sp", 0) == 0 && n[2] >= '1' && n[2] <= '4' && v > 0 && v < 5) { spCost[n[2] - '1'] = v; float cd = kvs("cooldown=", 0); if (cd > 0) spCool[n[2] - '1'] = cd; } }
        else if (k == "atk") { std::string n; is >> n; int i = nameIdx(ATK_NAME, K_COUNT, n); if (i < 0) continue; AtkDef& A = ATK[i];
            std::string an; if (const char* p = strstr(l, "anim=")) { char b[64]; sscanf(p + 5, "%63s", b); int ai = nameIdx(ANIM_NAME, A_COUNT, b); if (ai >= 0) A.anim = ai; }
            if (const char* p = strstr(l, "hits=")) { A.nHits = 0; const char* q = p + 5; while (A.nHits < 5 && *q && *q != ' ' && *q != '\n') { A.hitF[A.nHits++] = atoi(q); while (*q && *q != ',' && *q != ' ' && *q != '\n') q++; if (*q == ',') q++; } }
            A.chainF = (int)kvs("chain=", (float)A.chainF); A.dmgPct = kvs("dmg=", A.dmgPct); A.knockX = kvs("knock=", A.knockX); A.reach = kvs("reach=", A.reach);
            A.lunge = kvs("lunge=", A.lunge); A.launchY = kvs("launch=", A.launchY); A.knockDown = kvs("down=", A.knockDown) > 0; A.air = kvs("air=", A.air) > 0; A.special = kvs("special=", A.special) > 0;
            if (const char* p = strstr(l, "next=")) { char b[64]; sscanf(p + 5, "%63s", b); A.next = nameIdx(ATK_NAME, K_COUNT, b); }
            if (i <= K_C5) lastCombo = std::max(lastCombo, i + 1); }
    }
    fclose(f); if (lastCombo) C.maxCombo = lastCombo;
    fprintf(stderr, "personagem %s: hp=%.0f atk=%.0f\n", C.name.c_str(), C.hp, C.atk); return C;
}
static void quadUV(GLuint tex, float x, float y, float w, float h, float u0, float v0, float uw, float vh, float a = 1) {
    float m[16] = { 2*w/W,0,0,0, 0,2*h/H,0,0, 0,0,1,0, 2*x/W-1, 2*y/H-1, 0.99f, 1 };
    glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, u0, v0, uw, vh); glUniform4f(fTint, 1, 1, 1, a);
    bindTex(tex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}
struct UiElem { std::string id; Tex t; float u, v, w, h, x, y, sw, sh; bool vis; };
struct NumFont { Tex t; float u, v, cw, ch, step, dw, dh; bool ok = false; };
struct Hud {
    std::map<std::string, NumFont> num; std::map<std::string, UiElem> x;   // fontes e pecas avulsas (combo, relogio)
    NumFont dmgOut, dmgIn;   // dano causado (amarelo) / recebido (vermelho)
    bool ok = false; std::vector<UiElem> base; std::vector<UiElem> bossBar, bossAlarm;
    int hpIdx = -1, mpIdx = -1, mpFullIdx = -1, expIdx = -1, lvUpIdx = -1, portraitIdx = -1; std::map<int, UiElem> portraits;
};
static Hud loadHud(const std::string& dir) {
    Hud H; FILE* f = fopen((dir + "/hud.txt").c_str(), "r"); if (!f) { fprintf(stderr, "sem HUD original em %s (usando HUD simples)\n", dir.c_str()); return H; }
    char l[1024], id[512], tx[128]; std::string screen;
    while (fgets(l, sizeof l, f)) {
        if (!strncmp(l, "screen ", 7)) { char s2[128]; sscanf(l + 7, "%127s", s2); screen = s2; continue; }
        if (!strncmp(l, "num ", 4)) {
            NumFont nf; char nm[64]; if (sscanf(l + 4, "%63s %127s %f %f %f %f %f %f %f", nm, tx, &nf.u, &nf.v, &nf.cw, &nf.ch, &nf.step, &nf.dw, &nf.dh) == 9) {
                nf.t = loadTex(dir + "/" + tx); nf.ok = nf.t.id != 0;
                if (!strncmp(nm, "combo_", 6) || !strncmp(nm, "dungeon_", 8)) H.num[nm] = nf; if (!strcmp(nm, "yellow_num")) H.dmgOut = nf; else if (!strcmp(nm, "red_num")) H.dmgIn = nf; }
            continue;
        }
        if (strncmp(l, "elem ", 5)) continue;
        UiElem e; char anc[16]; int vis = 1;
        int n = sscanf(l + 5, "%511s %127s %f %f %f %f %f %f %f %f %15s %d", id, tx, &e.u, &e.v, &e.w, &e.h, &e.x, &e.y, &e.sw, &e.sh, anc, &vis);
        if (n < 10 || strstr(id, ".hotkey_(")) continue;   // letras do teclado: a engine escreve o botao do controle
        e.id = id; e.vis = vis != 0; std::string sid = id;
        bool wantBase = screen == "dungeon_hud_base_elesis" && e.vis && sid.find("virtual_exp") == std::string::npos && sid.find("cooltime") == std::string::npos;
        bool wantBoss = screen == "game_overlay_ui_completo" && sid.find("boss_hp_bar0.") != std::string::npos;
        bool wantAlarm = screen == "game_overlay_ui_completo" && sid.find("boss_alram.") != std::string::npos;
        size_t pc = sid.find("my_head.headup_display_char");
        if (screen == "game_overlay_ui_completo" && pc != std::string::npos && isdigit((unsigned char)sid[pc + 27])) { e.t = loadTex(dir + "/" + tx); if (e.t.id) H.portraits[atoi(sid.c_str() + pc + 27)] = e; continue; }
        { size_t c6 = sid.find("combo_ui_s6."); if (c6 != std::string::npos) { e.t = loadTex(dir + "/" + tx); if (e.t.id) H.x[sid.substr(c6 + 12)] = e; continue; } }
        if (!wantBase && !wantBoss && !wantAlarm) continue;
        e.t = loadTex(dir + "/" + tx); if (!e.t.id) continue;
        if (wantBase) {
            if (sid.find("headup_display_hp_gauge") != std::string::npos) H.hpIdx = (int)H.base.size();
            if (sid.find("headup_display_mp_gauge") != std::string::npos) H.mpIdx = (int)H.base.size();
            if (sid.find("headup_mp_full") != std::string::npos) H.mpFullIdx = (int)H.base.size();
            if (sid.find("exp_gauge.exp_gauge_body") != std::string::npos) H.expIdx = (int)H.base.size();
            if (sid.find("my_head.headup_display_char0") != std::string::npos) H.portraitIdx = (int)H.base.size();
            if (sid.find("exp_level_up") != std::string::npos) { if (H.lvUpIdx >= 0) continue; H.lvUpIdx = (int)H.base.size(); }
            H.base.push_back(e);
        } else if (wantBoss) H.bossBar.push_back(e); else H.bossAlarm.push_back(e);
    }
    fclose(f); H.ok = !H.base.empty();
    fprintf(stderr, "HUD original: %zu elementos (hp=%d mp=%d), boss=%zu, alarme=%zu\n", H.base.size(), H.hpIdx, H.mpIdx, H.bossBar.size(), H.bossAlarm.size());
    return H;
}
// numero com a fonte original; (x,y) = centro-baixo em pixels de tela (y para cima)
static void drawNumber(const NumFont& f, int value, float x, float y, float scale, float a) {
    if (!f.ok) return; char s[16]; snprintf(s, sizeof s, "%d", value); int n = (int)strlen(s);
    float dw = f.dw * scale * W / 1024.f, dh = f.dh * scale * H / 768.f, x0 = x - n * dw * 0.5f;
    for (int i = 0; i < n; i++) { int d = s[i] - '0';
        quadUV(f.t.id, x0 + i * dw, y, dw, dh, (f.u + d * f.step) / f.t.w, f.v / f.t.h, f.cw / f.t.w, f.ch / f.t.h, a); }
}
// desenha um elemento; frac recorta a largura (barras), dx desloca (animacao do alarme)
static void drawElem(const UiElem& e, float frac = 1, float dx = 0, float a = 1) {
    float kx = W / 1024.f, ky = H / 768.f;
    float sw = e.sw * frac, uw = e.w * frac; if (sw <= 0) return;
    quadUV(e.t.id, (e.x + dx) * kx, H - (e.y + e.sh) * ky, sw * kx, e.sh * ky, e.u / e.t.w, e.v / e.t.h, uw / e.t.w, e.h / e.t.h, a);
}

// fonte 3x5: digitos + algumas letras
static uint16_t glyph(char c) {
    static const uint16_t D[] = {0x7B6F,0x2C97,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7249,0x7BEF,0x7BCF};
    if (c >= '0' && c <= '9') return D[c - '0'];
    switch (c) {
        case 'A': return 0x2BED; case 'C': return 0x7927; case 'E': return 0x79E7; case 'G': return 0x796F; case 'I': return 0x7497;
        case 'L': return 0x4927; case 'M': return 0x5FED; case 'N': return 0x6B6D; case 'O': return 0x7B6F; case 'P': return 0x7BE4;
        case 'R': return 0x7BF5; case 'S': return 0x79CF; case 'T': return 0x7492; case 'U': return 0x5B6F; case 'V': return 0x5B6A;
        case 'W': return 0x5BFD; case 'Y': return 0x5A92; case 'B': return 0x6BAE; case 'F': return 0x79E4; case 'H': return 0x5BED;
        case 'K': return 0x5BAD; case 'D': return 0x6B6E; case '!': return 0x2482; case '-': return 0x01C0; case '/': return 0x12A4;
    }
    return 0;
}
static void text(const char* s, float x, float y, float px, float r, float g, float b) {
    for (int i = 0; s[i]; i++) { uint16_t gl = glyph(s[i]);
        for (int py = 0; py < 5; py++) for (int pxi = 0; pxi < 3; pxi++)
            if (gl & (1 << (14 - (py * 3 + pxi)))) rect(x + i * px * 4 + pxi * px, y - py * px, px, px, r, g, b); }
}

// ---------------------------------------------------------------- jogo

// ---------------------------------------------------------------- particulas originais (converted/fx: fx.txt + bindings.txt; formato em docs/particles.md)
struct FxKey { float t; float v[3]; float h[3] = {0, 0, 0}; };   // h: meia-faixa do random (sorteado por particula)
static unsigned gFxSeed = 0;
struct FxDef { Tex tex; bool add = true; float life = 1, count = 1, rate = 10, dur = 0; bool burst = true; float vx = 0, vy = 0, spread = 0, spready = 0, gx = 0, gy = 0, ex = 0, ey = 0, erx = 0, ery = 0;
    float s0 = 32, s1 = 32, a0 = 1, a1 = 0, rot = 0, rotr = 0, rot1 = 0; float c0[3] = {1, 1, 1}, c1[3] = {1, 1, 1}; int cols = 1, rows = 1; float fps = 0;
    std::vector<FxKey> sk, ak, ck, hk, vk, rk; int kill = 0; };
struct FxBind { int frame; std::string fx; float x, y; };
static std::map<std::string, std::vector<FxDef>> fxDefs;
static std::map<std::string, std::vector<FxBind>> fxCharBind, curFx;   // "<cid>[_<job>]:<atk>"; curFx = do personagem carregado, por atk
static std::map<std::string, std::vector<std::pair<int, std::string>>> allSnd, curSnd;   // sons por frame dos golpes (sound/charsfx.txt)
// transformacao: efeitos/sons de entrar e sair; especiais de suporte (linhas `support` do char.txt): cura, escudo, bonus
static std::vector<FxBind> fmFx; static std::vector<std::pair<int, std::string>> fmSnd; static float fmT = -1;
static void formSlot(const char* s) { fmFx.clear(); fmSnd.clear(); fmT = 0; if (curFx.count(s)) fmFx = curFx[s]; if (curSnd.count(s)) fmSnd = curSnd[s]; }
struct Support { int frame; char kind; float v, dur; }; static std::map<std::string, std::vector<Support>> gSup;   // slot -> efeitos
static float gShFx = 0; static float gShieldT = 0, gAtkBuffT = 0, gMpBuffT = 0; static float gSubjDef = 1; static float supDef() { return (gShieldT > 0 ? 0.5f : 1) * gSubjDef; }   // [EST] escudo corta metade
static void loadSupport(const std::string& path) { gSup.clear(); FILE* f = fopen(path.c_str(), "r"); if (!f) return; char l[2048]; while (fgets(l, sizeof l, f)) { char sl[64], kd[32], ar[256] = ""; int fr; if (sscanf(l, "support %63s %d %31s %255[^\n]", sl, &fr, kd, ar) < 3) continue;
        std::string a = ar; Support s{fr, 0, 0, 10}; if (const char* c = strchr(ar, ',')) { float d = (float)atof(c + 1); if (d > 0) s.dur = fminf(30, fmaxf(2, d)); }   // duracao real quando o script traz (teto 30 s)
        if (!strcmp(kd, "heal")) { s.kind = 'h'; s.v = a.find("RESURRECTION") != std::string::npos ? 0.3f : 0.1f; }   // [EST] fracao da vida por acerto de cura
        else if (!strcmp(kd, "shield") || a.find("SHIELD") != std::string::npos || a.find("DEFF") != std::string::npos || a.find("BARRIER") != std::string::npos || a.find("PROTECTION") != std::string::npos || a.find("ARMOR") != std::string::npos) s.kind = 's';
        else if (a.find("INVIS") != std::string::npos) s.kind = 'i'; else if (a.find("MP_RECOVERY") != std::string::npos || a.find("UNLIMITED") != std::string::npos) s.kind = 'm'; else if (!strcmp(kd, "buff") && a.find("DECREASE") == std::string::npos && a.find("MP_DOWN") == std::string::npos) s.kind = 'a'; else continue;
        gSup[sl].push_back(s); } fclose(f); }
static void csfx(const char* role, const std::string& fb) { if (snd::say(!strcmp(role, "die") ? "ahh" : "ah")) return; auto it = curSnd.find(role); if (it != curSnd.end() && !it->second.empty()) playSfx(("@cs/" + it->second[0].second).c_str()); else sfx(fb); }   // [drops]
static void atkSfx(const char* role, const std::string& fb) { if (!curSnd.count(role)) sfx(fb); }   // com sons originais, eles saem por frame
static std::map<std::string, std::vector<FxBind>> fxMonBind;    // "<ai_lower>:<atkid_lower>"
static std::vector<std::string> fxGate; static std::string fxHit;
struct FxInst { const FxDef* d; float x, y, dir, t = 0, acc = 0; int emitted = 0; };
struct Particle { const FxDef* d; float x, y, vx, vy, age, life, rot, rotv, dir; bool fol = false; unsigned s = ++gFxSeed; };
static std::vector<FxInst> fxInst; static std::vector<Particle> parts;
static std::string lower(std::string s) { for (auto& c : s) c = (char)tolower((unsigned char)c); return s; }
static void hexRgb(const char* h, float* c) { unsigned v = (unsigned)strtoul(h, nullptr, 16); c[0] = ((v >> 16) & 255) / 255.f; c[1] = ((v >> 8) & 255) / 255.f; c[2] = (v & 255) / 255.f; }
static void parseKeys(const char* p, std::vector<FxKey>& out, bool color) {
    while (*p && *p != ' ' && *p != '\n') { FxKey k{}; k.t = (float)atof(p); while (*p && *p != ':') p++; if (*p) p++;
        if (color) hexRgb(p, k.v); else k.v[0] = (float)atof(p); out.push_back(k); while (*p && *p != ',' && *p != ' ' && *p != '\n') p++; if (*p == ',') p++; } }
static void evalKeys(const std::vector<FxKey>& k, float u, float* o, int n) {
    if (k.size() == 1 || u <= k[0].t) { for (int i = 0; i < n; i++) o[i] = k[0].v[i]; return; }
    for (size_t j = 1; j < k.size(); j++) if (u <= k[j].t) { float f = (u - k[j - 1].t) / fmaxf(1e-4f, k[j].t - k[j - 1].t); for (int i = 0; i < n; i++) o[i] = k[j - 1].v[i] + (k[j].v[i] - k[j - 1].v[i]) * f; return; }
    for (int i = 0; i < n; i++) o[i] = k.back().v[i];
}
static float fxRnd(unsigned s, int ch, size_t key) { unsigned h = s * 2654435761u ^ (unsigned)(ch * 40503 + key * 9176 + 77); h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16; return (h & 0xffff) / 32767.5f - 1; }
static void evalKeysR(const std::vector<FxKey>& k, float u, float* o, int n, unsigned s, int ch) {   // cada mudanca com random tem um valor proprio por particula
    auto at = [&](size_t j, int i) { return k[j].v[i] + (k[j].h[i] ? k[j].h[i] * fxRnd(s, ch + i, j) : 0); };
    size_t j = 0; while (j < k.size() && k[j].t < u) j++;
    if (j == 0 || j == k.size()) { size_t q = j ? j - 1 : 0; if (q && k.size() > 1 && 0) q = 0; for (int i = 0; i < n; i++) o[i] = at(q, i); return; }
    float f = (u - k[j - 1].t) / fmaxf(1e-4f, k[j].t - k[j - 1].t); for (int i = 0; i < n; i++) { float a = at(j - 1, i), b = at(j, i); o[i] = a + (b - a) * f; } }
static void fxStep(Particle& p, float dt, float& dx, float& dy) {   // deslocamento de um passo: velocidade com chaves + gravidade
    const FxDef& d = *p.d; p.age += dt; p.vx += p.dir * d.gx * dt; p.vy += d.gy * dt; float vx = p.vx, vy = p.vy;
    if (d.vk.size() > 1) { float o[2]; evalKeysR(d.vk, p.age / fmaxf(p.life, 1e-4f), o, 2, p.s, 0); vx = p.dir * (o[0] + d.gx * p.age); vy = o[1] + d.gy * p.age; }
    dx = vx * dt; dy = vy * dt; }
static void loadFx(const std::string& dir) {
    FILE* f; static char l[16384]; std::set<std::string> had;
    for (const char* fn : {"/fx.txt", "/dmgfx.txt", "/monfx.txt", /* [golpes] */ "/blows_fx.txt", "/sysfx.txt", "/statfx.txt", "/bufffx.txt", "/neckfx.txt", "/../rank/rankfx.txt"}) { f = fopen((dir + fn).c_str(), "r"); if (!f) continue; for (auto& q : fxDefs) had.insert(q.first);
    while (fgets(l, sizeof l, f)) { if (strncmp(l, "fx ", 3)) continue; char nm[160], tx[160] = ""; if (sscanf(l + 3, "%159s", nm) != 1 || had.count(nm)) continue;
        FxDef d; auto kvs = [&](const char* k, float def) { std::string key = std::string(" ") + k; const char* p = strstr(l, key.c_str()); return p ? (float)atof(p + key.size()) : def; };
        if (const char* p = strstr(l, " tex=")) sscanf(p + 5, "%159s", tx); d.tex = loadTex(dir + "/" + tx); if (!d.tex.id) continue;
        d.add = strstr(l, "blend=add") != nullptr; d.life = kvs("life=", 1); d.count = kvs("count=", 1); d.rate = kvs("rate=", 10); d.dur = kvs("dur=", 0); d.kill = (int)kvs("burst=", 0); d.burst = d.kill > 0;
        if (const char* p = strstr(l, " vkeys=")) { p += 7; float a, b, c, e, g; int n; while (sscanf(p, "%f:%f:%f:%f:%f%n", &a, &b, &c, &e, &g, &n) == 5) { FxKey k{}; k.t = a; k.v[0] = b; k.v[1] = c; k.h[0] = e; k.h[1] = g; d.vk.push_back(k); p += n; if (*p != ',') break; p++; } }
        if (const char* p = strstr(l, " rkeys=")) { p += 7; FxKey k{}; int n; while (sscanf(p, "%f:%f:%f:%f:%f:%f:%f%n", &k.t, k.v, k.v + 1, k.v + 2, k.h, k.h + 1, k.h + 2, &n) == 7) { d.rk.push_back(k); p += n; if (*p != ',') break; p++; } }
        d.vx = kvs("vx=", 0); d.vy = kvs("vy=", 0); d.spread = kvs("spread=", 0); d.spready = kvs("spready=", 0); d.gx = kvs("gx=", 0); d.gy = kvs("gy=", 0);
        d.ex = kvs("ex=", 0); d.ey = kvs("ey=", 0); d.erx = kvs("erx=", 0); d.ery = kvs("ery=", 0);
        d.s0 = kvs("scale0=", 32); d.s1 = kvs("scale1=", d.s0); d.a0 = kvs("alpha0=", 1); d.a1 = kvs("alpha1=", 0); d.rot = kvs("rot=", 0); d.rotr = kvs("rotr=", 0); d.rot1 = kvs("rot1=", 0);
        if (const char* p = strstr(l, " rgb0=")) hexRgb(p + 6, d.c0); if (const char* p = strstr(l, " rgb1=")) hexRgb(p + 6, d.c1);
        if (const char* p = strstr(l, " frames=")) sscanf(p + 8, "%dx%d", &d.cols, &d.rows); d.fps = kvs("fps=", 0);
        if (const char* p = strstr(l, " skeys=")) parseKeys(p + 7, d.sk, false); if (const char* p = strstr(l, " hkeys=")) parseKeys(p + 7, d.hk, false); if (const char* p = strstr(l, " akeys=")) parseKeys(p + 7, d.ak, false); if (const char* p = strstr(l, " ckeys=")) parseKeys(p + 7, d.ck, true);
        fxDefs[nm].push_back(d); }
    fclose(f); }
    if ((f = fopen((dir + "/bindings.txt").c_str(), "r"))) { while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string k, kind; is >> k >> kind; if (k != "bind") continue;
            auto kvs = [&](const char* key, float def) { const char* p = strstr(l, key); return p ? (float)atof(p + strlen(key)) : def; };
            if (kind == "char") { std::string cid, atk, fx; int fr; is >> cid >> atk >> fr >> fx; fxCharBind[cid + ":" + atk].push_back({fr, fx, kvs(" x=", 0), kvs(" y=", 0)}); }
            else if (kind == "mon") { std::string mon, atk, fx; is >> mon >> atk >> fx; char ai[96] = ""; if (const char* p = strstr(l, " ai=")) sscanf(p + 4, "%95s", ai);
                fxMonBind[lower(ai) + ":" + lower(atk)].push_back({(int)kvs(" frame=", 0), fx, kvs(" x=", 0), kvs(" y=", 0)}); }
            else if (kind == "levelup") { std::string fx; is >> fx; fxLevelUp.push_back(fx); }
            else if (kind == "gate") { std::string fx; is >> fx; fxGate.push_back(fx); }
            else if (kind == "hit") is >> fxHit; } fclose(f); }
    fprintf(stderr, "fx: %zu sequencias, %zu binds de personagem, %zu de chefe\n", fxDefs.size(), fxCharBind.size(), fxMonBind.size());
}
static bool (*fxSwap)(const std::string&, float, float) = nullptr;   // [clima] poeira vira bolha dentro da agua
static void spawnFx(const std::string& name, float x, float y, float dir) {
    if (fxSwap && fxSwap(name, x, y)) return;   // [clima]
    if (name.find(' ') != std::string::npos) { std::string q = name; std::replace(q.begin(), q.end(), ' ', '_'); spawnFx(q, x, y, dir); return; }   // tools/fx_names.py troca espaco por _
    auto it = fxDefs.find(name); if (it == fxDefs.end()) return; if (fxInst.size() > 120) return;
    for (auto& d : it->second) fxInst.push_back({&d, x, y, dir});
}
// [ritmo] particulas presas a tela (nota e combo): mesma maquina, listas proprias
static std::vector<FxInst> hudInst; static std::vector<Particle> hudParts;
template <class T> static void hudFx(T fn) { std::swap(fxInst, hudInst); std::swap(parts, hudParts); fn(); std::swap(fxInst, hudInst); std::swap(parts, hudParts); }
static float frand() { return rand() / (float)RAND_MAX; }
// visual dos buffs ativos (fx/buffp.txt, tools/bufffx_export.py): emissor continuo enquanto o buff durar; as particulas acompanham o heroi
struct BuffPart { std::string fx; char at; float x, y; bool one; }; static std::map<std::pair<int, int>, std::vector<BuffPart>> buffParts; static std::map<std::string, float> buffAcc;
static void loadBuffParts(const std::string& root) {
    FILE* f = fopen((root + "/fx/buffp.txt").c_str(), "r"); if (!f) return; char l[400], e[96], n[128], t[48]; int id, lv; float x, y; buffParts.clear();
    while (fgets(l, sizeof l, f)) if (sscanf(l, "buffp %d %d %95s %127s %47s %f %f", &id, &lv, e, n, t, &x, &y) == 7) { auto& v = buffParts[{id, lv}]; bool z = strstr(e, "ZERO2_INCREASE"); static std::map<std::pair<int, int>, std::string> ze; if (z && ze.emplace(std::make_pair(id, lv), e).first->second != e) continue; bool dup = false; for (auto& q : v) dup |= q.fx == n && q.x == x && q.y == y; if (!dup) v.push_back({n, strstr(t, "FOOT") || strstr(t, "BOTTOM") || strstr(t, "GROUND") ? 'f' : strstr(t, "HEAD") || strstr(t, "TOP") ? 'h' : 'c', x, y, z}); }   // Zero: no original so a postura atual brilha
    fclose(f); fprintf(stderr, "buffs com visual: %zu\n", buffParts.size());
}
static void buffFx(float dt, float hx, float hy, float dir, float h) {
    static float lx = 0, ly = 0; float dx = hx - lx, dy = hy - ly; lx = hx; ly = hy; if (dt <= 0) return;
    bool jump = fabsf(dx) > 200 || fabsf(dy) > 200;   // trocou de sala
    for (auto& p : parts) if (p.fol) { if (jump) p.age = p.life; else { p.x += dx; p.y += dy; } }
    bool oneOn = false; std::set<int> seen; for (auto& a : skillfx::act) { if (!seen.insert(a.f->id).second) continue; auto it = buffParts.find({a.f->id, a.f->lv}); if (it == buffParts.end() || it->second.empty()) continue; if (it->second[0].one) { if (oneOn) continue; oneOn = true; }
        for (auto& b : it->second) { auto d0 = fxDefs.find(b.fx); if (d0 == fxDefs.end()) continue; int k = 0;
            for (auto& d : d0->second) { float rate = fminf(fminf(d.rate, d.count / fmaxf(d.life, 0.05f)), 30.f); float& acc = buffAcc[b.fx + (char)('0' + k++ % 10)]; acc += dt * rate; if (acc > 2) acc = 1;
                for (; acc >= 1 && parts.size() < 500; acc -= 1) { float bx = hx + dir * b.x, by = hy + b.y + (b.at == 'f' ? 0 : b.at == 'h' ? h : h * 0.5f);
                    Particle p{&d, bx + dir * (d.ex + (frand() * 2 - 1) * d.erx), by + d.ey + (frand() * 2 - 1) * d.ery, dir * (d.vx + (frand() * 2 - 1) * d.spread), d.vy + (frand() * 2 - 1) * d.spready, 0, d.life, d.rot + (frand() * 2 - 1) * d.rotr, d.rot1, dir}; p.fol = true; parts.push_back(p); } } } }
}
static void updateFx(float dt) {
    for (auto& I : fxInst) { const FxDef& d = *I.d; I.t += dt; int want;
        // killnum = total emitido; killtime = duracao do emissor; numparticles = maximo vivo ao mesmo tempo
        if (!d.burst && d.dur <= 0) want = (int)d.count;
        else { want = d.dur > 0 && I.t > d.dur + dt ? I.emitted : 1 + (int)(I.t * d.rate); if (d.burst) want = std::min(want, d.kill); want = std::min(want, (int)d.count * (1 + (int)(I.t / fmaxf(d.life, 0.01f)))); }
        for (; I.emitted < want && parts.size() < 700; I.emitted++) {
            Particle p{&d, I.x + I.dir * (d.ex + (frand() * 2 - 1) * d.erx), I.y + d.ey + (frand() * 2 - 1) * d.ery,
                       I.dir * (d.vx + (frand() * 2 - 1) * d.spread), d.vy + (frand() * 2 - 1) * d.spready, 0, d.life, d.rot + (frand() * 2 - 1) * d.rotr, d.rot1, I.dir};
            parts.push_back(p); } }
    fxInst.erase(std::remove_if(fxInst.begin(), fxInst.end(), [](const FxInst& I) { const FxDef& d = *I.d; if (d.burst && I.emitted >= d.kill) return true; if (d.dur > 0) return I.t > d.dur; return d.burst ? I.t > 10 : I.t > 0.05f; }), fxInst.end());
    for (auto& p : parts) { float dx, dy; fxStep(p, dt, dx, dy); p.x += dx; p.y += dy; }
    parts.erase(std::remove_if(parts.begin(), parts.end(), [](const Particle& p) { return p.age >= p.life; }), parts.end());
}
static void drawFx(float camX, float camY) {
    bool addMode = false; glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& p : parts) { const FxDef& d = *p.d; float u = p.age / fmaxf(p.life, 1e-4f);
        float sz, a, c[3]; if (!d.sk.empty()) evalKeys(d.sk, u, &sz, 1); else sz = d.s0 + (d.s1 - d.s0) * u;
        if (!d.ak.empty()) evalKeys(d.ak, u, &a, 1); else a = d.a0 + (d.a1 - d.a0) * u;
        if (!d.ck.empty()) evalKeys(d.ck, u, c, 3); else for (int i = 0; i < 3; i++) c[i] = d.c0[i] + (d.c1[i] - d.c0[i]) * u;
        float sv = sz; if (!d.hk.empty()) evalKeys(d.hk, u, &sv, 1);
        if (sz <= 0.5f || sv <= 0.5f || a <= 0.01f) continue;
        if (d.add != addMode) { addMode = d.add; glBlendFunc(GL_SRC_ALPHA, addMode ? GL_ONE : GL_ONE_MINUS_SRC_ALPHA); }
        int nfr = d.cols * d.rows, fr = nfr > 1 ? (d.fps > 0 ? int(p.age * d.fps) % nfr : int(u * nfr) % nfr) : 0;
        float uw = 1.f / d.cols, vh = 1.f / d.rows, u0 = (fr % d.cols) * uw, v0 = (fr / d.cols) * vh;
        // giro em 3 eixos como no original (Z, depois X, depois Y) visto de frente; virado para a esquerda, a imagem inteira e espelhada
        const float DEG = 3.14159265f / 180.f; float ro[3] = {0, 0, p.rot}; if (!d.rk.empty()) evalKeysR(d.rk, u, ro, 3, p.s, 8);
        float co = cosf(ro[2] * DEG), si = sinf(ro[2] * DEG), ca = cosf(ro[0] * DEG), sa = sinf(ro[0] * DEG), cb = cosf(ro[1] * DEG), sb = sinf(ro[1] * DEG);
        float ux = p.dir * (co * cb + si * sa * sb) * sz, uy = si * ca * sz, vx = p.dir * (co * sa * sb - si * cb) * sv, vy = co * ca * sv;
        float cx = p.x - camX, cy = p.y - camY;
        float m[16] = { 2 * ux / W, 2 * uy / H, 0, 0,  2 * vx / W, 2 * vy / H, 0, 0,  0, 0, 1, 0,  2 * (cx - (ux + vx) / 2) / W - 1, 2 * (cy - (uy + vy) / 2) / H - 1, 0.99f, 1 };
        glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, u0, v0, uw, vh); glUniform4f(fTint, c[0], c[1], c[2], fminf(1, a));
        bindTex(d.tex.id); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

// ---------------------------------------------------------------- texto em runtime (fonte do jogo: Fonts/NotoSans@us.ttf via stb_truetype)
static stbtt_bakedchar fontCh[224]; static GLuint fontTex = 0; static const float FONT_PX = 28;
namespace hudfont { static void init(const std::string&); }
static void loadFont(const std::string& path) {
    hudfont::init(path); auto d = readFile(path); if (d.empty()) { fprintf(stderr, "sem fonte %s\n", path.c_str()); return; }
    std::vector<unsigned char> a(512 * 512); stbtt_BakeFontBitmap(d.data(), 0, FONT_PX, a.data(), 512, 512, 32, 224, fontCh);
    std::vector<uint8_t> rgba(512 * 512 * 4); for (int i = 0; i < 512 * 512; i++) { rgba[i * 4] = rgba[i * 4 + 1] = rgba[i * 4 + 2] = 255; rgba[i * 4 + 3] = a[i]; }
    glGenTextures(1, &fontTex); glBindTexture(GL_TEXTURE_2D, fontTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 512, 512, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
}
static unsigned nextCh(const std::string& s, size_t& i) {   // UTF-8 (2 bytes) ou Latin-1 cru
    unsigned char c = s[i++]; if ((c == 0xC2 || c == 0xC3) && i < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) return ((c & 3) << 6) | ((unsigned char)s[i++] & 63);
    if (c >= 0xE2 && c <= 0xEF && i + 1 < s.size() && ((unsigned char)s[i] & 0xC0) == 0x80) { unsigned u = ((c & 15) << 12) | (((unsigned char)s[i] & 63) << 6) | ((unsigned char)s[i + 1] & 63); i += 2; return u == 0x2019 || u == 0x2018 ? '\'' : u == 0x201C || u == 0x201D ? '"' : u == 0x2013 || u == 0x2014 ? '-' : u == 0x2026 ? '.' : '?'; }
    return c; }
static void popCh(std::string& s) { while (s.size() > 1 && ((unsigned char)s.back() & 0xC0) == 0x80) s.pop_back(); if (!s.empty()) s.pop_back(); }
#include "hudfont.h"
static float textWidth(const std::string& s, float px) { if (auto* hf = hudfont::get(px)) return hudfont::width(*hf, s); float w = 0; for (size_t i = 0; i < s.size();) { unsigned c = nextCh(s, i); if (c >= 32) w += fontCh[c - 32].xadvance; } return w * px / FONT_PX; }
// (x, y) = canto esquerdo da linha de base em pixels de tela (y para cima)
static void drawText(const std::string& s, float x, float y, float px, float r = 1, float g = 1, float b = 1, float a = 1) {
    if (auto* hf = hudfont::get(px)) { hudfont::draw(*hf, s, x, y, r, g, b, a); return; }
    if (!fontTex) return; float k = px / FONT_PX;
    for (size_t i = 0; i < s.size();) { unsigned c = nextCh(s, i); if (c < 32) continue; const stbtt_bakedchar& q = fontCh[c - 32];
        float w = (q.x1 - q.x0) * k, h = (q.y1 - q.y0) * k;
        if (w > 0) { float m[16] = { 2 * w / W, 0, 0, 0, 0, 2 * h / H, 0, 0, 0, 0, 1, 0, 2 * (x + q.xoff * k) / W - 1, 2 * (y - (q.yoff * k + h)) / H - 1, 0.99f, 1 };
            glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, q.x0 / 512.f, q.y0 / 512.f, (q.x1 - q.x0) / 512.f, (q.y1 - q.y0) / 512.f); glUniform4f(fTint, r, g, b, a);
            glBindTexture(GL_TEXTURE_2D, fontTex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
        x += q.xadvance * k; }
}
static std::map<std::string, std::string> uiStr;   // campos D de texto
// ---------------------------------------------------------------- skills e missoes offline (converted/skills, converted/missions)
static int spSkill[4] = {0, 0, 0, 0}; static int fxHits = 0; static bool fxCrit = false; static float fxHp = 1;   // skill do slot; golpes do quadro; multiplicador de HP max aplicado
static float spc(int i) { if (skillfx::isActive(spSkill[i])) for (auto& a : skillfx::act) if (a.f->id == spSkill[i] && a.f->toggle()) return 0; if (skillfx::noSpecial()) return 99; return spCost[i] * skillfx::costMul(spSkill[i], i == 3); }   // aura ligada: desligar e de graca
static float spcd(int i) { return skillfx::cooldown(spCool[i], spSkill[i], spCost[i] < 0.85f, i == 3); }
struct SkillDef { bool base; int id, ch, job; std::string name, slot; int lv, sp; std::vector<int> pre; Tex icon; float u, v, w, h; };
static std::set<int> baseSk; /* skills que o personagem ja tem de inicio */ static std::vector<SkillDef> skillDb; static std::set<int> learned; static int skPage = 0, spSpent = 0;
static int gpCoins = 0;
struct MissionDef { int id, ch, lv; std::string name, kind, tname; int target, mode, need, rexp, rgp, promo, job, newchar, next; bool chained; std::vector<std::pair<int, int>> items; std::vector<int> excl; };
static std::map<int, int> misIdx; static std::map<std::string, int> monIds, dungIds; static std::map<int, std::string> dungName; static std::map<int, int> charStart; static std::map<int, std::pair<int, int>> jobStart; static int misVer = 0; static void missionLine(const char* l);
static std::map<int, int> dungLv; static std::map<int, std::vector<int>> monDung;   // nivel da dungeon; monstro -> dungeons onde aparece
static std::vector<MissionDef> missionDb; static std::map<int, int> misState, misProg; static int misPage = 0;   // estado: 1 aceita, 3 entregue
static std::string pretty(std::string s) { for (auto& c : s) if (c == '_') c = ' '; size_t p; while ((p = s.find("(Level ")) != std::string::npos) s.replace(p, 7, "(Nv. "); return s; }
static std::vector<std::pair<int, std::string>> heroDung;   // dungeons fora do mapa (nivel, id)
static void missionLine(const char* l) {
    int a = 0, b = 0, c = 0; if (sscanf(l, "unlock job %d %d lv=%d", &a, &b, &c) == 3) { const char* p = strstr(l, "start="); jobStart[a * 8 + b] = {c, p ? atoi(p + 6) : 0}; return; }
    if (sscanf(l, "unlock char %d", &a) == 1) { const char* p = strstr(l, "start="); charStart[a] = p && p[6] != '-' ? atoi(p + 6) : 0; return; }
    if (strncmp(l, "mission ", 8)) return; MissionDef m{}; char nm[256] = "", gl[64] = "", tn[128] = "";
    m.id = atoi(l + 8); auto num = [&](const char* k, int def) { const char* p = strstr(l, k); return p && (isdigit((unsigned char)p[strlen(k)]) || p[strlen(k)] == '-') && p[strlen(k)] && !(p[strlen(k)] == '-' && !isdigit((unsigned char)p[strlen(k) + 1])) ? atoi(p + strlen(k)) : def; };
    if (const char* p = strstr(l, " name=")) sscanf(p + 6, "%255s", nm); if (const char* p = strstr(l, " goal=")) sscanf(p + 6, "%63s", gl); if (const char* p = strstr(l, " tname=")) sscanf(p + 7, "%127s", tn);
    char k1[16] = ""; int tg = 0, n = 1; sscanf(gl, "%15[^:]:%d:%d", k1, &tg, &n); { std::string q = nm; for (const char* t : {"[GP]_", "_[GP]", "[GP]"}) { size_t k = q.find(t); if (k != std::string::npos) q.erase(k, strlen(t)); } snprintf(nm, sizeof nm, "%s", q.c_str()); } m.kind = k1; if (m.kind == "level") tg = std::max(tg, 10);   /* [EST] era +-2 niveis: jogando sozinho nao ha fase para todo nivel */
    m.target = tg; m.need = std::max(1, n); m.name = pretty(nm); m.tname = pretty(tn);
    m.ch = num(" char=", -1); m.lv = num(" lv=", 1); m.mode = num(" mode=", -1); m.promo = num(" promo=", -1); m.job = num(" job=", -1); m.newchar = num(" newchar=", -1); m.rexp = num(" reward_exp=", 0); m.rgp = num(" reward_gp=", 0); m.next = num(" next=", 0); m.chained = num(" chained=", 0) == 1;
    if (const char* p = strstr(l, " items=")) { p += 7; int id, q; while (sscanf(p, "%d:%d", &id, &q) == 2) { m.items.push_back({id, q}); while (*p && *p != ',' && *p != ' ') p++; if (*p != ',') break; p++; } }
    if (const char* p = strstr(l, " excl=")) { p += 6; while (isdigit((unsigned char)*p)) { m.excl.push_back(atoi(p)); while (isdigit((unsigned char)*p)) p++; if (*p != ',') break; p++; } }
    misIdx[m.id] = (int)missionDb.size(); missionDb.push_back(m); }
static const MissionDef* misById(int id) { auto i = misIdx.find(id); return i == misIdx.end() ? nullptr : &missionDb[i->second]; }
static std::string misGoal(const MissionDef& m) { std::string where = m.mode >= 0 && m.kind != "clear" && m.kind != "play" && dungName.count(m.mode) ? " em " + dungName[m.mode] : "";
    return m.kind == "kill" ? "Derrotar " + m.tname + where : m.kind == "level" ? "Derrotar monstros (nível +-" + std::to_string(m.target) + ")" + where : (m.kind == "clear" ? "Vencer " : "Jogar ") + m.tname; }
static void loadSkills(const std::string& root) {
    if (FILE* f = fopen((root + "/skills/skills.txt").c_str(), "r")) { char l[2048];
        while (fgets(l, sizeof l, f)) { if (strncmp(l, "skill ", 6)) continue; SkillDef d{}; char nm[256] = "", sl[32] = "", tx[96] = "", pr[256] = "-";
            d.id = atoi(l + 6); auto kvs = [&](const char* k, float def) { const char* p = strstr(l, k); return p ? (float)atof(p + strlen(k)) : def; };
            d.ch = (int)kvs(" char=", 0); d.job = (int)kvs(" job=", 0); d.lv = (int)kvs(" lv=", 1); d.sp = (int)kvs(" sp=", 1); d.base = kvs(" base=", 0) > 0; if (d.base) baseSk.insert(d.id);
            if (const char* p = strstr(l, " name=")) sscanf(p + 6, "%255s", nm); if (const char* p = strstr(l, " slot=")) sscanf(p + 6, "%31s", sl);
            if (const char* p = strstr(l, " pre=")) sscanf(p + 5, "%255s", pr); if (const char* p = strstr(l, " icon=")) sscanf(p + 6, "%95s", tx);
            d.name = pretty(nm); d.slot = sl; if (*pr != '-') for (char* q = pr; *q;) { d.pre.push_back(atoi(q)); while (*q && *q != ',') q++; if (*q) q++; }
            d.u = kvs(" u=", 0); d.v = kvs(" v=", 0); d.w = kvs(" w=", 48); d.h = kvs(" h=", 48); if (*tx && strcmp(tx, "-")) d.icon = loadTex(root + "/skills/" + tx);
            skillDb.push_back(d); } fclose(f); }
    if (FILE* f = fopen((root + "/missions/missions.txt").c_str(), "r")) { char l[2048];
        while (fgets(l, sizeof l, f)) missionLine(l); fclose(f); }
    if (FILE* f = fopen((root + "/stages/_mon/monids.txt").c_str(), "r")) { char a[128]; int v; while (fscanf(f, "%127s %d", a, &v) == 2) monIds[a] = v; fclose(f); }
    { std::ifstream f(root + "/stages/_mon/mondung.txt"); std::string l; while (std::getline(f, l)) { std::istringstream q(l); int m, d; if (q >> m) while (q >> d) monDung[m].push_back(d); } }
    if (FILE* f = fopen((root + "/stages/dungnames.txt").c_str(), "r")) { char l[512], sl[128], ct[64], nm[256]; int id, lv; while (fgets(l, sizeof l, f)) if (sscanf(l, "%d %127s %63s %d %255s", &id, sl, ct, &lv, nm) == 5) { dungIds[sl] = id; dungName[id] = pretty(nm); dungLv[id] = lv; if (!strcmp(ct, "Hero") || !strcmp(ct, "Event")) heroDung.push_back({lv, sl}); } fclose(f); std::sort(heroDung.begin(), heroDung.end()); }
    fprintf(stderr, "skills: %zu, missões: %zu\n", skillDb.size(), missionDb.size());
}
static bool gReloadChar = false; static int activePet = 0; static std::map<int, int> petByItem;   // item -> pet id
static int spFree() { return std::max(0, (plLevel - 1) - spSpent); }   // [EST] 1 SP por nivel
static std::vector<const SkillDef*> charSkills() { std::vector<const SkillDef*> v; for (auto& d : skillDb) if (d.ch == uiVar["char"] && d.job <= uiVar["job"]) v.push_back(&d); return v; }
static int forHero(int id, int c); static void giveItem(int id, int n); static const char* jobName(int c, int j); static const char* CHAR_NAME[20] = {"Elesis", "Lire", "Arme", "Lass", "Ryan", "Ronan", "Amy", "Jin", "Sieghart", "Mari", "Dio", "Zero", "Rey", "Lupus", "Lin", "Azin", "Holy", "Edel", "Veigas", "Uno"};
#include "scrolls.h"   // [pergaminhos]
static void scrollHint(int from, int to) { scr::hint(from, to); }
static bool misAvail(const MissionDef& m) {   // regras de InitMission.lua: personagem, classe, encadeamento, exclusoes
    auto st = misState.find(m.id); int v = st == misState.end() ? 0 : st->second; if (v == 3) return false; if (v == 1) return m.ch < 0 || m.ch == uiVar["char"]; if (m.chained || scr::misGate.count(m.id)) return false;   /* as de pergaminho comecam pelo item */
    int c = uiVar["char"], j = jobsOf(c); if (m.ch >= 0 && m.ch != c) return false; if (m.promo >= 0 && m.promo != j) return false; if (m.job >= 0 && j >= m.job) return false; if (m.newchar >= 0 && owned(m.newchar)) return false;
    for (int e : m.excl) { auto x = misState.find(e); if (x != misState.end() && x->second == 3) return false; } return true; }
static bool dungOpenId(int id); static size_t clrCount();
static bool misDung(int id);
static bool misReach(const MissionDef& m) {   // so aparece no nivel e com o mapa ja liberado
    if (m.lv > plLevel) return false; if (m.mode >= 0) return misDung(m.mode) && !((m.kind == "clear" || m.kind == "play") && !misDung(m.target));
    if (m.kind == "clear" || m.kind == "play") return misDung(m.target);
    if (m.kind == "kill") { auto i = monDung.find(m.target); if (i == monDung.end()) return false; for (int d : i->second) if (misDung(d)) return true; return false; }
    return true; }
static bool misUnlock(const MissionDef& m) { const MissionDef* q = &m; for (int k = 0; q && k < 12; k++) { if (q->job >= 0 || q->newchar >= 0) return !(q->newchar >= 0 && owned(q->newchar)); q = q->next ? misById(q->next) : nullptr; } return false; }
static void misSort(std::vector<const MissionDef*>& v) {   // pedido do usuario: pendentes (para aceitar) em cima de tudo; depois sem nivel; depois do nivel mais alto para o mais baixo. As que ainda pedem nivel ficam no fim
    auto key = [](const MissionDef* m) { auto s = misState.find(m->id); bool on = s != misState.end() && s->second; int g = on ? 1 : m->lv <= plLevel ? 0 : 2; return std::make_pair(g, g == 2 ? m->lv : m->lv <= 0 ? -100000 : -m->lv); };
    std::stable_sort(v.begin(), v.end(), [&](const MissionDef* a, const MissionDef* b) { return key(a) < key(b); }); }
static const std::vector<const MissionDef*>& charMissions() {   // em andamento, depois as de liberacao, depois as do nivel atual
    static std::vector<const MissionDef*> v; static long key = -1; int tab = uiVar["mis_aba"]; long k = (((long)misVer * 131 + gCharVer) * 257 + (long)clrCount()) * 100000 + uiVar["char"] * 4000 + tab * 1000 + plLevel * 4 + uiVar["job"]; if (k == key) return v; key = k; v.clear();
    std::vector<std::pair<int, const MissionDef*>> r; for (auto& m : missionDb) { if ((tab == 1 && m.ch >= 0) || (tab == 2 && m.ch < 0) || !misAvail(m)) continue; auto st = misState.find(m.id); bool act = st != misState.end() && st->second == 1; if (!misReach(m) && !(act && misProg[m.id] >= m.need)) continue;
        r.push_back({act ? 0 : misUnlock(m) ? (m.lv <= plLevel ? 1 : 100000 + m.lv) : m.lv <= plLevel ? 1000 + (plLevel - m.lv) : 50000 + m.lv, &m}); }
    std::stable_sort(r.begin(), r.end(), [](auto& a, auto& b) { return a.first < b.first; }); { size_t of = 0, mx = 3 + 2 * clrCount(); for (auto& e : r) { bool livre = e.first >= 1000 && e.first < 50000; if (livre && of++ >= mx) continue; v.push_back(e.second); } misSort(v); }   /* oferta gradual [EST] */ if (getenv("GCTEST_SCREEN")) { fprintf(stderr, "desafios na lista: %zu\n", v.size()); for (auto* m : v) fprintf(stderr, "desafio %d ativo=%d lv=%d %s alvo=%d modo=%d %s | %s\n", m->id, misState.count(m->id) ? misState[m->id] : 0, m->lv, m->kind.c_str(), m->target, m->mode, m->name.c_str(), misGoal(*m).c_str()); } return v; }
static void acceptMission(int id) { if (misState[id]) return; misState[id] = 1; misProg[id] = 0; misVer++; }
static void unlockJob(int c, int job) { if (!owned(c)) return; charProg[c].jobs = std::max(charProg[c].jobs, job); if (uiVar["char"] == c) uiVar["job"] = job; gCharVer++; gReloadChar = true; toast(std::string(jobName(c, job)) + ": nova classe liberada!"); }
static void completeMission(const MissionDef& m) { misState[m.id] = 3; misVer++; gpCoins += m.rgp; { std::set<int> had; for (auto& it : m.items) { int q = forHero(it.first, uiVar["char"]); if (q && (q == it.first || had.insert(q).second)) giveItem(q, it.second); } }
    if (m.job >= 0) unlockJob(m.ch >= 0 ? m.ch : uiVar["char"], m.job); if (m.newchar >= 0) { grantChar(m.newchar); toast(std::string(CHAR_NAME[m.newchar]) + " entrou para o grupo!"); }
    if (m.next && misById(m.next)) acceptMission(m.next); gainExp((float)m.rexp); }
static int skillState(const SkillDef& d) { if (d.base || learned.count(d.id)) return 2; if (scr::gate.count(d.id)) return 0; if (d.lv > plLevel || spFree() < d.sp) return 0; for (int p : d.pre) if (!learned.count(p) && !baseSk.count(p)) return 0; return 1; }
#include "dungmis.h"   // [telas]
static void missionEvent(const std::string& kind, const std::string& target, const std::string& stage, int lv = 1) {   // kill <tipo do monstro> / clear, play <estagio>
    int dm = dmis::dung(stage); if (kind == "clear") dmis::ended = true;   // [telas] mesma regra da sala
    int mon = -1; if (kind == "kill") { auto i = monIds.find(target); if (i != monIds.end()) mon = i->second; }
    for (auto& st : misState) { if (st.second != 1) continue; const MissionDef* m = misById(st.first); if (!m || (m->mode >= 0 && m->mode != dm) || (m->ch >= 0 && m->ch != uiVar["char"])) continue;
        bool hit = kind == "kill" ? (m->kind == "kill" && m->target == mon) || (m->kind == "level" && abs(lv - plLevel) <= m->target) : (m->kind == "play" || (kind == "clear" && m->kind == "clear")) && m->target == dm;
        if (hit && misProg[m->id] < m->need && ++misProg[m->id] == m->need) { dmis::fresh.insert(m->id); /* [telas] */ toast("Missão pronta: " + m->name); sfx("ui_ok"); } } }

// ---------------------------------------------------------------- itens offline (converted/items; formato em docs/ui.md "Itens, inventario e loja")
struct ItemDef { int tag = 0; int id = 0; std::string name, slot; int ch = -1; int attr = 0, nsel = 0; float lv = 1, atk = 0, def = 0, hp = 0, crit = 0, price = 0; Tex icon; float u = 0, v = 0, w = 40, h = 40; };
static std::map<int, ItemDef> itemDb;
static std::vector<int> inventory; static int equipped[N_EQ] = {0}; static int invPage = 0, cashCoins = 0, lastCash = 0;   // cash offline: ganho ao concluir dungeon, compra pets
// pacotes de roupa e baus: abrir entrega as pecas (tools/boxes_export.py); equivalente do mesmo item para outro personagem
struct BoxDef { bool pick = false; std::vector<int> ids; }; static std::map<int, BoxDef> boxDb; static std::map<int, int> sibOf; static std::map<int, std::map<int, std::vector<int>>> sibs;
static void loadBoxes(const std::string& f) { std::ifstream in(f); std::string l; while (std::getline(in, l)) { std::istringstream is(l); std::string k; is >> k; if (k == "sib") { int g, c, i; is >> g >> c >> i; sibOf[i] = g; sibs[g][c].push_back(i); } else if (k == "box" || k == "pick") { int i, q; char c; BoxDef b; b.pick = k == "pick"; is >> i; while (is >> q) { b.ids.push_back(q); is >> c; } if (itemDb.count(i)) { boxDb[i] = b; auto& d = itemDb[i]; d.slot = "caixa"; d.tag = 0; d.atk = d.def = d.hp = d.crit = 0; } } } }
static bool mineItem(int id) { auto i = itemDb.find(id); return i == itemDb.end() || i->second.ch < 0 || i->second.ch == uiVar["char"]; }   // do personagem em uso ou de todos: os outros ficam escondidos na mochila
static int forHero(int id, int c) {   // recompensa sempre do personagem em uso: troca pelo item igual dele; 0 = nao existe para ele
    auto i = itemDb.find(id); if (i == itemDb.end()) return 0; if (i->second.ch < 0 || i->second.ch == c) return id; auto g = sibOf.find(id); if (g == sibOf.end()) return 0; auto& m = sibs[g->second]; auto v = m.find(c); if (v == m.end()) return 0;
    int b = 0; for (int x : v->second) if (itemDb.count(x) && (!b || fabsf(itemDb[x].lv - i->second.lv) < fabsf(itemDb[b].lv - i->second.lv))) b = x; return b; }
static std::string openBox(int id, int c) {   // devolve o texto do que saiu; vazio = nada para este personagem
    auto b = boxDb.find(id); if (b == boxDb.end()) return ""; std::vector<int> out; for (int q : b->second.ids) { auto i = itemDb.find(q); if (i == itemDb.end()) continue; if (b->second.pick && i->second.ch >= 0 && i->second.ch != c) continue; out.push_back(q); if (b->second.pick) break; }
    if (out.empty()) return ""; for (int q : out) inventory.push_back(q); return out.size() == 1 ? "Recebido: 1 item" : "Recebidas " + std::to_string(out.size()) + " peças"; }
static std::string itemDir; static std::vector<int> shopStock; static int shopPage = getenv("GCTEST_SHOPPAGE") ? atoi(getenv("GCTEST_SHOPPAGE")) : 0; static std::string shopTab = getenv("GCTEST_SHOPTAB") ? getenv("GCTEST_SHOPTAB") : "gp"; static bool shopCash = shopTab == "pet"; static int shopChar = -2;
static void stashChar() { if (gActive < 0 || !owned(gActive)) return; CharProg& c = charProg[gActive]; c.lv = plLevel; c.exp = plExp; c.job = uiVar["char"] == gActive ? uiVar["job"] : c.job; c.sp = spSpent; memcpy(c.eq, equipped, sizeof equipped); }
static void setChar(int id) {   // troca o personagem em uso (ou so mostra um bloqueado, sem perder o ativo)
    stashChar(); bool own = owned(id); CharProg c = own ? charProg[id] : CharProg(); uiVar["char"] = id; plLevel = c.lv; plExp = c.exp; uiVar["job"] = c.job; spSpent = c.sp; memcpy(equipped, c.eq, sizeof equipped);
    if (own) gActive = id; else { if (gActive >= 0) gLastOwn = gActive; gActive = -1; } gReloadChar = true; gCharVer++; }
static void grantChar(int id) { if (!owned(id)) { charProg[id] = CharProg(); gCharVer++; } }
static void loadDone(bool legacy) { int c = uiVar["char"]; if (legacy) { CharProg p; p.lv = plLevel; p.exp = plExp; p.job = p.jobs = uiVar["job"]; p.sp = spSpent; memcpy(p.eq, equipped, sizeof equipped); charProg[c] = p; gActive = c; } else { gActive = -1; setChar(owned(c) ? c : charProg.begin()->first); } }
static void expMigrate() { if (gExpVer < 2) { plExp = expc::convert(plLevel, plExp); for (auto& c : charProg) c.second.exp = expc::convert(c.second.lv, c.second.exp); } gExpVer = 2; }   // [telas] antes do loadDone
static void giveItem(int id, int n) { if (itemDb.count(id)) for (int i = 0; i < n; i++) inventory.push_back(id); }
static int curCharId() { return uiVar["char"]; }   // estoque da loja: itens originais da tela + pets (offline)
static void loadItems(const std::string& dir) {
    itemDir = dir; FILE* f = fopen((dir + "/items.txt").c_str(), "r"); if (!f) return; char l[1024];
    while (fgets(l, sizeof l, f)) { if (strncmp(l, "item ", 5)) continue; ItemDef it; char nm[256], tx[128] = "";
        if (sscanf(l + 5, "%d %255s", &it.id, nm) < 2) continue; it.name = nm;
        auto kvs = [&](const char* k, float d) { const char* p = strstr(l, k); return p ? (float)atof(p + strlen(k)) : d; };
        if (const char* p = strstr(l, "slot=")) { char b[32]; sscanf(p + 5, "%31s", b); it.slot = b; }
        if (const char* p = strstr(l, "char=")) it.ch = p[5] == '-' ? -1 : atoi(p + 5);
        it.lv = kvs("lv=", 1); it.atk = kvs("atk=", 0); it.def = kvs("def=", 0); it.hp = kvs("hp=", 0); it.crit = kvs("crit=", 0); it.price = kvs("price=", 0);
        if (const char* p = strstr(l, "icon=")) sscanf(p + 5, "%127s", tx);
        if (const char* p = strstr(l, " tag=")) it.tag = strncmp(p + 5, "set", 3) == 0 ? 1 : strncmp(p + 5, "pet", 3) == 0 ? 2 : 0; it.u = kvs(" u=", 0); it.v = kvs(" v=", 0); it.w = kvs(" w=", 40); it.h = kvs(" h=", 40);
        if (*tx && strcmp(tx, "-")) it.icon = loadTex(dir + "/" + tx);
        itemDb[it.id] = it; }
    fclose(f); fprintf(stderr, "itens: %zu\n", itemDb.size());
}
// roupas Coordi (loja de Cash): converted/coordi (tools/coordi_export.py). Precos em Cash [EST]: ficavam no servidor
struct CoordiSet { int ch, season; std::vector<std::string> parts; }; static std::map<int, CoordiSet> coordiDb; static std::map<int, int> coordiWorn;   // personagem -> conjunto vestido
static std::set<int> cashIds;
static bool isCashItem(const ItemDef& d) { return d.slot == "pet" || d.slot == "coordi" || cashIds.count(d.id); }
// precos lidos das lojas do jogo original (video do usuario): por id; o resto do equipamento GP segue a tabela por nivel
static void applyPrices(const std::string& root) {
    char l[512]; std::set<int> done; int n = 0;
    if (FILE* f = fopen((root + "/items/prices_video.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { int id; float pr; char cu[8]; if (sscanf(l, "%d %f %7s", &id, &pr, cu) != 3) continue; auto it = itemDb.find(id); if (it == itemDb.end() || pr <= 0) continue; bool vp = !strcmp(cu, "vp");
            if (vp && !isCashItem(it->second)) { if (it->second.slot == "consumivel") continue; cashIds.insert(id); } else if (!vp && isCashItem(it->second)) continue;
            it->second.price = pr; done.insert(id); n++; } fclose(f); }
    std::map<std::string, std::map<int, float>> gp;
    if (FILE* f = fopen((root + "/items/price_rules.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { char sl[32]; int lv; float pr; if (sscanf(l, "rule gp %31s %d %f", sl, &lv, &pr) == 3) gp[sl][lv] = pr; } fclose(f); }
    for (auto& kv : itemDb) { ItemDef& d = kv.second; if (done.count(kv.first)) continue;
        if (d.slot == "coordi") { d.price = 15300; continue; }   // conjunto Visual: 90% de elmo/cota/calca 4000 + luva/bota 2500
        if (isCashItem(d)) continue; auto g = gp.find(d.slot); if (g == gp.end() || g->second.empty()) continue; auto q = g->second.upper_bound((int)d.lv); if (q != g->second.begin()) --q; d.price = q->second; }
    fprintf(stderr, "precos do video: %d itens\n", n); }
struct EquipPart { int ch; std::string file; }; static std::map<int, std::vector<EquipPart>> equipParts;   // item -> peca 3D visivel
#include "necklace.h"
static void loadCoordi(const std::string& dir) {
    FILE* f = fopen((dir + "/coordi.txt").c_str(), "r"); if (!f) return; char l[1024]; Tex ic = loadTex(dir + "/icons.tex");
    while (fgets(l, sizeof l, f)) { int id, ch, se, icon = -1; char nm[256], pa[512]; if (sscanf(l, "set %d %d %d name=%255s parts=%511s icon=%d", &id, &ch, &se, nm, pa, &icon) < 5) continue;
        CoordiSet c; c.ch = ch; c.season = se; for (char* q = strtok(pa, ","); q; q = strtok(nullptr, ",")) if (char* k = strchr(q, ':')) c.parts.push_back(dir + "/" + std::to_string(ch) + "/" + (k + 1) + ".prt");
        coordiDb[id] = c; ItemDef d; d.id = id; d.name = nm; d.slot = "coordi"; d.ch = ch; d.lv = 1; d.price = 900;   // [EST]
        if (icon >= 0) { d.icon = ic; d.u = icon % 25 * 40; d.v = icon / 25 * 40; d.w = d.h = 40; } itemDb[id] = d; }
    fclose(f); fprintf(stderr, "coordi: %zu\n", coordiDb.size());
}
static void loadEquip(const std::string& root) {   // pecas dos equipamentos, correcoes de slot e itens de Cash reais
    char l[1024], b[256];
    if (FILE* f = fopen((root + "/equip/fixes.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { int id; if (sscanf(l, "fix %d %255s", &id, b) < 2 || !itemDb.count(id)) continue;
        if (!strncmp(b, "slot=", 5)) itemDb[id].slot = b + 5; else if (!strncmp(b, "char=", 5)) itemDb[id].ch = atoi(b + 5); } fclose(f); }
    if (FILE* f = fopen((root + "/equip/equip.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { int id, sl; char ch[16]; if (sscanf(l, "equip %d %15s %d %255s", &id, ch, &sl, b) == 4) equipParts[id].push_back({ch[0] == '-' ? -1 : atoi(ch), root + "/equip/" + b}); } fclose(f); }
    for (const char* cf : {"cash_items", "cash_extra", "necklace"}) { FILE* f = fopen((root + "/coordi/" + cf + ".txt").c_str(), "r"); if (!f) continue; Tex ic = loadTex(root + "/coordi/" + (cf[0] == 'n' ? "necklace" : cf[5] == 'i' ? "cash_icons" : "cash_extra") + ".tex");
    while (fgets(l, sizeof l, f)) { ItemDef d; if (sscanf(l, "cash %d %255s", &d.id, b) < 2) continue; d.name = b;
        auto kvs = [&](const char* k, float v) { const char* p = strstr(l, k); return p ? (float)atof(p + strlen(k)) : v; };
        if (const char* p = strstr(l, " slot=")) { sscanf(p + 6, "%31s", b); d.slot = b; } if (const char* p = strstr(l, " char=")) d.ch = p[6] == '-' ? -1 : atoi(p + 6);
        d.lv = 1; d.atk = kvs(" atk=", 0); d.def = kvs(" def=", 0); d.hp = kvs(" hp=", 0); d.crit = kvs(" crit=", 0); d.icon = ic; d.u = kvs(" u=", 0); d.v = kvs(" v=", 0); d.w = kvs(" w=", 40); d.h = kvs(" h=", 40);
        d.price = d.slot == "consumivel" ? 100 : d.slot == "acessorio" ? 300 : 400;   // [EST] preco vinha do servidor
        if (float q = kvs(" vp=", 0)) d.price = q; d.attr = (int)kvs(" attr=", 0); d.nsel = (int)kvs(" nsel=", 0);
        if (const char* p = strstr(l, " part=")) if (p[6] != '-') if (const char* q = strchr(p + 6, ':')) { sscanf(q + 1, "%255s", b); equipParts[d.id].push_back({d.ch, root + "/coordi/" + b}); }
        if (const char* p = strstr(l, " neck=")) { sscanf(p + 6, "%31s", b); int pl = (int)kvs(" plus=", 0); neck::items[d.id] = {b, pl}; if (pl) d.name += "_+" + std::to_string(pl); }
        itemDb[d.id] = d; cashIds.insert(d.id); }
    fclose(f); } if (missionDb.empty()) fprintf(stderr, "pergaminhos: missoes ainda nao carregadas\n"); scr::load(root + "/scrolls/scrolls.txt"); fprintf(stderr, "pergaminhos: %zu\n", scr::all.size()); if (!scr::all.empty()) { Tex ic = loadTex(root + "/scrolls/icons.tex"); for (auto& q : scr::all) { const scr::Scroll& s = q.second; ItemDef d; d.id = q.first; d.name = s.name; d.slot = "pergaminho"; d.ch = s.ch; d.lv = (float)s.lv; d.price = s.price; d.icon = ic; d.u = s.u; d.v = s.v; d.w = d.h = 40; itemDb[d.id] = d; if (s.vp) cashIds.insert(d.id); } }   // [pergaminhos]
    fprintf(stderr, "equip: %zu com peca, cash: %zu\n", equipParts.size(), cashIds.size());
}
struct Potion { float hp = 0, mp = 0, cool = 5; bool pct = false; };
static std::map<int, Potion> potionDb; static std::vector<int> potionOrder; static int gPotSel = 0; static float gPotCd = 0, gPotCool = 5;
static void loadPotions(const std::string& dir) {   // valores reais do ShortCutItem.stg
    FILE* f = fopen((dir + "/potions.txt").c_str(), "r"); if (!f) return; char l[512], nm[128]; Tex ic = loadTex(dir + "/potions.tex");
    while (fgets(l, sizeof l, f)) { int id, pct, u; Potion q; float pr; if (sscanf(l, "potion %d %127s hp=%f mp=%f cool=%f pct=%d price=%f u=%d", &id, nm, &q.hp, &q.mp, &q.cool, &pct, &pr, &u) != 8) continue; q.pct = pct; potionDb[id] = q; potionOrder.push_back(id);
        ItemDef d; d.id = id; d.name = nm; d.slot = "consumivel"; d.ch = -1; d.lv = 0; d.price = pr; d.icon = ic; d.u = u; d.v = 0; d.w = d.h = 40; itemDb[id] = d; }
    fclose(f);
}
#include "epicshop.h"   // [telas]
static int itemCount(int id) { return (int)std::count(inventory.begin(), inventory.end(), id); }
static std::vector<int> quickSlots() { std::vector<int> q; for (int id : potionOrder) if (itemCount(id) && q.size() < 5) q.push_back(id); return q; }   // 5 atalhos do HUD original
static const char* PIECE[7] = {"elmo", "armadura", "calca", "luva", "bota", "manto", "arma"};
static void applyItemBase() {   // o depot so traz as propriedades; o valor basico da peca segue a tabela do jogo (stats.h)
    hstat::loadRates(itemDir + "/ability.txt"); for (auto& kv : itemDb) { ItemDef& d = kv.second; if (cashIds.count(d.id)) continue; bool g = false; for (auto q : PIECE) g |= d.slot == q; if (!g) continue;
        if (d.lv <= 1 && d.atk > 30) d.lv = fminf(85, roundf(d.atk / 5.3f));   // [EST] item de evento sem nivel no depot: nivel pelas propriedades
        std::string sl = d.tag == 1 && d.slot == "armadura" ? "conjunto" : d.slot; d.atk += hstat::piece(sl, d.ch, d.lv, 0); d.def += hstat::piece(sl, d.ch, d.lv, 1); d.hp += hstat::piece(sl, d.ch, d.lv, 2); } }
#include "itens3.h"   // [itens]
static const gcsys::Stats& sysBonus(bool now = false) {   // cartas, sets, runas, titulos, chase e colecao de herois
    static gcsys::Stats sb; static Uint32 t0 = 0; static int c0 = -1; Uint32 t = SDL_GetTicks(); int c = uiVar["char"]; if (!now && c == c0 && t - t0 < 400) return sb; t0 = t; c0 = c;
    std::vector<int> eqv(equipped, equipped + N_EQ); sb = gSys.bonus(eqv, c); auto lvOf = [](int k) { return !owned(k) ? 0 : k == gActive ? plLevel : charProg[k].lv; };
    auto hb = herocoll::total([](int k) { return owned(k) ? jobsOf(k) : -1; }, lvOf); sb.atk += hb["atk"]; sb.def += hb["def"]; sb.hp += hb["hp"]; sb.spAtk += hb["satk"]; sb.spDef += hb["sdef"]; sb.crit += hb["crit"]; sb.critDmg += hb["critdmg"]; sb.expBonus += hb["exp"]; for (int e : eqv) if (e) { auto z = craft::bonusFor(e); sb.atk += z.atk; sb.def += z.def; sb.hp += z.hp; } return sb; }   // [forja]
static float equipStat(float ItemDef::* m) {   // atributo total do heroi: nivel + roupa + bonus de conta
    int k = m == &ItemDef::atk ? 0 : m == &ItemDef::def ? 1 : m == &ItemDef::hp ? 2 : -1, c = uiVar["char"]; float s = k < 0 ? 0 : hstat::base(k, (float)plLevel); const gcsys::Stats& b = sysBonus();
    for (int i = 0; i < N_EQ; i++) { int e = equipped[i]; float v = e && itemDb.count(e) ? itemDb[e].*m : 0; if (i < 7 && k >= 0) v = fmaxf(v, 0.75f * hstat::piece(PIECE[i], c, (float)plLevel, k)); s += v; }   // [EST] roupa comum do nivel: no original vinha nas caixas de nivel do servidor
    if (k == 0) s = (s + b.atk) * (1 + b.atkPct); else if (k == 1) s = (s + b.def) * (1 + b.defPct); else if (k == 2) s = (s + b.hp) * (1 + b.hpPct); if (k >= 0) s *= itn::statMul(); /* [itens] Clube GC */ return s; }
static std::map<int, ItemDef> gPetIc;   // [forja] icones dos itens de mascote
// drops: gp por monstro e chance por monstro de um item da lista real; saem no lugar onde o monstro morre
struct DropTab { std::string key; int g0 = 1, g1 = 5; float ch = 5; std::vector<int> ids; };
static const DropTab& dropTab(const std::string& dungeon, int diff) {
    static DropTab D; std::string key = dungeon + ":" + std::to_string(diff); if (D.key == key) return D; D = DropTab(); D.key = key;
    FILE* f = fopen((itemDir + "/drops.txt").c_str(), "r"); if (!f) return D; static char l[8192];
    while (fgets(l, sizeof l, f)) { char d[128]; int df; if (sscanf(l, "drops %127s %d", d, &df) != 2 || dungeon != d || (df != diff && !(diff == 0 && df == 0))) continue;
        if (const char* p = strstr(l, "gp=")) sscanf(p + 3, "%d-%d", &D.g0, &D.g1);
        if (const char* p = strstr(l, "chance=")) D.ch = (float)atof(p + 7);
        if (const char* p = strstr(l, "items=")) { p += 6; while (*p && *p != ' ' && *p != '\n') { D.ids.push_back(atoi(p)); while (*p && *p != ',' && *p != ' ' && *p != '\n') p++; if (*p == ',') p++; } }
        break; }
    fclose(f); return D;
}
static int gEmote = 0; static float gEmoteT = 0;   // emote escolhido em Colecao; SELECT mostra na fase
static std::string gNowStage, gNowScreen; static void saveGame();
#include "agit.h"
static agit::Data gAgitD; static agit::House gAgit;   // [agit]
#ifdef _WIN32
static void gcReload() { saveGame(); winport::respawn(!gNowStage.empty() ? "stage " + gNowStage : gNowScreen.empty() ? "" : "screen " + gNowScreen); }
#endif
static void saveOpts(FILE* f); static bool loadOpts(const std::string& k, std::istringstream& is);
static void saveTelas(FILE* f);
static void saveExtra(FILE* f) { saveOpts(f); itn::save(f); saveTelas(f); /* [itens+telas] */ gAgit.save(f); /* [agit] */ fprintf(f, "petfx %s\n", skillfx::savePets().c_str()); fprintf(f, "pet %d\nemote %d\nspspent %d\nskills", activePet, gEmote, spSpent); for (int i : learned) fprintf(f, " %d", i); fprintf(f, "\nmis");
    for (auto& kv : misState) if (kv.second) fprintf(f, " %d:%d:%d", kv.first, kv.second, misProg[kv.first]); for (auto& w : coordiWorn) if (w.second) fprintf(f, "\ncoordi %d %d", w.first, w.second); fprintf(f, "\ncash %d\ngp %d\ninv", cashCoins, gpCoins); for (int i : inventory) fprintf(f, " %d", i); for (auto& b : gBest) fprintf(f, "\nbest %s %d %d 2", b.first.c_str(), b.second.first, b.second.second); if (!herocoll::claimed.empty()) { fprintf(f, "\nherog"); for (auto& q : herocoll::claimed) fprintf(f, " %s", q.c_str()); } fprintf(f, "\neq"); for (int e : equipped) fprintf(f, " %d", e); fprintf(f, "\n"); gSys.save(f); craft::sweep([](int id) { if (itemCount(id) || std::count(equipped, equipped + N_EQ, id)) return true; for (auto& c : charProg) for (int e : c.second.eq) if (e == id) return true; return false; }); craft::save(f); }   // [forja]
static void loadExtra(const char* l) { if (itn::loadLine(l)) return; /* [itens] */ if (craft::loadLine(l)) return; if (gSys.loadLine(l) || modes::loadLine(l)) return;   /* [forja] */ if (gAgit.loadLine(l)) return; /* [agit] */ std::istringstream is(l); std::string k; is >> k; int v;
    if (loadOpts(k, is)) return; if (k == "herog") { std::string t; while (is >> t) herocoll::claimed.insert(t); } else if (k == "emote") is >> gEmote; else if (k == "petfx") { std::string q; skillfx::pets.clear(); while (is >> q) skillfx::parsePet(q); } else if (k == "pet") is >> activePet; else if (k == "spspent") is >> spSpent; else if (k == "skills") { learned.clear(); while (is >> v) learned.insert(v); }
    else if (k == "mis") { std::string t; while (is >> t) { int a = 0, b = 0, c = 0; if (sscanf(t.c_str(), "%d:%d:%d", &a, &b, &c) >= 2) { misState[a] = b; misProg[a] = c; } } }
    else if (k == "coordi") { int c = -1, id = 0; is >> c >> id; if (c >= 0) coordiWorn[c] = id; } else if (k == "best") { std::string n; int a = 0, b = 0; is >> n >> a >> b; int ev = 0; if (!(is >> ev) && b >= 0) b += 2; gBest[n] = {a, b}; /* [ritmo] save antigo: 0..5 = D..SS */ } else if (k == "cash") is >> cashCoins; else if (k == "gp") is >> gpCoins; else if (k == "inv") { inventory.clear(); while (is >> v) inventory.push_back(v); } else if (k == "eq") { for (int i = 0; i < N_EQ && (is >> v); i++) equipped[i] = v; } }

// ---------------------------------------------------------------- telas originais (converted/ui/screens_rt.txt, ref 1024x768; formato em docs/ui.md)
struct RtImg { Tex t; float u, v, w, h, x, y, sw, sh; std::string var; int val = -1; std::string sval; };
struct RtPart { std::string btn; float x, y, w, h; Tex t[3]; float uv[3][4]; bool has[3]; };
struct RtSlider { std::string var; float x, y, w, h; Tex t; float u, v, kw, kh; };
struct RtBar { std::string var; float x, y, w, h; Tex t; float u, v, tw, th; };
struct RtScreen { std::vector<RtBar> bars; bool classic = false; std::string name; std::vector<RtImg> imgs, labels; std::vector<RtPart> parts; std::vector<RtSlider> sliders; std::vector<std::string> focus;
    std::map<std::string, std::vector<std::string>> on; std::map<std::string, std::array<std::string, 4>> nb; std::map<std::string, std::array<float, 4>> fields; std::map<std::string, std::array<float, 6>> grids; std::map<std::string, std::pair<std::string, std::array<float, 4>>> eqs; };
static std::map<std::string, RtScreen> screens;
static std::map<std::string, int> uiNum; static const NumFont* uiFont = nullptr;   // campos D numericos (resultado)
static float volBgm = 1.0f, volSfx = 1.0f, volAll = 1.0f, volVoz = 1.0f; static bool optToon = true, optEdge = true;   // tela Opcoes   // [drops]
static void applyVol() { using snd::gain; audioSetVolume(gain(volBgm) * gain(volAll), gain(volSfx) * gain(volAll)); gcaudio::S().vozVol = gain(volVoz) / fmaxf(0.003f, gain(volSfx)); }   // [drops] escala em dB; o save continua guardando o ganho
static void saveOpts(FILE* f) { fprintf(f, "opts %.4f %.4f %.4f %.4f %d %d\n", snd::gain(volAll), snd::gain(volSfx), snd::gain(volBgm), snd::gain(volVoz), (int)optToon, (int)optEdge); }   // [drops]
static bool gTipOn = false;   // [telas] caixa de status do item: aberta ou fechada (gravada)
static bool loadOpts(const std::string& k, std::istringstream& is) { if (k == "expv") { is >> gExpVer; return true; } if (k == "tipbox") { int v = 0; is >> v; gTipOn = v; return true; } if (itemlock::loadLine(k, is) || epic::loadLine(k, is)) return true;   // [telas]
    if (k != "opts") return false; int a = 1, b = 1; is >> volAll >> volSfx >> volBgm >> volVoz >> a >> b; for (float* v : {&volAll, &volSfx, &volBgm, &volVoz}) *v = snd::pos(*v); optToon = a; optEdge = b; applyVol(); return true; }
static void saveTelas(FILE* f) { fprintf(f, "expv 2\ntipbox %d\n", (int)gTipOn); itemlock::save(f); epic::save(f); }   // [telas]
 static std::string pickedDungeon = "elvenforest_00";   // [drops]
static void loadScreens(const std::string& dir) {
    FILE* f = fopen((dir + "/screens_rt.txt").c_str(), "r"); if (!f) { fprintf(stderr, "sem screens_rt.txt (sem menus)\n"); return; }
    char l[2048]; RtScreen* cur = nullptr;
    while (fgets(l, sizeof l, f)) {
        std::istringstream is(l); std::string k; is >> k; if (k.empty()) continue;
        if (k == "S") { std::string n; is >> n; cur = &screens[n]; cur->name = n; continue; }
        if (!cur) continue;
        if (k == "I" || k == "T" || k == "IV" || k == "IVS") { RtImg im; std::string tn; if (k == "IV") is >> im.var >> im.val; if (k == "IVS") is >> im.var >> im.sval;
            if (is >> tn >> im.u >> im.v >> im.w >> im.h >> im.x >> im.y >> im.sw >> im.sh) { im.t = loadTex(dir + "/" + tn); if (im.t.id) (k == "T" ? cur->labels : cur->imgs).push_back(im); } }
        else if (k == "P") { RtPart p; is >> p.btn >> p.x >> p.y >> p.w >> p.h;
            for (int s2 = 0; s2 < 3; s2++) { std::string tn; is >> tn; p.has[s2] = tn != "-" && !tn.empty();
                if (p.has[s2]) { is >> p.uv[s2][0] >> p.uv[s2][1] >> p.uv[s2][2] >> p.uv[s2][3]; p.t[s2] = loadTex(dir + "/" + tn); p.has[s2] = p.t[s2].id != 0; } }
            cur->parts.push_back(p); }
        else if (k == "SL") { RtSlider s; std::string tn; if (is >> s.var >> s.x >> s.y >> s.w >> s.h >> tn >> s.u >> s.v >> s.kw >> s.kh) { s.t = loadTex(dir + "/" + tn); cur->sliders.push_back(s);
            if (std::find(cur->focus.begin(), cur->focus.end(), "sl_" + s.var) == cur->focus.end()) cur->focus.push_back("sl_" + s.var); } }
        else if (k == "F") { std::string w; std::vector<std::string> fo; while (is >> w) fo.push_back(w); for (auto& x : cur->focus) fo.push_back(x); cur->focus = fo; }
        else if (k == "O") { std::string b, rest; is >> b; std::getline(is, rest); size_t p0 = rest.find_first_not_of(' '); if (p0 != std::string::npos) cur->on[b].push_back(rest.substr(p0)); }
        else if (k == "GRID") { std::string n; std::array<float, 6> g; if (is >> n >> g[0] >> g[1] >> g[2] >> g[3] >> g[4] >> g[5]) cur->grids[n] = g; }
        else if (k == "EQ") { std::string b, sl; std::array<float, 4> r; if (is >> b >> sl >> r[0] >> r[1] >> r[2] >> r[3]) cur->eqs[b] = {sl, r}; }
        else if (k == "BAR") { RtBar b; std::string tn; if (is >> b.var >> b.x >> b.y >> b.w >> b.h >> tn >> b.u >> b.v >> b.tw >> b.th) { b.t = loadTex(dir + "/" + tn); cur->bars.push_back(b); } }
        else if (k == "D") { std::string n; std::array<float, 4> r; if (is >> n >> r[0] >> r[1] >> r[2] >> r[3]) cur->fields[n] = r; }
        else if (k == "N") { std::string b; std::array<std::string, 4> a; is >> b >> a[0] >> a[1] >> a[2] >> a[3]; cur->nb[b] = a; }
    }
    fclose(f);
    {   // Colecao de Herois / Conquistas: moldura da colecao original, conteudo desenhado em runScreen
        RtScreen b; auto src = screens.find("colecao_titulo"); if (src != screens.end()) { for (auto& im : src->second.imgs) { if (im.x == 120 && im.y == 116) break; b.imgs.push_back(im); } for (auto& p : src->second.parts) if (p.btn == "fechar") b.parts.push_back(p); }
        auto add = [](RtScreen& S, const std::string& n, float x, float y, float w, float h, std::vector<std::string> act) { RtPart p{}; p.btn = n; p.x = x; p.y = y; p.w = w; p.h = h; S.parts.push_back(p); S.focus.push_back(n); if (!act.empty()) S.on[n] = act; };
        for (int k = 0; k < 2; k++) { RtScreen S = b; S.name = k ? "colecao_conquista" : "colecao_herois"; add(S, "tab_herois", 110, 106, 150, 32, {"goto colecao_herois"}); add(S, "tab_conquista", 266, 106, 150, 32, {"goto colecao_conquista"});
            if (!k) for (int c = 0; c < 20; c++) add(S, "hc" + std::to_string(c), 112 + 146 * (c % 4), 180 + 97 * (c / 4), 140, 92, {}); else { for (int i = 0; i < 8; i++) add(S, "cq" + std::to_string(i), 112, 180 + 56 * i, 792, 52, {}); add(S, "cqprev", 400, 634, 100, 28, {"hc_page -1"}); add(S, "cqnext", 520, 634, 100, 28, {"hc_page 1"}); }
            S.focus.push_back("fechar"); S.on["fechar"] = {"back"}; screens[S.name] = S; }
        auto si = screens.find("sistemas"); if (si != screens.end()) { add(si->second, "sys18", 410, 440, 172, 34, {"goto colecao_herois"}); auto& F = si->second.focus; auto q = std::find(F.begin(), F.end(), "fechar"); if (q != F.end()) std::rotate(q, q + 1, F.end()); si->second.nb.clear(); } }
    fprintf(stderr, "telas: %zu\n", screens.size());
}
// fundo das janelas: ultimo quadro de tela cheia (jogo ou menu), escurecido
static GLuint gBackTex = 0; static bool gBackOk = false;
static void captureBack() {
    if (!gBackTex) { glGenTextures(1, &gBackTex); glBindTexture(GL_TEXTURE_2D, gBackTex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); }
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, gBackTex); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, W, H, 0); gBackOk = true;
}
static GLuint gArtFrom = 0, gArtTo = 0;   // arte de carregamento da dungeon escolhida no lugar da padrao
static void drawRt(const RtImg& e) {
    if (gArtTo && e.t.id == gArtFrom) { quadUV(gArtTo, 0, 0, W, H, 0, 0, 1, 1); return; }
    float kx = W / 1024.f, ky = H / 768.f;
    float x = e.x * kx, y = H - (e.y + e.sh) * ky, w = e.sw * kx, h = e.sh * ky; tela::grid(x, y, w, h);
    quadUV(e.t.id, x, y, w, h, (e.u + 0.5f) / e.t.w, (e.v + 0.5f) / e.t.h, (e.w - 1) / e.t.w, (e.h - 1) / e.t.h);   // meio texel: nao puxa a borda do vizinho no atlas
}
// ---------------- binds de controle (R36S/dArkOS: odroidgo2_joypad_v11 = B0 A1 X2 Y3 L1 4 R1 5 L2 6 R2 7 cima8 baixo9 esq10 dir11 select12 start13 L3 14 R3 15 FN16; conferido no gamecontrollerdb do console)
enum Act { B_UP, B_DOWN, B_LEFT, B_RIGHT, B_ATK, B_JMP, B_S1, B_S2, B_S3, B_MENU, B_OK, B_BACK, B_X, B_L1, B_R1, B_CFG, B_FORM, B_S4, B_ITEM, B_ESC, B_ALT, B_PET, B_TIP, B_LOCK, B_SKIP, B_N };   // [telas] B_TIP, B_LOCK
static const char* actName[B_N] = {"Cima", "Baixo", "Esquerda", "Direita", "Atacar", "Pular", "Habilidade Especial 1", "Habilidade Especial 2", "Habilidade Especial 3", "Pausa / Menu", "Confirmar", "Voltar", "Vender / ação extra", "Aba anterior", "Próxima aba", "Config. do Port", "Transformação", "Habilidade Especial 4", "Usar item rápido", "Expressão (emote)", "Função extra", "Golpe do mascote", "Mostrar status do item", "Cadeado do item", "Pular sala de pulos"};
static const int bindDef[B_N] = {8, 9, 10, 11, 1, 0, 4, 5, 6, 13, 1, 0, 2, 4, 5, 16, 7, 3, 2, 12, 14, 15, 3, 15, 14};
static int binds[B_N], binds2[B_N], kbinds[B_N]; static std::string bindPath;
static const char* btnName(int b) { static const char* n[] = {"B", "A", "X", "Y", "L1", "R1", "L2", "R2", "Cima", "Baixo", "Esquerda", "Direita", "SELECT", "START", "L3", "R3", "FN"}; static char buf[16]; if (b < 0) return "(nenhum)"; if (b < 17) return n[b]; snprintf(buf, sizeof buf, "Botão %d", b); return buf; }
extern const int kbindDef[B_N];
static int actGrp(int a);
static std::string padLabel(int a) { std::string s = btnName(binds[a]); return binds2[a] >= 0 ? s + " + " + btnName(binds2[a]) : s; }
static bool comboOk(int a) { return actGrp(a) == 1 && a != B_ESC; }   // combinacao de 2 botoes: so nas acoes da fase
// analogico direito (eixos 2/3) com centro automatico: parado 1,5 s perto do meio = novo centro (desconta o drift). Folga ajustavel (binds.txt, id 300)
static const int DZ_DEF = 30; static int gDz = DZ_DEF;
static float stickR(float& ax, float& ay, bool hold = false) {   // devolve o desvio do centro (0..1); ax/ay ja sem a folga e reescalados ate 1
    static float cx = 0, cy = 0, lx = 9, ly = 9, still = 0; static Uint32 lt = 0; float rx = 0, ry = 0;
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) if (SDL_JoystickNumAxes(j) > 3) { rx = SDL_JoystickGetAxis(j, 2) / 32767.f; ry = SDL_JoystickGetAxis(j, 3) / 32767.f; }
    const Uint32 now = SDL_GetTicks(); const float dt = fminf(0.05f, (now - lt) / 1000.f); lt = now;
    if (const char* q = getenv("GCTEST_STICK")) for (; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) { float a0, a1, x, y; if (sscanf(q, "%f-%f:%f,%f", &a0, &a1, &x, &y) == 4 && now / 1000.f >= a0 && now / 1000.f < a1) { rx = x; ry = y; } }
    const float d = gDz / 100.f; if (hypotf(rx - lx, ry - ly) > 0.012f) { lx = rx; ly = ry; still = 0; } else still += dt;
    if (!hold && still > 1.5f && hypotf(rx, ry) < fmaxf(0.35f, d) && (cx != lx || cy != ly)) { cx = lx; cy = ly; if (getenv("GCTEST_STICK")) printf("stick centro %.3f %.3f\n", cx, cy); }
    const float x = rx - cx, y = ry - cy, m = hypotf(x, y); if (m <= d) { ax = ay = 0; return m; }
    const float k = fminf(1.f, (m - d) / fmaxf(0.1f, 0.95f - hypotf(cx, cy) - d)) / m; ax = x * k; ay = y * k; return m; }
static void loadBinds() { gDz = DZ_DEF; for (int i = 0; i < B_N; i++) { binds[i] = bindDef[i]; binds2[i] = -1; kbinds[i] = kbindDef[i]; } if (FILE* f = fopen(bindPath.c_str(), "r")) { int a, b; if (fscanf(f, "%d %d", &a, &b) != 2 || a != -1 || b != 2) { fclose(f); return; }   /* arquivo da numeracao antiga: ignora */ bool skP = false, skK = false; while (fscanf(f, "%d %d", &a, &b) == 2) { if (a == 300 && b >= 10 && b <= 60) gDz = b; if (a == 301) gShowFps = b != 0; if (a == 303) tela::sharp = b != 0; if (a == 304) tela::fill = b != 0; if (a == 302) gShowTemp = b != 0; if (a == B_SKIP) skP = true; if (a == 100 + B_SKIP) skK = true; if (a >= 0 && a < B_N) binds[a] = b; else if (a >= 200 && a < 200 + B_N) { if (b >= 0 && comboOk(a - 200)) binds2[a - 200] = b; } else if (a >= 100 && a < 100 + B_N && b > 0 && b < SDL_NUM_SCANCODES) kbinds[a - 100] = b; } fclose(f);
    // arquivo de antes do atalho de pular sala: se o botao dele ja estiver em uso na fase, fica vazio
    for (int i = 0; i < B_SKIP; i++) if (actGrp(i) & 1) { if (!skP && binds[i] == binds[B_SKIP]) binds[B_SKIP] = -1; if (!skK && kbinds[i] == kbinds[B_SKIP]) kbinds[B_SKIP] = 0; } } }
static void saveBinds() { if (FILE* f = fopen(bindPath.c_str(), "w")) { fprintf(f, "-1 2\n"); for (int i = 0; i < B_N; i++) fprintf(f, "%d %d\n", i, binds[i]); for (int i = 0; i < B_N; i++) fprintf(f, "%d %d\n", 100 + i, kbinds[i]); for (int i = 0; i < B_N; i++) if (binds2[i] >= 0) fprintf(f, "%d %d\n", 200 + i, binds2[i]); fprintf(f, "300 %d\n301 %d\n302 %d\n303 %d\n304 %d\n", gDz, (int)gShowFps, (int)gShowTemp, (int)tela::sharp, (int)tela::fill); fclose(f); } }
static bool joyBtn(int b) { if (const char* q = getenv("GCTEST_PAD")) {   // teste: "t0-t1:botao;.." desde o inicio
        const float tt = SDL_GetTicks() / 1000.f; for (; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) { float a0, a1; int k; if (sscanf(q, "%f-%f:%d", &a0, &a1, &k) == 3 && k == b && tt >= a0 && tt < a1) return true; } }
    for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) if (b >= 0 && b < SDL_JoystickNumButtons(j) && SDL_JoystickGetButton(j, b)) return true; return false; }
// teclado: tabela propria (scancodes), gravada no mesmo binds.txt como 100+acao
const int kbindDef[B_N] = {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_TAB, SDL_SCANCODE_Z, SDL_SCANCODE_X, SDL_SCANCODE_C, SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_F1, SDL_SCANCODE_F, SDL_SCANCODE_G, SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_V, SDL_SCANCODE_W, SDL_SCANCODE_Y, SDL_SCANCODE_L, SDL_SCANCODE_T};
#ifdef _WIN32
static bool gKbd = true;
#else
static bool gKbd = false;
#endif
// gKbd: ultimo comando veio do teclado: as dicas mostram teclas
static int actGrp(int a) { return a <= B_RIGHT || a == B_MENU || a == B_CFG ? 3 : a == B_OK || a == B_BACK || a == B_X || a == B_L1 || a == B_R1 || a == B_ALT || a == B_TIP || a == B_LOCK ? 2 : a == B_ESC ? 1 : 1; }   // 1 fase, 2 menus, 3 os dois
static bool kFree(int sc, int grp) { for (int i = 0; i < B_N; i++) if (kbinds[i] == sc && (actGrp(i) & grp)) return false; return true; }
static const int testHold = getenv("GCTEST_HOLD") ? atoi(getenv("GCTEST_HOLD")) : 0;   // teste: tecla (scancode) segurada
static bool keyHeld(int a) { if (testHold) return kbinds[a] == testHold; return SDL_GetKeyboardState(nullptr)[kbinds[a]] != 0; }
static std::string keyName(int sc) { switch (sc) { case SDL_SCANCODE_UP: return "Cima"; case SDL_SCANCODE_DOWN: return "Baixo"; case SDL_SCANCODE_LEFT: return "Esquerda"; case SDL_SCANCODE_RIGHT: return "Direita"; case SDL_SCANCODE_SPACE: return "Espaço"; case SDL_SCANCODE_RETURN: return "Enter"; case SDL_SCANCODE_LSHIFT: return "Shift"; case SDL_SCANCODE_RSHIFT: return "Shift dir."; case SDL_SCANCODE_LCTRL: return "Ctrl"; case SDL_SCANCODE_RCTRL: return "Ctrl dir."; case SDL_SCANCODE_LALT: return "Alt"; default: break; }
    if (sc <= 0) return "(nenhuma)"; std::string n = SDL_GetKeyName(SDL_GetKeyFromScancode((SDL_Scancode)sc)); if (n.empty()) n = SDL_GetScancodeName((SDL_Scancode)sc); return n.empty() ? "Tecla " + std::to_string(sc) : n; }
static std::string actLabel(int a) { return gKbd ? (a == B_ESC ? std::string("Esc") : keyName(kbinds[a])) : padLabel(a); }
static std::string padHint(std::string s, bool face = true) {   // textos com nome de botao fixo viram teclas quando se joga no teclado
    if (!gKbd) return s; const std::pair<const char*, std::string> t[] = {{"L1/R1", keyName(kbinds[B_L1]) + "/" + keyName(kbinds[B_R1])}, {"L2/R2", "Home/End"}, {"L1:", keyName(kbinds[B_L1]) + ":"}, {"R1:", keyName(kbinds[B_R1]) + ":"}, {"L3:", keyName(kbinds[B_ALT]) + ":"}, {"L2:", "Home:"}, {"R2:", "End:"}, {"START:", keyName(kbinds[B_MENU]) + ":"}, {"SELECT:", "Esc:"}, {"R3:", "Clique:"}};
    for (auto& q : t) for (size_t p; (p = s.find(q.first)) != std::string::npos;) s.replace(p, strlen(q.first), q.second);
    std::string o; for (size_t i = 0; i < s.size(); i++) {   // "A:", "B:" e "X:" soltos, numa passada so (a tecla pode ter o nome de outro botao)
        const bool lone = face /* [telas] false: o texto ja traz as teclas (K) */ && (i == 0 || s[i - 1] == ' ') && (s.compare(i + 1, 1, ":") == 0 || s.compare(i + 1, 3, " / ") == 0);
        const int k = !lone ? -1 : s[i] == 'A' ? B_OK : s[i] == 'B' ? B_BACK : s[i] == 'X' ? B_X : -1;
        if (k >= 0) o += keyName(kbinds[k]); else o += s[i]; }
    return o; }
static void setBind(int* tb, int a, int v) { int old = tb[a]; for (int i = 0; i < B_N; i++) if (i != a && tb[i] == v && (actGrp(i) & actGrp(a))) tb[i] = old; tb[a] = v; }   // repetido na mesma situacao: troca os dois
static bool samePad(int i, int v, int v2) { return (binds[i] == v && binds2[i] == v2) || (v2 >= 0 && binds[i] == v2 && binds2[i] == v); }
static int setPad(int a, int v, int v2) {   // controle: 1 botao (v2 = -1) ou 2 juntos; devolve com quem trocou
    int o = -1; const int o1 = binds[a], o2 = binds2[a]; for (int i = 0; i < B_N; i++) if (i != a && samePad(i, v, v2) && (actGrp(i) & actGrp(a))) { o = i; binds[i] = o1; binds2[i] = comboOk(i) ? o2 : -1; } binds[a] = v; binds2[a] = v2; return o; }
// botao que tambem faz parte de uma combinacao: espera 0,12 s para saber se o par vem; toque curto continua valendo
static bool inCombo(int b) { if (b < 0 || b >= 20 || (b >= 8 && b <= 11)) return false; for (int i = 0; i < B_N; i++) if (binds2[i] >= 0 && (binds[i] == b || binds2[i] == b)) return true; return false; }
static bool padOn(int b) {
    const bool raw = joyBtn(b); if (!inCombo(b)) return raw;
    static struct { Uint32 down, pulse; bool was, used; } st[20]; auto& c = st[b]; const Uint32 now = SDL_GetTicks();
    if (raw && !c.was) { c.down = now; c.used = false; c.pulse = 0; }
    if (raw) for (int i = 0; i < B_N; i++) if (binds2[i] >= 0 && (binds[i] == b || binds2[i] == b) && joyBtn(binds[i]) && joyBtn(binds2[i])) c.used = true;
    if (!raw && c.was && !c.used && now - c.down < 120) c.pulse = now + 60;
    c.was = raw; return raw ? !c.used && now - c.down >= 120 : now < c.pulse; }
static bool actHeld(int a) { return (binds2[a] >= 0 ? joyBtn(binds[a]) && joyBtn(binds2[a]) : padOn(binds[a])) || keyHeld(a); }
#include "dialog.h"    // [clima]
#include "weather.h"   // [clima]
static void portConfig(SDL_Window* win);   // tela de binds (FN)
struct MenuIn { bool up, down, left, right, ok, back, start, l1, r1, x, cfg, click, l2, r2, pad, esc, alt, tip, lock; };   // start = botao direito do mouse; esc = ESC
static std::map<std::string, std::string> focusMem;   // foco lembrado por tela
static float gScrX = 512, gScrY = 384;   // posicao na tela; gCurX/Y = dentro da janela ampliada
static float gCurX = 512, gCurY = 384, gCurVis = 0;   // cursor dos menus (analogico direito / mouse), coords 1024x768
static int gCharAsked = -1;   // ultimo personagem apertado na selecao
static int gKeyShot = 0;   // teste: pedido de screenshot do roteiro GCTEST_MENUKEYS
static MenuIn pollMenu(bool& quit) {
    MenuIn m{}; SDL_Event ev;
    // roteiro de teste dos menus: 1 tecla a cada 0,35 s. u d l r | o=confirma b=volta s=start x=X 1=L1 2=R1 3=L2 4=R2 | P=foto .=espera q=sai
    if (const char* mk = getenv("GCTEST_MENUKEYS")) { static size_t i = 0; static Uint32 nx = SDL_GetTicks() + 1500; if (SDL_GetTicks() >= nx && i < strlen(mk)) { nx = SDL_GetTicks() + 350; char c = mk[i++];
        m.pad = true; m.up = c == 'u'; m.down = c == 'd'; m.left = c == 'l'; m.right = c == 'r'; m.ok = c == 'o'; m.back = c == 'b'; m.start = c == 's'; m.esc = c == 'e'; m.alt = c == 'a'; m.x = c == 'x'; m.l1 = c == '1'; m.r1 = c == '2'; m.l2 = c == '3'; m.r2 = c == '4'; m.tip = c == 'y'; m.lock = c == 'k'; m.cfg = c == 'f'; if (c == 'P') gKeyShot++; if (c == 'q') quit = true; } }
    while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT) quit = true;
        if (ev.type == SDL_JOYBUTTONDOWN || ev.type == SDL_JOYHATMOTION) gKbd = false;
        if (ev.type == SDL_KEYDOWN && !ev.key.repeat) { gKbd = true; int k = ev.key.keysym.scancode; auto is = [&](int a, std::initializer_list<int> fix) { if (k == kbinds[a]) return true; for (int q : fix) if (k == q && kFree(k, 2)) return true; return false; };
            if (is(B_UP, {SDL_SCANCODE_UP})) m.up = 1; if (is(B_DOWN, {SDL_SCANCODE_DOWN})) m.down = 1; if (is(B_LEFT, {SDL_SCANCODE_LEFT})) m.left = 1; if (is(B_RIGHT, {SDL_SCANCODE_RIGHT})) m.right = 1;
            if (k == SDL_SCANCODE_RETURN || is(B_OK, {SDL_SCANCODE_SPACE, SDL_SCANCODE_KP_ENTER})) m.ok = 1; if (is(B_BACK, {SDL_SCANCODE_BACKSPACE})) m.back = 1; if (k == SDL_SCANCODE_ESCAPE) m.esc = 1; if (is(B_MENU, {})) m.start = 1; if (is(B_ALT, {})) m.alt = 1;
            if (is(B_X, {})) m.x = 1; if (is(B_ALT, {})) m.alt = 1; if (is(B_TIP, {})) m.tip = 1; if (is(B_LOCK, {})) m.lock = 1; if (k == SDL_SCANCODE_HOME) m.l2 = 1; if (k == SDL_SCANCODE_END) m.r2 = 1; if (is(B_L1, {SDL_SCANCODE_PAGEUP})) m.l1 = 1; if (is(B_R1, {SDL_SCANCODE_PAGEDOWN})) m.r1 = 1; if (is(B_CFG, {SDL_SCANCODE_F1})) m.cfg = 1; }
        if (ev.type == SDL_JOYHATMOTION) { int v = ev.jhat.value; if (v & SDL_HAT_UP) m.up = 1; if (v & SDL_HAT_DOWN) m.down = 1; if (v & SDL_HAT_LEFT) m.left = 1; if (v & SDL_HAT_RIGHT) m.right = 1; }
        if (ev.type == SDL_JOYBUTTONDOWN) { int b = ev.jbutton.button;
            if (b == binds[B_OK]) m.ok = 1; if (b == binds[B_X]) m.x = 1; if (b == binds[B_BACK]) m.back = 1; if (b == binds[B_MENU]) m.start = 1; if (b == binds[B_ESC]) m.esc = 1; if (b == binds[B_ALT]) m.alt = 1; if (b == binds[B_TIP]) m.tip = 1; if (b == binds[B_LOCK] && (b != 15 || gCurVis <= 0)) m.lock = 1; if (joyBtn(12) && joyBtn(13)) quit = true; if (b == binds[B_L1]) m.l1 = 1; if (b == binds[B_R1]) m.r1 = 1; if (b == 6) m.l2 = 1; if (b == 7) m.r2 = 1;
            if (b == binds[B_UP]) m.up = 1; if (b == binds[B_DOWN]) m.down = 1; if (b == binds[B_LEFT]) m.left = 1; if (b == binds[B_RIGHT]) m.right = 1;
            if (b == binds[B_CFG]) m.cfg = 1; }
        if (ev.type == SDL_JOYBUTTONDOWN && ev.jbutton.button == 15 && !m.lock) m.click = 1;   // R3 = clique esquerdo; [telas] com o cursor escondido, R3 e o cadeado
        if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT) { gScrX = tela::mouseX(ev.button.x); gScrY = tela::mouseY(ev.button.y); m.click = 1; }
        if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_RIGHT) { gCurVis = 3; m.start = 1; }
        if (ev.type == SDL_MOUSEMOTION) { gScrX = tela::mouseX(ev.motion.x); gScrY = tela::mouseY(ev.motion.y); gCurVis = 3; }
    }
    {   // direcional ou analogico esquerdo segurado: repete (0.32 s, depois a cada 0.09 s)
        static int held = -1; static Uint32 next = 0; int h = -1; const Uint8* ks = SDL_GetKeyboardState(nullptr);
        float ax = 0, ay = 0; for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* jy = SDL_JoystickFromInstanceID(i)) if (SDL_JoystickNumAxes(jy) > 1) { ax = SDL_JoystickGetAxis(jy, 0) / 32767.f; ay = SDL_JoystickGetAxis(jy, 1) / 32767.f; }
        bool stick = false; if (fabsf(ax) > 0.55f || fabsf(ay) > 0.55f) { stick = true; h = fabsf(ax) > fabsf(ay) ? (ax > 0 ? 3 : 2) : (ay > 0 ? 1 : 0); }
        if (actHeld(B_UP) || (ks[SDL_SCANCODE_UP] && kFree(SDL_SCANCODE_UP, 2))) h = 0; else if (actHeld(B_DOWN) || (ks[SDL_SCANCODE_DOWN] && kFree(SDL_SCANCODE_DOWN, 2))) h = 1; else if (actHeld(B_LEFT) || (ks[SDL_SCANCODE_LEFT] && kFree(SDL_SCANCODE_LEFT, 2))) h = 2; else if (actHeld(B_RIGHT) || (ks[SDL_SCANCODE_RIGHT] && kFree(SDL_SCANCODE_RIGHT, 2))) h = 3;
        Uint32 now = SDL_GetTicks(); if (h != held) { held = h; next = now + 320; if (h >= 0 && stick) { if (h == 0) m.up = 1; if (h == 1) m.down = 1; if (h == 2) m.left = 1; if (h == 3) m.right = 1; } }
        else if (h >= 0 && now >= next) { next = now + 90; if (h == 0) m.up = 1; if (h == 1) m.down = 1; if (h == 2) m.left = 1; if (h == 3) m.right = 1; } }
    m.pad = m.up || m.down || m.left || m.right; if (m.pad) gCurVis = 0;   // direcional esconde o cursor
    return m;
}
static std::vector<int> gCart, gPreview; static std::string gCharName; static int shopTop = 2;   // 0 itens(VP) 1 visual(VP) 2 GP 3 pontos
static int gDollAnim = -1, gDollDir = 0; static float gDollFrame = 0;   // minijogos: movimento, lado (1/-1) e quadro do personagem
static bool gWantMini = false; static void runMinigames(SDL_Window* win);
static bool gWantAgit = getenv("GCTEST_AGIT") != nullptr; static void runAgit(SDL_Window* win); static std::function<Model*()> gHeroModel;   // [agit]
static std::function<void(float, float, float, float, float)> gDrawChar;   // (x, y, w, h em 1024x768, tempo) desenha o personagem com o equipamento
static bool stackable(int id) { auto i = itemDb.find(id); return i != itemDb.end() && !SU.isGear(id) && i->second.slot != "pet" && i->second.slot != "coordi"; }
static std::vector<int> invView() {   // indices do inventario que passam na aba atual
    int f = uiVar["inv_aba"]; std::vector<int> v; std::set<int> ps; for (int i = 0; i < (int)inventory.size(); i++) { if (!mineItem(inventory[i])) continue; if (stackable(inventory[i]) && !ps.insert(inventory[i]).second) continue;   // pocoes empilhadas
        auto it = itemDb.find(inventory[i]); std::string sl = it == itemDb.end() ? "" : it->second.slot; bool run = it != itemDb.end() && sysItemIds.count(inventory[i]) && !potionDb.count(inventory[i]);
        bool eq = sl == "elmo" || sl == "armadura" || sl == "calca" || sl == "luva" || sl == "bota" || sl == "manto" || sl == "arma", ac = sl == "acessorio", us = (sl == "consumivel" && !run) || sl == "pergaminho", pt = sl == "pet", co = sl == "coordi";
        if (f == 0 || (f == 1 && eq) || (f == 2 && ac) || (f == 3 && us) || (f == 4 && pt) || (f == 5 && !eq && !ac && !us && !pt && !co && !run) || (f == 6 && run) || (f == 7 && co)) v.push_back(i); } return v; }
static int invIndex(RtScreen& sc, int cell) { int per = 14; auto g = sc.grids.find("inv"); if (g != sc.grids.end()) per = int(g->second[2] * g->second[3]); auto v = invView(); size_t i = invPage * per + cell; return i < v.size() ? v[i] : -1; }
static std::string dots(long n) { std::string q = std::to_string(n); for (int i = (int)q.size() - 3; i > 0; i -= 3) q.insert(i, "."); return q; }
static int cellItem(RtScreen& sc, const std::string& b) {   // item mostrado num botao de grade/equipamento
    auto num = [&](size_t n) { return atoi(b.c_str() + n); };
    if (b.rfind("inv", 0) == 0 && b.size() > 3 && isdigit((unsigned char)b[3])) { int i = invIndex(sc, num(3)); return i >= 0 ? inventory[i] : 0; }
    if (b.rfind("shop", 0) == 0 && b.size() > 4 && isdigit((unsigned char)b[4])) {
        if (shopStock.empty() || shopChar != curCharId()) { shopStock.clear(); shopChar = curCharId();   // estoque por aba (aba da tela original), filtrado pelo personagem atual
            auto low = [](std::string x) { for (auto& c : x) c = (char)tolower((unsigned char)c); return x; };
            for (auto& kv : itemDb) { const ItemDef& d = kv.second; if (sysItemIds.count(d.id) && !potionDb.count(d.id) && d.slot != "pet") continue; if (epic::only(d.id)) continue; /* [telas] */ if (d.ch >= 0 && d.ch != shopChar) continue; const std::string& sl = d.slot; std::string n = low(d.name);
                bool armor = sl == "elmo" || sl == "armadura" || sl == "calca" || sl == "luva" || sl == "bota" || sl == "manto", ok = false;
                if (shopTab == "pet") ok = sl == "pet"; else if (sl == "pet") ok = false; else if (sl == "coordi") ok = true;
                else if (shopTab == "armor") ok = armor; else if (shopTab == "weapon") ok = sl == "arma"; else if (shopTab == "accessory") ok = sl == "acessorio";
                else if (shopTab == "set") ok = armor && d.tag == 1; else if (shopTab == "petitem") ok = sl == "consumivel" && d.tag == 2;
                else if (shopTab == "training") ok = sl == "consumivel"; else ok = !sl.empty();
                if (shopTop == 1) ok = sl == "coordi"; else if (sl == "coordi") ok = false;
                if (ok && shopCash == isCashItem(d)) shopStock.push_back(d.id); }
            std::stable_sort(shopStock.begin(), shopStock.end(), [](int a, int b) { return itemDb[a].lv < itemDb[b].lv; }); }
        size_t i = shopPage * 12 + atoi(b.c_str() + 4); return i < shopStock.size() ? shopStock[i] : 0; }
    if (b.rfind("eq", 0) == 0 && b.size() > 2 && isdigit((unsigned char)b[2])) { int i = num(2); return i < N_EQ ? equipped[i] : 0; }
    return 0;
}
static void borrowIcons() {   // conjuntos e pecas que os arquivos trazem sem arte: icone da mesma parte, mesmo personagem, nivel mais proximo [EST]
    std::map<std::pair<std::string, int>, std::vector<const ItemDef*>> by; int n = 0;
    for (auto& kv : itemDb) if (kv.second.icon.id && kv.second.tag != 1 && kv.second.lv > 1) by[{kv.second.slot, kv.second.ch}].push_back(&kv.second);
    static const std::set<std::string> parts = {"elmo", "armadura", "calca", "luva", "bota", "manto", "arma"};
    for (auto& kv : itemDb) { ItemDef& d = kv.second; if (d.icon.id || !parts.count(d.slot)) continue; const ItemDef* b = nullptr; auto f = by.find({d.slot, d.ch}); if (f == by.end()) f = by.find({d.slot, -1}); if (f == by.end()) f = by.find({d.slot, 0}); if (f == by.end()) continue;
        for (auto* q : f->second) if (!b || fabsf(q->lv - d.lv) < fabsf(b->lv - d.lv)) b = q;
        d.icon = b->icon; d.u = b->u; d.v = b->v; d.w = b->w; d.h = b->h; n++; }
    fprintf(stderr, "icones emprestados: %d\n", n);
}
static void drawIcon(int id, float x, float y, float w, float h) {
    auto it = itemDb.find(id); if (it == itemDb.end()) return; const ItemDef& d = it->second;
    if (!d.icon.id) { float kx = W / 1024.f, ky = H / 768.f; std::string n = d.name.substr(0, 7); drawText(n, x * kx + 2, H - (y + h * 0.6f) * ky, 10, 1, 0.9f, 0.5f); return; }
    float s = fminf(w, h) * 0.8f; RtImg im; im.t = d.icon; im.u = d.u; im.v = d.v; im.w = d.w; im.h = d.h; im.x = x + (w - s) / 2; im.y = y + (h - s) / 2; im.sw = s; im.sh = s; drawRt(im);
}
// ---------------- historia: converted/story/<script>.txt (docs/story.md); toca as falas de `scene stage_start N` ao entrar no estagio N
static std::string normName(std::string n) { std::string o; for (char c : n) if (isalnum((unsigned char)c)) o += (char)tolower((unsigned char)c); if (o.rfind("dungeon", 0) == 0) o = o.substr(7); return o; }
static std::map<std::string, Tex> portraitCache;
static int stageNo(const std::string& key, int idx) { size_t u = key.find_last_of('_'); return u != std::string::npos && u + 1 < key.size() && isdigit((unsigned char)key[u + 1]) ? atoi(key.c_str() + u + 1) : idx; }
static void playStory(SDL_Window* win, const std::string& root, const std::string& dungeon, const char* trig, int idx, const char* cond = nullptr) {
    if (getenv("GCTEST_KEYS") || getenv("GCTEST_NOSTORY")) return;
    std::string want = normName(dungeon), file;
    struct Line { std::string who, por, text; bool right; }; std::vector<Line> L; char l[2048];
    for (const char* suf : {"", "1", "normal", "hell", "2", "3", "4"}) { if (!L.empty()) break; file.clear();
        static std::vector<std::string> files; if (files.empty()) { if (FILE* f = fopen((root + "/story/index.txt").c_str(), "r")) { char l[256]; while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; if (*l) files.push_back(l); } fclose(f); } }
        for (auto& fn : files) if (normName(fn.substr(0, fn.size() - 4)) == want + suf) { file = fn; break; }
    if (file.empty()) continue;
    FILE* f = fopen((root + "/story/" + file).c_str(), "r"); if (!f) continue;
    bool in = false;
    while (fgets(l, sizeof l, f)) { l[strcspn(l, "\r\n")] = 0; char tg[32]; int n = -1;
        if (sscanf(l, "scene %31s %d", tg, &n) == 2) { in = !strcmp(tg, trig) && n == idx && L.empty() && (!cond || strstr(l, cond)); continue; }
        if (!strcmp(l, "end")) { if (in && !L.empty()) break; in = false; continue; }
        if (!in) continue; const char* q = l; while (*q == ' ') q++; if (strncmp(q, "say ", 4)) continue; q += 4;
        const char* sp = strchr(q, ' '); if (!sp) continue; std::string wp(q, sp); Line ln; size_t c = wp.find(':'); ln.who = wp.substr(0, c); ln.por = c == std::string::npos ? "" : wp.substr(c + 1);
        ln.right = sp[1] == 'R'; ln.text = sp + 3; L.push_back(ln); }
    fclose(f); }
    if (L.empty()) return;
    fprintf(stderr, "historia: %s %s %d%s%s (%zu falas)\n", file.c_str(), trig, idx, cond ? " " : "", cond ? cond : "", L.size());
    size_t cur = 0; float t = 0; Uint64 last = SDL_GetPerformanceCounter();
    while (cur < L.size()) {
        Uint64 now = SDL_GetPerformanceCounter(); float dt = float(now - last) / SDL_GetPerformanceFrequency(); last = now; t += dt;
        bool quit = false; MenuIn in2 = pollMenu(quit); if (quit) return;
        if ((in2.ok || in2.back) && t > 0.2f) { cur++; t = 0; sfx("ui_move"); if (in2.back) return; }
        if (in2.start) return;
        if (getenv("GCTEST_AUTOPLAY") && t > 0.4f) { cur++; t = 0; }
        if (cur >= L.size()) break; const Line& ln = L[cur];
        glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); float bh = H * 0.30f; rect(0, 0, W, bh, 0, 0, 0, 0.75f); rect(0, bh, W, 2, 1, 0.85f, 0.3f);
        Tex& pt = portraitCache[ln.por]; if (!pt.id && !ln.por.empty() && ln.por != "-") pt = loadTex(root + "/story/portraits/" + ln.por + ".tex");
        float tx = 20; if (pt.id) { float ph = H * 0.42f, pw = ph * pt.w / fmaxf(1.f, (float)pt.h); float px2 = ln.right ? W - pw - 10 : 10; quad(pt.id, px2, bh - 10, pw, ph); if (!ln.right) tx = pw + 20; }
        drawText(ln.who, tx, bh - 28, 18, 1, 0.85f, 0.3f);
        // quebra de linha simples
        std::string w = ln.text, line; float y = bh - 54, maxw = W - tx - 20; std::istringstream ws(w); std::string word;
        while (ws >> word) { std::string tryl = line.empty() ? word : line + " " + word; if (textWidth(tryl, 15) > maxw && !line.empty()) { drawText(line, tx, y, 15); y -= 20; line = word; } else line = tryl; }
        if (!line.empty()) drawText(line, tx, y, 15);
        drawText("A: próximo   B: pular", W - 170, 10, 12, 0.7f, 0.7f, 0.8f);
        texFrame(); present(win);
    }
}
// ---------------------------------------------------------------- progressao do mapa, por personagem
// Ordem dentro do continente: WORLDMAP_INFO do DungeonInfo.lua (cada fase pede a anterior). Entre continentes: pela faixa de nivel [INF]; Ile de Frost e Trivia tem requisito -1 no original (abertas desde o inicio)
static bool gNoLock = false;
static int prereqOf(int id) { static std::map<int, int> q; if (q.empty()) { static const std::vector<int> C[] = {{7, 8, 9, 10, 11, 12}, {13, 14, 15, 16, 17, 18}, {39, 40, 41, 43, 44, 45, 46}, {19, 20, 21, 22, 23, 24, 25, 26}, {27, 30, 36, 42, 47, 48, 49, 50}, {55, 56, 57, 59, 78, 79, 80}, {58, 60, 61, 64, 73, 74, 81}, {84, 85, 86, 87, 88, 89}, {90, 91, 92, 93, 94, 95}};
        static const int F[] = {-1, 12, 18, 18, 26, 46, 50, -1, -1}; for (int c = 0; c < 9; c++) for (size_t i = 0; i < C[c].size(); i++) q[C[c][i]] = i ? C[c][i - 1] : F[c]; }
    if (int r = modes::reqOf(id); r >= 0) return r;   // [modos]
    auto i = q.find(id); return i == q.end() ? -1 : i->second; }
static int dungOf(const std::string& slug) { auto i = dungIds.find(slug); return i == dungIds.end() ? -1 : i->second; }
static bool hasClr(int id) { auto c = charProg.find(gActive); return c != charProg.end() && c->second.clr.count(id); }
static int heroLv(const std::string& slug) { for (auto& h : heroDung) if (h.second == slug) return h.first; return 0; }
static bool dungOpenId(int id) { if (gNoLock || hasClr(id)) return true; int p = prereqOf(id); return p < 0 || hasClr(p); } static size_t clrCount() { auto c = charProg.find(gActive); return c == charProg.end() ? 0 : c->second.clr.size(); }
static bool misDung(int id) { if (gNoLock || hasClr(id)) return true; if (!dungName.count(id)) return false; int p = prereqOf(id); if (p >= 0) return hasClr(p); if (id == 7) return true; auto l = dungLv.find(id); return l != dungLv.end() && plLevel >= l->second; }   // fora da rota do mapa: pelo nivel da dungeon
static bool dungOpen(const std::string& slug) { if (gNoLock || slug.empty()) return true; int id = dungOf(slug); if (id < 0 || hasClr(id)) return true; int p = prereqOf(id); return (p < 0 || hasClr(p)) && plLevel + 10 >= heroLv(slug); }   // heroicas: ate 10 niveis acima [EST]
static std::string lockMsg(const std::string& slug) { int p = prereqOf(dungOf(slug)); if (p >= 0 && !hasClr(p)) return "Bloqueado: conclua " + dungName[p] + " com este personagem"; return "Bloqueado: chegue ao nível " + std::to_string(heroLv(slug) - 10); }
static void migrateClr() { if (gHasClr || charProg.empty()) return; int b = charProg.begin()->first; for (auto& c : charProg) if (c.second.lv > charProg[b].lv) b = c.first;   // save antigo: as fases ja vencidas ficam com o personagem de maior nivel
    for (auto& d : dungIds) { std::string k = d.first.substr(0, d.first.find_last_of('_')); for (int q = 0; q < 3; q++) if (gBest.count(k + ":" + std::to_string(q))) charProg[b].clr.insert(d.second); } }
static void startTrio() { bool fresh = charProg.empty(); for (int c = 0; c < 3; c++) grantChar(c); migrateClr(); if (fresh) setChar(0); }   // Elesis, Lire e Arme sao gratis
static bool contOpen(const std::string& scr) { auto s = screens.find(scr); if (s == screens.end() || scr == "mapa_mundi" || scr.rfind("mapa_", 0) != 0) return true; for (auto& o : s->second.on) for (auto& a : o.second) if (a.rfind("pick_dungeon ", 0) == 0 && dungOpen(a.substr(13))) return true; return false; }
static std::string contMsg(const std::string& scr) { for (auto& o : screens[scr].on) for (auto& a : o.second) if (o.first == "d00" && a.rfind("pick_dungeon ", 0) == 0) return lockMsg(a.substr(13)); return "Bloqueado"; }
static void padlock(float cx, float cy) { rect(cx - 13, cy - 15, 26, 30, 0.02f, 0.03f, 0.08f, 0.82f); rect(cx - 7, cy + 1, 3, 9, 0.75f, 0.78f, 0.85f); rect(cx + 4, cy + 1, 3, 9, 0.75f, 0.78f, 0.85f); rect(cx - 7, cy + 8, 14, 3, 0.75f, 0.78f, 0.85f); rect(cx - 9, cy - 11, 18, 13, 0.95f, 0.75f, 0.25f); rect(cx - 1.5f, cy - 8, 3, 6, 0.2f, 0.12f, 0.02f); }
// ---------------------------------------------------------------- liberacao de personagens e classes
static const int GEM_VP = 2000;   // [EST] as missoes pagas originais pedem 1 Gem (item 8880), vendida por cash; aqui 1 Gem = 2.000 VP
static const char* jobName(int c, int j) {   // nomes oficiais das classes (str@br)
    static const char* N[20][4] = {{"Espadachim", "Cavaleira", "Gladiadora", "Justiceira"}, {"Arqueira", "Caçadora", "Guardiã", "Nova"}, {"Maga", "Alquimista", "Feiticeira", "Arquimaga"}, {"Ninja", "Mercenário", "Vingador", "Retalhador"}, {"Druída", "Sentinela", "Xamã", "Executor"}, {"Arcano", "Draconiano", "Defensor", "Inquisidor"}, {"Dançarina", "Musa", "Diva", "Superstar"}, {"Lutador", "Mestre", "Monge", "Iluminado"}, {"Gladiador", "Comandante", "General", "Avatar"}, {"Tecnomaga", "Duelista", "Polaris", "La Geas"}, {"Profano", "Drakar", "Leviatã", "Asmodeus"}, {"Andarilho", "Peregrino", "Errante", "Insurgente"}, {"Invocadora", "Encantrix", "Princesa de Elyos", "Imperatriz das Trevas"}, {"Caçador de Recompensas", "Rastreador", "Justiceiro", "Especialista"}, {"Sacerdotisa", "Despertada", "Caótica", "Escolhida"}, {"Azin", "Ryujin", "", ""}, {"Paladina", "Templária", "", ""}, {"Edel", "Major", "", ""}, {"Veigas", "", "", ""}, {"Uno", "", "", ""}};
    return c >= 0 && c < 20 && j >= 0 && j < 4 ? N[c][j] : ""; }
static const MissionDef* chainStep(int start) { const MissionDef* m = start ? misById(start) : nullptr; for (int k = 0; m && k < 12; k++) { if (misState[m->id] != 3) return m; m = m->next ? misById(m->next) : nullptr; } return nullptr; }   // etapa atual da cadeia
static std::string misProgTxt(const MissionDef& m) { return std::to_string(misProg[m.id]) + "/" + std::to_string(m.need); }
static bool enterChar() {   // true = pode entrar no mapa com o personagem mostrado
    int c = uiVar["char"]; if (owned(c)) return true;
    if (charProg.empty()) { grantChar(c); setChar(c); saveGame(); toast(std::string(CHAR_NAME[c]) + " é o seu primeiro personagem!"); return true; }
    const MissionDef* m = chainStep(charStart.count(c) ? charStart[c] : 0);
    if (!m) { toast(std::string(CHAR_NAME[c]) + " só é liberado com VP"); sfx("ui_back"); return false; }
    if (misState[m->id] == 0) { acceptMission(m->id); toast("Missão aceita: " + misGoal(*m)); sfx("ui_ok"); saveGame(); return false; }
    if (misProg[m->id] >= m->need) { const MissionDef d = *m; completeMission(d); sfx("stage_clear"); if (owned(c)) { setChar(c); saveGame(); } else if (const MissionDef* n = chainStep(charStart[c])) toast("Próxima etapa: " + misGoal(*n)); saveGame(); return false; }
    toast(misGoal(*m) + "  " + misProgTxt(*m)); sfx("ui_back"); return false; }
static void buyUnlock() {   // X na selecao: libera personagem ou proxima classe com VP (aperta duas vezes)
    static int ask = -1; int c = uiVar["char"], j = jobsOf(c) + 1; bool own = owned(c); if (charProg.empty()) return; auto js = jobStart.find(c * 8 + j);
    if (own && js == jobStart.end()) { toast("Todas as classes já foram liberadas"); return; }
    if (own && plLevel < js->second.first) { toast(std::string(jobName(c, j)) + ": precisa do nível " + std::to_string(js->second.first)); sfx("ui_back"); return; }
    std::string w = own ? jobName(c, j) : CHAR_NAME[c]; int key = own ? c * 8 + j : 1000 + c;
    if (cashCoins < GEM_VP) { toast(w + " custa " + dots(GEM_VP) + " VP (você tem " + dots(cashCoins) + ")"); sfx("ui_back"); return; }
    if (ask != key || gToastT <= 0) { ask = key; toast("Liberar " + w + " por " + dots(GEM_VP) + " VP? Aperte de novo"); sfx("ui_move"); return; }
    ask = -1; cashCoins -= GEM_VP; if (own) unlockJob(c, j); else { grantChar(c); setChar(c); toast(w + " entrou para o grupo!"); } sfx("levelup"); saveGame(); }
#include "uifx.h"   // [menus]
static void drawToast(float dt) { if (gToastT <= 0) return; gToastT -= dt; float px = 15; while (px > 10 && textWidth(gToast, px) > W - 40) px -= 1; float w = textWidth(gToast, px) + 24, a = ufx::popAlpha(gToastT, 4);   // [menus]
    rect((W - w) / 2, H - 74, w, 26, 0.04f, 0.07f, 0.16f, 0.9f * a); rect((W - w) / 2, H - 74, w, 2, 1, 0.8f, 0.25f, a); drawText(gToast, (W - textWidth(gToast, px)) / 2, H - 66, px, 1, 0.95f, 0.75f, a); }
static void keyShot() { static int ks = 0; if (gKeyShot > ks) { std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                if (FILE* f = fopen((std::string(getenv("GCTEST_KEYSHOT") ? getenv("GCTEST_KEYSHOT") : "/tmp/k_") + std::to_string(ks++) + ".ppm").c_str(), "wb")) { fprintf(f, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f); fclose(f); } } }
static std::string heroList(SDL_Window* win) {   // dungeons fora do mapa-mundi (heroicos, torre, covil): DungeonInfo.lua
    if (heroDung.empty()) return ""; int sel = 0, n = (int)heroDung.size(); Uint64 last = SDL_GetPerformanceCounter(); bool quit = false; std::string pick;
    for (float t = 0;;) { Uint64 now = SDL_GetPerformanceCounter(); float dt = float(now - last) / SDL_GetPerformanceFrequency(); last = now; t += dt;
        MenuIn in = pollMenu(quit); if (quit) return ""; if (in.up) { sel = (sel + n - 1) % n; sfx("ui_move"); } if (in.down) { sel = (sel + 1) % n; sfx("ui_move"); }
        if (in.back) { sfx("ui_back"); return ""; } if (in.ok) { sfx("ui_ok"); pick = heroDung[sel].second; }
        glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat(); if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); rect(0, 0, W, H, 0.01f, 0.02f, 0.06f, 0.7f);
        float rh = fminf(40, 350.f / n), y0 = (H + n * rh) / 2; rect(90, y0 - n * rh - 16, W - 180, n * rh + 62, 0.05f, 0.08f, 0.16f, 0.95f); rect(90, y0 + 44, W - 180, 2, 1, 0.8f, 0.25f, 1); drawText("Dungeons heroicas e de evento", 108, y0 + 16, 20, 1, 0.85f, 0.3f);
        for (int i = 0; i < n; i++) { float y = y0 - (i + 1) * rh; if (i == sel) rect(98, y + 2, W - 196, rh - 4, 0.25f, 0.35f, 0.7f, 0.8f); int id = dungIds.count(heroDung[i].second) ? dungIds[heroDung[i].second] : -1;
            drawText(dungName.count(id) ? dungName[id] : heroDung[i].second, 112, y + rh * 0.32f, 15); std::string l = "Nv " + std::to_string(heroDung[i].first); drawText(l, W - 112 - textWidth(l, 14), y + rh * 0.32f, 14, 1, 0.95f, 0.6f); }
        std::string h = actLabel(B_OK) + ": escolher   " + actLabel(B_BACK) + ": voltar"; rect(0, 0, W, 17, 0, 0, 0, 0.78f); drawText(h, (W - textWidth(h, 13)) / 2, 4, 13, 0.85f, 0.9f, 1);
        keyShot(); texFrame(); present(win); if (!pick.empty()) return pick; } }
// roda telas a partir de `name` ate uma acao terminal: "start_dungeon <id>", "exit", "back" (fecha o menu_esc), "continue"
static int uiCell(RtScreen& sc, const std::string& b) { return SU.owns(sc.name) ? SU.cellItem(sc.name, b) : cellItem(sc, b); }
#include "modern_ui.h"
#include "minigame_ui.h"
static void portConfig(SDL_Window* win) { nui::portMenu(win); }   // FN / F1
static void drawMeters() { nui::meters(); }
static std::string runScreen(SDL_Window* win, std::string name, bool autoplay, FILE* log) {
    static int lastMisRow = 0;
    { static bool cfgShot = false; if (getenv("GCTEST_CFGSHOT") && !cfgShot) { cfgShot = true; nui::configScreen(win); return "exit"; } }
    ufx::sounds();   // [menus]
    std::vector<std::string> stack;
    if (autoplay) gNoLock = true;
    for (;;) {
        if ((name == "sala_dungeon" || name == "loading_dungeon") && !dungOpen(pickedDungeon)) { toast(lockMsg(pickedDungeon)); sfx("ui_back"); if (stack.empty()) name = "mapa_mundi"; else { name = stack.back(); stack.pop_back(); } continue; }
        gNowScreen = name; if (name == "titulo" || name == "mapa_mundi" || name == "resultado_dungeon") gNowStage.clear(); if (nui::owns(name)) {   // telas novas (modern_ui.h)
            SU.enter(name); std::string r = nui::run(win, name, autoplay, log); if (r == "exit") return r;
            if (r == "back" && name == "resultado_dungeon") r = "mapa_mundi";
            if (r == "back") { if (name == "selecao_personagem" && !owned(uiVar["char"]) && owned(gLastOwn)) setChar(gLastOwn); if (stack.empty()) return "back"; name = stack.back(); stack.pop_back(); }
            else if (r[0] == '=') name = r.substr(1);   // [menus] troca de aba entre telas: nao empilha
            else { stack.push_back(name); name = r; }
            continue; }
        auto it = screens.find(name); if (it == screens.end()) return "back";
        gArtTo = 0; if (name == "loading_dungeon") { Tex q = nui::loadArt(pickedDungeon); if (q.id) { gArtFrom = loadTex(gRoot + "/ui/loadingimage06.tex").id; gArtTo = q.id; } }
        RtScreen& sc = it->second;
        if (name != "resultado_dungeon" && name != "game_over" && name != "loading_dungeon" && name != "titulo") menuBgm(name.rfind("mapa", 0) == 0 ? mapBgm(name) : "menu"); else playBgm(name == "titulo" ? "title" : name.rfind("mapa", 0) == 0 ? mapBgm(name) : name == "resultado_dungeon" ? "win" : name == "game_over" ? "lose" : name == "loading_dungeon" ? "" : "menu", name == "resultado_dungeon" || name == "game_over");   // [drops] vitoria e derrota tocam uma vez
        if (log) { fprintf(log, "tela %s\n", name.c_str()); fflush(log); }
        SU.enter(name); sc.classic = !sc.bars.empty() || name == "missoes" || name == "skilltree" || sc.fields.count("preview_char");
        for (const char* k : {"prev", "next"}) if (sc.on.count(k) && !sc.on.count(std::string("_") + k)) sc.on[std::string("_") + k] = sc.on[k];
        if (name == "loja" && sc.on.count("comprar")) sc.on["_sell"] = sc.on["comprar"];
        if (name != "loja" && !gPreview.empty()) { gPreview.clear(); gCart.clear(); gReloadChar = true; }
        int nf = (int)sc.focus.size(), focus = 0; float t = 0, pressT = -1; Uint64 last = SDL_GetPerformanceCounter(); bool quit = false;
        std::vector<std::string> acts; static std::map<std::string, int> shotDone;
        if (autoplay) {   // escolhe um botao que avance (goto/start), evitando voltar/sair
            int best = -1;
            for (int i = 0; i < nf && best < 0; i++) { const std::string& b = sc.focus[i]; if (b.find("voltar") != std::string::npos || b.find("sair") != std::string::npos || b.find("fechar") != std::string::npos) continue;
                auto o = sc.on.find(b); if (o == sc.on.end()) continue; for (auto& a : o->second) if (a.rfind("goto", 0) == 0 || a.rfind("start", 0) == 0 || a.rfind("continue", 0) == 0) best = i; }
            if (best >= 0) focus = best; }
        else { auto fm = focusMem.find(name); std::string want = fm != focusMem.end() ? fm->second : name == "loja" ? "shop0" : name == "inventario" ? "inv0" : ""; for (int i = 0; i < nf; i++) if (sc.focus[i] == want) focus = i; }
        auto rectOf = [&](const std::string& b, float* r) -> bool {   // retangulo (1024x768, y para baixo) de um elemento focavel
            bool ok = false; auto un = [&](float x, float y, float w, float h) { if (w <= 0 || h <= 0) return; if (!ok) { r[0] = x; r[1] = y; r[2] = x + w; r[3] = y + h; ok = true; } else { r[0] = fminf(r[0], x); r[1] = fminf(r[1], y); r[2] = fmaxf(r[2], x + w); r[3] = fmaxf(r[3], y + h); } };
            for (auto& g : sc.grids) if (b.size() > g.first.size() && b.compare(0, g.first.size(), g.first) == 0 && isdigit((unsigned char)b[g.first.size()])) { int k = atoi(b.c_str() + g.first.size()), c = (int)g.second[2]; if (c > 0 && k < c * (int)g.second[3]) { un(g.second[0] + k % c * g.second[4], g.second[1] + k / c * g.second[5], g.second[4], g.second[5]); return ok; } }
            for (auto& p : sc.parts) if (p.btn == b) un(p.x, p.y, p.w, p.h);
            auto e = sc.eqs.find(b); if (e != sc.eqs.end()) un(e->second.second[0], e->second.second[1], e->second.second[2], e->second.second[3]);
            for (auto& sl : sc.sliders) if ("sl_" + sl.var == b) un(sl.x, sl.y, sl.w, sl.h);
            return ok; };
        if (autoplay && name == "mapa_mundi") for (int i = 0; i < nf; i++) if (sc.focus[i].find("kanavan") != std::string::npos) focus = i;
        if (autoplay && name == "mapa_kanavan") for (int i = 0; i < nf; i++) { auto o = sc.on.find(sc.focus[i]); if (o != sc.on.end()) for (auto& a : o->second) if (a.find(pickedDungeon) != std::string::npos) focus = i; }
        // janela (nao cobre a tela): amplia o conteudo para caber em 640x480; mVx.. = viewport em pixels
        bool modal = false; float mS = 1, mVx = 0, mVy = 0;
        { float bx0 = 1e9f, by0 = 1e9f, bx1 = -1e9f, by1 = -1e9f; auto un = [&](float x, float y, float w, float h) { if (w <= 0 || h <= 0) return; bx0 = fminf(bx0, x); by0 = fminf(by0, y); bx1 = fmaxf(bx1, x + w); by1 = fmaxf(by1, y + h); };
            for (auto& e : sc.imgs) un(e.x, e.y, e.sw, e.sh); for (auto& p : sc.parts) un(p.x, p.y, p.w, p.h);
            float bw = bx1 - bx0, bh = by1 - by0;
            if (bw > 0 && (bw < 960 || bh < 700) && !sc.on.count("_auto")) { modal = true; const float bar = 58;   // 58 = barra de dicas em unidades de 768
                mS = fmaxf(1.f, fminf(1.8f, fminf(1012 / bw, (768 - bar - 8) / bh)));
                float ox = 512 - (bx0 + bx1) / 2 * mS, oy = (768 - bar) / 2 - (by0 + by1) / 2 * mS;   // canto da tela virtual, y para baixo
                mVx = ox * W / 1024.f; mVy = H - (oy + 768 * mS) * H / 768.f; } }
        while (acts.empty()) {
            Uint64 now = SDL_GetPerformanceCounter(); float dt = float(now - last) / SDL_GetPerformanceFrequency(); last = now; t += dt;
            MenuIn in = pollMenu(quit); if (quit) return "exit";
            if (in.cfg) { portConfig(win); last = SDL_GetPerformanceCounter(); continue; }
            bool hovAny = false;
            {   // analogico direito (eixos 2/3) move o cursor
                gCurVis -= dt; { float ax, ay; stickR(ax, ay); if (ax != 0 || ay != 0) { gScrX = fmaxf(0, fminf(1023, gScrX + ax * 700 * dt)); gScrY = fmaxf(0, fminf(767, gScrY + ay * 700 * dt)); gCurVis = 3; } }
                gCurX = (gScrX - mVx * 1024.f / W) / mS; gCurY = 768 - ((H - gScrY * H / 768.f) - mVy) * 768.f / H / mS;   // tela -> coordenadas da janela
                std::string hov;   // botao sob o cursor: partes e celulas de grade
                for (auto& p : sc.parts) if (!p.btn.empty() && gCurX >= p.x && gCurX < p.x + p.w && gCurY >= p.y && gCurY < p.y + p.h) hov = p.btn;
                for (auto& g : sc.grids) { int cols = (int)g.second[2], rows = (int)g.second[3]; float cx = (gCurX - g.second[0]) / g.second[4], cy = (gCurY - g.second[1]) / g.second[5];
                    if (cx >= 0 && cy >= 0 && cx < cols && cy < rows) hov = g.first + std::to_string(int(cy) * cols + int(cx)); }
                for (auto& e : sc.eqs) if (gCurX >= e.second.second[0] && gCurX < e.second.second[0] + e.second.second[2] && gCurY >= e.second.second[1] && gCurY < e.second.second[1] + e.second.second[3]) hov = e.first;
                if (!hov.empty() && gCurVis > 0) for (int i = 0; i < nf; i++) if (sc.focus[i] == hov) { if (focus != i) sfx("ui_move"); focus = i; }
                hovAny = !hov.empty();
                if (in.click && !hov.empty()) { for (int i = 0; i < nf; i++) if (sc.focus[i] == hov) { focus = i; in.ok = 1; } } }
            if (getenv("GCTEST_SCREEN") && !getenv("GCTEST_MENUKEYS") && t > 1.5f) return "exit";
            if (autoplay && t > 1.2f && pressT < 0 && nf) in.ok = 1;
            std::string fb = nf ? sc.focus[focus] : "";
            bool onSlider = fb.rfind("sl_", 0) == 0;
            auto move = [&](int d) {   // vizinho geometrico: 0 cima 1 baixo 2 esquerda 3 direita; sem vizinho, da a volta na mesma linha/coluna
                float a[4]; if (!rectOf(fb, a)) { focus = (focus + ((d == 1 || d == 3) ? 1 : nf - 1)) % nf; sfx("ui_move"); return; }
                float ax = (a[0] + a[2]) / 2, ay = (a[1] + a[3]) / 2; int best = -1; float bs = 1e9f;
                for (int pass = 0; pass < 2 && best < 0; pass++) for (int i = 0; i < nf; i++) { if (i == focus) continue; float b[4]; if (!rectOf(sc.focus[i], b)) continue; float bx = (b[0] + b[2]) / 2, by = (b[1] + b[3]) / 2;
                    bool ver = d < 2; float fwd = ver ? (by - ay) * (d == 1 ? 1 : -1) : (bx - ax) * (d == 3 ? 1 : -1);
                    float gap = ver ? fmaxf(0, fmaxf(b[0] - a[2], a[0] - b[2])) : fmaxf(0, fmaxf(b[1] - a[3], a[1] - b[3])), off = ver ? fabsf(bx - ax) : fabsf(by - ay); float sc2;
                    if (pass == 0) { if (fwd < 4) continue; sc2 = fwd + gap * 3 + off * 0.35f; }
                    else { if (fwd > -4 || gap > 0) continue; sc2 = fwd * 1.f + off * 0.35f; }   // volta: o mais distante no sentido oposto, alinhado
                    if (sc2 < bs) { bs = sc2; best = i; } }
                if (best >= 0) { focus = best; sfx("ui_move"); } };
            if (nf && pressT < 0) {
                if (onSlider && (in.left || in.right)) { float& v = fb == "sl_bgm" ? volBgm : volSfx; v = fmaxf(0, fminf(1, v + (in.right ? 0.1f : -0.1f))); applyVol(); sfx("ui_move"); }
                else { if (in.up) move(0); if (in.down) move(1); if (in.left) move(2); if (in.right) move(3); }
            }
            if (in.x && sc.on.count("_sell")) acts = sc.on["_sell"];
            if (name == "selecao_personagem" && (in.l1 || in.r1)) {   // troca de classe (job) do personagem: chars/<id>_<job>
                int j = uiVar["job"] + (in.r1 ? 1 : -1); auto has = [&](int jj) { return jj == 0 || exists(gRoot + "/chars/" + std::to_string(uiVar["char"]) + "_" + std::to_string(jj) + "/player.bin"); };
                if (j >= 0 && j < 4 && has(j)) { if (j <= jobsOf(uiVar["char"])) { uiVar["job"] = j; gReloadChar = true; SU.notify("JobChange"); sfx("ui_move"); } else { auto js = jobStart.find(uiVar["char"] * 8 + j); toast(std::string(jobName(uiVar["char"], j)) + ": missão de classe no nível " + std::to_string(js == jobStart.end() ? 0 : js->second.first)); sfx("ui_back"); } } }
            if (name == "selecao_personagem" && in.x) { buyUnlock(); in.x = 0; }
            if (name.rfind("mapa", 0) == 0) { float cx = gCurX * W / 1024.f, cy = gCurY * H / 768.f; bool h1 = in.click && hypotf(cx - 560, cy - 78) < 24, h2 = in.click && hypotf(cx - 612, cy - 78) < 24;   // Missao Especial / Loja Heroica
                if (in.x || h1) { acts = {"goto hero_dungeon"}; sfx("ui_ok"); in.x = 0; } else if (in.r2 || h2) { acts = {"goto hero_loja"}; sfx("ui_ok"); } }
            if (SU.owns(name) && (in.l1 || in.r1 || in.l2 || in.r2)) {
                bool used = in.l1 || in.r1 ? SU.tabKey(in.r1 ? 1 : -1) : SU.pageKey(in.r2 ? 1 : -1);
                if (used) sfx("ui_move"); in.l1 = in.r1 = in.l2 = in.r2 = 0;
                if (!SU.gotoScreen.empty()) { acts = {"goto " + SU.gotoScreen}; SU.gotoScreen.clear(); } }
            if (in.l1 || in.r1) {   // L1/R1 troca de aba nas telas com abas (tab_*)
                std::vector<int> tabs; for (int i = 0; i < nf; i++) if (sc.focus[i].rfind("tab_", 0) == 0 || sc.focus[i].rfind("itab_", 0) == 0 || sc.focus[i].rfind("mtab_", 0) == 0) tabs.push_back(i);
                if (tabs.size() > 1) { int& ct = uiVar["tab@" + name]; ct = (ct + (in.r1 ? 1 : (int)tabs.size() - 1)) % (int)tabs.size(); auto o = sc.on.find(sc.focus[tabs[ct]]); if (o != sc.on.end()) { acts = o->second; sfx("ui_move"); in.l1 = in.r1 = 0; } } }
            if (name == "loja" && (in.l2 || in.r2)) { int np = shopPage + (in.r2 ? 1 : -1); if (np >= 0 && np * 12 < (int)shopStock.size()) { shopPage = np; sfx("ui_move"); } }
            if (name != "loja" && (in.l2 || in.r2)) { if (in.l2) in.l1 = 1; else in.r1 = 1; }   // L2/R2 = pagina
            if (name == "loja") { uiNum["cash"] = cashCoins; uiNum["shop_pagina"] = shopPage + 1; uiStr["shop_moeda"] = shopCash ? "VP" : "GP";
                int fi = uiCell(sc, fb); uiStr.erase("item_nome"); uiStr.erase("item_slot"); if (fi && itemDb.count(fi)) { uiStr["item_nome"] = pretty(itemDb[fi].name); uiStr["item_slot"] = itemDb[fi].slot; } }
            if (in.l1 && sc.on.count("_prev")) acts = sc.on["_prev"];
            if (in.r1 && sc.on.count("_next")) acts = sc.on["_next"];
            if (in.start && name != "titulo" && name != "menu_esc" && (gCurVis <= 0 || hovAny)) in.ok = 1;   // START = botao direito: age no item sob o foco/cursor
            if (in.ok && nf && pressT < 0 && !onSlider) { pressT = 0; sfx("ui_ok"); }
            if (pressT >= 0 && (pressT += dt) > 0.15f) { auto o = sc.on.find(fb); acts = o != sc.on.end() ? o->second : std::vector<std::string>{"back"}; }
            if (in.start && name == "titulo" && acts.empty() && sc.on.count("play")) { acts = sc.on["play"]; sfx("ui_ok"); }
            if (in.esc && name != "menu_esc" && acts.empty() && sc.on.count("bar_menu")) { acts = sc.on["bar_menu"]; sfx("ui_ok"); in.esc = 0; }   // SELECT = ESC: abre o menu
            if (in.back || (in.esc && name != "titulo") || (in.start && name == "menu_esc")) { sfx("ui_back"); acts = {"back"}; }
            if (sc.on.count("_auto") && t > 2.0f) acts = sc.on["_auto"];
            if (name == "skilltree") { auto L = charSkills(); for (int i = 0; i < 28; i++) { size_t k = skPage * 28 + i; uiVar["skc" + std::to_string(i)] = k < L.size() ? skillState(*L[k]) : -1; }
                uiNum["sp_livre"] = spFree(); uiNum["nivel_char"] = plLevel; uiNum["sk_pagina"] = skPage + 1; uiNum.erase("sk_lv"); uiNum.erase("sk_sp"); uiStr.clear();
                if (fb.rfind("sk", 0) == 0 && fb.size() > 2 && isdigit((unsigned char)fb[2])) { size_t k = skPage * 28 + atoi(fb.c_str() + 2); if (k < L.size()) { auto& d = *L[k];
                    uiStr["sk_nome"] = d.name; uiNum["sk_lv"] = d.lv; uiNum["sk_sp"] = d.sp; int st = skillState(d); uiStr["sk_estado"] = st == 2 ? "Aprendida" : st == 1 ? "Disponível" : "Bloqueada";
                    std::string pr; for (int pid : d.pre) for (auto& o : skillDb) if (o.id == pid) pr += (pr.empty() ? "" : ", ") + o.name; uiStr["sk_pre"] = pr.empty() ? "-" : pr; } } }
            if (name == "missoes") { auto& L = charMissions(); uiStr.clear(); int act = 0, done = 0; for (auto& kv : misState) { if (kv.second == 1) act++; if (kv.second == 3) done++; }
                uiNum["mis_ativas"] = act; uiNum["mis_completas"] = done; uiNum["nivel_char"] = plLevel; uiNum["mis_pagina"] = misPage + 1;
                if (fb.rfind("mis", 0) == 0 && fb.size() > 3 && isdigit((unsigned char)fb[3])) lastMisRow = atoi(fb.c_str() + 3);
                for (int r = 0; r < 6; r++) { size_t k = misPage * 6 + r; if (k >= L.size()) continue; auto& m = *L[k]; int st = misState[m.id];
                    { std::string q = m.name; if (q.rfind("Missão de Personagem", 0) == 0) q = q.substr(q.find("Personagem")); uiStr["mis_nome" + std::to_string(r)] = q; } uiStr["mis_estado" + std::to_string(r)] = st == 1 ? (misProg[m.id] >= m.need ? "Concluída!" : std::to_string(misProg[m.id]) + "/" + std::to_string(m.need)) : "Lv " + std::to_string(m.lv); }
                size_t k = misPage * 6 + lastMisRow; if (k < L.size()) { auto& m = *L[k]; uiStr["mis_nome"] = m.name;
                    uiStr["mis_meta"] = misGoal(m) + "  " + std::to_string(misProg[m.id]) + "/" + std::to_string(m.need);
                    std::string rw = "EXP " + std::to_string(m.rexp) + "  GP " + std::to_string(m.rgp); if (m.job >= 0) rw = std::string("Classe: ") + jobName(m.ch, m.job) + "  " + rw; if (m.newchar >= 0) rw = std::string("Personagem: ") + CHAR_NAME[m.newchar] + "  " + rw; for (auto& it : m.items) if (itemDb.count(it.first)) { rw += "  " + pretty(itemDb[it.first].name); if (it.second > 1) rw += " x" + std::to_string(it.second); } uiStr["mis_recomp"] = rw;
                    uiNum["mis_prog"] = misProg[m.id]; uiNum["mis_exp"] = m.rexp; uiNum["mis_gp"] = m.rgp; } }
            if (SU.owns(name)) { SU.focus(fb); SU.ivars(uiVar);
                for (auto& f : sc.fields) { std::string o; if (SU.field(f.first, o)) uiStr[f.first] = o; else uiStr.erase(f.first); }
                if (name == "loja") uiNum["shop_pagina"] = SU.shopPageNo(); }
            if (sc.classic) {   // campos das telas classicas (barra inferior, status, cartoes)
                uiStr["barra_nivel"] = "Nv." + std::to_string(plLevel); uiStr["barra_nome"] = gCharName; char pc[24]; float ef = fminf(1.f, plExp / expNeed(plLevel)); snprintf(pc, sizeof pc, "%.1f%%", ef * 100); uiStr["barra_exp"] = pc;
                uiStr["barra_vp"] = uiStr["cash"] = dots(cashCoins); uiStr["barra_gp"] = uiStr["gp"] = dots(gpCoins); uiStr["barra_pt"] = "0"; uiStr["barra_gem"] = "0"; if (gCharName.empty() && gDrawChar) { gDrawChar(0, 0, 0, 0, 0); beginFlat(); } uiStr["barra_nome"] = gCharName; if (name == "selecao_personagem") uiStr.erase("nome_char"); else uiStr["nome_char"] = gCharName;
                float at = equipStat(&ItemDef::atk), df = equipStat(&ItemDef::def), hp = equipStat(&ItemDef::hp), tot = at + 1.5f * df + hp;   // total confere com captura oficial: 3988 + 1.5*2213 + 678 = 7986
                uiStr["stat_atk"] = dots((long)at); uiStr["stat_def"] = dots((long)df); uiStr["stat_hp"] = dots((long)hp); uiStr["stat_total"] = dots((long)tot);
                uiVar["rank_grau"] = 17 - (tot < 500 ? 0 : std::min(17, (int)(logf(tot / 500) / logf(1.48f))));   // [EST] faixas do grau
                if (name == "inventario") { auto v = invView(); uiStr["inv_cap"] = std::to_string(inventory.size()) + "/240"; uiStr["inv_pagina"] = std::to_string(invPage + 1) + " / " + std::to_string(std::max<int>(1, ((int)v.size() + 35) / 36));
                    int fi = uiCell(sc, fb); for (const char* k : {"item_nome", "item_slot"}) uiStr.erase(k); if (fi && itemDb.count(fi)) { uiStr["item_nome"] = pretty(itemDb[fi].name); uiStr["item_slot"] = itemDb[fi].slot; } }
                if (name == "loja") { static const char* tb[] = {"gp", "weapon", "armor", "set", "accessory", "training", "pet", "petitem"}; for (int i = 0; i < 8; i++) if (shopTab == tb[i]) uiVar["shop_aba"] = i;
                    uiVar["shop_top"] = SU.pointShop ? 3 : shopTop; uiVar["shop_moeda"] = SU.pointShop ? 2 : shopCash ? 1 : 0; if (shopStock.empty()) uiCell(sc, "shop0");
                    uiStr["shop_pagina"] = std::to_string(SU.pointShop ? SU.shopPageNo() : shopPage + 1) + (SU.pointShop ? "" : " / " + std::to_string(std::max<int>(1, ((int)shopStock.size() + 11) / 12)));
                    for (int i = 0; i < 12; i++) { std::string c = "shop" + std::to_string(i), n = std::to_string(i); int id = uiCell(sc, c); if (!id || !itemDb.count(id)) { uiStr.erase("shop_nome" + n); uiStr.erase("shop_preco" + n); continue; }
                        uiStr["shop_nome" + n] = pretty(itemDb[id].name); uiStr["shop_preco" + n] = SU.pointShop ? SU.priceText(c) : dots((long)itemDb[id].price); } }
                if (name == "missoes") { auto& L = charMissions(); for (int r = 0; r < 6; r++) { size_t k = misPage * 6 + r; std::string n = std::to_string(r); if (k < L.size()) { uiStr["mis_nv" + n] = std::to_string(L[k]->lv); uiVar["mis_tipo" + n] = L[k]->ch >= 0 ? 2 : 1; } else { uiVar["mis_tipo" + n] = -1; } }
                    uiStr["mis_pagina"] = std::to_string(misPage + 1) + " / " + std::to_string(std::max<int>(1, ((int)L.size() + 5) / 6)); } }
            // desenho
            glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); beginFlat();
            if (modal) { if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); rect(0, 0, W, H, 0, 0, 0, gBackOk ? ufx::DIM_IN : 1.f); ufx::opened(); /* [menus] */ glViewport((int)mVx, (int)mVy, (int)(W * mS), (int)(H * mS)); }
            for (auto& e : sc.imgs) if (name == "titulo" && &e - &sc.imgs[0] >= 4) continue;   /* [menus] sem ID/senha: jogo offline */ else if (name == "selecao_personagem" && e.var == "char" && e.sw > 100 && gDrawChar) continue; else if (e.var.empty() || (!e.sval.empty() ? (e.var == "dungeon" && e.sval == pickedDungeon) : uiVar[e.var] == e.val)) drawRt(e);
            for (auto& p : sc.parts) {
                int st = p.btn == fb ? (pressT >= 0 ? 2 : 1) : 0; if (!p.has[st]) st = 0; if (!p.has[st]) continue;
                RtImg im; im.t = p.t[st]; im.u = p.uv[st][0]; im.v = p.uv[st][1]; im.w = p.uv[st][2]; im.h = p.uv[st][3]; im.x = p.x; im.y = p.y; im.sw = p.w; im.sh = p.h; drawRt(im);
            }
            if (name == "skilltree") { auto g = sc.grids.find("sk"); auto L = charSkills(); if (g != sc.grids.end()) { int cols = (int)g->second[2];
                for (int i = 0; i < 28; i++) { size_t k = skPage * 28 + i; if (k >= L.size() || !L[k]->icon.id) continue; const SkillDef& d = *L[k];
                    RtImg im; im.t = d.icon; im.u = d.u; im.v = d.v; im.w = d.w; im.h = d.h; float cw = g->second[4], ch = g->second[5], sz = fminf(cw, ch) * 0.8f;
                    im.x = g->second[0] + (i % cols) * cw + (cw - sz) / 2; im.y = g->second[1] + (i / cols) * ch + (ch - sz) / 2; im.sw = im.sh = sz; drawRt(im); } } }
            for (auto& g : sc.grids) { if (g.first == "sk") continue; int cols = (int)g.second[2], rows = (int)g.second[3];
                for (int i = 0; i < cols * rows; i++) { std::string b = g.first + std::to_string(i); int ci = uiCell(sc, b); float cx = g.second[0] + (i % cols) * g.second[4], cy = g.second[1] + (i / cols) * g.second[5]; drawIcon(ci, cx, cy, g.second[4], g.second[5]);
                    if (g.first == "inv" && potionDb.count(ci)) { drawText(std::to_string(itemCount(ci)), (cx + 5) * W / 1024.f, H - (cy + g.second[5] - 5) * H / 768.f, 12, 1, 1, 0.5f); beginFlat(); } } }
            if (name == "loja") { auto g = sc.grids.find("shop"); if (g != sc.grids.end()) { float kx = W / 1024.f, ky = H / 768.f; int cols = (int)g->second[2];
                for (int i = 0; i < cols * (int)g->second[3]; i++) { int id = uiCell(sc, "shop" + std::to_string(i)); if (!id) continue; auto& d = itemDb[id];
                    float x = g->second[0] + (i % cols) * g->second[4], y = g->second[1] + (i / cols) * g->second[5];
                    std::string n = pretty(d.name); while (n.size() > 3 && textWidth(n, 11) > g->second[4] * kx - 6) popCh(n);
                    drawText(n, x * kx + 4, H - (y + 108) * ky, 11, 1, 0.95f, 0.8f);
                    drawText(std::to_string((int)d.price) + (isCashItem(d) ? " VP" : " GP"), x * kx + 4, H - (y + 128) * ky, 11, 1, 0.85f, 0.3f); } } }
            for (auto& b : sc.bars) { float f = fminf(1.f, plExp / expNeed(plLevel)); RtImg im; im.t = b.t; im.u = b.u; im.v = b.v; im.w = b.tw * f; im.h = b.th; im.x = b.x; im.y = b.y; im.sw = b.w * f; im.sh = b.h; if (f > 0.01f) drawRt(im); }
            if (sc.classic) { auto pv = sc.fields.find("preview_char"); if (pv != sc.fields.end() && gDrawChar) { gDrawChar(pv->second[0], pv->second[1], pv->second[2], pv->second[3], t); beginFlat(); }
                if (name == "sala_dungeon" && gDrawChar) { gDrawChar(60, 60, 250, 210, t); beginFlat(); float kx = W / 1024.f, ky = H / 768.f; auto tx = [&](const std::string& q, float x, float y, float px, float r, float g, float b) { drawText(q, x * kx, H - y * ky, px, r, g, b); };
                    std::string nl = "Nv." + std::to_string(plLevel) + "  " + gCharName; tx(nl, 185 - textWidth(nl, 13) / kx / 2, 300, 13, 1, 1, 1);
                    static std::string dk; static int dlv = 1; static Tex dt0; if (dk != pickedDungeon) { dk = pickedDungeon; dlv = 1; if (FILE* f = fopen((gRoot + "/stages/dungeons.txt").c_str(), "r")) { char l[2048]; while (fgets(l, sizeof l, f)) { if (!dk.empty() && strstr(l, (" " + dk).c_str())) { if (const char* q = strstr(l, " lv=")) dlv = atoi(q + 4); } } fclose(f); } }
                    { auto di = dungIds.find(pickedDungeon); if (di != dungIds.end()) tx(dungName[di->second], 726, 114, 14, 1, 1, 1); } tx("Nível recomendado: " + std::to_string(dlv), 726, 135, 13, 1, 0.9f, 0.5f); tx(uiVar["diff"] == 2 ? "Dificuldade: Expert" : uiVar["diff"] == 1 ? "Dificuldade: Difícil" : "Dificuldade: Normal", 726, 165, 13, 0.8f, 0.9f, 1); tx("Jogo offline: 1 jogador", 726, 195, 13, 0.7f, 0.75f, 0.85f);
                    int ln = 0; for (auto& m : missionDb) if (misState[m.id] == 1 && ln < 4) { std::string q = m.name + "  " + std::to_string(misProg[m.id]) + "/" + std::to_string(m.need); while (textWidth(q, 11) > 165) popCh(q); tx(q, 726, 528 + 24 * ln++, 11, 1, 0.95f, 0.8f); }
                    if (!ln) tx("Nenhuma missão ativa", 726, 528, 11, 0.7f, 0.75f, 0.85f); }
                if (name == "loja") for (size_t i = 0; i < gCart.size() && i < 11; i++) drawIcon(gCart[i], 19 + 57 * i, 653, 54, 54); }
            for (auto& e : sc.eqs) drawIcon(uiCell(sc, e.first), e.second.second[0], e.second.second[1], e.second.second[2], e.second.second[3]);
            if (SU.owns(name)) for (auto& ic : SU.icons()) drawIcon(ic.id, ic.x, ic.y, ic.w, ic.h);
            if (!sc.grids.empty() || !sc.eqs.empty()) { uiNum["gp"] = gpCoins; uiNum["stat_atk"] = (int)equipStat(&ItemDef::atk); uiNum["stat_def"] = (int)equipStat(&ItemDef::def); uiNum["stat_hp"] = (int)equipStat(&ItemDef::hp);
                int fi = uiCell(sc, fb); const char* ks[] = {"item_atk", "item_def", "item_hp", "item_lv", "item_preco"}; for (auto k : ks) uiNum.erase(k);
                if (fi && itemDb.count(fi)) { auto& d = itemDb[fi]; uiNum["item_atk"] = (int)d.atk; uiNum["item_def"] = (int)d.def; uiNum["item_hp"] = (int)d.hp; uiNum["item_lv"] = (int)d.lv; uiNum["item_preco"] = (int)d.price; } }
            for (auto& s : sc.sliders) { float v = s.var == "bgm" ? volBgm : volSfx; RtImg im; im.t = s.t; im.u = s.u; im.v = s.v; im.w = s.kw; im.h = s.kh;
                im.x = s.x + v * (s.w - s.kw); im.y = s.y + (s.h - s.kh) / 2; im.sw = s.kw; im.sh = s.kh; if (im.t.id) drawRt(im);
                if (fb == "sl_" + s.var) { float kx = W / 1024.f, ky = H / 768.f; rect(s.x * kx, H - (s.y + s.h + 3) * ky, s.w * kx, 2, 1, 0.85f, 0.3f); } }
            for (auto& e : sc.labels) if (name != "titulo" || !gKbd) drawRt(e); else {   // arte diz "Pressione A": no teclado mostra a tecla
                std::string q = "Pressione " + actLabel(B_OK); float kx = W / 1024.f, ky = H / 768.f; drawText(q, (e.x + e.sw / 2) * kx - textWidth(q, 12) / 2, H - (e.y + e.sh / 2) * ky - 4, 12, 1, 1, 1); }
            if (name == "loading_dungeon") { auto di = dungIds.find(pickedDungeon); if (di != dungIds.end()) { const std::string& q = dungName[di->second]; float w = fmaxf(360, textWidth(q, 22) + 34); rect(0, 296, w, 72, 0.05f, 0.09f, 0.2f, 1); rect(0, 366, w, 2, 1, 0.82f, 0.3f); rect(0, 296, w, 2, 1, 0.82f, 0.3f); drawText(q, 18, 332, 22, 1, 0.95f, 0.75f); drawText(uiVar["diff"] == 2 ? "Expert" : uiVar["diff"] == 1 ? "Difícil" : "Normal", 18, 308, 14, 0.75f, 0.85f, 1); }
                const std::string T[9] = {"Baixo desce da plataforma.", "Baixo + " + actLabel(B_ITEM) + " troca a poção; " + actLabel(B_ITEM) + " usa.", "Aprenda golpes na Árvore de Talentos (" + actLabel(B_L1) + " na sala).", "Baixo + botão de especial liga os buffs aprendidos.", "Caiu? Aperte ataque para levantar golpeando.", gKbd ? "Toque duas vezes na direção para correr." : "Analógico direito na fase abre a roda de skills e itens.", "Cartas encaixadas somam atributos ao equipamento.", "Missões de personagem liberam novos heróis.", actLabel(B_CFG) + " abre a configuração dos botões."}; static int ti = SDL_GetTicks() % 9; static float lt = 0; if (t < lt) ti = (ti + 1) % 9; lt = t; drawText(T[ti], 215, 40, textWidth(T[ti], 13) > 245 ? 13 * 245 / textWidth(T[ti], 13) : 13, 1, 1, 1); beginFlat(); }
            if (name == "resultado_dungeon") uiStr.erase("gp");
            for (auto& f : sc.fields) { if (name == "loading_dungeon") break; if (name == "cartas_livro" && f.first == "card_info") continue; auto v = uiStr.find(f.first); std::pair<const std::string, std::string> nv(f.first, sc.classic && uiNum.count(f.first) ? dots(uiNum[f.first]) : ""); if (v == uiStr.end() && nv.second.empty()) continue; float kx = W / 1024.f, ky = H / 768.f, lh = fminf(f.second[3], 26), px = fmaxf(9.5f, lh * 0.72f * ky), yy = f.second[1];
                std::istringstream ls(v == uiStr.end() ? nv.second : v->second); std::string tx, w0;   // quebra por linha e por palavra dentro do campo
                while (std::getline(ls, tx)) { bool multi = f.second[3] >= 2 * lh; std::istringstream ws(tx); std::string cur, w;
                    auto put = [&](std::string q) { float mw = f.second[2] * kx - 6, p2 = px, tw = textWidth(q, px); if (tw > mw && tw > 1) p2 = fmaxf(px * 0.68f, px * mw / tw); /* encolhe antes de cortar */ while (q.size() > 3 && textWidth(q, p2) > mw + 1) popCh(q); if (yy + lh <= f.second[1] + f.second[3] + 2) drawText(q, f.second[0] * kx + 4, H - (yy + lh * 0.78f) * ky, p2, 1, 0.95f, 0.8f); yy += lh * 0.86f; };
                    if (!multi) { put(tx); continue; }
                    while (ws >> w) { std::string n = cur.empty() ? w : cur + " " + w; if (!cur.empty() && textWidth(n, px) > f.second[2] * kx - 6) { put(cur); cur = w; } else cur = n; } put(cur); } }
            if (name == "inventario" && !sc.classic) { char cb[64]; snprintf(cb, sizeof cb, "VP: %d", cashCoins); drawText(cb, W * 0.36f, H * 0.83f, 16, 1, 0.85f, 0.3f);
                int fi = uiCell(sc, fb); if (fi && itemDb.count(fi)) { auto& d = itemDb[fi]; std::string t = pretty(d.name) + (d.slot == "pet" ? "  (pet)" : d.slot == "coordi" ? (coordiWorn[d.ch] == d.id ? "  (vestido)" : d.ch == curCharId() ? "  (vestir: A)" : "  (outro personagem)") : ""); drawText(t, W * 0.36f, H * 0.79f, 14); } }
            if (name == "resultado_dungeon") {
                float kx = W / 1024.f, ky = H / 768.f; static Tex dg = loadTex(gRoot + "/ui/dungeon_n_00.tex");
                for (int i = 0; i <= gRes.diff && i < 3 && dg.id; i++) { static const float sx[3] = {552, 595, 636}; quadUV(dg.id, sx[i] * kx, H - 237 * ky, 34 * kx, 33 * ky, 442.f / 512, 328.f / 512, 34.f / 512, 33.f / 512); }
                auto tm = [&](int v, float yy) { if (v <= 0) return; char a[16], b[8]; snprintf(a, sizeof a, "%d", v / 60); snprintf(b, sizeof b, "%02d", v % 60); float y = H - yy * ky; drawText(a, 648 * kx - textWidth(a, 18), y, 18, 1, 0.85f, 0.2f); drawText(b, 667 * kx, y, 18, 1, 0.85f, 0.2f); };
                tm(gRes.time, 296); tm(gRes.best, 336); static const char* rk[] = {"F", "E", "D", "C", "B", "A", "S", "SS"};   // [ritmo]
                if (gRes.rank >= 0) drawText(rk[gRes.rank], 652 * kx, H - 395 * ky, 19, 1, 0.75f, 0.2f); if (gRes.bestRank >= 0) drawText(rk[gRes.bestRank], 652 * kx, H - 434 * ky, 19, 1, 0.75f, 0.2f);
                if (lastCash > 0) { char cb[64]; snprintf(cb, sizeof cb, "VP +%d", lastCash); drawText(cb, 500 * kx, H - 605 * ky, 15, 0.6f, 0.95f, 1); } }
            if (name == "resultado_dungeon") { uiNum.erase("tempo_clear"); if (const char* r = getenv("GCTEST_MENUKEYS")) { (void)r; if (!gRes.time) { gRes = {71, 64, 5, 6, 1}; lastCash = 420; uiNum["pontos"] = 7182; uiNum["exp"] = 255; uiNum["gp"] = 1625; } } }
            if (uiFont && !sc.classic) for (auto& f : sc.fields) { auto v = uiNum.find(f.first); if (v == uiNum.end()) continue;
                float kx = W / 1024.f, ky = H / 768.f; drawNumber(*uiFont, v->second, (f.second[0] + f.second[2] / 2) * kx, H - (f.second[1] + f.second[3] * 0.85f) * ky, 0.9f, 1); }
            if (name.rfind("mapa", 0) == 0) { const char* an[2] = {"dun_especial", "dun_loja"}; const char* tn[2] = {"Missão Especial", "Loja Heróica"}; for (int i = 0; i < 2; i++) { Tex a = nui::art(an[i]); float x = 560 + 52 * i; if (a.id) quadUV(a.id, x - 21, H - 97, 42, 36, 0, 0, 1, 0.85f); std::string kn = i ? btnName(7) : actLabel(B_X); for (int o = 0; o < 4; o++) drawText(tn[i], x - textWidth(tn[i], 9.5f) / 2 + (o & 1 ? 1 : -1), H - 110 + (o & 2 ? 1 : -1), 9.5f, 0, 0, 0); drawText(tn[i], x - textWidth(tn[i], 9.5f) / 2, H - 110, 9.5f, 1, 1, 1); rect(x + 9, H - 70, textWidth(kn, 11) + 6, 14, 0, 0, 0, 0.8f); drawText(kn, x + 12, H - 67, 11, 1, 0.85f, 0.3f); beginFlat(); } }
            if (name.rfind("mapa", 0) == 0) for (auto& o : sc.on) for (auto& a : o.second) if (o.first[0] != '_' && ((a.rfind("pick_dungeon ", 0) == 0 && !dungOpen(a.substr(13))) || (o.first.rfind("cont_", 0) == 0 && a.rfind("goto mapa_", 0) == 0 && !contOpen(a.substr(5))))) { float r[4]; if (rectOf(o.first, r)) padlock((r[0] + r[2]) / 2 * W / 1024.f, H - (r[1] + r[3]) / 2 * H / 768.f); }
            if (nf) { float r[4]; std::string cf = sc.focus[focus]; if (rectOf(cf, r)) {   // moldura do foco (sempre visivel no controle)
                float kx = W / 1024.f, ky = H / 768.f, x0 = r[0] * kx - 1, x1 = r[2] * kx + 1, y1 = H - r[1] * ky + 1, y0 = H - r[3] * ky - 1, pu = 0.65f + 0.35f * sinf(t * 7);
                for (int k = 0; k < 2; k++) { float cr = k ? 1.f : 0.f, cg = k ? 0.85f : 0.f, cb = k ? 0.25f : 0.f, al = k ? pu : 0.7f, o = k ? 0.f : 1.f, th = 2;
                    rect(x0 - o, y0 - o, x1 - x0 + 2 * o, th, cr, cg, cb, al); rect(x0 - o, y1 - th + o, x1 - x0 + 2 * o, th, cr, cg, cb, al); rect(x0 - o, y0 - o, th, y1 - y0 + 2 * o, cr, cg, cb, al); rect(x1 - th + o, y0 - o, th, y1 - y0 + 2 * o, cr, cg, cb, al); } } }
            if (name == "sistemas") { float r[4]; if (rectOf("sys18", r)) { float kx = W / 1024.f, ky = H / 768.f; rect(r[0] * kx, H - r[3] * ky, (r[2] - r[0]) * kx, (r[3] - r[1]) * ky, 0.16f, 0.27f, 0.42f, 0.9f); const char* q = "Coleção de Heróis"; drawText(q, (r[0] + r[2]) / 2 * kx - textWidth(q, 12) / 2, H - r[3] * ky + 7, 12, 1, 1, 1); beginFlat(); } }
            if (name == "colecao_herois" || name == "colecao_conquista") {
                float kx = W / 1024.f, ky = H / 768.f; auto tx = [&](const std::string& q, float x, float y, float px, float r, float g, float b) { drawText(q, x * kx, H - y * ky, px, r, g, b); }; auto bx = [&](float x, float y, float w, float h, float r, float g, float b, float a) { beginFlat(); rect(x * kx, H - (y + h) * ky, w * kx, h * ky, r, g, b, a); };
                auto lvOf = [](int c) { return !owned(c) ? 0 : c == gActive ? plLevel : charProg[c].lv; }; auto lines = [&](const std::string& q, float x, float y, float px, float r, float g, float b) { std::istringstream is(q); std::string l; while (std::getline(is, l)) { tx(l, x, y, px, r, g, b); y += px * 1.6f + 3; } return y; };
                auto face = [&](int c, float x, float y, float z, float a) { auto sc2 = screens.find("selecao_personagem"); if (sc2 == screens.end()) return; for (auto& p : sc2->second.parts) if (p.btn == "char" + std::to_string(c) && p.has[0]) { beginFlat(); quadUV(p.t[0].id, x * kx, H - (y + z) * ky, z * kx, z * ky, p.uv[0][0] / p.t[0].w, p.uv[0][1] / p.t[0].h, p.uv[0][2] / p.t[0].w, p.uv[0][3] / p.t[0].h, a); } };
                std::string tt = "Coleção de Heróis de Vermécia"; tx(tt, 512 - textWidth(tt, 17) / kx / 2, 72, 17, 1, 1, 1); for (int k = 0; k < 2; k++) { bool on = (name == "colecao_conquista") == (k == 1); bx(110 + 156 * k, 106, 150, 32, on ? 0.75f : 0.13f, on ? 0.12f : 0.2f, on ? 0.12f : 0.33f, 0.95f); std::string q = k ? "Conquista" : "Herói"; tx(q, 185 + 156 * k - textWidth(q, 12) / kx / 2, 128, 12, 1, 1, 1); }
                std::string cf = sc.focus.empty() ? "" : sc.focus[focus];
                if (name == "colecao_herois") { static int sel = 0; if (!cf.compare(0, 2, "hc")) sel = atoi(cf.c_str() + 2);
                    for (int c = 0; c < 20; c++) { float x = 112 + 146 * (c % 4), y = 180 + 97 * (c / 4); bool own = owned(c); bx(x, y, 140, 92, own ? 0.12f : 0.05f, own ? 0.2f : 0.07f, own ? 0.34f : 0.12f, 0.92f); face(c, x + 4, y + 4, 54, own ? 1 : 0.35f); tx(CHAR_NAME[c], x + 63, y + 24, 11, 1, 1, own ? 0.8f : 1); tx(own ? "Nv." + std::to_string(lvOf(c)) : std::string("Bloqueado"), x + 63, y + 48, 10, 0.6f, 0.8f, 0.95f);
                        for (int j = 0; j < 4; j++) { if (!*jobName(c, j)) continue; bool has = own && jobsOf(c) >= j; bx(x + 5 + 33 * j, y + 66, 30, 20, has ? 0.95f : 0.2f, has ? 0.7f : 0.22f, has ? 0.2f : 0.28f, 1); tx(std::to_string(j + 1) + "ª", x + 12 + 33 * j, y + 82, 9, has ? 0.1f : 0.55f, has ? 0.08f : 0.55f, has ? 0.02f : 0.6f); } }
                    float y = 192; bx(702, 172, 208, 500, 0.04f, 0.07f, 0.13f, 0.9f); tx("Efeito de Coleção", 712, y, 12, 1, 0.85f, 0.35f); y += 24; herocoll::Bonus tb; for (auto& q : herocoll::total([](int c) { return owned(c) ? jobsOf(c) : -1; }, lvOf)) tb.push_back(q); y = tb.empty() ? y + 20 : lines(herocoll::text(tb), 712, y, 10, 1, 1, 1);
                    y = fmaxf(y + 8, 372); tx(CHAR_NAME[sel], 712, y, 12, 0.5f, 0.85f, 1); y += 22; for (int j = 0; j < 4; j++) { auto q = herocoll::cls.find(sel * 8 + j); if (q == herocoll::cls.end() || !*jobName(sel, j)) continue; bool has = owned(sel) && jobsOf(sel) >= j; std::string l = herocoll::text(q->second); for (auto& ch : l) if (ch == '\n') ch = '|'; size_t p; while ((p = l.find('|')) != std::string::npos) l.replace(p, 1, ", "); tx(jobName(sel, j), 712, y, 10, has ? 1 : 0.6f, has ? 0.8f : 0.6f, has ? 0.3f : 0.65f); y += 17; while (textWidth(l, 9) > 196 * kx) popCh(l); tx(l, 712, y, 9, 0.85f, 0.88f, 0.95f); y += 21; }
                    y = 578; tx("Personagens no Nv.85", 712, y, 11, 1, 0.85f, 0.35f); y += 20; for (auto& q : herocoll::lv85) { std::string l = std::to_string(q.first) + ": " + herocoll::text(q.second); tx(l, 712, y, 9, 0.8f, 0.85f, 0.95f); y += 18; } }
                else { int np = std::max(1, (int)(herocoll::groups.size() + 7) / 8); for (int i = 0; i < 8; i++) { size_t g = herocoll::page * 8 + i; if (g >= herocoll::groups.size()) break; auto& G = herocoll::groups[g]; float y = 180 + 56 * i; int pr = herocoll::progress(G, lvOf); bool done = herocoll::claimed.count(G.key) > 0;
                        bx(112, y, 792, 52, 0.08f, 0.14f, 0.25f, 0.92f); for (size_t k = 0; k < G.chars.size() && k < 6; k++) face(G.chars[k], 118 + 44 * k, y + 5, 42, owned(G.chars[k]) ? 1 : 0.35f); std::string gn = G.name; float gp = 11; while (gp > 8 && textWidth(gn, gp) > 240 * kx) gp -= 0.5f; tx(gn, 392, y + 21, gp, 1, 1, 1); float f = fminf(1, pr / fmaxf(1, G.goal)); bx(392, y + 30, 230, 14, 0.02f, 0.03f, 0.05f, 1); bx(394, y + 32, 226 * f, 10, 0.3f, 0.85f, 0.25f, 1); std::string pt = std::to_string(std::min(pr, G.goal)) + "/" + std::to_string(G.goal); tx(pt, 507 - textWidth(pt, 9) / kx / 2, y + 42, 9, 1, 1, 1);
                        tx(dots(G.gp) + " GP", 640, y + 21, 10, 0.55f, 0.85f, 1); tx(dots(G.vp) + " VP", 640, y + 42, 10, 1, 0.8f, 0.3f); tx(done ? "Concluída" : "Em progresso", 790, y + 32, 11, done ? 0.4f : 0.75f, done ? 1 : 0.8f, done ? 0.5f : 0.9f); }
                    for (int k = 0; k < 2; k++) { bx(400 + 120 * k, 634, 100, 28, 0.16f, 0.27f, 0.42f, 1); tx(k ? "Próxima" : "Anterior", 418 + 120 * k, 653, 11, 1, 1, 1); } tx(std::to_string(herocoll::page + 1) + "/" + std::to_string(np), 640, 653, 11, 1, 1, 1); }
                beginFlat(); if (nf) { float r[4]; if (rectOf(cf, r)) { float x0 = r[0] * kx, x1 = r[2] * kx, y1 = H - r[1] * ky, y0 = H - r[3] * ky; rect(x0, y0, x1 - x0, 2, 1, 0.85f, 0.25f); rect(x0, y1 - 2, x1 - x0, 2, 1, 0.85f, 0.25f); rect(x0, y0, 2, y1 - y0, 1, 0.85f, 0.25f); rect(x1 - 2, y0, 2, y1 - y0, 1, 0.85f, 0.25f); } } }
            if (modal) glViewport(0, 0, W, H);
            if (name == "selecao_personagem") {   // painel de informacoes a direita do personagem
                for (int c = 0; c < 20; c++) { float r[4]; if (charProg.empty() || owned(c) || !rectOf("char" + std::to_string(c), r)) continue; float kx = W / 1024.f, ky = H / 768.f; rect(r[0] * kx, H - r[3] * ky, (r[2] - r[0]) * kx, (r[3] - r[1]) * ky, 0.02f, 0.03f, 0.06f, uiVar["char"] == c ? 0.35f : 0.68f); }   // bloqueados
                int cc = uiVar["char"], jobs = 1; while (jobs < 4 && jobStart.count(cc * 8 + jobs)) jobs++; float at = equipStat(&ItemDef::atk), df = equipStat(&ItemDef::def), hp = equipStat(&ItemDef::hp); char b[64]; float y = 305, x = 345;
                auto row = [&](const char* k, const std::string& v) { drawText(k, x, y, 14, 0.62f, 0.78f, 0.95f); drawText(v, x + 170 - textWidth(v, 15), y, 15, 1, 0.95f, 0.75f); y -= 22; };
                auto line = [&](std::string q, float px, float r, float g, float bl) { while (!q.empty()) { std::string l = q; while (textWidth(l, px) > 172) { size_t k = l.find_last_of(' '); if (k == std::string::npos || k == 0) { l.pop_back(); continue; } l = l.substr(0, k); } drawText(l, x, y, px, r, g, bl); y -= px + 3; q = q.size() > l.size() ? q.substr(l.size() + (q[l.size()] == ' ')) : ""; } };
                if (owned(cc)) { row("Classe", jobName(cc, uiVar["job"])); snprintf(b, sizeof b, "%d de %d", jobsOf(cc) + 1, jobs); row("Liberadas", b); row("Nível", std::to_string(plLevel)); row("Ataque total", dots((long)(at + 1.5f * df + hp)));
                    auto js = jobStart.find(cc * 8 + jobsOf(cc) + 1); if (js != jobStart.end()) { line(std::string("Próxima classe: ") + jobName(cc, jobsOf(cc) + 1), 13, 1, 0.8f, 0.35f);
                        if (plLevel < js->second.first) line("Missão liberada no nível " + std::to_string(js->second.first), 12, 0.75f, 0.8f, 0.9f); else if (const MissionDef* m = chainStep(js->second.second)) line(misState[m->id] == 1 ? misGoal(*m) + " " + misProgTxt(*m) : std::string("Aceite na tela Missões"), 12, 0.75f, 0.8f, 0.9f); } }
                else if (charProg.empty()) { line("Escolha seu primeiro personagem", 16, 1, 0.85f, 0.3f); y -= 6; line("Os outros são liberados por missões ou com VP. Cada um tem nível, classe e equipamento próprios.", 13, 0.8f, 0.86f, 0.95f); }
                else { line("BLOQUEADO", 17, 1, 0.5f, 0.4f); y -= 4; if (const MissionDef* m = chainStep(charStart.count(cc) ? charStart[cc] : 0)) { line("Missão: " + misGoal(*m), 13, 0.9f, 0.92f, 1); line(misState[m->id] == 1 ? "Progresso: " + misProgTxt(*m) : actLabel(B_OK) + ": aceitar missão", 13, 1, 0.9f, 0.5f); } else line("Sem missão nesta versão", 13, 0.8f, 0.86f, 0.95f);
                    y -= 4; line(actLabel(B_X) + ": liberar por " + dots(GEM_VP) + " VP", 13, 0.6f, 1, 0.7f); line("Você tem " + dots(cashCoins) + " VP", 12, 0.75f, 0.8f, 0.9f); } }
            if (!sc.on.count("_auto")) {   // barra de dicas com os botoes do R36S (nomes conforme os binds)
                bool tabs = false; for (auto& f : sc.focus) if (f.rfind("tab_", 0) == 0 || f.rfind("itab_", 0) == 0 || f.rfind("mtab_", 0) == 0) tabs = true; bool pages = name == "loja" || (sc.on.count("_prev") && sc.on.count("_next"));
                const std::string lr = actLabel(B_L1) + "/" + actLabel(B_R1); std::string h = actLabel(B_OK) + (name == "inventario" ? ": usar/equipar" : name == "loja" ? ": pôr no carrinho" : ": confirmar") + "   " + actLabel(B_BACK) + ": voltar";
                if (sc.on.count("_sell")) h += std::string("   ") + actLabel(B_X) + (name == "loja" ? ": comprar carrinho" : ": vender"); if (name == "selecao_personagem") h += "   " + lr + ": classe" + (charProg.empty() ? "" : std::string("   ") + actLabel(B_X) + ": liberar com VP"); else if (name == "mapa_mundi") h += std::string("   ") + actLabel(B_X) + ": heroicas"; else if (tabs) h += "   " + lr + ": aba"; if (pages) h += tabs ? (gKbd ? "   Home/End: página" : "   L2/R2: página") : "   " + lr + ": página";
                if (name == "sala_dungeon") h += "   " + actLabel(B_MENU) + ": iniciar"; else if (sc.on.count("bar_menu")) h += "   " + actLabel(B_ESC) + ": menu"; h += "   " + actLabel(B_CFG) + ": opções do port"; std::string it; int fi = uiCell(sc, sc.focus.empty() ? "" : sc.focus[focus]); if (name == "cartas_livro" && uiStr.count("card_info")) it = uiStr["card_info"]; else if (fi && itemDb.count(fi)) { it = pretty(itemDb[fi].name); if (name == "loja" || name == "inventario") it += "  -  " + dots((long)itemDb[fi].price) + (isCashItem(itemDb[fi]) ? " VP" : " GP"); } else if (name == "skilltree" && uiStr.count("sk_nome")) it = uiStr["sk_nome"];
                if (!sc.bars.empty()) { rect(0, H - 15, W, 15, 0.03f, 0.05f, 0.1f, 1); drawText(h, 6, H - 12, 12, 0.85f, 0.9f, 1); it.clear(); h.clear(); }
                float bh = it.empty() ? 17 : 35; if (!h.empty()) rect(0, 0, W, bh, 0, 0, 0, 0.78f); drawText(h, (W - textWidth(h, 13)) / 2, 4, 13, 0.85f, 0.9f, 1); if (!it.empty()) drawText(it, (W - textWidth(it, 16)) / 2, 20, 16, 1, 0.9f, 0.5f); }
            if (!modal && !acts.empty()) captureBack();
            if (gCurVis > 0) { float cx = gScrX * W / 1024.f, cy = H - gScrY * H / 768.f;   // seta do cursor: contorno e depois miolo
                for (int r = 0; r < 16; r++) rect(cx - 1, cy - r, (16 - r) * 0.8f + 3, 2, 0, 0, 0);
                for (int r = 1; r < 14; r++) rect(cx + 1, cy - r, (14 - r) * 0.8f, 1, 1, 1, 1); }
            ufx::overlay(dt); drawToast(dt); keyShot();   // [menus]
            if (const char* shot = getenv("GCTEST_MENUSHOT")) if (t > 0.6f && !shotDone[name]) { shotDone[name] = 1;
                std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                if (FILE* sf = fopen((std::string(shot) + name + ".ppm").c_str(), "wb")) { fprintf(sf, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, sf); fclose(sf); } }
            texFrame(); present(win);
        }
        if (modal) ufx::closed();   // [menus]
        std::string next; if (nf) { focusMem[name] = sc.focus[focus]; if (sc.focus[focus].rfind("inv", 0) == 0) focusMem["inv@cel"] = sc.focus[focus]; }
        for (auto& a : acts) {
            std::istringstream is(a); std::string op, arg; is >> op >> arg;
            if (SU.owns(name)) { size_t sp = a.find(' ');
                if (SU.action(op, sp == std::string::npos ? "" : a.substr(sp + 1))) {
                    if (!SU.gotoScreen.empty()) { next = SU.gotoScreen; SU.gotoScreen.clear(); }
                    if (!SU.pickedDungeon.empty()) { pickedDungeon = SU.pickedDungeon; SU.pickedDungeon.clear(); }
                    if (SU.cancel) { SU.cancel = false; break; }
                    continue; } }
            if (op == "equip") { std::string fb = nf ? sc.focus[focus] : "";
                if (fb.rfind("eq", 0) == 0) { int i = atoi(fb.c_str() + 2); if (i < N_EQ && equipped[i]) { inventory.push_back(equipped[i]); equipped[i] = 0; gReloadChar = true; sfx("item_use"); } }
                else { size_t ii = (size_t)invIndex(sc, atoi(fb.c_str() + 3)); if (ii < inventory.size() && itemDb.count(inventory[ii])) { const ItemDef& d = itemDb[inventory[ii]];
                        if (skillfx::isPetItem(d.id)) { auto r = skillfx::petUseItem(d.id, activePet);
                            static const char* why[] = {"", "", "Equipe um pet primeiro.", "O pet ainda não tem nível para esta evolução.", "Este pet não evolui.", "O pet já está satisfeito."};
                            if (r == skillfx::PET_OK) { inventory.erase(inventory.begin() + ii); sfx("item_use"); saveGame(); } else { toast(why[r]); sfx("ui_back"); } }
                        else if (petByItem.count(d.id)) { activePet = activePet == petByItem[d.id] ? 0 : petByItem[d.id]; sfx("item_use"); }
                        else if (d.slot == "coordi") { if (d.ch == curCharId()) { int& w = coordiWorn[d.ch]; w = w == d.id ? 0 : d.id; gReloadChar = true; sfx("item_use"); } }
                        else if (potionDb.count(d.id)) sfx("ui_back");   // pocao so se usa na fase
                        else if (itemlock::on(d.id) && d.slot == "consumivel") toast("Item trancado");   /* [telas] */ else if (d.slot == "consumivel") { inventory.erase(inventory.begin() + ii); sfx("item_use"); }
                        else { int slotI = -1; for (auto& e : sc.eqs) if (e.second.first == d.slot) { int k2 = atoi(e.first.c_str() + 2); if (slotI < 0 || !equipped[k2]) { slotI = k2; if (!equipped[k2]) break; } }
                            if (slotI >= 0) { int old = equipped[slotI]; equipped[slotI] = d.id; gReloadChar = true; inventory.erase(inventory.begin() + ii); if (old) inventory.push_back(old); sfx("item_use"); } } } }
                saveGame(); }
            else if (op == "inv_tab") { static const char* tb[] = {"all", "equip", "acc", "use", "pet", "etc", "rune", "coordi"}; for (int i = 0; i < 8; i++) if (arg == tb[i]) uiVar["inv_aba"] = i; invPage = 0; }
            else if (op == "mis_tab") { static const char* tb[] = {"all", "common", "char", "event"}; for (int i = 0; i < 4; i++) if (arg == tb[i]) uiVar["mis_aba"] = i; misPage = 0; }
            else if (op == "shop_top") { shopTop = arg == "itens" ? 0 : arg == "visual" ? 1 : arg == "gp" ? 2 : 3; SU.pointShop = shopTop == 3; if (SU.pointShop) SU.enter("loja"); shopCash = shopTop < 2; shopTab = "gp"; shopStock.clear(); shopPage = 0; }
            else if (op == "preview_clear") { gCart.clear(); if (!gPreview.empty()) { gPreview.clear(); gReloadChar = true; } }
            else if (op == "buy_cart") { bool any = false; for (size_t i = 0; i < gCart.size();) { int id = gCart[i]; bool cs = isCashItem(itemDb[id]); int& w = cs ? cashCoins : gpCoins; if (w >= itemDb[id].price) { w -= (int)itemDb[id].price; inventory.push_back(id); gCart.erase(gCart.begin() + i); any = true; SU.notify("BuyItem"); } else i++; }
                sfx(any ? "item_take" : "ui_back"); if (any) { if (gCart.empty() && !gPreview.empty()) { gPreview.clear(); gReloadChar = true; } saveGame(); } }
            else if (op == "buy" && sc.classic) { int id = nf ? uiCell(sc, sc.focus[focus]) : 0; if (!id || !itemDb.count(id)) continue; auto c = std::find(gCart.begin(), gCart.end(), id);   // A: poe/tira do carrinho e experimenta
                if (c != gCart.end() && (!potionDb.count(id) || gCart.size() >= 11)) { if (potionDb.count(id)) gCart.erase(std::remove(gCart.begin(), gCart.end(), id), gCart.end()); else gCart.erase(c); } else if (gCart.size() < 11 && !(isCashItem(itemDb[id]) && std::find(inventory.begin(), inventory.end(), id) != inventory.end())) gCart.push_back(id);
                gPreview = gCart; gReloadChar = true; sfx("ui_move"); }
            else if (op == "buy") { int id = nf ? uiCell(sc, sc.focus[focus]) : atoi(arg.c_str()); bool cashItem = itemDb.count(id) && isCashItem(itemDb[id]); int& wallet = cashItem ? cashCoins : gpCoins;
                if (cashItem && std::find(inventory.begin(), inventory.end(), id) != inventory.end()) id = 0;   // pet: uma unidade
                if (itemDb.count(id) && wallet >= itemDb[id].price) { wallet -= (int)itemDb[id].price; inventory.push_back(id); sfx("item_take"); saveGame(); } }
            else if (op == "sell") { std::string fb = nf ? sc.focus[focus] : ""; if (fb.rfind("inv", 0) != 0) fb = focusMem["inv@cel"]; if (fb.rfind("inv", 0) == 0) { size_t ii = (size_t)invIndex(sc, atoi(fb.c_str() + 3)); if (ii < inventory.size() && itemlock::on(inventory[ii])) toast("Item trancado");   /* [telas] */ else if (ii < inventory.size() && !(itemDb.count(inventory[ii]) && isCashItem(itemDb[inventory[ii]]))) { gpCoins += (int)(itemDb.count(inventory[ii]) ? itemDb[inventory[ii]].price / 4 : 0); inventory.erase(inventory.begin() + ii); SU.notify("SellItem"); sfx("item_take"); saveGame(); } } }
            else if (op == "hc_page") { herocoll::page = std::max(0, std::min((int)(herocoll::groups.size() + 7) / 8 - 1, herocoll::page + atoi(arg.c_str()))); sfx("ui_move"); }
            else if (op == "shop_tab") { if (arg == "money") shopCash = !shopCash; else { shopTab = arg; if (arg == "pet") shopCash = true; } shopStock.clear(); shopPage = 0; }
            else if (op == "shop_page") { int last = shopStock.empty() ? 0 : ((int)shopStock.size() - 1) / 12; shopPage = arg == "last" ? last : 0; }
            else if (op == "inv_page" && name == "loja") { int np = shopPage + atoi(arg.c_str()); if (np >= 0 && np * 12 < (int)shopStock.size()) shopPage = np; }
            else if (op == "inv_page") { int per = 14; auto g = sc.grids.find("inv"); if (g != sc.grids.end()) per = int(g->second[2] * g->second[3]);
                int np = invPage + atoi(arg.c_str()); if (np >= 0 && np * per < (int)invView().size() + (np == 0)) invPage = np; }
            else if (op == "learn") { auto L = charSkills(); std::string fb = nf ? sc.focus[focus] : ""; size_t k = skPage * 28 + atoi(fb.c_str() + 2);
                if (!arg.empty()) { for (size_t i = 0; i < L.size(); i++) if (L[i]->id == atoi(arg.c_str())) k = i; }
                if (k < L.size() && skillState(*L[k]) == 1) { learned.insert(L[k]->id); spSpent += L[k]->sp; SU.notify("SkillPoint"); gReloadChar = true; sfx("levelup"); saveGame(); } }
            else if (op == "skill_page") { int np = skPage + atoi(arg.c_str()); if (np >= 0 && np * 28 < (int)charSkills().size()) skPage = np; }
            else if (op == "mis_page") { int np = misPage + atoi(arg.c_str()); if (np >= 0 && np * 6 < (int)charMissions().size()) misPage = np; }
            else if (op == "accept" || op == "complete") { auto& L = charMissions(); std::string fb = nf ? sc.focus[focus] : ""; int row = fb.rfind("mis", 0) == 0 && isdigit((unsigned char)fb[3]) ? atoi(fb.c_str() + 3) : lastMisRow;
                size_t k = misPage * 6 + row; if (k < L.size()) { const MissionDef& m = *L[k];
                    if (op == "accept" && misState[m.id] == 1 && misProg[m.id] >= m.need) op = "complete";
                    if (op == "accept" && misState[m.id] == 0) { if (m.lv <= plLevel) { acceptMission(m.id); sfx("ui_ok"); saveGame(); } else toast("Precisa do nível " + std::to_string(m.lv)); }
                    else if (op == "complete" && misState[m.id] == 1 && misProg[m.id] >= m.need) { completeMission(m); sfx("stage_clear"); saveGame(); } } }
            else if (op == "select_char") { int nc = atoi(arg.c_str()); if (nc == uiVar["char"] && gCharAsked == nc) { if (enterChar()) { next = "mapa_mundi"; sfx("ui_ok"); } } else if (nc != uiVar["char"]) setChar(nc); gCharAsked = nc; }
            else if (op == "set_difficulty") uiVar["diff"] = atoi(arg.c_str());
            else if (op == "pick_dungeon") { if (!dungOpen(arg)) { toast(lockMsg(arg)); sfx("ui_back"); next.clear(); break; } pickedDungeon = arg; }
            else if (op == "start_dungeon") return "start_dungeon " + (arg.empty() ? pickedDungeon : arg);
            else if (op == "continue_game") return "continue";
            else if (op == "exit") return "exit";
            else if (op == "goto") { if (name == "selecao_personagem") { if (arg == "mapa_mundi" && !enterChar()) continue; if (arg != "mapa_mundi" && !owned(uiVar["char"]) && owned(gLastOwn)) setChar(gLastOwn); }
                if (!contOpen(arg)) { const char* dir = nullptr; for (const char* k : {"_next", "_prev"}) if (sc.on.count(k) && !sc.on[k].empty() && sc.on[k][0] == a) dir = k;   // L1/R1 pula os continentes fechados
                    if (dir) { for (int g = 0; g < 9 && !contOpen(arg); g++) { auto& so = screens[arg].on; auto q = so.find(dir); if (q == so.end()) q = so.find(dir + 1); if (q == so.end() || q->second.empty()) break; arg = q->second[0].substr(5); } if (arg == name) { sfx("ui_back"); continue; } }
                    else { toast(contMsg(arg)); sfx("ui_back"); continue; } }
                next = arg; }
            else if (op == "back") { if (name == "selecao_personagem" && !owned(uiVar["char"]) && owned(gLastOwn)) setChar(gLastOwn); if (stack.empty()) return "back"; next = stack.back(); stack.pop_back(); next = "<" + next; }
        }
        if (next.empty()) continue;   // so mudou estado: redesenha a mesma tela
        if (next[0] == '<') name = next.substr(1); else { stack.push_back(name); name = next; }
    }
    return "exit";
}

struct Plat { float x1, y1, x2, y2; bool solid; };
struct Pad { float x, y, v; bool est = false; }; struct Warp { float x1, y1, x2, y2; bool est = false; };   // trampolins (JumpZone) e portas internas do estagio
struct Layer { Tex t; float x, y, w, h, sx, sy; bool fg = false; bool roof = false; /* [movimento] opaca na borda de cima: e fundo, pode continuar acima da sala */ };
static bool texRoof(const std::string& p) {   // [movimento] 1a linha util toda opaca (RGBA4444)
    unsigned char d[12]; FILE* f = fopen(p.c_str(), "rb"); if (!f) return false; bool ok = fread(d, 1, 12, f) == 12 && d[8] == 1; int w = d[4] | d[5] << 8, n = 0;
    if (ok && w > 0 && w <= 4096) { std::vector<uint8_t> r(w * 2); fseek(f, w * 2, SEEK_CUR); if (fread(r.data(), 2, w, f) == (size_t)w) for (int i = 0; i < w; i++) n += (r[i * 2] & 15) > 11; }
    fclose(f); return w > 0 && n * 10 >= w * 9; }
struct MonType { std::string name; Model model; float hp = 1000, atk = 100, speed = 100, range = 120, sight = 400, cooldown = 2, range2 = 0, exp = 0; float wpx = 70, hpx = 120; bool fly = false; int hits = 1; float fscale = 0, basePct = 0, defN = 0, defS = 0; bool exact = false; const float* ramp = nullptr;
    struct BAtk { std::string id; std::vector<FxBind> fx; Anim anim; float range, dmg, cooldown; bool proj; int hits; std::string summon; }; std::vector<BAtk> batk;
    aivm::MonsterInfo mi; aivm::AiProgram* ai = nullptr; std::string monDir, slug; std::map<std::string, Anim> aiAnims; };   // IA original (docs/ai.md)
enum State { S_IDLE, S_WALK, S_ATK, S_HIT, S_DIE, S_JUMP, S_DOWN, S_DASH, S_JREADY };
struct Ent {
    Model* model = nullptr; MonType* type = nullptr;
    float x = 0, y = 0, vx = 0, vy = 0, dir = 1; bool ground = false;
    float hp = 1, maxHp = 1; int state = S_IDLE, anim = A_IDLE; float animT = 0, stateT = 0, cool = 0, invul = 0, flash = 0;
    bool hitDone = false, dead = false, gone = false; int combo = 0; bool queued = false; float hpShow = 0; bool boss = false; int stunHits = 0; float hpHitT = 0, hpWas = -1; float armorT = 0; int hitMask = 0; float homeY = 0; int wave = 0; const Anim* atkAnim = nullptr; float atkDmg = 0; int atkHits = 1, hitsDone = 0; bool atkProj = false; std::string atkSummon; float atkRange = 0; const std::vector<FxBind>* atkFx = nullptr;
    bool looted = false, noticed = false; int dropGp = 0, dropItem = 0; std::shared_ptr<aivm::AiInstance> ai; const Anim* aiAnim = nullptr; float aiAcc = 0, aiSx = 0; bool aiFly = false, aiDie = false, heavy = false; int aiNoContact = 0;
    drp::Phys dp;   // [drops] item no chao
    int slot = -1;   // vaga do monstro nos gatilhos da sala
    bool gate = false; char inf = 0; float hpMark = 0;   // [modos] portao dimensional; 1 normal / 2 chefe do modo; vida ja contada na pontuacao
    const Anim* rootAn = nullptr; int rootFr = -1; int uid = 0; bool hid = false; int lv = 1; float fxDot = 0, fxDotT = 0; float safeX = 0, safeY = -1e9f;
};
static Ent* heroSeen(Ent& P) { static Ent d; if (!buffs::hidden()) { d.x = P.x; d.y = P.y; d.dir = P.dir; d.ground = true; return &P; } d.state = S_DIE; return &d; }   // escondido: a IA perde o alvo (fica a ultima posicao vista)
// root motion: o .frm guarda o avanco x de CADA frame (un. do modelo); soma na posicao do ator
static void applyRoot(Ent& e, const Anim* an, int fr) {
    if (!an || an->rootX.empty() || !e.model) { e.rootAn = an; e.rootFr = -1; return; }
    fr = std::min(fr, an->nframes - 1); if (an != e.rootAn || fr < e.rootFr) e.rootFr = -1;
    float d = 0; for (int f = e.rootFr + 1; f <= fr; f++) d += an->rootX[f]; e.rootAn = an; e.rootFr = fr; e.x += d * e.model->scale * e.dir;   // un. do MODELO por frame (jogador 0.35): bate com a arrancada do Uno no video
}
#include "estados.h"   // [cobertura]
// movimento do personagem (converted/moves/<id>[_<job>].txt)
static float kv(const char* l, const char* k, float d);
static struct MoveDef { float jumpY = 0, runJumpY = 0, runJumpX = 0, dashJumpY = 0, dashJumpX = 0, dblY = 0, dblX = 0; int readyF = 5, fallF = 0, runLoop = 0, walkLoop = 0, dashRun = 0, jdRun = 0; float jdVx = 0; std::string aDash, aRun, aReady, aDbl, aBrake, aJDash; int apex = 20, nextCnt = 0; bool critDash = false;   // [cobertura]
    std::map<std::string, std::string> face; struct FM { int anim, f0, f1; std::string id; }; std::vector<FM> fmap; float wb[3] = {0, 0, 0}, we[3] = {0, 0, 0}; int wbone = -1, slashRow = 0; std::string slashTex; std::map<int, std::pair<int, int>> trail, trailL; int wboneL = -1; float lb[3] = {0, 0, 0}, le[3] = {0, 0, 0}; bool hasL = false; bool ok = false; } MV;
static std::string loadWin(const std::string& root, int cid, int job) {   // pose de vitoria (tools/win_export.py)
    FILE* f = fopen((root + "/moves/" + std::to_string(cid < 0 ? 0 : cid) + (job > 0 ? "_" + std::to_string(job) : "") + "_win.txt").c_str(), "r"); if (!f) return "";
    char l[512], n[256]; std::string an; while (fgets(l, sizeof l, f)) if (sscanf(l, "anim %255s", n) == 1) an = n; fclose(f); return an; }
static std::string loadPortal(const std::string& root, int cid, int job) {   // pose de entrar no portal (tools/portal_export.py)
    FILE* f = fopen((root + "/moves/" + std::to_string(cid < 0 ? 0 : cid) + (job > 0 ? "_" + std::to_string(job) : "") + "_portal.txt").c_str(), "r"); if (!f) return "";
    char l[512], n[256]; std::string an; while (fgets(l, sizeof l, f)) if (sscanf(l, "anim %255s", n) == 1) an = n; fclose(f); return an; }
static std::string loadWake(const std::string& root, int cid, int job) {   // golpe ao levantar (campo WAKE do personagem); devolve o arquivo da animacao
    FILE* f = fopen((root + "/moves/" + std::to_string(cid < 0 ? 0 : cid) + (job > 0 ? "_" + std::to_string(job) : "") + "_wake.txt").c_str(), "r"); if (!f) return "";
    char l[2048]; std::string an;
    while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string k, n; is >> k >> n;
        if (k == "anim") an = n;
        else if (k == "hit") { std::string rs; HitBox h{}; is >> h.f0 >> h.f1 >> h.x >> h.y >> h.w >> h.h >> h.dmg >> h.kx >> h.ky >> rs; if (is.fail()) continue; int sl = 0; if (is >> sl) h.slow = std::max(0, std::min(20, sl));
            h.react = rs == "heavy" ? 1 : rs == "down" ? 2 : rs == "launch" ? 3 : 0; HITS[K_WAKE].push_back(h); }
        else if (k == "invul" || k == "armor") { int a0 = 0, a1 = 0; is >> a0 >> a1; if (!is.fail()) (k == "invul" ? INVUL : ARMOR)[K_WAKE].push_back({a0, a1}); } }
    fclose(f); return an;
}
static int loopLen(int anim, int n) { int q = anim == A_RUN ? MV.runLoop : anim == A_WALK ? MV.walkLoop : 0; return q > 0 && q < n ? q : n; }   // ciclo real do motion; o resto e a freada
static void loadMoves(const std::string& root, int cid, int job, const std::string* animPath) {
    MV = MoveDef(); MV.apex = mov::apexFrame(cid, job); std::string fn = root + "/moves/" + std::to_string(cid) + (job ? "_" + std::to_string(job) : "") + ".txt"; FILE* f = fopen(fn.c_str(), "r"); if (!f && job) f = fopen((root + "/moves/" + std::to_string(cid) + ".txt").c_str(), "r"); if (!f) return;
    char l[4096]; std::map<std::string, std::vector<int>> midAnim; std::vector<std::array<std::string, 4>> fm; std::string readyMid; bool rf = false; MV.ok = true;
    while (fgets(l, sizeof l, f)) { std::istringstream is(l); std::string k, a, b; is >> k >> a >> b; auto sv = [&](const char* q) { char o[512] = ""; if (const char* p = strstr(l, q)) sscanf(p + strlen(q), "%511s", o); return std::string(o); };
        if (k == "speed") { MV.jumpY = kv(l, " jumpy=", 0); MV.runJumpY = kv(l, "runjumpy=", 0); MV.runJumpX = kv(l, "runjumpx=", 0); MV.dashJumpY = kv(l, "dashjumpy=", 0); MV.dashJumpX = kv(l, "dashjumpx=", 0); MV.dblY = kv(l, "dbljumpy=", 0); MV.dblX = kv(l, "dbljumpx=", 0); }
        else if (const char* q = strstr(l, "iNextAttackCount=")) MV.nextCnt = std::max(MV.nextCnt, atoi(q + 17)); else if (k == "runloop") MV.runLoop = atoi(a.c_str()); else if (k == "walkloop") MV.walkLoop = atoi(a.c_str()); else if (k == "dashrun") MV.dashRun = atoi(a.c_str()); else if (k == "jdashrun") MV.jdRun = atoi(a.c_str()); else if (k == "jdashvx") MV.jdVx = atof(a.c_str());   // [movimento]
       
        else if (k == "role" && b != "-1") { std::string an = sv(" anim="); if (a == "JUMP_DASH" && an == "-") MV.aJDash = "@"; { static std::string cr, da; if (a == "CRITICAL_ATK") cr = b; if (a == "DASH_ATK") da = b; MV.critDash = !cr.empty() && cr == da; } if (an == "-" || an.empty()) continue; if (a == "RUN") MV.aRun = an; else if (a == "DASH") MV.aDash = an; else if (a == "JUMP_READY") { MV.aReady = an; readyMid = b; } else if (a == "DOUBLE_JUMP") MV.aDbl = an; else if (a == "JUMP_DASH") MV.aJDash = an; }
        else if (k == "jump") MV.fallF = (int)kv(l, "fall_frame=", 0);
        else if (k == "motion") { std::string an = sv(" anim="); if (MV.aBrake.empty() && b == "cat=dash" && a.size() > 13 && a.find("_DASH_TO_WAIT") == a.size() - 13 && an != "-") MV.aBrake = an;
            for (int i = 0; i < A_COUNT; i++) if (!animPath[i].empty() && animPath[i] == an) midAnim[a].push_back(i); }
        else if (k == "ev" && a == readyMid && !rf && strstr(l, " pa jump")) { rf = true; const char* p = strstr(l, "fr==="); MV.readyF = p ? atoi(p + 5) : -1; }
        else if (k == "weapon") { if (const char* p = strstr(l, "leftbase=")) if (const char* q = strstr(l, "leftend=")) MV.hasL = sscanf(p + 9, "%f,%f,%f", MV.lb, MV.lb + 1, MV.lb + 2) == 3 && sscanf(q + 8, "%f,%f,%f", MV.le, MV.le + 1, MV.le + 2) == 3; if (const char* p = strstr(l, "base=")) sscanf(p + 5, "%f,%f,%f", MV.wb, MV.wb + 1, MV.wb + 2); if (const char* p = strstr(l, " end=")) sscanf(p + 5, "%f,%f,%f", MV.we, MV.we + 1, MV.we + 2); if (MV.wbone < 0) MV.wbone = 14; }
        else if (k == "weapon_bone") { MV.wbone = (int)kv(l, "iWeaponBoneIndex=", 14); MV.wboneL = (int)kv(l, "iLeftWeaponBoneIndex=", MV.wbone == 27 ? 28 : MV.wbone == 15 ? 16 : 11); }
        else if (k == "slash") { MV.slashTex = sv(" tex="); MV.slashRow = (int)kv(l, " row=", 0); }
        else if (k == "trail" || k == "trailL") { int i = nameIdx(ATK_NAME, K_COUNT, a); int f0 = 0, f1 = 0; if (i >= 0 && sscanf(l, "%*s %*s %d %d", &f0, &f1) == 2) (k == "trail" ? MV.trail : MV.trailL)[i] = {f0, f1}; }
        else if (k == "faceset") { std::string t = sv(" tex="); if (a != "FACE_LIFT_BIG_HEAD") MV.face[a.substr(10)] = root + "/moves/" + t; }
        else if (k == "facemap") { std::string c, d; is >> c >> d; if (d.size() > 10) fm.push_back({a, b, c, d.substr(10)}); } }
    fclose(f); for (auto& q : fm) for (int i : midAnim[q[0]]) MV.fmap.push_back({i, atoi(q[1].c_str()), atoi(q[2].c_str()), q[3]});
}
// expressao do rosto: troca a faixa do rosto no atlas do avatar
static void setFace(const std::string& id) {
    if (gFaceRow < 0 || id == gFaceCur || !gAvatarTex.id) return; auto it = MV.face.find(id); if (it == MV.face.end()) { if (id != "NORMAL") setFace("NORMAL"); return; }
    static std::map<std::string, std::vector<uint8_t>> cache; auto& d = cache[it->second]; if (d.empty()) { d = readFile(it->second); if (d.empty()) d.push_back(0); }
    gFaceCur = id; if (d.size() < 12 + 128 * 128 * 2 || memcmp(d.data(), "GCT1", 4) || d[8] != 1 || d[4] != 128 || d[6] != 128) return;
    glBindTexture(GL_TEXTURE_2D, gAvatarTex.id); glTexSubImage2D(GL_TEXTURE_2D, 0, 0, gFaceRow * 128, 128, 128, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, &d[12]);
}
struct Proj { float x, y, vx, dmg, life; };
struct FloatTx { float x, y, t; std::string s; int icon; };   // "EXP n" e moedas sobre a cabeca (letter.dds)
struct ChatLn { std::string who, item, tail; float t; };
struct DmgNum { float x, y, t; int v; bool in; int kind = 0; };   // kind: 0 normal 1 critico 2 costas 3 aereo (D_Text_*)

struct Stage {
    std::vector<Pad> pads; std::vector<Warp> warps;
    bool foes = false; std::string dir, next, name; float worldW = 960, worldH = 960, startX = 100, startY = 60, gateX = -1, gateY = 0, inX = -1, inY = 0, hscale = 1; std::map<int, std::string> bgm;
    std::vector<Layer> layers; std::vector<Plat> plats; std::vector<MonType*> types; std::vector<Ent> mobs, pending; bool boss = false;
    float playerHp = 5500, playerAtk = 639;
};
static std::map<std::string, MonType*> monCache; static std::map<std::string, std::pair<float, std::string>> gMonNames;   // fShadowRatio, nome
static aivm::DamageTable gDmgTab; static bool gDmgLoaded = false; static std::map<std::string, std::unique_ptr<aivm::AiProgram>> gAiProgs;
static bool gUseAi = !getenv("GCTEST_OLDAI");   // tipos por caminho de arquivo (reaproveita GPU entre estagios)

static float kv(const char* line, const char* key, float def) {
    const char* p = strstr(line, key); return p ? (float)atof(p + strlen(key)) : def;
}

static bool loadStage(Stage& S, const std::string& dir) {
    S = Stage(); S.dir = dir; S.name = dir.substr(dir.find_last_of('/') + 1);
    FILE* f = fopen((dir + "/stage.txt").c_str(), "r"); if (!f) { fprintf(stderr, "sem stage.txt em %s\n", dir.c_str()); return false; }
    char l[512], a[160], b[160], c[160], d[160], e[160];
    std::map<std::string, MonType*> byName;
    struct Sp { std::string n; float x, y, dir; int wave; bool boss; int lv; }; std::vector<Sp> spawns; std::vector<std::string> bossLines;
    std::vector<std::pair<std::string, std::pair<std::string, std::string>>> anims;   // monstro, tipo, arquivo
    std::vector<std::string> statLines;
    while (fgets(l, sizeof l, f)) {
        if (*l == '#' || sscanf(l, "%159s", a) != 1) continue;
        std::string k = a;
        if (k == "size") sscanf(l, "%*s %f %f", &S.worldW, &S.worldH);
        else if (k == "layer_hscale") sscanf(l, "%*s %f", &S.hscale);
        else if (k == "layer" || k == "fglayer") { Layer Ly{}; Ly.fg = k == "fglayer"; if (sscanf(l, "%*s %159s %f %f %f %f %f %f", b, &Ly.x, &Ly.y, &Ly.w, &Ly.h, &Ly.sx, &Ly.sy) >= 5) { Ly.t = loadTex(dir + "/" + b); if (Ly.t.id) { Ly.roof = !Ly.fg && Ly.sy < 0.9f && Ly.w >= 300 && texRoof(dir + "/" + b); S.layers.push_back(Ly); } } }
        else if (k == "platform") { Plat p{}; char ty[32] = "solido"; if (sscanf(l, "%*s %f %f %f %f %31s", &p.x1, &p.y1, &p.x2, &p.y2, ty) >= 4) { p.solid = !strcmp(ty, "solido"); if (p.x1 > p.x2) { std::swap(p.x1, p.x2); std::swap(p.y1, p.y2); } S.plats.push_back(p); } }
        else if (k == "spawn") { S.foes = true; float x, y; char side[16] = "right"; if (sscanf(l, "%*s %159s %f %f %15s", b, &x, &y, side) >= 3) spawns.push_back({b, x, y, strcmp(side, "left") ? 1.f : -1.f, (int)kv(l, "wave=", 0), kv(l, "boss=", 0) > 0, (int)kv(l, "lv=", 1)}); int pb = (int)kv(l, "prob=", 100); if (pb < 100 && rand() % 100 >= pb) spawns.pop_back(); }   // chance de nascer, dos dados da sala
        else if (k == "bossatk") bossLines.push_back(l);
        else if (k == "player_start") sscanf(l, "%*s %f %f", &S.startX, &S.startY);
        else if (k == "bgm") { int w = 0; if (sscanf(l, "%*s %d %159s", &w, b) == 2) S.bgm[w] = b; }
        else if (k == "jumpzone") { Pad z{}; if (sscanf(l, "%*s %f %f %f", &z.x, &z.y, &z.v) == 3) { z.est = strstr(l, " est") != nullptr; S.pads.push_back(z); } }
        else if (k == "warp") { Warp w{}; if (sscanf(l, "%*s %f %f %f %f", &w.x1, &w.y1, &w.x2, &w.y2) == 4) { w.est = strstr(l, " est") != nullptr; S.warps.push_back(w); } }
        else if (k == "gate") sscanf(l, "%*s %f %f", &S.gateX, &S.gateY);
        else if (k == "gatein") sscanf(l, "%*s %f %f", &S.inX, &S.inY);
        else if (k == "next") { if (sscanf(l, "%*s %159s", b) == 1) S.next = b; }
        else if (k == "boss") S.boss = true;
        else if (k == "stats") statLines.push_back(l);
        else if (k == "anim") { if (sscanf(l, "%*s %159s %159s %159s", b, c, d) == 3) anims.push_back({b, {c, d}}); }
        else if (k == "monster") {
            float sc = 1, wpx = 70, hpx = 120; e[0] = 0;
            int n = sscanf(l, "%*s %159s %159s %159s %159s %159s %f %f %f", b, c, d, e, a, &sc, &wpx, &hpx);
            if (n < 4) continue;
            std::string key = dir + "/" + c;
            MonType* T = new MonType(); T->name = b; T->wpx = wpx; T->hpx = hpx; T->fscale = sc;
            T->model.mesh = loadModel(dir + "/" + c); T->model.tex = loadTex(dir + "/" + d);
            T->model.anims[A_IDLE] = loadAnim(dir + "/" + e);
            if (n >= 5) T->model.anims[A_WALK] = loadAnim(dir + "/" + a);
            { std::string full = dir + "/" + c; size_t sl = full.find_last_of('/'); T->monDir = full.substr(0, sl); std::string slug = full.substr(sl + 1); slug = slug.substr(0, slug.rfind('.')); T->slug = slug;
              if (gUseAi && T->mi.load(T->monDir + "/" + slug + "_ai.txt") && !T->mi.ai.empty()) {
                  if (!gDmgLoaded) { gDmgLoaded = true; gDmgTab.load(T->monDir + "/ai/damage.txt"); }
                  auto& P = gAiProgs[T->mi.ai]; if (!P) { std::string err; P = aivm::AiProgram::load(T->monDir + "/ai/" + T->mi.ai + ".ai", &gDmgTab, &err); if (!P) fprintf(stderr, "ai %s: %s\n", T->mi.ai.c_str(), err.c_str()); }
                  T->ai = P.get(); } }
            byName[b] = T; S.types.push_back(T);
        }
    }
    fclose(f);
    for (auto& an : anims) { auto it = byName.find(an.first); if (it == byName.end()) continue;
        int id = an.second.first == "atk" ? A_ATK1 : an.second.first == "hit" ? A_HIT : an.second.first == "die" ? A_DIE : -1;
        if (id >= 0) it->second->model.anims[id] = loadAnim(dir + "/" + an.second.second); }
    for (auto& T : S.types) if (T->model.mesh.nidx) { fitModel(T->model, T->hpx, T->fscale > 0 ? T->fscale * MODEL_PX : 0); T->model.cx = T->model.cy = T->model.cz = 0; if (T->hpx < T->model.heightPx * 0.8f) T->hpx = T->model.heightPx * 0.8f; }   // origem do proprio modelo
    for (auto& sl : statLines) {
        char nm[64]; if (sscanf(sl.c_str(), "%*s %63s", nm) != 1) continue;
        if (!strcmp(nm, "player")) { S.playerHp = kv(sl.c_str(), "hp=", S.playerHp); S.playerAtk = kv(sl.c_str(), "atk=", S.playerAtk); WALK_SPEED = kv(sl.c_str(), "speed=", WALK_SPEED); RUN_SPEED = kv(sl.c_str(), "run=", RUN_SPEED); continue; }
        auto it = byName.find(nm); if (it == byName.end()) continue; MonType* T = it->second;
        T->hp = kv(sl.c_str(), "hp=", T->hp); T->atk = kv(sl.c_str(), "atk=", T->atk); if (hstat::mons.empty()) hstat::loadMons(T->monDir.empty() ? gRoot + "/stages/_mon/def.txt" : T->monDir + "/def.txt");
        { auto df = hstat::mons.find(T->name); if (df != hstat::mons.end()) { T->defN = df->second.n; T->defS = df->second.s; } float ap = hstat::monAp(T->name, (int)kv(sl.c_str(), "lv=", 0)); if (ap > 0 && T->atk > 0) { T->basePct = 100 * T->atk / ap; T->exact = true; } } T->speed = kv(sl.c_str(), "speed=", T->speed);
        T->range = kv(sl.c_str(), "range=", T->range); T->sight = kv(sl.c_str(), "sight=", T->sight);
        T->cooldown = kv(sl.c_str(), "cooldown=", T->cooldown); T->range2 = kv(sl.c_str(), "range2=", 0); T->exp = kv(sl.c_str(), "exp=", T->hp / 150.f);
        T->hits = std::max(1, (int)kv(sl.c_str(), "hits=", 1));
        T->fly = kv(sl.c_str(), "fly=", (T->name.find("harpy") != std::string::npos || T->name.find("bat") != std::string::npos) ? 1.f : 0.f) > 0;
    }
    for (auto& bl : bossLines) { char nm[96], id[96] = "", an[256] = "", sm[96] = "-"; if (sscanf(bl.c_str(), "%*s %95s", nm) != 1) continue;
        auto it = byName.find(nm); if (it == byName.end()) continue; MonType::BAtk A;
        if (const char* p = strstr(bl.c_str(), "id=")) sscanf(p + 3, "%95s", id); if (const char* p = strstr(bl.c_str(), "anim=")) sscanf(p + 5, "%255s", an); if (const char* p = strstr(bl.c_str(), "summon=")) sscanf(p + 7, "%95s", sm);
        A.id = id; A.anim = loadAnim(dir + "/" + an); A.range = kv(bl.c_str(), "range=", 200); A.dmg = kv(bl.c_str(), "dmg=", 100); A.cooldown = kv(bl.c_str(), "cooldown=", 2);
        { std::string tn = lower(nm); for (auto& fb : fxMonBind) { size_t c2 = fb.first.find(':'); std::string ai = fb.first.substr(0, c2);
            if (ai.size() >= 3 && tn.rfind(ai, 0) == 0 && fb.first.substr(c2 + 1) == lower(id)) { A.fx = fb.second; break; } } }
        A.proj = kv(bl.c_str(), "proj=", 0) > 0; A.hits = std::max(1, (int)kv(bl.c_str(), "hits=", 1)); A.summon = sm; if (A.anim.nframes) it->second->batk.push_back(A); }
    float lw = 0, lh = 0;
    for (auto& L : S.layers) { L.h *= S.hscale; lw = fmaxf(lw, L.x + L.w); lh = fmaxf(lh, L.y + L.h); }
    if (lw > 0) { S.worldW = lw; S.worldH = fmaxf(lh, (float)H); }
    if (S.gateX > S.worldW - 30) S.gateX = S.worldW - 30;
    auto toGround = [&](float& x, float& y) {   // gruda no chao mais proximo (alguns scripts dao pontos fora do mapa ou soltos no ar)
        float bd = 1e9f, bx = x, by = y;
        for (auto& p : S.plats) { float q = fminf(fmaxf(x, fminf(p.x1 + 10, p.x2)), fmaxf(p.x2 - 10, p.x1)), gy = p.y1 + (p.y2 - p.y1) * ((q - p.x1) / fmaxf(p.x2 - p.x1, 1));
            float d = fabsf(gy - y) + fabsf(q - x) * 2 + (gy > y + 30 ? 40 : 0); if (d < bd) { bd = d; bx = q; by = gy; } }
        x = bx; y = by; };
    if (S.gateX > 0) toGround(S.gateX, S.gateY);
    for (auto& z : S.pads) toGround(z.x, z.y);
    for (auto& w : S.warps) { toGround(w.x1, w.y1); toGround(w.x2, w.y2); }
    for (auto& sp : spawns) {
        auto it = byName.find(sp.n); if (it == byName.end() || !it->second->model.mesh.nidx) { fprintf(stderr, "spawn sem modelo: %s\n", sp.n.c_str()); continue; }
        Ent m; m.type = it->second; m.model = &it->second->model; m.x = sp.x; m.y = sp.y; m.dir = sp.dir;
        m.hp = m.maxHp = m.hpShow = it->second->hp; m.boss = sp.boss || (S.boss && spawns.size() == 1); m.wave = sp.wave; m.lv = sp.lv; (sp.wave > 0 ? S.pending : S.mobs).push_back(m);
    }
    fprintf(stderr, "estagio %s: %zu camadas, %zu plataformas, %zu monstros, mundo %.0fx%.0f\n", S.name.c_str(), S.layers.size(), S.plats.size(), S.mobs.size(), S.worldW, S.worldH);
    return true;
}

static float groundUnder(const Stage& S, float x, float y, bool dropThrough) {   // altura da plataforma mais alta <= y
    float best = -1e9f;
    for (auto& p : S.plats) {
        if (x < p.x1 || x > p.x2) continue;
        if (!p.solid && dropThrough) continue;
        float py = p.y1 + (p.y2 - p.y1) * ((x - p.x1) / fmaxf(p.x2 - p.x1, 1));
        if (py <= y + 0.5f && py > best) best = py;
    }
    return best;
}
static bool onSolid(const Stage& S, float x, float y) {   // de pe em chao que nao da para descer
    for (auto& p : S.plats) if (p.solid && x >= p.x1 && x <= p.x2 && fabsf(p.y1 + (p.y2 - p.y1) * ((x - p.x1) / fmaxf(p.x2 - p.x1, 1)) - y) < 1.5f) return true;
    return false;
}
static float lowestGround(const Stage& S, float x) {
    float best = 1e9f; for (auto& p : S.plats) if (x >= p.x1 && x <= p.x2) best = fminf(best, p.y1 + (p.y2 - p.y1) * ((x - p.x1) / fmaxf(p.x2 - p.x1, 1)));
    return best;
}
static float gDropV = 176;   // px/s ao descer da plataforma: 176 parado ou na arrancada, 264 correndo
#include "agit_ui.h"   // [agit]
static void physics(const Stage& S, Ent& e, float dt, bool dropThrough) {
    if (dropThrough && (!e.ground || onSolid(S, e.x, e.y) || lowestGround(S, e.x) > e.y - 4)) dropThrough = false;   // so desce quando ha chao embaixo
    float oldY = e.y, v0 = e.vy; e.vy -= GRAVITY * dt; if (e.vy < -528) e.vy = -528;   // limite de queda (jogador e monstros), medido na build de 2022
    e.x += e.vx * dt; e.x = fminf(fmaxf(e.x, 10), S.worldW - 10);
    e.y += v0 > 0 ? (v0 - GRAVITY * dt * 0.5f + GRAVITY / 110) * dt : e.vy * dt; e.ground = false;   // subindo: mesma altura do original (soma a 55 quadros/s: 136 px), sem depender do FPS
    if (e.vy <= 0) { float g = groundUnder(S, e.x, oldY, dropThrough); if (g > -1e8f && e.y <= g) { e.y = g; e.vy = 0; e.ground = true; } }
    if (dropThrough) { e.y = fminf(e.y, oldY - 2); e.vy = fminf(e.vy, e.type ? -60.f : -gDropV); e.ground = false; return; }   // sai da plataforma atual; a seguinte ja segura
    float lg = lowestGround(S, e.x);
    if (e.ground) { if (lg < 1e8f) { e.safeX = e.x; e.safeY = e.y; } }
    else if (e.vy <= 0 && lg < 1e8f && e.y < lg) { e.y = lg; e.vy = 0; e.ground = true; }   // nunca passa do ultimo chao
    else if (e.y < -120) { if (e.safeY > -1e8f) { e.x = e.safeX; e.y = e.safeY + 4; } else { float bx = e.x, by = S.worldH * 0.5f, bd = 1e9f; for (auto& p : S.plats) { float q = fminf(fmaxf(e.x, p.x1 + 8), p.x2 - 8); if (fabsf(q - e.x) < bd) { bd = fabsf(q - e.x); bx = q; by = p.y1; } } e.x = bx; e.y = by + 4; } e.vx = 0; e.vy = 0; }   // buraco: volta ao ultimo chao
}
static bool edgeAhead(const Stage& S, const Ent& e, float dist) {   // sem chao a frente
    float g = groundUnder(S, e.x + e.dir * dist, e.y + 1, false); return g < e.y - 40;
}
#include "harddmg.h"
#include "dmgobj.h"
#include "monfx.h"
// Postura: um especial que troca golpes por um tempo (Jin 4a classe: 20 s de socos viram projeteis). O jogo guarda dois conjuntos e troca um pelo outro.
struct Stance { struct Alt { int i; AtkDef a; Anim an; std::vector<HitBox> h; std::vector<AtkMove> mv; std::vector<std::pair<int, int>> inv; int cf; std::vector<dob::Spawn> dc; std::vector<dob::FxS> df; bool own; std::vector<std::pair<int, std::string>> snd; };
    std::vector<Alt> alt; bool on = false; float t = 0;
    template <class M> void flip(M& m) { for (auto& q : alt) { int i = q.i; std::swap(m.anims[ATK[i].anim], q.an); std::swap(ATK[i], q.a); std::swap(HITS[i], q.h); std::swap(MOVES[i], q.mv); std::swap(INVUL[i], q.inv); std::swap(comboFrom[i], q.cf);
        std::swap(dob::cur[i], q.dc); std::swap(dob::curF[i], q.df); std::swap(dob::owns[i], q.own); std::swap(curSnd[ATK_NAME[i]], q.snd); } on = !on; } };
static Stance gStance;
static void setState(Ent& e, int st, int anim) { e.state = st; e.anim = anim; e.animT = 0; e.stateT = 0; e.hitDone = false; }
#include "blows.h"   // [golpes]
#include "combotest.h"   // [combo]
#include "mounts.h"    // [montaria] montarias com modelo
// host da IA original: 1 un. de mundo GC = 320 px engine; velocidades em un./frame (55 Hz) -> px/s = v*320*55
static const float AIU = 320.f, AIV = 320.f * 55.f;
// jogador: desaceleracao constante no chao (484 px/s2), em vez de proporcional a velocidade
static void slowDown(Ent& e, float dt) { float d = 484.f * dt; e.vx = fabsf(e.vx) <= d ? 0 : e.vx - (e.vx > 0 ? d : -d); }
static int hitSlow = 0;   // pausa do golpe atual vinda do script (0 = nao informada)
static const float FRICTION = 0.90f;   // [EST] atrito no chao por tick (55 Hz); nao esta nos scripts
static bool trgFreeze = false; struct Hazard { std::string dt; float x, y, rec, start, dur; int life, dir, id; float t = 0; int cyc = -1; }; static std::vector<Hazard> gHaz;   // perigos de fase
struct MonHit { float x, y, w, h, dmg, dir, vx, vy, life; int react; std::string dt; float base = 0; };   // golpe de monstro ativo (START_LIFE ticks)
static std::vector<MonHit> gMonHits;
struct GcAiHost : aivm::AiHost {
    Ent* m = nullptr; Ent* hero = nullptr; std::vector<Proj>* projs = nullptr; std::function<void(float, float, float, float, int)> hurt;   // dano, direcao, vx, vy, reacao (0 leve, 1 forte, 2 derruba)
    float getX() override { return m->x / AIU; } float getY() override { return m->y / AIU; }
    void setX(float v) override { if (std::isfinite(v)) m->x = v * AIU; } void setY(float v) override { if (std::isfinite(v)) m->y = v * AIU; }
    float getSpeedX() override { return m->aiSx; } float getSpeedY() override { return m->vy / AIV; }
    void setSpeedX(float v) override { if (std::isfinite(v)) m->aiSx = v; } void setSpeedY(float v) override { m->vy = (std::isfinite(v) ? v : 0.04f) * AIV; }   // scripts fazem 0/0 com o alvo na mesma altura; o limite da formula e 4 * 0.01
    bool isRight() override { return m->dir > 0; } void setRight(bool r) override { m->dir = r ? 1.f : -1.f; }
    bool isContact() override { return m->ground; }
    float getHP() override { return m->hp; } void setHP(float v) override { m->hp = v; } float getMaxHP() override { return m->maxHp; }
    float walkSpeed() override { return m->type->mi.walkSpeed > 0 ? m->type->mi.walkSpeed : 0.005f; }
    void setMotion(const char* frm) override {
        MonType& T = *m->type; auto it = T.aiAnims.find(frm);
        if (it == T.aiAnims.end()) { const char* a = T.mi.anim(frm); Anim A; if (a && strcmp(a, "-")) A = loadAnim(T.monDir + "/" + a); it = T.aiAnims.emplace(frm, std::move(A)).first; }
        m->aiAnim = it->second.nframes ? &it->second : nullptr; m->animT = 0; }
    int lastFrame() override { const Anim* a = m->aiAnim ? m->aiAnim : &m->model->get(A_IDLE); return a->nframes > 0 ? a->nframes - 1 : 54; }
    int playerCount() override { return 1; }
    aivm::AiTarget player(int) override { aivm::AiTarget t; t.x = hero->x / AIU; t.y = hero->y / AIU; t.w = 40 / AIU; t.h = 120 / AIU; t.alive = hero->state != S_DIE; t.contact = hero->ground; t.right = hero->dir > 0; return t; }
    void setNoCheckContact(int n) override { m->aiNoContact = n < 0 || n > 600 ? 45 : n; }
    void setFly(bool f) override { m->aiFly = f; } bool getFly() override { return m->aiFly; }
    void endMonster() override { m->gone = true; m->dead = true; }
    void playId(int id) { static std::map<int, std::string> T; static bool ld = false; if (!ld) { ld = true; if (FILE* f = fopen((dob::root + "/sound/monsfx.txt").c_str(), "r")) { int i; char n[160]; while (fscanf(f, "%d %159s", &i, n) == 2) T[i] = n; fclose(f); } }
        auto it = T.find(id); if (it != T.end()) playSfxEx(("@cs/" + it->second).c_str(), 1, snd::NET); }   // [drops] sem corte por distancia, como no original
    void effect(const char* me, const aivm::Value* a, int n) override { auto N = [&](int i) { return i < n ? (float)a[i].toNum() : 0.f; };
        if (!strncmp(me, "PlaySound", 9)) { playId((int)N(0)); return; }
        if (!strncmp(me, "EarthQuake", 10) || !strcmp(me, "SetEarthQuake")) { dob::quake = fmaxf(dob::quake, N(0)); return; }
        if (!strcmp(me, "ToggleRender")) { m->hid = n > 0 && a[0].toNum() == 0; return; }
        if (!strncmp(me, "SkillReadyEffect", 16)) { if (fabsf(m->x - gHeroX) < 700 && N(0) + N(1) + N(2) > 0) specStart(SpecCall{0, {N(0), N(1), N(2)}, 0}); return; }
        bool shield = !strcmp(me, "SetShieldEffect"); if ((!strstr(me, "Particle") && !shield) || fabsf(m->x - gHeroX) > 700) return;
        int ni = strstr(me, "ChildMesh") ? 1 : 0; if (n <= ni || (a[ni].t != aivm::VT::Str && a[ni].t != aivm::VT::Sym)) return; const char* nm = aivm::CS(a[ni].i); mfx::note(nm);
        // argumentos: Trace(nome, tempo[, x, y, direita]) Offset(nome, x, y[, tempo]) ToBone/DieToClear(nome, tempo, osso, -, -, x, y[, direita]) ToChildMeshBone(malha, nome, osso, tempo, x, y, direita)
        auto D = [&](int i) { return i < n ? (a[i].toNum() != 0 ? 1.f : -1.f) : m->dir; };
        if (!strcmp(me, "AddTraceParticleToBone") || !strcmp(me, "AddTraceParticleDieToClear")) { float d = D(7); mfx::trace(*m, nm, N(1), n > 2 ? (int)N(2) : -1, d * N(5) * AIU, N(6) * AIU, d); return; }
        if (ni) { float d = D(6); mfx::trace(*m, nm, N(3), (int)N(2), d * N(4) * AIU, N(5) * AIU, d); return; }
        if (shield) { mfx::trace(*m, nm, 0, -1, m->dir * N(1) * AIU, N(2) * AIU, m->dir, true); return; }
        if (!strcmp(me, "AddTraceParticleOffset")) { mfx::trace(*m, nm, N(3), -1, N(1) * AIU, N(2) * AIU, 1); return; }   // x ja vem com o lado certo do script (24 de 31 pares direita/esquerda sao x e -x)
        if (!strncmp(me, "AddTraceParticle", 16)) { float d = strstr(me, "NoDirection") ? 1.f : D(4); mfx::trace(*m, nm, N(1), -1, d * N(2) * AIU, N(3) * AIU, d); return; }
        float x = N(1), y = N(2); if (!strcmp(me, "AddParticleNoDirectionPos") && n > 3) { x = N(2); y = N(3); }
        float dd = strstr(me, "NoDirection") ? 1.f : m->dir; spawnFx(nm, m->x + dd * x * AIU, m->y + y * AIU, dd); }
    void addDamage(const aivm::DamageDef* d, int dt, aivm::DamageKind k, const float* args, int nargs) override {
        float dmg = m->type->atk * (d ? d->f("DAMAGE_FACTOR", 1) : 1) * buffs::monAtkMul(m->uid) * stt::monAtk(m->uid);
        if (getenv("GCTEST_AIDBG")) fprintf(stderr, "addDamage %s def=%d loc=%.3f,%.3f sc=%.3f ysc=%.3f spd=%.4f hero_dx=%.0f dy=%.0f\n", m->type->name.c_str(), d != nullptr, d ? d->locX : 0, d ? d->locY : 0, d ? d->scaleX : 0, d ? d->scaleYPerX : 0, d ? d->speedX : 0, hero->x - m->x, hero->y - m->y);
        if (dt >= 0) { auto od = dob::defs.find(aivm::CS(dt)); if (od != dob::defs.end()) { const dob::Def& D = od->second;   // objeto original (Damage[DT])
            float ox = 0, oy = 0, ang = 0, svx = 0, svy = 0, wx = 0, wy = 0; bool hasA = false, hasS = false, stat = false; using K = aivm::DamageKind;
            if (k == K::Locate || k == K::LocateDirect) { ox = nargs > 0 ? args[0] * AIU : 0; oy = nargs > 1 ? args[1] * AIU : 0; }
            else if (k == K::LocateAngle) { ox = nargs > 0 ? args[0] * AIU : 0; oy = nargs > 1 ? args[1] * AIU : 0; if (nargs > 3) { ang = args[3]; hasA = true; } }
            else if (k == K::Angle) { if (nargs > 0) { ang = args[0]; hasA = true; } }
            else if (k == K::Speed) { ox = nargs > 0 ? args[0] * AIU : 0; oy = nargs > 1 ? args[1] * AIU : 0; if (nargs > 3) { svx = args[2] * AIV; svy = args[3] * AIV; hasS = true; } }
            else if ((k == K::Static || k == K::Static2) && nargs > 1) { stat = true; wx = args[0] * AIU; wy = args[1] * AIU; }
            float b = m->type->basePct; if (b <= 0 && D.pd > 0) b = m->type->basePct = D.pd; if (b <= 0) b = 60;   // [EST] forca relativa ao 1o golpe do monstro
            dob::Ob* o = stat ? dob::add(&D, wx, wy, m->dir, -1, 0, -D.x * m->dir * m->dir, -D.y) : dob::add(&D, m->x, m->y, m->dir, -1, 0, ox, oy);
            if (o) { dob::inherit(o, true, m, dmg / b); if (hasA) { o->ang += ang; o->angmove = true; if (o->vx == 0 && D.vx != 0) o->vx = D.vx; } if (hasS) { o->vx = svx; o->vy = svy; } } return; } }
        float sx = d ? d->speedX : 0;   // xspeed/yspeed = empurrao no alvo, nao projetil
        float lx = d ? d->locX : 0.15f, ly = d ? d->locY : 0.15f; if (nargs >= 2) { lx = args[0]; ly = args[1]; }
        if (d && sx != 0) { float pp = fabsf(d->toPlayer); if (m->type->exact && pp > 0) dmg *= pp / m->type->basePct; projs->push_back({m->x + m->dir * lx * AIU, m->y + ly * AIU, m->dir * fabsf(sx) * AIV, dmg, d->life > 0 ? d->life / 55.f : 2.5f}); return; }
        float w = d && d->scaleX > 0 ? d->scaleX * AIU : 90, h = d && d->scaleYPerX > 0 ? w * d->scaleYPerX : 110;
        // caixa do golpe ate o corpo do monstro; corpo do jogador +-30 px [EST]
        float n0 = fminf(0.f, lx * AIU - w * 0.5f) - 10, n1 = lx * AIU + w * 0.5f; const char* mo = d ? d->get("DAMAGE_MOTION") : nullptr;
        int react = !mo ? 0 : strstr(mo, "DOWN") || strstr(mo, "FLYATK") || strstr(mo, "UPPER") ? 2 : strstr(mo, "BIGDAMAGE") ? 1 : 0;
        float pct = d ? fabsf(d->toPlayer) : 0; if (pct > 0) { if (m->type->basePct <= 0) m->type->basePct = pct; dmg *= m->type->exact ? pct / m->type->basePct : fminf(4.f, pct / m->type->basePct); }   // golpe% x AP do monstro
        gMonHits.push_back({m->x + m->dir * (n0 + n1) * 0.5f, m->y + ly * AIU, n1 - n0, h, dmg, m->dir, d ? fabsf(d->xspeed) * AIV : 200, d ? d->yspeed * AIV : 0, (d && d->life > 0 ? fminf(d->life, 55) : 6) / 55.f, react, dt >= 0 ? aivm::CS(dt) : "", m->type->atk / (m->type->basePct > 0 ? m->type->basePct : 60)}); }
};
static GcAiHost gHost;
#include "flow.h"
#include "modes_game.h"   // [modos]

static int physTest(int n, char** f) {   // GCTEST_PHYS: colisao de todas as plataformas de cada stage.txt (sem GL)
    int bad = 0, plats = 0, drops = 0;
    for (int i = 0; i < n; i++) { Stage S; char l[512], ty[32]; FILE* h = fopen(f[i], "r"); if (!h) continue;
        while (fgets(l, sizeof l, h)) { Plat p{}; if (sscanf(l, "platform %f %f %f %f %31s", &p.x1, &p.y1, &p.x2, &p.y2, ty) == 5) { p.solid = !strcmp(ty, "solido"); S.plats.push_back(p); } sscanf(l, "size %f %f", &S.worldW, &S.worldH); } fclose(h);
        auto fail = [&](const char* w, const Plat& p, float x, const Ent& e) { if (bad++ < 40) printf("%s %s plat(%g..%g y%g) x=%g -> (%g,%g) chao=%d\n", f[i], w, p.x1, p.x2, p.y1, x, e.x, e.y, e.ground); };
        for (auto& p : S.plats) { plats++; for (float dt : {1 / 77.f, 1 / 30.f, 0.05f}) for (float x = fmaxf(p.x1 + 4, 11); x < fminf(p.x2, S.worldW - 11); x += 40) {
            Ent e; e.x = x; e.y = p.y1; e.ground = true; for (int k = 0; k < 40; k++) physics(S, e, dt, false); if (fabsf(e.y - p.y1) > 0.6f || !e.ground) fail("PARADO", p, x, e);
            Ent c; c.x = x; c.y = p.y1 + 400; c.vy = -900; for (int k = 0; k < 600 && !c.ground; k++) physics(S, c, dt, false); if (!c.ground || c.y < p.y1 - 0.6f) fail("QUEDA", p, x, c);   // cai em alta velocidade
            Ent d; d.x = x; d.y = p.y1; d.ground = true; physics(S, d, dt, false); float y0 = d.y; bool sol = onSolid(S, x, y0), below = lowestGround(S, x) < y0 - 4; physics(S, d, dt, true); for (int k = 0; k < 600 && !d.ground; k++) physics(S, d, dt, false);
            if (sol || !below) { if (fabsf(d.y - y0) > 0.6f) fail("ATRAVESSOU", p, x, d); } else { drops++; float want = groundUnder(S, x, y0 - 2, false); if (fabsf(d.y - want) > 0.6f) fail("DESCER", p, x, d); }
            Ent w; w.x = x; w.y = p.y1; w.ground = true; for (int k = 0; k < 300; k++) { w.vx = x < (p.x1 + p.x2) / 2 ? -264 : 264; physics(S, w, dt, false); if (w.y < -200 || w.y < lowestGround(S, w.x) - 0.6f && lowestGround(S, w.x) < 1e8f && w.ground) { fail("ANDAR", p, x, w); break; } } } } }
    printf("mapas=%d plataformas=%d descidas=%d falhas=%d\n", n, plats, drops, bad); return bad != 0;
}
#include "scrolltest.h"
int main(int argc, char** argv) {
#ifdef _WIN32
    winport::init(argc, argv); SDL_SetMainReady();
#endif
    if (getenv("GCTEST_PHYS")) return physTest(argc - 1, argv + 1);
    std::string root = argc > 1 ? argv[1] : ".";
    int stageIdx0 = argc > 2 ? atoi(argv[2]) : 0;
    float limitSec = argc > 3 ? (float)atof(argv[3]) : 0;
    bool autoplay = getenv("GCTEST_AUTOPLAY") != nullptr, debug = getenv("GCTEST_DEBUG") != nullptr;
    for (int i = 0; i < MAX_BONES; i++) { float* m = identity + i * 12; m[0] = m[5] = m[10] = 1; }

    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    // testes: sem janela visivel (GCTEST_WINDOW=show abre a janela)
    if (const char* w = getenv("GCTEST_WINDOW")) if (strcmp(w, "show")) setenv("SDL_VIDEODRIVER", GC_HIDDEN_DRV, 1);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK | SDL_INIT_AUDIO)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0); SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    bool msaa = !getenv("GCTEST_NOAA"); if (msaa) { SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 1); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 4); }
    SDL_Window* win = tela::window(SDL_WINDOW_OPENGL | (getenv("GCTEST_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!ctx && msaa) {   // sem 4x no aparelho: abre sem suavizacao
        if (win) SDL_DestroyWindow(win); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, 0); SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, 0);
        win = tela::window(SDL_WINDOW_OPENGL | (getenv("GCTEST_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
        if (win) ctx = SDL_GL_CreateContext(win); }
    if (!win) { fprintf(stderr, "janela: %s\n", SDL_GetError()); return 1; }
    if (!ctx) { fprintf(stderr, "GL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetSwapInterval(1);
    tela::begin(win);
    fprintf(stderr, "GL: %s | %dx%d\n", glGetString(GL_RENDERER), tela::dw, tela::dh);
    for (int i = 0; i < SDL_NumJoysticks(); i++) pad::add(i);

    { GLint mu = 0; glGetIntegerv(GL_MAX_VERTEX_UNIFORM_VECTORS, &mu); int nbs = mu >= MAX_BONES * 3 + 18 ? MAX_BONES : mu >= 64 * 3 + 18 ? 64 : 0; if (nbs) { size_t q = VS_SKIN.find("uBones[96]"); VS_SKIN.replace(q, 10, "uBones[" + std::to_string(nbs * 3) + "]"); } fprintf(stderr, "uniforms de vertice: %d\n", mu); }
    pSkin = program(VS_SKIN.c_str(), FS_SKIN); sLight = glGetUniformLocation(pSkin, "uLight"); GLint sSh = glGetUniformLocation(pSkin, "uSh"), sLt = glGetUniformLocation(pSkin, "uLt"); sEdge = glGetUniformLocation(pSkin, "uEdge"); pFlat = program(VS_FLAT, FS); pTrail = program(VS_TRAIL, FS_TRAIL);
    sMVP = glGetUniformLocation(pSkin, "uMVP"); sBones = glGetUniformLocation(pSkin, "uBones"); sTint = glGetUniformLocation(pSkin, "uTint"); sAdd = glGetUniformLocation(pSkin, "uAdd");
    fMVP = glGetUniformLocation(pFlat, "uMVP"); fUV = glGetUniformLocation(pFlat, "uUV"); fTint = glGetUniformLocation(pFlat, "uTint"); fAdd = glGetUniformLocation(pFlat, "uAdd");
    glUseProgram(pSkin); glUniform1i(glGetUniformLocation(pSkin, "uTex"), 0);
    glUseProgram(pFlat); glUniform1i(glGetUniformLocation(pFlat, "uTex"), 0);
    uint16_t white = 0xFFFF; glGenTextures(1, &whiteTex); glBindTexture(GL_TEXTURE_2D, whiteTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, &white);
    const float qd[] = {0,0,0,0,1, 1,0,0,1,1, 0,1,0,0,0, 1,1,0,1,0};
    glGenBuffers(1, &qvbo); glBindBuffer(GL_ARRAY_BUFFER, qvbo); glBufferData(GL_ARRAY_BUFFER, sizeof qd, qd, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // jogador
    Model pm; CharDef cdef; int loadedChar = -2; std::string gForm; float formT = 0, formCd = 0;   // transformacao ativa (chars/form_<nome>)
    static AtkDef ATK0[K_COUNT]; memcpy(ATK0, ATK, sizeof ATK);   // tabela padrao (Elesis) para personagens sem char.txt
    auto loadPlayer = [&](int cid) -> bool {
        int job = uiVar["job"]; int key = cid * 8 + job + (gForm.empty() ? 0 : 100000 + (int)std::hash<std::string>()(gForm) % 1000 * 1000); if (key == loadedChar && !gReloadChar) return true; gReloadChar = false; skillfx::recompute(learned, cid < 0 ? 0 : cid, job);
        std::string pd = root + "/chars/" + std::to_string(cid) + (job > 0 ? "_" + std::to_string(job) : "") + "/";
        if (!exists(pd + "player.bin")) pd = root + "/chars/" + std::to_string(cid) + "/"; if (!exists(pd + "player.bin")) pd = root + "/player/";
        if (!gForm.empty() && exists(root + "/chars/form_" + gForm + "/player.bin")) pd = root + "/chars/form_" + gForm + "/"; mnt::charDir = pd; /* [montaria] */
        memcpy(ATK, ATK0, sizeof ATK); cdef = loadCharDef(pd); if (!gForm.empty()) cdef.name = cid == 4 ? "Ryan" : cid == 14 ? "Rin" : cdef.name;
        Model nm; std::vector<std::string> over;
        if (gForm.empty()) { auto w = coordiWorn.find(cid); if (w != coordiWorn.end() && coordiDb.count(w->second)) over = coordiDb[w->second].parts; for (int p : gPreview) if (coordiDb.count(p) && itemDb[p].ch == cid) over = coordiDb[p].parts; }
        std::vector<std::string> gear; if (gForm.empty()) for (int e : [] { std::vector<int> q; std::set<std::string> got; for (int p : gPreview) if (itemDb.count(p)) { q.push_back(p); if (itemDb[p].slot != "acessorio") got.insert(itemDb[p].slot); } for (int e : equipped) if (e && !(itemDb.count(e) && got.count(itemDb[e].slot))) q.push_back(e); return q; }()) if (e) { auto lk = craft::st.look.find(e); auto g = equipParts.find(lk == craft::st.look.end() ? e : lk->second);   /* [forja] visual composto */ if (g != equipParts.end()) for (auto& q : g->second) if (q.ch < 0 || q.ch == cid) gear.push_back(q.file); }
        if ((over.empty() && gear.empty()) || !loadAvatar(pd, over, gear, nm.mesh, nm.tex)) { nm.mesh = loadModel(pd + "player.bin"); nm.mesh.hidIdx = gHidIdx; nm.tex = loadTex(pd + "player.tex"); }
        static const char* pan[A_COUNT] = {"player_anim.bin", "player_walk_anim.bin", "player_atk1.bin", "player_atk2.bin", "player_atk3.bin", "player_jump.bin", "player_hit.bin", "player_die.bin",
                                "player_atk4.bin", "player_atk5.bin", "player_run.bin", "player_dashatk.bin", "player_airatk.bin", "player_flyatk.bin", "player_sp1.bin", "player_sp2.bin", "player_sp3.bin", "", "", "", "", "", ""};
        std::string ap[A_COUNT];
        for (int i = 0; i < A_COUNT; i++) { std::string fn = !cdef.animFile[i].empty() ? cdef.animFile[i] : pan[i] ? pan[i] : ""; if (fn.empty()) continue; nm.anims[i] = loadAnim(pd + fn); ap[i] = pd.compare(0, root.size() + 1, root + "/") ? "" : pd.substr(root.size() + 1) + fn; }
        MV = MoveDef(); if (gForm.empty()) loadMoves(root, cid, uiVar["job"], ap);
        if (MV.ok) {   // "run" do char.txt e o motion DASH (arrancada); a corrida e o role RUN
            auto ld = [&](int a, const std::string& f) { nm.anims[a] = f.empty() ? Anim() : loadAnim(root + "/" + f); };
            ld(A_DASH, MV.aDash); ld(A_RUN, MV.aRun); ld(A_JREADY, MV.aReady); ld(A_DJUMP, MV.aDbl); ld(A_JDASH, MV.aJDash == "@" ? MV.aDash : MV.aJDash);   // "@" = papel existe sem animacao exportada: usa a do chao
            ld(A_BRAKE, MV.aBrake); ld(A_WAKE, loadWake(root, cid, uiVar["job"])); ld(A_WINPOS, loadWin(root, cid, uiVar["job"])); ld(A_PORTAL, loadPortal(root, cid, uiVar["job"])); }
        if (!nm.mesh.nidx) { fprintf(stderr, "sem modelo do jogador em %s\n", pd.c_str()); return false; }
        {   std::string ck = std::to_string(cid < 0 ? 0 : cid) + (job > 0 ? "_" + std::to_string(job) : "") + ":", c0 = std::to_string(cid < 0 ? 0 : cid) + ":"; if (!gForm.empty()) ck = c0 = "form_" + gForm + ":"; curFx.clear(); curSnd.clear(); snd::D().alias.clear(); loadSupport(pd + "char.txt"); dob::loadChar(pd.substr(0, pd.size() - 1));   // [drops]
            for (int ps = 0; ps < 2; ps++) { const std::string& pk = ps ? c0 : ck; if (ps && (!curFx.empty() || !curSnd.empty())) break;
                for (auto it = fxCharBind.lower_bound(pk); it != fxCharBind.end() && !it->first.compare(0, pk.size(), pk); ++it) curFx[it->first.substr(pk.size())] = it->second;
                for (auto it = allSnd.lower_bound(pk); it != allSnd.end() && !it->first.compare(0, pk.size(), pk); ++it) curSnd[it->first.substr(pk.size())] = it->second; } }
        // skills aprendidas trocam o golpe do slot (linhas skillatk do char.txt; menor seq por slot, skill de id maior vence)
        if (FILE* f = fopen((pd + "char.txt").c_str(), "r")) { char l[2048]; std::map<int, std::pair<int, int>> best, fall;   // slot -> (skill, seq)
            std::vector<std::string> lines; while (fgets(l, sizeof l, f)) if (!strncmp(l, "skillatk ", 9)) lines.push_back(l); fclose(f);
            for (auto& ln : lines) { int sid = atoi(ln.c_str() + 9); bool lrn = learned.count(sid) > 0; char sl[32] = ""; if (const char* p = strstr(ln.c_str(), " slot=")) sscanf(p + 6, "%31s", sl);
                int i = nameIdx(ATK_NAME, K_COUNT, sl); if (i < 0) continue; int seq = (int)kv(ln.c_str(), " seq=", 0);    auto b = best.find(i); if (!lrn) { if (i >= K_SP1 && i <= K_SP4 && !nm.has(ATK[i].anim)) { auto& fb = fall[i]; if (!fb.first || sid < fb.first || (sid == fb.first && seq < fb.second)) fb = {sid, seq}; } continue; }
                if (b == best.end() || sid > b->second.first || (sid == b->second.first && seq < b->second.second)) best[i] = {sid, seq}; }
            for (auto& fb : fall) if (!best.count(fb.first)) best[fb.first] = fb.second;   // especial base sem animacao no depot: usa a 1a skill do slot
            for (int q = 0; q < 4; q++) { spIcon[q] = Tex(); int want = best.count(K_SP1 + q) ? best[K_SP1 + q].first : fall.count(K_SP1 + q) ? fall[K_SP1 + q].first : 0; spSkill[q] = want; std::string sq = "sp" + std::to_string(q + 1); const SkillDef* pk = nullptr;
                for (auto& sd : skillDb) if (sd.ch == cid && sd.slot == sq && sd.icon.id && (want ? sd.id == want : (!pk || sd.lv < pk->lv))) pk = &sd;
                if (pk) { spIcon[q] = pk->icon; spIconUV[q][0] = pk->u / pk->icon.w; spIconUV[q][1] = pk->v / pk->icon.h; spIconUV[q][2] = pk->w / pk->icon.w; spIconUV[q][3] = pk->h / pk->icon.h; } }
            for (auto& ln : lines) { int sid = atoi(ln.c_str() + 9); char sl[32] = "", an[128] = "", fx[1024] = "-"; const char* c = ln.c_str();
                if (const char* p = strstr(c, " slot=")) sscanf(p + 6, "%31s", sl); int i = nameIdx(ATK_NAME, K_COUNT, sl); if (i < 0) continue;
                auto b = best.find(i); if (b == best.end() || b->second.first != sid || b->second.second != (int)kv(c, " seq=", 0)) continue;
                if (const char* p = strstr(c, " anim=")) sscanf(p + 6, "%127s", an); Anim A2 = loadAnim(pd + an); if (!A2.nframes) continue;
                if (sid == 1087 && i == K_SP4 && nm.has(A_SP4)) { spCost[3] = kv(c, " mp=", 4) - 0.1f; continue; }   // Jin 4a: o especial e a pose; os socos dele entram pela postura
                AtkDef& A = ATK[i]; nm.anims[A.anim] = A2;
                { auto hl = hitLib.find("sk" + std::to_string(sid) + "_" + sl); if (hl != hitLib.end()) { HITS[i] = hl->second; auto ml = moveLib.find(hl->first); MOVES[i] = ml != moveLib.end() ? ml->second : std::vector<AtkMove>(); } dob::setSlot(i, "sk" + std::to_string(sid) + "_" + sl); }
                { auto sl2 = specLib.find("sk" + std::to_string(sid) + "_" + sl); if (sl2 != specLib.end()) SPEC[i] = sl2->second; else SPEC[i].clear(); }
                if (const char* p = strstr(c, " hits=")) { A.nHits = 0; const char* q = p + 6; while (A.nHits < 5 && *q && *q != ' ') { A.hitF[A.nHits++] = atoi(q); while (*q && *q != ',' && *q != ' ') q++; if (*q == ',') q++; } }
                A.dmgPct = kv(c, " dmg=", A.dmgPct); A.knockX = kv(c, " knock=", A.knockX); A.reach = kv(c, " reach=", A.reach); A.launchY = kv(c, " launch=", A.launchY); A.knockDown = kv(c, " down=", A.knockDown) > 0;
                if (const char* p = strstr(c, " fx=")) sscanf(p + 4, "%1023s", fx);
                if (strcmp(fx, "-")) { auto& v = curFx[sl]; v.clear(); for (char* q = fx; *q;) { char* at = strchr(q, '@'); char* cm = strchr(q, ',');
                        if (!at || (cm && at > cm)) break; std::string n(q, at); int fr = atoi(at + 1); v.push_back({fr, n, 0, 0}); if (!cm) break; q = cm + 1; } }
                { auto sn = curSnd.find(an); if (sn != curSnd.end()) { auto cp = sn->second; curSnd[sl] = cp; snd::D().alias[sl] = an; } else curSnd.erase(sl); }   // [drops]
                if (i >= K_SP1 && i <= K_SP4) { float mc = kv(c, " mp=", 0); if (mc >= 1 && mc <= 4) spCost[i - K_SP1] = mc - 0.1f; }
                { auto su = gSup.find("sk" + std::to_string(sid) + "_" + sl); if (su != gSup.end()) { auto cp = su->second; gSup[sl] = cp; } else gSup.erase(sl); }
                fprintf(stderr, "skill %d -> %s\n", sid, sl); } }
        gStance.alt.clear(); gStance.on = false; if (key / 8 != loadedChar / 8 || key != loadedChar) gStance.t = 0;
        if (cid == 7 && job == 3 && gForm.empty()) {   // cada soco dura 35 quadros e emenda no 20 (Jin4Script: MID_JIN4_SPECIAL4_JUNGPUNG_COMBO_1..3); o aereo solta o projetil no quadro 5
            static const struct { int i, next, len; const char *an, *key; } T[] = {{K_C1, K_C2, 35, "player_sk3631.bin", "sk1087_sp4"}, {K_C2, K_C3, 35, "player_sk3632.bin", "sk1087_sp4.2"}, {K_C3, -1, 0, "player_sk3633.bin", "sk1087_sp4.3"}, {K_AIR, -1, 0, "", "stance_airatk"}};
            for (auto& q : T) { Stance::Alt a; a.i = q.i; a.a = ATK[q.i]; a.an = *q.an ? loadAnim(pd + q.an) : nm.anims[ATK[q.i].anim]; if (!a.an.nframes) { gStance.alt.clear(); break; } if (q.len) a.an.nframes = std::min(a.an.nframes, q.len);
                a.a.nHits = 0; a.a.next = q.next; a.a.lunge = 0; a.cf = q.next >= 0 ? 20 : -1; if (q.i == K_AIR) a.inv = INVUL[K_AIR];
                auto hl = hitLib.find(q.key); if (hl != hitLib.end()) { a.h = hl->second; a.h.erase(std::remove_if(a.h.begin(), a.h.end(), [&](const HitBox& h) { return q.len && h.f0 >= q.len; }), a.h.end()); }
                auto h0 = HITS[q.i]; auto c0 = dob::cur[q.i]; auto f0 = dob::curF[q.i]; bool o0 = dob::owns[q.i]; HITS[q.i] = a.h; dob::setSlot(q.i, q.key); a.h = HITS[q.i]; a.dc = dob::cur[q.i]; a.df = dob::curF[q.i]; a.own = dob::owns[q.i];
                HITS[q.i] = h0; dob::cur[q.i] = c0; dob::curF[q.i] = f0; dob::owns[q.i] = o0;
                auto sn = curSnd.find(*q.an ? q.an : "player_sk3631.bin"); if (sn != curSnd.end()) for (auto& e : sn->second) if (e.first < (q.len ? q.len : 1 << 20) && (*q.an || e.first == 5)) a.snd.push_back(e);
                gStance.alt.push_back(a); } }
        {   std::set<std::string> fs; blows::load(root, cid, uiVar["job"], !gForm.empty(), fs); /* [golpes] */ for (auto& kv : curSnd) if (kv.first.compare(0, 9, "player_sk")) for (auto& e : kv.second) fs.insert("cs/" + e.second); snd::setChar(cid < 0 ? 0 : cid, uiVar["job"], fs); audioCharClips(std::vector<std::string>(fs.begin(), fs.end())); }   // [drops]
        fitModel(nm, 120, PLAYER_PX); nm.cx = 0; nm.cz = 0; nm.cy = 0;   // origem do proprio jogo (a arma nao desloca o corpo)
        {   // frame em que o corpo esta deitado na anim de queda (a mesma motion cai e levanta): menor altura media dos ossos
            const Anim& D = nm.anims[A_DIE]; float best = 1e9f; gLieFrame = 0;
            for (int f = 0; f < D.nframes; f++) { float y = 0; for (int b = 0; b < D.nbones; b++) y += D.m[(size_t(f) * D.nbones + b) * 12 + 7]; if (y < best) { best = y; gLieFrame = f; } } }
        pm = nm; loadedChar = key; gCharName = cdef.name; hstat::setCombo(pd, root + "/chars/" + std::to_string(cid < 0 ? 0 : cid) + "/");
        if (cdef.walk > 0) WALK_SPEED = cdef.walk; if (cdef.run > 0) RUN_SPEED = cdef.run; skillfx::baseWalk = (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED) / 22000; skillfx::baseRun = (PHYS.run > 0 ? PHYS.run : RUN_SPEED) / 22000; skillfx::baseJump = PHYS.jumpY / 17600;
        return true;
    };
    if (!loadPlayer(-1)) return 1;
    gHeroModel = [&]() -> Model* { return loadPlayer(uiVar["char"]) ? &pm : nullptr; };   // [agit]
    gDrawChar = [&](float x, float y, float w, float h, float tm) {   // personagem em 3/4 nas telas (loja/inventario)
        if (!loadPlayer(uiVar["char"])) return; const Anim& an = pm.get(gDollAnim >= 0 && pm.get(gDollAnim).nframes ? gDollAnim : A_IDLE); if (!an.nframes) return; if (gDollAnim >= 0) tm = gDollAnim == A_DIE ? fminf(gDollFrame, an.nframes - 1.f) / an.fps : gDollFrame / 55.f; float kx = W / 1024.f, ky = H / 768.f, sc = h * ky * 0.78f, A = gDollDir ? (gDollDir > 0 ? 0.f : 3.14159f) : 0.95f, c = cosf(A), q = sinf(A);
        glEnable(GL_DEPTH_TEST); glUseProgram(pSkin); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3); glUniform4fv(sBones, an.nbones * 3, &an.m[size_t(int(tm * an.fps) % an.nframes) * an.nbones * 12]);
        float sx = 2 * sc / W, sy = 2 * sc / H, k = 0.2f; float mvp[16] = {sx * c, 0, -k * q, 0, 0, sy, 0, 0, sx * q, 0, k * c, 0, 2 * (x + w / 2) * kx / W - 1, 1 - 2 * (y + h * 0.94f) * ky / H, 0, 1};
        glUniformMatrix4fv(sMVP, 1, GL_FALSE, mvp); glUniform4f(sTint, 1, 1, 1, 1); glUniform4f(sAdd, 0, 0, 0, 0); if (optToon) glUniform3f(sSh, 1.012f, 0.862f, 0.854f); else glUniform3f(sSh, 1.098f, 1.082f, 1.098f); glUniform3f(sLt, 1.098f, 1.082f, 1.098f); glUniform3f(sLight, 0.62f * q + 0.31f * c, 0.72f, -0.62f * c + 0.31f * q); glUniform4f(sEdge, 2.f / W, 2.f / H, 0, 0);
        bindTex(pm.tex.id ? pm.tex.id : whiteTex); glBindBuffer(GL_ARRAY_BUFFER, pm.mesh.vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, pm.mesh.ibo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, (void*)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 36, (void*)12); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 36, (void*)20); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 36, (void*)24);
        glDrawElements(GL_TRIANGLES, pm.mesh.nidx, GL_UNSIGNED_SHORT, 0); if (optEdge) { glUniform4f(sAdd, 0.196f, 0.196f, 0.196f, 1); glUniform4f(sEdge, 2.f / W, 2.f / H, 1.f, 0.004f); glDrawElements(GL_TRIANGLES, pm.mesh.nidx, GL_UNSIGNED_SHORT, 0); } glDisable(GL_DEPTH_TEST); };

    // lista de estagios: segue "next" a partir do primeiro
    std::vector<std::string> order;
    auto buildOrder = [&](std::string cur) {
        order.clear(); if (modes::find(cur)) { order.push_back(cur); return; }   // [modos] sala virtual: o mapa e sorteado ao entrar
        for (int guard = 0; guard < 32 && exists(cur + "/stage.txt"); guard++) {
            order.push_back(cur); Stage tmp; FILE* f = fopen((cur + "/stage.txt").c_str(), "r"); char l[512], nx[256]; std::string nxt;
            while (f && fgets(l, sizeof l, f)) if (sscanf(l, "next %255s", nx) == 1) nxt = nx;
            if (f) fclose(f); if (nxt.empty()) break; cur = cur + "/" + nxt;
            // normaliza "a/b/../c"
            size_t p; while ((p = cur.find("/../")) != std::string::npos) { size_t q = cur.rfind('/', p - 1); cur.erase(q, p + 3 - q); }
        }
    };
    // id de dungeon (menu "start_dungeon <id>") -> diretorio do primeiro estagio
    auto dungeonDir = [&](const std::string& id) -> std::string {
        std::string base = root + "/stages/"; if (modes::find(id)) return base + id;   // [modos]
        if (FILE* f = fopen((base + "dungeons.txt").c_str(), "r")) { char l[512], a[128], b[256]; std::string hit;
            while (fgets(l, sizeof l, f)) { char nm[128], ct[128];
                if (sscanf(l, "dungeon %127s %127s %127s %255s", a, nm, ct, b) == 4 && (id == a || id == b)) { hit = b; break; } }
            fclose(f); if (!hit.empty() && exists(base + hit + "/stage.txt")) return base + hit; }
        if (exists(base + id + "/stage.txt")) return base + id;
        std::string pre = id; while (!pre.empty() && (isdigit((unsigned char)pre.back()) || pre.back() == '_')) pre.pop_back();
        if (exists(base + pre + "_00/stage.txt")) return base + pre + "_00";
        return base + "elvenforest_00";
    };
    modes::load(root); if (auto* m = getenv("GCTEST_STAGE")) if (modes::find(m)) srand((unsigned)time(nullptr));   // [modos]
    buildOrder(getenv("GCTEST_STAGE") ? root + "/stages/" + getenv("GCTEST_STAGE") : root + "/stages/elvenforest_00");
    if (order.empty()) { fprintf(stderr, "nenhum estagio em %s/stages\n", root.c_str()); return 1; }
    int stageIdx = stageIdx0 < (int)order.size() ? stageIdx0 : 0;

    std::vector<DmgNum> dnums;
    Hud hud = loadHud(root + "/ui"); float mp = 1; float mpMax = 4.f; float bossAlarmT = 0; uiFont = &hud.dmgOut;
    float dungeonT0 = 0, dungeonExp = 0, dungeonLv = 1; long dungeonKills0 = 0;   // exp da dungeon: dungeons.txt exp= (Dungeon_ExpGp.lua), senao [EST] 30 por estagio
    Stage S; Ent hero; hero.model = &pm; std::vector<Proj> projs;
    float playerHpMax = 5500, playerAtk = 639; int victory = 0; float msgT = 0; const char* msg = "";
    long kills = 0, deaths = 0;
    std::vector<Ent> drops; std::vector<FloatTx> ftx; std::vector<ChatLn> chat; int score = 0, dunGp = 0; bool nearGate = false, skipOk = false, enterReq = false; float stageT = 0;
    Model mCoin[2], mBox[4], mCard, mStand; auto loadProp = [&](Model& M, const char* mesh, const char* tex, float px) { M.mesh = loadModel(root + "/hudx/" + mesh + ".bin"); M.tex = loadTex(root + "/hudx/" + tex + ".tex"); M.anims[A_IDLE] = loadAnim(root + "/hudx/" + mesh + "_anim.bin"); if (M.mesh.nidx) fitModel(M, 30, px); };
    loadProp(mCoin[0], "coin", "coin_silver", 160); loadProp(mCoin[1], "coin", "coin_gold", 240); loadProp(mBox[0], "box", "box_weapon", 384); loadProp(mBox[1], "box", "box_defence", 384); loadProp(mBox[2], "box", "box_acc", 384); loadProp(mBox[3], "box", "box_etc", 384); loadProp(mCard, "card", "card_n", 384); loadProp(mStand, "stand", "stand", 320); mStand.cx = mStand.cy = mStand.cz = 0;   // [drops]
    /* [drops] tamanhos do original: ouro 240, caixa/carta 384 */
    std::vector<drp::Rect> dropZones;   // [drops] limites de queda da sala
    auto takeDrop = [&](Ent& d, bool show) { if (show) drp::take(d.dp); else d.gone = true;   // [drops] pego: sobe 25 quadros antes de sumir
        if (d.dropGp) { d.dropGp = (int)(d.dropGp * gGpMul + 0.5f); gpCoins += d.dropGp; dunGp += d.dropGp; if (show) { ftx.push_back({d.x, d.y + 60, 0, std::to_string(d.dropGp), 1}); spawnFx("Get_GP_Effect_01", d.x, d.y + 14, 1); spawnFx("Get_GP_Effect_02", d.x, d.y + 14, 1); sfx("coin_get", "ui_ok"); } }   // [drops]
        if (d.dropItem) { inventory.push_back(d.dropItem); if (itn::rareIds.count(d.dropItem) && itemDb.count(d.dropItem)) toast("Item raro: " + pretty(itemDb[d.dropItem].name)); /* [itens] */ auto i = itemDb.find(d.dropItem); if (i != itemDb.end()) { const ItemDef& q = i->second; chat.push_back({"[" + (cdef.name.empty() ? std::string("Jogador") : cdef.name) + "]", pretty(q.name), q.ch >= 0 && q.ch < 20 ? std::string(" (") + CHAR_NAME[q.ch] + ")." : std::string(" (Comum)."), 0}); if (chat.size() > 6) chat.erase(chat.begin()); }
            if (show) { spawnFx("Dice_Item_Get_01", d.x, d.y + 70, 1); sfx("item_get", "ui_ok"); } } };
    auto takeAll = [&]() { for (auto& d : drops) if (!d.gone && d.dp.st == drp::FALL) takeDrop(d, false); drops.clear(); };   // [drops]
    auto loot = [&](Ent& m) { const DropTab& D = dropTab(order[0].substr(order[0].find_last_of('/') + 1), uiVar["diff"]); m.looted = true;    // 541 por monstro, igual ao video
        if (m.type->exp > 0) ftx.push_back({m.x, m.y + 50, 0, "EXP " + std::to_string((int)m.type->exp), 0});
        auto put = [&](Model* M, int gp, int it) { if (!M->mesh.nidx) { Ent e; e.dropGp = gp; e.dropItem = it; takeDrop(e, false); return; } Ent e; e.model = M; e.x = m.x; e.y = m.y + (it ? 48 : 0); e.dropGp = gp; e.dropItem = it;   // [drops]
            drp::spawn(e.dp, M == &mCoin[1] ? drp::GOLD : M == &mCoin[0] ? drp::SILVER : M == &mCard ? drp::CARD : drp::BOX, e.x, e.y); e.animT = gp ? e.dp.startF / 55.f : 0; sfx(it ? "item_new" : "coin_new"); drops.push_back(e); };   // [drops]
        int gp = D.g0 + rand() % (D.g1 - D.g0 + 1), n = itn::coins(m.boss); /* [itens] */ if (n > gp) n = gp; for (int i = 0; i < n; i++) { int g = gp / n + (i < gp % n); put(&mCoin[m.boss || g >= 100], g, 0); }
        if (int id = D.ids.empty() ? 0 : itn::roll(D.ids, D.ch, m.boss, dungeonLv)) { /* [itens] qualquer personagem */ auto i = itemDb.find(id); if (i != itemDb.end()) { std::string sl = lower(i->second.slot); int k = itn::boxOf(sl); /* [itens] */ put(lower(i->second.name).find("card") != std::string::npos || lower(i->second.name).find("carta") != std::string::npos ? &mCard : &mBox[k], 0, id); } }
        if (int cm = craft::contDrop(dungOf(order[0].substr(order[0].find_last_of('/') + 1)), m.boss)) if (rand() % 3) /* [itens] 2/3 */ put(&mBox[1], 0, cm); };   // [forja] onix do continente
    int comboN = 0, comboMax = 0; (void)comboMax; bool gComboNew = false, gComboEnd = false;   // [ritmo] janela do combo em rank.h
    static trg::System TR; static int trgNext = -1; static float trgWinT = -1; static bool trgAuto = false, trgHasWin = false; static std::map<int, std::string> dtId;
    if (FILE* f = fopen((root + "/stages/dtid.txt").c_str(), "r")) { int i; char n[128]; while (fscanf(f, "%d %127s", &i, n) == 2) dtId[i] = n; fclose(f); }
    TR.loadWalls(root + "/stages/walls.txt");
    TR.host.monstersAlive = [&] { int n = (int)S.pending.size(); for (auto& m : S.mobs) if (!m.dead && !m.gone) n++; return n; };
    static std::set<int> trgDead, trgSlots;   // vagas cujo monstro ja morreu / vagas que a sala usa
    auto slotMob = [&](int slot) -> Ent* { Ent* r = nullptr; for (auto& m : S.mobs) if (m.slot == slot && !m.gone && (!r || r->dead)) r = &m; return r; };
    TR.host.monHp = [&, slotMob](int slot) -> float { if (Ent* m = slotMob(slot)) return m->dead ? 0 : m->hp / fmaxf(1, m->maxHp); return trgDead.count(slot) ? 0.f : -1.f; };
    TR.host.monState = [&, slotMob](int slot) -> int { if (Ent* m = slotMob(slot)) return m->dead ? 0 : 1; if (trgDead.count(slot)) return 0; for (auto& m : S.pending) if (m.slot == slot) return 1; return trgSlots.count(slot) ? 0 : -1; };   // sorteio que falhou ou monstro sem modelo conta como morto
    TR.host.monPos = [&, slotMob](int slot, float& x, float& y) { Ent* m = slotMob(slot); if (!m || m->dead) return false; x = m->x; y = m->y; return true; };
    TR.host.spawnMon = [&](const trg::MonSpawn& d) { for (auto it = S.pending.begin(); it != S.pending.end(); ++it) if (it->slot == d.slot && fabsf(it->x - d.x) < 2 && fabsf(it->y - d.y) < 2) { if (getenv("GCTEST_TRDBG")) printf("onda por gatilho: vaga %d %s\n", d.slot, it->type->name.c_str()); trgDead.erase(d.slot); S.mobs.push_back(*it); S.pending.erase(it); break; } };
    TR.host.deleteMon = [&](int slot) { for (auto& m : S.mobs) if ((slot < 0 || m.slot == slot) && !m.dead) { m.hp = 0; m.dead = m.gone = m.looted = true; if (m.slot >= 0) trgDead.insert(m.slot); } };
    TR.host.nextStage = [&](int n) { trgNext = n; }; TR.host.win = [&] { if (trgWinT < 0) trgWinT = 0; };
    TR.host.movePlayer = [&](float x, float y, bool r) { if (stageT < 0.5f) return; hero.x = fminf(fmaxf(x, 20), S.worldW - 20); hero.y = y + 3; hero.vx = hero.vy = 0; hero.dir = r ? 1 : -1; };
    TR.host.damage = [&](const trg::DamageDef& d) { auto i = dtId.find(d.id); if (i == dtId.end()) return; Hazard h{i->second, d.x, d.y, d.recycle, d.start, d.dur, d.life, d.dir, (int)gHaz.size() + 1}; gHaz.push_back(h); fprintf(stderr, "perigo %s x=%.0f y=%.0f rec=%.2f\n", h.dt.c_str(), h.x, h.y, h.rec); };
    TR.host.fx = [&](const char* n, float x, float y) { spawnFx(n, x, y, 1); };
    TR.host.embark = [&](int type, int slot, float x, float y, bool r) { mnt::add(type, slot, x, y, r); };   // [montaria]
    TR.host.freeze = [&](bool player, int, bool canMove) { if (player) trgFreeze = !canMove; };
    // [clima] dialogos, titulo, HP por gatilho, desafio, agua
    dlg::load(root); wth::root = root; loadFx(root + "/clima/fx"); static std::vector<FxInst> uiInst; static std::vector<Particle> uiParts; dlg::instant = (getenv("GCTEST_NOSTORY") || getenv("GCTEST_KEYS")) && !getenv("GCTEST_DLG");
    fxSwap = wth::dust; wth::fx = [](const char* n, float x, float y) { spawnFx(n, x, y, 1); };
    dlg::uiFx = [](const std::string& n) { std::swap(fxInst, uiInst); std::swap(parts, uiParts); spawnFx(n, 522 * W / 1024.f, H - 225 * H / 768.f, 1); std::swap(fxInst, uiInst); std::swap(parts, uiParts); };
    dlg::reward = [&](const dlg::SubjDef& d) { if (!d.item || !itemDb.count(d.item)) return; int it = forHero(d.item, uiVar["char"]); if (!it) return; for (int i = 0; i < d.n; i++) inventory.push_back(it); toast(dlg::subjTitle + ": " + pretty(itemDb[d.item].name) + " x" + std::to_string(d.n)); };
    TR.host.dialogueOpen = [] { return dlg::isOpen(); }; TR.host.openDialogue = [](const std::string& n) { dlg::heroChar = uiVar["char"]; dlg::open(n); }; TR.host.title = [](int id) { dlg::showTitle(id); };
    TR.host.subject = [&](int n) { dlg::heroChar = uiVar["char"]; dlg::subject(n, comboN); };
    TR.host.setHp = [&, slotMob](bool pl, int slot, float v) { if (pl) { if (slot != 0 || hero.state == S_DIE) return; hero.hp = fminf(playerHpMax, fmaxf(0, v)); fprintf(stderr, "gatilho: HP do jogador = %.0f\n", hero.hp); if (hero.hp <= 0) { setState(hero, S_DIE, A_DIE); csfx("die", "elesis_die"); } } else if (Ent* m = slotMob(slot)) if (!m->dead) m->hp = fminf(m->maxHp, fmaxf(0, v)); };
    auto enterStage = [&](int idx, bool resetHp) {
        dropZones = drp::zones(dungOf(order[0].substr(order[0].find_last_of('/') + 1)), idx);   // [drops]
        takeAll(); ftx.clear(); stageT = 0; if (idx == 0) { gCombo.clear(); gMove.cancel(); comboN = comboMax = 0; score = 0; dunGp = 0; }
        if (idx == 0) loadPlayer(uiVar["char"]);
        if (idx == 0) { if (!itn::keepRev) itn::revUsed = 0; itn::expire(); } itn::keepRev = false;   // [itens]
        if (idx == 0) { dungeonKills0 = kills; dungeonT0 = SDL_GetTicks() / 1000.f; gDmgIn = 0; dungeonExp = 30.f * order.size();
            if (FILE* f = fopen((root + "/stages/dungeons.txt").c_str(), "r")) { char l[512]; std::string first = order[0].substr(order[0].find_last_of('/') + 1);
                while (fgets(l, sizeof l, f)) if (strstr(l, (" " + first).c_str())) { dungeonExp = expc::byDiff(kv(l, " exp=", dungeonExp), kv(l, "exp_hard=", 0), uiVar["diff"]); /* [telas] */ dungeonLv = kv(l, " lv=", 1); break; } fclose(f); } }
        for (auto* T : S.types) delete T;   // libera tipos do estagio anterior (texturas ficam no cache)
        S.types.clear();
        gNowStage = order[idx].substr(std::min(order[idx].size(), root.size() + 8)); if (!mgame::enter(S, order[idx])) loadStage(S, order[idx]); if (modes::run.inf()) { dungeonExp = 0; dungeonLv = modes::run.q->lv; } if (modes::run.c) { dungeonLv = modes::run.c->lv; if (!S.types.empty()) dungeonExp = S.types[0]->exp * modes::run.c->exp; }   // [modos]
        mnt::root = root; mnt::clear(stageNo(order[idx], idx)); gob::enter(root, order[idx]); gob::clearThings(); /* [montaria] */ trgNext = -1; trgWinT = -1; trgFreeze = false; gHaz.clear(); if (idx == 0) TR.newRun(); TR.load(order[idx] + "/triggers.txt"); trgDead.clear(); trgSlots.clear();
        dlg::loadRoom(order[idx] + "/clima.txt"); wth::loadRoom(order[idx] + "/clima.txt"); uiInst.clear(); uiParts.clear();   // [clima]
        for (auto& T : TR.trigs) for (auto* L : {&T.ev, &T.act}) for (auto& e : *L) if (e.k == trg::A_MON) { trgSlots.insert(e.i(0)); bool hit = false; for (auto* V : {&S.mobs, &S.pending}) for (auto& m : *V) if (!hit && m.slot < 0 && fabsf(m.x - e.f(5)) < 2 && fabsf(m.y - e.f(6)) < 2) { m.slot = e.i(0); hit = true; } }
         trgAuto = TR.autoNext(); trgHasWin = false; { bool own = false; for (auto& T : TR.trigs) { for (auto& a : T.act) if (a.k == trg::A_WIN) trgHasWin = true; for (auto* L : {&T.ev, &T.act}) for (auto& e : *L) if ((e.k == trg::A_OBJ && e.i(2) == 2) || (e.k == trg::A_GATE && e.i(2, 1) == 1 && e.i(1) == 1)) own = true; }
            own = true;   // [montaria] nenhuma passagem estimada e necessaria: o jogador chega pela porta de entrada do gatilho, os chefes descem pela propria IA e karuel_08 sai por dialogo (docs/exe_montaria.md)
            {   // [montaria] saida = porta que algum gatilho abre (CTGChangeObjState), quando a do stage.txt e outra ou nao existe
                float ex, ey; bool same = false; for (auto& T : TR.trigs) for (auto& e : T.ev) if (e.k == trg::A_GATE && e.i(2, 1) && e.i(1) != 1 && TR.gateOpens(e.i(0)) && fabsf(e.f(5) - S.gateX) < 40 && fabsf(e.f(6) - S.gateY) < 60) same = true;
                if (!same && TR.exitGate(0, ex, ey)) { fprintf(stderr, "saida pelo gatilho: %.0f,%.0f (era %.0f,%.0f)\n", ex, ey, S.gateX, S.gateY); S.gateX = fminf(ex, S.worldW - 30); float g = groundUnder(S, S.gateX, ey + 20, false); S.gateY = g > ey - 120 ? g : ey;
                    if (g <= ey - 120) { float bd = 1e18f; for (auto& p : S.plats) { float qx = fminf(fmaxf(S.gateX, p.x1 + 30), p.x2 - 30), qy = p.y1, d = hypotf(qx - ex, qy - ey); if (d < bd) { bd = d; S.gateX = qx; S.gateY = qy; } } } } }   // [EST] ponto fora do mapa (temple_of_circulation_01): plataforma mais proxima
            if (own || trgAuto) { S.pads.erase(std::remove_if(S.pads.begin(), S.pads.end(), [](const Pad& z) { return z.est; }), S.pads.end()); S.warps.erase(std::remove_if(S.warps.begin(), S.warps.end(), [](const Warp& w) { return w.est; }), S.warps.end()); } }   // passagem improvisada so onde os gatilhos nao resolvem
        { const gcsys::Stats sb = sysBonus(true); float ap = equipStat(&ItemDef::atk), dp = equipStat(&ItemDef::def);
            gCritP = fminf(60, 5 + sb.crit + equipStat(&ItemDef::crit)); gCritM = 1.5f + fminf(150, sb.critDmg) / 100; gSpAtk = sb.spAtk * hstat::HIT; gExpMul = 1 + fminf(200, fmaxf(0, sb.expBonus)) / 100; gDefMul = hstat::hurtMul(dp);
            gGpMul = 1 + fmaxf(0, sb.gpBonus) / 100; gMpRec = 1 + fmaxf(0, sb.mpRec) / 100; gHpRec = fmaxf(0, sb.hpRec) / 100 / 60; gDark = sb.darkDmg * hstat::HIT; gSpDefMul = 1; gExpMul += itn::gainAdd(); gGpMul += itn::gainAdd(); itn::hpD = sb.hpDrain; itn::mpD = sb.mpDrain; /* [itens] */   // [EST] HP: % do maximo por minuto; dano sombrio soma direto. Defesa especial: no original so conta contra jogadores
            for (auto& G : herocoll::groups) if (!herocoll::claimed.count(G.key) && herocoll::progress(G, [](int c) { return !owned(c) ? 0 : c == gActive ? plLevel : charProg[c].lv; }) >= G.goal) { herocoll::claimed.insert(G.key); gpCoins += G.gp; cashCoins += G.vp; toast("Conquista: " + G.name + "  +" + dots(G.vp) + " VP"); }
            playerHpMax = equipStat(&ItemDef::hp); playerAtk = ap * hstat::HIT; fprintf(stderr, "heroi nv=%d ataque=%.0f defesa=%.0f hp=%.0f\n", plLevel, ap, dp, playerHpMax); }
        { long now = (long)time(nullptr); gExpMul += gAgit.bonus(1, now); gGpMul += gAgit.bonus(2, now); playerAtk *= 1 + gAgit.bonus(3, now); gDefMul *= 1 - gAgit.bonus(4, now); playerHpMax *= 1 + gAgit.bonus(5, now); if (gAgit.bonus(1, now) + gAgit.bonus(2, now) + gAgit.bonus(3, now) + gAgit.bonus(4, now) + gAgit.bonus(5, now) > 0) fprintf(stderr, "fruta da casa: ataque=%.0f hp=%.0f\n", playerAtk, playerHpMax); }   // [agit] fruta do dia
        float keepHp = hero.hp; hero = Ent(); hero.model = &pm; { rules::Point a = rules::arrival(false, {S.startX, S.startY}, idx > 0 && S.inX > 0, {S.inX, S.inY});   // da 2a sala em diante chega pela porta oposta a saida
            hero.x = fminf(fmaxf(a.x, 20), S.worldW - 20); hero.y = a.y + 5; hero.dir = S.gateX > 0 && S.gateX < hero.x ? -1.f : 1.f; float ex, ey; bool er; if (TR.entry(0, ex, ey, er) && ex > 0 && ex < S.worldW) { hero.x = fminf(fmaxf(ex, 20), S.worldW - 20); hero.y = ey + 5; hero.dir = er ? 1.f : -1.f; } }
        gCam.reset(hero.x, hero.y, S.worldW, 1e6f /* [movimento] sem limite de cima */, W, H, roomZoom(root, order[idx])); gBossCam = false; gSpecT = 0; for (float& c : gBgC) c = 255;
        hero.maxHp = playerHpMax; hero.hp = resetHp || keepHp <= 0 ? playerHpMax : fminf(playerHpMax, keepHp + playerHpMax * 0.3f);
        fxHp = skillfx::maxHpMul(); playerHpMax *= fxHp; hero.maxHp = playerHpMax; hero.hp = resetHp || keepHp <= 0 ? playerHpMax : fminf(playerHpMax, keepHp + playerHpMax * 0.3f); hero.hpShow = hero.hp; buffs::onStage(); stt::onStage(); if (idx == 0) skillfx::onStage(hero.hp, playerHpMax, mp); else if (resetHp) { skillfx::onDeath(); buffs::onDeath(); }
        hero.hpShow = hero.hp; projs.clear(); dob::reset(); msg = (S.boss && !hud.ok) ? "BOSS" : ""; msgT = (S.boss && !hud.ok) ? 2.5f : 0; bossAlarmT = 0;   // [ritmo] chefe comum nao tem alerta nesta build
        if (idx == 0) { float hs = 0; for (auto* V : {&S.mobs, &S.pending}) for (auto& m : *V) hs += m.maxHp; int id = dungOf(order[0].substr(order[0].find_last_of('/') + 1)); if (id < 0) id = dungOf(pickedDungeon); gRank.begin(id, uiVar["diff"], hs * order.size(), playerHpMax);   // [ritmo]
            fprintf(stderr, "nota: dungeon %d dif %d total=%.0f queda=%.3f/q apanhar=%.2f\n", id, uiVar["diff"], gRank.row.total, gRank.row.dec, gRank.row.hit); }
        for (auto& Ly : S.layers) bindTex(Ly.t.id);   // sobe o cenario antes de comecar (sem engasgo ao andar)
        stageBgm(S.bgm, 0, false, -1, true);
    };
    if (!getenv("GCTEST_MUTE") && audioInit()) fprintf(stderr, "audio: %d entradas\n", (audioLoad((root + "/rank").c_str()), audioLoad((root + "/sound").c_str())));
    if (!snd::load(root)) fprintf(stderr, "sem sndrules.txt\n");   // [drops]
    if (FILE* f = fopen((root + "/sound/charsfx.txt").c_str(), "r")) { char l[512], k[32], a[128], fn[256]; int fr; while (fgets(l, sizeof l, f)) if (sscanf(l, "snd %31s %127s %d %255s", k, a, &fr, fn) == 4) allSnd[std::string(k) + ":" + a].push_back({fr, fn}); fclose(f); loadedChar = -999; loadPlayer(-1); }
    gRoot = root; loadItems(root + "/items"); gcaudio::S().bgmFile["modo_infinito"] = "../modos/sound/bgm/Theme_Karuel.mp3";   // [modos]
    if (!modes::infs.empty()) for (auto& b : {std::make_pair("mapa_alcubra", "infinito_aton_00"), std::make_pair("mapa_archimedia", "infinito_arquimidia_00")}) if (screens.count(b.first) && !screens[b.first].on.count("d07")) screens[b.first].on["d07"] = {std::string("pick_dungeon ") + b.second, "goto sala_dungeon"};   // [modos] botoes do mapa que estavam sem fase
    for (auto& q : modes::infs) { dungIds[q.slug] = q.id; dungName[q.id] = q.name; heroDung.push_back({q.lv, q.slug}); } for (size_t i = 0; i < modes::cruz.size(); i++) { dungIds[modes::cruz[i].slug] = 2000 + (int)i; dungName[2000 + (int)i] = "Cruzada: " + modes::mons[modes::cruz[i].mon].name; }   // [modos]
    { std::set<int> had; for (auto& kv : itemDb) had.insert(kv.first); std::string d0 = itemDir; loadItems(root + "/sysitems"); itemDir = d0; for (auto& kv : itemDb) if (!had.count(kv.first)) sysItemIds.insert(kv.first); }
    {   // [forja] itens da oficina; niveis e raridades para as regras
        std::map<int, ItemDef> old = itemDb; std::string d0 = itemDir; loadItems(root + "/craft"); itemDir = d0; for (int k : {42370, 42380, 42390, 43480, 43490, 38850, 38860}) if (itemDb.count(k) && !old.count(k)) { gPetIc[k] = itemDb[k]; itemDb.erase(k); } for (auto& kv : itemDb) if (!old.count(kv.first)) sysItemIds.insert(kv.first); craft::loadPets(root + "/craft"); borrowIcons();
        craft::host.slot = [](int id) { auto i = itemDb.find(id); return i == itemDb.end() ? std::string() : i->second.slot; };
        craft::host.grade = [](int id) { auto* r = gSys.recipeFor(id); return r && r->grade > 0 ? r->grade : 0; };   // sem receita: comum [EST]
        craft::host.level = [](int id) { static std::map<int, int> m; auto k = m.find(id); if (k != m.end()) return k->second; auto i = itemDb.find(id); int lv = i == itemDb.end() ? 1 : (int)i->second.lv;   // item de receita sem nivel nos dados: faixa do elemento usado [INF]
            if (auto* r = gSys.recipeFor(id)) for (auto& q : r->mats) lv = std::max(lv, q.first >= 440800 && q.first <= 440820 ? 72 : q.first >= 440770 && q.first <= 440790 ? 57 : q.first >= 440740 && q.first <= 440760 ? 42 : q.first >= 301710 && q.first <= 301730 ? 30 : 1); return m[id] = lv; };
        gSys.yieldHook = [](int id) { return craft::yield(id); }; }
    loadCoordi(root + "/coordi"); loadEquip(root); neck::load(root + "/fx/neck.txt"); loadBuffParts(root); { std::set<int> had; for (auto& kv : itemDb) had.insert(kv.first); std::string d0 = itemDir; loadItems(root + "/setitems"); itemDir = d0; for (auto& kv : itemDb) if (!had.count(kv.first)) sysItemIds.insert(kv.first); loadBoxes(root + "/setitems/boxes.txt"); } for (int k : {craft::REMOVER + 0, craft::STONE + 0}) if (itemDb.count(k)) itemDb[k].slot = "sistema";   /* [forja] vinham como acessorio */ itn::load(root); /* [itens] */ applyItemBase(); loadPotions(root + "/items"); epic::load(root); /* [telas] */ loadFx(root + "/fx"); rank::load((root + "/rank/rank.txt").c_str()); dob::load(root); stt::load(root); stt::onConfuse = [](int uid, float t) { if (uid < 0) buffs::giveHero(buffs::CONFUSION, t); else buffs::giveMon(uid, buffs::CONFUSION, t); }; skillfx::aiSeesHide = true; loadSkills(root); if (!skillfx::load(root + "/skillfx")) fprintf(stderr, "sem skillfx\n"); loadFont(root + "/ui/font.ttf"); gSys.load(root);
    SU.b.sys = &gSys; SU.b.inv = &inventory; SU.b.eq = equipped; SU.b.nEq = N_EQ; SU.b.gp = &gpCoins; SU.b.vp = &cashCoins;   // VP = Cash
    SU.b.level = [] { return plLevel; };
    SU.b.heroStage = [](const std::string& id) { std::string n = SU.modeName(id); if (!n.empty()) for (auto& d : dungIds) if (pretty(dungName[d.second]) == n) return d.first; return std::string(); };
    SU.b.itemName = [](int id) { auto i = itemDb.find(id); return i == itemDb.end() ? std::string() : pretty(i->second.name); };
    SU.b.itemSlot = [](int id) { auto i = itemDb.find(id); return i == itemDb.end() ? std::string() : i->second.slot; };
    SU.b.gainExp = [](float e) { gainExp(e); }; SU.b.save = [] { saveGame(); }; SU.b.sfx = [](const char* n) { sfx(n); }; SU.load(root);
    struct PetDef { int id; std::string name, fx; float dmg = 9, mpRegen = 0.00071f, scale = 1; std::string model, tex, aIdle, aWalk, aSkill; float heal = 0; int healF = -1; };
    std::map<int, PetDef> petDb;
    if (FILE* f = fopen((root + "/pets/pets.txt").c_str(), "r")) { char l[1024];
        while (fgets(l, sizeof l, f)) { if (strncmp(l, "pet ", 4)) continue; PetDef d; d.id = atoi(l + 4); if (!d.id) d.id = 999;   /* Luna: 0 = sem pet */ if (const char* us = strpbrk(l + 4, " _")) if (*us == '_') d.id = skillfx::petKey(d.id, atoi(us + 1)); auto sv = [&](const char* k) { char b[256] = ""; if (const char* p = strstr(l, k)) sscanf(p + strlen(k), "%255s", b); return std::string(b); };
            d.name = sv(" name="); d.model = sv(" model="); d.tex = sv(" tex="); d.aIdle = sv(" anim_idle="); d.aWalk = sv(" anim_walk="); d.aSkill = sv(" anim_skill="); d.fx = sv(" fx=");
            { auto h = sv(" heal="); if (!h.empty()) sscanf(h.c_str(), "%f@%d", &d.heal, &d.healF); } d.dmg = kv(l, " skill_dmg=", 9); d.mpRegen = kv(l, " mp_regen=", 0.00071f); d.scale = kv(l, " scale=", 1); int it = (int)kv(l, " item=", 0);
            petDb[d.id] = d; if (it && d.id < 1000) { petByItem[it] = d.id; if (!itemDb.count(it)) { ItemDef pi; pi.id = it; pi.name = pretty(d.name); pi.slot = "pet"; pi.price = 1500; itemDb[it] = pi; } else if (itemDb[it].slot != "pet") { itemDb[it].slot = "pet"; itemDb[it].ch = -1; itemDb[it].price = std::max(1500, (int)itemDb[it].price); } } } fclose(f); for (auto& kv : skillfx::petItems) if (!itemDb.count(kv.first)) { ItemDef pi; pi.id = kv.first; pi.slot = "consumivel"; pi.name = kv.second.op == "feed" ? "Ração de Pet" : kv.second.op == "regress" ? "Livro de Regressão de Pet" : "Evolução de Pet" + (kv.second.minLv ? " Nv" + std::to_string(kv.second.minLv) : std::string()); pi.price = kv.second.op == "feed" ? 500 : 3000; itemDb[kv.first] = pi; }   // [EST] precos
        /* [EST] preco: pets eram cash */ for (auto& q : gPetIc) { auto i = itemDb.find(q.first); if (i != itemDb.end() && !i->second.icon.id) { i->second.name = q.second.name; i->second.icon = q.second.icon; i->second.u = q.second.u; i->second.v = q.second.v; i->second.w = q.second.w; i->second.h = q.second.h; } }   // [forja] nome e icone reais
        fprintf(stderr, "pets: %zu\n", petDb.size()); }
    gDrawPet = [&](int id, float x, float y, float w, float h, float tm) {   // mascote 3D na Colecao (pixels, y para baixo)
        static int cur = -1; static Model M; static float hu = 1; auto* cw = id < 0 ? craft::costume(-id) : nullptr; auto it = petDb.find(cw ? craft::petKey(cw->pet) : id);   /* [forja] id < 0 = fantasia */ if (it == petDb.end()) return;
        if (cur != id) { cur = id; auto& d = it->second; std::string pd = root + "/pets/"; M = Model(); M.mesh = loadModel(cw ? cw->model : pd + d.model); M.tex = loadTex(cw ? cw->tex : pd + d.tex); M.anims[A_IDLE] = loadAnim(pd + d.aIdle); if (M.mesh.nidx) fitModel(M, 100); hu = M.scale > 0 ? 100 / M.scale : 1; }
        const Anim& an = M.get(A_IDLE); if (!M.mesh.nidx || !an.nframes) return;
        float sc = h * 0.86f / hu, A = 0.75f, c = cosf(A), q = sinf(A), sx = 2 * sc / W, sy = 2 * sc / H, k = 0.2f, ox = c * M.cx + q * M.cz;
        glClear(GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glUseProgram(pSkin); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3); glUniform4fv(sBones, an.nbones * 3, &an.m[size_t(int(tm * an.fps) % an.nframes) * an.nbones * 12]);
        float mvp[16] = {sx * c, 0, -k * q, 0, 0, sy, 0, 0, sx * q, 0, k * c, 0, 2 * (x + w / 2) / W - 1 - sx * ox, 1 - 2 * (y + h * 0.95f) / H - sy * M.cy, 0, 1};
        glUniformMatrix4fv(sMVP, 1, GL_FALSE, mvp); glUniform4f(sTint, 1, 1, 1, 1); glUniform4f(sAdd, 0, 0, 0, 0); if (optToon) glUniform3f(sSh, 1.012f, 0.862f, 0.854f); else glUniform3f(sSh, 1.098f, 1.082f, 1.098f); glUniform3f(sLt, 1.098f, 1.082f, 1.098f); glUniform3f(sLight, 0.62f * q + 0.31f * c, 0.72f, -0.62f * c + 0.31f * q); glUniform4f(sEdge, 2.f / W, 2.f / H, 0, 0);
        bindTex(M.tex.id ? M.tex.id : whiteTex); glBindBuffer(GL_ARRAY_BUFFER, M.mesh.vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, M.mesh.ibo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, (void*)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 36, (void*)12); glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 36, (void*)20); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 36, (void*)24);
        glDrawElements(GL_TRIANGLES, M.mesh.nidx, GL_UNSIGNED_SHORT, 0); if (optEdge) { glUniform4f(sAdd, 0.196f, 0.196f, 0.196f, 1); glUniform4f(sEdge, 2.f / W, 2.f / H, 1.f, 0.004f); glDrawElements(GL_TRIANGLES, M.mesh.nidx, GL_UNSIGNED_SHORT, 0); } glDisable(GL_DEPTH_TEST); };
    Model petModel; Ent pet; int petLoaded = -1; float petMp = 0; static petai::Pet petAI; static Anim petMot[petai::MOTIONS]; static auto petCfg = petai::loadDefs((root + "/pets/pets.txt").c_str()); petAI.autoFire = getenv("GCTEST_AUTOPLAY") != nullptr;
    auto loadPet = [&]() { int pk = skillfx::petActiveKey(activePet); auto* cw = pk == activePet ? craft::worn(activePet) : nullptr; static int cwOn = 0; int cwId = cw ? cw->item : 0; if (pk == petLoaded && cwId == cwOn) return; petLoaded = pk; cwOn = cwId;   // [forja] fantasia
        petModel = Model(); auto it = petDb.find(pk); if (it == petDb.end()) return;
        std::string pd = root + "/pets/"; auto& d = it->second; petModel.mesh = loadModel(pd + d.model); petModel.tex = loadTex(pd + d.tex); if (cw) { petModel.mesh = loadModel(cw->model); petModel.tex = loadTex(cw->tex); }   // [forja]
        petModel.anims[A_IDLE] = loadAnim(pd + d.aIdle); petModel.anims[A_WALK] = loadAnim(pd + d.aWalk); petModel.anims[A_ATK1] = loadAnim(pd + d.aSkill);
        if (petModel.mesh.nidx) fitModel(petModel, 70, 320 * d.scale); pet = Ent(); pet.model = &petModel;
        std::string pf = pd + d.model.substr(0, d.model.find('/')) + "/"; petai::Def pdx = petCfg.count(pk) ? petCfg[pk] : petai::Def();   // movimentos e regras deste mascote
        for (int q = 0; q < petai::MOTIONS; q++) { char mf[16]; snprintf(mf, sizeof mf, "m%02d.bin", q); petMot[q] = q == petai::WAIT ? petModel.anims[A_IDLE] : q == petai::MOVE ? petModel.anims[A_WALK] : q == petai::ATTACK ? petModel.anims[A_ATK1] : exists(pf + mf) ? loadAnim(pf + mf) : Anim(); pdx.frames[q] = petMot[q].nframes; }
        petAI.def = pdx; petAI.reset(); }; { const char* sd = getenv("GC_SAVEDIR"); gSaveDir = sd ? sd : root; } savePath = gSaveDir + "/save.txt"; loadGame(); for (int q : cashIds) { auto& d = itemDb[q]; if (d.attr && !d.nsel && !gSys.st.itemAttrs.count(q)) gSys.rollAttributes(q, d.attr); } epic::roll(); /* [telas] */ { auto fix = [](int* eq) { bool nk = false; for (int q = 0; q < N_EQ; q++) { int e = eq[q]; if (!e) continue; bool box = boxDb.count(e) > 0, two = neck::items.count(e) && nk; if (neck::items.count(e)) nk = true; if (box || two) { inventory.push_back(e); eq[q] = 0; } } }; fix(equipped); for (auto& c : charProg) if (c.first != gActive) fix(c.second.eq); } itn::afterLoad(); /* [itens] */ startTrio(); if (const char* e = getenv("GCTEST_CHAR")) { uiVar["char"] = atoi(e); uiVar["job"] = getenv("GCTEST_JOB") ? atoi(getenv("GCTEST_JOB")) : 0; CharProg& c = charProg[uiVar["char"]]; c.lv = plLevel; c.exp = plExp; c.jobs = 3; c.job = uiVar["job"]; memcpy(c.eq, equipped, sizeof equipped); gActive = uiVar["char"]; } if (charProg.empty() && getenv("GCTEST_NOMENU")) { grantChar(uiVar["char"]); setChar(uiVar["char"]); } bindPath = gSaveDir + "/binds.txt"; loadBinds(); gKbd = SDL_NumJoysticks() == 0;
    if (const char* lq = getenv("GCTEST_LEARN")) { std::istringstream lis(lq); int li; while (lis >> li) learned.insert(li); gReloadChar = true; }   // [golpes] teste: skills aprendidas ("208 1186")
    applyPrices(root); herocoll::load(root + "/progress/herocoll.txt");
    loadScreens(root + "/ui");
    bool useMenus = !screens.empty() && !getenv("GCTEST_NOMENU");
    if (getenv("GCTEST_SCROLL")) { int r = scrollTest(); SDL_Quit(); return r ? 3 : 0; }   // [pergaminhos] teste
    if (const char* e = getenv("GCTEST_EV")) { if (*e == '2') runMinigames(win); else runEvents(win); SDL_Quit(); return 0; }   // [eventos] teste
    if (getenv("GCTEST_MINI")) { runMinigames(win); SDL_Quit(); return 0; }
    if (const char* sn = getenv("GCTEST_SCREEN")) { if (getenv("GCTEST_PICK")) pickedDungeon = getenv("GCTEST_PICK"); runScreen(win, sn, false, nullptr); SDL_Quit(); return 0; }
    std::string rsm = getenv("GC_RESUME") ? getenv("GC_RESUME") : ""; if (!rsm.empty()) setenv("GC_RESUME", "", 1);   // F5: volta ao mesmo ponto
    if (useMenus && rsm.rfind("stage ", 0) == 0 && rsm.size() > 6) { buildOrder(root + "/stages/" + rsm.substr(6)); stageIdx = 0; }
    else if (useMenus) { std::string r = "back", s0 = rsm.rfind("screen ", 0) == 0 ? rsm.substr(7) : "titulo"; if (s0.rfind("loading", 0) == 0 || s0 == "resultado_dungeon" || s0 == "sala_dungeon") s0 = "mapa_mundi"; while (r == "back") { r = runScreen(win, s0, autoplay, nullptr); s0 = "titulo"; } if (r == "exit") { SDL_Quit(); return 0; } if (r.rfind("start_dungeon ", 0) == 0) buildOrder(dungeonDir(r.substr(14))); stageIdx = 0; }
    enterStage(stageIdx, true);
    if (const char* ds = getenv("GCTEST_DROPSIM")) {   // [itens] teste: conta o que cai em N monstros comuns e N/20 chefes
        Ent m0; bool ok = false; for (auto* V : {&S.mobs, &S.pending}) for (auto& q : *V) if (!ok && q.type) { m0 = q; ok = true; } int N = atoi(ds); if (ok) for (int bo = 0; bo < 2; bo++) { long coin = 0, item = 0, gp = 0; std::map<std::string, int> sl; std::map<int, int> who; int n = bo ? N / 20 : N;
            for (int i = 0; i < n; i++) { drops.clear(); Ent m = m0; m.boss = bo; loot(m); for (auto& d : drops) { if (d.dropGp) { coin++; gp += d.dropGp; } if (d.dropItem) { item++; auto& q = itemDb[d.dropItem]; sl[q.slot]++; who[q.ch]++; } } } drops.clear(); ftx.clear(); { int me = who[uiVar["char"]], al = who[-1]; printf("DONOS heroi=%d outros=%ld todos=%d\n", me, item - me - al, al); }
            printf("DROPSIM %s dif%d %s n=%d por 100: moedas=%.1f itens=%.2f total=%.1f gp=%.0f |", order[0].substr(order[0].find_last_of('/') + 1).c_str(), uiVar["diff"], bo ? "chefe" : "comum", n, coin * 100. / n, item * 100. / n, (coin + item) * 100. / n, gp * 100. / n); for (auto& q : sl) printf(" %s=%.2f", q.first.c_str(), q.second * 100. / n); printf(" | donos=%zu\n", who.size()); }
        int nr = 0; printf("RAROS lv=%.0f:", dungeonLv); for (int id : itn::rareIds) if (rand() % (itn::rareIds.size() / 25 + 1) == 0 && nr++ < 25) printf(" [%s %s c%d n%.0f a%.0f]", itemDb[id].name.c_str(), itemDb[id].slot.c_str(), itemDb[id].ch, itn::realLv(itemDb[id]), itemDb[id].atk); printf("\n");
        fflush(stdout); SDL_Quit(); return 0; }

    FILE* log = fopen((root + "/perf.log").c_str(), "w");
    if (log) fprintf(log, "modo=jogo renderer=%s res=%dx%d estagios=%zu\n", (const char*)glGetString(GL_RENDERER), W, H, order.size());
    Uint64 freq = SDL_GetPerformanceFrequency(), t0 = SDL_GetPerformanceCounter(), last = t0, secStart = t0;
    int frames = 0, secFrames = 0, shownFps = 0; double minFps = 1e9;
    const char* atkTest = getenv("GCTEST_ATKTEST"); float atkTestT = 9; int atkTestI = -1, atkTestShot = -1;
    bool run = true, jumpHeld = false, atkHeld = false; float camX = 0, camY = 0; float deathT = 0;
    std::map<int, bool> btnSeen;

    while (run) {
        // ---------------- entrada
        SDL_Event ev; bool openEsc = false, openCfg = false;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) run = false;
            if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) { if (useMenus) openEsc = true; else run = false; }
            if (ev.type == SDL_JOYBUTTONDOWN && ev.jbutton.button == binds[B_MENU] && !inCombo(binds[B_MENU]) && useMenus) openEsc = true;
            if (ev.type == SDL_KEYDOWN && !ev.key.repeat) { gKbd = true; if (ev.key.keysym.scancode == kbinds[B_MENU] && useMenus) openEsc = true; if (ev.key.keysym.scancode == kbinds[B_CFG]) openCfg = true; }
            if (ev.type == SDL_JOYBUTTONDOWN) gKbd = false; if (ev.type == SDL_JOYBUTTONDOWN && ev.jbutton.button == binds[B_CFG] && !inCombo(binds[B_CFG])) openCfg = true;
            if (ev.type == SDL_JOYBUTTONDOWN && !btnSeen[ev.jbutton.button]) { btnSeen[ev.jbutton.button] = true; if (log) { fprintf(log, "botao %d pressionado\n", ev.jbutton.button); fflush(log); } }
        }
        { static bool mh = false, ch = false; const bool m1 = inCombo(binds[B_MENU]) && padOn(binds[B_MENU]), c1 = inCombo(binds[B_CFG]) && padOn(binds[B_CFG]); if (m1 && !mh && useMenus) openEsc = true; if (c1 && !ch) openCfg = true; mh = m1; ch = c1; }
        const Uint8* ks = SDL_GetKeyboardState(nullptr);
        int mx = 0;
        bool down = false, jump = ks[SDL_SCANCODE_SPACE] && kFree(SDL_SCANCODE_SPACE, 1), atk = ks[SDL_SCANCODE_LCTRL] && kFree(SDL_SCANCODE_LCTRL, 1);
        bool selB = false, startB = false; static bool whOpen = false; static int whSel = -1, whSp = -1, whPot = -1; static bool whForm = false; struct WhE { int kind, id; }; static std::vector<WhE> wheel;
        for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) {
            Uint8 hat = SDL_JoystickNumHats(j) ? SDL_JoystickGetHat(j, 0) : 0;
            if (hat & SDL_HAT_LEFT) mx = -1;
            if (hat & SDL_HAT_RIGHT) mx = 1;
            if (hat & SDL_HAT_DOWN) down = true;
            if (hat & SDL_HAT_UP) jump = true;
            int na = SDL_JoystickNumAxes(j), nb = SDL_JoystickNumButtons(j);
            if (na > 0) { int ax = SDL_JoystickGetAxis(j, 0); if (ax < -16000) mx = -1; if (ax > 16000) mx = 1; }
            if (na > 1 && SDL_JoystickGetAxis(j, 1) > 16000) down = true;
            (void)nb; if (na > 1 && SDL_JoystickGetAxis(j, 1) < -24000) jump = true;
        }
        // roda de skills e itens: qualquer toque no analogico direito abre; a direcao escolhe; soltar dispara; B cancela
        whSp = whPot = -1; whForm = false; { float ax = 0, ay = 0, mg = stickR(ax, ay, whOpen);
            if (const char* q = getenv("GCTEST_WHEEL")) { float a0, a1, g, tt = float(SDL_GetPerformanceCounter() - t0) / freq; if (sscanf(q, "%f-%f:%f", &a0, &a1, &g) == 3 && tt >= a0 && tt < a1) { ax = sinf(g * 0.0174533f); ay = -cosf(g * 0.0174533f); mg = 1; } }
            static bool cancel = false; const float dz = gDz / 100.f; if (mg < dz * 0.8f) { if (whOpen && whSel >= 0 && whSel < (int)wheel.size() && !cancel && hero.state != S_DIE) { auto& w = wheel[whSel]; if (w.kind == 0) whSp = w.id; else if (w.kind == 1) { auto r = skillfx::activate(w.id, hero.hp, playerHpMax, mp); sfx(r == skillfx::OK || r == skillfx::OFF ? "item_use" : "ui_back"); } else if (w.kind == 2) whPot = w.id; else if (w.kind == 4) sfx("ui_back"); else whForm = true; if (getenv("GCTEST_STICK")) printf("roda soltou tipo %d id %d\n", w.kind, w.id); } whOpen = false; whSel = -1; cancel = false; }
            else if ((mg > dz || whOpen) && !cancel && hero.state != S_DIE) { if (!whOpen) { whOpen = true; whSel = -1; sfx("ui_move"); wheel.clear(); for (int i = 0; i < 4; i++) if (pm.has(ATK[K_SP1 + i].anim)) wheel.push_back({0, i}); for (int id : skillfx::activables()) if (wheel.size() < 9) wheel.push_back({1, id});
                    if (int c = uiVar["char"]; !gForm.empty() || c == 4 || (c == 14 && uiVar["job"] >= 3)) wheel.push_back({3, 0}); for (int id : quickSlots()) wheel.push_back({2, id}); if (!wheel.empty()) wheel.insert(wheel.begin(), WhE{4, 0}); }   // cancelar: sempre em cima
                if (mg > dz + 0.04f && !wheel.empty()) { float a = atan2f(ax, -ay); if (a < 0) a += 6.2831853f; int n = (int)wheel.size(), k = int(a / 6.2831853f * n + 0.5f) % n; if (k != whSel) { whSel = k; sfx("ui_move"); } }
                if (actHeld(B_JMP)) { cancel = true; whOpen = false; whSel = -1; sfx("ui_back"); } } }
        {   // transformacao (form_*.txt: form_of <char> <job minimo>, mana, duracao em s)
            static bool fHeld = false; bool fp = whForm || actHeld(B_FORM) || (getenv("GCTEST_FORM") && gForm.empty() && (SDL_GetTicks() / 200) % 2); formCd -= 1.f / 60; 
            if (fp && !fHeld) { int cid = uiVar["char"], job = uiVar["job"];
                if (!gForm.empty()) { formSlot("off"); gForm.clear(); formT = 0; loadPlayer(cid); }
                else if (formCd <= 0) { std::string pick; float mana = 1, dur = 30;
                    bool alt = actHeld(B_DOWN); if (const char* tf = getenv("GCTEST_FORM")) alt = !strcmp(tf, "mdan") || !strcmp(tf, "rin_evil");   // baixo + transformar = segunda forma (Magnus Dan / Rin demonio)
                    for (const char* fn : {"wolf", "nephillim", "mdan", "rin_goddess", "rin_evil"}) { FILE* f = fopen((root + "/chars/form_" + fn + "/char.txt").c_str(), "r"); if (!f) continue; char l[512]; int fc = -1, fj = 99; float fm = 1, fd = 30;
                        while (fgets(l, sizeof l, f)) { sscanf(l, "form_of %d %d", &fc, &fj); if (!strncmp(l, "form_trigger", 12)) { const char* q = strstr(l, "mana="); if (q) fm = (float)atof(q + 5); } if (!strncmp(l, "form_duration ", 14)) { float v = (float)atof(l + 14); if (v > 0) fd = v; } } fclose(f);
                        if (fc == cid && job >= fj && (pick.empty() || fj >= 3) && (alt || (strcmp(fn, "rin_evil") && strcmp(fn, "mdan")))) { pick = fn; mana = fm; dur = fd; } }
                    if (!pick.empty() && mp >= mana) { mp -= mana; gForm = pick; formT = dur; formCd = 28; loadPlayer(cid); formSlot("start"); if (fmSnd.empty()) sfx("levelup"); } } }
            fHeld = fp; }
        if (actHeld(B_LEFT)) mx = -1; if (actHeld(B_RIGHT)) mx = 1; if (actHeld(B_DOWN)) down = true; if (actHeld(B_UP) || (actHeld(B_JMP) && !whOpen)) jump = true; if (actHeld(B_ATK)) atk = true;
        static int cfgPend = 0; if (const char* q = getenv("GCTEST_FNAT")) { static bool d = false; static const Uint32 f0 = SDL_GetTicks(); if (!d && SDL_GetTicks() - f0 > atof(q) * 1000) d = openCfg = true; } if (openCfg && !cfgPend) cfgPend = 1;   // [port]
        static int escPend = 0; static bool emoPend = false; static Uint32 emoT0 = 0;   // [menus] SELECT curto = emote; segurado = escolher
        selB = joyBtn(12); startB = joyBtn(13);   // Select+Start: sair (padrao dos ports)
        { static bool eh = false; const Uint8* kk = SDL_GetKeyboardState(nullptr); bool e = (padOn(12) && !startB) || kk[kbinds[B_ESC]] || (getenv("GCTEST_EMOTE") && gEmoteT <= 0); if (const char* q = getenv("GCTEST_SELECT")) { static Uint32 qs0 = SDL_GetTicks(); float a0, a1; if (sscanf(q, "%f-%f", &a0, &a1) == 2 && SDL_GetTicks() - qs0 >= a0 * 1000 && SDL_GetTicks() - qs0 < a1 * 1000) e = true; } bool ts = getenv("GCTEST_EMOTE"); if (e && !eh) emoT0 = SDL_GetTicks(); if (startB || escPend) emoT0 = 0; if (emoT0 && ((e && !eh && ts) || (!e && eh) || SDL_GetTicks() - emoT0 > ufx::HOLD_MS)) { bool lg = e && !ts; emoT0 = 0; if (gEmote && !lg) gEmoteT = nui::emoteDur(gEmote); else if (!ts) { emoPend = true; escPend = 1; } } eh = e && !(ts && gEmoteT > 0); }   // [menus]
        if (selB && startB) run = false;
        else if (cfgPend == 2) { cfgPend = 0; portConfig(win); last = SDL_GetPerformanceCounter(); continue; }
        else if (openEsc && !escPend) escPend = 1;   // desenha mais um quadro e guarda como fundo da janela
        if (escPend == 2) {   // menu ESC original
            escPend = 0;
            std::string r = runScreen(win, emoPend ? "emote_sel" : "menu_esc", false, log); emoPend = false;   // [menus]
            if (r == "exit") run = false; else if (r.rfind("start_dungeon ", 0) == 0) { buildOrder(dungeonDir(r.substr(14))); stageIdx = 0; enterStage(0, true); }
            last = SDL_GetPerformanceCounter(); continue;
        }

        Uint64 now = SDL_GetPerformanceCounter();
        float rdt = float(now - last) / freq; last = now; float t = float(now - t0) / freq;
        if (rdt > 0.25f) printf("engasgo %.2fs em t=%.1f\n", rdt, t);
        float dt = atkTest || ct::mode ? 1 / 55.f : rdt > 0.05f ? 0.05f : rdt; static float hitStop = 0; if (hitStop > 0) { hitStop -= dt; dt = 0; } if (whOpen) dt *= 0.2f; dt *= gCam.gameSpeed();   // hitstop: congela a logica no impacto; roda aberta: camera lenta
        if (gReloadChar && gForm.empty()) loadPlayer(uiVar["char"]);
        lvUpT -= dt; if (const char* mi = getenv("GCTEST_MPINI")) { static bool mo = false; if (!mo && t > 1) { mo = true; mp = (float)atof(mi); } } /* [movimento] teste: MP inicial */ if (getenv("GCTEST_FULLMP")) { mp = mpMax; for (float& c : spCd) c = 0; } mpMax = skillfx::mpMax(); if (const char* fm = getenv("GCTEST_FULLMP")) if (*fm == '4') mpMax = 4; if (hero.state != S_DIE) {
            if (fxHits) { skillfx::onHit(fxHits, fxCrit, hero.hp, playerHpMax, mp); fxHits = 0; fxCrit = false; }
            skillfx::tick(dt, hero.hp, playerHpMax, mp, hero.state == S_IDLE); buffs::tick(dt); mp = fmaxf(0, fminf(mpMax, mp + skillfx::mpRegen(gMpRegen) * stt::mpRate() * dt));
            { static const char* fs = getenv("GCTEST_STATUS"); static float ft = 0; if (fs) { ft += dt; if (ft > 2) { ft = -1e9f; auto e = stt::effs.find(fs); if (e != stt::effs.end()) { stt::put(stt::hero, &e->second, 4, false, 20); for (auto& m : S.mobs) stt::put(stt::mons[m.uid], &e->second, 4, false, playerAtk / 9.45f); fprintf(stderr, "estado %s aplicado\n", fs); } } static float lg = 0; if ((lg -= dt) <= 0) { lg = 0.5f; fprintf(stderr, "ST t=%.1f hp=%.1f mp=%.2f x=%.0f trava=%d mon=%.0f mx=%.0f\n", t, hero.hp, mp, hero.x, stt::heroLocked(), S.mobs.empty() ? 0 : S.mobs[0].hp, S.mobs.empty() ? 0 : S.mobs[0].x); } } }
            stt::tick(dt, [&](int uid, float d, float mpd) {   // pulso de dano por tempo
                if (uid < 0) { if (hero.state == S_DIE || hero.invul > 0) return; mp = fmaxf(0, mp - mpd * mpMax); if (d <= 0) return; d *= gDefMul; dnums.push_back({hero.x, hero.y + PLAYER_H, 0, (int)fmaxf(1, d), true}); gDmgIn += d; hero.hp = fmaxf(1, hero.hp - d); }   // [EST] o pulso nao mata o heroi
                else for (auto& m : S.mobs) if (m.uid == uid && !m.dead && !m.gone && d > 0) { d *= stt::monTaken(uid); dnums.push_back({m.x, m.y + m.type->hpx, 0, (int)fmaxf(1, d), false, 0}); m.hp = fmaxf(1, m.hp - d); } },   // [EST] a morte vem do proximo golpe
                [&](int uid, const std::string& fx, float x, float y) { if (uid < 0) spawnFx(fx, hero.x + x * hero.dir, hero.y + 50 + y, hero.dir); else for (auto& m : S.mobs) if (m.uid == uid && !m.gone) spawnFx(fx, m.x + x * m.dir, m.y + m.type->hpx * 0.5f + y, m.dir); });
            if (float hm = skillfx::maxHpMul(); fabsf(hm - fxHp) > 1e-4f) { playerHpMax *= hm / fxHp; hero.hp *= hm / fxHp; hero.maxHp = playerHpMax; fxHp = hm; }
            if (float cut = skillfx::takeCooldownCut()) for (float& c : spCd) c = fmaxf(0, c - cut); }
        if (gHpRec > 0 && hero.state != S_DIE) hero.hp = fminf(playerHpMax, hero.hp + playerHpMax * gHpRec * dt);
        for (auto& m : S.mobs) if (m.boss) { if (m.hpWas >= 0 && m.hp < m.hpWas) m.hpHitT = t; m.hpWas = m.hp; }
        for (auto& m : S.mobs) if (m.fxDotT > 0 && !m.dead) { m.fxDotT -= dt; m.hp = fmaxf(1, m.hp - m.fxDot * dt); } for (float& c : spCd) c = fmaxf(0, c - dt); if (gShieldT > 0 && (gShFx -= dt) <= 0) { gShFx = 1.5f; spawnFx("Arme01_Protection_from_Fire_Start_01", hero.x, hero.y + 50, 1); }   /* [EST] aura do escudo */ if (!gForm.empty() && (formT -= dt) <= 0) { formSlot("off"); gForm.clear(); loadPlayer(uiVar["char"]); } gShieldT -= dt; gAtkBuffT -= dt; gMpBuffT -= dt; if (gMpBuffT > 0) mp = fminf(mpMax, mp + gMpRegen * dt);
        if (fmT >= 0) { int a = fmT == 0 ? -1 : int(fmT * 55), b = int((fmT + dt) * 55); fmT += dt; for (auto& e : fmSnd) if (a < e.first && b >= e.first) playSfxEx(("@cs/" + e.second).c_str(), 1, snd::NET); for (auto& e : fmFx) if (a < e.frame && b >= e.frame) spawnFx(e.fx, hero.x + hero.dir * e.x, hero.y + e.y, hero.dir); if (fmT > 4) fmT = -1; }   // [drops]
        neck::refresh(); neck::tick(dt); mfx::update(S); buffFx(dt, hero.x, hero.y, hero.dir, PLAYER_H); updateFx(dt); hudFx([&] { updateFx(dt); }); gHeroX = hero.x; gHeroY = hero.y + 60;

        {   // historia: falas do inicio do estagio (uma vez por entrada)
            static std::string shownFor; std::string key = order.empty() ? "" : order[stageIdx];
            if (!key.empty() && key != shownFor) { shownFor = key; std::string b = key.substr(key.find_last_of('/') + 1); size_t u = b.find_last_of('_'); std::string dn = u == std::string::npos ? b : b.substr(0, u);
                for (auto& T : TR.trigs) for (auto* L : {&T.ev, &T.act}) for (auto& e : *L) if (e.k == trg::A_DIALOGUE && dlg::db.count(e.s)) goto storyDone;   // [clima]
                int si = stageNo(key, stageIdx); playStory(win, root, dn, "stage_start", si); playStory(win, root, dn, "boss", si); last = secStart = SDL_GetPerformanceCounter(); secFrames = 0; continue; }
            { bool own = false; for (auto& T : TR.trigs) for (auto* L : {&T.ev, &T.act}) for (auto& e : *L) if (e.k == trg::A_DIALOGUE && dlg::db.count(e.s)) own = true; if (own) goto storyDone; }   // [clima] a sala abre as falas pelos proprios gatilhos
            // cenas de gatilho: chefe com HP baixo (TGCheckHP; metade do HP [EST]) e chefe morto (TGKillMaster)
            static std::string trgFor; static int trgHp = 0, trgKill = 0; if (key != trgFor) { trgFor = key; trgHp = trgKill = 0; }
            bool bossDead = false; for (auto& m : S.mobs) if (m.boss) { if (m.hp > 0) { bossDead = false; break; } bossDead = true; }
            const char* want = nullptr; if (!trgHp) for (auto& m : S.mobs) if (m.boss && m.hp > 0 && m.hp <= m.maxHp * 0.5f) { trgHp = 1; want = "TGCheckHP"; } if (!want && bossDead && !trgKill && !key.empty()) { trgKill = 1; want = "TGKillMaster"; }
            if (want) { std::string b = key.substr(key.find_last_of('/') + 1); size_t u = b.find_last_of('_'); playStory(win, root, u == std::string::npos ? b : b.substr(0, u), "trigger", stageNo(key, stageIdx), want); last = secStart = SDL_GetPerformanceCounter(); secFrames = 0; continue; } }
        storyDone:;   // [clima]
        if (const char* sc = getenv("GCTEST_KEYS")) {   // roteiro de teste: "t0-t1:TECLAS;..." com L R U D A(ataque) J(pulo) 1-4
            float a0, a1; char k[16]; for (const char* q = sc; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) if (sscanf(q, "%f-%f:%15[^;]", &a0, &a1, k) == 3 && t >= a0 && t < a1)
                for (char* c = k; *c; c++) { if (*c == 'L') mx = -1; if (*c == 'R') mx = 1; if (*c == 'D') down = true; if (*c == 'A') atk = true; if (*c == 'J') jump = true; } }
        // ---------------- autoplay: vai ate o monstro vivo mais proximo e ataca
        int aliveCount = 0; for (auto& m : S.mobs) if (!m.dead) aliveCount++;
        if (autoplay) {
            mx = 0; atk = false; jump = false; down = false; Ent* tg = nullptr; float bd = 1e9f;
            for (auto& m : S.mobs) if (!m.dead && (!m.gate || getenv("GCTEST_INFGATE") && modes::run.cur.bosses >= atoi(getenv("GCTEST_INFGATE")))) { float dd = m.gate ? -1 : fabsf(m.x - hero.x) + fabsf(m.y - hero.y) * 2; if (dd < bd) { bd = dd; tg = &m; } }
            float tx = tg ? tg->x : (S.gateX > 0 ? S.gateX : S.worldW - 30), ty = tg ? tg->y : S.gateY;
            float ddy = ty - hero.y;
            if (fabsf(tx - hero.x) > 60) mx = tx > hero.x ? 1 : -1;
            else if (tg && fabsf(ddy) < 60) { hero.dir = tx > hero.x ? 1.f : -1.f; atk = fmodf(t, 0.3f) < 0.15f; }
            else if (tg) mx = fmodf(t, 4.f) < 2.f ? 1 : -1;            // procura um caminho
            if (getenv("GCTEST_PASSIVE")) { atk = false; mx = fabsf(tx - hero.x) > 60 ? mx : 0; }
            if (ddy > 40 && hero.ground && !jumpHeld) jump = true;
            if (ddy < -40 && hero.ground && !jumpHeld) { down = true; jump = true; }
            if (hero.ground && hero.x > 20 && hero.x < S.worldW - 20 && fabsf(hero.vx) < 1 && mx && fmodf(t, 1.3f) < 0.05f) jump = true;
        }

        // ---------------- jogador (combo/dash/aereo conforme Elesis1Script; frames a 55 ticks/s)
        { static bool pa = false, pj = false, hold = false; bool ka = atk, kj = jump; if (dlg::tick(dt, ka && !pa, kj && !pj, autoplay)) sfx("ui_move"); pa = ka; pj = kj;   // [clima] atacar avanca, pular fecha tudo
          hold = dlg::isOpen() || (hold && (ka || kj)); if (hold) { mx = 0; jump = atk = down = false; } }
        if (stt::heroLocked() || trgFreeze || gMove.busy() || (victory && pm.has(A_WINPOS))) { mx = 0; jump = atk = down = false; }
        bool jp = jump && !jumpHeld, ap = atk && !atkHeld; jumpHeld = jump; atkHeld = atk;
        static bool spHoldRel = false; /* [movimento] pedido veio de segurar o ataque: sem recarga */ static bool spHeld = false; static int spReq = 0; static float spReqT = 0; if ((spReqT -= dt) <= 0) spReq = 0; {   // pedido fica guardado 0.3 s
              // L1/R1/L2 (4,5,6) ou A/S/D: especial 1/2/3
            bool s1 = false, s2 = false, s3 = false, s4 = actHeld(B_S4);
            for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) { int nb = SDL_JoystickNumButtons(j);
                (void)nb; } if (actHeld(B_S1)) s1 = true; if (actHeld(B_S2)) s2 = true; if (actHeld(B_S3)) s3 = true;
            if (autoplay) { auto rdy = [&](int i) { return mp >= spc(i) && spCd[i] <= 0 && pm.has(ATK[K_SP1 + i].anim); }; s4 = rdy(3) && fmodf(t, 5.f) < 0.1f; s1 = rdy(0) && fmodf(t, 2.f) < 0.05f; s2 = rdy(1) && fmodf(t, 3.f) < 0.05f; s3 = rdy(2) && fmodf(t, 4.f) < 0.1f; }
            if (const char* sc = getenv("GCTEST_KEYS")) { float a0, a1; char k[16]; for (const char* q = sc; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) if (sscanf(q, "%f-%f:%15[^;]", &a0, &a1, k) == 3 && t >= a0 && t < a1) { s1 |= !!strchr(k, '1'); s2 |= !!strchr(k, '2'); s3 |= !!strchr(k, '3'); s4 |= !!strchr(k, '4'); } }
            if (dlg::isOpen()) { s1 = s2 = s3 = s4 = false; whSp = -1; }   // [clima]
            if (autoplay && modes::run.inf() && getenv("GCTEST_INFGATE")) s1 = s2 = s3 = s4 = false;   // [modos] teste do portao: especial nao conta
            if (stt::heroLocked() || stt::noSpecial()) s1 = s2 = s3 = s4 = false;
            if (whSp >= 0 && !stt::heroLocked() && !stt::noSpecial()) (whSp == 0 ? s1 : whSp == 1 ? s2 : whSp == 2 ? s3 : s4) = true;
            {   static bool ih = false; bool ip = whPot >= 0 || actHeld(B_ITEM); if (const char* k = getenv("GCTEST_POTION")) ip = fmodf(t, (float)atof(k)) < 0.1f; if (autoplay && hero.hp < playerHpMax * 0.35f) ip = fmodf(t, 1.f) < 0.1f; auto qs = quickSlots(); gPotCd -= dt;
                if (whPot >= 0) { ih = false; for (size_t q = 0; q < qs.size(); q++) if (qs[q] == whPot) gPotSel = (int)q; }
                if (ip && !ih && !qs.empty() && hero.state != S_DIE) { if (down && whPot < 0) { gPotSel = (gPotSel + 1) % qs.size(); sfx("ui_move"); }
                    else if (gPotCd <= 0) { int id = qs[std::min(gPotSel, (int)qs.size() - 1)]; const Potion& q = potionDb[id]; bool useful = (q.hp > 0 && hero.hp < playerHpMax) || (q.mp > 0 && mp < mpMax);
                        if (useful) { hero.hp = fminf(playerHpMax, hero.hp + (q.pct ? q.hp * playerHpMax : q.hp)); mp = fminf(mpMax, mp + (q.pct ? q.mp * mpMax : q.mp)); gPotCd = gPotCool = q.cool; inventory.erase(std::find(inventory.begin(), inventory.end(), id)); sfx("potion", "item_use"); } } }
                ih = ip; }
            { static bool fh = false; int bi = s1 ? 0 : s2 ? 1 : s3 ? 2 : s4 ? 3 : -1; if (bi < 0) fh = false; else if (fh) s1 = s2 = s3 = s4 = false;
              else if (down && whSp < 0 && hero.state != S_DIE) { auto v = skillfx::activables(); if (bi < (int)v.size()) { fh = true; s1 = s2 = s3 = s4 = false; auto r = skillfx::activate(v[bi], hero.hp, playerHpMax, mp); sfx(r == skillfx::OK || r == skillfx::OFF ? "item_use" : "ui_back"); } } }
            bool any = s1 || s2 || s3 || s4; if (any && !spHeld) { spHoldRel = false; spReq = s4 ? 4 : s3 ? 3 : s2 ? 2 : 1; spReqT = 0.3f; if (!pm.has(ATK[K_SP1 + spReq - 1].anim)) spReq = 0; else if (mp < spc(spReq - 1) || spCd[spReq - 1] > 0) { spReq = 0; sfx("ui_back"); } } spHeld = any; }
        bool up = keyHeld(B_UP);   // cima no teclado; no controle o cima do dpad pula, entao FLYATK = cima segurado + ataque
        {   // [montaria] comandos vao para a montaria enquanto o jogador esta nela; a tecla do mascote sobe e desce
            mnt::Env E; E.S = &S; E.P = &hero; auto tk = [&](char c) { const char* sc = getenv("GCTEST_KEYS"); float a0, a1; char k[16]; for (const char* q = sc; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) if (sscanf(q, "%f-%f:%15[^;]", &a0, &a1, k) == 3 && t >= a0 && t < a1 && strchr(k, c)) return true; return false; };
            if (getenv("GCTEST_GOD")) { hero.hp = 1e6f; hero.invul = .05f; }   // teste
            if (const char* g = getenv("GCTEST_GOTO")) { static std::string dn; float t0, gx0, gy0; if (dn != order[stageIdx] && sscanf(g, "%f,%f,%f", &t0, &gx0, &gy0) == 3 && stageT >= t0) { dn = order[stageIdx]; hero.x = gx0; hero.y = gy0; hero.vx = hero.vy = 0; } }   // teste: leva o jogador a um ponto
            bool lock = stt::heroLocked() || trgFreeze || victory; E.key = !whOpen && (actHeld(B_PET) || tk('P')); E.canUse = !lock && gForm.empty(); E.monHp = TR.host.monHp;
            if (!lock) { E.in.up = up || jump || tk('U'); E.in.down = down; E.in.left = mx < 0; E.in.right = mx > 0; E.in.attack = atk; E.in.special = actHeld(B_S1) || actHeld(B_S2) || actHeld(B_S3) || tk('1'); }
            gob::Use use; if (ap && !lock && !mnt::riding() && gob::onEssence(hero)) { use.act = true; ap = false; }   // essencia: botao de ataque em cima dela
            use.effect = [&](int ty) { if (ty == 3) mp = mpMax; else if (ty == 7) hero.hp = playerHpMax; else if (ty == 6) { hero.hp = 0; for (auto& m : S.mobs) if (!m.dead && !m.gone) { dnums.push_back({m.x, m.y + m.type->hpx, 0, (int)fminf(15000, m.hp), false}); m.hp -= 15000; if (m.hp <= 0) { m.dead = true; kills++; setState(m, S_DIE, A_DIE); missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); } } setState(hero, S_DIE, A_DIE); } };
            if (const char* g = getenv("GCTEST_OBJ")) { trg::Obj o; o.on = true; if (sscanf(g, "%d,%f,%f,%f", &o.type, &o.x, &o.y, &o.prop) == 4 && !TR.objs[30].on) { o.state = trg::OBJ_OPEN; TR.objs[30] = o; } }   // teste: cria um objeto
            gob::tickThings(dt, S, TR, hero, use);
            if (mnt::update(dt, E)) { mx = 0; jump = atk = down = jp = ap = up = false; spReq = 0; } }
        Ent& P = hero; if (!gStance.alt.empty()) { gStance.t = fmaxf(0, gStance.t - dt); if (gStance.on != gStance.t > 0 && P.state != S_ATK) gStance.flip(pm); }
        if (!stt::heroFrozen()) { P.animT += dt; P.stateT += dt; } P.invul -= dt; P.flash -= dt;
        // toque duplo na direcao = dash/corrida
        static int lastTapDir = 0; static float lastTapT = -1; static int prevMx = 0; static bool running = false, inJump = false, dblUsed = false; static float brakeT = 0; static bool airRun = false; /* [movimento] corrida que segue no ar */ bool dashReq = false; brakeT -= dt; if (P.ground && P.vy <= 0) { inJump = false; dblUsed = false; }
        if (mx != 0 && prevMx == 0) { if (mx == lastTapDir && t - lastTapT < mov::TAP) dashReq = true; lastTapDir = mx; lastTapT = t; }
        if (mx == 0) { if (running && P.ground && pm.has(A_BRAKE)) brakeT = pm.anims[A_BRAKE].nframes / 55.f; else if (running && P.ground && P.anim == A_RUN && pm.has(A_RUN) && loopLen(A_RUN, pm.anims[A_RUN].nframes) < pm.anims[A_RUN].nframes - 4) { int q = loopLen(A_RUN, pm.anims[A_RUN].nframes); brakeT = (pm.anims[A_RUN].nframes - q) / 55.f; P.animT = q / 55.f; } running = false; }
        if (running && mx && mx != (int)P.dir && P.ground) running = false;   // [cobertura] OnRun: virar cai para o andar
        if (!running) airRun = false; else if (P.ground) airRun = true; else if (airRun && mx != (int)P.dir) running = airRun = false;   // [movimento] OnRun nao olha o chao: saiu da beirada (ou da arrancada no ar) correndo, mantem a velocidade ate pousar
        if (dashReq && !pm.has(A_DASH)) { running = true; dashReq = false; }
        mx = buffs::invertX(mx); if (skillfx::rooted()) mx = 0;
        if (float v0 = skillfx::takeSuperJump(); v0 > 0 && P.state != S_DIE) { P.vy = v0 * 17600; P.vx = P.dir * buffs::speedVx() * 17600; P.ground = false; setState(P, S_JUMP, A_JUMP); } prevMx = mx;   // Super Pulo do Lass
        bool drop = false; static bool downHeld = false; bool downEdge = down && !downHeld; downHeld = down; enterReq = nearGate && (downEdge || (autoplay && fmodf(t, 1.f) < 0.5f)); if (nearGate) downEdge = false;
        static float padT = 0, warpT = 0; padT -= dt; warpT -= dt;
        const Warp* wNear = nullptr; bool wSide = false;
        if (P.ground && !nearGate && warpT <= 0) for (auto& w : S.warps) { if (fabsf(P.x - w.x1) < 45 && fabsf(P.y - w.y1) < 40) { wNear = &w; wSide = false; } else if (fabsf(P.x - w.x2) < 45 && fabsf(P.y - w.y2) < 40) { wNear = &w; wSide = true; } }
        if (wNear && downEdge) { downEdge = false; warpT = 0.4f; fprintf(stderr, "porta em %.0f,%.0f\n", P.x, P.y); P.x = wSide ? wNear->x1 : wNear->x2; P.y = (wSide ? wNear->y1 : wNear->y2) + 1; P.vx = P.vy = 0; sfx("portal_in", "ui_ok"); }   // [drops]
        Ent* hitOnly = nullptr; int hitSlot = -1, hitType = 0; float hitDir = 0;
        auto doHit = [&](const AtkDef& A, int hitIdx) {
            float reach = A.reach, hd = hitDir != 0 ? hitDir : P.dir;
            for (auto& m : S.mobs) {
                if (m.dead || (hitOnly && &m != hitOnly)) continue; float dx = (m.x - P.x) * P.dir;
                if (hitOnly || (dx > (A.special ? -70 : -25) && dx < reach + m.type->wpx * 0.35f && fabsf(m.y - P.y) < (A.special ? 150 : 90))) {
                    if (m.gate) { if (!A.special) { modes::run.gateHit(); sfx("hit_strike"); hitStop = fmaxf(hitStop, 3.f / 55); } continue; }   // [modos] so golpe normal conta
                    float dmg = buffs::dmgTakenMul(m.uid) * stt::monTaken(m.uid) * stt::heroAtk() * dlg::atkMul() * buffs::atkMul() * (playerAtk + (A.special ? gSpAtk : 0)) * (A.dmgPct / 9.45f) * (1 - (A.special ? m.type->defS : m.type->defN)) * (A.special ? 1.f : hstat::comboMul);
                    { int ci = hitSlot >= 0 ? hitSlot : int(&A - ATK); int si = A.special && ci >= K_SP1 && ci <= K_SP4 ? spSkill[ci - K_SP1] : 0; dmg *= skillfx::dealMul(si, A.special ? skillfx::ATK_SPECIAL : ci == K_DASH ? skillfx::ATK_DASH : ci == K_AIR || ci == K_FLY ? skillfx::ATK_JUMP : skillfx::ATK_NORMAL); }
                    int kd = rand() % 1000 < (gCritP + dlg::critAdd() + skillfx::critAdd()) * 10 ? 1 : !m.ground && !m.type->fly ? 3 : m.dir == hd ? 2 : 0; if (kd == 1) { dmg *= gCritM + skillfx::critDmgAdd(); fxCrit = true; sfx("crit"); } if (gDark > 0) dmg += gDark * fminf(1, A.dmgPct / 100); fxHits++; if (float dd = skillfx::dotPerSec(playerAtk)) { m.fxDot = dd; m.fxDotT = 3; } if (gAtkBuffT > 0) dmg *= 1.2f;   /* [EST] bonus dos especiais de suporte */   // [EST] chance/mult. de critico
                    if (fxHits <= 4) neck::fire('h', m.x, m.y + m.type->hpx * 0.5f, hd); if (m.dir == hd) dlg::nBack++;   // [clima]
                    gRank.hit(dmg); gCombo.hit(dmg, m.hp); comboN = gCombo.n; gComboNew = true;   /* [ritmo] */ comboMax = std::max(comboMax, comboN); dnums.push_back({m.x, m.y + m.type->hpx, 0, (int)dmg, false, kd}); if (!A.special) itn::drain(dmg, hero.hp, playerHpMax, mp, mpMax); /* [itens] */
                    if (!fxHit.empty()) spawnFx(fxHit, m.x, m.y + m.type->hpx * 0.5f, hd); if (m.hp > dmg && rand() % 3 == 0) spawnFx("Ppazik", m.x + 18 * P.dir, m.y + m.type->hpx + 8, 1);
                    sfx(A.special || A.dmgPct > 15 ? "hit_strong" : A.knockDown ? "hit_strike" : "hit_slash"); sfx("mon_" + m.type->name + "_hit", "mon_generic_hit");
                    if (ct::mode) ct::hit(hitSlot >= 0 ? hitSlot : P.combo, dmg);   // [combo]
                    m.hp -= dmg; m.flash = 0.12f; hitStop = fmaxf(hitStop, (hitSlow ? fmaxf(0.f, (float)hitSlow) : A.special ? 2.f : A.knockDown ? 5.f : 3.f) / 55.f);   // [EST] frames de hitstop (SLOW_COUNT so existe em poucos golpes)
                    if (!A.special) mp = fminf(mpMax, mp + gMpRec * gMpGain * skillfx::mpGainMul());
                    bool knock = A.knockDown && hitIdx == A.nHits - 1;
                    float kx = A.knockX * 55 * 320 * hd;
                    if (static bool hl = getenv("GCTEST_HITLOG"); hl) { static std::map<int, int> hn; int q = ++hn[m.uid]; if (m.hp <= 0) { fprintf(stderr, "morto %s golpes=%d hp=%.0f ultimo=%.0f\n", m.type->name.c_str(), q, m.maxHp, dmg); hn.erase(m.uid); } }
                    if (m.hp <= 0) { m.dead = true; kills++; gCombo.kill(); skillfx::onKill(P.hp, playerHpMax, mp); if (skillfx::petOnKill(activePet, m.type->exp)) toast("Seu pet subiu para o nível " + std::to_string(skillfx::petLevel(activePet)) + "!"); if (gainExp(m.type->exp)) { P.hp /= fxHp; playerHpMax /= fxHp; fxHp = 1; sysBonus(true); float nh = equipStat(&ItemDef::hp); P.hp += nh - playerHpMax; playerHpMax = nh; playerAtk = equipStat(&ItemDef::atk) * hstat::HIT; gDefMul = hstat::hurtMul(equipStat(&ItemDef::def)); P.maxHp = playerHpMax; } sfx("mon_" + m.type->name + "_die", "mon_die"); missionEvent("kill", m.type->name, S.name, m.lv); setState(m, S_DIE, A_DIE); m.vx = P.dir * 160; m.vy = 260;
                        if (m.ai) { gHost.m = &m; gHost.hero = heroSeen(P); m.hp = 0; m.aiDie = true; aivm::onDamage(*m.ai, gHost, 1, 1); m.aiSx = hd * m.dir * 0.012f; m.vy = 200; } }   // morte pelos estados da IA original
                    else if (m.ai) { gHost.m = &m; gHost.hero = heroSeen(P); bool arm = m.ai->superArmor || m.ai->invincible; aivm::onDamage(*m.ai, gHost, hitType ? hitType : knock ? 1 : 0, hitType ? 3 : A.launchY > 0 ? 0 : 1); if (hitType && getenv("GCTEST_AIDBG")) fprintf(stderr, "reacao %d %s -> %s arm=%d\n", hitType, m.type->name.c_str(), aivm::stateName(*m.ai), arm);
                        if (!arm) { m.aiSx = kx / AIV * m.dir; if (A.launchY != 0) { m.vy = A.launchY; m.ground = false; } } }   // empurrao do golpe
                    else if (m.boss || m.armorT > 0) { }
                    else { setState(m, S_HIT, A_HIT); m.vx = kx; if (knock) { m.vy = A.launchY > 0 ? A.launchY : 300; m.stateT = -0.6f; }
                           if (++m.stunHits >= 7) { m.stunHits = 0; m.armorT = 1.5f; } }
                }
            }
        };
        auto startSpecial = [&]() -> bool {   // especial: consome barras, entra em recarga, invulneravel durante a animacao; cancela golpes normais
            if (!spReq || !P.ground || mp < spc(spReq - 1) || (!spHoldRel && spCd[spReq - 1] > 0)) return false; int k = K_SP1 + spReq - 1; if (!pm.has(ATK[k].anim)) { spReq = 0; return false; }
            mp = fmaxf(0, mp - spc(spReq - 1)); if (!spHoldRel) spCd[spReq - 1] = spcd(spReq - 1); skillfx::onSpecial(spSkill[spReq - 1], P.hp, playerHpMax, mp); atkSfx(ATK_NAME[k], "elesis_special" + std::to_string(std::min(spReq, 3))); spReq = 0; if (mx) P.dir = (float)mx; P.queued = false; P.hitMask = 0; setState(P, S_ATK, ATK[k].anim); P.combo = k; neck::cast(P.x, P.y + 48, P.dir);
            dlg::nSpec++; if (k == K_SP4 && uiVar["char"] == 15) wth::setSky(1, 5); if (k == K_SP4 && uiVar["char"] == 9 && uiVar["job"] >= 3) wth::setSky(2, 5, 110 / 55.f);   // [clima]
            P.vx = 0; P.invul = pm.anims[ATK[k].anim].nframes / 55.f + 0.2f; running = false; return true; };
        if (ct::mode) ct::step(dt, P, S, pm, ap, run);   // [combo]
        if (atkTest) {   // auditoria: toca cada golpe em sequencia contra um monstro parado e fotografa
            static int ai = -1; static float hx = 330, dealt = 0; atkTestShot = -1; static const float spWin = getenv("GCTEST_ATKWIN") ? (float)atof(getenv("GCTEST_ATKWIN")) : 4.5f; if (atkTestT >= (ai >= K_SP1 ? spWin : 2.0f)) { if (ai >= 0) fprintf(stderr, "DANO %s %.0f\n", ATK_NAME[ai], dealt); dealt = 0; dnums.clear(); do ai++; while (ai < K_COUNT && !pm.has(ATK[ai].anim)); if (ai >= K_COUNT) { run = false; } else { atkTestT = 0; atkTestI = ai; P.x = hx; P.vx = P.vy = 0; P.dir = 1; P.invul = 9; P.queued = false; P.hitMask = 0; dob::reset(); dob::lastPx = P.x; dob::lastPy = P.y; if (ai == K_AIR) { P.y += 45; P.ground = false; } setState(P, S_ATK, ATK[ai].anim); P.combo = ai; fprintf(stderr, "ATK %s obj=%d dano=%d caixas=%zu\n", ATK_NAME[ai], (int)dob::cur[ai].size(), (int)dob::owns[ai], HITS[ai].size()); } }
            Ent* tg = nullptr; for (auto& m : S.mobs) if (!m.boss) { if (!tg) tg = &m; else { m.gone = true; m.dead = true; } } if (tg) { static bool lg = false; auto* mt = const_cast<std::remove_const_t<std::remove_pointer_t<decltype(tg->type)>>*>(tg->type); if (!lg) { lg = true; fprintf(stderr, "alvo hpx=%.0f wpx=%.0f\n", mt->hpx, mt->wpx); } mt->hpx = 112; mt->wpx = 60; tg->gone = tg->dead = false; if (tg->hp < 1e8f && atkTestT > 0) dealt += 1e8f - tg->hp; tg->hp = 1e8f; comboN = 0; if (atkTestT < 0.02f) { tg->x = P.x + (getenv("GCTEST_ATKDIST") ? atof(getenv("GCTEST_ATKDIST")) : 85); /* [golpes] */ tg->y = P.y; tg->vx = 0; } }
            static const float sq[2][3] = {{0.25f, 0.5f, 0.9f}, {0.5f, 1.2f, 2.2f}}; const float* st = sq[atkTestI >= K_SP1]; for (int q = 0; q < 3; q++) if (atkTestT < st[q] && atkTestT + dt >= st[q]) { atkTestShot = q; P.invul = 0; } atkTestT += dt; }
        if (P.state == S_ATK && !ATK[P.combo].special && spReq) startSpecial();
        if ((P.state == S_DOWN || P.state == S_DIE) && P.anim == A_DIE && dt > 0) { int f1 = int(P.stateT * 55), f0 = int((P.stateT - dt) * 55); for (int q : {18, 39}) if (f0 < q && f1 >= q && (P.state == S_DOWN || q == 18)) sfx("thud"); }   // [drops] corpo batendo no chao
        {   // [golpes] pedidos com baixo + ataque, emendas, carga do contra-ataque
            if ((P.state == S_IDLE || P.state == S_WALK) && blows::ask(ap, down, P, pm)) { ap = false; running = false; } else if (blows::chain(dt, ap, down, dashReq, lastTapDir, spSkill[0], P, pm, S)) { ap = false; dashReq = false; running = false; }
            if (dt > 0) {   // segurar o ataque carrega as barras de MP; soltar com 1, 2, 3 ou 4 cheias dispara o especial daquele nivel
                static float had = 0; if (!atk && had >= 1 && P.state != S_DIE && P.state != S_HIT && P.state != S_DOWN) { int n = std::min((int)had, 3); while (n > 0 && (!pm.has(ATK[K_SP1 + n - 1].anim) || mp < spc(n - 1))) n--; if (n > 0) { spHoldRel = true; spReq = n; spReqT = 0.5f; } else sfx("ui_back"); }
                had = atk ? blows::gauge : 0; }
            if (dt > 0) { blows::charge(dt, atk, P.state == S_IDLE || P.state == S_WALK || P.state == S_ATK || P.state == S_JUMP, mp); blows::timers(dt, comboN); }
            if (const char* bq = getenv("GCTEST_BLOW")) { static float bt = 0; bt += dt; if (bt > 2.5f && P.state != S_ATK) { bt = 0; blows::start(bq, P, pm); } } }
        if (P.state == S_DIE) {
            deathT += dt;
            if (deathT > 1.2f && !modes::run.inf() && itn::tryRevive()) { P.hp = P.hpShow = playerHpMax; P.invul = 3; deathT = 0; setState(P, S_IDLE, A_IDLE); spawnFx("Dice_Item_Get_01", P.x, P.y + 60, 1); snd::say("stand"); toast(itn::club() ? "Clube GC: você reviveu" : "Anel de Proteção: você reviveu"); fprintf(stderr, "reviveu no lugar (%d de %d)\n", itn::revUsed, itn::revives()); }   // [itens]
            if (deathT > 2.5f) { if (modes::run.inf()) { if (modes::run.commit(false)) saveGame(); toast(mgame::endText()); printf("modo: derrota, %s\n", mgame::endText().c_str()); }   // [modos]
                deaths++; deathT = 0; missionEvent("play", "", order[0].substr(order[0].find_last_of('/') + 1));
                std::string r = useMenus ? runScreen(win, "game_over", autoplay, log) : "continue";
                if (r == "exit") run = false; else if (r.rfind("start_dungeon ", 0) == 0) { buildOrder(dungeonDir(r.substr(14))); stageIdx = 0; enterStage(0, true); }
                else { itn::keepRev = true; /* [itens] */ enterStage(stageIdx, true); snd::say("stand"); }   // [drops] volta a ficar de pe
                last = SDL_GetPerformanceCounter(); }
        } else if (P.state == S_HIT) {
            if (P.stateT > (P.heavy ? 35 : 30) / 55.f) setState(P, S_IDLE, A_IDLE);   // damage_light 30 f, damage_heavy 35 f
        } else if (P.state == S_DOWN) {   // derrubado: cai e levanta (motion 043)
            if (!P.ground) { P.stateT = P.animT = fminf(P.stateT, 4.f / 55); P.invul = fmaxf(P.invul, 2.f / 55); }   // [cobertura] DOWN_IN_SKY: o tempo caido so conta depois do pouso
            int f = int(P.stateT * 55);
            if (f >= 9) P.invul = fmaxf(P.invul, 25.f / 55);   // CommonAction: protegido do quadro 9 ate 25 ticks depois de levantar
            if (ap && f >= 10 && f <= 24) P.queued = true;       // ataque apertado no chao: levanta golpeando no quadro 24
            if (blows::roll(f, dashReq, lastTapDir, P, pm, S.worldW)) running = false; else   // [golpes] giro ao levantar
            if (P.queued && f >= 24 && P.ground && pm.has(A_WAKE)) { P.queued = false; P.hitMask = 0; setState(P, S_ATK, A_WAKE); P.combo = K_WAKE; running = false; atkSfx("wake", "elesis_atk1"); snd::say("atk"); }   // [drops]
            else if (P.stateT > fmaxf(30, (float)pm.get(A_DIE).nframes) / 55.f) { P.queued = false; setState(P, S_IDLE, A_IDLE); }
        } else if (P.state == S_ATK) {
            const AtkDef& A = ATK[P.combo];
            int f = int(P.stateT * 55);
            if (P.ground && A.lunge != 0 && HITS[P.combo].empty() && !dob::any(P.combo)) P.vx = P.dir * A.lunge;
            static int atkLF = -1; int atkPF = dt <= 0 ? f : P.stateT <= dt * 1.01f ? -1 : atkLF; atkLF = f; static float atkX0 = 0; if (atkPF < 0 || fabsf(atkX0 - P.x) > 260) atkX0 = P.x; dob::atkX0 = atkX0;   // ultimo quadro processado (sem pular nem repetir)
            { int pf = atkPF;   // velocidades do script no frame do golpe
              if (dt > 0) for (auto& sc : SPEC[P.combo]) if (pf < sc.f && f >= sc.f) specStart(sc);
              if (dt > 0) for (auto& mv : MOVES[P.combo]) if (pf < mv.f && f >= mv.f) { if (mv.y) P.vy = mv.add ? P.vy + mv.v : mv.v; else P.vx = P.dir * (mv.add ? P.vx * P.dir + mv.v : mv.v); } }
            if (ap) P.queued = true;
            if (!HITS[P.combo].empty()) {   // caixas reais: cada caixa acerta cada monstro uma vez dentro da janela f0..f1
                static std::set<std::pair<void*, int>> done; if (!P.hitDone) { done.clear(); P.hitDone = true; }   // uma vez por golpe: limpar na pausa de impacto congelava o jogo
                const bool near0 = P.combo <= K_C5 || P.combo == K_DASH;   // combo e arrancada: a caixa cobre desde onde o golpe comecou, para nao atravessar um inimigo encostado sem acertar
                auto& HB = HITS[P.combo];
                for (int hi = 0; hi < (int)HB.size(); hi++) { const HitBox& h = HB[hi]; if (f < h.f0 || int((P.stateT - dt) * 55) > h.f1) continue;
                    float bx0 = P.x + P.dir * (near0 ? fminf(h.x, (atkX0 - P.x) * P.dir) : h.x), bx1 = P.x + P.dir * (h.x + h.w); if (bx0 > bx1) std::swap(bx0, bx1); float by0 = P.y + h.y, by1 = by0 + h.h;
                    for (auto& m : S.mobs) { if (m.dead || done.count({&m, hi})) continue; float mw = m.type->wpx * 0.5f;
                        if (m.x + mw < bx0 || m.x - mw > bx1 || m.y + m.type->hpx < by0 || m.y > by1) continue;
                        done.insert({&m, hi}); AtkDef B = A; B.dmgPct = h.dmg; B.knockX = h.kx / (55 * 320.f); B.launchY = h.ky; B.knockDown = h.react >= 2; B.nHits = 1; B.reach = 1e6f;
                        float ox = P.x, oy = P.y; (void)ox; (void)oy;
                        hitOnly = &m; hitSlot = P.combo; hitSlow = h.slow; hitType = stt::reaction(h.dt); doHit(B, 0); hitType = 0; stt::hitMon(m.uid, h.dt, playerAtk / 9.45f); hitSlow = 0; hitOnly = nullptr; hitSlot = -1; } } }
            else if (!dob::owns[P.combo]) for (int h = 0; h < A.nHits; h++) if (!(P.hitMask & (1 << h)) && f >= A.hitF[h]) { P.hitMask |= 1 << h; doHit(A, h); }
            for (auto& iv : INVUL[P.combo]) if (f >= iv.first && f <= iv.second) P.invul = fmaxf(P.invul, 2.f / 55);
            if (dt > 0) { int pf = atkPF; if (pf < 0) dob::atkSerial++; dob::fire(P.combo, pf, f, P); if (dob::turned(P.combo, pf, f)) P.dir = -P.dir; /* [combo] SetIsRight do script */ }
            { int pf = atkPF; auto bi = curFx.find(ATK_NAME[P.combo]);
              auto sn = curSnd.find(ATK_NAME[P.combo]); if (sn != curSnd.end()) for (auto& e : sn->second) if (pf < e.first && f >= e.first) snd::frame(ATK_NAME[P.combo], e.first, e.second);   // [drops]
              if (bi != curFx.end() && !dob::hasFx(P.combo)) for (auto& b : bi->second) if (pf < b.frame && f >= b.frame) spawnFx(b.fx, P.x + P.dir * b.x, P.y + b.y, P.dir);
              const bool stance = P.combo == K_SP4 && !gStance.alt.empty(); if (stance && pf < 32 && f >= 32) { gStance.t = 20; toast("Punhos à distância: 20 s"); }
              auto su = gSup.find(ATK_NAME[P.combo]); if (su != gSup.end() && !stance) for (auto& q : su->second) if (pf < q.frame && f >= q.frame) { int ss = P.combo >= K_SP1 && P.combo <= K_SP4 ? spSkill[P.combo - K_SP1] : 0; if (ss && skillfx::handles(ss) && (q.kind != 'h' || skillfx::healsOnCast(ss))) continue; if (q.kind == 'h') { float h = playerHpMax * q.v; P.hp = fminf(playerHpMax, P.hp + h); toast("HP +" + std::to_string((int)h)); }
                  else if (q.kind == 's') { gShieldT = q.dur; gShFx = 0; } else if (q.kind == 'i') P.invul = fmaxf(P.invul, q.dur); else if (q.kind == 'm') gMpBuffT = q.dur; else gAtkBuffT = q.dur; } }
            int lenF = pm.has(A.anim) ? pm.anims[A.anim].nframes : A.lenF;
            const ComboX& CX = COMBOX[P.combo]; int cNext = A.next;   // [combo]
            if (CX.far >= 0 && pm.has(ATK[CX.far].anim)) { bool foe = false; for (auto& m : S.mobs) if (!m.dead && !m.gone && fabsf(m.y - P.y) < 90) { float dx = (m.x - P.x) * P.dir; if (dx > -m.type->wpx * 0.5f && dx < CX.dist + m.type->wpx * 0.5f) { foe = true; break; } } if (!foe) cNext = CX.far; }
            bool chain = cNext >= 0 && (P.queued || CX.aut) && f >= (comboFrom[P.combo] >= 0 ? comboFrom[P.combo] : A.chainF) && (cNext > K_C5 || pm.has(ATK[cNext].anim));
            if (!chain && f >= lenF && CX.end >= 0 && P.ground && pm.has(ATK[CX.end].anim)) { chain = true; cNext = CX.end; }
            if (dashReq && MV.critDash && P.ground && P.combo <= K_C5 && (P.queued || f < MV.nextCnt) && pm.has(ATK[K_DASH].anim)) {   // [cobertura] CRITICAL_ATK: toque duplo no meio do combo corta para o golpe de arrancada
                P.dir = (float)mx; P.queued = false; P.hitMask = 0; setState(P, S_ATK, ATK[K_DASH].anim); P.combo = K_DASH; running = false; atkSfx(ATK_NAME[K_DASH], "elesis_dashatk"); }
            else if (chain) { int nx = (up && A.flyFrom && cdef.upFly) ? K_FLY : cNext; atkSfx(ATK_NAME[nx], nx == K_FLY ? "elesis_dashatk" : "elesis_atk" + std::to_string(nx - K_C1 + 1)); P.queued = false; P.combo = nx; P.hitMask = 0; P.stateT = 0; P.animT = 0; P.anim = ATK[nx].anim; P.hitDone = false; /* [combo] golpe novo: as caixas voltam a acertar os mesmos alvos */ }
            else if (f >= lenF || (A.air && P.ground && f > 6)) { P.combo = 0; P.queued = false; setState(P, S_IDLE, A_IDLE); }
        } else if (P.state == S_DASH) {   // arrancada (motion DASH): avanco vem do root motion; aceita golpe, pulo e especial
            int f = int(P.stateT * 55), n = pm.anims[P.anim == A_JDASH ? A_JDASH : A_DASH].nframes; if (P.ground) P.vx = 0; else P.vx = P.anim == A_JDASH && MV.jdVx > 0 ? P.dir * MV.jdVx : rules::groundBrake(P.vx, dt);   // [movimento] no ar: embalo anterior, freando, mais o avanco da animacao
            if (startSpecial()) {}
            /* [cobertura] golpe na arrancada, no chao ou no ar, e sempre o DASH_ATK */
            else if (downEdge && P.ground && !onSolid(S, P.x, P.y)) { gDropV = 176; drop = true; }
            else if (ap && !jp) { P.queued = false; P.hitMask = 0; setState(P, S_ATK, ATK[K_DASH].anim); P.combo = K_DASH; running = false; atkSfx(ATK_NAME[K_DASH], "elesis_dashatk"); }
            else if (jp && P.ground) { P.vy = MV.dashJumpY > 0 ? MV.dashJumpY : PHYS.runJumpY; P.vx = P.dir * (MV.dashJumpX > 0 ? MV.dashJumpX : PHYS.runJumpX); P.ground = false; inJump = true; sfx("elesis_jump"); setState(P, S_IDLE, A_JUMP); }
            else if (int rf = P.anim == A_JDASH ? MV.jdRun : MV.dashRun; rf && f >= rf && mx == (int)P.dir && pm.has(A_RUN)) { running = airRun = true; /* [movimento] vale no ar */ setState(P, S_WALK, A_RUN); }   // Player:Run() do script
            else if (f >= n && !P.ground) { setState(P, S_IDLE, A_JUMP); P.animT = MV.apex / 55.f; }   // [cobertura] acabou no ar: volta ao pulo
            else if (f >= n) { running = mx == (int)P.dir && MV.dashRun && pm.has(A_RUN); if (!mx && pm.has(A_BRAKE)) brakeT = pm.anims[A_BRAKE].nframes / 55.f; setState(P, mx ? S_WALK : S_IDLE, mx ? (running ? A_RUN : A_WALK) : A_IDLE); }
            // [movimento] sair da beirada na arrancada nao a interrompe (visto no video e no exe)
        } else if (P.state == S_JREADY) {   // agacha e salta no frame do script (JUMPREADY)
            P.vx = mx * (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED); if (mx) P.dir = (float)mx;
            int rf = MV.readyF >= 0 ? MV.readyF : pm.anims[A_JREADY].nframes - 1;
            if (P.stateT * 55 >= rf) { P.vy = PHYS.jumpY * skillfx::jumpMul(); P.ground = false; inJump = true; sfx("elesis_jump"); setState(P, S_IDLE, A_JUMP); }
        } else {
            if (startSpecial()) {
            } else if (dashReq && P.ground) { P.dir = (float)mx; P.vx = 0; brakeT = 0; setState(P, S_DASH, A_DASH); spawnFx("Dash_Dust_01", P.x, P.y, -P.dir); sfx("elesis_dash", "elesis_jump");
            } else if (dashReq && !P.ground && pm.has(A_JDASH)) { P.dir = (float)mx; setState(P, S_DASH, A_JDASH); spawnFx("Dash_Dust_01", P.x, P.y, -P.dir); sfx("elesis_dash", "elesis_jump");   // [cobertura] arrancada no ar (JUMP_DASH)
            } else if (ap && !(jp && P.ground)) {   // pulo tem prioridade sobre o golpe
                int k = !P.ground && !airRun ? K_AIR : running ? K_DASH : (up && cdef.upFly ? K_FLY : K_C1);
                P.combo = k; P.queued = false; P.hitMask = 0; setState(P, S_ATK, ATK[k].anim); P.combo = k; neck::cast(P.x, P.y + 48, P.dir); running = false; buffs::reveal();
                atkSfx(ATK_NAME[k], k == K_AIR ? "elesis_jumpatk" : k == K_DASH || k == K_FLY ? "elesis_dashatk" : "elesis_atk1");
            } else {
                float sp = running ? (PHYS.run > 0 ? PHYS.run : RUN_SPEED) : (PHYS.walk > 0 ? PHYS.walk : WALK_SPEED); sp *= running ? skillfx::runMul() : skillfx::walkMul(); sp = fmaxf(0, sp + stt::heroSpeed(running) * AIV);
                if (!P.ground && fabsf(P.vx) > sp && mx * P.vx > 0) sp = fabsf(P.vx);   // mantem o embalo do pulo correndo
                if (!P.ground && !mx) P.vx = rules::groundBrake(P.vx, dt); /* [movimento] soltar a direcao no ar nao zera o embalo: cai 0,0005 u/quadro, como no original */ else if (!P.ground || mx || brakeT <= 0) P.vx = mx * sp;   // no ar tambem se move (pedido do usuario); freando no chao ele escorrega
                if (mx) P.dir = (float)mx;
                if (jp && !P.ground && !dblUsed && MV.dblY > 0 && pm.has(A_DJUMP)) { dblUsed = true; P.vy = MV.dblY; if (mx) P.vx = mx * fmaxf(sp, MV.dblX); P.anim = A_DJUMP; P.animT = 0; sfx("elesis_jump"); }
                gDropV = running ? 264.f : 176.f;
                if (downEdge && P.ground && !onSolid(S, P.x, P.y)) drop = true;   // baixo: desce da plataforma
                if (jp && P.ground && !drop) { if (down && !onSolid(S, P.x, P.y)) drop = true; else if (!running && pm.has(A_JREADY)) { setState(P, S_JREADY, A_JREADY); } else { inJump = true; airRun = false; P.vy = (running ? PHYS.runJumpY : PHYS.jumpY) * skillfx::jumpMul(); if (running) P.vx = P.dir * PHYS.runJumpX; sfx("elesis_jump"); } }
                if (P.state != S_JREADY) { int want = !P.ground ? (dblUsed ? A_DJUMP : airRun && running && pm.has(A_RUN) ? A_RUN : pm.has(A_JUMP) ? A_JUMP : A_IDLE) : mx ? (running && pm.has(A_RUN) ? A_RUN : A_WALK) : brakeT > 0 ? (pm.has(A_BRAKE) ? A_BRAKE : P.anim == A_RUN ? A_RUN : A_IDLE) : A_IDLE;
                if (P.anim != want) { P.anim = want; P.animT = want == A_JUMP && !inJump ? MV.apex / 55.f : 0; }
                if (P.anim == A_JUMP && MV.apex > 0 && !P.ground) P.animT = P.vy >= 0 ? fminf(P.animT, MV.apex / 55.f) : fmaxf(P.animT, MV.apex / 55.f);   // [cobertura] pose do pulo presa ao subir/cair
                P.state = mx ? S_WALK : S_IDLE; }
            }
        }
        { const Anim& ra = pm.get(P.anim); bool lp = P.anim == A_IDLE || P.anim == A_WALK || P.anim == A_RUN; int fr = ra.nframes ? int(P.animT * ra.fps) : 0; if (lp && ra.nframes && !(P.anim == A_RUN && brakeT > 0)) fr %= loopLen(P.anim, ra.nframes); if (dt > 0) applyRoot(P, ra.nframes ? &ra : nullptr, fr); P.x = fmaxf(10, fminf(S.worldW - 10, P.x)); }
        const float cbY = P.y; const bool cbAir = !P.ground;   // o passo em dobro lido no exe foi retirado: o usuario comparou com o jogo e a corrida ficou rapida demais; dobrava tambem o avanco dos golpes
        physics(S, P, dt, drop);
        if (P.ground && P.state != S_JREADY) slowDown(P, dt);
        mnt::pin(P);   // [montaria]
        if (P.y > cbY + 60 && cbY < -60 && P.state != S_DIE) { float d = playerHpMax * mov::PIT; P.hp = fmaxf(1, P.hp - d); dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)d, true}); P.flash = 0.15f; }   // caiu no buraco
        if (cbAir && P.ground && inJump) { spawnFx("Dash_Dust_01", P.x, P.y, P.dir); sfx("land"); }   // pouso: poeira
        if (float wv = wth::wind(TR.windBox, TR.weather == 1 ? TR.windX : 0, TR.windJump, P.x, P.y, P.ground, mx != 0)) { float x0 = P.x; P.x = fminf(fmaxf(P.x + wv * dt, 10), S.worldW - 10); static const bool wd = getenv("GCTEST_TRDBG") != nullptr; if (wd && !P.ground) fprintf(stderr, "vento %.0f px/s x=%.1f->%.1f y=%.0f\n", wv, x0, P.x, P.y); }   // [clima]
        {   // borda: no topo do pulo, ate 1 tile (16 px) abaixo da plataforma ainda sobe [INF: ha degraus de 144 px nas fases e o pulo da 136]
            static float dropT = 0; dropT = drop ? 0.4f : dropT - dt;
            if (inJump && !P.ground && dropT <= 0 && P.vy <= 0 && P.vy > -220) for (auto& p : S.plats) { if (P.x < p.x1 - 12 || P.x > p.x2 + 12) continue; float q = fminf(fmaxf(P.x, p.x1), p.x2), gy = p.y1 + (p.y2 - p.y1) * ((q - p.x1) / fmaxf(p.x2 - p.x1, 1)); if (gy > P.y && gy <= P.y + 17) { P.x = q; P.y = gy; P.vy = 0; P.ground = true; break; } }
            if (P.ground && padT <= 0 && P.state != S_DIE && P.state != S_HIT && P.state != S_DOWN) for (auto& z : S.pads) if (fabsf(P.x - z.x) < 30 && fabsf(P.y - z.y) < 24) {   // trampolim original: arremessa para cima
                padT = 0.5f; P.vy = z.v; airRun = false; fprintf(stderr, "trampolim em %.0f,%.0f\n", P.x, P.y); P.ground = false; inJump = true; setState(P, S_IDLE, pm.has(A_JUMP) ? A_JUMP : A_IDLE); gob::used(z.x, z.y); playSfx("@cs/jumpobject.wav"); break; }   // [montaria]
        }
        {   // rosto: dor ao apanhar, senao o facemap do motion (piscar etc.)
            std::string fc = "NORMAL"; int fr = int(P.animT * 55); const Anim& ra = pm.get(P.anim); if (ra.nframes && P.anim == A_IDLE) fr %= ra.nframes;
            if (P.state == S_HIT || P.state == S_DOWN || P.state == S_DIE) fc = "HITTED"; else for (auto& q : MV.fmap) if (q.anim == P.anim && fr >= q.f0 && fr < q.f1) fc = q.id; setFace(fc); }
        loadPet();
        if (petModel.mesh.nidx) {   // mascote: segue e pula atras do dono; o golpe sai na tecla, com a barra cheia (petai.h)
            auto& pdf = petDb[skillfx::petActiveKey(activePet)]; static std::string petRoom; if (petRoom != S.name) { petRoom = S.name; petAI.reset(); }
            static bool ph = false; bool pp = actHeld(B_PET) && !whOpen; if (const char* sc = getenv("GCTEST_KEYS")) { float a0, a1; char k[16]; for (const char* q = sc; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : nullptr) if (sscanf(q, "%f-%f:%15[^;]", &a0, &a1, k) == 3 && t >= a0 && t < a1) pp |= !!strchr(k, 'P'); }
            skillfx::petTick(activePet, dt);
            petai::Owner o; o.x = P.x; o.y = P.y; o.dir = P.dir < 0 ? -1 : 1; o.ground = P.ground; o.alive = P.state != S_DIE; o.fire = pp && !ph; if (mnt::usesKey(P.x, P.y)) o.fire = false; /* [montaria] */ if (o.fire && !petAI.canFire()) sfx("ui_back"); ph = pp;
            std::vector<petai::Enemy> foes; if (petAI.autoFire) for (auto& m : S.mobs) foes.push_back({m.x, m.y, !m.dead});
            auto r = petAI.update(dt, o, foes, [&](float x, float y) { float g = groundUnder(S, x, y, false); return g > -1e8f ? g : NAN; });
            petMp = skillfx::petGauge = petAI.gauge; static int healed = 0; static bool fxOut = false; if (r.attack) { healed = 0; fxOut = false; }
            if (r.motion == petai::ATTACK && pdf.heal > 0 && !healed && r.frame >= pdf.healF && P.state != S_DIE) { healed = 1; P.hp = fminf(playerHpMax, P.hp + playerHpMax * pdf.heal); sfx("potion", "item_use"); }
            if (r.motion >= 0) { pet.x = r.x; pet.y = r.y; pet.dir = r.dir; pet.gone = !r.visible; const Anim& pa = petMot[r.motion].nframes ? petMot[r.motion] : petMot[petai::WAIT]; pet.state = S_ATK; pet.atkAnim = &pa; pet.anim = A_ATK1; pet.animT = (r.frame % std::max(1, pa.nframes) + 0.5f) / pa.fps; } else pet.gone = true;
            if (r.hits > 0) { if (!fxOut) { fxOut = true; if (!pdf.fx.empty() && pdf.fx != "-") spawnFx(pdf.fx, r.hitX, r.hitY, r.dir); }
                float part = petai::RATE_FIXED * r.hits / std::max<size_t>(1, petAI.def.hits.size());
                for (auto& m : S.mobs) if (!m.dead && fabsf(m.x - r.hitX) < 320 && fabsf(m.y - r.hitY) < 160) { float dmg = playerAtk * (pdf.dmg > 0 ? pdf.dmg : 9.f) / 9.45f * skillfx::petDamageMul(activePet) * part;   // [EST] alcance
                    dnums.push_back({m.x, m.y + m.type->hpx, 0, std::max(1, (int)dmg), false}); m.hp -= dmg; m.flash = 0.12f;
                    if (m.hp <= 0) { m.dead = true; kills++; setState(m, S_DIE, A_DIE); m.vx = r.dir * 160; m.vy = 260; missionEvent("kill", m.type->name, S.name, m.lv); gainExp(m.type->exp); skillfx::petOnKill(activePet, m.type->exp); } } }
            if (getenv("GCTEST_PETDBG")) { static int lm = -2; if (lm != r.motion || r.hits) { lm = r.motion; fprintf(stderr, "pet t=%.2f mov=%d f=%d x=%.0f y=%.0f barra=%.2f golpes=%d vis=%d\n", t, r.motion, r.frame, r.x, r.y, petAI.gauge, r.hits, r.visible); } }
        }
        if (P.hpShow > P.hp) P.hpShow = fmaxf(P.hp, P.hpShow - playerHpMax * dt * 0.8f);

        // ---------------- monstros
        std::vector<Ent> summons;
        auto blowGuard = [&](float& dmg) { float k = blows::guard(mx, P, pm, mp, spCd, 4); if (k >= 1) return false; running = false; dmg *= k; if (dmg > 0) { dmg *= gDefMul * supDef(); dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); P.hp -= dmg; P.flash = 0.15f; if (P.hp <= 0) setState(P, S_DIE, A_DIE); } return true; };   // [golpes] true = golpe defendido
        gHost.hurt = [&](float dmg, float dir, float vx, float vy, int react) { if (blowGuard(dmg)) return; /* [golpes] */ buffs::reveal(); auto fh = skillfx::onHurt(dmg * gDefMul * supDef() * stt::heroTaken(), false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.blocked) return;
            if (getenv("GCTEST_AIDBG")) fprintf(stderr, "hurt %.0f hp=%.0f react=%d v=%.0f,%.0f\n", dmg, P.hp, react, vx, vy);
            dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg; P.hp -= dmg; if (P.hp <= 0) buffs::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; hitStop = fmaxf(hitStop, (react ? 4.f : 2.f) / 55.f);
            bool arm = false; if (P.state == S_ATK) for (auto& iv : ARMOR[P.combo]) { int f = int(P.stateT * 55); if (f >= iv.first && f <= iv.second) arm = true; }
            if (P.hp > 0 && (arm || fh.noStagger)) return;   // hyper/super armor do golpe: toma dano sem reagir
            P.dir = -dir; P.vx = dir * vx; if (vy > 0 || react == 2) { P.vy = fmaxf(vy, 150); P.ground = false; } P.combo = 0; P.queued = false; running = false;
            P.heavy = react == 1; setState(P, P.hp <= 0 ? S_DIE : react == 2 ? S_DOWN : S_HIT, P.hp <= 0 || react == 2 ? A_DIE : A_HIT);
            P.invul = react == 2 ? 100.f / 55 : 0; csfx(P.hp <= 0 ? "die" : react == 2 ? "down" : "hit", P.hp <= 0 ? "elesis_die" : "elesis_hit"); };   // frontdown: invul f0-65 + 35 ticks
        for (auto& h : gMonHits) { h.life -= dt;
            if (P.state != S_DIE && P.invul <= 0 && fabsf(P.x - h.x) < h.w * 0.5f + 30 && P.y < h.y + h.h * 0.5f && P.y + PLAYER_H > h.y - h.h * 0.5f) { h.life = 0; gHost.hurt(h.dmg, h.dir, h.vx, h.vy, h.react); stt::hitHero(h.dt, h.base); } }
        gMonHits.erase(std::remove_if(gMonHits.begin(), gMonHits.end(), [](const MonHit& h) { return h.life <= 0; }), gMonHits.end());
        auto startAtk = [&](Ent& m) {
            MonType& T = *m.type; m.hitsDone = 0; m.atkAnim = nullptr; m.atkDmg = 0; m.atkHits = T.hits; m.atkProj = false; m.atkSummon.clear(); m.atkRange = 0; m.atkFx = nullptr; m.cool = T.cooldown;
            if (!T.batk.empty()) { float adx = fabsf(hero.x - m.x); std::vector<int> ok;
                for (int i = 0; i < (int)T.batk.size(); i++) if (T.batk[i].proj || T.batk[i].range >= adx * 0.9f) ok.push_back(i);
                int i = ok.empty() ? rand() % (int)T.batk.size() : ok[rand() % ok.size()]; auto& B = T.batk[i];
                m.atkAnim = &B.anim; m.atkDmg = B.dmg; m.atkHits = B.hits; m.atkProj = B.proj; m.atkSummon = B.summon; m.cool = B.cooldown; m.atkRange = B.range; m.atkFx = &B.fx; }
            setState(m, S_ATK, A_ATK1); };
        gHost.projs = &projs; mfx::drive(S, P, gHost, dt);
        for (auto& m : S.mobs) {
            if (m.gone || m.gate) continue; MonType& T = *m.type;
            if (!m.uid) { static int nextUid = 0; m.uid = ++nextUid; } if (m.dead) { buffs::forgetMon(m.uid); stt::forget(m.uid); }
            m.animT += dt; m.stateT += dt; m.cool -= dt; m.flash -= dt; m.armorT -= dt; if (m.state != S_HIT && m.stateT > 1.5f) m.stunHits = 0;
            if (m.hpShow > m.hp) { static std::map<int, std::pair<float, float>> tr; auto& q = tr[m.uid]; if (m.hp != q.first || m.flash > 0) q = {m.hp, (m.hpShow - fmaxf(m.hp, 0)) / 0.5f}; m.hpShow = fmaxf(fmaxf(m.hp, 0), m.hpShow - fmaxf(q.second, 1) * dt); }   // [cobertura] o trecho perdido some em 0,5 s
            if (m.state == S_DIE && !m.aiDie) { m.vx *= 0.95f; if (m.stateT > m.model->get(A_DIE).dur() + (m.boss ? 220 : 99) / 55.f) m.gone = true; physics(S, m, dt, false); continue; }
            if (dlg::isOpen() && !m.dead) { m.vx = 0; if (!m.type->fly) physics(S, m, dt, false); continue; }   // [clima] dialogo aberto: ninguem se move
            if (m.aiDie && m.stateT > 5.f) { m.gone = true; continue; }   // seguranca: script que nunca chama EndMonster
            if (T.ai) {   // IA original (AI_*.lua via ai_vm.h), 55 frames logicos/s
                gHost.m = &m; { static Ent ghost; ghost.x = P.x; ghost.y = P.y; ghost.state = S_DIE; gHost.hero = stt::monBlind(m.uid) || buffs::confused(m.uid) ? &ghost : heroSeen(P); } gHost.projs = &projs; if (stt::monStopped(m.uid)) { m.vx = 0; if (!m.aiFly) physics(S, m, dt, true); continue; }
                if (!m.ai) { static int aiIdx = 0; m.ai = std::make_shared<aivm::AiInstance>(); aivm::start(*m.ai, *T.ai, aiIdx++, gHost, T.mi.init.c_str()); }
                for (m.aiAcc += dt; m.aiAcc >= 1.f / 55; m.aiAcc -= 1.f / 55) { if (m.ground) m.aiSx = fabsf(m.aiSx) <= 0.0005f ? 0 : m.aiSx - (m.aiSx > 0 ? 0.0005f : -0.0005f); int st0 = m.ai->state; aivm::tick(*m.ai, gHost); if (getenv("GCTEST_AIDBG") && m.ai->state != st0) fprintf(stderr, "ai %d %s -> %s x=%.0f hero_dx=%.0f dy=%.0f ground=%d\n", m.ai->index, m.type->name.c_str(), aivm::stateName(*m.ai), m.x, P.x - m.x, P.y - m.y, m.ground); if (m.aiNoContact > 0) m.aiNoContact--; if (m.gone) break; }
                if (m.gone) continue;
                m.vx = m.aiSx * AIV * m.dir;
                if (aivm::moveCheck(*m.ai) && m.ground && m.vx != 0 && (edgeAhead(S, m, 25) || m.x < 20 || m.x > S.worldW - 20)) aivm::onMoveFail(*m.ai, gHost);
                if (m.aiFly) { m.x += m.vx * dt; m.y += m.vy * dt; m.x = fmaxf(10, fminf(S.worldW - 10, m.x)); m.ground = false; }
                else physics(S, m, dt, m.aiNoContact > 0);
                if (dt > 0 && m.aiAnim) applyRoot(m, m.aiAnim, m.ai->iFrame);
                continue; }
            float dx = P.x - m.x, adx = fabsf(dx), ady = fabsf(P.y - m.y);
            bool sees = P.state != S_DIE && !buffs::hidden() && adx < T.sight && ady < 160;
            bool ranged = T.range2 > 0;
            float meleeR = fminf(T.range * 0.6f, 110.f) + T.wpx * 0.3f;
            if (m.state == S_HIT) { if (m.ground) slowDown(m, dt); if (m.stateT > 0.4f) setState(m, S_IDLE, A_IDLE); }
            else if (m.state == S_ATK) {   // ataque: anim/dano/hits do bossatk escolhido, senao o ataque padrao do tipo
                const Anim& A = m.atkAnim ? *m.atkAnim : T.model.get(A_ATK1); float dur = A.nframes ? fminf(A.dur(), 3.0f) : 0.8f;
                m.vx = 0;
                if (m.atkFx) { int pf = int((m.stateT - dt) * 55), cf = int(m.stateT * 55); for (auto& b : *m.atkFx) if (pf < b.frame && cf >= b.frame) spawnFx(b.fx, m.x + m.dir * b.x, m.y + b.y, m.dir); }
                for (; m.hitsDone < m.atkHits && m.stateT >= dur * (0.35f + 0.4f * m.hitsDone / std::max(1, m.atkHits - 1 + (m.atkHits == 1))); m.hitsDone++) {
                    if (m.hitsDone == 0 && !m.atkSummon.empty() && m.atkSummon != "-") for (auto* T2 : S.types) if (T2->name == m.atkSummon && T2->model.mesh.nidx && S.mobs.size() < 40) {
                        Ent sm; sm.type = T2; sm.model = &T2->model; sm.x = m.x + m.dir * 80; sm.y = m.y + 40; sm.dir = m.dir; sm.hp = sm.maxHp = sm.hpShow = T2->hp; summons.push_back(sm); break; }
                    float dmg = (m.atkDmg > 0 ? m.atkDmg : T.atk) * gDefMul * supDef();
                    if (m.atkProj || (ranged && adx > meleeR)) projs.push_back({m.x + m.dir * 30, m.y + T.hpx * 0.5f, m.dir * 380, dmg, 2.5f});
                    else if ((P.x - m.x) * m.dir > -15 && adx < fmaxf(meleeR, m.atkDmg > 0 ? m.atkRange : 0) + 20 && ady < 90 && P.invul <= 0 && P.state != S_DIE) {
                        if (blowGuard(dmg)) { if (P.invul <= 0) P.invul = 0.12f; continue; }   // [golpes]
                        buffs::reveal(); auto fh = skillfx::onHurt(dmg * buffs::monAtkMul(m.uid), false, P.hp, playerHpMax, mp); dmg = fh.dmg; if (fh.reflect > 0) m.hp = fmaxf(1, m.hp - fh.reflect); if (fh.blocked) { P.invul = 0.12f; continue; }
                        dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)dmg, true}); gDmgIn += dmg;
                        P.hp -= dmg; if (P.hp <= 0) buffs::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = m.atkHits > 1 ? 0.12f : 0.8f; if (P.hp > 0 && fh.noStagger) continue; P.vx = m.dir * 220; P.vy = 220; P.combo = 0;
                        setState(P, P.hp <= 0 ? S_DIE : S_HIT, P.hp <= 0 ? A_DIE : A_HIT); csfx(P.hp <= 0 ? "die" : "hit", P.hp <= 0 ? "elesis_die" : "elesis_hit");
                    }
                }
                if (m.stateT >= dur) { setState(m, S_IDLE, A_IDLE); m.atkAnim = nullptr; }
            } else if (T.fly) {   // voador: paira em senoide, segue o jogador acima dele e mergulha para atacar
                if (m.homeY == 0) m.homeY = m.y + 80;
                if (sees) m.dir = dx > 0 ? 1.f : -1.f;
                float ty = (sees ? P.y + 90 : m.homeY) + sinf(m.animT * 2.2f) * 25;
                if (sees && adx < meleeR + 40 && m.cool <= 0) { startAtk(m); m.vy = -260; }
                else { m.vx = sees ? (adx > meleeR * 0.8f ? m.dir * T.speed * 1.1f : 0) : m.dir * T.speed * 0.5f;
                    if (!sees && (m.x < 20 || m.x > S.worldW - 20 || m.stateT > 3)) { m.dir = -m.dir; m.stateT = 0; }
                    m.vy = (ty - m.y) * 2.5f; if (m.anim != A_WALK && m.anim != A_IDLE) { m.anim = A_IDLE; m.animT = 0; } }
            } else if (m.ground) {
                bool inMelee = adx < meleeR && ady < 70, inRange = ranged && adx < T.range2 && ady < 60;
                if (sees) m.dir = dx > 0 ? 1.f : -1.f;
                float bossR = 0; for (auto& B : T.batk) bossR = fmaxf(bossR, B.range * 0.9f);
                if (sees && (inMelee || inRange || (bossR > 0 && adx < bossR && ady < 90)) && m.cool <= 0) { startAtk(m); m.vx = 0; }
                else if (sees && !inMelee && !(inRange && adx > meleeR * 2)) {
                    if (edgeAhead(S, m, 25)) { m.vx = 0; if (m.anim != A_IDLE) { m.anim = A_IDLE; m.animT = 0; } }
                    else { m.vx = m.dir * T.speed * 1.2f; if (m.anim != A_WALK) { m.anim = A_WALK; m.animT = 0; } }
                } else if (!sees) {   // patrulha
                    if (edgeAhead(S, m, 25) || m.x < 20 || m.x > S.worldW - 20) m.dir = -m.dir;
                    m.vx = m.dir * T.speed * 0.6f; if (m.anim != A_WALK) { m.anim = A_WALK; m.animT = 0; }
                } else { m.vx = 0; if (m.anim != A_IDLE) { m.anim = A_IDLE; m.animT = 0; } }
            }
            if (T.fly && m.state != S_HIT) { m.x += m.vx * dt; m.y += m.vy * dt; if (m.state == S_ATK) m.vy *= 0.97f; m.x = fmaxf(10, fminf(S.worldW - 10, m.x)); m.ground = false; }
            else physics(S, m, dt, false);
        }
        for (auto& sm : summons) S.mobs.push_back(sm);
        // colisao de corpo (PushCheck do GC): o jogador nao atravessa monstros vivos no chao [EST: larguras]
        if (P.state != S_DIE) for (auto& m : S.mobs) { if (m.dead || m.gone || m.gate || m.aiFly || m.type->fly) continue;
            float half = m.type->wpx * 0.25f + 12, d = P.x - m.x; if (fabsf(d) < half && fabsf(P.y - m.y) < 50 && P.ground && m.ground) {   // separa aos poucos; quem anda contra o outro cede
                float over = half - fabsf(d), st = fminf(over, 260 * dt), sg = d >= 0 ? 1.f : -1.f; bool into = mx && mx * sg < 0; if (m.boss || m.heavy || into) P.x += sg * st; else m.x -= sg * st; } }
        dob::update(dt, S, P, P.state == S_ATK ? P.combo : -1, [&](Ent& m, const dob::Def& d, int slot, float dir) { AtkDef B = ATK[slot]; B.dmgPct = d.dmg; B.knockX = (d.pull ? -1 : 1) * d.kx / (55 * 320.f); B.launchY = d.ky; B.knockDown = d.react >= 2; B.nHits = 1; B.reach = 1e6f;
            hitOnly = &m; hitSlot = slot; hitDir = dir; hitSlow = d.slow > 0 && dob::hitFirst ? d.slow : -1; hitType = stt::reaction(d.name); doHit(B, 0); hitType = 0; stt::hitMon(m.uid, d.name, playerAtk / 9.45f); hitSlow = 0; dob::drain(d, P.hp, playerHpMax, mp, mpMax); hitOnly = nullptr; hitSlot = -1; hitDir = 0; },
            [&](const dob::Def& d, dob::Ob& o) { float dir = o.vx * o.dir > 1 ? 1.f : o.vx * o.dir < -1 ? -1.f : P.x >= (o.own ? o.own->x : o.x) ? 1.f : -1.f; blows::hitDt = &d.name; blows::hitOb = &o; /* [golpes] */ gHost.hurt(o.base * d.pd, dir, d.px, d.py, d.pr); stt::hitHero(d.name, o.base); });
        blows::hitDt = nullptr; blows::hitOb = nullptr; blows::objects(dt, P, mx, up, down, projs);   // [golpes] simbolos, circulo, muros
        if (P.state == S_ATK && !hdm::objs.empty()) { static int hs = -1; static unsigned hm = 0; if (hs != dob::atkSerial) { hs = dob::atkSerial; hm = 0; } int hi = 0; for (auto& h : HITS[P.combo]) { int hf = int(P.stateT * 55); unsigned bit = 1u << (hi++ & 31); if (hf >= h.f0 && hf <= h.f1 && !(hm & bit)) { hm |= bit; float hx = P.x + P.dir * (h.x + h.w * 0.5f); { if (getenv("GCTEST_BLOWDBG")) for (auto& o : hdm::objs) fprintf(stderr, "POTE %s vida=%.0f x=%.0f y=%.0f hp=%d | %.0f %.0f %.0f %.0f\n", o.d->name.c_str(), o.life, o.x, o.y, (int)o.hp, hx, P.y + h.y, h.w, h.h); hdm::strike(hx, P.y + h.y, h.w, h.h); } } } }   // [golpes] o golpe do Lass quebra o proprio pote
        if (const char* aq = getenv("GCTEST_ARROW")) { static float at = 0; at += dt; if (at > 1.5f) { at = 0; auto d = dob::defs.find(aq); static Ent src; src.x = P.x + 260; src.y = P.y; if (d != dob::defs.end()) if (dob::Ob* o = dob::add(&d->second, P.x + 260, P.y, -1, 0, 0, 0, 0)) { o->foe = true; o->own = &src; o->base = 20; } float h0 = P.hp; (void)h0; fprintf(stderr, "FLECHA hp=%.0f papel=%s refl=%d\n", P.hp, blows::now.c_str(), blows::refl); } }   // [golpes] teste: flecha inimiga pela frente
        if (const char* hq = getenv("GCTEST_HURT")) { static float ht = 0; ht += dt; if (ht > atof(hq)) { ht = 0; if (P.invul <= 0) { float h0 = P.hp; gHost.hurt(60, -P.dir, 200, 0, 0); fprintf(stderr, "HURT dano=%.0f papel=%s estado=%d mp=%.2f\n", h0 - P.hp, blows::now.c_str(), P.state, mp); } } }
        {   // golpes programados: a regra roda em harddmg.h; aqui entram alvos e saem acertos, objetos comuns e tremor
            hdm::Env& E = dob::henv; E.worldW = S.worldW; E.worldH = S.worldH; E.hx = P.x; E.hy = P.y; E.dir = P.dir; E.left = mx < 0; E.right = mx > 0; E.up = actHeld(B_UP); E.down = down; E.attack = atk; E.stone = P.state == S_ATK; E.frame = P.state == S_ATK ? int(P.stateT * 55) : 0;
            E.ground = [&S](float x, float y) { return groundUnder(S, x, y, false); }; E.mobs.clear(); if (!hdm::objs.empty()) for (auto& m : S.mobs) if (!m.gone) E.mobs.push_back({m.uid, 0, m.x, m.y, m.type->wpx, m.type->hpx, !m.dead, false});
            if (dt > 0) hdm::update(dt, E);
            for (auto& e : hdm::take()) { Ent* tm = nullptr; if (e.mob >= 0) for (auto& m : S.mobs) if (m.uid == e.mob && !m.gone) tm = &m; auto dd = dob::defs.find(e.dt);
                if (e.type == hdm::CREATED || e.type == hdm::SPAWN) { if (dd == dob::defs.end()) continue; if (dob::Ob* o = dob::add(&dd->second, e.x, e.y, e.dir, dob::pupSlot, dob::atkSerial, 0, 0)) { o->x = e.x; o->y = e.y; if (e.ang != 0) o->ang = e.ang; if (e.sx > 0) o->sx = e.sx; if (e.type == hdm::CREATED) { o->pup = e.obj; o->hit = false; } } }
                else if (e.type == hdm::HIT && tm && !tm->dead) { for (auto& o : dob::obs) if (o.pup == e.obj) { dob::emitParts(o, 'h', dob::P_HIT, 0, 0, e.x, e.y); break; }
                    if (e.dmg > 0) { AtkDef B = ATK[dob::pupSlot]; B.dmgPct = e.dmg; B.knockX = e.kx / (55 * 320.f); B.launchY = e.ky; B.knockDown = e.react >= 2; B.nHits = 1; B.reach = 1e6f; hitOnly = tm; hitSlot = dob::pupSlot; hitDir = e.dir; hitSlow = -1; hitType = e.status >= 2 && e.status <= 5 ? e.status : stt::reaction(e.dt); doHit(B, 0); hitType = 0; stt::hitMon(tm->uid, e.dt, playerAtk / 9.45f); hitSlow = 0; hitOnly = nullptr; hitSlot = -1; hitDir = 0; } }
                else if (e.type == hdm::PULL && tm && !tm->boss) { tm->x = fminf(fmaxf(tm->x + e.kx / 55, 20), S.worldW - 20); if (e.ky > 0) { tm->vy = fmaxf(tm->vy, e.ky); tm->ground = false; } }
                else if (e.type == hdm::QUAKE) dob::quake = fmaxf(dob::quake, e.dmg);
                else if (e.type == hdm::MP) mp = fmaxf(0, fminf(mpMax, mp + e.dmg)); } }
        for (auto& pr : projs) {
            pr.x += pr.vx * dt; pr.life -= dt;
            if (pr.life > 0 && fabsf(pr.x - P.x) < 25 && pr.y > P.y && pr.y < P.y + PLAYER_H && P.invul <= 0 && P.state != S_DIE) {
                if (blowGuard(pr.dmg)) { pr.life = 0; continue; }   // [golpes]
                pr.life = 0; auto fh = skillfx::onHurt(pr.dmg * gDefMul * gSpDefMul * supDef(), true, P.hp, playerHpMax, mp); if (fh.blocked) { P.invul = 0.12f; continue; }
                dnums.push_back({P.x, P.y + PLAYER_H, 0, (int)fh.dmg, true}); gDmgIn += fh.dmg;
                P.hp -= fh.dmg; buffs::reveal(); if (P.hp <= 0) buffs::tryRevive(P.hp, playerHpMax); P.flash = 0.15f; P.invul = 0.8f; if (P.hp > 0 && fh.noStagger) continue; P.vx = (pr.vx > 0 ? 1 : -1) * 200; P.vy = 200; P.combo = 0;
                setState(P, P.hp <= 0 ? S_DIE : S_HIT, P.hp <= 0 ? A_DIE : A_HIT); csfx(P.hp <= 0 ? "die" : "hit", P.hp <= 0 ? "elesis_die" : "elesis_hit");
            }
        }
        projs.erase(std::remove_if(projs.begin(), projs.end(), [](const Proj& p) { return p.life <= 0; }), projs.end());

        // ---------------- gatilhos da sala
        for (auto& m : S.mobs) if (m.dead && m.slot >= 0 && !trgDead.count(m.slot)) { bool other = false; for (auto& q : S.mobs) if (q.slot == m.slot && !q.dead) other = true; if (!other) trgDead.insert(m.slot); }
        TR.tick(dt, {P.x, P.y, P.state != S_DIE}); aliveCount = 0; for (auto& m : S.mobs) if (!m.dead) aliveCount++; { float cx = TR.blockTiles(TR.clampX(P.x), P.y, P.vx); if (cx != P.x) { P.x = cx; P.vx = 0; } } for (auto& m : S.mobs) if (!m.dead) m.x = TR.clampX(m.x);
        {   // [clima] agua, ar, clima e desafio
            static float dmg0 = 0; static int back0 = 0, spec0 = 0; static bool dead0 = false; bool dead = P.state == S_DIE; if (gDmgIn < dmg0) dmg0 = gDmgIn;
            wth::on = TR.water; wth::level = TR.waterY; if (wth::on && wth::zones.empty()) for (auto& o : TR.objs) if (o.type == 1 && o.on) wth::zones.push_back({o.x, groundUnder(S, o.x, o.y + 60, false), 0});
            static const bool ex = getenv("GCTEST_O2FREE") != nullptr; bool free = ex; for (int e : equipped) for (int q : {1412, 2884, 7916, 50600}) if (e == q || e == q * 10) free = true;
            if (float d = wth::tick(dt, {P.x, P.y, !dead, free, dlg::isOpen()}); d > 0) { P.hp -= d; if (P.hp <= 0) { P.hp = P.ground ? 0 : 1; if (P.ground) { fprintf(stderr, "sem ar: morreu t=%.1f\n", stageT); setState(P, S_DIE, A_DIE); csfx("die", "elesis_die"); dead = true; } } }
            if (!dead) wth::cross(-1, P.x, P.y); for (auto& m : S.mobs) if (!m.dead && !m.gone && m.uid) wth::cross(m.uid, m.x, m.y);
            dlg::subjTick(dt, {aliveCount, comboN, dlg::nBack != back0, dlg::nSpec != spec0, gDmgIn - dmg0, dead && !dead0}); if (dlg::bHp > 0 && !dead) P.hp = fminf(playerHpMax, P.hp + 5 * 55 * dt);
            gSubjDef = dlg::hurtMul(); dmg0 = gDmgIn; back0 = dlg::nBack; spec0 = dlg::nSpec; dead0 = dead;
            std::swap(fxInst, uiInst); std::swap(parts, uiParts); updateFx(dt); std::swap(fxInst, uiInst); std::swap(parts, uiParts); }
        if (P.state != S_DIE && TR.jumpZone(P.x, P.y, P.vy)) { gob::used(P.x, P.y); /* [montaria] */ P.ground = false; if (P.state != S_ATK) setState(P, S_JUMP, A_JUMP); }
        for (auto& h : gHaz) {   // [EST] a cada rec segundos nasce o objeto e dura cont segundos (rec 0 = sempre ligado); forca = ataque medio dos monstros da sala
            h.t += dt; if (h.t < h.start) continue; float ph = h.t - h.start, cyc = h.rec > 0 ? fmodf(ph, h.rec) : 0; int c = h.rec > 0 ? int(ph / h.rec) : 0; bool alive = false; for (auto& o : dob::obs) if (o.hz == h.id) { alive = true; if (h.rec > 0 && h.dur > 0 && cyc > h.dur) o.life = 0; }
            if (h.rec > 0 ? c == h.cyc : alive) continue; h.cyc = c; auto d = dob::defs.find(h.dt); if (d == dob::defs.end()) continue;
            if (dob::Ob* o = dob::add(&d->second, h.x, h.y, h.dir ? -1.f : 1.f, -1, 0, -d->second.x, 0)) { float at = 0; int n = 0; for (auto* T : S.types) if (T->atk > 0) { at += T->atk; n++; } dob::inherit(o, true, nullptr, (n ? at / n : 100) / 60); o->hz = h.id; if (h.life > 1) o->life = (float)h.life; } }
        mgame::tick(S, P, dt, kills - dungeonKills0, playerHpMax);   // [modos]
        // ---------------- portal / proximo estagio
        static float waveT = 0; if (aliveCount > 0 || S.pending.empty()) waveT = 0; else { waveT += dt; for (auto& m : S.pending) if (m.slot < 0) waveT = 99; }   // quem chama a onda e o gatilho; 8 s sem ninguem vivo = chama assim mesmo [EST]
        if (aliveCount == 0 && !S.pending.empty() && waveT > 8) { if (getenv("GCTEST_CLEAR") && waveT < 90) printf("onda por espera na sala %d\n", stageIdx + 1); waveT = 0;
            int w = 1 << 30; for (auto& m : S.pending) w = std::min(w, m.wave);
            for (auto it = S.pending.begin(); it != S.pending.end();) if (it->wave == w) { S.mobs.push_back(*it); it = S.pending.erase(it); aliveCount++; } else ++it; }
        if (testHold) { static float nx = 0; if (t >= nx) { nx = t + 1; printf("hold t=%.0f x=%.0f\n", t, P.x); } }
        const bool lastRoom = stageIdx + 1 >= (int)order.size() || trgHasWin;   // sala com gatilho de vitoria encerra a fase mesmo sem ser a ultima da lista (chefe sorteado, volta de sala)
        if (lastRoom && !gBossCam) {   // chefe caiu: a camera fecha nele por 3 s, com o jogo a 75%
            const Ent* bd = nullptr; bool ba = false; for (auto& m : S.mobs) if (m.boss) { if (m.dead) bd = &m; else ba = true; } for (auto& m : S.pending) if (m.boss) ba = true;
            if (bd && !ba && P.state != S_DIE) { gBossCam = true; gCam.bossDeath(bd->x, bd->y); } }
        if (lastRoom && aliveCount > 0 && !modes::run.inf()) {   // sala final com chefe: chefe morto encerra a fase; os capangas caem junto
            bool bd = false, ba = false; for (auto& m : S.mobs) if (m.boss) (m.dead ? bd : ba) = true; for (auto& m : S.pending) if (m.boss) ba = true;
            if (bd && !ba) { S.pending.clear(); for (auto& m : S.mobs) if (!m.dead) { m.hp = 0; m.dead = true; m.looted = true; setState(m, S_DIE, A_DIE); m.vx = 0; spawnFx("Goblin_Shock_01", m.x, m.y + 40, 1); } aliveCount = 0; } }
        bool cleared = aliveCount == 0 && S.pending.empty() && modes::run.mayEnd();
        if (!victory) { int w = 0; float bh = -1; for (auto& m : S.mobs) { w = std::max(w, m.wave); if (m.boss && !m.dead && !m.gate && m.maxHp > 0) bh = fmaxf(bh, m.hp / m.maxHp); } stageBgm(S.bgm, w, cleared, bh, false); }
        { static bool wasCleared = true; if (cleared && !wasCleared) { printf("sala %d/%d limpa em %.1f: %s\n", stageIdx + 1, (int)order.size(), t, lastRoom ? "fim (sem portal)" : "portal aberto"); if (!lastRoom) sfx("gate_open"); } if (!cleared && wasCleared && getenv("GCTEST_CLEAR")) for (auto& m : S.mobs) if (!m.dead && !m.gone) printf("nasceu %s uid=%d onda=%d x=%.0f\n", m.type->name.c_str(), m.uid, m.wave, m.x); wasCleared = cleared; }
        float gx = S.gateX > 0 ? S.gateX : S.worldW - 40, gy = S.gateX > 0 ? S.gateY : lowestGround(S, S.worldW - 40);
        if (gy < -1e8f || gy > 1e8f) gy = 20;
        const bool noGate = lastRoom || trgAuto; static float endT = 0; if (trgWinT >= 0) trgWinT += dt; endT = noGate && (cleared || trgWinT >= 0) && !victory && P.state != S_DIE ? endT + dt : 0; const bool autoEnd = trgWinT > 5 || endT > (trgAuto && !lastRoom ? 20 : trgHasWin ? 14 : 5);   // a sala final nunca tem portal (a unica porta dos scripts e a de entrada): vencer encerra a fase (5 s fixos + 1 s ate o resultado; algumas salas somam mais, ainda nao exportado)
        gx = fminf(gx, S.worldW - 30);
        {   // portal original: zona de luz sobre a base (Portal_Zone01-06), cada camada no seu ciclo
            static float zt[6]; for (int i = 0; i < 6; i++) { if (!cleared || victory || noGate) { zt[i] = 0; continue; } if ((zt[i] -= dt) > 0) continue; std::string n = "Portal_Zone0" + std::to_string(i + 1); auto q = fxDefs.find(n); if (q == fxDefs.end()) { zt[i] = 1; continue; } zt[i] = q->second[0].life; spawnFx(n, gx, gy, 1); }
            { static float at = 0; float ax, ay; if (!victory && TR.goal(ax, ay)) { if ((at -= dt) <= 0) { at = 0.8f; ay = groundUnder(S, ax, ay + 60, false); spawnFx("Portal_Zone01", ax, ay, 1); spawnFx("cursor04", ax, ay + 150, 1); } } else at = 0; }   // sala que pede para ir ate um ponto: marca o lugar
            static float pt = 0; if (nearGate) { if ((pt -= dt) <= 0) { pt = 0.8f; for (const char* c : {"cursor01", "cursor02", "cursor03", "cursor04"}) spawnFx(c, gx, gy + 150, 1); /* [montaria] */ } } else pt = 0; }
        gob::collect(S, TR); gob::tick(dt);   // [montaria]
        { static float zt = 0; if ((zt -= dt) <= 0) { zt = 0.8f; for (auto& z : gob::pads) if (fabsf(z.x - P.x) < 45 && fabsf(z.y - P.y) < 40) for (const char* c : {"cursor01", "cursor02", "cursor03", "cursor04"}) spawnFx(c, z.x, z.y + 150, 1);   // [montaria] aviso so em cima; o brilho e o Jump_Zone original
            for (auto& w : S.warps) { for (int q = 0; q < 2; q++) { float wx = q ? w.x2 : w.x1, wy = q ? w.y2 : w.y1; if (fabsf(wx - P.x) > 700) continue; spawnFx("Portal_Zone01", wx, wy, 1); if (fabsf(wx - P.x) < 45 && fabsf(wy - P.y) < 40) spawnFx("cursor04", wx, wy + 150, 1); } } } }
        for (auto& m : S.mobs) {   // aviso ao notar o jogador e saque ao morrer
            if (!m.noticed && !m.dead && !m.boss && P.state != S_DIE && fabsf(m.x - P.x) < 260 && fabsf(m.y - P.y) < 120) { m.noticed = true; spawnFx("Goblin_Shock_01", m.x, m.y + m.type->hpx + 20, 1); spawnFx("Goblin_Shock_02", m.x, m.y + m.type->hpx + 20, 1); }
            if (m.dead && !m.looted && m.hp <= 0) { if (m.boss) sfx("boss_defeat"); loot(m); } }   // [drops]
        for (auto& d : drops) { if (d.gone) continue; d.animT += dt * d.dp.spin();   // [drops] queda, quique e coleta do original (drops.h)
            const int b0 = d.dp.bounces; drp::update(d.dp, d.x, d.y, dt, S.worldW, dropZones, [&](float x, float y) { float g = groundUnder(S, x, y, false); if (g < -1e8f) { float l = lowestGround(S, x); if (l < 1e8f && l > -1e8f) g = l; } return g; });   // [drops]
            static const bool dbg = getenv("GCTEST_DROPDBG"); if (dbg && (d.dp.bounces != b0 || d.dp.ticks % 10 == 0) && d.dp.ticks < 80) fprintf(stderr, "drop %s st=%d tick=%d x=%.1f y=%.1f quiques=%d\n", d.dropGp ? "gp" : "item", d.dp.st, d.dp.ticks, d.x, d.y, d.dp.bounces);   // [drops]
            if (d.dp.st == drp::GONE) d.gone = true; else if (P.state != S_DIE && drp::touch(d.dp, d.x, d.y, P.x, P.y, PLAYER_H)) { if (dbg) fprintf(stderr, "pegou tick=%d dist=%.0f gp=%d item=%d\n", d.dp.ticks, fabsf(d.x - P.x), d.dropGp, d.dropItem); takeDrop(d, true); } }   // [drops]
        drops.erase(std::remove_if(drops.begin(), drops.end(), [](const Ent& e) { return e.gone; }), drops.end()); stageT += dt;
        if (static const int tc = getenv("GCTEST_CLEAR") ? std::max(1, atoi(getenv("GCTEST_CLEAR"))) : 0; tc && !victory) {
            if (tc == 2 || modes::run.on) { static float kt = 0; if ((kt += dt) > 0.7f) { kt = 0; for (auto& m : S.mobs) if (!m.dead && !m.gone && !m.gate) { m.hp = 0; m.dead = true; if (getenv("GCTEST_EXP")) gainExp(m.type->exp); /* [telas] teste do balanceamento */ if (modes::run.on) kills++; setState(m, S_DIE, A_DIE); m.vx = 0; } } P.invul = 1; } else { S.mobs.clear(); S.pending.clear(); }   // 2 = mata como no jogo: ondas e gatilhos contam as mortes
            { float ax, ay; if (tc == 2 && TR.goal(ax, ay)) { P.x = ax; P.y = ay + 4; P.vx = P.vy = 0; } }
            if (tc == 1 || cleared) if (!noGate) if (fabsf(P.x - gx) > 50 || fabsf(P.y - gy) > 38) { P.x = gx; P.y = gy + 2; P.vx = P.vy = 0; } }
        // sala so de pulos (nenhum inimigo): um botao leva para cima do portal
        if (!S.mobs.empty() || !S.pending.empty()) S.foes = true;
        skipOk = !S.foes && !noGate && cleared && !victory && P.state != S_DIE && !modes::run.on && !mnt::riding() && !dlg::isOpen() && !stt::heroLocked() && !trgFreeze && !gMove.busy();
        { static bool kh = false; bool kp = actHeld(B_SKIP); if (const char* q = getenv("GCTEST_SKIP")) kp = t >= atof(q) && t < atof(q) + 0.2f; if (kp && !kh && skipOk && !nearGate) { fprintf(stderr, "pulou a sala %s: %.0f,%.0f -> %.0f,%.0f\n", S.dir.c_str(), P.x, P.y, gx, gy); P.x = gx; P.y = gy + 2; P.vx = P.vy = 0; P.invul = fmaxf(P.invul, 1); setState(P, S_IDLE, A_IDLE); sfx("portal_in", "portal"); } kh = kp; }
        nearGate = !noGate && cleared && !victory && P.state != S_DIE && P.ground && fabsf(P.x - gx) < 60 && fabsf(P.y - gy) < 40;
        static float portalT = -1;   // entrar no portal: 69 quadros parado e protegido, depois troca de sala
        if (nearGate && enterReq && portalT < 0) { portalT = 69 / 55.f; enterReq = false; sfx("portal_in", "portal"); }   // [drops]
        bool gateGo = false; if (portalT >= 0) { if (P.state == S_DIE || !cleared || gMove.busy()) portalT = -1; /* apertar de novo durante a troca pulava a sala seguinte */ else { P.vx = 0; P.invul = fmaxf(P.invul, 0.2f); if (P.state != S_IDLE) setState(P, S_IDLE, A_IDLE); if (pm.has(A_PORTAL)) { P.anim = A_PORTAL; P.animT = 69 / 55.f - portalT; } if ((portalT -= dt) <= 0) { portalT = -1; gateGo = true; } } }
        int goTo = -1; if (trgNext >= 0 && !victory) { char suf[16]; snprintf(suf, sizeof suf, "_%02d", trgNext); for (int q = 0; q < (int)order.size(); q++) { const std::string& o = order[q]; if (o.size() > 3 && o.compare(o.size() - strlen(suf), strlen(suf), suf) == 0) goTo = q; } fprintf(stderr, "gatilho: proxima sala %d -> %d\n", trgNext, goTo); trgNext = -1; if (goTo < 0 && !lastRoom) goTo = stageIdx + 1; }
        // [ritmo] troca de sala: 1 s com a tela escurecendo, protegido e parado; depois clareia ja na sala nova
        const bool winNow = autoEnd && !victory && goTo < 0 && (lastRoom || trgWinT >= 0), wasMove = gMove.busy();
        if (!victory && !winNow && (gateGo || autoEnd || goTo >= 0)) { gMove.start(goTo >= 0 ? goTo : stageIdx + 1); if (!wasMove) fprintf(stderr, "troca de sala em %.2f -> %d\n", t, gMove.to); gateGo = false; goTo = -1; }
        if (gMove.busy() || gMove.in > 0) { P.vx = gMove.busy() ? 0 : P.vx; if (gMove.busy()) P.invul = fmaxf(P.invul, 0.2f); if (P.state == S_DIE) gMove.cancel(); int go = gMove.step(dt); if (go >= 0) { goTo = go; fprintf(stderr, "sala nova em %.2f\n", t); } }
        if (gateGo || (autoEnd && winNow) || goTo >= 0) { enterReq = false; if (getenv("GCTEST_CLEAR")) { printf("saiu sala %d/%d em %.1f por %s\n", stageIdx + 1, (int)order.size(), t, goTo >= 0 || trgWinT >= 0 ? "gatilho" : gateGo ? "portal" : "espera"); fflush(stdout); } /* [drops] o som do portal sai ao entrar nele */
            if (goTo >= 0) { stageIdx = goTo; enterStage(stageIdx, false); }
            else if (!lastRoom && trgWinT < 0) { stageIdx++; enterStage(stageIdx, false); }
            else if (!victory) { victory = 1; sfx("stage_clear");
                { std::string k = order[0].substr(order[0].find_last_of('/') + 1); size_t u = k.find_last_of('_'); if (u != std::string::npos) k = k.substr(0, u); k += ":" + std::to_string(uiVar["diff"]);
                  gRes.time = std::max(1, (int)(SDL_GetTicks() / 1000.f - dungeonT0)); gRes.diff = uiVar["diff"]; float dr = gDmgIn / fmaxf(1, playerHpMax); gRes.rank = gRank.grade(); (void)dr; score = (long)gRank.s; dungeonExp *= 1 + rank::expBonus(gRes.rank) / 100.f;   // [ritmo]
                  fprintf(stderr, "resultado: nota %s (%.1f%% de %.0f), combo maximo %d, dano %.0f\n", rank::NAME[gRes.rank], gRank.pct(), gRank.row.total, gCombo.maxN, gCombo.maxDmg);
                  auto it = gBest.find(k); gRes.newTime = it == gBest.end() || gRes.time < it->second.first; gRes.newRank = it == gBest.end() || gRes.rank > it->second.second; if (it == gBest.end()) gBest[k] = {gRes.time, gRes.rank}; else { it->second.first = std::min(it->second.first, gRes.time); it->second.second = std::max(it->second.second, gRes.rank); } gRes.best = gBest[k].first; gRes.bestRank = gBest[k].second; }
                { bool nr = modes::run.commit(true); if (modes::run.on) { auto& b = modes::best[modes::base(order[0])]; if (modes::run.inf()) { gRes.time = modes::run.cur.time; gRes.rank = std::max(0, modes::run.rank() - 2); } if (modes::run.inf()) { std::string k = modes::base(order[0]); gBest[k.substr(0, k.find_last_of('_')) + ":" + std::to_string(uiVar["diff"])] = {b.time, std::max(0, b.rank - 2)}; } gRes.best = b.time; gRes.bestRank = modes::run.inf() ? std::max(0, b.rank - 2) : gRes.bestRank; if (modes::run.c) { int g = int(modes::run.c->gp * 1000); gpCoins += g; dunGp += g; } toast(modes::run.inf() ? mgame::endText() : nr ? "Novo recorde na cruzada!" : "Cruzada vencida!"); } }   // [modos] [EST] GP: parte GPRatio de 1.000
                 uiNum["pontos"] = (int)(kills * 100 + fmaxf(0, 600 - (SDL_GetTicks() / 1000.f - dungeonT0)) * 10); uiNum["exp"] = (int)dungeonExp; uiNum["gp"] = (int)(kills * 12);
                takeAll(); uiNum["gp"] = dunGp; uiNum["pontos"] = score;
                { std::string sl = order[0].substr(order[0].find_last_of('/') + 1); int id = dungOf(sl); if (id < 0) id = dungOf(pickedDungeon); auto cp = charProg.find(gActive); if (id >= 0 && cp != charProg.end() && cp->second.clr.insert(id).second) { std::string nw; for (auto& d : dungName) if (prereqOf(d.first) == id) nw += (nw.empty() ? "" : ", ") + d.second; if (!nw.empty()) toast("Mapa liberado: " + nw); } }
                missionEvent("clear", "", order[0].substr(order[0].find_last_of('/') + 1));
                { auto di = dungIds.find(pickedDungeon); evDungeonClear(di == dungIds.end() ? "" : pretty(dungName[di->second]), dunGp, dungeonExp); uiNum["gp"] = dunGp; uiNum["exp"] = (int)dungeonExp; }   // [eventos]
                { auto di = dungIds.find(pickedDungeon); std::string mo = di == dungIds.end() ? "" : SU.modeOf(pretty(dungName[di->second])); SU.dungeonCleared(dungeonExp, mo.empty() ? "?" : mo); }
                if (!modes::run.on) for (auto& h : heroDung) if (h.second == pickedDungeon && h.second.rfind("event", 0) && h.second.rfind("angry", 0) && h.second.rfind("landofgolden", 0)) { int n = 2 + uiVar["diff"]; giveItem(epic::COIN, n); toast("Recebido: Moeda Épica x" + std::to_string(n)); break; }   // [telas] "adquirida ao finalizar o Desafio Epico" (descricao original); quantidade [EST]
                if (getenv("GCTEST_ONCE")) run = false; lastCash = 500 + 100 * (int)dungeonLv; if (modes::run.inf() && !modes::run.cur.bosses) lastCash = 0; /* [modos] portao quebrado sem vencer chefe nao paga */ cashCoins += lastCash;   // [EST] recompensa offline em cash (pedido do usuario)
                gainExp(dungeonExp); saveGame(); playBgm("win", true); msg = useMenus ? "" : "VITORIA"; msgT = useMenus ? 2.5f : 6; }   // [drops]
        }
        if (victory) { msgT -= dt; if (msgT <= 0) { victory = 0; stageIdx = 0;
            if (!order.empty()) { std::string b = order.back().substr(order.back().find_last_of('/') + 1); size_t u = b.find_last_of('_'); if (u != std::string::npos) b = b.substr(0, u);
                for (int q = 0; q <= 24; q++) playStory(win, root, b, "clear", q); }   // falas de fim de dungeon
            if (useMenus) { std::string r = runScreen(win, "resultado_dungeon", autoplay, log); if (r == "exit") run = false;
                if (r.rfind("start_dungeon ", 0) == 0) buildOrder(dungeonDir(r.substr(14))); last = SDL_GetPerformanceCounter(); }
            enterStage(0, true); } }
        else if (msgT > 0) msgT -= dt;

        { static bool dd = false; const char* q = getenv("GCTEST_DOWN"); if (q && !dd && t > atof(q)) { dd = true; P.combo = 0; P.queued = false; setState(P, S_DOWN, A_DIE); } }
        if (getenv("GCTEST_TRACE")) fprintf(stderr, "tr %.3f %.1f %.1f st=%d an=%d f=%d vx=%.0f vy=%.0f run=%d cam=%.0f,%.0f z=%.2f mp=%.2f cd=%.1f,%.1f,%.1f,%.1f\n", t, P.x, P.y, P.state, P.anim, int(P.animT * 55), P.vx, P.vy, running, gCam.left(W), gCam.bottom(H), gCam.zoom(), mp, spCd[0], spCd[1], spCd[2], spCd[3]);
        {   // pose de vitoria: em pe e parado, com a voz do personagem; a camera fecha nele no 2o quadro (como no script)
            static float winT = -1; if (!victory || P.state == S_DIE || !pm.has(A_WINPOS)) { if (winT >= 0) gCam.setClose(false); winT = -1; }
            else if (winT >= 0 || (P.ground && P.state == S_IDLE)) { float o = winT; winT = winT < 0 ? 0 : winT + dt; const Anim& wa = pm.get(A_WINPOS);
                if (o < 0) msgT = fmaxf(msgT, fminf(5.f, wa.dur() + 0.8f));   // [EST] folga antes da tela de resultado
                { auto w = curSnd.find("win"); if (w != curSnd.end()) for (auto& e : w->second) if ((o < 0 ? -1 : int(o * 55)) < e.first && int(winT * 55) >= e.first) snd::frame("win", e.first, e.second); }   // [drops]
                P.state = S_IDLE; P.anim = A_WINPOS; P.animT = fminf(winT, (wa.nframes - 1) / wa.fps); P.vx = 0; P.invul = 0; gCam.setClose(winT * 55 >= 1); } }
        // ---------------- camera
        if (dob::quake > 0) { gCam.earthquake((int)dob::quake); playSfxEx("quake", 1, 0, true); dob::quake = 0; }   // tremor em quadros, somado a mira   // [drops]
        specTick(dt); gCam.update(dt, rdt, P.x, P.y, S.worldW, 1e6f /* [movimento] o original so limita os lados e embaixo; com o teto, quem subia na sala alta ficava atras do HUD */, W, H); camX = gCam.left(W); camY = gCam.bottom(H);
        const float Z = gCam.zoom(), WZ = W / Z, HZ = H / Z, zx = (W - WZ) * 0.5f, zy = gCam.anchorY(H) * (1 - 1 / Z);   // zx, zy = canto da area visivel na tela sem zoom
        auto layXY = [&, ay0 = gCam.anchorY(H) / Z](const auto& L, float& px, float& py, float& lw, float& lh) { px = L.x - (camX - zx) * (1 - L.sx) - zx; py = L.y - (camY - zy) * (1 - L.sy) - zy; lw = L.w; lh = L.h;
            if (Z < 1 && L.sx > 0.05f) {   // camera aberta: o fundo distante cresce junto, para continuar cobrindo a tela [EST]
                float k = L.sx >= 0.5f ? 1 / Z : 1 + (1 / Z - 1) * L.sx, ax = WZ * 0.5f, ay = ay0; /* [montaria] H ja mudou na hora do desenho: deixava faixa preta no alto */ px = ax + (px - ax) * k; if (L.sy >= 0.5f) py = ay + (py - ay) * k; lw *= k; lh *= k; }
            return !(px + lw < 0 || px > WZ || py + lh < 0 || py > HZ); };
        float bgc[3]; bgTint(bgc);
        // [movimento] a camera nao tem limite de cima (igual ao original): acima da sala, a camada que encosta no teto continua espelhada [EST], para nao aparecer vazio
        auto layTop = [&](const auto& L) { if (!L.roof || camY + HZ <= S.worldH || L.h <= 1 || L.y + L.h + (S.worldH - H) * L.sy < S.worldH - 2) return;
            float px, py, lw, lh; layXY(L, px, py, lw, lh); float e = fminf(HZ - (py + lh), lh), y0 = py + lh; if (e <= 0 || px + lw < 0 || px > WZ) return; float k = e / lh;
            float m[16] = {2 * lw / W, 0, 0, 0, 0, 2 * e / H, 0, 0, 0, 0, 1, 0, 2 * px / W - 1, 2 * y0 / H - 1, 0.99f, 1}; glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, 0, k, 1, -k); glUniform4f(fTint, bgc[0], bgc[1], bgc[2], 1); bindTex(L.t.id); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); };
        if ((atkTest && atkTestShot < 0) || ct::mode) { SDL_PumpEvents(); continue; }

        // ---------------- desenho
        glViewport(0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const int W0 = W, H0 = H; W = (int)lroundf(WZ); H = (int)lroundf(HZ);   // zoom: o mundo e projetado numa janela de W/Z x H/Z
        glDisable(GL_DEPTH_TEST); beginFlat();
        for (auto& L : S.layers) { float px, py, lw, lh; if (!L.fg && layXY(L, px, py, lw, lh)) quad(L.t.id, px, py, lw, lh, bgc[0], bgc[1], bgc[2]); if (!L.fg) layTop(L); }
        {   // [montaria] bases originais de portal, trampolim e teleporte
            gob::drawBases(camX, camY, WZ); gob::drawThings(camX, camY, WZ); if (gob::ok()) { if (!noGate) gob::drawGate(gx, gy, camX, camY, WZ); if (fabsf(S.startX - gx) > 100) { float g = groundUnder(S, S.startX, S.startY + 30, false); if (g > -1e8f) gob::drawGate(S.startX, g, camX, camY, WZ); } } }
        if (debug) for (auto& p : S.plats) rect(p.x1 - camX, p.y1 - camY - 1, p.x2 - p.x1, 3, 1, p.solid ? 0.f : 0.6f, 0);
        if (cleared && !fxDefs.count("Portal_Zone01")) {   // portal pulsando
            float pulse = 0.5f + 0.5f * sinf(t * 5);
            rect(gx - 22 - camX, gy - camY, 44, 90, 0.3f, 0.8f + 0.2f * pulse, 1, 0.35f + 0.3f * pulse);
            rect(gx - 12 - camX, gy - camY + 10, 24, 70, 1, 1, 1, 0.4f * pulse);
        }
        for (auto& pr : projs) rect(pr.x - 8 - camX, pr.y - 5 - camY, 16, 10, 0.55f, 0.4f, 0.25f);

        {   beginFlat(); static Tex sh = loadTex(root + "/hudx/shadow.tex");
            auto shd = [&](const Ent& e, float w) { float gy2 = -1e9f; for (auto& p : S.plats) if (e.x >= p.x1 && e.x <= p.x2) { float yy = p.x2 > p.x1 ? p.y1 + (p.y2 - p.y1) * (e.x - p.x1) / (p.x2 - p.x1) : p.y1; if (yy <= e.y + 6 && yy > gy2) gy2 = yy; }
                if (gy2 > -1e8f) { float k = fmaxf(0.35f, 1 - (e.y - gy2) / 350); quadUV(sh.id, e.x - camX - w * k / 2, gy2 - camY - w * k * 0.13f, w * k, w * k * 0.26f, 0, 0, 1, 1, k); } };
            for (auto& m : S.mobs) if (!m.gone && !m.dead) { auto n = gMonNames.find(m.type->name); shd(m, 70 * (n != gMonNames.end() ? n->second.first : 1)); } shd(P, 60); }
        wth::drawZones(camX, camY); beginFlat();   // [clima]
        glEnable(GL_DEPTH_TEST); glUseProgram(pSkin); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3);
        auto drawEnt = [&](Ent& e) {
            Model& M = *e.model; const Anim& an = (e.ai && e.aiAnim && (e.state != S_DIE || e.aiDie)) ? *e.aiAnim : (e.state == S_ATK && e.atkAnim) ? *e.atkAnim : M.get(e.anim);
            const float* bones = identity; int nb = MAX_BONES; float rootOff = 0;
            if (an.nframes) {
                int fr = (e.ai && e.aiAnim && (e.state != S_DIE || e.aiDie)) ? e.ai->iFrame : int(e.animT * an.fps);
                bool loop = e.anim == A_IDLE || e.anim == A_WALK || (e.anim == A_RUN && &e == &P);
                fr = loop && !(&e == &P && e.anim == A_RUN && !running) ? fr % (&e == &P && &an == &M.anims[e.anim] ? loopLen(e.anim, an.nframes) : an.nframes) : (fr < an.nframes ? fr : an.nframes - 1);
                if (&e == &P && e.state == S_DIE && gLieFrame > 0) fr = std::min(fr, gLieFrame);   // morto: fica deitado
                nb = an.nbones; bones = &an.m[size_t(fr) * nb * 12];
                  // root motion do .frm (deslocamento visual da raiz)
            }
            glUniform4fv(sBones, nb * 3, bones);
            float s = M.scale, sx = 2 * s / W * e.dir, sy = 2 * s / H, sz = s / 4000.f;   // modelo olha para +X; menor Z = mais perto
            float tx = 2 * (e.x + rootOff * s * e.dir - camX) / W - 1, ty = 2 * (e.y - camY) / H - 1;
            float mvp[16] = { sx,0,0,0, 0,sy,0,0, 0,0,sz,0, tx - sx * M.cx, ty - sy * M.cy, -sz * M.cz, 1 };
            glUniformMatrix4fv(sMVP, 1, GL_FALSE, mvp);
            float fl = e.flash > 0 ? 1.76f : 1, alpha = &e != &P && !e.aiDie && e.state == S_DIE && e.stateT > 1.2f ? fmaxf(0, 1 - (e.stateT - 1.2f) / 0.8f) : 1;
            bool blink = e.invul > 0 && e.state != S_DIE && e.state != S_ATK && fmodf(e.invul, 0.12f) < 0.06f;
            float al = blink ? 0.35f : &e == &P ? alpha * buffs::alpha() : alpha;
            glUniform4f(sTint, fl, fl, fl, al); glUniform4f(sAdd, 0, 0, 0, 0);
            { static const float R0[6] = {0.506f, 0.431f, 0.427f, 0.549f, 0.541f, 0.549f}; const float* q = R0;   // rampa cartoon do tipo do monstro (shading.txt), modulate2x
              if (e.type) { if (!e.type->ramp) { static std::map<std::string, std::array<float, 6>> rp; static std::map<std::string, std::string> tp; if (rp.empty()) { rp["-"] = {}; char l[256], a[128], b[64]; float v[6];
                    if (FILE* f = fopen((root + "/stages/_mon/shading.txt").c_str(), "r")) { while (fgets(l, sizeof l, f)) { if (sscanf(l, "ramp %63s %f %f %f %f %f %f", b, v, v + 1, v + 2, v + 3, v + 4, v + 5) == 7) rp[b] = {v[0], v[1], v[2], v[3], v[4], v[5]}; else if (sscanf(l, "%127s %63s", a, b) == 2) tp[a] = b; } fclose(f); } }
                  auto i = rp.find(tp[e.type->name]); e.type->ramp = i != rp.end() && i->first != "-" ? i->second.data() : R0; } q = e.type->ramp; }
              if (!optToon) glUniform3f(sSh, q[3] * 1.82f, q[4] * 1.82f, q[5] * 1.82f); else glUniform3f(sSh, q[0] * 1.82f, q[1] * 1.82f, q[2] * 1.82f); glUniform3f(sLt, q[3] * 1.82f, q[4] * 1.82f, q[5] * 1.82f); }
            glUniform3f(sLight, 0.31f * e.dir, 0.72f, -0.62f); glUniform4f(sEdge, 2.f / W, 2.f / H, 0, 0);
            bindTex(M.tex.id ? M.tex.id : whiteTex);
            glBindBuffer(GL_ARRAY_BUFFER, M.mesh.vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, M.mesh.ibo);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 36, (void*)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 36, (void*)12);
            glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 36, (void*)20); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, 36, (void*)24);
            int cnt = M.mesh.nidx - (e.state == S_ATK ? 0 : M.mesh.hidIdx);   // Dio/Zero: arma so aparece no ataque (WeaponRenderBasically)
            glDrawElements(GL_TRIANGLES, cnt, GL_UNSIGNED_SHORT, 0);
            if (optEdge && al > 0.9f && !getenv("GCTEST_NOEDGE")) { glUniform4f(sAdd, 0.196f, 0.196f, 0.196f, 1); glUniform4f(sEdge, 2.f / W, 2.f / H, &e == &pet ? 0.f : 1.f, 0.006f); glDrawElements(GL_TRIANGLES, cnt, GL_UNSIGNED_SHORT, 0); }
        };
        {   static float at = 0; at += dt * 55; int tk = (int)at; at -= tk; if (P.state != S_ATK) gAfter.stop();
            if (gAfter.active()) { bindTex(0); gAfter.update(tk, [&] { glUseProgram(pSkin); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3); drawEnt(P); });
                glDisable(GL_DEPTH_TEST); bindTex(gAfter.tex); gAfter.draw(); glEnable(GL_DEPTH_TEST); glUseProgram(pSkin); glEnableVertexAttribArray(2); glEnableVertexAttribArray(3); } }
        if (mStand.mesh.nidx && !gob::ok()) { static Ent st; st.model = &mStand; st.dir = 1; st.anim = A_IDLE; st.animT = t; st.x = gx; st.y = gy; if (st.x > camX - 80 && st.x < camX + WZ + 80) { if (!noGate) drawEnt(st); } if (fabsf(S.startX - gx) > 100) { st.x = S.startX; st.y = groundUnder(S, S.startX, S.startY + 30, false); if (st.y > -1e8f && st.x > camX - 80 && st.x < camX + WZ + 80) drawEnt(st); } }
        for (auto& d : drops) if (d.x > camX - 60 && d.x < camX + WZ + 60) { d.y += drp::hover(d.dp.kind); drawEnt(d); d.y -= drp::hover(d.dp.kind); }   // [drops]
        for (auto& m : S.mobs) if (!m.gone && !(m.hid && !m.dead) && m.x > camX - 150 && m.x < camX + WZ + 150) drawEnt(m);
        mnt::draw(P, &pm, camX, WZ, drawEnt);   // [montaria]
        if (!dob::hideOwner && !mnt::riding()) drawEnt(P); if (petModel.mesh.nidx && !pet.gone) drawEnt(pet);
        for (auto& o : dob::obs) if (!o.d->mesh.empty() && !o.born) if (Model* mm = dob::meshOf(o.d)) { int fr = 0; const Anim* an = dob::poseOf(o, fr); if (!an) continue; static Ent me; me = Ent(); bool own = o.d->mesh[0] == '@'; Model* use = own ? &pm : mm; float sv = use->scale, sy = use->cy; use->scale = o.d->mscale; if (!own) use->cy = 0;
            me.model = use; me.dir = o.dir; me.x = o.x + o.dir * o.d->mx; me.y = o.y + o.d->my; me.state = S_ATK; me.atkAnim = an; me.animT = fr / an->fps + 0.001f; drawEnt(me); use->scale = sv; use->cy = sy; }
        if (neck::tier && P.state != S_DIE) {   // aura do colar: corpo, maos e arma na pose atual
            float pt[8][2]; bool ok[8] = {}; const Anim& an = P.atkAnim ? *P.atkAnim : pm.get(P.anim); int f = std::max(0, std::min(int(P.animT * an.fps), an.nframes - 1)); if (P.state != S_ATK && an.nframes) f = int(P.animT * an.fps) % an.nframes; pt[0][0] = P.x; pt[0][1] = P.y + 48; ok[0] = true;
            for (int side = 0; side < 2; side++) { int bn = side ? MV.wboneL : MV.wbone; const float *B0 = side && MV.hasL ? MV.lb : MV.wb, *B1 = side && MV.hasL ? MV.le : MV.we; if (bn < 0 || bn >= an.nbones) continue; vis::Blade bl = vis::blade(uiVar["char"], uiVar["job"], side == 1, B0, B1, bn); float t3[2], h3[2]; const float* m = &an.m[(size_t(f) * an.nbones + bn) * 12]; vis::bonePoint(m, bl.tip, t3); vis::bonePoint(m, bl.hand, h3);
                float hx = P.x + h3[0] * pm.scale * P.dir, hy = P.y + h3[1] * pm.scale, tx = P.x + t3[0] * pm.scale * P.dir, ty = P.y + t3[1] * pm.scale; int o = side * 4; pt[1 + o][0] = hx; pt[1 + o][1] = hy; pt[2 + o][0] = (hx + tx) / 2; pt[2 + o][1] = (hy + ty) / 2; pt[3 + o][0] = tx; pt[3 + o][1] = ty; for (int q = 1; q < 4; q++) ok[q + o] = true; }
            neck::aura(pt, ok, (float)P.dir, dt); }
        glDisable(GL_DEPTH_TEST);
        beginFlat(); for (auto& L : S.layers) if (L.fg) { float px, py, lw, lh; if (layXY(L, px, py, lw, lh)) quad(L.t.id, px, py, lw, lh, bgc[0], bgc[1], bgc[2]); }
        for (int side = 0; side < 2; side++) {   // rastro da arma (visual.h), mao direita e esquerda: uma amostra por tick de 1/55 s
            static vis::Trail trs[2]; static float acc[2] = {0, 0}, ox[2], oy[2]; static int last[2] = {-1, -1}; vis::Trail& tr = trs[side]; int& lastF = last[side]; acc[side] += dt * 55; int tk = (int)acc[side]; acc[side] -= tk;
            const Anim& an = P.atkAnim ? *P.atkAnim : pm.get(P.anim); auto& win = side ? MV.trailL : MV.trail; auto w = win.find(P.combo); int f = std::min(int(P.animT * an.fps), an.nframes - 1), bn = side ? MV.wboneL : MV.wbone; const float *B0 = side && MV.hasL ? MV.lb : MV.wb, *B1 = side && MV.hasL ? MV.le : MV.we;
            if (P.state == S_ATK && w != win.end() && bn >= 0 && bn < an.nbones && (B0[0] != B1[0] || B0[1] != B1[1] || B0[2] != B1[2])) {
                if (f < lastF || lastF < 0) { lastF = std::max(-1, f - 1); ox[side] = P.x; oy[side] = P.y; }
                vis::Blade bl = vis::blade(uiVar["char"], uiVar["job"], side == 1, B0, B1, bn);
                for (int q = std::max(lastF + 1, f - 6); q <= f; q++) { float k = (q - lastF) / float(f - lastF), t[2], h[2], x = ox[side] + (P.x - ox[side]) * k, y = oy[side] + (P.y - oy[side]) * k;
                    const float* m = &an.m[(size_t(q) * an.nbones + bn) * 12]; vis::bonePoint(m, bl.tip, t); vis::bonePoint(m, bl.hand, h);
                    t[0] = x + t[0] * pm.scale * P.dir; t[1] = y + t[1] * pm.scale; h[0] = x + h[0] * pm.scale * P.dir; h[1] = y + h[1] * pm.scale;
                    tr.push(t, h, q >= w->second.first && q <= w->second.second); }
                if (f == an.nframes - 1 && f == lastF) tr.idle(tk);
                if (f != lastF) { ox[side] = P.x; oy[side] = P.y; } lastF = f; }
            else { lastF = -1; tr.idle(tk); }
            if (getenv("GCTEST_TRAILDBG") && tr.n) fprintf(stderr, "rastro lado=%d t=%.2f golpe=%d f=%d n=%d liga=%d ponta=%.0f,%.0f mao=%.0f,%.0f osso=%d/%d tex=%s\n", side, t, P.combo, lastF, tr.n, tr.any(), tr.p[tr.n - 1][0] - P.x, tr.p[tr.n - 1][1] - P.y, tr.p[tr.n - 1][2] - P.x, tr.p[tr.n - 1][3] - P.y, bn, an.nbones, MV.slashTex.c_str());
            if (tr.n && !MV.slashTex.empty()) { Tex st = loadTex(root + "/moves/" + MV.slashTex); bindTex(st.id); tr.draw(st.id, MV.slashRow, camX, camY, W, H); beginFlat(); } }
        beginFlat(); wth::draw(camX, camY, S.worldW);   // [clima]
        dob::drawSprites(camX, camY); drawFx(camX, camY);
        if (!gob::teles.empty()) { beginFlat(); gob::drawArrow(P.x, P.y, t, camX, camY, WZ); }   // [montaria]
        if (!mnt::units.empty()) { beginFlat(); mnt::bars(camX, camY); }   // [montaria]
        W = W0; H = H0;
        beginFlat(); wth::drawSky(dt, camX);   // [clima]

        // ---------------- HUD
        beginFlat();
        if (gEmoteT > 0) { nui::emoteStage(gEmote, (P.x + 41.6f * P.dir - camX) * Z, H - (P.y + 112 - camY) * Z, P.dir < 0, Z, nui::emoteDur(gEmote) - gEmoteT); gEmoteT -= dt; beginFlat(); }   // [menus] sequencia, balao e lugar do original
        if (gMonNames.empty()) { gMonNames["-"] = {1, ""}; if (FILE* f = fopen((root + "/stages/_mon/names.txt").c_str(), "r")) { char l[256], k[128], n[128]; float sr; while (fgets(l, sizeof l, f)) { *n = 0; if (sscanf(l, "%127s %f %127[^\n]", k, &sr, n) >= 2) gMonNames[k] = {sr, n}; } fclose(f); } }
        auto label = [&](const std::string& q, float x, float y, float r, float g, float b) { float w = textWidth(q, 11); for (int i = 0; i < 4; i++) drawText(q, x - w / 2 + (i & 1 ? 1 : -1), y + (i & 2 ? 1 : -1), 11, 0, 0, 0, 0.8f); drawText(q, x - w / 2, y, 11, r, g, b); };
        for (auto& m : S.mobs) if (!m.dead && !m.gone && m.x > camX - 100 && m.x < camX + WZ + 100) {
            float bx = (m.x - camX) * Z, by = (m.y - camY) * Z - 14; auto nm = gMonNames.find(m.type->name);
            bool named = nm != gMonNames.end() && !nm->second.second.empty(); if (nm != gMonNames.end() && !named && nm->second.first == 0) continue;   // gatilho invisivel: sem nome e sem sombra nos dados
            if (named) label("Nv " + std::to_string(m.lv) + ". " + nm->second.second, bx, by, 1, 0.25f, 0.2f); else label("Nv " + std::to_string(m.lv), bx, by, 1, 0.25f, 0.2f);
            beginFlat(); rect(bx - 31, by - 7, 62, 5, 0, 0, 0, 0.85f); rect(bx - 30, by - 6, 60 * fmaxf(m.hp, 0) / m.maxHp, 3, 1, 0.85f, 0.1f);
        }
        if (P.state != S_DIE) { label("Nv " + std::to_string(plLevel) + ". " + (cdef.name.empty() ? std::string("Jogador") : cdef.name), (P.x - camX) * Z, (P.y - camY) * Z - 14, 0.45f, 1, 0.35f);
            beginFlat(); static Tex mk = loadTex(root + "/hudx/mark.tex"); quadUV(mk.id, (P.x - camX) * Z - 9, (P.y + 115 - camY) * Z + 2.5f * sinf(t * 6), 18, 16, 0, 0, 1, 1); }
        beginFlat();
        {   // [ritmo] nota e combo: ver rank.h
            static float dmgSeen = 0; float in = gDmgIn - dmgSeen; dmgSeen = gDmgIn; if (in > 0) { gRank.hurt(in); gCombo.breakIt(); }
            if (gCombo.step(dt, victory || gSpecT > 0)) gComboEnd = true; comboN = gCombo.on ? gCombo.n : 0; comboMax = gCombo.maxN;
            if (aliveCount > 0 && !victory && !gMove.busy() && trgWinT < 0) gRank.tick(dt, gCombo.on);
            if (static const bool dbg = getenv("GCTEST_RANK") != nullptr; dbg) { static float nx = 0; if (t < nx - 2) nx = 0; if (t >= nx) { nx = t + 1; fprintf(stderr, "nota t=%.0f %s %.1f%% combo=%d dano=%.0f\n", t, rank::NAME[gRank.grade()], gRank.pct(), comboN, gCombo.dmg); } } }
        if (hud.ok) {
            for (int i = 0; i < (int)hud.base.size(); i++) {
                if (i == hud.hpIdx) drawElem(hud.base[i], fmaxf(P.hp, 0) / playerHpMax);
                else if (i == hud.mpIdx) drawElem(hud.base[i], mp / mpMax);
                else if (i == hud.mpFullIdx) { if (mp >= mpMax) drawElem(hud.base[i]); }
                else if (i == hud.portraitIdx) { auto pt = hud.portraits.find(uiVar["char"]); drawElem(pt != hud.portraits.end() ? pt->second : hud.base[i]); }
                else if (i == hud.expIdx) drawElem(hud.base[i], fminf(1.f, plExp / expNeed(plLevel)));
                else if (i == hud.lvUpIdx) { if (lvUpT > 0) drawElem(hud.base[i], 1, 0, fminf(1.f, lvUpT)); }
                else if (hud.base[i].id.size() > 9 && hud.base[i].id.compare(hud.base[i].id.size() - 9, 9, "exp_panel") == 0) { auto& e = hud.base[i]; rect(0, 0, W, e.sh * H / 768.f, 0, 0, 0, 0.75f); }   // branco 10x10 tingido no original
                else drawElem(hud.base[i]);
            }
            {   // buffs das skills: uma etiqueta por buff (Baixo + especial N liga); ativos com barra de tempo
                float bx = 100, by = H - 118, bh = 15; static const int bk[4] = {B_S1, B_S2, B_S3, B_S4};
                auto ic = [&](int id, float fr, bool on, int key) { const SkillDef* k = nullptr; for (auto& q : skillDb) if (q.id == id) { k = &q; break; } if (!k) return; std::string n = k->name; for (size_t a; (a = n.find('#')) != std::string::npos;) n.erase(a, n.compare(a, 2, "#c") || n.compare(a, 3, "#cX") == 0 ? 3 : 8);
                    if (size_t a = n.find(']'); a != std::string::npos) n = n.substr(a + 1); for (auto& c : n) if (c == '_') c = ' '; while (textWidth(n, 9.5f) > 62) popCh(n); if (key >= 0 && key < 4) n = std::string("Baixo+") + padLabel(bk[key]) + " " + n;
                    float w = textWidth(n, 9.5f) + 8; beginFlat(); rect(bx, by, w, bh, 0.05f, 0.08f, 0.18f, 0.85f); rect(bx, by, w * fr, on ? 2 : bh, on ? 0.4f : 0.2f, on ? 1.f : 0.32f, on ? 0.4f : 0.62f, on ? 1.f : 0.8f); drawText(n, bx + 4, by + 4, 9.5f, on ? 0.6f : 1, 1, on ? 0.6f : 1); beginFlat(); bx += w + 3; if (bx > 400) { bx = 100; by -= bh + 2; } };
                auto v = skillfx::activables(); std::set<int> dn; for (size_t q = 0; q < v.size() && q < 4; q++) { int id = v[q]; auto* f = skillfx::find(id); if (skillfx::isActive(id)) { for (auto& a : skillfx::act) if (a.f->id == id && dn.insert(id).second) ic(id, a.dur >= 9000 ? 1 : fmaxf(0, a.t / a.dur), true, (int)q); } else ic(id, f && f->cd > 0 ? 1 - fminf(1, skillfx::cdLeft(id) / f->cd) : 1, false, (int)q); }
                for (auto& a : skillfx::act) if (dn.insert(a.f->id).second) ic(a.f->id, a.dur >= 9000 ? 1 : fmaxf(0, a.t / a.dur), true, -1);
                if (activePet) { drawText("Pet Nv" + std::to_string(skillfx::petLevel(activePet)), 8, H - 114, 9.5f, 1, 1, 1); if (petAI.canFire()) drawText(actLabel(B_PET), 98, H - 114, 9.5f, 1, 0.9f, 0.4f); beginFlat(); rect(52, H - 113, 42, 6, 0, 0, 0, 0.7f); rect(53, H - 112, 40 * skillfx::petGauge, 4, 0.35f, 0.75f, 1); } beginFlat(); }
            if (itn::club()) { static Tex cg = loadTex(root + "/ui2/clube_gc.tex"); if (cg.id) quadUV(cg.id, 8, H - 142, 24, 24, 0, 0, 1, 1); }   // [itens] emblema do Clube GC
            for (int i = 0; i < 4; i++) {   // slots de skill originais: icone, recarga e o botao do R36S
                float kx = W / 1024.f, ky = H / 768.f, x = (158 + i * 45.5f) * kx, y = H - (111 + 45) * ky, sz = 45 * kx, sh = 45 * ky; bool has = pm.has(ATK[K_SP1 + i].anim), ok = has && mp >= spc(i) && spCd[i] <= 0;
                if (has && spIcon[i].id) quadUV(spIcon[i].id, x + 3, y + 3, sz - 6, sh - 6, spIconUV[i][0], spIconUV[i][1], spIconUV[i][2], spIconUV[i][3]);
                if (!ok) rect(x + 2, y + 2, sz - 4, sh - 4, 0, 0, 0, has ? 0.45f : 0.6f);
                if (spCd[i] > 0) { rect(x + 2, y + 2, sz - 4, (sh - 4) * fminf(1, spCd[i] / spCool[i]), 0, 0, 0, 0.55f); std::string cs = std::to_string((int)ceilf(spCd[i])); drawText(cs, x + (sz - textWidth(cs, 13)) / 2, y + 8, 13, 1, 1, 1); }
                static const int bi[4] = {B_S1, B_S2, B_S3, B_S4}; drawText(actLabel(bi[i]), x + 2, y + sh - 10, 10, 1, 0.9f, 0.4f); }
            {   auto qs = quickSlots(); float kx = W / 1024.f, ky = H / 768.f; if (gPotSel >= (int)qs.size()) gPotSel = 0;   // atalhos de pocao
                for (int i = 0; i < (int)qs.size(); i++) { const ItemDef& d = itemDb[qs[i]]; float x = 984 * kx, sw = 27 * kx, sh = 27 * ky, y = H - (125 + 31 * i + 27) * ky;
                    if (i == gPotSel) rect(x - 2, y - 2, sw + 4, sh + 4, 1, 0.85f, 0.2f, 0.9f), rect(x, y, sw, sh, 0.1f, 0.1f, 0.15f);
                    if (d.icon.id) quadUV(d.icon.id, x, y, sw, sh, d.u / d.icon.w, d.v / d.icon.h, d.w / d.icon.w, d.h / d.icon.h);
                    if (gPotCd > 0) rect(x, y, sw, sh * gPotCd / gPotCool, 0, 0, 0, 0.6f);
                    std::string n = std::to_string(itemCount(qs[i])); drawText(n, x + sw - textWidth(n, 9), y, 9); if (i == gPotSel) drawText(actLabel(B_ITEM), x - 4 - textWidth(actLabel(B_ITEM), 10), y + 4, 10, 1, 0.9f, 0.4f); beginFlat(); } }
            if (whOpen && !wheel.empty()) { beginFlat(); rect(0, 0, W, H, 0, 0.01f, 0.05f, 0.45f); int n = (int)wheel.size(); float cx = W / 2.f, cy = H / 2.f + 6, R = 128; std::string nm, inf;
                for (int i = 0; i < n; i++) { auto& w = wheel[i]; float a = 6.2831853f * i / n; bool on = i == whSel; float z = on ? 52 : 42, x = cx + sinf(a) * R - z / 2, y = cy + cosf(a) * R - z / 2; bool ok = true; float cd = 0; std::string lb, nn, ii; Tex ic; float u0 = 0, v0 = 0, u1 = 1, v1 = 1;
                    auto sk = [&](int id) { for (auto& q : skillDb) if (q.id == id) { nn = q.name; if (q.icon.id) { ic = q.icon; u0 = q.u / q.icon.w; v0 = q.v / q.icon.h; u1 = q.w / q.icon.w; v1 = q.h / q.icon.h; } break; } for (size_t p; (p = nn.find('#')) != std::string::npos;) nn.erase(p, nn.compare(p, 2, "#c") || nn.compare(p, 3, "#cX") == 0 ? 3 : 8); };
                    if (w.kind == 0) { static const int bi[4] = {B_S1, B_S2, B_S3, B_S4}; sk(spSkill[w.id]); if (nn.empty()) nn = "Especial " + std::to_string(w.id + 1); if (spIcon[w.id].id) { ic = spIcon[w.id]; u0 = spIconUV[w.id][0]; v0 = spIconUV[w.id][1]; u1 = spIconUV[w.id][2]; v1 = spIconUV[w.id][3]; } lb = padLabel(bi[w.id]); ok = mp >= spc(w.id) && spCd[w.id] <= 0; char b[48]; if (spCd[w.id] > 0) snprintf(b, sizeof b, "Recarga: %.0f s", ceilf(spCd[w.id])); else snprintf(b, sizeof b, "Gasta %.2g barra(s) de MP", spc(w.id)); ii = b; cd = spCd[w.id] / fmaxf(0.1f, spCool[w.id]); }
                    else if (w.kind == 1) { sk(w.id); auto* f = skillfx::find(w.id); float l = skillfx::cdLeft(w.id); ok = l <= 0; if (f && f->cd > 0) cd = l / f->cd; ii = skillfx::isActive(w.id) ? "Buff ligado" : l > 0 ? "Recarga: " + std::to_string((int)ceilf(l)) + " s" : "Buff"; lb = "Buff"; }
                    else if (w.kind == 2) { auto& d = itemDb[w.id]; nn = pretty(d.name); ic = d.icon; if (ic.id) { u0 = d.u / ic.w; v0 = d.v / ic.h; u1 = d.w / ic.w; v1 = d.h / ic.h; } lb = "x" + std::to_string(itemCount(w.id)); ok = gPotCd <= 0; cd = gPotCd / fmaxf(0.1f, gPotCool); ii = gPotCd > 0 ? "Recarga: " + std::to_string((int)ceilf(gPotCd)) + " s" : "Usar item"; }
                    else if (w.kind == 4) { nn = "Cancelar"; ii = "Fecha sem usar nada"; lb = "Cancelar"; }
                    else { nn = gForm.empty() ? "Transformação" : "Desfazer transformação"; ok = !gForm.empty() || formCd <= 0; ii = ok ? "Muda de forma" : "Recarga: " + std::to_string((int)ceilf(formCd)) + " s"; lb = "Forma"; }
                    rect(x - 3, y - 3, z + 6, z + 6, on ? 1.f : 0.45f, on ? 0.82f : 0.55f, on ? 0.25f : 0.75f, 1); rect(x, y, z, z, 0.07f, 0.1f, 0.2f, 1); if (ic.id) quadUV(ic.id, x + 2, y + 2, z - 4, z - 4, u0, v0, u1, v1); if (w.kind == 4) { rect(x, y, z, z, 0.5f, 0.08f, 0.1f, 1); drawText("X", x + (z - textWidth("X", 24)) / 2, y + z / 2 - 10, 24, 1, 1, 1); beginFlat(); } if (!ok) rect(x, y, z, z, 0, 0, 0, 0.45f); if (cd > 0) rect(x, y, z, z * fminf(1, cd), 0, 0, 0, 0.5f);
                    float lw = textWidth(lb, 10); rect(x + (z - lw) / 2 - 3, y - 4, lw + 6, 12, 0.02f, 0.03f, 0.08f, 0.9f); drawText(lb, x + (z - lw) / 2, y - 2, 10, 1, 0.9f, 0.45f); beginFlat(); if (on) { nm = nn; inf = ii; } }
                if (nm.empty()) nm = "Escolha com o analógico"; float px = 15; while (px > 9 && textWidth(nm, px) > 170) px -= 0.5f; drawText(nm, cx - textWidth(nm, px) / 2, cy + 8, px, 1, 1, 1); if (!inf.empty()) drawText(inf, cx - textWidth(inf, 11) / 2, cy - 10, 11, 0.7f, 0.88f, 1); std::string h = std::string("Solte: usar   Para cima ou ") + btnName(binds[B_JMP]) + ": cancelar"; drawText(h, cx - textWidth(h, 10) / 2, cy - 28, 10, 0.75f, 0.78f, 0.88f); beginFlat(); }
            {   // textos sobre as barras, relogio e combo (combo_ui_s6)
                float kx = W / 1024.f, ky = H / 768.f; auto numR = [&](const char* fn, int v, float xr, float y, int pad) { auto f = hud.num.find(fn); if (f == hud.num.end() || !f->second.ok) return xr; const NumFont& q = f->second; char b[16]; snprintf(b, sizeof b, "%0*d", pad, v);
                    for (int i = (int)strlen(b) - 1; i >= 0; i--) { xr -= q.dw; quadUV(q.t.id, xr * kx, H - (y + q.dh) * ky, q.dw * kx, q.dh * ky, (q.u + (b[i] - '0') * q.step) / q.t.w, q.v / q.t.h, q.cw / q.t.w, q.ch / q.t.h); } return xr; };
                if (hud.hpIdx >= 0) { auto& e = hud.base[hud.hpIdx]; char b[40]; snprintf(b, sizeof b, "%d/%d", (int)fmaxf(P.hp, 0), (int)playerHpMax); drawText(b, (e.x + e.sw / 2) * kx - textWidth(b, 10) / 2, H - (e.y + e.sh / 2) * ky - 4, 10); }
                { char b[48]; snprintf(b, sizeof b, "Nv %d  %.2f%%", plLevel, fminf(1.f, plExp / expNeed(plLevel)) * 100); drawText(b, 5, 2, 9); beginFlat(); }
                int sec = std::max(0, int(SDL_GetTicks() / 1000.f - dungeonT0)); float x = numR("dungeon_clock_num", sec % 60, 960, 48, 2); auto ck = hud.num.find("dungeon_clock_dash");
                if (ck != hud.num.end() && ck->second.ok) { const NumFont& q = ck->second; x -= 14; quadUV(q.t.id, x * kx, H - (46 + q.dh) * ky, q.dw * kx, q.dh * ky, q.u / q.t.w, q.v / q.t.h, q.cw / q.t.w, q.ch / q.t.h); } numR("dungeon_clock_num", std::min(99, sec / 60), x, 48, 2);
                float cxl = 872;   // [ritmo]
                if (comboN > 1) { for (const char* k : {"combo_back", "combo"}) { auto e = hud.x.find(k); if (e != hud.x.end()) drawElem(e->second); }
                    cxl = numR(comboN <= 5 ? "combo_0_to_5" : comboN <= 10 ? "combo_6_to_10" : comboN <= 25 ? "combo_11_to_25" : comboN <= 50 ? "combo_26_to_50" : "combo_51_to_100", comboN, 872, 412, 1); }
                if (comboN > 1) { auto e = hud.x.find("total_score_img"); if (e != hud.x.end()) { drawElem(e->second); numR("dungeon_kill_totalscore_num", (int)gCombo.dmg, 870, 459, 1); } }   // [ritmo] dano do combo atual
                {   // [ritmo] particulas do combo: a cada golpe e quando acaba
                    auto mid = [&](const char* k, float& x, float& y) { auto e = hud.x.find(k); if (e == hud.x.end()) return false; x = (e->second.x + e->second.sw / 2) * kx; y = H - (e->second.y + e->second.sh / 2) * ky; return true; }; float x, y;
                    if (gComboNew && comboN > 1) hudFx([&] { if (mid("combo", x, y)) spawnFx("UI_Rank_Combo_02", x + 12, y, 1); char b[16]; snprintf(b, sizeof b, "%d", comboN); int n = (int)strlen(b); float st = (872 - cxl) / n;
                        for (int i = 0; i < n; i++) spawnFx(std::string("UI_Rank_Count_0") + b[i], (cxl + st * (i + 0.5f)) * kx, H - 437 * ky, 1); snprintf(b, sizeof b, "%d", (int)gCombo.dmg); n = (int)strlen(b);
                        for (int i = 0; i < n; i++) spawnFx(std::string("UI_Rank_Count_S_0") + b[i], 870 * kx - (n - i - 0.5f) * 12.8f, H - 470 * ky, 1); });
                    if (gComboEnd) hudFx([&] { if (mid("combo", x, y)) spawnFx("UI_Rank_Combo_Hide", x, y, 1); if (mid("total_score_img", x, y)) spawnFx("UI_Rank_Score_Hide", x, y, 1); if (gCombo.kills > 0 && mid("kill_img", x, y)) spawnFx("UI_Rank_Kill_Hide", x, y, 1); });
                    gComboNew = gComboEnd = false; }
                { static Tex rk = loadTex(root + "/hudx/rank.tex"); auto e = hud.x.find("combo"); if (rk.id && e != hud.x.end()) {   // rank ao vivo: comeca em C; [EST] sobe com abates, cai com dano recebido
                    int r = gRank.grade();   /* [ritmo] */ if (modes::run.inf()) r = modes::run.rank(); int col = r > 4, row = r > 4 ? r - 5 : r; float cw = 124 / 512.f, rh = 88 / 512.f;
                    static Tex rb = loadTex(root + "/hudx/rankback.tex"); float U = (col * 125 + 3) / 512.f, V = (row * 88 + 3) / 512.f, UW = cw - 5 / 512.f, VH = rh - 5 / 512.f, pr = gRank.progress();   // [ritmo] fundo apagado + cor subindo de baixo para cima
                    if (rb.id) quadUV(rb.id, 817 * kx, H - (310 + 85) * ky, 120 * kx, 85 * ky, U, V, UW, VH); if (pr > 0) quadUV(rk.id, 817 * kx, H - (310 + 85) * ky, 120 * kx, 85 * ky * pr, U, V + VH * (1 - pr), UW, VH * pr);
                    if (int up = gRank.rose(); up >= 0) { sfx("rank_up"); fprintf(stderr, "nota subiu para %s em %.1f\n", rank::NAME[up], t); hudFx([&] { float cx = 877 * kx, cy = H - 352 * ky; for (auto* q = rank::upFx(up); *q; q++) spawnFx(std::string("UI_Rank_") + *q, cx, cy, 1); if (int xb = rank::expBonus(up)) spawnFx("UI_Rank_EXP_" + std::to_string(xb), cx, cy + 100 * ky, 1); }); }
                    const Tex& ct = e->second.t; quadUV(ct.id, 900 * kx, H - (381 + 20) * ky, 70 * kx, 20 * ky, 9.f / ct.w, 485.f / ct.h, 72.f / ct.w, 20.f / ct.h); } }
                if (stageT < 3.5f || cleared) {   // mapa da dungeon: Inicio, ?, CHEFE (dungeon.tex)
                    static Tex dg = loadTex(root + "/hudx/dungeon.tex"), ms = loadTex(root + "/hudx/mission04.tex"); int n = std::min((int)order.size(), 9), o = std::max(0, std::min(stageIdx - 4, (int)order.size() - n)); float cs = 46, x0 = fmaxf(404, 512 - n * cs / 2), y0 = 83;
                    if (dg.id && n > 1) { for (int q = 0; q < 5; q++) { float g = 12 - q * 3.f; rect((x0 - g) * kx, H - (y0 + cs + g) * ky, (n * cs + 2 * g) * kx, (cs + 2 * g) * ky, 1, 1, 1, 0.24f); } rect((x0 + cs / 2) * kx, H - (y0 + cs / 2 + 2) * ky, (n - 1) * cs * kx, 5 * ky, 0.33f, 0.4f, 0.55f);
                        for (int i = 0; i < n; i++) { int j = o + i; float x = (x0 + i * cs + 2) * kx, y = H - (y0 + cs - 2) * ky, w = 42 * kx, h = 42 * ky; float u = j == stageIdx ? 151 : j == 0 ? 1 : j == (int)order.size() - 1 ? 75 : -1;
                            if (u >= 0) { bool me = j == stageIdx; rect(x, y, w, h, me ? 0.88f : 0.5f, me ? 0.42f : 0.08f, me ? 0.12f : 0.14f); beginFlat(); } if (u >= 0) quadUV(dg.id, x, y, w, h, u / 512, 111 / 512.f, 74 / 512.f, 74 / 512.f); else quadUV(ms.id, x, y, w, h, 378 / 512.f, 310 / 512.f, 40 / 512.f, 40 / 512.f, j < stageIdx ? 0.4f : 1); } } }
                if (!noGate) {   // placa apontando a base do proximo estagio quando ela esta fora da tela
                    float sx = (gx - camX) * Z; auto a = fxDefs.find("P001"), b = fxDefs.find("P002"); if ((sx < 0 || sx > W) && a != fxDefs.end() && b != fxDefs.end()) { bool r = sx > W; float x = r ? W - 58 : 58, y = fmaxf(90, fminf(H - 170, (gy - camY) * Z + 56)), z = 56, bob = 3 * sinf(t * 7);
                        quadUV(a->second[0].tex.id, x - z / 2, y - z / 2, z, z, 0, 0, 1, 1); float zx = r ? 1.f : -1.f, cx = x + zx * (20 + bob); float m[16] = {0, -zx * 2 * z / H, 0, 0, zx * 2 * z / W, 0, 0, 0, 0, 0, 1, 0, 2 * (cx - zx * z / 2) / W - 1, 2 * (y + zx * z / 2) / H - 1, 0.99f, 1}; glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, 0, 0, 1, 1); glUniform4f(fTint, 1, 1, 1, 1); bindTex(b->second[0].tex.id); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); } }
                {   float y = H - 165; for (auto& c : chat) { c.t += dt; if (c.t > 12) continue; float a = fminf(1, 12 - c.t), x = 12; auto o = [&](const std::string& q, float r, float g, float b) { drawText(q, x + 1, y - 1, 10, 0, 0, 0, a * 0.8f); drawText(q, x, y, 10, r, g, b, a); x += textWidth(q, 10); };
                        o(c.who, 1, 1, 0.3f); o(" adquiriu o item ", 1, 0.8f, 0.2f); o(c.item, 1, 1, 1); o(c.tail, 1, 0.8f, 0.2f); y -= 14; } beginFlat(); }
                if (kills > dungeonKills0) { auto e = hud.x.find("kill_img"); if (e != hud.x.end()) { drawElem(e->second); numR("dungeon_kill_totalscore_num", kills - dungeonKills0, 936, 484, 1); } } }
            static float bossBarT = 0; if (!S.boss) bossBarT = 0;
            const Ent* barBoss = nullptr; if (S.boss) { for (auto& m : S.mobs) { if (!m.boss) continue; if (!barBoss) { barBoss = &m; continue; } bool a = !m.dead && !m.gone, b = !barBoss->dead && !barBoss->gone; if (a && (!b || m.hpHitT > barBoss->hpHitT)) barBoss = &m; } if (modes::run.on && barBoss && (barBoss->dead || barBoss->gone)) barBoss = nullptr; }   // dono da barra: chefe vivo que apanhou por ultimo (nunca um capanga)
            if (barBoss && !hud.bossBar.empty()) for (auto& m : S.mobs) { if (&m != barBoss) continue;   // [cobertura] KGCBossHPBar + KGCHPGauge: sobe 40 px da borda em 1 s; acima de 25.000 de vida vira varias linhas de 5 cores e "x N"
                static Tex ug = loadTex(root + "/ui/ui_game.tex"); if (stageT < 0.1f) bossBarT = 0; bossBarT = fminf(1, bossBarT + dt);
                float kx = W / 1024.f, ky = H / 768.f, up = 40 * bossBarT; const UiElem& b0 = hud.bossBar.front(); const float bw = 482, bx = b0.x + 117, by = b0.y + 3 - up;
                for (auto e : hud.bossBar) { e.y -= up; drawElem(e); }
                float hp = fmaxf(m.hp, 0), sh = fmaxf(m.hpShow, hp); int n = int(m.maxHp / 25000); float line = m.maxHp > 25000 && n > 0 ? m.maxHp / n : m.maxHp; int ix = m.maxHp > 25000 ? int(hp / line) : 0;
                auto bar = [&](int c, float a, float b) { if (b <= a) return; if (ug.id) quadUV(ug.id, (bx + bw * a) * kx, H - (by + 24) * ky, bw * (b - a) * kx, 24 * ky, (363 + 3 * c + 0.5f) / ug.w, 302.f / ug.h, 0.01f / ug.w, 23.f / ug.h); else { rect((bx + bw * a) * kx, H - (by + 24) * ky, bw * (b - a) * kx, 24 * ky, 0.8f, 0.05f, 0.1f); beginFlat(); } };
                float cur = fminf(1, (hp - ix * line) / line); if (ix > 0) bar((ix - 1) % 5, 0, 1); bar(ix % 5, 0, cur);
                float tr = fminf(1, (sh - ix * line) / line); if (tr > cur) { rect((bx + bw * cur) * kx, H - (by + 24) * ky, bw * (tr - cur) * kx, 24 * ky, 1, 1, 1, 0.75f); beginFlat(); }
                if (m.maxHp > 25000) { std::string q = "x" + std::to_string(ix); float tx = (b0.x + 560) * kx, ty = H - (by + 20) * ky; for (int k = 0; k < 4; k++) drawText(q, tx + (k & 1 ? 1 : -1), ty + (k & 2 ? 1 : -1), 11, 0, 0, 0, 1); drawText(q, tx, ty, 11, 1, 1, 1); beginFlat(); }
                break;
            }
            if (gAlarm.step(dt)) for (auto& e : hud.bossAlarm) drawElem(e, 1, 0, gAlarm.alpha());   // [ritmo] faixas fixas piscando; so a IA do portao infinito chama
        } else {
        rect(12, H - 28, 204, 16, 0, 0, 0, 0.7f);
        rect(14, H - 26, 200 * fmaxf(P.hpShow, 0) / playerHpMax, 12, 1, 0.85f, 0.3f);
        rect(14, H - 26, 200 * fmaxf(P.hp, 0) / playerHpMax, 12, 0.85f, 0.1f, 0.15f);
        text("HP", 222, H - 15, 2, 1, 1, 1);
        }
        if (S.boss && !hud.ok) for (auto& m : S.mobs) { if (!m.boss || m.dead) continue;
            rect(W / 2 - 152, 22, 304, 16, 0, 0, 0, 0.75f);
            rect(W / 2 - 150, 24, 300 * fmaxf(m.hpShow, 0) / m.maxHp, 12, 1, 0.8f, 0.2f); rect(W / 2 - 150, 24, 300 * fmaxf(m.hp, 0) / m.maxHp, 12, 0.75f, 0.05f, 0.4f);
            text("BOSS", W / 2 - 16, 54, 2, 1, 0.4f, 0.4f); break;
        }
        if (modes::run.inf()) { auto& R = modes::run; if (mgame::alarm.step(dt)) for (auto& e : hud.bossAlarm) drawElem(e, 1, 0, mgame::alarm.alpha());   // [modos] alerta de chefe, avisos, descanso e portao
            if (mgame::noteT > 0) { float a = fminf(1, mgame::noteT), y = H - 92; std::string q = mgame::note + "|"; for (size_t p = 0, e; (e = q.find('|', p)) != std::string::npos; p = e + 1, y -= 17) { std::string s = q.substr(p, e - p); float px = 14; while (px > 9 && textWidth(s, px) > W - 30) px -= 0.5f; float w = textWidth(s, px); drawText(s, (W - w) / 2 + 1, y - 1, px, 0, 0, 0, a * 0.8f); drawText(s, (W - w) / 2, y, px, 1, 0.92f, 0.5f, a); } }
            if (R.resting()) { std::string s = std::to_string((int)ceilf(R.restT)); drawText(s, (W - textWidth(s, 30)) / 2, H - 66, 30, 1, 1, 1); }
            { std::string s = "Chefes " + std::to_string(R.cur.bosses) + "   " + std::to_string((int)R.sc.v); drawText(s, W - 12 - textWidth(s, 12), H - 62, 12, 1, 0.9f, 0.5f); }
            beginFlat(); if (R.gate && R.gateN) { float x = (mgame::gateX - camX) * Z, y = (mgame::gateY + 240 - camY) * Z; rect(x - 41, y - 1, 82, 8, 0, 0, 0, 0.85f); rect(x - 40, y, 80 * R.gateHp(), 6, 0.8f, 0.3f, 1); } }
        {   static Tex lt = loadTex(root + "/hudx/letter.tex"), cg = loadTex(root + "/hudx/coinico.tex");
            for (auto& q : ftx) { q.t += dt; if (q.icon && cg.id) quadUV(cg.id, (q.x - camX) * Z - 24, (q.y - camY) * Z + fminf(q.t, 0.5f) * 50 - 8, 16, 16, 0, 0, 1, 1, q.t > 0.9f ? fmaxf(0, 1 - (q.t - 0.9f) * 4) : 1); float a = q.t > 0.9f ? fmaxf(0, 1 - (q.t - 0.9f) * 4) : 1, z = 17, st = 10, x = (q.x - camX) * Z - (q.s.size() - 1) * st / 2, y = (q.y - camY) * Z + fminf(q.t, 0.5f) * 50;
                for (char c : q.s) { int i = c >= 'A' && c <= 'Z' ? c - 'A' : c >= '0' && c <= '9' ? 28 + c - '0' : c == '+' ? 39 : c == '-' ? 40 : -1; if (i >= 0) quadUV(lt.id, x - z / 2, y - z / 2, z, z * 1.17f, (i % 7) / 7.f, (i / 7) / 6.f, 1 / 7.f, 1 / 6.f, a); x += st; } }
            ftx.erase(std::remove_if(ftx.begin(), ftx.end(), [](const FloatTx& q) { return q.t > 1.15f; }), ftx.end()); }
        if (blows::gauge > 0.15f) for (int i = 0; i < 3; i++) {   // carga do ataque segurado: 3 barras sobre a cabeca
            float x = (P.x - camX) * Z - 34 + i * 23, y = (P.y + PLAYER_H + 14 - camY) * Z, k = fminf(1, fmaxf(0, blows::gauge - i)); rect(x - 1, y - 1, 23, 7, 0, 0, 0, 0.7f); rect(x, y, 21 * k, 5, k >= 1 ? 1.f : 0.3f, k >= 1 ? 0.8f : 0.6f, k >= 1 ? 0.2f : 1.f); }
        if (skipOk && !nearGate) { const std::string q = actLabel(B_SKIP) + ": pular sala"; float w = textWidth(q, 15), sx = W / 2 - w / 2; if ((gKbd ? kbinds[B_SKIP] > 0 : binds[B_SKIP] >= 0)) { rect(sx - 8, 96, w + 16, 22, 0.02f, 0.04f, 0.1f, 0.6f); drawText(q, sx + 1, 101, 15, 0, 0, 0); drawText(q, sx, 102, 15, 1, 0.9f, 0.4f); } }
        mnt::prompts(P, [&](float x, float y) { const std::string q = actLabel(B_PET) + ": montar"; float w = textWidth(q, 15), sx = (x - camX) * Z - w / 2, sy = (y - camY) * Z + 4 * sinf(t * 6); drawText(q, sx + 1, sy - 1, 15, 0, 0, 0); drawText(q, sx, sy, 15, 1, 0.9f, 0.4f); });   // [montaria]
        for (auto& d : dnums) {   // sobe e some em ~0.9 s
            d.t += dt; float k = d.t / 0.9f, sc = d.t < 0.08f ? 1.4f - d.t * 5 : 1.f;
            static Tex dt5 = loadTex(root + "/hudx/dmgnum.tex");
            if (dt5.id) { int row = d.in ? 4 : d.kind; bool big = row == 1 || row == 4; float sz0 = big ? 72.f : 46.f, st = big ? 0.42f : 0.58f, z = d.t < 0.1f ? 2.6f - 16 * d.t : 1.f, al = d.t < 0.1f ? d.t * 10 : d.t > 0.4f ? fmaxf(0, 1 - (d.t - 0.4f) / 0.2f) : 1; float sz = sz0 * z, up = d.t > 0.4f ? (d.t - 0.4f) * 64 : 0;
                char b[16]; snprintf(b, sizeof b, "%d", d.v); int n = strlen(b); for (int i = 0; i < n; i++) quadUV(dt5.id, (d.x - camX) * Z + (i - (n - 1) * 0.5f) * sz0 * st - sz / 2, (d.y - camY) * Z + up - sz / 2, sz, sz, (b[i] - '0') * 0.1f, row * 0.2f, 0.1f, 0.2f, al); }
            if (dt5.id && !d.in && d.kind >= 1 && d.kind <= 3) { static Tex kw[3] = {loadTex(root + "/hudx/critical.tex"), loadTex(root + "/hudx/back.tex"), loadTex(root + "/hudx/aerial.tex")}; float a = d.t > 0.4f ? fmaxf(0, 1 - (d.t - 0.4f) / 0.2f) : 1; const Tex& q = kw[d.kind - 1]; if (q.id) quadUV(q.id, (d.x - camX) * Z - 70, (d.y - camY) * Z + 26 - 70, 140, 140, 0, 0, 1, 1, a); }
            if (!dt5.id) drawNumber(d.in ? hud.dmgIn : hud.dmgOut, d.v, (d.x - camX) * Z, (d.y - camY) * Z + 40 * k, sc * 0.8f, 1 - k * k);
        }
        dnums.erase(std::remove_if(dnums.begin(), dnums.end(), [](const DmgNum& d) { return d.t > 0.6f; }), dnums.end());
        if (debug || !hud.ok) { char buf[32]; snprintf(buf, sizeof buf, "%d", shownFps); text(buf, W - 40, H - 10, 2, 1, 1, 0);
            snprintf(buf, sizeof buf, "%d/%zu", (int)(S.mobs.size() - aliveCount), S.mobs.size()); text(buf, W - 52, H - 26, 2, 0.6f, 1, 0.6f); }
        if (cleared && !victory && !fxDefs.count("Portal_Zone01")) { static Tex ga = loadTex(root + "/hudx/gate.tex"); if (ga.id) quadUV(ga.id, (gx - camX) * Z - 32, (gy - camY) * Z + 90, 64, 64, (int(t * 10) % 3) / 3.f, 0, 1 / 3.f, 1); }
        if (msgT > 0 && *msg) { float mw = textWidth(msg, 30); drawText(msg, W / 2 - mw / 2 + 2, H / 2 + 38, 30, 0, 0, 0, 0.8f); drawText(msg, W / 2 - mw / 2, H / 2 + 40, 30, 1, 0.9f, 0.3f); }
        if (P.state == S_DIE && (modes::run.inf() || itn::revUsed >= itn::revives())) /* [itens] */ { static Tex go = loadTex(root + "/hudx/gameover.tex"); if (go.id) quadUV(go.id, W / 2 - 192, H / 2 + 10, 384, 69, 0, 0, 1, 1); else text("GAME OVER", W / 2 - 108, H / 2 + 40, 6, 1, 0.2f, 0.2f); }
        if (!hudParts.empty()) { beginFlat(); hudFx([&] { drawFx(0, 0); }); beginFlat(); }   // [ritmo]
        if (float bk = gMove.black(); bk > 0) { rect(0, 0, W, H, 0, 0, 0, bk); beginFlat(); }   // [ritmo] troca de sala
        if (atkTestShot >= 0 && atkTestI >= 0) { static std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); char fn[256]; snprintf(fn, sizeof fn, "%s%s_%d.ppm", atkTest, ATK_NAME[atkTestI], atkTestShot); atkTestShot = -1; if (FILE* f = fopen(fn, "wb")) { fprintf(f, "P6 %d %d 255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f); fclose(f); } }
        beginFlat(); wth::drawBar(); if (!uiParts.empty()) { std::swap(parts, uiParts); drawFx(0, 0); std::swap(parts, uiParts); beginFlat(); } dlg::draw(); beginFlat();   // [clima]
        if (const char* shot = getenv("GCTEST_SHOT")) { static int shotN = 0; static float shotDt = getenv("GCTEST_SHOTDT") ? (float)atof(getenv("GCTEST_SHOTDT")) : 6, nextShot = getenv("GCTEST_SHOTT0") ? (float)atof(getenv("GCTEST_SHOTT0")) : getenv("GCTEST_SHOTDT") ? 1.5f : 3; static int shotMax = getenv("GCTEST_SHOTN") ? atoi(getenv("GCTEST_SHOTN")) : getenv("GCTEST_SHOTDT") ? 16 : 3;
            if (t > nextShot && shotN < shotMax) { nextShot += shotDt; std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                std::string fn = std::string(shot) + std::to_string(shotN++) + ".ppm";
                if (FILE* sf = fopen(fn.c_str(), "wb")) { fprintf(sf, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, sf); fclose(sf); } } }
        ufx::overlay(dt); drawToast(dt);   // [menus]
        if (cfgPend == 1) { captureBack(); cfgPend = 2; }   // [port] a fase parada aparece atras do menu do FN
        if (escPend == 1) { captureBack(); escPend = 2; } else if ((P.state == S_DIE && deathT > 2.4f) || (victory && msgT < 0.1f)) captureBack();
        texFrame(); present(win);

        frames++; secFrames++;
        double sec = double(now - secStart) / freq;
        if (sec >= 1.0) {
            shownFps = int(secFrames / sec + 0.5); if (t > 2) minFps = fmin(minFps, secFrames / sec);
            if (log && int(t) % 5 == 0) { fprintf(log, "t=%.0f fps=%d estagio=%s vivos=%d hp=%.0f kills=%ld mortes=%ld pos=%.0f,%.0f", t, shownFps, S.name.c_str(), aliveCount, P.hp, kills, deaths, P.x, P.y); int nm = 0; for (auto& m : S.mobs) if (!m.dead && nm++ < 3) fprintf(log, " %s@%.0f,%.0f", m.type->name.c_str(), m.x, m.y); fprintf(log, "\n"); fflush(log); }
            secFrames = 0; secStart = now;
        }
        if (limitSec > 0 && t >= limitSec) run = false;
    }
    if (modes::run.inf() && modes::run.commit(false)) saveGame();   // [modos]
    double total = double(SDL_GetPerformanceCounter() - t0) / freq;
    if (log) { fprintf(log, "RESULT avg_fps=%.1f min_fps=%.1f estagio_final=%s kills=%ld mortes=%ld\n", frames / total, minFps > 1e8 ? 0 : minFps, S.name.c_str(), kills, deaths); fclose(log); }
    audioShutdown();   // [drops]
    SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
