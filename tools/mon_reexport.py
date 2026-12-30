#!/usr/bin/env python3
"""Reexporta monstros especificos de converted/stages/_mon (mesma logica de stages_export.convert_monster).
Uso: python tools/mon_reexport.py slug1 slug2 ...   |   --changed-skel  (so os que mudam de hierarquia)"""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import stages_export as SE, convert as C, depot
def main():
    args = sys.argv[1:]; t = SE.templates(); by = {}
    for mid, tp in t.items():
        if tp["meshes"] and not tp["npc"]: by[SE.mon_slug(mid)] = mid
    if args == ["--changed-skel"]:
        args = []
        for slug, mid in by.items():
            if not os.path.exists(os.path.join(SE.MONDIR, slug + ".json")): continue
            tp = t[mid]; a = depot.path(tp["meshes"][0][0])
            try: m = C.parse_p3m(a)
            except Exception: continue
            old = SE._skel_orig(m)[0]; ai = SE.ai_info(tp["ai"], tp["init"])
            SE._CTX["frm"] = SE.pick_motion(ai["actions"], ["WAIT", "IDLE", "STAND"], m["nn"], [])
            if SE._skeleton_mon(m)[0] != old: args.append(slug)
        print(len(args), "mudam de hierarquia")
    if args == ["--affected"]:      # hierarquia mudou OU malhas de esqueletos diferentes OU pecas presas
        args = []
        for slug, mid in by.items():
            if not os.path.exists(os.path.join(SE.MONDIR, slug + ".json")): continue
            tp = t[mid]
            try: mdl = SE.mon_model(tp, {}, [], slug)
            except Exception: continue
            infos = []
            for a, b in tp["meshes"]:
                pa = depot.path(a)
                if pa: infos.append(C.parse_p3m(pa)["nn"])
            old = SE._skel_orig(C.parse_p3m(mdl["good"][0][0]))[0]
            ai = SE.ai_info(tp["ai"], tp["init"])
            SE._CTX["frm"] = SE.pick_motion(ai["actions"], ["WAIT", "IDLE", "STAND"], mdl["nn"], [], tol=10)
            if mdl["att"] or len(set(infos)) > 1 or SE._skeleton_mon(C.parse_p3m(mdl["good"][0][0]))[0] != old: args.append(slug)
        print(len(args), "afetados")
    SE.FORCE = True
    # bosses: mantem exportacao de ataques como no export original (ids de chefe vem do plano de dungeons)
    log = []; plan = SE.build_plan(SE.dungeon_list(), set(), log)
    SE.BOSS_IDS.update(b for d in plan for st in d["stages"] for b in st["boss"])
    for s in args:
        mid, r, lg = SE.convert_monster(by[s]); print(s, "ok" if r.get("ok") else r.get("why"), *lg)
if __name__ == "__main__": main()
