# SK_Ben material slots (8)

Slot names follow the Phase-1 import convention: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, using
`T_<material>_BaseColor` (sRGB), `T_<material>_ORM` (linear: R = AO, G = roughness, B = metallic) and
`T_<material>_Normal_DX` (DirectX green) from `textures/`. The PNGs in `textures/` are named `<material>_<map>.png`
so `Tools/ImportCharacters.py` picks them up unchanged. The `ben_*` sets are untinted (Tint = white, the colour is baked in).

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Tint | Blend mode needed |
|---|---|---|---|---|---|---|
| `ben_skin` | body (head, neck, hands, ankles) | 2048², RGB, painted beard included | 256² flat: 1 / 0.55 / 0 | 2048², from MPFB skin + beard grain | none | Opaque (optional subsurface; the Blender preview uses 0.08) |
| `ben_eyes` | eyes | 1024², RGB | 256² flat: 1 / 0.22 / 0 | flat 256² | none | Opaque. The transparent cornea shell (490 tris) was deleted, so no translucency is needed. |
| `ben_browlash` | eyebrows + eyelashes (cards) | 1024×2048, **RGBA**. Alpha is the mask (brow/lash alpha ×1.9 so it survives a 0.33 clip). RGB is dilated under transparent texels, so there are no fringes. | 256² flat: 1 / 0.8 / 0 | flat 256² | none | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `ben_hair` | hair (cards) | 2048², **RGBA**, alpha = mask, RGB dilated into transparent areas | 256² flat: 1 / 0.6 / 0 | flat 256² | none | **Masked + two-sided** (or dithered/TAA masked for softer edges) |
| `ben_outfit` | jacket + shirt + jeans (one mesh) | 2048², RGB | 256² flat: 1 / 0.85 / 0 | 2048² (from the 4096 CC0 normal) | none | Opaque |
| `ben_shoes` | boots | 2048², RGB | 256² flat: 1 / 0.55 / 0 | 2048² | none | Opaque |
| `char_atlas` | glasses frame (UVs collapsed into the `frame_dark` swatch), case latches/handle/trim | Phase-1 atlas, 1024² (copied unchanged from `phase1/textures`) | Phase-1 atlas ORM | Phase-1 | none | Opaque. Glasses **lenses were removed** (they were alpha 0), so no lens material is needed. |
| `plastic_char__D9A12B` | tool case body | Phase-1 `plastic_char`, 1024² | Phase-1 | Phase-1 | **D9A12B** | Opaque |

`char_atlas` and `plastic_char__D9A12B` are the same slots the Phase-1 Ben already used, so `MI_char_atlas` and
`MI_plastic_char__D9A12B` already exist if the Phase-1 textures are imported. Their PNGs are copied here only so this
folder is self-contained.

## Alpha: what needs a masked or two-sided variant of the master material

- **`ben_hair`** and **`ben_browlash`** are the only slots that need it. M_Motel_Master needs a Masked, two-sided
  variant (OpacityMask ← BaseColorTex.A).
- **Opaque fallback (tested):** `review/counter_idle_OPAQUE_hair_test.png` and `review/hair_masked_vs_opaque.png`
  render the existing opaque master with alpha ignored. The hair texture's colour is dilated into its transparent areas,
  so opaque hair reads as a solid, slightly clumpy "sculpted" hair shape. At counter distance that is acceptable, but
  a few card flaps show at the sideburns and the back. Opaque **brows/lashes do not work**: they become solid dark bars,
  and the lashes give a heavy eyeliner rim. If you want opaque only, use opaque hair and hide the browlash slot
  (or paint brows into the skin texture). Masked hair and brows is the recommended setup.
- Card hair needs **two-sided**, because the back faces of the cards are visible from behind.
