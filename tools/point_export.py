"""Loja de Pontos do video -> linhas no INICIO de game/progress/point_shop.txt (as do cliente ficam depois). So ids que existem no jogo."""
import os,re,sys
H=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,os.path.join(H,'../../tools')); sys.stdout.reconfigure(encoding='utf-8')
import _br
V='''Chifre de Unicórnio 4000|Proteção Real 9000|Diadema do Bufão 12000|Óculos 4000|Chupeta 4000|Óculos de Gatinho 4000|Tapa-Olho 4000|Óculos para natação 4000|Máscara de Careta 4000|Máscara Assustadora 4000|Máscara Negra 4000|Óculos Matrix 4000|Máscara Alada 4000|Máscara de Xamã 4000|Máscara de Chifre de Bode 4000|Pirulito 4000|Cata-vento de Brinquedo 4000|Bico Falcoeiro 6000|Presas de Escorpião 7000|Máscara do Bufão 12000|Venda da Visão Interior 23000|Máscara do Caos 29000|Asas de borboleta 4000|Asas ferozes 4000|Mochila dos Doces 4000|Escudo Real 9000|Protetor do Bufão 12000|Asas da Visão Interior 23000|Asas do Caos 29000|Laço dos Doces 4000|Asas Reais 9000|Cauda da Visão Interior 23000|Facas do Caos 29000|Escudo do Trovão 4000|Escudos dos Doces 4000|Chifres Reais 9000|Escudos do Bufão 12000|Escudos da Visão Interior 23000|Escudos do Caos 29000|Flocos de Neve 8000|Folha de Fada 8000|Anel Angelical(1 Dia) 8000|Anel Angelical(7 Dias) 44000|Anel da Segunda Marcha (20 Cargas) 8000|Anel da Segunda Marcha (50 Cargas) 16000|Anel de Proteção#60 27000|Anel de Proteção#10 5000|Recarga de Vida 300|Ticket Heróico 1000|Joia de Carta 1000|Ticket do Festival de Missões Evento 1000'''
N=lambda s: re.sub(r'\s+',' ',s.replace('_',' ')).strip().lower()
db={}; G=os.path.join(H,'game/')
for f in ('items/items.txt','sysitems/items.txt','setitems/items.txt','craft/items.txt','coordi/cash_items.txt','coordi/cash_extra.txt'):
    for l in open(G+f,encoding='utf-8'):
        m=re.match(r'(?:item|cash) (\d+) (\S+)',l)
        if m: db.setdefault(int(m[1]),((re.search(r'char=(\S+)',l) or [0,'-'])[1],f,(re.search(r'slot=(\S+)',l) or [0,'?'])[1]))
B=_br.items(); by={}
for i,n in B.items(): by.setdefault(N(n),[]).append(i)
P=G+'progress/point_shop.txt'; old=[l for l in open(P,encoding='utf-8') if not re.match(r'point_item 9\d\d |point_item 1[0-9]{3} ',l)]; have={int(x) for x in re.findall(r'GOODSID=(\d+)',''.join(old))}
EN={'Anel de Proteção#60':12710,'Anel de Proteção#10':19360,'Pirulito':501410,'Cata-vento de Brinquedo':501440,'Óculos Matrix':501490,'Máscara Negra':501500,'Máscara Alada':501520,'Máscara de Xamã':501770,'Máscara de Chifre de Bode':501720}   # mesmo item, nome br mudou depois de 2022 (casado pelo nome em ingles)
out=[]; miss=[]; k=900
for e in V.split('|'):
    n,p=e.rsplit(' ',1); al=[EN[n]] if n in EN else by.get(N(n),[]); ids=[i for i in al if i in db and i//10 not in have]
    if not ids: miss.append((n,al[:4],[i for i in al if i//10 in have])); continue
    seen=set()
    for i in sorted(ids):
        if db[i][0] in seen: continue
        seen.add(db[i][0]); out.append('point_item %d {ITEM_GOODSID=%d,POINT_PRICE=%s,ITEM_TYPE_VALUE=-1} name=%s\n'%(k,i//10,p,_br.token(B[i]))); k+=1
    print(n,p,[(i,)+db[i] for i in ids][:3],len(ids))
print('FALTAM',miss)
if '--go' in sys.argv: open(P,'w',encoding='utf-8',newline='\n').write(''.join([l for l in old if l[0]=='#']+out+[l for l in old if l[0]!='#'])); print(len(out))
