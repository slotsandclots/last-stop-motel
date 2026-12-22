"""Bakes every clip of the owner: python perform.py  (act.py: the pickup and the time-lapse; play.py: the recorded performance)."""
from play import *
import act
act.ground=ground2
A={}
act.bake('A_Drive',drive,0,10.4); fr=act.bake('A_Arrive',arrive,10.4,36.2)
act.bake('A_Hammer',hammer,0,.4333); act.bake('A_Ladder',ladder,0,.4333); act.bake('A_Pull',pulling,0,.8667); act.bake('A_Pry',pry,0,.8667); act.bake('A_Cheer',cheer,0,5.7)
CUTS=(14.0,H,W0)
J=[]
for i in range(len(fr)-1):
    t=10.4+i/FPS
    if any(abs(t+1/FPS-c)<.03 for c in CUTS) or 20.05<t<H: continue
    for n in R.order:
        if n in('toolbox','hammer') or '_0' in n: continue
        a=fr[i+1]['Q'][n].rotation_difference(fr[i]['Q'][n]).angle; J.append((round(math.degrees(min(a,2*math.pi-a))),round(t,2),n))
print('fastest joints',sorted(J,reverse=True)[:14])
print('lowest foot',round(min(R.fk(f)[f'foot_{s}'].translation.z for f in fr for s in 'lr'),3),'rest',round(ANK,3))
for o in made:
    try: bpy.data.objects.remove(o)
    except Exception: pass
def tuck(depth=.014):
    """Skin that the clothes cover is pulled in a little, so it cannot show through when he folds his arms or bends."""
    from mathutils.bvhtree import BVHTree
    b=bpy.data.objects['Owner_body']; c=bpy.data.objects['Owner_outfit']; m=b.data; M=c.matrix_world.inverted()@b.matrix_world; tree=BVHTree.FromPolygons([v.co for v in c.data.vertices],[list(p.vertices) for p in c.data.polygons])
    cov=set()
    for v in m.vertices:
        n=(M.to_3x3()@v.normal).normalized(); hit=tree.ray_cast(M@v.co-n*.012,n,.09)
        if hit[0] is not None: cov.add(v.index)
    near={i:set() for i in range(len(m.vertices))}
    for e in m.edges: a,z=e.vertices; near[a].add(z); near[z].add(a)
    for _ in range(2): cov={i for i in cov if near[i]<=cov}
    d={i:m.vertices[i].normal*depth/b.matrix_world.to_scale().x for i in cov}
    for k in (m.shape_keys.key_blocks if m.shape_keys else [None]):
        for i,o in d.items():
            if k: k.data[i].co-=o
    for i,o in d.items(): m.vertices[i].co-=o
    print('tuck: covered skin points',len(cov),'of',len(m.vertices))
if not bpy.data.objects['Owner_body'].get('tucked'): tuck(); bpy.data.objects['Owner_body']['tucked']=1
KEEP=('A_Drive','A_Arrive','A_Hammer','A_Ladder','A_Pull','A_Pry','A_Cheer')
for a in list(bpy.data.actions):
    if a.name not in KEEP: bpy.data.actions.remove(a)
arm.animation_data.action=bpy.data.actions['A_Arrive']; bpy.context.scene.render.fps=30
bpy.ops.wm.save_as_mainfile(filepath='/tmp/own/tk/owner.blend')
