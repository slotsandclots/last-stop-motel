import re,sys,numpy as np,os; from mocap import load,path
from multiprocessing import Pool
T={}
for l in open('/tmp/cmu/r/cmu-mocap-index-text.txt',errors='ignore'):
    m=re.match(r'(\d+_\d+)\s+(.*)',l)
    if m: T[m[1]]=m[2].strip()
S={13,14,15,18,19,20,21,22,23,26,29,30,31,32,33,34,40,41,56,62,69,79,80,86,111,113,114,137,138,139,141,143}
def runs(b,mn=4):
    o=[];i=0
    while i<len(b):
        if b[i]:
            j=i
            while j<len(b) and b[j]: j+=1
            if j-i>=mn: o.append((round(i/30,1),round(j/30,1)))
            i=j
        else: i+=1
    return o
def go(n):
    try:
        if not os.path.exists(path(n)) or os.path.getsize(path(n))>4e7: return
        m=load(n); P=m['P'][1:]; ix=m['ix']; h=P[:,ix['Head']]; r=P[:,ix['RightHand']]; l=P[:,ix['LeftHand']]
        he=h+(h-P[:,ix['Neck1']])*.6; a=runs(np.linalg.norm(r-he,axis=1)<.27); b=runs(np.linalg.norm(l-he,axis=1)<.27)
        d=np.linalg.norm(r-l,axis=1); v=np.gradient(d)*30; c=[round(i/30,1) for i in range(4,len(d)-4) if d[i]<.22 and d[i]==d[i-3:i+4].min() and v[max(0,i-5):i].min()<-1.6]
        hi=runs((r[:,2]>h[:,2])&(l[:,2]>h[:,2]),8)
        return n,T.get(n,''),a,b,c,hi
    except Exception as e: return n,str(e),[],[],[],[]
if __name__=='__main__':
    N=[n for n in T if int(n.split('_')[0]) in S]
    with Pool(4) as p:
        for r in p.imap(go,N,4):
            if r and any(r[2:]): print(r[0],r[1][:40],'| R head',r[2][:6],'| L head',r[3][:6],'| clap',r[4][:8],'| both up',r[5][:4])
