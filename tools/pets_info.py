"""Gera converted/pets/<id>/pet.txt (evolucao + skill por nivel) a partir de extracted/pets/pettemplate/PET_*.stg e script/PetSkill.lua.
Linhas: `evolve max=<iMaxEvolutionLevel> promo=<iPromotion> const=<fEvolutionConst|-> to=<dir da forma evoluida|->`
        `skill_lv promo=<n> gp=<SkillGP> cash=<SkillCash> awaken_gp= awaken_cash= regen=<PetSkill[gp]>`
Nivel de exp/skill-level do pet NAO existe no cliente (servidor). Uso: python tools/pets_info.py"""
import os, re, glob
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
rd = lambda p: open(p, 'rb').read().decode('cp949', 'replace')
regen = {int(a): b for a, b in re.findall(r'^PetSkill\[(\d+)\]\s*=\s*([\d.]+)', rd(os.path.join(R, 'extracted/script/PetSkill.lua')), re.M)}
enum = {m[0]: int(m[1]) for m in re.findall(r'^(PET_\w+)\s*=\s*(\d+)', rd(os.path.join(R, 'extracted/pets/pettemplate/PetTemplate.stg')), re.M)}
blocks = {}
for f in sorted(glob.glob(os.path.join(R, 'extracted/pets/pettemplate/PET_*.stg'))):
    for b in rd(f).split('template = SPetTemplate();')[1:]:
        g = lambda k, d=None: (re.search(r'^template\.%s\s*=\s*([-\w.]+)\s*;' % k, b, re.M) or [None, d])[1]
        pid = g('iPetID')
        if pid is None: continue
        pid = int(pid) if pid.isdigit() else enum[pid]
        pr = int(g('iPromotion', 0))
        blocks[(pid, pr)] = dict(max=g('iMaxEvolutionLevel', 0), const=g('fEvolutionConst', '-'), gp=g('SkillGP', '-'), cash=g('SkillCash', '-'),
                                 agp=g('SkillAwakeningGP', '-'), acash=g('SkillAwakeningCash', '-'))
n = 0
for (pid, pr), v in sorted(blocks.items()):
    d = os.path.join(R, 'converted/pets', str(pid) if pr == 0 else '%d_%d' % (pid, pr))
    if not os.path.isdir(d): continue
    nxt = '%d_%d' % (pid, pr + 1) if (pid, pr + 1) in blocks else '-'
    rg = regen.get(int(v['gp']), '-') if v['gp'] != '-' else '-'
    with open(os.path.join(d, 'pet.txt'), 'w', encoding='utf-8') as f:
        f.write('evolve max=%s promo=%d const=%s to=%s\n' % (v['max'], pr, v['const'], nxt))
        f.write('skill_lv promo=%d gp=%s cash=%s awaken_gp=%s awaken_cash=%s regen=%s\n' % (pr, v['gp'], v['cash'], v['agp'], v['acash'], rg))
    n += 1
print(n, 'pet.txt de', len(blocks), 'formas')
