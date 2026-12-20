# Combat feedback sketch

Run `npm run art:feedback`, then open `/feedback` on the art preview server.

A single scene-colored `NX!` kill-streak pop appears next to the player, bounces when
refreshed by a kill, and disappears after 38 ticks (about 0.63 seconds).
The text uses slanted serif glyphs with four pale stone shading bands and a deep foliage
outline. All six lettering colors are sampled directly from the visible
Brook Trail background crop, rasterized into a native-resolution sprite. The sketch renders
Windows Times New Roman Bold Italic from the installed font; it does not
copy or bundle the font file. The scene is
composed at 240×160 and enlarged with nearest-neighbor scaling.

The visual mockup uses the current heroine, enemies, chained cyclone, and
Brook Trail background. Scripted kills show a streak reaching 14X!.

The kill-streak lettering is now integrated into the ROM. The first kill
stays quiet; another kill within three seconds displays 2X!, then subsequent
kills refresh the pop and increment the streak. It is cosmetic, with no
damage multiplier. After 38 gameplay frames the sprites disappear; the streak
resets after 180 frames without a kill, or when a room loads. Menus pause
the clocks. Display is capped at 999X!, uses at most five 32×32 sprites,
and stays below the permanent HUD and inside the screen.

Run `npm run art:streak` to regenerate the committed 12-glyph atlas and
width table (6 KiB uncompressed). Normal builds consume those baked files
and do not require the installed Windows font. `npm run test:streak`
checks real enemy kills, quiet first kills, pop expiry, and room reset
through the ROM harness.

Generated GIFs, stills, and layout metadata live in `build/feedback-art/`.
The renderer uses existing assets from `build/combo-art/` and
`build/attack-art/`. The preview offers normal and half-speed playback.
