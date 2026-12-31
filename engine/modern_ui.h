// modern_ui.h - telas no estilo do jogo atual (referencia: video do usuario), desenhadas para 640x480 e controle.
// Incluido em gcgame.cpp logo antes de runScreen: usa os dados e funcoes de la. Arte: converted/ui2 (tools/ui2_export.py).
// Coordenadas em pixels, y para baixo. Contrato: owns(nome) + run(win, nome, log) -> "back" | "exit" | nome da proxima tela.
#pragma once
static std::function<void(int, float, float, float, float, float)> gDrawPet;   // (pet, x, y, w, h, tempo) em pixels, y para baixo
#include "uifx.h"   // [menus]
namespace nui {
struct Col { float r, g, b; };
static Col hx(int h) { return {(h >> 16 & 255) / 255.f, (h >> 8 & 255) / 255.f, (h & 255) / 255.f}; }
static const Col WHITE = hx(0xffffff), SOFT = hx(0xc3cae0), DIM = hx(0x7d86a6), GOLD = hx(0xffd75e), CYAN = hx(0x5fd3f2), GREEN = hx(0x7be87b), RED = hx(0xff7a6e), LILAC = hx(0xb7b9ff);

// ---- paineis: textura gerada no tamanho exato (canto arredondado, degrade vertical, borda), guardada por tamanho e estilo
struct Style { int top, bot, edge, rad; float a; };
enum { WIN, HEAD, INSET, TABON, TABOFF, GOLDB, INDIGO, GREY, CELL, ROW, ROWON, TIP, TILE, PILL, PURPLE, SLOT, LIGHT, NAVY, STAT, BLUE, REDT, TEAL, DOLL, LCELL, LCELL2, GEAR, VPC, CARD, CARDON,
       GR0, GR1, GR2, GR3, FRM, LIST, HDR, BODY, CRD, CRDON, PRC, BSKY, BPUR, BSTL, BAREA, RING, STEELD, NODE };   // cores medidas no video
static const Style ST[] = {
    {0x39426a, 0x232a44, 0x5b679a, 7, 1}, {0x3d466f, 0x2c3454, 0x4d5886, 4, 1}, {0x14172a, 0x171b2e, 0x3a4468, 4, 0.97f}, {0x9aa2f6, 0x646cc9, 0xb9c0ff, 4, 1},
    {0x4b5478, 0x3a4262, 0x566089, 4, 1}, {0xf7d768, 0xc08a1e, 0xfff0a8, 5, 1}, {0x8d95f0, 0x5c64c0, 0xb4baff, 5, 1}, {0x5c6584, 0x424a66, 0x76809f, 5, 1},
    {0x3a425f, 0x2b3149, 0x525d85, 3, 1}, {0x272d45, 0x20263b, 0x343d5c, 3, 1}, {0x3d4677, 0x2f3761, 0x98a1f5, 3, 1}, {0x2b3350, 0x1a1f33, 0x7f8bc4, 5, 0.97f},
    {0x4a5878, 0x26304a, 0x6f82ab, 6, 1}, {0x0c0f1b, 0x0c0f1b, 0x2a3250, 10, 0.9f}, {0xb79ae6, 0x9a78d6, 0xe8f0ea, 7, 1}, {0x1a2034, 0x262e48, 0x46507a, 3, 1},
    {0xeef1f8, 0xd3dae8, 0x8f9bb5, 5, 1}, {0x2c3d59, 0x1d2a40, 0x4a6087, 4, 1}, {0x6d7da6, 0x586890, 0x8796bb, 4, 1}, {0x3fa9ec, 0x1d74c0, 0x9ad6ff, 4, 1}, {0xe23a3a, 0x9c1220, 0xff8f8f, 4, 1}, {0x2f9d93, 0x1c736b, 0x79d3ca, 4, 1}, {0xf6f8fc, 0xb9c5dc, 0xa3b0ca, 5, 1},
    {0xb7c2d8, 0xa9b5ce, 0xd3dbea, 3, 1}, {0x8d9ab6, 0x7886a5, 0xc3cde0, 3, 1}, {0xb98fd8, 0x8f63b8, 0xdcc0f0, 3, 1}, {0xd8a56a, 0xb07c42, 0xf0cfa0, 3, 1}, {0x31486b, 0x22344f, 0x4a6690, 3, 1}, {0x46669a, 0x2f4a75, 0x8fb4ee, 3, 1},
    {0xa2a3a6, 0x828386, 0xc9cace, 3, 1}, {0x7392c6, 0x5a7ab2, 0xa9c0ea, 3, 1}, {0xcf9d73, 0xb6825a, 0xebc7a2, 3, 1}, {0x9158c0, 0x7640a4, 0xc296e8, 3, 1}, {0xbdc9db, 0xb3c1d6, 0xeef3fa, 5, 1}, {0x1a283e, 0x101a2b, 0x2f4260, 3, 1}, {0x23334c, 0x1a283d, 0x0f1a2a, 3, 1}, {0x5c6c94, 0x52628a, 0x7f90b8, 3, 1},
    {0x304963, 0x203346, 0x3d5a78, 3, 1}, {0x3f689a, 0x2b4a72, 0x9cc4ff, 3, 1}, {0x18263a, 0x1c2d43, 0x324a68, 2, 1}, {0x4dd6fc, 0x0c85e0, 0x9beaff, 4, 1}, {0xb85cf0, 0x7a2cc0, 0xd9a4ff, 3, 1}, {0x7ba7c6, 0x4f7ca2, 0x1d2d42, 3, 1}, {0x2d3a4d, 0x273346, 0x1a263a, 4, 1}, {0xffd23c, 0xd08a14, 0x7a4a08, 9, 1}, {0x47597a, 0x33425e, 0x1a263a, 3, 1}, {0x2a3568, 0x1e2650, 0x5a66b0, 2, 1}};
static GLuint panelTex(int w, int h, int st) {
    static std::map<long, GLuint> cache; static float S = 1; if (S != tela::scale) { for (auto& c : cache) glDeleteTextures(1, &c.second); cache.clear(); S = tela::scale; }   // moldura assada na escala real
    const int vw = w, vh = h;
    long key = ((long)st << 24) | (w << 12) | h;
    auto it = cache.find(key); if (it != cache.end()) return it->second;
    const Style& s = ST[st]; Col t = hx(s.top), b = hx(s.bot), e = hx(s.edge);
    w = std::max(1, (int)roundf(vw * S)); h = std::max(1, (int)roundf(vh * S)); std::vector<uint8_t> px((size_t)w * h * 4); float R = fminf(s.rad, fminf(vw, vh) / 2.f);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float fx = (x + 0.5f) * vw / w, fy = (y + 0.5f) * vh / h, dx = fmaxf(fmaxf(R - fx, fx - (vw - R)), 0), dy = fmaxf(fmaxf(R - fy, fy - (vh - R)), 0), d = R - sqrtf(dx * dx + dy * dy);
        if (dx <= 0 || dy <= 0) d = fminf(fminf(fx, vw - fx), fminf(fy, vh - fy));
        float cov = fmaxf(0, fminf(1, d * S + 0.5f)), k = fy / vh, ed = fmaxf(0, fminf(1, 1.6f - d));
        float c[3] = {t.r + (b.r - t.r) * k, t.g + (b.g - t.g) * k, t.b + (b.b - t.b) * k}, q[3] = {e.r, e.g, e.b};
        if (d > 1.5f && d < 2.6f && fy < vh / 2.f) for (float& v : c) v = fminf(1, v + 0.05f);
        uint8_t* o = &px[(size_t(y) * w + x) * 4];
        for (int i = 0; i < 3; i++) o[i] = (uint8_t)(255 * (c[i] + (q[i] - c[i]) * ed * 0.85f));
        o[3] = (uint8_t)(255 * cov * s.a);
    }
    GLuint id; glGenTextures(1, &id); glBindTexture(GL_TEXTURE_2D, id);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    return cache[key] = id;
}
static void panel(float x, float y, float w, float h, int st) {
    x = roundf(x); y = roundf(y); int iw = (int)w, ih = (int)h;
    quadUV(panelTex(iw, ih, st), x, H - y - ih, iw, ih, 0, 0, 1, 1);
}
static void box(float x, float y, float w, float h, Col c, float a = 1) { rect(x, H - y - h, w, h, c.r, c.g, c.b, a); }
static void frame(float x, float y, float w, float h, Col c, float t = 2) { box(x, y, w, t, c); box(x, y + h - t, w, t, c); box(x, y, t, h, c); box(x + w - t, y, t, h, c); }
// ---- fonte: cada tamanho e assado na escala exata (nitido); ui/font2.ttf = Roboto-Bold do depot, senao a fonte padrao
struct FontSz { stbtt_bakedchar c[224]; GLuint tex = 0; float w = 256, k = 1, s = 1; };   // s: pixels reais por pixel do jogo (screen.h)
static FontSz& fontOf(float px) {
    static std::map<int, FontSz> m; static std::vector<unsigned char> d; int z = std::max(8, std::min(48, (int)roundf(px))); FontSz& f = m[z]; if (f.tex && f.s == tela::scale) return f; if (f.tex) { glDeleteTextures(1, &f.tex); f.tex = 0; } f.s = tela::scale;
    if (d.empty()) { d = readFile(gRoot + "/ui/font2.ttf"); if (d.empty()) d = readFile(gRoot + "/ui/font.ttf"); }
    int n = z <= 15 ? 256 : 512; std::vector<unsigned char> a, la; if (d.empty()) memset(f.c, 0, sizeof f.c);
    while (true) { a.assign(n * n, 0); if (d.empty() || stbtt_BakeFontBitmap(d.data(), 0, z * 0.98f * f.s, a.data(), n, n, 32, 224, f.c) > 0 || f.s <= 1 || n >= 2048) break; n *= 2; } la.assign(a.size() * 2, 0); f.w = (float)n;
    for (int i = 0; i < n * n; i++) { la[i * 2] = 255; la[i * 2 + 1] = (unsigned char)std::min(255.f, powf(a[i] / 255.f, 0.8f) * 255); }
    glGenTextures(1, &f.tex); glBindTexture(GL_TEXTURE_2D, f.tex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, n, n, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, la.data()); return f; }
static float textWidth(const std::string& s, float px) { FontSz& f = fontOf(px); float w = 0; for (size_t i = 0; i < s.size();) { unsigned c = nextCh(s, i); if (c >= 32) w += f.c[c - 32].xadvance; } return w * (px > 48 ? px / 48 : 1) / f.s; }
static std::string fit(std::string s, float px, float w) { if (w <= 0 || textWidth(s, px) <= w) return s; while (!s.empty() && textWidth(s + "..", px) > w) popCh(s); return s + ".."; }
static float text(const std::string& s0, float x, float y, float px, Col c = WHITE, int al = 0, float mw = 0) {   // y = topo; al 0 esq, 1 centro, 2 dir
    std::string s = fit(s0, px, mw); float w = textWidth(s, px), k = px > 48 ? px / 48 : 1; FontSz& f = fontOf(px); const float S = f.s; x = roundf((al == 1 ? x - w / 2 : al == 2 ? x - w : x) * S); y = roundf((H - y - px * 0.82f) * S); glUniform4f(fTint, c.r, c.g, c.b, 1); glBindTexture(GL_TEXTURE_2D, f.tex);
    for (size_t i = 0; i < s.size();) { unsigned ch = nextCh(s, i); if (ch < 32) continue; const stbtt_bakedchar& q = f.c[ch - 32]; float gw = (q.x1 - q.x0) * k, gh = (q.y1 - q.y0) * k;
        if (gw > 0) { float m[16] = {2 * gw / (W * S), 0, 0, 0, 0, 2 * gh / (H * S), 0, 0, 0, 0, 1, 0, 2 * (roundf(x) + roundf(q.xoff * k)) / (W * S) - 1, 2 * (y - (roundf(q.yoff * k) + gh)) / (H * S) - 1, 0.99f, 1}; glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, q.x0 / f.w, q.y0 / f.w, (q.x1 - q.x0) / f.w, (q.y1 - q.y0) / f.w); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
        x += q.xadvance * k; }
    return w; }
static float para(const std::string& s, float x, float y, float w, float px, Col c, int maxL = 9) {   // quebra de linha; devolve o novo y
    std::string l; size_t i = 0; int n = 0;
    auto put = [&] { if (!l.empty() && n < maxL) { text(l, x, y, px, c, 0, w); y += px + 3; n++; } l.clear(); };
    while (i < s.size()) {
        size_t j = s.find_first_of(" \n", i); if (j == std::string::npos) j = s.size();
        std::string q = s.substr(i, j - i);
        if (!l.empty() && textWidth(l + " " + q, px) > w) put();
        l += (l.empty() ? "" : " ") + q;
        if (j < s.size() && s[j] == '\n') put();
        i = j + 1; }
    put(); return y; }
