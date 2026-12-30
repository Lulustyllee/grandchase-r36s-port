#!/usr/bin/env python3
"""Arte recortada do video do usuario para runas, mascote e botao Missao de Evento -> ui2/*.tex. Quadros em build/ref/m3 (ffmpeg)."""
import os, sys, struct, subprocess, numpy as np
from PIL import Image, ImageDraw
V='Gravando 2026-12-22 084051.mp4'
def fr(t):
    r=subprocess.run(['ffmpeg','-v','error','-ss',str(t),'-i',V,'-frames:v','1','-f','rawvideo','-pix_fmt','rgb24','-'],capture_output=True).stdout
    return np.frombuffer(r,np.uint8).reshape(898,1602,3)
def tex(n,im):
    im=im.convert('RGBA')
    for d in('converted','build/game'):
        with open(f'{d}/ui2/{n}.tex','wb') as f: f.write(b'GCT1'+struct.pack('<HHI',im.width,im.height,0)+im.tobytes())
# fundo da mascote: losangos lilas
w,h=283,190; y,x=np.mgrid[0:h,0:w]; q=((np.floor((x+y)/28)+np.floor((x-y)/28))%2)[...,None]; g=(1-y/h*0.18)[...,None]
tex('pet_fundo',Image.fromarray((np.where(q>0,np.array([176,140,222]),np.array([160,122,210]))*g).astype(np.uint8)))
if not os.path.exists(V): print('sem o video do autor: runas e botao de evento ficam de fora'); sys.exit()
# mediana de varios quadros: some com os flocos de neve
A=Image.fromarray(np.median(np.stack([fr(t) for t in (523.8,524.0,524.2,524.4,524.6,524.8,525.0)]),0).astype(np.uint8))
G=Image.fromarray(fr(525)); HEX=[(-57,0),(-29,-51),(29,-51),(57,0),(29,51),(-29,51)]; DIA=[(-63,0),(0,-63),(63,0),(0,63)]
SH=[(-54,-33),(-27,-47),(0,-52),(27,-47),(54,-33),(52,5),(38,32),(18,47),(0,53),(-18,47),(-38,32),(-52,5)]; PEN=[(0,-56),(55,-16),(36,44),(-36,44),(-55,-16)]
import math
CIR=[(52*math.cos(k*math.pi/24),52*math.sin(k*math.pi/24)) for k in range(48)]
C=[[(98,470),(284,470),(660,470),(660,659)],[(844,284),(1034,284),(1410,284),(846,472)],[(284,94),(846,94),(1034,94),(1222,468)],[(1222,282),(472,470)],[(98,94),(472,94),(660,94),(284,282)]]
for s,(L,P) in enumerate(zip(C,(CIR,SH,DIA,PEN,HEX))):
    for k,(cx,cy) in enumerate(L):
        x,y=780+cx/2,320+cy/2; r=34; im=G.crop((int(x)-r,int(y)-r,int(x)+r,int(y)+r)).convert('RGBA'); m=Image.new('L',(r*16,r*16),0)
        fx,fy=x-int(x),y-int(y); ImageDraw.Draw(m).polygon([((px/2+r+fx)*8,(py/2+r+fy)*8) for px,py in P],fill=255); im.putalpha(m.resize(im.size,Image.LANCZOS)); tex(f'runa{s}_{k}',im)
tex('runa_painel',A.crop((44,172,764,494)))
# espaco vazio da runa de habilidade
E=Image.fromarray(np.median(np.stack([fr(t) for t in (262,262.5,263,263.5,264,264.5)]),0).astype(np.uint8)); cx,cy,r=1366,125,33
im=E.crop((cx-r,cy-r,cx+r,cy+r)).convert('RGBA'); a=Image.new('L',(r*16,r*16),0); ImageDraw.Draw(a).ellipse((4,4,r*16-4,r*16-4),fill=255); im.putalpha(a.resize(im.size,Image.LANCZOS)); tex('bt_evento',im)
s=Image.new('RGB',(68*5,68*4),(90,90,140))
for a in range(5):
    for b in range(4):
        try: d=open(f'converted/ui2/runa{a}_{b}.tex','rb').read()[12:]; i=Image.frombytes('RGBA',(68,68),d); s.paste(i,(68*a,68*b),i)
        except FileNotFoundError: pass
c=Image.new('RGB',(760,620)); c.paste(s,(0,0)); c.paste(im,(400,20),im); c.paste(A.crop((44,172,764,494)),(0,290)); c.save('build/ref/m3/rn4.png')
