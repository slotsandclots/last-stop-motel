"""The owner's whole performance, on the set's own clock. Metres, x forward, y LEFT (Unreal's y is the negative).
A_Drive is in the pickup's space, A_Arrive in the set's space (0 s = 10.4 s on the clock), the rest are loops at a mark."""
import sys; sys.path[:0]=['/tmp/own','/home/claude/art/scripts/phase2']
import bpy, math, numpy as np
from mathutils import Matrix, Vector, Quaternion
import rig as RG
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/owner_rig.blend')
arm=bpy.data.objects['Armature']; keep=set(bpy.data.objects)
R=RG.Rig(arm); src,made=RG.import_ual(); rt=RG.Retarget(R,src)
rest,rq=R.rest,R.restq; V=Vector; FPS=30
def hd(n): return rest[n].translation.copy()
def rot(ax,d): return Quaternion(ax,math.radians(d))
UX,UY,UZ=V((1,0,0)),V((0,1,0)),V((0,0,1))
def ease(a,b,t):
    x=min(1,max(0,(t-a)/(b-a))); return x*x*(3-2*x)
def lin(a,b,t): return min(1,max(0,(t-a)/(b-a)))
def keys(ks,t):
    """Smooth path through (time, vector) keys, Catmull-Rom with flat ends."""
    T=[k[0] for k in ks]; P=[V(k[1]) if hasattr(k[1],'__len__') else V((k[1],0,0)) for k in ks]
    if t<=T[0]: r=P[0]
    elif t>=T[-1]: r=P[-1]
    else:
        i=max(j for j in range(len(T)) if T[j]<=t); h=T[i+1]-T[i]; u=(t-T[i])/h
        def m(j): return V((0,0,0)) if j in(0,len(T)-1) else V([0 if (P[j][c]-P[j-1][c])*(P[j+1][c]-P[j][c])<=0 else (P[j+1][c]-P[j-1][c])/(T[j+1]-T[j-1]) for c in range(3)])
        r=P[i]*(2*u**3-3*u*u+1)+m(i)*h*(u**3-2*u*u+u)+P[i+1]*(3*u*u-2*u**3)+m(i+1)*h*(u**3-u*u)
    return r if hasattr(ks[0][1],'__len__') else r.x
ARM={x:[f'upperarm_{x}',f'lowerarm_{x}',f'hand_{x}']+[f'{f}_0{j}_{x}' for f in('thumb','index','middle','ring','pinky') for j in(1,2,3)] for x in 'lr'}
def soft(fr,old,s,k):
    """Eases a posed arm in from what it was doing, so an elbow never snaps across."""
    w=k
    if w<1:
        for n in ARM[s]:
            a,b=old[n],fr['Q'][n]; b=b if a.dot(b)>=0 else -b; fr['Q'][n]=a.slerp(b,w)
def basis(y,n):
    y=y.normalized(); x=(n-y*n.dot(y)).normalized(); return Matrix((x,y,x.cross(y))).transposed()
def chain(fr,up,lo,end,W,pole,hinge_rest,slack=.996):
    """Bends a two-bone limb so its end reaches W, with the middle joint towards pole."""
    S=R.fk(fr)[up].translation; L1=(hd(lo)-hd(up)).length; L2=(hd(end)-hd(lo)).length; d=W-S; D=min(d.length,(L1+L2)*slack); u=d.normalized()
    c=max(-1,min(1,(L1*L1+D*D-L2*L2)/(2*L1*D))); p=(pole-u*pole.dot(u)).normalized(); E=S+(u*c+p*math.sqrt(1-c*c))*L1; Wc=S+u*D; n=(E-S).cross(Wc-E).normalized()
    for b,a,e in((up,S,E),(lo,E,Wc)):
        r0=(hd(lo)-hd(up)) if b==up else (hd(end)-hd(lo)); q=(basis(e-a,n)@basis(r0,hinge_rest).inverted()).to_quaternion(); fr['Q'][b]=q@rq[b]
    over=d.length-(L1+L2)
    if over>.06: MISS.append((round(NOW,2),end,round(over,2)))
