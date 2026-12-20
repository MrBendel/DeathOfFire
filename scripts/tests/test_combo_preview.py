"""Native-size animation and effect export checks for the proposed spin combo."""
from pathlib import Path
import unittest
import sys
from PIL import Image,ImageSequence

ROOT=Path(__file__).resolve().parents[2]
OUT=ROOT/'build/combo-art'
sys.path.insert(0,str(ROOT/'scripts'))
from build_combo_preview import jump_height,base_scene,HOP_START,HOP_LAND,HOP_HEIGHT,BODY_SIZE,BODY_ANCHOR,ground_travel,chain_radius,chain_geometry,chain_layer

class ComboPreviewTests(unittest.TestCase):
    def test_dedicated_body_poses_keep_the_existing_hero_palette(self):
        with Image.open(OUT/'hero_spin_candidate.bmp')as spin, Image.open(ROOT/'graphics/hero_ash.bmp')as normal:
            self.assertEqual(spin.size,(BODY_SIZE,BODY_SIZE*12))
            self.assertEqual(spin.getpalette()[:48],normal.getpalette()[:48])
            poses=[spin.crop((0,i*BODY_SIZE,BODY_SIZE,(i+1)*BODY_SIZE))for i in range(12)]
            self.assertEqual(len({p.tobytes()for p in poses}),12)
            for i,pose in enumerate(poses):
                box=pose.getbbox();self.assertIsNotNone(box)
                self.assertGreaterEqual(box[3]-box[1],17)
                self.assertLessEqual(box[3]-box[1],35)
                if i in (0,11):
                    self.assertTrue(BODY_ANCHOR[1]-4<=box[3]<=BODY_ANCHOR[1]+3,'Ready and recovery meet the original floor pivot')
            self.assertLess(poses[1].getbbox()[3]-poses[1].getbbox()[1],poses[0].getbbox()[3]-poses[0].getbbox()[1],'Deep coil compresses the standing silhouette')

    def test_hop_rises_and_lands_while_the_shadow_stays_on_the_floor(self):
        heights=[jump_height(t)for t in range(32)]
        self.assertTrue(all(h==0 for h in heights[:HOP_START+1]))
        self.assertTrue(all(h==0 for h in heights[HOP_LAND:]))
        self.assertEqual(max(heights),HOP_HEIGHT)
        middle=(HOP_START+HOP_LAND)//2
        self.assertEqual(heights[HOP_START:middle+1],sorted(heights[HOP_START:middle+1]))
        self.assertEqual(heights[middle:HOP_LAND+1],sorted(heights[middle:HOP_LAND+1],reverse=True))
        grounded=base_scene(0);airborne=base_scene(HOP_HEIGHT)
        self.assertEqual(grounded.getpixel((120,100)),airborne.getpixel((120,100)),'Shadow center remains attached to the floor')
        self.assertNotEqual(grounded.getpixel((112,100)),airborne.getpixel((112,100)),'Shadow shrinks at the apex')

    def test_spin_effect_fits_two_native_tiles_and_is_quiet_during_windup(self):
        with Image.open(OUT/'spin_fx_l_candidate.bmp')as left, Image.open(OUT/'spin_fx_r_candidate.bmp')as right:
            self.assertEqual(left.size,(64,64*32));self.assertEqual(right.size,left.size)
            for tick in range(32):
                frame=Image.new('P',(128,64));frame.paste(left.crop((0,tick*64,64,(tick+1)*64)));frame.paste(right.crop((0,tick*64,64,(tick+1)*64)),(64,0))
                if tick<HOP_START or tick>=26:self.assertFalse(any(frame.tobytes()),'No VFX before release or after catch')
                elif HOP_START+2<=tick<24:self.assertTrue(any(frame.tobytes()))
                self.assertFalse(any(frame.crop((0,0,128,1)).tobytes()))
                self.assertFalse(any(frame.crop((0,63,128,64)).tobytes()))
                self.assertFalse(any(frame.crop((0,0,1,64)).tobytes()))
                self.assertFalse(any(frame.crop((127,0,128,64)).tobytes()))

    def test_chain_is_attached_and_recalls_while_the_hero_drives_forward(self):
        self.assertLess(ground_travel(3)[0],0,'A pullback loads the launch')
        self.assertEqual(ground_travel(HOP_LAND),(48,24))
        self.assertEqual(ground_travel(26),(54,27),'A short skid follows the aerial travel')
        self.assertEqual(chain_radius(9),52)
        self.assertEqual(chain_radius(26),0)
        hand,hilt,tip,angle=chain_geometry(26,(84,88))
        self.assertEqual(hand,tip,'Knife reaches the hand at catch')
        for tick in range(32):
            layer=chain_layer(tick,(100,100))
            self.assertEqual(layer.getbbox()is not None,HOP_START<=tick<26,'Chain and flying knife exist only between release and catch')
        a=chain_geometry(14,(100,100));b=chain_geometry(14,(110,105))
        for pa,pb in zip(a[:3],b[:3]):
            self.assertAlmostEqual(pb[0]-pa[0],10)
            self.assertAlmostEqual(pb[1]-pa[1],5)

    def test_full_combo_is_a_looping_animation_with_a_real_half_speed_version(self):
        lengths=[]
        for name in ['combo','combo-slow','combo-body','combo-chain']:
            with Image.open(OUT/f'{name}.gif')as gif:
                self.assertEqual(gif.size,(720,480));self.assertEqual(gif.info['loop'],0)
                frames=list(ImageSequence.Iterator(gif));self.assertGreater(len(frames),30)
                gif.seek(0);lengths.append(sum(frame.info['duration']for frame in ImageSequence.Iterator(gif)))
        self.assertEqual(lengths[1],lengths[0]*2)
        self.assertEqual(lengths[2],lengths[0])
        self.assertEqual(lengths[3],lengths[0])

if __name__=='__main__':unittest.main()
