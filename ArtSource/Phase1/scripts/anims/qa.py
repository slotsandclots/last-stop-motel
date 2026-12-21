"""Numeric QA of all four anims from the pose functions (the Blender bake matches these to 0.000 mm):
per-bone angular speed spikes, loop-boundary continuity, knee flexion range, foot planting, floor clearance, prop motion."""
import sys, math
sys.path.insert(0, '/home/claude/art/scripts/anims')
import numpy as np
from core import *
import walk, hurry, idle, clean

ANIMS = {'A_Walk': (lambda f: walk.walk_pose(f)[0], walk.N), 'A_Hurry': (lambda f: hurry.hurry_pose(f)[0], hurry.N), 'A_Idle': (idle.guest_idle, idle.N),
         'A_IdleStaff': (idle.staff_idle, idle.N), 'A_Clean': (clean.clean_pose, clean.N)}


def ang(R1, R2):
    c = (np.trace(R1.T @ R2) - 1) / 2; return math.degrees(math.acos(np.clip(c, -1, 1)))


def qa(name):
    fn, N = ANIMS[name]
    P = [fn(float(f)) for f in range(N)] + [fn(0.)]
    out = [f'== {name}: frames 0..{N} ({N / 30:.2f} s), frame {N} = frame 0']
    # per-frame rotation speed (local) and acceleration incl. across the loop seam
    worst = []; seam = []
    for n in ORDER[1:]:
        loc = [P[i].Rw[PARENT[n]].T @ P[i].Rw[n] for i in range(N + 1)]
        sp = [ang(loc[i], loc[i + 1]) for i in range(N)]
        acc = [abs(sp[(i + 1) % N] - sp[i]) for i in range(N)]
        worst.append((max(sp), n)); seam.append((abs(sp[0] - sp[N - 1]), n))
    worst.sort(reverse=True); seam.sort(reverse=True)
    out.append('  fastest local rotation per frame: ' + ', '.join(f'{n} {v:.1f} deg' for v, n in worst[:4]))
    out.append('  loop seam: largest change in per-frame rotation speed between frames N-1->N and 0->1: '
               + ', '.join(f'{n} {v:.2f} deg/f' for v, n in seam[:3]))
    kn = np.array([[p.knee_flex('l'), p.knee_flex('r')] for p in P])
    out.append(f'  knee flexion range L {kn[:, 0].min():.1f}..{kn[:, 0].max():.1f}  R {kn[:, 1].min():.1f}..{kn[:, 1].max():.1f} deg (>0 = no hyperextension)')
    low = min(min(p.pt(f'foot_{s}', HEAD[f'foot_{s}'] + HEEL_OFS)[2], p.H[f'ball_{s}'][2], p.tail(f'ball_{s}')[2]) for p in P for s in 'lr')
    out.append(f'  lowest heel-sole / ball / toe point: {low:.4f} m (rest: heel 0, ball and toe joints 0.025)')
    if name not in ('A_Walk', 'A_Hurry'):
        for s in 'lr':
            b = np.array([p.H[f'ball_{s}'] for p in P]); a = np.array([p.H[f'foot_{s}'] for p in P])
            out.append(f'  {s} foot drift (ball joint): {1000 * np.ptp(b, axis=0).max():.2f} mm; ankle z range {a[:, 2].min():.3f}..{a[:, 2].max():.3f}')
    pr = np.array([p.H['prop_r'] for p in P]); pt = np.array([p.tail('prop_r') for p in P])
    tilt = max(ang(I3, p.Rw['prop_r']) for p in P)
    out.append(f'  prop_r (bag/caddy grip) moves {100 * np.ptp(pr, axis=0).max():.1f} cm max per axis, tilts <= {tilt:.1f} deg from vertical; '
               f'grip z {pr[:, 2].min():.3f}..{pr[:, 2].max():.3f}')
    pz = np.array([p.H['pelvis'] for p in P])
    out.append(f'  pelvis head x {pz[:, 0].min():+.3f}..{pz[:, 0].max():+.3f}  y {pz[:, 1].min():+.3f}..{pz[:, 1].max():+.3f}  z {pz[:, 2].min():.3f}..{pz[:, 2].max():.3f}')
    return '\n'.join(out)


if __name__ == '__main__':
    print('\n'.join(qa(n) for n in ANIMS))
