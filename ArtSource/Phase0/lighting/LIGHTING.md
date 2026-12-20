# Last Stop Motel — Phase 0 lighting plan (Room 101, front desk / lobby)

Style: stylized-real "sun-faded Route 66". Outside: low golden sun, long warm shadows, dusty haze. Inside: warm 2700-3000 K pools, soft teal-leaning shadows. After dark: neon, porch sconces and lit windows carry the frame.
Machine-readable values: `lights.json` (same numbers as below). Look-dev scene: `/home/claude/art/scripts/lighting/lookdev.py`. Final renders after the review: `../final/` (scripts/review/final.py). Phase-0 renders: `../renders/lookdev_test.png` (golden hour, doorway), `lookdev_cam_bed.png`, `lookdev_cam_vanity.png`, `lookdev_cam_desk_guest.png`, `lookdev_cam_desk_staff.png`, `lookdev_night_room_doorway.png`, `lookdev_night_desk_staff.png`.
Coordinates are Unreal cm (Room 101; add 460 × room index in Y for the other rooms).

**Review pass (2026-12-20):** the Room 101 window stays **closed** (no opening in the front wall; the TV and clipboard keep their layout positions). Room daylight now comes from closed, softly glowing blinds plus a rect light just inside the window, so there are no hard sun slivers. Interiors are brighter and cleaner (interior exposure EV100 3.6, WB 4500, stronger/cooler fill) to sit closer to the bright, readable benchmarks while the lamps stay warm. The golden-hour sun moved from yaw 12 to yaw 40 so it no longer burns out the register and key. Final renders: `../final/`.

## 1. Calibration and units (read this first)

- **Point/spot/rect lights default to candela in UE5** (project setting *Default Light Units = Candelas*, `r.DefaultFeature.LightUnits=1`). Directional lights are always lux. Emissive material values are roughly nits (1.0 = 1 cd/m² with the extended luminance range on).
- The current `Glow()` values (1150, 2200, ...) only look right in the screenshots if they behave like the old *Unitless* scale (unitless ÷ 625 = cd), because as candela at today's fixed exposure (EV100 0) a 2200 cd light 0.7 m from the guest's face would clip to white. **Check once in PIE:** select a Glow point light → Details → *Intensity Units*. Either way, make it explicit:
  `L->SetIntensityUnits(ELightUnits::Candelas);` before `SetIntensity()` in `AMotelSite::Glow()`, and add parameters for source radius, source length, shadows, specular scale and IES.
- **New calibration: fixed manual exposure EV100 4 (day) / 3.5 (night)**. At that exposure the interior lamps use real-world-ish candela (a shaded 60 W-equivalent lamp ≈ 70 cd), and the sun is a compressed "game lux" value (200 lux, not 100 000) so indoor and outdoor sit about 2 stops apart instead of 10. The look-dev scene uses the same numbers (Blender sun strength = lux, point W = 4π·cd, film exposure = −(EV100 + log2 1.2)).
- Every existing emissive tuned for EV100 0 must be multiplied by 16 (2⁴) when the exposure changes.

## 2. Room 101

| Light | Keep / replace | UE location (cm) | Intensity | Temp | Attenuation | Shadows | Source radius / length | IES |
|---|---|---|---|---|---|---|---|---|
| L_R101_Ceiling | replaces ceiling Glow (225,236,240) 1150/495 — moved up to the fixture and to the room centre | (250, 230, 270) | **240 cd** (night 100) | 3000 K | 700 | High+ only (cubemap shadow, res 512) | 14 / 0 | `IES_FlushDome` (wide 120° downlight, ~10% up) |
| L_R101_TableLamp | replaces lamp Glow (425,173,140) 1000/290 — moved inside the shade | (457, 173, 128) | **70 cd** (gameplay switches it) | 2700 K | 420 | High+ only; shade mesh *Cast Shadow = off* | 9 / 0 | `IES_DrumShade` (bright up/down cones, sides ~35%) |
| L_R101_Vanity | replaces vanity Glow (408,76,192) 440/226 — moved to the light bar | (478, 68, 226) | **50 cd** | 3000 K | 320 | off | 3 / **55** (bar) | none |
| L_R101_Fill (new) | bounce stand-in (daylight off the blinds), Specular Scale 0; off at night | (150, 300, 215) | **70 cd** (×1.6 on Low) | 4300 K | 650 | off | 40 / 0 | none |
| L_R101_PorchSconce (new) | outside by the door, fixture already at (-18,184,178) | (-32, 184, 176) | **40 cd**, night only (5 cd dusk) | 2700 K | 480 | off (High: on at night) | 6 / 0 | `IES_WallSconce` (up/down wash) |
| L_R101_WindowBlinds (new, **Rect Light**) | daylight through the closed blinds; replaces the sun patch through the window | (13, 310, 152), rotation yaw 0 (faces +X into the room) | **150 cd** (×1.3 on Low), golden only | 5200 K | 650 | High+ only | Source Width 190 / Height 118 (the glass), Barn Door Angle 88 | none |

