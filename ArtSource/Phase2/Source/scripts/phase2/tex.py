"""Step 4 (Phase 2, any character; from scripts/mpfb_ingame/tex.py): per-slot texture sets for the Unreal master material
(BaseColor sRGB [+alpha], ORM linear, Normal_DX) and Blender preview materials rebuilt from exactly those files.
Hair (fix for Ben's grey crown patch): ORM is no longer a flat 1/0.6/0. AO comes from the strand texture (dark gaps and
under-layers ~0.5), roughness 0.83-0.95 follows the strands, and a strand normal map is derived from the texture when
the hair has none. Flat 0.6 roughness on the near-horizontal crown cards gave a broad sky reflection (grey sheen).
Usage: python -I tex.py <Name>   (work/char.blend in place)"""
import bpy, os, sys, shutil, json, numpy as np
from PIL import Image, ImageFilter
NAME = sys.argv[-1]; low = NAME.lower()
OUT = f'/home/claude/art/phase2/{NAME}/textures'; os.makedirs(OUT, exist_ok=True)
P1 = '/home/claude/art/phase1/textures'
W_DIR = f'/home/claude/art/phase2/build/{NAME}/work'
bpy.ops.wm.open_mainfile(filepath=f'{W_DIR}/char.blend')
Image.MAX_IMAGE_PIXELS = None
ROUGH = {'skin': .55, 'eyes': .22, 'browlash': .8, 'hair': .85, 'outfit': .85, 'jacket': .85, 'shoes': .55, 'hat': .8}
OVERRIDE = {'ben_shoes': .55, 'ria_shoes': .45, 'sam_shoes': .4, 'maya_shoes': .7, 'june_shoes': .7, 'dot_shoes': .7,
            'cal_shoes': .55, 'maya_jacket': .92}
SPEC = {}
USED = {m for o in bpy.data.objects if o.type == 'MESH' for m in o.data.materials}
for m in USED:
    if m.name.startswith(low + '_'):
        role = m.name[len(low) + 1:]
        SPEC[m.name] = (OVERRIDE.get(m.name, ROUGH.get(role, .85)), 0, role in ('hair', 'browlash'))
MAXS = 2048


def imgs_of(mat):
    if 'src_base' in mat:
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


def box(a, r):
    out = a.astype(np.float32)
    for ax in (0, 1):
        c = np.cumsum(np.pad(out, [(r + 1, r) if k == ax else (0, 0) for k in range(out.ndim)], mode='edge'), axis=ax)
        n = out.shape[ax]
        out = (np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=ax) - np.take(c, np.arange(0, n), axis=ax)) / (2 * r + 1)
    return out


def hair_maps(src_rgba, size=1024, have_normal=False):
    """AO + roughness (+ strand normal) from the hair colour texture."""
    a = np.asarray(src_rgba.resize((size, size), Image.LANCZOS)).astype(np.float32) / 255
    L = (a[..., :3] ** 2.2) @ np.array([.2126, .7152, .0722]); al = a[..., 3]
    op = al > .5
    ref = np.percentile(L[op], 90) if op.any() else 1
    Ln = np.clip(L / max(ref, 1e-5), 0, 1.2)
    lf = box(Ln, 12)                                       # large-scale: under-layers / clumps are darker
    ao = np.clip(.45 + .55 * np.clip(lf, 0, 1) ** .7, .45, 1.0) * np.clip(.75 + .25 * np.clip(Ln / np.maximum(lf, 1e-3), 0, 1.3), 0, 1)
    ao = np.where(op, ao, .6)
    rough = np.clip(.95 - .12 * np.clip(Ln, 0, 1), .83, .95)        # strand highlights slightly glossier, gaps matte
    orm = np.dstack([ao, rough, np.zeros_like(ao)])
    nrm = None
    if not have_normal:
        h = box(Ln, 1)
        gy, gx = np.gradient(h)
        k = 3.0
        nx, ny, nz = -gx * k, -gy * k, np.ones_like(h)                 # image rows go down: -gy is OpenGL green (v up)
        ln = np.sqrt(nx * nx + ny * ny + nz * nz)
        nrm = np.dstack([nx / ln, ny / ln, nz / ln]) * .5 + .5
        nrm[~op] = (.5, .5, 1.0)
    return orm, nrm


