"""The owner's whole performance, on the set's own clock. Metres, x forward, y LEFT (Unreal's y is the negative).
A_Drive is in the pickup's space, A_Arrive in the set's space (0 s = 10.4 s on the clock), the rest are loops at a mark."""
import sys; sys.path[:0]=['/tmp/own','/home/claude/art/scripts/phase2']
import bpy, math, numpy as np
from mathutils import Matrix, Vector, Quaternion
import rig as RG, face
bpy.ops.wm.open_mainfile(filepath='/tmp/own/tk/owner_rig2.blend')
arm=bpy.data.objects['Armature']; face.add_smile(arm); keep=set(bpy.data.objects)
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
TOGETHER=1.0
FN=['index','middle','ring','pinky']
def hand(fr,s,dr,knuck,curl=20,thumb=10):
    """Fingers point along dr, knuck runs from index to little finger. curl in degrees a joint."""
    q=(basis(V(dr),V(knuck))@basis(D0[s],K0[s]).inverted()).to_quaternion(); fr['Q'][f'hand_{s}']=q@rq[f'hand_{s}']
    k=(q@K0[s]); d=q@D0[s]; sg=-1 if s=='r' else 1
    nrm=d.cross(k).normalized()
    for f in FN+['thumb']:
        for j in(1,2,3):
            b=f'{f}_0{j}_{s}'; base=fr['Q'][R.parent[b]]@R.rel[b].to_quaternion()
            if j==1 and f!='thumb':
                v=(base@UY); v=v-nrm*v.dot(nrm); an=math.atan2(nrm.dot(v.cross(d)),v.dot(d)); base=Quaternion(nrm,an*TOGETHER)@base
            if f=='thumb' and thumb>20:
                # closing round something: the thumb folds up over the fingers
                u=min(1,(thumb-20)/22); pn=(d.cross(k) if s=='r' else k.cross(d)); to=((d*.75+pn*.6+k*.05) if j==1 else (d*.40+k*.85+pn*.12) if j==2 else (k*.95-d*.15-pn*.1)).normalized()
                qd=(base@UY).rotation_difference(to); fr['Q'][b]=Quaternion().slerp(qd,u)@base; continue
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
def wrist(fr,s):
    """Degrees the hand is rolled about the forearm, and bent at the wrist, away from its rest."""
    L=fr['Q'][f'lowerarm_{s}']; n=L@R.rel[f'hand_{s}'].to_quaternion(); d=fr['Q'][f'hand_{s}']@n.inverted()
    if d.w<0: d=-d
    a=(L@UY).normalized(); tw=2*math.atan2(V((d.x,d.y,d.z)).dot(a),d.w); tw=(tw+math.pi)%(2*math.pi)-math.pi; sw=d@Quaternion(a,tw).inverted(); sa=sw.angle
    return math.degrees(tw),math.degrees(min(sa,2*math.pi-sa)),a
LIM_ROLL,LIM_BEND=70,42
RAW=[]
def settle(fr,s,lim=LIM_BEND):
    """Keeps a wrist inside what a person can do: the roll is shared with the forearm, the rest is given up."""
    roll,bend,a=wrist(fr,s); RAW.append((round(NOW,2),s,round(roll),round(bend))); r=max(-LIM_ROLL,min(LIM_ROLL,roll)); L,H=f'lowerarm_{s}',f'hand_{s}'
    old=fr['Q'][H].copy(); n=fr['Q'][L]@R.rel[H].to_quaternion(); d=old@n.inverted()
    if d.w<0: d=-d
    sw=d@Quaternion(a,math.radians(roll)).inverted(); sw=sw if sw.w>=0 else -sw
    if bend>lim: sw=Quaternion().slerp(sw,lim/bend)
    new=sw@Quaternion(a,math.radians(r))@n; fix=new@old.inverted()
    for b in ARM[s][2:]: fr['Q'][b]=fix@fr['Q'][b]
    if s=='r': 
        for b in('toolbox','hammer'): fr['Q'][b]=fix@fr['Q'][b]
    fr['Q'][L]=Quaternion(a,math.radians(r*.5))@fr['Q'][L]; return roll,bend
def grip(d,p,s): 
    """Knuckle line for fingers along d with the palm facing p."""
    d,p=V(d).normalized(),V(p).normalized(); return p.cross(d) if s=='r' else d.cross(p)
def hq_of(fr,s): return fr['Q'][f'hand_{s}']@rq[f'hand_{s}'].inverted()
def put(fr,s,w,pole,d,p,curl=26,thumb=10,lim=LIM_BEND):
    """Wrist at w, fingers along d, palm facing p, everything inside what a wrist can do."""
    arm_to(fr,s,w,pole); d,p=V(d),V(p); hand(fr,s,d,grip(d,p,s),curl,thumb); return settle(fr,s,lim)
def slerpv(a,b,k): return (a.normalized()*(1-k)+b.normalized()*k).normalized()
def path(fr,s,ks,t,q,o,lim=LIM_BEND):
    """An arm through keys (time, wrist, elbow pole, fingers, palm, curl), all in the frame q about the point o."""
    g=lambda i:keys([(k[0],k[i]) for k in ks],t); put(fr,s,o+q@g(1),q@g(2),q@g(3).normalized(),q@g(4).normalized(),keys([(k[0],k[5]) for k in ks],t),10+36*ease(50,74,keys([(k[0],k[5]) for k in ks],t)),lim)
def loose(fr,s,q,k=1,swing=0,out=.085):
    """An arm that simply hangs: wrist by the thigh, palm in, fingers half curled."""
    if k<=0: return
    old=dict(fr['Q']); S=R.fk(fr)[f'upperarm_{s}'].translation; g=SGN[s]; a=math.radians(swing)
    put(fr,s,S+q@V((.05+.50*math.sin(a),g*out,-.505*math.cos(a)+(.03 if a>0 else 0))),q@V((-.9,g*.35,-.1)),q@V((.22+.6*math.sin(a),-g*.08,-1)),q@V((.12,-g,0)),30,14); soft(fr,old,s,k)
def breathe(fr,q,t,k=1):
    """Chest and shoulders rise and fall, a little after each other."""
    b=math.sin(t*1.75)*k; c=math.sin(t*1.75-.5)*k; turn(fr,'spine_02',rot(q@UY,-.9*b)); turn(fr,'spine_03',rot(q@UY,-1.1*b)); turn(fr,'neck_01',rot(q@UY,1.4*b))
    for s in 'lr': turn(fr,f'clavicle_{s}',rot(q@UX,SGN[s]*1.6*c))
