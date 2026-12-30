// audio.h - som do GC no R36S. Header unico sobre SDL2 audio. Em UM .cpp: #include "audio.h".
// API: audioInit(), audioLoad(dir), playBgm(nome), playSfx(evento), audioShutdown()
// dir = converted/sound (contem sound.txt: "bgm <nome> <arq>" / "sfx <evento> <arq>").
// SFX (wav/ogg) sao decodificados na carga (16-bit estereo 44100). BGM (mp3/wav) em streaming, em loop.
#pragma once
#include <SDL.h>
#include <string>
#include <vector>
#include <map>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cmath>
#define DR_MP3_IMPLEMENTATION
#include "third_party/dr_mp3.h"
#define DR_WAV_IMPLEMENTATION
#include "third_party/dr_wav.h"
#define STB_VORBIS_NO_PUSHDATA_API
#include "third_party/stb_vorbis.c"

namespace gcaudio {
static const int RATE = 44100, NVOICE = 20;   // [drops] eram 12
struct Clip { std::vector<short> pcm; int ch = 2, rate = RATE; int copies = 10; };   // taxa/canais do arquivo; convertido na mixagem (economiza RAM)
struct Voice { const Clip* c = nullptr; size_t pos = 0; unsigned frac = 0; float vol = 1; int wait = 0; };   // [drops] wait = amostras ate comecar
struct State {
    SDL_AudioDeviceID dev = 0; bool ok = false;
    std::string dir; std::map<std::string, std::string> bgmFile, sfxFile;
    std::map<std::string, Clip> sfx;
    Voice v[NVOICE];
    std::map<std::string, int> copies; bool bgmOnce = false, dbg = getenv("GCTEST_SNDDBG") != nullptr; int peak = 0, outPeak = 0, clipped = 0, maxV = 0, plays = 0, reused = 0, stolen = 0, skipped = 0;   // [drops] copias por arquivo; musica sem repetir; medidas
    drmp3* mp3 = nullptr; bool mp3Open = false; struct Kept { std::string name; drmp3* d; }; std::vector<Kept> kept;   // faixas pausadas: voltam do ponto em que estavam
    std::string curBgm, mp3Path;
    drwav wav; bool wavOpen = false;
    float bgmVol = 0.6f, sfxVol = 0.9f; float vozVol = 1; bool bgmOn = false;
};
inline State& S() { static State s; return s; }

static inline void toStereo(std::vector<short>& out, const short* in, size_t frames, int ch, int rate) {
    double step = (double)rate / RATE; size_t n = (size_t)(frames / step);
    out.resize(n * 2);
    for (size_t i = 0; i < n; i++) {
        size_t s = (size_t)(i * step); if (s >= frames) s = frames - 1;
        short l = in[s * ch], r = ch > 1 ? in[s * ch + 1] : l;
        out[i * 2] = l; out[i * 2 + 1] = r;
    }
}
inline int copiesOf(const std::string& p) { auto& m = S().copies; if (m.empty()) return 10; auto i = m.find(p.substr(p.find_last_of('/') + 1)); return i == m.end() ? 10 : i->second; }   // [drops]
inline bool loadClip(const std::string& p, Clip& c) {
    c.copies = copiesOf(p);   // [drops]
    std::string e = p.size() > 4 ? p.substr(p.size() - 4) : "";
    for (auto& ch : e) ch = (char)tolower(ch);
    if (e == ".ogg") {
        int ch, rate; short* d; int n = stb_vorbis_decode_filename(p.c_str(), &ch, &rate, &d);
        if (n <= 0) return false; c.pcm.assign(d, d + (size_t)n * ch); c.ch = ch; c.rate = rate; free(d); return true;
    }
    unsigned ch, rate; drwav_uint64 n;
    drwav_int16* d = drwav_open_file_and_read_pcm_frames_s16(p.c_str(), &ch, &rate, &n, nullptr);
    if (!d) return false; c.pcm.assign(d, d + (size_t)n * ch); c.ch = (int)ch; c.rate = (int)rate; drwav_free(d, nullptr); return true;
}
inline void closeBgm() {
    State& s = S();
    if (s.mp3Open) { if (!s.bgmOnce && !s.curBgm.empty()) { s.kept.push_back({s.curBgm, s.mp3}); if (s.kept.size() > 3) { drmp3_uninit(s.kept[0].d); delete s.kept[0].d; s.kept.erase(s.kept.begin()); } } else { drmp3_uninit(s.mp3); delete s.mp3; } s.mp3 = nullptr; s.mp3Open = false; }
    if (s.wavOpen) { drwav_uninit(&s.wav); s.wavOpen = false; }
}
// le frames estereo S16 @44100 do BGM; reinicia no fim (loop)
inline size_t readBgm(short* out, size_t frames) {
    State& s = S(); size_t got = 0; int retry = 0;
    while (got < frames && retry < 2) {
        size_t n = 0;
        if (s.mp3Open) {
            static std::vector<float> tmp; tmp.resize((frames - got) * 2);
            if (s.mp3->sampleRate == (drmp3_uint32)RATE) n = (size_t)drmp3_read_pcm_frames_f32(s.mp3, frames - got, tmp.data());
            else {   // faixa em outra taxa (2 das 130 do jogo): interpola para 44100
                static std::vector<float> in; static double pos = 0; static float a[2], b[2]; double st = s.mp3->sampleRate / (double)RATE; size_t w = frames - got, need = (size_t)(pos + w * st), k = 0;
                in.resize(need * 2 + 2); size_t m = need ? (size_t)drmp3_read_pcm_frames_f32(s.mp3, need, in.data()) : 0;
                for (; n < w; n++) {
                    double q = pos + st; size_t adv = (size_t)q; if (k + adv > m) break;
                    for (; adv; adv--, k++) { a[0] = b[0]; a[1] = b[1]; b[0] = in[k * 2]; b[1] = in[k * 2 + 1]; }
                    pos = q - (size_t)q; for (int c = 0; c < 2; c++) tmp[n * 2 + c] = a[c] + (b[c] - a[c]) * (float)pos;
                }
            }
            for (size_t i = 0; i < n * 2; i++) { float f = tmp[i]; f = f > 1 ? 1 : (f < -1 ? -1 : f); out[got * 2 + i] = (short)(f * 32767); }
        } else if (s.wavOpen) {
            static std::vector<short> tmp; tmp.resize((frames - got) * s.wav.channels);
            n = (size_t)drwav_read_pcm_frames_s16(&s.wav, frames - got, tmp.data());
            for (size_t i = 0; i < n; i++) { short l = tmp[i * s.wav.channels]; out[(got + i) * 2] = l; out[(got + i) * 2 + 1] = s.wav.channels > 1 ? tmp[i * s.wav.channels + 1] : l; }
        } else return got;
        got += n;
        if (n == 0 && s.bgmOnce) { s.bgmOn = false; break; }   // [drops] vitoria/derrota tocam uma vez
        if (n == 0) { if (s.mp3Open) drmp3_seek_to_pcm_frame(s.mp3, 0); else drwav_seek_to_pcm_frame(&s.wav, 0); retry++; }
    }
    return got;
}
inline void callback(void*, Uint8* stream, int len) {
    State& s = S(); int frames = len / 4; short* o = (short*)stream;
    static std::vector<int> acc; acc.assign(frames * 2, 0);
    static std::vector<short> bg; bg.assign(frames * 2, 0);
    if (s.bgmOn && (s.mp3Open || s.wavOpen)) {
        size_t g = readBgm(bg.data(), frames); int vv = (int)(s.bgmVol * 256);
        for (size_t i = 0; i < g * 2; i++) acc[i] += bg[i] * vv >> 8;
    }
    int act = 0; for (auto& v : s.v) {
        if (!v.c) continue; if (v.wait >= frames) { v.wait -= frames; continue; } int i0 = v.wait; v.wait = 0; act++; int vv = (int)(v.vol * s.sfxVol * 256); int ch = v.c->ch; size_t tot = v.c->pcm.size() / ch; const short* p = v.c->pcm.data(); unsigned step = (unsigned)((unsigned long long)v.c->rate * 65536 / RATE);
        for (int i = i0; i < frames && v.pos < tot; i++) { size_t a = v.pos * ch, b = v.pos + 1 < tot ? a + ch : a; int f = v.frac >> 1;
            for (int k = 0; k < 2; k++) { int q = ch > 1 ? k : 0; acc[i * 2 + k] += (p[a + q] + ((p[b + q] - p[a + q]) * f >> 15)) * vv >> 8; }
            v.frac += step; v.pos += v.frac >> 16; v.frac &= 65535; }
        if (v.pos >= tot) v.c = nullptr;
    }
    if (act > s.maxV) s.maxV = act; int bp = 0;
    for (int i = 0; i < frames * 2; i++) { int q = acc[i] < 0 ? -acc[i] : acc[i]; if (q > bp) bp = q; }
    // [drops] protecao da engine (nao e regra do original): bloco muito acima do limite (mais de 4 dB) e abaixado por inteiro; ate ai a onda corta, como no original
    static float g0 = 1; float need = bp > 50000 ? 50000.f / bp : 1, g1 = need < g0 ? need : fminf(need, g0 + 0.08f); if (bp > s.peak) { s.peak = bp; if (s.dbg && bp > 60000) { fprintf(stderr, "soma alta %d:", bp); for (auto& v : s.v) if (v.c && v.pos) for (auto& q : s.sfx) if (&q.second == v.c) fprintf(stderr, " %s@%d", q.first.c_str(), (int)v.pos); fprintf(stderr, "\n"); } } if (need < 1) s.clipped++;
    int ga = (int)((need < g0 ? need : g0) * 4096), gb = (int)(g1 * 4096); g0 = g1;
    for (int i = 0; i < frames * 2; i++) { int g = ga + (gb - ga) * (i / 2) / frames; int x = g >= 4096 ? acc[i] : (int)((long long)acc[i] * g >> 12); int q = x < 0 ? -x : x; if (q > s.outPeak) s.outPeak = q; o[i] = (short)(x > 32767 ? 32767 : (x < -32768 ? -32768 : x)); }
}
} // namespace gcaudio

