# Raccoon thief: first native reduction

Original exploratory animal protagonist, using the existing hero 8 x 4 pose
layout, fixed southeast camera and (16,29) native anchor. Human hero is unchanged.

Rebuild: `python scripts/hero_art_pipeline.py docs/art/raccoon-thief.json --out build/raccoon-thief --strict`.

Outputs: 23 poses at 32 x 32, one 16-entry RGB555 palette including transparency,
4bpp BMP and JSON, contact.png, motion.gif and self-contained review.html.
Butano BMP parser accepted the candidate; conversion reported no clipping,
empty frames, duplicate adjacent frames or source-layout warnings.

The natural eye mask, ears, ochre cape, pale dagger and broad tail survive.
The turquoise scarf becomes very small and tail rings simplify. A manual pixel
cleanup / stronger scarf silhouette would help before production. Pose timing
is inherited blocking, not the current production heroine's tuned movement.
Run bounce and directional art still need review; this is not installed in ROM.

`build/raccoon-thief/in-scene.png` shows a forest mockup with one native sprite
on a 240 x 160 crop, enlarged 2x without smoothing, plus 4x and actual-size views.
