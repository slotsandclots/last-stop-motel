# UI fonts

| File | Family / weight | Use |
|---|---|---|
| Oswald-500.ttf | Oswald Medium | caps labels, column heads, secondary buttons |
| Oswald-600.ttf | Oswald SemiBold | titles, names, room numbers, prices, primary button |
| Oswald-700.ttf | Oswald Bold | cash readout, key caps |
| BarlowCondensed-400.ttf | Barlow Condensed Regular | long body text, tooltips |
| BarlowCondensed-500.ttf | Barlow Condensed Medium | body text, hints |
| BarlowCondensed-600.ttf | Barlow Condensed SemiBold | guest speech, objective line |

Source: npm packages `@fontsource/oswald@5.3.1` and `@fontsource/barlow-condensed@5.3.1` (registry.npmjs.org), latin subset woff2 converted to TTF with fontTools (glyph outlines unchanged; Latin basic subset only: no accented Latin-ext or Cyrillic. Fetch the latin-ext files the same way before localising).
Licence: SIL Open Font License 1.1, texts copied from the packages: `OFL-Oswald.txt` (Copyright 2016 The Oswald Project Authors), `OFL-BarlowCondensed.txt` (Copyright 2017 The Barlow Project Authors). Neither family declares a Reserved Font Name. Ship the licence texts with the game (e.g. in a credits/licences folder); the fonts may be embedded and bundled, not sold on their own.
Unreal: import each TTF as a Font Face (Hinting: Auto, Loading Policy: Lazy Load), then make a composite Font asset `F_Oswald` (Medium/SemiBold/Bold typefaces) and `F_Barlow` (Regular/Medium/SemiBold).