MISS=[]; NOW=0
HA={s:(hd(f'lowerarm_{s}')-hd(f'upperarm_{s}')).cross(hd(f'hand_{s}')-hd(f'lowerarm_{s}')).normalized() for s in 'lr'}
# rest knees are nearly straight, so the hinge is simply the character's right-to-left axis
HL={s:(UZ*-1).cross(UX*-1).normalized() for s in 'lr'}
SGN={'l':1,'r':-1}
def leg(fr,s,ankle,fwd,toe=0,heading=None,knee_out=.12):
    """Ankle position, knee direction, foot pitch in degrees (+ toes up) and heading."""
    pole=(fwd+V((-fwd.y,fwd.x,0))*knee_out*SGN[s]).normalized(); h=(hd(f'calf_{s}')-hd(f'thigh_{s}')).cross(hd(f'foot_{s}')-hd(f'calf_{s}'))
    n0=UX.cross(hd(f'foot_{s}')-hd(f'thigh_{s}')).normalized()*-1
    # hinge as produced by chain(): (E-S)x(W-E) with the knee forward
    S0,K0,F0=hd(f'thigh_{s}'),hd(f'calf_{s}'),hd(f'foot_{s}'); n0=((K0+UX*.05)-S0).cross(F0-(K0+UX*.05)).normalized()
    chain(fr,f'thigh_{s}',f'calf_{s}',f'foot_{s}',ankle,pole,n0,.999)
    hh=heading or fwd; q=rot(UZ,math.degrees(math.atan2(hh.y,hh.x)))@rot(UY,-toe)
    fr['Q'][f'foot_{s}']=q@rq[f'foot_{s}']; fr['Q'][f'ball_{s}']=(q if toe>=0 else rot(UZ,math.degrees(math.atan2(hh.y,hh.x))))@rq[f'ball_{s}']
D0={s:(hd(f'middle_01_{s}')-hd(f'hand_{s}')).normalized() for s in 'lr'}; K0={s:(hd(f'pinky_01_{s}')-hd(f'index_01_{s}')).normalized() for s in 'lr'}
FN=['index','middle','ring','pinky']
def hand(fr,s,dr,knuck,curl=20,thumb=10):
    """Fingers point along dr, knuck runs from index to little finger. curl in degrees a joint."""
    q=(basis(V(dr),V(knuck))@basis(D0[s],K0[s]).inverted()).to_quaternion(); fr['Q'][f'hand_{s}']=q@rq[f'hand_{s}']
    k=(q@K0[s]); d=q@D0[s]; sg=-1 if s=='r' else 1
    for f in FN+['thumb']:
        for j in(1,2,3):
            b=f'{f}_0{j}_{s}'; base=fr['Q'][R.parent[b]]@R.rel[b].to_quaternion()
            fr['Q'][b]=(rot(d,sg*thumb) if f=='thumb' and j==1 else rot(k,sg*(curl*(1.15 if j==2 else 1) if f!='thumb' else thumb*.6)))@base
def arm_to(fr,s,wrist,pole): chain(fr,f'upperarm_{s}',f'lowerarm_{s}',f'hand_{s}',wrist,V(pole),HA[s])
def follow(fr,names):
    for n in names: fr['Q'][n]=fr['Q'][R.parent[n]]@R.rel[n].to_quaternion()
def sub(root):
    return [n for n in R.order if n==root or any(root==p for p in anc(n))]
def anc(n):
    o=[]
    while R.parent[n]: n=R.parent[n]; o.append(n)
    return o
SUB={n:sub(n) for n in('spine_01','spine_02','spine_03','neck_01','head','clavicle_l','clavicle_r')}
def turn(fr,root,q):
    for n in SUB[root]: fr['Q'][n]=q@fr['Q'][n]
def head_look(fr,yaw,pitch,roll=0,body=.35):
    """yaw + is left, pitch + is down, shared between spine, neck and head; in the chest's heading."""
    f=fr['Q']['pelvis']@rq['pelvis'].inverted(); ax=f@UY; fx=f@UX
    for n,k in(('spine_02',body*.5),('spine_03',body*.5),('neck_01',(1-body)*.4),('head',(1-body)*.6)):
        kp=0 if n.startswith('spine') else (.4 if n=='neck_01' else .6)
        turn(fr,n,rot(UZ,yaw*k)@rot(ax,pitch*kp)@rot(fx,roll*kp))
def place(fr,pos,yaw,dz=0):
    """Turns a pose made at the origin to yaw and stands it at pos."""
    q=rot(UZ,yaw); return {'P':q@fr['P']+V(pos)+V((0,0,dz)),'Q':{n:q@x for n,x in fr['Q'].items()}}
def blend(a,b,k):
    if k<=0: return a
    if k>=1: return b
    o={'P':a['P'].lerp(b['P'],k),'Q':{}}
    La={n:(a['Q'][R.parent[n]].inverted()@a['Q'][n] if R.parent[n] else a['Q'][n]) for n in R.order}; Lb={n:(b['Q'][R.parent[n]].inverted()@b['Q'][n] if R.parent[n] else b['Q'][n]) for n in R.order}
    for n in R.order:
        x=La[n]; y=Lb[n]; y=y if x.dot(y)>=0 else -y; q=x.slerp(y,k); o['Q'][n]=(o['Q'][R.parent[n]]@q) if R.parent[n] else q
    return o
