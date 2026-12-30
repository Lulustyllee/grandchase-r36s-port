// sys_ui.h - controlador das 22 telas de sistemas secundarios (docs/ui.md, secao "Sistemas").
// Header-only, sem GL/SDL: guarda pagina/filtro/selecao, traduz as acoes `O` em chamadas de gcsys::Systems
// (engine/systems.h) e devolve textos (campos `D`), itens das celulas e variaveis `IV`. Teste: engine/sys_ui_test.cpp.
//
// ======================= GUIA DE INTEGRACAO (engine/gcgame.cpp) =======================
// Ancoras por TEXTO (as linhas mudam). SEM o passo 2 o inventario e truncado ao carregar o save.
//
//  1) Apos  `static gcsys::Systems gSys;`           ->  #include "sys_ui.h"
//                                                      static sysui::Ui SU; static std::set<int> sysItemIds;
//  2) loadGame():  `char l[128]; int v;`            ->  static char l[1 << 16]; int v;
//     (hoje a linha `inv` e cortada em 127 caracteres, ~18 itens, e o resto do inventario se perde ao carregar)
//  3) Em `gRoot = root; loadItems(root + "/items");` acrescente logo depois:
//        { std::set<int> had; for (auto& kv : itemDb) had.insert(kv.first); std::string d0 = itemDir;
//          loadItems(root + "/sysitems"); itemDir = d0; for (auto& kv : itemDb) if (!had.count(kv.first)) sysItemIds.insert(kv.first); }
//     e, depois de `gSys.load(root);`:
//        SU.b.sys = &gSys; SU.b.inv = &inventory; SU.b.eq = equipped; SU.b.nEq = 12; SU.b.gp = &gpCoins;
//        SU.b.level = [] { return plLevel; };
//        SU.b.itemName = [](int id) { auto i = itemDb.find(id); return i == itemDb.end() ? std::string() : pretty(i->second.name); };
//        SU.b.itemSlot = [](int id) { auto i = itemDb.find(id); return i == itemDb.end() ? std::string() : i->second.slot; };
//        SU.b.gainExp = [](float e) { gainExp(e); }; SU.b.save = [] { saveGame(); }; SU.b.sfx = [](const char* n) { sfx(n); };
//        SU.load(root);
//     VP: gSys.st.vp e a unica copia. Para usar o Cash da engine como VP: SU.b.vp = &cashCoins;
//  4) Estoque da loja, em `for (auto& kv : itemDb) { const ItemDef& d = kv.second;` acrescente:  if (sysItemIds.count(d.id)) continue;
//  5) Antes de `static std::string runScreen(`:
//        static int uiCell(RtScreen& sc, const std::string& b) { return SU.owns(sc.name) ? SU.cellItem(sc.name, b) : cellItem(sc, b); }
//     e, dentro de runScreen, troque `cellItem(sc,` por `uiCell(sc,`.
//  6) Apos `if (log) { fprintf(log, "tela %s\n"`:   SU.enter(name);
//  7) (foco entre acoes: ja resolvido na engine por focusMem)
//  8) Antes de `// desenho`:
//        if (SU.owns(name)) { SU.focus(fb); SU.ivars(uiVar);
//            for (auto& f : sc.fields) { std::string o; if (SU.field(f.first, o)) uiStr[f.first] = o; else uiStr.erase(f.first); }
//            if (name == "loja") uiNum["shop_pagina"] = SU.shopPageNo(); }
//     Apos o laco `for (auto& e : sc.eqs) drawIcon(`:
//        if (SU.owns(name)) for (auto& ic : SU.icons()) drawIcon(ic.id, ic.x, ic.y, ic.w, ic.h);
//     No laco `for (auto& f : sc.fields) { auto v = uiStr.find`: hoje a fonte usa a altura inteira do campo (57 px num
//     campo de 80). Troque por px = fminf(f.second[3], 26) * 0.72f * ky e desenhe um drawText por trecho separado por '\n'.
//  9) Acoes, logo apos `std::istringstream is(a); std::string op, arg; is >> op >> arg;`:
//        if (SU.owns(name)) { size_t sp = a.find(' ');
//            if (SU.action(op, sp == std::string::npos ? "" : a.substr(sp + 1))) {
//                if (!SU.gotoScreen.empty()) { next = SU.gotoScreen; SU.gotoScreen.clear(); }
//                if (!SU.pickedDungeon.empty()) { pickedDungeon = SU.pickedDungeon; SU.pickedDungeon.clear(); }
//                if (SU.cancel) { SU.cancel = false; break; }
//                continue; } }
// 10) Controle (L1/R1 abas, L2/R2 paginas): antes de `if (in.l1 || in.r1) {   // L1/R1 troca de aba`:
//        if (SU.owns(name) && (in.l1 || in.r1 || in.l2 || in.r2)) {
//            bool used = in.l1 || in.r1 ? SU.tabKey(in.r1 ? 1 : -1) : SU.pageKey(in.r2 ? 1 : -1);
//            if (used) sfx("ui_move"); in.l1 = in.r1 = in.l2 = in.r2 = false;      // nao cair em _prev/_next
//            if (!SU.gotoScreen.empty()) { acts = {"goto " + SU.gotoScreen}; SU.gotoScreen.clear(); } }
//     Loja de pontos (hub -> loja), no preco da celula:  SU.pointShop ? SU.priceText("shop" + std::to_string(i)) : <texto atual>
// 11) Fim de dungeon, apos `missionEvent("clear", ...)`:  SU.dungeonCleared(dungeonExp);
//     Growth: SU.notify("SellItem") no `sell`, SU.notify("BuyItem") no `buy`, SU.notify("SkillPoint") no `learn`,
//     SU.notify("JobChange") quando `job` muda.
// =====================================================================================
#pragma once
#include "systems.h"
#include <functional>

namespace sysui {

struct Bind {
    gcsys::Systems* sys = nullptr;
    std::vector<int>* inv = nullptr;      // ids reais, 1 entrada = 1 unidade
    int* eq = nullptr; int nEq = 0;       // itens equipados (0 = vazio)
    int* gp = nullptr;                    // GP da engine: fonte unica (st.gp e so um espelho durante a acao)
    int* vp = nullptr;                    // opcional; nulo = st.vp e a fonte
    std::function<int()> level;
    std::function<std::string(int)> itemName, itemSlot;
    std::function<void(float)> gainExp;
    std::function<void()> save;
    std::function<void(const char*)> sfx;
    std::function<std::string(const std::string&)> heroStage;   // GC_GM_QUESTn -> fase da engine; vazio = nao convertida
};
struct Icon { int id; float x, y, w, h; };

class Ui {
public:
    Bind b;
    std::string gotoScreen, pickedDungeon, msg;
    bool cancel = false;                  // true = ignorar as demais acoes do botao (ex.: goto sala_dungeon)
    bool pointShop = false;               // tela `loja` aberta pelo hub como Loja de Pontos

    void load(const std::string& root) {
        std::ifstream f(root + "/sysitems/strings.txt"); std::string l;
        while (std::getline(f, l)) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (l.rfind("str ", 0) != 0) continue;
            size_t p = l.find(' ', 4); if (p != std::string::npos) str_[atoi(l.c_str() + 4)] = l.substr(p + 1);
        }
    }
    static const std::vector<std::string>& screenNames() {
        static const std::vector<std::string> v = {"sistemas", "cartas_livro", "cartas_fusao", "socket", "cartas_auto", "sets", "runas",
            "forja", "forja_desmontar", "chase", "colecao_titulo", "colecao_pet", "colecao_carta", "coordi_colecao", "diaria", "growth",
            "presenca", "gacha", "hero_dungeon", "hero_recompensa", "hero_loja", "vip"};
        return v;
    }
    bool owns(const std::string& s) const {
        if (s == "loja") return pointShop;
        auto& v = screenNames(); return std::find(v.begin(), v.end(), s) != v.end();
    }

