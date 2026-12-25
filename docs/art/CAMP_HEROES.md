# Campfire warriors

Inactive playable warriors occupy fixed spots around the fire. Walk near one
and press A to transfer control; your previous warrior returns to their spot.
The controlled warrior has no seated duplicate. SRAM `active_hero` retains the
choice across boots, with no save-layout change. Switching is diegetic, with
no L/R roster cycling in menus. Kael retains his progression gate and uses the
Sky silhouette/palette variant; Sky, Sai and Rose are the three distinct designs.

Original activity master and exact prompt/provenance are under
`art/source/camp_heroes/v002-activities/`. Sky warms/rubs her empty hands, Sai
whittles a stick with a small crafting tool, and Rose reclines with a book and
turns a page. Combat weapons are absent. Four frames per activity have different
cadences and phase offsets. Each32px actor streams one16-tile frame and shares
the corresponding standing character palette. Kael reuses Sky's resting art.
The earlier armed seated concept is archived in `v001/` and is not used.

Seat screen positions before camera transform are Sky(-30,26), Kael(-26,-4),
Sai(30,26), Rose(26,-4). They sit outside the fire collider. Character proximity
takes priority over the stoke-fire prompt. A swap resets the movement root at
the chosen place, equips the controlled character, rebuilds the inactive actors,
and lets the camera follow smoothly. Camp upgrades/layout and existing service
residents continue to use their original systems.

Build: `npm run art:camp-heroes`. Test: `npm run test:camp-heroes`.
The ROM check walks to each actor through normal controls, exercises all three
activities, checks saved selection and the old hero's return, and verifies Kael's
unlock. `scripts/capture_playable_heroes.mjs` captures real gameplay frames;
the current camp GIF is `build/playable-heroes/camp.gif`.
