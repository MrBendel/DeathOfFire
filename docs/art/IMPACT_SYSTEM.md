# Shared warrior impact system

Status: phase one installed in the ROM. Sky, Sai and Rose have original weapon
contact bursts on normal, heavy, spin, lunge and ranged hits. Cairn Hurlers shed
stone chips and produce one larger breakup at canonical death. Other material
art, new recoil poses and elemental accents remain planned. Existing trails,
damage, controls and enemy behavior are preserved.

The goal is a consistent, physical response to every successful strike while
keeping each warrior recognizable. An impact is composed from independent
weapon, target-material, attack-beat and active-status profiles. We author a
small library of parts, rather than a separate animation for every warrior,
enemy, card and attack combination.

Configuration: [impact-system.json](impact-system.json). Planning tool:
`python scripts/plan_impact_feedback.py --validate`.

## Installed starter kit

| Runtime sheet | Profile | Native size | Samples |
| --- | --- | --- | --- |
| `impact_needle` | Sky dagger (legacy Kael binding compatible) | 16x16 | 6 |
| `impact_cross` | Sai paired steel glints | 16x16 | 6 |
| `impact_edge` | Rose broken sword crescent | 16x16 | 6 |
| `impact_chips` | Surviving Cairn Hurler hit | 16x16 | 6 |
| `impact_chunks` | Canonical Cairn Hurler death, any damage channel | 32x32 | 6 |

Original high-resolution RGBA masters, exact built-in imagegen prompts and
SHA256 provenance are under `art/source/impact/v001/`. Rebuild with
`npm run art:impact:install`. The installer partitions the fixed 3x2 source
grid, resamples with BOX and thresholds alpha at128, then maps to neutral
outline/mid/highlight slots in existing body palettes. Dagger, sai and chips
finish with a transparent native sample where the final particles become
subpixel; the exported review records this explicitly. It does not invent
replacement pixels or import reference-game artwork.

The five public `graphics/impact_*.bmp` and matching JSON files are sufficient
for CI/builds without the private art checkout. They contain6KiB of 4bpp tile
data before palettes. No new sprite palette bank is required. Runtime contact
buffers reuse the active warrior palette, including the legacy Kael variant;
stone layers retain the victim's actual palette handle.

`impact_layer` owns one copied-event queue (24), a recent identity cache (64),
and six fixed slots. Each slot has stable RAM backing for one streamed frame;
`reload_tiles_ref()` uploads changes into the same VRAM allocation. Independent
overlaps cannot mutate a shared frame. Six small sprites cost24tiles; one large
plus five small cost36tiles (1152bytes). Only one large sprite is admitted.
Every allocation leaves the96-tile/eight-sprite reserve. Existing palette
handles mean palette capacity is unaffected. Contacts displace optional chips
first; lower-priority layers cannot displace contacts. Effects may be skipped
without changing damage, enemy death, telegraphs or pickups.

Enemy generations are monotonically assigned for the run, independent of
vector erasure/reuse. Keys are `(victim generation, attack serial, source)`;
melee, outward knife, return knife and canonical death have separate sources.
Room cleanup releases queued palette handles and sprites. Hitstop and menus
pause effect clocks with the world. A lethal direct hit omits ordinary chips;
a same-frame proc kill also suppresses queued chips. The death transition
emits the breakup once, including damage-over-time kills. Only stone death
material is implemented in this pass; all existing body death art remains.

`hero_hit` still performs the same damage/crit rolls, and exposes that resolved
damage and crit to `strike_feedback`. There is no cosmetic RNG draw. Feedback
uses maximum pause requests (normal1, heavy/spin/lunge2, kill2, crit4), with
one ordinary pause per spin. Existing elite/boss/reward pauses remain separate.
Lethal knife feedback now follows the shared2-tick kill rule (previously3).
No attack timing, hitboxes, movement or knockback changed. New recoil pose art
and non-stone materials/status accents remain future phases.

Generated runtime timing/profile constants are checked in as
`include/dof_impact_art.h`. Regenerate with
`python scripts/build_impact_registry.py`; `--check` detects registry drift.
There is no runtime JSON parser.