    // Chamar ao abrir (ou redesenhar) uma tela. So zera a selecao quando a tela muda.
    void enter(const std::string& s) {
        if (s != scr_) {
            if (s != "loja") pointShop = false;
            if (s != "cartas_auto" && s != "hero_recompensa") msg.clear();
            scr_ = s; focus_.clear(); page_ = sel_ = 0; pages_ = 1; count_ = 1; picked_.clear(); mats_.clear(); monthOff_ = 0; prize_ = 0;
        }
        if (!ready() || !owns(s)) return;
        pull(); S().noteCards(inv()); refresh();
    }
    void focus(const std::string& cell) { if (cell != focus_) { focus_ = cell; if (ready() && owns(scr_)) refresh(); } }
    bool field(const std::string& n, std::string& out) const { auto i = F.find(n); if (i == F.end()) return false; out = i->second; return true; }
    int cellItem(const std::string& s, const std::string& cell) const { if (s != scr_) return 0; auto i = C.find(cell); return i == C.end() ? 0 : i->second; }
    void ivars(std::map<std::string, int>& v) const { for (auto& kv : V) v[kv.first] = kv.second; }
    const std::vector<Icon>& icons() const { return I; }
    int shopPageNo() const { return page_ + 1; }
    std::string priceText(const std::string& cell) const { auto i = P.find(cell); return i == P.end() ? "" : std::to_string(i->second) + " pontos"; }

    // Controle: L1/R1 = aba (tabKey), L2/R2 = pagina (pageKey). d = -1 | 1. false = a tela nao tem abas/paginas.
    bool tabKey(int d) {
        if (!ready() || !owns(scr_)) return false;
        static const std::vector<std::string> col = {"colecao_titulo", "colecao_pet", "colecao_carta", "coordi_colecao"};
        std::string f = focus_; auto act = [&](const std::string& a, int v) { focus_.clear(); bool r = action(a, num(v)); focus_ = f; refresh(); return r; };
        for (int i = 0; i < 3; i++) if (scr_ == col[i]) { gotoScreen = col[(i + d + 4) % 4]; return true; }
        if (scr_ == "coordi_colecao") return act("coordi_tab", d);
        if (scr_ == "cartas_livro") return action("card_filter", "grade " + num((fGrade_ + d + 5) % 5));
        if (scr_ == "forja") return act("forge_filter", (forgeFilter_ + d + 6) % 6);
        if (scr_ == "chase") return act("chase_page", d);
        if (scr_ == "diaria") return act("daily_tab", !dqTab_);
        if (scr_ == "hero_loja") return act("hero_tab", !heroTab_);
        if (scr_ == "vip") return act("vip_tab", !vipTab_);
        if (scr_ == "gacha") return act("gacha_list", d);
        return false;
    }
    bool pageKey(int d) {
        if (!ready() || !owns(scr_)) return false;
        if (scr_ == "runas") return action(d > 0 ? "rune_next" : "rune_prev", "");
        if (scr_ == "presenca") return action("attendance_month_page", num(d));
        if (scr_ == "loja") return action("inv_page", num(d));
        if (pages_ < 2 || scr_ == "sistemas" || scr_ == "cartas_auto" || scr_ == "chase" || scr_ == "gacha" || scr_ == "vip" || scr_ == "hero_recompensa") return false;
        turn(d); refresh(); return true;
    }

    // Ganchos da engine
    std::string modeName(const std::string& id) const { for (auto& d : b.sys->dungeons_) if (d.id == id) return dunName(d); return ""; }
    std::string modeOf(const std::string& nm) const { for (auto& d : b.sys->dungeons_) if (dunName(d) == nm) return d.id; return ""; }   // nome da dungeon -> GC_GM_QUESTn
    void dungeonCleared(float exp, const std::string& mode = "") { if (!ready()) return; pull(); S().dungeonCleared((long long)exp, mode); push(); if (b.save) b.save(); }
    void notify(const std::string& type, int n = 1) { if (ready()) S().st.counters[type] += n; }

    // true = acao consumida por esta camada
    bool action(const std::string& a, const std::string& arg) {
        if (!ready()) return false;
        std::istringstream as(arg); std::string w1, w2; as >> w1 >> w2; int n = atoi(w1.c_str());
        gotoScreen.clear(); cancel = false; dirty_ = false; exp_ = 0; pull();
        bool known = scr_ == "loja" || scr_ == "sistemas" ? shopAction(a, w1, n)
                   : cardAction(a, w1, w2, n) || craftAction(a, w1, n) || collAction(a, w1, n) || progressAction(a, w1, n);
        push();
        if (dirty_) {
            S().noteCards(inv());
            if (exp_ > 0 && b.gainExp) b.gainExp((float)exp_);
            if (b.save) b.save();
        }
        if (known) refresh();
        return known;
    }

public:   // as telas novas (modern_ui2.h) usam as regras daqui
    std::string scr_, focus_;
    int page_ = 0, pages_ = 1, sel_ = 0, count_ = 1, card_ = 0, prize_ = 0, heroSel_ = 0, monthOff_ = 0;
    int fSlot_ = 0, fGrade_ = 0, fOwn_ = 0, forgeFilter_ = 0, forgeSort_ = 0, coTab_ = 0, dqTab_ = 0, heroTab_ = 0, vipTab_ = 1;
    bool mixOn_[4] = {true, true, true, true}, forgeDesc_ = false, dirty_ = false; long long exp_ = 0;
    std::vector<int> mats_; std::set<int> picked_; std::map<int, std::string> str_;
    std::map<std::string, std::string> F; std::map<std::string, int> C, V, P; std::vector<Icon> I;   // campos, celulas, IV, precos, icones avulsos
    std::vector<int> fList_; std::string fKey_;

    // ================= utilitarios =================
    bool ready() const { return b.sys && b.inv; }
    gcsys::Systems& S() { return *b.sys; }
    std::vector<int>& inv() { return *b.inv; }
    void pull() { if (b.gp) S().st.gp = *b.gp; if (b.vp) S().st.vp = *b.vp; }
    void push() {
        if (b.gp) *b.gp = (int)std::min<long long>(S().st.gp, 2000000000LL);
        if (b.vp) *b.vp = (int)std::min<long long>(S().st.vp, 2000000000LL);
    }
    bool done(const gcsys::Result& r) { msg = r.msg; if (r.ok) dirty_ = true; if (b.sfx) b.sfx(r.ok ? "item_take" : "ui_back"); return r.ok; }
    bool say(const std::string& m) { msg = m; return true; }
    int lvl() const { return b.level ? b.level() : 1; }
    static std::string num(long long v) { return std::to_string(v); }
    static std::string pretty(std::string s) { for (auto& c : s) if (c == '_') c = ' '; return s; }
    std::string nm(int id) const { std::string s = b.itemName ? b.itemName(id) : ""; return s.empty() ? "Item " + num(id) : s; }
    std::string slot(int id) const { return b.itemSlot ? b.itemSlot(id) : ""; }
    std::string text(int id) const { auto i = str_.find(id); return i == str_.end() ? "" : i->second; }
    std::vector<int> eqIds() const { std::vector<int> v; for (int i = 0; i < b.nEq; i++) if (b.eq[i]) v.push_back(b.eq[i]); return v; }
    int counter(const std::string& k) { auto i = S().st.counters.find(k); return i == S().st.counters.end() ? 0 : i->second; }
    int cellIdx(const char* p) const {
        size_t n = strlen(p);
        return focus_.compare(0, n, p) == 0 && focus_.size() > n && isdigit((unsigned char)focus_[n]) ? atoi(focus_.c_str() + n) : -1;
    }
    int pageIdx(const char* p, int per) const { int i = cellIdx(p); return i < 0 ? sel_ : page_ * per + i; }
    int cellAny() const { auto i = C.find(focus_); return i == C.end() ? 0 : i->second; }
    int perPage() const {
        static const std::map<std::string, int> m = {{"cartas_livro", 15}, {"sets", 6}, {"hero_loja", 6}, {"forja", 14}, {"colecao_titulo", 9},
            {"colecao_pet", 9}, {"colecao_carta", 9}, {"coordi_colecao", 10}, {"diaria", 8}};
        auto i = m.find(scr_); return i == m.end() ? 0 : i->second;
    }
    void turn(int d) { int o = page_; page_ = std::max(0, std::min(pages_ - 1, page_ + d)); if (page_ != o && perPage()) sel_ = page_ * perPage(); }
    std::string setPages(size_t total, int per) {
        pages_ = std::max(1, (int)((total + per - 1) / per)); page_ = std::max(0, std::min(page_, pages_ - 1));
        return num(page_ + 1) + "/" + num(pages_);
    }
    static std::string val(float v) { char t[24]; snprintf(t, sizeof t, "%g", v); return t; }
    static std::string attrName(const std::string& a) {
        static const std::map<std::string, const char*> m = {
            {"ATTACK", "Ataque"}, {"ATK_POINT", "Ataque"}, {"ABILITY_ATK", "Ataque"}, {"DEFENCE", "Defesa"}, {"DEF_POINT", "Defesa"},
            {"ABILITY_DEF", "Defesa"}, {"VITALITY", "Vitalidade"}, {"HP_POINT", "Vitalidade"}, {"ABILITY_HP", "Vitalidade"},
            {"SKILL_ATTACK", "Atq. especial"}, {"SPECIAL_ATK_POINT", "Atq. especial"}, {"ABILITY_SPECIAL_ATK", "Atq. especial"},
            {"SKILL_DEFENCE", "Def. especial"}, {"SPECIAL_DEF_POINT", "Def. especial"}, {"ABILITY_SPECIAL_DEF", "Def. especial"},
            {"CRITICAL_ATTACK", "Critico"}, {"ABILITY_CRITICAL_ATTACK_RATE", "Critico"}, {"ABILITY_CRITICAL_DAMAGE_UP", "Dano critico"},
            {"ABILITY_CRITICAL_DAMAGE_RESIST", "Res. critico"}, {"MP_RECOVERY", "Rec. MP"}, {"ABILITY_MP_RECOVERY_RATE", "Rec. MP"},
            {"HP_RECOVERY", "Rec. HP"}, {"ABILITY_HP_RECOVERY_RATE", "Rec. HP"}, {"ABILITY_AREA_RESISTANCE", "Antimagia"},
            {"ABILITY_COUNTER_DEF", "Def. counter"}, {"ABILITY_DARK_DAMAGE_ATK_POINT", "Dano sombrio"}, {"ABILITY_GP_RATE", "GP"}};
        auto i = m.find(a); return i == m.end() ? pretty(a) : i->second;
    }
    static std::string effs(const std::vector<gcsys::Effect>& e) {
        std::string s; for (auto& x : e) s += (s.empty() ? "" : ", ") + attrName(x.attr) + " +" + val(x.value);
        return s.empty() ? "-" : s;
    }
    static const char* tierName(int t) { static const char* n[] = {"Comum", "Raro", "Epico", "Reliquia"}; return n[std::max(0, std::min(3, t))]; }
    std::string cardText(int id) {
        auto& c = S().cards[id];
        return pretty(c.name) + " [" + tierName(c.tier) + "] " + effs(c.effects) + "  x" + num(S().countItem(inv(), id));
    }

