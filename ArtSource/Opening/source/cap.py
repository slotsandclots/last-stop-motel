"""Puts recorded human movement (CMU motion capture, see mocap.py) on the owner, plants the feet, and joins takes with real steps."""
import sys; sys.path[:0]=['/tmp/cmu/w']
import mocap, numpy as np
from act import *
NM={'pelvis':'Hips','spine_01':'LowerBack','spine_02':'Spine','spine_03':'Spine1','neck_01':'Neck','head':'Head'}
for s,S in(('l','Left'),('r','Right')): NM.update({f'clavicle_{s}':S+'Shoulder',f'upperarm_{s}':S+'Arm',f'lowerarm_{s}':S+'ForeArm',f'hand_{s}':S+'Hand',f'thigh_{s}':S+'UpLeg',f'calf_{s}':S+'Leg',f'foot_{s}':S+'Foot',f'ball_{s}':S+'ToeBase'})
NEXT={'upperarm':'ForeArm','lowerarm':'Hand','thigh':'Leg','calf':'Foot'}
TILT={'spine_01':0,'spine_02':0,'spine_03':0,'neck_01':0,'head':0}   # small nods that suit this body's own rest pose
LEGL=(hd('calf_l')-hd('thigh_l')).length+(hd('foot_l')-hd('calf_l')).length
def quat(M): return Matrix([list(map(float,r)) for r in M]).to_quaternion()
def retarget(n):
    """Every frame of a take as poses, x forward, still in the take's own space."""
    m=mocap.load(n); ix=m['ix']; R0=m['R'][0]; P0=m['P'][0]; k=LEGL/.88; sw={}
    for t in('upperarm','lowerarm','thigh','calf'):
        for s,S in(('l','Left'),('r','Right')):
            a,b=NM[f'{t}_{s}'],S+NEXT[t]; ds=V(P0[ix[b]]-P0[ix[a]]).normalized(); nx={'upperarm':'lowerarm','lowerarm':'hand','thigh':'calf','calf':'foot'}[t]; dt=(hd(f'{nx}_{s}')-hd(f'{t}_{s}')).normalized(); sw[f'{t}_{s}']=ds.rotation_difference(dt)
    for s in 'lr': sw[f'hand_{s}']=sw[f'lowerarm_{s}']
    out=[]; hip0=None
    st=np.percentile(m['P'][1:,ix['Hips'],2],90)
    for f in range(1,len(m['R'])):
        Q={}
        for n_ in R.order:
            b=NM.get(n_)
            if b is None: Q[n_]=(Q[R.parent[n_]]@R.rel[n_].to_quaternion()) if R.parent[n_] else rq[n_]; continue
            D=quat(m['R'][f,ix[b]]@R0[ix[b]].T); 
            if n_ in TILT and TILT[n_]: D=D@rot(UY,TILT[n_])
            Q[n_]=D@(sw[n_].inverted() if n_ in sw else Quaternion())@rq[n_]
        P=m['P'][f,ix['Hips']]; fr={'P':V((P[0]*k,P[1]*k,PZ+(P[2]-st)*k)),'Q':Q}; out.append(fr)
    return out
def heading(fr): d=fr['Q']['pelvis']@rq['pelvis'].inverted()@UX; return math.degrees(math.atan2(d.y,d.x))
def head_yaw(fr): d=fr['Q']['head']@rq['head'].inverted()@UX; return math.degrees(math.atan2(d.y,d.x))
HEEL=V((-.075,0,-ANK)); BALL=V((hd('ball_l').x-hd('foot_l').x,0,-ANK))
def foot_of(fr,s):
    q=fr['Q'][f'foot_{s}']@rq[f'foot_{s}'].inverted(); return R.fk(fr)[f'foot_{s}'].translation,q
