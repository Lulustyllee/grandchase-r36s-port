// teste da logica de engine/systems.h sobre converted/
#include "systems.h"
using namespace gcsys;
static void P(const char* what, const Result& r) { printf("%-14s %s %s\n", what, r.ok ? "OK  " : "FAIL", r.msg.c_str()); }
int main(int argc, char** argv) {
    Systems s; s.seed(7);
    bool ok = s.load(argc > 1 ? argv[1] : "converted");
    printf("load=%d cartas=%zu mixRanges=%zu grupos=%zu sets=%zu attrs=%zu receitas=%zu chaseSkills=%zu chaseLv=%zu\n",
        ok, s.cards.size(), s.mixRanges.size(), s.mixGroups.size(), s.sets.size(), s.attrs.size(), s.recipesAll.size(), s.chaseSkills().size(), s.chaseExpTbl.size());
    printf("titulos=%zu petGroups=%zu attendance=%zu daily=%zu growth=%zu gacha=%zu pointShop=%zu runeMax=%zu runeSets=%zu runeShop=%zu dungeons=%zu expgp=%zu infinity=%zu petHyper=%zu costumes=%zu\n",
        s.titles.size(), s.petGroups.size(), s.attendance.size(), s.daily.size(), s.growth.size(), s.gachaBuy.size(), s.pointShop.size(), s.runeMax.size(), s.runeSets.size(), s.runeShop.size(), s.dungeons().size(), s.expgp.size(), s.infinity.size(), s.petHyper.size(), s.petCostumes.size());
    std::vector<int> inv; s.st.gp = 10000000; s.st.points = 5000;
    // set 42 (Royal Guard) + cartas
    auto& set = s.sets[42]; std::vector<int> eq(set.parts.begin(), set.parts.begin() + 4);
    for (int p : eq) inv.push_back(p);
    inv.push_back(225110); inv.push_back(225120);
    P("socket", s.socketCard(eq[0], 0, 225110, inv));
    P("socket2", s.socketCard(eq[0], 5, 225120, inv));
    for (int i = 0; i < 3; ++i) inv.push_back(225100);
    int got = 0; P("fuse", s.fuseCards({225100, 225100, 225100}, inv, &got));
    P("attr", s.rollAttributes(eq[1], 1, 2));
    auto& r = s.recipesAll[0]; for (auto& m : r.mats) for (int i = 0; i < m.second; ++i) inv.push_back(m.first);
    printf("receitas possiveis: %zu\n", s.recipes(inv, true).size());
    P("forge", s.forge(0, inv));
    int ru = 0; P("rune", s.addRune(2, 0, "", &ru)); P("runeEquip", s.equipRune(ru, true)); P("runeEnch", s.runeEnchant(ru));
    P("runeShop", s.buyRuneShop(0, inv));
    P("chaseExp", s.addChaseExp(50000)); P("chaseLearn", s.chaseLearn(0));
    P("title", s.unlockTitle(83340)); P("title2", s.unlockTitle(83350)); P("titleEq", s.equipTitle(83350));
    P("attendance", s.claimAttendance(inv, 100)); P("attendance2", s.claimAttendance(inv, 100));
    P("daily", s.claimDaily(100, 40, 100)); P("growth", s.claimGrowth(inv));
    inv.push_back(565660); int gi = 0; P("gacha", s.gacha(565660, inv, &gi));
    P("pointShop", s.buyPointShop(3, inv));
    Stats b = s.bonus(eq, 0);
    printf("bonus: atk=%.1f def=%.1f hp=%.1f spAtk=%.1f crit=%.2f counterDef=%.1f hpRec=%.2f arena=%.1f\n", b.atk, b.def, b.hp, b.spAtk, b.crit, b.counterDef, b.hpRec, b.arenaTime);
    for (auto& v : s.setsFor(eq)) printf("set: %s %d/%d\n", v.name.c_str(), v.have, v.total);
    printf("cartas possuidas=%zu livro=%zu titulos(lista)=%zu hero=%zu\n", s.ownedCards(inv).size(), s.cardBook().size(), s.titleList().size(), s.dungeons(1).size());
    FILE* f = fopen("build/systems_test_save.txt", "w"); s.save(f); fclose(f);
    Systems s2; s2.load("converted"); f = fopen("build/systems_test_save.txt", "r"); char ln[4096]; int n = 0;
    while (fgets(ln, sizeof ln, f)) { ln[strcspn(ln, "\n")] = 0; n += s2.loadLine(ln); } fclose(f);
    Stats b2 = s2.bonus(eq, 0);
    printf("save/load: %d linhas, atk igual=%d hp igual=%d chaseLv=%d\n", n, b2.atk == b.atk, b2.hp == b.hp, s2.chaseLevel());
}
