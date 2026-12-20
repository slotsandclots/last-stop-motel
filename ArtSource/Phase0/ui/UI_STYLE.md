# Last Stop Motel — UI style (Phase 0)

Identity kept from the current game: deep navy panels, cream text, sunset-gold accents, a gold accent bar on every panel. What changes: real display fonts, chunkier hit targets, status shown as icon pills instead of plain words, one loud reward element (cash).
Reference: `hud_styleframe.png` (desk check-in, 1920×1080), `icons_sheet.png`. Generator: `/home/claude/art/scripts/ui/hud_styleframe.py`.
All sizes in px at 1080p; scale with the DPI curve (UMG *Scale to fit / shortest side*, 1080 = 1.0). Min size of any text: 19 px caps / 24 px body at 1080p.

## Type scale

| Token | Font | Size / line | Tracking | Use |
|---|---|---|---|---|
| cash | Oswald Bold | 64 / 72 | 0 | cash readout only |
| h1 | Oswald SemiBold | 56 / 64 | 0 | panel titles ("Assign a room") |
| name | Oswald SemiBold | 50 / 56 | 0 | guest name |
| num | Oswald SemiBold | 40 / 44 | 0 | room numbers, prices, primary button |
| h2 | Oswald Medium | 28-30 / 36 | +3% | secondary buttons, callout titles |
| label | Oswald Medium | 20-22 / 26 | +8-14% | ALL-CAPS labels, column heads, pills |
| body | Barlow Condensed Medium | 29 / 36 | 0 | descriptions, room notes |
| quote | Barlow Condensed SemiBold | 32 / 40 | 0 | guest speech |
| hint | Barlow Condensed Medium | 26 / 32 | 0 | key/mouse hints, footers |

Numbers use Oswald (tabular enough for prices). Never set body copy in Oswald; never set labels in Barlow.

## Colours

| Token | Hex | Use |
|---|---|---|
| navy (panel) | #08202A @ 93% | panel fill |
| navy-2 (row) | #0F3340 | list rows, secondary buttons, chips |
| navy-3 | #164252 | row outlines, portrait ring fill |
| line | #24566A | panel 2 px border |
| cream | #FFEECE | primary text |
| cream-2 | #E9D9B8 | secondary text |
| muted | #9DB5B8 | column heads, disabled, occupied rows |
| gold | #F7B451 | accent bar, prices, primary button |
| gold-hi / gold-lo | #FFD27A / #C9832C | button highlight / button lip, cash emboss |
| mint (positive) | #6FD8B2 on #1F6E5E or #185A55 | Ready, good fit, +cash |
| rust (negative) | #EE7D5F text/outline (fill #B93F29) | Dirty, broken, −cash, warnings |

Contrast on navy panel / navy-2 row: cream 14.7 / 11.7, gold 9.3 / 7.4, mint 9.7 / 7.7, rust 6.2 / 4.9, muted 7.8 / 6.2 (all ≥ 4.5:1). Navy on gold button 9.3:1; cream on the selected row 7.0:1. Never rely on colour alone: every status pill also carries an icon and a word.

## Panels

- Corner radius **16**, border **2 px** line colour, drop shadow 0/8 px, blur 18, black 47%.
- Accent: **6 px gold bar** — on top for full panels (desk, menus), on the left for HUD strips and the guest card.
- Padding 40 px (big panels) / 30 px (HUD strips). Row gap 12.
- 9-slice: texture 96×96 at 1080p, **margins 24 px** all sides (radius 16 + border 2 + 6 for the shadow/bar); the top-accent variant uses top margin 28. In UMG: Brush Draw As *Box*, Margin 0.25. Or skip textures and use UMG *Rounded Box* brushes (radius 16, outline 2) with a separate 6 px accent image.

## Buttons and rows

| Element | Height | Radius | Fill / border | Text |
|---|---|---|---|---|
| Primary (CTA) | **94** (86 face + 8 px gold-lo lip) | 14 | gold; top highlight white 18%; shadow 0/10 blur 12 | num 40, navy, +4% tracking; key-cap chip on the right (48×44, radius 8, gold-hi fill, 3 px navy border) |
| Secondary | 64 | 12 | navy-2, 2 px line | h2 30 cream |
| List row | 76 (expanded 112) | 12 | navy-2, 2 px navy-3 | num 40 + pill + body 29 + price 40 gold |
| Selected row | 112 | 12 | #185A55, 3 px mint, 12 px mint left bar, shadow | adds a second line: GOOD FIT + stars + tip |
| Disabled / occupied row | 76 | 12 | #0B2932 | all muted |
| Status pill | 38 | 19 | status colour @ 15% + 2 px outline | 22 px icon + label 21 |
| Chip (HUD) | 40-44 | 9-22 | navy-2 + 2 px status colour | label |

States: hover = border +1 px and fill +6% lightness; pressed = primary face moves down 4 px over its lip; focus (gamepad) = 3 px cream outline 4 px outside the element. Minimum hit target 64 px tall.

## Cash readout (reward moment)

Pill 234×102, radius 51, navy fill, 3 px gold border plus inner 1 px gold @ 35%; coin icon 66 px; figure Oswald Bold 64 gold with a 1 px gold-hi top edge and a 3 px dark-brown (#5A3410) drop. Four gold/cream sparkles around it. Pending income shows as a mint pill under it ("+$75 ON CHECK-IN"). On a payment: count up over 0.6 s, scale punch 1.0→1.12→1.0, sparkles burst and fade (0.5 s), mint "+$75" floats up 40 px and fades. Losses: rust pill, no sparkles, short shake (4 px, 0.2 s).

## Icons (all flat, single colour, 2-colour max with a knocked-out hole; 64 px master grid, 6 px stroke)

cash (coin with $), day (sun), star, room (key), bag (suitcase = walk-in/luggage), sheets (folded linen stack), cleaner (spray bottle), towels, delivery (taped box), goal (flag). Extra drawn for the frame: quiet (crescent moon), mouse (right button), person (guest/occupied). Export as 64 and 128 px white PNG masks (tint in UMG) or as an SVG font.

## Layout (1080p)

- Top-left: status strip (day, objective, room chips) at 36,30, 670 wide; cash pill to its right (726,30). These two are always on.
- Right: interaction panels (desk, shop, upgrades), 878 × up to 972, right margin 52.
- Bottom-left: guest card 860 × 306 (portrait ring, name, role pill, speech bubble in cream with a navy quote, request chips).
- Keep the centre 40% of the screen clear for the world; the crosshair zone never gets a panel.