def shrug(fr,q,up):
    for s in 'lr': turn(fr,f'clavicle_{s}',rot(q@UX,SGN[s]*up))
def weight(fr,q,at,side,feet,sink=.012):
    """Weight over one leg (-1 right .. 1 left): hips slide and tilt, the shoulders tilt back, feet stay put."""
    fr['P']+=q@V((0,.042*side,-sink*abs(side))); turn_all(fr,rot(q@UX,-2.6*side)); turn(fr,'spine_01',rot(q@UX,2.4*side)); turn(fr,'spine_03',rot(q@UX,2.6*side)); turn(fr,'neck_01',rot(q@UX,-1.6*side))
    for s in 'lr': p,h=feet[s]; leg(fr,s,V(at)+q@V((p[0],p[1],ANK+(p[2] if len(p)>2 else 0))),q@rot(UZ,h*.7)@UX,0,q@rot(UZ,h)@UX,.10)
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
    arm_to(fr,s,c-dr*.085+nrm*.02+out*.01,(-.2,SGN[s]*.8,-1)); hand(fr,s,dr,kn,52,25); settle(fr,s)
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
SILL=1.235
def door(t): return 58*ease(10.9,11.6,t)*(1-lin(13.4,13.9,t)**1.8)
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
    C=CAR; yaw=keys([(11.15,0),(11.75,62),(12.15,88),(13.0,86),(13.42,8),(13.74,-20),(14.02,0)],t)
    P=keys([(11.1,SEAT),(11.6,(-.13,.52,.935)),(11.95,(-.05,.74,.92)),(12.2,(-.01,.93,.83)),(12.42,(.015,1.04,.765)),(12.78,(.03,1.18,.90)),(13.02,(.0,1.30,PZ-.01)),(13.36,(-.27,1.76,PZ-.02)),(13.74,(-.31,1.66,PZ-.035)),(14.02,(-.46,1.755,PZ-.01))],t)
    lean=keys([(11.0,-9),(11.6,2),(12.0,14),(12.35,34),(12.75,17),(13.05,3),(13.4,2),(13.74,10),(14.02,1)],t)
    s=seated(t); base=idle(max(0,(t-12.6)*FPS)); up=ease(11.4,12.9,t)
    fr={'P':P+C,'Q':dict(blend({'P':V(),'Q':seatedQ},{'P':V(),'Q':base['Q']},up)['Q'])}
    turn_all(fr,rot(UY,lean-(-9*(1-up))) ); turn_all(fr,rot(UZ,yaw))
    f=rot(UZ,yaw)@UX; side=rot(UZ,yaw)@UY
    head_look(fr,keys([(10.4,-8),(10.8,22),(11.4,30),(12.2,6),(13.0,-12),(13.35,24),(13.8,18),(14,4)],t),-lean*.55+keys([(10.4,2),(11.4,10),(12.1,20),(12.9,4),(13.6,8),(14,0)],t),body=.15)
    # boots: over the sill, down, up, then three steps back out of the door's way
    gl,gr=V((-.08,1.27,ANK)),V((.15,1.25,ANK)); el,er=B0-C+V((.10,.20,ANK)),B0-C+V((-.24,-.15,ANK))
    if t<12.16: L=keys([(11.2,(.42,.58,.645)),(11.45,(.36,.74,.80)),(11.75,(.10,1.02,.66)),(12.15,gl)],t); tl=keys([(11.2,12),(11.7,18),(12.12,4)],t)
    else: L,tl=step([(0,0,gl),(13.2,13.44,el)],t); tl*=-14
    if t<12.45: Rf=keys([(11.45,(.47,.29,.66)),(11.72,(.44,.62,.82)),(12.1,(.25,1.00,.62)),(12.44,gr)],t); tr=keys([(11.45,22),(12.1,16),(12.42,3)],t)
    else: Rf,tr=step([(0,0,gr),(13.0,13.24,(-.26,1.47,ANK)),(13.4,13.6,er)],t); tr*=-14
    heel=ease(12.2,12.5,t)-ease(12.75,13,t)
    fy=lambda a: rot(UZ,a)@UX
    leg(fr,'l',L+C,(f+side*.12).normalized(),tl,fy(keys([(11.3,0),(11.9,92),(13.2,88),(13.44,14)],t)),.2); leg(fr,'r',Rf+C,(f-side*.12).normalized(),tr,fy(keys([(11.5,0),(12.25,84),(13.0,82),(13.24,40),(13.4,34),(13.6,-8)],t)),.2)
    W=R.fk(fr); sh={x:W[f'upperarm_{x}'].translation for x in 'lr'}
    hang={x:sh[x]+rot(UZ,yaw)@V((.05,SGN[x]*.10,-.49)) for x in 'lr'}
    # left hand: gives the door a shove, then goes back to the seat's edge and takes the weight; right hand: off the wheel, holds the door by its hinge
    q=rot(UZ,yaw); dq=rot(UZ,-door(t)); SL,SR=sh['l']-C,sh['r']-C; hl=SL+q@V((.05,.085,-.505)); hr=SR+q@V((.05,-.085,-.505))
    push=edge(t,1.10,.42)-C-dq@UY*.10; wl=wheel(math.radians(62))-V((.03,0,.06)); seat=V((-.30,.60,.99))
    k0=ease(10.5,10.84,t); k1=ease(11.08,11.5,t); k2=ease(12.15,12.6,t); lt=wl.lerp(push,k0).lerp(seat,k1).lerp(hl,k2)+V((0,.0,.08))*math.sin(math.pi*k1)+q@V((-.02,.09,.02))*math.sin(math.pi*k2)
    ld=slerpv(slerpv(slerpv(V((.55,0,.8)),V((.35,.35,.85)),k0),q@V((-.15,.35,-.85)),k1),q@V((.22,-.08,-1)),k2); lp=slerpv(slerpv(slerpv(V((.6,-.2,-.5)),dq@UY,k0),q@V((-.5,-.3,-.5)),k1),q@V((.12,-1,0)),k2); lp=lp-ld*lp.dot(ld)
    put(fr,'l',lt+C,slerpv(slerpv(V((-.3,.7,-1)),q@V((-.7,.7,.1)),k1),q@V((-.9,.35,-.1)),k2),ld,lp,24,14)
    wr=wheel(math.radians(-62))-V((.03,0,.06)); hold=edge(t,SILL+.035,.80)-C-dq@UY*.075; k1=ease(11.42,11.85,t); k2=ease(12.72,13.08,t); rw=wr.lerp(hold,k1).lerp(hr,k2)+q@V((.10,-.02,.03))*math.sin(math.pi*k2)
    rd=slerpv(slerpv(V((.55,0,.8)),(dq@V((-.15,1,.05))),k1),q@V((.22,.08,-1)),k2); rp=slerpv(slerpv(V((.6,.2,-.5)),dq@V((.0,.05,-1)),k1),q@V((.12,1,0)),k2); rp=rp-rd*rp.dot(rd)
    put(fr,'r',rw+C,slerpv(slerpv(V((-.3,-.7,-1)),q@V((-.2,-.8,-.7)),k1),q@V((-.9,-.35,-.1)),k2),rd,rp,34,14)
    sv=ease(13.1,13.36,t)*(1-ease(13.80,14.1,t))
    if sv>0:
        old=dict(fr['Q']); n=dq@UY; w=edge(min(t,13.80),1.24,.26)+n*.11; back=q@V((-.05,-.05,-.04))*ease(13.86,14.1,t)
        put(fr,'r',w+back,q@V((-.5,-.5,-1)),-n+dq@V((.25,0,.12)),V((0,0,-1)),34,12); soft(fr,old,'r',sv)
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
    fr=place(fr,pos,yaw); q=rot(UZ,yaw); g=2*math.pi*ph/N
    for sd in 'lr':
        ft=R.fk(fr); sw=(q.inverted()@(ft['foot_l'].translation-ft['foot_r'].translation)).x; loose(fr,sd,q,1,max(-24,min(24,-SGN[sd]*sw*38))*mv,.085)
    fr['mv']=mv; return fr
