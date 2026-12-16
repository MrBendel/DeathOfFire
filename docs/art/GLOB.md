# Ember Glob

Original amber jelly enemy with embedded eyes and a charcoal core. Built with
the built-in image generator; the exact source prompt is in `glob-prompt.txt`.
The extracted Eye Goo was studied for squash/stretch, without copying its pixels
or eyestalk design. Source versions and provenance live under
`art/source/enemies/ember_glob/`.

The 32×32, 4bpp sheet contains six bounce poses, six leap-slam poses, six death
poses and a derived hit flash. It shares the Censer Wisp's exact 15 opaque
colors. A fixed pivot preserves the airborne rise when reducing the source;
the game draws a separate ground shadow.

Movement takes 32 ticks. The glob steers while grounded and travels during
the airborne poses. Within 30 world units it compresses, leaps along a locked
direction and lands. The attack takes 40 ticks; only ticks 22–25 damage the
player, within a 12-unit splash radius plus the player's radius. The 32-tick
death cracks the core, bursts the jelly and settles into a puddle; reward is
dropped once and removal waits for the animation to finish.

Every third melee spawn is a glob, including the first enemy of the first wave.
`npm run art:enemies` rebuilds the assets and `/enemies/glob` review.
`npm run test:enemies` observes the real ROM's poses, landing damage and death
bookkeeping without changing game RAM.
