# SK_Cal material slots (9)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `cal_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `cal_browlash` | eyebrows, eyelashes | 1024x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `cal_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `cal_hair` | hair | 2048x2048, RGBA (alpha mask, RGB dilated) | per-texel map: AO from strand texture, rough 0.83-0.95 | generated from strand texture (1024) | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `cal_hat` | hat | 2048x2048, RGB | 256² flat: 1 / 0.8 / 0 | 2048x2048 (from fedora_normal.png) | Opaque |
| `cal_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from male_casualsuit02_normal.png) | Opaque |
| `cal_shoes` | shoes | 1024x1024, RGB | 256² flat: 1 / 0.55 / 0 | 1024x1024 (from shoes01_normal.png) | Opaque |
| `cal_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | flat | Opaque |
| `char_atlas` | Bag, camera, glass, lens | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `fabric_twill__2E3034` | Bag | Phase 1 `fabric_twill` | Phase 1 | Phase 1 | Opaque, tint 2E3034 |

Triangles 23,944 (FBX meshes), rest height 1.8538 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| Cal_Bag | 1,084 | 1 | 0 |
| Cal_body | 11,138 | 4 | 0 |
| Cal_camera | 12 | 1 | 0 |
| Cal_eyebrows | 192 | 1 | 0 |
| Cal_eyelashes | 368 | 1 | 0 |
| Cal_eyes | 1,060 | 1 | 0 |
| Cal_glass | 44 | 1 | 0 |
| Cal_hair | 1,822 | 4 | 0 |
| Cal_hat | 1,244 | 1 | 0 |
| Cal_lens | 44 | 1 | 0 |
| Cal_outfit | 4,120 | 4 | 0 |
| Cal_shoes | 2,816 | 3 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, camera, cleaning cloth, bag trims.
