"""Generated guests docs: look.json per guest, generated/ASSETS.md, generated/README.md (called by generate.py)."""
import json, os, glob
import p2ctx as X
import gen_pools as P

META = {}
for f in glob.glob('/home/claude/mpfbx/packs/*/packs/*.json'):
    for k, v in json.load(open(f)).items():
        if isinstance(v, dict): META[k] = dict(pack=os.path.basename(f)[:-5], author=v.get('author'), license=v.get('license'))


def collect(plan, state):
    G = X.GEN; rows = []; used = {}
    for name, sex, age, group, sub in plan:
        sp_p = f'{G}/build/specs/{name}.json'
        if not os.path.exists(sp_p) or not os.path.exists(f'{X.work_dir(name)}/rig_report.json'): continue
        S = json.load(open(sp_p)); sp = S['spec']; q = state.get(name, {}).get('qa', {})
        b = json.load(open(f'{X.build_dir(name)}/build.json'))
        for a in b['assets']:
            used.setdefault((a['kind'], a['asset']), set()).add(name)
        if sp['bag']: used.setdefault(('bag', f"{sp['bag']['src']}_Prop"), set()).add(name)
        look = dict(name=name, seed=sp['seed'], sub_seed=sp['sub_seed'], attempt=sp['attempt'], sex=sp['sex'], age=sp['age'],
                    ethnicity_group=sp['group'], race_macros=sp['phenotype']['race'], height_m=q.get('height_m'),
                    phenotype=sp['phenotype'], face_targets=sp['targets'], look=sp['look'],
                    assets=dict(skin=sp['skin_src'], beard=sp['beard'], eyes=sp['iris'], eyebrows=sp['brow'], eyelashes=sp['lash'],
                                hair=sp['hair'] or 'bald', receding=sp['recede'], garments=[g['asset'] for g in sp['garments']],
                                shoes=sp['shoes']['mhclo'].split('/')[0], glasses=sp['glasses']['mhclo'].split('/')[0] if sp['glasses'] else None,
                                hat=sp['hat']['mhclo'].split('/')[0] if sp['hat'] else None, earrings=bool(sp['earrings']),
                                bag=f"Phase 1 {sp['bag']['src']}_Prop ({sp['bag']['lib']})" if sp['bag'] else None),
                    colours=S['colours'], slots=q.get('slot_names'), tris=q.get('tris'), hurry_cycle_m=q.get('hurry_cycle'),
                    qa=dict(ok=q.get('ok'), verify=q.get('verify'), max_influences=q.get('max_infl'), unweighted=q.get('unweighted'),
                            lowest_foot_z=q.get('lowest_foot_z'), bag_verts_inside=q.get('bag_inside'), hair_through_hat=q.get('hair_through_hat'),
                            clipping=q.get('clipping'), inward_area_fraction=q.get('inward'),
                            rejected_attempts=state.get(name, {}).get('rejected', [])))
        if sp.get('who'): look['who'] = sp['who']
        json.dump(look, open(f'{X.out_dir(name)}/look.json', 'w'), indent=1)
        rows.append(look)
    return rows, used


def asset_rows(used):
    L = []
    for (kind, asset), gs in sorted(used.items()):
        m = META.get(asset, {})
        if kind == 'basemesh+targets+rig': pack, auth, lic = 'MPFB 2.0.18 add-on data', 'MakeHuman team', 'CC0'
        elif kind == 'bag': pack, auth, lic = 'phase1/characters', 'Last Stop Motel', 'own'
        elif kind == 'earrings': pack, auth, lic = '-', 'Last Stop Motel (modelled in script)', 'own'
        else: pack, auth, lic = m.get('pack', '?'), m.get('author', '?'), m.get('license', '?')
        L.append(f"| {kind} | `{asset}` | {pack} | {auth} | {lic} | {', '.join(sorted(gs))} |")
    return L


BR = '\n## Named people from fixed briefs'


def write_briefs(plan, state):
    """look.json per brief guest + a section at the end of README.md / ASSETS.md (the G guests' files stay as they are)"""
    G = X.GEN; rows, used = collect(plan, state)
    A = [BR, '', '| Use | Asset | Pack | Author | Licence | People |', '|---|---|---|---|---|---|'] + asset_rows(used)
    A += ['', '`toigo_maga_hat` is used only as a plain cap shape: its lettering is painted out of the shared texture (`gen_hat_trucker_cap`).',
          'A_IdleStaff / A_Serve / A_Nap: UAL1 `Idle_Loop` (Quaternius, CC0) + procedural arms, slump and breathing.']
    R = [BR, '', '`generate.py --briefs [--only Opal,Gus]` pins the attributes in `gen_briefs.py` and lets the seed fill the rest; same steps, checks, '
         'layout and shared textures, state in `build/state_briefs.json`. New ids also go in `p2ctx.BRIEF_IDS`. Review: `genreview.py briefs|clerk`. '
         'The clerk has no bag and no A_Hurry (`anim_clerk.py`: A_IdleStaff, A_Serve over a 1.05 m counter, A_Nap).', '',
         '| Id | Who | Height m | Tris | Slots | A_Hurry CYCLE m | QA |', '|---|---|---|---|---|---|---|']
    for r in rows:
        R.append(f"| {r['name']} | {r.get('who')}, {r['sex']} {r['age']} | {r['height_m']} | {r['tris'] or 0:,} | {len(r['slots'] or [])} | {r['hurry_cycle_m'] or 'n/a'} | {'OK' if r['qa']['ok'] else 'FAIL'} |")
    for fn, T in (('ASSETS.md', A), ('README.md', R)):
        s = open(f'{G}/{fn}').read().split(BR)[0].rstrip('\n') + '\n'
        open(f'{G}/{fn}', 'w').write(s + '\n'.join(T) + '\n')
    print('brief docs written for', len(rows))