YW1=math.degrees(math.atan2((MARK-B0).y,(MARK-B0).x)); YW2=math.degrees(math.atan2((LEAVE-MARK).y,(LEAVE-MARK).x))
W0=32.4; H=27.6
def relax(fr,yaw):
    return fr
FEET0={'l':((.131,.233),10),'r':((-.277,-.17),-14)}
QM=rot(UZ,-4)
def feet_at(t):
    """Where the boots are while standing: they stop, then the left one closes up and the weight goes to the right leg."""
    a={}
    for s,t0,t1,p1,h1 in(('r',16.62,16.88,(-.03,-.115,0),-10),('l',16.92,17.16,(.05,.105,0),14)):
        k=ease(t0,t1,t); a[s]=(V((*FEET0[s][0],0)).lerp(V(p1),k)+UZ*.055*math.sin(math.pi*lin(t0,t1,t)),FEET0[s][1]+(h1-FEET0[s][1])*k)
    return a
def standing(t):
    fr=place(idle(0),MARK,-4); k=ease(15.55,15.9,t); f=feet_at(t)
    side=-(.9*ease(17.0,17.5,t)-1.7*ease(21.5,22.6,t)); fr['P']+=V((0,0,.014)); return fr,f,side
def looking(t):
    b=ease(15.55,15.95,t); fr=None
    if b<1:
        fr=travel(B0,MARK,13.95,15.75,t,2,-4,YW1,8); qq=rot(UZ,YW1); S=R.fk(fr)['upperarm_r'].translation; turn(fr,'spine_01',rot(qq@UX,-3)); S=R.fk(fr)['upperarm_r'].translation; up_=1-ease(14.05,14.6,t); turn(fr,'spine_01',rot(qq@UX,9*up_)); turn(fr,'spine_03',rot(UZ,-14*up_)); head_look(fr,-34*up_,14*up_,body=.1); S=R.fk(fr)['upperarm_r'].translation; put(fr,'r',S+qq@V((.02,-.20,-.485)).lerp(V((-.02,-.30,-.30)),up_),qq@V((-.9,-.4,0)),qq@V((.03,.05,-1)),qq@V((0,1,0)),72,40)
    yawk=26*ease(16.35,16.8,t)-52*ease(17.9,18.9,t)+22*ease(19.4,20,t); up=ease(16.4,16.85,t)-ease(19.3,20,t); dn=ease(15.62,16.05,t)*(1-ease(16.22,16.66,t))
    if b>0:
        g,f,side=standing(t); q=QM; weight(g,q,MARK,side,f)
        breathe(g,q,t); sg=ease(16.6,16.85,t)-1.7*ease(16.9,17.3,t)+.7*ease(19.2,19.9,t)      # a breath in, and the shoulders drop
        shrug(g,q,5*sg); turn(g,'spine_01',rot(q@UY,-2.5*sg)); turn(g,'spine_03',rot(q@UY,-2*sg)); turn(g,'spine_02',rot(UZ,yawk*.12))
        sc_=ease(17.25,17.6,t)-ease(18.95,19.3,t); turn(g,'spine_01',rot(q@UX,2.5*sc_)); turn(g,'spine_03',rot(q@UX,-3.5*sc_)@rot(UZ,-4*sc_)); turn(g,'clavicle_r',rot(q@UX,-9*sc_)); turn(g,'clavicle_l',rot(q@UX,-3*sc_))
        for s in 'lr': loose(g,s,q,1,2.5*math.sin(t*1.3+SGN[s])+(5*sc_ if s=='l' else 0))
        if dn>0 or t<16.3:
            # down with the box: knees and hips fold, the free hand rides the knee
            g['P']+=q@V((-.05,-.05,-.36))*dn; turn_all(g,rot(q@UY,30*dn)); turn(g,'spine_01',rot(q@UY,16*dn)@rot(q@UX,8*dn))
            for s in 'lr': p,h=f[s]; leg(g,s,MARK+q@V((p[0],p[1],ANK+p[2])),q@rot(UZ,h)@UX,0,q@rot(UZ,h)@UX,.2)
            S=R.fk(g); w=S['upperarm_r'].translation+q@V((.02,-.20,-.485)); put(g,'r',w.lerp(MARK+q@BOX,dn),q@V((-.9,-.4,0)),q@V((.03,.05,-1)),q@V((0,1,0)),72*(1-ease(16.18,16.3,t))+20*ease(16.18,16.3,t),40)
            put(g,'l',(S['upperarm_l'].translation+q@V((.05,.10,-.50))).lerp(MARK+q@V((.30,.15,.60)),dn),q@V((-.6,.8,-.2)),q@V((.7,-.1,-.7)),q@V((-.3,-.5,-1)),30,14)
        fr=blend(fr,g,b) if fr else g
    sc=ease(17.4,17.75,t)-ease(19.04,19.36,t); rubk=ease(17.75,17.87,t)-ease(18.75,18.91,t); rub=math.sin((t-17.75)*2*math.pi*2.4)*rubk
    head_look(fr,yawk,2-10*up+7*sc+.9*rub,roll=10*sc+2.2*rub,body=.38)
    # a hand up to the back of the cap: out and up in one arc, palm on it, three rubs, and down again
    if 16.97<t<19.9:
        old=dict(fr['Q']); W=R.fk(fr); h=fr['Q']['head']@rq['head'].inverted(); hp=W['head'].translation; S=W['upperarm_r'].translation; q=QM; I=q.inverted()
        w,dd,pp,curls=WRAP; loc=lambda x:I@(x-S); on=loc(hp+h@(w+V((.016,.0,.010))*rub)); d1=I@h@dd; p1=I@h@pp; hg=V((.05,-.085,-.505)); hd_,hp_=V((.22,.08,-1)),V((.12,1,0)); P0,P1=V((-.9,-.35,-.1)),V((.55,-1,-.30))
        off=on-p1*.05+I@h@V((.02,-.02,.0))
        ks=[(16.97,hg,P0,hd_,hp_,30),(17.17,(.27,-.05,-.30),(-.35,-.6,-.9),(.75,.25,-.1),(-.1,.9,.1),28),(17.38,(.26,-.09,.02),(.1,-.7,-.9),(.15,.25,.95),(-.5,.8,.1),24),(17.60,off,P1,d1,p1,16),(17.74,on,P1,d1,p1,20),
            (18.88,on,P1,d1,p1,20),(18.99,on-p1*.055+V((.01,-.02,.0)),P1,d1,p1,20),(19.12,on-p1*.09+V((.07,-.08,.02)),(.35,-.8,-.9),(.05,.35,.9),(-.5,.8,-.1),22),(19.31,(.27,-.09,-.06),(-.15,-.45,-1),(.5,.2,.75),(-.3,.9,-.1),26),(19.58,(.20,-.10,-.38),(-.65,-.45,-.7),(.7,.05,-.55),(.0,1,0),32),(19.9,hg,P0,hd_,hp_,30)]
        path(fr,'r',ks,t,q,S); k=sc*ease(17.55,17.74,t)*(1-ease(18.88,19.0,t)); 
        if k>0: wrapfingers(fr,curls,k)
        soft(fr,old,'r',min(ease(16.97,17.13,t),1-ease(19.7,19.9,t)))
    follow(fr,['toolbox','hammer'])
    if t<16.35: hq_=rot(UZ,YW1+(-4-YW1)*b); props(fr,hq_@rot(UX,1))
    return fr
