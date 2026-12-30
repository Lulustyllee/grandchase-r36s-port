// systems.h - logica dos sistemas secundarios (cartas, sets, atributos, runas, forja,
// Chase, titulos, progressao, hero/infinity dungeon, pets extra). Header-only, sem UI/GL.
//
// GUIA DE INTEGRACAO
//  1) gcsys::Systems sys; sys.load(gameRoot);  // gameRoot contem cards/ sets/ attributes/
//     runes/ forge/ chase/ titles/ progress/ herodungeon/ petextra/ (mesmo layout de converted/)
//  2) Save: no writer do save.txt chame sys.save(f); no leitor, para cada linha chame
//     sys.loadLine(line) (retorna true se a linha era "sys_*" e foi consumida).
//  3) Stats: gcsys::Stats b = sys.bonus(equippedItemIds, charId); some b.atk/b.def/b.hp
//     aos stats base. Campos *Pct sao fracoes/porcentagens do depot [EST].
//  4) Acoes (todas devolvem gcsys::Result{ok,msg}) recebem std::vector<int>& inventory
//     (ids de item reais; 1 entrada = 1 unidade). GP/VP/pontos ficam em sys.st (State).
//     socketCard, unsocketCard, fuseCards, forge, rollAttributes, addRune/equipRune/
//     runeEnchant, claimAttendance, claimDaily, claimGrowth, gacha, buyPointShop,
//     buyRuneShop, unlockTitle/equipTitle, addChaseExp/chaseLearn.
//  5) UI: ownedCards(inv), cardBook(), recipes(inv), setsFor(items), titleList(),
//     chaseSkills(), attendanceList(), dungeons(type). Nome = name (us, '_' -> ' ' na UI);
//     icone de item = itemIcon(id) -> "sbta%03d.dds" (id/10).
//  6) RNG: sys.seed(x) para determinismo; usa std::mt19937 interno.
//     Telas: use engine/sys_ui.h (sysui::Ui), que ja chama tudo isto a partir das acoes `O`.
//  7) Thread-safety: NAO e thread-safe; usar so na thread do jogo.
//  [EST] = unidade/regra nao confirmada pelos dados (servidor): ver comentarios.
//  8) Valores que nao existem nos dados ficam em EST_DEFAULTS (um so lugar) e podem ser trocados em
//     <root>/sysitems/est.txt (linhas `est <chave> <valor>`).
//  IDs: sets/attendance/daily usam id/10 no arquivo; o loader converte p/ id real (x10).
#pragma once
#include <functional>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <random>
#include <algorithm>
#include <fstream>
#include <array>
#include <ctime>
#include <sstream>

namespace gcsys {

struct Result { bool ok; std::string msg; };
inline Result OK(const std::string& m) { return {true, m}; }
inline Result FAIL(const std::string& m) { return {false, m}; }

// ---------- Stats ----------
struct Stats {
    float atk = 0, def = 0, hp = 0, spAtk = 0, spDef = 0;
    float crit = 0, critDmg = 0, critResist = 0;     // % como no depot [EST]
    float hpRec = 0, mpRec = 0, autoHpRec = 0;        // [EST] % / fracao
    float hpDrain = 0, mpDrain = 0, counterDef = 0;
    float gpBonus = 0, expBonus = 0, spxBonus = 0;
    float atkPct = 0, defPct = 0, hpPct = 0;          // multiplicadores (fracao) [EST]
    float areaResist = 0, antiDebuff = 0, arenaTime = 0, darkDmg = 0, moveSpeed = 0;
    float confuseDec = 0, catchResist = 0, backAtk = 0, petMpRec = 0;
    float skillDmg = 0, bossDmg = 0, mpCostDec = 0, cooldownDec = 0, startMp = 0; // Chase (fracoes)
    float bossDef = 0, giveTakeDmg = 0;                                           // Chase: ABILITY 54 e 52
    int levelDown = 0; bool rolling = false;
    std::map<std::string, float> other;               // nao mapeados
    void add(const std::string& n, float v) {
        if (n=="ATTACK"||n=="ATK_POINT"||n=="ABILITY_ATK") atk += v;
        else if (n=="DEFENCE"||n=="DEF_POINT"||n=="ABILITY_DEF") def += v;
        else if (n=="VITALITY"||n=="HP_POINT"||n=="ABILITY_HP") hp += v;
        else if (n=="ALL_STAT_POINT") { atk += v; def += v; hp += v; }
        else if (n=="SKILL_ATTACK"||n=="SPECIAL_ATK_POINT"||n=="ABILITY_SPECIAL_ATK") spAtk += v;
        else if (n=="SKILL_DEFENCE"||n=="SPECIAL_DEF_POINT"||n=="ABILITY_SPECIAL_DEF") spDef += v;
        else if (n=="CRITICAL_ATTACK"||n=="CRITICAL_ATTACK_RATE"||n=="ABILITY_CRITICAL_ATTACK_RATE") crit += v;
        else if (n=="CRITICAL_DAMAGE_UP"||n=="ABILITY_CRITICAL_DAMAGE_UP") critDmg += v;
        else if (n=="CRITICAL_DAMAGE_RESIST"||n=="ABILITY_CRITICAL_DAMAGE_RESIST") critResist += v;
        else if (n=="HP_RECOVERY"||n=="HP_RECOVERY_RATE"||n=="ABILITY_HP_RECOVERY_RATE") hpRec += v;
        else if (n=="MP_RECOVERY"||n=="MP_RECOVERY_RATE"||n=="ABILITY_MP_RECOVERY_RATE") mpRec += v;
        else if (n=="AUTO_HP_RECOVERY") autoHpRec += v;
        else if (n=="HP_STEAL"||n=="HP_DRAIN_RATE") hpDrain += v;
        else if (n=="MP_STEAL"||n=="MP_DRAIN_RATE") mpDrain += v;
        else if (n=="COUNTER_DEF"||n=="ABILITY_COUNTER_DEF") counterDef += v;
        else if (n=="GP_BONUS"||n=="GP_ADDITIONAL_OBTAIN_RATE"||n=="ABILITY_GP_RATE") gpBonus += v;
        else if (n=="EXP_BONUS"||n=="EXP_ADDITIONAL_OBTAIN_RATE") expBonus += v;
        else if (n=="SPX_BONUS") spxBonus += v;
        else if (n=="ATTACK_PER"||n=="ATTACK_PERCENT") atkPct += v / 100;   // [itens] o arquivo traz pontos percentuais (5 = 5%)
        else if (n=="DEFENCE_PER"||n=="DEFENCE_PERCENT") defPct += v / 100;
        else if (n=="VITALITY_PER"||n=="HP_PERCENT") hpPct += v / 100;
        else if (n=="AREA_RESISTANCE"||n=="ABILITY_AREA_RESISTANCE") areaResist += v;
        else if (n=="ANTI_DEBUFF") antiDebuff += v;
        else if (n=="ARENA_TIME"||n=="ARENA_ABSENCE_TIME") arenaTime += v;
        else if (n=="DARK_DAMAGE_ATTACK_POINT"||n=="ABILITY_DARK_DAMAGE_ATK_POINT") darkDmg += v;
        else if (n=="MOVEMENT_SPEED_UP") moveSpeed += v;
        else if (n=="CATCH_DAMAGE_RESIST") catchResist += v;
        else if (n=="BACKATTACK_DAMAGE_UP") backAtk += v;
        else if (n=="RECOVERY_UP_PET_MP") petMpRec += v;
        else if (n=="LEVEL_DOWN") levelDown += (int)v;
        else if (n=="ROLLING") rolling = true;
        else other[n] += v;
    }
    void addAll(const Stats& o) {
        atk+=o.atk; def+=o.def; hp+=o.hp; spAtk+=o.spAtk; spDef+=o.spDef; crit+=o.crit;
        critDmg+=o.critDmg; critResist+=o.critResist; hpRec+=o.hpRec; mpRec+=o.mpRec;
        autoHpRec+=o.autoHpRec; hpDrain+=o.hpDrain; mpDrain+=o.mpDrain; counterDef+=o.counterDef;
        gpBonus+=o.gpBonus; expBonus+=o.expBonus; spxBonus+=o.spxBonus; atkPct+=o.atkPct;
        defPct+=o.defPct; hpPct+=o.hpPct; areaResist+=o.areaResist; antiDebuff+=o.antiDebuff;
        arenaTime+=o.arenaTime; darkDmg+=o.darkDmg; moveSpeed+=o.moveSpeed; confuseDec+=o.confuseDec;
        catchResist+=o.catchResist; backAtk+=o.backAtk; petMpRec+=o.petMpRec; skillDmg+=o.skillDmg;
        bossDmg+=o.bossDmg; mpCostDec+=o.mpCostDec; cooldownDec+=o.cooldownDec; startMp+=o.startMp;
        bossDef+=o.bossDef; giveTakeDmg+=o.giveTakeDmg;
        levelDown+=o.levelDown; rolling = rolling||o.rolling;
        for (auto& kv : o.other) other[kv.first] += kv.second;
    }
};

// ---------- dados ----------
struct Effect { std::string attr; float value = 0; float chance = 0; };
struct Card { int id = 0, tier = 0, attrTable = 0; bool pair = false, show = false;
              std::vector<Effect> effects; std::string name; };
struct MixRange { int lo, hi; std::vector<std::pair<int,float>> groups; };
struct SetBonus { int pieces; std::vector<Effect> eff; };
struct ItemSet { int idx = 0, nameId = 0; std::string name, nameBr; std::vector<int> parts;
                 std::vector<SetBonus> bonus; };
struct AttrTable { int num = 0, grade = -1; std::string type; std::vector<Effect> list; };
struct Recipe { int idx = 0, itemId = 0, count = 1, period = -1, grade = -1, price = 0;
                bool look = false, event = false; std::vector<std::pair<int,int>> mats; std::string name; };
struct ChaseSkill { int skillId, nameId, group, statType, maxLevel; float value; };
struct Title { int id, prev, mission, extra; float hpRec, confuseDec, arenaTime; std::string name; };
struct Reward { int key = 0, itemId = 0, count = 1, period = -1; std::string name; };
struct DailyQuest { int id, owner, startLevel, cycleMin, stringId; std::vector<std::pair<int,int>> sub; };
struct Growth { int id, prev; std::string type; int param, vp, itemId, count; std::string name; };
struct PointItem { int idx, itemId, price, typeValue; std::string name; };
struct RuneShopItem { int id, itemId, count; long long gp; int limit; std::string name; long long vp = 0; };
struct DailySub { int id = 0; std::string mode; int need = 1; long long exp = 0, gp = 0; std::vector<std::pair<int,int>> items; };
struct CoordiSeason { int num = 0; std::vector<int> items; };               // ids reais, ordenados
struct CoordiSetItem { int id = 0, ch = -1, season = 0; std::vector<int> parts; std::string name; };
struct HeroItem { int itemId = 0, level = 0, next = -1; std::string base, name; };   // next = indice do proximo nivel
struct RuneSetOpt { int type, equipCount; std::vector<float> cond; };
struct Dungeon { std::string id, loadingImg; int limitLevel = 0, hell = 0, type = 0, nameStr = 0, worldName = 0; };
struct ExpGp { int dungeonId, diff, level, exp, spx, gp, minStage, maxStage; };
struct Infinity { std::string id; std::vector<std::string> stages; std::vector<std::pair<int,int>> rankScore; std::string raw; };
struct PetCostume { int itemId; std::string model, tex, showroomTex, kind; };

// ---------- estado do jogador (persistente) ----------
struct Rune { int uid = 0, tier = 0, slot = 0, enchant = 0; std::string main, second; int equipped = 0;
    int grade = 1; long long exp = 0; std::vector<std::pair<std::string,int>> sec; };   // [forja] raridade 0-3, EXP acumulada, atributos secundarios com nivel 0-2 (second = o primeiro)
struct DailyProg { long long cycle = -1; int count = 0, mask = 0; };   // mask: bit k = sub k ja recebida
struct State {
    long long gp = 0, vp = 0, points = 0;            // GP, VP (growth), pontos de loja [EST]
    std::map<long long, std::vector<int>> sockets;   // key = itemId; valor = cartas por slot (0 vazio)
    std::map<int, std::vector<Effect>> itemAttrs;    // atributos sorteados por itemId
    std::vector<Rune> runes; int nextRuneUid = 1;
    std::map<int,int> runeShopBought;
    int chaseLevel = 0; long long chaseExp = 0;
    std::map<int,int> chaseSkillLv;                  // skillID -> nivel
    std::set<int> titles; int equippedTitle = -1;
    int attendanceDay = 0; long long attendanceLastDay = -1;   // dia local (epoch/86400)
    std::map<int,long long> dailyClaimed;            // questId -> dia local
    int growthDone = -1;                             // ultimo ID de growth concluido
    int chasePage = 0, chaseBonus = 0;               // pagina ativa (0-5) e pontos vindos de Chase Point
    std::map<int, std::map<int,int>> chasePages;     // paginas inativas: pagina -> skillID -> nivel
    std::set<int> cardSeen, coordiOwned, vipClaimed; // colecao de cartas; partes coordi registradas; indices VIP
    std::map<long long,int> attDays;                 // dia local com presenca -> indice da recompensa
    std::set<int> attBonus;                          // (ano*12+mes)*2 + (0 mensal | 1 perfeita)
    std::map<int, DailyProg> dailyProg;
    std::map<std::string,int> counters;              // contadores das missoes de growth (Craft, Socket, Clear...)
};

inline std::string itemIcon(int itemId) {
    char b[32]; snprintf(b, sizeof b, "sbta%03d.dds", itemId / 10); return b;
}

// Valores AUSENTES nos dados do depot (ficavam no servidor). Todos [EST]; ver sysitems/est.txt.
inline const std::map<std::string, double>& EST_DEFAULTS() {
    static const std::map<std::string, double> m = {
        {"breakup_rate", 0.5},          // fracao dos materiais da receita devolvida ao desmontar
        {"gacha_gem_gp", 5000},         // preco da gema selada
        {"gacha_scroll_gp", 2000},      // preco do Seal Breaker Scroll
        {"hero_price_per_level", 5},    // Hero's Bullion Fragment por nivel do anel
        {"attendance_points", 50}, {"daily_points", 100}, {"clear_points", 10}, {"coordi_points", 10},
        {"title_points", 500},         // pontos para liberar um titulo sem o item
        {"month_days", 15},             // presencas no mes para o premio mensal
        {"vip_days_per_week", 7},       // presencas por "semana" de VIP_FINAL_REWARD
        {"chase_exp_rate", 1},          // exp de Chase por exp de dungeon
        {"summon_tier_min", 0}, {"summon_tier_max", 2}, {"special_tier_min", 2}, {"special_tier_max", 4}, // tiers dos baus de runa
    };
    return m;
}

class Systems {
public:
    std::map<std::string, double> tuning = EST_DEFAULTS();
    double est(const char* k) const { auto i = tuning.find(k); return i == tuning.end() ? 0 : i->second; }
    std::map<int, DailySub> dailySubs; std::vector<Reward> attendanceGrowth;
    std::vector<CoordiSeason> coordiSeasons; std::vector<CoordiSetItem> coordiSets;
    std::vector<int> gachaPool; std::vector<HeroItem> heroItems;
    // tabelas
    std::map<int, Card> cards;
    int mixMin = 2, mixMax = 7; std::map<int,int> mixPts; std::vector<MixRange> mixRanges;
    std::map<int, std::vector<std::pair<int,float>>> mixGroups;
    std::map<int, std::vector<std::array<int,3>>> socketByGrade;  // grade -> {tipo,qtd,chance}
    std::vector<ItemSet> sets; std::map<int,int> itemToSet;
    std::map<int, AttrTable> attrs;
    std::vector<Recipe> recipesAll;
    std::vector<ChaseSkill> chaseSkills_; std::vector<long long> chaseExpTbl;
    std::map<int, Title> titles; std::vector<std::vector<std::pair<int,int>>> petGroups;
    std::vector<Reward> attendance, vip; std::vector<DailyQuest> daily; std::vector<Growth> growth;
    std::vector<PointItem> pointShop; std::map<int, std::vector<int>> gachaBuy; std::vector<int> gachaList;
    std::map<std::string, std::array<float,2>> runeMax; std::map<int, std::vector<std::string>> runeFirstBySlot;
    std::vector<std::vector<float>> runeFirstRate; std::vector<float> runeSecondRate;
    std::vector<float> runeEnchFirst, runeEnchSecond; std::vector<std::vector<long long>> runeExp;
    std::vector<std::pair<std::string,float>> runeSecondDrop; std::vector<RuneSetOpt> runeSets;
    std::vector<std::vector<int>> runeToBlackstone; std::vector<RuneShopItem> runeShop;
    std::vector<Dungeon> dungeons_; std::vector<ExpGp> expgp; std::vector<Infinity> infinity;
    std::vector<std::pair<int,int>> petHyper; std::vector<PetCostume> petCostumes;
    State st;
    std::mt19937 rng{12345};
    void seed(unsigned s) { rng.seed(s); }