report = {}
for slot, (rough, metal, alpha) in SPEC.items():
    mat = bpy.data.materials[slot]
    base, nrm = imgs_of(mat)
    mat['src_base'], mat['src_nrm'] = base, nrm or ''
    im = fit(Image.open(base))
    src_rgba = im.convert('RGBA')
    if alpha:
        im = im.convert('RGBA')
        if slot.endswith('_browlash'):      # soft brow/lash alpha mostly vanished under a 0.33 mask clip: densify it
            a = np.asarray(im).copy(); a[..., 3] = np.clip(a[..., 3].astype(np.float32) * 1.9, 0, 255).astype(np.uint8)
            im = Image.fromarray(a, 'RGBA')
        im = dilate_rgb(im)
    else:
        im = im.convert('RGB')
    im.save(f'{OUT}/{slot}_BaseColor.png')
    n = 256
    gen_n = None
    if slot.endswith('_hair'):
        orm, gen_n = hair_maps(src_rgba, have_normal=bool(nrm))
        Image.fromarray((orm * 255 + .5).astype(np.uint8)).save(f'{OUT}/{slot}_ORM.png')
        rough = 'map %.2f-%.2f' % (orm[..., 1].min(), orm[..., 1].max())
    else:
        Image.new('RGB', (n, n), (255, round(rough * 255), round(metal * 255))).save(f'{OUT}/{slot}_ORM.png')
    if nrm:
        nm = fit(Image.open(nrm).convert('RGB')); a = np.asarray(nm).copy(); a[..., 1] = 255 - a[..., 1]   # OpenGL -> DirectX
        Image.fromarray(a).save(f'{OUT}/{slot}_Normal_DX.png'); nsrc = os.path.basename(nrm)
    elif gen_n is not None:
        a = (gen_n * 255 + .5).astype(np.uint8); a[..., 1] = 255 - a[..., 1]
        Image.fromarray(a).save(f'{OUT}/{slot}_Normal_DX.png'); nsrc = 'generated from strand texture (1024)'
    else:
        Image.new('RGB', (n, n), (128, 128, 255)).save(f'{OUT}/{slot}_Normal_DX.png'); nsrc = 'flat'
    report[slot] = dict(base=os.path.basename(base), base_size=im.size, mode=im.mode, normal=nsrc, rough=rough, metal=metal)
    print(slot, report[slot])

# shared Phase 1 library sets (bags, char_atlas)
libs = {}
for m in bpy.data.materials:
    if m.users and not m.name.startswith(low + '_') and m.name != 'Dots Stroke':
        lib = m.name.split('__')[0]
        if os.path.exists(f'{P1}/{lib}_BaseColor.png'):
            libs[m.name] = lib
            for s in ('BaseColor', 'ORM', 'Normal_DX'):
                shutil.copy(f'{P1}/{lib}_{s}.png', f'{OUT}/{lib}_{s}.png')
print('library slots', libs)

eo = bpy.data.objects[f'{NAME}_eyes']
ea = np.asarray(Image.open(f'{OUT}/{low}_eyes_BaseColor.png').convert('RGBA'))[..., 3]
uvl = eo.data.uv_layers.active.data; H, W = ea.shape; tr = 0
for p in eo.data.polygons:
    u, v = np.mean([uvl[i].uv[:] for i in p.loop_indices], 0)
    if ea[min(H - 1, int((1 - v) * H)), min(W - 1, int(u * W))] < 128: tr += 1
print('eye faces on transparent texels', tr, 'of', len(eo.data.polygons))
report['eye_transparent_faces'] = tr


def build_preview(mat, base_name, tint=None, alpha=False, sss=0.0):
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
    o = nt.nodes.new('ShaderNodeTexImage'); o.image = bpy.data.images.load(f'{OUT}/{base_name}_ORM.png', check_existing=True)
    o.image.colorspace_settings.name = 'Non-Color'
    sp = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs['Color'], sp.inputs[0])
    # AO multiplies base colour (Unreal's AO only affects indirect light; this is a slightly stronger preview)
    mao = nt.nodes.new('ShaderNodeMix'); mao.data_type = 'RGBA'; mao.blend_type = 'MULTIPLY'; mao.inputs['Factor'].default_value = 1
    nt.links.new(col, mao.inputs[6]); nt.links.new(sp.outputs[0], mao.inputs[7]); col = mao.outputs[2]
    nt.links.new(col, p.inputs['Base Color'])
    if alpha:
        mth = nt.nodes.new('ShaderNodeMath'); mth.operation = 'GREATER_THAN'; mth.inputs[1].default_value = .333
        nt.links.new(t.outputs['Alpha'], mth.inputs[0]); nt.links.new(mth.outputs[0], p.inputs['Alpha'])
    nt.links.new(sp.outputs[1], p.inputs['Roughness']); nt.links.new(sp.outputs[2], p.inputs['Metallic'])
    n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f'{OUT}/{base_name}_Normal_DX.png', check_existing=True)
    n.image.colorspace_settings.name = 'Non-Color'
    sep = nt.nodes.new('ShaderNodeSeparateColor'); com = nt.nodes.new('ShaderNodeCombineColor'); inv = nt.nodes.new('ShaderNodeMath')
    inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1
    nt.links.new(n.outputs['Color'], sep.inputs[0]); nt.links.new(sep.outputs[1], inv.inputs[1])
    nt.links.new(sep.outputs[0], com.inputs[0]); nt.links.new(inv.outputs[0], com.inputs[1]); nt.links.new(sep.outputs[2], com.inputs[2])
    nm = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(com.outputs[0], nm.inputs['Color']); nt.links.new(nm.outputs[0], p.inputs['Normal'])
    if sss:
        p.inputs['Subsurface Weight'].default_value = sss; p.inputs['Subsurface Radius'].default_value = (1.0, .35, .2)
        p.inputs['Subsurface Scale'].default_value = .012
    try: mat.surface_render_method = 'DITHERED'
    except Exception: pass


for slot, (_, _, alpha) in SPEC.items(): build_preview(bpy.data.materials[slot], slot, alpha=alpha, sss=.08 if slot.endswith('_skin') else 0)
for mname, lib in libs.items():
    build_preview(bpy.data.materials[mname], lib, tint=mname.split('__')[1] if '__' in mname else None)
json.dump(report, open(f'{W_DIR}/tex_report.json', 'w'), indent=1)
bpy.ops.wm.save_as_mainfile(filepath=f'{W_DIR}/char.blend')
