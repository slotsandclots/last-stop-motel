"""Step 4: per-slot texture sets for the Unreal master material (BaseColor sRGB [+alpha], ORM linear, Normal_DX) and
Blender preview materials rebuilt from exactly those files (so the review renders show what Unreal gets).
Usage: python -I tex.py   (work/ben.blend in place)"""
import bpy, os, shutil, json, numpy as np
from PIL import Image, ImageFilter
OUT = '/home/claude/art/mpfb_ingame/textures'; os.makedirs(OUT, exist_ok=True)
P1 = '/home/claude/art/phase1/textures'
W_DIR = '/home/claude/art/mpfb_ingame/work'
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/ben.blend')
Image.MAX_IMAGE_PIXELS = None
# slot: (roughness, metallic, needs alpha)
SPEC = {'ben_skin': (.55, 0, False), 'ben_eyes': (.22, 0, False), 'ben_browlash': (.8, 0, True), 'ben_hair': (.6, 0, True),
        'ben_outfit': (.85, 0, False), 'ben_shoes': (.55, 0, False)}
MAXS = 2048


def imgs_of(mat):
    if 'src_base' in mat:          # already converted to a preview material: use the recorded source files
        return mat['src_base'], (mat['src_nrm'] or None)
    base = nrm = None
    for n in mat.node_tree.nodes:
        if n.type == 'TEX_IMAGE' and n.image:
            if any(l.to_node.type == 'NORMAL_MAP' for l in n.outputs['Color'].links): nrm = bpy.path.abspath(n.image.filepath)
            else: base = bpy.path.abspath(n.image.filepath)
    return base, nrm


def fit(im):
    if max(im.size) > MAXS:
        s = MAXS / max(im.size); im = im.resize((round(im.size[0] * s), round(im.size[1] * s)), Image.LANCZOS)
    return im


def dilate_rgb(im, iters=32):
    """Fills RGB under transparent texels with the nearest opaque colour (no dark/white fringe when masked or mipped)."""
    a = np.asarray(im).astype(np.float32)
    rgb, al = a[..., :3].copy(), a[..., 3]
    w = (al > 127).astype(np.float32)
    rgb *= w[..., None]
    def nb(x): return np.roll(x, 1, 0) + np.roll(x, -1, 0) + np.roll(x, 1, 1) + np.roll(x, -1, 1)
    for _ in range(iters):
        s_rgb, s_w = nb(rgb * w[..., None]), nb(w)
        fill = (w == 0) & (s_w > 0)
        rgb[fill] = s_rgb[fill] / s_w[fill][:, None]; w[fill] = 1
    rgb[w == 0] = a[..., :3][al > 127].mean(0)
    return Image.fromarray(np.concatenate([np.clip(rgb, 0, 255), al[..., None]], -1).astype(np.uint8), 'RGBA')


report = {}
for slot, (rough, metal, alpha) in SPEC.items():
    mat = bpy.data.materials[slot]
    base, nrm = imgs_of(mat)
    mat['src_base'], mat['src_nrm'] = base, nrm or ''
    im = fit(Image.open(base))
    if alpha:
        im = im.convert('RGBA')
        if slot == 'ben_browlash':      # soft brow/lash alpha mostly vanished under a 0.33 mask clip: densify it
            a = np.asarray(im).copy(); a[..., 3] = np.clip(a[..., 3].astype(np.float32) * 1.9, 0, 255).astype(np.uint8)
            im = Image.fromarray(a, 'RGBA')
        im = dilate_rgb(im)
    else:
        im = im.convert('RGB')
    im.save(f'{OUT}/{slot}_BaseColor.png')
    n = 256
    if nrm:
        nm = fit(Image.open(nrm).convert('RGB')); a = np.asarray(nm).copy(); a[..., 1] = 255 - a[..., 1]   # OpenGL -> DirectX
        Image.fromarray(a).save(f'{OUT}/{slot}_Normal_DX.png'); nsrc = os.path.basename(nrm)
    else:
        Image.new('RGB', (n, n), (128, 128, 255)).save(f'{OUT}/{slot}_Normal_DX.png'); nsrc = 'flat'
    Image.new('RGB', (n, n), (255, round(rough * 255), round(metal * 255))).save(f'{OUT}/{slot}_ORM.png')
    report[slot] = dict(base=os.path.basename(base), base_size=im.size, mode=im.mode, normal=nsrc, rough=rough, metal=metal)
    print(slot, report[slot])
