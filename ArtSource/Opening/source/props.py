"""Hand props for the owner: toolbox, hammer, backpack. The origin of the toolbox and hammer is the grip."""
from kit import *
def build():
    import kit
    for n in ('toolred','canvas','strap','brass','grip'): mat(n)
    for m in bpy.data.materials: MATS[m.name]=m
    P=[]
    # toolbox: long side along x, grip at the origin
    prof=[(-10,-31),(10,-31),(10.4,-14),(5.5,-6.5),(-5.5,-6.5),(-10.4,-14)]
    P+=[prism('t',rpoly(prof,1.6),'x',-23,23,'toolred',30)]
    for s in(1,-1): P+=[prism('e',rpoly([(y*1.03,z*1.0) for y,z in prof],1.6),'x',s*22.2-.9,s*22.2+.9,'steel',30), tube('up',[(s*11,0,-7),(s*11,0,-2.4),(s*9.4,0,0)],.8,'steel',8), box('lat',(s*12,10.4,-14.5),(4,1.4,6),'brass',.4)]
    P+=[tube('gr',[(-9.4,0,0),(9.4,0,0)],1.5,'grip',12), box('seam',(0,0,-14.2),(45.6,21.4,.9),'steel',.3), tube('wr',[(-6,3,-7),(-2,4,-3),(4,4.6,1.4)],.9,'steel',8)]
    join(P,'P_toolbox')
    P=[tube('h',[(0,0,-9),(0,0,6),(0,0,22)],[1.6,1.35,1.2],'wood',10),tube('g',[(0,0,-9.4),(0,0,5)],1.7,'grip',10),box('hd',(1,0,23),(5,3,3.4),'steel',.7),cyl('f',(6,0,23),1.9,5,'steel',(0,90,0),14),tube('c',[(-1,0,23.4),(-5,0,23.6),(-9,0,21)],[1.4,1.1,.4],'steel',8)]
    join(P,'P_hammer')
    # backpack, in the character's own rest space (cm), behind the spine
    P=[]
    L=[]
    for z,dx,hy,x0 in ((102,5,11,-15),(104,7.5,13.6,-14.6),(112,9.5,15,-15),(126,9.4,14.6,-15),(138,8,13.4,-14.6),(146,6,11,-14),(149,3.4,7,-13.4)):
        L.append([(x0-dx+p[0],p[1],z) for p in rrect(dx,hy,min(6,dx*.9),6)])
    ks=[(0,2,4)]
    P+=[loft('pk',[l for l in L],'canvas',60)]
    fl=[[(-14.6-8.6+p[0]-1.4,p[1],z) for p in rrect(8.6+d,14+d,6,6)] for z,d in ((131,.9),(134,1.2),(140,.6))]
    P+=[loft('flap',fl,'strap',60),box('pock',(-33.5,0,115),(5,19,15),'canvas',2.2,seg=3),box('pflap',(-34.6,0,121),(5,19.6,4),'strap',1.4)]
    for s in(1,-1): P+=[tube('ps',[(-34,6*s,132),(-36.6,6*s,126),(-36.8,6*s,120)],.8,'strap',6),box('bk',(-36.8,6*s,127),(1,3,3),'brass',.3)]
    P+=[tube('roll',[(-24,-18,98.5),(-24,18,98.5)],6,'rug',18),tube('loop',[(-16,3,148),(-14,2,152),(-14,-2,152),(-16,-3,148)],.7,'strap',6)]
    for s in(1,-1): P+=[tube('rs',[(-24+6.2*math.cos(a),11*s,98.5+6.2*math.sin(a)) for a in np.linspace(0,6.28,20,endpoint=False)],.6,'strap',6,closed=True)]
    join(P,'P_pack')