inline bool audioInit() {
    using namespace gcaudio; State& s = S(); if (s.ok) return true;
    if (!(SDL_WasInit(SDL_INIT_AUDIO)) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return false; }
    SDL_AudioSpec w{}, h{}; w.freq = RATE; w.format = AUDIO_S16SYS; w.channels = 2; w.samples = 1024; w.callback = callback;
    s.dev = SDL_OpenAudioDevice(nullptr, 0, &w, &h, 0);   // sem mudancas permitidas: SDL converte
    if (!s.dev) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return false; }
    s.ok = true; SDL_PauseAudioDevice(s.dev, 0); return true;
}
inline int audioLoad(const char* dir) {   // devolve numero de entradas lidas
    using namespace gcaudio; State& s = S(); s.dir = dir;
    std::string f = s.dir + "/sound.txt"; FILE* fp = fopen(f.c_str(), "r"); if (!fp) return 0;
    char line[512]; int n = 0;
    std::vector<std::pair<std::string, std::string>> todo;
    while (fgets(line, sizeof line, fp)) {
        char k[16], name[200], file[300]; int off = 0;   // arquivo = resto da linha (pode ter espacos)
        if (sscanf(line, "%15s %199s %n", k, name, &off) != 2 || !off) continue;
        snprintf(file, sizeof file, "%s", line + off); file[strcspn(file, "\r\n")] = 0; if (!file[0]) continue;
        if (!strcmp(k, "bgm")) { s.bgmFile[name] = file; n++; }
        else if (!strcmp(k, "sfx")) { s.sfxFile[name] = file; n++; }
    }
    fclose(fp);
    std::map<std::string, std::string> loaded;   // arquivo -> primeiro evento (evita decodificar duplicado)
    SDL_LockAudioDevice(s.dev);
    for (auto& kv : s.sfxFile) {
        auto it = loaded.find(kv.second);
        if (it != loaded.end()) { s.sfx[kv.first] = s.sfx[it->second]; continue; }
        Clip c; if (loadClip(s.dir + "/" + kv.second, c)) { s.sfx[kv.first] = std::move(c); loaded[kv.second] = kv.first; }
    }
    SDL_UnlockAudioDevice(s.dev);
    return n;
}
// sons do personagem atual: carrega os arquivos (relativos a dir) sob a chave "@arquivo" e descarta os que sairam
inline void audioCharClips(const std::vector<std::string>& files) {
    using namespace gcaudio; State& s = S(); if (!s.ok) return; std::map<std::string, Clip> nw;
    for (auto& f : files) { std::string k = "@" + f; if (!s.sfx.count(k) && !nw.count(k)) { Clip c; if (loadClip(s.dir + "/" + f, c)) nw[k] = std::move(c); } }
    SDL_LockAudioDevice(s.dev);
    for (auto it = s.sfx.begin(); it != s.sfx.end();) { bool keep = it->first[0] != '@'; if (!keep) for (auto& f : files) if (it->first.compare(1, std::string::npos, f) == 0) { keep = true; break; }
        if (keep) { ++it; continue; } for (auto& v : s.v) if (v.c == &it->second) v.c = nullptr; it = s.sfx.erase(it); }
    for (auto& kv : nw) s.sfx[kv.first] = std::move(kv.second);
    SDL_UnlockAudioDevice(s.dev);
}
// [drops] delay em quadros (55/s); once = nao toca se o mesmo som ainda estiver tocando. Copias esgotadas: recomeca uma ao acaso
inline bool playSfxEx(const char* ev, float vol = 1.f, int delay = 0, bool once = false) {
    using namespace gcaudio; State& s = S(); if (!s.ok) return false;
    auto it = s.sfx.find(ev); if (it == s.sfx.end() || it->second.pcm.empty()) return false;
    SDL_LockAudioDevice(s.dev);
    Voice* t = nullptr;
    static const bool dbg = getenv("GCTEST_SNDDBG") != nullptr; if (dbg) fprintf(stderr, "toca %u %s d=%d\n", SDL_GetTicks(), ev, delay);
    int busy = 0; for (auto& v : s.v) if (v.c == &it->second) busy++;
    if (once && busy) { s.skipped++; SDL_UnlockAudioDevice(s.dev); return true; }
    s.plays++; if (busy >= it->second.copies) { int k = rand() % busy; for (auto& v : s.v) if (v.c == &it->second && k-- == 0) { t = &v; break; } s.reused++; }
    if (!t) for (auto& v : s.v) if (!v.c) { t = &v; break; }
    if (!t) { s.stolen++; t = &s.v[0]; for (auto& v : s.v) if (v.pos > t->pos) t = &v; }   // rouba a mais avancada
    t->c = &it->second; t->pos = 0; t->frac = 0; if (ev[0] == '@' && (strstr(ev, "oice") || strstr(ev, "@br") || strstr(ev, "@kr") || strstr(ev, "@us"))) vol *= s.vozVol; t->vol = vol; t->wait = delay * RATE / 55;
    SDL_UnlockAudioDevice(s.dev); return true;
}
inline void playSfx(const char* ev, float vol = 1.f) { playSfxEx(ev, vol); }
inline void sfxFile(const std::string& path, float vol = 1.f) {   // arquivo avulso (minijogos): carrega na primeira vez e fica como "#caminho"
    using namespace gcaudio; State& s = S(); if (!s.ok) return; std::string k = "#" + path;
    if (!s.sfx.count(k)) { Clip c; if (!loadClip(path, c)) c.pcm.clear(); SDL_LockAudioDevice(s.dev); s.sfx[k] = std::move(c); SDL_UnlockAudioDevice(s.dev); }
    playSfx(k.c_str(), vol);
}
inline void playBgm(const char* nome, bool once = false) {   // nome == "" ou nullptr para parar; mesma faixa nao reinicia
    using namespace gcaudio; State& s = S(); if (!s.ok) return;
    std::string n = nome ? nome : "";
    if (n == s.curBgm && (s.bgmOn || s.bgmOnce)) return;
    SDL_LockAudioDevice(s.dev);
    s.bgmOn = false; closeBgm(); s.curBgm = n; s.bgmOnce = once;
    if (s.dbg) { bool k = false; for (auto& q : s.kept) k |= q.name == n; fprintf(stderr, "faixa %s%s\n", n.c_str(), k ? " (continua)" : " (do inicio)"); }
    auto it = s.bgmFile.find(n);
    if (!n.empty() && it != s.bgmFile.end()) {
        std::string p = n[0] == '#' ? it->second : s.dir + "/" + it->second, e = p.size() > 4 ? p.substr(p.size() - 4) : "";
        for (auto& ch : e) ch = (char)tolower(ch);
        if (e == ".mp3") {
            for (size_t i = 0; i < s.kept.size(); i++) if (s.kept[i].name == n) { if (once) { drmp3_uninit(s.kept[i].d); delete s.kept[i].d; } else { s.mp3 = s.kept[i].d; s.mp3Open = true; } s.kept.erase(s.kept.begin() + i); break; }
            if (!s.mp3Open) { s.mp3 = new drmp3; s.mp3Open = drmp3_init_file(s.mp3, p.c_str(), nullptr) != 0; if (!s.mp3Open) { delete s.mp3; s.mp3 = nullptr; } }
        } else if (e == ".wav") s.wavOpen = drwav_init_file(&s.wav, p.c_str(), nullptr) != 0;
        s.bgmOn = s.mp3Open || s.wavOpen;
    }
    SDL_UnlockAudioDevice(s.dev);
}
inline void forgetBgm() {   // ao entrar numa fase as musicas dos menus recomecam na volta
    using namespace gcaudio; State& s = S(); if (!s.ok) return; SDL_LockAudioDevice(s.dev); for (auto& k : s.kept) { drmp3_uninit(k.d); delete k.d; } s.kept.clear(); SDL_UnlockAudioDevice(s.dev); }
