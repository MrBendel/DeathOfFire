#!/usr/bin/env python3
"""Export the new enemies and build a small review page with animated clips."""
from PIL import Image,ImageDraw
from hero_art_pipeline import ROOT
from install_enemy_art import main as install


def main():
    install()
    out=ROOT/'build/enemy-art'
    lineup=Image.new('RGB',(1456,256),(35,34,46));draw=ImageDraw.Draw(lineup)
    sources=[('Cyan heroine',ROOT/'build/hero-art-cyan/hero_ash_se_cyan_candidate.png'),
             ('Kiln Hound',out/'hound/kiln_hound_candidate.png'),
             ('Censer Wisp',out/'wisp/censer_wisp_candidate.png'),
             ('Ember Glob',out/'glob/ember_glob_candidate.png'),
             ('Bramblebeak',out/'bramble/bramblebeak_candidate.png'),
             ('Mossback Mauler',out/'mauler/mossback_mauler_candidate.png'),
             ('Cairn Hurler',out/'hurler/cairn_hurler_candidate.png')]
    for index,(label,path) in enumerate(sources):
        with Image.open(path) as strip:
            size=strip.width
            frame=strip.convert('RGBA').crop((0,0,size,size))
        frame=frame.resize((size*3,size*3),Image.Resampling.NEAREST)
        draw.text((index*208+12,12),label,fill='white')
        lineup.paste(frame,(index*208+104-size*3//2,230-(size-3)*3),frame)
    lineup.save(out/'lineup.png')
    (out/'index.html').write_text('''<!doctype html><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Death of Fire — original enemies</title>
<style>body{margin:28px;background:#191923;color:#eee;font:16px system-ui;max-width:1100px}a{color:#8de2e4}header img{width:100%;max-width:100%;image-rendering:pixelated}.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:24px}article{background:#23222e;padding:20px;border-radius:12px}article img{width:352px;max-width:100%;image-rendering:pixelated}p{color:#c5bfce;line-height:1.5}</style>
<h1>Original enemies</h1><header><img src="/enemies/lineup.png" alt="Hero and enemies at the same pixel scale"></header>
<p>Six distinct enemies at the same pixel scale. Bramblebeak rushes along a committed line; Mossback Mauler marks the floor before its club slam; Cairn Hurler lobs boulders at fixed landing spots. All three have separate front/back movement and attack views.</p>
<div class="cards"><article><h2>Kiln Hound</h2><p>Close-range charger. Coils before lunging and slamming a heavy paw. Its cracked kiln shell collapses into shards.</p><img src="/enemies/hound.gif" alt="Kiln Hound movement, attack and death"><p><a href="/enemies/hound">Inspect animations</a></p></article>
<article><h2>Censer Wisp</h2><p>Ranged caster. Draws smoke inward and lifts its lid before releasing a fireball. Death shatters the bell and extinguishes its core.</p><img src="/enemies/wisp.gif" alt="Censer Wisp movement, cast and death"><p><a href="/enemies/wisp">Inspect animations</a></p></article>
<article><h2>Ember Glob</h2><p>Bouncing amber jelly. Compresses before a forward leap and a wide landing splat. Only the landing hurts. Its charcoal core fractures as the jelly collapses into a cooling puddle.</p><img src="/enemies/glob.gif" alt="Ember Glob bounce, slam and death"><p><a href="/enemies/glob">Inspect animations</a></p></article>
<article><h2>Bramblebeak</h2><p>A small forest scavenger. Crouches, commits to a straight beak-first rush, then skids. Introduced in the first room's second wave.</p><img src="/enemies/bramble.gif" alt="Bramblebeak front and back scuttle, rush and death"><p><a href="/enemies/bramble">Inspect animations</a></p></article>
<article><h2>Mossback Mauler</h2><p>A heavy bark-and-stone guardian. A marked patch of floor warns of its overhead club slam. Long recovery leaves it vulnerable. Introduced in room two.</p><img src="/enemies/mauler.gif" alt="Mossback Mauler lumber, club slam and collapse"><p><a href="/enemies/mauler">Inspect animations</a></p></article>
<article><h2>Cairn Hurler</h2><p>A bare-stone relative. Scoops and throws a boulder toward a marked landing spot. The target stays fixed while the rock arcs overhead; only the landing hurts. Introduced in room three.</p><img src="/enemies/hurler.gif" alt="Cairn Hurler front and back movement, rock throw and death"><p><a href="/enemies/hurler">Inspect animations</a></p></article></div>
<p><a href="http://127.0.0.1:8080/">Play the updated game</a></p>''',encoding='utf-8')
    print(f'Enemy review: {out / "index.html"}')


if __name__=='__main__':main()
