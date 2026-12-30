// itens3.h [itens]: correcoes de itens (items/ajustes.txt), prazo e Clube GC, sorteio de drops, linhas do bonus de conjunto.
// Incluido no gcgame.cpp antes de sysBonus(). Dados e origem de cada numero: docs/exe_itens3.md. [EST] = estimado.
#pragma once
namespace itn {
static std::map<int, int> plus, reviveN; static std::map<int, float> lifeDays; static std::set<int> noShop, fixedAttr, rareIds; static std::map<int, std::pair<int, float>> clubItems;   // item -> (dias, VP)
static std::map<int, std::vector<gcsys::Effect>> fxAttr; static std::map<int, std::string> setName; static std::map<int, long long> until; static long long clubEnd = 0; static int revUsed = 0; static bool keepRev = false; static float hpD = 0, mpD = 0;
static long long now() { return (long long)time(nullptr); }
static bool club() { return clubEnd > now(); }
static std::string left(long long t) { long long s = t - now(); if (s <= 0) return "vencido"; return s >= 172800 ? std::to_string((s + 43200) / 86400) + " dias" : s >= 3600 ? std::to_string(s / 3600) + " h" : std::to_string(s / 60 + 1) + " min"; }

static void load(const std::string& root) {   // depois de loadBoxes e antes de applyItemBase
    { std::set<int> had; for (auto& kv : itemDb) had.insert(kv.first); std::string d0 = itemDir; loadItems(root + "/itens3"); itemDir = d0; for (auto& kv : itemDb) if (!had.count(kv.first)) sysItemIds.insert(kv.first); }   // pecas que faltavam nos conjuntos: fora das lojas
    std::ifstream in(root + "/items/ajustes.txt"); std::string l, k; int n = 0;
    while (std::getline(in, l)) { std::istringstream is(l); int id; if (l.empty() || l[0] == '#' || !(is >> k >> id)) continue; n++;
        if (k == "set") { is >> setName[id]; continue; }
        if (k == "clube") { int d = 0; float p = 0; std::string nm; is >> d >> p >> nm; ItemDef q; for (int b : {1522320, 1522300}) if (itemDb.count(b)) { q = itemDb[b]; break; } q.id = id; q.name = nm; q.slot = "consumivel"; q.ch = -1; q.lv = 1; q.price = p; itemDb[id] = q; clubItems[id] = {d, p}; cashIds.insert(id); sysItemIds.erase(id); continue; }
        auto i = itemDb.find(id); if (i == itemDb.end()) continue; ItemDef& d = i->second;
        if (k == "slot") { std::string s; is >> s; if (d.slot != "caixa") d.slot = s; }
        else if (k == "char") is >> d.ch; else if (k == "stat") is >> d.atk >> d.def >> d.hp >> d.crit; else if (k == "name") is >> d.name;
        else if (k == "attr") { is >> d.attr >> d.nsel; if (!d.nsel) fixedAttr.insert(id); }
        else if (k == "fx") { std::string s; is >> s; std::replace(s.begin(), s.end(), ',', ' '); std::istringstream q(s); while (q >> s) { size_t c = s.find(':'); if (c != std::string::npos) fxAttr[id].push_back({s.substr(0, c), (float)atof(s.c_str() + c + 1), 0}); } }
        else if (k == "plus") { int p = 0; is >> p; plus[id] = p; d.name += "_+" + std::to_string(p); noShop.insert(id); }
        else if (k == "same") { int q; while (is >> q) noShop.insert(q); }
        else if (k == "hide") noShop.insert(id); else if (k == "days") is >> lifeDays[id]; else if (k == "revive") is >> reviveN[id]; }
    for (auto& q : plus) if (q.second == 1 && !plus.count(q.first - 10)) plus[q.first - 10] = 0;   // a peca +0 tambem pode ser fortalecida
    loadBoxes(root + "/items/ajustes.txt"); fprintf(stderr, "ajustes de itens: %d\n", n); }
static bool shopHide(int id) { return noShop.count(id) > 0; }

// ---- save: "clube <fim>" e "prazo <item> <fim>" (segundos)
static void save(FILE* f) { if (clubEnd) fprintf(f, "clube %lld\n", clubEnd); for (auto& u : until) fprintf(f, "prazo %d %lld\n", u.first, u.second); }
static bool loadLine(const char* l) { int id; long long t; if (sscanf(l, "clube %lld", &t) == 1) { clubEnd = t; return true; } if (sscanf(l, "prazo %d %lld", &id, &t) == 2) { until[id] = t; return true; } return false; }
static void eachEq(const std::function<void(int, int*)>& f) { f(uiVar["char"], equipped); for (auto& c : charProg) if (c.first != gActive) f(c.first, c.second.eq); }
static void expire() {   // tira os itens com prazo vencido; quem ainda nao tem prazo comeca a contar agora
    std::set<int> gone; for (auto& d : lifeDays) { bool has = std::count(inventory.begin(), inventory.end(), d.first) > 0; eachEq([&](int, int* e) { has |= std::count(e, e + N_EQ, d.first) > 0; }); if (!has) { until.erase(d.first); continue; } auto u = until.find(d.first); if (u == until.end()) until[d.first] = now() + (long long)(d.second * 86400); else if (u->second <= now()) gone.insert(d.first); }
    for (int id : gone) { inventory.erase(std::remove(inventory.begin(), inventory.end(), id), inventory.end()); eachEq([&](int, int* e) { for (int i = 0; i < N_EQ; i++) if (e[i] == id) e[i] = 0; }); until.erase(id); toast("Prazo encerrado: " + pretty(itemDb[id].name)); }
    if (clubEnd && !club()) { clubEnd = 0; toast("O Clube GC Premium venceu"); } }
static void afterLoad() {   // depois de loadGame: propriedades fixas e pecas no espaco errado
    for (int id : fixedAttr) if (!gSys.st.itemAttrs.count(id)) gSys.rollAttributes(id, itemDb[id].attr); for (auto& q : fxAttr) gSys.st.itemAttrs[q.first] = q.second;
    for (auto& s : gSys.sets) { auto i = setName.find(s.idx); if (i != setName.end()) s.name = s.nameBr = i->second; }
    int n = 0, last = 0; eachEq([&](int c, int* e) { for (int i = 0; i < N_EQ; i++) { auto d = itemDb.find(e[i]); if (!e[i] || d == itemDb.end()) continue; if (d->second.slot == (i < 7 ? PIECE[i] : "acessorio") && (d->second.ch < 0 || d->second.ch == c)) continue; fprintf(stderr, "fora do lugar: personagem %d espaco %d item %d (%s) voltou para a mochila\n", c, i, e[i], d->second.slot.c_str()); last = e[i]; inventory.push_back(e[i]); e[i] = 0; n++; } });
    if (n) toast(n == 1 ? pretty(itemDb[last].name) + " voltou para a mochila" : std::to_string(n) + " itens voltaram para a mochila"); expire(); }

// ---- Clube GC Premium: numeros do texto do item no jogo (+10% nos atributos, +10% EXP/GP, +30% itens, 1 vida a mais por fase)
static bool onBuy(int id) {   // true = nao vai para a mochila
    auto c = clubItems.find(id); if (c != clubItems.end()) { clubEnd = std::max(now(), clubEnd) + c->second.first * 86400LL; toast("Clube GC Premium ativo: " + left(clubEnd)); return true; }
    auto d = lifeDays.find(id); if (d != lifeDays.end()) { long long& u = until[id]; u = std::max(now(), u) + (long long)(d->second * 86400); } return false; }
static float statMul() { return club() ? 1.1f : 1.f; } static float gainAdd() { return club() ? 0.1f : 0.f; } static float dropMul() { return club() ? 1.3f : 1.f; }
static int revives() { int n = club() ? 1 : 0; for (int e : equipped) { auto r = reviveN.find(e); if (r != reviveN.end()) { n += r->second; break; } } return n; }   // [EST] Anel de Protecao: 1 vez por fase (o original gastava cargas)
static bool tryRevive() { if (revUsed >= revives()) return false; revUsed++; return true; }
// absorcao de HP/MP (conjuntos e propriedades): "@1% do dano de ataques normais". [EST] pontos/10000 do dano; teto por golpe 1% do HP e 0,02 barra
static void drain(float dmg, float& hp, float hpMax, float& mp, float mpMax) { if (hpD > 0 && hp > 0) hp = fminf(hpMax, hp + fminf(hpMax * 0.01f, dmg * hpD / 10000)); if (mpD > 0) mp = fminf(mpMax, mp + 0.02f * fminf(1, mpD / 2000)); }

// ---- drops: 2/3 da quantidade medida antes (0.79 porque o sorteio antigo com rand() % 10000 dava 9,5% no PC onde a tabela diz 8%), com uma parte rara do nivel da dungeon. Chances [EST]
static const float CUT = 0.79f, RARE_MON = 1.f, RARE_BOSS = 12.f;
struct Pool { float lv; int id; }; static std::vector<Pool> pSet, pAcc; static std::vector<int> pCard[4], pPet, pLook; static bool built = false;
static float realLv(const ItemDef& d) { size_t p = d.name.find("(Level_"); if (p != std::string::npos) return 17.f * atoi(d.name.c_str() + p + 7);   /* aneis heroicos: Level 1 a 5 = nv 17 a 85 [EST] */ if (d.attr && d.lv <= 1 && d.atk + d.def + d.hp <= 0) return 40;   /* so propriedades, sem nivel no arquivo [EST] */ return d.lv > 1 ? d.lv : d.atk > 30 ? fminf(85, d.atk / 5.3f) : 1; }
static void build() { built = true; std::set<int> bon; for (auto& s : gSys.sets) if (!s.bonus.empty()) for (int p : s.parts) bon.insert(p);
    for (auto& kv : itemDb) { const ItemDef& d = kv.second; if (!d.icon.id || shopHide(d.id) || boxDb.count(d.id)) continue; bool acc = d.slot == "acessorio", gear = acc; for (auto q : PIECE) gear |= d.slot == q; if (!gear) continue;
        if (cashIds.count(d.id)) { if (acc && d.nsel && !neck::items.count(d.id) && !plus.count(d.id)) pLook.push_back(d.id); continue; }
        if (d.atk + d.def + d.hp <= 0 && !d.attr) continue; if (bon.count(d.id)) pSet.push_back({realLv(d), d.id}); else if (acc) pAcc.push_back({realLv(d), d.id}); }
    for (auto* v : {&pSet, &pAcc}) std::sort(v->begin(), v->end(), [](const Pool& a, const Pool& b) { return a.lv < b.lv; });
    for (auto& c : gSys.cards) if (c.second.show && itemDb.count(c.first) && itemDb[c.first].icon.id) pCard[std::max(0, std::min(3, c.second.tier))].push_back(c.first);
    for (auto& p : petByItem) if (itemDb.count(p.first) && itemDb[p.first].icon.id) pPet.push_back(p.first);
    fprintf(stderr, "drops raros: conjuntos %zu, acessorios %zu, cartas %zu/%zu/%zu, mascotes %zu, visuais %zu\n", pSet.size(), pAcc.size(), pCard[1].size(), pCard[2].size(), pCard[3].size(), pPet.size(), pLook.size()); }
static int band(const std::vector<Pool>& v, float lv) { auto hi = std::upper_bound(v.begin(), v.end(), lv + 3, [](float a, const Pool& p) { return a < p.lv; }); if (hi == v.begin()) return 0; float top = (hi - 1)->lv; auto lo = std::lower_bound(v.begin(), hi, top - 10, [](const Pool& p, float a) { return p.lv < a; }); return (lo + rand() % (hi - lo))->id; }   // faixa: do melhor permitido (+3 niveis) ate 10 abaixo
static int one(const std::vector<int>& v) { return v.empty() ? 0 : v[rand() % v.size()]; }
static int pickRare(float lv) { if (!built) build(); for (int t = 0; t < 8; t++) { int r = rand() % 100, id = 0;
        if (r < 30) id = band(pSet, lv); else if (r < 52) id = band(pAcc, lv); else if (r < 72) { int q = rand() % 100; id = one(pCard[lv >= 60 && q < 8 ? 3 : lv >= 30 && q < 35 ? 2 : 1]); } else if (r < 86) id = 8880; else if (r < 94) { id = one(pLook); if (id && realLv(itemDb[id]) > lv + 10) id = 0; }
        else { id = one(pPet); if (id && std::count(inventory.begin(), inventory.end(), id)) id = 0; }
        if (id && itemDb.count(id)) return id; } return 0; }
// dono do item: peca exclusiva sai 70% das vezes para o personagem em uso e 30% para outro; item de todos nao muda
static const int MINE = 70;
static int chOf(int id) { auto d = itemDb.find(id); return d == itemDb.end() ? -1 : d->second.ch; }
static int owner(int id, const std::function<int()>& again) {
    if (chOf(id) < 0) return id; const int c = uiVar["char"]; const bool mine = rand() % 100 < MINE; if ((chOf(id) == c) == mine) return id;
    if (mine) if (int s = forHero(id, c)) return s; for (int t = 0; t < 400; t++) { int q = again(); if (q && chOf(q) >= 0 && (chOf(q) == c) == mine) return q; } return id; }
static int roll(const std::vector<int>& ids, float ch, bool boss, float lv) {   // item que o monstro deixa; 0 = nada
    float k = dropMul(), rare = (boss ? RARE_BOSS : RARE_MON) * k, all = ch * CUT * k + (boss ? rare : 0), r = (float)(rand() / (RAND_MAX + 1.0) * 100); if (r >= all) return 0;
    if (r < rare) if (int id = pickRare(lv)) { id = owner(id, [&] { return pickRare(lv); }); rareIds.insert(id); return id; }
    for (int q = 0; q < 12; q++) { int id = ids[rand() % ids.size()]; if (itemDb.count(id)) return owner(id, [&] { return ids[rand() % ids.size()]; }); } return 0; }
static int coins(bool boss) { return boss ? 4 : 1 + (rand() % 3 == 0); }   // eram 6 e 1 a 3; o GP total por monstro nao muda
static int boxOf(const std::string& sl) { return sl == "arma" ? 0 : sl == "acessorio" ? 2 : sl == "elmo" || sl == "armadura" || sl == "calca" || sl == "luva" || sl == "bota" || sl == "manto" ? 1 : 3; }   // modelo da caixa: arma, defesa, acessorio, outros

// ---- bonus de conjunto do item, para a caixa de status: linhas prontas; on = vale agora
struct SetLine { std::string s; int k; };   // k: 0 titulo, 1 tem, 2 falta, 3 bonus ativo, 4 bonus inativo
static std::string shortName(const std::string& n0) { std::string n = pretty(n0); if (n.size() && n[0] == '(') { size_t p = n.find(')'); if (p != std::string::npos) n = n.substr(p + 1); } size_t c = std::string::npos; for (const char* k : {" de ", " do ", " da ", " dos ", " das "}) c = std::min(c, n.find(k)); n = n.substr(0, c); while (n.size() && n[0] == ' ') n.erase(0, 1); return n; }
static std::vector<SetLine> setLines(int id, const std::function<std::string(const std::vector<gcsys::Effect>&)>& txt) {
    std::vector<SetLine> L; auto it = gSys.itemToSet.find(id); if (it == gSys.itemToSet.end()) return L; auto& s = gSys.sets[it->second]; if (s.bonus.empty()) return L; int have = 0; std::vector<std::string> A, B;
    for (int p : s.parts) { auto d = itemDb.find(p); bool on = std::count(equipped, equipped + N_EQ, p) > 0; have += on; if (d == itemDb.end()) continue; auto& V = on ? A : B; std::string n = shortName(d->second.name); if (!std::count(V.begin(), V.end(), n)) V.push_back(n); }
    auto join = [](const std::vector<std::string>& v) { std::string o; for (auto& x : v) o += (o.empty() ? "" : ", ") + x; return o; };
    L.push_back({pretty(s.nameBr.empty() ? s.name : s.nameBr) + " (" + std::to_string(have) + "/" + std::to_string(s.parts.size()) + ")", 0}); if (!A.empty()) L.push_back({"Tem: " + join(A), 1}); if (!B.empty()) L.push_back({"Falta: " + join(B), 2});
    for (auto& b : s.bonus) { std::string t = txt(b.eff); std::replace(t.begin(), t.end(), '\n', ','); L.push_back({std::to_string(b.pieces) + (b.pieces == 1 ? " peça: " : " peças: ") + t, b.pieces <= have ? 3 : 4}); }
    return L; }
}
