import re,os,collections,json
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))).replace('\\','/')+'/'; G=R+'build/game/'
def strs(tab,k='transResult',lang='br'):
    d=json.load(open(R+'extracted/strjson/.%s@%s.json'%(tab,lang),encoding='utf-8-sig')); return {int(i):(v.get(k) or '').strip() for i,v in d.items() if i.isdigit()}
T={}
for m in re.finditer(r'\{\s*(\d+),\s*(-?\d+),\s*(-?\d+),([^}\n]*)\},?\s*--([^\n]*)',open(R+'extracted/script/ItemTable.lua','rb').read().decode('cp949','replace')):
    T[int(m[1])]=(int(m[2]),int(m[3]),m[5].strip())
def kv(l): return dict(x.split('=',1) for x in l.split() if '=' in x)
def load(raw=False):
    D={}; src={}
    def items(d):
        for l in open(G+d+'/items.txt',encoding='utf-8'):
            t=l.split()
            if t and t[0]=='item':
                k=kv(l); i=int(t[1]); D[i]=dict(id=i,name=t[2],slot=k['slot'],ch=-1 if k['char']=='-' else int(k['char']),lv=float(k.get('lv',1)),atk=float(k.get('atk',0)),df=float(k.get('def',0)),hp=float(k.get('hp',0)),crit=float(k.get('crit',0)),price=float(k.get('price',0)),icon=(d+'/'+k['icon'],k['u'],k['v']) if k['icon']!='-' else None,tag=k.get('tag'),attr=0,nsel=0); src[i]=d
    items('items'); S0=set(D)
    items('sysitems')
    items('craft')
    if not raw:
      for l in open(G+'equip/fixes.txt',encoding='utf-8'):
        m=re.match(r'fix (\d+) (\w+)=(\S+)',l)
        if m and int(m[1]) in D: D[int(m[1])]['slot' if m[2]=='slot' else 'ch']=m[3] if m[2]=='slot' else int(m[3])
    for cf in ('cash_items','cash_extra','necklace'):
        for l in open(G+'coordi/%s.txt'%cf,encoding='utf-8'):
            t=l.split()
            if t and t[0]=='cash':
                k=kv(l); i=int(t[1]); D[i]=dict(id=i,name=t[2]+('+'+k['plus'] if k.get('plus','0')!='0' else ''),slot=k['slot'],ch=-1 if k['char']=='-' else int(k['char']),lv=1,atk=float(k.get('atk',0)),df=float(k.get('def',0)),hp=float(k.get('hp',0)),crit=float(k.get('crit',0)),price=float(k.get('vp',0) or 0),icon=(cf,k.get('u'),k.get('v')),tag=None,attr=int(k.get('attr',0)),nsel=int(k.get('nsel',0)),neck=k.get('neck'),part=k.get('part')); src[i]=cf
    items('setitems')
    B={}
    for l in open(G+'setitems/boxes.txt'):
        t=l.split()
        if t[0] in('box','pick') and int(t[1]) in D: D[int(t[1])]['slot']='caixa'; B[int(t[1])]=[int(x) for x in t[2].split(',')]
    return D,src,B,S0
