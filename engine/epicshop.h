// epicshop.h - [telas] Loja de Moedas Epicas: estoque, compra, limite semanal e baus. Dados em game/epic (epic_export.py), transcritos do video do usuario.
// As moedas do Abismo e do Julgamento nao existem na build de 2022: aqui essas abas cobram Moeda Epica pelo mesmo numero [EST].
#pragma once
namespace epic {
enum { COIN = 362080, PIECE = 367110 };
struct Sell { int tab, cur, price, qty, week, filt; std::vector<int> ids; };
inline std::vector<Sell> stock; inline std::map<int, int> attrOf, grade; inline std::set<int> rnd, dead; inline std::map<int, int> bought; inline long long wk = -1;   // bought: linha do estoque -> compras da semana
inline long long week() { return (gcsys::Systems::today() + 3) / 7; }   // vira na segunda-feira
inline void turn() { if (wk != week()) { bought.clear(); wk = week(); } }
inline void save(FILE* f) { turn(); if (bought.empty()) return; fprintf(f, "epwk %lld", wk); for (auto& b : bought) fprintf(f, " %d:%d", b.first, b.second); fprintf(f, "\n"); }
inline bool loadLine(const std::string& k, std::istringstream& is) { if (k != "epwk") return false; is >> wk; int a, b; char c; while (is >> a >> c >> b) bought[a] = b; turn(); return true; }
inline void load(const std::string& root) {   // depois de loadItems/loadPotions
    { std::set<int> had; for (auto& kv : itemDb) had.insert(kv.first); std::string d0 = itemDir; loadItems(root + "/epic"); itemDir = d0; for (auto& kv : itemDb) if (!had.count(kv.first)) sysItemIds.insert(kv.first); }
    std::ifstream f(root + "/epic/shop.txt"); std::string l, k; while (std::getline(f, l)) { std::istringstream q(l); if (!(q >> k)) continue; int a = 0, b = 0;
        if (k == "sell") { Sell s; std::string m, id; q >> s.tab >> m >> s.price >> s.qty >> s.week >> s.filt >> id; s.cur = m == "pedaco" ? PIECE : COIN; std::istringstream z(id); while (std::getline(z, id, ',')) s.ids.push_back(atoi(id.c_str())); stock.push_back(s); }
        else if (k == "attr" && q >> a >> b) { attrOf[a] = b; auto i = itemDb.find(a); if (i != itemDb.end()) i->second.attr = b; }
        else if (k == "grade" && q >> a >> b) grade[a] = b; else if (k == "rnd" && q >> a) { rnd.insert(a); auto i = itemDb.find(a); if (i != itemDb.end()) { i->second.slot = "caixa"; boxDb[a]; } } else if (k == "dead" && q >> a) { dead.insert(a); auto i = itemDb.find(a); if (i != itemDb.end()) i->second.slot = "sistema"; }
        else if (k == "box" && q >> a) { BoxDef d; while (q >> b) d.ids.push_back(b); auto i = itemDb.find(a); if (i != itemDb.end() && !d.ids.empty()) { i->second.slot = "caixa"; boxDb[a] = d; } }
        else if (k == "potion" && q >> a) { Potion p{}; q >> p.hp >> p.mp >> p.cool; p.pct = 1; if (itemDb.count(a) && !potionDb.count(a)) { potionDb[a] = p; potionOrder.push_back(a); } } } }
inline void roll() { for (auto& a : attrOf) if (!gSys.st.itemAttrs.count(a.first)) gSys.rollAttributes(a.first, a.second); }   // propriedades, como nos itens de VP
inline bool only(int id) { return grade.count(id) && sysItemIds.count(id); }   // nao aparece na Loja GP
inline int pick(const Sell& s, int c) { for (int i : s.ids) { auto d = itemDb.find(i); if (d != itemDb.end() && (d->second.ch < 0 || d->second.ch == c)) return i; } return 0; }
inline int left(int i) { turn(); if (!stock[i].week) return 1 << 20; auto b = bought.find(i); return stock[i].week - (b == bought.end() ? 0 : b->second); }
inline int chestCard(int minTier, int maxTier) { std::vector<int> v; for (auto& c : gSys.cards) if (c.second.show && c.second.tier >= minTier && c.second.tier <= maxTier && itemDb.count(c.first)) v.push_back(c.first); return v.empty() ? 0 : v[rand() % v.size()]; }
// Bau do Portal: a descricao original diz "Pedras de Fortificacao, Pergaminhos, Cartas de Monstros Continentais e Lendarias"; as chances ficavam no servidor [EST]
inline std::string open(int id) { int r = rand() % 100, it, n = 1; bool card = id == 1473900; if (!card && r < 45) { it = craft::STONE; n = 3; } else if (!card && r < 65) { it = gcsys::Systems::SCROLL_ITEM; n = 2; } else it = r < 92 ? chestCard(0, 1) : r < 98 ? chestCard(2, 2) : chestCard(3, 9);
    if (!it || !itemDb.count(it)) it = craft::STONE; for (int k = 0; k < n; k++) inventory.push_back(it); std::string s = itemDb[it].name; for (char& c : s) if (c == '_') c = ' '; return "Recebido: " + s + (n > 1 ? " x" + std::to_string(n) : ""); }
}
