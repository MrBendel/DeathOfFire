#!/usr/bin/env python3
"""Export the new enemies and build a small review page with animated clips."""
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT
from install_enemy_art import main as install


def main():
    install()
    out=ROOT/'build/enemy-art'
    lineup=Image.new('RGB',(704,176),(35,34,46));draw=ImageDraw.Draw(lineup)
    sources=[('Cyan heroine',ROOT/'build/hero-art-cyan/hero_ash_se_cyan_candidate.png'),
             ('Kiln Hound',out/'hound/kiln_hound_candidate.png'),
             ('Censer Wisp',out/'wisp/censer_wisp_candidate.png'),
             ('Ember Glob',out/'glob/ember_glob_candidate.png')]
    for index,(label,path) in enumerate(sources):
        with Image.open(path) as strip:frame=strip.convert('RGBA').crop((0,0,32,32))
        frame=frame.resize((128,128),Image.Resampling.NEAREST)
        draw.text((index*176+18,10),label,fill='white')
        lineup.paste(frame,(index*176+24,35),frame)
    lineup.save(out/'lineup.png')
    (out/'index.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Death of Fire — original enemies</title>
<style>body{margin:28px;background:#191923;color:#eee;font:16px system-ui;max-width:1100px}a{color:#8de2e4}header img{width:528px;max-width:100%;image-rendering:pixelated}.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:24px}article{background:#23222e;padding:20px;border-radius:12px}article img{width:352px;max-width:100%;image-rendering:pixelated}p{color:#c5bfce;line-height:1.5}</style>
<h1>Original enemies</h1><header><img src="/enemies/lineup.png" alt="Hero and enemies at the same pixel scale"></header>
<p>Movement, attack, and death. A low armored hound, floating smoke caster, and bouncing amber jelly each have a distinct silhouette.</p>
<div class="cards"><article><h2>Kiln Hound</h2><p>Close-range charger. Coils before lunging and slamming a heavy paw. Its cracked kiln shell collapses into shards.</p><img src="/enemies/hound.gif" alt="Kiln Hound movement, attack and death"><p><a href="/enemies/hound">Inspect animations</a></p></article>
<article><h2>Censer Wisp</h2><p>Ranged caster. Draws smoke inward and lifts its lid before releasing a fireball. Death shatters the bell and extinguishes its core.</p><img src="/enemies/wisp.gif" alt="Censer Wisp movement, cast and death"><p><a href="/enemies/wisp">Inspect animations</a></p></article>
<article><h2>Ember Glob</h2><p>Bouncing amber jelly. Compresses before a forward leap and a wide landing splat. Only the landing hurts. Its charcoal core fractures as the jelly collapses into a cooling puddle.</p><img src="/enemies/glob.gif" alt="Ember Glob bounce, slam and death"><p><a href="/enemies/glob">Inspect animations</a></p></article></div>
<p><a href="http://127.0.0.1:8080/">Play the updated game</a></p>''',encoding='utf-8')
    print(f'Enemy review: {out / "index.html"}')


if __name__=='__main__':main()