static Tex art(const std::string& n) { static std::map<std::string, Tex> m; auto it = m.find(n); if (it != m.end()) return it->second; std::string p = gRoot + "/ui2/" + n + ".tex"; Tex t; if (!exists(p)) p = gRoot + "/modos/art/" + n + ".tex";   /* [modos] */ if (exists(p)) t = loadTex(p); return m[n] = t; }
static bool img(const Tex& t, float x, float y, float w, float h, float lum = 1, float a = 1) { if (!t.id) return false; quad(t.id, x, H - y - h, w, h, lum, lum, lum, a); return true; }
static bool imgFit(const Tex& t, float x, float y, float w, float h, float lum = 1) { if (!t.id) return false; float k = fminf(w / t.w, h / t.h); return img(t, x + (w - t.w * k) / 2, y + (h - t.h * k) / 2, t.w * k, t.h * k, lum); }
static void icon(int id, float x, float y, float s, float lum = 1) { float z = s * 2; drawIcon(id, (x + s / 2) * 1.6f - z / 2, (y + s / 2) * 1.6f - z / 2, z, z); beginFlat(); if (lum < 1) box(x, y, s, s, hx(0x1a2034), 1 - lum); }
static void face(int c, float x, float y, float s, float lum = 1) {
    auto sc = screens.find("selecao_personagem"); if (sc == screens.end()) return; std::string n = "char" + std::to_string(c);
    for (auto& p : sc->second.parts) if (p.btn == n && p.has[0]) {
        const Tex& t = p.t[0]; quadUV(t.id, x, H - y - s, s, s, p.uv[0][0] / t.w, p.uv[0][1] / t.h, p.uv[0][2] / t.w, p.uv[0][3] / t.h);
        if (lum < 1) box(x, y, s, s, hx(0x0a0d18), 1 - lum); return; } }
static void clip(float x, float y, float w, float h) { glEnable(GL_SCISSOR_TEST); glScissor((int)x, (int)(H - y - h), (int)w, (int)h); }
static void unclip() { glDisable(GL_SCISSOR_TEST); }
static void bar(float x, float y, float w, float h, float f, Col c, const std::string& t = "") {
    box(x, y, w, h, hx(0x54628c)); box(x + 1, y + 1, w - 2, h - 2, hx(0x141a2e)); f = fmaxf(0, fminf(1, f));
    box(x + 1, y + 1, (w - 2) * f, h - 2, c); box(x + 1, y + 1, (w - 2) * f, (h - 2) * 0.4f, WHITE, 0.22f);
    if (!t.empty()) text(t, x + w / 2, y + (h - 11) / 2, 11, WHITE, 1); }

// ---- interacao: areas clicaveis do quadro (cursor do analogico direito / mouse)
struct Hot { float x, y, w, h; int id; }; static std::vector<Hot> hots;
static void hot(float x, float y, float w, float h, int id) { hots.push_back({x, y, w, h, id}); }
enum { ID_TAB = 10000, ID_SUB = 11000, ID_BTN = 12000, ID_X = 13000, ID_BAR = 14000, ID_TIPB = 13001 };
static void button(const std::string& t, float x, float y, float w, float h, int st, int id, bool on = true) {
    panel(x, y, w, h, on ? st : GREY); text(t, x + w / 2, y + (h - 13) / 2, 13, !on ? DIM : st == GOLDB ? hx(0x3a2500) : WHITE, 1, w - 8); hot(x, y, w, h, id); }
static void tabs(const std::vector<std::string>& n, int cur, float x, float y, float w, float h = 26) {
    float k = w / n.size();
    for (size_t i = 0; i < n.size(); i++) { bool on = (int)i == cur; panel(x + k * i, y, k - 2, h, on ? TABON : TABOFF); text(n[i], x + k * i + k / 2 - 1, y + (h - 13) / 2, 13, on ? WHITE : hx(0xa5adc9), 1, k - 8); hot(x + k * i, y, k - 2, h, ID_TAB + (int)i); } }
static void subtabs(const std::vector<std::string>& n, int cur, float x, float y, float w) {
    float k = w / n.size();
    for (size_t i = 0; i < n.size(); i++) { bool on = (int)i == cur; text(n[i], x + k * i + k / 2, y + 4, 12, on ? LILAC : DIM, 1, k - 4); if (on) box(x + k * i + 6, y + 20, k - 12, 2, hx(0x8d95f0)); hot(x + k * i, y, k, 22, ID_SUB + (int)i); }
    box(x, y + 22, w, 1, hx(0x3a4468)); }
static void window(const std::string& title, float x = 4, float y = 3, float w = 632, float h = 474) {
    panel(x, y, w, h, WIN); text(title, x + w / 2, y + 8, 18, WHITE, 1); panel(x + w - 28, y + 6, 22, 22, CELL); text("X", x + w - 17, y + 10, 14, SOFT, 1); hot(x + w - 28, y + 6, 22, 22, ID_X); }
static std::string K(int b) { return actLabel(b); }
// [telas] caixa de status do item: a tela pergunta tipOn() ao desenhar; B_TIP abre e fecha em qualquer uma delas (run()). A dica do botao entra sozinha em hints() e gameTop().
static bool tipAsk = false, tipHas = false; static bool tipOn() { tipAsk = true; return gTipOn; }
static std::string tipHint(std::string s) { if (!tipHas) return s; std::string q = K(B_TIP) + (gTipOn ? ": fechar status   " : ": status   "); size_t p = s.rfind(K(B_BACK) + ": voltar"); if (p == std::string::npos) return s + "   " + q; return s.insert(p, q); }
static void hints(const std::string& s, float x = 340, float y = 456, float w = 440) { std::string q = padHint(tipHint(s), false); /* [telas] */ float px = 12; while (px > 10 && textWidth(q, px) > w) px -= 1; text(q, x, y, px, hx(0x9aa5c8), 1, w); }
static void pill(const std::string& s, float x, float y, float w = 96) { panel(x, y, w, 20, PILL); text(s, x + w / 2, y + 4, 12, WHITE, 1); }
static void scrollbar(float x, float y, float h, float scr, float view, float total) { box(x, y, 9, h, hx(0x1b2038)); if (total <= view + 1) return; float k = fmaxf(18, h * view / total), p = (h - k) * scr / (total - view); panel(x, y + p, 9, (int)k, CELL); }

// ---- grade rolavel
struct Grid {
    int n = 0, cols = 1, sel = 0; float x = 0, y = 0, w = 0, h = 0, cw = 0, ch = 0, scr = 0, tgt = 0;
    void set(int cnt, int c, float X, float Y, float W_, float H_, float ch_) { n = cnt; cols = c; x = X; y = Y; w = W_; h = H_; ch = ch_; cw = w / c; sel = std::max(0, std::min(sel, n - 1)); }
    float total() const { return ((n + cols - 1) / cols) * ch; }
    bool key(MenuIn& in) {
        int o = sel; if (!n) return false;
        if (in.left && sel % cols) sel--;
        if (in.right && sel % cols < cols - 1 && sel + 1 < n) sel++;
        if (in.up && sel >= cols) sel -= cols;
        if (in.down) { if (sel + cols < n) sel += cols; else if (sel / cols < (n - 1) / cols) sel = n - 1; }
        int pg = std::max(1, (int)(h / ch)) * cols;
        if (in.l2) sel = std::max(sel % cols, sel - pg);
        if (in.r2) sel = std::min(n - 1, sel + pg);
        if (sel != o) sfx("ui_move"); return sel != o; }
    void ease(float dt) {
        float row = (sel / cols) * ch, want = fmaxf(row + ch - h, fminf(row, tgt)); want = fmaxf(0, fminf(want, fmaxf(0, total() - h)));
        tgt = want; scr += (want - scr) * fminf(1, dt * 14); if (fabsf(want - scr) < 0.5f) scr = want; }
    template <class F> void draw(F f) {
        clip(x - 3, y, w + 6, h);
        for (int i = std::max(0, (int)(scr / ch) * cols); i < n; i++) {
            float X = x + (i % cols) * cw, Y = roundf(y + (i / cols) * ch - scr); if (Y >= y + h) break; f(i, X, Y, i == sel);
            float y0 = fmaxf(Y, y), y1 = fminf(Y + ch, y + h); if (y1 > y0) hot(X, y0, cw, y1 - y0, i); }
        unclip(); scrollbar(x + w + 5, y, h, scr, h, total()); }
    float cellX() const { return x + (sel % cols) * cw; } float cellY() const { return y + (sel / cols) * ch - scr; }
};

struct Screen {
    std::string res; float t = 0; bool dim = true;
    virtual ~Screen() {} virtual std::string autoRes() { return "back"; } virtual void enter(const std::string&) {} virtual void key(MenuIn& in) = 0; virtual bool rclick() { return false; }   /* START; false = mesma acao do confirmar */ virtual void hover(int) {} virtual void click(int) {} virtual void tick(float) {} virtual void draw() = 0; };

// ---- caixa de detalhes do item sob o foco, do lado oposto da coluna selecionada
static float tipFx = -1, tipFy = 0, tipX = 0, tipH = 0;   // [menus] posicao forcada e medida da ultima caixa
static float tipY = 0; static int tipIcon = 0;   // item cujo icone substitui a figura da proxima caixa
struct TipLine { std::string s; Col c; float px; };
static void tip(float ax, float ay, float aw, const std::string& title, Col tc, const Tex& pic, const std::string& kind, const std::vector<TipLine>& L) {
    float w = 214, h = 92, x = ax + aw + 6;
    for (auto& l : L) { float ln = 1, cw = 0; std::string wd, s = l.s; size_t i = 0;
        while (i < s.size()) { size_t j = s.find_first_of(" \n", i); if (j == std::string::npos) j = s.size(); float ww = textWidth(s.substr(i, j - i) + " ", l.px); if (cw + ww > w - 20 && cw > 0) { ln++; cw = 0; } cw += ww; if (j < s.size() && s[j] == '\n') { ln++; cw = 0; } i = j + 1; }
        h += ln * (l.px + 3) + 3; }
    if (x + w > 632) x = ax - w - 6;
    if (x < 4) x = 632 - w;
    float y = tipY = fmaxf(8, fminf(ay, 448 - h)); if (tipFx >= 0) { x = tipFx; y = tipY = fmaxf(8, fminf(tipFy, 448 - h)); tipFx = -1; } tipX = x; tipH = h; /* [menus] */ panel(x, y, w, h, TIP); text(title, x + w / 2, y + 9, 14, tc, 1, w - 16); box(x + 6, y + 29, w - 12, 1, hx(0x4d5886)); panel(x + 10, y + 35, 48, 48, SLOT);
    if (pic.id) imgFit(pic, x + 12, y + 37, 44, 44); else if (tipIcon) icon(tipIcon, x + 14, y + 39, 40);
    tipIcon = 0;
    para(kind, x + 66, y + 38, w - 74, 12, SOFT, 3); float yy = y + 89; for (auto& l : L) yy = para(l.s, x + 10, yy, w - 20, l.px, l.c) + 3; }

