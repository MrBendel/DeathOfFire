"""Check that installed GBA swipe pieces keep their pixels and rotation bounds."""
import math
from pathlib import Path
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]


class RuntimeArtTests(unittest.TestCase):
    def test_parts_reconstruct_source_without_missing_pixels(self):
        path=ROOT/'build/attack-art/slash_swipe_candidate.bmp'
        if not path.exists():self.skipTest('Run the local art converter first')
        with Image.open(path) as image:original=image.copy()
        for padded,size in [('q',32),('p',64)]:
            rebuilt=Image.new('P',original.size)
            for part in range(4):
                with Image.open(ROOT/f'graphics/slash_grand_{padded}{part}.bmp') as image:
                    self.assertEqual(image.getpalette()[:48],original.getpalette()[:48])
                    for frame in range(8):
                        margin=(size-32)//2
                        crop=image.crop((margin,frame*size+margin,margin+32,frame*size+margin+32))
                        rebuilt.paste(crop,(part%2*32,frame*64+part//2*32))
            self.assertEqual(rebuilt.tobytes(),original.tobytes())

    def test_sprite_bounds_include_all_opaque_pixels_at_all_directions(self):
        for variant,size,scale in [('q',32,1.65),('p',64,3.3)]:
            for part in range(4):
                with Image.open(ROOT/f'graphics/slash_grand_{variant}{part}.bmp') as image:
                    for frame in range(8):
                        pose=image.crop((0,frame*size,size,(frame+1)*size))
                        for y in range(size):
                            for x in range(size):
                                if not pose.getpixel((x,y)):continue
                                dx,dy=x+.5-size/2,y+.5-size/2
                                for degrees in [0,27,90,153,180,207,270,333]:
                                    angle=math.radians(degrees)
                                    # Doubled affine OBJ bounds are size pixels either side.
                                    self.assertLessEqual(abs(dx*math.cos(angle)-dy*math.sin(angle))*scale,size)
                                    self.assertLessEqual(abs(dx*math.sin(angle)+dy*math.cos(angle))*scale,size)


if __name__=='__main__':unittest.main()