    bool load(const std::string& root) {
        std::string r = root; if (!r.empty() && r.back() != '/' && r.back() != '\\') r += '/';
        bool ok = true;
        ok &= loadCards(r + "cards/"); ok &= loadSets(r + "sets/sets.txt");
        ok &= loadAttrs(r + "attributes/attributes.txt"); loadRunes(r + "runes/runes.txt");
        ok &= loadForge(r + "forge/forge.txt"); loadChase(r + "chase/chase.txt");
        loadTitles(r + "titles/titles.txt"); loadProgress(r + "progress/");
        loadDungeon(r + "herodungeon/"); loadPet(r + "petextra/petextra.txt");
        loadCoordiData(r); loadTuning(r + "sysitems/est.txt"); buildHeroItems(); for (auto& s : sets) if (!s.nameBr.empty()) s.name = s.nameBr;
        return ok;
    }

    // ================= stats =================
    Stats bonus(const std::vector<int>& equipped, int charId) const {
        (void)charId; // sets/cartas nao filtram por personagem nos dados exportados [EST]
        Stats s;
        std::map<int,int> setCount;
        for (int id : equipped) {
            auto so = st.sockets.find(id);
            if (so != st.sockets.end())
                for (int c : so->second) { auto ci = cards.find(c); if (ci != cards.end()) for (auto& e : ci->second.effects) s.add(e.attr, e.value); }
            auto at = st.itemAttrs.find(id);
            if (at != st.itemAttrs.end()) for (auto& e : at->second) s.add(e.attr, e.value);
            auto it = itemToSet.find(id); if (it != itemToSet.end()) setCount[it->second]++;
        }
        for (auto& kv : setCount) for (auto& b : sets[kv.first].bonus)
            if (b.pieces <= kv.second) for (auto& e : b.eff) s.add(e.attr, e.value);
        s.addAll(runeStats());
        // titulos: bonus do titulo equipado e de toda a cadeia prev (acumulativo, doc)
        int t = st.equippedTitle; int guard = 0;
        while (t != -1 && guard++ < 64) { auto ti = titles.find(t); if (ti == titles.end()) break;
            s.hpRec += ti->second.hpRec; s.confuseDec += ti->second.confuseDec; s.arenaTime += ti->second.arenaTime; t = ti->second.prev; }
        s.addAll(chaseStats());
        return s;
    }

