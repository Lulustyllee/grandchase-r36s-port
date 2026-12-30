# uso: python tools/stage_reach.py [fix]  -- confere se portao/monstros sao alcancaveis; fix acrescenta trampolim ESTIMADO onde nao sao
import glob,os,math,sys
G=1452
def tm(v,dy,ex):   # tempo no ar ate cruzar dy descendo (ex=ganho discreto)
    h=v*v/2/G+ex
    if dy>h-0.5: return None
    return v/G+math.sqrt(2*(h-dy)/G)
bad=0;n=0
def check(f):
    global n,bad
    Z=[];WP=[];P=[];gate=None;sp=None;mob=[];W=H=0
    for l in open(f,encoding='utf-8',errors='replace'):
        t=l.split()
        if not t: continue
        if t[0]=='platform': P.append((*map(float,t[1:5]),t[5]))
        elif t[0]=='jumpzone': Z.append(tuple(map(float,t[1:4])))
        elif t[0]=='warp': WP.append(tuple(map(float,t[1:5])))
        elif t[0]=='gate': gate=(float(t[1]),float(t[2]))
        elif t[0]=='player_start': sp=(float(t[1]),float(t[2]))
        elif t[0]=='spawn': mob.append((t[1],float(t[2]),float(t[3]),l))
        elif t[0]=='size': W,H=float(t[1]),float(t[2])
    if not P or not sp: print('sem dados',f); return
    n+=1
    def y(p,x): return p[1]+(p[3]-p[1])*(x-p[0])/max(1,p[2]-p[0])
    def under(x,yy,tol=30):
        c=[(y(p,x),i) for i,p in enumerate(P) if p[0]-2<=x<=p[2]+2 and y(p,x)<=yy+tol]
        return max(c)[1] if c else None
    s=under(*sp)
    if s is None: s=min(range(len(P)),key=lambda i:abs(P[i][1]-sp[1])+max(0,P[i][0]-sp[0],sp[0]-P[i][2]))
    def go(a,b):
        A,B=P[a],P[b]
        xs=[A[0]+(A[2]-A[0])*k/8 for k in range(9)]; ys=[B[0]+(B[2]-B[0])*k/8 for k in range(9)]
        xs+=[min(max(q,A[0]),A[2]) for q in ys]; ys+=[min(max(q,B[0]),B[2]) for q in xs]
        for u in xs:
            for w in ys:
                d=y(B,w)-y(A,u); dx=abs(w-u)
                if dx<=6 and abs(d)<=20: return True
                for v,vx,ex in((616,123,5.6),(528,440,4.8)):
                    t=max(tm(v,d,ex) or 0,tm(v,d-16,ex) or 0)
                    if t and dx<=vx*t+12: return True
        for x1,y1,x2,y2 in WP:
            if (under(x1,y1),under(x2,y2)) in((a,b),(b,a)): return True
        for zx,zy,zv in Z:
            if under(zx,zy)!=a: continue
            for w in ys:
                t=tm(zv,y(B,w)-y(A,min(max(zx,A[0]),A[2]))-16,zv/110)
                if t and abs(w-zx)<=123*t+40: return True
        return False
    seen={s};st=[s]
    while st:
        a=st.pop()
        for b in range(len(P)):
            if b not in seen and go(a,b): seen.add(b); st.append(b)
    msg=[]
    if gate:
        gate=(min(gate[0],W-30),gate[1]); g=under(gate[0],gate[1])
        if g is None:
            c=[(abs(P[i][1]-gate[1])+max(0,P[i][0]-gate[0],gate[0]-P[i][2]),i) for i in range(len(P)) if P[i][0]-60<=gate[0]<=P[i][2]+60]; g=min(c)[1] if c else None; q0=1
        if g is None or g not in seen: msg.append(f'PORTAO {gate} plat={P[g] if g is not None else None}')
    for m in mob:
        g=under(m[1],m[2])
        if g is not None and g not in seen: msg.append(f'spawn {m[0]} {m[1]:.0f},{m[2]:.0f} sobre y={y(P[g],m[1]):.0f}')
    un=[P[i] for i in range(len(P)) if i not in seen]
    gap=None
    for a in seen:
        for b in range(len(P)):
            if b in seen: continue
            q=(P[b][1]-P[a][1],max(0,P[b][0]-P[a][2],P[a][0]-P[b][2]),a,b); c=max(q[0]-136,0)+q[1]*.3
            if gap is None or c<gap[0]: gap=(c,)+q
    gap=gap and gap[1:]
    if msg and gap: print('   menor vao: sobe %.0f lado %.0f'%gap[:2],P[gap[2]],'->',P[gap[3]])
    if msg and 'fix' in sys.argv and gap:
        A,B=P[gap[2]],P[gap[3]]; x=min(max((B[0]+B[2])/2,A[0]+20),A[2]-20); yy=y(A,x); v=math.sqrt(2*G*(max(gap[0],0)+90+gap[1]*.8))
        for r in('build/game','converted'):
            o=r+f[len('build/game'):] if r!='build/game' else f
            if os.path.exists(o): t=open(o,encoding='utf-8',errors='replace').read().rstrip('\n'); open(o,'w',encoding='utf-8',newline='\n').write(t+'\njumpzone %.1f %.1f %.1f est\n'%(x,yy,v))
        print('  +trampolim',os.path.basename(os.path.dirname(f)),round(x),round(yy),round(v)); return 1
    if msg: bad+=1; print(os.path.basename(os.path.dirname(f)),'|',len(un),'inalc.|','; '.join(msg[:3]),'| alt. alcancada',max(max(P[i][1],P[i][3]) for i in seen))
for f in sorted(glob.glob('build/game/stages/*/stage.txt')):
    k=0
    while check(f) and k<8: k+=1
print(n,'fases',bad,'com problema')
