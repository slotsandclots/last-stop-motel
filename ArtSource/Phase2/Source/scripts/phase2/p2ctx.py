"""Where a Phase 2 character lives. Hand-made cast (Ben, June, ...): phase2/<Name>, build in phase2/build/<Name>.
Generated guests (G01, G02, ...): phase2/generated/<Gnn>, build in phase2/generated/build/<Gnn>, spec in
phase2/generated/build/specs/<Gnn>.json (written by generate.py). No bpy here."""
import re, json, os
P2 = '/home/claude/art/phase2'
GEN = f'{P2}/generated'
SHARED_TEX = f'{GEN}/_Shared/textures'


BRIEF_IDS = ('Opal', 'Gus', 'Lena', 'Dale', 'Vern', 'DotK', 'Clerk',
             'Rusty', 'Marge', 'Buck', 'Saint', 'Pip', 'Ghost', 'Lorenzo', 'Handy', 'Runner', 'Bride', 'Groom')       # generator with fixed briefs (gen_briefs.py), same layout as Gnn
def is_gen(n): return bool(re.fullmatch(r'G\d{2,}', n)) or n in BRIEF_IDS
def out_dir(n): return f'{GEN}/{n}' if is_gen(n) else f'{P2}/{n}'
def build_dir(n): return f'{GEN}/build/{n}' if is_gen(n) else f'{P2}/build/{n}'
def work_dir(n): return f'{build_dir(n)}/work'
def base_blend(n): return f'{GEN}/build/work/{n}_base.blend' if is_gen(n) else f'{P2}/build/work/{n}_base.blend'
def spec(n): return json.load(open(f'{GEN}/build/specs/{n}.json'))


def char(n):
    if is_gen(n): return spec(n)['C']
    from chars2 import CHARS
    return CHARS[n]


def cfg(n):
    if is_gen(n): return spec(n)['G']
    from ingame import CFG
    return CFG[n]
