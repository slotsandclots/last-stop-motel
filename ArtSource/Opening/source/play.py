"""The owner's performance, played by recorded people and fitted to the set. Times are the film's own clock."""
from cap import *
import cap
UPZ=V((0,0,1))
SETDOWN,LETGO=15.15,15.36       # the toolbox reaches the ground, and the hand comes off it
GRAB=33.02                      # and is taken up again
HANDLE=.40
def carryhand(fr,q,w=None,lean=1.5):
    """Right hand closed round the handle, the box hanging plumb below it."""
    e=elbow(fr,'r'); w=clear(fr,q,w or wristp(fr,'r')); put(fr,'r',w,e+q@V((-.05,-.12,0)),q@V((.03,.05,-1)),q@V((0,1,0)),72,40); props(fr,q@rot(UX,lean))
def clear(fr,q,w,out=.37):
    """Keeps the box outside the leg that swings past it."""
    P=fr['P']; l=q.inverted()@(w-P); d=max(0,l.y+out); l.y-=d; return P+q@l
def squat(fr,k,down=.24,back=.10,up=16):
    """More knee and less waist than recorded. The feet stay where they are."""
    if k<=0: return
    f=fr['Q']['pelvis']@rq['pelvis'].inverted()@UX; f=V((f.x,f.y,0)).normalized(); fr['P']+=(-f*back-UPZ*down)*k; bow(fr,-up*k,(('pelvis',.55),('spine_01',.2),('spine_02',.25))); legs(fr,fr['feet'])
def nod(fr,p,y=0,r=0):
    """A little more or less of what the head was doing. p + is down."""
    f=fr['Q']['pelvis']@rq['pelvis'].inverted(); d=fr['Q']['head']@rq['head'].inverted()@UX; ax=UPZ.cross(V((d.x,d.y,0))).normalized()
    for n,k in(('neck_01',.45),('head',.55)): turn(fr,n,Quaternion(ax,math.radians(p*k))@rot(UZ,y*k)@rot(d,r*k))
def bow(fr,p,share=(('spine_01',.4),('spine_02',.3),('spine_03',.3))):
    ax=fr['Q']['pelvis']@rq['pelvis'].inverted()@UY
    for n,k in share:
        if n=='pelvis':
            z=Quaternion(ax,math.radians(p*k))
            for b in ['pelvis']+SUB['spine_01']: fr['Q'][b]=z@fr['Q'][b]
        else: turn(fr,n,Quaternion(ax,math.radians(p*k)))
# ---------------------------------------------------------------- the look
LK_W=Take('143_12',14.0,2.42,13.9,16.6,(15.85,MARK,22),warp=lambda t:keys([(13.8,2.25),(14.0,2.42),(14.9,3.20),(15.15,3.42),(15.36,3.66),(15.85,4.13),(16.6,4.75)],t),mirror=True)
LK_L=Take('40_10',15.9,18.1,15.5,20.1,(18.0,MARK+V((.04,.02,0)),-22),warp=lambda t:t+2.2 if t<18.8 else keys([(18.8,21.0),(19.0,21.13),(19.5,21.45),(20.1,21.95)],t))
def browhand(fr,k,t):
    """The recorded hand goes to the head; this lays the palm on the back of the cap, with a slow rub."""
    if k<=0: return
    old=dict(fr['Q']); W=R.fk(fr); h=fr['Q']['head']@rq['head'].inverted(); hp=W['head'].translation; w,dd,pp,curls=WRAP; rub=math.sin((t-17.7)*2*math.pi*2.0)*ease(17.7,17.85,t)*(1-ease(18.7,18.9,t))
    q=rot(UZ,heading(fr)); put(fr,'r',hp+h@(w+V((.016,0,.010))*rub),h@V((.35,-1,-.15)),h@dd,h@pp,20,10,50); wrapfingers(fr,curls,ease(.8,1,k)); soft(fr,old,'r',k)