    // ================= cartas / sockets =================
    // Numero de sockets abertos para a grade do item (tabela default_grade, tipo 0) [EST: grade = raridade 0-3].
    int socketCount(int grade) const {
        auto g = socketByGrade.find(std::max(0, std::min(3, grade)));
        if (g == socketByGrade.end()) return 0;
        int n = 0; for (auto& e : g->second) if (e[0] == 0) n += e[1];
        return n;
    }
    Result socketCard(int itemId, int slot, int cardId, std::vector<int>& inv, int itemGrade = 3) {
        if (!cards.count(cardId)) return FAIL("Carta inválida");
        int n = socketCount(itemGrade); if (slot < 0 || slot >= n) return FAIL("Socket fechado");
        if (!hasItem(inv, itemId)) return FAIL("Item não possuído");
        if (!takeItem(inv, cardId, 1)) return FAIL("Carta não possuída");
        auto& v = st.sockets[itemId]; if ((int)v.size() < n) v.resize(n, 0);
        if (v[slot]) { inv.push_back(cardId); return FAIL("Socket ocupado"); }
        v[slot] = cardId; return OK("Carta inserida: " + cards.at(cardId).name);
    }
    // Retirar exige Socket Gem (item id passado pelo chamador; id real nao confirmado [EST]).
    Result unsocketCard(int itemId, int slot, std::vector<int>& inv, int socketGemId = 287060) {
        auto it = st.sockets.find(itemId);
        if (it == st.sockets.end() || slot < 0 || slot >= (int)it->second.size() || !it->second[slot]) return FAIL("Socket vazio");
        if (socketGemId >= 0 && !takeItem(inv, socketGemId, 1)) return FAIL("Você precisa de um Removedor");   // [forja] item 287060
        inv.push_back(it->second[slot]); it->second[slot] = 0; return OK("Carta removida");
    }
    // Fusao: 2-7 cartas -> pontos por tier -> faixa -> grupo -> carta. Consome materiais.
    Result fuseCards(const std::vector<int>& mats, std::vector<int>& inv, int* outCard = nullptr) {
        if ((int)mats.size() < mixMin || (int)mats.size() > mixMax) return FAIL("Use de 2 a 7 cartas");
        std::vector<int> tmp = inv; int pts = 0;
        for (int c : mats) { auto ci = cards.find(c); if (ci == cards.end()) return FAIL("Material não é carta");
            if (!takeItem(tmp, c, 1)) return FAIL("Carta não possuída"); pts += mixPts.count(ci->second.tier) ? mixPts.at(ci->second.tier) : 1; }
        const MixRange* r = nullptr;
        for (auto& m : mixRanges) if (pts >= m.lo && pts <= m.hi) r = &m;
        if (!r && !mixRanges.empty()) r = pts < mixRanges.front().lo ? &mixRanges.front() : &mixRanges.back();
        if (!r) return FAIL("Tabela de fusão ausente");
        int grp = pick(r->groups); auto g = mixGroups.find(grp);
        if (g == mixGroups.end() || g->second.empty()) return FAIL("Grupo vazio");
        int res = pick(g->second);
        inv = tmp; inv.push_back(res); if (outCard) *outCard = res;
        auto ci = cards.find(res);
        return OK("Fusão: " + (ci != cards.end() ? ci->second.name : std::to_string(res)));
    }
    struct CardEntry { int id, count, tier; std::string name, icon; };
    std::vector<CardEntry> ownedCards(const std::vector<int>& inv) const {
        std::map<int,int> c; for (int i : inv) if (cards.count(i)) c[i]++;
        std::vector<CardEntry> v; for (auto& kv : c) { auto& cd = cards.at(kv.first);
            v.push_back({kv.first, kv.second, cd.tier, cd.name, itemIcon(kv.first)}); }
        return v;
    }
    void noteCards(const std::vector<int>& inv) { for (int i : inv) if (cards.count(i)) st.cardSeen.insert(i); }   // colecao
    std::vector<CardEntry> cardBook() const {
        std::vector<CardEntry> v; for (auto& kv : cards) if (kv.second.show)
            v.push_back({kv.first, 0, kv.second.tier, kv.second.name, itemIcon(kv.first)});
        return v;
    }

    // ================= atributos =================
    // Sorteia/aplica a tabela de atributos ao item. RANDOM: n atributos distintos por peso (n = count).
    Result rollAttributes(int itemId, int attrNum, int count = 1) {
        auto a = attrs.find(attrNum); if (a == attrs.end()) return FAIL("Tabela de atributo ausente");
        std::vector<Effect> out;
        if (a->second.type == "RANDOM") {
            std::vector<Effect> pool = a->second.list;
            for (int k = 0; k < count && !pool.empty(); ++k) {
                std::vector<std::pair<int,float>> w; for (size_t i = 0; i < pool.size(); ++i) w.push_back({(int)i, pool[i].chance});
                int i = pick(w); out.push_back(pool[i]);
                std::string nm = pool[i].attr; pool.erase(std::remove_if(pool.begin(), pool.end(), [&](const Effect& e){return e.attr==nm;}), pool.end());
            }
        } else out = a->second.list; // FIXED / SELECTIVE [EST: SELECTIVE = escolha do jogador; aplica todos]
        st.itemAttrs[itemId] = out; return OK("Atributos aplicados");
    }

    // ================= sets =================
    struct SetView { int idx; std::string name; int have, total; std::vector<SetBonus> bonus; };
    std::vector<SetView> setsFor(const std::vector<int>& equipped) const {
        std::map<int,int> c; for (int id : equipped) { auto it = itemToSet.find(id); if (it != itemToSet.end()) c[it->second]++; }
        std::vector<SetView> v; for (auto& kv : c) { auto& s = sets[kv.first];
            v.push_back({s.idx, s.name, kv.second, (int)s.parts.size(), s.bonus}); }
        return v;
    }

    // ================= forja =================
    struct RecipeView { int idx, itemId, price; bool canMake; std::string name, icon; };
    std::vector<RecipeView> recipes(const std::vector<int>& inv, bool onlyMakeable = false) const {
        std::vector<RecipeView> v;
        for (auto& r : recipesAll) { bool can = canForge(r, inv);
            if (onlyMakeable && !can) continue; v.push_back({r.idx, r.itemId, r.price, can, r.name, itemIcon(r.itemId)}); }
        return v;
    }
    Result forge(int recipeIdx, std::vector<int>& inv) {
        if (recipeIdx < 0 || recipeIdx >= (int)recipesAll.size()) return FAIL("Receita inválida");
        auto& r = recipesAll[recipeIdx];
        if (st.gp < r.price) return FAIL("GP insuficiente");
        for (auto& m : r.mats) if (itemlock::block(m.first)) return FAIL("Material trancado");   // [telas]
        if (!canForge(r, inv)) return FAIL("Materiais insuficientes");
        for (auto& m : r.mats) takeItem(inv, m.first, m.second);
        st.gp -= r.price; int n = r.count > 0 ? r.count : 1; // Count=-1 = item permanente/1 unidade [EST]
        for (int i = 0; i < n; ++i) inv.push_back(r.itemId);
        return OK("Forjado: " + r.name);
    }

    // Desmontar: nao ha tabela de desmonte nos dados. [EST]: devolve breakup_rate dos materiais da receita do item
    // (arredondado para baixo, sem GP; se tudo der 0, 1 unidade do primeiro material).
    std::function<std::vector<std::pair<int,int>>(int)> yieldHook;   // [forja]
    const Recipe* recipeFor(int itemId) const { for (auto& r : recipesAll) if (r.itemId == itemId) return &r; return nullptr; }
    std::vector<std::pair<int,int>> breakupYield(int itemId) const {
        if (yieldHook) return yieldHook(itemId);   // [forja] elementos por nivel e raridade
        std::vector<std::pair<int,int>> v; const Recipe* r = recipeFor(itemId); if (!r) return v;
        for (auto& m : r->mats) { int n = (int)std::floor(m.second * est("breakup_rate")); if (n > 0) v.push_back({m.first, n}); }
        if (v.empty() && !r->mats.empty()) v.push_back({r->mats[0].first, 1});
        return v;
    }
    Result forgeBreakup(int itemId, int count, std::vector<int>& inv) {
        auto y = breakupYield(itemId); if (y.empty()) return FAIL("Item não pode ser desmanchado");
        if (count < 1) return FAIL("Quantidade inválida");
        if (!takeItem(inv, itemId, count)) return FAIL("Item não possuído");
        int tot = 0; for (auto& m : y) for (int i = 0; i < m.second * count; ++i) { inv.push_back(m.first); tot++; }
        return OK("Desmontado: " + std::to_string(tot) + " materiais");
    }

    // ================= loja do heroi =================
    // Estoque e precos da loja nao estao nos dados. [EST]: aneis "Hero's ... (Level N)" de sets.txt, pagos com
    // Hero's Bullion Fragment (367110, recompensa real das missoes diarias de hero dungeon).
    std::vector<int> heroStock() const { std::vector<int> v; for (size_t i = 0; i < heroItems.size(); ++i) if (heroItems[i].level == 2) v.push_back((int)i); return v; }
    int heroPrice(int idx) const { return std::max(1, (int)(heroItems[idx].level * est("hero_price_per_level"))); }
    Result heroBuy(int idx, std::vector<int>& inv) {
        if (idx < 0 || idx >= (int)heroItems.size()) return FAIL("Item inválido");
        if (!takeItem(inv, HERO_COIN_ITEM, heroPrice(idx))) return FAIL("Fragmentos insuficientes");
        inv.push_back(heroItems[idx].itemId); return OK("Comprado: " + heroItems[idx].name);
    }
    Result heroUpgrade(int idx, std::vector<int>& inv) {
        if (idx < 0 || idx >= (int)heroItems.size()) return FAIL("Item inválido");
        int nx = heroItems[idx].next; if (nx < 0) return FAIL("Nível máximo");
        if (!hasItem(inv, heroItems[idx].itemId)) return FAIL("Item não possuído"); if (itemlock::block(heroItems[idx].itemId)) return FAIL("Item trancado");   // [telas]
        if (!takeItem(inv, HERO_COIN_ITEM, heroPrice(nx))) return FAIL("Fragmentos insuficientes");
        takeItem(inv, heroItems[idx].itemId, 1); inv.push_back(heroItems[nx].itemId); return OK("Aprimorado: " + heroItems[nx].name);
    }

    // ================= coordi =================
    static bool inSeason(const CoordiSeason& s, int id) { return std::binary_search(s.items.begin(), s.items.end(), id); }
    int seasonOwned(const CoordiSeason& s) const { int n = 0; for (int id : st.coordiOwned) n += inSeason(s, id); return n; }
    // Registra na colecao as partes coordi possuidas (conjuntos da loja contam por suas partes). Nao consome itens.
    // Premio por colecao nao consta nos dados: coordi_points por parte nova [EST].
    Result coordiRegister(const std::vector<int>& owned) {
        std::set<int> have(owned.begin(), owned.end()), parts; int n = 0;
        for (auto& c : coordiSets) if (have.count(c.id)) parts.insert(c.parts.begin(), c.parts.end());
        for (auto& s : coordiSeasons) for (int id : have) if (inSeason(s, id)) parts.insert(id);
        for (int p : parts) for (auto& s : coordiSeasons) if (inSeason(s, p)) { n += st.coordiOwned.insert(p).second; break; }
        if (!n) return FAIL("Nada novo para registrar");
        st.points += (long long)(n * est("coordi_points")); return OK("Partes registradas: " + std::to_string(n));
    }

