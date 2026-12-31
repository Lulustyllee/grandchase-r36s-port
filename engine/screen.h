// screen.h: o jogo sempre monta a imagem em 640x480 (W x H). Aqui ela vai para o tamanho real da tela, no R36S, em aparelhos maiores e no PC.
//   rapida: desenha 640x480 no canto da tela, copia e amplia no fim do quadro (o custo do 3D fica igual ao do R36S)
//   nitida: desenha direto no tamanho real, so convertendo as coordenadas (mais pesado)
// Em tela de 640x480 nada muda. Tela menor que 640x480 usa sempre o segundo caminho.
#pragma once
namespace tela {
enum { VW = 640, VH = 480 };
static bool sharp = false, fill = false;                        // menu do FN, gravados no binds.txt
static int dw = VW, dh = VH, ax = 0, ay = 0, aw = VW, ah = VH;   // tela real; lugar da imagem nela (pixels, y a partir de baixo)
static int cx = 0, cy = 0, cw = VW, ch = VH;                     // onde o quadro atual e desenhado
static float scale = 1; static bool copy = false, raw = false;   // scale: pixels reais por pixel do jogo, para assar as letras
struct Raw { bool old = raw; Raw() { raw = true; } ~Raw() { raw = old; } };   // dentro de um framebuffer proprio: sem conversao
static bool same() { return raw || (!cx && !cy && cw == VW && ch == VH); }
static int px(int v) { return cx + (int)floorf(v * (float)cw / VW + 0.5f); }
static int py(int v) { return cy + (int)floorf(v * (float)ch / VH + 0.5f); }
// encosta um recorte de atlas nos pixels reais: borda pela metade puxava uma linha da imagem vizinha
static void grid(float& x, float& y, float& w, float& h) {
    if (same()) return; const float kx = cw / (float)VW, ky = ch / (float)VH, x0 = roundf(x * kx) / kx, x1 = roundf((x + w) * kx) / kx, y0 = roundf(y * ky) / ky, y1 = roundf((y + h) * ky) / ky;
    if (x1 > x0) { x = x0; w = x1 - x0; } if (y1 > y0) { y = y0; h = y1 - y0; } }
static bool hasRes() { return dw > VW && dh > VH; }              // ha o que escolher em Resolucao
static bool hasFill() { return dw * VH != dh * VW; }             // a tela nao e 4:3
static float mouseX(int x) { return (x - ax) * 1024.f / aw; }    // ponteiro ou toque -> 1024x768
static float mouseY(int y) { return (y - (dh - ay - ah)) * 768.f / ah; }
static void testSize(int& w, int& h) { if (const char* s = getenv("GCTEST_TELA")) { int a, b; if (sscanf(s, "%dx%d", &a, &b) == 2) { w = a; h = b; } } }
static SDL_Window* window(Uint32 fl) { int w = VW, h = VH; testSize(w, h); return SDL_CreateWindow("gcgame", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, fl); }

static void viewport(GLint x, GLint y, GLsizei w, GLsizei h) { if (same()) glViewport(x, y, w, h); else glViewport(px(x), py(y), px(x + w) - px(x), py(y + h) - py(y)); }
static void scissor(GLint x, GLint y, GLsizei w, GLsizei h) { if (same()) glScissor(x, y, w, h); else glScissor(px(x), py(y), std::max(0, px(x + w) - px(x)), std::max(0, py(y + h) - py(y))); }
static void copyTex(GLenum t, GLint l, GLenum f, GLint x, GLint y, GLsizei w, GLsizei h, GLint b) { if (same()) glCopyTexImage2D(t, l, f, x, y, w, h, b); else glCopyTexImage2D(t, l, f, px(x), py(y), px(x + w) - px(x), py(y + h) - py(y), b); }
static void readPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void* out) {   // so as fotos de teste usam: devolve sempre no tamanho do jogo
    if (same()) { glReadPixels(x, y, w, h, f, t, out); return; } std::vector<uint32_t> a(cw * ch); glReadPixels(cx, cy, cw, ch, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) ((uint32_t*)out)[j * w + i] = a[std::min(ch - 1, (y + j) * ch / VH) * cw + std::min(cw - 1, (x + i) * cw / VW)]; }

// comeco de cada quadro: a tela pode ter mudado (janela do PC) ou a escolha no menu
static void begin(SDL_Window* w) {
    SDL_GL_GetDrawableSize(w, &dw, &dh); if (dw < 1 || dh < 1) { dw = VW; dh = VH; }
    aw = dw; ah = dh; if (!fill) { if (dw * VH > dh * VW) aw = dh * VW / VH; else ah = dw * VH / VW; } ax = (dw - aw) / 2; ay = (dh - ah) / 2;
    copy = !sharp && dw >= VW && dh >= VH && (dw > VW || dh > VH);
    if (copy) { cx = cy = 0; cw = VW; ch = VH; } else { cx = ax; cy = ay; cw = aw; ch = ah; }
    scale = !copy && ah > VH ? ah / (float)VH : 1; viewport(0, 0, VW, VH); }