def look(t):
    fr=join([LK_W,LK_L],[(15.72,16.45)],t,'lr'); yw=heading(fr); q=rot(UZ,yw); squat(fr,ease(14.78,15.12,t)*(1-ease(LETGO,15.80,t)))
    fingers(fr,'l',30,14); loadk=1-ease(LETGO,LETGO+.16,t)
    if loadk>0:
        dn=ease(SETDOWN-.42,SETDOWN,t); w=wristp(fr,'r'); w=w.lerp(V((w.x,w.y,HANDLE)),dn); 
        if t>SETDOWN: w=HOLD0['w'].copy()
        old=dict(fr['Q']); carryhand(fr,rot(UZ,HOLD0['yaw'] if t>SETDOWN else yw),w); 
        if loadk<1: 
            a=dict(fr['Q']); fr['Q'].update(old); fingers(fr,'r',34,16); fr['Q']=blend(fr,{'P':fr['P'],'Q':a},0)['Q']; soft_to(fr,a,'r',loadk)
    else: fingers(fr,'r',30,14)
    browhand(fr,ease(17.14,17.66,t)*(1-ease(18.95,19.36,t)),t); nod(fr,5*ease(17.4,17.7,t)*(1-ease(18.95,19.3,t)),r=7*ease(17.4,17.7,t)*(1-ease(18.95,19.3,t)))
    nod(fr,-5*ease(15.9,16.5,t)+4*ease(17.2,17.6,t)*(1-ease(19,19.4,t))); return fr
def soft_to(fr,tgt,s,k):
    """An arm part of the way to where tgt has it."""
    for n in ARM[s]:
        a,b=fr['Q'][n],tgt[n]; fr['Q'][n]=a.slerp(b if a.dot(b)>=0 else -b,k)
HOLD0={'w':None,'yaw':0}
_=join([LK_W,LK_L],[(15.72,16.45)],SETDOWN,'lr'); squat(_,1); _w=wristp(_,'r'); HOLD0['w']=V((_w.x,_w.y,HANDLE)); HOLD0['yaw']=heading(_); HOLD0['w']=clear(_,rot(UZ,heading(_)),HOLD0['w'])
# ---------------------------------------------------------------- "let's fix this place up"
HR_A=Take('137_41',H,30.95,H-.1,H+3.0,(H+1.2,MARK,6),rate=.95)
CL=H+2.72                        # the first clap
HR_B=Take('80_43',CL,5.70,H+1.9,W0+.1,(CL+.5,MARK+V((.02,-.01,0)),2),warp=lambda t:keys([(CL+1.1,6.80),(CL+1.55,6.88),(CL+1.72,7.32),(CL+2.3,7.72),(CL+3,8.1)],t) if t>CL+1.1 else 5.70+(t-CL) if t>CL-.17 else 5.53+(t-CL+.17)*.12)
def clasp(fr,t):
    """The recorded clap, brought in front of the breastbone: a small, even wind-up, one clap, then a slow rub of the palms."""
    q=rot(UZ,heading(fr)); W=R.fk(fr); go=ease(CL-.72,CL-.26,t)*(1-ease(CL+1.62,CL+1.98,t)); rb=ease(CL+.12,CL+.42,t)
    if go<=0: return
    a,b=W['hand_l'].translation,W['hand_r'].translation; ch=W['spine_03'].translation
    gap=keys([(CL-.72,.26),(CL-.40,.36),(CL-.22,.40),(CL-.15,.37),(CL-.02,.0),(CL+.03,.0),(CL+.10,.018),(CL+.2,.006),(CL+1.6,.006),(CL+1.98,.16)],t)
    lift=keys([(CL-.72,-.05),(CL-.22,.05),(CL,.03),(CL+.12,.03),(CL+.45,.035),(CL+1.6,.035),(CL+2,-.04)],t)
    mid=ch+q@V((.335,0,lift-.02)); mid+=q@V((0,.12*(q.inverted()@((a+b)/2-ch)).y,0)); ph=(t-CL-.30)*2*math.pi*1.85; st=math.sin(ph)*rb*(1-ease(CL+1.6,CL+1.75,t)); shut=1-ease(.02,.30,gap)
    for s in 'lr':
        g=SGN[s]; old=dict(fr['Q']); w=mid+q@V((-.10*(1-shut),g*(PALM+.009*rb+gap*.5),0))+q@V((.034,0,.028))*(st if s=='r' else -st)
        cd=q@(V((.80,-g*.02,.60)) if s=='r' else V((.74,-g*.02,.67))); cd=slerpv((q@V((.80,g*.22,.55))).normalized(),cd.normalized(),shut); cp=q@V((0,-g,.0)); cp=(cp-cd*cp.dot(cd)).normalized()
        put(fr,s,w,q@V((-.10,g*1.,-.75)),cd,cp,14-12*shut,10-6*shut,75); soft(fr,old,s,go)