static std::string effText(const std::vector<gcsys::Effect>& e, bool item = false) {   // item: tabelas de item ja vem em pontos percentuais
    static const std::map<std::string, const char*> N = {{"ATTACK", "Ataque"}, {"ATK_POINT", "Ataque"}, {"ABILITY_ATK", "Ataque"}, {"DEFENCE", "Defesa"}, {"DEF_POINT", "Defesa"}, {"ABILITY_DEF", "Defesa"},
        {"VITALITY", "Vitalidade"}, {"HP_POINT", "Vitalidade"}, {"ABILITY_HP", "Vitalidade"}, {"SKILL_ATTACK", "Ataque Especial"}, {"SPECIAL_ATK_POINT", "Ataque Especial"}, {"ABILITY_SPECIAL_ATK", "Ataque Especial"},
        {"SKILL_DEFENCE", "Defesa Especial"}, {"SPECIAL_DEF_POINT", "Defesa Especial"}, {"ABILITY_SPECIAL_DEF", "Defesa Especial"}, {"CRITICAL_ATTACK", "Acerto Crítico"}, {"ABILITY_CRITICAL_ATTACK_RATE", "Acerto Crítico"},
        {"ABILITY_CRITICAL_DAMAGE_UP", "Dano Crítico"}, {"ABILITY_CRITICAL_DAMAGE_RESIST", "Resistência a Crítico"}, {"MP_RECOVERY", "Recuperação de MP"}, {"ABILITY_MP_RECOVERY_RATE", "Recuperação de MP"},
        {"HP_RECOVERY", "Recuperação de HP"}, {"ABILITY_HP_RECOVERY_RATE", "Recuperação de HP"}, {"ABILITY_AREA_RESISTANCE", "Antimagia"}, {"ABILITY_COUNTER_DEF", "Defesa de Contra-ataque"},
        {"ABILITY_DARK_DAMAGE_ATK_POINT", "Dano Sombrio"}, {"ABILITY_GP_RATE", "Ganho de GP"},
        {"CRITICAL_ATTACK_RATE", "Acerto Crítico"}, {"HP_RECOVERY_RATE", "Recuperação de HP"}, {"MP_RECOVERY_RATE", "Recuperação de MP"}, {"COUNTER_DEF", "Defesa de Contra-ataque"}, {"HP_DRAIN_RATE", "Absorção de HP"}, {"MP_DRAIN_RATE", "Absorção de MP"},
        {"EXP_ADDITIONAL_OBTAIN_RATE", "EXP adicional"}, {"GP_ADDITIONAL_OBTAIN_RATE", "GP adicional"}, {"ARENA_ABSENCE_TIME", "Tempo de invencibilidade"}, {"AREA_RESISTANCE", "Antimagia"}, {"CRITICAL_DAMAGE_UP", "Dano Crítico"}, {"ALL_STAT_POINT", "Todos os atributos"},
        {"ATTACK_PERCENT", "Ataque (%)"}, {"DEFENCE_PERCENT", "Defesa (%)"}, {"HP_PERCENT", "Vitalidade (%)"}, {"ROLLING", "Rolamento"}, {"LEVEL_DOWN", "Redução de nível"}, {"GP_BONUS", "Ganho de GP"}, {"EXP_BONUS", "Ganho de EXP"}, {"DARK_DAMAGE_ATTACK_POINT", "Dano Sombrio"}, {"AUTO_HP_RECOVERY", "Recuperação automática de HP"}, {"ANTI_DEBUFF", "Resistência a efeitos negativos"}, {"ARENA_TIME", "Tempo de invencibilidade"}, {"FAST_HP_RECOVERY_DURING_LIMIT_TIME", "Recuperação rápida de HP"}};
    std::string o;
    for (auto& x : e) { auto n = N.find(x.attr); char v[32]; bool pc = x.value < 1.5f && x.attr != "ATTACK" && x.attr != "DEFENCE" && x.attr != "VITALITY"; static const std::set<std::string> PC = {"CRITICAL_ATTACK", "CRITICAL_DAMAGE_UP", "HP_RECOVERY", "MP_RECOVERY", "GP_BONUS", "EXP_BONUS", "AUTO_HP_RECOVERY", "ANTI_DEBUFF", "ARENA_TIME"}; if (item) snprintf(v, sizeof v, PC.count(x.attr) ? " + %.4g%%" : " + %.4g", x.value); else snprintf(v, sizeof v, pc ? " + %.4g%%" : " + %.4g", pc ? x.value * 100 : x.value);
        o += (o.empty() ? "" : "\n") + (n == N.end() ? pretty(x.attr) : std::string(n->second)) + v; }
    return o; }
static int invCount(int id) { return (int)std::count(inventory.begin(), inventory.end(), id); }
static std::string itemName(int id);
static std::string lockText(const std::string& m, bool ok) { int h = itemlock::hit; itemlock::hit = 0; return h && !ok ? itemName(h) + " está trancado: destranque no inventário com " + K(B_LOCK) : m; }   // [telas]
static void say(const std::string& m, bool ok) { toast(lockText(m, ok)); /* [telas] */ sfx(ok ? "ui_ok" : "ui_err", "ui_back"); }   // [menus]
static std::string S_(long v) { return std::to_string(v); }
static std::string itemName(int id) { auto i = itemDb.find(id); std::string n = i == itemDb.end() ? "Item " + S_(id) : pretty(i->second.name); size_t p; while ((p = n.find("(Avito)")) != std::string::npos) n.erase(p, 7); if ((p = n.find("(Level ")) != std::string::npos) n.replace(p, 7, "(Nv. "); return n; }

#include "itens3_ui.h"   // [itens]
#include "ui_kit.h"

// ======================================================================== Colecao (cartas, emotes, titulos, mascotes)
struct Emo { int id; std::string name; }; static std::vector<Emo> emos;
static void emoteFrame(int id, float x, float y, float s, float t) { Tex a = art("emo" + S_(id)); if (!a.id) return; int k = int(t * 4) % 4; quadUV(a.id, x, H - y - s, s, s, (k % 2) * 0.5f, (k / 2) * 0.5f, 0.5f, 0.5f); }   // folha 2x2
struct Collection : Screen {
    int tab = 0, filt = 0, nReg = 0, nShow = 0; Grid g[4]; std::vector<int> cards, titles, pets;
    static bool ownPet(int item) { return invCount(item) > 0; }
    static bool ownT(int id) { return gSys.st.titles.count(id) > 0; }
    void build() {
        auto& S = gSys; S.noteCards(inventory); cards.clear(); titles.clear(); pets.clear(); nReg = nShow = 0;
        for (auto& kv : S.cards) if (kv.second.show) { bool r = S.st.cardSeen.count(kv.first) > 0; nReg += r; nShow++; if (filt == 0 || (filt == 1 && r) || (filt == 2 && !r) || (filt >= 3 && kv.second.tier == filt - 3)) cards.push_back(kv.first); }
        for (auto& kv : S.titles) if (art("title" + S_(kv.first)).id) titles.push_back(kv.first);
        std::stable_sort(titles.begin(), titles.end(), [](int a, int b) { return ownT(a) > ownT(b); });
        for (auto& kv : petByItem) pets.push_back(kv.first);
        std::stable_sort(pets.begin(), pets.end(), [](int a, int b) { return ownPet(a) > ownPet(b); });
        if (emos.empty()) if (FILE* f = fopen((gRoot + "/ui2/emotes.txt").c_str(), "r")) { char l[512], n[128]; int id; while (fgets(l, sizeof l, f)) if (sscanf(l, "emote %d %127s", &id, n) == 2) emos.push_back({id, n}); fclose(f); } }
    void enter(const std::string& n) override { tab = n == "colecao_titulo" ? 2 : n == "colecao_pet" ? 3 : n == "colecao" ? tab : 0; build(); if (tab == 3 && activePet) for (size_t i = 0; i < pets.size(); i++) if (petByItem[pets[i]] == activePet) g[3].sel = (int)i; }
    void layout() { g[0].set((int)cards.size(), 5, 14, 96, 602, 348, 174); g[1].set((int)emos.size(), 7, 14, 96, 602, 348, 87); g[2].set((int)titles.size(), 6, 14, 96, 602, 348, 101); g[3].set((int)pets.size(), 4, 206, 76, 410, 368, 122); }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { tab = (tab + (in.r1 ? 1 : 3)) % 4; sfx("ui_move"); return; }
        g[tab].key(in);
        if (in.x && tab == 0) { filt = (filt + 1) % 7; g[0].sel = 0; build(); sfx("ui_move"); }
        if (in.alt && tab == 0) { res = "cartas_fusao"; sfx("ui_ok"); }
        if (in.ok) act(); }
    void act() {
        auto& S = gSys; Grid& G = g[tab]; if (!G.n) return;
        if (tab == 0) { bool r = S.st.cardSeen.count(cards[G.sel]) > 0; say(r ? "Carta registrada na coleção" : "Você ainda não tem esta carta: ela cai dos monstros", r); }
        else if (tab == 1) { gEmote = gEmote == emos[G.sel].id ? 0 : emos[G.sel].id; say(gEmote ? "Emote escolhido" : "Emote removido", true); saveGame(); }
        else if (tab == 2) {
            int id = titles[G.sel]; gcsys::Result r; int cost = (int)S.est("title_points"); std::string msg;
            if (ownT(id)) { bool off = S.st.equippedTitle == id; r = S.equipTitle(off ? -1 : id); msg = off ? "Título removido" : "Título equipado"; }
            else if (S.st.points < cost) { say("Faltam pontos: custa " + dots(cost) + ", você tem " + dots((long)S.st.points), false); return; }
            else { r = S.unlockTitle(id); if (r.ok) S.st.points -= cost; msg = r.ok ? "Título registrado" : "Registre antes o título anterior"; }
            say(msg, r.ok); saveGame(); build(); for (size_t i = 0; i < titles.size(); i++) if (titles[i] == id) G.sel = (int)i; }
        else { int it = pets[G.sel]; if (!ownPet(it)) { say("Mascote à venda na Loja VP", false); return; } int p = petByItem[it]; activePet = activePet == p ? 0 : p; say(activePet ? "Mascote ativo" : "Mascote guardado", true); saveGame(); } }
    void hover(int id) override { if (id >= 0 && id < g[tab].n) g[tab].sel = id; }
    void click(int id) override { if (id >= ID_TAB && id < ID_TAB + 4) tab = id - ID_TAB; else if (id == ID_BTN) { filt = (filt + 1) % 7; build(); } else if (id == ID_BTN + 1) res = "cartas_fusao"; else if (id == ID_BTN + 2 || (id >= 0 && id < g[tab].n)) act(); }
    void tick(float dt) override { layout(); g[tab].ease(dt); }
    static void cellFrame(const Grid& G, float x, float y, bool on, const char* tag, int st) {
        if (tag) { panel(x + 3, y + G.ch - 19, G.cw - 6, 16, st); text(tag, x + G.cw / 2, y + G.ch - 16, 11, st == GOLDB ? hx(0x3a2500) : WHITE, 1); }
        if (on) frame(x + 1, y + 1, G.cw - 2, G.ch - 2, GOLD); }
    void draw() override {
        window("Coleção"); tabs({"Carta de Monstro", "Emotes", "Títulos", "Mascote"}, tab, 10, 38, 622); panel(8, 68, 624, 380, INSET); layout(); Grid& G = g[tab]; auto& S = gSys;
        std::string nav = "L1/R1: aba   L2/R2: página   " + K(B_BACK) + ": voltar";
        if (tab == 0) {
            static const char* fn[] = {"Todas", "Adquiridas", "Não adquiridas", "Comum", "Raro", "Épico", "Lendário"}; static const char* tn[] = {"Comum", "Raro", "Épico", "Lendário"};
            panel(14, 72, 150, 20, SLOT); text(fn[filt], 22, 76, 12, WHITE); hot(14, 72, 150, 20, ID_BTN); text(K(B_X) + ": trocar o filtro", 172, 76, 12, DIM);
            G.draw([&](int i, float x, float y, bool on) { int id = cards[i]; bool r = S.st.cardSeen.count(id) > 0; float w = 106, h = 150, X = x + (G.cw - w) / 2, Y = y + 3;
                if (!img(art("card" + S_(id)), X, Y, w, h, r ? 1 : 0.42f)) { panel(X, Y, w, h, CELL); text(pretty(S.cards[id].name), X + w / 2, Y + 60, 11, WHITE, 1, w - 6); }
                box(X, Y + h, w, 17, r ? hx(0x3d5578) : hx(0x232b42)); text("x " + S_(invCount(id)), X + 6, Y + h + 3, 12, WHITE); text(r ? "Registrada" : "-", X + w - 4, Y + h + 3, 11, r ? GOLD : DIM, 2); if (on) frame(X - 2, Y - 2, w + 4, h + 21, GOLD); });
            if (G.n && tipOn()) { int id = cards[G.sel]; auto& c = S.cards[id];   // [telas]
                tip(G.cellX(), G.cellY() + 10, G.cw, pretty(c.name), CYAN, art("card" + S_(id)), std::string(tn[std::max(0, std::min(3, c.tier))]) + "\nCarta de Monstro\nVocê tem: " + S_(invCount(id)), {{effText(c.effects), CYAN, 13}, {c.pair ? "Carta de dupla de heróis" : "Encaixe em um equipamento para usar o efeito", SOFT, 12}}); }
            pill(S_(nReg) + " / " + S_(nShow), 12, 451); button("Fusão de Cartas", 506, 450, 124, 22, INDIGO, ID_BTN + 1); hints(nav + "   L3: fusão", 308, 455, 384); }
        else if (tab == 1) {
            panel(14, 72, 602, 20, SLOT); text(gEmote ? "Use na fase com SELECT (tecla E)" : "Escolha um emote para usar na fase com SELECT (tecla E)", 22, 76, 12, SOFT);
            G.draw([&](int i, float x, float y, bool on) { bool eq = gEmote == emos[i].id; panel(x + 2, y + 2, G.cw - 4, G.ch - 4, CELL); emoteFrame(emos[i].id, x + (G.cw - 66) / 2, y + 9, 66, on ? t : 0); cellFrame(G, x, y, on, eq ? "Em uso" : nullptr, INDIGO); });
            pill(S_(emos.size()) + " / " + S_(emos.size()), 12, 451); hints(K(B_OK) + ": usar / remover   " + nav); }
        else if (tab == 2) {
            panel(14, 72, 602, 20, SLOT); text("Pontos: " + dots((long)S.st.points), 608, 76, 12, GOLD, 2); text(S.st.equippedTitle > 0 && S.titles.count(S.st.equippedTitle) ? "Em uso: " + pretty(S.titles[S.st.equippedTitle].name) : "Nenhum título em uso", 22, 76, 12, SOFT);
            G.draw([&](int i, float x, float y, bool on) { int id = titles[i]; panel(x + 2, y + 2, G.cw - 4, G.ch - 4, CELL); imgFit(art("title" + S_(id)), x + 6, y + 5, G.cw - 12, G.ch - 10, ownT(id) ? 1 : 0.4f); cellFrame(G, x, y, on, S.st.equippedTitle == id ? "Equipado" : nullptr, GOLDB); });
            int n = 0; for (int id : titles) n += ownT(id);
            if (G.n) { int id = titles[G.sel]; auto& c = S.titles[id]; bool r = ownT(id); char b[96]; std::vector<TipLine> L; auto add = [&](const char* f, float v) { if (v) { snprintf(b, sizeof b, f, v); L.push_back({b, CYAN, 12}); } };
                auto d = itemDb.find(id); if (d != itemDb.end()) { add("Ataque + %.0f", d->second.atk); add("Defesa + %.0f", d->second.def); add("Vitalidade + %.0f", d->second.hp); }
                add("Limite de recuperação de HP + %.2f%%", c.hpRec * 100); add("Resistência a status anormais + %.2f%%", c.confuseDec * 100); add("Invencibilidade na arena + %.2f%%", c.arenaTime * 100);
                if (L.empty()) L.push_back({"Sem bônus nos dados desta versão", DIM, 12});
                if (!r) L.push_back({"Registrar: " + dots((long)S.est("title_points")) + " pontos", GOLD, 12});
                if (tipOn())   // [telas]
                tip(G.cellX(), G.cellY(), G.cw, pretty(c.name), WHITE, art("title" + S_(id)), std::string("Título\n") + (r ? "Adquirido" : "Não adquirido"), L);
                button(r ? (S.st.equippedTitle == id ? "Remover" : "Equipar") : "Registrar", 520, 450, 110, 22, GOLDB, ID_BTN + 2); }
            pill(S_(n) + " / " + S_(titles.size()), 12, 451); hints(nav, 312, 455, 380); }
        else {
            int it = G.n ? pets[G.sel] : 0, p = it ? petByItem[it] : 0, n = 0; for (int q : pets) n += ownPet(q);
            panel(18, 82, 176, 254, PURPLE); for (int k = 0; k < 40; k++) if ((k + k / 5) % 2 == 0) box(24 + (k % 5) * 33, 114 + (k / 5) * 27.f, 32, 26, hx(0xc9b2ee), 0.35f);
            box(24, 88, 164, 20, hx(0x5a4488), 0.8f); if (it) text(itemName(it), 106, 91, 13, WHITE, 1, 156);
            if (p && gDrawPet) { gDrawPet(p, 24, 112, 164, 216, t); beginFlat(); }
            G.draw([&](int i, float x, float y, bool on) { bool r = ownPet(pets[i]); int pid = petByItem[pets[i]]; panel(x + 2, y + 2, G.cw - 4, G.ch - 4, CELL); Tex a = art("pet" + S_(pid == 999 ? 0 : pid));
                if (a.id) { float s = G.ch + 10; clip(fmaxf(x + 3, G.x), fmaxf(y + 3, G.y), G.cw - 6, fmaxf(0, fminf(y + G.ch - 3, G.y + G.h) - fmaxf(y + 3, G.y))); img(a, x + (G.cw - s) / 2 + 1, y + (G.ch - s) / 2 + 1, s, s, r ? 1 : 0.42f); clip(G.x - 3, G.y, G.w + 6, G.h); }
                else para(itemName(pets[i]), x + 10, y + 46, G.cw - 20, 12, r ? WHITE : DIM, 3);
                cellFrame(G, x, y, on, pid == activePet ? "Ativo" : nullptr, GOLDB); });
            if (it) { bool r = ownPet(it); text(r ? (activePet == p ? "Acompanhando você" : "Adquirido") : "Não adquirido", 106, 344, 13, r ? GREEN : DIM, 1); if (!r) text("Loja VP: " + dots((long)itemDb[it].price) + " VP", 106, 362, 12, GOLD, 1); button(activePet == p ? "Guardar" : "Equipar", 46, 390, 120, 28, GOLDB, ID_BTN + 2, r); }
            pill(S_(n) + " / " + S_(pets.size()), 12, 451); hints(K(B_OK) + ": equipar   " + nav); } }
};

