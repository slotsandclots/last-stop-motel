# calm windows: feet stay, body faces one way; how lively are head and hands, and how well do the ends meet
import sys,numpy as np
from mocap import load
from multiprocessing import Pool
def go(a):
    n,secs=a
    try: m=load(n)
    except Exception as e: return n,[]
    P=m['P'][1:];R=m['R'][1:];ix=m['ix'];F=len(P);w=int(secs*30);o=[]
    if F<w+25: return n,[]
    ft=np.concatenate([P[:,ix['LeftFoot'],:2],P[:,ix['RightFoot'],:2]],1); R0=m['R'][0]
    D=lambda b:R[:,ix[b]]@R0[ix[b]].T
    y=lambda M:np.unwrap(np.arctan2(M[:,1,0],M[:,0,0])); hy=y(D('Hips')); hd=y(D('Head'))
    rel=P[:,[ix[j] for j in('Head','LeftHand','RightHand','LeftForeArm','RightForeArm')]]-P[:,ix['Hips']][:,None]
    for s in range(20,F-w,6):
        e=s+w; f=np.abs(ft[s-20:e]-np.median(ft[s-20:e],0)).max(); t=np.ptp(hy[s-20:e]); 
        if f>.10 or t>.7: continue
        end=np.linalg.norm(rel[s]-rel[e],axis=1).mean(); lh,rh=(np.linalg.norm(np.diff(rel[s:e,k],axis=0),axis=1).mean()*30 for k in(1,2))
        o.append((round(end*100+f*100+t*10-(lh+rh)*8*(1 if len(sys.argv)>2 and sys.argv[2]=='talk' else .3),1),round(s/30,1),round(e/30,1),f'feet {f*100:.0f}cm turn {np.degrees(t):.0f} head {np.degrees(np.ptp(hd[s:e])):.0f} end {end*100:.0f}cm hands L{lh:.2f} R{rh:.2f}'))
    o.sort(); k=[]
    for x in o:
        if all(abs(x[1]-z[1])>secs*.5 for z in k): k.append(x)
    return n,k[:5]
if __name__=='__main__':
    N=sys.argv[3].split(',')
    with Pool(4) as p:
        for n,k in p.imap(go,[(n,float(sys.argv[1])) for n in N]):
            for x in k: print(n,*x)