def hero(t):
    fr=join([HR_A,HR_B],[(CL-.95,CL-.18)],t,'rl')
    for s in 'lr': fingers(fr,s,26,14)
    clasp(fr,t); b=lambda c,w:math.exp(-((t-c)/w)**2)
    # chin a little lower than recorded so the cap does not hide the eyes; a dip on "right" and on "place up"
    nod(fr,13*(1-ease(CL-.9,CL-.3,t))+3+7*b(H+2.28,.13)-3*b(H+2.05,.12)+5*b(CL+.05,.12)+6*b(CL+.75,.16),y=8*ease(CL+1.2,CL+1.6,t))
    bow(fr,4*b(CL,.13)-2.5*b(CL-.28,.16)); follow(fr,['toolbox','hammer']); return fr
# ---------------------------------------------------------------- and in they go
WI=Take('123_10',GRAB,1.93,W0-.1,36.3,(GRAB,MARK,YW2),warp=lambda t:keys([(W0-.1,1.12),(W0+.05,1.22),(GRAB-.12,1.72),(GRAB+.05,2.08),(GRAB+.3,2.42),(GRAB+.75,2.95),(36.3,5.75)],t))
def dip(t): return ease(W0-.1,GRAB-.12,t)*(1-ease(GRAB+.08,GRAB+.62,t))
HOLD1={}
def walkin(t):
    fr=join([WI],[],t); q=rot(UZ,YW2); fingers(fr,'l',32,14); k=dip(t); squat(fr,k,.27,.10,16); nod(fr,-6*k); w=wristp(fr,'r')
    if t<=GRAB: w=w.lerp(V((w.x,w.y,HANDLE)),k); 
    else: w=w.lerp(V((w.x,w.y,HANDLE)),1-ease(GRAB,GRAB+.45,t))
    yq=rot(UZ,YW2+(heading(fr)-YW2)*.4*ease(GRAB+.3,GRAB+.8,t)); v=0
    carryhand(fr,yq,w,1.5+2.5*math.sin((t-GRAB)*5.6)*ease(GRAB+.7,GRAB+1.2,t))
    if t<GRAB-.06:
        a=dict(fr['Q']); hh=ease(W0+.1,GRAB-.06,t); 
        for n in ARM['r'][2:]:
            if n!='hand_r': pass
        fingers_open(fr,1-hh)
    return fr
def fingers_open(fr,k):
    q=hq_of(fr,'r'); hand(fr,'r',q@D0['r'],q@K0['r'],72-46*k,40-26*k)
_=join([WI],[],GRAB); bow(_,9); _w=wristp(_,'r'); HOLD1={'w':V((_w.x,_w.y,HANDLE))}
# ---------------------------------------------------------------- the lights come on
CR=[Take('79_69',0,.30,-.05,3.2,(0,V((0,0,0)),0),warp=lambda t:keys([(0,.45),(.55,.85),(.95,1.16),(1.65,1.36),(1.95,1.58),(2.3,1.95),(3.3,2.35)],t)),
    Take('137_28',2.2,18.95,2.0,5.75,(3.0,V((0,0,0)),4),rate=.9)]
def calm(k,r=3):
    """The arms of this recording jump from frame to frame; a short running average evens them out."""
    F=[dict(f['Q']) for f in k.fr]; names=[n for x in 'lr' for n in ['clavicle_'+x]+ARM[x][:3]]
    for i in range(len(F)):
        for n in names:
            q=F[i][n].copy(); w=1.
            for d in range(1,r+1):
                for j in(i-d,i+d):
                    if 0<=j<len(F): g=math.exp(-(d/(r*.6))**2); w+=g; b=F[j][n]; q=q.slerp(b if q.dot(b)>=0 else -b,g/w)
            k.fr[i]['Q'][n]=q
