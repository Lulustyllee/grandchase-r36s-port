// dungmis.h - [telas] missoes que valem numa dungeon. A mesma regra serve para a sala, o "Q" do mapa e a contagem dentro da fase.
// Incluido no gcgame.cpp logo antes de missionEvent. dunglv.txt = niveis dos monstros de cada dungeon (dunglv_gen.py, lido dos stage.txt).
#pragma once
namespace dmis {
inline int dung(const std::string& stage) {   // estagio "nome_NN" -> id da dungeon
    size_t u = stage.find_last_of('_'); if (u == std::string::npos) return -1; auto e = dungIds.find(stage); if (e != dungIds.end()) return e->second;
    for (auto& d : dungIds) if (d.first.size() == u + 3 && d.first.compare(0, u + 1, stage, 0, u + 1) == 0) return d.second; return -1; }
inline const std::vector<int>& levels(int d) {
    static std::map<int, std::vector<int>> m; static bool ok = false; static const std::vector<int> none;
    if (!ok) { ok = true; std::ifstream f(gRoot + "/stages/_mon/dunglv.txt"); std::string l; while (std::getline(f, l)) { std::istringstream q(l); int g, v; if (q >> g) while (q >> v) m[g].push_back(v); } }
    auto i = m.find(d); return i == m.end() ? none : i->second; }
inline bool mine(const MissionDef& m) { return m.ch < 0 || m.ch == uiVar["char"]; }
inline bool here(const MissionDef& m, int d) {   // jogar a dungeon d faz esta missao andar?
    if (d < 0 || !mine(m) || (m.mode >= 0 && m.mode != d)) return false;
    if (m.kind == "clear" || m.kind == "play") return m.target == d;
    if (m.kind == "kill") { auto i = monDung.find(m.target); if (i == monDung.end()) return m.mode == d; for (int q : i->second) if (q == d) return true; return false; }
    if (m.kind == "level") { for (int v : levels(d)) if (abs(v - plLevel) <= m.target) return true; } return false; }
inline std::set<int> fresh; inline bool ended = false;   // missoes que ficaram prontas nesta fase; ended = a fase foi vencida: a janela abre sozinha uma vez no mapa
inline bool ready(const MissionDef& m) { auto p = misProg.find(m.id); return (p == misProg.end() ? 0 : p->second) >= m.need; }
// aceitas que valem em d: as prontas primeiro, depois as proprias da dungeon e por fim as gerais
inline void list(int d, std::vector<const MissionDef*>& v) { v.clear(); for (int pass = 0; pass < 3; pass++) for (auto& s : misState) { if (s.second != 1) continue; const MissionDef* m = misById(s.first); if (!m || !here(*m, d)) continue; int k = ready(*m) ? 0 : m->kind != "level" && (m->mode == d || m->kind != "kill") ? 1 : 2; if (k == pass) v.push_back(m); } }
inline bool popup() { if (!ended) return false; ended = false; bool r = false; for (int id : fresh) { auto s = misState.find(id); const MissionDef* m = misById(id); if (s != misState.end() && s->second == 1 && m && mine(*m) && ready(*m)) r = true; } fresh.clear(); return r; }
inline bool any(int d) { for (auto& s : misState) if (s.second == 1) { const MissionDef* m = misById(s.first); if (m && here(*m, d)) return true; } return false; }
// primeira entrada em um mapa: desafios dele que faltam aceitar (as gerais, que valem em qualquer lugar, ficam de fora). Vale uma vez por personagem e mapa; fica no save
inline void pend(int d, std::vector<const MissionDef*>& v) { v.clear(); if (d < 0) return; for (auto& m : missionDb) { auto s = misState.find(m.id); if ((s != misState.end() && s->second) || m.kind == "level" || m.lv > plLevel || !here(m, d) || !misAvail(m) || !misReach(m)) continue; v.push_back(&m); } misSort(v); }
inline bool first(int d) { if (d < 0 || !charProg.count(gActive)) return false; auto& c = charProg[gActive]; if (c.seen.count(d) || c.clr.count(d)) return false; std::vector<const MissionDef*> v; pend(d, v); c.seen.insert(d); saveGame(); return !v.empty(); }
}
