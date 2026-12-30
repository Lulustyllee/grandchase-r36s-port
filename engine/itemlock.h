// itemlock.h - [telas] cadeado dos itens. Vale por item (id), como propriedades, cartas e fortificacao: tranca todas as copias, na bolsa ou equipadas.
// Todo consumo passa por gcsys::Systems::takeItem ou craft::take; os dois recusam item trancado e guardam o id em `hit` para o aviso.
#pragma once
#include <cstdio>
#include <set>
#include <sstream>
#include <string>
namespace itemlock {
inline std::set<int> ids; inline int hit = 0;
inline bool on(int id) { return !ids.empty() && ids.count(id) > 0; }
inline bool block(int id) { if (!on(id)) return false; hit = id; return true; }          // true = trancado, nao pode consumir
inline bool toggle(int id) { if (ids.erase(id)) return false; ids.insert(id); return true; }
inline void moved(int from, int to) { if (ids.erase(from)) ids.insert(to); }              // o item mudou de id (colar fortalecido)
inline void save(FILE* f) { if (ids.empty()) return; fprintf(f, "lock"); for (int i : ids) fprintf(f, " %d", i); fprintf(f, "\n"); }
inline bool loadLine(const std::string& k, std::istringstream& is) { if (k != "lock") return false; int v; while (is >> v) ids.insert(v); return true; }
}