def clip(name,rate=1.0,loop=True):
    act=rt.use(name); n=int(act.frame_range[1]); C=[rt.sample(f) for f in range(n+1)]
    def at(f):
        f=f%n if loop else min(max(f,0),n); i=int(f); return blend(C[i],C[min(i+1,n)],f-i)
    at.n=n; return at
idle=clip('Idle_Loop'); walk=clip('Walk_Loop'); pull=clip('Farm_Harvest',loop=False); 
def props(fr,q):
    for n in('toolbox','hammer'): fr['Q'][n]=q@rq[n]
def fpos(fr,s): return R.fk(fr)[f'foot_{s}'].translation
ANK=hd('foot_l').z; PZ=hd('pelvis').z
# ------------------------------------------------------------------ the walk's own stride length
N=walk.n; F=[{s:fpos(walk(i),s) for s in 'lr'} for i in range(N)]
v=[]
for s in 'lr':
    zmin=min(f[s].z for f in F)
    for i in range(N):
        a,b=F[i][s],F[(i+1)%N][s]
        if a.z<zmin+.012 and b.z<zmin+.012: v.append(a.x-b.x)
STRIDE=float(np.median(v))*N; print('walk stride',round(STRIDE,3),'frames',N,'speed',round(STRIDE/N*FPS,2))
print('idle feet',[tuple(round(c,3) for c in fpos(idle(0),s)) for s in 'lr'],'ankle',ANK)
# ------------------------------------------------------------------ driving, in the pickup's space
WC=V((.33,.42,1.18)); TL=rot(UY,-58)
def wheel(a): return WC+TL@V((.20*math.cos(a),.20*math.sin(a),0))
SEAT=V((-.20,.42,.925))
def seated(t,steer=0,bump=0):
    fr=R.rest_frame(); fr['P']=SEAT+V((0,0,bump)); 
    for n in R.order: fr['Q'][n]=rq[n].copy()
    turn_all(fr,rot(UY,-9)); turn(fr,'spine_02',rot(UY,6)); turn(fr,'neck_01',rot(UY,5)); turn(fr,'head',rot(UY,3)); return fr
def turn_all(fr,q):
    for n in R.order:
        if n!='Root': fr['Q'][n]=q@fr['Q'][n]
def on_wheel(fr,s,a,k=1):
    c=wheel(a); tang=TL@V((-math.sin(a),math.cos(a),0)); out=(c-WC).normalized(); nrm=TL@UZ    # nrm points at the driver
    if nrm.x>0: nrm=-nrm
    dr=(-nrm*.55+UZ*.45+V((0,-SGN[s]*.25,0))).normalized(); kn=-out if False else tang*(1 if (tang.z<0) else -1)
    arm_to(fr,s,c-dr*.085+nrm*.02+out*.01,(-.2,SGN[s]*.8,-1)); hand(fr,s,dr,kn,52,25)
def cabin_feet(fr,s,gas=0): 
    leg(fr,s,V((.47,.42+SGN[s]*.13,.66)) if s=='r' else V((.42,.42+.16,.645)),UX,22 if s=='r' else 12,knee_out=.35)
def truck_steer(t):   # degrees the wheel is turned, + is right
    return 85*(ease(6.0,7.0,t)-ease(8.2,9.2,t)) if t>=6 else 0
def drive(t):
    b=.006*math.sin(t*19)*math.sin(t*3.1)*(1-ease(8.6,9.7,t)); st=truck_steer(t); fr=seated(t,st,b)
    turn_all(fr,rot(UX,(-1.8*math.sin(t*1.7)-4*(ease(6.4,7.2,t)-ease(8.3,9.2,t)))*.6))
    dip=ease(8.4,9.6,t)-ease(9.7,10.2,t); turn(fr,'spine_01',rot(UY,5*dip))
    look=-24*(ease(5.2,6.3,t)-ease(7.6,8.8,t))-10*(ease(9.6,10.1,t)); head_look(fr,look,2+3*math.sin(t*.9)*.5,body=.2)
    a=math.radians(-st*.55)
    on_wheel(fr,'l',math.radians(62)+a); on_wheel(fr,'r',math.radians(-62)+a)
    for s in 'lr': cabin_feet(fr,s)
    follow(fr,['toolbox','hammer']); return fr
