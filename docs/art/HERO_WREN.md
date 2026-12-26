# Wren — white-haired bow warrior (working name)

Status: original character exploration, not a playable fourth warrior yet.
The user-approved direction is a wiry human archer, white hair, a teal scarf,
a short bow, three single shots followed by a five-arrow fan. This pass
explores silhouette and poses before full animation or gameplay integration.

## Combat identity

**A → A → A → A: single arrow, single arrow, single arrow, five-arrow fan.**

Single arrows start at roughly half the melee warriors' damage in exchange
for long reach and fast travel. The fan rewards positioning against crowds;
each enemy can take only one hit from the whole fan, including at point-blank
range. Do not turn five overlapping arrows into five times the boss damage.
Keep movement available while shooting, with a brief grounded draw/release
rather than a planted casting animation or jump.

Prototype values to test later, not implemented statistics:

| Property | Initial direction |
| --- | --- |
| Normal chain | Three separate quick single-arrow attacks |
| Fourth press | Five-arrow fan at -24,-12,0,12,24 degrees around aim |
| Damage | About50% of melee per damaging arrow; tune upgraded scaling separately |
| Range | About100world units, constrained by walls and props |
| Flight | Fast physical travel, not hitscan or a magical beam |
| Movement | Keep directional movement; only a short draw accent |
| Input | Existing press/buffer rhythm, one follow-up queued; held A does not auto-combo |
| Aiming | D-pad facing with restrained aim assist, using the existing ranged feel |

Ranged attacks should remain responsive at close range. No mandatory minimum
shooting distance, lengthy charge on every shot, or bow winding up twice.
R's distinct ability is not chosen in this concept pass.

## Original visual design

- Compact adult adventurer proportions matching the current32px warriors.
- Solid bright white hair mass, warm tan skin and a calm, alert expression.
- Deep teal scarf with a clear trailing shape; hood down so the hair reads.
- Practical ivory/sand tunic, dark trousers and brown leather bracers/boots.
- Small curved wooden bow, visible string and a compact quiver.
- Physical ivory/gold arrows with shaft, arrowhead and fletching.
- Full draw uses a straight bow arm and the other hand at the cheek; the pose
  must read as archery rather than a reused dagger or melee stance.
- Fan release gets a wider grounded stance, torso rotation and scarf motion.
  It does not need a spin or jump.

The white hair distinguishes the character from cyan Sky, red Sai and pink
Rose. Teal can sit within the forest palette while the ivory/gold projectile
silhouette stays readable against foliage. Avoid a broad glow cloud that
turns the arrows into a flame attack.

Source: `art/source/hero_wren/v001-concept/`, including exact built-in imagegen
prompt and provenance. The four source cells explore ready idle, full draw,
single-shot release and fan release. The concept embeds arrows to communicate
the action; production body art and projectile/effect art must be separate.

The32px ready/draw scale study is saved at
`build/hero-wren/warrior-comparison.png`, alongside Sky, Sai and Rose. Rebuild
with `npm run art:wren:concept`. `docs/art/hero-wren.json` defines the fixed
RGB555 palette and body anchors; `build/hero-wren/native/` contains the two
4bpp candidate frames and conversion report. Native-frame validation found
no empty or clipped frames. The two release/fan source cells are intentionally
excluded from this body-only conversion, with that omission recorded in
`build/hero-wren/review.json`. No playable roster, existing graphics or ROM
behavior is changed by this concept builder.

## Production path

First review the concept at32x32 alongside current warriors. Then author idle,
directional run, full draw/release, fan release, death, fall and camp activity.
Rear shooting and bow-hand anatomy need their own drawings. Keep the body
foot anchor at16,29 and avoid exaggerated running bounce.

Native body art should reuse one15-color opaque palette plus transparency;
projectile ivory and gold should bind to that same palette. Start the arrow
sprite at16x8 or8x16, with baked direction frames instead of a new affine
matrix per arrow. Flight trails and fan accents stay separate and bounded.

Each shot/fan gets one volley identity. Record a victim's first collision
with that volley, consume colliding arrows, and prevent duplicate damage
from its remaining arrows. Closed Sir Scrape armor must block arrows before
damage/crit/status rolls, with at most one shove from a fan. Do not route A's
arrow through the extend/return knife logic or accidentally attach a chain.

The fourth warrior will need a registry entry, camp seat, save compatibility
and ranged attack profile. Current camp arrays include legacy hero IDs and
must be generalized before adding another ID. Switching warriors must clear
projectiles and effect handles. Camp-idle idea: braiding a spare cord, with
the bow stowed, keeping the existing relaxed weapon-free camp presentation.
