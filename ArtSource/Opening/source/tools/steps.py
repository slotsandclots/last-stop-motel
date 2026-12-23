from play import *
# foot plants: ankle comes to rest after moving
dt=1/60
def run(f,a,b,lab):
    for s in 'lr':
        t=a; prev=None; mv=False; out=[]
        while t<b:
            p=fpos(f(t),s); 
            if prev is not None:
                v=(p-prev).length/dt
                if v>.5: mv=True
                elif v<.12 and mv: out.append(round(t,2)); mv=False
            prev=p.copy(); t+=dt
        print(lab,s,out)
run(climb,10.4,13.98,'arrive'); run(lambda t:look(t),14.0,20.0,'look'); run(hero,H,W0-.02,'hero'); run(walkin,W0,36.2,'walk'); run(cheer,0,5.7,'cheer')