# ------------------------------------------------------------------ arriving, in the set's space
CAR=V((-10.0,-.90,0))
def door(t): return 58*ease(10.9,11.6,t)*(1-lin(13.5,13.86,t)**1.8)
def edge(t,z,back=.05):   # a point on the door's outside face near its trailing edge
    a=math.radians(door(t)); r=1.24-back; return CAR+V((.86-r*math.cos(a),.90+r*math.sin(a),z))
def stand(t): 
    fr=idle(((t-14)*FPS)%idle.n); return fr
B0=V((-.46,1.76,0))+CAR; MARK=V((-9.60,1.50,0)); LEAVE=V((-3.90,3.35,0))
def step(ks,t,lift=.09):
    """Foot path from planted keys: (land time, position). Each foot is down until the next step's start."""
    p=V(ks[0][2]); z=0
    for a,b,q in ks:
        if t>=b: p=V(q)
        elif t>a:
            k=ease(a,b,t); u=lin(a,b,t); p=p.lerp(V(q),k); p.z+=lift*math.sin(math.pi*u); return p,math.sin(2*math.pi*u)
    return p,0
def climb(t):
    """Out of the cab: 10.4 to 14."""
    C=CAR; yaw=keys([(11.15,0),(11.75,62),(12.15,88),(13.0,86),(13.55,0),(14,2)],t)
    P=keys([(11.1,SEAT),(11.6,(-.13,.52,.935)),(12.0,(-.05,.70,.91)),(12.35,(.01,.93,.80)),(12.75,(.03,1.17,.90)),(13.02,(.0,1.30,PZ-.01)),(13.55,(-.44,1.745,PZ-.015)),(14,(-.46,1.76,PZ-.005))],t)
    lean=keys([(11.0,-9),(11.6,2),(12.0,14),(12.35,34),(12.75,17),(13.05,3),(13.4,8),(13.68,17),(13.95,2)],t)
    s=seated(t); base=idle(max(0,(t-12.6)*FPS)); up=ease(11.4,12.9,t)
    fr={'P':P+C,'Q':dict(blend({'P':V(),'Q':seatedQ},{'P':V(),'Q':base['Q']},up)['Q'])}
    turn_all(fr,rot(UY,lean-(-9*(1-up))) ); turn_all(fr,rot(UZ,yaw))
    f=rot(UZ,yaw)@UX; side=rot(UZ,yaw)@UY
    head_look(fr,keys([(10.4,-8),(10.8,22),(11.4,30),(12.2,6),(13.0,-12),(13.35,24),(13.8,18),(14,4)],t),-lean*.55+keys([(10.4,2),(11.4,10),(12.1,20),(12.9,4),(13.6,8),(14,0)],t),body=.15)
    # boots: over the sill, down, up, then three steps back out of the door's way
    gl,gr=V((-.08,1.27,ANK)),V((.15,1.25,ANK)); el,er=B0-C+V((0,.10,ANK)),B0-C+V((.03,-.11,ANK))
    if t<11.95: L=keys([(11.2,(.42,.58,.645)),(11.45,(.36,.74,.80)),(11.7,(.10,1.10,.62)),(11.93,gl)],t); tl=keys([(11.2,12),(11.6,18),(11.93,4)],t)
    else: L,tl=step([(0,0,gl),(13.2,13.44,el)],t); tl*=-14
    if t<12.32: Rf=keys([(11.45,(.47,.29,.66)),(11.72,(.44,.62,.82)),(12.02,(.25,1.02,.66)),(12.3,gr)],t); tr=keys([(11.45,22),(12.0,16),(12.3,3)],t)
    else: Rf,tr=step([(0,0,gr),(13.0,13.24,(-.26,1.47,ANK)),(13.4,13.6,er)],t); tr*=-14
    heel=ease(12.2,12.5,t)-ease(12.75,13,t)
    fy=lambda a: rot(UZ,a)@UX
    leg(fr,'l',L+C,(f+side*.12).normalized(),tl,fy(keys([(11.3,0),(11.9,92),(13.2,88),(13.44,14)],t)),.2); leg(fr,'r',Rf+C,(f-side*.12).normalized(),tr,fy(keys([(11.5,0),(12.25,84),(13.0,82),(13.24,40),(13.4,34),(13.6,-8)],t)),.2)
    W=R.fk(fr); sh={x:W[f'upperarm_{x}'].translation for x in 'lr'}
    hang={x:sh[x]+rot(UZ,yaw)@V((.05,SGN[x]*.10,-.49)) for x in 'lr'}
    # left hand: off the wheel, pushes the door open, grips its frame, falls, then swings the door shut
    pdoor=edge(t,1.02,.42)-C; a=math.radians(door(t)); inn=V((math.sin(a),math.cos(a),0))*-.17
    wl=wheel(math.radians(62))-V((.03,0,.06)); knee=V((P.x,P.y,0))+rot(UZ,yaw)@V((.30,.17,.86+.0))
    lt=keys([(10.4,wl),(10.75,edge(10.75,1.02,.42)-C+V((0,-.10,0)))],t)
    k1=ease(10.7,10.88,t); lt=lt.lerp(pdoor+inn,k1); lt=lt.lerp(knee,ease(11.12,11.5,t)); hz=hang['l']-C; lt=lt.lerp(hz,ease(12.35,12.85,t))
    pe=edge(t,1.16,.03)-C+V((-.06,.05,0)); push=ease(13.2,13.48,t)*(1-ease(13.74,13.98,t)); shove=push; push=0
    rt_=keys([(10.4,wheel(math.radians(-62))-V((.03,0,.06))),(11.2,wheel(math.radians(-40))-V((.03,0,.06)))],t); seat=V((-.14,.62,.93)); 
    rk=V((P.x,P.y,0))+rot(UZ,yaw)@V((.28,-.16,.84)); rt_=rt_.lerp(rk,ease(11.3,11.7,t)); rt_=rt_.lerp(hang['r']-C,ease(12.4,12.95,t))
    arm_to(fr,'l',lt+C,(rot(UZ,yaw)@V((-.7,.7,-.5)))); arm_to(fr,'r',rt_+C,(rot(UZ,yaw)@V((-.8,-.5,-.5))))
    dn=max(ease(12.35,12.85,t)*(1-push),0)
    grab=V((0,0,1)); 
    lf=blendv(V((.55,.75,.35)),rot(UZ,yaw)@V((.6,0,-.75)),ease(11.1,11.4,t)); lk=blendv(V((.3,-.2,-1)),rot(UZ,yaw)@V((0,.9,-.2)),ease(11.1,11.4,t))
    lf=blendv(lf,rot(UZ,yaw)@V((.12,0,-1)),dn); lk=blendv(lk,rot(UZ,yaw)@V((-1,.1,0)),dn)
    lf=blendv(lf,V((.35,-.35,.85)),push); lk=blendv(lk,V((-.5,.7,.3)),push)
    rf=blendv(V((.7,.3,.4)),rot(UZ,yaw)@V((.6,0,-.75)),ease(11.3,11.6,t)); rk2=blendv(V((.3,-.6,-.6)),rot(UZ,yaw)@V((0,-.9,-.2)),ease(11.3,11.6,t))
    e=ease(12.4,12.95,t); rf=blendv(rf,rot(UZ,yaw)@V((.12,0,-1)),e); rk2=blendv(rk2,rot(UZ,yaw)@V((-1,-.1,0)),e)
    hand(fr,'l',lf,lk,22,8); hand(fr,'r',rf,rk2,24,8)
    if shove>0:
        old=dict(fr['Q']); arm_to(fr,'l',pe+C,rot(UZ,yaw)@V((-.7,.7,-.5))); hand(fr,'l',V((.35,-.35,.85)),V((-.5,.7,.3)),12,8); soft(fr,old,'l',shove)
    follow(fr,['toolbox','hammer']); return fr
