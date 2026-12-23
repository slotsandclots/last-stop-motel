"""Generated guests (normal motel guests; the named cast stays hand-made). Deterministic from --seed.
  /home/claude/bvenv/bin/python -I generate.py --seed 66 --count 12 [--jobs 3] [--only G03,G07] [--attempts 3] [--docs-only]
1. plan: balanced sexes / age thirds (20-35, 36-54, 55-72) / ethnicity groups; per guest sub-seed = seed*1000 + index
   (+100000 per resample attempt), see gen_pools.py
2. shared neutral textures for every source asset the specs use (genshared.py, once; existing ones are kept)
3. tints: slot <base>__<HEX>, HEX = target colour / the base region's measured mean (linear)
4. per guest, up to --jobs in parallel: genbuild prep anim bag gentex export measure verify checks genqa
5. QA; a guest that fails is resampled (next attempt sub-seed) and rebuilt
  --briefs [--only Opal,Gus]: the named people of gen_briefs.py instead of a seeded batch (state in build/state_briefs.json)
6. look.json per guest, ASSETS.md, README.md"""
import sys, os, json, argparse, subprocess, shutil, time, glob
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, '/home/claude/art/scripts/phase2'); sys.path.insert(0, '/home/claude/art/scripts/mpfb')
import gen_pools as P
import gen_briefs as B
import genkit as K
import p2ctx as X

PY = '/home/claude/bvenv/bin/python'; S = '/home/claude/art/scripts/phase2'
GEN = X.GEN; SPECS = f'{GEN}/build/specs'; LOGS = f'{GEN}/build/logs'
STEPS = ['genbuild', 'prep', 'anim', 'bag', 'gentex', 'face', 'export', 'measure', 'verify', 'checks', 'genqa']
for d in (SPECS, LOGS): os.makedirs(d, exist_ok=True)


def bases(sp):
    """shared material bases (and genshared requests) a sampled spec needs"""
    R = []
    sk = f"gen_skin_{sp['skin_src']}" + (f"_{sp['beard']}" if sp['beard'] else '')
    R.append(dict(kind='skin', base=sk, src=sp['skin_src'], variant='beard' if sp['beard'] == 'beardbrown' else sp['beard'],
                  **({'beard_lin': [.15, .20, .25]} if sp['beard'] == 'beardbrown' else {})))      # x skin tint = 6B5A4B-ish
    R.append(dict(kind='eyes', base=f"gen_eyes_{sp['iris']}", iris=P.IRIS[sp['iris']]))
    R.append(dict(kind='browlash', base=f"gen_{sp['brow']}_{sp['lash']}_browlash", brow=sp['brow'], lash=sp['lash']))
    if sp['hair']: R.append(dict(kind='hair', base=f"gen_{sp['hair']}_hair", asset=sp['hair'], detail=sp['hair_params'].get('detail', .7)))
    for g in sp['garments']:
        R.append(dict(kind='garment', base=f"gen_outfit_{g['asset']}", asset=g['asset'], rough=.9 if 'sweater' in g['asset'] else .85))
    sh = sp['shoes']['mhclo'].split('/')[0]
    R.append(dict(kind='shoes', base=f'gen_shoes_{sh}', mhclo=sp['shoes']['mhclo'], rough=sp['shoes']['rough']))
    if sp['hat']: R.append(dict(kind='hat', base=P.hat_base(sp['hat']['mhclo']), mhclo=sp['hat']['mhclo'], rough=.8))
    R.append(dict(kind='lib', base='char_atlas'))
    if sp['bag']: R.append(dict(kind='lib', base=sp['bag']['lib']))
    return R


