"""Keep directional runs at the standing heroine's apparent character size."""
from pathlib import Path
from statistics import mean
import unittest
from PIL import Image

ROOT=Path(__file__).resolve().parents[2]


def frame(sheet,index):
    return sheet.crop((0,index*32,32,(index+1)*32))


def measurements(image):
    palette=image.getpalette()
    cyan={i for i in range(1,16)if palette[i*3+1]>palette[i*3]*1.2 and palette[i*3+2]>palette[i*3]*1.2}
    hair=image.point([255 if i in cyan else 0 for i in range(256)])
    # Restrict to the head so a cool highlight on a dagger cannot count.
    hair.paste(0,(0,16,32,32))
    return image.getbbox(),hair.getbbox(),sum(v!=0 for v in image.tobytes())


class VerticalRunSizeTests(unittest.TestCase):
    def test_frames_share_palette_and_remain_distinct(self):
        with Image.open(ROOT/'graphics/hero_ash.bmp')as idle,Image.open(ROOT/'graphics/hero_run_vertical.bmp')as run:
            self.assertEqual(run.size,(32,384))
            self.assertEqual(run.getpalette()[:48],idle.getpalette()[:48])
            for start in (0,6):
                self.assertEqual(len({frame(run,i).tobytes()for i in range(start,start+6)}),6)

    def test_running_does_not_shrink_the_head_or_body(self):
        with Image.open(ROOT/'graphics/hero_ash.bmp')as idle,Image.open(ROOT/'graphics/hero_run_vertical.bmp')as run:
            for name,start,ready in [('down',0,24),('up',6,48)]:
                _,head,area=measurements(frame(idle,ready))
                areas=[]
                for index in range(start,start+6):
                    with self.subTest(view=name,pose=index-start):
                        box,run_head,run_area=measurements(frame(run,index))
                        self.assertIsNotNone(run_head)
                        self.assertLessEqual(abs((run_head[2]-run_head[0])-(head[2]-head[0])),1,'Hair width should match the idle character')
                        self.assertLessEqual(abs((run_head[3]-run_head[1])-(head[3]-head[1])),1,'Hair height should match the idle character')
                        self.assertLessEqual(abs(run_head[1]-head[1]),1,'Starting to run should not pop the head up/down')
                        self.assertLessEqual(abs((run_head[0]+run_head[2]-head[0]-head[2])/2),1,'Head remains centered through the transition')
                        self.assertGreaterEqual(run_area,area*.70,'A run pose must not lose the character body mass')
                        self.assertGreater(box[0],0);self.assertLess(box[2],32)
                        areas.append(run_area)
                self.assertGreaterEqual(mean(areas),area*.75,'Whole cycle retains standing character size')


if __name__=='__main__':unittest.main()
