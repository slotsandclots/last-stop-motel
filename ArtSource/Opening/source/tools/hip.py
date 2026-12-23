from play import *
t=33.0
while t<36: 
    f=walkin(t); W=R.fk(f); print(round(t,2),round(W['pelvis'].translation.z,3),round(W['spine_03'].translation.z,3),*(round((W[f'thigh_{s}'].translation-W[f'foot_{s}'].translation).length,3) for s in 'lr')); t+=1/30
