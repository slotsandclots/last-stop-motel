from play import *
import sys
def chk(f,a,b):
    J=[];p=None;t=a
    while t<b:
        q=f(t)
        if p:
            for n in R.order:
                if n in('toolbox','hammer') or '_0' in n: continue
                x=q['Q'][n].rotation_difference(p['Q'][n]).angle; J.append((round(math.degrees(min(x,2*math.pi-x))),round(t,2),n))
        p=q; t+=1/30
    print('J',sorted(J,reverse=True)[:10])
chk(getout,12.4,13.97); chk(look,16.5,19.5); chk(walkin,W0,36.1); chk(hero,H+1.9,W0-.03)

chk(cheer,0,3.5)
