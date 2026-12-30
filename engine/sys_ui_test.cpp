// Teste standalone de engine/sys_ui.h + systems.h sobre converted/ (sem GL/SDL).
// g++ -std=c++17 -Iengine engine/sys_ui_test.cpp -o build/sys_ui_test && build/sys_ui_test [converted] [dir de sysitems] [save temporario]
// Le screens_rt.txt e dispara TODA linha `O` das 22 telas pelo mesmo caminho da engine; depois verifica o resultado das regras.
#include "sys_ui.h"
#include <cstdarg>
using namespace gcsys;

static int fails = 0, checks = 0;
static void ck(bool ok, const char* fmt, ...) {
    char t[512]; va_list a; va_start(a, fmt); vsnprintf(t, sizeof t, fmt, a); va_end(a);
    checks++; if (!ok) fails++; printf("%s %s\n", ok ? "ok  " : "ERRO", t);
}
struct Scr { std::vector<std::pair<std::string, std::string>> on; std::set<std::string> cells, fields, ivs; };
static std::map<std::string, Scr> scr;
static std::map<int, std::pair<std::string, std::string>> db;   // id -> nome, slot
static std::set<int> withIcon;

static void loadScreens(const std::string& p) {
    std::ifstream f(p); std::string l; Scr* c = nullptr;
    while (std::getline(f, l)) {
        std::istringstream s(l); std::string k, n; s >> k >> n;
        if (k == "S") c = &scr[n];
        if (!c) continue;
        if (k == "O") { std::string r; std::getline(s, r); while (!r.empty() && (r.back() == '\r' || r.back() == ' ')) r.pop_back(); c->on.push_back({n, r.substr(r.find_first_not_of(' '))}); }
        else if (k == "D") c->fields.insert(n); else if (k == "P") c->cells.insert(n); else if (k == "IV") c->ivs.insert(n);
        else if (k == "GRID") { float x, y, cw, ch; int co = 0, ro = 0; s >> x >> y >> co >> ro >> cw >> ch; for (int i = 0; i < co * ro; i++) c->cells.insert(n + std::to_string(i)); }
    }
}
static void loadItems(const std::string& p) {
    std::ifstream f(p); std::string l;
    while (std::getline(f, l)) {
        if (l.rfind("item ", 0)) continue;
        std::istringstream s(l); std::string k, n; int id; s >> k >> id >> n; for (auto& c : n) if (c == '_') c = ' ';
        size_t q = l.find("slot="); std::string sl = l.substr(q + 5, l.find(' ', q) - q - 5); db[id] = {n, sl};
        if (l.find("icon=-") == std::string::npos) withIcon.insert(id);
    }
}

struct Game {   // espelho minimo do estado de gcgame.cpp
    Systems sys; std::vector<int> inv; int eq[12] = {0}; int gp = 0, level = 85, saves = 0; float exp = 0; sysui::Ui ui; std::string scrName;
    void init(const std::string& root, const std::string& sysRoot) {
        sys.seed(7); ck(sys.load(root), "systems.load(%s)", root.c_str()); ui.load(sysRoot);
        ui.b.sys = &sys; ui.b.inv = &inv; ui.b.eq = eq; ui.b.nEq = 12; ui.b.gp = &gp;
        ui.b.level = [this] { return level; }; ui.b.gainExp = [this](float e) { exp += e; }; ui.b.save = [this] { saves++; };
        ui.b.itemName = [](int i) { return db.count(i) ? db[i].first : std::string(); };
        ui.b.itemSlot = [](int i) { return db.count(i) ? db[i].second : std::string(); };
    }
    void open(const std::string& s) { scrName = s; ui.enter(s); }
    bool press(const std::string& cell, const std::string& act) { ui.enter(scrName); ui.focus(cell); size_t p = act.find(' '); return ui.action(act.substr(0, p), p == std::string::npos ? "" : act.substr(p + 1)); }
    int count(int id) { return Systems::countItem(inv, id); }
    void give(int id, int n = 1) { inv.insert(inv.end(), n, id); }
    std::string f(const std::string& n) { std::string o; return ui.field(n, o) ? o : "<vazio>"; }
};
static bool engineOp(const std::string& a) { return a == "back" || a.rfind("goto ", 0) == 0; }