// ======================================================================== Colecao de Herois
static int lvOf(int c) { if (!owned(c)) return 0; return c == uiVar["char"] ? plLevel : charProg[c].lv; }
static int jobCount(int c) { int n = 0; for (int j = 0; j < 4; j++) n += *jobName(c, j) != 0; return std::max(1, n); }
static Col charCol(int c) { static const int k[20] = {0xff6b7a, 0x8fe06a, 0xc07bf0, 0x9fc4ff, 0x7fe08a, 0x7d9dff, 0xff8ccf, 0xff7a5a, 0xb0b6c8, 0x6fb6ff, 0xd46be0, 0xb6d86a, 0xff8fb4, 0xd8a08a, 0xf0e2b8, 0xb9a4e8, 0x8ff0a8, 0xb5bcff, 0xc36be0, 0x7fd0e0}; return hx(k[c % 20]); }
struct Heroes : Screen {
    int tab = 0; Grid g[3]; int vcN[20] = {0}, vcT[20] = {0};
    static bool have(int c, int j) { return owned(c) && jobsOf(c) >= j; }
    void enter(const std::string& n) override {
        tab = n == "colecao_conquista" ? 2 : n == "coordi_colecao" ? 1 : 0; memset(vcN, 0, sizeof vcN); memset(vcT, 0, sizeof vcT);
        for (auto& s : gSys.coordiSets) if (s.ch >= 0 && s.ch < 20 && !s.parts.empty()) { vcT[s.ch]++; bool all = true; for (int p : s.parts) all = all && gSys.st.coordiOwned.count(p); vcN[s.ch] += all; } }
    void layout() { g[0].set(80, 8, 14, 74, 400, 372, 132); g[1].set(20, 5, 14, 74, 400, 372, 124); g[2].set((int)herocoll::groups.size(), 1, 14, 74, 604, 372, 93); }
    void fix(bool right) { Grid& G = g[0]; int c = G.sel / 4; if (G.sel % 4 >= jobCount(c)) G.sel = right && c % 2 == 0 ? (c + 1) * 4 : c * 4 + jobCount(c) - 1; }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { tab = (tab + (in.r1 ? 1 : 2)) % 3; sfx("ui_move"); return; }
        if (g[tab].key(in) && tab == 0) fix(in.right);
        if (in.ok) act(); }
    void act() {
        if (tab == 1) { std::vector<int> o = inventory; for (auto& w : coordiWorn) if (w.second) o.push_back(w.second); auto r = gSys.coordiRegister(o); say(r.ok ? "Roupas registradas" : "Nenhuma roupa nova para registrar", r.ok); if (r.ok) saveGame(); enter("coordi_colecao"); }
        else if (tab == 0) { int c = g[0].sel / 4, j = g[0].sel % 4; say(std::string(jobName(c, j)) + (have(c, j) ? ": classe liberada" : ": ainda bloqueada"), have(c, j)); } }
    void hover(int id) override { if (id >= 0 && id < g[tab].n && !(tab == 0 && id % 4 >= jobCount(id / 4))) g[tab].sel = id; }
    void click(int id) override { if (id >= ID_TAB && id < ID_TAB + 3) tab = id - ID_TAB; else if (id == ID_BTN || (id >= 0 && id < g[tab].n)) act(); }
    void tick(float dt) override { layout(); g[tab].ease(dt); }
    void draw() override {
        window("Coleção de Heróis de Vermécia"); tabs({"Herói", "Visual Chase", "Conquista"}, tab, 10, 38, 420); panel(8, 68, tab == 2 ? 624 : 422, 384, INSET); layout(); Grid& G = g[tab];
        if (tab == 0) drawHeroes(G); else if (tab == 1) drawVisual(G); else drawGroups(G);
        hints((tab == 1 ? K(B_OK) + ": registrar roupas   " : std::string()) + "L1/R1: aba   L2/R2: página   " + K(B_BACK) + ": voltar", 320); }
    void drawHeroes(Grid& G) {
        static const std::vector<std::pair<const char*, const char*>> N = {{"atk", "Ataque"}, {"def", "Defesa"}, {"hp", "Vitalidade"}, {"satk", "Ataque Especial"}, {"sdef", "Defesa Especial"}, {"crit", "Acerto Crítico"}, {"critdmg", "Dano Crítico"}, {"critres", "Dano Crítico Recebido"}, {"exp", "Ganho de EXP"}};
        G.draw([&](int i, float x, float y, bool on) { int c = i / 4, j = i % 4;
            if (j < jobCount(c)) { if (!img(art("hero" + S_(c) + "_" + S_(j)), x, y, 49, 104, have(c, j) ? 1 : 0.3f)) { box(x, y, 49, 104, have(c, j) ? hx(0x39426e) : hx(0x20263b)); face(c, x + 2, y + 18, 45, have(c, j) ? 1 : 0.35f); static const char* R[] = {"I", "II", "III", "IV"}; text(R[j & 3], x + 24, y + 78, 14, have(c, j) ? GOLD : DIM, 1); } } else box(x, y, 49, 104, hx(0x171b2e));
            if (j == 0) { box(x, y + 104, 199, 22, hx(0x3a0a2c)); box(x, y + 126, 199, 2, hx(0xc9974a)); }
            if (j == 3) { text(owned(c) ? "Lv." + S_(lvOf(c)) : "Bloqueado", x - 144, y + 108, 12, owned(c) ? GOLD : DIM); text(CHAR_NAME[c], x - 72, y + 107, 13, charCol(c)); }
            if (on) { box(x, y, 49, 104, hx(0xffe45e), 0.16f); frame(x - 1, y, 51, 105, hx(0xffe45e)); } });
        int c = G.sel / 4, j = G.sel % 4, n85 = 0; for (int q = 0; q < 20; q++) n85 += lvOf(q) >= 85;
        auto tot = herocoll::total([](int c) { return owned(c) ? jobsOf(c) : -1; }, lvOf); auto cb = herocoll::cls.find(c * 8 + j); char b[96];
        panel(434, 68, 198, 384, INSET); panel(436, 70, 194, 24, HEAD); text("Efeito de Coleção", 533, 75, 13, WHITE, 1); float y = 100;
        for (auto& k : N) { std::string id = k.first; bool pc = id == "crit" || id == "critdmg" || id == "critres" || id == "exp", hi = false; if (cb != herocoll::cls.end()) for (auto& q : cb->second) hi = hi || q.first == id;
            snprintf(b, sizeof b, pc ? "%s  %+.4g%%" : "%s  %+.4g", k.second, tot.count(id) ? tot[id] : 0.f); if (hi) frame(439, y - 4, 188, 20, hx(0xffe45e)); text(b, 446, y, 12, hi ? hx(0xfff3a8) : WHITE); y += 20; }
        panel(436, 286, 194, 22, HEAD); text("Efeito de Nv.85 (" + S_(n85) + ")", 533, 290, 12, WHITE, 1); y = 313;
        for (auto& q : herocoll::lv85) { bool ok = n85 >= q.first; text("Nv.85 em " + S_(q.first) + (q.first > 1 ? " personagens" : " personagem"), 444, y, 11, ok ? GOLD : DIM); text(herocoll::text(q.second), 444, y + 14, 12, ok ? WHITE : SOFT, 0, 182); y += 33; }
        std::string bt = cb == herocoll::cls.end() ? "" : herocoll::text(cb->second); int nl = bt.empty() ? 0 : 1 + (int)std::count(bt.begin(), bt.end(), '\n');
        float w = 178, h = 26 + nl * 15.f, X = G.cellX(), Y = G.cellY(), tx = fmaxf(14, fminf(X + 25 - w / 2, 414 - w)), ty = Y + 108 + h > 448 ? Y - h - 4 : Y + 108; panel(tx, ty, w, h, TIP); text(jobName(c, j), tx + w / 2, ty + 6, 13, charCol(c), 1, w - 10); para(bt, tx + 22, ty + 23, w - 28, 12, WHITE); }
    void drawVisual(Grid& G) {
        G.draw([&](int i, float x, float y, bool on) { if (!img(art("hero" + S_(i) + "_0"), x + 2, y + 1, 76, 122, vcN[i] ? 1 : 0.42f)) face(i, x + 8, y + 18, 64, vcN[i] ? 1 : 0.42f); box(x + 2, y + 103, 76, 20, hx(0x0c0f1b), 0.8f); text(CHAR_NAME[i], x + 6, y + 107, 11, charCol(i), 0, 44); text(S_(vcN[i]) + "/" + S_(vcT[i]), x + 75, y + 107, 11, WHITE, 2); if (on) frame(x + 1, y, 78, 124, hx(0x98a1f5)); });
        panel(434, 68, 198, 384, INSET); panel(436, 70, 194, 24, HEAD); text("Nível da Coleção", 533, 75, 13, WHITE, 1); int n = 0, T = 0; for (int q = 0; q < 20; q++) { n += vcN[q]; T += vcT[q]; }
        text(S_(n / 5), 533, 112, 48, GOLD, 1); bar(452, 184, 162, 16, (n % 5) / 5.f, hx(0xf0a33a), S_(n % 5) + " / 5"); text(S_(n) + " de " + S_(T) + " conjuntos", 533, 208, 12, SOFT, 1);
        text(CHAR_NAME[G.sel], 533, 248, 16, charCol(G.sel), 1); text(S_(vcN[G.sel]) + " de " + S_(vcT[G.sel]) + " conjuntos", 533, 270, 12, WHITE, 1);
        para("Registre as roupas que você tem. Elas são vendidas na aba Visual da Loja VP e registrar não gasta o item.", 446, 300, 176, 12, SOFT); button("Registrar", 473, 414, 120, 28, GOLDB, ID_BTN); }
    void drawGroups(Grid& G) {
        G.draw([&](int i, float x, float y, bool on) { auto& q = herocoll::groups[i]; int pr = std::min(herocoll::progress(q, lvOf), q.goal); bool done = herocoll::claimed.count(q.key) > 0; panel(x, y + 1, 604, 90, on ? ROWON : ROW); text(q.name, x + 12, y + 7, 14, WHITE, 0, 300);
            for (size_t k = 0; k < q.chars.size() && k < 6; k++) { int c = q.chars[k]; float X = x + 12 + 47 * k; face(c, X, y + 25, 42, owned(c) ? 1 : 0.4f); box(X, y + 54, 42, 13, hx(0x05070d), 0.6f); text(owned(c) ? "Lv." + S_(lvOf(c)) : "-", X + 21, y + 55, 11, lvOf(c) >= 85 ? GOLD : WHITE, 1); }
            bar(x + 12, y + 71, 282, 14, pr / fmaxf(1, q.goal), hx(0x59d640), S_(pr) + " / " + S_(q.goal));
            auto rw = [&](float X, const char* n, int v, Col a, Col b) { panel(X, y + 18, 58, 56, SLOT); box(X + 2, y + 20, 54, 52, b); text(n, X + 29, y + 26, 20, a, 1); text(dots(v), X + 29, y + 54, 12, WHITE, 1); };
            rw(x + 330, "GP", q.gp, hx(0xbfe6ff), hx(0x3a66a8)); rw(x + 394, "VP", q.vp, hx(0xffe066), hx(0x7a3fae)); panel(x + 492, y + 4, 108, 84, done ? INDIGO : CELL); text(done ? "Concluída" : "Em Progresso", x + 546, y + 39, 13, done ? WHITE : SOFT, 1); }); }
};

