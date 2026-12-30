#!/usr/bin/env python3
"""Pose de entrar no portal (MID_COMMON_INTO_THE_TELEPORT) -> converted/moves/<tag>_portal.txt ("anim <arquivo>" / "len <frames>") + moves/<tag>/<motion>.bin
Usa o proprio moves_export (mesmo avatar e esqueleto) numa pasta temporaria, so com o motion WIN; nada do que ja existe e regravado."""
import os, re, shutil, sys, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import moves_export as M
REAL = M.OUT; TMPO = os.path.join(M.ROOT, "build", "tmp_portal")

def only_win(c, j, T, n2i):
    v = "MID_COMMON_INTO_THE_TELEPORT"; return {v: dict(cat="other", roles=["WIN"])} if v in n2i else {}

def main():
    if os.path.exists(TMPO): shutil.rmtree(TMPO)
    os.makedirs(TMPO); M.OUT = TMPO; M.sel_motions = only_win; ok = 0; bad = []
    tags = sys.argv[1:] or [os.path.basename(f)[:-4] for f in glob.glob(os.path.join(REAL, "*.txt")) if re.match(r"\d+(_\d+)?\.txt$", os.path.basename(f))]
    for tag in sorted(tags, key=lambda t: [int(x) for x in t.split("_")]):
        c, _, j = tag.partition("_"); M._POOL = {}
        try: M.export_one(int(c), int(j or 0))
        except Exception as e: bad.append("%s: %r" % (tag, e)); continue
        t = open(os.path.join(TMPO, tag + ".txt"), encoding="utf-8").read(); m = re.search(r"^motion (MID_\w+) cat=other id=\d+ frames=(\S+) anim=(\S+)(.*)", t, re.M)
        if not m or m[3] == "-": bad.append("%s: %s" % (tag, (m[1] + m[4]) if m else "classe sem WIN")); continue
        n = os.path.basename(m[3]); os.makedirs(os.path.join(REAL, tag), exist_ok=True); shutil.copy2(os.path.join(TMPO, tag, n), os.path.join(REAL, tag, n))
        open(os.path.join(REAL, tag + "_portal.txt"), "w", encoding="utf-8", newline="\n").write("# gerado por tools/portal_export.py %s\nanim moves/%s/%s\nlen %s\n" % (m[1], tag, n, m[2])); ok += 1
    shutil.rmtree(TMPO); print("portais:", ok, "| sem pose:", len(bad)); print("\n".join(bad))

if __name__ == "__main__": main()