def blendv(a,b,k): return a.normalized().lerp(b.normalized(),k)
seatedQ=seated(0)['Q']
PATHS=[]
def travel(a,b,t0,t1,t,y0,y1,yw,cad0=0):
    """Walks from a to b: distance eases in and out, feet lock to the ground (done afterwards), idle at each end."""
    span=(b-a).length; r0=.45; r1=.45
    T=t1-t0; vmax=span/(T-(r0+r1)/2)
    def dist(x):
        x=min(max(x,0),T)
        if x<r0: return vmax*x*x/(2*r0)
        if x>T-r1: return span-vmax*(T-x)**2/(2*r1)
        return vmax*(x-r0/2)
    x=t-t0; d=dist(x); mv=ease(0,.32,x)*(1-ease(T-.36,T-.02,x)); pos=a.lerp(b,d/span)
    ph=cad0+d/STRIDE*N; w=walk(ph); s=stand(t); fr=blend(s,w,mv); yaw=y0+(yw-y0)*ease(-.12,.3,x); yaw=yaw+(y1-yaw)*ease(T-.5,T+.05,x)
    fr=place(fr,pos,yaw); fr['mv']=mv; return fr
YW1=math.degrees(math.atan2((MARK-B0).y,(MARK-B0).x)); YW2=math.degrees(math.atan2((LEAVE-MARK).y,(LEAVE-MARK).x))
W0=32.4; H=27.6
def relax(fr,yaw):
    return fr
