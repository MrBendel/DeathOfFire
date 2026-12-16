"""Regression checks for sword-swipe timing and its rotation pivot."""
import json
from pathlib import Path
import sys
import unittest
from PIL import Image, ImageChops

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'scripts'))
from build_attack_preview import effect_pose, hero_tick, scene


class AttackPreviewTests(unittest.TestCase):
    def setUp(self):
        spec=json.loads((ROOT/'docs/art/swipe.json').read_text())
        clip=spec['clips'][0]
        self.clip={'start':0,'count':8,'ticks_60hz':clip['ticks_60hz']}
        self.timing=spec['preview']

    def test_swipe_hits_peak_during_cut_then_trails_off(self):
        start=self.timing['effect_start_tick']
        for tick,pose in [(4,None),(5,0),(6,1),(7,2),(8,2),(9,2),(10,3),(11,3),(19,7),(20,None)]:
            self.assertEqual(effect_pose(self.clip,tick,start),pose)
        self.assertLessEqual(self.timing['impact_start_tick'],7)
        self.assertLess(7,self.timing['impact_end_tick'])

    def test_body_holds_with_the_bright_impact_then_recovers(self):
        self.assertEqual([hero_tick(t,self.timing) for t in range(6,12)],[6,7,7,7,8,9])
        self.assertEqual(hero_tick(20,self.timing),18)

    def test_rotated_effect_remains_attached_to_emission_point(self):
        empty=Image.new('RGBA',(32,32))
        effect=Image.new('RGBA',(64,64*8))
        for frame in range(8):
            for x in range(11,14):
                for y in range(31,34):
                    effect.putpixel((x,frame*64+y),(240,248,232,255))
        hero={'frame_size':[32,32],'anchor':[16,29],
              'clips':{'attack_se':{'start':0,'count':1,'ticks_60hz':[18]},
                       'idle_se':{'start':0,'count':1,'ticks_60hz':[24]}}}
        fx={'frame_size':[64,64],'anchor':[12,32],'clips':{'swipe_e':self.clip}}
        plain=scene(7,hero,fx,empty,effect,self.timing,False)
        active=scene(7,hero,fx,empty,effect,self.timing,True)
        bbox=ImageChops.difference(plain,active).getbbox()
        self.assertIsNotNone(bbox)
        self.assertLessEqual(abs((bbox[0]+bbox[2])/2-126),2)
        self.assertLessEqual(abs((bbox[1]+bbox[3])/2-91),2)


if __name__=='__main__':
    unittest.main()