# shared phase-1 library sets used by the case and the glasses frame
for lib in ('char_atlas', 'plastic_char'):
    for s in ('BaseColor', 'ORM', 'Normal_DX'):
        shutil.copy(f'{P1}/{lib}_{s}.png', f'{OUT}/{lib}_{s}.png')

# eyes: does any face sample the transparent part of the eye texture (cornea shell)?
eo = bpy.data.objects['Ben_eyes']
eb = f'{OUT}/ben_eyes_BaseColor.png'
ea = np.asarray(Image.open(eb).convert('RGBA'))[..., 3]
uvl = eo.data.uv_layers.active.data; H, W = ea.shape; tr = 0
for p in eo.data.polygons:
    u, v = np.mean([uvl[i].uv[:] for i in p.loop_indices], 0)
    if ea[min(H - 1, int((1 - v) * H)), min(W - 1, int(u * W))] < 128: tr += 1
print('eye faces on transparent texels', tr, 'of', len(eo.data.polygons))
report['eye_transparent_faces'] = tr

# ---------------------------------------------------------------- Blender preview materials from the exported files
def build_preview(mat, base_name, tint=None, alpha=False):
    nt = mat.node_tree; nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial'); p = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(p.outputs[0], out.inputs[0])
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f'{OUT}/{base_name}_BaseColor.png', check_existing=True)
    col = t.outputs['Color']
    if tint:
        c = [int(tint[i:i + 2], 16) / 255 for i in (0, 2, 4)]
        c = [x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in c]
        mx = nt.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs['Factor'].default_value = 1
        mx.inputs[7].default_value = (*c, 1); nt.links.new(col, mx.inputs[6]); col = mx.outputs[2]
    nt.links.new(col, p.inputs['Base Color'])
    if alpha:
        # Unreal Masked (clip 0.333) equivalent
        mth = nt.nodes.new('ShaderNodeMath'); mth.operation = 'GREATER_THAN'; mth.inputs[1].default_value = .333
        nt.links.new(t.outputs['Alpha'], mth.inputs[0]); nt.links.new(mth.outputs[0], p.inputs['Alpha'])
    o = nt.nodes.new('ShaderNodeTexImage'); o.image = bpy.data.images.load(f'{OUT}/{base_name}_ORM.png', check_existing=True)
    o.image.colorspace_settings.name = 'Non-Color'
    sp = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs['Color'], sp.inputs[0])
    nt.links.new(sp.outputs[1], p.inputs['Roughness']); nt.links.new(sp.outputs[2], p.inputs['Metallic'])
    n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f'{OUT}/{base_name}_Normal_DX.png', check_existing=True)
    n.image.colorspace_settings.name = 'Non-Color'
    # DirectX -> OpenGL for Blender: invert green
    sep = nt.nodes.new('ShaderNodeSeparateColor'); com = nt.nodes.new('ShaderNodeCombineColor'); inv = nt.nodes.new('ShaderNodeMath')
    inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1
    nt.links.new(n.outputs['Color'], sep.inputs[0]); nt.links.new(sep.outputs[1], inv.inputs[1])
    nt.links.new(sep.outputs[0], com.inputs[0]); nt.links.new(inv.outputs[0], com.inputs[1]); nt.links.new(sep.outputs[2], com.inputs[2])
    nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(com.outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], p.inputs['Normal'])
    if mat.name == 'ben_skin':
        p.inputs['Subsurface Weight'].default_value = .08; p.inputs['Subsurface Radius'].default_value = (1.0, .35, .2)
        p.inputs['Subsurface Scale'].default_value = .012
    try: mat.surface_render_method = 'DITHERED'
    except Exception: pass


for slot, (_, _, alpha) in SPEC.items(): build_preview(bpy.data.materials[slot], slot, alpha=alpha)
build_preview(bpy.data.materials['char_atlas'], 'char_atlas')
build_preview(bpy.data.materials['plastic_char__D9A12B'], 'plastic_char', tint='D9A12B')
json.dump(report, open(f'{W_DIR}/tex_report.json', 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/ben.blend')
