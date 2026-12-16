# Bramblebeak and Mossback Mauler

Two original forest enemies are installed in the game. The reference mapping
and design study are in [NEXT_ENEMIES.md](NEXT_ENEMIES.md). Generation used the
built-in image tool; exact prompts, source versions and SHA-256 provenance are
retained. Extracted reference pixels are not included in production art.

The Mauler also has a [Cairn Hurler](CAIRN_HURLER.md) stone relative with a
separate boulder-throw animation and a dodgeable marked landing attack.

| Enemy | Runtime cell | Drawings + flash | Shared palette bank | First appearance |
| --- | --- | --- | --- | --- |
| Bramblebeak | 32×32 | 30 + 1 (15.5 KiB) | Cyan heroine | Room 1, wave 2 |
| Mossback Mauler | 64×64 | 40 + 1 (82 KiB) | Censer Wisp / Ember Glob | Room 2 |

Each has separate SE and NE movement and attack strips, mirrored for west.
These are two three-quarter views, not five distinct cardinal/diagonal views.
Death uses its SE strip. Both retain the same ground point and native body
scale between views. Bramblebeak stands about 20 pixels tall; Mauler about
44, next to the heroine's roughly 26 pixels. The lineup preview uses one scale
for every character so the size difference is visible.

## Behavior and timing

**Bramblebeak** scuttles toward the player, then crouches for 18 ticks before a
straight beak-first rush. It locks its heading when the crouch begins. Only
ticks 18–29 of the 48-tick attack can hurt; the remaining 18 ticks are braking
and recovery. The rush moves at 3.5 world units/tick before Heat modifiers.
It has two base HP, and its six-pose death lasts 36 ticks.

**Mossback Mauler** lumbers slowly and resists knockback. Within 44 world units
it commits to a point 26 units ahead of its feet. A floor ring marks that fixed
point during its 39-tick wind-up. The impact window is ticks 39–44 of a 72-tick
attack, within 18 world units of the mark plus player radius. It cannot retarget
after committing. The final 27 ticks are recovery. It has eight base HP, drops
three Embers on death, and its eight-pose collapse lasts 53 ticks.

Normal contact outside those attack windows does not damage the player.
Both obey room collision. They replace existing melee wave slots, preserving
the wave population; there is at most one Mauler in each normal wave.
Death hides the shadow, cancels the floor marker, drops the reward once and
waits for the full animation before removing the enemy. The Mauler ring is a
code-native three-frame sprite using its existing palette, with no extra bank.

## Files

- `art/source/enemies/bramblebeak/v001/bramble.png`: original source.
- `art/source/enemies/mossback_mauler/v002/mauler.png`: corrected source with
  room for the raised club; v001 remains preserved.
- `bramble-prompt.txt`, `mauler-prompt.txt`, `mauler-margin-prompt.txt`: exact
  generation/edit prompts, also copied beside their source images.
- `bramble.json`, `mauler.json`: palette, clip order, ground anchors and events.
- `graphics/bramblebeak.*`, `mossback_mauler.*`, `mauler_mark.*`: public runtime
  assets. Public builds do not need the private source-art submodule.

`npm run art:enemies` rebuilds sheets, timing headers, previews and lineup.
`/enemies/bramble` and `/enemies/mauler` offer clip selection and scrubbing;
their GIF previews show all five clips. Source anchors are common per clip,
never individually recentered from changing silhouettes.

## Playtesting and checks

In an active non-boss room, hold **R and tap L** for a pair encounter. Add
**Up** to isolate the Mauler or **Down** to isolate Bramblebeak. **Left**
isolates the Hound, **Right** the Glob and **A** the Wisp for regression checks. This is a
playtest shortcut alongside the existing reward/room shortcuts. It replaces
the current enemies and finishes
the wave queue after the test encounter.

`npm run test:forest-enemies` uses those button controls and never edits game
RAM. It observes every movement/attack/death pose, both back-view action strips,
actual rush/slam damage timing, locked targets while the player moves, marker
cleanup, and once-per-enemy death bookkeeping. Art tests check palette-bank
reuse, distinct poses, flash silhouettes and event-to-pose timing. The exported
viewer test supports both six- and eight-pose clips.
