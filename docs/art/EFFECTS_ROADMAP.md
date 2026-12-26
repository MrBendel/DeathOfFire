# Next visual feedback pass

Phase one is installed: three original weapon-contact bursts plus Cairn Hurler
stone chips and a single stone breakup. See [IMPACT_SYSTEM.md](IMPACT_SYSTEM.md)
for runtime bounds, source art, rebuild instructions and ROM checks. Non-stone
material effects, new recoil poses and status accents below remain planned.

The shared implementation design is now in [IMPACT_SYSTEM.md](IMPACT_SYSTEM.md),
with a machine-readable registry in `impact-system.json` and a dry-run planner.

Current systems already provide weapon swipes, hit flashes, knockback, hitstop,
camera shake, authored enemy deaths, dash afterimages/dust, biome particles,
breakable props, card reveals and several elemental effects. The next pass
should give these a consistent visual language and stronger contact feedback.

1. Weapon-specific contact bursts: a quick needle glint for daggers, crossed
   steel sparks for sai, broad edge glints for swords. Trigger at the enemy's
   contact point; the swipe stays on its swing path. Four to six16px frames,
   reusing weapon palettes and capped simultaneous effects.
2. Material-specific reactions and deaths: goo squash/splashes, stone chips
   and cracks, cloth/fur recoil and dust skids. Use a short directional recoil
   pose, then existing recovery/death. Reserve bigger bursts for finishing hits.
3. Visible card-driven growth: coherent flame/ice/lightning/thorn accents and
   milestone variants, preserving the core attack silhouette and readable enemy
   warnings. Existing elemental code supplies triggers; this is an art-language
   upgrade, not a proposal to add every mechanic from scratch.
4. Reactive ground: grass flecks from steps/cuts, water ripples, stone grit,
   and brief marks from heavy landings. Existing ambience becomes responsive
   to movement and combat rather than relying only on drifting particles.
5. Light and depth: restrained firelight palette pulses, metal glints, selected
   foreground haze and clearer shadow separation. Use palette/tile animation
   and authored sprites within GBA budgets rather than full-screen effects.
6. Reward punctuation: refine existing rarity reveals, add a short loot bounce
   and collection trail, and give bosses a distinct finishing beat. Keep the
   compact streak-number UI and leave gameplay sightlines clear.

Recommended first prototype: Sai striking a stone enemy. Crossed contact spark,
two-frame recoil, a few chips, then a larger crack/chunk burst on the killing
hit. Judge the whole sequence at native240x160 and repeat it in a crowded room.
Small16px effects cost four tiles each; share active palettes, cap count and
preserve the96-tile gameplay reserve. Avoid raising global shake or adding
constant glow to compensate for unclear silhouettes or slow timing.
