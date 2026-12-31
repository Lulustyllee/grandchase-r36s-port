// visual.h: regras visuais do jogo original, em modulos independentes (nao dependem do gcgame.cpp).
//   1. vis::pose   escolha do quadro na troca de movimento e giro de ossos por cima da pose
//   2. vis::Trail  rastro da arma; vis::AfterImage: imagem residual do corpo
// Incluir depois de <GLES2/gl2.h>. Tudo roda na thread de desenho (nada aqui e thread-safe).
// Nada aloca memoria por quadro. Valores marcados [EST] nao vieram dos dados nem do executavel.
#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>

namespace vis {

// ---------------------------------------------------------------- 1. pose e transicao
// REGRA: o original NAO mistura poses. Ao trocar de movimento, o quadro 0 do novo ja aparece inteiro; tambem nao
// ha interpolacao entre dois quadros da mesma animacao (cada tick de 1/55 s copia as matrizes de um quadro do .frm).
// O unico ajuste sobre a pose e um giro extra em ossos: mira do jogador (tronco) e angulos pedidos por script de monstro.
namespace pose {

// Quadro do jogador: ao passar do fim, segura o ultimo.
//   int fr = vis::pose::playerFrame(int(e.animT * 55), an.nframes);
inline int playerFrame(int tick, int nframes) { return nframes <= 0 || tick < 0 ? 0 : tick < nframes ? tick : nframes - 1; }

// Quadro do monstro: indice fora da animacao volta ao 0 (nao segura o ultimo).
//   int fr = vis::pose::monsterFrame(ai->iFrame, an.nframes);
inline int monsterFrame(int tick, int nframes) { return tick < 0 || tick >= nframes ? 0 : tick; }

// Gira o osso `pivot` e os que dependem dele em torno da junta, nos eixos do osso pai: primeiro X, depois Y, depois Z.
//   bones/out  nb matrizes 3x4 por linhas (formato GCA2); podem ser o mesmo vetor
//   parent     osso pai do pivo (-1 = eixos do modelo)
//   chain      ossos que acompanham o giro, incluindo o proprio pivo
//   ax,ay,az   radianos
//   static float tmp[MAX_BONES * 12]; static const uint8_t arm[] = {9, 10, 11};
//   vis::pose::turn(bones, nb, 7, 9, arm, 3, 0, 0, 0.5f, tmp); bones = tmp;
inline void turn(const float* bones, int nb, int parent, int pivot, const uint8_t* chain, int nchain, float ax, float ay, float az, float* out) {
    if (out != bones) memcpy(out, bones, size_t(nb) * 12 * sizeof(float));
    if (pivot < 0 || pivot >= nb || parent >= nb || (ax == 0 && ay == 0 && az == 0)) return;
    float cx = cosf(ax), sx = sinf(ax), cy = cosf(ay), sy = sinf(ay), cz = cosf(az), sz = sinf(az);
    // Rz * Ry * Rx para vetor-coluna (equivale a aplicar X, depois Y, depois Z)
    float R[9] = {cz * cy, cz * sy * sx - sz * cx, cz * sy * cx + sz * sx, sz * cy, sz * sy * sx + cz * cx, sz * sy * cx - cz * sx, -sy, cy * sx, cy * cx};
    float P[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    if (parent >= 0) for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) P[r * 3 + c] = bones[parent * 12 + r * 4 + c];
    float A[9], G[9];   // G = P * R * P^T: o giro escrito nos eixos do modelo
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) A[r * 3 + c] = P[r * 3] * R[c] + P[r * 3 + 1] * R[3 + c] + P[r * 3 + 2] * R[6 + c];
    for (int r = 0; r < 3; r++) for (int c = 0; c < 3; c++) G[r * 3 + c] = A[r * 3] * P[c * 3] + A[r * 3 + 1] * P[c * 3 + 1] + A[r * 3 + 2] * P[c * 3 + 2];
    float o[3] = {bones[pivot * 12 + 3], bones[pivot * 12 + 7], bones[pivot * 12 + 11]};
    for (int k = 0; k < nchain; k++) { int b = chain[k]; if (b >= nb) continue;
        float m[12]; memcpy(m, bones + b * 12, sizeof m); m[3] -= o[0]; m[7] -= o[1]; m[11] -= o[2];
        float* d = out + b * 12;
        for (int r = 0; r < 3; r++) { for (int c = 0; c < 4; c++) d[r * 4 + c] = G[r * 3] * m[c] + G[r * 3 + 1] * m[4 + c] + G[r * 3 + 2] * m[8 + c]; d[r * 4 + 3] += o[r]; } }
}

// Mira do jogador: gira tronco, cabeca e bracos (esqueleto humano de 15 ossos). So vale para animacao com os 15 ossos.
//   if (aim != 0) { vis::pose::aimTorso(bones, nb, aim, tmp); bones = tmp; }
inline void aimTorso(const float* bones, int nb, float rad, float* out) {
    static const uint8_t up[8] = {7, 8, 9, 10, 11, 12, 13, 14}; turn(bones, nb, 0, 7, up, nb >= 15 ? 8 : 0, 0, 0, rad, out); }

}  // namespace pose