Notes: inverse-square falloff on all; *Max Draw Distance* 3000 cm for interior lights (fade 500) so a row of rooms doesn't cost 8 lights per room from the lot. Contact shadows 0.03 on the table lamp and ceiling (cheap, screen space, works on Low).
**Window stays closed (art lead decision, review P1-1).** Do **not** cut an opening in the front wall: the layout code keeps the TV (fit box Y 243-396, Z 107-197) and clipboard (Y 191-238) where they are, in front of the window. Instead:
- Add closed horizontal blinds inside the window frame (Y+215..Y+405, Z 93..211, on the wall's inner face X 10..12.5): cream slats, 2.2 cm tall at a 2.5 cm pitch with thin dark gaps. Their material has an emissive term (same Glow-style parameter) at **10 nits** by day (warm white FFF1DA) and **1.5 nits** at night (sodium/neon lot glow, FFC98A). A single unlit card with a slat texture works on Low.
- Add the rect light `L_R101_WindowBlinds` above (5200 K) just in front of the blinds. It gives a soft daylight wash with the TV casting a soft shadow, and keeps the teals teal. No sun reaches the room interior through the front wall any more; only the open door can let sun in.
- Look-dev: `build_blinds()` in lookdev.py (stand-in `lk_blinds_*` materials).

## 3. Front desk / lobby

| Light | Keep / replace | UE location | Intensity | Temp / colour | Attenuation | Shadows | Source radius | IES |
|---|---|---|---|---|---|---|---|---|
| L_Lobby_DeskPendant | replaces desk Glow (159,-340,214) 2200/500; a pendant over the guest edge of the counter (key light on the guest's face and the register) | (205, -317, 228) | **170 cd** | 2900 K | 560 | High+ | 10 | `IES_PendantCone` (70° down) |
| L_Lobby_Ceiling | replaces waiting-corner Glow (330,-640,240) 1500/480 | (330, -640, 272) | **180 cd** | 2850 K | 650 | High+ | 14 | `IES_FlushDome` |
| L_Lobby_StaffFill (new) | staff side + key board; Specular 0 | (400, -317, 250) | **45 cd** (×1.5 Low) | 3200 K | 520 | off | 40 | none |
| L_Lobby_Shelf | keep, retuned | (119, -677, 171) | **25 cd** | 3000 K | 250 | off | 4 | none |
| L_Lobby_Monitor | keep, retuned; Specular 0 | (252, -237, 140) | **6 cd** | rgb(190,235,245) ≈ 9000 K | 110 | off | 20 | none |
| L_Lobby_Neon (NeonGlow) | keep, night/sign fixed only | (-340, -493, 374) | **120 cd** | rgb(255,120,180) | 900 | off | 30 | none |

## 4. Sun, sky, fog, clouds — golden hour (default daytime look)

- **Sun** (directional): intensity **200 lux**, rotation **pitch −14, yaw 40** (phase 0 had yaw 12, which put a burnt-out patch on the register and key through the lobby entrance; was −29 / 37 originally), Light Color (255,236,214), *Atmosphere Sun Light* on (index 0) — the atmosphere warms it to ≈3200-3400 K at 14°. Source Angle **1.0°** (softer), Source Soft Angle 0. Dynamic Shadow Distance 6000 (Low 4000), 3 cascades (Low 2), Contact Shadow Length 0.02, Volumetric Scattering Intensity 1.0 (shafts through the door/window when volumetric fog is on).
- **SkyAtmosphere**: Mie Scattering Scale **0.006** (dusty desert haze, default 0.004), Mie Anisotropy 0.8, Ground Albedo (0.40, 0.30, 0.20), Rayleigh default, Multi-scattering 1.0, Height Fog Contribution 1.0.
- **SkyLight**: Real Time Capture on, intensity **1.0** (was 1.4; Lumen bounce adds the rest on High), Lower Hemisphere Is Solid Color on with **(0.16, 0.11, 0.07)** (warm desert bounce). Low: 1.2 (no bounce), and see §7 for the indoor leak.
- **Exponential Height Fog**: density **0.02**, height falloff 0.2, start distance **1800** (was 2600), inscattering from the sky atmosphere; Directional Inscattering Exponent 6, start 1500, colour (1.0, 0.62, 0.35) for the glow around the sun. Volumetric Fog (High+ only): extinction scale 0.4, scattering distribution 0.6, albedo (1.0, 0.92, 0.82), view distance 3000.
- **Volumetric Cloud** (High+ only, ~1.2 ms on a 1050 so not on Low): layer bottom 5 km, thickness 2 km, sparse coverage ~0.2 (stretched cirrus/alto streaks so the sunset tints their undersides pink-orange). Low: a painted cloud band on the sky-dome (unlit, ≤ 2 nits·16) instead.

## 5. Post-process volumes

Global unbound PPV (exterior and default) — **golden hour**:
- Exposure: Metering Mode **Manual**, Apply Physical Camera Exposure **off**, Exposure Compensation **−4.0** (≡ EV100 4). Local Exposure: Highlight Contrast 0.8, Shadow Contrast 0.85, Detail Strength 1.0 (keeps the bright window/doorway readable from inside).
- White balance: Temp **6500** outside (keeps the gold), Tint 0.
- Bloom: Standard, Intensity **0.45**, Threshold **1.2** (only emissives, chrome glints and the sun patch bloom), Size Scale 4. No convolution bloom.
- Vignette **0.3**. Grain 0. Chromatic aberration 0. Lens flare off. Motion blur off.
- Ambient occlusion (SSAO, Low/Medium; Lumen replaces it on High): Intensity **0.55**, Radius **80**, Power 2.0, Fade Out Distance 8000, Quality 50.
- Colour grade (ACES Film tonemapper, defaults Slope 0.88 / Toe 0.55 / Shoulder 0.26 / White Clip 0.04): Global Saturation 1.05, Global Contrast 1.04; **Shadows** Gain (0.94, 1.00, 1.05) and Offset (0, 0.004, 0.008) → teal-leaning shadows, Shadows Max 0.09; **Highlights** Gain (1.05, 1.00, 0.92), Highlights Min 0.5 → warm highlights; Midtones untouched. Blue Correction 0.6, Expand Gamut 1.0.

Interior PPVs (one bound box per room, one for the lobby; Blend Radius 60 cm so the change happens in the doorway, Priority 1):
- Exposure Compensation **−3.6** (review P2-11: +0.4 EV brighter than the exterior so rooms read bright and clean like the benchmarks), White Balance Temp **4500** (was 5000: lamps still read warm, but cream walls stay cream and teal stays teal instead of going peach/sage; the look-dev uses the same), Vignette 0.3, SSAO Intensity 0.65 Radius 60. Values in lights.json `presets.*.interior_ev100 / interior_white_balance_k`.

## 6. Emissives (nits, at the preset exposure)

| Surface | Golden hour | Night |
|---|---|---|
| Lamp shade (when on) | 25 | 25 |
| Ceiling dome diffuser | 40 | 40 |
| Vanity light bar globes (material slot `bulb_frosted` on Room_Vanity, same Glow parameter as the lamp shade) | 60 | 60 |
| Room window blinds (closed, lit from outside) | 10 | 1.5 |
| Desk monitor screen | 15 | 15 |
| Porch sconce glass | 2 | 30 |
| Room number plates (backlit) | 0 | 8 |
| VACANCY / neon tubes | 15 (dim, still reads as neon) | 60 |
| MOTEL sign bulbs | 0 | 40 |
| RECEPTION sign letters | 0 | 25 |
| Vending machine front | 20 | 20 |
| Occupied-room window glow card | 0 | 6 (warm curtain, 2800 K tint) |

## 7. Night preset

- Sun intensity 0 (hide it, its CSM still costs). **Moon**: second directional, **2.5 lux**, 7500 K, pitch −38 yaw 60, Atmosphere Sun Light index 1, source angle 0.5°, shadow distance 4000 (Low: no shadows).
- Sky: SkyAtmosphere gives a faint blue from the moon; Height fog inscattering colour (0.02, 0.05, 0.08), directional inscattering 0. SkyLight Real Time Capture, intensity 1.0, lower hemisphere (0.02, 0.025, 0.03).
- Exposure Compensation **−3.5** (EV100 3.5) outside, **−3.4** inside; White Balance Temp **4300** inside, 6500 outside. Room fill off, room ceiling dimmed to 100 cd, blinds at 1.5 nits: the table lamp and vanity bar make the warm pools.
- On: porch sconces, neon/VACANCY, MOTEL bulbs, RECEPTION sign, room numbers, occupied-room window cards, vending machine; table lamps in occupied rooms. Bloom Intensity 0.6 at night.
- Dusk (optional transition): sun pitch −4, 120 lux, 2800 K; sconces at 5 cd → 40 cd as the sun drops.

## 8. Scalability — Low (GTX 1050) vs High

| | Low / Medium | High / Epic |
|---|---|---|
| GI | none (Lumen off) — fill lights ×1.5-1.6 (`low_scale` in lights.json), SkyLight 1.2 | Lumen GI software, screen-probe quality default |
| Reflections | SSR + one Reflection Capture per room/lobby (128) | Lumen reflections; vanity mirror: Planar Reflection only on Epic, otherwise a cheap cubemap |
| Sun shadows | CSM, 2 cascades, 4000 cm, res 1024 | VSM |
| Point-light shadows | none (contact shadows only) | ceiling, table lamp, desk pendant, lobby ceiling |
| AO | SSAO (cheap) | Lumen short-range AO |
| Fog / clouds | height fog only | volumetric fog + volumetric cloud |
| AA | TAA (`r.AntiAliasingMethod=2`), 100% | TSR |

**Indoor sky leak on Low/Medium:** without Lumen the SkyLight is unshadowed indoors, which flattens rooms. Medium: turn on distance-field AO (`r.DistanceFieldAO=1`, `r.AOQuality=1`; the distance fields exist anyway for Lumen) — it gives the sky real occlusion for ~0.5-1 ms. Low: no DFAO; SkyLight intensity 0.7 instead of 1.2, fills ×1.6 so the lamps carry the room, SSAO for the corners. Verify both in PIE before locking.

Suggested `Config/DefaultScalability.ini` overrides:
```
[GlobalIlluminationQuality@0]
r.DynamicGlobalIlluminationMethod=0
r.Lumen.DiffuseIndirect.Allow=0
[GlobalIlluminationQuality@1]
r.DynamicGlobalIlluminationMethod=0
r.Lumen.DiffuseIndirect.Allow=0
[ReflectionQuality@0]
r.ReflectionMethod=2
[ReflectionQuality@1]
r.ReflectionMethod=2
[ShadowQuality@0]
r.Shadow.Virtual.Enable=0
r.Shadow.CSM.MaxCascades=2
r.Shadow.DistanceScale=0.7
[ShadowQuality@1]
r.Shadow.Virtual.Enable=0
r.Shadow.CSM.MaxCascades=2
[AntiAliasingQuality@0]
r.AntiAliasingMethod=2
[AntiAliasingQuality@1]
r.AntiAliasingMethod=2
[EffectsQuality@0]
r.VolumetricFog=0
r.VolumetricCloud=0
[EffectsQuality@1]
r.VolumetricFog=0
r.VolumetricCloud=0
```
C++: read `sg.GlobalIlluminationQuality` at BeginPlay and multiply the lights tagged `low_scale` in lights.json.

## 9. Things the art should know

- Under 2850 K lamps the teal accent paint (#366466) read olive green. The look-dev back wall now uses #2F5D6E (with the 3000 K ceiling and WB 4500 it stays teal); the game's wall paint should follow.
- Lamp shade: two-sided, Cast Shadow off, emissive 25 nits when the lamp is on; the light sits at the shade centre.
- Glass panes: no shadow casting (the sun must pass), roughness 0.05.

## 10. Look-dev scene

`/home/claude/bvenv/bin/python -I /home/claude/art/scripts/lighting/lookdev.py --cam cam_room_doorway [--preset night] [--samples 40] [--res 960 540] [--save]`
`build_room101()`, `build_desk()`, `place_props(slots)` (FBX, else .blend, else a clay fit-box proxy) and cameras `cam_room_doorway`, `cam_bed`, `cam_vanity`, `cam_desk_guest`, `cam_desk_staff` (90° horizontal FOV like the player camera). Wall paints/floors prefixed `lk_` are look-dev stand-ins, not shipping materials. `--save` writes `lookdev_<preset>.blend` next to this file.