    // ================= listas =================
    std::vector<int> bookList() {
        std::vector<int> v; std::set<int> own; if (fOwn_) own.insert(inv().begin(), inv().end());
        for (auto& c : S().cards) if (c.second.show && (!fGrade_ || c.second.tier == fGrade_ - 1) && (!fOwn_ || own.count(c.first))) v.push_back(c.first);
        return v;
    }
    std::vector<int> mixList() {   // cartas do inventario menos as ja colocadas como material
        std::vector<int> v, used = mats_;
        for (int i : inv()) {
            auto c = S().cards.find(i); if (c == S().cards.end()) continue;
            auto u = std::find(used.begin(), used.end(), i); if (u != used.end()) { used.erase(u); continue; }
            if (mixOn_[std::max(0, std::min(3, c->second.tier))]) v.push_back(i);
        }
        std::sort(v.begin(), v.end()); return v;
    }
    bool isGear(int id) const {
        static const std::set<std::string> g = {"elmo", "armadura", "calca", "luva", "bota", "manto", "acessorio", "arma"};
        return g.count(slot(id)) > 0;
    }
    std::vector<int> gear() {
        std::vector<int> v = eqIds(); std::sort(v.begin(), v.end()); v.erase(std::unique(v.begin(), v.end()), v.end());
        std::set<int> bag; for (int i : inv()) if (isGear(i) && !std::count(v.begin(), v.end(), i)) bag.insert(i);
        v.insert(v.end(), bag.begin(), bag.end()); return v;
    }
    int gradeOf(int id) { auto* r = S().recipeFor(id); return r && r->grade >= 0 ? r->grade : 3; }   // grade so existe nas receitas; senao 3 slots [EST]
    std::vector<int> forgeList() {   // indices em recipesAll
        auto& R = S().recipesAll; std::vector<int> v; std::string key = num(forgeFilter_) + "/" + num(forgeSort_) + (forgeDesc_ ? "d" : "");
        if (key == fKey_) return fList_;
        for (size_t i = 0; i < R.size(); i++) {
            std::string sl = slot(R[i].itemId); int k = sl == "arma" ? 1 : sl == "acessorio" ? 3 : isGear(R[i].itemId) ? 2 : 4;
            if (forgeFilter_ == 0 || (forgeFilter_ == 5 ? R[i].event : k == forgeFilter_)) v.push_back((int)i);
        }
        // coluna 0 (Lv): nivel do item nao existe nos dados -> ordem do arquivo
        if (forgeSort_) std::stable_sort(v.begin(), v.end(), [&](int x, int y) {
            if (forgeDesc_) std::swap(x, y);
            return forgeSort_ == 1 ? R[x].name < R[y].name : forgeSort_ == 2 ? R[x].grade < R[y].grade : R[x].price < R[y].price; });
        else if (forgeDesc_) std::reverse(v.begin(), v.end());
        fKey_ = key; return fList_ = v;
    }
    std::vector<int> breakList() {
        std::set<int> u(inv().begin(), inv().end()); std::vector<int> v; for (int i : u) if (!S().breakupYield(i).empty()) v.push_back(i);   // [forja]
        return v;
    }
    int chaseAt(int cell) { int c = 0; for (auto& k : S().chaseSkills_) if (k.group == cell / 5 && c++ == cell % 5) return k.skillId; return -1; }
    std::vector<int> collList() {
        std::vector<int> v;
        if (scr_ == "colecao_titulo") { for (auto& t : S().titles) v.push_back(t.first); }
        else if (scr_ == "colecao_carta") { for (auto& c : S().cards) if (c.second.show) v.push_back(c.first); }
        else for (auto& g : S().petGroups) if (!g.empty()) v.push_back(g[0].first * 10);   // id/10 no arquivo
        return v;
    }
    bool collOwned(int id) {
        if (scr_ == "colecao_titulo") return S().st.titles.count(id) > 0;
        if (scr_ == "colecao_carta") return S().st.cardSeen.count(id) > 0;
        for (auto& g : S().petGroups) if (!g.empty() && g[0].first * 10 == id)
            for (auto& p : g) if (gcsys::Systems::hasItem(inv(), p.first * 10)) return true;
        return false;
    }
    int titleSel() { if (scr_ != "colecao_titulo") return 0; auto L = collList(); return sel_ < (int)L.size() ? L[sel_] : 0; }
    std::vector<const gcsys::DailyQuest*> dailyList() { std::vector<const gcsys::DailyQuest*> v; for (auto& q : S().daily) if (q.owner == dqTab_) v.push_back(&q); return v; }
    std::vector<int> gachaIds() {
        std::vector<int> v = S().gachaList;
        for (auto& g : S().gachaBuy) if (std::find(v.begin(), v.end(), g.first * 10) == v.end()) v.push_back(g.first * 10);
        return v;
    }
    std::vector<const gcsys::Dungeon*> heroDungeons() {   // DUNGEON_TYPE 1 + as citadas nas missoes diarias
        std::set<std::string> m; for (auto& d : S().dailySubs) m.insert(d.second.mode);
        std::vector<const gcsys::Dungeon*> v; for (auto& d : S().dungeons_) if (d.type == 1 || m.count(d.id)) v.push_back(&d);
        return v;
    }
    std::vector<int> heroList() {
        auto& s = S(); if (!heroTab_) return s.heroStock();
        std::vector<int> v; for (size_t i = 0; i < s.heroItems.size(); i++) if (s.heroItems[i].next >= 0 && s.hasItem(inv(), s.heroItems[i].itemId)) v.push_back((int)i);
        return v;
    }
    const gcsys::Rune* curRune() { auto& r = S().st.runes; if (r.empty()) return nullptr; sel_ = std::max(0, std::min(sel_, (int)r.size() - 1)); return &r[sel_]; }
    void viewMonth(int& y, int& m) { int d; S().civil(S().today(), y, m, d); int k = y * 12 + m - 1 + monthOff_; y = k / 12; m = k % 12 + 1; }