from mathutils.bvhtree import BVHTree
def headshape():
    vs=[]; ps=[]; o0=hd('head')
    for n in('Owner_hat','Owner_scalp','Owner_hair'):
        o=bpy.data.objects.get(n)
        if o: b=len(vs); vs+=[o.matrix_world@v.co-o0 for v in o.data.vertices]; ps+=[[b+i for i in p.vertices] for p in o.data.polygons]
    return BVHTree.FromPolygons(vs,ps),V((-.015,0,.11))
def wrapfingers(fr,curls,k):
    for f,c in curls.items():
        kn=hq_of(fr,'r')@K0['r']
        for j in(1,2,3):
            b=f'{f}_0{j}_r'; o=fr['Q'][b]; fr['Q'][b]=o.slerp(rot(kn,-(c-20))@o if j==1 else fr['Q'][f'{f}_0{j-1}_r']@R.rel[b].to_quaternion() if False else rot(kn,-(c-20)*(1+(j-1)*.9))@o,k)
def fit():
    """Finds where the wrist and fingers go so the palm lies on the back corner of the cap."""
    tree,c=headshape(); best=None
    def dist(x):
        p,n,_,d=tree.find_nearest(x); return d if (x-c).length>(p-c).length else -d
    for d0 in((-.45,.80,.25),(-.5,.7,.4),(-.3,.85,.35),(-.6,.7,.15),(-.2,.8,.5)):
        for a in((-.10,-.10,.02),(-.07,-.12,.05),(-.12,-.07,.04),(-.05,-.12,.08)):
            d=V(d0).normalized(); out=V(a).normalized(); p=-(out-d*out.dot(d)).normalized(); w=c+out*.25-d*.07
            fr=R.rest_frame()
            for n in R.order: fr['Q'][n]=rq[n].copy()
            hand(fr,'r',d,grip(d,p,'r'),20,10); W=R.fk(fr); o=W['hand_r'].translation; J=[(W[f'{f}_0{j}_r'].translation-o,j) for f in FN for j in(1,2)]+[(V((0,0,0)),0)]
            s_=0
            for _ in range(60):
                m=min(dist(w+p*s_+j)-(.016 if i else .024) for j,i in J)
                if m<.0005: break
                s_+=m*.8
            gap=sum(max(0,dist(w+p*s_+j)-.02) for j,i in J)
            if best is None or gap<best[0]: best=(gap,w+p*s_,d,p,J)
    gap,w,d,p,J=best; curls={}
    for f in FN:
        o=(9,20)
        for cu in range(-5,60,3):
            fr=R.rest_frame()
            for n in R.order: fr['Q'][n]=rq[n].copy()
            hand(fr,'r',d,grip(d,p,'r'),20,10); wrapfingers(fr,{f:cu},1); W=R.fk(fr); O=W['hand_r'].translation; b=f'{f}_03_r'; tip=W[b].translation+fr['Q'][b]@UY*.022; e=abs(dist(w+tip-O)-.011)+abs(min(0,dist(w+W[b].translation-O)-.009))*2
            if e<o[0]: o=(e,cu)
        curls[f]=o[1]
    print('cap grip: gap',round(gap,3),'wrist',[round(x,3) for x in w],'fingers',d[:],'curl',curls); return w,d,p,curls
