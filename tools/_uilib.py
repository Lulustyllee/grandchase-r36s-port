import os, struct, re
from PIL import Image
ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
TEXDIR = os.path.join(ROOT, 'extracted', 'ui_tex')
_files = {}
for f in os.listdir(TEXDIR):
    if f.lower().endswith('.dds'):
        base = f[:-4]
        loc = None
        if '@' in base:
            base, loc = base.split('@')
        _files.setdefault(base.lower(), {})[loc or ''] = f
ALIAS = {}
def resolve(key):
    k = ALIAS.get(key.lower(), key.lower())
    d = _files.get(k)
    if not d:
        return None
    for l in ('br', 'us', '', 'kr', 'cn'):
        if l in d:
            return d[l]
def load_dds(fn):
    b = open(os.path.join(TEXDIR, fn), 'rb').read()
    h, w = struct.unpack_from('<II', b, 12)
    pf = struct.unpack_from('<I', b, 80)[0]
    if pf & 4:  # fourcc -> Pillow
        return Image.open(os.path.join(TEXDIR, fn)).convert('RGBA')
    bpp = struct.unpack_from('<I', b, 88)[0]
    if bpp == 24:
        return Image.frombuffer('RGB', (w, h), b[128:128 + w * h * 3], 'raw', 'BGR').convert('RGBA')
    return Image.frombuffer('RGBA', (w, h), b[128:128 + w * h * 4], 'raw', 'BGRA')

ALIAS.update({
    'control_key': 'controlkey',
    'account_passive_1': 'ui_account_passive_1', 'account_passive_2': 'ui_account_passive_2',
    'account_passive_3': 'ui_account_passive_3', 'account_passive_4': 'ui_account_passive_4',
    'newinventory_bg': 'ninventory_item_background', 'newinventory_slot': 'ninventory_slot',
})