def looking(t):
    if t<15.9: fr=travel(B0,MARK,13.95,15.75,t,2,-4,YW1,8)
    else: fr=place(stand(t),MARK,-4)
    yawk=26*ease(16.2,16.9,t)-58*ease(17.6,18.7,t)+30*ease(19.3,19.95,t)
    dn=2-9*(ease(16.0,16.6,t)-ease(19.2,19.9,t)); sigh=ease(18.75,19.1,t)-ease(19.4,20,t)
    fr['P'].z-=.012*sigh; head_look(fr,yawk,dn+12*sigh,body=.38)
    # a hand up to push the cap back and scratch under it: "it looked better in the ad"
    k=ease(16.85,17.6,t)*(1-ease(18.75,19.6,t))
    if k>0:
        old=dict(fr['Q']); Wd=R.fk(fr); hq=fr['Q']['head']@rq['head'].inverted(); hp=Wd['head'].translation; rub=math.sin((t-17.5)*15)*.012*(ease(17.6,17.8,t)-ease(18.5,18.8,t))
        tgt=hp+hq@V((-.045+rub,-.165,.195)); cur=Wd['hand_r'].translation.copy(); mid=tgt
        d0=(Wd['middle_01_r'].translation-cur).normalized(); kn0=(Wd['pinky_01_r'].translation-Wd['index_01_r'].translation).normalized()
        arm_to(fr,'r',mid,rot(UZ,-4)@V((.25,-1,.05))); hand(fr,'r',hq@V((-.12,.97,-.02)),hq@V((-.97,-.12,-.1)),24+rub*900*.4,8); soft(fr,old,'r',k); follow(fr,['toolbox','hammer'])
    return fr
def hips(t):
    fr=place(stand(t),MARK,-4); k=ease(H+.55,H+1.2,t)*(1-ease(H+3.75,H+4.15,t)); 
    shake=11*math.sin((t-H-.25)*5.4)*ease(H+.15,H+.45,t)*(1-ease(H+1.35,H+1.8,t))
    br=ease(H+1.45,H+2.1,t)-ease(H+2.35,H+2.9,t)
    nod=13*(ease(H+3.05,H+3.25,t)-ease(H+3.3,H+3.6,t))
    # weight onto one leg while the hands are on the hips
    q=rot(UZ,-4); fr['P']+=q@V((0,-.028,-.006))*k; turn_all(fr,rot(q@UX,-2.5*k)); turn(fr,'spine_01',rot(q@UX,4.5*k)); turn(fr,'spine_02',rot(q@UY,-5*br-2*k)); turn(fr,'clavicle_l',rot(q@UX,4*br)); turn(fr,'clavicle_r',rot(q@UX,-4*br))
    head_look(fr,shake+6*k*(1-ease(H+1.8,H+2.3,t)),8*(1-ease(H+1.5,H+2.0,t))-5*br+nod,roll=-3*k,body=.12)
    for s in 'lr':
        old=dict(fr['Q']); W=R.fk(fr); pq=fr['Q']['pelvis']@rq['pelvis'].inverted(); g=SGN[s]; cur=W[f'hand_{s}'].translation.copy()
        tgt=W['pelvis'].translation+pq@V((-.035,g*.232,.115)); mid=tgt
        d0=(W[f'middle_01_{s}'].translation-cur).normalized(); kn0=(W[f'pinky_01_{s}'].translation-W[f'index_01_{s}'].translation).normalized()
        arm_to(fr,s,mid,pq@V((-.75,g*1.0,-.10))); hand(fr,s,pq@V((.80,-g*.42,-.42)),pq@V((-.35,g*.1,-.95)),24,6); soft(fr,old,s,k)
    follow(fr,['toolbox','hammer']); return fr
def carry(t):
    fr=travel(MARK,LEAVE,31.55,36.9,t,-4,YW2,YW2,0)
    q=rot(UZ,YW2); head_look(fr,-3,-3+2*math.sin(t*2),body=.1); turn_all_up=turn(fr,'spine_01',rot(q@UX,-2.5))
    k=ease(32.0,32.35,t)
    if k>0:
        old=dict(fr['Q']); W=R.fk(fr); S=W['upperarm_r'].translation; ph=((t-31.55)*2.0)
        sw=W['foot_l'].translation-W['foot_r'].translation; swing=.05*max(-1,min(1,(q.inverted()@sw).x/.6))
        tgt=S+q@V((.02+swing,-.115,-.485)); cur=W['hand_r'].translation.copy(); arm_to(fr,'r',tgt,q@V((-.9,-.4,0))); hand(fr,'r',q@V((.03+swing*.4,.05,-1)),q@V((-1,0,0)),72,40); soft(fr,old,'r',k)
        props(fr,q@rot(UY,-swing*160)@rot(UX,2))
    else: follow(fr,['toolbox','hammer'])
    return fr
