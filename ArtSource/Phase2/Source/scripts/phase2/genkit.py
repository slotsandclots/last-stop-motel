"""Generated guests: shared-texture helpers (no bpy at import). Texture/slot convention:
  _Shared/textures/<base>_{BaseColor,ORM,Normal_DX}.png, slot = <base>__<HEX>; Unreal MI Tint = sRGB->linear(HEX) x BaseColor.
Neutral bases are light grey (garments/hair/brows: luminance-only), skin keeps its chroma detail but its face mean is
neutral. meta/<base>.json records the linear mean of each tintable region so a target colour maps to a tint HEX."""
import os, json, numpy as np
from PIL import Image
import sys
sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import texkit as T

GEN = '/home/claude/art/phase2/generated'
TEX = f'{GEN}/_Shared/textures'
META = f'{GEN}/build/shared_meta'
P1 = '/home/claude/art/phase1/textures'
NEUTRAL = 'E7E7E7'          # linear ~0.80: garment / hair / brow neutral (median)
SKIN_MEAN = .70             # linear face MEDIAN of the neutral skin bases
LIBS = ('char_atlas', 'leather', 'plastic_char', 'fabric_twill', 'fabric_cotton')
os.makedirs(TEX, exist_ok=True); os.makedirs(META, exist_ok=True)


def lin2hex(lin):
    s = T.to_srgb(np.clip(np.asarray(lin, np.float32), 0, 1))
    return ''.join('%02X' % int(round(float(c) * 255)) for c in s)


def tint_hex(target_hex, base_mean_lin):
    """HEX whose linear value x the base region mean gives the target colour (clamped to 1)."""
    t = T.to_lin(T.hexrgb(target_hex)); m = np.maximum(np.asarray(base_mean_lin, np.float32), 1e-4)
    return lin2hex(np.clip(t / m, 0, 1))


def meta(base):
    p = f'{META}/{base}.json'
    return json.load(open(p)) if os.path.exists(p) else None


def have(base):
    return all(os.path.exists(f'{TEX}/{base}_{s}.png') for s in ('BaseColor', 'ORM', 'Normal_DX')) and (base in LIBS or meta(base) is not None)


def save_png(a, path, mode):
    """a float 0..1 (H,W,C)"""
    im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8))
    if mode == 'RGB' and im.mode == 'RGBA': im = im.convert('RGB')
    im.save(path, optimize=True)


def flat_orm(base, rough, metal=0.0, ao=1.0):
    Image.new('RGB', (64, 64), (round(ao * 255), round(rough * 255), round(metal * 255))).save(f'{TEX}/{base}_ORM.png')


def flat_normal(base):
    Image.new('RGB', (64, 64), (128, 128, 255)).save(f'{TEX}/{base}_Normal_DX.png')


def normal_from_gl(base, src, size):
    im = Image.open(src).convert('RGB')
    if im.size != (size, size): im = im.resize((size, size), Image.LANCZOS)
    a = np.asarray(im).copy(); a[..., 1] = 255 - a[..., 1]
    Image.fromarray(a).save(f'{TEX}/{base}_Normal_DX.png', optimize=True)


def dilate_rgb(a, iters=32):
    """a float RGBA 0..1: fill RGB under transparent texels with the nearest opaque colour (no fringe when masked/mipped)."""
    rgb, al = a[..., :3].copy(), a[..., 3]
    w = (al > .5).astype(np.float32); rgb *= w[..., None]
    def nb(x): return np.roll(x, 1, 0) + np.roll(x, -1, 0) + np.roll(x, 1, 1) + np.roll(x, -1, 1)
    for _ in range(iters):
        s_rgb, s_w = nb(rgb * w[..., None]), nb(w)
        fill = (w == 0) & (s_w > 0)
        rgb[fill] = s_rgb[fill] / s_w[fill][:, None]; w[fill] = 1
    if (al > .5).any(): rgb[w == 0] = a[..., :3][al > .5].mean(0)
    return np.concatenate([rgb, al[..., None]], -1)