Validation: `npm run test:impact` checks whiffs, normal/spin hits for all three
playable warriors, chips, one breakup, unique outward/return feedback, reused
enemy storage, and overlapping multi-wave combat. The crowd recordings show
28/33/33 contacts for Sky/Sai/Rose, up to4 live contacts, no skipped effects,
and at least270/349/397 free sprite tiles respectively. The stone test peaks
at28 live effect tiles. These are observed fights, not a synthetic claim of
20 simultaneous runtime hits; the planning validator separately tests20-hit
saturation, queue overflow and zero-budget fallbacks.

The build, legacy combo, Sai, Rose, camp roster, real playable damage, Cairn
Hurler behavior/death and all-arena sprite-memory checks pass. Every arena
retains at least480 free sprite tiles after setup. The Rose animation-only test
uses a clear floor to avoid a sword-broken urn opening a paused loot dialog.
Native previews: `build/impact-art/starter-kit.gif` and the actual ROM capture
`build/impact-preview/sai-stone.gif` (`node scripts/capture_impact.mjs`).

## The visual recipe

| Layer | Owner | Meaning | Example |
| --- | --- | --- | --- |
| Body and weapon trail | Warrior animation | What move is being performed | Existing sai ring swipe or Rose's sword sweep |
| Contact burst | Weapon family | Where the hit connected | Needle nick, crossed sai glint, broad sword-edge flare |
| Target reaction | Enemy/material adapter | What it feels like to strike this target | Recoil, goo wobble, rigid stone jolt |
| Material particles | Target material | What was struck | Stone chips, slime droplets, spirit wisps |
| Status accent | Actually applied combat effect | What a card/boon added to this hit | Ember flecks or charge snap |
| Kill punctuation | Canonical death transition | That this was the finishing blow | Larger stone chunks, replacing the ordinary chip overlay |

Air swings keep their approved body and trail animation. Contact bursts appear
only after a resolved damaging hit, at the target contact point. Contact art
does not orbit the hero, move the weapon trail, enlarge a hitbox, add damage or
change an enemy's material resistance.

## Warrior identity

| Warrior | Weapon profile | Contact signature | Beat character |
| --- | --- | --- | --- |
| Sky | Dagger | Narrow ivory nick with a fast tapered glint | Quick and precise |
| Kael | Dagger, reused geometry | Same glint with his palette binding | Existing companion variant |
| Sai | Paired sai | Two offset hooked steel sparks crossing at the contact | Snapping alternating hits and circular finisher |
| Rose | Sword | Broad edge flare ending in a short broken crescent | Sweeping cuts, emphatic cleave and grounded spin |

Normal/heavy/spin/lunge/ranged are beat tags. A specific move can override its
motion tag (cut, pierce, cleave, future crush) without changing the warrior's
signature. Rose's knife uses a piercing motion and her registered contact
language; new weapon families can register a separate projectile signature if
the art calls for one. The first kit needs one contact drawing set per family.

New warriors register an impact profile and palette binding. Reusing a weapon
family requires no new hand-drawn material reactions or impact-resolution
branches. This describes adding impact support, not the separate work of
authoring and integrating a new character's actual moveset.

## Target materials

| Material | Ordinary hit | Finishing hit | Body response |
| --- | --- | --- | --- |
| Soft/fur | Main weapon contact is usually enough | Small dust/tuft breakup | Brief directional recoil |
| Slime | A few thick droplets | Larger splash and collapse | Squash and wobble |
| Stone | Sharp chips | Cracks and heavier chunks | Small rigid jolt |
| Spirit | Thin torn wisps | Silhouette unravel | Brief ripple |
| Metal | Short hard sparks | A few larger fragments | Restrained jolt |
| Wood | Splinters | Broken splinter fan | Short recoil |

All ten current `enemy_kind` values have explicit mappings in the registry.
Cairn Hurler is the stone test target. Mossback Mauler uses soft-body feedback;
the stone relative has its own material. Warden's armor defaults to metal, with
explicit overrides available for distinct boss variants. These are visual
definitions, not new armor mechanics. Future props can use the same material
interface after their existing damage resolver accepts a hit.

The death system emits one `DeathEvent` when its existing death state starts.
A lethal `HitEvent` omits its ordinary material overlay; the canonical death
event supplies the larger breakup. This also covers burn, lightning and
environment kills, and prevents duplicate chip-plus-shatter effects. Existing
authored deaths and boss phase/attack cleanup remain authoritative.

## One combat-to-feedback boundary