// ======================================================================== Menu (grade de botoes)

// ======================================================================== Desafios (missoes)
struct Missions : Screen {
    int tab = 0, ver = -1; Grid g; std::vector<const MissionDef*> L; static bool& fim() { static bool f = false; return f; } static int& novo() { static int d = -1; return d; } int map = -1; std::set<int> mine;   // [telas] fim(): abrir ja nas concluidas
    void build() { if (map >= 0) {   // [desafios] so os do mapa recem-aberto: pendentes em cima, os que acabou de aceitar embaixo
            dmis::pend(map, L); for (auto* m : L) mine.insert(m->id); for (int id : mine) { auto st = misState.find(id); const MissionDef* m = misById(id); if (m && st != misState.end() && st->second == 1) L.push_back(m); } misSort(L); ver = misVer; return; }
        uiVar["mis_aba"] = tab >= 3 ? 0 : tab; L.clear(); for (auto* m : charMissions()) if ((tab != 3 || misState[m->id] == 1) && (tab != 4 || ready(*m))) /* [telas] */ L.push_back(m); ver = misVer; }
    void enter(const std::string&) override { map = novo(); novo() = -1; mine.clear(); if (map >= 0) { tab = 0; g.sel = 0; } else if (fim()) { tab = 4; g.sel = 0; } else if (tab == 4) tab = 0; fim() = false; /* [telas] */ build(); }
    void layout() { g.set((int)L.size(), 1, 14, 113, 290, 304, 25.3f); }
    void setTab(int t) { map = -1; tab = t; g.sel = 0; build(); }
    void key(MenuIn& in) override { layout(); if (in.l1 || in.r1) { setTab(map >= 0 ? 0 : (tab + (in.r1 ? 1 : 4)) % 5); /* [telas] */ sfx("ui_move"); return; } g.key(in); if (in.ok) act(); if (in.x) all(); }
    static bool ready(const MissionDef& m) { return misState[m.id] == 1 && misProg[m.id] >= m.need; }
    void act() {
        if (L.empty()) return; const MissionDef& m = *L[g.sel];
        if (ready(m)) { completeMission(m); sfx("stage_clear"); toast("Desafio concluído: " + m.name); saveGame(); }
        else if (misState[m.id] == 0) { if (m.lv <= plLevel) { acceptMission(m.id); say("Desafio aceito", true); saveGame(); } else say("Precisa do nível " + S_(m.lv), false); }
        else say("Em andamento: " + misGoal(m), false);
        build(); }
    void all() { std::vector<const MissionDef*> d; for (auto* m : L) if (ready(*m)) d.push_back(m); for (auto* m : d) completeMission(*m); if (d.empty()) say("Nenhum desafio pronto para concluir", false); else { sfx("stage_clear"); toast(S_(d.size()) + " desafio(s) concluído(s)"); saveGame(); } build(); }
    void hover(int i) override { if (i >= 0 && i < g.n) g.sel = i; }
    void click(int i) override { if (i >= ID_SUB && i < ID_SUB + 5) setTab(i - ID_SUB); else if (i == ID_BTN + 1) all(); else if (i == ID_BTN + 2) res = "diaria"; else if (i == ID_BTN || (i >= 0 && i < g.n)) act(); }
    void tick(float dt) override { if (ver != misVer) build(); layout(); g.ease(dt); }
    void draw() override {
        window(map >= 0 && dungName.count(map) ? "Novos desafios: " + dungName[map] : std::string("Desafios")); layout(); panel(8, 36, 312, 414, INSET); static const char* mt[] = {"Desafio Normal", "Desafio Repetível"}; for (int i = 0; i < 2; i++) { panel(12 + 153 * i, 39, 151, 25, i ? TABOFF : TABON); text(mt[i], 87 + 153 * i, 45, 13, i ? hx(0xa5adc9) : WHITE, 1); } hot(165, 39, 151, 25, ID_BTN + 2);
        subtabs({"Todos", "Comum", "Person.", "Ativos", "Prontos"}, map >= 0 ? -1 : tab, 12, 66, 304); panel(12, 91, 304, 20, HEAD); text("NV", 30, 95, 12, WHITE, 1); text("Assunto", 150, 95, 12, WHITE, 1); text("Progresso", 310, 95, 12, WHITE, 2);
        g.draw([&](int i, float x, float y, bool on) { const MissionDef& m = *L[i]; int st = misState[m.id]; bool lk = m.lv > plLevel, rd = ready(m), un = m.job >= 0 || m.newchar >= 0; panel(x, y + 1, 290, 23, on ? ROWON : ROW); text(m.lv > 0 ? S_(m.lv) : "-", x + 16, y + 6, 12, lk ? DIM : WHITE, 1);
            int ty = un ? 0 : m.ch >= 0 ? 1 : 2; spr("dungeon_room_text01", 191, ty == 0 ? 94 : ty == 1 ? 113 : 132, 42, 16, x + 32, y + 5, 40, 15, lk ? hx(0x9a9aa8) : WHITE); if (un) { panel(x + 32, y + 5, 40, 15, RING); text("Classe", x + 52, y + 7, 10, hx(0x3a2500), 1); }
            text(m.name, x + 77, y + 6, 12, lk ? DIM : WHITE, 0, 150); text(rd ? "Pronto!" : st == 1 ? S_(misProg[m.id]) + "/" + S_(m.need) : lk ? "Nv." + S_(m.lv) : "Aceitar", x + 285, y + 6, 11, rd ? GREEN : st == 1 ? GOLD : lk ? DIM : CYAN, 2); });
        if (L.empty()) text(tab == 4 ? "Nenhum desafio para entregar" : "Nenhum desafio aqui", 160, 220, 14, DIM, 1); btn("Concluir Tudo", 206, 421, 110, 25, K_GOLD, ID_BTN + 1);
        panel(324, 36, 308, 414, INSET); if (!L.empty()) detail(*L[g.sel]);
        hints(K(B_OK) + ": aceitar / concluir   " + K(B_X) + ": concluir tudo   L1/R1: aba   L2/R2: página   " + K(B_BACK) + ": voltar", 320, 456, 600); }
    void detail(const MissionDef& m) {
        int st = misState[m.id]; bool rd = ready(m); panel(328, 39, 300, 24, HEAD); text(m.name, 478, 45, 13, WHITE, 1, 288); std::string go = misGoal(m); text(go, 334, 71, 12, hx(0xf6e6a0), 0, 236); text("(" + S_(misProg[m.id]) + "/" + S_(m.need) + ")", 622, 71, 12, hx(0xf6e6a0), 2); box(330, 88, 296, 1, hx(0x3a4468)); float y = 95; auto ln = [&](const std::string& s, Col c) { text(s, 334, y, 12, c, 0, 288); y += 15; };
        ln("Nível : " + S_(m.lv), m.lv > plLevel ? RED : WHITE); ln(std::string("Personagem : ") + (m.ch >= 0 ? CHAR_NAME[m.ch] : "todos"), WHITE); ln("Missão : " + (m.mode >= 0 && dungName.count(m.mode) ? dungName[m.mode] : std::string("-")), WHITE); if (m.job >= 0) ln(std::string("Libera a classe ") + jobName(m.ch >= 0 ? m.ch : uiVar["char"], m.job), CYAN); if (m.newchar >= 0) ln(std::string("Libera ") + CHAR_NAME[m.newchar], CYAN);
        spr("misson_01", 0, 125, 295, 387, y < 150 ? 330 : 500, 142, 104, 136); box(329, 206, 298, 72, hx(0x11131d), 0.78f); y = para("Objetivo: " + go + ".", 336, 212, 284, 12, hx(0xc6cad6), 3); if (m.next && misById(m.next)) para("Depois: " + misById(m.next)->name, 336, y + 1, 284, 12, DIM, 2);
        panel(329, 282, 298, 22, ROW); micon(0, 335, 286, 13); text(dots(m.rgp), 621, 287, 12, WHITE, 2); panel(329, 306, 298, 22, ROW); textO("EXP", 335, 310, 14, GOLD); text(dots(m.rexp), 621, 311, 12, WHITE, 2);
        std::vector<std::pair<int, int>> rwd; { std::set<int> had; for (auto& q : m.items) { int id = forHero(q.first, uiVar["char"]); if (id && had.insert(id).second) rwd.push_back({id, q.second}); } }   // os outros ids sao os documentos da proxima missao
        auto rw = [&](const char* a, const char* b, float Y, bool it) { panel(329, Y, 298, 43, ROW); text(a, 384, Y + (*b ? 9 : 15), 12, WHITE, 1); if (*b) text(b, 384, Y + 23, 12, WHITE, 1); for (int k = 0; k < 4; k++) { float X = 440 + 46 * k; panel(X, Y + 2, 42, 39, SLOT); if (it && k < (int)rwd.size()) { itemCell(rwd[k].first, X + 1, Y + 3, 40, 37); textO(S_(rwd[k].second), X + 38, Y + 28, 11, WHITE, 2); } } };
        rw("Premiação Normal", "", 331, true); rw("Recompensa", "Selecionável", 376, false); btn(rd ? "Concluir" : st == 1 ? "Em andamento" : "Aceitar", 420, 422, 116, 25, rd ? K_GOLD : K_STEEL, ID_BTN, rd || (st == 0 && m.lv <= plLevel), 13); }
};

