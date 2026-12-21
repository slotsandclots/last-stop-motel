# SK_Sam material slots (8)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `sam_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `char_atlas` | Bag, glasses | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `leather__904D30` | Bag | Phase 1 `leather` | Phase 1 | Phase 1 | Opaque, tint 904D30 |
| `sam_browlash` | eyebrows, eyelashes | 1024x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `sam_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `sam_hair` | hair | 2048x2048, RGBA (alpha mask, RGB dilated) | per-texel map: AO from strand texture, rough 0.83-0.95 | generated from strand texture (1024) | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `sam_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | flat | Opaque |
| `sam_shoes` | shoes | 1024x1024, RGB | 256² flat: 1 / 0.4 / 0 | 1024x1024 (from shoes04_normal.png) | Opaque |
| `sam_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | 2048x2048 (from T_Sam_Skin_N.png) | Opaque |

Triangles 26,209 (FBX meshes), rest height 1.7705 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| Sam_Bag | 1,308 | 1 | 0 |
| Sam_body | 10,596 | 4 | 0 |
| Sam_eyebrows | 192 | 1 | 0 |
| Sam_eyelashes | 368 | 1 | 0 |
| Sam_eyes | 1,060 | 1 | 0 |
| Sam_glasses | 1,140 | 1 | 0 |
| Sam_hair | 1,050 | 4 | 0 |
| Sam_outfit | 7,679 | 4 | 0 |
| Sam_shoes | 2,816 | 3 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, camera, cleaning cloth, bag trims.
