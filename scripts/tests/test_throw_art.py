import json
from pathlib import Path
import unittest
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]


class ThrowArtTests(unittest.TestCase):
    def test_throw_keeps_the_hero_palette_and_complete_directional_clips(self):
        spec = json.loads((ROOT / 'docs/art/hero-throw.json').read_text())
        with Image.open(ROOT / 'graphics/hero_ash.bmp') as hero, Image.open(ROOT / 'graphics/hero_throw.bmp') as throw:
            self.assertEqual(throw.getpalette()[:48], hero.getpalette()[:48])
            self.assertEqual(throw.size, (32, 32 * 30))
            poses = [throw.crop((0, i * 32, 32, (i + 1) * 32)).tobytes() for i in range(30)]
            self.assertEqual(len(set(poses)), 30)
            self.assertTrue(all(any(pose) for pose in poses))
            with Image.open(ROOT / 'graphics/thief_knife.bmp') as knife:
                self.assertEqual(knife.getpalette()[:48], hero.getpalette()[:48], 'Manual knife shares the hero palette bank')
        self.assertEqual([clip['facing'] for clip in spec['clips']], ['S', 'SE', 'E', 'NE', 'N'])
        self.assertTrue(all(clip['ticks_60hz'] == [4, 4, 3, 5, 4, 6] for clip in spec['clips']))

    def test_throw_matches_normal_stance_height_ground_and_subtle_contours(self):
        with Image.open(ROOT / 'graphics/hero_ash.bmp') as hero, Image.open(ROOT / 'graphics/hero_throw.bmp') as throw:
            for row, normal in enumerate([24, 8, 32, 40, 48]):
                ready = hero.crop((0, normal * 32, 32, (normal + 1) * 32))
                start = throw.crop((0, row * 6 * 32, 32, (row * 6 + 1) * 32))
                bounds = lambda im: im.point(lambda p: 255 if p else 0).getbbox()
                a, b = bounds(ready), bounds(start)
                self.assertLessEqual(abs((a[3] - a[1]) - (b[3] - b[1])), 2)
                self.assertLessEqual(abs(a[3] - b[3]), 1, 'No vertical pop at the feet')
                self.assertLessEqual(start.tobytes().count(1), 6, 'Avoid the previous heavy darkest-color contour')


if __name__ == '__main__':
    unittest.main()