// ======================================================================== Criacao (forja)
struct Forge : Screen {
    int tab = 0, qty = 1; bool only = false; Grid g; std::vector<int> L;
    static int cat(const gcsys::Recipe& r) { auto i = itemDb.find(r.itemId); std::string s = i == itemDb.end() ? "" : i->second.slot; return s == "arma" ? 1 : s == "acessorio" ? 3 : (s == "elmo" || s == "armadura" || s == "calca" || s == "luva" || s == "bota" || s == "manto") ? 2 : 4; }
    static bool can(const gcsys::Recipe& r, int n = 1) { if (gpCoins < (long long)r.price * n) return false; for (auto& m : r.mats) if (invCount(m.first) < m.second * n || itemlock::on(m.first)) return false; return true; }   // [telas]
    void build() {
        L.clear(); auto& R = gSys.recipesAll; int c = uiVar["char"]; std::vector<int> ot; std::map<int, int> have; for (int i : inventory) have[i]++;
        for (int i = 0; i < (int)R.size(); i++) { if (tab == 5 ? !R[i].event : tab && cat(R[i]) != tab) continue; auto it = itemDb.find(R[i].itemId); if (it != itemDb.end() && it->second.ch >= 0 && it->second.ch != c) continue; bool ok = gpCoins >= R[i].price; for (auto& m : R[i].mats) ok = ok && have[m.first] >= m.second && !itemlock::on(m.first); (ok ? L : ot).push_back(i); }
        if (!only) L.insert(L.end(), ot.begin(), ot.end()); }
    void enter(const std::string&) override { qty = 1; build(); }
    void layout() { g.set((int)L.size(), 1, 14, 68, 352, 378, 31); }
    void setTab(int t) { tab = t; g.sel = 0; qty = 1; build(); }
    void key(MenuIn& in) override {
        layout(); if (in.l1 || in.r1) { setTab((tab + (in.r1 ? 1 : 5)) % 6); sfx("ui_move"); return; }
        if (in.left || in.right) { q(in.right ? 1 : -1); return; }
        if (g.key(in)) qty = 1; if (in.ok) make(); if (in.x) { only = !only; g.sel = 0; build(); sfx("ui_move"); } if (in.alt) { res = "forja_desmontar"; sfx("ui_ok"); } }
    void q(int d) { if (L.empty()) return; int n = std::max(1, std::min(99, qty + d)); if (n > 1 && !can(gSys.recipesAll[L[g.sel]], n)) return; qty = n; sfx("ui_move"); }
    void make() {
        if (L.empty()) return; int id = L[g.sel], ok = 0; auto& r = gSys.recipesAll[id];
        if (!can(r, qty)) { for (auto& m : r.mats) if (invCount(m.first) >= m.second * qty) itemlock::block(m.first);   /* [telas] */ say(gpCoins < (long long)r.price * qty ? "GP insuficiente" : "Materiais insuficientes", false); return; }
        for (int i = 0; i < qty; i++) { gSys.st.gp = gpCoins; if (!gSys.forge(id, inventory).ok) break; gpCoins = (int)gSys.st.gp; ok++; }
        gSys.st.counters["Craft"] += ok; sfx("levelup"); toast("Criado: " + itemName(r.itemId) + (ok > 1 ? " x" + S_(ok) : "")); saveGame(); qty = 1; build(); for (size_t i = 0; i < L.size(); i++) if (L[i] == id) g.sel = (int)i; }
    void hover(int i) override { if (i >= 0 && i < g.n && g.sel != i) { qty = 1; g.sel = i; } }
    void click(int i) override { if (i >= ID_SUB && i < ID_SUB + 6) setTab(i - ID_SUB); else if (i == ID_BTN) make(); else if (i == ID_BTN + 1) qty = 1; else if (i == ID_BTN + 2) q(-1); else if (i == ID_BTN + 3) q(1); else if (i == ID_BTN + 4) for (int o = 0; o != qty;) { o = qty; q(1); } }
    void tick(float dt) override { layout(); g.ease(dt); }
    void draw() override {
        static const char* gn[] = {"Comum", "Raro", "Épico", "Lendário"}; static const int gc[] = {0xc3cae0, 0x5fd3f2, 0xffd75e, 0xd98cff}; auto gr = [](const gcsys::Recipe& r) { return std::max(0, std::min(3, r.grade)); };
        window("Criação"); panel(8, 38, 380, 412, INSET); subtabs({"Todos", "Arma", "Equip.", "Acess.", "Etc.", "Evento"}, tab, 12, 42, 372); layout();
        g.draw([&](int i, float x, float y, bool on) { auto& r = gSys.recipesAll[L[i]]; bool c = can(r); panel(x, y + 1, 350, 29, on ? ROWON : ROW); icon(r.itemId, x + 3, y + 3, 25, c ? 1 : 0.65f); text(gn[gr(r)], x + 34, y + 9, 12, hx(gc[gr(r)])); text(itemName(r.itemId), x + 88, y + 9, 12, c ? WHITE : SOFT, 0, 180); text(c ? "Pode criar" : "Faltam itens", x + 344, y + 9, 11, c ? GREEN : DIM, 2); });
        if (L.empty()) text(only ? "Nenhuma receita possível agora" : "Nenhuma receita", 190, 200, 14, DIM, 1);
        panel(392, 38, 240, 412, INSET); panel(394, 40, 236, 24, HEAD); text("Resultado do Aprimoramento", 512, 45, 13, WHITE, 1);
        if (!L.empty()) { auto& r = gSys.recipesAll[L[g.sel]]; panel(470, 70, 84, 84, SLOT); icon(r.itemId, 478, 78, 68); text(itemName(r.itemId), 512, 160, 14, hx(gc[gr(r)]), 1, 228); auto it = itemDb.find(r.itemId);
            if (it != itemDb.end() && (it->second.atk || it->second.def || it->second.hp)) { char b[96]; snprintf(b, sizeof b, "Atq %.0f   Def %.0f   Vit %.0f", it->second.atk, it->second.def, it->second.hp); text(b, 512, 179, 12, SOFT, 1); }
            panel(394, 200, 236, 22, HEAD); text("Material Consumido", 512, 204, 13, WHITE, 1); std::string ms;
            for (int k = 0; k < 5; k++) { float X = 396 + 47 * k; panel(X, 226, 44, 44, SLOT); if (k < (int)r.mats.size()) { int h = invCount(r.mats[k].first), n = r.mats[k].second * qty; icon(r.mats[k].first, X + 4, 230, 36, h >= n ? 1 : 0.6f); text(S_(h) + "/" + S_(n), X + 22, 273, 11, h >= n ? GREEN : RED, 1); } }
            for (auto& m : r.mats) ms += (ms.empty() ? "" : ", ") + itemName(m.first); para(ms, 400, 289, 226, 11, DIM, 2);
            long long cost = (long long)r.price * qty; text("Custo de GP", 400, 322, 12, SOFT); text(dots((long)cost), 624, 322, 13, gpCoins >= cost ? WHITE : RED, 2); text("GP possuído", 400, 340, 12, SOFT); text(dots(gpCoins), 624, 340, 13, WHITE, 2);
            text("Quantidade Criada", 512, 361, 13, SOFT, 1); button("MIN", 398, 380, 42, 24, INDIGO, ID_BTN + 1); button("<", 442, 380, 24, 24, GREY, ID_BTN + 2); text(S_(qty), 512, 385, 16, WHITE, 1); button(">", 558, 380, 24, 24, GREY, ID_BTN + 3); button("MAX", 584, 380, 42, 24, INDIGO, ID_BTN + 4);
            button("Aprimorar", 452, 414, 120, 28, GOLDB, ID_BTN, can(r, qty)); }
        hints(K(B_OK) + ": criar   Esq./Dir.: quantidade   " + K(B_X) + (only ? ": mostrar todas" : ": só as possíveis") + "   L3: desmontar   L1/R1: aba", 320, 456, 610); }
};

