#!/usr/bin/env python3
"""Precos em VP dos acessorios lidos no video do usuario (Loja VP > Acessorios) e lugar certo (todos sao acessorios) -> coordi/cash_items.txt."""
import re, sys
P={'Pirulito':400,'Cata-vento de Brinquedo':400,'Bico Falcoeiro':600,'Presas de Escorpião':700,'Máscara do Bufão':1200,'Venda da Visão Interior':2300,'Máscara do Caos':2900,'Colar das Sombras':3500,'Colar do Fogo':3500,'Colar do Gelo':3500,'Colar do Trovão':2200,'Colar do Amor':3500,'Colar das Rosas':3500,'Colar da Morte':3500,'Cauda da Visão Interior':2300,'Facas do Caos':2900,'Escudo do Trovão':400,'Escudos dos Doces':400,'Chifres Reais':900,'Escudos do Bufão':1200,'Escudos da Visão Interior':2300,'Escudos do Caos':2900,'Flocos de Neve':800,'Folha de Fada':800,'Chifre de Unicórnio':400,'Proteção Real':900,'Diadema do Bufão':1200,'Óculos':400,'Chupeta':400,'Óculos de Gatinho':400,'Tapa-Olho':400,'Óculos para natação':400,'Máscara de Careta':400,'Máscara Assustadora':400,'Máscara Negra':400,'Óculos Matrix':400,'Máscara Alada':400,'Máscara de Xamã':400,'Máscara de Chifre de Bode':400,'Asas Reais':900}
for d in ('converted','build/game'):
    fn=d+'/coordi/cash_items.txt'; L=open(fn,encoding='utf-8').read().split('\n'); n=0
    for i,l in enumerate(L):
        w=l.split(' ')
        if len(w)<3 or w[0]!='cash': continue
        v=P.get(w[2].replace('_',' '))
        if v: l=re.sub(r' vp=\d+','',l); L[i]=re.sub(r' slot=\w+',' slot=acessorio vp=%d'%v,l); n+=1
    open(fn,'w',encoding='utf-8',newline='\n').write('\n'.join(L)); print(fn,n)
