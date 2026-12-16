import json
from pathlib import Path
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]


class DirectionalAttackTests(unittest.TestCase):
    def test_five_distinct_attack_sets_and_matching_flashes(self):
        with Image.open(ROOT/'graphics/hero_ash.bmp') as image:
            self.assertEqual(image.size,(32,32*60))
            starts=[24,8,32,40,48]
            flashes=[56,23,57,58,59]
            ready=[]
            for start,flash in zip(starts,flashes):
                pose=image.crop((0,start*32,32,(start+1)*32))
                ready.append(pose.tobytes())
                silhouette=image.crop((0,flash*32,32,(flash+1)*32))
                # The retained SE flash derives from its breathing idle; the
                # added facings derive from their directional ready drawings.
                mask_pose=image.crop((0,0,32,32)) if start==8 else pose
                self.assertEqual(bytes(bool(p)for p in mask_pose.tobytes()),bytes(bool(p)for p in silhouette.tobytes()))
                for index in range(start,start+8):
                    self.assertTrue(any(image.crop((0,index*32,32,(index+1)*32)).tobytes()))
            self.assertEqual(len(set(ready)),5,'Facings contain distinct drawings, not repeated SE frames')

    def test_directional_attacks_share_palette_and_timeline(self):
        spec=json.loads((ROOT/'docs/art/hero-attacks.json').read_text())
        hero=json.loads((ROOT/'docs/art/hero-se-cyan.json').read_text())
        self.assertEqual(spec['palette'],hero['palette'])
        self.assertEqual([c['facing']for c in spec['clips']],['S','E','NE','N'])
        for clip in spec['clips']:
            self.assertEqual(len(clip['cells']),8)
            self.assertEqual(clip['ticks_60hz'],hero['clips'][2]['ticks_60hz'])


if __name__=='__main__':unittest.main()