WRAP=fit()
TOG0=TOGETHER
def hips(t):
    global TOGETHER
    fr,f,side=standing(t); q=QM; k=1-ease(H+2.4,H+2.85,t); pu=lambda a,w:math.exp(-((t-a)/w)**2)
    side=.95-1.5*ease(H+.95,H+1.7,t)+.55*ease(H+2.5,H+3.0,t); weight(fr,q,MARK,side,f); breathe(fr,q,t)
    br=ease(H+1.15,H+1.7,t)-ease(H+1.85,H+2.3,t); nod=9*(ease(H+2.3,H+2.46,t)-ease(H+2.52,H+2.8,t))+10*(ease(H+3.62,H+3.78,t)-ease(H+3.84,H+4.1,t)); end=ease(H+4.4,H+4.8,t); hit=pu(H+3.28,.055); pre=pu(H+3.08,.10)
    lk=lambda x:20*(1-ease(H+.25,H+.6,x))-34*(ease(H+.35,H+.75,x)-ease(H+1.0,H+1.45,x)); yawk=lk(t); yc=lk(t-.13)
    st=math.sin((t-(H+3.62))*2*math.pi*3.4)*(ease(H+3.62,H+3.75,t)-ease(H+4.3,H+4.45,t))
    turn(fr,'spine_01',rot(q@UY,-4*br-2*k+3*hit-4*pre+10*end)@rot(UZ,yc*.10)); turn(fr,'spine_02',rot(UZ,yc*.12+3*st)); turn(fr,'spine_03',rot(q@UY,-4*br-3*pre+3*hit)@rot(UZ,yc*.12)); shrug(fr,q,8*br-1.5+5*hit)
    turn(fr,'clavicle_l',rot(q@UX,-3*k)); head_look(fr,yawk*.62,3-7*br+nod+5*hit+12*end-2*ease(H+1.7,H+2.0,t)*(1-end),roll=-4*side*k,body=.0)
    W=R.fk(fr); pq=fr['Q']['pelvis']@rq['pelvis'].inverted(); PP=W['pelvis'].translation; I=q.inverted()
    for s in 'lr':
        g=SGN[s]; lag=0 if s=='r' else .05; S=W[f'upperarm_{s}'].translation; ph=t-lag
        if s=='l':
            hip=I@(PP+pq@V((HIPW[0],g*HIPW[1],HIPW[2]))-S); hf=(I@pq@V((HIPD[0],g*HIPD[1],HIPD[2]))).normalized(); hpalm=I@pq@V((HIPP[0],-g*1,HIPP[2])); hpalm=(hpalm-hf*hpalm.dot(hf)).normalized(); start=(H+2.4,hip,(-.75,g,-.05),hf,hpalm,24)
        else: start=(H+2.4,(.05+.01*math.sin(t*1.3),g*.085,-.505),(-.9,g*.35,-.1),(.22,-g*.08,-1),(.12,-g,0),32)
        cen=I@(W['spine_03'].translation+q@V((.35,-.035,.03))-S); meet=lambda y,x=0,z=0:cen+V((x,g*y,z))
        # palms flat together with one hand turned across the other, so fingers lie over the back of it and never between
        cd=V((.80,-g*.02,.60)) if s=='r' else V((.76,-g*.02,.65)); cp=V((0,-g,0)); ce=(-.3,g*1,-.6); w1=meet(PALM); sl=V((.034,0,.028))*(st if s=='r' else -st)
        ks=[start,(H+2.78,meet(.20,-.05,-.14),ce,(.75,-g*.15,.4),(0,-g,.1),26),(H+3.14,meet(.27,-.02,.02),ce,cd,cp,12),(H+3.25,w1,ce,cd,cp,1),(H+3.36,meet(PALM+.022),ce,cd,cp,1),(H+3.5,w1+sl,ce,cd,cp,1),(H+4.35,w1+sl,ce,cd,cp,2),(H+4.62,meet(.17,-.06,-.22),(-.6,g*.7,-.5),(.6,-g*.1,-.6),cp,28),(H+4.95,(.08,g*.085,-.49),(-.9,g*.35,-.1),(.22,-g*.08,-1),(.12,-g,0),30)]
        TOGETHER=1.0 if H+3.0<t<H+4.55 else TOG0
        path(fr,s,ks,ph,q,S,LIM_BEND+30*(ease(H+2.85,H+3.1,ph)-ease(H+4.35,H+4.6,ph)))
    TOGETHER=TOG0; follow(fr,['toolbox','hammer']); return fr
PALM=.027
HIP=None; HIPW=(-.02,.215,.13); HIPD=(.62,-.35,-.62); HIPP=(0,0,-.1)
BOX=V((.10,-.42,.40))   # wrist when the box stands on the ground, from the mark in the walk's heading
def lift(t):
    """Down on the front knee's side with a straight back, hand closed on the handle, and up with the legs."""
    k=1-ease(W0+.10,W0+.72,t); q=rot(UZ,YW2); fr=place(idle(0),MARK,YW2); fr['P']+=q@V((-.05*k,-.05*k,-.36*k)); turn_all(fr,rot(q@UY,30*k)); turn(fr,'spine_01',rot(q@UY,16*k)@rot(q@UX,8*k-4*(1-k))); turn(fr,'spine_03',rot(q@UX,-3*(1-k)))
    for s,p,h in(('l',(.131,.233),10),('r',(-.277,-.17),-14)): leg(fr,s,MARK+q@V((*p,ANK)),q@rot(UZ,h)@UX,0,q@rot(UZ,h)@UX,.2)
    head_look(fr,4*k,-22*k-2,body=.1); S=R.fk(fr)['upperarm_r'].translation; up=S+q@V((.02,-.10,-.505)); w=(MARK+q@BOX).lerp(up,ease(W0+.20,W0+.76,t))
    put(fr,'r',w,q@V((-.9,-.4,0)),q@V((.03,.05,-1)),q@V((0,1,0)),72,40)
    SL=R.fk(fr)['upperarm_l'].translation; knee=MARK+q@V((.30,.13,.62)); put(fr,'l',knee.lerp(SL+q@V((.05,.10,-.50)),ease(W0+.35,W0+.8,t)),q@V((-.6,.8,-.2)),q@V((.7,-.1,-.7)),q@V((-.3,-.5,-1)),30,14)
    props(fr,q@rot(UX,1)); return fr
def carry(t):
    if t<W0+.92: return blend(lift(t),carried(t),ease(W0+.72,W0+.92,t))
    return carried(t)
