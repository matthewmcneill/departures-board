<!--
  Departures Board (c) 2025-2026 Gadec Software
  Refactored for v3.0 by Matt McNeill 2026 CB Labs
  https://github.com/gadec-uk/departures-board
  This work is licensed under Creative Commons Attribution-NonCommercial-ShareAlike 4.0 International.
  To view a copy of this license, visit https://creativecommons.org/licenses/by-nc-sa/4.0/
-->

# Fonts: copies of the legacy BDFs

These 12 `.bdf` files are **copies**. The source of truth is
`modules/displayManager/fonts/source/` (Gadec's original fonts; there each `.bdf` is
generated from its `.txt` glyph dump by `scripts/build_fonts.py`).

They are copied because U8G2GL's `<bdf src>` reads only files inside the project
directory: a `src` that leaves it (`../../modules/...`) is skipped by the loader and
`u8g2gl generate` refuses the font. Do not edit them here.

**Refresh** after a font changes in the firmware (from the repository root):

```bash
cp modules/displayManager/fonts/source/*.bdf uidesign/u8g2gl/fonts/
```

**Check** that the copies are current (prints nothing when they are):

```bash
for f in modules/displayManager/fonts/source/*.bdf; do
  cmp -s "$f" "uidesign/u8g2gl/fonts/$(basename "$f")" || echo "stale: $(basename "$f")"
done
```

`globals.xml` gives each font a `range` equal to the glyphs the BDF holds, which is what
the legacy build compiles (`bdfconv -m 0-65535`). A font that gains glyphs needs its
`range` widened too.
