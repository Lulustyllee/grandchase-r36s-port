// scrolltest.h - GCTEST_SCROLL=1: usa cada pergaminho num personagem limpo e confere o resultado (so teste; nao grava save)
static int scrollTest() {
    int bad = 0, n = 0; auto fail = [&](int id, const std::string& w) { bad++; printf("FALHA %d %s: %s\n", id, itemDb[id].name.c_str(), w.c_str()); };
    for (auto& q : scr::all) { const int id = q.first; const scr::Scroll s = q.second; n++; charProg.clear(); misState.clear(); misProg.clear(); learned.clear(); inventory.clear(); int need = s.learn.empty() ? s.job - 1 : s.job;
        charProg[s.ch].jobs = need; uiVar["char"] = s.ch; uiVar["job"] = need; plLevel = s.lv - 1; if (!itemDb.count(id) || !itemDb[id].icon.id) fail(id, "sem item ou icone"); if (scr::use(id).empty()) fail(id, "usou abaixo do nivel"); plLevel = s.lv; learned.clear(); misState.clear();
        charProg[s.ch].jobs = need; std::string w = scr::use(id); if (!w.empty()) { fail(id, w); continue; }
        if (s.kind == "mission") { for (int k = 0; k < 12; k++) { const MissionDef* m = nullptr; for (auto& st : misState) if (st.second == 1) m = misById(st.first); if (!m) break; if (m->mode >= 0 && !dungName.count(m->mode)) fail(id, "fase inexistente " + std::to_string(m->mode)); if (!misAvail(*m)) fail(id, "missao some da lista"); misProg[m->id] = m->need; const MissionDef d = *m; completeMission(d); plLevel = std::max(plLevel, s.lv); }
            if (s.learn.size()) { int rw = 0; for (int i : inventory) if (scr::all.count(i)) rw = i; if (!rw) { fail(id, "sem recompensa"); continue; } w = scr::use(rw); if (!w.empty()) fail(id, "recompensa: " + w); } }
        if (s.learn.empty() ? jobsOf(s.ch) != s.job : !scr::knows(s)) fail(id, "nao liberou"); if (s.learn.size() && s.lv == 10) { skillfx::recompute(learned, s.ch, 0); if (skillfx::mpMax() < 4) fail(id, "sem 4a barra"); } if (scr::use(id).empty()) fail(id, "usou duas vezes"); }
    printf("SCROLLTEST %d pergaminhos, %d falhas\n", n, bad); return bad; }
