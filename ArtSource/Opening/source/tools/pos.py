from play import *
for i in range(20):
    t=12.8+i/15; 
    if t>13.99: break
    f=TURN.at(t)[0]; W=R.fk(f); p=W['pelvis'].translation-CAR; a=math.radians(door(t)); e=edge(t,0,0)-CAR
    print('P',round(t,2),'pel',round(p.x,2),round(p.y,2),'head',round(heading(f)),'edge',round(e.x,2),round(e.y,2),'feet',[tuple(round(x,2) for x in (W[f'foot_{s}'].translation-CAR)[:2]) for s in 'lr'])
F=retarget('69_12')
for i in range(100,260,6): print('S',round(i/30,2),[round(x,2) for x in F[i]['P'][:2]],round(heading(F[i])))
