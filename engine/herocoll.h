// Colecao de Herois: bonus de conta por classe liberada + marcos de nivel 85 + conquistas de grupo.
// Numeros lidos do video do jogo original (converted/progress/herocoll.txt); [INF] nos comentarios do arquivo.
#pragma once
#include <map>
#include <string>
#include <vector>
#include <set>
#include <cstdio>
#include <cstring>
#include <sstream>
namespace herocoll {
typedef std::vector<std::pair<std::string, float>> Bonus;
struct Group { std::string key, name; std::vector<int> chars; int goal = 0, gp = 0, vp = 0; };
static std::map<int, Bonus> cls; static std::vector<std::pair<int, Bonus>> lv85; static std::vector<Group> groups; static std::set<std::string> claimed; static int page = 0;
static void load(const std::string& path) {
    FILE* f = fopen(path.c_str(), "r"); if (!f) return; char l[1024];
    while (fgets(l, sizeof l, f)) { std::string s = l, cm; size_t h = s.find('#'); if (h != std::string::npos) { cm = s.substr(h + 1); s = s.substr(0, h); }
        std::istringstream is(s); std::string k, t; is >> k; auto rest = [&](Bonus& b) { while (is >> t) { size_t e = t.find('='); if (e != std::string::npos) b.push_back({t.substr(0, e), (float)atof(t.c_str() + e + 1)}); } };
        if (k == "hero") { int c = -1, j = -1; is >> c >> j; if (c >= 0 && j >= 0) rest(cls[c * 8 + j]); }
        else if (k == "level85") { int n = 0; is >> n; Bonus b; rest(b); lv85.push_back({n, b}); }
        else if (k == "group") { Group g; is >> g.key; while (is >> t) { if (!t.compare(0, 6, "chars=")) { std::istringstream cs(t.substr(6)); std::string q; while (std::getline(cs, q, ',')) if (!q.empty() && isdigit((unsigned char)q[0])) g.chars.push_back(atoi(q.c_str())); }
                else if (!t.compare(0, 5, "goal=")) g.goal = atoi(t.c_str() + 5); else if (!t.compare(0, 3, "gp=")) g.gp = atoi(t.c_str() + 3); else if (!t.compare(0, 3, "vp=")) g.vp = atoi(t.c_str() + 3); }
            size_t p = cm.find('('); g.name = cm.substr(0, p); while (!g.name.empty() && (g.name[0] == ' ')) g.name.erase(0, 1); while (!g.name.empty() && (unsigned char)g.name.back() <= 32) g.name.pop_back();
            int mx = 85 * (int)g.chars.size(); if (g.goal > mx || g.goal <= 0) g.goal = mx;   // personagens que nao existem nesta build ficam de fora da meta
            if (!g.chars.empty()) groups.push_back(g); } }
    fclose(f);
}
static std::string text(const Bonus& b) { static const std::map<std::string, const char*> N = {{"atk", "Ataque"}, {"def", "Defesa"}, {"hp", "Vitalidade"}, {"satk", "Ataque Especial"}, {"sdef", "Defesa Especial"}, {"crit", "Acerto Crítico"}, {"critdmg", "Dano Crítico"}, {"critres", "Dano Crítico Recebido"}, {"exp", "Ganho de EXP"}};
    std::string o; for (auto& q : b) { auto n = N.find(q.first); char v[32]; bool pc = q.first == "crit" || q.first == "critdmg" || q.first == "critres" || q.first == "exp"; snprintf(v, sizeof v, pc ? " %+.4g%%" : " %+.4g", q.second); o += (o.empty() ? "" : "\n") + std::string(n == N.end() ? q.first.c_str() : n->second) + v; } return o; }
// soma: jobs(c) = maior classe liberada (-1 = sem o personagem), lv(c) = nivel
template <class J, class L> static std::map<std::string, float> total(J jobs, L lv) {
    std::map<std::string, float> t; int n85 = 0; for (int c = 0; c < 20; c++) if (jobs(c) >= 0 && lv(c) >= 85) n85++;
    for (auto& q : cls) if (jobs(q.first / 8) >= q.first % 8) for (auto& b : q.second) t[b.first] += b.second;
    for (auto& q : lv85) if (n85 >= q.first) for (auto& b : q.second) t[b.first] += b.second; return t; }
template <class L> static int progress(const Group& g, L lv) { int s = 0; for (int c : g.chars) s += lv(c); return s; }
}