class Take:
    """A stretch of a take on the film's clock. at: film time of source time src. pin=(film time, position, heading) stands it on the set."""
    def __init__(s,n,at,src,t0,t1,pin,rate=1.0,warp=None,mirror=False,drift=None):
        s.n=n; F=retarget(n); s.t0,s.t1=t0,t1; s.warp=warp or (lambda t:src+(t-at)*rate)
        if mirror: F=[mirrored(f) for f in F]
        def raw(t):
            x=min(max(s.warp(t)*30,0),len(F)-1.001); i=int(x); return blend(F[i],F[i+1],x-i)
        n_=int(round((t1-t0)*FPS))+1; fr=[raw(t0+i/FPS) for i in range(n_)]
        tp,pos,yaw=pin; p=raw(tp); q=rot(UZ,yaw-heading(p)); off=V(pos)-q@V((p['P'].x,p['P'].y,0)); off.z=0
        s.fr=[{'P':q@f['P']+off,'Q':{b:q@x for b,x in f['Q'].items()}} for f in fr]
        if drift:   # (time, offset) keys: slides the path a little so he ends where the set needs him
            for i,f in enumerate(s.fr): d=keys(drift,t0+i/FPS); f['P']+=V((d.x,d.y,d.z))
        s.plant()
    def plant(s):
        """Works out when each foot is on the ground, keeps it there, and never lets a sole through the floor."""
        n=len(s.fr); s.feet=[{} for _ in s.fr]; s.down=[{} for _ in s.fr]
        for sd in 'lr':
            A=[foot_of(f,sd) for f in s.fr]; low=[min((a+q@HEEL).z,(a+q@BALL).z) for a,q in A]; base=np.percentile(low,20)
            m=[(a+q@(HEEL+BALL)*.5) for a,q in A]; sp=[(m[min(i+1,n-1)]-m[max(i-1,0)]).length/((min(i+1,n-1)-max(i-1,0))/FPS) for i in range(n)]
            dn=[low[i]-base<.045 and sp[i]<.45 for i in range(n)]
            for i in range(1,n-1):
                if dn[i-1] and dn[i+1]: dn[i]=True
            pos=[a.copy() for a,q in A]; qq=[q.copy() for a,q in A]; W=[0.]*n; T=[None]*n; i=0
            while i<n:
                if not dn[i]: i+=1; continue
                j=i
                while j+1<n and dn[j+1]: j+=1
                if j-i>=2:
                    mid=range(i+(j-i)//4,j-(j-i)//4+1); cx=sum((m[k] for k in mid),V())/len(mid); hh=[A[k][1]@UX for k in mid]; h=sum(hh,V()); h=math.degrees(math.atan2(h.y,h.x)); flat=rot(UZ,h); a_=V((cx.x,cx.y,0))-flat@V(((HEEL.x+BALL.x)*.5,0,0)); a_.z=ANK
                    for k in range(max(0,i-5),min(n,j+6)):
                        w=1 if i<=k<=j else 1-(i-k if k<i else k-j)/6.; w=w*w*(3-2*w)
                        if w>W[k]: W[k]=w; T[k]=(a_,flat)
                i=j+1
            for k in range(n):
                if T[k]: pos[k]=pos[k].lerp(T[k][0],W[k]); qq[k]=qq[k].slerp(T[k][1] if qq[k].dot(T[k][1])>=0 else -T[k][1],W[k])
                lo=min((pos[k]+qq[k]@HEEL).z,(pos[k]+qq[k]@BALL).z)
                if lo<0: pos[k].z-=lo
                s.feet[k][sd]=(pos[k],qq[k]); s.down[k][sd]=W[k]>.99
    def at(s,t): 
        x=min(max((t-s.t0)*FPS,0),len(s.fr)-1); i=int(round(x)); return s.fr[i],s.feet[i]
def mirrored(f):
    sw=lambda n:n[:-2]+('_r' if n.endswith('_l') else '_l') if n.endswith(('_l','_r')) else n
    o={'P':V((f['P'].x,-f['P'].y,f['P'].z)),'Q':{}}
    for n in R.order:
        q=f['Q'].get(sw(n)); r=q@rq[sw(n)].inverted(); r=Quaternion((r.w,-r.x,r.y,-r.z)); o['Q'][n]=r@rq[n]
    return o
def legs(fr,feet):
    """Legs to the planted feet; the knee keeps the way it pointed. A foot left behind rolls up over its toes; only what that cannot reach sinks the hips."""
    fd=fr['Q']['pelvis']@rq['pelvis'].inverted()@UX; W=R.fk(fr); feet=dict(feet)
    for s in 'lr':
        p,q=feet[s]; h=W[f'thigh_{s}'].translation; far=lambda a:(p+q@BALL-(q@rot(UY,a))@BALL-h).length
        if (p-h).dot(fd)<0 and far(0)>LEGL*.975:
            lo,hi=0.,52.
            for _ in range(14):
                m=(lo+hi)/2; lo,hi=(m,hi) if far(m)>LEGL*.975 else (lo,m)
            hi*=1-ease(0,.05,(p+q@BALL).z); feet[s]=(p+q@BALL-(q@rot(UY,hi))@BALL,q@rot(UY,hi))
    for _ in range(2):
        W=R.fk(fr); o=max((feet[s][0]-W[f'thigh_{s}'].translation).length-LEGL*.995 for s in 'lr')
        if o>0: fr['P'].z-=o*1.05
    W=R.fk(fr)
    for s in 'lr':
        a,k,e=(W[f'{b}_{s}'].translation for b in('thigh','calf','foot')); fw=feet[s][1]@UX; bend=k-(a+(e-a)*((k-a).dot(e-a)/(e-a).length_squared)); pole=(bend*5+fw*.5+(fr['Q']['pelvis']@rq['pelvis'].inverted()@UX)*.3).normalized()
        S0,K,F0=hd(f'thigh_{s}'),hd(f'calf_{s}'),hd(f'foot_{s}'); n0=((K+UX*.05)-S0).cross(F0-(K+UX*.05)).normalized(); chain(fr,f'thigh_{s}',f'calf_{s}',f'foot_{s}',feet[s][0],pole,n0,.999)
        fr['Q'][f'foot_{s}']=feet[s][1]@rq[f'foot_{s}']; q=feet[s][1]; pit=math.asin(max(-1,min(1,-(q@UX).z))); fr['Q'][f'ball_{s}']=(q if pit<=0 else q@rot(UY,-math.degrees(pit)))@rq[f'ball_{s}']
def join(takes,fades,t,order='rl'):
    """The pose at t from takes that overlap; fades=[(start,end)] between neighbours. Feet change over one after the other, with a step."""
    i=0
    while i<len(fades) and t>=fades[i][1]: i+=1
    A,fa=takes[i].at(t); fr={'P':A['P'].copy(),'Q':dict(A['Q'])}; feet={s:(fa[s][0].copy(),fa[s][1].copy()) for s in 'lr'}
    if i<len(fades) and t>fades[i][0]:
        a,b=fades[i]; B,fb=takes[i+1].at(t); fr=blend(fr,B,ease(a,b,t)); h=(a+b)/2; o=order if isinstance(order,str) else order[i]
        for s,(x,y) in((o[0],(a,h+.02)),(o[1],(h-.02,b))):
            k=ease(x,y,t); p=fa[s][0].lerp(fb[s][0],k); d=(fb[s][0]-fa[s][0]).length; p.z+=min(.055,d*.5)*math.sin(math.pi*lin(x,y,t)); q=fa[s][1]; r=fb[s][1]; feet[s]=(p,q.slerp(r if q.dot(r)>=0 else -r,k))
    legs(fr,feet); fr['feet']=feet; return fr
def fingers(fr,s,curl=30,thumb=14,lim=40):
    q=hq_of(fr,s); hand(fr,s,q@D0[s],q@K0[s],curl,thumb); settle(fr,s,lim)
def elbow(fr,s): W=R.fk(fr); return W[f'lowerarm_{s}'].translation-W[f'upperarm_{s}'].translation
def wristp(fr,s): return R.fk(fr)[f'hand_{s}'].translation