    // ================= acoes =================
    bool shopAction(const std::string& a, const std::string& w, int n) {
        if (scr_ == "sistemas") { if (a != "shop_tab") return false; pointShop = true; return true; }
        if (!pointShop) return false;
        auto& L = S().pointShop; setPages(L.size(), 12);
        if (a == "shop_tab") { pointShop = false; return false; }   // outra aba: volta a loja normal da engine
        if (a == "inv_page") { turn(n); return true; }
        if (a == "shop_page") { page_ = w == "last" ? pages_ - 1 : 0; return true; }
        if (a != "buy") return false;
        int i = cellIdx("shop"); size_t k = page_ * 12 + i;
        if (i < 0 || k >= L.size()) return say("Slot vazio");
        done(S().buyPointShop(L[k].idx, inv())); return true;
    }
    bool cardAction(const std::string& a, const std::string& w1, const std::string& w2, int n) {
        auto& s = S(); auto& iv = inv();
        if (a == "card_page" || a == "socket_page" || a == "set_page" || a == "forge_page" || a == "coll_page" || a == "coordi_page" ||
            a == "daily_page" || a == "growth_page" || a == "hero_page") { turn(n); return true; }
        if (a == "card_view") { sel_ = pageIdx("card", 15); return true; }
        if (a == "card_filter") { (w1 == "slot" ? fSlot_ : w1 == "grade" ? fGrade_ : fOwn_) = atoi(w2.c_str()); page_ = sel_ = 0; return true; }
        if (a == "card_filter_mix") { if (n >= 0 && n < 4) mixOn_[n] = !mixOn_[n]; page_ = 0; return true; }
        if (a == "card_pick") {
            auto L = mixList(); size_t i = page_ * 7 + n;
            if (i >= L.size()) return say("Sem carta nesta posicao");
            if ((int)mats_.size() >= s.mixMax) return say("Maximo de " + num(s.mixMax) + " cartas");
            mats_.push_back(L[i]); return true;
        }
        if (a == "card_unmix") { if (n >= 0 && n < (int)mats_.size()) mats_.erase(mats_.begin() + n); return true; }
        if (a == "card_fuse") {
            int out = 0;
            if (done(s.fuseCards(mats_, iv, &out))) { mats_.clear(); s.st.counters["CardFusion"]++; msg = "Fusao: " + nm(out); }
            return true;
        }
        if (a == "socket_pick_item") { auto G = gear(); if (!G.empty()) sel_ = (sel_ + 1) % (int)G.size(); msg.clear(); return true; }
        if (a == "socket_pick_card") {   // celula vazia abre o equipar automatico (cartas_auto nao tem outro acesso)
            auto L = s.ownedCards(iv); size_t i = page_ * 5 + n;
            if (i < L.size()) { card_ = L[i].id; msg = "Escolha um slot"; } else gotoScreen = "cartas_auto";
            return true;
        }
        if (a == "socket_pick_slot") return socketSlot(n, 0);
        if (a == "socket_insert") return socketSlot(-1, 1);
        if (a == "socket_remove") return socketSlot(-1, 2);
        if (a == "card_auto_equip") return autoEquip();
        if (a == "set_view") { sel_ = pageIdx("set", 6); return true; }
        return false;
    }
    bool craftAction(const std::string& a, const std::string& w1, int n) {
        auto& s = S(); auto& iv = inv();
        if (a == "rune_prev" || a == "rune_next") { int c = (int)s.st.runes.size(); if (c) sel_ = (sel_ + (a == "rune_next" ? 1 : c - 1)) % c; msg.clear(); return true; }
        if (a == "rune_pick") return runePick();
        if (a == "rune_enchant") {
            auto* r = curRune(); if (!r) return say("Nenhuma runa");
            if (done(s.runeEnchant(r->uid, 1000, craft::st.dark))) s.st.counters["Enchant_Item"]++;
            return true;
        }
        if (a == "forge_pick") { sel_ = page_ * 14 + n; count_ = 1; msg.clear(); return true; }
        if (a == "forge_filter") { forgeFilter_ = n; page_ = sel_ = 0; count_ = 1; return true; }
        if (a == "forge_sort") { forgeDesc_ = forgeSort_ == n && !forgeDesc_; forgeSort_ = n; page_ = sel_ = 0; return true; }
        if (a == "forge_count") return forgeCount(w1, n);
        if (a == "forge_make") return forgeMake();
        if (a == "forge_cancel") { count_ = 1; picked_.clear(); return say("Cancelado"); }
        if (a == "forge_breakup_pick") { auto L = breakList(); size_t i = page_ * 40 + n; if (i < L.size() && !picked_.erase(L[i])) picked_.insert(L[i]); count_ = 1; msg.clear(); return true; }
        if (a == "forge_breakup") return forgeBreak();
        if (a == "chase_up") {
            int i = cellIdx("chs"), id = i >= 0 ? chaseAt(i) : -1; if (id < 0) return say("Slot vazio");
            if (s.chasePointsFree() <= 0 && s.useChasePoint(iv).ok) dirty_ = true;
            done(s.chaseLearn(id)); return true;
        }
        if (a == "chase_reset") { done(s.chaseReset(n)); return true; }
        if (a == "chase_page") { bool abs = w1[0] != '-' && cellIdx("chpg") >= 0; done(s.chaseSetPage(abs ? n : (s.st.chasePage + n + 6) % 6)); return true; }
        return false;
    }
    bool collAction(const std::string& a, const std::string& w1, int n) {
        auto& s = S();
        if (a == "coll_tab") { page_ = sel_ = 0; return true; }
        if (a == "coll_pick") { sel_ = pageIdx("col", 9); msg.clear(); if (scr_ == "colecao_titulo") titleUnlock(); return true; }
        if (a == "coll_equip") { if (int id = titleSel()) done(s.equipTitle(id)); return true; }
        if (a == "coll_unequip") { done(s.equipTitle(-1)); return true; }
        if (a == "coordi_tab") {
            int c = (int)s.coordiSeasons.size(); bool abs = w1[0] != '-' && cellIdx("cctab") >= 0;
            if (c) coTab_ = abs ? std::min(n, c - 1) : (coTab_ + n + c) % c;
            page_ = sel_ = 0; msg.clear(); return true;
        }
        if (a == "coordi_view") { sel_ = pageIdx("cc", 10); return true; }
        if (a == "coordi_claim") { auto o = inv(); for (int e : eqIds()) o.push_back(e); done(s.coordiRegister(o)); return true; }
        return false;
    }
    bool progressAction(const std::string& a, const std::string& w1, int n) {
        auto& s = S(); auto& iv = inv();
        if (a == "daily_tab") { dqTab_ = n ? 1 : 0; page_ = sel_ = 0; msg.clear(); return true; }
        if (a == "daily_pick") { sel_ = page_ * 8 + n; msg.clear(); return true; }
        if (a == "claim_daily") {
            auto L = dailyList(); if (sel_ >= (int)L.size()) return say("Nenhuma missão");
            long long e = 0; if (done(s.claimDailyRewards(L[sel_]->id, lvl(), iv, e))) exp_ += e;
            return true;
        }
        if (a == "growth_claim") return growthClaim(w1.empty() ? cellIdx("gm") : n);
        if (a == "attendance_claim") { if (done(s.claimAttendance(iv))) monthOff_ = 0; return true; }
        if (a == "attendance_perfect" || a == "attendance_month") { int y, m; viewMonth(y, m); done(s.attendanceMonth(y, m, a == "attendance_perfect", iv)); return true; }
        if (a == "attendance_month_page") { monthOff_ = std::max(-120, std::min(0, monthOff_ + n)); msg.clear(); return true; }
        if (a == "gacha_list") { int c = (int)gachaIds().size(); if (c) sel_ = (sel_ + n + c) % c; prize_ = 0; msg.clear(); return true; }
        if (a == "gacha_pull") {
            auto L = gachaIds(); int out = 0;
            if (!L.empty() && done(s.gachaPull(L[sel_], iv, &out))) { prize_ = out; s.st.counters["Gacha"]++; msg = "Prêmio: " + nm(out); }
            return true;
        }
        if (a == "gacha_buy") { auto L = gachaIds(); if (!L.empty()) done(s.gachaBuySet(L[sel_], iv)); return true; }
        if (a == "pick_hero") return pickHero(n);
        if (a == "hero_reward_view") { sel_ = std::max(0, cellIdx("rw")); return true; }
        if (a == "hero_tab") { heroTab_ = n ? 1 : 0; page_ = sel_ = 0; msg.clear(); return true; }
        if (a == "hero_buy") {
            sel_ = pageIdx("hl", 6); auto L = heroList(); if (sel_ >= (int)L.size()) return say("Slot vazio");
            done(heroTab_ ? s.heroUpgrade(L[sel_], iv) : s.heroBuy(L[sel_], iv)); return true;
        }
        if (a == "vip_tab") { vipTab_ = n ? 1 : 0; sel_ = 0; msg.clear(); return true; }
        if (a == "vip_claim") {
            if (!w1.empty()) sel_ = n;
            if (!vipTab_) return say("Sem dados para usuário novo");
            done(s.vipClaim(sel_, iv)); return true;
        }
        return false;
    }