    // ================= runas =================
    // Modelo [EST]: tier 0-4 (T1-T5), slot 0-4; stat principal = max[ABILITY][0] * firstRate[slot?][tier] * enchMult.
    Result addRune(int tier, int slot, std::string main = "", int* outUid = nullptr, int grade = -1) {
        if (tier < 0 || tier > 4 || slot < 0 || slot > 4) return FAIL("Runa inválida");
        auto f = runeFirstBySlot.find(slot);
        if (main.empty() && f != runeFirstBySlot.end() && !f->second.empty())
            main = f->second[std::uniform_int_distribution<int>(0, (int)f->second.size()-1)(rng)];
        Rune r; r.uid = st.nextRuneUid++; r.tier = tier; r.slot = slot; r.main = main;
        r.grade = grade >= 0 ? grade : pick({{0, 55.f}, {1, 28.f}, {2, 13.f}, {3, 4.f}});   // [forja] raridade [EST]; secundarios de saida = raridade [INF]
        for (int k = 0; k < r.grade; ++k) runeAddSecond(r); r.second = r.sec.empty() ? "" : r.sec[0].first;
        st.runes.push_back(r); if (outUid) *outUid = r.uid; return OK("Runa obtida");
    }
    Result equipRune(int uid, bool on) {
        Rune* r = rune(uid); if (!r) return FAIL("Runa inválida");
        if (on) for (auto& o : st.runes) if (o.equipped && o.slot == r->slot) o.equipped = 0;
        r->equipped = on; return OK(on ? "Runa equipada" : "Runa removida");
    }
    // [forja] Regra do cliente: cada Pedra Sombria da 100 de EXP e custa 600 GP (ate 1000 por vez); 1 em 101 rende x4 e 9 em 101 rendem x2.
    // RUNE_EXP e acumulada; ao passar por +3, +6, +9 e +10 ganha um atributo secundario (ate 3) ou melhora um que ja existe (ate nivel 2).
    void runeAddSecond(Rune& r) {
        std::vector<std::pair<int,float>> w; bool full = r.sec.size() >= 3;
        for (size_t i = 0; i < runeSecondDrop.size(); ++i) { auto& n = runeSecondDrop[i].first; int lv = -1; for (auto& x : r.sec) if (x.first == n) lv = x.second;
            if (n == r.main || (full ? lv < 0 || lv >= 2 : lv >= 0)) continue; w.push_back({(int)i, runeSecondDrop[i].second}); }
        if (w.empty()) return; auto& n = runeSecondDrop[pick(w)].first;
        for (auto& x : r.sec) if (x.first == n) { x.second++; return; } r.sec.push_back({n, 0}); if (r.second.empty()) r.second = n; }
    long long runeExpMax(const Rune& r) const { return r.tier < (int)runeExp.size() && !runeExp[r.tier].empty() ? runeExp[r.tier].back() : 0; }
    int runeLevelAt(const Rune& r, long long e) const { int n = 0; if (r.tier < (int)runeExp.size()) for (long long q : runeExp[r.tier]) if (e >= q) n++; return std::min(10, n); }
    int runeStonesToMax(const Rune& r) const { return (int)std::min(1000LL, (runeExpMax(r) - r.exp + 99) / 100); }
    Rune* runeOf(int uid) { return rune(uid); }
    int runeBreakYield(const Rune& r) const { int g = std::max(0, std::min(3, r.grade)); return (r.tier < (int)runeToBlackstone.size() && g < (int)runeToBlackstone[r.tier].size() ? runeToBlackstone[r.tier][g] : 0) + (int)(r.exp / 100 * 0.7); }
    Result runeEnchant(int uid, int n, int& dark, int* great = nullptr) {
        Rune* r = rune(uid); if (!r) return FAIL("Runa inválida"); if (r->exp >= runeExpMax(*r)) return FAIL("Nível máximo");
        n = std::min(n, runeStonesToMax(*r)); if (n < 1 || dark < n) return FAIL("Pedras Sombrias insuficientes"); if (st.gp < n * 600LL) return FAIL("GP insuficiente");
        dark -= n; st.gp -= n * 600LL; int k = std::uniform_int_distribution<int>(0, 100)(rng), m = k < 1 ? 4 : k < 10 ? 2 : 1, old = r->enchant; if (great) *great = m;
        r->exp = std::min(runeExpMax(*r), r->exp + n * 100LL * m); r->enchant = std::max(old, runeLevelAt(*r, r->exp));
        for (int q : {3, 6, 9, 10}) if (old < q && r->enchant >= q) runeAddSecond(*r);
        return OK((m == 4 ? "EXP x4! " : m == 2 ? "EXP x2! " : "") + std::string("Runa +") + std::to_string(r->enchant)); }
    Result runeBreak(int uid, int& dark) {
        for (size_t i = 0; i < st.runes.size(); ++i) if (st.runes[i].uid == uid) { if (st.runes[i].equipped) return FAIL("Remova a runa antes"); int y = runeBreakYield(st.runes[i]); dark += y; st.runes.erase(st.runes.begin() + i); return OK("Pedras Sombrias +" + std::to_string(y)); }
        return FAIL("Runa inválida"); }
    Result buyRuneShop(int shopId, std::vector<int>& inv) {
        for (auto& s : runeShop) if (s.id == shopId) {
            if (s.limit > 0 && st.runeShopBought[shopId] >= s.limit) return FAIL("Limite de compra");
            if (st.gp < s.gp) return FAIL("GP insuficiente");
            if (st.vp < s.vp) return FAIL("VP insuficiente");
            st.gp -= s.gp; st.vp -= s.vp; st.runeShopBought[shopId]++;
            for (int i = 0; i < std::max(1, s.count); ++i) inv.push_back(s.itemId);
            return OK("Comprado: " + s.name);
        }
        return FAIL("Item inválido");
    }
    // Bau de runas do inventario -> 1 runa. Tiers dos baus de presenca vem do nome (T1~T2 / T3); os da loja sao [EST].
    static bool isRuneChest(int id) { return id == 1637760 || id == 1637770 || id == 1637780 || id == 1637790; }
    Result openRuneChest(std::vector<int>& inv, int* outUid = nullptr) {
        for (int id : {1637790, 1637780, 1637770, 1637760}) if (st.runes.size() < 300 && takeItem(inv, id, 1)) {   // [forja] MaxRuneInven
            int lo = 0, hi = 1;
            if (id == 1637770) lo = hi = 2; else if (id == 1637780) hi = 2; else if (id == 1637790) hi = 4;   // [forja] T1~T3 e T1~T5: nome oficial
            lo = std::max(0, std::min(4, lo)); hi = std::max(lo, std::min(4, hi));
            int t = std::uniform_int_distribution<int>(lo, hi)(rng), sl = std::uniform_int_distribution<int>(0, 4)(rng);
            Result r = addRune(t, sl, "", outUid); r.msg = "Runa T" + std::to_string(t + 1) + " obtida"; return r;
        }
        return FAIL("Sem baú de runas");
    }
    // os scripts dao as taxas em fracao (0.065) e o dano critico em pontos (50); o resto do jogo usa porcentagem
    static float runePct(const std::string& n) { return n.find("RATE") != std::string::npos || n == "ABILITY_AREA_RESISTANCE" || n == "ABILITY_COUNTER_DEF" ? 100.f : 1.f; }
    Stats runeStats() const {
        Stats s; std::map<int,int> dummy;
        for (auto& r : st.runes) if (r.equipped) {
            float ench = r.enchant < (int)runeEnchFirst.size() ? runeEnchFirst[r.enchant] : 1.f;
            auto m = runeMax.find(r.main);
            float rate = (r.grade < (int)runeFirstRate.size() && r.tier < (int)runeFirstRate[r.grade].size()) ? runeFirstRate[r.grade][r.tier]   // [forja] a linha e a raridade
                       : (r.tier < (int)runeSecondRate.size() ? runeSecondRate[r.tier] : 0.f);
            if (m != runeMax.end()) s.add(r.main, m->second[0] * rate * ench * runePct(r.main));
            float r2 = r.tier < (int)runeSecondRate.size() ? runeSecondRate[r.tier] : 0.f;
            for (auto& q : r.sec) { auto m2 = runeMax.find(q.first); float e2 = runeEnchSecond.empty() ? 1.f : runeEnchSecond[std::min((int)runeEnchSecond.size()-1, q.second)];   // [forja] cada secundario tem o seu nivel
                if (m2 != runeMax.end()) s.add(q.first, m2->second[1] * r2 * e2 * runePct(q.first)); }
        }
        // set de runas (RuneSetOptionType por EquipCount): efeito por tipo nao documentado -> other [EST]
        return s;
    }

    // ================= Chase =================
    long long chaseExpNeeded(int lv) const { return (lv + 1 < (int)chaseExpTbl.size()) ? chaseExpTbl[lv + 1] : -1; }
    int chasePointsFree() const { int used = 0; for (auto& kv : st.chaseSkillLv) used += kv.second; return st.chaseLevel + st.chaseBonus - used; } // 1 ponto/nivel [EST]
    int chaseLevel() const { return st.chaseLevel; }
    Result addChaseExp(long long e) {
        st.chaseExp += e; int up = 0;
        for (;;) { long long need = chaseExpNeeded(st.chaseLevel); if (need <= 0 || st.chaseExp < need) break;
            st.chaseExp -= need; st.chaseLevel++; up++; }
        return OK(up ? "Chase nível " + std::to_string(st.chaseLevel) : "Chase exp +" + std::to_string(e));
    }
    Result chaseLearn(int skillId) {
        for (auto& k : chaseSkills_) if (k.skillId == skillId) {
            int& lv = st.chaseSkillLv[skillId];
            if (lv >= k.maxLevel) return FAIL("Skill no máximo");
            if (chasePointsFree() <= 0) return FAIL("Sem pontos de Chase");
            lv++; return OK("Skill Chase nv " + std::to_string(lv));
        }
        return FAIL("Skill inválida");
    }
    // Chase Point (item real 1631480): 1 ponto extra por item [EST].
    Result useChasePoint(std::vector<int>& inv) {
        if (!takeItem(inv, CHASE_POINT_ITEM, 1)) return FAIL("Sem pontos de Chase");
        st.chaseBonus++; return OK("Chase Point usado");
    }
    // Zera as skills de um grupo (coluna 0-2) e devolve os pontos. Custo nao consta nos dados: gratis [EST].
    Result chaseReset(int group) {
        int back = 0;
        for (auto& k : chaseSkills_) if (k.group == group) { auto i = st.chaseSkillLv.find(k.skillId); if (i != st.chaseSkillLv.end()) { back += i->second; st.chaseSkillLv.erase(i); } }
        return back ? OK("Pontos devolvidos: " + std::to_string(back)) : FAIL("Nada para zerar");
    }
    // Paginas = distribuicoes alternativas dos mesmos pontos [EST: a tela tem 6 botoes; a regra nao esta nos dados].
    Result chaseSetPage(int p) {
        if (p < 0 || p > 5) return FAIL("Página inválida");
        if (p == st.chasePage) return OK("Página " + std::to_string(p + 1));
        st.chasePages[st.chasePage] = st.chaseSkillLv; st.chaseSkillLv = st.chasePages[p]; st.chasePages.erase(p); st.chasePage = p;
        return OK("Página " + std::to_string(p + 1));
    }
    const std::vector<ChaseSkill>& chaseSkills() const { return chaseSkills_; }
    Stats chaseStats() const {
        Stats s;
        for (auto& k : chaseSkills_) { auto it = st.chaseSkillLv.find(k.skillId); if (it == st.chaseSkillLv.end()) continue;
            float v = k.value * it->second;
            switch (k.statType) { // enum ABILITY_* do topo de ChaseSystem.lua
                case 0: s.atk += v; break; case 1: s.def += v; break; case 2: s.hp += v; break;
                case 37: s.hpPct += v; break; case 50: s.startMp += v; break; case 51: s.skillDmg += v; break;
                case 52: s.giveTakeDmg += v; break; case 53: s.bossDmg += v; break; case 54: s.bossDef += v; break;
                case 55: s.mpCostDec += v; break; case 56: s.cooldownDec += v; break;
                case 57: s.expBonus += v; break; case 58: s.gpBonus += v; break; case 60: s.areaResist += v; break;
                default: s.other["CHASE_" + std::to_string(k.statType)] += v; }
        }
        return s;
    }