```mermaid
flowchart TD
    A[Resolve damage once] --> B[HitEvent with final amount and flags]
    B --> C[Shared feedback coordinator]
    D[Existing death-state transition] --> E[DeathEvent]
    E --> C
    W[Warrior and weapon profiles] --> C
    M[Target material and anchor] --> C
    S[Applied status tags] --> C
    C --> R[Actor visual reaction]
    C --> P[One combined pause / camera / sound request]
    C --> G[Sprite and palette admission]
    G --> F[Contact + optional material + optional accent]
```

`HitEvent` is a copied value, not a pointer into the enemy vector:

| Field | Contract |
| --- | --- |
| Attack key | Attacker UID + source family + instance ID; distinct between melee, projectiles and procs |
| Victim key | Entity slot + generation, so recycled enemy slots do not collide |
| Sub-hit | Zero for a normal cut; outward/returning projectile phases use distinct values |
| Warrior / weapon / beat / motion | Profile keys and actual attack metadata |
| Contact ground position | The struck edge of the victim, in world coordinates |
| Contact lift / target anchor | Authored pixels above the victim's floor root |
| Incoming world direction | Actual attack/projectile direction, with isometric projection applied once |
| Material / target palette | Snapshotted target definition and safe palette binding |
| Outcome / damage / critical / killed | Final resolver result; never inferred from the VFX or damage magnitude |
| Applied status tags | Effects actually applied by this attack |
| Boss / elite / focus flags | Priority and reaction restrictions |

Feedback deduplicates `(attack key, victim key, sub-hit)`. Death deduplicates
the victim generation. Existing `last_swing` and projectile hit tracking still
control damage independently. A periodic burn tick emits no weapon contact or
impact pause; its eventual death still emits a material death event. Blocked
or immune outcomes are outside the damaging-contact queue and do not masquerade
as landed hits. A future block/ward cue can have its own result profile.

Contact anchors use the same `dof_iso::project` and ground root as the target.
An authored chest/stone-face anchor supplies lift; chips can fall toward the
floor while the bright core stays at contact. No new screen/world coordinate
convention is introduced. Direction variants should be baked at native size
when possible, using the existing eight-angle projection convention.

## Timing and impact emphasis

The base six-frame contact clip uses ticks `[1,1,2,2,2,2]`: immediate nick,
bright peak, then a quick broken trail. Small chips use `[1,2,2,2,3,3]`; the
larger finishing breakup uses `[1,2,2,3,3,3]`. All end within sixteen gameplay
ticks, pause in menus/hitstop, and never linger as an opaque aura.

The design starts from current game values: normal/ranged impacts request one
pause tick, heavy/lunge/spin request two, criticals request four and a normal
kill requests two. These combine by **maximum**, as current `hit_pause` already
does; they are never added per victim. Explicit elite/boss/card cinematic beats
retain their existing separate requests. Existing A/B/R buffering during pauses
must continue to work. Camera and sound requests likewise coalesce once per
frame/attack, with a priority winner instead of one sound and shake per chip.

Visual recoil defaults to one pixel, or two for heavier beats, returning quickly
to zero. Bosses cap displacement at zero/one pixel by material. Recoil is a
render offset or safe authored reaction frame: it does not cancel boss attacks,
alter AI timers, move hurtboxes, double existing gameplay knockback, reset a
glob's hop, or shift floor telegraphs. Existing flash is the fallback when a
reaction pose/affine resource is unavailable. Death overrides recoil.

## Cards and elemental accents

The present card system mostly changes stats; the boon system already applies
Burn and Charge. The first status adapters read those actual applied effects.
Stat-only cards do not invent flames, and a high rarity does not automatically
produce a larger contact burst. Critical/heavy flags select emphasis from the
real damage result. Ice/thorn accents can be registered when their mechanics
are active, using the same interface.

At most one status accent is admitted per hit. Burn+Charge has a single planned
composite accent, so a dual effect does not require stacking two extra sprites.
Until the new accent exists, existing burn/charge visuals continue to communicate
the status. Secondary lightning damage is tagged as a proc and cannot recursively
emit another melee contact/status proc. Cosmetics use a separate visual RNG (or
deterministic variation); they must never advance spawn, critical, card-drop or
loot RNG streams.

## GBA budgets and graceful degradation

