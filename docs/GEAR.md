# Death of Fire: Gear

Diablo-style equipment: items drop with random stats and rarities, and hunting
for the right roll is part of the fun. This is a plan; nothing here is built
yet. Numbers are placeholders.

## How gear fits with everything else

| System | What it changes | Where it comes from |
|---|---|---|
| **Upgrades** (Flames) | **what your moves do**: verbs and combinations | room doors |
| **Gear** | **numbers** (damage, speed, crits), plus Legendaries that bend a build | drops, chests, Merchants, the Warden |
| **Campsite** | permanent ranks and unlocks | Embers |

Gear is mostly numbers so that it doesn't step on the upgrades. Only
Legendaries change how you play.

## Slots

Four slots: few enough for a Game Boy screen, enough for real choices.

| Slot | Stats lean towards |
|---|---|
| **Weapon** | damage, attack speed, slash size, critical hits |
| **Armour** | health, defence, thorns |
| **Charm** | Flame bonuses (Burn, Charge, Ashen, Blind), knife |
| **Ring** | anything: speed, gold, Embers, dash, luck |

Gear doesn't change the hero's sprite, so there's no art per item. Each item
has a small icon: a sword, armour, a charm and a ring, tinted by rarity.

## Rarity

| Rarity | Colour | Random stats | Extra |
|---|---|---|---|
| Common | white | 1 | |
| Magic | blue | 2 | |
| Rare | gold | 3 | |
| **Legendary** | orange | 2 | a **unique effect** that changes how you play |
| **Flame-touched** | the Flame's colour | 2 | **+1 level to all upgrades of one Flame** |

Flame-touched gear is the bridge between gear and builds: finding a Cinder
ring makes you want to go Cinder.

## Random stats (affixes)

Each item rolls its stats from its slot's list. Values roll in a range, so two
Rare rings are never quite the same.

| Stat | Range | Slots |
|---|---|---|
| Damage | +5–15% | Weapon, Ring |
| Attack speed | +5–12% | Weapon, Ring |
| Slash size | +5–15% | Weapon |
| Critical chance | +3–8% | Weapon, Charm, Ring |
| Critical damage | +20–50% | Weapon |
| Max health | +1 | Armour |
| Defence | 4–8% chance to shrug off a hit | Armour |
| Thorns | enemies that hit you take 5–15 damage | Armour |
| Heal on kill | heal 1 every 25–15 kills | Armour, Ring |
| Move speed | +3–8% | Armour, Ring |
| Dash recharge | 5–15% faster | Ring |
| Knife damage | +10–30% | Charm |
| Knife range | +10–25% | Charm |
| Burn damage | +10–30% | Charm |
| Charge per hit | +1 every 4–2 hits | Charm |
| Ashen duration | +20–50% | Charm |
| Blind duration | +20–50% | Charm |
| Gold found | +10–30% | Ring |
| Embers found | +5–15% | Ring |
| Luck | better upgrade and item rarity | Ring |

## Legendaries

Each Legendary changes how a run plays. Unlocked into the drop pool at the
campsite.

| Legendary | Slot | Effect |
|---|---|---|
| **Stormbringer** | Weapon | Every 4th slash overloads everything it hits. |
| **Greatbrand** | Weapon | Slash is slower but twice as wide and deals +50% damage. |
| **Twin Fangs** | Weapon | Every slash is followed by a quick second cut. |
| **Cinderheart Mail** | Armour | When you are hit, enemies around you gain 3 Burn. |
| **Ashen Bulwark** | Armour | Every third hit you take is blocked, and the attacker turns Ashen. |
| **Wanderer's Cloak** | Armour | +1 dash charge, and dashes travel 20% further. |
| **Pyre Lantern** | Charm | Every enemy starts each wave with 2 Burn. |
| **Starfall Knife** | Charm | The returning knife splits into three. |
| **Veil Charm** | Charm | After 3 seconds without being hit you're unseen, and your next hit is critical. |
| **Hollow Ring** | Ring | +50% damage, but −1 max health. |
| **Miser's Ring** | Ring | Gold also heals: 1 health for every 40 gold picked up. |
| **Ring of Echoes** | Ring | Upgrades from your Strike slot also trigger on your knife. |

## Where gear comes from

| Source | What drops |
|---|---|
| Regular enemies | 2% chance: Common or Magic |
| **Elites** (one per room from room 3) | always 1 item: Magic or better |
| **Chests** (a new door reward, "Cache") | 2 items: one Rare or better |
| **Merchant** | 1 item for sale (~50–120 gold, by rarity) |
| **The Warden** | 1 Rare or better, with a good chance of a Legendary |

That's roughly **5 to 7 items a run**. The campsite's Fortune and the Luck
stat push rarity up.

## Picking up an item

Everything happens in one small popup, so you're never digging through a bag:

```
 Rare Ring: Ember Band
 +9% damage            (+4)
 +6% move speed        (new)
 Gold found +22%       (new)
 A: Equip    B: Salvage
```

- The numbers in brackets compare against what you're wearing: green for
  better, red for worse.
- **Equip** swaps the item in, and the old one is salvaged.
- **Salvage** turns the item into gold straight away (more for higher rarity).
- START shows the pause screen: your 4 items and your upgrades.

## Keeping gear between runs: one heirloom

At the end of a run, everything you wore is salvaged into Embers, **except
one piece you choose to keep as an heirloom**.

- **The campsite has a small stash** (6 heirlooms to start, more as an
  unlock).
- **Before each run, equip one heirloom.** You start with it; the other three
  slots start empty.
- **The Forge** at the campsite spends Embers to reroll one stat on an
  heirloom, or to raise its rarity once.

This gives the Diablo feeling of chasing a perfect item across runs, without
starting every run fully geared. Each run still starts mostly empty-handed,
which keeps it a roguelite.

## What it needs to build

- **Engine:**
  - Health and damage move to tenths, so percentages work (also needed for the
    campsite stats).
  - Critical hits and a stat block that combines gear, upgrades and the
    campsite.
- **New:**
  - item pickups;
  - the pickup popup;
  - a pause screen;
  - elites (a tinted, tougher enemy);
  - the Cache and Merchant doors;
  - the campsite stash and Forge.
- **Save data:** an item is about 8 bytes (type, rarity, 3 stats and values),
  so 6 heirlooms fit easily in the save.
- **Art:**
  - 4 item icons tinted by rarity;
  - a chest;
  - an elite tint;
  - a Merchant (the campsite art pipeline can supply this).
