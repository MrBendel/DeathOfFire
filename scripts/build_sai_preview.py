"""Build the human paired-sai candidate using the approved hop-spin preview rig."""
from hero_art_pipeline import ROOT
from build_tiger_spin_preview import main as build_pair_preview


if __name__ == '__main__':
    build_pair_preview(
        spin_manifest=ROOT / 'docs/art/hero-sai-spin.json',
        normal_manifest=ROOT / 'docs/art/hero-sai-combo.json',
        output=ROOT / 'build/hero-sai-red',
        label_prefix='SAI DUELIST',
        combo_label='SAI > SAI > HOP SPIN',
        effect_label='SAI SWEEP',
    )
