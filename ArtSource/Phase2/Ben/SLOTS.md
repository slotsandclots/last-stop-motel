# SK_Ben material slots (8)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `ben_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `ben_browlash` | eyebrows, eyelashes | 1024x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `ben_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `ben_hair` | hair | 2048x2048, RGBA (alpha mask, RGB dilated) | per-texel map: AO from strand texture, rough 0.83-0.95 | generated from strand texture (1024) | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `ben_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from male_casualsuit05_normal.png) | Opaque |
| `ben_shoes` | shoes | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | 2048x2048 (from BootsAnkle-norm.png) | Opaque |
| `ben_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | 2048x2048 (from T_Ben_Skin_N.png) | Opaque |
| `char_atlas` | Bag, glasses | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `plastic_char__D9A12B` | Bag | Phase 1 `plastic_char` | Phase 1 | Phase 1 | Opaque, tint D9A12B |

Triangles 27,390 (FBX meshes), rest height 1.7633 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| Ben_Bag | 1,372 | 1 | 0 |
| Ben_body | 11,218 | 4 | 0 |
| Ben_eyebrows | 192 | 1 | 0 |
| Ben_eyelashes | 368 | 1 | 0 |
| Ben_eyes | 1,060 | 1 | 0 |
| Ben_glasses | 1,252 | 2 | 0 |
| Ben_hair | 3,460 | 4 | 0 |
| Ben_outfit | 5,996 | 4 | 0 |
| Ben_shoes | 2,472 | 2 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, camera, cleaning cloth, bag trims.