def finalize(name, sp):
    """sampled spec + shared meta -> genbuild config C + in-game config G (slot names with tints)"""
    M = K.meta
    sk = f"gen_skin_{sp['skin_src']}" + (f"_{sp['beard']}" if sp['beard'] else '')
    slots = dict(skin=f"{sk}__{K.tint_hex(sp['skin_tone'], M(sk)['mean'])}", eyes=f"gen_eyes_{sp['iris']}__FFFFFF")
    bl = f"gen_{sp['brow']}_{sp['lash']}_browlash"; slots['browlash'] = f"{bl}__{K.tint_hex(sp['brow_hex'], M(bl)['mean'])}"
    colours = dict(skin=sp['skin_tone'], brows=sp['brow_hex'])
    if sp['hair']:
        hb = f"gen_{sp['hair']}_hair"; gain = sp['hair_params'].get('gain', .85)
        import numpy as np, texkit as T
        tgt = K.lin2hex(T.to_lin(T.hexrgb(sp['hair_hex'])) * gain)
        slots['hair'] = f"{hb}__{K.tint_hex(tgt, M(hb)['mean'])}"; colours['hair'] = sp['hair_hex']
    clothes = []
    for g in sp['garments']:
        base = f"gen_outfit_{g['asset']}"; mt = M(base); parts = {}
        for lab, pv in g['parts'].items():
            if pv is None: parts[str(lab)] = None
            elif 'swatch' in pv: parts[str(lab)] = dict(swatch=pv['swatch']); colours[f"{g['asset']}:{lab}"] = 'char_atlas:' + pv['swatch']
            elif 'colour' in pv:
                parts[str(lab)] = f"{base}__{K.tint_hex(pv['colour'], mt['mean'][str(lab)])}"; colours[f"{g['asset']}:{lab}"] = f"{pv['name']} {pv['colour']}"
        for lab, pv in g['parts'].items():
            if pv and 'same' in pv: parts[str(lab)] = parts[str(pv['same'])]
        first = next(v for v in parts.values() if v)
        for lab in mt['counts']:
            parts.setdefault(lab, first)
        clothes.append(dict(role=g['role'], mhclo=P.GARMENTS[g['asset']]['mhclo'], base=base, parts=parts))
    sh = sp['shoes']; sb = f"gen_shoes_{sh['mhclo'].split('/')[0]}"
    clothes.append(dict(role='shoes', mhclo=sh['mhclo'], slot=f"{sb}__{K.tint_hex(sh['colour'], M(sb)['mean'])}", kill=sh['kill']))
    colours['shoes'] = sh['colour']
    if sp['glasses']: clothes.append(dict(role='glasses', mhclo=sp['glasses']['mhclo'], recolour=sp['glasses']['recolour']))
    if sp['hat']:
        hb_ = P.hat_base(sp['hat']['mhclo'])
        clothes.append(dict(role='hat', mhclo=sp['hat']['mhclo'], slot=f"{hb_}__{K.tint_hex(sp['hat']['colour'], M(hb_)['mean'])}"))
        colours['hat'] = sp['hat']['colour']
    hp = sp['hair_params'] or {}
    C = dict(phenotype=sp['phenotype'], targets=sp['targets'], skin=f"{sp['skin_src']}/{sp['skin_src']}.mhmat",
             eyebrows=f"{sp['brow']}/{sp['brow']}.mhclo", eyelashes=f"{sp['lash']}/{sp['lash']}.mhclo",
             hair=(f"{sp['hair']}/{sp['hair']}.mhclo" if sp['hair'] else None), hair_long=sp['hair_long'], recede=sp['recede'],
             dec_hands=.3, earrings=sp['earrings'], slots=slots, clothes=clothes)
    if hp.get('scale'): C['hair_scale'] = hp['scale']
    if hp.get('scalp_reach'): C['scalp_reach'] = hp['scalp_reach']
    if sp['hat'] and sp['hair']: C['hair_cut_under'] = 'hat'; C['hat_hair_gap'] = .01     # generous: tilted hats (fedora_cocked) poked 7 verts at 4 mm
    if sp['look'] == 'waistcoat': C['armhole'] = dict(vest=clothes[0]['parts']['0'], shirt=clothes[0]['parts']['1'])
    for k in ('hat_brim', 'hat_lift', 'hat_hair_gap', 'tuck', 'undershirt', 'slim_neck'):
        if sp.get(k): C[k] = sp[k]
    if not sp['bag']:                                            # clerk: empty hands, own clips
        return C, dict(idle_feet=P.IDLE_FEET[sp['sex']], bag_off=P.BAG_OFF['Ben'], hurry={}, no_walk=True, no_bag=True, bag_src='Ben', clips=sp.get('crew') or 'clerk', vip=bool(sp.get('vip')),
                       glasses_swatch=(sp['glasses']['swatch'] if sp['glasses'] else 'frame_dark')), colours
    G = dict(idle_feet=P.IDLE_FEET[sp['sex']], bag_off=sp.get('bag_off') or P.BAG_OFF[sp['bag']['src']], hurry={}, no_walk=True,
             bag_src=sp['bag']['src'], bag_tint=sp['bag']['hex'], glasses_swatch=(sp['glasses']['swatch'] if sp['glasses'] else 'frame_dark'))
    if sp.get('vip'): G['vip'] = True
    if sp.get('crew'): G['clips'] = sp['crew']
    colours['bag'] = f"{sp['bag']['lib']}__{sp['bag']['hex']}"
    return C, G, colours


def run_guest(name):
    t0 = time.time()
    for s in STEPS:
        log = f'{LOGS}/{name}_{s}.log'
        with open(log, 'w') as f:
            r = subprocess.run([PY, '-I', f'{S}/{s}.py', name], stdout=f, stderr=subprocess.STDOUT, cwd='/tmp')
        if r.returncode != 0:
            return name, f'FAILED at {s} (see {log})', time.time() - t0
    return name, 'built', time.time() - t0


