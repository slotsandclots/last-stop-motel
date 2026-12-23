from play import *
w=HOLD0['w']; print('box',w[:],'yaw',HOLD0['yaw'])
for t in(14.9,15.15,15.3,15.5,15.8,16.1,16.4,16.7,17.5,19): f=look(t); print(t,'R foot',[round(x,2) for x in (fpos(f,'r')-w)],'L',[round(x,2) for x in (fpos(f,'l')-w)],'calf r',[round(x,2) for x in (R.fk(f)['calf_r'].translation-w)])
for o in keep:
    if o.type=='MESH': print(o.name,len(o.data.vertices),[m.name for m in o.data.materials])
tb=bpy.data.objects.get('Owner_toolbox'); print(tb.dimensions[:] if tb else '')
