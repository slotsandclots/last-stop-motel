from play import *
t=33.0; L=[]
while t<36: f=walkin(t); L.append(R.fk(f)['pelvis'].translation.z*100); t+=1/30
print('H',*(round(x) for x in L)); print('max step up/down cm/frame after 33.6',max(b-a for a,b in zip(L[18:],L[19:])),min(b-a for a,b in zip(L[18:],L[19:])))
t=12.6
def sg(p,a,b): d=b-a; k=max(0,min(1,(p-a).dot(d)/d.length_squared)); return (p-a-d*k).length
while t<13.98:
    f=getout(t); W=R.fk(f); h=CAR+V((.86,.90,0)); e=edge(t,0,0); r=[]
    for b in('head','spine_03','pelvis','lowerarm_l','hand_l','upperarm_r','upperarm_l','foot_l','foot_r'):
        p=W[b].translation.copy(); p.z=0; r.append((round(sg(p,h,e),2),b))
    hd_=W['hand_r'].translation; print('D',round(t,2),round(door(t)),sorted(r)[:3],'handr',round((hd_-edge(t,SILL)).length,2)); t+=1/15