inline void menuBgm(const char* n) {   // janela dentro dos menus: se ja toca uma musica de menu ou de mapa, ela continua
    static const char* K[] = {"menu", "world", "coordishop", "bermesiah", "silverland", "elia", "xenia", "atum", "achaemedia", "frost", "trivia"}; auto& s = gcaudio::S();
    if (!strcmp(n, "menu") && s.bgmOn) for (auto k : K) if (s.curBgm == k) return;
    playBgm(n); }
inline void audioStats() { auto& s = gcaudio::S(); fprintf(stderr, "som: tocados=%d vozes_max=%d soma=%d apos_limite=%d blocos_abaixados=%d copias_reusadas=%d roubadas=%d nao_repetidos=%d\n", s.plays, s.maxV, s.peak, s.outPeak, s.clipped, s.reused, s.stolen, s.skipped); }   // [drops]
inline void audioShutdown() {
    using namespace gcaudio; State& s = S(); if (!s.ok) return; if (getenv("GCTEST_SNDDBG")) audioStats();
    SDL_CloseAudioDevice(s.dev); closeBgm(); s.sfx.clear(); s.ok = false;
}
inline void playBgmFile(const std::string& path) {   // musica fora do indice (minijogos)
    using namespace gcaudio; State& s = S(); if (!s.ok) return; std::string k = "#" + path; if (!s.bgmFile.count(k)) { SDL_LockAudioDevice(s.dev); s.bgmFile[k] = path; SDL_UnlockAudioDevice(s.dev); }
    playBgm(k.c_str());
}
