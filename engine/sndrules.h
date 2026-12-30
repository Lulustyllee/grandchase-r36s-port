// sndrules.h - regras de som e voz do jogo original (build 2022); ver docs/exe_drops.md. Usa audio.h. Dados: sound/sndrules.txt (tools/sndrules_export.py).
#pragma once
#include "audio.h"
#include <sstream>
#include <set>
namespace snd {
static const int NET = 7;   // quadros de atraso dos sons do personagem local e dos monstros
struct Rnd { std::vector<std::pair<std::string, int>> f; };
struct Data { std::map<std::string, std::vector<std::string>> voz; std::map<std::string, Rnd> rnd; std::map<std::string, bool> uma; std::string who; std::map<std::string, std::string> alias; };   // alias: vaga do golpe -> animacao da skill
inline Data& D() { static Data d; return d; }
inline std::string key(const std::string& a, int fr) { return a + " " + std::to_string(fr); }
inline bool load(const std::string& root) {   // chamar depois de audioLoad: os eventos viram sfx("nome")
    std::string dir = root + "/sound"; FILE* fp = fopen((dir + "/sndrules.txt").c_str(), "r"); if (!fp) return false; Data& d = D(); auto& s = gcaudio::S(); char l[2048];
    while (fgets(l, sizeof l, fp)) { std::istringstream is(l); std::string k, a, b, c; is >> k >> a;
        if (k == "ev") { is >> b; if (!s.sfxFile.count(a)) { s.sfxFile[a] = "cs/" + b; gcaudio::Clip cl; if (s.ok && gcaudio::loadClip(dir + "/cs/" + b, cl)) { SDL_LockAudioDevice(s.dev); s.sfx[a] = std::move(cl); SDL_UnlockAudioDevice(s.dev); } } }
        else if (k == "buf") { int n = 10; is >> n; s.copies[a] = n; }
        else if (k == "voz") { is >> b; auto& v = d.voz[a + ":" + b]; while (is >> c) v.push_back(c); }
        else if (k == "rnd") { int fr; is >> b >> fr; Rnd r; while (is >> c) { size_t p = c.rfind(':'); if (p != std::string::npos) r.f.push_back({c.substr(0, p), atoi(c.c_str() + p + 1)}); } d.rnd[a + ":" + key(b, fr)] = r; }
        else if (k == "uma") { int fr; is >> b >> fr >> c; d.uma[a + ":" + key(b, fr) + " " + c] = true; } }
    fclose(fp); for (auto& kv : s.sfx) { auto f = s.sfxFile.find(kv.first); if (f != s.sfxFile.end()) kv.second.copies = gcaudio::copiesOf(f->second); }
    return true; }
// personagem atual ("5_2" ou "5"); junta em fs os arquivos (cs/...) que as regras podem tocar
inline void setChar(int cid, int job, std::set<std::string>& fs) { Data& d = D(); d.who = std::to_string(cid); if (job > 0 && d.voz.count(d.who + "_" + std::to_string(job) + ":ah")) d.who += "_" + std::to_string(job);
    std::string p = d.who + ":"; for (auto i = d.voz.lower_bound(p); i != d.voz.end() && !i->first.compare(0, p.size(), p); ++i) for (auto& f : i->second) fs.insert("cs/" + f);
    for (auto i = d.rnd.lower_bound(p); i != d.rnd.end() && !i->first.compare(0, p.size(), p); ++i) for (auto& f : i->second.f) if (f.first != "-") fs.insert("cs/" + f.first); }
// fala por evento: ah (dano, sorteio), ahh (morte), ahhh (morte em buraco), stand (volta a ficar de pe), atk (golpe ao levantar). Sem intervalo minimo, como no original
inline bool say(const char* ev) { auto i = D().voz.find(D().who + ":" + ev); if (i == D().voz.end() || i->second.empty()) return false; const std::string& f = i->second[rand() % i->second.size()];
    if (getenv("GCTEST_SNDDBG")) fprintf(stderr, "voz %s %s -> %s\n", D().who.c_str(), ev, f.c_str()); return playSfxEx(("@cs/" + f).c_str(), 1, NET); }
// som marcado num quadro da animacao: resolve o sorteio e o "nao repetir se ainda toca"
inline void frame(const std::string& anim, int fr, const std::string& file) { Data& d = D(); auto al = d.alias.find(anim); std::string k = d.who + ":" + key(al == d.alias.end() ? anim : al->second, fr); std::string f = file; auto r = d.rnd.find(k);
    if (r != d.rnd.end() && !r->second.f.empty()) { auto& g = r->second.f; const std::string* first = nullptr; bool in = false; int tot = 0; for (auto& q : g) { if (!first && q.first != "-") first = &q.first; if (q.first == file) in = true; tot += q.second; }
        if (in) { if (!first || file != *first) return; int n = rand() % (tot > 0 ? tot : 1); for (auto& q : g) if ((n -= q.second) < 0) { f = q.first; break; } if (f == "-") return; } }
    if (getenv("GCTEST_SNDDBG")) fprintf(stderr, "som %s q%d %s -> %s\n", anim.c_str(), fr, file.c_str(), f.c_str());
    playSfxEx(("@cs/" + f).c_str(), 1, NET, d.uma.count(k + " " + file) > 0); }
// controle de volume: posicao p (0..1) <-> ganho; a escala e em dB, de -50 a 0
inline float gain(float p) { return p <= 0.001f ? 0 : p >= 1 ? 1 : powf(10, -2.5f * (1 - p)); }
inline float pos(float g) { return g <= 0.0032f ? 0 : g >= 1 ? 1 : 1 + log10f(g) / 2.5f; }
}