static void stretch() {   // caminho rapido: o canto de 640x480 vira textura e cobre a area da imagem
    static GLuint tex = 0, pr = 0, vb = 0;
    if (!pr) { const char* v = "attribute vec2 p; varying vec2 t; void main(){ t=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }"; const char* f = "precision mediump float; uniform sampler2D s; varying vec2 t; void main(){ gl_FragColor=vec4(texture2D(s,t).rgb,1.0); }";
        pr = glCreateProgram(); GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER); glShaderSource(a, 1, &v, nullptr); glCompileShader(a); glShaderSource(b, 1, &f, nullptr); glCompileShader(b); glAttachShader(pr, a); glAttachShader(pr, b); glBindAttribLocation(pr, 7, "p"); glLinkProgram(pr);
        static const float q[] = {0, 0, 1, 0, 0, 1, 1, 1}; glGenBuffers(1, &vb); glBindBuffer(GL_ARRAY_BUFFER, vb); glBufferData(GL_ARRAY_BUFFER, sizeof q, q, GL_STATIC_DRAW);
        glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); for (GLenum k : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER}) glTexParameteri(GL_TEXTURE_2D, k, GL_LINEAR); for (GLenum k : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T}) glTexParameteri(GL_TEXTURE_2D, k, GL_CLAMP_TO_EDGE); }
    glBindTexture(GL_TEXTURE_2D, tex); glCopyTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 0, 0, VW, VH, 0);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glViewport(ax, ay, aw, ah); glUseProgram(pr); glBindBuffer(GL_ARRAY_BUFFER, vb); glEnableVertexAttribArray(7); glVertexAttribPointer(7, 2, GL_FLOAT, GL_FALSE, 0, nullptr); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); glDisableVertexAttribArray(7); }
static void bars() {   // caminho nitido em tela que nao e 4:3: o que passou da imagem fica preto
    glEnable(GL_SCISSOR_TEST); glClearColor(0, 0, 0, 1); auto b = [](int x, int y, int w, int h) { if (w > 0 && h > 0) { glScissor(x, y, w, h); glClear(GL_COLOR_BUFFER_BIT); } };
    b(0, 0, ax, dh); b(ax + aw, 0, dw - ax - aw, dh); b(0, 0, dw, ay); b(0, ay + ah, dw, dh - ay - ah); glDisable(GL_SCISSOR_TEST); }

// fim de cada quadro; devolve o estado grafico como estava
static void end(SDL_Window* w) {
    const bool bar = !copy && (aw < dw || ah < dh);
    if (copy || bar) {
        GLint op, ot, ob, oa; glGetIntegerv(GL_ACTIVE_TEXTURE, &oa); glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_CURRENT_PROGRAM, &op); glGetIntegerv(GL_TEXTURE_BINDING_2D, &ot); glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &ob);
        const GLenum caps[4] = {GL_BLEND, GL_DEPTH_TEST, GL_SCISSOR_TEST, GL_CULL_FACE}; bool on[4]; for (int i = 0; i < 4; i++) { on[i] = glIsEnabled(caps[i]); glDisable(caps[i]); }
        if (copy) stretch(); else bars();
        for (int i = 0; i < 4; i++) if (on[i]) glEnable(caps[i]); glUseProgram(op); glBindTexture(GL_TEXTURE_2D, ot); glBindBuffer(GL_ARRAY_BUFFER, ob); glActiveTexture(oa); }
    if (const char* fs = getenv("GCTEST_FULLSHOT")) {   // teste: foto da tela inteira, como o aparelho mostra
        static int n = 0, k = 0; static const int ev = getenv("GCTEST_FULLEVERY") ? atoi(getenv("GCTEST_FULLEVERY")) : 200;
        if (++n % ev == 0 && k < 12) { std::vector<uint8_t> a(dw * dh * 4); glReadPixels(0, 0, dw, dh, GL_RGBA, GL_UNSIGNED_BYTE, a.data()); char fn[300]; snprintf(fn, sizeof fn, "%s_%02d.ppm", fs, k++);
            if (FILE* o = fopen(fn, "wb")) { fprintf(o, "P6\n%d %d\n255\n", dw, dh); for (int j = dh - 1; j >= 0; j--) for (int i = 0; i < dw; i++) fwrite(&a[(j * dw + i) * 4], 1, 3, o); fclose(o); } } }
    SDL_GL_SwapWindow(w); begin(w); }
}
// daqui em diante o jogo fala em 640x480
#undef glViewport
#undef glScissor
#undef glCopyTexImage2D
#undef glReadPixels
#define glViewport tela::viewport
#define glScissor tela::scissor
#define glCopyTexImage2D tela::copyTex
#define glReadPixels tela::readPixels
