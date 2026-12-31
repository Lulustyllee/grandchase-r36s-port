// hudfont.h: texto do HUD nitido em 640x480. Cada tamanho (8..24 px) e assado na escala exata, em vez de reduzir o atlas de 28 px (que quebrava os digitos).
#pragma once
namespace hudfont {
struct Sz { stbtt_bakedchar c[224]; GLuint tex = 0; float s = 1; int w = 256, h = 256; };   // s: pixels reais por pixel do jogo (screen.h)
static std::vector<unsigned char> ttf;
static void init(const std::string& fallback) { std::string p = fallback; size_t q = p.rfind("font.ttf"); if (q != std::string::npos) p.replace(q, 8, "font2.ttf"); ttf = readFile(p); if (ttf.empty()) ttf = readFile(fallback); }
static Sz* get(float px) {
    if (ttf.empty() || px > 24.5f) return nullptr; int z = std::max(8, (int)roundf(px)); static Sz m[25]; Sz& f = m[z]; if (f.tex && f.s == tela::scale) return &f; if (f.tex) { glDeleteTextures(1, &f.tex); f.tex = 0; } f.s = tela::scale;
    int w = z > 15 ? 512 : 256, h = 256; std::vector<unsigned char> a, la;
    while (true) { a.assign(w * h, 0); if (stbtt_BakeFontBitmap(ttf.data(), 0, z * 0.98f * f.s, a.data(), w, h, 32, 224, f.c) > 0 || f.s <= 1 || h >= 2048) break; if (w > h) h = w; else w *= 2; } la.assign(a.size() * 2, 0); f.w = w; f.h = h;
    for (size_t i = 0; i < a.size(); i++) { la[i * 2] = 255; la[i * 2 + 1] = (unsigned char)std::min(255.f, powf(a[i] / 255.f, 0.8f) * 255); }
    glGenTextures(1, &f.tex); glBindTexture(GL_TEXTURE_2D, f.tex); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, w, h, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, la.data()); return &f; }
static float width(Sz& f, const std::string& s) { float w = 0; for (size_t i = 0; i < s.size();) { unsigned c = nextCh(s, i); if (c >= 32 && c < 256) w += f.c[c - 32].xadvance; } return w / f.s; }
static void draw(Sz& f, const std::string& s, float x, float y, float r, float g, float b, float a) {
    const float S = f.s; x = roundf(x * S); y = roundf(y * S); glUniform4f(fTint, r, g, b, a); glBindTexture(GL_TEXTURE_2D, f.tex);
    for (size_t i = 0; i < s.size();) { unsigned ch = nextCh(s, i); if (ch < 32 || ch > 255) continue; const stbtt_bakedchar& q = f.c[ch - 32]; float gw = q.x1 - q.x0, gh = q.y1 - q.y0;
        if (gw > 0) { float m[16] = {2 * gw / (W * S), 0, 0, 0, 0, 2 * gh / (H * S), 0, 0, 0, 0, 1, 0, 2 * (roundf(x) + roundf(q.xoff)) / (W * S) - 1, 2 * (y - (roundf(q.yoff) + gh)) / (H * S) - 1, 0.99f, 1};
            glUniformMatrix4fv(fMVP, 1, GL_FALSE, m); glUniform4f(fUV, q.x0 / (float)f.w, q.y0 / (float)f.h, gw / f.w, gh / f.h); glDrawArrays(GL_TRIANGLE_STRIP, 0, 4); }
        x += q.xadvance; } }
}