// ---------------------------------------------------------------- desenho comum (um programa, um vetor de vertices do chamador)
struct Vtx { float x, y, u, v; uint8_t r, g, b, a; };   // x,y em NDC

namespace gl {
inline GLuint program() {
    static GLuint p = 0; if (p) return p;
    const char* vs = "attribute vec2 aPos; attribute vec2 aUV; attribute vec4 aCol; varying vec2 vUV; varying vec4 vC; void main(){ vUV=aUV; vC=aCol; gl_Position=vec4(aPos,0.0,1.0); }";
    const char* fs = "precision mediump float; uniform sampler2D uTex; varying vec2 vUV; varying vec4 vC; void main(){ gl_FragColor=texture2D(uTex,vUV)*vC; }";
    GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(a, 1, &vs, nullptr); glCompileShader(a); glShaderSource(b, 1, &fs, nullptr); glCompileShader(b);
    p = glCreateProgram(); glAttachShader(p, a); glAttachShader(p, b);
    glBindAttribLocation(p, 0, "aPos"); glBindAttribLocation(p, 1, "aUV"); glBindAttribLocation(p, 2, "aCol"); glLinkProgram(p);
    glDeleteShader(a); glDeleteShader(b); glUseProgram(p); glUniform1i(glGetUniformLocation(p, "uTex"), 0); return p;
}
// Desenha uma faixa de triangulos. Deixa ligados os atributos 0 e 1 e nenhum VBO; o chamador religa o programa dele.
inline void strip(GLuint tex, const Vtx* v, int n) {
    glUseProgram(program()); glBindBuffer(GL_ARRAY_BUFFER, 0); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, tex);
    glEnableVertexAttribArray(0); glEnableVertexAttribArray(1); glEnableVertexAttribArray(2); glDisableVertexAttribArray(3);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vtx), &v->x); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vtx), &v->u);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vtx), &v->r);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, n); glDisableVertexAttribArray(2);
}
}  // namespace gl

// ---------------------------------------------------------------- 2a. rastro da arma
// Mao e ponta da lamina no espaco do osso da arma. No original a arma direita fica no osso 14 e a esquerda no 11 (padrao dos
// templates sem iWeaponBoneIndex/iLeftWeaponBoneIndex); a ponta e (End - Base) a partir da mao; na esquerda o X e espelhado.
// As classes com id + 20*job < 26 recuam a mao em (0.05, 0.05).
//   vis::Blade bl = vis::blade(0, 0, false, MV.wb, MV.we);        // Elesis, 1a classe, mao direita
struct Blade { int bone; float hand[3], tip[3]; };
inline Blade blade(int charId, int job, bool left, const float base[3], const float end[3], int bone = -1) {
    Blade b; b.bone = bone >= 0 ? bone : left ? 11 : 14; float o = charId + 20 * job < 26 ? 0.05f : 0.f, s = left ? -1.f : 1.f;
    b.hand[0] = -s * o; b.hand[1] = -o; b.hand[2] = 0;
    b.tip[0] = b.hand[0] + s * (end[0] - base[0]); b.tip[1] = b.hand[1] + end[1] - base[1]; b.tip[2] = end[2] - base[2]; return b;
}
// Leva um ponto do osso (matriz 3x4 por linhas) para x,y do modelo.
inline void bonePoint(const float* m, const float p[3], float out[2]) {
    out[0] = m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3]; out[1] = m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7]; }

