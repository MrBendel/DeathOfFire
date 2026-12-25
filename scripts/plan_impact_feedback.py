"""Validate/dry-run the impact design. Does not render art or modify the ROM."""
import argparse
import itertools
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT/'docs/art/impact-system.json'


def validate(spec):
    ids = [v['id'] for v in spec['warriors'].values()]
    assert len(ids) == len(set(ids)), 'Duplicate warrior ID'
    for name, weapon in spec['weapons'].items():
        assert weapon['contact'] in spec['assets'], name
        assert set(weapon['motions']) == set(spec['beats']), name
    for name, hero in spec['warriors'].items():
        assert hero['weapon'] in spec['weapons'], name
    for group in ['materials', 'statuses']:
        for definition in spec[group].values():
            for field in (['contact', 'death'] if group == 'materials' else ['asset']):
                assert definition[field] is None or definition[field] in spec['assets']
    for name, asset in spec['assets'].items():
        assert asset['size'] in [16, 32], name
        assert len(asset['ticks']) == asset['frames'] == 6, name
        assert all(t > 0 for t in asset['ticks']), name
        assert sum(asset['ticks']) <= 16, name
    code = (ROOT/'src/dof_run.cpp').read_text()
    enum = re.search(r'enum class enemy_kind\s*\{([^}]+)\}', code).group(1)
    kinds = set(re.findall(r'\b[a-z_]+\b', enum))
    assert set(spec['enemy_materials']) == kinds, 'Every live enemy kind needs a material mapping'
    assert all(m in spec['materials'] for m in spec['enemy_materials'].values())
    assert all(a in spec['assets'] for a in spec['first_art_kit'])
    guard = (ROOT/'include/dof_sprite_guard.h').read_text()
    assert int(re.search(r'decor_reserve_tiles\s*=\s*(\d+)',guard).group(1)) == spec['budgets']['gameplay_reserve_tiles']
    assert int(re.search(r'decor_reserve_palettes\s*=\s*(\d+)',guard).group(1)) == spec['budgets']['gameplay_reserve_palette_banks']


def requests_for(spec, event):
    material = spec['materials'][event['material']]
    if event.get('type', 'hit') == 'death':
        return [('material_death', material['death'])]
    if event.get('outcome', 'damage') != 'damage' or event.get('channel', 'direct') != 'direct':
        return []
    hero = spec['warriors'][event['hero']]
    weapon = spec['weapons'][hero['weapon']]
    requests = [('weapon_contact', weapon['contact'])]
    # Death art belongs to the canonical death event, including DoT kills.
    if not event.get('killed') and material['contact']:
        requests.append(('material_contact', material['contact']))
    accent = spec['statuses'][event.get('status', 'none')]['asset']
    if accent:
        requests.append(('status_accent', accent))
    return requests


