#!/usr/bin/env python3
"""Card economy simulator (docs/CARDS.md).

Plays out many players' careers, run after run, to check that the card
numbers pace well before any of it is built in the game: when the first Rare,
Epic and Ultra-rare arrive, how fast the hand gets stronger, how deep runs go.

    python scripts/card_sim.py                 # 400 players x 120 runs
    python scripts/card_sim.py --players 1000 --runs 200 --json out.json

Every number here is a placeholder to tune, kept in one place (TUNING).
The player model is simple on purpose: depth reached grows with hand power,
the hand is the strongest cards owned, and copies are combined as soon as
the Embers allow.
"""
import argparse
import json
import random
import statistics

TIERS = ["Common", "Uncommon", "Rare", "Epic", "Ultra"]
C, U, R, E, X = range(5)

TUNING = {
    # Chance of each tier by depth band (Teamfight Tactics style shop odds).
    # Band = (room - 1) // 4, capped at the last row.
    "odds": [
        [80, 18, 2, 0, 0],       # rooms 1-4
        [70, 24, 5, 1, 0],       # rooms 5-8
        [62, 28, 8, 1.8, 0.2],   # rooms 9-12
        [56, 30, 11, 2.7, 0.3],  # rooms 13-16
        [50, 32, 13, 4.5, 0.5],  # rooms 17+
    ],
    # Slay the Spire style luck protection on Rare and above: a bonus (in
    # percentage points) that grows each time a drop comes up Common or
    # Uncommon and resets when a Rare or better lands.
    "pity_start": -3.0,
    "pity_step": 1.0,
    "pity_cap": 25.0,
    # Drops are weighted toward kinds in your hand and away from kinds you
    # can't improve (Hearthstone-style duplicate protection).
    "hand_weight": 2.5,
    "maxed_weight": 0.15,
    # Combining: N of a tier -> 1 of the next, plus Embers. The copies needed
    # climb each tier (Clash Royale style): C->U, U->R, R->E.
    "combine_copies": [3, 4, 5],
    "combine_embers": [15, 60, 200],     # C->U, U->R, R->E
    "fuse_embers": 500,                  # two different Epics -> Ultra
    # Where cards come from, per room.
    "enemies_per_room": 22,
    "enemy_card_chance": 0.008,
    "elite_from_room": 2,                # one elite a room from here
    "elite_card_chance": 0.2,
    "cache_every": 5,                    # a Cache door every N rooms: 1 card
    "boss_every": 8,                     # boss rooms: 2 cards, at least Rare
    "embers_per_room": 14,
    # Hand power by tier (also used to model how deep a run gets).
    "power": [1, 2, 4, 8, 14],
    # Run depth: rooms = base + power * per_power, with spread.
    "depth_base": 5.0,
    "depth_per_power": 0.15,
    "depth_spread": 2.5,
    # Slots: start with 3, buy more at these Ember totals spent on slots.
    "start_slots": 3,
    "slot_costs": [120, 300, 600],
    # The pool grows: start with these kinds, rescues add more.
    "start_kinds": 10,
    "unlock_every_runs": 6,             # a rescue/achievement adds kinds
    "unlock_count": 2,
}

# First-draft kinds: (name, lowest tier, highest tier). Basic cards first.
KINDS = [
    ("Swift Feet", C, E), ("Quick Dash", C, E), ("Long Dash", C, E),
    ("Quick Breath", C, E), ("Sharp Edge", C, E), ("Keen Eye", C, E),
    ("Thick Hide", C, E), ("Iron Skin", C, E), ("Sure Throw", C, E),
    ("Ember Sense", C, E),
    ("Cinder Seed", R, E), ("Spark Seed", R, E), ("Ember Wake", R, E),
    ("Phantom Knives", R, E), ("Ricochet", R, E), ("Kindling Heart", R, E),
    ("Lucky Door", R, E), ("Flare", R, X), ("Phoenix", X, X),
    ("Firestorm Seed", X, X),
]


