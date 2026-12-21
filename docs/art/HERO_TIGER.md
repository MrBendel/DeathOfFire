# Tiger hybrid: original claw-fighter exploration

New half-human, half-tiger male adventurer: mostly human face, feline ears and
amber eyes, striped forearms, orange/gold tousled hair and striped tail. Deep
teal vest, cream wrap, ochre sash, plum trousers and paired silver-steel claw
gauntlets. Rei is a broad beastman/rogue inspiration, not copied character art.

Original source, exact built-in imagegen prompt and provenance:
`art/source/hero_tiger/v001-claw-fighter/`. Manifest: `hero-tiger.json`.
Rebuild: `python scripts/build_tiger_preview.py`.

The source contains idle, run, a two-hit claw combo, launch/catch, death, dash,
and a detached right metal claw assembly in the last cell. The ranged move
launches the whole right metal knuckle housing and its three talons; his actual
gloved hand remains intact. The prototype uses the existing repeating chain
mechanics to extend then recall the housing. It is an equipment launch,
not a severed hand, energy projectile or a single thrown claw blade.

Native study: 31 exported 32 x 32 frames including a projectile-reference cell,
15 opaque RGB555 colors + transparency. Ranged projectile separately exports
as 16 x 16; chain links and projectile share the body palette. Stream only the
necessary tiles; do not allocate the entire character/chain atlas in OBJ VRAM.

The raw ranged follow-through drawing in source cell 20 reattaches the housing
too early. It is omitted from playback; the empty-hand release pose holds until
the recall/catch, then the gauntlet reattaches. Release tick 8, recall 23,
catch 33. Ranged gauntlet launch is provisional and has not been integrated
into combat code or saves.

Outputs in `build/hero-tiger/`: concept-and-scale.png, claws.gif, launch.gif,
launch-slow.gif, run.gif and contact.png. These previews crop low-alpha source
haze as part of the normal native/source review export. The broad claws read,
but individual stripes and fingers simplify substantially at 32 x 32.

Conversion reports 8 source-cell edge findings and 1 intentionally unused cell,
with no native canvas clipping or empty-frame findings. Pose registration,
pixel cleanup, other facings and final attack cadence need production review.
This character is an exploration; existing production heroes are unchanged.