def write(plan, state):
    G = X.GEN; rows, used = collect(plan, state)
    # ---------------------------------------------------------------- ASSETS.md
    L = ['# Generated guests: assets and licences', '',
         'Every third-party asset is **CC0** (licence and author from each MakeHuman pack\'s `packs/<pack>.json`). The CC-BY hairs '
         '`o4saken_long01`, `elvs_reverse_french_braid_bun` and the CC-BY `culturalibre_heroine_boots_4` are excluded from every pool.', '',
         '| Use | Asset | Pack | Author | Licence | Guests |', '|---|---|---|---|---|---|']
    L += asset_rows(used)
    L += ['| A_Idle, A_Hurry upper body | Quaternius Universal Animation Library `Idle_Loop`, `Jog_Fwd_Loop` | UAL1 | Quaternius | CC0 | all |',
          '| bag fabrics, char_atlas | Phase 1 library textures (`phase1/textures`) | - | Last Stop Motel | own | all |', '',
          'Changes: every source texture is neutralised once into `_Shared/textures` (garments, hair, brows: luminance only, light grey; '
          'skin: face median neutral, highlights compressed, make-up chroma limited, painted male stubble smoothed, optional painted '
          'stubble/beard variant); per guest colour comes only from the slot tint. Garments are split into tint slots by face labels; '
          'hair cut under hats, receding hairline (vertex deletion), scalp cap shell under the hair, cornea and glasses lenses removed.']
    open(f'{G}/ASSETS.md', 'w').write('\n'.join(L) + '\n')
    # ---------------------------------------------------------------- README.md
    tex = sorted({os.path.basename(p).rsplit('_', 1)[0].replace('_Normal', '') for p in glob.glob(f'{X.SHARED_TEX}/*.png')})
    R = ['# Generated guests (normal motel guests)', '',
         'The named cast (Ben, June, Maya, Ria, Cal, Sam, Dot) stays hand-made in `phase2/<Name>/`. Normal guests come from a seeded '
         'generator that reuses the same MPFB 2 + CC0 pipeline (prep / anim / bag / export / measure / verify / checks) with a '
         'generator-specific build step and shared textures.', '',
         '## Run', '', '```', 'cd /home/claude/art/scripts/phase2',
         '/home/claude/bvenv/bin/python -I generate.py --seed 66 --count 12 --jobs 3      # this set',
         '/home/claude/bvenv/bin/python -I generate.py --seed 67 --count 30 --jobs 3      # more guests: new seed and/or count',
         '/home/claude/bvenv/bin/python -I generate.py --seed 66 --count 12 --only G04    # rebuild one guest',
         '/home/claude/bvenv/bin/python -I genreview.py lineup|counters|mixed|faces [Gnn...] # review renders -> review/', '```', '',
         'A guest takes ~20 s (3 in parallel, CPU only); new shared textures ~5 s each. Everything is deterministic from the seed: '
         'guest i gets sub-seed `seed*1000+i`; a guest that fails QA, or repeats another guest\'s look in the same main colour, '
         'is resampled with `+100000` per attempt (recorded in `look.json`). `build/state.json` remembers attempts; delete it for a clean run.', '',
         '## Output', '',
         '- `Gnn/SK_Gnn.fbx`, `Gnn/anims/A_Idle.fbx` (holding the bag), `Gnn/anims/A_Hurry.fbx` (foot-locked, CYCLE ~2.94 m as the cast), '
         '`Gnn/GAITS.md`, `Gnn/look.json` (seed, sub-seed, sex, age, height, assets, colours, slots, QA), `Gnn/Gnn.blend` (preview, '
         'textures referenced from `_Shared`). Same rig, facing (+X), Root/Armature and FBX settings as the cast. No per-guest textures.',
         '- `_Shared/textures/<base>_{BaseColor,ORM,Normal_DX}.png`: one neutral set per source asset + variant. '
         f'{len(tex)} sets now.',
         '- `build/` (not for the repo): specs, logs, work files, shared-texture metadata (`shared_meta/`: region means and garment face labels).', '',
         '## Slots and tints (Unreal)', '',
         'Slot name `<base>__<HEX>`: MI parent per base texture set, **Tint = sRGB->linear(HEX) multiplied with BaseColor**. '
         'HEX = target colour / measured mean of that region of the neutral base (so the tinted region averages to the target colour). '
         '`gen_eyes_*__FFFFFF` are pre-coloured (tint white). Bases ending `_hair` or `_browlash` are **masked + two-sided** '
         '(the scalp cap shell `Gnn_scalp` also uses the hair slot, on an opaque texel). `char_atlas` and the bag fabrics '
         '(`leather__HEX`, `fabric_twill__HEX`, ...) are the Phase 1 library sets with the Phase 1 tint convention. '
         'Multi-colour garments are split per face label into several slots on the same base (jacket / shirt / jeans ...); ties go to a '
         '`char_atlas` swatch. Guests have 7-10 slots.', '',
         '## Pools and rules (`gen_pools.py`)', '',
         '- Sex alternates, ages stratified 20-35 / 36-54 / 55-72, ethnicity groups (caucasian, african, asian, mixed) cycled; MPFB race '
         'macros, skin tone, hair and iris colours per group; greys from 48+ (always from 58).',
         '- Face: the cast\'s stylised head base + one head shape + 9 random signed targets (nose, mouth, chin, cheeks, brows, ears ...) '
         'within natural ranges, group tendencies, age targets from 45, weight targets; `face_ok` rejects specs with more than 3 strong '
         'offsets or too much total offset.',
         '- Skin source by sex / age band / light-dark family; men: 30 % painted beard (not with grey hair), 25 % stubble.',
         '- Hair per sex (with age / group limits); men 50+: 30 % bald, 55 % of short cuts receding.',
         '- Looks per sex/age (`LOOKS`), colours from the Route 66 palette `PAL` by role (`ROLE_COLOURS`) with rules: at most one saturated '
         'large garment, no repeated colour, at most one muted colour (mostly), never two pale large garments.',
         '- Shoes per sex (no sneakers with dresses / suits), glasses 20 % (45 % over 45), hats ~17 % (hair cut under the hat), '
         'earrings 45 % of women, one of the Phase 1 guest bags recoloured.', '',
         '## Adding assets', '',
         '1. Only CC0 (check `/home/claude/mpfbx/packs/<pack>/packs/<pack>.json`); never the three CC-BY assets above.',
         '2. Hair / brows / shoes / hats / glasses: add the asset to its pool in `gen_pools.py` (glasses need a lens rule from '
         '`recolour.py`/`recolour2.py`, shoes a sock-patch UV rect if they have one).',
         '3. Garments: add to `GARMENTS` with a label rule (`whole`, `zsplit` (above/below pelvis), `june` (UV), `suit05`, `suit_tie`, '
         '`worksuit`, `white_shirt`; new rules go in `genshared.rule_labels`) and recolour parameters per label, then use it in a `LOOKS` '
         'entry mapping each label to a colour role, `None` (delete faces), `tie` (char_atlas swatch) or `(\'same\', label)`. '
         'Check `build/debug/labels_<base>.png` after the first run.',
         '4. Skins: add to `SKINS`. Run `generate.py`; missing shared sets are made on demand, existing ones are kept '
         '(delete `build/shared_meta/<base>.json` to remake one).', '',
         '## QA (per guest, `build/state.json`, `look.json`)', '',
         'Verify (FBX re-import: hierarchy, facing +X, right hand -Y, rest bones, soles z=0), tris <= 30k (garments decimated to fit, never hair), '
         '<= 10 slots, <= 4 influences, no unweighted vertices, A_Hurry CYCLE 2.935-2.955 m, lowest foot within 4 mm of the floor in every clip, '
         'bag verts inside body/legs <= 1 (1 = Cal\'s camera-bag strap vertex at the wrist, as on Cal), <= 12 hair card vertices more than 4 mm outside the hat above the brim band (cloche sides; not visible), '
         'rest-pose body/inner garment poking > 1.5 mm through a garment away from collars/cuffs/hems <= 30 verts, inward-facing '
         'area fraction (inverted shells) body < 15 %, garments < 12 %. Failing specs are resampled (up to `--attempts`).', '',
         '## Guests (seed 66)', '', '| Guest | Sex | Age | Group | Height m | Tris | Slots | A_Hurry CYCLE m | QA | Look |', '|---|---|---|---|---|---|---|---|---|---|']
    for r in rows:
        R.append(f"| {r['name']} | {r['sex']} | {r['age']} | {r['ethnicity_group']} | {r['height_m']} | {r['tris']:,} | {len(r['slots'] or [])} | "
                 f"{r['hurry_cycle_m']} | {'OK' if r['qa']['ok'] else 'FAIL'} | {r['look']}, {r['assets']['hair']} |")
    open(f'{G}/README.md', 'w').write('\n'.join(R) + '\n')
    print('docs written for', len(rows), 'guests')
    bs = f'{G}/build/state_briefs.json'
    if os.path.exists(bs):
        import gen_briefs as B
        write_briefs(B.plan(), json.load(open(bs)))
