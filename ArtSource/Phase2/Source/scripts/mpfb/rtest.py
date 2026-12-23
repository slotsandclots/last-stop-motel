import bpy, sys, math
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import rkit
bpy.ops.wm.open_mainfile(filepath=sys.argv[1])
arm = [o for o in bpy.data.objects if o.type == 'ARMATURE'][0]
arm.rotation_euler[2] = math.radians(90)
rkit.env_lobby(True)
rkit.counter_view(sys.argv[2], samples=int(sys.argv[3]) if len(sys.argv) > 3 else 32)