int main(int argc, char** argv) {
    std::string root = argc > 1 ? argv[1] : "converted", sysRoot = argc > 2 ? argv[2] : root, tmp = argc > 3 ? argv[3] : "build/sys_ui_test_save.txt";
    loadScreens(root + "/ui/screens_rt.txt"); loadItems(root + "/items/items.txt"); loadItems(sysRoot + "/sysitems/items.txt");
    { Game g; g.init(root, sysRoot); auto& s = g.sys; auto& st = s.st;

    printf("\n== 1. varredura: toda acao `O` das 22 telas, com inventario vazio e depois rico\n");
    std::set<std::string> ops, unusedFields, badCells, usedFields; int pressed = 0, refused = 0, noIcon = 0, cells = 0;
    for (int rich = 0; rich < 2; rich++) {
        if (rich) {
            g.gp = 50000000; st.vp = 100000; st.points = 100000; st.chaseLevel = 50;
            for (int c : {225100, 225110, 225120, 225130, 801060}) g.give(c, 6);
            for (auto& m : s.recipesAll[0].mats) g.give(m.first, m.second * 3);
            for (int id : {1637760, 1637770, 1637780, 1637790, 565660, 103160, 1631480}) g.give(id, 3);
            g.give(367110, 100); g.eq[0] = s.sets[42].parts[0]; g.eq[1] = s.sets[42].parts[1]; if (!s.coordiSets.empty()) g.give(s.coordiSets[0].id);
        }
        for (auto& name : sysui::Ui::screenNames()) {
            if (!rich) ck(scr.count(name) > 0, "tela %s existe em screens_rt.txt", name.c_str());
            for (auto& o : scr[name].on) {
                g.open(name); if (engineOp(o.second)) continue;
                pressed++; ops.insert(o.second.substr(0, o.second.find(' ')));
                if (!g.press(o.first, o.second)) { refused++; printf("     nao consumida: %s %s\n", name.c_str(), o.second.c_str()); }
                if (g.ui.gotoScreen.size() && !scr.count(g.ui.gotoScreen)) { refused++; printf("     goto invalido %s\n", g.ui.gotoScreen.c_str()); }
                for (auto& fd : scr[name].fields) { std::string v; if (g.ui.field(fd, v)) usedFields.insert(name + "." + fd); }
                for (auto& c : scr[name].cells) if (int id = g.ui.cellItem(name, c)) { cells++; if (!withIcon.count(id)) { bool co = false; for (auto& x : s.coordiSets) co |= x.id == id; if (!co) noIcon++; } }
                std::map<std::string, int> iv; g.ui.ivars(iv); for (auto& v : iv) if (!scr[name].ivs.count(v.first)) badCells.insert(name + "." + v.first);
            }
        }
    }
    for (auto& name : sysui::Ui::screenNames()) for (auto& fd : scr[name].fields) if (!usedFields.count(name + "." + fd)) unusedFields.insert(name + "." + fd);
    ck(refused == 0, "%d acionamentos, %zu acoes distintas, %d recusadas", pressed, ops.size(), refused);
    ck(noIcon == 0, "%d celulas com item desenhadas, %d sem icone", cells, noIcon); ck(badCells.empty(), "variaveis IV existem nas telas");
    printf("     campos D preenchidos: %zu; nunca preenchidos: %zu\n    ", usedFields.size(), unusedFields.size()); for (auto& u : unusedFields) printf(" %s", u.c_str());
    printf("\n     acoes:"); for (auto& o : ops) printf(" %s", o.c_str());

    }
    printf("\n\n== 2. regras (jogo novo)\n"); Game g; g.init(root, sysRoot); auto& s = g.sys; auto& st = s.st; g.gp = 1000000; g.level = 85; size_t n0;
    // fusao
    g.give(225100, 5); g.open("cartas_fusao"); for (int i = 0; i < 3; i++) g.press("inv0", "card_pick 0");
    ck(g.f("mix_pontos") == "Pontos: 3", "fusao: %s, faixa %s", g.f("mix_pontos").c_str(), g.f("mix_faixa").c_str());
    n0 = g.inv.size(); g.press("mat0", "card_unmix 0"); g.press("inv0", "card_pick 0"); g.press("fundir", "card_fuse");
    ck(g.count(225100) == 2 && g.inv.size() == n0 - 2, "fusao consome 3 cartas e devolve 1 (%zu -> %zu): %s", n0, g.inv.size(), g.f("mix_resultado").c_str());
    g.press("fundir", "card_fuse"); ck(g.inv.size() == n0 - 2, "fusao sem material recusada: %s", g.f("mix_resultado").c_str());
    // socket num item equipado
    int gear = s.sets[42].parts[0]; g.eq[0] = gear; Stats b0 = s.bonus({gear}, 0); g.open("socket"); g.press("scard0", "socket_pick_card 0"); int before = g.count(225100); g.press("ssock0", "socket_pick_slot 0"); Stats b1 = s.bonus({gear}, 0);
    ck(st.sockets[gear].size() > 0 && st.sockets[gear][0] && g.count(gear) == 0, "socket em item equipado: %s; item nao duplicou", g.f("socket_slots").c_str());
    ck(b1.hp + b1.atk + b1.def > b0.hp + b0.atk + b0.def, "bonus sobe: hp %.0f->%.0f", b0.hp, b1.hp);
    g.press("ssock0", "socket_pick_slot 0"); ck(g.count(225100) == before && !st.sockets[gear][0], "remover devolve a carta");
    g.open("cartas_auto"); g.press("sim", "card_auto_equip"); ck(st.sockets[gear][0] != 0, "auto: %s", g.f("auto_resultado").c_str());
    // forja e desmonte
    auto& r0 = s.recipesAll[0]; for (auto& m : r0.mats) g.give(m.first, m.second); int gp0 = g.gp; g.open("forja"); g.press("rec0", "forge_pick 0"); g.press("iniciar", "forge_make");
    ck(g.count(r0.itemId) == 1 && g.gp == gp0 - r0.price, "forja: GP real %d -> %d (preco %d): %s", gp0, g.gp, r0.price, g.f("forge_estado").c_str());
    g.press("iniciar", "forge_make"); ck(g.count(r0.itemId) == 1 && g.gp == gp0 - r0.price, "forja sem material recusada: %s", g.f("forge_estado").c_str());
    bool made = g.count(r0.itemId) == 1; int mats = 0, back = 0; for (auto& m : r0.mats) mats += m.second; g.open("forja_desmontar"); g.press("brk0", "forge_breakup_pick 0"); g.press("iniciar", "forge_breakup"); for (auto& m : r0.mats) back += g.count(m.first);
    ck(made && g.count(r0.itemId) == 0 && back > 0 && back < mats, "desmontar devolve %d de %d materiais [EST]", back, mats);
    // runas
    g.give(1637760); g.open("runas"); g.press("rune_nv0", "rune_pick"); ck(st.runes.size() == 1 && st.runes[0].tier <= 1 && !g.count(1637760), "bau T1~T2 -> %s", g.f("rune_nome").c_str());
    g.press("runa", "rune_pick"); gp0 = g.gp; g.press("aprimorar", "rune_enchant"); ck(st.runes[0].equipped && st.runes[0].enchant == 1 && g.gp < gp0, "runa equipada e +1, GP %d -> %d", gp0, g.gp);
    g.press("rune_nv3", "rune_pick"); ck(!g.count(1637790), "bau por VP sem VP recusado (antes saia gratis): %s", g.ui.msg.c_str());
    // chase
    s.addChaseExp(20000); int pts = s.chasePointsFree(); g.open("chase"); g.press("chs0", "chase_up"); ck(pts == 2 && s.chasePointsFree() == 1 && s.chaseStats().atk == 10, "chase: nivel %d, ataque +10, sobra 1 ponto", st.chaseLevel);
    g.press("chpg1", "chase_page 1"); ck(s.chaseStats().atk == 0 && s.chasePointsFree() == 2, "pagina 2 independente"); g.press("chpg0", "chase_page 0"); g.press("reset0", "chase_reset 0"); ck(s.chasePointsFree() == 2, "reset devolve: %s", g.ui.msg.c_str());
    st.chaseSkillLv[12] = 1; ck(s.chaseStats().bossDmg > 0 && s.chaseStats().mpCostDec == 0, "skill 12 = dano em chefes (ABILITY 53)"); st.chaseSkillLv.clear();
    // progresso
    g.level = 20; g.open("diaria"); g.press("dq0", "daily_pick 0"); g.press("completar", "claim_daily"); ck(g.exp == 0, "diaria: %s", g.ui.msg.c_str());
    g.level = 30; g.press("completar", "claim_daily"); ck(g.exp == 0, "diaria sem progresso: %s", g.ui.msg.c_str());
    g.ui.dungeonCleared(100); g.ui.dungeonCleared(100); gp0 = g.gp; g.press("completar", "claim_daily"); ck(g.exp == 6000 && g.gp == gp0 + 20000 && g.count(367110) == 2, "diaria real: +%d GP, +%.0f EXP, 2 Hero's Bullion Fragment", g.gp - gp0, g.exp);
    g.press("completar", "claim_daily"); ck(g.exp == 6000, "diaria repetida: %s", g.ui.msg.c_str());
    g.open("growth"); g.press("gm1", "growth_claim 1"); ck(st.growthDone == -1, "growth fora de ordem: %s", g.ui.msg.c_str()); g.press("gm0", "growth_claim 0"); ck(st.growthDone == 0 && st.vp == 100 && g.count(58720) == 10, "growth 0: VP %lld e 10 pocoes", st.vp);
    ck(s.attendance.size() == 15 && s.attendanceGrowth.size() == 15, "calendarios separados: %zu e %zu dias", s.attendance.size(), s.attendanceGrowth.size());
    g.open("presenca"); g.press("att0", "attendance_claim"); ck(st.attendanceDay == 1 && g.count(307270) == 1, "presenca: %s", g.ui.msg.c_str()); g.press("att0", "attendance_claim"); ck(st.attendanceDay == 1, "presenca repetida: %s", g.ui.msg.c_str());
    g.press("mensal", "attendance_month"); ck(st.attBonus.empty(), "mensal: %s", g.ui.msg.c_str());
    { int y, m, d; s.civil(s.today(), y, m, d); long long a = s.daysFromCivil(y, m, 1); for (int i = 0; i < s.monthLen(y, m); i++) st.attDays[a + i] = 0; g.press("mensal", "attendance_month"); g.press("perfeita", "attendance_perfect"); ck(g.count(1637770) == 5 && g.count(1637760) == 10, "mensal + perfeita [EST]: baus T3 x5 e T1~T2 x10"); }
    st.attendanceDay = 7; g.open("vip"); g.press("vip0", "vip_claim 0"); g.press("vip0", "vip_claim 0"); ck(g.count(1017270) == 2, "vip: 2x %s, sem repetir", db[1017270].first.c_str());
    // gacha
    g.open("gacha"); gp0 = g.gp; g.press("puxar", "gacha_pull"); ck(!st.counters.count("Gacha"), "gacha sem gema: %s", g.ui.msg.c_str()); g.press("comprar", "gacha_buy"); n0 = g.inv.size(); g.press("puxar", "gacha_pull");
    ck(g.gp == gp0 - 7000 && g.inv.size() == n0 - 1 && !g.count(565660), "gacha consome gema+scroll: %s", g.ui.msg.c_str());
    // hero
    g.level = 85; g.open("hero_dungeon"); g.press("hero0", "pick_hero 0"); ck(g.ui.cancel && g.ui.gotoScreen == "hero_recompensa", "hero sem fase convertida: cancela o goto e abre recompensas (%s)", g.f("hero_nome0").c_str());
    g.open("hero_recompensa"); ck(g.ui.cellItem("hero_recompensa", "rw0") > 0, "%s", g.f("rw_desc").c_str());
    g.give(367110, 100); int c0 = g.count(367110); g.open("hero_loja"); g.press("hl0", "hero_buy"); int ring = s.heroItems[s.heroStock()[0]].itemId; ck(g.count(ring) == 1 && g.count(367110) == c0 - 10, "loja do heroi: %s", g.ui.msg.c_str());
    g.press("tabh1", "hero_tab 1"); g.press("hl0", "hero_buy"); int up = s.heroItems[s.heroItems[s.heroStock()[0]].next].itemId; ck(g.count(ring) == 0 && g.count(up) == 1, "aprimorar: %s", g.ui.msg.c_str());
    // coordi, titulos, colecao, pontos
    if (!s.coordiSets.empty()) { g.give(s.coordiSets[0].id); g.open("coordi_colecao"); g.press("ccclaim", "coordi_claim"); size_t k = st.coordiOwned.size(); g.press("ccclaim", "coordi_claim"); ck(k > 0 && st.coordiOwned.size() == k, "coordi: %s, sem repetir", g.f("cc_progresso").c_str()); }
    st.points = 600; g.open("colecao_titulo"); g.press("col0", "coll_pick"); g.press("colequip", "coll_equip"); ck(st.equippedTitle > 0 && st.points == 100, "titulo liberado por 500 pontos [EST] e equipado"); g.press("colunequip", "coll_unequip"); ck(st.equippedTitle == -1, "titulo removido"); g.press("colequip", "coll_equip");
    g.open("colecao_carta"); ck(st.cardSeen.count(225100), "colecao de cartas %s", g.f("coll_progresso").c_str());
    st.points = 2000; g.open("sistemas"); g.press("sys14", "shop_tab gp"); g.open("loja"); ck(g.ui.owns("loja") && g.ui.cellItem("loja", "shop3") == 43540, "loja de pontos: %s por %s", db[43540].first.c_str(), g.ui.priceText("shop3").c_str());
    g.press("shop3", "buy"); ck(st.points == 1300 && g.count(43540) == 1, "compra: pontos 2000 -> %lld", st.points); g.open("mapa_mundi"); g.open("loja"); ck(!g.ui.owns("loja"), "loja pelo mapa continua normal");

    printf("\n== controle: L1/R1 abas, L2/R2 paginas\n");
    { int tabs = 0, pgs = 0; for (auto& n : sysui::Ui::screenNames()) { g.open(n); if (g.ui.tabKey(1)) { tabs++; ck(g.ui.gotoScreen.empty() || scr.count(g.ui.gotoScreen), "R1 em %s %s", n.c_str(), g.ui.gotoScreen.c_str()); g.ui.tabKey(-1); } g.ui.gotoScreen.clear(); g.open(n); if (g.ui.pageKey(1)) { pgs++; g.ui.pageKey(-1); } }
      ck(tabs == 11 && pgs >= 10, "%d telas com abas, %d com paginas", tabs, pgs);
      g.open("cartas_livro"); std::string p0 = g.f("cartas_pagina"); g.ui.pageKey(1); ck(p0 == "1/37" && g.f("cartas_pagina") == "2/37", "R2 no livro: %s -> %s", p0.c_str(), g.f("cartas_pagina").c_str()); }

    printf("\n== 3. save / reload\n"); ck(g.saves > 20, "save() chamado %d vezes", g.saves);
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) { ck(false, "abrir %s", tmp.c_str()); return 1; }
    s.save(f); fclose(f); Systems s2; s2.load(root); std::ifstream in(tmp); std::string l; int nl = 0, bad = 0; size_t longest = 0;
    std::vector<std::string> all; while (std::getline(in, l)) { all.push_back(l); nl++; longest = std::max(longest, l.size()); bad += !s2.loadLine(l.c_str()); }
    in.close(); for (auto& x : all) s2.loadLine(x.c_str());   // recarregar por cima nao pode duplicar
    f = fopen(tmp.c_str(), "w"); s2.save(f); fclose(f); std::ifstream in2(tmp); std::vector<std::string> again; while (std::getline(in2, l)) again.push_back(l); in2.close(); remove(tmp.c_str());
    ck(bad == 0 && all == again, "%d linhas, %d nao reconhecidas; salvar de novo gera arquivo identico", nl, bad); ck(longest < 127, "maior linha sys_ = %zu caracteres", longest);
    ck(s2.st.runes.size() == st.runes.size() && s2.bonus({gear}, 0).hp == s.bonus({gear}, 0).hp, "runas e bonus iguais apos reload");
    printf("\n%d verificacoes, %d erro(s)\n", checks, fails); return fails ? 1 : 0;
}