    bool socketSlot(int i, int mode) {   // mode 0 = alterna, 1 = inserir no 1o vazio, 2 = remover o ultimo
        auto G = gear(); if (G.empty()) return say("Nenhum equipamento");
        auto& s = S(); auto& iv = inv(); int id = G[std::min(sel_, (int)G.size() - 1)], g = gradeOf(id), n = s.socketCount(g);
        auto at = [&](int k) { auto so = s.st.sockets.find(id); return so != s.st.sockets.end() && k < (int)so->second.size() ? so->second[k] : 0; };
        if (mode == 1) { i = 0; while (i < n && at(i)) i++; }
        if (mode == 2) { i = n - 1; while (i >= 0 && !at(i)) i--; }
        if (i < 0 || i >= n) return say(mode == 2 ? "Nenhuma carta para remover" : "Socket fechado");
        if (at(i)) { if (mode != 1) done(s.unsocketCard(id, i, iv)); return true; }   // remocao gratis [EST]: custo ausente nos dados
        if (!card_) return say("Escolha uma carta primeiro");
        bool worn = !s.hasItem(iv, id); if (worn) iv.push_back(id);   // item equipado nao fica no inventario da engine
        if (done(s.socketCard(id, i, card_, iv, g))) s.st.counters["Socket"]++;
        if (worn) s.takeItem(iv, id, 1);
        if (!s.hasItem(iv, card_)) card_ = 0;
        return true;
    }
    int emptySockets() {
        int n = 0;
        for (int id : eqIds()) { int k = S().socketCount(gradeOf(id)); auto so = S().st.sockets.find(id); if (so != S().st.sockets.end()) for (int c : so->second) k -= c != 0; n += std::max(0, k); }
        return n;
    }
    bool autoEquip() {   // criterio [EST]: maior grau, depois maior soma dos efeitos
        auto& s = S(); auto& iv = inv(); std::vector<int> L; for (int i : iv) if (s.cards.count(i)) L.push_back(i);
        auto power = [&](int c) { double p = 0; for (auto& e : s.cards[c].effects) p += e.value; return std::make_pair(s.cards[c].tier, p); };
        std::stable_sort(L.begin(), L.end(), [&](int x, int y) { return power(x) > power(y); });
        size_t k = 0;
        for (int id : eqIds()) {
            int g = gradeOf(id), n = s.socketCount(g); iv.push_back(id);
            for (int i = 0; i < n && k < L.size(); i++) if (s.st.sockets[id].size() <= (size_t)i || !s.st.sockets[id][i]) k += s.socketCard(id, i, L[k], iv, g).ok;
            s.takeItem(iv, id, 1);
        }
        if (!k) return say(L.empty() ? "Sem cartas" : "Sem slots vazios");
        s.st.counters["Socket"] += (int)k; done(gcsys::OK("Cartas equipadas: " + num(k))); return true;
    }
    bool runePick() {   // moldura = equipar; linhas: 0 abrir bau, 1 e 2 comprar bau por GP, 3 por VP
        auto& s = S(); int k = cellIdx("rune_nv"), uid = 0;
        if (k >= 1) { done(s.buyRuneShop(k == 3 ? 2 : k - 1, inv())); return true; }
        if (k == 0 || s.st.runes.empty()) { if (done(s.openRuneChest(inv(), &uid))) sel_ = (int)s.st.runes.size() - 1; return true; }
        auto* r = curRune(); done(s.equipRune(r->uid, !r->equipped)); return true;
    }
    bool forgeCount(const std::string& w, int n) {
        auto& s = S(); int hi = 1;
        if (scr_ == "forja") {
            auto L = forgeList(); if (sel_ >= (int)L.size()) return true;
            auto& r = s.recipesAll[L[sel_]]; hi = 99;
            for (auto& m : r.mats) hi = std::min(hi, s.countItem(inv(), m.first) / std::max(1, m.second));
            if (r.price > 0) hi = (int)std::min<long long>(hi, s.st.gp / r.price);
        } else for (int id : picked_) hi = std::max(hi, s.countItem(inv(), id));
        hi = std::max(1, hi); count_ = std::max(1, std::min(hi, w == "min" ? 1 : w == "max" ? hi : count_ + n)); return true;
    }
    bool forgeMake() {
        auto L = forgeList(); if (sel_ >= (int)L.size()) return say("Escolha uma receita");
        int ok = 0; gcsys::Result r = gcsys::OK("");
        for (int i = 0; i < count_; i++) { r = S().forge(L[sel_], inv()); if (!r.ok) break; ok++; }
        if (ok) { S().st.counters["Craft"] += ok; r = gcsys::OK("Forjado: " + nm(S().recipesAll[L[sel_]].itemId) + (ok > 1 ? " x" + num(ok) : "")); }
        done(r); count_ = 1; return true;
    }
    bool forgeBreak() {
        if (picked_.empty()) return say("Escolha itens");
        int n = 0; gcsys::Result r = gcsys::OK("");
        for (int id : picked_) { r = S().forgeBreakup(id, std::min(count_, S().countItem(inv(), id)), inv()); n += r.ok; }
        done(n > 1 ? gcsys::OK("Itens desmontados: " + num(n)) : r); picked_.clear(); count_ = 1; return true;
    }
    void titleUnlock() {   // titulos vinham de missoes do servidor. O item no inventario libera; senao custa title_points [EST]
        auto& s = S(); int id = titleSel(); if (!id || s.st.titles.count(id)) return;
        bool item = s.hasItem(inv(), id); int cost = (int)s.est("title_points");
        if (!item && s.st.points < cost) { say("Requer o item do titulo ou " + num(cost) + " pontos"); return; }
        if (!done(s.unlockTitle(id))) return;
        if (item) s.takeItem(inv(), id, 1); else s.st.points -= cost;
    }
    // Progresso de growth. Tipos sem equivalente offline contam dungeons concluidas [EST].
    void growthProg(const gcsys::Growth& g, int& cur, int& need) {
        need = std::max(1, g.param);
        if (g.type == "Level") cur = lvl();
        else if (g.type == "Equip") cur = (int)eqIds().size();
        else if (g.type == "BattlePoint") { need = 1; cur = counter("Clear"); }
        else if (g.type == "ChampionMode" || g.type == "PartyPlay" || g.type == "InfinityDungeonPlay") cur = counter("Clear");
        else cur = counter(g.type);
    }
    bool growthDone(const gcsys::Growth& g) {
        if (S().st.growthDone < 0) return false;
        for (auto& x : S().growth) { if (x.id == g.id) return true; if (x.id == S().st.growthDone) return false; }
        return false;
    }
    bool growthClaim(int i) {
        auto& s = S(); auto* nx = s.nextGrowth(); if (!nx) return say("Todas concluídas");
        size_t k = page_ * 18 + i; if (i < 0 || k >= s.growth.size()) return say("Slot vazio");
        auto& g = s.growth[k]; if (g.id != nx->id) return say(growthDone(g) ? "Ja recebida" : "Conclua a anterior");
        int c, n; growthProg(g, c, n); if (c < n) return say("Progresso: " + num(c) + "/" + num(n));
        done(s.claimGrowth(inv())); return true;
    }
    bool pickHero(int i) {
        cancel = true; auto L = heroDungeons(); size_t k = page_ * 11 + i; if (k >= L.size()) return true;
        heroSel_ = (int)k; if (lvl() < L[k]->limitLevel) return say("Requer nível " + num(L[k]->limitLevel));
        std::string st = b.heroStage ? b.heroStage(L[k]->id) : "";
        if (!st.empty()) { pickedDungeon = st; cancel = false; return true; }
        gotoScreen = "hero_recompensa"; return say("Fase nao convertida: mostrando as recompensas");
    }

