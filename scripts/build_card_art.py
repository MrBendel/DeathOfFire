#!/usr/bin/env python3
"""Rebuild the painted card assets and their native previews.

Source images live under art/source/cards; docs/art/cards.json defines
registration, palettes, rarity order and card-kind order. Procedural stand-in
drawing has been retired so this command preserves the painted designs.
"""
from build_card_pipeline import build,ROOT


def main():
    build(ROOT/'docs/art/cards.json',install=True)


if __name__=='__main__':main()
