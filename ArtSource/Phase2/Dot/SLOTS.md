# SK_Dot material slots (6)

Same convention as Ben: slot `<material>` or `<material>__<HEX>` → `MI_<slot>`, textures `textures/<material>_<BaseColor|ORM|Normal_DX>.png` (BaseColor sRGB, ORM linear R=AO G=roughness B=metallic, Normal DirectX green). The `dot_*` sets are untinted (colour baked in). Shared Phase 1 library slots (`char_atlas`, bag fabrics) are copied unchanged from `phase1/textures` and tinted by the slot suffix.

| Slot | Meshes | BaseColor | ORM (AO / rough / metal) | Normal_DX | Blend mode |
|---|---|---|---|---|---|
| `char_atlas` | Bag, earrings, rag | Phase 1 `char_atlas` | Phase 1 | Phase 1 | Opaque, tint none |
| `dot_browlash` | eyebrows, eyelashes, hairline, scarf | 2048x2048, RGBA (alpha mask, RGB dilated) | 256² flat: 1 / 0.8 / 0 | flat | **Masked + two-sided** (OpacityMask = BaseColor alpha, clip ~0.33) |
| `dot_eyes` | eyes | 1024x1024, RGB | 256² flat: 1 / 0.22 / 0 | flat | Opaque |
| `dot_outfit` | outfit | 2048x2048, RGB | 256² flat: 1 / 0.85 / 0 | 2048x2048 (from T_Dot_Outfit_N.png) | Opaque |
| `dot_shoes` | shoes | 1024x1024, RGB | 256² flat: 1 / 0.7 / 0 | flat | Opaque |
| `dot_skin` | body | 2048x2048, RGB | 256² flat: 1 / 0.55 / 0 | flat | Opaque |

Triangles 35,300 (FBX meshes), rest height 1.6131 m (top of hair/hat/scarf), soles at z = 0.0 m, 53 bones (MPFB game_engine). Every vertex has ≤ 4 influences and a bone weight.

| Mesh | Tris | Max influences | Unweighted verts |
|---|---|---|---|
| Dot_Bag | 1,694 | 1 | 0 |
| Dot_body | 12,092 | 4 | 0 |
| Dot_earrings | 192 | 1 | 0 |
| Dot_eyebrows | 192 | 1 | 0 |
| Dot_eyelashes | 368 | 1 | 0 |
| Dot_eyes | 1,060 | 1 | 0 |
| Dot_hairline | 1,780 | 3 | 0 |
| Dot_outfit | 9,530 | 4 | 0 |
| Dot_rag | 12 | 1 | 0 |
| Dot_scarf | 5,720 | 4 | 0 |
| Dot_shoes | 2,660 | 3 | 0 |

Small parts on `char_atlas` swatches (UV-collapsed, flat colour): glasses frames, earrings, camera, cleaning cloth, bag trims.

The `dot_browlash` atlas (2048x2048) also holds the front/temple/nape hair strip (upper right) and the headscarf cloth with baked fold shading (lower right). The smock skirt, apron and bow are part of `Dot_outfit` and use two painted patches of the `dot_outfit` atlas.