// ======================================================================== Arvore de Talentos
struct Talents : Screen {
    struct N { const SkillDef* d; float x, y; int par; }; int job = 0, sel = 0, tab = 0; std::vector<N> v; float scr = 0, tot = 0, still = 0; std::vector<const SkillDef*> pas;
    static constexpr float PX = 57, PY = 78;
    Talents() { dim = false; }
    void put(const std::vector<const SkillDef*>& L, std::map<int, int>& at, float& col, const SkillDef* d, int dep, int par) {   // cadeia de requisitos = coluna que desce; ramo ou 4o degrau = coluna nova
        if (at.count(d->id)) return; int row = dep % 3; if (dep && row == 0) col++; int me = (int)v.size(); at[d->id] = me; v.push_back({d, 40 + col * PX, 30 + row * PY, par}); bool f = true;
        for (auto* q : L) if (std::count(q->pre.begin(), q->pre.end(), d->id) && !at.count(q->id)) { if (!f) col++; put(L, at, col, q, f ? dep + 1 : row == 2 ? 3 : row + 1, me); f = false; } }
    void build() {
        v.clear(); pas.clear(); sel = 0; std::vector<const SkillDef*> L; std::set<int> in; for (auto& d : skillDb) if (d.ch == uiVar["char"] && d.job == job && d.icon.id) { bool p = d.slot == "passiva"; if (p) pas.push_back(&d); if (p == (tab == 1)) { L.push_back(&d); in.insert(d.id); } }
        std::map<int, int> at; float col = 0; for (auto* d : L) { if (at.count(d->id)) continue; bool root = true; for (int p : d->pre) root = root && !in.count(p); if (root) { put(L, at, col, d, 0, -1); col++; } } for (auto* d : L) if (!at.count(d->id)) { put(L, at, col, d, 0, -1); col++; } tot = 40 + col * PX; }
    void enter(const std::string&) override { job = std::max(0, std::min(jobCount(uiVar["char"]) - 1, uiVar["job"])); build(); scr = 0; }
    static int state(const SkillDef& d) { return d.job > jobsOf(d.ch) ? 0 : skillState(d); }
    void key(MenuIn& in) override {
        if (in.l1 || in.r1) { int n = jobCount(uiVar["char"]); job = (job + (in.r1 ? 1 : n - 1)) % n; build(); sfx("ui_move"); return; } if (in.l2 || in.r2 || in.x) { tab = !tab; build(); sfx("ui_move"); return; }
        if (v.empty()) return; int b = -1; float bs = 1e9f; auto& a = v[sel];
        if (in.up || in.down || in.left || in.right) for (int i = 0; i < (int)v.size(); i++) { float dx = v[i].x - a.x, dy = v[i].y - a.y; bool ver = in.up || in.down; float f = in.up ? -dy : in.down ? dy : in.left ? -dx : dx, o = ver ? fabsf(dx) : fabsf(dy); if (i == sel || f < 4 || (ver && o > 4) || (!ver && o > 40)) continue; float s = f + o * 1.5f; if (s < bs) { bs = s; b = i; } }
        if (b >= 0) { sel = b; sfx("ui_move"); } if (in.ok) act(); }
    void act() {
        if (v.empty()) return; auto& d = *v[sel].d; int st = state(d);
        if (d.job > jobsOf(d.ch)) { say("Libere antes a classe " + std::string(jobName(d.ch, d.job)), false); return; }
        if (st == 1) { learned.insert(d.id); spSpent += d.sp; SU.notify("SkillPoint"); gReloadChar = true; sfx("levelup"); toast("Aprendida: " + d.name); saveGame(); }
        else say(st == 2 ? "Você já aprendeu esta habilidade" : scr::gate.count(d.id) ? "Precisa de pergaminho: veja a seção Pergaminhos da Loja" : d.lv > plLevel ? "Precisa do nível " + S_(d.lv) : spFree() < d.sp ? "Faltam pontos de SP" : "Aprenda antes a habilidade anterior", st == 2); }
    void hover(int i) override { if (i >= 0 && i < (int)v.size()) sel = i; }
    void click(int i) override { if (i >= ID_TAB && i < ID_TAB + 4) { job = i - ID_TAB; build(); } else if (i == ID_SUB || i == ID_SUB + 1) { tab = i - ID_SUB; build(); } else if (i >= 0 && i < (int)v.size()) act(); }
    int last = -1; void tick(float dt) override { still = last == sel ? still + dt : 0; last = sel; if (v.empty()) return; float w = fmaxf(0, fminf(v[sel].x - 320, tot - 632)); scr += (w - scr) * fminf(1, dt * 12); }
    static void skIcon(const SkillDef& d, float x, float y, float s) { sprt(d.icon, d.u, d.v, d.w, d.h, x, y, s, s); }
    static void disc(const SkillDef& d, float cx, float cy, float r, float lum) { int n = (int)(r * 2) / 2; for (int i = 0; i < n; i++) { float y0 = -r + i * 2, m = y0 + 1, w = sqrtf(fmaxf(0, r * r - m * m)), ku = d.w / (2 * r), kv = d.h / (2 * r); sprt(d.icon, d.u + (r - w) * ku, d.v + (y0 + r) * kv, 2 * w * ku, 2 * kv, cx - w, cy + y0, 2 * w, 2, {lum, lum, lum}, 1, 0); } }
    static void node(const SkillDef& d, float cx, float cy, int st, bool root) { const char* n = d.slot == "passiva" ? "no_passiva" : d.slot == "sp4" ? "no_rosa" : root ? "no_azul" : "no_roxo"; Tex a = art(n); float l = st == 0 ? 0.62f : 1; if (!a.id) panel(cx - 18, cy - 18, 36, 36, st ? NODE : NAVY); sprt(a, 0, 0, 90, 90, cx - 23, cy - 23, 46, 46, {l, l, l}); disc(d, cx, cy, 15, st == 2 ? 1 : st == 1 ? 0.72f : 0.36f); }
    void draw() override {
        int c = uiVar["char"]; grad(0, 0, 640, 15, hx(0x242e42), hx(0x232d3f)); grad(0, 15, 640, 27, hx(0x3c4568), hx(0x2c3456)); grad(0, 42, 640, 88, hx(0x3a4270), hx(0x2a3154)); { Tex f = art("tal_fundo"); sprt(f, 0, 0, 640, 296, 0, 157, 640, 296); } grad(0, 130, 640, 27, hx(0x333b5e), hx(0x232a47)); box(0, 130, 640, 1, hx(0x4a548a)); box(0, 156, 640, 1, hx(0x4a548a));
        text(K(B_OK) + ": aprender   L1/R1: classe   L2/R2: ativa/passiva   " + K(B_BACK) + ": voltar", 634 - gMeterW, 2, 11, hx(0x9db4d6), 2); text("ÁRVORE DE TALENTOS", 8, 20, 15, hx(0xe2e6fb)); panel(594, 18, 42, 20, BSKY); spr("mission_04", 184, 84, 24, 16, 597, 23, 14, 10); text("Sair", 612, 22, 12, WHITE); hot(594, 18, 42, 20, ID_X);
        for (int j = 0, n = jobCount(c); j < n; j++) { float w = 412.f / n, x = 176 + w * j; panel(x, 17, w - 2, 22, j == job ? TABON : NODE); bool lk = j > jobsOf(c); text(jobName(c, j), x + w / 2 - 1, 21, 13, j == job ? WHITE : hx(0x8b93bd), 1, w - 22); if (lk) spr("mission_04", 104, 475, 25, 32, x + w - 16, 22, 9, 12, hx(0xa8b0d0)); hot(x, 17, w - 2, 22, ID_TAB + j); }
        if (!img(art("tal_slots"), 8, 46, 236, 80)) for (int k = 0; k < 6; k++) panel(8 + 236 * (0.0765f + 0.1424f * k), 46 + 80 * 0.31f, 31, 31, NAVY); for (int k = 0; k < 4; k++) { const SkillDef* b = nullptr; std::string sl = "sp" + S_(k + 1); for (auto& d : skillDb) if (d.ch == c && d.slot == sl && d.icon.id && (d.id == spSkill[k] || (!b && learned.count(d.id)))) { b = &d; if (d.id == spSkill[k]) break; } if (b) skIcon(*b, 8 + 236 * (0.0765f + 0.1424f * k) + 1, 46 + 80 * 0.31f + 1, 29); }
        text("PASSIVAS DA CLASSE", 440, 48, 11, hx(0xaab4ec), 1); for (int k = 0; k < 7; k++) { float x = 276 + 54 * k, y = 90; if (k < (int)pas.size()) { int st = state(*pas[k]); node(*pas[k], x, y, st, false); if (!st) spr("mission_04", 104, 475, 25, 32, x + 9, y + 8, 10, 13); } else { Tex a = art("no_passiva"); if (!a.id) panel(x - 18, y - 18, 36, 36, NAVY); sprt(a, 0, 0, 90, 90, x - 23, y - 23, 46, 46, hx(0x7d829a)); } }
        static const char* tn[] = {"ATIVA", "PASSIVA"}; for (int k = 0; k < 2; k++) { float x = 6 + 92 * k; if (k == tab) { grad(x, 132, 88, 24, hx(0x39426e), hx(0x6f76dc), 8); box(x, 155, 88, 2, hx(0xb4baff)); } text(tn[k], x + 44, 138, 13, k == tab ? WHITE : hx(0x9aa3e0), 1); hot(x, 131, 88, 25, ID_SUB + k); }
        panel(420, 134, 214, 19, PILL); text("Nível " + S_(plLevel), 432, 137, 12, SOFT); text("Pt. de SP possuídos", 584, 137, 12, hx(0x9aa3ff), 2); text(S_(spFree()), 624, 137, 13, WHITE, 2); clip(0, 157, 640, 296); float oy = 168;
        for (auto& n : v) if (n.par >= 0) { auto& p = v[n.par]; float x0 = p.x - scr, x1 = n.x - scr, y0 = p.y + oy + 20, y1 = n.y + oy + 20; bool ln = learned.count(n.d->id); Col k = ln ? hx(0xff6fb0) : hx(0xa8447e); if (fabsf(x0 - x1) < 2) box(x0 - 1, y0 + 24, 2, y1 - y0 - 46, k); else { Col q = ln ? hx(0xb0a8ff) : hx(0x5d57a8); box(x0 + 21, y0, (x1 - x0) / 2 - 21, 2, q); float mx = (x0 + x1) / 2; box(mx, fminf(y0, y1), 2, fabsf(y1 - y0) + 2, q); box(mx, y1, (x1 - x0) / 2 - 21, 2, q); } }
        for (int i = 0; i < (int)v.size(); i++) { auto& d = *v[i].d; float x = v[i].x - scr, y = v[i].y + oy + 20; if (x < -40 || x > 680) continue; int st = state(d); if (i == sel) { float g = 3 + 1.5f * sinf(t * 6); Tex a = art("no_azul"); if (!a.id) frame(x - 19 - g / 2, y - 19 - g / 2, 38 + g, 38 + g, hx(0xfff3a0), 2); sprt(a, 0, 0, 90, 90, x - 23 - g, y - 23 - g, 46 + 2 * g, 46 + 2 * g, hx(0xfff3a0)); } node(d, x, y, st, v[i].par < 0);
            panel(x - 16, y + 23, 15, 11, st == 1 ? TABON : NODE); text("+", x - 8, y + 23, 11, st == 1 ? WHITE : hx(0x7a80a8), 1); panel(x + 1, y + 23, 15, 11, NODE); text("-", x + 9, y + 22, 11, hx(0x7a80a8), 1); if (!st) spr("mission_04", 104, 475, 25, 32, x + 9, y + 8, 10, 13); hot(x - 24, y - 24, 48, 60, i); }
        unclip(); if (v.empty()) text(tab ? "Esta classe não tem passivas nos arquivos desta versão" : "Esta classe não tem habilidades nos arquivos desta versão", 320, 290, 14, SOFT, 1);
        if (tot > 640) { box(20, 446, 600, 4, hx(0x1b2038)); float kx = 600 * 632 / tot; panel(20 + (600 - kx) * scr / fmaxf(1, tot - 632), 445, kx, 6, TABON); }
        gameBar(2); if (!v.empty() && still > 0.35f) { static const std::map<std::string, const char*> sn = {{"combo", "Combo"}, {"passiva", "Passiva"}, {"sp1", "Especial 1"}, {"sp2", "Especial 2"}, {"sp3", "Especial 3"}, {"sp4", "Especial 4"}}; auto& d = *v[sel].d; int st = state(d); auto q = sn.find(d.slot); std::string pr; for (int p : d.pre) for (auto& o : skillDb) if (o.id == p) { pr += (pr.empty() ? "" : ", ") + o.name; break; }
            std::vector<TipLine> L = {{"Nível " + S_(d.lv) + "   Custo " + S_(d.sp) + " SP", d.lv > plLevel ? RED : WHITE, 12}}; if (!pr.empty()) L.push_back({"Requer: " + pr, SOFT, 12}); L.push_back({st == 2 ? "Aprendida" : st == 1 ? K(B_OK) + ": aprender" : "Bloqueada", st == 2 ? GOLD : st == 1 ? GREEN : DIM, 12});
            float tx = v[sel].x - scr; Tex none; tip(tx - 26, v[sel].y + oy - 20, 52, d.name, CYAN, none, q == sn.end() ? "" : q->second, L); float w = 214, x = tx + 32; if (x + w > 632) x = tx - 26 - w - 6; if (x < 4) x = 632 - w; float hh = tipY; skIcon(d, x + 14, hh + 39, 40); } }
};

// ======================================================================== Opcoes