class Player:
    def __init__(self, rng, t):
        self.rng, self.t = rng, t
        self.owned = {}                  # (kind, tier) -> count
        self.fused = 0                   # Ultra-rares made by fusing Epics
        self.embers = 0
        self.slots = t["start_slots"]
        self.slot_buys = 0
        self.unlocked = t["start_kinds"]
        self.pity = t["pity_start"]
        self.hand = []
        self.firsts = {}

    def pool(self):
        return KINDS[: self.unlocked]

    def best_tier(self, k):
        tiers = [tier for (kk, tier), n in self.owned.items() if kk == k and n > 0]
        return max(tiers) if tiers else -1

    def choose_hand(self):
        best = []
        for k, (name, lo, hi) in enumerate(KINDS):
            b = self.best_tier(k)
            if b >= 0:
                best.append((self.t["power"][b], k, b))
        best.sort(reverse=True)
        fused_slots = min(self.fused, self.slots)
        cards = best[: self.slots - fused_slots]
        self.hand = [k for _, k, _ in cards]
        return sum(p for p, _, _ in cards) + fused_slots * self.t["power"][X]

    def roll_tier(self, room, boss):
        t = self.t
        odds = list(t["odds"][min((room - 1) // 4, len(t["odds"]) - 1)])
        bonus = max(self.pity, -sum(odds[R:]) + 0.1)
        # Spread the luck bonus over Rare+ in proportion, taken from C/U.
        hi = sum(odds[R:]) or 1
        for i in range(R, 5):
            odds[i] += bonus * odds[i] / hi
        lo = odds[C] + odds[U]
        for i in (C, U):
            odds[i] -= bonus * odds[i] / lo
        if boss:
            odds[C] = odds[U] = 0
        r = self.rng.random() * sum(odds)
        for tier, w in enumerate(odds):
            r -= w
            if r <= 0:
                break
        if tier >= R:
            self.pity = t["pity_start"]
        else:
            self.pity = min(self.pity + t["pity_step"], t["pity_cap"])
        return tier

    def drop(self, room, run, boss=False):
        t = self.t
        tier = self.roll_tier(room, boss)
        kinds = [(k, lo, hi) for k, (_, lo, hi) in enumerate(self.pool()) if lo <= tier <= hi]
        if not kinds:
            # Nothing in the pool at that tier yet: the best tier that exists.
            tier = max(lo for _, lo, _ in self.pool() if lo <= tier) if any(
                lo <= tier for _, lo, _ in self.pool()) else C
            kinds = [(k, lo, hi) for k, (_, lo, hi) in enumerate(self.pool()) if lo <= tier <= hi]
        weights = []
        for k, lo, hi in kinds:
            w = t["hand_weight"] if k in self.hand else 1.0
            if self.best_tier(k) >= hi:
                w *= t["maxed_weight"]
            weights.append(w)
        k = self.rng.choices([k for k, _, _ in kinds], weights)[0]
        self.owned[(k, tier)] = self.owned.get((k, tier), 0) + 1
        self.firsts.setdefault(tier, run)

    def combine(self, run):
        t = self.t
        changed = True
        while changed:
            changed = False
            for (k, tier), n in sorted(self.owned.items(), key=lambda x: x[0][1]):
                hi = KINDS[k][2]
                if tier < E and tier < hi and n >= t["combine_copies"][tier] and self.embers >= t["combine_embers"][tier]:
                    self.owned[(k, tier)] -= t["combine_copies"][tier]
                    self.owned[(k, tier + 1)] = self.owned.get((k, tier + 1), 0) + 1
                    self.embers -= t["combine_embers"][tier]
                    self.firsts.setdefault(tier + 1, run)
                    changed = True
                    break
        # Fuse two different Epic kinds into an Ultra-rare when both are
        # spare copies beyond what the hand uses, or slots are full.
        epics = [k for (k, tier), n in self.owned.items() if tier == E and n > 0]
        while len(epics) >= 2 and self.embers >= t["fuse_embers"]:
            a, b = epics[0], epics[1]
            self.owned[(a, E)] -= 1
            self.owned[(b, E)] -= 1
            self.fused += 1
            self.embers -= t["fuse_embers"]
            self.firsts.setdefault(X, run)
            epics = [k for (k, tier), n in self.owned.items() if tier == E and n > 0]

    def buy_slots(self):
        t = self.t
        while self.slot_buys < len(t["slot_costs"]) and self.embers >= t["slot_costs"][self.slot_buys]:
            self.embers -= t["slot_costs"][self.slot_buys]
            self.slot_buys += 1
            self.slots += 1

    def run(self, run):
        t = self.t
        if run > 1 and (run - 1) % t["unlock_every_runs"] == 0:
            self.unlocked = min(len(KINDS), self.unlocked + t["unlock_count"])
        power = self.choose_hand()
        depth = max(1, round(self.rng.gauss(t["depth_base"] + power * t["depth_per_power"], t["depth_spread"])))
        cards = 0
        for room in range(1, depth + 1):
            for _ in range(t["enemies_per_room"]):
                if self.rng.random() < t["enemy_card_chance"]:
                    self.drop(room, run); cards += 1
            if room >= t["elite_from_room"] and self.rng.random() < t["elite_card_chance"]:
                self.drop(room, run); cards += 1
            if room % t["cache_every"] == 0:
                self.drop(room, run); cards += 1
            if room % t["boss_every"] == 0:
                self.drop(room, run, boss=True); self.drop(room, run); cards += 2
            self.embers += t["embers_per_room"]
        self.buy_slots()
        self.combine(run)
        return power, depth, cards


def simulate(players, runs, seed, t):
    out = {"power": [[] for _ in range(runs)], "depth": [[] for _ in range(runs)],
           "cards": [[] for _ in range(runs)], "firsts": {tier: [] for tier in range(5)},
           "slots": [], "maxed": []}
    for p in range(players):
        pl = Player(random.Random(seed * 100003 + p), t)
        for r in range(1, runs + 1):
            power, depth, cards = pl.run(r)
            out["power"][r - 1].append(power)
            out["depth"][r - 1].append(depth)
            out["cards"][r - 1].append(cards)
        for tier in range(5):
            out["firsts"][tier].append(pl.firsts.get(tier, runs + 1))
        out["slots"].append(pl.slots)
        out["maxed"].append(sum(1 for k, (_, lo, hi) in enumerate(KINDS) if pl.best_tier(k) >= hi))
    return out


def pct(xs, q):
    xs = sorted(xs)
    return xs[min(len(xs) - 1, int(q * len(xs)))]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--players", type=int, default=400)
    ap.add_argument("--runs", type=int, default=120)
    ap.add_argument("--seed", type=int, default=1)
    ap.add_argument("--json", help="write the summary here")
    a = ap.parse_args()
    out = simulate(a.players, a.runs, a.seed, TUNING)

    print(f"{a.players} players x {a.runs} runs\n")
    print("First card of each tier (run number; >%d = never):" % a.runs)
    print(f"  {'tier':<10}{'10%':>6}{'median':>8}{'90%':>6}")
    firsts = {}
    for tier in range(5):
        xs = out["firsts"][tier]
        firsts[TIERS[tier]] = [pct(xs, .1), pct(xs, .5), pct(xs, .9)]
        print(f"  {TIERS[tier]:<10}{pct(xs, .1):>6}{pct(xs, .5):>8}{pct(xs, .9):>6}")
    print("\nBy run (median): hand power / rooms reached / cards found")
    curve = {}
    for r in (1, 5, 10, 20, 40, 60, 80, 100, 120, 160, 200):
        if r <= a.runs:
            m = [statistics.median(out[k][r - 1]) for k in ("power", "depth", "cards")]
            curve[r] = m
            print(f"  run {r:>3}: power {m[0]:>5.0f}   rooms {m[1]:>4.0f}   cards {m[2]:>4.0f}")
    print(f"\nAfter {a.runs} runs: slots median {statistics.median(out['slots'])}, "
          f"kinds maxed median {statistics.median(out['maxed'])} of {len(KINDS)}")
    if a.json:
        with open(a.json, "w") as f:
            json.dump({"firsts": firsts, "curve": curve, "tuning": TUNING}, f, indent=1)


if __name__ == "__main__":
    main()