// Uma fita por arma. Guarda 7 amostras (uma por tick de 1/55 s), mas so mostra o miolo: 3 ticks de movimento, sempre um tick
// atras da lamina. Entre amostras a curva passa pelos pontos (Catmull-Rom) em 3 partes, o que da 9 quadrilateros. O brilho
// cai em degraus de 17/255, de 255 na borda nova a 102 na velha. Mistura aditiva pura (ONE, ONE), sem usar alfa.
// A textura atravessa a lamina: u = 0 na ponta e u = 1 na mao; a linha (Slash.Index) escolhe a cor e nao varia ao longo da fita.
// Amostras gravadas com draw = false ficam pretas, ou seja, invisiveis: a fita comeca e termina suave sem regra extra.
//   static vis::Trail tr; tr.push(tip, hand, true);              // a cada tick, em coordenadas de mundo
//   tr.draw(slashTex, MV.slashRow, camX, camY, W, H); beginFlat();
struct Trail {
    enum { CAP = 7, SUB = 3, SKIP = 2, PAIRS = (CAP - 4) * SUB + 1 };
    float p[CAP][4]; bool on[CAP]; int n = 0;
    void reset() { n = 0; }
    void push(const float tip[2], const float hand[2], bool draw) {
        if (n == CAP) { memmove(p, p + 1, sizeof(p[0]) * (CAP - 1)); memmove(on, on + 1, sizeof(on[0]) * (CAP - 1)); n--; }
        p[n][0] = tip[0]; p[n][1] = tip[1]; p[n][2] = hand[0]; p[n][3] = hand[1]; on[n++] = draw; }
    // Fora do golpe: envelhece a fita com a ultima posicao, apagada; depois de sumir, nao custa nada.
    void idle(int ticks) { while (ticks-- > 0 && n) { float t[4]; memcpy(t, p[n - 1], sizeof t); push(t, t + 2, false); if (!any()) reset(); } }
    bool any() const { for (int i = 0; i < n; i++) if (on[i]) return true; return false; }
    // Monta a faixa em NDC; devolve o numero de vertices (0 = nada visivel). out precisa de PAIRS * 2 posicoes.
    int build(int row, float camX, float camY, float W, float H, Vtx* out) const {
        int pairs = n > 4 ? (n - 4) * SUB + 1 : 0, vis = 0; float v = row * 4 / 64.f + 0.02f;
        for (int k = 0; k < pairs; k++) { int s = SKIP + k / SUB; float t = (k % SUB) / float(SUB), t2 = t * t, t3 = t2 * t;
            float w0 = 0.5f * (2 * t2 - t - t3), w1 = 0.5f * (2 - 5 * t2 + 3 * t3), w2 = 0.5f * (t + 4 * t2 - 3 * t3), w3 = 0.5f * (t3 - t2);
            uint8_t c = on[s] ? uint8_t((SKIP * SUB + k) * 17) : 0; vis |= c;
            for (int e = 0; e < 2; e++) { const float *a = p[s - 1] + e * 2, *b = p[s] + e * 2, *d = p[s + 1] + e * 2, *f = t > 0 ? p[s + 2] + e * 2 : d;
                float x = w0 * a[0] + w1 * b[0] + w2 * d[0] + w3 * f[0], y = w0 * a[1] + w1 * b[1] + w2 * d[1] + w3 * f[1];
                Vtx& q = out[k * 2 + e]; q.x = 2 * (x - camX) / W - 1; q.y = 2 * (y - camY) / H - 1; q.u = float(e); q.v = v; q.r = q.g = q.b = q.a = c; } }
        return vis ? pairs * 2 : 0; }
    // Uma chamada de desenho. Deixa a mistura em SRC_ALPHA/ONE_MINUS_SRC_ALPHA; depois chame beginFlat().
    void draw(GLuint tex, int row, float camX, float camY, float W, float H) const {
        Vtx v[PAIRS * 2]; int c = build(row, camX, camY, W, H, v); if (!c || !tex) return;
        glBlendFunc(GL_ONE, GL_ONE); gl::strip(tex, v, c); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); }
};

