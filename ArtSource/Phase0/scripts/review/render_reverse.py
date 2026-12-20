"""8th review render: dirty state seen from beside the bed toward the front wall (TV, clipboard, takeout, soda, bin)."""
import bpy, sys
sys.path.insert(0, '/home/claude/art/scripts/review'); sys.path.insert(0, '/home/claude/art/scripts/lighting')
import scene as S, lookdev as L
sc, by = S.build(); S.set_state(by, 'dirty')
L.add_camera('cam_review_front', (300, 200, 165), (20, 330, 60), 90)
S.render('cam_review_front', S.OUT + '/review_dirty_front_wall.png', (1280, 720), 48)
