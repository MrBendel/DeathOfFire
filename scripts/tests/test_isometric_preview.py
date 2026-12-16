import math
from pathlib import Path
import sys
import unittest
from PIL import Image,ImageDraw

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from build_isometric_preview import project_vector,project_sprite


class IsometricPreviewTests(unittest.TestCase):
    def test_constant_world_range_has_expected_directional_lengths(self):
        for angle,ratio in [(0,1),(180,1),(-90,.5),(90,.5),(45,math.sqrt(.625)),(-45,math.sqrt(.625)),(135,math.sqrt(.625)),(-135,math.sqrt(.625))]:
            self.assertAlmostEqual(math.hypot(*project_vector(1,0,angle)),ratio)

    def test_affine_projection_preserves_the_emission_pivot(self):
        image=Image.new('RGBA',(16,16))
        ImageDraw.Draw(image).rectangle((6,6,10,10),fill=(240,248,232,255))
        for angle in range(0,360,45):
            transformed,(left,top)=project_sprite(image,(8,8),angle,1.65)
            self.assertGreater(transformed.getpixel((-left,-top))[3],0)


if __name__=='__main__':unittest.main()