    // ================= titulos =================
    struct TitleView { int id; std::string name, icon; bool owned, equipped; };
    std::vector<TitleView> titleList() const {
        std::vector<TitleView> v; for (auto& kv : titles)
            v.push_back({kv.first, kv.second.name, itemIcon(kv.first), st.titles.count(kv.first) > 0, st.equippedTitle == kv.first});
        return v;
    }
    Result unlockTitle(int id) {
        auto t = titles.find(id); if (t == titles.end()) return FAIL("Título inválido");
        if (t->second.prev != -1 && !st.titles.count(t->second.prev)) return FAIL("Requer titulo anterior");
        st.titles.insert(id); return OK("Título: " + t->second.name);
    }
    Result equipTitle(int id) {
        if (id == -1) { st.equippedTitle = -1; return OK("Título removido"); }
        if (!st.titles.count(id)) return FAIL("Título não possuído");
        st.equippedTitle = id; return OK("Título equipado");
    }

    // ================= progressao =================
    static long long daysFromCivil(int y, int m, int d) {
        y -= m <= 2; long long era = (y >= 0 ? y : y - 399) / 400; unsigned yoe = (unsigned)(y - era * 400);
        unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + (long long)doe - 719468;
    }
    static void civil(long long z, int& y, int& m, int& d) {
        z += 719468; long long era = (z >= 0 ? z : z - 146096) / 146097; unsigned doe = (unsigned)(z - era * 146097);
        unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
        d = (int)(doy - (153 * mp + 2) / 5 + 1); m = (int)(mp < 10 ? mp + 3 : mp - 9); y = (int)(yoe + era * 400) + (m <= 2);
    }
    static int monthLen(int y, int m) { return (int)(m == 12 ? 31 : daysFromCivil(y, m + 1, 1) - daysFromCivil(y, m, 1)); }
    static long long today() { time_t t = time(nullptr); struct tm* l = localtime(&t); return daysFromCivil(l->tm_year + 1900, l->tm_mon + 1, l->tm_mday); }
    Result claimAttendance(std::vector<int>& inv, long long day = -1) {
        if (day < 0) day = today();
        if (st.attendanceLastDay == day) return FAIL("Já recebido hoje");
        if (attendance.empty()) return FAIL("Sem calendário");
        int idx = st.attendanceDay % (int)attendance.size();
        auto& a = attendance[idx];
        for (int i = 0; i < std::max(1, a.count); ++i) inv.push_back(a.itemId);
        st.attendanceDay++; st.attendanceLastDay = day; st.attDays[day] = idx; st.points += (long long)est("attendance_points");
        return OK("Dia " + std::to_string(a.key) + ": " + a.name);
    }
    const std::vector<Reward>& attendanceList() const { return attendance; }
    int monthPresences(int y, int m) const { long long a = daysFromCivil(y, m, 1); int n = 0; for (auto& k : st.attDays) n += k.first >= a && k.first < a + monthLen(y, m); return n; }
    // Premios mensal/perfeito: os dados so trazem os calendarios. [EST]: mensal = month_days presencas -> ultimo item do
    // calendario de crescimento (dia 15); perfeita = todos os dias do mes -> item do dia 14.
    Result attendanceMonth(int y, int m, bool perfect, std::vector<int>& inv) {
        int key = (y * 12 + m) * 2 + (perfect ? 1 : 0), n = monthPresences(y, m), need = perfect ? monthLen(y, m) : (int)est("month_days");
        if (st.attBonus.count(key)) return FAIL("Já recebido neste mês");
        if (n < need) return FAIL("Presenças: " + std::to_string(n) + "/" + std::to_string(need));
        if (attendanceGrowth.size() < 2) return FAIL("Sem calendário");
        auto& a = attendanceGrowth[attendanceGrowth.size() - (perfect ? 2 : 1)];
        for (int i = 0; i < std::max(1, a.count); ++i) inv.push_back(a.itemId);
        st.attBonus.insert(key); return OK("Prêmio: " + a.name);
    }
    // VIP_FINAL_REWARD {semana,item,qtd}. Nao ha compra de VIP offline: libera com presencas [EST].
    int vipNeed(int i) const { return (int)(vip[i].key * est("vip_days_per_week")); }
    Result vipClaim(int i, std::vector<int>& inv) {
        if (i < 0 || i >= (int)vip.size()) return FAIL("Sem recompensa");
        if (st.vipClaimed.count(i)) return FAIL("Já recebido");
        if (st.attendanceDay < vipNeed(i)) return FAIL("Presenças: " + std::to_string(st.attendanceDay) + "/" + std::to_string(vipNeed(i)));
        for (int k = 0; k < std::max(1, vip[i].count); ++k) inv.push_back(vip[i].itemId);
        st.vipClaimed.insert(i); return OK("Recompensa VIP recebida");
    }
    // Missao diaria com as recompensas reais (linhas `sub`: EXP, GP, itens). O progresso vem de dungeonCleared().
    static long long dailyCycle(const DailyQuest& q, long long day) { return day / std::max(1, q.cycleMin / 1440); }
    const DailyProg dailyState(const DailyQuest& q, long long day) const {
        auto i = st.dailyProg.find(q.id); if (i != st.dailyProg.end() && i->second.cycle == dailyCycle(q, day)) return i->second;
        DailyProg p; p.cycle = dailyCycle(q, day); return p;
    }
    // Fim de dungeon. mode = GC_GM_QUESTn se for hero dungeon. Como esses modos nao existem convertidos, mode vazio
    // conta para todas as missoes [EST]. Tambem soma pontos de loja e exp de Chase [EST].
    void dungeonCleared(long long exp, const std::string& mode = "", long long day = -1) {
        if (day < 0) day = today();
        for (auto& q : daily) { bool hit = mode.empty(); for (auto& sb : q.sub) { auto d = dailySubs.find(sb.second); if (d != dailySubs.end() && d->second.mode == mode) hit = true; }
            if (hit) { DailyProg p = dailyState(q, day); p.count++; st.dailyProg[q.id] = p; } }
        st.counters["Clear"]++; st.points += (long long)est("clear_points"); addChaseExp((long long)(exp * est("chase_exp_rate")));
    }
    Result claimDailyRewards(int questId, int charLevel, std::vector<int>& inv, long long& outExp, long long day = -1) {
        if (day < 0) day = today();
        outExp = 0;
        for (auto& q : daily) if (q.id == questId) {
            if (charLevel < q.startLevel) return FAIL("Requer nível " + std::to_string(q.startLevel));
            DailyProg p = dailyState(q, day); int got = 0, all = 0; long long gp = 0;
            for (size_t k = 0; k < q.sub.size(); ++k) { all |= 1 << k; auto d = dailySubs.find(q.sub[k].second);
                if (d == dailySubs.end() || (p.mask >> k & 1) || p.count < d->second.need) continue;
                for (auto& it : d->second.items) for (int n = 0; n < it.second; ++n) inv.push_back(it.first);
                gp += d->second.gp; outExp += d->second.exp; p.mask |= 1 << k; got++; }
            if (!got) return FAIL(p.mask == all ? "Já concluída neste ciclo" : "Missão incompleta");
            st.gp += gp; if (p.mask == all) { st.dailyClaimed[questId] = day; st.points += (long long)est("daily_points"); }
            st.dailyProg[questId] = p; return OK("Recebido: " + std::to_string(gp) + " GP, " + std::to_string(outExp) + " EXP");
        }
        return FAIL("Missão inválida");
    }
    // (antiga; recompensa so em pontos [EST]. A UI usa claimDailyRewards.)
    // Missao diaria: o chamador informa que as subquests foram cumpridas. Recompensa = pontos [EST: valor do servidor].
    Result claimDaily(int questId, int charLevel, long long day = -1, int pointReward = 100) {
        if (day < 0) day = today();
        for (auto& q : daily) if (q.id == questId) {
            if (charLevel < q.startLevel) return FAIL("Nível insuficiente");
            auto it = st.dailyClaimed.find(questId); long long cyc = std::max(1, q.cycleMin / 1440);
            if (it != st.dailyClaimed.end() && day - it->second < cyc) return FAIL("Já concluída hoje");
            st.dailyClaimed[questId] = day; st.points += pointReward; return OK("Missão diaria concluída");
        }
        return FAIL("Missão inválida");
    }
    // Growth: proxima missao da cadeia; o chamador valida a condicao (Type/Param0).
    const Growth* nextGrowth() const { for (auto& g : growth) if (g.prev == st.growthDone) return &g; return nullptr; }
    Result claimGrowth(std::vector<int>& inv) {
        const Growth* g = nextGrowth(); if (!g) return FAIL("Sem missões");
        st.vp += g->vp; for (int i = 0; i < std::max(1, g->count); ++i) inv.push_back(g->itemId);
        st.growthDone = g->id; return OK("Growth: " + g->name);
    }
    // Maquina de gacha: gema selada + Seal Breaker Scroll -> premio. GachaBuyList so lista o que se COMPRA na tela
    // (gema e pacotes de scroll). A lista de premios ficava no servidor; [EST]: sorteio uniforme nas pecas dos sets
    // marcados GACHASETITEM em sets.txt (itens reais, associacao com cada maquina desconhecida).
    int gachaScroll(int gemId) const { auto g = gachaBuy.find(gemId / 10); return g != gachaBuy.end() && g->second.size() == 1 ? g->second[0] * 10 : SCROLL_ITEM; }
    int gachaScrolls(int gemId, const std::vector<int>& inv) const { // unidades, contando pacotes fechados
        int s = gachaScroll(gemId), n = countItem(inv, s); if (s == SCROLL_ITEM) for (auto& p : scrollPacks()) n += countItem(inv, p.first) * p.second; return n;
    }
    Result gachaPull(int gemId, std::vector<int>& inv, int* outItem = nullptr) {
        if (!gachaBuy.count(gemId / 10)) return FAIL("Gacha inválido");
        if (gachaPool.empty()) return FAIL("Sem lista de prêmios");
        if (!hasItem(inv, gemId)) return FAIL("Sem gema"); if (itemlock::block(gemId)) return FAIL("Gema trancada");   // [telas]
        int s = gachaScroll(gemId);
        if (!hasItem(inv, s) && s == SCROLL_ITEM) for (auto& p : scrollPacks()) if (takeItem(inv, p.first, 1)) { inv.insert(inv.end(), p.second, s); break; }
        if (!takeItem(inv, s, 1)) return FAIL("Sem pergaminho de selo");
        takeItem(inv, gemId, 1); int it = gachaPool[std::uniform_int_distribution<int>(0, (int)gachaPool.size() - 1)(rng)];
        inv.push_back(it); if (outItem) *outItem = it; return OK("Prêmio recebido");
    }
    Result gachaBuySet(int gemId, std::vector<int>& inv) {   // 1 gema + 1 scroll; precos [EST]
        if (!gachaBuy.count(gemId / 10)) return FAIL("Gacha inválido");
        long long c = (long long)(est("gacha_gem_gp") + est("gacha_scroll_gp")); if (st.gp < c) return FAIL("GP insuficiente");
        st.gp -= c; inv.push_back(gemId); inv.push_back(gachaScroll(gemId)); return OK("Gema e scroll comprados");
    }
    // (antiga: sorteava na lista de COMPRA; mantida so para systems_test.cpp. A UI usa gachaPull.)
    // Gacha: consome o item de gacha `gachaId` (id real) e sorteia um do ItemList (uniforme [EST]).
    Result gacha(int gachaId, std::vector<int>& inv, int* outItem = nullptr) {
        auto g = gachaBuy.find(gachaId);
        if (g == gachaBuy.end()) g = gachaBuy.find(gachaId / 10);
        if (g == gachaBuy.end() || g->second.empty()) return FAIL("Gacha inválido");
        int realId = gachaId;
        if (!takeItem(inv, realId, 1)) { realId = g->first * 10; if (!takeItem(inv, realId, 1)) return FAIL("Sem item de gacha"); }
        int it = g->second[std::uniform_int_distribution<int>(0, (int)g->second.size()-1)(rng)];
        int real = it < 100000 ? it * 10 : it; // ids do arquivo sem o zero final [EST]
        inv.push_back(real); if (outItem) *outItem = real;
        return OK("Gacha: item " + std::to_string(real));
    }
    Result buyPointShop(int idx, std::vector<int>& inv) {
        for (auto& p : pointShop) if (p.idx == idx) {
            if (st.points < p.price) return FAIL("Pontos insuficientes");
            st.points -= p.price; inv.push_back(p.itemId * 10); return OK("Comprado: " + p.name); // id/10 no arquivo [EST]
        }
        return FAIL("Item inválido");
    }