// ---------------------------------------------------------------- 2b. imagem residual do corpo (StartAfterImage/EndAfterImage dos scripts)
// O corpo e desenhado numa textura que nunca e limpa: a cada tick o que ja estava la e multiplicado por 240/255 e o corpo entra por
// cima. A textura vai para a tela atras dos personagens. Depois do fim ela continua desbotando por 100 ticks e so entao e limpa.
// Como no original, o acumulo e em espaco de tela (nao acompanha a camera).
// Resolucao 320x240 [EST] (o original usa textura propria; metade da tela poupa a GPU do R36S).
//   static vis::AfterImage ai; ai.start(); ... ai.stop();
//   ai.update(ticks, [&]{ glUseProgram(pSkin); /* liga atributos 2 e 3 */ drawEnt(P); });   // antes do cenario
//   ai.draw();                                                                               // logo antes dos personagens
struct AfterImage {
    enum { FOREVER = 0x7fffffff, FADE_TICKS = 100, KEEP = 240 };
    GLuint fbo = 0, tex = 0, depth = 0; int w = 0, h = 0, left = 0, every = 0, wait = 0; bool dirty = true, bad = false;
    bool active() const { return left > 0; }
    void start(int interval = 0) { left = FOREVER; every = interval; wait = 0; }   // interval: ticks pulados entre copias
    void stop() { if (left == FOREVER) left = FADE_TICKS; }
    bool init(int tw = 320, int th = 240) {
        if (fbo) return true;
        if (bad) return false;
        GLint old = 0; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old); w = tw; h = th;
        glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);   // 8 bits por canal: com 4 bits o desbotamento trava antes de sumir
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glGenRenderbuffers(1, &depth); glBindRenderbuffer(GL_RENDERBUFFER, depth); glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, w, h);
        glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
        bad = glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE; glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)old);
        if (bad) { release(); bad = true; } return !bad; }
    void release() { if (fbo) glDeleteFramebuffers(1, &fbo); if (depth) glDeleteRenderbuffers(1, &depth); if (tex) glDeleteTextures(1, &tex); fbo = tex = depth = 0; dirty = true; }
    // ticks = quantos 1/55 s passaram. body() desenha o personagem com o estado que ele precisar (chamado no maximo uma vez).
    template <class F> void update(int ticks, F&& body) {
        if (left <= 0 || ticks <= 0 || !init()) return;
        int steps = 0; for (int i = 0; i < ticks && left > 0; i++) { if (wait < every) { wait++; continue; } wait = 0; steps++; if (left != FOREVER) left--; }
        if (!steps) return;
        tela::Raw rw; GLint old = 0, vp[4]; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &old); glGetIntegerv(GL_VIEWPORT, vp); GLboolean dt = glIsEnabled(GL_DEPTH_TEST);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, w, h); glDepthMask(GL_TRUE); glClearColor(0, 0, 0, 0);
        glClear(dirty || !left ? GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT : GL_DEPTH_BUFFER_BIT); dirty = !left;
        if (left) {
            static const Vtx q[4] = {{-1, -1, 0, 0, 255, 255, 255, 255}, {1, -1, 1, 0, 255, 255, 255, 255}, {-1, 1, 0, 1, 255, 255, 255, 255}, {1, 1, 1, 1, 255, 255, 255, 255}};
            float k = 1; for (int i = 0; i < steps; i++) k *= KEEP / 255.f;
            glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND); glBlendColor(0, 0, 0, k); glBlendFunc(GL_ZERO, GL_CONSTANT_ALPHA); gl::strip(0, q, 4);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); if (left == FOREVER) { glEnable(GL_DEPTH_TEST); body(); } }
        glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)old); glViewport(vp[0], vp[1], vp[2], vp[3]); if (dt) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST); }
    // Uma faixa de tela inteira; exige GL_DEPTH_TEST desligado. Depois chame beginFlat() ou religue o programa do modelo.
    void draw() const {
        if (left <= 0 || !fbo || dirty) return;
        static const Vtx q[4] = {{-1, -1, 0, 0, 255, 255, 255, 255}, {1, -1, 1, 0, 255, 255, 255, 255}, {-1, 1, 0, 1, 255, 255, 255, 255}, {1, 1, 1, 1, 255, 255, 255, 255}};
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); gl::strip(tex, q, 4); }
};
}  // namespace vis