def box(a, r):
    out = a.astype(np.float32)
    for ax in (0, 1):
        c = np.cumsum(np.pad(out, [(r + 1, r) if k == ax else (0, 0) for k in range(out.ndim)], mode='edge'), axis=ax)
        n = out.shape[ax]
        out = (np.take(c, np.arange(2 * r + 1, 2 * r + 1 + n), axis=ax) - np.take(c, np.arange(0, n), axis=ax)) / (2 * r + 1)
    return out


def hair_maps(a, size=1024, have_normal=False):
    """(as phase2/tex.py) AO + roughness (+ strand normal) from a hair colour texture (float RGBA)."""
    im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8), 'RGBA').resize((size, size), Image.LANCZOS)
    a = np.asarray(im).astype(np.float32) / 255
    L = (a[..., :3] ** 2.2) @ np.array([.2126, .7152, .0722]); al = a[..., 3]
    op = al > .5
    ref = np.percentile(L[op], 90) if op.any() else 1
    Ln = np.clip(L / max(ref, 1e-5), 0, 1.2)
    lf = box(Ln, 12)
    ao = np.clip(.45 + .55 * np.clip(lf, 0, 1) ** .7, .45, 1.0) * np.clip(.75 + .25 * np.clip(Ln / np.maximum(lf, 1e-3), 0, 1.3), 0, 1)
    ao = np.where(op, ao, .6)
    rough = np.clip(.95 - .12 * np.clip(Ln, 0, 1), .83, .95)
    orm = np.dstack([ao, rough, np.zeros_like(ao)])
    nrm = None
    if not have_normal:
        h = box(Ln, 1); gy, gx = np.gradient(h); k = 3.0
        nx, ny, nz = -gx * k, -gy * k, np.ones_like(h)
        ln = np.sqrt(nx * nx + ny * ny + nz * nz)
        nrm = np.dstack([nx / ln, ny / ln, nz / ln]) * .5 + .5
        nrm[~op] = (.5, .5, 1.0)
    return orm, nrm


def split_slot(name):
    return (name.split('__')[0], name.split('__')[1]) if '__' in name else (name, None)


def build_preview(bpy, mat, base, tint=None, alpha=False, sss=0.0):
    """Blender preview material from exactly the shared files (BaseColor x Tint, ORM, Normal_DX), as phase2/tex.py."""
    nt = mat.node_tree; nt.nodes.clear()
    out = nt.nodes.new('ShaderNodeOutputMaterial'); p = nt.nodes.new('ShaderNodeBsdfPrincipled')
    nt.links.new(p.outputs[0], out.inputs[0])
    t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(f'{TEX}/{base}_BaseColor.png', check_existing=True)
    col = t.outputs['Color']
    if tint and tint != 'FFFFFF':
        c = [float(x) for x in T.to_lin(T.hexrgb(tint))]
        mx = nt.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs['Factor'].default_value = 1
        mx.inputs[7].default_value = (*c, 1); nt.links.new(col, mx.inputs[6]); col = mx.outputs[2]
    o = nt.nodes.new('ShaderNodeTexImage'); o.image = bpy.data.images.load(f'{TEX}/{base}_ORM.png', check_existing=True)
    o.image.colorspace_settings.name = 'Non-Color'
    sp = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(o.outputs['Color'], sp.inputs[0])
    mao = nt.nodes.new('ShaderNodeMix'); mao.data_type = 'RGBA'; mao.blend_type = 'MULTIPLY'; mao.inputs['Factor'].default_value = 1
    nt.links.new(col, mao.inputs[6]); nt.links.new(sp.outputs[0], mao.inputs[7]); col = mao.outputs[2]
    nt.links.new(col, p.inputs['Base Color'])
    if alpha:
        mth = nt.nodes.new('ShaderNodeMath'); mth.operation = 'GREATER_THAN'; mth.inputs[1].default_value = .333
        nt.links.new(t.outputs['Alpha'], mth.inputs[0]); nt.links.new(mth.outputs[0], p.inputs['Alpha'])
    nt.links.new(sp.outputs[1], p.inputs['Roughness']); nt.links.new(sp.outputs[2], p.inputs['Metallic'])
    n = nt.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f'{TEX}/{base}_Normal_DX.png', check_existing=True)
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