    // ================= textos, celulas e icones =================
    void refresh() {
        F.clear(); C.clear(); V.clear(); P.clear(); I.clear();
        if (scr_ == "loja") viewShop();
        else if (scr_ == "cartas_livro") viewBook();
        else if (scr_ == "cartas_fusao") viewMix();
        else if (scr_ == "socket") viewSocket();
        else if (scr_ == "cartas_auto") { F["auto_info"] = "Slots vazios: " + num(emptySockets()) + "\nCartas: " + num(cardUnits()); F["auto_resultado"] = msg; }
        else if (scr_ == "sets") viewSets();
        else if (scr_ == "runas") viewRunes();
        else if (scr_ == "forja") viewForge();
        else if (scr_ == "forja_desmontar") viewBreak();
        else if (scr_ == "chase") viewChase();
        else if (scr_.rfind("colecao_", 0) == 0) viewColl();
        else if (scr_ == "coordi_colecao") viewCoordi();
        else if (scr_ == "diaria") viewDaily();
        else if (scr_ == "growth") viewGrowth();
        else if (scr_ == "presenca") viewAttendance();
        else if (scr_ == "gacha") viewGacha();
        else if (scr_ == "hero_dungeon") viewHero();
        else if (scr_ == "hero_recompensa") viewHeroReward();
        else if (scr_ == "hero_loja") viewHeroShop();
        else if (scr_ == "vip") viewVip();
    }
    int cardUnits() { int n = 0; for (int i : inv()) n += S().cards.count(i) > 0; return n; }
    std::string dunName(const gcsys::Dungeon& d) const { auto t = text(d.nameStr); return t.empty() ? d.id : t; }

