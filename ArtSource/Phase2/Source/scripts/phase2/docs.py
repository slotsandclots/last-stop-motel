"""Writes SLOTS.md and ASSETS.md for each Phase 2 character from the build/tex/rig reports. python3 docs.py [Names]"""
import json, glob, sys, os
sys.path.insert(0, '/home/claude/art/scripts/phase2')
from chars2 import ORDER
from PIL import Image
META = {}
for f in glob.glob('/home/claude/mpfbx/packs/*/packs/*.json'):
    for k, v in json.load(open(f)).items(): META[k] = dict(pack=os.path.basename(f)[:-5], author=v.get('author'), license=v.get('license'), src=v.get('source', ''))
B = '/home/claude/art/phase2'
ROLE = {'skin': 'body (head, neck, hands, visible skin)', 'eyes': 'eyes (cornea shell removed)', 'browlash': 'eyebrows + eyelashes (cards)',
        'hair': 'hair (cards)', 'outfit': 'clothes', 'jacket': 'jacket / sweater', 'shoes': 'shoes', 'hat': 'fedora'}
for n in (sys.argv[1:] or ORDER):
    W = f'{B}/build/{n}/work'; low = n.lower()
    tex = json.load(open(f'{W}/tex_report.json')); rig = json.load(open(f'{W}/rig_report.json')); bj = json.load(open(f'{B}/build/{n}/build.json'))
    users = {}
    for mname, m in rig['meshes'].items():
        for s in m['slots']: users.setdefault(s, []).append(mname.replace(n + '_', ''))
    L = [f'# SK_{n} material slots ({len(rig["slots"])})', '',
         'Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` '
         '(BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `' + low + '_*` sets are untinted (colour baked in). '
         'Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.', '',
         '| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |', '|---|---|---|---|---|---|']
    for s in rig['slots']:
        meshes = ', '.join(sorted(users.get(s, [])))
        if s in tex:
            t = tex[s]; sz = 'x'.join(map(str, t['base_size']))
            orm = f"per-texel map: AO from strand texture, rough {t['rough'][4:]}" if s.endswith('_hair') else f"256² flat: 1 / {t['rough']} / {t['metal']}"
            nm = t['normal'] if t['normal'] in ('flat',) or 'generated' in t['normal'] else f"{sz} (from {t['normal']})"
            blend = '**Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33)' if t['mode'] == 'RGBA' else 'Opaque'
            L.append(f"| `{s}` | {meshes} | {sz}, {t['mode']}{' (alpha mask, RGB dilated)' if t['mode'] == 'RGBA' else ''} | {orm} | {nm} | {blend} |")
        else:
            lib = s.split('__')[0]; tint = s.split('__')[1] if '__' in s else 'none'
            L.append(f"| `{s}` | {meshes} | Phase 1 `{lib}` | Phase 1 | Phase 1 | Opaque, tint {tint} |")
    L += ['', f"Triangles {rig['tris_total']:,} (FBX meshes), rest height {rig['rest_height_m']} m (top of hair/hat/scarf), soles at z = {rig['rest_min_z']} m, "
          f"{rig['bones']} bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.", '',
          '| Mesh | Tris | Max influences | Unweighted verts |', '|---|---|---|---|']
    for mname, m in sorted(rig['meshes'].items()):
        L.append(f"| {mname} | {m['tris']:,} | {m['max_influences']} | {m['unweighted']} |")
    L += ['', 'Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, camera, cleaning cloth, bag trims.']
    if n == 'Dot': L += ['', 'The `dot_browlash` atlas (2048x2048) also holds the front/temple/nape hair strip (upper right) and the headscarf cloth with baked fold shading (lower right). The smock skirt, apron and bow are part of `Dot_outfit` and use two painted patches of the `dot_outfit` atlas.']
    open(f'{B}/{n}/SLOTS.md', 'w').write('\n'.join(L) + '\n')
    # ---------------- ASSETS
    A = [f'# {n}: assets and licences', '', 'Every third-party asset is **CC0** (licence and author from each MakeHuman pack\'s own `packs/<pack>.json`). '
         'No CC-BY asset is used (the CC-BY hairs `o4saken_long01`, `elvs_reverse_french_braid_bun` and the CC-BY `culturalibre_heroine_boots_4` are excluded).', '',
         '| Use | Asset | Pack | Author | Licence | Changes |', '|---|---|---|---|---|---|']
    from chars2 import CHARS
    for a in bj['assets']:
        key = a['asset']; m = META.get(key, {})
        if n == 'Dot' and a['kind'] == 'hair': continue
        if a['kind'] == 'earrings': key = f"modelled in script (2 gold {CHARS[n]['earrings'].get('style', 'hoop')} earrings, char_atlas gold)"
        lic = m.get('license') or ('CC0' if a['pack'] in ('mpfb add-on data',) else ('own' if a['pack'] == 'own' else '?'))
        key = key.replace('"', '')
        auth = m.get('author') or ('MakeHuman team' if a['pack'] == 'mpfb add-on data' else ('Last Stop Motel (script)' if a['pack'] == 'own' else '?'))
        pack = m.get('pack') or a['pack']
        if a['kind'] == 'basemesh+targets+rig': pack, lic = 'MPFB 2.0.18 add-on data', 'CC0'
        ch = {'skin': 'tinted to the brief colour (face mean), softened, scalp under the hair darkened' + (', beard painted' if 'Ben' == n or n == 'Sam' else ''),
              'hair': 'recoloured, AO/roughness/normal maps derived', 'eyes': 'iris recoloured + enlarged, cornea removed',
              'eyebrows': 'recoloured, atlased with lashes', 'eyelashes': 'recoloured, atlased with brows'}.get(a['kind'], 'recoloured / faces removed per region' if a['kind'] not in ('headscarf', 'earrings') else '')
        A.append(f"| {a['kind']} | `{key}` | {pack} | {auth} | {lic} | {ch} |")
    if n == 'Dot':
        A.append('| smock skirt, apron, bow | modelled in script, joined to the outfit mesh | - | Last Stop Motel (script) | own | - |')
        A.append('| hair | `rehmanpolanski_hair_bun_brown` used only to shape the headscarf volume, mesh not exported | hair01 | RehmanPolanski | CC0 | - |')
        A.append('| A_IdleStaff, A_Clean | Phase 1 clips (own, `phase1/anims`), retargeted | - | Last Stop Motel | own | caddy arm re-solved, feet locked |')
        A.append('| A_Walk upper body | Quaternius Universal Animation Library `Walk_Loop` | UAL1 | Quaternius | CC0 | damped, legs procedural |')
    else:
        A.append('| A_Idle, A_Walk, A_Hurry upper body | Quaternius Universal Animation Library `Idle_Loop`, `Walk_Loop`, `Jog_Fwd_Loop` | UAL1 | Quaternius | CC0 | retargeted, bag arm IK, A_Hurry legs procedural |')
    A.append(f'| bag / caddy | `{n}_Prop` from Phase 1 (`phase1/characters/{n}/{n}.blend`) | - | Last Stop Motel | own | re-skinned 100% to hand_r |')
    A += ['', 'MakeHuman / MPFB data: basemesh hm08 (CC0 since 2020), targets and the game_engine rig weights (`"license": "CC0"`).']
    open(f'{B}/{n}/ASSETS.md', 'w').write('\n'.join(A) + '\n')
    print('docs', n)
