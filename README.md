# Death of Fire

A Hades / Diablo-style **isometric** action roguelite for the **Game Boy Advance**,
built with [Butano](https://github.com/GValiente/butano).

Descend through burning rooms, pick a boon after each one, and face the Cinder
Warden. Die and you keep your embers to spend at the Hearth. Win and the
**Heat** rises: New Game Plus, with tougher, faster, more numerous enemies.

## Controls

| Button | Action |
|---|---|
| D-pad | Move (8 directions) |
| A | Slash |
| B | Dash (invulnerable while dashing). Press again mid-dash to chain a second one |
| Start / A | Choose on the title menu: Descend, Movement Lab, The Hearth |
| Select in camp | Open the camp menu (cards, Hearth, Bestiary, training) |

## Playable warriors and the campfire

Sir Scrape, the battered greatsword knight, is available during a run through
**Start → Debug → Fight Sir Scrape**. Armored hits only shove him; dodge the
locked reticle, punish his heavy slam, and watch his helmeted head pop off on
defeat. This is an optional test encounter. [Knight art and combat details](docs/art/SIR_SCRAPE.md).

Successful hits now add a weapon-specific contact flash: dagger nick for Sky,
crossed steel for Sai, and a broken crescent for Rose. Cairn Hurlers shed stone
chips and break into larger chunks on defeat. The shared optional effect pool
is bounded for GBA sprite memory. See [the impact art pipeline](docs/art/IMPACT_SYSTEM.md).

Sky (cyan-haired dagger rogue), Sai (red-haired paired-sai fighter), and Rose
(pink-haired swordswoman) are playable. Walk up to an inactive warrior around
the campfire and press **A**: they stand up under your control, and your previous
warrior returns to their own place. The choice is saved between runs. Sky warms
her hands, Sai whittles a stick, and Rose reads a book while resting. Their combat
weapons are put away in these idle animations. Rescued Kael retains his own seat.

Sai chains two strikes into a third-press low hop-spin. Rose chains forehand,
return cut and heavy cleave into a fourth-press grounded sword spin. **B** cancels
into a dash; **R** launches a returning sai or a chained knife, respectively.
The Movement Lab also uses your selected warrior. Runtime artwork is committed
under `graphics/`; regenerating it uses the private original sources:
`npm run art:sai:install`, `npm run art:rose:install`, `npm run art:camp-heroes`.

ROM checks: `npm run test:camp-heroes`, `npm run test:sai`, `npm run test:rose`.

## Bestiary

Choose **Bestiary** in the camp menu (SELECT) to browse all eight current enemies. Left/right changes
the enemy, **A** cycles its animation, up/down turns the preview, and **B** returns
to camp. Entries show base HP and short combat tips. Thornhide includes separate
charge, sweep, stagger and death previews. Back views appear where the art exists;
the Warden currently has move and attack previews. The guide is available from the
start and does not change save data. `npm run test:bestiary` checks the live ROM.

## Movement Lab

An empty room for tuning how the hero moves, before anything else is built
on top. It uses the same movement code as the game, so whatever you set
there also applies to the next descent.

| Button | In the lab |
|---|---|
| D-pad / B | Run / dash (double dash: press B again mid-dash) |
| Select | Tuning panel: up/down picks a value, left/right changes it, A resets it; `*` marks changed values |
| L | Slow motion (one game step every 4 frames) |
| R | Back to the centre |
| Start | Back to the title |

Values live in RAM only. When something feels right, note the numbers and
they become the new defaults in `include/dof_motor.h`.

## Building (Windows)

1. Install [MSYS2](https://www.msys2.org/) and devkitPro's `gba-dev` packages
   ([guide](https://devkitpro.org/wiki/devkitPro_pacman)), plus `make` and Python 3 with Pillow.
2. Clone with submodules:
   ```
   git clone --recursive https://github.com/MrBendel/DeathOfFire.git
   ```
   (The `art` submodule is private; without access the build uses the stand-ins.)
3. From an MSYS2 shell with `DEVKITPRO=/opt/devkitpro` and `DEVKITARM=/opt/devkitpro/devkitARM`:
   ```
   make -j8
   ```
4. Run `DeathOfFire.gba` in [mGBA](https://mgba.io/).

## Art

- The playable hero uses the original cyan-haired `hero_ash` sheet and the
  `slash_grand` effect in `graphics/`, starting Small and growing to Medium and
  Large through two Wide Arc rewards. They are included in public
  builds. A attacks; B cancels a swing into a dash. R throws a returning knife
  (keyboard E or O in the web player). Attacks and ready poses
  use five drawn facings with west mirroring; run/dash/death directional art
  is still pending. See [`docs/art/DIRECTIONS.md`](docs/art/DIRECTIONS.md).
- `npm run art:install` regenerates those runtime assets and clip data from
  the private original sources. `npm run test:combat` checks the built ROM.
- Pit falls use [dedicated thief poses](docs/art/HERO_FALL.md), with a native-size
  drop below the pit rim. `npm run art:fall` rebuilds the sprites and preview;
  `npm run test:fall` checks four real pit falls and stable recovery.
- Kiln Hound, Censer Wisp, Ember Glob, Bramblebeak, Mossback Mauler, and Cairn Hurler have movement, attack, and death
  animations. `npm run art:enemies` regenerates their assets and previews;
  `npm run test:enemies` checks their live animation and attack events.
  See [`docs/art/ENEMIES.md`](docs/art/ENEMIES.md).
  The [forest pair](docs/art/FOREST_ENEMIES.md) has front/back views and rush/slam
  behaviors. `npm run test:forest-enemies` checks their real ROM animations.
  The [Cairn Hurler](docs/art/CAIRN_HURLER.md) adds a stone-throwing variant;
  `npm run test:hurler` checks its arcing, marked landing attack.
- `graphics/`, `audio/`: original procedural **stand-ins**, regenerated by
  `python scripts/make_standins.py`.
- `art/`: private submodule for hand-drawn art. Any file there replaces the
  stand-in with the same name (`scripts/merge_art.py` runs on every build).
- `rooms/<room>.collision.png`: painted collision mask for each room (floor,
  pit, wall, low solid), traced into collision data on every build by
  [`scripts/room_masks.py`](scripts/room_masks.py), which also has the
  painting rules. In a run, **B+Select** shows the collision edges (cyan
  wall, orange ledge); `npm run test:room-masks` walks and dashes every room
  and checks that spawns, chests, doors and props sit on floor.
- [`docs/LEVELS.md`](docs/LEVELS.md): every room, bosses' included, is laid out by
  the game from templates (L, serifed I, courtyard, islands and more) and a kit
  of diamond tiles. `npm run view:levels` draws samples, `npm run test:levels`
  plays them.
- `scripts/convert_sheet.py`: turn a hand-drawn PNG sheet into a GBA sprite.
- [`docs/ART_SPEC.md`](docs/ART_SPEC.md): every sprite's size, frame order and colour budget.
- [`docs/art/PIPELINE.md`](docs/art/PIPELINE.md): animation timing notes,
  original hero pose plan, and high-resolution-to-GBA candidate workflow.

## Layout

```
src/, include/     game code (title + Hearth, the descent, save data)
graphics/, audio/  stand-in assets (committed)
art/               private art overrides (submodule)
gen/               merged assets Butano imports (generated)
scripts/           asset tools
butano/            Butano engine (submodule, pinned)
```

## Test harness (phone playtests, headless runs)

**Play it on a phone:** https://mrbendel.github.io/DeathOfFire/ — rebuilt and
deployed by GitHub Actions on every push to `main` (`.github/workflows/pages.yml`).
That build uses the committed original hero/swipe and stand-in assets; the
private `art/` repo isn't checked out in CI.

`harness/` is a GBA emulator built for testing this game: the MIT-licensed
[RustBoyAdvance-NG](https://github.com/michelhe/rustboyadvance-ng) core
(vendored in `harness/core/rba`, local fixes marked `DOF:`), compiled from Rust
to wasm, with the open-source [Cult-of-GBA BIOS](https://github.com/Cult-of-GBA/BIOS)
(MIT). No Nintendo BIOS is needed or used. The same wasm runs in the browser
and in Node, so a recording made on a phone replays frame-for-frame on the
desktop.

| Command | What it does |
| --- | --- |
| `npm run build` | build the ROM (devkitARM via MSYS2) and `build/DeathOfFire.sym` |
| `npm run play` | local playtest page with live rebuild + reload (`http://127.0.0.1:8080/`) |
| `npm run play:lan` | same, reachable from a phone on the same Wi-Fi |
| `npm run bundle` | `build/playtest.html`: page + core + BIOS + ROM in one file, for the hosted playtest |
| `npm run run -- --input "200:A 201:- 290-400:RIGHT 330:RIGHT+B" --shots-every 6` | headless run with scripted input and screenshots |
| `npm run run -- --replay replays/bugs/<report>.json` | replay a bug report, check it reproduces |
| `npm run vars` | RAM variables you can watch (`--watch name:type`) |
| `node scripts/playbot.mjs --seeds 8 [--chaos]` | play bots: whole runs headless, stop on a crash or a frozen screen, report peak sprite palettes; saves the screen and the inputs to `build/playbot/` |
| `node scripts/playbot.mjs --replay build/playbot/<seed>.input.json` | replay a bot crash exactly |
| `npm run core` | rebuild the wasm core (Rust `stable-x86_64-pc-windows-gnu` + `wasm32-unknown-unknown`, wasm-bindgen 0.2.130) |

The playtest page has touch controls (d-pad, A/B, L/R, Start/Select, portrait
and landscape), keyboard and gamepad input, pause/step/speed, save states,
rewind, recording, and bug reports (the last ~20 s of input, a save state and
a screenshot), which land in `replays/` locally or in the hosted page's
database.