// ======================================================================== Selecao de personagem
struct CharSel : Screen {
    int sel = 0; CharSel() { dim = false; }
    void enter(const std::string&) override { sel = uiVar["char"]; }
    void pick(int c) { if (c != uiVar["char"]) { setChar(c); gCharAsked = c; } sel = c; sfx("ui_move"); }
    void job(int d) {
        int c = uiVar["char"], j = uiVar["job"] + d; if (j < 0 || j >= jobCount(c)) return;
        if (j > jobsOf(c)) { auto js = jobStart.find(c * 8 + j); say(std::string(jobName(c, j)) + ": pergaminho na Loja, nível " + S_(js == jobStart.end() ? 0 : js->second.first), false); return; }
        uiVar["job"] = j; gReloadChar = true; SU.notify("JobChange"); sfx("ui_move"); }
    void go() { if (enterChar()) { res = "mapa_mundi"; sfx("ui_ok"); } }
    void key(MenuIn& in) override { int c = sel; if (in.left) c = c % 10 ? c - 1 : c + 9; if (in.right) c = c % 10 < 9 ? c + 1 : c - 9; if (in.up || in.down) c = (c + 10) % 20; if (c != sel) pick(c); if (in.l1) job(-1); if (in.r1) job(1); if (in.x) buyUnlock(); if (in.ok || in.start) go(); }
    void click(int i) override { if (i >= 0 && i < 20) { if (i == sel) go(); else pick(i); } if (i == ID_BTN) go(); if (i == ID_BTN + 1) job(-1); if (i == ID_BTN + 2) job(1); if (i == ID_BTN + 3) buyUnlock(); }
    void draw() override {
        auto s = screens.find("selecao_personagem"); if (s != screens.end()) for (size_t i = 0; i < s->second.imgs.size() && i < 4; i++) drawRt(s->second.imgs[i]);
        beginFlat(); grad(0, 0, 640, 15, hx(0x3c5f9c), hx(0x35558c)); text(K(B_OK) + ": jogar   L1/R1: classe   " + K(B_X) + ": liberar com VP   " + K(B_BACK) + ": voltar", 634 - gMeterW, 2, 11, hx(0xcfe0ff), 2); btn("Voltar", 6, 22, 50, 20, K_STEEL, ID_X);
        auto pn = [](float y, float h) { box(64, y + 2, 512, h - 4, hx(0x23282f), 0.9f); box(66, y, 508, h, hx(0x23282f), 0.25f); frame(64, y, 512, h, hx(0x4a5058), 1); }; pn(48, 248); pn(300, 146); spr("dungeon_room_text01", 2, 29, 14, 14, 74, 57, 11, 11); text("Jogar", 90, 56, 13, WHITE); int c = uiVar["char"]; bool own = owned(c);
        if (gDrawChar) { gDrawChar(96 * 1.6f, 62 * 1.6f, 200 * 1.6f, 228 * 1.6f, t); beginFlat(); } if (gSys.st.equippedTitle > 0) imgFit(art("title" + S_(gSys.st.equippedTitle)), 78, 74, 68, 68); if (!own) { panel(128, 268, 126, 22, PILL); text("BLOQUEADO", 191, 272, 13, RED, 1); }
        box(326, 62, 236, 38, hx(0x15191f), 0.7f); text(CHAR_NAME[c], 444, 66, 17, charCol(c), 1); text(own ? "Seu personagem" : "Personagem bloqueado", 444, 85, 11, hx(0x7fc8e8), 1); float y = 108; Col lab = hx(0xf0913a); auto row = [&](const char* k, const std::string& v) { text(k, 332, y, 13, lab); text(v, 432, y, 12, WHITE, 0, 130); y += 19; };
        text("Chaser", 332, y, 13, WHITE); long long need = gSys.chaseExpNeeded(gSys.st.chaseLevel); textO("Lv." + S_(gSys.st.chaseLevel), 432, y - 2, 11, GOLD); bar(432, y + 10, 130, 8, need > 0 ? (float)gSys.st.chaseExp / need : 1, hx(0xf0a33a)); y += 25;
        row("Personagem", CHAR_NAME[c]); text("Classe", 332, y, 13, lab); panel(432, y - 2, 16, 18, uiVar["job"] > 0 ? BSTL : STEELD); text("<", 440, y, 12, WHITE, 1); hot(432, y - 2, 16, 18, ID_BTN + 1); text(jobName(c, uiVar["job"]), 497, y, 12, WHITE, 1, 94); panel(546, y - 2, 16, 18, uiVar["job"] + 1 < jobCount(c) ? BSTL : STEELD); text(">", 554, y, 12, WHITE, 1); hot(546, y - 2, 16, 18, ID_BTN + 2); y += 21;
        if (own) { row("Nível", S_(plLevel)); float f = plLevel >= 85 ? 1 : plExp / fmaxf(1, expNeed(plLevel)); char b[24]; snprintf(b, sizeof b, "%.1f%%", f * 100); text("EXP", 332, y, 13, lab); bar(432, y, 130, 14, f, hx(0xf0a33a), b); y += 19; row("Ataque Total", dots((long)totalPower())); y += 4; auto js = jobStart.find(c * 8 + jobsOf(c) + 1); Col gr = hx(0xb6f23c);
            text("Classes", 332, y, 13, gr); text(S_(jobsOf(c) + 1) + " de " + S_(jobCount(c)) + " liberadas", 432, y, 12, WHITE); y += 19;
            if (js != jobStart.end() && *jobName(c, jobsOf(c) + 1)) { text("Próxima classe", 332, y, 13, gr); text(jobName(c, jobsOf(c) + 1), 432, y, 12, WHITE, 0, 130); y += 18; if (plLevel < js->second.first) para("Pergaminho liberado no nível " + S_(js->second.first), 332, y, 230, 12, SOFT); else if (const MissionDef* m = chainStep(js->second.second)) para(misState[m->id] == 1 ? misGoal(*m) + " " + misProgTxt(*m) : std::string("Compre o pergaminho na Loja e use no Inventário"), 332, y, 230, 12, SOFT, 2); } }
        else if (charProg.empty()) { y = para("Escolha seu primeiro personagem", 332, y, 230, 14, GOLD); para("Os outros são liberados por missões ou com VP. Cada um tem nível, classe e equipamento próprios.", 332, y + 6, 230, 12, SOFT); }
        else { if (const MissionDef* m = chainStep(charStart.count(c) ? charStart[c] : 0)) { y = para("Missão: " + misGoal(*m), 332, y, 230, 12, WHITE, 3); para(misState[m->id] == 1 ? "Progresso: " + misProgTxt(*m) : K(B_OK) + ": aceitar a missão", 332, y + 4, 230, 12, GOLD); } else para("Sem missão de liberação nesta versão", 332, y, 230, 12, SOFT);
            btn("Liberar: " + dots(GEM_VP) + " VP", 366, 248, 160, 24, K_BLUE, ID_BTN + 3); text("Você tem " + dots(cashCoins) + " VP", 446, 276, 11, SOFT, 1); }
        for (int i = 0; i < 20; i++) { float X = 77 + 49 * (i % 10), Y = 311 + 49 * (i / 10); bool on = i == sel; face(i, X, Y, 45, owned(i) || charProg.empty() ? 1 : 0.4f); frame(X - 1, Y - 1, 47, 47, on ? hx(0xffd23c) : hx(0x9aa0a8), on ? 3 : 1); if (owned(i)) textO(S_(lvOf(i)), X + 43, Y + 32, 11, GOLD, 2); hot(X, Y, 45, 45, i); }
        btn(own || charProg.empty() ? "Seleção Completa" : "Ver missão", 256, 415, 128, 24, K_STEEL, ID_BTN, true, 13); }
};

#include "modern_ui2.h"
#include "modern_ui3.h"
static void barGo(Screen& S, const std::string& name, int i) { std::string g = BARGO[i]; if (g.empty()) say(std::string(BARN[i]) + ": só existe no jogo online", false); else if (g != name) { sfx("ui_ok"); S.res = g; } }
#include "modern_ui4.h"
#include "modern_ui5.h"
#include "modern_ui6.h"   // [menus]
#include "craft_ui.h"   // [forja]
#include "modes_ui.h"   // [modos]

static Screen* screenFor(const std::string& n) {
    if (Screen* c = craftScreen(n)) return c;   // [forja]
    static Collection col; static Heroes her; static MainMenu menu; static Missions mis; static Forge forge; static Talents tal; static Options opt; static CharSel sel;
    static Bag bag; static AttrPick apk; static Shop shop; static EscMenu esc; static Special spe, evt; evt.evt = true; static EpicShop epi; static Planner pla; static Fusion fus; static Socket soc; static Runes run; static Chase cha; static Gacha gac; static Sets set; static Rewards rew; static Breakup brk; static Room room; static Crusade cru; if (n == "cruzada") return &cru;   /* [modos] */ static Result rsl; static MapScreen map; if (n.rfind("mapa_", 0) == 0 && screens.count(n)) return &map;
    static EmoteSel ems; static RoomCreate rcr; static Attendance att; if (n == "emote_sel") return &ems; if (n == "criar_sala") return &rcr; if (n == "presenca") return &att;   // [menus]
    static const std::map<std::string, Screen*> k = {{"colecao", &col}, {"cartas_livro", &col}, {"colecao_carta", &col}, {"colecao_titulo", &col}, {"colecao_pet", &col}, {"colecao_herois", &her}, {"colecao_conquista", &her}, {"coordi_colecao", &her}, {"sistemas", &menu}, {"missoes", &mis}, {"forja", &forge}, {"skilltree", &tal}, {"opcoes", &opt}, {"selecao_personagem", &sel},
        {"sala_dungeon", &room}, {"resultado_dungeon", &rsl}, {"inventario", &bag}, {"atributos", &apk}, {"loja", &shop}, {"menu_esc", &esc}, {"hero_dungeon", &spe}, {"missao_evento", &evt}, {"hero_recompensa", &spe}, {"hero_loja", &epi}, {"diaria", &pla}, {"cartas_fusao", &fus}, {"socket", &soc}, {"cartas_auto", &soc}, {"runas", &run}, {"chase", &cha}, {"gacha", &gac}, {"sets", &set}, {"presenca", &rew}, {"growth", &rew}, {"vip", &rew}, {"forja_desmontar", &brk}};
    auto i = k.find(n); return i == k.end() ? nullptr : i->second; }
static bool owns(const std::string& n) { return screenFor(n) != nullptr; }

static std::string run(SDL_Window* win, const std::string& name, bool autoplay, FILE* log) {
    Screen& S = *screenFor(name); S.res.clear(); S.t = 0; tipHas = false; /* [telas] */ S.enter(name); if (log) { fprintf(log, "tela nova %s\n", name.c_str()); fflush(log); }
    if (name != "emote_sel") menuBgm(name == "resultado_dungeon" ? "win" : name.rfind("mapa_", 0) == 0 ? mapBgm(name) : name == "loja" || name == "coordi_colecao" ? "coordishop" : "menu"); Uint64 last = SDL_GetPerformanceCounter(); bool quit = false; static std::set<std::string> shot; hots.clear();
    while (S.res.empty()) {
        Uint64 now = SDL_GetPerformanceCounter(); float dt = fminf(0.1f, float(now - last) / SDL_GetPerformanceFrequency()); last = now; S.t += dt;
        MenuIn in = pollMenu(quit); if (quit) return "exit"; bool cfg = in.cfg; gCurVis -= dt;
        { float ax, ay; stickR(ax, ay); if (ax != 0 || ay != 0) { gScrX = fmaxf(0, fminf(1023, gScrX + ax * 700 * dt)); gScrY = fmaxf(0, fminf(767, gScrY + ay * 700 * dt)); gCurVis = 3; } }
        float mx = gScrX * W / 1024.f, my = gScrY * H / 768.f; int hov = -1; for (auto& h : hots) if (mx >= h.x && mx < h.x + h.w && my >= h.y && my < h.y + h.h) hov = h.id;
        if (hov >= 0 && gCurVis > 0) S.hover(hov);
        if (((in.click || in.start) && gCurVis > 0 && hov == ID_TIPB)) { in.click = in.start = 0; in.tip = 1; } if (in.tip && tipHas) { gTipOn = !gTipOn; sfx("ui_move"); saveGame(); }   // [telas]
        if (in.click && hov >= 0) { if (hov == ID_X) S.res = "back"; else if (hov >= ID_BAR && hov < ID_BAR + 13) barGo(S, name, hov - ID_BAR); else S.click(hov); }
        if (in.start) { if (gCurVis > 0) { if (hov >= ID_BAR && hov < ID_BAR + 13) barGo(S, name, hov - ID_BAR); else if (hov >= ID_TAB && hov < 500000) S.click(hov); else if (hov >= 0 && !S.rclick()) in.ok = 1; } else if (!S.rclick()) in.ok = 1; }   // START = botao direito
        if (in.esc && name.rfind("mapa_", 0) == 0) { sfx("ui_ok"); S.res = "sistemas"; } else if (in.back || in.esc) { sfx("ui_back"); S.res = "back"; } else if (S.res.empty()) S.key(in);
        if (autoplay && S.t > 1.2f && !getenv("GCTEST_MENUKEYS") /* [telas] */) { if (name != "selecao_personagem") S.res = S.autoRes(); else if (enterChar()) S.res = "mapa_mundi"; else return "back"; }
        bool keys = false;   // [port] o FN abre o menu do port; as telas do jogo vao direto para os atalhos
        if (auto* m = dynamic_cast<TileMenu*>(&S)) if (m->cfg) { m->cfg = false; keys = true; }
        if (auto* m = dynamic_cast<Options*>(&S)) if (m->cfg) { m->cfg = false; keys = true; }
        if (keys) { configScreen(win); last = SDL_GetPerformanceCounter(); continue; }
        if (cfg) { portConfig(win); last = SDL_GetPerformanceCounter(); continue; }
        if (gWantMini) { gWantMini = false; runMinigames(win); last = SDL_GetPerformanceCounter(); continue; }
        if (gWantAgit) { gWantAgit = false; runAgit(win); last = SDL_GetPerformanceCounter(); playBgm("menu"); continue; }   // [agit]
        if (getenv("GCTEST_SCREEN") && !getenv("GCTEST_MENUKEYS") && S.t > 1.5f) return "exit";
        S.tick(dt); glViewport(0, 0, W, H); glClearColor(0.03f, 0.04f, 0.09f, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); hots.clear(); beginFlat();
        if (S.dim) { if (gBackOk) quadUV(gBackTex, 0, 0, W, H, 0, 1, 1, -1); box(0, 0, 640, 480, hx(0), ufx::DIM_IN); ufx::opened(); }   // [menus]
        tipAsk = false; S.draw(); beginFlat(); tipHas = tipAsk;   // [telas]
        { static int ph = -1; int b = hov >= ID_TAB && hov < ID_BAR && gCurVis > 0 ? hov : -1; if (b != ph) { ph = b; if (b >= 0) sfx("ui_focus"); } if (b >= 0) for (auto& h : hots) if (h.id == b) { box(h.x + 1, h.y + 1, h.w - 2, h.h - 2, hx(0), SDL_GetMouseState(nullptr, nullptr) & 1 ? ufx::T_PRESS : ufx::T_FOCUS); break; } }   // [menus] tinta e som do foco
        ufx::overlay(dt);   // [menus]
        if (gCurVis > 0) { for (int r = 0; r < 16; r++) rect(mx - 1, H - my - r, (16 - r) * 0.8f + 3, 2, 0, 0, 0); for (int r = 1; r < 14; r++) rect(mx + 1, H - my - r, (14 - r) * 0.8f, 1, 1, 1, 1); }
        drawToast(dt); keyShot();
        if (const char* sh = getenv("GCTEST_MENUSHOT")) if (S.t > 0.6f && shot.insert(name).second) {
            std::vector<uint8_t> px(W * H * 4); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
            if (FILE* sf = fopen((std::string(sh) + name + ".ppm").c_str(), "wb")) { fprintf(sf, "P6\n%d %d\n255\n", W, H); for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, sf); fclose(sf); } }
        texFrame(); present(win); }
    if (name == "loja") static_cast<Shop&>(S).leave();
    if (S.dim) ufx::closed();   // [menus] a tela de baixo clareia
    if (S.res == "sala_dungeon" && name.rfind("mapa_", 0) == 0 && !autoplay) S.res = "criar_sala";   // [menus]
    return S.res;
}
}