def carried(t):
    fr=travel(MARK,LEAVE,W0+.9,W0+5.4,t,YW2,YW2,YW2,4); q=rot(UZ,YW2); W=R.fk(fr); sw=(q.inverted()@(W['foot_l'].translation-W['foot_r'].translation)).x/.6
    # leaning away from the load: hips under it, shoulders the other way, right shoulder pulled down
    g_=max(-1,min(1,sw)); fr['P']+=q@V((0,-.018*math.cos(math.pi*.5*g_)*0,-.012*abs(g_))); turn_all(fr,rot(q@UX,-1.5)); turn(fr,'pelvis' if False else 'spine_01',rot(q@UX,-4.5)@rot(UZ,-5*g_)); turn(fr,'spine_03',rot(UZ,9*g_)@rot(q@UX,-1.5)); turn(fr,'clavicle_r',rot(q@UX,4)); head_look(fr,-3+2*math.sin(t*1.6),-3+2*math.sin(t*2),roll=3,body=.1)
    S=R.fk(fr)['upperarm_r'].translation; swing=.018*max(-1,min(1,sw)); put(fr,'r',S+q@V((.02+swing,-.17,-.49)),q@V((-.9,-.4,0)),q@V((.03,.05,-1)),q@V((0,1,0)),72,40)
    lag=(math.sin((t-W0-.9)*5.6)); props(fr,q@rot(UY,2.5*lag)@rot(UX,1.5)); return fr
def arrive(t):
    if t<13.99: return climb(t)      # the cut hides the toolbox coming off the truck
    if t<H-.01: return looking(t)
    if t<W0-.01: return hips(t)
    return carry(t)
# ------------------------------------------------------------------ the time-lapse loops, at a mark facing +x
def base0(): f=idle(0); return {'P':f['P'].copy(),'Q':dict(f['Q'])}
def hammer(t,L=.43,hz=1.46,rise=0):
    """A slow wind-up over the shoulder and a quick hit that the hips and chest drive."""
    u=(t/L)%1; k=ease(0,.62,u)*(1-ease(.70,.90,u)); fr=base0(); fr['P']+=V((-.06*k,-.02*k,-.02*(1-k)+rise)); turn_all(fr,rot(UZ,10-8*k)); turn(fr,'spine_01',rot(UZ,-16*k+4)@rot(UY,9-14*k)); turn(fr,'spine_03',rot(UZ,-8*k)); head_look(fr,2+18*k,-4 if hz<1.6 else -20,body=0)
    leg(fr,'l',V((.20,.15,ANK)),UX,0,rot(UZ,10)@UX); leg(fr,'r',V((-.20,-.15,ANK)),UX,0,rot(UZ,-20)@UX)
    S=R.fk(fr)['upperarm_r'].translation; hit=V((.46,-.05,hz-.04)); back=S+V((-.04,-.31,.20)); w=hit.lerp(back,k)+V((.0,0,.10))*math.sin(math.pi*k)
    put(fr,'r',w,slerpv(V((-.2,-.5,-1)),V((.2,-1,-.4)),k),slerpv(V((.95,.1,.1)),V((-.1,.25,.95)),k),slerpv(V((0,1,.0)),V((.1,1,0)),k),74,45)
    kk=-(hq_of(fr,'r')@K0['r']); dd=hq_of(fr,'r')@D0['r']; props(fr,Matrix((dd,kk.cross(dd),kk)).transposed().to_quaternion())
    put(fr,'l',V((.47,.20,hz-.10)),V((-.2,.7,-1)),V((.25,-.1,.95)),V((1,0,-.2)),10,8); return fr
def ladder(t):
    fr=hammer(t,.43,1.74); fr['P']+=V((.10,0,.03)); leg(fr,'l',V((.37,.10,ANK+.35)),UX,0); leg(fr,'r',V((.33,-.10,ANK+.03)),UX,0); return fr
def pry(t,L=.86):
    """A deep lunge with both hands on the board, thrown back from the hips as it gives."""
    u=min(1,t/L); k=ease(.05,.42,u); toss=ease(.58,.95,u); j=.012*math.sin(u*70)*(1-ease(.04,.16,u)); fr=base0(); fr['P']+=V((-.06-.20*k+j,0,-.10-.06*k)); turn_all(fr,rot(UY,10-26*k)); turn(fr,'spine_01',rot(UY,14-10*k)@rot(UZ,10*k+26*toss)); head_look(fr,-6*k+18*toss,-2+10*k,body=0)
    leg(fr,'l',V((.26,.15,ANK)),UX,0,rot(UZ,8)@UX); leg(fr,'r',V((-.38,-.16,ANK)),UX,0,rot(UZ,-28)@UX,.15)
    for s in 'lr': g=SGN[s]; put(fr,s,V((.47-.36*k+j+.10*toss,g*(.20+.06*toss)+.30*toss,1.46-.05*k-.34*toss)),V((-.4,g*.8,-.8)),V((.75,-g*.35,.35)),V((-.2,-g*.6,-.8)) if s=='l' else V((-.2,-g*.6,.8)),66-46*ease(.72,.84,u),40-26*ease(.72,.84,u))
    follow(fr,['toolbox','hammer']); return fr
def pulling(t,L=.86):
    u=min(1,t/L); k=ease(.1,.55,u); sw_=ease(.66,.98,u); fr=base0(); fr['P']+=V((-.12-.14*k,0,-.30+.16*k)); turn_all(fr,rot(UY,30-26*k)); turn(fr,'spine_01',rot(UY,24-22*k)); turn(fr,'spine_02',rot(UZ,32*sw_)); head_look(fr,8*k+20*sw_,-10+6*k,body=0)
    leg(fr,'l',V((.18,.18,ANK)),UX,0,rot(UZ,10)@UX,.25); leg(fr,'r',V((-.20,-.17,ANK)),UX,0,rot(UZ,-18)@UX,.25)
    for s in 'lr': g=SGN[s]; put(fr,s,V((.46-.22*k-.02*sw_,g*.07+.26*sw_,.52+.42*k+.16*sw_)),V((-.5,g*.9,-.3)),V((.55,-g*.1,-.8)),V((0,-g,-.1)),66-46*ease(.70,.84,u),40-26*ease(.70,.84,u))
    follow(fr,['toolbox','hammer']); return fr
