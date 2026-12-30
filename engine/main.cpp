// gctest v2: cena de stress SDL2 + GLES2 (player + N monstros skinned, fundo em camadas).
// Uso: gctest <dir> [segundos_por_etapa]
#include <SDL2/SDL.h>
#include <GLES2/gl2.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <string>

static const int MAX_BONES = 32;
static int W = 640, H = 480;

static std::vector<uint8_t> readFile(const std::string& p) {
    std::vector<uint8_t> d; FILE* f = fopen(p.c_str(), "rb"); if (!f) return d;
    fseek(f, 0, SEEK_END); d.resize(ftell(f)); fseek(f, 0, SEEK_SET);
    if (!d.empty() && fread(d.data(), 1, d.size(), f) != d.size()) d.clear();
    fclose(f); return d;
}

struct Tex { GLuint id = 0; int w = 1, h = 1; };
static Tex loadTex(const std::string& p) {
    Tex t; auto d = readFile(p);
    if (d.size() < 12 || memcmp(d.data(), "GCT1", 4)) { fprintf(stderr, "tex falhou: %s\n", p.c_str()); return t; }
    uint16_t w, h; uint32_t fmt; memcpy(&w, &d[4], 2); memcpy(&h, &d[6], 2); memcpy(&fmt, &d[8], 4);
    t.w = w; t.h = h;
    glGenTextures(1, &t.id); glBindTexture(GL_TEXTURE_2D, t.id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    bool pot = (w & (w - 1)) == 0 && (h & (h - 1)) == 0;   // GLES2: REPEAT so em potencia de 2
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, pot ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, fmt == 1 ? GL_UNSIGNED_SHORT_4_4_4_4 : GL_UNSIGNED_BYTE, &d[12]);
    return t;
}

// model.bin GCM1: nverts, nidx, nbones; vert 22 B {pos3 f, uv2 f, u8 bone, u8 pad}; u16 idx[]
struct Mesh { GLuint vbo = 0, ibo = 0; int nidx = 0; std::vector<float> cpu; float mn[3]{1e9f,1e9f,1e9f}, mx[3]{-1e9f,-1e9f,-1e9f}; };
static Mesh loadModel(const std::string& p) {
    Mesh m; auto d = readFile(p);
    if (d.size() < 16 || memcmp(d.data(), "GCM1", 4)) { fprintf(stderr, "modelo falhou: %s\n", p.c_str()); return m; }
    uint32_t nv, ni; memcpy(&nv, &d[4], 4); memcpy(&ni, &d[8], 4);
    const size_t vs = 22, voff = 16, ioff = voff + nv * vs;
    if (d.size() < ioff + ni * 2) { fprintf(stderr, "modelo truncado: %s\n", p.c_str()); return m; }
    std::vector<float> v(nv * 6);                      // pos3 uv2 bone -> 24 B alinhado
    for (uint32_t i = 0; i < nv; i++) {
        memcpy(&v[i * 6], &d[voff + i * vs], 20);
        int b = d[voff + i * vs + 20]; v[i * 6 + 5] = float(b < MAX_BONES ? b : 0);
        for (int k = 0; k < 3; k++) { m.mn[k] = fminf(m.mn[k], v[i*6+k]); m.mx[k] = fmaxf(m.mx[k], v[i*6+k]); }
    }
    glGenBuffers(1, &m.vbo); glBindBuffer(GL_ARRAY_BUFFER, m.vbo); glBufferData(GL_ARRAY_BUFFER, v.size() * 4, v.data(), GL_STATIC_DRAW);
    glGenBuffers(1, &m.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m.ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, &d[ioff], GL_STATIC_DRAW);
    m.cpu = v; m.nidx = ni; return m;
}

// anim GCA2: nframes, nbones, float fps; por frame/osso 12 floats (matriz 3x4 row-major)
struct Anim { int nframes = 0, nbones = 0; float fps = 30; std::vector<float> m; };
static Anim loadAnim(const std::string& p) {
    Anim a; auto d = readFile(p);
    if (d.size() < 16 || memcmp(d.data(), "GCA2", 4)) { fprintf(stderr, "anim ausente/antiga: %s (pose estatica)\n", p.c_str()); return a; }
    uint32_t nf, nb; memcpy(&nf, &d[4], 4); memcpy(&nb, &d[8], 4); memcpy(&a.fps, &d[12], 4);
    if (nb > (uint32_t)MAX_BONES || d.size() < 16 + size_t(nf) * nb * 48) { fprintf(stderr, "anim invalida: %s\n", p.c_str()); return a; }
    a.nframes = nf; a.nbones = nb; a.m.resize(size_t(nf) * nb * 12); memcpy(a.m.data(), &d[16], a.m.size() * 4);
    if (a.fps <= 0) a.fps = 30;
    return a;
}

