"""Compara preview x print real: python tools/ui_cmp.py ref.png prev.png out.png [modo: blend|side]  (ref reescalado p/ 1024x768)"""
import sys
from PIL import Image
a = Image.open(sys.argv[1]).convert('RGB').resize((1024, 768), Image.LANCZOS); b = Image.open(sys.argv[2]).convert('RGB')
m = sys.argv[4] if len(sys.argv) > 4 else 'blend'
if m == 'side':
    o = Image.new('RGB', (2048, 768)); o.paste(a, (0, 0)); o.paste(b, (1024, 0)); o = o.resize((1600, 600), Image.LANCZOS)
else: o = Image.blend(a, b, 0.5)
o.save(sys.argv[3])