CH=.8
def cheer(t):
    """The light hits them first: a look up, a breath in. Then a dip, both fists up, a bounce, and hands down to a proud stand."""
    look=ease(.15,.6,t)*(1-ease(3.9,4.4,t)); t0=t; t=t-CH; fr=base0(); q=Quaternion(); dn=ease(0,.18,t)-ease(.2,.34,t); up=ease(.2,.34,t)-ease(.78,1.0,t); la=ease(.86,1.0,t)-ease(1.05,1.35,t); fin=ease(1.0,1.6,t)
    gasp=ease(-.75,-.35,t)-ease(-.05,.2,t); bn=.018*math.sin((t-.34)*2*math.pi*3.2)*up; side=.9*fin-1.7*ease(2.1,2.9,t)
    fr['P']+=V((0,.042*side,-.13*dn+(.075+bn)*up-.05*la-.012*side)); turn_all(fr,rot(UX,-2.6*side)); turn(fr,'spine_01',rot(UY,16*dn-7*up+4*la-3*gasp)@rot(UX,2.4*side)); turn(fr,'spine_03',rot(UX,2.6*side)@rot(UY,-7*up-4*gasp)); shrug(fr,q,7*gasp+5*up); breathe(fr,q,t0,1.4*fin)
    nd=8*(ease(2.0,2.15,t)-ease(2.2,2.45,t)); sml=ease(.92,1.5,t0)-ease(1.9,2.2,t0); head_look(fr,14*look-3*sml,6*dn-12*look-10*up+nd+3*sml*math.sin((t0-.92)*3.2),roll=5*sml,body=.1)
    for s in 'lr': leg(fr,s,V((.03*SGN[s],SGN[s]*.13,ANK+.06*up)),UX,-24*up,rot(UZ,SGN[s]*9)@UX)
    W=R.fk(fr); pq=fr['Q']['pelvis']@rq['pelvis'].inverted()
    for s in 'lr':
        g=SGN[s]; l=0 if s=='r' else .06; S=W[f'upperarm_{s}'].translation; ph=t-l; hi=1 if s=='r' else 0; e=(-.75,g,-.05); hip=W['pelvis'].translation+pq@V((HIPW[0],g*HIPW[1],HIPW[2]))-S; hf=V((HIPD[0],g*HIPD[1],HIPD[2])).normalized(); hp_=V((HIPP[0],-g,HIPP[2])); hp_=(hp_-hf*hp_.dot(hf)).normalized()
        hang=[(.05,g*.085,-.505),(-.9,g*.35,-.1),(.22,-g*.08,-1),(.12,-g,0)]; top=V((.13,g*(.17+.05*(1-hi)),.40+.07*hi)); fd=(top-V((.02,g*.20,.18))).normalized()
        ks=[(0,*hang,34),(.17,(.18,g*.10,-.28),(-.7,g*.6,-.5),(.85,-g*.1,-.1),(0,-g,0),76),(.35,top,(.0,g,-.1),fd,(-.15,-g,0),84),(.80,top+V((.02,0,-.02)),(0,g,-.1),fd,(-.15,-g,0),84),(1.05,(.27,g*.15,.02),(-.2,g*.7,-1),(.55,0,.8),(0,-g,0),80),(1.3,(.20,g*.13,-.30),(-.6,g*.6,-.8),(.8,-g*.05,-.4),(0,-g,0),50)]
        ks+=[(1.65,*hang,30)] if hi else [(1.7,hip,e,hf,hp_,24)]
        path(fr,s,ks,ph,q,S)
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
FB=('eye_l','eye_r','lid_l','lid_r','jaw','brow_l','brow_r')
BLINK=(11.3,12.9,15.6,16.62,16.85,19.6,21,23,H+.32,H+1.05,H+1.62,H+3.98,W0+.7,W0+2.7)
def syl(t,ks): return max(0,sum(a*max(0,1-abs(t-c)/w)**.8 for c,w,a in ks))
L1,L2=16.95,H+1.9        # when each line starts; syllables measured from the recordings
SAY=[(L1+.14,.15,9.1),(L1+.64,.06,3.9),(L1+.78,.08,6.5),(L1+.97,.09,6.5),(L1+1.10,.06,3.9),(L1+1.21,.06,3.9),(L1+1.33,.05,3.9),(L1+1.56,.18,10.4),
     (L2+.09,.10,9.1),(L2+.26,.10,7.8),(L2+.92,.09,7.8),(L2+1.10,.09,5.2),(L2+1.26,.07,3.9),(L2+1.44,.10,9.1),(L2+1.67,.12,9.1)]