calm(CR[0])
def cheer(t):
    fr=join(CR,[(2.15,2.8)],t); up=ease(.72,1.02,t)*(1-ease(1.6,1.92,t)); q=rot(UZ,heading(fr))
    dip=ease(.42,.72,t)*(1-ease(.76,.96,t))+.55*ease(1.16,1.26,t)*(1-ease(1.28,1.46,t)); u=lin(.90,1.18,t); hop=.085*4*u*(1-u); tip=26*(ease(.80,.93,t)-ease(1.12,1.22,t))+13*(ease(1.32,1.45,t)-ease(1.6,1.8,t))
    f={}
    for s in 'lr':
        p,o=fr['feet'][s]; l=hop*(1 if s=='r' else .8); a=tip*(1 if s=='r' else .8); n=o@rot(UY,a); f[s]=(p+o@BALL-n@BALL+UPZ*l,n)
    fr['feet']=f; fr['P'].z+=hop+.045*(tip/26); fr['P']+=UPZ*(-.13*dip)-q@UX*.03*dip; legs(fr,f); bow(fr,15*dip-9*up)
    for s in 'lr': fingers(fr,s,26,14)
    if .6<t<2.1:
        W=R.fk(fr)      # both fists over the head, and two pumps, one arm a little behind the other
        for s in 'lr':
            g=SGN[s]; old=dict(fr['Q']); d=.07 if s=='l' else 0; b=lambda c:math.exp(-((t-d-c)/.085)**2); pump=b(1.20)+.85*b(1.47); S=W[f'upperarm_{s}'].translation; top=S+q@V((.10+.05*pump,g*(.13+.03*(s=='l')+.07*pump),.47-.03*(s=='l')-.20*pump)); k=ease(.66+d,1.0+d,t)*(1-ease(1.6+d,1.98+d,t))
            if k<=0: continue
            w0=W[f'hand_{s}'].translation; h0=hq_of(fr,s); mid=S+q@V((.36,g*.10,.02)); w=w0*(1-k)**2+mid*2*k*(1-k)+top*k*k; fd=slerpv(h0@D0[s],q@V((.75,-g*.1,.65)),min(1,k*2)) if k<.5 else slerpv(q@V((.75,-g*.1,.65)),q@V((.02,-g*.12,1)),k*2-1)
            put(fr,s,w,slerpv(elbow(fr,s).normalized(),q@V((.1,g,-.1-.5*pump)),ease(0,.7,k)),fd,slerpv(h0@K0[s] if False else q@V((.1,-g,.1)),q@V((.6,-g*.8,0)),k),26+58*min(1,k*1.6),14+32*k); soft(fr,old,s,ease(0,.45,k))
        nod(fr,-12*up)
    nod(fr,-8*ease(.2,.6,t)*(1-ease(.75,1,t))); follow(fr,['toolbox','hammer']); return fr
# ---------------------------------------------------------------- out of the pickup
class Posed:
    """Something posed by hand, so that a take can carry on from it."""
    def __init__(s,fn): s.fn=fn
    def at(s,t): f=s.fn(t); return f,{x:foot_of(f,x) for x in 'lr'}
TURN=Take('69_12',12.85,4.12,12.3,14.1,(12.85,CAR+V((.02,1.30,0)),86),warp=lambda t:keys([(12.2,3.44),(12.85,4.12),(13.02,4.29),(13.30,4.44),(13.62,4.60),(13.8,4.80),(14.2,5.35)],t),drift=[(12.9,V((0,0,0))),(13.35,V((-.05,.20,0))),(13.72,V((-.22,.50,0))),(14.0,V((-.34,.56,0)))])
OUT=[Posed(climb),TURN]
def turnfeet():
    """The step round is quick in the recording; spread its twist over a few more frames."""
    F=[f['l'][1].copy() for f in TURN.feet]
    for i in range(len(F)):
        q=F[i].copy(); w=1.
        for d in range(1,6):
            for j in(i-d,i+d):
                if 0<=j<len(F): g=math.exp(-(d/2.6)**2); w+=g; r=F[j]; q=q.slerp(r if q.dot(r)>=0 else -r,g/w)
        TURN.feet[i]['l']=(TURN.feet[i]['l'][0],q)
turnfeet()
OFF=13.47                        # the door leaves his hand
def body(t):
    fr=join(OUT,[(12.52,13.0)],t,'lr')
    for s in 'lr': fingers(fr,s,28,14)
    return fr