The new contact layer has six sprite slots and a36-tile resident cap, with at
most one32px sprite. Six16px effects use24tiles; one32px plus five16px effects
use36tiles =1,152bytes. Only current frames are resident. Logical admission is
also checked against actual `dof_sprite_guard` availability, preserving96tiles
and two palette banks for gameplay. Deferred frees still count until Butano's
next update; no guessed free-memory count is used to force allocation.

Source art uses a few semantic shading roles. The installer remaps those roles
to the warrior or target's existing palette and bakes the matching palette
binding; the importer can preserve the shared bank. Reusing a drawing does not
assume that different hero palettes use the same color indices. Phase1 uses
existing warrior/target palettes. A later accent may use at most one additional
bank, only when the existing reserve check permits it.

The queue holds24 feedback events. Boss/focus/kill/critical/heavy priority uses
stable tie-breaking. All gameplay damage still resolves if feedback is dropped.
Within the admitted batch, main weapon contacts are allocated first, then
material death cues, ordinary material particles, and finally status accents.
In a crowd, six short contact sparks can replace several fully layered hits.
Enemy attack warnings, body animation, controls and existing death behavior
are outside this optional pool. If all allocations fail, existing flash,
knockback and death still work.

Small material death cues remain optional during crowded kills; an important
boss death's authored/cinematic presentation does not depend on this pool.
Counters should expose requested/admitted/dropped layers, duplicate events,
live sprites, resident/peak tiles, palette skips and combined pause ticks.

## First build: all warriors against stone

Five shared drawing sets cover the first slice:

1. Dagger contact: needle glint,16px, six frames.
2. Sai contact: crossed hooked glint,16px, six frames.
3. Sword contact: broad edge flare,16px, six frames.
4. Stone chips:16px, six frames, shared by all warriors.
5. Stone finishing chunks:32px, six frames, shared by all warriors.

That is thirty drawings and6KiB of raw4bpp source tiles before directional or
palette-bound exports. It is not six new animations for every warrior/enemy
pair. Benchmark the single-hit sequence and a crowded spin at native240x160.
Keep each warrior's approved swipes and body timings.

The next passes add slime/soft/spirit reactions, then metal/wood, then status
accents. Reactions share a material adapter and intensity table; optional
special enemies can supply their own pose, anchor or chip shape.

## Integration path

1. Generate versioned masters with imagegen; save exact prompts/provenance.
   Six cells per clip in a3x2 grid, centered fixed contact pivot, transparent gutters, no baked global
   camera shake. Native preview over forest/stone backgrounds is mandatory.
2. Install4bpp source clips and palette bindings. Generate compact C++ tables
   from the registry at build time; no JSON parsing or asset-name strings in ROM.
3. Extend damage results to return the existing rolled critical flag. Current
   `hero_hit` both rolls damage and requests pause/shake; move those feedback
   requests to the coordinator while preserving the same result and RNG calls.
   Do not reroll a critical to choose its artwork.
4. Publish resolved events from normal swings, both spin paths, lunge and
   returning-projectile outward/return hits. `on_strike_hit` currently applies
   status and is not called for every possible damage channel; it cannot be
   the sole event hook. Canonical deaths also cover periodic/proc kills.
5. Render streamed optional frames through the existing guard, using stable
   tile allocations, then coalesce feedback requests at the frame boundary.
   Clear queues and handles on room change, death, reset and scene destruction.
6. ROM acceptance: every warrior lands normal and finishing hits on real foes;
   outward/return hits remain distinct; critical RNG is unchanged; boss attacks
   survive cosmetic recoil; menus pause clocks; no duplicate death burst;
   twenty simultaneous hits stay inside limits; zero-budget cosmetics preserve
   damage/control; sprite/palette reserves and input buffering remain intact.

## Review the design now

```text
python scripts/plan_impact_feedback.py --validate
python scripts/plan_impact_feedback.py --hero sai --material stone --kill
python scripts/plan_impact_feedback.py --hero rose --material slime --beat heavy --status charge
python scripts/plan_impact_feedback.py --hero sky --material stone --tiles 0 --slots 0
```

The tool resolves480 combinations across four registered variants, six materials,
five beats and four active-status sets. It also exercises crowded lethal hits,
queue overflow, duplicate notifications, blocked hits and empty allocation
budgets. Outputs are design plans under `build/impact-system/`, not rendered
animations or evidence that the runtime system is already installed.
