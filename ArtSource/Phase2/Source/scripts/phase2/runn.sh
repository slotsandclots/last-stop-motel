P="/home/claude/bvenv/bin/python -I"
for s in num pen; do for c in Opal Gus Lena Dale Vern DotK Clerk Handy Runner Rusty Marge Saint Pip Ghost Lorenzo; do $P /tmp/rev/$s.py /home/claude/art/phase2/generated/build/$c/work/char.blend; done > /tmp/rev/$s.g.txt 2>&1
for c in Ben June Maya Ria Cal Sam Dot; do $P /tmp/rev/$s.py /home/claude/art/phase2/build/$c/work/char.blend; done > /tmp/rev/$s.b.txt 2>&1; done; echo ok>/tmp/rev/donen