def plan_batch(spec, events, slots=None, tiles=None):
    budget = spec['budgets']
    slots = min(budget['active_contact_sprites'], max(0, slots if slots is not None else budget['active_contact_sprites']))
    tiles = min(budget['resident_contact_tiles'], max(0, tiles if tiles is not None else budget['resident_contact_tiles']))
    unique = []
    seen = set()
    duplicates = 0
    for event in events:
        kind = event.get('type', 'hit')
        if kind == 'hit' and (event.get('outcome', 'damage') != 'damage' or event.get('channel', 'direct') != 'direct'):
            continue
        victim = (event['target'], event.get('generation', 0))
        source = event.get('source', 'projectile' if event.get('beat') == 'ranged' else 'melee')
        key = ('death', victim) if kind == 'death' else (
            source, event.get('attacker', event['hero']), event['attack'], victim, event.get('subhit', 0))
        if key in seen:
            duplicates += 1
            continue
        seen.add(key)
        unique.append(event)
    def rank(e):
        return (e.get('boss', False), e.get('type') == 'death' or e.get('killed', False),
                e.get('critical', False), e.get('beat') in ['spin', 'heavy'], e.get('focused', False))
    # Stable ordering: equal-ranked events keep their original sequence.
    ordered = sorted(enumerate(unique), key=lambda pair: rank(pair[1]), reverse=True)
    ordered = ordered[:budget['queued_events']]
    admitted, dropped = [], []
    wanted = []
    for original_index, event in ordered:
        for layer, asset in requests_for(spec, event):
            wanted.append((spec['admission_order'].index(layer), original_index, event, layer, asset))
    wanted.sort(key=lambda item: item[0])
    large = 0
    used = 0
    for _, index, event, layer, name in wanted:
        asset = spec['assets'][name]
        cost = asset['size'] ** 2 // 64
        request = dict(event=index, target=event['target'], layer=layer, asset=name,
                       art_status='planned', tiles=cost, palette=asset['palette'])
        if len(admitted) >= slots or used + cost > tiles or (asset['size'] == 32 and large >= budget['large_sprites']):
            dropped.append(request)
            continue
        admitted.append(request)
        used += cost
        large += asset['size'] == 32
    pause = 0
    camera = 0
    reactions = []
    dying = {(e['target'],e.get('generation',0)) for _,e in ordered if e.get('type') == 'death'}
    for _, event in ordered:
        if event.get('type', 'hit') != 'hit' or event.get('outcome', 'damage') != 'damage' or event.get('channel', 'direct') != 'direct':
            continue
        value = spec['beats'][event.get('beat', 'normal')]['pause_ticks']
        if event.get('critical'): value = max(value, spec['critical_pause_ticks'])
        if event.get('killed'): value = max(value, spec['kill_pause_ticks'])
        pause = max(pause, value)
        beat = spec['beats'][event.get('beat', 'normal')]
        material = spec['materials'][event['material']]
        recoil = beat['recoil_pixels']
        if event.get('boss'): recoil = min(recoil, material['boss_recoil_cap'])
        weapon = spec['weapons'][spec['warriors'][event['hero']]['weapon']]
        camera = max(camera, beat['camera_strength'])
        if not event.get('killed') and (event['target'],event.get('generation',0)) not in dying:
            reactions.append(dict(target=event['target'], response=material['reaction'],
                                  visual_recoil_pixels=recoil,
                                  motion=event.get('motion', weapon['motions'][event.get('beat', 'normal')]),
                                  actor_state_interruption=False))
    return dict(status='design dry run; assets not generated; not in ROM',
                admitted=admitted, dropped=dropped, resident_tiles=used,
                pause_ticks=min(pause, budget['max_damage_pause_ticks']),
                camera_strength=camera, target_reactions=reactions,
                duplicate_feedback_events=duplicates,
                queue_drops=max(0, len(unique)-len(ordered)),
                gameplay_damage_changed=False,
                fallback=spec['fallbacks'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--hero', default='sai')
    parser.add_argument('--material', default='stone')
    parser.add_argument('--beat', default='normal')
    parser.add_argument('--status', default='none')
    parser.add_argument('--critical', action='store_true')
    parser.add_argument('--kill', action='store_true')
    parser.add_argument('--slots', type=int, default=6)
    parser.add_argument('--tiles', type=int, default=36)
    parser.add_argument('--validate', action='store_true')
    args = parser.parse_args()
    spec = json.loads(CONFIG.read_text())
    validate(spec)
    if args.validate:
        matrix = []
        for hero, material, beat, status in itertools.product(spec['warriors'], spec['materials'], spec['beats'], spec['statuses']):
            event = dict(hero=hero, material=material, beat=beat, status=status, attack=1, target=1)
            result = plan_batch(spec, [event])
            assert result['admitted'][0]['asset'] == spec['weapons'][spec['warriors'][hero]['weapon']]['contact']
            matrix.append(dict(hero=hero, material=material, beat=beat, status=status, plan=result))
        # Exercise crowded kills, duplicate notifications, blocked hits and empty budgets.
        crowd = []
        for target in range(20):
            hit = dict(hero='sai',material='stone',beat='spin',status='burn_charge',attack=9,target=target,killed=True,critical=True)
            crowd += [hit, dict(hit), dict(hit,type='death')]
        result = plan_batch(spec, crowd)
        assert len(result['admitted']) <= 6 and result['resident_tiles'] <= 36 and result['pause_ticks'] == 4
        assert result['duplicate_feedback_events'] == 20 and result['queue_drops'] > 0
        empty = plan_batch(spec,crowd,slots=0,tiles=0)
        assert not empty['admitted'] and not empty['gameplay_damage_changed']
        blocked = dict(crowd[0],outcome='blocked',killed=False)
        assert not plan_batch(spec,[blocked])['admitted'] and plan_batch(spec,[blocked])['pause_ticks'] == 0
        assert not result['target_reactions'], 'Death overrides visual recoil'
        same_target = dict(hero='sky',material='stone',beat='normal',attack=1,target=1)
        paired = plan_batch(spec,[same_target,dict(same_target,hero='sai')])
        assert paired['duplicate_feedback_events'] == 0, 'Different attackers keep separate impact keys'
        returning = plan_batch(spec,[dict(same_target,beat='ranged',subhit=0),dict(same_target,beat='ranged',subhit=1)])
        assert returning['duplicate_feedback_events'] == 0, 'Outward and return hits are distinct'
        recycled = plan_batch(spec,[same_target,dict(same_target,generation=1)])
        assert recycled['duplicate_feedback_events'] == 0, 'Recycled entity slots are distinct victims'
        out = ROOT/'build/impact-system'; out.mkdir(parents=True,exist_ok=True)
        (out/'matrix.json').write_text(json.dumps(matrix,indent=2)+'\n')
        (out/'crowd.json').write_text(json.dumps(result,indent=2)+'\n')
        print(f'Validated {len(matrix)} profile combinations, all {len(spec["enemy_materials"])} enemy mappings, crowd limits, deduplication and allocation fallback. Design only; no ROM changes.')
        return
    if args.hero not in spec['warriors'] or args.material not in spec['materials'] or args.beat not in spec['beats'] or args.status not in spec['statuses']:
        parser.error('Unknown hero, material, beat or status; see docs/art/impact-system.json')
    event = dict(hero=args.hero,material=args.material,beat=args.beat,status=args.status,
                 attack=1,target=1,critical=args.critical,killed=args.kill)
    events = [event] + ([dict(event,type='death')] if args.kill else [])
    print(json.dumps(plan_batch(spec,events,args.slots,args.tiles),indent=2))


if __name__ == '__main__':
    main()