    // ================= dungeons =================
    std::vector<const Dungeon*> dungeons(int type = -1) const {
        std::vector<const Dungeon*> v; for (auto& d : dungeons_) if (type < 0 || d.type == type) v.push_back(&d); return v;
    }
    const ExpGp* expGpFor(int dungeonId, int diff) const {
        for (auto& e : expgp) if (e.dungeonId == dungeonId && e.diff == diff) return &e; return nullptr;
    }

    // ================= save =================
    void save(FILE* f) const {
        fprintf(f, "sys_cur %lld %lld %lld\n", st.gp, st.vp, st.points);
        for (auto& kv : st.sockets) { fprintf(f, "sys_card %lld", kv.first); for (int c : kv.second) fprintf(f, " %d", c); fprintf(f, "\n"); }
        for (auto& kv : st.itemAttrs) { fprintf(f, "sys_attr %d", kv.first); for (auto& e : kv.second) fprintf(f, " %s:%g", e.attr.c_str(), e.value); fprintf(f, "\n"); }
        for (auto& r : st.runes) fprintf(f, "sys_rune %d %d %d %d %d %s %s\n", r.uid, r.tier, r.slot, r.enchant, r.equipped,
                                         r.main.empty() ? "-" : r.main.c_str(), r.second.empty() ? "-" : r.second.c_str());
        for (auto& r : st.runes) { fprintf(f, "sys_runex %d %d %lld", r.uid, r.grade, r.exp); for (auto& q : r.sec) fprintf(f, " %s:%d", q.first.c_str(), q.second); fprintf(f, "\n"); }   // [forja]
        for (auto& kv : st.runeShopBought) fprintf(f, "sys_runeshop %d %d\n", kv.first, kv.second);
        fprintf(f, "sys_chase %d %lld\n", st.chaseLevel, st.chaseExp);
        for (auto& kv : st.chaseSkillLv) fprintf(f, "sys_chaseskill %d %d\n", kv.first, kv.second);
        for (int t : st.titles) fprintf(f, "sys_title %d\n", t);
        fprintf(f, "sys_titleeq %d\n", st.equippedTitle);
        fprintf(f, "sys_att %d %lld %d\n", st.attendanceDay, st.attendanceLastDay, st.growthDone);
        for (auto& kv : st.dailyClaimed) fprintf(f, "sys_daily %d %lld\n", kv.first, kv.second);
        for (auto& kv : st.dailyProg) fprintf(f, "sys_dailyprog %d %lld %d %d\n", kv.first, kv.second.cycle, kv.second.count, kv.second.mask);
        fprintf(f, "sys_chasepage %d %d\n", st.chasePage, st.chaseBonus);
        for (auto& pg : st.chasePages) for (auto& kv : pg.second) fprintf(f, "sys_chasealt %d %d %d\n", pg.first, kv.first, kv.second);
        for (auto& kv : st.attDays) fprintf(f, "sys_attday %lld %d\n", kv.first, kv.second);
        saveSet(f, "sys_attbonus", st.attBonus); saveSet(f, "sys_vip", st.vipClaimed);
        saveSet(f, "sys_cardseen", st.cardSeen); saveSet(f, "sys_coordi", st.coordiOwned);
        for (auto& kv : st.counters) fprintf(f, "sys_count %s %d\n", kv.first.c_str(), kv.second);
    }
    bool loadLine(const char* line) {
        if (strncmp(line, "sys_", 4) != 0) return false;
        std::istringstream ss(line); std::string k; ss >> k;
        if (k == "sys_cur") ss >> st.gp >> st.vp >> st.points;
        else if (k == "sys_card") { long long id; ss >> id; std::vector<int> v; int c; while (ss >> c) v.push_back(c); st.sockets[id] = v; }
        else if (k == "sys_attr") { int id; ss >> id; std::vector<Effect> v; std::string t;
            while (ss >> t) { auto p = t.find(':'); if (p != std::string::npos) v.push_back({t.substr(0, p), (float)atof(t.c_str() + p + 1), 0}); }
            st.itemAttrs[id] = v; }
        else if (k == "sys_rune") { Rune r; ss >> r.uid >> r.tier >> r.slot >> r.enchant >> r.equipped >> r.main >> r.second;
            if (r.main == "-") r.main.clear(); if (r.second == "-") r.second.clear();
            if (!r.second.empty()) r.sec.push_back({r.second, 0}); if (r.enchant > 0 && r.tier >= 0 && r.tier < (int)runeExp.size() && r.enchant <= (int)runeExp[r.tier].size()) r.exp = runeExp[r.tier][r.enchant - 1];   // [forja] save antigo: rara, com a EXP do nivel
            st.runes.erase(std::remove_if(st.runes.begin(), st.runes.end(), [&](const Rune& o) { return o.uid == r.uid; }), st.runes.end()); // recarga nao duplica
            st.runes.push_back(r); st.nextRuneUid = std::max(st.nextRuneUid, r.uid + 1); }
        else if (k == "sys_runex") { int u; ss >> u; if (Rune* r = rune(u)) { ss >> r->grade >> r->exp; r->grade = std::max(0, std::min(3, r->grade)); r->sec.clear(); std::string t; while (ss >> t) { auto p = t.find(':'); if (p != std::string::npos) r->sec.push_back({t.substr(0, p), atoi(t.c_str() + p + 1)}); } r->second = r->sec.empty() ? "" : r->sec[0].first; } }   // [forja]
        else if (k == "sys_runeshop") { int a, b; ss >> a >> b; st.runeShopBought[a] = b; }
        else if (k == "sys_chase") ss >> st.chaseLevel >> st.chaseExp;
        else if (k == "sys_chaseskill") { int a, b; ss >> a >> b; st.chaseSkillLv[a] = b; }
        else if (k == "sys_title") { int t; ss >> t; st.titles.insert(t); }
        else if (k == "sys_titleeq") ss >> st.equippedTitle;
        else if (k == "sys_att") ss >> st.attendanceDay >> st.attendanceLastDay >> st.growthDone;
        else if (k == "sys_daily") { int a; long long b; ss >> a >> b; st.dailyClaimed[a] = b; }
        else if (k == "sys_dailyprog") { int a; DailyProg p; ss >> a >> p.cycle >> p.count >> p.mask; st.dailyProg[a] = p; }
        else if (k == "sys_chasepage") ss >> st.chasePage >> st.chaseBonus;
        else if (k == "sys_chasealt") { int p, a, b; ss >> p >> a >> b; st.chasePages[p][a] = b; }
        else if (k == "sys_attday") { long long d; int i; ss >> d >> i; st.attDays[d] = i; }
        else if (k == "sys_attbonus") loadSet(ss, st.attBonus); else if (k == "sys_vip") loadSet(ss, st.vipClaimed);
        else if (k == "sys_cardseen") loadSet(ss, st.cardSeen); else if (k == "sys_coordi") loadSet(ss, st.coordiOwned);
        else if (k == "sys_count") { std::string n; int v; ss >> n >> v; st.counters[n] = v; }
        else return false;
        return true;
    }

