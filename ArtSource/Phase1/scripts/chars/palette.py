"""Shared layout of the character textures (no bpy): skin atlas zones and the char_atlas palette.
char_atlas (1024^2, untinted, own 0-1 UVs): top 256 px = 4 eye cells (sclera/iris/pupil/catchlight),
below = 16 x 12 grid of 64 px colour swatches (each with its own roughness/metal in the ORM).
Small parts are UV-collapsed into the centre of a swatch (see swatch_uv)."""

IRIS = ['brown_dark', 'brown_warm', 'hazel', 'blue_grey']   # eye cells left -> right
EYE_CELL = 256
EYE_FRONT_DEG = 90.0      # eye cell radius covers 0..90 deg from the eye's forward axis
IRIS_DEG = 33.0           # iris half-angle on the eyeball
PUPIL_FRAC = .42          # pupil radius / iris radius

SW = 64                   # swatch size px
COLS = 16
# name: (hex, roughness, metallic)
SWATCHES = [
    ('gold', 'C9A24A', .3, 1), ('silver', 'C8CCD0', .28, 1), ('zip_metal', '9A9890', .35, 1),
    ('frame_dark', '2A2220', .3, 0), ('frame_tort', '6A3F26', .3, 0), ('frame_wire', 'A08A60', .3, 1),
    ('shoe_brown', '452F28', .5, 0), ('shoe_black', '2A2624', .45, 0), ('shoe_tan', '8A5A3A', .55, 0),
    ('sole_tan', 'C9A37A', .8, 0), ('sole_dark', '3A3330', .8, 0), ('sole_white', 'E3DED4', .75, 0),
    ('shirt_white', 'ECE8E0', .85, 0), ('shirt_blue', 'B4C6D8', .85, 0), ('tee_grey', '7E848A', .9, 0),
    ('tee_cream', 'E6D9BF', .9, 0), ('tee_mustard', 'D2A33C', .9, 0), ('tee_sage', '9DAA8A', .9, 0),
    ('tie_mustard', 'C48E2C', .55, 0), ('tie_burgundy', '7A2E34', .55, 0),
    ('hat_band', 'AF6C3F', .7, 0), ('hat_brown', '5A3426', .75, 0),
    ('camera_black', '262626', .45, 0), ('camera_chrome', 'B8BCC0', .25, 1), ('glass_dark', '161C22', .08, 0),
    ('caddy_blue', '3E7CB1', .4, 0), ('bottle_cream', 'F2E6CF', .4, 0), ('trigger_red', 'C2493C', .45, 0),
    ('scarf_red', 'C2493C', .9, 0), ('strap_brown', '5A3A2C', .55, 0), ('strap_black', '2B2B2B', .6, 0),
    ('canvas_olive', '6B6A45', .85, 0), ('canvas_navy', '2F3B52', .85, 0), ('leather_cognac', '8A5A3C', .5, 0),
    ('case_corner', 'D29450', .5, 0), ('button_dark', '3D2D2B', .35, 0), ('mouth_dark', '4A2422', .6, 0),
    ('teeth', 'EDE6DA', .3, 0), ('case_black', '2E3034', .4, 0), ('case_yellow', 'D9A12B', .4, 0),
    ('tan_collar', 'E3B47B', .85, 0), ('cream', 'F2E6CF', .85, 0), ('rubber_grey', '55585C', .7, 0),
    ('sock_dark', '33302E', .9, 0), ('lining_dark', '2A2A2E', .9, 0), ('plum_dark', '5E4462', .8, 0),
    ('rust_dark', '8A3624', .8, 0), ('label_cream', 'EDE3CC', .8, 0), ('brass', 'B8913A', .35, 1),
    ('hair_grey', '857D76', .6, 0),
]
SWIDX = {n: i for i, (n, *_r) in enumerate(SWATCHES)}


def swatch_rect(name):
    """(u0, v0, u1, v1) of a swatch in UV space (v up)."""
    i = SWIDX[name]; c, r = i % COLS, i // COLS
    x0 = c * SW; y0 = EYE_CELL + r * SW              # image px, y down
    return x0 / 1024, 1 - (y0 + SW) / 1024, (x0 + SW) / 1024, 1 - y0 / 1024


def swatch_uv(name, margin=.25):
    u0, v0, u1, v1 = swatch_rect(name)
    mu, mv = (u1 - u0) * margin, (v1 - v0) * margin
    return u0 + mu, v0 + mv, u1 - mu, v1 - mv


def eye_cell_center(iris):
    i = IRIS.index(iris)
    return (i * EYE_CELL + EYE_CELL / 2) / 1024, 1 - (EYE_CELL / 2) / 1024


# ---------------------------------------------------------------- skin atlas (tintable 'skin' texture)
# u < .75: main skin. v >= .25 of it: FRONT face map (orthographic from +X, head-local y/z around the eye line),
# v < .25: everything else (cylindrical wrap: scalp, neck, ears, hands).
# u >= .75: v >= .5 lips, .25 <= v < .5 dark (nostrils / inner mouth), v < .25 spare plain.
FACE_U0, FACE_U1, FACE_V0, FACE_V1 = 0.0, .75, .25, 1.0
FACE_SPAN = .24          # metres covered by the face map in y and z
LIP_RECT = (.77, .52, .98, .98)
DARK_RECT = (.77, .27, .98, .48)
