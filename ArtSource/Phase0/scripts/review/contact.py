"""Gap between resting props and their support (cm): for each prop's lowest-5% verts, ray down to support."""
import bpy, sys
from mathutils import Vector
sys.path.insert(0, '/home/claude/art/scripts/review'); import scene as S
sc, by = S.build()
pairs = [('Lobby_Desk_Key', ['Lobby_Desk_Register', 'Lobby_Desk_Counter']), ('Room_TowelStack', ['Room_TowelShelf']), ('Room_SoapPair', ['Room_TowelShelf']),
         ('Room_Bed_Laundry', ['Room_Bed_Frame']), ('Room_TrashLiner', ['Room_TrashBin']), ('Lobby_Desk_Bell', ['Lobby_Desk_Counter']),
         ('Lobby_Desk_Register', ['Lobby_Desk_Counter']), ('Room_Lamp_Base', ['Room_Nightstand'])]
for prop, sup in pairs:
    bv = [S.world_bvh(by[s])[0] for s in sup]
    _, vs = S.world_bvh(by[prop]); zmin = min(v.z for v in vs)
    low = [v for v in vs if v.z < zmin + 0.01]
    gaps = []
    for v in low:
        best = None
        for b in bv:
            h = b.ray_cast(v + Vector((0, 0, 0.001)), Vector((0, 0, -1)), 0.5)
            if h[0] is not None: best = min(best, h[3]) if best is not None else h[3]
        if best is not None: gaps.append(best * 100)
    print(f'[contact] {prop}: n_low={len(low)} min_gap={min(gaps) if gaps else None:.2f}cm' if gaps else f'[contact] {prop}: no support hit under lowest verts')