def arrive(t):
    if t<13.75: return climb(t)
    if t<14: return blend(climb(t),looking(t),ease(13.72,14.02,t))
    if t<H-.01: return looking(t)
    if t<31.4: return hips(t)
    if t<31.8: return blend(hips(t),carry(t),ease(31.4,31.8,t))
    return carry(t)
# ------------------------------------------------------------------ the time-lapse loops, at a mark facing +x
def hammer(t,L=.5,hz=1.42,reach=.40):
    u=(t/L)%1; k=(math.cos(2*math.pi*u)*.5+.5)**.6; fr=idle(0); fr={'P':fr['P'].copy(),'Q':dict(fr['Q'])}; turn_all(fr,rot(UZ,12)); turn(fr,'spine_01',rot(UY,7-5*k)@rot(UZ,-14*k)); head_look(fr,-6,4 if hz<1.6 else -22,body=0)
    leg(fr,'l',V((.16,.14,ANK)),UX,0,rot(UZ,10)@UX); leg(fr,'r',V((-.16,-.13,ANK)),UX,0,rot(UZ,-14)@UX)
    S=R.fk(fr)['upperarm_r'].translation; hit=V((reach,-.10,hz)); back=V((.10,-.34,hz+.18)); w=hit.lerp(back,k); arm_to(fr,'r',w,(-.3,-1,-.6))
    d=blendv(V((.9,.45,.12)),V((-.0,.45,.9)),k); hand(fr,'r',d,V((0,.0,-1)) if False else (V((.45,-.9,0)).cross(d)*-1 if False else V((-.25,.35,-1))),74,45)
    # the hammer stands across the palm, away from the little finger
    kk=-(fr['Q']['hand_r']@rq['hand_r'].inverted()@K0['r']); dd=fr['Q']['hand_r']@rq['hand_r'].inverted()@D0['r']; M=Matrix((dd,kk.cross(dd),kk)).transposed(); props(fr,M.to_quaternion())
    arm_to(fr,'l',V((reach-.04,.16,hz-.04)),(-.3,1,-.6)); hand(fr,'l',V((.55,-.2,.8)),V((.1,.95,.15)),8,4); return fr
def ladder(t):
    fr=hammer(t,.5,1.72,.38); leg(fr,'l',V((.20,.12,ANK+.30)),UX,0); leg(fr,'r',V((.12,-.12,ANK)),UX,0); return fr
def pulling(t,L=.8):
    u=(t/L)%1; k=.5-.5*math.cos(2*math.pi*u); fr=idle(0); fr={'P':fr['P']+V((-.10-.10*k,0,-.20+.10*k)),'Q':dict(fr['Q'])}; turn_all(fr,rot(UY,20)); turn(fr,'spine_01',rot(UY,24-22*k)); head_look(fr,0,8,body=0)
    leg(fr,'l',V((.18,.16,ANK)),UX,0,rot(UZ,8)@UX); leg(fr,'r',V((-.14,-.15,ANK)),UX,0,rot(UZ,-12)@UX)
    for s in 'lr': arm_to(fr,s,V((.50-.16*k,SGN[s]*.06,.55+.28*k)),(-.5,SGN[s]*1,-.2)); hand(fr,s,V((.5,-SGN[s]*.2,-.85)),V((-.6,SGN[s]*.5,-.4)),70,40)
    follow(fr,['toolbox','hammer']); return fr
def cheer(t,L=.6):
    u=(t/L)%1; k=abs(math.sin(math.pi*u)); fr=idle(0); fr={'P':fr['P']+V((0,0,.10*k-.05*(1-k))),'Q':dict(fr['Q'])}; turn(fr,'spine_02',rot(UY,-8)); head_look(fr,0,-14,body=0)
    for s in 'lr':
        leg(fr,s,V((0,SGN[s]*.13,ANK+.07*k)),UX,-22*k); S=R.fk(fr)[f'upperarm_{s}'].translation; arm_to(fr,s,S+V((.02,SGN[s]*(.22+.04*k),.40+.06*k)),(-.3,SGN[s]*1,-.1)); hand(fr,s,V((0,SGN[s]*.2,1)),V((.1,-SGN[s]*1,.1)) if False else V((-1,0,0)),74,40)
    follow(fr,['toolbox','hammer']); return fr