    // ================= utilitarios =================
    static bool hasItem(const std::vector<int>& inv, int id) { return std::find(inv.begin(), inv.end(), id) != inv.end(); }
    static int countItem(const std::vector<int>& inv, int id) { return (int)std::count(inv.begin(), inv.end(), id); }
    static bool takeItem(std::vector<int>& inv, int id, int n) {
        if (countItem(inv, id) < n) return false; if (n > 0 && itemlock::block(id)) return false;   // [telas]
        for (int k = 0; k < n; ++k) inv.erase(std::find(inv.begin(), inv.end(), id));
        return true;
    }

    static constexpr int CHASE_POINT_ITEM = 1631480, HERO_COIN_ITEM = 367110, EPIC_COIN = 362080,   /* [telas] Hero's Bullion, a moeda da Loja de Moedas Epicas */ SCROLL_ITEM = 102030;   // nomes conferidos em str_ItemName@us
    static const std::vector<std::pair<int,int>>& scrollPacks() { static const std::vector<std::pair<int,int>> v = {{103160, 10}, {102040, 20}, {329140, 60}}; return v; } // "(10)", "(20)", "(60)"

private:
    static void saveSet(FILE* f, const char* k, const std::set<int>& s) {   // 10 por linha: cabe no buffer de leitura da engine
        int n = 0; for (int v : s) { if (n % 10 == 0) fprintf(f, "%s%s", n ? "\n" : "", k); fprintf(f, " %d", v); n++; } if (n) fprintf(f, "\n");
    }
    static void loadSet(std::istringstream& ss, std::set<int>& s) { int v; while (ss >> v) s.insert(v); }
    Rune* rune(int uid) { for (auto& r : st.runes) if (r.uid == uid) return &r; return nullptr; }
    bool canForge(const Recipe& r, const std::vector<int>& inv) const {
        if (st.gp < r.price) return false;
        for (auto& m : r.mats) if (countItem(inv, m.first) < m.second || itemlock::on(m.first)) return false;   // [telas]
        return true;
    }
    int pick(const std::vector<std::pair<int,float>>& w) {
        float tot = 0; for (auto& p : w) tot += std::max(0.f, p.second);
        if (tot <= 0) return w.empty() ? 0 : w[0].first;
        float x = std::uniform_real_distribution<float>(0, tot)(rng);
        for (auto& p : w) { x -= std::max(0.f, p.second); if (x <= 0) return p.first; }
        return w.back().first;
    }
    // --- parsing ---
    static std::vector<std::string> lines(const std::string& path) {
        std::vector<std::string> v; std::ifstream f(path); std::string l;
        while (std::getline(f, l)) { if (!l.empty() && l.back() == '\r') l.pop_back(); if (!l.empty() && l[0] != '#') v.push_back(l); }
        return v;
    }
    static std::string kv(const std::string& l, const std::string& key) { // "key=valor" ate espaco/virgula/}
        size_t p = 0;
        for (;;) { p = l.find(key + "=", p); if (p == std::string::npos) return "";
            if (p == 0 || strchr(" {,", l[p-1])) break; p++; }
        p += key.size() + 1; size_t e = p;
        if (e < l.size() && l[e] == '{') { int d = 0; for (; e < l.size(); ++e) { if (l[e]=='{') d++; else if (l[e]=='}' && --d==0) { ++e; break; } } return l.substr(p, e - p); }
        while (e < l.size() && !strchr(" ,}", l[e])) ++e;
        return l.substr(p, e - p);
    }
    static std::string kvs(const std::string& l, const std::string& key) { // valor ate o proximo espaco
        auto p = l.find(" " + key + "="); if (p == std::string::npos) return "";
        p += key.size() + 2; auto e = l.find(' ', p); return l.substr(p, e == std::string::npos ? std::string::npos : e - p);
    }
    static int ki(const std::string& l, const std::string& k, int d = 0) { auto s = kv(l, k); return s.empty() ? d : atoi(s.c_str()); }
    static float kf(const std::string& l, const std::string& k) { return (float)atof(kv(l, k).c_str()); }
    static std::vector<std::string> split(const std::string& s, char c) {
        std::vector<std::string> v; std::string t; std::istringstream ss(s); while (std::getline(ss, t, c)) if (!t.empty()) v.push_back(t); return v;
    }
    static std::vector<std::string> tokens(const std::string& s) { // tokens dentro de {...} (sem chaves)
        std::string t; for (char ch : s) t += (ch == '{' || ch == '}') ? ',' : ch; return split(t, ',');
    }
    static std::string brace(const std::string& l) { auto p = l.find('{'); auto e = l.rfind('}'); return p == std::string::npos ? "" : l.substr(p, e - p + 1); }
    static std::string nameOf(const std::string& l) { auto p = l.rfind(" name="); return p == std::string::npos ? "" : l.substr(p + 6); }

