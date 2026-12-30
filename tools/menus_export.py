#!/usr/bin/env python3
"""Menus: sons de foco/erro/compra, balao dos emotes e tabela completa dos emotes -> converted/uimenu e build/game/uimenu. So arquivos do usuario."""
import io, os, re, shutil, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import depot
from PIL import Image
OUT = 'converted/uimenu'; DST = 'build/game/uimenu'; os.makedirs(OUT, exist_ok=True); os.makedirs(DST, exist_ok=True)
for ev, f in (('focus', 'near.wav'), ('err', 'ship.wav'), ('buy', 'mvp.wav')):
    src = 'extracted/sound/sound/' + f; print(ev, os.path.exists(src)); shutil.copyfile(src, f'{OUT}/{ev}.wav')
im = Image.open(io.BytesIO(depot.get('EmoticonBase.dds'))).convert('RGBA')
open(OUT + '/balao.tex', 'wb').write(b'GCT1' + struct.pack('<HHI', im.width, im.height, 0) + im.tobytes())
s = open('extracted/script/EmoticonList.stg', 'rb').read().decode('cp949', 'replace').replace('\r', ''); L = []
for b in re.split(r'(?=\bName\s*=\s*")', s)[1:]:
    g = lambda k, d: (re.search(k + r'\s*=\s*"?([^",\n]+)', b) or [0, d])[1].strip()
    fr = re.findall(r'\{\s*(\d+)\s*,\s*(\d+)', b.split('FrameSequence', 1)[1]) if 'FrameSequence' in b else []
    k = os.path.splitext(g('Texture', ''))[0]
    if g('VisibleList', 'TRUE') == 'FALSE' or not k.isdigit() or not fr or not os.path.exists(f'converted/ui2/emo{k}.tex'): continue
    L.append('emote %s %s %d %d %s' % (k, g('X_Size', '0.0017'), g('Directional', 'FALSE') == 'TRUE', len(fr), ' '.join(a + ' ' + c for a, c in fr)))
open(OUT + '/emotes.txt', 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n'); print('balao', im.size, 'emotes', len(L))
for f in os.listdir(OUT): shutil.copyfile(f'{OUT}/{f}', f'{DST}/{f}')