def lock(frames,t0):
    """Plants each foot while the walk has it on the ground, so nobody skates."""
    n=len(frames); W=[{s:(R.fk(f)[f'foot_{s}'].translation.copy(),f['Q'][f'foot_{s}'].copy()) for s in 'lr'} for f in frames]
    out=[dict() for _ in frames]
    for s in 'lr':
        p=[w[s][0] for w in W]; sp=[(p[min(i+1,n-1)]-p[max(i-1,0)]).xy.length/((min(i+1,n-1)-max(i-1,0))/FPS) for i in range(n)]
        dn=[p[i].z<ANK+.045 and sp[i]<.55 for i in range(n)]; i=0
        while i<n:
            if not dn[i]: i+=1; continue
            j=i
            while j+1<n and dn[j+1]: j+=1
            if j-i>=3:
                m=sum((p[k] for k in range(i,j+1)),V())/(j-i+1)
                for k in range(max(0,i-5),min(n,j+6)):
                    w=1 if i<=k<=j else 1-(i-k if k<i else k-j)/6.; w=w*w*(3-2*w); q=p[k].copy(); q.x+=(m.x-q.x)*w; q.y+=(m.y-q.y)*w
                    if s in out[k]: 
                        o,ow=out[k][s]
                        if ow>=w: continue
                    out[k][s]=(q,w)
            i=j+1
    slide=0
    for f,o in zip(frames,out):
        for s,(q,w) in o.items():
            S=R.fk(f); kn=S[f'calf_{s}'].translation; a=S[f'thigh_{s}'].translation; e=S[f'foot_{s}'].translation; pole=(kn-(a+e)/2); 
            fw=f['Q']['pelvis']@rq['pelvis'].inverted()@UX; pole=(pole*6+fw).normalized(); fq,bq=f['Q'][f'foot_{s}'].copy(),f['Q'][f'ball_{s}'].copy()
            S0,K,F0=hd(f'thigh_{s}'),hd(f'calf_{s}'),hd(f'foot_{s}'); n0=((K+UX*.05)-S0).cross(F0-(K+UX*.05)).normalized(); chain(f,f'thigh_{s}',f'calf_{s}',f'foot_{s}',q,pole,n0,.999); f['Q'][f'foot_{s}'],f['Q'][f'ball_{s}']=fq,bq
    return frames
def bake(name,fn,t0,t1,dolock=False):
    global NOW
    n=round((t1-t0)*FPS); fr=[]
    for i in range(n+1): NOW=t0+i/FPS; fr.append(fn(NOW))
    if dolock:
        a=round((13.95-t0)*FPS); fr[a:]=lock(fr[a:],0)
    act=bpy.data.actions.new(name); act.use_fake_user=True; R.key(act,fr); print(name,n+1,'frames'); return fr
if __name__=='__main__':
    A={}
    A['A_Drive']=bake('A_Drive',drive,0,10.4); A['A_Arrive']=bake('A_Arrive',arrive,10.4,36.2,True)
    bake('A_Hammer',hammer,0,.5); bake('A_Ladder',ladder,0,.5); bake('A_Pull',pulling,0,.8); bake('A_Cheer',cheer,0,.6)
    print('out of reach:',MISS[::4][:40],len(MISS))
    # check: how far do planted feet slide, and how low do they go?
    fr=A['A_Arrive']; low=min(R.fk(f)[f'foot_{s}'].translation.z for f in fr for s in 'lr'); sl=0
    for s in 'lr':
        p=[R.fk(f)[f'foot_{s}'].translation.copy() for f in fr]
        for i in range(110,len(p)-1):
            if p[i].z<ANK+.02 and p[i+1].z<ANK+.02: sl=max(sl,(p[i+1]-p[i]).xy.length*FPS)
    jump=max(((lambda a,i,n:(min(a,2*math.pi-a),i,n))(fr[i+1]['Q'][n].rotation_difference(fr[i]['Q'][n]).angle,i,n) for i in range(len(fr)-1) for n in R.order if n not in('toolbox','hammer') and '_0' not in n))
    print('lowest ankle',round(low,3),'rest',round(ANK,3),'worst planted slide m/s',round(sl,2),'fastest joint',round(math.degrees(jump[0])),'deg in a frame at',round(10.4+jump[1]/30,2),jump[2])
    for o in made:
        try: bpy.data.objects.remove(o)
        except Exception: pass
    for a in list(bpy.data.actions):
        if a.name not in('A_Drive','A_Arrive','A_Hammer','A_Ladder','A_Pull','A_Cheer'): bpy.data.actions.remove(a)
    arm.animation_data.action=bpy.data.actions['A_Arrive']; bpy.context.scene.render.fps=30
    bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner.blend')
