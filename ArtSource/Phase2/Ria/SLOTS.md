# SK_Ria material slots (8)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `ria_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `char_atlas` | Bag, earrings, glasses | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `leather__8A5A3C` | Bag | Phase 1 `leather` | Phase 1 | Phase 1 | Opaque, tint 8A5A3C |
| `ria_browlash` | eyebrows, eyelashes | 1024x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `ria_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `ria_hair` | hair | 2048x2048, RGBA (alpha mask, RGB dilated) | per-texel map: AO from strand texture, rough 0.83-0.95 | 2048x2048 (from normals.png) | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `ria_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from DB-suit-Fem-norm.png) | Opaque |
| `ria_shoes` | shoes | 2048x2048, RGB | 256² flat: 1 / 0.45 / 0 | 2048x2048 (from BalletFlatsPlainNorm.png) | Opaque |
| `ria_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | flat | Opaque |

Triangles 28,223 (FBX meshes), rest height 1.756 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| Ria_Bag | 924 | 1 | 0 |
| Ria_body | 11,258 | 4 | 0 |
| Ria_earrings | 192 | 1 | 0 |
| Ria_eyebrows | 192 | 1 | 0 |
| Ria_eyelashes | 368 | 1 | 0 |
| Ria_eyes | 1,060 | 1 | 0 |
| Ria_glasses | 1,224 | 1 | 0 |
| Ria_hair | 4,228 | 4 | 0 |
| Ria_outfit | 6,539 | 4 | 0 |
| Ria_shoes | 2,238 | 2 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, headscarf, camera, cleaning cloth, bag trims.
