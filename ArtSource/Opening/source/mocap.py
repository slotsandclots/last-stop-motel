"""CMU motion capture (BVH, cgspeed 2010) as numpy: world rotations and joint positions, metres, x forward, y left, z up."""
import numpy as np, os
from functools import lru_cache
D='/tmp/cmu/r/data'
C=np.array([[0,0,1],[1,0,0],[0,1,0]],float)     # bvh (x left, y up, z fwd) -> ours
def path(n): a,b=n.split('_'); return f'{D}/{int(a):03d}/{int(a):02d}_{b}.bvh'
def rx(ax,d):
    a=np.radians(d); c,s=np.cos(a),np.sin(a); o=np.zeros(a.shape+(3,3)); o[...,ax,ax]=1; i,j=(ax+1)%3,(ax+2)%3; o[...,i,i]=c; o[...,j,j]=c; o[...,i,j]=-s; o[...,j,i]=s; return o
@lru_cache(64)
def load(n,step=4):
    L=open(path(n)).read().split('\n'); names=[];par=[];off=[];ch=[];st=[];i=0;end=False
    while not L[i].startswith('MOTION'):
        w=L[i].split(); i+=1
        if not w: continue
        if w[0] in('ROOT','JOINT'): names.append(w[1]); par.append(st[-1] if st else -1); cur=len(names)-1; ch.append([]); off.append(None)
        elif w[0]=='End': cur=-2
        elif w[0]=='{': st.append(cur)
        elif w[0]=='}': st.pop()
        elif w[0]=='OFFSET' and cur>=0: off[cur]=[float(x) for x in w[1:4]]
        elif w[0]=='CHANNELS': ch[cur]=w[2:]
    M=np.array([[float(x) for x in l.split()] for l in L[i+3:] if l.strip()]); T=M[:1]; M=M[1::step]; M=np.concatenate([T,M]); off=np.array(off); F=len(M)
    R=np.zeros((F,len(names),3,3)); P=np.zeros((F,len(names),3)); k=0
    for j,c in enumerate(ch):
        r=np.broadcast_to(np.eye(3),(F,3,3)); t=np.broadcast_to(off[j],(F,3)).copy()
        for x in c:
            a='XYZ'.index(x[0])
            if x[1:]=='position': t[:,a]=M[:,k]
            else: r=r@rx(a,M[:,k])
            k+=1
        p=par[j]
        if p<0: R[:,j]=r; P[:,j]=t
        else: R[:,j]=R[:,p]@r; P[:,j]=P[:,p]+np.einsum('fij,fj->fi',R[:,p],t)
    ix={n:i for i,n in enumerate(names)}; leg=np.linalg.norm(off[ix['LeftLeg']])+np.linalg.norm(off[ix['LeftFoot']]); s=.88/leg
    return dict(names=names,ix=ix,par=par,R=C@R@C.T,P=P@C.T*s,F=F-1)     # frame 0 = T pose, 1.. = motion at 30 fps
