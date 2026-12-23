from play import *
t=CL-.5; o=[]
while t<CL+1.9:
    W=R.fk(hero(t)); o.append((round(t-CL,2),round((W['hand_l'].translation-W['hand_r'].translation).length,3))); t+=1/30
print('CL',CL,o)