struct Model { Mesh mesh; Tex tex; Anim anim, walk; float scale = 1, cx = 0, cy = 0, cz = 0; };
static Model loadFull(const std::string& dir, const std::string& mb, const std::string& tb, const std::string& ab, const std::string& wb, float heightPx) {
    Model M; M.mesh = loadModel(dir + "/" + mb); M.tex = loadTex(dir + "/" + tb); M.anim = loadAnim(dir + "/" + ab);
    if (!wb.empty()) M.walk = loadAnim(dir + "/" + wb);
    float mn[3] = {1e9f,1e9f,1e9f}, mx[3] = {-1e9f,-1e9f,-1e9f};
    const Anim& A = M.anim.nframes ? M.anim : M.walk;
    for (size_t i = 0; i + 5 < M.mesh.cpu.size(); i += 6) {
        float p[3] = {M.mesh.cpu[i], M.mesh.cpu[i+1], M.mesh.cpu[i+2]}, q[3] = {p[0], p[1], p[2]};
        int b = (int)M.mesh.cpu[i+5];
        if (A.nframes && b < A.nbones) { const float* m = &A.m[size_t(b) * 12];
            for (int r = 0; r < 3; r++) q[r] = m[r*4]*p[0] + m[r*4+1]*p[1] + m[r*4+2]*p[2] + m[r*4+3]; }
        for (int k = 0; k < 3; k++) { mn[k] = fminf(mn[k], q[k]); mx[k] = fmaxf(mx[k], q[k]); }
    }
    M.mesh.cpu.clear(); M.mesh.cpu.shrink_to_fit();
    float h = mx[1] - mn[1]; if (h <= 0) h = 1;
    M.scale = heightPx / h; M.cx = (mn[0] + mx[0]) / 2; M.cy = mn[1]; M.cz = (mn[2] + mx[2]) / 2;
    return M;
}

static GLuint compile(GLenum t, const char* s) {
    GLuint sh = glCreateShader(t); glShaderSource(sh, 1, &s, nullptr); glCompileShader(sh);
    GLint ok; glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok) { char log[1024]; glGetShaderInfoLog(sh, sizeof log, nullptr, log); fprintf(stderr, "shader: %s\n", log); }
    return sh;
}
static GLuint program(const char* vs, const char* fs) {
    GLuint p = glCreateProgram();
    glAttachShader(p, compile(GL_VERTEX_SHADER, vs)); glAttachShader(p, compile(GL_FRAGMENT_SHADER, fs));
    glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUV"); glBindAttribLocation(p, 2, "aBone");
    glLinkProgram(p); return p;
}

static const char* VS_SKIN =
    "attribute vec3 aPos; attribute vec2 aUV; attribute float aBone;"
    "uniform vec4 uBones[96]; uniform mat4 uMVP; varying vec2 vUV;"
    "void main(){ int b=int(aBone)*3; vec4 p=vec4(aPos,1.0);"
    " vec3 q=vec3(dot(uBones[b],p),dot(uBones[b+1],p),dot(uBones[b+2],p));"
    " vUV=aUV; gl_Position=uMVP*vec4(q,1.0); }";
static const char* VS_FLAT =
    "attribute vec3 aPos; attribute vec2 aUV; uniform mat4 uMVP; uniform vec4 uUV; varying vec2 vUV;"
    "void main(){ vUV=uUV.xy+aUV*uUV.zw; gl_Position=uMVP*vec4(aPos,1.0); }";
static const char* FS =
    "precision mediump float; uniform sampler2D uTex; uniform vec4 uTint; varying vec2 vUV;"
    "void main(){ vec4 c=texture2D(uTex,vUV)*uTint; if(c.a<0.1) discard; gl_FragColor=c; }";

static long rssKB() {
    FILE* f = fopen("/proc/self/status", "r"); if (!f) return -1;
    char l[256]; long v = -1; while (fgets(l, sizeof l, f)) if (!strncmp(l, "VmRSS:", 6)) { v = atol(l + 6); break; }
    fclose(f); return v;
}
static long memAvailKB() {
    FILE* f = fopen("/proc/meminfo", "r"); if (!f) return -1;
    char l[256]; long v = -1; while (fgets(l, sizeof l, f)) if (!strncmp(l, "MemAvailable:", 13)) { v = atol(l + 13); break; }
    fclose(f); return v;
}