def qa(name):
    W = X.work_dir(name); out = {}; probs = []
    try:
        b = json.load(open(f'{X.build_dir(name)}/build.json')); rr = json.load(open(f'{W}/rig_report.json'))
        ga = json.load(open(f'{W}/gaits.json')); ch = json.load(open(f'{W}/checks.json')); gq = json.load(open(f'{W}/genqa.json'))
    except Exception as e:
        return dict(ok=False, problems=[f'missing report: {e}'])
    ver = 'VERIFY OK' in open(f'{LOGS}/{name}_verify.log').read()
    out.update(tris=rr['tris_total'], slots=len(rr['slots']), slot_names=rr['slots'], height_m=rr['rest_height_m'], verify=ver,
               max_infl=max(m['max_influences'] for m in rr['meshes'].values()), unweighted=sum(m['unweighted'] for m in rr['meshes'].values()),
               hurry_cycle=ga['A_Hurry']['CYCLE_m'] if 'A_Hurry' in ga else None, lowest_foot_z={k: v['lowest_foot_z'] for k, v in ga.items()},
               bag_inside=max(v['max_bag_verts_inside'] for v in ch['bag_penetration'].values()) if ch['bag_penetration'] else 0, facing_ok=ch['facing_ok'],
               hair_through_hat=b['hair_through_hat'], clipping=b['clipping'], inward=gq['inward_area_fraction'])
    if out['tris'] > (85000 if name in B.BRIEFS and B.BRIEFS[name].get('vip') else 30000): probs.append(f"tris {out['tris']}")
    if out['slots'] > (22 if name in B.BRIEFS and B.BRIEFS[name].get('vip') else 10): probs.append(f"slots {out['slots']}")
    if not ver: probs.append('verify')
    if out['max_infl'] > 4 or out['unweighted']: probs.append('weights')
    if out['hurry_cycle'] is not None and not (2.935 <= out['hurry_cycle'] <= 2.955): probs.append(f"hurry CYCLE {out['hurry_cycle']}")
    if any(abs(z) > .004 for z in out['lowest_foot_z'].values()): probs.append(f"feet off floor {out['lowest_foot_z']}")
    if out['bag_inside'] > 1: probs.append(f"bag in legs ({out['bag_inside']} verts)")    # 1 = Cal's camera-bag strap vertex at the wrist (as Cal)
    if not out['facing_ok']: probs.append('facing')
    if out['hair_through_hat'] > 12: probs.append(f"hair through hat ({out['hair_through_hat']})")   # <= 12 card verts > 4 mm out at the cloche sides: not visible (checked)
    for k, v in out['clipping'].items():
        if v > 30: probs.append(f'clipping {k} {v}')
    lim = dict(body=.15, outfit=.12, jacket=.12, scalp=.15, shoes=.25, hat=.4)
    for k, v in out['inward'].items():
        if k in lim and v > lim[k]: probs.append(f'inverted shell {k} {v}')
    out['problems'] = probs; out['ok'] = not probs
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--seed', type=int, default=66); ap.add_argument('--count', type=int, default=12)
    ap.add_argument('--jobs', type=int, default=3); ap.add_argument('--only', default='')
    ap.add_argument('--attempts', type=int, default=3); ap.add_argument('--docs-only', action='store_true')
    ap.add_argument('--specs-only', action='store_true'); ap.add_argument('--briefs', action='store_true')
    a = ap.parse_args()
    plan = B.plan() if a.briefs else P.plan(a.seed, a.count)
    only = set(a.only.split(',')) if a.only else {p[0] for p in plan}
    state_p = f"{GEN}/build/{'state_briefs' if a.briefs else 'state'}.json"
    state = json.load(open(state_p)) if os.path.exists(state_p) else {}
    if not a.docs_only:
        todo = [p for p in plan if p[0] in only]
        for attempt_round in range(a.attempts):
            if not todo: break
            specs = {}
            # batch variety: no two guests in the batch with the same look in the same main colour (next attempt sub-seed instead)
            def sig(sp): return (sp['look'], next((v['name'] for g in sp['garments'] for v in g['parts'].values() if v and 'name' in v), None))
            seen = {}
            for name, *_ in plan:
                if name not in {t[0] for t in todo} and os.path.exists(f'{SPECS}/{name}.json'):
                    seen[sig(json.load(open(f'{SPECS}/{name}.json'))['spec'])] = name
            for name, sex, age, group, sub in todo:
                att = state.get(name, {}).get('attempt', 0); want = tuple(state.get(name, {}).get('want', ()))
                while True:
                    sp = B.sample(name, sub + 100000 * att) if a.briefs else P.sample_guest(sub + 100000 * att, int(name[1:]), sex, age, group, want)
                    if a.briefs or sig(sp) not in seen or att > 20: break      # a named person keeps the same face on every rebuild
                    att += 1
                state.setdefault(name, {})['attempt'] = att; seen[sig(sp)] = name
                sp.update(name=name, seed='brief' if a.briefs else a.seed, sub_seed=sub + 100000 * att, attempt=att, want=list(want)); specs[name] = sp
            if attempt_round == 0 and len(todo) == len(plan) and not a.briefs:
                # batch quotas (whole-batch runs only): ~15 % hats, ~25 % glasses. Short guests get the accessory forced on
                # (seeded order); a guest whose hair / look cannot take a hat is skipped.
                import random
                order = [t for t in todo]; random.Random(a.seed).shuffle(order)
                for key, quota in (('hat', round(.15 * len(plan))), ('glasses', round(.25 * len(plan)))):
                    for name, sex, age, group, sub in order:
                        if sum(1 for x in specs.values() if x[key]) >= quota: break
                        sp0 = specs[name]
                        if sp0[key]: continue
                        want = tuple(sp0['want']) + (key,)
                        sp = P.sample_guest(sp0['sub_seed'], int(name[1:]), sex, age, group, want)
                        if sp[key]:
                            sp.update(name=name, seed=a.seed, sub_seed=sp0['sub_seed'], attempt=sp0['attempt'], want=list(want)); specs[name] = sp
                            state[name]['want'] = list(want)
            reqs = {}
            for sp in specs.values():
                for r in bases(sp): reqs[r['base']] = r
            json.dump(list(reqs.values()), open(f'{GEN}/build/shared_requests.json', 'w'), indent=1)
            print(f'round {attempt_round}: shared textures ({len(reqs)} bases)', flush=True)
            r = subprocess.run([PY, '-I', f'{S}/genshared.py', f'{GEN}/build/shared_requests.json'], stdout=open(f'{LOGS}/_shared.log', 'a'), stderr=subprocess.STDOUT, cwd='/tmp')
            if r.returncode: sys.exit(f'genshared failed, see {LOGS}/_shared.log')
            for name, sp in specs.items():
                C, G, cols = finalize(name, sp)
                json.dump(dict(spec=sp, C=C, G=G, colours=cols), open(f'{SPECS}/{name}.json', 'w'), indent=1)
            if a.specs_only: return
            with ThreadPoolExecutor(a.jobs) as ex:
                for name, status, dt in ex.map(run_guest, sorted(specs)):
                    q = qa(name) if status == 'built' else dict(ok=False, problems=[status])
                    state.setdefault(name, {}).update(status=status, qa=q, minutes=round(dt / 60, 1))
                    print(name, status, f'{dt / 60:.1f} min', 'OK' if q['ok'] else q['problems'], flush=True)
                    json.dump(state, open(state_p, 'w'), indent=1)
            failed = [n for n in specs if not state[n]['qa']['ok']]
            for n in failed: state[n]['attempt'] = state[n].get('attempt', 0) + (0 if a.briefs else 1); state[n].setdefault('rejected', []).append(state[n]['qa']['problems'])
            json.dump(state, open(state_p, 'w'), indent=1)
            todo = [p for p in todo if p[0] in failed]
    if a.briefs:
        import docs_gen
        prune(plan); docs_gen.write_briefs(plan, state)
    else: docs(plan, state)


def prune(plan):
    """drop shared sets only rejected specs used (keeps the repo to what the guests reference)"""
    keep = set(K.LIBS)
    if any(not os.path.exists(f'{SPECS}/{name}.json') for name, *_ in plan): return            # partial run: keep everything
    for p in sorted(glob.glob(f'{SPECS}/*.json')):         # every guest ever specified here (all batches and the briefs), not just this plan
        C = json.load(open(p))['C']
        keep |= {K.split_slot(v)[0] for v in C['slots'].values()}
        for c in C['clothes']:
            if 'slot' in c: keep.add(K.split_slot(c['slot'])[0])
            if 'base' in c: keep.add(c['base'])
    for f in glob.glob(f'{K.TEX}/*.png'):
        b = os.path.basename(f).rsplit('_', 1)[0]
        if b.endswith('_Normal'): b = b[:-7]
        if b not in keep: os.remove(f); print('pruned', os.path.basename(f))


def docs(plan, state):
    prune(plan)
    import docs_gen
    docs_gen.write(plan, state)


if __name__ == '__main__':
    main()
