#!/usr/bin/env python3
"""Nomes/sombra dos monstros: MonsterTemplate.stg (ID, iNameID, fShadowRatio) + .str@br.json -> converted/stages/_mon/names.txt
Linha: <ID> <fShadowRatio> <nome>   (chave = slug, que termina no ID)"""
import re, json, os, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
raw = open(R + '/extracted/script/MonsterTemplate.stg', 'rb').read().decode('cp949', 'replace')
sys.path.insert(0, R + '/tools'); import _br; S = _br.br('.str')
def tx(k):
    v = S.get(str(k)); return (v['transResult'] if isinstance(v, dict) else v) if v else ''
ids = {int(re.match(r'\d+', b)[0]): 1 for b in re.split(r'\n\s*ID\s*=\s*', raw)[1:] if re.match(r'\d+', b)}
SL = {}
for f in os.listdir(R + '/converted/stages/_mon'):
    if not f.endswith('_ai.txt'): continue
    sl = f[:-7]; ini = re.search(r'init=Init(\w+)', open(R + '/converted/stages/_mon/' + f, encoding='utf-8', errors='replace').readline())
    cand = [int(sl[-k:]) for k in range(1, 5) if sl[-k:].isdigit() and int(sl[-k:]) in ids and not (k > 1 and sl[-k] == '0')]
    if ini:   # desempate: o que sobra do slug termina igual ao nome da funcao Init
        good = [c for c in cand if ini[1].lower().endswith(sl[:-len(str(c))]) or sl[:-len(str(c))].endswith(ini[1].lower())]; cand = good or cand
    if cand: SL[max(cand)] = sl
out = []
for b in re.split(r'\n\s*ID\s*=\s*', raw)[1:]:
    m = re.match(r'(\d+)', b)
    if not m: continue
    n = re.search(r'iNameID\s*=\s*(\d+)', b); s = re.search(r'fShadowRatio\s*=\s*([\d.]+)', b)
    nm = re.sub(r'#c[0-9A-Fa-f]{6}|#cX', '', tx(n[1]) if n else '').replace('\n', ' ').strip()
    if nm.startswith('Dica'): nm = ''   # iNameID de objeto invisivel cai num texto de dica
    sl = SL.get(int(m[1]))
    if not sl: continue
    out.append('%s %s %s' % (sl, s[1] if s else '1', nm))
open(R + '/converted/stages/_mon/names.txt', 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print(len(out), 'sem nome:', sum(1 for o in out if len(o.split(' ', 2)[2]) == 0)); print([o for o in out if re.search('orc|goblinsap2|sentry', o)][:12])
