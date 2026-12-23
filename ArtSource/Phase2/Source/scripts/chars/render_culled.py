"""Fix 2 review renders with back-face culling (what Unreal shows).

    python -I render_culled.py [--chars DIR] [--out DIR] [--tag after] [--views Ria,Dot] [--lineup]

No GPU / EGL in this container, so Workbench and EEVEE cannot render. Culling is reproduced in Cycles instead:
every material gets use_backface_culling = True (the viewport/EEVEE setting) AND its surface output is wrapped in
Mix(Geometry.Backfacing -> Transparent BSDF), so a back-facing triangle is fully see-through, exactly like a
culled one-sided material in Unreal. Characters come from characters/<Name>/<Name>.blend (the meshes the FBX was
exported from), in the rest pose.
"""
import sys, os, math
sys.path.insert(0, '/home/claude/art/scripts'); sys.path.insert(0, '/home/claude/art/scripts/chars')
import bpy
from mathutils import Vector
from PIL import Image, ImageDraw

CAST = ['June', 'Ben', 'Maya', 'Ria', 'Cal', 'Sam', 'Dot']


def cull_material(m):
    if getattr(m, '_culled', False) or not m.use_nodes: return
    m.use_backface_culling = True
    nt = m.node_tree
    out = next((n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL' and n.is_active_output), None) or \
        next((n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'), None)
    if out is None or not out.inputs['Surface'].links: return
    src = out.inputs['Surface'].links[0].from_socket
    geo = nt.nodes.new('ShaderNodeNewGeometry'); tr = nt.nodes.new('ShaderNodeBsdfTransparent')
    mix = nt.nodes.new('ShaderNodeMixShader')
    nt.links.new(geo.outputs['Backfacing'], mix.inputs[0])
    nt.links.new(src, mix.inputs[1]); nt.links.new(tr.outputs[0], mix.inputs[2])
    nt.links.new(mix.outputs[0], out.inputs['Surface'])


def load_char(blend, offset=(0, 0, 0)):
    with bpy.data.libraries.load(blend, link=False) as (src, dst):
        dst.objects = [n for n in src.objects]
    objs = [o for o in dst.objects if o is not None]
    for o in objs:
        bpy.context.scene.collection.objects.link(o)
    for o in objs:
        if o.parent is None: o.location = Vector(offset)
    # textures are stored relative to the .blend: re-point them at phase1/textures (for copies kept elsewhere)
    for im in bpy.data.images:
        if im.filepath and not os.path.exists(bpy.path.abspath(im.filepath, library=im.library)):
            q = '/home/claude/art/phase1/textures/' + os.path.basename(im.filepath)
            if os.path.exists(q): im.filepath = q; im.reload()
    return objs


def setup(res):
    sc = bpy.context.scene
    sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 24
    sc.cycles.use_denoising = True
    sc.cycles.max_bounces = 8; sc.cycles.transparent_max_bounces = 32; sc.cycles.diffuse_bounces = 2
    sc.render.threads_mode = 'FIXED'; sc.render.threads = 4
    sc.render.resolution_x, sc.render.resolution_y = res; sc.render.resolution_percentage = 100
    sc.view_settings.view_transform = 'AgX'          # same colour management as build.py's renders
    for look in ('AgX - Medium High Contrast', 'AgX - Base Contrast', 'None'):
        try: sc.view_settings.look = look; break
        except Exception: pass
    sc.view_settings.exposure = -0.35
    sc.render.film_transparent = False
    # lighting / backdrop: build.py's lobby (warm walls, floor, ckit.lobby_lights), so colours and highlights
    # match the counter/full renders; walls between the camera and the character are hidden per view
    import build
    build.env_lobby(False)


def hide_walls(cam_loc, lineup=False):
    x, y = cam_loc[0], cam_loc[1]
    for n, hide in (('wall', x < -1.55), ('wall_back', True), ('wall2', lineup or y > 2.2)):
        if n in bpy.data.objects: bpy.data.objects[n].hide_render = hide


def cam(loc, tgt, lens, ortho=None):
    sc = bpy.context.scene
    cd = bpy.data.cameras.new('cam'); cd.lens = lens; cd.sensor_width = 36; cd.sensor_fit = 'VERTICAL'
    if ortho: cd.type = 'ORTHO'; cd.ortho_scale = ortho
    o = bpy.data.objects.new('cam', cd); sc.collection.objects.link(o); o.location = loc
    d = Vector(tgt) - Vector(loc); o.rotation_euler = d.to_track_quat('-Z', 'Y').to_euler(); sc.camera = o
    return o


def clear():
    bpy.ops.wm.read_factory_settings(use_empty=True)


def label(img, text):
    d = ImageDraw.Draw(img); d.rectangle((0, 0, 8 + 7 * len(text), 16), fill=(0, 0, 0)); d.text((4, 2), text, fill=(255, 255, 255))
    return img


def views(name, chars_dir, out, tag):
    VIEWS = [('front', (4.2, 0, 1.0)), ('side', (0, 4.2, 1.0)), ('back', (-4.2, 0, 1.0)), ('3q_back_high', (-2.6, 2.4, 2.6))]
    imgs = []
    for vn, loc in VIEWS:
        clear(); setup((380, 760))
        load_char(f'{chars_dir}/{name}/{name}.blend')
        for m in bpy.data.materials: cull_material(m)
        cam(loc, (0, 0, .95 if vn != '3q_back_high' else 1.2), 60); hide_walls(loc)
        p = f'/tmp/_cull_{name}_{vn}.png'; bpy.context.scene.render.filepath = p
        bpy.ops.render.render(write_still=True)
        imgs.append(label(Image.open(p).convert('RGB'), f'{name} {tag} {vn} (back faces culled)'))
    W = sum(i.width for i in imgs); im = Image.new('RGB', (W, imgs[0].height)); x = 0
    for i in imgs: im.paste(i, (x, 0)); x += i.width
    path = f'{out}/{name}_culled_{tag}.png'; im.save(path); print('wrote', path)


def lineup(chars_dir, out, tag):
    for vn, loc in (('front', (9.0, 0, 1.0)), ('back', (-9.0, 0, 1.0))):
        clear(); setup((1600, 560))
        for i, n in enumerate(CAST):
            load_char(f'{chars_dir}/{n}/{n}.blend', (0, (i - 3) * .95, 0))
        for m in bpy.data.materials: cull_material(m)
        cam(loc, (0, 0, .95), 50, ortho=7.0); hide_walls(loc, lineup=True)
        bpy.context.scene.camera.data.ortho_scale = 7.0
        bpy.context.scene.camera.data.sensor_fit = 'HORIZONTAL'
        p = f'{out}/lineup_culled_{vn}_{tag}.png'; bpy.context.scene.render.filepath = p
        bpy.ops.render.render(write_still=True)
        label(Image.open(p).convert('RGB'), f'lineup {vn} {tag} (back faces culled): ' + ' '.join(CAST if vn == 'front' else CAST[::-1])).save(p)
        print('wrote', p)


if __name__ == '__main__':
    a = sys.argv[1:]
    def opt(k, d):
        if k in a: i = a.index(k); v = a[i + 1]; del a[i:i + 2]; return v
        return d
    chars_dir = opt('--chars', '/home/claude/art/phase1/characters')
    out = opt('--out', '/home/claude/art/phase1/review/fix2'); tag = opt('--tag', 'after')
    vs = opt('--views', 'Ria,Dot')
    os.makedirs(out, exist_ok=True)
    for n in [x for x in vs.split(',') if x]: views(n, chars_dir, out, tag)
    if '--lineup' in a: lineup(chars_dir, out, tag)
