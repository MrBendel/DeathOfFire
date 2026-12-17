from pathlib import Path
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]

class FallArtTests(unittest.TestCase):
    def test_native_frames_share_the_hero_palette_and_sink_below_the_rim(self):
        with Image.open(ROOT/'graphics/hero_fall.bmp') as fall, Image.open(ROOT/'graphics/hero_ash.bmp') as hero:
            self.assertEqual(fall.size,(32,32*96))
            self.assertEqual(fall.getpalette()[:48],hero.getpalette()[:48])
            for view in range(4):
                frames=[fall.crop((0,(view*24+t)*32,32,(view*24+t+1)*32))for t in range(24)]
                for frame in frames:
                    self.assertFalse(any(frame.crop((0,29,32,32)).tobytes()),'No pixels remain below the pit surface')
                self.assertGreater(sum(bool(p)for p in frames[0].tobytes()),180,'Initial silhouette retains full native size')
                self.assertLess(sum(bool(p)for p in frames[-1].tobytes()),20,'Only the final fingertips remain before disappearance')
                self.assertGreaterEqual(frames[-1].getbbox()[1],24,'Final reach drops into the pit rather than miniaturizing')
                self.assertGreaterEqual(len(set(frame.tobytes()for frame in frames)),16,'The drop advances smoothly between authored poses')

if __name__=='__main__':unittest.main()
