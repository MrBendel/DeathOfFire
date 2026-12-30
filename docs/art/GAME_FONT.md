# Ember Native

The main game font is an original set of hand-authored binary pixel masks in
`docs/art/game-font.json`. Edit those masks to change a glyph; do not rasterize
a desktop font or resize a rendered character.

Run `npm run art:font` to generate and install the font, then `npm run build`.
Run `npm run test:font` to validate the source and check generated assets.
`node scripts/capture_font_review.mjs after` captures real ROM menus and HUD
at native resolution and 3x nearest-neighbour enlargement.

Each printable nonspace ASCII glyph occupies one 8x16 sprite frame. Capitals
are generally 5x7 pixels; lowercase letters have a five-pixel x-height. Faces
start at x=1, capitals at y=5, and the baseline is y=11. Descenders reach y=13.
A one-pixel outline surrounds the integer mask. Advances are proportional;
digits have a fixed seven-pixel advance so counters remain steady.

The atlas stays 8x1504, 4bpp, with the same 94 frames and palette contract as
the previous font. Palette 0 is transparent, 1 is the dark outline, and 3–5
are warm ivory shades. Their exact RGB values are preserved because menu
rarity tinting identifies those colours. The existing debug 8x8 font retains
its own design.

Generated runtime files are `graphics/dof_font.bmp` and `include/dof_font.h`.
The installer also updates the private art mirror at `art/graphics/dof_font.bmp`.
There is no additional sprite VRAM cost: cell dimensions and frame count are
unchanged. Text can take less horizontal space because of the new advances.

If an old atlas and header are saved in `build/font-review/before`, generation
also produces a native-size comparison specimen and a 2x review image.

Validation of this replacement: native ROM build and source/output checks
passed. The ROM menu test passed camp, Hearth and pause layouts across all
72 arenas, with no dropped UI elements (widest help: 132 pixels; panel: 141).
Real ROM captures covered the camp menu, HUD, pause and rarity-tinted card
collection. The workshop regression test stops at its awakening-gem assertion;
the same assertion fails after rebuilding with the previous font as well.

## Ember Display

The separate combat streak lettering (`2X!`, `14X!`, up to `999X!`) retains
the original approved italic serif silhouettes, wide X, spacing and soft
stone/foliage palette. The original masks were recovered from the approved
atlas into `docs/art/display-font.json`. Those original shapes came from an
84px Times Bold Italic rasterization, 4x downsampling and thresholding.
Regeneration now uses the frozen pixel masks without rasterizing a font.

The full redraw was set aside in favour of seven individual face-pixel edits
to smooth diagonal steps and terminals in 2, 3, 5, 7, X and !. The JSON stores
the original masks alongside each edit and its reason, so the retouch can be
reviewed or reverted independently. The original masks reconstruct all twelve
frames pixel-for-pixel. The retouch changes fifteen palette indices in total
including the outline and shadow; all original advances remain exact.

Run `npm run art:streak` to install the display atlas. `npm run test:font`
checks both fonts. Runtime and combat previews share `scripts/display_font.py`
so the preview no longer has a separate desktop-font dependency. The atlas
retains twelve 32x32 frames (6 KiB), an 18-pixel layout height, and the same
frame order. Generated widths preserve centering and clipping calculations.

`python scripts/preview_display_font.py` creates native-size specimens and
enlarged details from the generated atlas. Save the previous atlas and its
metrics in `build/display-font-review/before` to include a comparison column.
Source/output validation and the ROM build pass. The existing kill-streak
combat regression currently reports zero allocated glyphs where it expects
three; this is reproducible after a full rebuild with the previous atlas and
metrics too, independently of the replacement font.