def faces(name,fr,t0):
    """Eyes go first and the head follows, blinks on the turns, and a mouth for the two lines."""
    n=len(fr); hq=[f['Q']['head']@rq['head'].inverted() for f in fr]; loop=name not in('A_Drive','A_Arrive','A_Cheer'); yw=[]
    for q in hq: d=q@UX; yw.append((math.atan2(d.y,d.x),math.asin(max(-1,min(1,-d.z)))))
    for i,f in enumerate(fr):
        t=t0+i/FPS; a=b=c=0; jw=br=wo=sm=sr=0
        if not loop:
            j=min(n-1,i+4); dy=(yw[j][0]-yw[i][0]+math.pi)%(2*math.pi)-math.pi; a=max(-16,min(16,math.degrees(dy)*.9)); b=max(-10,min(12,math.degrees(yw[j][1]-yw[i][1])*.9))
            bl=[x for x in BLINK] if name=='A_Arrive' else [1.2,3.9,5.3,7.9,9.5] if name=='A_Drive' else [.45,2.9]
            c=max([ease(x-.07,x,t)*(1-ease(x+.05,x+.16,t)) for x in bl])
        if name=='A_Arrive':
            jw=.86*syl(t,SAY); hm=ease(H+.1,H+.4,t)-ease(H+1.2,H+1.7,t); on_=ease(H+1.7,H+2.0,t)-ease(H+4.2,H+4.5,t); ad=ease(16.8,17.0,t)-ease(19.4,19.7,t)
            hit=ease(H+2.70,H+2.82,t)-ease(H+3.45,H+3.7,t); br=.9*(ease(H+1.72,H+1.92,t)-ease(H+2.45,H+2.7,t))+.4*(ease(H+3.12,H+3.28,t)-ease(H+4.1,H+4.4,t))-1.1*hit-.35*hm+.9*(ease(17.3,17.55,t)-ease(18.0,18.3,t))-.3*ad; wo=8*ad+7*hm-3*on_-7*hit; c+=.05*hit
            sm=.25*(ease(H+1.75,H+2.0,t)-ease(H+2.5,H+2.7,t))+1.0*(ease(H+3.45,H+3.85,t)-ease(H+4.9,H+5.2,t)); sr=.55*sm
            dart=lambda x0,x1:ease(x0,x0+.05,t)-ease(x1,x1+.05,t)
            a+=9*dart(H+.05,H+.4)-10*dart(H+.62,H+1.02); a+=5*dart(H+3.72,H+3.98)-4*dart(H+4.2,H+4.45); b+=5*(1-ease(H+1.2,H+1.4,t))*(t>H)
        if name=='A_Cheer': gl=ease(1.0,1.35,t)-ease(3.6,4.2,t); br=.35*gl+1.5*(ease(.80,1.02,t)-ease(1.25,1.6,t)); sm=1.4*ease(.90,1.32,t); sr=1.4*ease(.95,1.42,t); jw=1.0*(ease(1.05,1.35,t)-ease(3,3.6,t)); b+=-9*(ease(.5,.8,t)-ease(1.28,1.5,t))-2*gl; a+=7*(1-ease(1.28,1.45,t))*(t>.6)-5*(ease(1.62,1.72,t)-ease(2.2,2.4,t)); c+=.30*(ease(1.2,1.55,t)-ease(3.6,4.2,t))
        if name=='A_Arrive' and (H<t<W0 or 16.95<t<19.4): c-=.20
        b=max(-14,min(18,b)); c=min(1,c+(1-c)*max(0,face.lid_for_pitch(b)))
        for bn,q in(('eye_l',face.eye(a,b)),('eye_r',face.eye(a,b)),('lid_l',face.lid(c)),('lid_r',face.lid(c)),('jaw',face.jaw(min(12,jw))),('smile_l',face.smile(sm,'l')),('smile_r',face.smile(sr,'r')),('brow_l',face.brow(br,wo,'l')),('brow_r',face.brow(br,wo,'r'))): f['Q'][bn]=hq[i]@q@rq[bn]
def ground(name,act,fr,t0):
    """From the set-down until the shot changes, the toolbox bone stands still on the ground instead of following the hand."""
    if name!='A_Arrive': return
    a=round((16.20-t0)*FPS); b=round((W0-t0)*FPS); pb=arm.pose.bones['toolbox']; hold=R.fk(fr[a])['toolbox'].copy()
    for i in range(len(fr)):
        if a<=i<b:
            m=(R.fk(fr[i])['hand_r']@R.rel['toolbox']).inverted()@hold; pb.location=m.translation; pb.rotation_quaternion=m.to_quaternion(); pb.keyframe_insert('rotation_quaternion',frame=i)
        else: pb.location=V((0,0,0))
        pb.keyframe_insert('location',frame=i)
    RG.fix_quat_continuity(act)
def bake(name,fn,t0,t1,dolock=False):
    global NOW
    n=round((t1-t0)*FPS); fr=[]
    for i in range(n+1): NOW=t0+i/FPS; fr.append(fn(NOW))
    if dolock:
        a=round((13.95-t0)*FPS); fr[a:]=lock(fr[a:],0)
    faces(name,fr,t0)
    act=bpy.data.actions.new(name); act.use_fake_user=True; R.key(act,fr); ground(name,act,fr,t0); print(name,n+1,'frames'); return fr
if __name__=='__main__':
    A={}
    A['A_Drive']=bake('A_Drive',drive,0,10.4); A['A_Arrive']=bake('A_Arrive',arrive,10.4,36.2,True)
    bake('A_Hammer',hammer,0,.4333); bake('A_Ladder',ladder,0,.4333); bake('A_Pull',pulling,0,.8667); bake('A_Pry',pry,0,.8667); bake('A_Cheer',cheer,0,5.7)
    print('RAW',[x for x in RAW if abs(x[2])>85 or x[3]>60][::3][:60])
    print('out of reach:',[m for m in MISS if m[0]>9.7 and m[2]>.1][::2],len(MISS))
    # check: how far do planted feet slide, and how low do they go?
    fr=A['A_Arrive']; low=min(R.fk(f)[f'foot_{s}'].translation.z for f in fr for s in 'lr'); sl=0
    for s in 'lr':
        p=[R.fk(f)[f'foot_{s}'].translation.copy() for f in fr]
        for i in range(110,len(p)-1):
            if p[i].z<ANK+.02 and p[i+1].z<ANK+.02: v_=(p[i+1]-p[i]).xy.length*FPS; sl=max(sl,v_); (v_>.35 and print('SLIDE',s,round(10.4+i/30,2),round(v_,2)))
    jump=max(((lambda a,i,n:(min(a,2*math.pi-a),i,n))(fr[i+1]['Q'][n].rotation_difference(fr[i]['Q'][n]).angle,i,n) for i in range(len(fr)-1) for n in R.order if n not in('toolbox','hammer') and '_0' not in n))
    print('lowest ankle',round(low,3),'rest',round(ANK,3),'worst planted slide m/s',round(sl,2),'fastest joint',round(math.degrees(jump[0])),'deg in a frame at',round(10.4+jump[1]/30,2),jump[2])
    for o in made:
        try: bpy.data.objects.remove(o)
        except Exception: pass
    for a in list(bpy.data.actions):
        if a.name not in('A_Drive','A_Arrive','A_Hammer','A_Ladder','A_Pull','A_Pry','A_Cheer'): bpy.data.actions.remove(a)
    arm.animation_data.action=bpy.data.actions['A_Arrive']; bpy.context.scene.render.fps=30
    bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner.blend')
    for nm,fn,a,b,st in(('drive',drive,0,10.4,.4),('arrive',arrive,10.4,36.2,.1),('hammer',hammer,0,.5,.05),('ladder',ladder,0,.5,.05),('pull',pulling,0,.8,.1),('pry',pry,0,.72,.1),('cheer',cheer,0,5.7,.1)):
        t=a; bad=[]
        while t<b:
            f=fn(t); t+=st
            for x in 'lr':
                r,bd,_=wrist(f,x)
                if abs(r)>50 or bd>44: bad.append((round(t-st,2),x,round(r),round(bd)))
        print('WRIST',nm,bad)
