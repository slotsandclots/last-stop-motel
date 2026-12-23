import bpy
with bpy.data.libraries.load('/tmp/own/tk/opening_truck.blend') as (s,d): d.objects=['P_door']
o=d.objects[0]
for r in range(5,120,8):
    z=[(round(v.co.z),round(v.co.y)) for v in o.data.vertices if abs((86-v.co.x)-r)<6 and v.co.z<140]; print('DOOR',r,sorted(set(z))[-4:])
