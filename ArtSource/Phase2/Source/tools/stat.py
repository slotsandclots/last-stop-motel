import sys,re,numpy as np,glob,os
from mocap import load
from multiprocessing import Pool
T={}
for l in open('/tmp/mc/r/cmu-mocap-index-text.txt',errors='ignore'):
    m=re.match(r'(\d+_\d+)\s+(.*)',l)
    if m: T[m[1]]=m[2].strip()
def yaw(R): return np.unwrap(np.arctan2(R[:,1,0],R[:,0,0]))
def go(n):
    try: m=load(n)
    except Exception as e: return n,'ERR',str(e)[:40]
    P=m['P'][1:];ix=m['ix'];h=P[:,ix['Hips']];F=len(P);k=15
    sp=np.linalg.norm(h[k:,:2]-h[:-k,:2],axis=1)*2 if F>k else np.zeros(1)
    # best straight 2s window
    d=(P[:,ix['LeftFoot'],:2]-P[:,ix['RightFoot'],:2]); v=np.gradient(h[:,:2],axis=0)*30; s=np.linalg.norm(v,axis=1).mean()
    dirn=v/(np.linalg.norm(v,axis=1,keepdims=True)+1e-6); sep=(d*dirn).sum(1); z=np.where(np.diff(np.sign(sep)))[0]
    cad=60*30/np.median(np.diff(z)) if len(z)>2 else 0
    a=P[:,ix['LeftHand']]-h; b=P[:,ix['RightHand']]-h; g=np.linalg.norm(np.diff(a,axis=0),axis=1).mean()*30; g2=np.linalg.norm(np.diff(b,axis=0),axis=1).mean()*30
    return n,T.get(n,'')[:40],f'{F/30:.1f}s speed med {np.median(sp):.2f} max {np.percentile(sp,90):.2f} cad {cad:.0f} hands {g:.2f} {g2:.2f}'
if __name__=='__main__':
    N=sorted(os.path.basename(f)[:-4] for s in sys.argv[1:] for f in glob.glob(f'/tmp/mc/r/data/{s}/*.bvh'))
    with Pool(4) as p:
        for r in p.imap(go,N,2): print(*r)
