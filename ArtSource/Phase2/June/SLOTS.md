# SK_June material slots (9)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `june_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `char_atlas` | Bag, earrings | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `fabric_cotton__E3B47B` | Bag | Phase 1 `fabric_cotton` | Phase 1 | Phase 1 | Opaque, tint E3B47B |
| `june_browlash` | eyebrows, eyelashes | 1024x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `june_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `june_hair` | hair | 2048x2048, RGBA (alpha mask, RGB dilated) | per-texel map: AO from strand texture, rough 0.83-0.95 | generated from strand texture (1024) | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `june_jacket` | jacket | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from male_casualsuit05_normal.png) | Opaque |
| `june_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from female_casualsuit01_normal.png) | Opaque |
| `june_shoes` | shoes | 1024x1024, RGB | 256² flat: 1 / 0.7 / 0 | flat | Opaque |
| `june_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | flat | Opaque |

Triangles 28,920 (FBX meshes), rest height 1.69 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| June_Bag | 1,552 | 1 | 0 |
| June_body | 10,896 | 4 | 0 |
| June_earrings | 280 | 1 | 0 |
| June_eyebrows | 192 | 1 | 0 |
| June_eyelashes | 368 | 1 | 0 |
| June_eyes | 1,060 | 1 | 0 |
| June_hair | 4,108 | 4 | 0 |
| June_jacket | 3,668 | 4 | 0 |
| June_outfit | 4,236 | 4 | 0 |
| June_shoes | 2,560 | 3 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, headscarf, camera, cleaning cloth, bag trims.