def held(fr,t):
    """The right hand takes the door's edge on the way past."""
    q=rot(UZ,heading(fr)); w=edge(t,SILL+.035,.80-.62*ease(12.62,13.15,t)); S=R.fk(fr)['upperarm_r'].translation; L=(hd('hand_r')-hd('lowerarm_r')).length+(hd('lowerarm_r')-hd('upperarm_r')).length
    dq=rot(UZ,-door(t)); f=(w-S); f.z=0; f=slerpv(dq@V((-.15,1,.05)),f.normalized(),ease(12.6,13.1,t)); w=w-dq@UY*.045-f*.05
    if (w-S).length>L*.975: w=S+(w-S).normalized()*L*.975
    put(fr,'r',w,slerpv(q@V((-.35,-.7,-.7)),elbow(fr,'r').normalized()+V((0,0,-.3)),ease(13.2,13.5,t)),f,V((0,0,-1)),34,14,55)
def armlocal(fr): return {n:fr['Q'][R.parent[n]].inverted()@fr['Q'][n] for n in ARM['r']}
THROW=None
def getout(t):
    global THROW
    if t<=12.52: return climb(t)
    fr=body(t)
    if t<=OFF: held(fr,t)
    else:       # thrown shut: the hand comes round the outside of his hip and into the recorded swing
        if THROW is None:
            h=body(OFF); held(h,OFF); q0=rot(UZ,heading(h)).inverted(); W=R.fk(h); THROW=dict(w=q0@(W['hand_r'].translation-W['upperarm_r'].translation),e=q0@elbow(h,'r').normalized(),d=q0@(hq_of(h,'r')@D0['r']),k=q0@(hq_of(h,'r')@K0['r']))
        k=lin(OFF,OFF+.42,t); k=k*k*(3-2*k)*.35+k*.65; q=rot(UZ,heading(fr)); W=R.fk(fr); S=W['upperarm_r'].translation; old=dict(fr['Q']); o=hq_of(fr,'r')
        w1=q@THROW['w']; w2=q@V((-.02,-.40,-.34)); w3=W['hand_r'].translation-S; w=w1*(1-k)**2+w2*2*k*(1-k)+w3*k*k
        L=(hd('hand_r')-hd('lowerarm_r')).length+(hd('lowerarm_r')-hd('upperarm_r')).length; w=w if w.length<L*.97 else w.normalized()*L*.97
        out=q@V((-1,.10,-.45)); pole=slerpv(slerpv(q@THROW['e'],out,min(1,k*3)),elbow(fr,'r').normalized(),ease(.6,1,k)); fd=(w.normalized()+q@V((0,0,-.25))).normalized()
        d=slerpv(slerpv(q@THROW['d'],fd,min(1,k*3)),o@D0['r'],ease(.45,1,k)); pk=slerpv(q@V((.25,1,0)),o@K0['r'] if False else q@V((.1,1,0)),k)
        put(fr,'r',S+w,pole,d,pk,28,12,55); soft(fr,old,'r',1-ease(.72,1,k))
    nod(fr,3*ease(13.0,13.3,t),y=10*ease(13.0,13.25,t)*(1-ease(13.55,13.85,t))*-1); follow(fr,['toolbox','hammer']); return fr
def arrive(t):
    if t<13.99: return getout(t)
    if t<H-.01: return look(min(t,20.05))
    if t<W0-.01: return hero(t)
    return walkin(t)
def ground2(name,act_,fr,t0):
    """Where the toolbox stands on the ground its bone stops following the hand."""
    if name!='A_Arrive': return
    pb=arm.pose.bones['toolbox']; h0=R.fk(fr[round((SETDOWN+.03-t0)*FPS)])['toolbox'].copy(); h1=R.fk(fr[round((GRAB+.03-t0)*FPS)])['toolbox'].copy()
    for i in range(len(fr)):
        t=t0+i/FPS; h=h0 if SETDOWN<=t<H-.01 else h1 if H-.01<=t<GRAB else None
        if h: m=(R.fk(fr[i])['hand_r']@R.rel['toolbox']).inverted()@h; pb.location=m.translation; pb.rotation_quaternion=m.to_quaternion(); pb.keyframe_insert('rotation_quaternion',frame=i)
        else: pb.location=V((0,0,0))
        pb.keyframe_insert('location',frame=i)
    RG.fix_quat_continuity(act_)
