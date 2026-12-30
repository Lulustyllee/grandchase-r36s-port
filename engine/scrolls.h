// scrolls.h - pergaminhos de classe, 4a barra de MP e skill de 4 barras (dados: tools/scrolls_export.py -> scrolls/scrolls.txt)
#pragma once
static void acceptMission(int id); static void unlockJob(int c, int job); static int skillState(const SkillDef& d);
namespace scr {
struct Scroll { std::string kind, name; bool vp = false, sell = true; int ch = 0, job = 0, lv = 1, mis = 0; float price = 0, u = 0, v = 0; std::vector<int> learn; };
static std::map<int, Scroll> all; static std::set<int> gate, misGate;   // skills e missoes que dependem de pergaminho
static void load(const std::string& f) {
    std::ifstream in(f); std::string l; while (std::getline(in, l)) {
        if (l.rfind("mission ", 0) == 0) { if (!misIdx.count(atoi(l.c_str() + 8))) missionLine(l.c_str()); continue; } if (l.rfind("scroll ", 0)) continue;
        std::istringstream is(l); std::string k; int id; Scroll s; is >> k >> id >> s.name;
        while (is >> k) { size_t e = k.find('='); if (e == std::string::npos) continue; std::string q = k.substr(0, e), v = k.substr(e + 1); int n = atoi(v.c_str());
            if (q == "kind") s.kind = v; else if (q == "cur") s.vp = v == "vp"; else if (q == "char") s.ch = n; else if (q == "job") s.job = n; else if (q == "lv") s.lv = n; else if (q == "price") s.price = (float)n; else if (q == "sell") s.sell = n; else if (q == "u") s.u = (float)n; else if (q == "v") s.v = (float)n; else if (q == "mis") s.mis = n;
            else if (q == "learn") { std::istringstream c(v); while (std::getline(c, q, ',')) { s.learn.push_back(atoi(q.c_str())); gate.insert(s.learn.back()); } } }
        if (s.mis) misGate.insert(s.mis); all[id] = s; }
    // variantes soltas das mesmas missoes (sem personagem certo ou repetidas): so valem se ja aceitas
    for (auto& m : missionDb) { bool h = false; for (auto& i : m.items) h |= all.count(i.first) > 0; for (const char* t : {"O Último Poder", "Abrir Habilidade Oculta", "Anseio por Poder"}) h |= m.name.rfind(t, 0) == 0; if (h) misGate.insert(m.id); } }
static bool knows(const Scroll& s) { for (int k : s.learn) if (learned.count(k)) return true; return false; }
static bool useless(const Scroll& s) {   // ja usado: classe liberada, skill aprendida ou missao em andamento
    if (!s.learn.empty() ? knows(s) : jobsOf(s.ch) >= s.job) return true; auto m = misState.find(s.mis); return s.mis && m != misState.end() && (m->second == 1 || m->second == 3); }
static std::string why(const Scroll& s) {   // motivo de ainda nao poder usar
    const int c = uiVar["char"]; if (s.ch != c) return std::string("Item exclusivo: ") + CHAR_NAME[s.ch]; if (useless(s)) return !s.learn.empty() && knows(s) ? "Você já aprendeu esta habilidade" : s.learn.empty() && jobsOf(c) >= s.job ? "Você já tem esta classe" : "Esta missão já foi iniciada";
    if (plLevel < s.lv) return "Precisa do nível " + std::to_string(s.lv); const int need = s.learn.empty() ? s.job - 1 : s.job; if (jobsOf(c) < need) return std::string("Libere antes a classe ") + jobName(c, need); return ""; }
static std::string use(int id) {   // "" = usou; senao o motivo
    const Scroll s = all[id]; std::string w = why(s); if (!w.empty()) return w;
    if (s.kind == "mission") { acceptMission(s.mis); const MissionDef* m = misById(s.mis); toast("Missão aceita: " + (m ? misGoal(*m) : pretty(s.name))); }
    else if (s.kind == "class") { for (auto& a : all) if (a.second.mis && a.second.learn.empty() && a.second.ch == s.ch && a.second.job == s.job) for (const MissionDef* m = misById(a.second.mis); m; m = m->next ? misById(m->next) : nullptr) if (misState.count(m->id)) misState[m->id] = 3; misVer++; unlockJob(s.ch, s.job); }
    else { for (int k : s.learn) learned.insert(k); gReloadChar = true; toast("Aprendida: " + pretty(s.name)); for (auto& a : all) if (a.second.mis && a.second.learn == s.learn && misState.count(a.second.mis)) misState[a.second.mis] = 3; misVer++; }
    return ""; }
static std::string note(const Scroll& s) { bool mp = s.learn.size() && s.job == 0 && s.lv == 10; return std::string(s.kind == "mission" ? "Use para iniciar a missão: " : "Use para liberar na hora: ") + (s.learn.empty() ? std::string("classe ") + jobName(s.ch, s.job) : mp ? "4ª barra de MP" : "especial de 4 barras"); }
static void hint(int from, int to) {   // ao subir de nivel: avisa que ha pergaminho novo na loja
    const int c = uiVar["char"]; for (auto& a : all) { const Scroll& s = a.second; if (s.ch == c && s.kind == "mission" && s.lv > from && s.lv <= to && !useless(s) && jobsOf(c) >= (s.learn.empty() ? s.job - 1 : s.job)) { toast("Novo pergaminho na Loja GP: " + pretty(s.name)); return; } } }
}