    bool loadCards(const std::string& d) {
        for (auto& l : lines(d + "cards.txt")) {
            std::istringstream ss(l); std::string k; Card c; ss >> k >> c.id; if (k != "card") continue;
            c.tier = ki(l, "tier"); c.pair = ki(l, "pair"); c.attrTable = ki(l, "attr"); c.show = ki(l, "show"); c.name = nameOf(l);
            for (auto& e : split(kvs(l, "effects"), ',')) { auto p = e.find(':'); if (p != std::string::npos) c.effects.push_back({e.substr(0, p), (float)atof(e.c_str() + p + 1), 0}); }
            cards[c.id] = c;
        }
        for (auto& l : lines(d + "card_mix.txt")) {
            std::istringstream ss(l); std::string k; ss >> k;
            if (k == "mix_min") ss >> mixMin; else if (k == "mix_max") ss >> mixMax;
            else if (k == "point") mixPts[ki(l, "grade")] = ki(l, "pts");
            else if (k == "range") { MixRange r; ss >> r.lo >> r.hi;
                for (auto& g : split(kvs(l, "groups"), ',')) { auto p = g.find(':'); r.groups.push_back({atoi(g.c_str()), (float)atof(g.c_str() + p + 1)}); }
                mixRanges.push_back(r); }
            else if (k == "group") { int n; ss >> n; std::string t;
                while (ss >> t) { auto p = t.find(':'); if (p != std::string::npos) mixGroups[n].push_back({atoi(t.c_str()), (float)atof(t.c_str() + p + 1)}); } }
        }
        for (auto& l : lines(d + "sockets.txt")) {
            std::istringstream ss(l); std::string k; int g; ss >> k >> g; if (k != "default_grade") continue;
            std::string t; while (ss >> t) { auto v = split(t, ','); if (v.size() == 3) socketByGrade[g].push_back({atoi(v[0].c_str()), atoi(v[1].c_str()), atoi(v[2].c_str())}); }
        }
        return !cards.empty();
    }
    bool loadSets(const std::string& p) {
        for (auto& l : lines(p)) {
            std::istringstream ss(l); std::string k; ItemSet s; ss >> k >> s.idx; if (k != "set") continue;
            s.nameId = ki(l, "name_id"); s.name = kvs(l, "name"); s.nameBr = kvs(l, "name_br");
            for (auto& x : split(kvs(l, "parts"), ',')) s.parts.push_back(atoi(x.c_str()) * 10); // id/10 no arquivo
            std::string b = kvs(l, "bonus");
            if (b != "-") for (auto& seg : split(b, ';')) { auto c = seg.find(':'); if (c == std::string::npos) continue;
                SetBonus sb; sb.pieces = atoi(seg.c_str());
                for (auto& e : split(seg.substr(c + 1), '+')) { auto q = e.find('='); if (q != std::string::npos) sb.eff.push_back({e.substr(0, q), (float)atof(e.c_str() + q + 1), 0}); }
                s.bonus.push_back(sb); }
            if (l.find(" GACHASETITEM=1") != std::string::npos) { gachaPool.insert(gachaPool.end(), s.parts.begin(), s.parts.end());
                for (const char* key : {"ACCESSORYS", "WEAPON"}) for (auto& x : tokens(kv(l, key))) gachaPool.push_back(atoi(x.c_str()) * 10); }
            int i = (int)sets.size(); sets.push_back(s);
            for (int pid : s.parts) if (!itemToSet.count(pid)) itemToSet[pid] = i;
        }
        std::sort(gachaPool.begin(), gachaPool.end()); gachaPool.erase(std::unique(gachaPool.begin(), gachaPool.end()), gachaPool.end());
        return !sets.empty();
    }
    void buildHeroItems() {
        for (auto& s : sets) { auto h = s.name.find("Hero's_"), lv = s.name.find("(Level_"); if (h == std::string::npos || lv == std::string::npos || s.parts.empty()) continue;
            heroItems.push_back({s.parts[0], atoi(s.name.c_str() + lv + 7), -1, s.name.substr(h, lv - h), s.nameBr.empty() ? s.name.substr(h) : s.nameBr}); }
        for (auto& a : heroItems) for (size_t j = 0; j < heroItems.size(); ++j) { auto& b = heroItems[j];
            if (b.base == a.base && b.level > a.level && (a.next < 0 || b.level < heroItems[a.next].level)) a.next = (int)j; }
    }
    void loadCoordiData(const std::string& r) {
        for (auto& l : lines(r + "sets/coordi_season.txt")) { if (l.rfind("season ", 0) != 0) continue;
            CoordiSeason s; s.num = atoi(l.c_str() + 7); for (auto& x : split(kvs(l, "items"), ',')) s.items.push_back(atoi(x.c_str()) * 10);
            std::sort(s.items.begin(), s.items.end()); s.items.erase(std::unique(s.items.begin(), s.items.end()), s.items.end()); coordiSeasons.push_back(s); }
        for (auto& l : lines(r + "coordi/coordi.txt")) { std::istringstream ss(l); std::string k; CoordiSetItem c; ss >> k >> c.id >> c.ch >> c.season; if (k != "set") continue;
            c.name = kvs(l, "name"); for (auto& x : split(kvs(l, "parts"), ',')) { auto p = x.find(':'); if (p != std::string::npos) c.parts.push_back(atoi(x.c_str() + p + 1) * 10); }
            coordiSets.push_back(c); }
    }
    void loadTuning(const std::string& p) { for (auto& l : lines(p)) { std::istringstream ss(l); std::string k, n; double v; if (ss >> k >> n >> v && k == "est" && tuning.count(n)) tuning[n] = v; } }
    bool loadAttrs(const std::string& p) {
        for (auto& l : lines(p)) {
            std::istringstream ss(l); std::string k; AttrTable a; ss >> k >> a.num; if (k != "attr") continue;
            a.grade = ki(l, "grade", -1); a.type = kv(l, "type");
            for (auto& e : split(kvs(l, "list"), ',')) { auto v = split(e, ':'); if (v.size() >= 2)
                a.list.push_back({v[0], (float)atof(v[1].c_str()), v.size() > 2 ? (float)atof(v[2].c_str()) : 0.f}); }
            attrs[a.num] = a;
        }
        return !attrs.empty();
    }
    void loadRunes(const std::string& p) {
        runeExp.resize(5); runeToBlackstone.resize(5);
        for (auto& l : lines(p)) {
            std::istringstream ss(l); std::string k, id; ss >> k >> id; auto t = tokens(brace(l));
            if (k == "rune_max_stat" && t.size() >= 3) runeMax[t[0]] = {(float)atof(t[1].c_str()), (float)atof(t[2].c_str())};
            else if (k == "rune_first_stat_by_slot" && !t.empty()) runeFirstBySlot[atoi(id.c_str())] = std::vector<std::string>(t.begin() + 1, t.end());
            else if (k == "rune_first_stat_rate") { std::vector<float> v; for (auto& x : t) v.push_back((float)atof(x.c_str())); runeFirstRate.push_back(v); }
            else if (k == "rune_second_stat_rate") { float v; ss >> v; runeSecondRate.push_back(v); }
            else if (k == "rune_enchant_level_ability") { auto& dst = id == "FIRST" ? runeEnchFirst : runeEnchSecond;
                for (size_t i = 1; i < t.size(); i += 2) dst.push_back((float)atof(t[i].c_str())); }
            else if (k == "rune_exp" && id.size() == 2) { int ti = id[1] - '1'; if (ti >= 0 && ti < 5) for (auto& x : t) runeExp[ti].push_back(atoll(x.c_str())); }
            else if (k == "rune_to_blackstone" && id.size() == 2) { int ti = id[1] - '1'; if (ti >= 0 && ti < 5) for (auto& x : t) runeToBlackstone[ti].push_back(atoi(x.c_str())); }
            else if (k == "rune_second_stat_drop_rate" && t.size() >= 2) runeSecondDrop.push_back({t[0], (float)atof(t[1].c_str())});
            else if (k == "rune_set_info") { RuneSetOpt o; o.type = ki(l, "RuneSetOptionType"); o.equipCount = ki(l, "EquipCount");
                for (auto& x : tokens(kv(l, "Conditions"))) o.cond.push_back((float)atof(x.c_str())); runeSets.push_back(o); }
            else if (k == "rune_shop") runeShop.push_back({ki(l, "RuneShopID"), ki(l, "ItemID"), ki(l, "ItemCount"), atoll(kv(l, "GP").c_str()), ki(l, "LimitedCount"), nameOf(l), atoll(kv(l, "VP").c_str())});
        }
    }
    bool loadForge(const std::string& p) {
        for (auto& l : lines(p)) {
            std::istringstream ss(l); std::string k; Recipe r; ss >> k >> r.idx; if (k != "recipe") continue;
            r.itemId = ki(l, "ItemID"); r.count = ki(l, "Count", -1); r.period = ki(l, "Period", -1); r.grade = ki(l, "Grade", -1);
            r.price = ki(l, "Price"); r.look = ki(l, "IsLook"); r.event = ki(l, "IsEvent"); r.name = nameOf(l);
            auto m = tokens(kv(l, "Material")); for (size_t i = 0; i + 1 < m.size(); i += 2) r.mats.push_back({atoi(m[i].c_str()), atoi(m[i+1].c_str())});
            recipesAll.push_back(r);
        }
        return !recipesAll.empty();
    }
    void loadChase(const std::string& p) {
        for (auto& l : lines(p)) {
            if (l.rfind("skill", 0) == 0) chaseSkills_.push_back({ki(l, "skillID"), ki(l, "skillNameID"), ki(l, "groupID"), ki(l, "statType"), ki(l, "maxLevel"), kf(l, "statValue")});
            else if (l.rfind("exp", 0) == 0) { auto t = tokens(brace(l)); if (t.size() >= 2) { int lv = atoi(t[0].c_str());
                if ((int)chaseExpTbl.size() <= lv) { chaseExpTbl.resize(lv + 1, 0); } chaseExpTbl[lv] = atoll(t[1].c_str()); } }
        }
    }
    void loadTitles(const std::string& p) {
        for (auto& l : lines(p)) {
            std::istringstream ss(l); std::string k; ss >> k;
            if (k == "title") { Title t; ss >> t.id; t.prev = ki(l, "prev", -1); t.mission = ki(l, "mission", -1); t.extra = ki(l, "extra", -1);
                t.hpRec = kf(l, "hp_recovery"); t.confuseDec = kf(l, "confuse_dec"); t.arenaTime = kf(l, "arena_time"); t.name = nameOf(l); titles[t.id] = t; }
            else if (k == "pet_group") { int i; ss >> i; std::vector<std::pair<int,int>> g; std::string x;
                while (ss >> x) { for (auto& e : split(x, ',')) g.push_back({atoi(e.c_str()), atoi(e.c_str() + e.find(':') + 1)}); } petGroups.push_back(g); }
        }
    }
    void loadProgress(const std::string& d) {
        for (auto& l : lines(d + "attendance.txt")) if (l.rfind("att ", 0) == 0 || l.rfind("att_growth ", 0) == 0)   // att_newyear = evento datado de 2022: ignorado
            (l[3] == ' ' ? attendance : attendanceGrowth).push_back({ki(l, "Day"), ki(l, "RewardItemID") * 10, ki(l, "RewardItemCount", 1), ki(l, "RewardItemPeriod", -1), nameOf(l)});
        for (auto& l : lines(d + "vip.txt")) if (l.rfind("vip", 0) == 0) { auto t = tokens(brace(l));
            if (t.size() >= 3) vip.push_back({atoi(t[0].c_str()), atoi(t[1].c_str()) * 10, atoi(t[2].c_str()), -1, ""}); }
        for (auto& l : lines(d + "daily_quest.txt")) if (l.rfind("quest", 0) == 0) {
            DailyQuest q{ki(l, "ID"), ki(l, "OwnerType"), ki(l, "StartLevel"), ki(l, "CycleMin", 1440), ki(l, "StringID"), {}};
            auto t = tokens(kv(l, "SubQuest")); for (size_t i = 0; i + 1 < t.size(); i += 2) q.sub.push_back({atoi(t[i].c_str()), atoi(t[i+1].c_str())});
            daily.push_back(q); }
        for (auto& l : lines(d + "daily_quest.txt")) if (l.rfind("sub", 0) == 0) {
            DailySub q; q.id = ki(l, "ID"); q.mode = kv(l, "GameMode"); if (q.mode == "-1") q.mode = kv(l, "GameModeCategory");
            q.need = ki(l, "ActionCount", 1); q.exp = ki(l, "EXP"); q.gp = ki(l, "GP");
            auto t = tokens(kv(l, "RewardItem")); for (size_t i = 0; i + 4 < t.size(); i += 5) q.items.push_back({atoi(t[i].c_str()), std::max(1, atoi(t[i+1].c_str()))});
            dailySubs[q.id] = q; }
        for (auto& l : lines(d + "growth_mission.txt")) if (l.rfind("growth", 0) == 0)
            growth.push_back({ki(l, "ID"), ki(l, "PrevID", -1), kv(l, "Type"), ki(l, "Param0"), ki(l, "RewardVP"), ki(l, "RewardItemID") * 10, ki(l, "RewardItemCount", 1), nameOf(l)});
        for (auto& l : lines(d + "gacha.txt")) {
            if (l.rfind("gacha_buy", 0) == 0) { std::vector<int> v; for (auto& x : tokens(kv(l, "ItemList"))) v.push_back(atoi(x.c_str())); gachaBuy[ki(l, "ID")] = v; }
            else if (l.rfind("gachalist", 0) == 0) { auto t = tokens(brace(l)); if (!t.empty()) gachaList.push_back(atoi(t[0].c_str())); }
        }
        for (auto& l : lines(d + "point_shop.txt")) if (l.rfind("point_item", 0) == 0) {
            std::istringstream ss(l); std::string k; int i; ss >> k >> i;
            pointShop.push_back({i, ki(l, "ITEM_GOODSID"), ki(l, "POINT_PRICE"), ki(l, "ITEM_TYPE_VALUE", -1), nameOf(l)}); }
    }
    void loadDungeon(const std::string& d) {
        for (auto& l : lines(d + "dungeon_info.txt")) if (l.rfind("DungeonInfo", 0) == 0) {
            Dungeon x; x.id = kv(l, "DUNGEON_ID"); x.loadingImg = kv(l, "LOADING_IMG"); x.limitLevel = ki(l, "LIMIT_LEVEL");
            x.hell = ki(l, "HELL_MODE"); x.type = ki(l, "DUNGEON_TYPE"); x.nameStr = ki(l, "DENGEON_NAME"); x.worldName = ki(l, "WORLDMAP_NAME"); dungeons_.push_back(x); }
        for (auto& l : lines(d + "exp_gp.txt")) if (l.rfind("expgp", 0) == 0) {
            int did = ki(l, "DungeonID"); size_t p = l.find("Difficult=");
            while ((p = l.find("{Difficult=", p)) != std::string::npos) { std::string s = l.substr(p, l.find('}', p) - p + 1);
                expgp.push_back({did, ki(s, "Difficult"), ki(s, "Level"), ki(s, "EXP"), ki(s, "SPX"), ki(s, "GP"), ki(s, "MinStage"), ki(s, "MaxStage")}); p++; } }
        for (auto& l : lines(d + "infinity.txt")) if (l.rfind("inf", 0) == 0) {
            Infinity x; x.id = kv(l, "DUNGEON_ID"); x.raw = l; x.stages = tokens(kv(l, "STAGE_INFO"));
            auto t = tokens(kv(l, "RANK_SCORE_INFO")); for (size_t i = 0; i + 1 < t.size(); i += 2) x.rankScore.push_back({atoi(t[i].c_str()), atoi(t[i+1].c_str())});
            infinity.push_back(x); }
    }
    void loadPet(const std::string& p) {
        for (auto& l : lines(p)) {
            if (l.rfind("hyper", 0) == 0) petHyper.push_back({ki(l, "HyperSkillID"), ki(l, "NormalSkillID")});
            else if (l.rfind("costume", 0) == 0) { auto t = tokens(brace(l)); if (t.size() >= 5) petCostumes.push_back({atoi(t[0].c_str()), t[1], t[2], t[3], t[4]}); }
        }
    }
};

} // namespace gcsys