    void viewShop() {
        if (!pointShop) return;
        auto& L = S().pointShop; setPages(L.size(), 12);
        for (int i = 0; i < 12; i++) { size_t k = page_ * 12 + i; if (k >= L.size()) break; C["shop" + num(i)] = L[k].itemId * 10; P["shop" + num(i)] = L[k].price; }
        F["shop_moeda"] = "Pontos: " + num(S().st.points); if (int id = cellAny()) F["item_nome"] = nm(id);
        if (!msg.empty()) F["item_slot"] = msg;
    }
    void viewBook() {
        auto L = bookList(); F["cartas_pagina"] = setPages(L.size(), 15); F["cartas_total"] = "Total: " + num(L.size());
        for (int i = 0; i < 15; i++) { size_t k = page_ * 15 + i; if (k < L.size()) C["card" + num(i)] = L[k]; }
        size_t k = pageIdx("card", 15);
        if (fSlot_ && cellIdx("card") < 0) F["card_info"] = "Filtro por slot: dado ausente nos arquivos";
        else if (k < L.size()) F["card_info"] = cardText(L[k]);
    }
    void viewMix() {
        auto& s = S(); auto L = mixList(); F["cartas_pagina"] = setPages(L.size(), 7); int pts = 0;
        for (int i = 0; i < 7; i++) {
            if (i < (int)mats_.size()) { C["mat" + num(i)] = mats_[i]; int t = s.cards[mats_[i]].tier; pts += s.mixPts.count(t) ? s.mixPts[t] : 1; }
            size_t k = page_ * 7 + i; if (k < L.size()) C["inv" + num(i)] = L[k];
        }
        for (int i = 0; i < 4; i++) V["mixf" + num(i)] = mixOn_[i];
        F["mix_pontos"] = "Pontos: " + num(pts); F["mix_resultado"] = msg;
        for (auto& r : s.mixRanges) if (pts >= r.lo && pts <= r.hi) { std::string t; for (auto& g : r.groups) t += "G" + num(g.first) + " " + val(g.second) + "% "; F["mix_faixa"] = t; }
        if (int id = cellAny()) F["card_info"] = cardText(id);
    }
    void viewSocket() {
        auto& s = S(); auto G = gear(); auto L = s.ownedCards(inv()); F["socket_pagina"] = setPages(L.size(), 5);
        for (int i = 0; i < 5; i++) { size_t k = page_ * 5 + i; if (k < L.size()) C["scard" + num(i)] = L[k].id; }
        F["socket_carta"] = card_ ? "Carta: " + cardText(card_) : "Célula vazia: equipar automático";
        if (G.empty()) { F["socket_item"] = "Nenhum equipamento"; return; }
        sel_ = std::min(sel_, (int)G.size() - 1); int id = G[sel_], n = s.socketCount(gradeOf(id)); std::string t; auto so = s.st.sockets.find(id);
        F["socket_item"] = nm(id); I.push_back({id, 236, 240, 60, 60});   // eqitem do layout fica por cima de ssock1/2: icone a esquerda
        for (int i = 0; i < 5; i++) {
            int c = so != s.st.sockets.end() && i < (int)so->second.size() ? so->second[i] : 0;
            if (c) I.push_back({c, 302 + 92.f * i, 230, 80, 80});
            if (i < n) t += "[" + (c ? pretty(s.cards[c].name) : std::string("vazio")) + "] ";
        }
        F["socket_slots"] = t.empty() ? "Sem slots" : t;
        F["socket_desc"] = !msg.empty() ? msg : L.empty() ? "Sem cartas no inventário" : "Escolha a carta e depois o slot";
    }
    void viewSets() {
        auto& s = S(); std::map<int, int> have; for (int id : eqIds()) { auto i = s.itemToSet.find(id); if (i != s.itemToSet.end()) have[i->second]++; }
        std::vector<int> L; for (auto& kv : have) L.push_back(kv.first);   // equipados primeiro
        std::stable_sort(L.begin(), L.end(), [&](int x, int y) { return have[x] > have[y]; });
        for (size_t i = 0; i < s.sets.size(); i++) if (!have.count((int)i)) L.push_back((int)i);
        auto cnt = [&](int i) { auto h = have.find(i); return h == have.end() ? 0 : h->second; };
        F["set_pagina"] = setPages(L.size(), 6);
        for (int i = 0; i < 6; i++) { size_t k = page_ * 6 + i; if (k >= L.size()) break; auto& t = s.sets[L[k]]; F["set_nome" + num(i)] = pretty(t.name); F["set_cont" + num(i)] = num(cnt(L[k])) + "/" + num(t.parts.size()); }
        if (sel_ >= (int)L.size()) return;
        auto& t = s.sets[L[sel_]]; int h = cnt(L[sel_]); std::string act;
        F["set_nome"] = pretty(t.name); F["set_pecas"] = num(h); F["set_total"] = num(t.parts.size());
        for (auto& x : t.bonus) { if (x.pieces >= 2 && x.pieces <= 6) F["set_b" + num(x.pieces)] = effs(x.eff); if (x.pieces <= h) act += (act.empty() ? "" : ", ") + effs(x.eff); }
        F["set_texto"] = t.bonus.empty() ? "Set sem bônus nos dados" : act.empty() ? "Nenhum bônus ativo" : "Ativo: " + act;
    }
    void viewRunes() {
        auto& s = S(); int chests = 0, k = cellIdx("rune_nv"), on = 0; for (int i : inv()) chests += s.isRuneChest(i);
        F["rune_pedra"] = "Baus: " + num(chests); F["rune_exp"] = msg;
        if (k >= 0 && !msg.empty()) F["rune_efeito3"] = msg;
        if (k == 0) F["rune_exp"] = "A: abrir bau de runas";
        else if (k > 0) for (auto& r : s.runeShop) if (r.id == (k == 3 ? 2 : k - 1)) F["rune_exp"] = "A: comprar " + pretty(r.name) + " x" + num(r.count) + " por " + (r.vp ? num(r.vp) + " VP" : num(r.gp) + " GP");
        auto* r = curRune(); if (!r) { F["rune_nome"] = "Nenhuma runa"; F["rune_nivel"] = "Abra ou compre um bau nas linhas abaixo"; return; }
        F["rune_nome"] = "Runa T" + num(r->tier + 1) + " slot " + num(r->slot + 1) + (r->equipped ? " (equipada)" : "");
        F["rune_nivel"] = "+" + num(r->enchant) + "/10   (" + num(sel_ + 1) + "/" + num(s.st.runes.size()) + ")";
        F["rune_efeito1"] = attrName(r->main); F["rune_efeito2"] = attrName(r->second);
        for (auto& x : s.st.runes) on += x.equipped != 0;
        F["rune_set"] = "Equipadas: " + num(on) + "/5";
        F["rune_custo"] = r->enchant < 10 && r->tier < (int)s.runeExp.size() && r->enchant < (int)s.runeExp[r->tier].size() ? num(s.runeExp[r->tier][r->enchant]) + " GP" : "Max";
    }
    void viewForge() {
        auto& s = S(); auto L = forgeList(); F["forge_pagina"] = setPages(L.size(), 14); F["forge_gp"] = num(s.st.gp); F["forge_qtd"] = num(count_); F["forge_estado"] = msg;
        for (int i = 0; i < 14; i++) { size_t k = page_ * 14 + i; if (k >= L.size()) break; auto& r = s.recipesAll[L[k]]; F["rec_nome" + num(i)] = ((int)k == sel_ ? "> " : "") + pretty(r.name); F["rec_gp" + num(i)] = num(r.price); }
        if (sel_ >= (int)L.size()) return;
        auto& r = s.recipesAll[L[sel_]]; F["forge_item"] = pretty(r.name); F["forge_custo"] = num((long long)r.price * count_); I.push_back({r.itemId, 590, 353, 140, 140});
        std::string t; float x = 484;
        for (auto& m : r.mats) { t += (t.empty() ? "" : "\n") + nm(m.first) + " " + num(s.countItem(inv(), m.first)) + "/" + num(m.second * count_); if (x < 790) I.push_back({m.first, x, 160, 60, 60}); x += 66; }
        F["forge_desc"] = t;
    }
    void viewBreak() {
        auto& s = S(); auto L = breakList(); F["forge_pagina"] = setPages(L.size(), 40); F["forge_qtd"] = num(count_); F["forge_estado"] = msg;
        for (int i = 0; i < 40; i++) { size_t k = page_ * 40 + i; if (k < L.size()) C["brk" + num(i)] = L[k]; }
        std::map<int, int> y; for (int id : picked_) for (auto& m : s.breakupYield(id)) y[m.first] += m.second * std::min(count_, s.countItem(inv(), id));
        std::string t; for (auto& m : y) t += (t.empty() ? "" : "\n") + nm(m.first) + " x" + num(m.second);
        F["forge_desc"] = t; int f = cellAny();
        F["forge_item"] = !picked_.empty() ? num(picked_.size()) + " selecionado(s)" : f ? nm(f) : L.empty() ? "Nenhum item desmontavel" : "";
        if (!picked_.empty()) I.push_back({*picked_.begin(), 590, 353, 140, 140});
    }
    static const char* chaseName(int t) {   // enum ABILITY_* de ChaseSystem.lua
        switch (t) { case 0: return "Ataque"; case 1: return "Defesa"; case 37: return "HP máximo"; case 50: return "MP inicial"; case 51: return "Dano de skill";
            case 52: return "Dano dado/recebido"; case 53: return "Dano em chefes"; case 54: return "Defesa vs chefes"; case 55: return "Custo de MP";
            case 56: return "Recarga"; case 57: return "EXP"; case 58: return "GP"; case 60: return "Antimagia"; }
        return "?";
    }
    void viewChase() {
        auto& s = S(); long long need = s.chaseExpNeeded(s.st.chaseLevel); static const char* col[3] = {"Básico", "Combate", "Utilidade"};
        F["chase_nivel"] = "Nível " + num(s.st.chaseLevel); F["chase_pontos"] = num(s.chasePointsFree()); F["chase_item"] = "x" + num(s.countItem(inv(), s.CHASE_POINT_ITEM));
        F["chase_pct"] = need > 0 ? num(s.st.chaseExp * 100 / need) + "%" : "Max"; F["chase_exp"] = num(s.st.chaseExp) + "/" + num(std::max(0LL, need));
        F["chase_info"] = msg.empty() ? "Página " + num(s.st.chasePage + 1) : msg;
        for (int c = 0; c < 3; c++) F["chase_tipo" + num(c)] = col[c];
        for (int i = 0; i < 15; i++) {
            int id = chaseAt(i); if (id < 0) continue;
            for (auto& k : s.chaseSkills_) if (k.skillId == id) {
                auto lv = s.st.chaseSkillLv.find(id); F["chs_nome" + num(i)] = chaseName(k.statType); F["chs_lv" + num(i)] = num(lv == s.st.chaseSkillLv.end() ? 0 : lv->second) + "/" + num(k.maxLevel);
                bool pct = k.statType != 0 && k.statType != 1 && k.statType != 50;
                if (cellIdx("chs") == i && msg.empty()) F["chase_info"] = std::string(chaseName(k.statType)) + ": +" + (pct ? val(k.value * 100) + "%" : val(k.value)) + " por nível";
            }
        }
    }
    void viewColl() {
        auto& s = S(); auto L = collList(); F["coll_pagina"] = setPages(L.size(), 9); int own = 0; for (int id : L) own += collOwned(id);
        bool ti = scr_ == "colecao_titulo"; F["coll_progresso"] = num(own) + "/" + num(L.size());
        for (int i = 0; i < 9; i++) { size_t k = page_ * 9 + i; if (k >= L.size()) break; F["col_nome" + num(i)] = nm(L[k]); F["col_estado" + num(i)] = ti && s.st.equippedTitle == L[k] ? "Equipado" : collOwned(L[k]) ? "Obtido" : "-"; }
        size_t k = pageIdx("col", 9); if (k >= L.size()) return;
        int id = L[k]; F["coll_nome"] = nm(id); F["coll_estado"] = collOwned(id) ? "Obtido" : "Falta";
        if (scr_ == "colecao_pet") F["coll_efeito"] = "Cartas de pet no inventário";
        else if (!ti) F["coll_efeito"] = effs(s.cards[id].effects);
        else { auto& t = s.titles[id]; F["coll_efeito"] = "Rec. HP +" + val(t.hpRec) + "  Confusão -" + val(t.confuseDec) + "  Arena +" + val(t.arenaTime); F["coll_desc"] = !msg.empty() ? msg : "Pontos: " + num(s.st.points); }
    }
    void viewCoordi() {
        auto& s = S(); if (s.coordiSeasons.empty()) return;
        coTab_ = std::min(coTab_, (int)s.coordiSeasons.size() - 1); auto& se = s.coordiSeasons[coTab_];
        std::vector<const gcsys::CoordiSetItem*> L; for (auto& c : s.coordiSets) if (c.season == se.num) L.push_back(&c);
        F["cc_pagina"] = setPages(L.size(), 10); F["cc_progresso"] = "T" + num(se.num) + ": " + num(s.seasonOwned(se)) + "/" + num(se.items.size());
        F["cc_bonus"] = !msg.empty() ? msg : L.empty() ? "Nenhum conjunto desta temporada foi convertido" : "Registrar da " + num((long long)s.est("coordi_points")) + " pontos por parte nova";
        for (int i = 0; i < 10; i++) {
            size_t k = page_ * 10 + i; if (k >= L.size()) break;
            bool all = !L[k]->parts.empty(); for (int p : L[k]->parts) all = all && s.st.coordiOwned.count(p);
            C["cc" + num(i)] = L[k]->id; F["cc_nome" + num(i)] = (all ? "* " : "") + pretty(L[k]->name);
        }
        size_t k = pageIdx("cc", 10); if (k < L.size()) F["cc_nome"] = pretty(L[k]->name);
    }
    void viewDaily() {
        auto& s = S(); auto L = dailyList(); F["dq_pagina"] = setPages(L.size(), 8); long long day = s.today();
        auto name = [&](const gcsys::DailyQuest& q) { auto t = text(q.stringId); return t.empty() ? "Missão " + num(q.id) : t; };
        auto prog = [&](const gcsys::DailyQuest& q, int& cur, int& need) {   // true = tudo recebido neste ciclo
            auto p = s.dailyState(q, day); need = 1; for (auto& x : q.sub) if (s.dailySubs.count(x.second)) need = std::max(need, s.dailySubs[x.second].need);
            cur = std::min(p.count, need); return p.mask == (1 << q.sub.size()) - 1; };
        int c, n;
        for (int i = 0; i < 8; i++) {
            size_t k = page_ * 8 + i; if (k >= L.size()) break;
            bool a = prog(*L[k], c, n); F["dq_nome" + num(i)] = name(*L[k]); F["dq_prog" + num(i)] = num(c) + "/" + num(n) + "  Nv " + num(L[k]->startLevel);
            F["dq_estado" + num(i)] = a ? "OK" : lvl() < L[k]->startLevel ? "Nível" : c ? "Receber" : "-";
        }
        if (sel_ >= (int)L.size()) return;
        auto& q = *L[sel_]; bool a = prog(q, c, n); long long e = 0, g = 0; std::map<int, int> it; std::string t;
        for (auto& x : q.sub) if (s.dailySubs.count(x.second)) { auto& d = s.dailySubs[x.second]; e += d.exp; g += d.gp; for (auto& r : d.items) it[r.first] += r.second; }
        for (auto& r : it) t += (t.empty() ? "" : "\n") + nm(r.first) + " x" + num(r.second);
        F["dq_btn"] = a ? "Recebida" : "Receber"; F["dq_nome"] = name(q); F["dq_progresso"] = num(c) + "/" + num(n); F["dq_barra"] = num(c * 100 / n) + "%"; F["dq_estado"] = a ? "OK" : "-"; F["dq_exp"] = num(e); F["dq_gp"] = num(g);
        F["dq_info"] = !msg.empty() ? msg : q.cycleMin >= 10080 ? "Semanal" : "Diária"; F["dq_npc"] = "Vá em Sistemas > Hero Dungeon ou aperte X no mapa-múndi"; F["dq_recompensa"] = t;
    }
    static std::string growthName(const gcsys::Growth& g) {
        static const std::map<std::string, const char*> m = {{"Level", "Alcance o nível"}, {"Equip", "Equipe itens:"}, {"SkillPoint", "Aprenda skills:"}, {"SellItem", "Venda itens:"},
            {"BuyItem", "Compre itens:"}, {"JobChange", "Troque de classe:"}, {"Craft", "Forje itens:"}, {"Socket", "Insira cartas:"}, {"CardFusion", "Funda cartas:"}, {"Enchant_Item", "Aprimore runas:"}};
        auto i = m.find(g.type); return (i == m.end() ? "Conclua dungeons:" : i->second) + (" " + num(g.type == "BattlePoint" ? 1 : std::max(1, g.param)));
    }
    void viewGrowth() {
        auto& s = S(); auto* nx = s.nextGrowth(); F["gm_pagina"] = setPages(s.growth.size(), 18); F["gm_vp"] = "VP: " + num(s.st.vp);
        F["gm_info"] = !msg.empty() ? msg : nx ? "Próxima: " + growthName(*nx) : "Todas concluídas";
        for (int i = 0; i < 18; i++) {
            size_t k = page_ * 18 + i; if (k >= s.growth.size()) break;
            auto& g = s.growth[k]; int c, n; growthProg(g, c, n); F["gm_nome" + num(i)] = growthName(g);
            F["gm_prog" + num(i)] = growthDone(g) ? "Concluida" : nx && nx->id == g.id ? (c >= n ? "Receber! (A)" : num(c) + "/" + num(n)) : "Bloqueada";
            F["gm_recomp" + num(i)] = "VP " + num(g.vp) + "\n" + nm(g.itemId) + " x" + num(std::max(1, g.count));
        }
    }
    void viewAttendance() {
        auto& s = S(); int y, m; viewMonth(y, m); long long d0 = s.daysFromCivil(y, m, 1), td = s.today(), last = s.st.attendanceLastDay;
        int off = (int)((d0 + 4) % 7), len = s.monthLen(y, m), n = (int)s.attendance.size();   // 1970-01-01 = quinta; coluna 0 = domingo
        long long nextDay = last >= td ? last + 1 : td; V["mes"] = m; V["monthdone"] = s.st.attBonus.count((y * 12 + m) * 2) > 0;
        F["att_mesano"] = num(y) + "  " + num(s.monthPresences(y, m)) + "/" + num(len) + (msg.empty() ? "" : "  " + msg);
        F["att_tempo"] = last == td ? "Recebido hoje" : "Disponível"; F["att_pontos"] = num(s.st.points);
        for (int d = 1; d <= len; d++) {
            std::string k = num((off + d - 1) % 35); long long day = d0 + d - 1; auto a = s.st.attDays.find(day); bool got = a != s.st.attDays.end();   // 6a semana reaproveita a 1a linha
            F["att_dia" + k] = (got ? "*" : "") + num(d); if (!n) continue;
            if (got) C["att" + k] = s.attendance[a->second % n].itemId;
            else if (day >= nextDay) C["att" + k] = s.attendance[(s.st.attendanceDay + (day - nextDay)) % n].itemId;
        }
    }
    void viewGacha() {
        auto& s = S(); auto L = gachaIds(); if (L.empty()) return;
        sel_ = std::min(sel_, (int)L.size() - 1); int g = L[sel_]; V["gacha"] = s.gachaScroll(g) == s.SCROLL_ITEM ? 1 : 2;
        F["gacha_total"] = num(counter("Gacha")); F["gacha_premios"] = "-"; F["gacha_moedas"] = "Gemas: " + num(s.countItem(inv(), g)); F["gacha_lista"] = nm(g) + " (" + num(sel_ + 1) + "/" + num(L.size()) + ")";
        F["gacha_dica"] = "Scrolls: " + num(s.gachaScrolls(g, inv())) + "\nComprar: " + num((long long)(s.est("gacha_gem_gp") + s.est("gacha_scroll_gp"))) + " GP"; F["gacha_resultado"] = msg;
        if (prize_) F["gacha_item"] = nm(prize_);
        I.push_back({prize_ ? prize_ : g, 456, 340, 110, 110});
    }
    void viewHero() {
        auto L = heroDungeons(); F["hero_pagina"] = setPages(L.size(), 11); F["hero_info"] = msg.empty() ? "A: entrar / ver recompensas" : msg;
        for (int i = 0; i < 11; i++) {
            size_t k = page_ * 11 + i; if (k >= L.size()) break; F["hero_nome" + num(i)] = dunName(*L[k]);
            F["hero_estado" + num(i)] = lvl() < L[k]->limitLevel ? "Nível " + num(L[k]->limitLevel) : b.heroStage && !b.heroStage(L[k]->id).empty() ? "Disponível" : "Sem fase";
        }
    }
    void viewHeroReward() {
        auto& s = S(); auto L = heroDungeons(); if (heroSel_ >= (int)L.size()) return;
        std::map<int, int> it; long long e = 0, g = 0; int i = 0;
        for (auto& d : s.dailySubs) if (d.second.mode == L[heroSel_]->id) { e += d.second.exp; g += d.second.gp; for (auto& x : d.second.items) it[x.first] += x.second; }
        F["rw_desc"] = dunName(*L[heroSel_]) + (it.empty() ? ": sem recompensa nos dados" : ": EXP " + num(e) + " GP " + num(g) + " (diária)");
        for (auto& x : it) if (i < 6) { C["rw" + num(i)] = x.first; F["rw_nome" + num(i)] = nm(x.first) + " x" + num(x.second); i++; }
    }
    void viewHeroShop() {
        auto& s = S(); auto L = heroList(); F["hero_pagina"] = setPages(L.size(), 6); F["hero_moedas"] = num(s.countItem(inv(), s.HERO_COIN_ITEM));
        for (int i = 0; i < 6; i++) { size_t k = page_ * 6 + i; if (k >= L.size()) break; auto& h = s.heroItems[L[k]]; C["hl" + num(i)] = h.itemId; F["hl_nome" + num(i)] = pretty(h.name); F["hl_preco" + num(i)] = num(s.heroPrice(heroTab_ ? h.next : L[k])); }
        F["hero_upg_info"] = !msg.empty() ? msg : heroTab_ && L.empty() ? "Nenhum anel para aprimorar" : "";
        size_t f = pageIdx("hl", 6); if (f >= L.size()) return;
        auto& h = s.heroItems[L[f]]; F["hero_lista"] = pretty(h.name) + "\nMoeda: " + nm(s.HERO_COIN_ITEM); I.push_back({h.itemId, 664, 414, 98, 98});
        if (h.next >= 0) I.push_back({s.heroItems[h.next].itemId, 832, 414, 98, 98});
    }
    void viewVip() {
        auto& s = S(); V["vip_aba"] = vipTab_; F["vip_sobre"] = !msg.empty() ? msg : ""; F["vip_compra"] = "-"; F["vip_final"] = num(s.st.attendanceDay) + " dias";
        if (!vipTab_) { F["vip_texto0"] = "Sem dados para usuário novo"; return; }
        for (int i = 0; i < (int)s.vip.size() && i < 4; i++) {
            F["vip_periodo" + num(i)] = "Sem. " + num(s.vip[i].key);
            F["vip_texto" + num(i)] = nm(s.vip[i].itemId) + " x" + num(s.vip[i].count) + (s.st.vipClaimed.count(i) ? " (recebido)" : " - " + num(s.vipNeed(i)) + " presenças");
        }
    }
};

} // namespace sysui
