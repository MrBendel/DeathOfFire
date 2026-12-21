# Wolf duelist: sky-blue sword scale study

Current approved concept source: `art/source/hero_wolf/v005-sky-blue/wolf-se.png`.
The guard uses two paws around one forward-up sword hilt. The user's sampled
button blue is #00A6F0; native RGB555 snaps the main tone to #00A0F0.

Manifest: `wolf-duelist-sky-blue.json`. Rebuild the scale proof with
`python scripts/build_wolf_scale_preview.py`. Output: `build/wolf-duelist-sky-blue`.
Native candidate: 23 frames at 32 x 32, 4bpp, 15 opaque colors + transparency,
shared (16,29) pivot. Candidate only; no game sprites or runtime code changed.
The comparator uses the existing raccoon candidate if it has been built.

The blue sword and wolf silhouette survive reduction. Individual fingers do
not: the two paws are a small joined shape around the hilt. Body shading and
scarf/sash detail simplify. The concept's alpha glow is thresholded by the
native converter; a production glow should be a separate, resource-budgeted
VFX layer rather than baked diffuse transparency.

Conversion reports 19 source-layout findings: glow/weapon artwork touches
cell boundaries and two nominally unused cells contain overflow. No native
canvas-clipping warnings were reported. The idle scale proof is useful for
proportion/color assessment, but the full motion GIF and strip are uncleaned
candidates. Separate glow, re-register complete poses into padded cells and
verify two-handed grip and consistent sword length before production export.
Do not install this strip as a finished replacement for the current hero.
