import json
from pathlib import Path
import unittest
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
class BossArtTests(unittest.TestCase):
    def test_native_pieces_reconstruct_all_original_poses(self):
        with Image.open(ROOT/'graphics/thornhide_l.bmp') as left, Image.open(ROOT/'graphics/thornhide_r.bmp') as right, Image.open(ROOT/'build/boss-art/thornhide/thornhide_candidate.bmp') as logical:
            self.assertEqual(left.size,(64,64*50));self.assertEqual(right.size,left.size)
            self.assertEqual(left.getpalette(),right.getpalette())
            frames=[]
            for i in range(48):
                joined=Image.new('P',(128,64));joined.paste(left.crop((0,i*64,64,(i+1)*64)));joined.paste(right.crop((0,i*64,64,(i+1)*64)),(64,0))
                self.assertEqual(joined.tobytes(),logical.crop((0,i*64,128,(i+1)*64)).tobytes());frames.append(joined.tobytes())
            self.assertEqual(len(set(frames)),48)
            for part in [left,right]:
                for source,flash in [(0,48),(30,49)]:
                    self.assertEqual(bytes(bool(x)for x in part.crop((0,source*64,64,(source+1)*64)).tobytes()),bytes(bool(x)for x in part.crop((0,flash*64,64,(flash+1)*64)).tobytes()))
    def test_palette_and_directional_coverage(self):
        spec=json.loads((ROOT/'docs/art/thornhide.json').read_text())
        self.assertEqual(spec['palette'],json.loads((ROOT/'docs/art/hound.json').read_text())['palette'])
        self.assertEqual([c['name'] for c in spec['clips']],['move_se','charge_se','sweep_se','stagger_se','death_se','move_ne','charge_ne','sweep_ne'])
        self.assertTrue(all(len(c['cells'])==6 for c in spec['clips']))
if __name__=='__main__':unittest.main()