static const uint16_t GLYPH[] = { 0x7B6F,0x2C97,0x73E7,0x73CF,0x5BC9,0x79CF,0x79EF,0x7249,0x7BEF,0x7BCF };

struct Actor { Model* m; float x, dir, phase, speed; bool moving = true; float y = 0; };
struct Layer { Tex t; float factor; };

int main(int argc, char** argv) {
    std::string dir = argc > 1 ? argv[1] : ".";
    float stepSec = argc > 2 ? (float)atof(argv[2]) : 8.f;
    const int STEPS[] = {1, 5, 10, 15, 20, 30, 40};
    const int NSTEPS = sizeof STEPS / sizeof STEPS[0];

    SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER | SDL_INIT_JOYSTICK)) { fprintf(stderr, "SDL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 16);
    SDL_Window* win = SDL_CreateWindow("gctest", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 640, 480,
                                       SDL_WINDOW_OPENGL | (getenv("GCTEST_WINDOW") ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP));
    if (!win) { fprintf(stderr, "janela: %s\n", SDL_GetError()); return 1; }
    SDL_GLContext ctx = SDL_GL_CreateContext(win);
    if (!ctx) { fprintf(stderr, "GL: %s\n", SDL_GetError()); return 1; }
    SDL_GL_SetSwapInterval(0);
    SDL_GL_GetDrawableSize(win, &W, &H);
    fprintf(stderr, "GL: %s | %s | %dx%d\n", glGetString(GL_RENDERER), glGetString(GL_VERSION), W, H);
    for (int i = 0; i < SDL_NumJoysticks(); i++) SDL_JoystickOpen(i);

    GLuint pSkin = program(VS_SKIN, FS), pFlat = program(VS_FLAT, FS);
    GLint sMVP = glGetUniformLocation(pSkin, "uMVP"), sBones = glGetUniformLocation(pSkin, "uBones"), sTint = glGetUniformLocation(pSkin, "uTint");
    GLint fMVP = glGetUniformLocation(pFlat, "uMVP"), fUV = glGetUniformLocation(pFlat, "uUV"), fTint = glGetUniformLocation(pFlat, "uTint");
    glUseProgram(pSkin); glUniform1i(glGetUniformLocation(pSkin, "uTex"), 0);
    glUseProgram(pFlat); glUniform1i(glGetUniformLocation(pFlat, "uTex"), 0);

    // scene.txt: "layer <tex> <fator>" | "player <bin> <tex> <anim>" | "monster <bin> <tex> <anim>" (aceita "char" = player)
    std::vector<Layer> layers; Model player, monster; bool hasP = false, hasM = false;
    bool stageMode = false; if (FILE* sf = fopen((dir + "/stage.txt").c_str(), "r")) { stageMode = true; fclose(sf); }
    if (FILE* f = stageMode ? nullptr : fopen((dir + "/scene.txt").c_str(), "r")) {
        char l[512], k[32], a[160], b[160], c[160], d[160];
        while (fgets(l, sizeof l, f)) {
            if (*l == '#') continue;
            d[0] = 0; int n = sscanf(l, "%31s %159s %159s %159s %159s", k, a, b, c, d);
            std::string wk = n >= 5 && strstr(d, ".bin") ? d : "";
            if (n >= 2 && !strcmp(k, "layer")) { Layer L{loadTex(dir + "/" + a), n >= 3 ? (float)atof(b) : 0.5f}; if (L.t.id) layers.push_back(L); }
            else if (n >= 4 && (!strcmp(k, "player") || !strcmp(k, "char"))) { player = loadFull(dir, a, b, c, wk, H * 0.30f); hasP = player.mesh.nidx > 0; }
            else if (n >= 4 && !strcmp(k, "monster")) { monster = loadFull(dir, a, b, c, wk, H * 0.22f); hasM = monster.mesh.nidx > 0; }
        }
        fclose(f);
    }
    if (!stageMode && !hasP) { fprintf(stderr, "sem player no scene.txt\n"); return 1; }
    if (!stageMode && !hasM) { monster = player; fprintf(stderr, "sem monstro: usando o modelo do player\n"); }
    long loadedRss = rssKB();

    uint16_t white = 0xFFFF; GLuint whiteTex; glGenTextures(1, &whiteTex); glBindTexture(GL_TEXTURE_2D, whiteTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_SHORT_4_4_4_4, &white);
    const float quad[] = {0,0,0,0,1, 1,0,0,1,1, 0,1,0,0,0, 1,1,0,1,0};
    GLuint qvbo; glGenBuffers(1, &qvbo); glBindBuffer(GL_ARRAY_BUFFER, qvbo); glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    auto quadDraw = [&](GLuint tex, float x, float y, float w, float h, float u0, float uw, float r, float g, float b) {
        float m[16] = { 2*w/W,0,0,0, 0,2*h/H,0,0, 0,0,1,0, 2*x/W-1, 2*y/H-1, 0.99f, 1 };
        glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, u0, 0, uw, 1); glUniform4f(fTint, r, g, b, 1);
        glBindTexture(GL_TEXTURE_2D, tex); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    };
    auto beginFlat = [&]() {
        glUseProgram(pFlat); glDisableVertexAttribArray(2); glBindBuffer(GL_ARRAY_BUFFER, qvbo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 20, (void*)0); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 20, (void*)12);
    };
    auto drawNum = [&](int v, float x, float y, float r, float g, float b) {
        char s[16]; snprintf(s, sizeof s, "%d", v);
        for (int i = 0; s[i]; i++) { uint16_t gl = GLYPH[s[i] - '0'];
            for (int py = 0; py < 5; py++) for (int px = 0; px < 3; px++)
                if (gl & (1 << (14 - (py * 3 + px)))) quadDraw(whiteTex, x + i * 16 + px * 4, y - py * 4, 4, 4, 0, 1, r, g, b); }
    };

    static float identity[MAX_BONES * 12]; for (int i = 0; i < MAX_BONES; i++) { float* m = identity + i * 12; m[0] = m[5] = m[10] = 1; }
    float groundY = H * 0.12f;
    auto drawActor = [&](const Actor& A, float t, float camX, float camY = 0.f) {
        Model& M = *A.m;
        const float* bones = identity; int nb = MAX_BONES;
        const Anim& an = (A.moving && M.walk.nframes) ? M.walk : M.anim;
        if (an.nframes > 0) { int fr = int((t + A.phase) * an.fps) % an.nframes; nb = an.nbones; bones = &an.m[size_t(fr) * nb * 12]; }
        glUniform4fv(sBones, nb * 3, bones);
        // ortografica lateral: x de tela = x do modelo (espelhado pela direcao), y = y, z so para profundidade
        float s = M.scale, sx = 2 * s / W * A.dir, sy = 2 * s / H, sz = -s / 4000.f;
        float tx = 2 * (A.x - camX) / W - 1, ty = 2 * (groundY + A.y - camY) / H - 1;
        float mvp[16] = { 0,0,sz,0, 0,sy,0,0, -sx,0,0,0, tx + sx * M.cz, ty - sy * M.cy, -sz * M.cx, 1 };
        glUniformMatrix4fv(sMVP, 1, GL_FALSE, mvp);
        glBindTexture(GL_TEXTURE_2D, M.tex.id ? M.tex.id : whiteTex);
        glBindBuffer(GL_ARRAY_BUFFER, M.mesh.vbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, M.mesh.ibo);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 24, (void*)0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 24, (void*)12);
        glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, 24, (void*)20);
        glDrawElements(GL_TRIANGLES, M.mesh.nidx, GL_UNSIGNED_SHORT, 0);
    };

    if (stageMode) {   // ===== modo fase: stage.txt (unidades = px de editor, y para cima) =====
        struct Plat { float x1, y1, x2, y2; bool solid; };
        struct SLayer { Tex t; float x, y, w, h, sx, sy; };
        struct Mob { Actor a; float vy; bool ground; };
        std::vector<SLayer> sl; std::vector<Plat> plats; std::vector<Mob> mobs;
        float worldW = 960, worldH = 960, startX = 100, startY = 100, layerHScale = 1;
        Model monModel; bool monOk = false;
        if (const char* e = getenv("GCTEST_LAYER_HSCALE")) layerHScale = (float)atof(e);
        FILE* f = fopen((dir + "/stage.txt").c_str(), "r");
        char l[512], k[32], a[160], b[160], c[160], d[160], e5[160];
        std::vector<std::pair<float,float>> spawns; std::vector<float> spawnDir;
        while (f && fgets(l, sizeof l, f)) {
            if (*l == '#') continue;
            if (sscanf(l, "%31s", k) != 1) continue;
            if (!strcmp(k, "size")) sscanf(l, "%*s %f %f", &worldW, &worldH);
            else if (!strcmp(k, "layer_hscale")) sscanf(l, "%*s %f", &layerHScale);
            else if (!strcmp(k, "layer")) { SLayer L{}; if (sscanf(l, "%*s %159s %f %f %f %f %f %f", a, &L.x, &L.y, &L.w, &L.h, &L.sx, &L.sy) >= 5) { L.t = loadTex(dir + "/" + a); if (L.t.id) sl.push_back(L); } }
            else if (!strcmp(k, "platform")) { Plat p{}; char ty[32] = "solido"; if (sscanf(l, "%*s %f %f %f %f %31s", &p.x1, &p.y1, &p.x2, &p.y2, ty) >= 4) { p.solid = !strcmp(ty, "solido"); plats.push_back(p); } }
            else if (!strcmp(k, "spawn")) { float x, y; char side[16] = "right"; if (sscanf(l, "%*s %159s %f %f %15s", a, &x, &y, side) >= 3) { spawns.push_back({x, y}); spawnDir.push_back(strcmp(side, "left") ? 1.f : -1.f); } }
            else if (!strcmp(k, "player_start")) sscanf(l, "%*s %f %f", &startX, &startY);
            else if (!strcmp(k, "player")) { d[0] = 0; float hpx = 110; int n = sscanf(l, "%*s %159s %159s %159s %159s %f", a, b, c, d, &hpx); if (n >= 3) { player = loadFull(dir, a, b, c, n >= 4 ? d : "", hpx); hasP = player.mesh.nidx > 0; } }
            else if (!strcmp(k, "monster")) { float sc = 1, wpx = 70, hpx = 120; d[0] = 0; int n = sscanf(l, "%*s %159s %159s %159s %159s %159s %f %f %f", e5, a, b, c, d, &sc, &wpx, &hpx);
                if (n >= 5) { monModel = loadFull(dir, a, b, c, d, hpx); monOk = monModel.mesh.nidx > 0; } }
        }
        if (f) fclose(f);
        if (!hasP) { fprintf(stderr, "stage.txt sem player valido\n"); return 1; }
        if (!monOk) monModel = player;
        for (auto& L : sl) { L.h *= layerHScale; }
        groundY = 0;
        for (size_t i = 0; i < spawns.size(); i++) mobs.push_back({Actor{&monModel, spawns[i].first, spawnDir[i], i * 0.37f, 45, true, spawns[i].second}, 0, false});
        Mob hero{Actor{&player, startX, 1, 0, 200, false, startY}, 0, false};
        // fisica: plataforma atravessavel so segura quem vem de cima; descer = baixo + pulo
        auto physics = [&](Mob& m, float dt, bool dropThrough) {
            float oldY = m.a.y; m.vy -= 1400 * dt; if (m.vy < -900) m.vy = -900; m.a.y += m.vy * dt; m.ground = false;
            if (m.vy <= 0) for (auto& p : plats) {
                float x1 = fminf(p.x1, p.x2), x2 = fmaxf(p.x1, p.x2);
                if (m.a.x < x1 || m.a.x > x2) continue;
                float py = p.y1 + (p.y2 - p.y1) * ((m.a.x - p.x1) / ((p.x2 - p.x1) != 0 ? (p.x2 - p.x1) : 1));
                if (oldY >= py - 0.5f && m.a.y <= py && (p.solid || !dropThrough)) { m.a.y = py; m.vy = 0; m.ground = true; }
            }
            if (m.a.y < -200) { m.a.y = worldH; m.vy = 0; }   // caiu do mapa: reaparece em cima
            m.a.x = fminf(fmaxf(m.a.x, 0), worldW);
        };
        auto onPlatformEdge = [&](const Mob& m, float nx) {   // monstro vira na borda
            for (auto& p : plats) { float x1 = fminf(p.x1, p.x2), x2 = fmaxf(p.x1, p.x2);
                float py = p.y1; if (fabsf(m.a.y - py) < 2 && nx >= x1 && nx <= x2) return false; }
            return true;
        };
        FILE* log = fopen((dir + "/perf.log").c_str(), "w");
        if (log) fprintf(log, "modo=fase renderer=%s res=%dx%d rss_after_load_mb=%.1f mem_avail_mb=%.1f mobs=%zu plats=%zu layers=%zu\n",
                         (const char*)glGetString(GL_RENDERER), W, H, loadedRss / 1024.0, memAvailKB() / 1024.0, mobs.size(), plats.size(), sl.size());
        Uint64 freq = SDL_GetPerformanceFrequency(), t0 = SDL_GetPerformanceCounter(), last = t0, secStart = t0;
        int frames = 0, secFrames = 0, shownFps = 0; double minFps = 1e9, worst = 0; long maxRss = 0;
        bool run = true, jumpHeld = false;
        float limitSec = stepSec;   // no modo fase: 2o argumento = duracao (0 = ate sair)
        float camX = 0, camY = 0;
        while (run) {
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {
                if (ev.type == SDL_QUIT) run = false;
                if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) run = false;
            }
            const Uint8* ks = SDL_GetKeyboardState(nullptr);
            int mx = ks[SDL_SCANCODE_LEFT] ? -1 : ks[SDL_SCANCODE_RIGHT] ? 1 : 0;
            bool down = ks[SDL_SCANCODE_DOWN], jump = ks[SDL_SCANCODE_SPACE] || ks[SDL_SCANCODE_Z] || ks[SDL_SCANCODE_UP];
            bool selectB = false, startB = false;
            for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) {
                Uint8 hat = SDL_JoystickNumHats(j) ? SDL_JoystickGetHat(j, 0) : 0;
                if (hat & SDL_HAT_LEFT) mx = -1;
                if (hat & SDL_HAT_RIGHT) mx = 1;
                if (hat & SDL_HAT_DOWN) down = true;
                if (hat & SDL_HAT_UP) jump = true;
                int ax = SDL_JoystickNumAxes(j) ? SDL_JoystickGetAxis(j, 0) : 0, ay = SDL_JoystickNumAxes(j) > 1 ? SDL_JoystickGetAxis(j, 1) : 0;
                if (ax < -16000) mx = -1;
                if (ax > 16000) mx = 1;
                if (ay > 16000) down = true;
                int nb = SDL_JoystickNumButtons(j);
                for (int bt = 0; bt < 4 && bt < nb; bt++) if (SDL_JoystickGetButton(j, bt)) jump = true;
                // R36S (dArkOS): dpad costuma vir como botoes 13-16, select=12, start=17 (varia; tambem aceita hat/eixo)
                if (nb > 16) { if (SDL_JoystickGetButton(j, 13)) jump = true; if (SDL_JoystickGetButton(j, 14)) down = true;
                               if (SDL_JoystickGetButton(j, 15)) mx = -1; if (SDL_JoystickGetButton(j, 16)) mx = 1; }
                if (nb > 12 && SDL_JoystickGetButton(j, 12)) selectB = true;
                if (nb > 17 && SDL_JoystickGetButton(j, 17)) startB = true;
                if (nb > 9 && SDL_JoystickGetButton(j, 8) && SDL_JoystickGetButton(j, 9)) { selectB = startB = true; }
            }
            if (selectB && startB) run = false;
            Uint64 now = SDL_GetPerformanceCounter();
            float dt = float(now - last) / freq; last = now; float t = float(now - t0) / freq;
            float sdt = dt > 0.05f ? 0.05f : dt;

            // jogador
            if (mx) { hero.a.dir = (float)mx; hero.a.x += mx * hero.a.speed * sdt; }
            hero.a.moving = mx != 0;
            bool jumpPressed = jump && !jumpHeld; jumpHeld = jump;
            bool drop = false;
            if (jumpPressed && hero.ground) { if (down) drop = true; else hero.vy = 620; }
            physics(hero, sdt, drop || (down && !hero.ground));
            if (drop) { hero.a.y -= 2; }
            // monstros: patrulha
            for (auto& m : mobs) {
                if (m.ground) { float nx = m.a.x + m.a.dir * m.a.speed * sdt;
                    if (onPlatformEdge(m, nx) || nx <= 0 || nx >= worldW) m.a.dir = -m.a.dir; else m.a.x = nx; }
                physics(m, sdt, false);
            }
            // camera
            camX = fminf(fmaxf(hero.a.x - W * 0.5f, 0), fmaxf(worldW - W, 0));
            float targetY = fminf(fmaxf(hero.a.y - H * 0.35f, 0), fmaxf(worldH - H, 0));
            camY += (targetY - camY) * fminf(1, sdt * 6);

            glViewport(0, 0, W, H); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glDisable(GL_DEPTH_TEST);
            beginFlat();
            for (auto& L : sl) {
                float px = L.x - camX * (1 - L.sx), py = L.y - camY * (1 - L.sy);
                if (px + L.w < 0 || px > W || py + L.h < 0 || py > H) continue;
                quadDraw(L.t.id, px, py, L.w, L.h, 0, 1, 1, 1, 1);
            }
            if (getenv("GCTEST_DEBUG")) for (auto& p : plats)    // linhas de foothold para alinhar
                quadDraw(whiteTex, fminf(p.x1, p.x2) - camX, p.y1 - camY - 1, fabsf(p.x2 - p.x1), 3, 0, 1, p.solid ? 1.f : 1.f, p.solid ? 0.f : 0.6f, 0);
            glEnable(GL_DEPTH_TEST);
            glUseProgram(pSkin); glUniform4f(sTint, 1, 1, 1, 1); glEnableVertexAttribArray(2);
            for (auto& m : mobs) if (m.a.x > camX - 100 && m.a.x < camX + W + 100) drawActor(m.a, t, camX, camY);
            drawActor(hero.a, t, camX, camY);
            glDisable(GL_DEPTH_TEST);
            beginFlat();
            drawNum(shownFps, 10, H - 10, 1, 1, 0);
            if (const char* shot = getenv("GCTEST_SHOT")) { static bool done = false;
                if (!done && t > 2.5f) { done = true; std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                    if (FILE* sf = fopen(shot, "wb")) { fprintf(sf, "P6\n%d %d\n255\n", W, H);
                        for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, sf); fclose(sf); } } }
            SDL_GL_SwapWindow(win);

            frames++; secFrames++; if (t > 2) worst = fmax(worst, dt * 1000.0);
            double sec = double(now - secStart) / freq;
            if (sec >= 1.0) {
                shownFps = int(secFrames / sec + 0.5);
                if (t > 2) minFps = fmin(minFps, secFrames / sec);
                long r = rssKB(); if (r > maxRss) maxRss = r;
                if (log) { fprintf(log, "t=%.0f fps=%d rss_mb=%.1f x=%.0f y=%.0f\n", t, shownFps, r / 1024.0, hero.a.x, hero.a.y); fflush(log); }
                secFrames = 0; secStart = now;
            }
            if (limitSec > 0 && t >= limitSec) run = false;
        }
        double total = double(SDL_GetPerformanceCounter() - t0) / freq;
        if (log) { fprintf(log, "RESULT avg_fps=%.1f min_fps=%.1f pior_frame_ms=%.1f max_rss_mb=%.1f mem_avail_mb=%.1f\n",
                           frames / total, minFps > 1e8 ? 0 : minFps, worst, maxRss / 1024.0, memAvailKB() / 1024.0); fclose(log); }
        SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
        return 0;
    }

    const float worldW = W * 1.5f;
    srand(1234);
    std::vector<Actor> mons;
    for (int i = 0; i < STEPS[NSTEPS - 1]; i++)
        mons.push_back({&monster, worldW * (rand() / (float)RAND_MAX), (rand() & 1) ? 1.f : -1.f, rand() / (float)RAND_MAX * 3, 30.f + rand() % 40});
    Actor hero{&player, W * 0.5f, 1, 0, 160};

    FILE* log = fopen((dir + "/perf.log").c_str(), "w");
    if (log) fprintf(log, "renderer=%s res=%dx%d rss_after_load_mb=%.1f mem_avail_mb=%.1f\n",
                     (const char*)glGetString(GL_RENDERER), W, H, loadedRss / 1024.0, memAvailKB() / 1024.0);
    Uint64 freq = SDL_GetPerformanceFrequency(), t0 = SDL_GetPerformanceCounter(), last = t0, stepStart = t0, secStart = t0;
    int step = 0, stepFrames = 0, secFrames = 0, shownFps = 0; double stepMin = 1e9, stepWorst = 0; long maxRss = 0;
    bool run = true;
    while (run) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) run = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) run = false;
            if (e.type == SDL_JOYBUTTONDOWN && (e.jbutton.button == 12 || e.jbutton.button == 13)) run = false;
        }
        const Uint8* ks = SDL_GetKeyboardState(nullptr);
        int moveDir = ks[SDL_SCANCODE_LEFT] ? -1 : ks[SDL_SCANCODE_RIGHT] ? 1 : 0;
        for (int i = 0; i < SDL_NumJoysticks(); i++) if (SDL_Joystick* j = SDL_JoystickFromInstanceID(i)) {
            Uint8 hat = SDL_JoystickNumHats(j) ? SDL_JoystickGetHat(j, 0) : 0;
            if (hat & SDL_HAT_LEFT) moveDir = -1;
            if (hat & SDL_HAT_RIGHT) moveDir = 1;
            int ax = SDL_JoystickNumAxes(j) ? SDL_JoystickGetAxis(j, 0) : 0;
            if (ax < -16000) moveDir = -1;
            if (ax > 16000) moveDir = 1;
        }
        Uint64 now = SDL_GetPerformanceCounter();
        float dt = float(now - last) / freq; last = now; float t = float(now - t0) / freq;
        float simDt = dt > 0.1f ? 0.1f : dt;

        int dirNow = moveDir ? moveDir : (sinf(t * 0.4f) > 0 ? 1 : -1);    // sem input: anda sozinho
        hero.dir = (float)dirNow; hero.moving = !(moveDir == 0 && fmodf(t, 6.f) > 4.f); if (hero.moving) hero.x = fminf(fmaxf(hero.x + dirNow * hero.speed * simDt, 0), worldW);
        float camX = fminf(fmaxf(hero.x - W * 0.5f, 0), worldW - W);
        int n = STEPS[step];
        for (int i = 0; i < n; i++) { Actor& m = mons[i]; m.x += m.dir * m.speed * simDt; if (m.x < 0 || m.x > worldW) { m.dir = -m.dir; m.x = fminf(fmaxf(m.x, 0), worldW); } }

        glViewport(0, 0, W, H); glClearColor(0.2f, 0.25f, 0.35f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        beginFlat();
        for (auto& L : layers) {   // cada camada cobre a tela; textura repete em x
            float tilesW = (float)L.t.w * H / L.t.h;
            quadDraw(L.t.id, 0, 0, (float)W, (float)H, camX * L.factor / tilesW, W / tilesW, 1, 1, 1);
        }
        glEnable(GL_DEPTH_TEST);
        glUseProgram(pSkin); glUniform4f(sTint, 1, 1, 1, 1); glEnableVertexAttribArray(2);
        int visible = 0;
        for (int i = 0; i < n; i++) if (mons[i].x > camX - 150 && mons[i].x < camX + W + 150) { drawActor(mons[i], t, camX); visible++; }
        drawActor(hero, t, camX);
        glDisable(GL_DEPTH_TEST);
        beginFlat();
        drawNum(shownFps, 10, H - 10, 1, 1, 0);
        drawNum(n, W - 60, H - 10, 0.4f, 1, 0.4f);
        if (const char* shot = getenv("GCTEST_SHOT")) { static bool done = false;   // screenshot de debug (PPM)
            if (!done && t > 3.f) { done = true; std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
                if (FILE* f = fopen(shot, "wb")) { fprintf(f, "P6\n%d %d\n255\n", W, H);
                    for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f); fclose(f); } } }
        SDL_GL_SwapWindow(win);

        stepFrames++; secFrames++;
        stepWorst = fmax(stepWorst, dt * 1000.0);
        double sec = double(now - secStart) / freq;
        if (sec >= 1.0) {
            shownFps = int(secFrames / sec + 0.5);
            if (double(now - stepStart) / freq > 1.5) stepMin = fmin(stepMin, secFrames / sec);
            long r = rssKB(); if (r > maxRss) maxRss = r;
            secFrames = 0; secStart = now;
        }
        double stepT = double(now - stepStart) / freq;
        if (stepT >= stepSec) {
            if (log) { fprintf(log, "N=%d visiveis=%d avg_fps=%.1f min_fps=%.1f pior_frame_ms=%.1f rss_mb=%.1f\n",
                               n, visible, stepFrames / stepT, stepMin > 1e8 ? 0 : stepMin, stepWorst, rssKB() / 1024.0); fflush(log); }
            fprintf(stderr, "N=%d avg=%.1f\n", n, stepFrames / stepT);
            step++; stepFrames = 0; stepMin = 1e9; stepWorst = 0; stepStart = now;
            if (step >= NSTEPS) run = false;
        }
    }
    if (log) {
        fprintf(log, "RESULT max_rss_mb=%.1f mem_avail_mb=%.1f player_tris=%d monster_tris=%d layers=%zu anim_player=%d anim_monster=%d\n",
                maxRss / 1024.0, memAvailKB() / 1024.0, player.mesh.nidx / 3, monster.mesh.nidx / 3, layers.size(), player.anim.nframes, monster.anim.nframes);
        fclose(log);
    }
    SDL_GL_DeleteContext(ctx); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
